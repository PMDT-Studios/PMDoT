// pmdot-build: High-speed deterministic build orchestrator for PMDoT Engine (SPEC-BUILD-001).
// Uses Go goroutines + hardware-accelerated SHA-256 content diffing, sccache injection,
// clean non-polluted progress output, and Layer 1/2/3 segment tracking.
package main

import (
	"bufio"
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
	Profile         string            `json:"profile"`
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
	{"pmdot_workbench", filepath.Join("modules", "pmdot_workbench"), "modules/pmdot_workbench", "PMDoT Workbenches & Game QA Module", "", 2},
	{"pmdot_devtools", filepath.Join("modules", "pmdot_devtools"), "modules/pmdot_devtools", "PMDoT Visual DevTools Module", "", 2},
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
			// Skip uncompiled submodule trees inside pmdot_aseprite (5,100+ files not built by SCsub).
			if seg.Key == "pmdot_aseprite" && name == "thirdparty" {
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

func loadBuildState(path string) BuildState {
	var st BuildState
	data, err := os.ReadFile(path)
	if err != nil {
		return st
	}
	_ = json.Unmarshal(data, &st)
	return st
}

func findPython() string {
	candidates := []string{"python3", "python"}
	if runtime.GOOS == "windows" {
		candidates = []string{"python", "python3"}
	}
	for _, name := range candidates {
		if p, err := exec.LookPath(name); err == nil && p != "" {
			return p
		}
	}
	return ""
}

func ensureGodotSharpAssemblies(godotDir, plat string) {
	targetBin := findTargetBinary(godotDir, plat)
	if targetBin == "" || !strings.Contains(filepath.Base(targetBin), ".mono.") {
		return
	}
	if _, err := exec.LookPath("dotnet"); err != nil {
		return
	}

	binDir := filepath.Join(godotDir, "bin")
	pluginsDll := filepath.Join(binDir, "GodotSharp", "Api", "Debug", "GodotPlugins.dll")
	if _, err := os.Stat(pluginsDll); err == nil {
		return
	}

	pyExe := findPython()
	if pyExe == "" {
		fmt.Fprintln(os.Stderr, "[pmdot-build] WARNING: Python not found in PATH; skipping GodotSharp .NET assemblies build.")
		return
	}

	buildScript := filepath.Join(godotDir, "modules", "mono", "build_scripts", "build_assemblies.py")
	if _, err := os.Stat(buildScript); err != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] WARNING: Mono assembly build script not found at %s\n", buildScript)
		return
	}

	glueDir := filepath.Join(godotDir, "modules", "mono", "glue")
	propsPath := filepath.Join(glueDir, "GodotSharp", "GodotSharp", "Generated", "GeneratedIncludes.props")
	if _, err := os.Stat(propsPath); err != nil {
		fmt.Println("[pmdot-build] Generating Mono C# glue...")
		glueCmd := exec.Command(targetBin, "--headless", "--generate-mono-glue", glueDir)
		glueCmd.Dir = godotDir
		if glueOut, gErr := glueCmd.CombinedOutput(); gErr != nil {
			fmt.Fprintf(os.Stderr, "[pmdot-build] WARNING: Failed to generate Mono glue: %v\n", gErr)
			if len(glueOut) > 0 {
				fmt.Fprintf(os.Stderr, "%s\n", strings.TrimSpace(string(glueOut)))
			}
			return
		}
	}

	fmt.Println("[pmdot-build] Building GodotSharp .NET assemblies...")
	cmd := exec.Command(pyExe, buildScript, "--godot-output-dir", binDir)
	cmd.Dir = godotDir
	out, err := cmd.CombinedOutput()
	if err != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] WARNING: Failed to build GodotSharp .NET assemblies: %v\n", err)
		if len(out) > 0 {
			fmt.Fprintf(os.Stderr, "%s\n", strings.TrimSpace(string(out)))
		}
		return
	}
	fmt.Println("[pmdot-build] GodotSharp .NET assemblies built successfully.")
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

