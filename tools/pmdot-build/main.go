// pmdot-build: High-speed deterministic build orchestrator for PMDoT Engine (SPEC-BUILD-001).
// Uses Go goroutines + hardware-accelerated SHA-256 content diffing, sccache injection,
// and Layer 1/2/3 segment tracking to deliver <50ms zero-change rebuilds.
package main

import (
	"crypto/sha256"
	"encoding/hex"
	"encoding/json"
	"fmt"
	"io"
	"io/fs"
	"os"
	"os/exec"
	"path/filepath"
	"runtime"
	"sort"
	"strings"
	"sync"
	"time"
)

type SegmentDef struct {
	Key           string
	RelPath       string
	SConsTarget   string
	Description   string
	ExcludePrefix string
	Layer         int
}

type FileEntry struct {
	Mtime int64  `json:"mtime"`
	Size  int64  `json:"size"`
	Hash  string `json:"hash"`
}

type Manifest map[string]map[string]FileEntry

type BuildState struct {
	Timestamp       string            `json:"timestamp"`
	Platform        string            `json:"platform"`
	DurationSeconds float64           `json:"duration_seconds"`
	SccacheActive   bool              `json:"sccache_active"`
	ScuBuild        bool              `json:"scu_build"`
	Layer1Hashes    map[string]string `json:"layer1_hashes"`
}

var sourceExts = map[string]bool{
	".cpp":  true,
	".c":    true,
	".h":    true,
	".hpp":  true,
	".py":   true,
	".inc":  true,
	".glsl": true,
}

var segments = []SegmentDef{
	{"godot_core", "core", "core", "Godot Engine Core", "", 1},
	{"godot_thirdparty", "thirdparty", "thirdparty", "Third-Party Libraries", "", 1},
	{"godot_scene", "scene", "scene", "Scene System", "", 1},
	{"godot_servers", "servers", "servers", "Rendering, Physics, Audio Servers", "", 1},
	{"godot_drivers", "drivers", "drivers", "GPU / Audio Drivers", "", 1},
	{"godot_platform", "platform", "platform", "Platform-Specific Code", "", 1},
	{"godot_modules", "modules", "modules", "Godot Built-in Modules (excl. pmdot_*)", "pmdot_", 1},
	{"pmdot_aseprite", filepath.Join("modules", "pmdot_aseprite"), "modules/pmdot_aseprite", "PMDoT Aseprite Module", "", 2},
	{"pmdot_reactui", filepath.Join("modules", "pmdot_reactui"), "modules/pmdot_reactui", "PMDoT ReactUI Module", "", 2},
	{"pmdot_vscode", filepath.Join("modules", "pmdot_vscode"), "modules/pmdot_vscode", "PMDoT VS Code (Monaco) IDE Module", "", 2},
	{"godot_editor", "editor", "editor", "Editor UI", "", 3},
	{"godot_main", "main", "main", "Main Entry Point", "", 3},
}

func hashFileSHA256(path string) (string, error) {
	f, err := os.Open(path)
	if err != nil {
		return "", err
	}
	defer f.Close()
	h := sha256.New()
	if _, err := io.Copy(h, f); err != nil {
		return "", err
	}
	return hex.EncodeToString(h.Sum(nil)), nil
}

func isGeneratedSCU(name string) bool {
	return strings.HasPrefix(name, "scu_") && strings.HasSuffix(name, ".gen.cpp")
}