func findSccache() string {
	if p, err := exec.LookPath("sccache"); err == nil && p != "" {
		return p
	}
	if runtime.GOOS == "windows" {
		if localAppData := os.Getenv("LOCALAPPDATA"); localAppData != "" {
			candidate := filepath.Join(localAppData, "Microsoft", "WinGet", "Links", "sccache.exe")
			if _, err := os.Stat(candidate); err == nil {
				return candidate
			}
		}
	}
	return ""
}

func configureSccache(cacheDir string) ([]string, string, bool) {
	sccachePath := findSccache()
	if sccachePath == "" {
		return os.Environ(), "", false
	}

	sccacheDir := os.Getenv("SCCACHE_DIR")
	if sccacheDir == "" {
		sccacheDir = filepath.Join(cacheDir, "sccache")
	}
	_ = os.MkdirAll(sccacheDir, 0o755)

	env := append(os.Environ(),
		"PMDOT_SCCACHE_BIN="+sccachePath,
		"SCCACHE_DIR="+sccacheDir,
		"SCCACHE_CACHE_SIZE=30G",
		"SCCACHE_DIRECT=true",
	)
	return env, sccachePath, true
}

func isTerminal(f *os.File) bool {
	if os.Getenv("CI") != "" || os.Getenv("GITHUB_ACTIONS") != "" {
		return false
	}
	fi, err := f.Stat()
	if err != nil {
		return false
	}
	return (fi.Mode() & os.ModeCharDevice) != 0
}

func acquireBuildLock(cacheDir string) (func(), error) {
	_ = os.MkdirAll(cacheDir, 0o755)
	lockPath := filepath.Join(cacheDir, "build.lock")
	f, err := os.OpenFile(lockPath, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0o644)
	if err != nil {
		// Check if lock is stale (> 4 hours old) or report active build PID.
		if info, sErr := os.Stat(lockPath); sErr == nil && time.Since(info.ModTime()) > 4*time.Hour {
			_ = os.Remove(lockPath)
			f, err = os.OpenFile(lockPath, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0o644)
		}
		if err != nil {
			pidBytes, _ := os.ReadFile(lockPath)
			return nil, fmt.Errorf("another pmdot build is already running (%s). Remove %s if stale",
				strings.TrimSpace(string(pidBytes)), lockPath)
		}
	}
	_, _ = fmt.Fprintf(f, "pid=%d started=%s\n", os.Getpid(), time.Now().Format(time.RFC3339))
	_ = f.Close()
	return func() { _ = os.Remove(lockPath) }, nil
}

func runSConsCompact(cmd *exec.Cmd, verbose bool) error {
	if verbose {
		cmd.Stdout = os.Stdout
		cmd.Stderr = os.Stderr
		return cmd.Run()
	}

	tty := isTerminal(os.Stdout)

	stdout, err := cmd.StdoutPipe()
	if err != nil {
		return err
	}
	stderr, err := cmd.StderrPipe()
	if err != nil {
		return err
	}

	if err := cmd.Start(); err != nil {
		return err
	}

	var stderrBuf strings.Builder
	var wg sync.WaitGroup
	wg.Add(1)
	go func() {
		defer wg.Done()
		sc := bufio.NewScanner(stderr)
		sc.Buffer(make([]byte, 0, 64*1024), 1024*1024)
		for sc.Scan() {
			line := sc.Text()
			stderrBuf.WriteString(line)
			stderrBuf.WriteByte('\n')
		}
	}()

	compiled := 0
	linked := 0
	generated := 0
	lastPrint := time.Now()
	sc := bufio.NewScanner(stdout)
	sc.Buffer(make([]byte, 0, 64*1024), 1024*1024)
	for sc.Scan() {
		line := strings.TrimSpace(sc.Text())
		if line == "" {
			continue
		}
		switch {
		case strings.HasPrefix(line, "Compiling "):
			compiled++
			target := strings.TrimSuffix(strings.TrimPrefix(line, "Compiling "), " ...")
			if tty {
				if time.Since(lastPrint) >= 1200*time.Millisecond {
					fmt.Printf("\r[pmdot-build] %d compiled | %d linked | %d gen | %s\x1b[K",
						compiled, linked, generated, target)
					lastPrint = time.Now()
				}
			} else if compiled%25 == 0 || time.Since(lastPrint) >= 10*time.Second {
				// Non-TTY / CI: always terminate with \n so GitHub Actions streams progress live.
				fmt.Printf("[pmdot-build] %d compiled | %d linked | %d gen | %s\n",
					compiled, linked, generated, target)
				lastPrint = time.Now()
			}
		case strings.HasPrefix(line, "Linking "):
			linked++
			target := strings.TrimSuffix(strings.TrimPrefix(line, "Linking "), " ...")
			if tty {
				fmt.Printf("\r[pmdot-build] %d compiled | %d linked | %d gen | %s\x1b[K\n",
					compiled, linked, generated, target)
			} else {
				fmt.Printf("[pmdot-build] %d compiled | %d linked | %d gen | %s\n",
					compiled, linked, generated, target)
			}
			lastPrint = time.Now()
		case strings.HasPrefix(line, "Generating ") || strings.HasPrefix(line, "Creating "):
			generated++
		case strings.HasPrefix(line, "scons: ") || strings.HasPrefix(line, "Using ") || strings.HasPrefix(line, "Building for "):
			if tty {
				fmt.Printf("\r[pmdot-build] %s\x1b[K\n", line)
			} else {
				fmt.Printf("[pmdot-build] %s\n", line)
			}
		case strings.Contains(line, "error ") || strings.Contains(line, "error:") || strings.Contains(line, "warning:") || strings.Contains(line, "Error "):
			if tty {
				fmt.Printf("\r%s\x1b[K\n", line)
			} else {
				fmt.Println(line)
			}
		}
	}
	if tty {
		fmt.Printf("\r[pmdot-build] Summary: %d compiled, %d linked, %d generated\x1b[K\n", compiled, linked, generated)
	} else {
		fmt.Printf("[pmdot-build] Summary: %d compiled, %d linked, %d generated\n", compiled, linked, generated)
	}

	wg.Wait()
	runErr := cmd.Wait()
	if stderrBuf.Len() > 0 {
		fmt.Fprint(os.Stderr, stderrBuf.String())
	}
	return runErr
}