func scanSegment(godotDir string, seg SegmentDef, prev map[string]FileEntry) map[string]FileEntry {
	root := filepath.Join(godotDir, seg.RelPath)
	result := make(map[string]FileEntry)
	if _, err := os.Stat(root); err != nil {
		return result
	}

	type workItem struct {
		absPath string
		relPath string
		mtime   int64
		size    int64
	}
	var toHash []workItem

	_ = filepath.WalkDir(root, func(p string, d fs.DirEntry, err error) error {
		if err != nil {
			return nil
		}
		if d.IsDir() {
			name := d.Name()
			if name == ".git" || name == "__pycache__" || name == "node_modules" || name == "scu" {
				return filepath.SkipDir
			}
			if seg.ExcludePrefix != "" && p != root {
				if rel, rErr := filepath.Rel(root, p); rErr == nil {
					if !strings.ContainsRune(rel, filepath.Separator) && strings.HasPrefix(name, seg.ExcludePrefix) {
						return filepath.SkipDir
					}
				}
			}
			return nil
		}

		name := d.Name()
		if isGeneratedSCU(name) || !sourceExts[strings.ToLower(filepath.Ext(name))] {
			return nil
		}

		info, iErr := d.Info()
		if iErr != nil {
			return nil
		}
		rel, rErr := filepath.Rel(godotDir, p)
		if rErr != nil {
			return nil
		}
		rel = filepath.ToSlash(rel)
		mtime := info.ModTime().UnixNano()
		size := info.Size()

		if old, ok := prev[rel]; ok && old.Mtime == mtime && old.Size == size && old.Hash != "" {
			result[rel] = old
			return nil
		}
		toHash = append(toHash, workItem{absPath: p, relPath: rel, mtime: mtime, size: size})
		return nil
	})

	if len(toHash) == 0 {
		return result
	}

	workers := runtime.NumCPU()
	if workers < 2 {
		workers = 2
	}
	if len(toHash) < workers {
		workers = len(toHash)
	}

	jobs := make(chan workItem, len(toHash))
	var mu sync.Mutex
	var wg sync.WaitGroup
	for w := 0; w < workers; w++ {
		wg.Add(1)
		go func() {
			defer wg.Done()
			for item := range jobs {
				if h, err := hashFileSHA256(item.absPath); err == nil {
					mu.Lock()
					result[item.relPath] = FileEntry{Mtime: item.mtime, Size: item.size, Hash: h}
					mu.Unlock()
				}
			}
		}()
	}
	for _, item := range toHash {
		jobs <- item
	}
	close(jobs)
	wg.Wait()
	return result
}

func computeSegmentDigest(files map[string]FileEntry) string {
	keys := make([]string, 0, len(files))
	for k := range files {
		keys = append(keys, k)
	}
	sort.Strings(keys)
	h := sha256.New()
	for _, k := range keys {
		h.Write([]byte(k))
		h.Write([]byte(":"))
		h.Write([]byte(files[k].Hash))
		h.Write([]byte("\n"))
	}
	return hex.EncodeToString(h.Sum(nil))
}

func detectPlatform() string {
	switch runtime.GOOS {
	case "windows":
		return "windows"
	case "darwin":
		return "macos"
	default:
		return "linuxbsd"
	}
}

func findTargetBinary(godotDir, plat string) string {
	binDir := filepath.Join(godotDir, "bin")
	entries, err := os.ReadDir(binDir)
	if err != nil {
		return ""
	}
	var best string
	var bestTime time.Time
	for _, e := range entries {
		if e.IsDir() {
			continue
		}
		name := e.Name()
		if !strings.Contains(name, plat) || !strings.Contains(name, "editor") {
			continue
		}
		if plat == "windows" && !strings.HasSuffix(name, ".exe") {
			continue
		}
		if strings.Contains(name, ".console.") {
			continue
		}
		if info, err := e.Info(); err == nil {
			if best == "" || info.ModTime().After(bestTime) {
				best = filepath.Join(binDir, name)
				bestTime = info.ModTime()
			}
		}
	}
	return best
}

func loadManifest(path string) Manifest {
	m := make(Manifest)
	data, err := os.ReadFile(path)
	if err != nil {
		return m
	}
	_ = json.Unmarshal(data, &m)
	return m
}

func saveJSON(path string, v any) {
	_ = os.MkdirAll(filepath.Dir(path), 0o755)
	if data, err := json.MarshalIndent(v, "", "  "); err == nil {
		_ = os.WriteFile(path, data, 0o644)
	}
}

func findRootDir() string {
	if exe, err := os.Executable(); err == nil {
		dir := filepath.Dir(exe)
		for i := 0; i < 4; i++ {
			if _, err := os.Stat(filepath.Join(dir, "source-godot", "SConstruct")); err == nil {
				return dir
			}
			dir = filepath.Dir(dir)
		}
	}
	cwd, _ := os.Getwd()
	return cwd
}

func configureSccache(cacheDir, plat string) ([]string, []string, bool) {
	sccachePath, err := exec.LookPath("sccache")
	if err != nil || sccachePath == "" {
		return os.Environ(), nil, false
	}

	sccacheDir := os.Getenv("SCCACHE_DIR")
	if sccacheDir == "" {
		sccacheDir = filepath.Join(cacheDir, "sccache")
	}
	_ = os.MkdirAll(sccacheDir, 0o755)

	env := append(os.Environ(),
		"SCCACHE_DIR="+sccacheDir,
		"SCCACHE_CACHE_SIZE=30G",
		"SCCACHE_DIRECT=true",
	)

	var extra []string
	if plat == "windows" {
		if _, err1 := exec.LookPath("clang-cl"); err1 == nil {
			if _, err2 := exec.LookPath("lld-link"); err2 == nil {
				extra = append(extra, "CC=sccache clang-cl", "CXX=sccache clang-cl")
				return env, extra, true
			}
		}
		extra = append(extra, "CC=sccache cl", "CXX=sccache cl")
	} else {
		if _, err1 := exec.LookPath("clang"); err1 == nil {
			extra = append(extra, "CC=sccache clang", "CXX=sccache clang++")
		} else {
			extra = append(extra, "CC=sccache gcc", "CXX=sccache g++")
		}
	}
	return env, extra, true
}

func main() {
	rootDir := findRootDir()
	godotDir := filepath.Join(rootDir, "source-godot")
	cacheDir := filepath.Join(rootDir, ".pmdot_cache")
	manifestPath := filepath.Join(cacheDir, "go_build_manifest.json")
	statePath := filepath.Join(cacheDir, "pmdot_build_state.json")

	force := false
	scu := false
	scanOnly := false
	var extraSconsArgs []string
	for _, arg := range os.Args[1:] {
		switch arg {
		case "--force":
			force = true
		case "--scu", "--ci":
			scu = true
		case "--scan-only":
			scanOnly = true
		default:
			extraSconsArgs = append(extraSconsArgs, arg)
		}
	}

	plat := detectPlatform()
	prevManifest := loadManifest(manifestPath)
	binPath := findTargetBinary(godotDir, plat)

	scanStart := time.Now()
	currManifest := make(Manifest, len(segments))
	var changedSegments []SegmentDef
	layer1Hashes := make(map[string]string)

	var mu sync.Mutex
	var wg sync.WaitGroup
	for _, seg := range segments {
		wg.Add(1)
		go func(s SegmentDef) {
			defer wg.Done()
			prevSeg := prevManifest[s.Key]
			files := scanSegment(godotDir, s, prevSeg)
			changedCount := 0
			for k, v := range files {
				if old, ok := prevSeg[k]; !ok || old.Hash != v.Hash {
					changedCount++
				}
			}
			for k := range prevSeg {
				if _, ok := files[k]; !ok {
					changedCount++
				}
			}
			isChanged := force || changedCount > 0 || (len(prevSeg) == 0 && len(files) > 0) || binPath == ""
			mu.Lock()
			currManifest[s.Key] = files
			if s.Key == "godot_core" || s.Key == "godot_thirdparty" {
				layer1Hashes[s.Key] = computeSegmentDigest(files)
			}
			if isChanged {
				changedSegments = append(changedSegments, s)
			}
			mu.Unlock()
		}(seg)
	}
	wg.Wait()
	scanElapsed := time.Since(scanStart)

	fmt.Printf("[pmdot-build] Parallel SHA-256 scan completed in %dms (%d changed segment(s))\n",
		scanElapsed.Milliseconds(), len(changedSegments))

	if scanOnly {
		return
	}

	if len(changedSegments) == 0 && !force {
		fmt.Printf("[pmdot-build] UP TO DATE (0 byte changes). All artifacts preserved in %dms.\n",
			scanElapsed.Milliseconds())
		return
	}

	buildEnv, sccacheArgs, sccacheActive := configureSccache(cacheDir, plat)
	if sccacheActive {
		fmt.Println("[pmdot-build] sccache active (direct mode, 30G cache)")
	}

	args := []string{
		fmt.Sprintf("platform=%s", plat),
		"target=editor",
		fmt.Sprintf("-j%d", runtime.NumCPU()),
	}
	if scu {
		args = append(args, "scu_build=yes")
	}
	args = append(args, sccacheArgs...)
	args = append(args, extraSconsArgs...)

	fmt.Printf("[pmdot-build] Running: scons %s\n", strings.Join(args, " "))
	buildStart := time.Now()
	cmd := exec.Command("scons", args...)
	cmd.Dir = godotDir
	cmd.Env = buildEnv
	cmd.Stdout = os.Stdout
	cmd.Stderr = os.Stderr
	if err := cmd.Run(); err != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] Build failed after %.1fs: %v\n", time.Since(buildStart).Seconds(), err)
		os.Exit(1)
	}
	buildElapsed := time.Since(buildStart)

	if sccacheActive {
		statsCmd := exec.Command("sccache", "--show-stats")
		statsCmd.Env = buildEnv
		statsCmd.Stdout = os.Stdout
		statsCmd.Stderr = os.Stderr
		_ = statsCmd.Run()
	}

	saveJSON(manifestPath, currManifest)
	saveJSON(statePath, BuildState{
		Timestamp:       time.Now().Format("2006-01-02 15:04:05"),
		Platform:        plat,
		DurationSeconds: buildElapsed.Seconds(),
		SccacheActive:   sccacheActive,
		ScuBuild:        scu,
		Layer1Hashes:    layer1Hashes,
	})
	fmt.Printf("[pmdot-build] Build succeeded in %.1fs!\n", buildElapsed.Seconds())
}