func printSccacheSummary(sccachePath string, env []string) {
	out, err := exec.Command(sccachePath, "--show-stats").Output()
	if err != nil {
		return
	}
	var reqs, hits, misses string
	for _, line := range strings.Split(string(out), "\n") {
		trim := strings.TrimSpace(line)
		switch {
		case strings.HasPrefix(trim, "Compile requests "):
			reqs = strings.TrimSpace(strings.TrimPrefix(trim, "Compile requests"))
		case strings.HasPrefix(trim, "Cache hits "):
			hits = strings.TrimSpace(strings.TrimPrefix(trim, "Cache hits"))
		case strings.HasPrefix(trim, "Cache misses "):
			misses = strings.TrimSpace(strings.TrimPrefix(trim, "Cache misses"))
		}
	}
	if reqs != "" {
		fmt.Printf("[pmdot-build] sccache: requests=%s hits=%s misses=%s\n", reqs, hits, misses)
	}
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
	verbose := false
	profile := ""
	var extraSconsArgs []string
	cliArgs := os.Args[1:]
	for i := 0; i < len(cliArgs); i++ {
		arg := cliArgs[i]
		switch {
		case arg == "--force":
			force = true
		case arg == "--scu" || arg == "--ci":
			scu = true
		case arg == "--scan-only":
			scanOnly = true
		case arg == "--verbose" || arg == "-v":
			verbose = true
		case arg == "--profile":
			if i+1 >= len(cliArgs) {
				fmt.Fprintln(os.Stderr, "[pmdot-build] ERROR: --profile requires a value (daily, dev, release)")
				os.Exit(1)
			}
			i++
			profile = strings.TrimSpace(cliArgs[i])
		case strings.HasPrefix(arg, "--profile="):
			profile = strings.TrimSpace(strings.TrimPrefix(arg, "--profile="))
		default:
			extraSconsArgs = append(extraSconsArgs, arg)
		}
	}

	if profile != "" {
		switch profile {
		case "daily", "dev", "release":
		default:
			fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: invalid profile %q (valid: daily, dev, release)\n", profile)
			os.Exit(1)
		}
		profileFile := filepath.Join(godotDir, "profiles", profile+".py")
		if _, err := os.Stat(profileFile); err != nil {
			fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: profile file missing: %s\n", profileFile)
			os.Exit(1)
		}
	}

	plat := detectPlatform()
	prevManifest := loadManifest(manifestPath)
	prevState := loadBuildState(statePath)
	profileChanged := prevState.Profile != profile
	binPath := findTargetBinary(godotDir, plat)

	scanStart := time.Now()
	currManifest := make(Manifest, len(segments))
	var changedNames []string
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
				changedNames = append(changedNames, fmt.Sprintf("%s(%d)", s.Key, changedCount))
			}
			mu.Unlock()
		}(seg)
	}
	wg.Wait()
	sort.Strings(changedNames)
	scanElapsed := time.Since(scanStart)

	if scanOnly {
		fmt.Printf("[pmdot-build] Scan: %dms | changed: %v | profile_changed: %v\n",
			scanElapsed.Milliseconds(), changedNames, profileChanged)
		return
	}

	if len(changedNames) == 0 && !force && !profileChanged {
		fmt.Printf("[pmdot-build] UP TO DATE (0 changes, scanned in %dms). Binary: %s\n",
			scanElapsed.Milliseconds(), filepath.Base(binPath))
		return
	}

	if len(changedNames) > 0 {
		fmt.Printf("[pmdot-build] Scan: %dms | Changed: %s\n", scanElapsed.Milliseconds(), strings.Join(changedNames, ", "))
	} else if profileChanged {
		fmt.Printf("[pmdot-build] Scan: %dms | Profile changed (%q -> %q)\n",
			scanElapsed.Milliseconds(), prevState.Profile, profile)
	} else {
		fmt.Printf("[pmdot-build] Scan: %dms | Forced rebuild\n", scanElapsed.Milliseconds())
	}

	releaseLock, lockErr := acquireBuildLock(cacheDir)
	if lockErr != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: %v\n", lockErr)
		os.Exit(1)
	}
	defer releaseLock()

	buildEnv, sccachePath, sccacheActive := configureSccache(cacheDir)
	if sccacheActive {
		fmt.Println("[pmdot-build] Cache: sccache active (direct mode, 30G)")
	}

	args := []string{
		fmt.Sprintf("platform=%s", plat),
		"target=editor",
		fmt.Sprintf("-j%d", runtime.NumCPU()),
	}
	if profile != "" {
		args = append(args, fmt.Sprintf("profile=profiles/%s.py", profile))
		fmt.Printf("[pmdot-build] Profile: %s (profiles/%s.py)\n", profile, profile)
	}
	if scu {
		args = append(args, "scu_build=yes", "scu_limit=8")
	}
	args = append(args, extraSconsArgs...)

	buildStart := time.Now()
	cmd := exec.Command("scons", args...)
	cmd.Dir = godotDir
	cmd.Env = buildEnv
	if err := runSConsCompact(cmd, verbose); err != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] FAILED after %.1fs: %v\n", time.Since(buildStart).Seconds(), err)
		releaseLock()
		os.Exit(1)
	}
	buildElapsed := time.Since(buildStart)

	if sccacheActive {
		printSccacheSummary(sccachePath, buildEnv)
	}

	ensureGodotSharpAssemblies(godotDir, plat)

	saveJSON(manifestPath, currManifest)
	saveJSON(statePath, BuildState{
		Timestamp:       time.Now().Format("2006-01-02 15:04:05"),
		Platform:        plat,
		Profile:         profile,
		DurationSeconds: buildElapsed.Seconds(),
		SccacheActive:   sccacheActive,
		ScuBuild:        scu,
		Layer1Hashes:    layer1Hashes,
	})
	fmt.Printf("[pmdot-build] OK in %.1fs\n", buildElapsed.Seconds())
}
