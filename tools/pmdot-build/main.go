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
	"os/signal"
	"path/filepath"
	"runtime"
	"sort"
	"strconv"
	"strings"
	"sync"
	"syscall"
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

func setEnvOverride(env []string, key, value string) []string {
	prefix := key + "="
	for i, entry := range env {
		if strings.HasPrefix(entry, prefix) {
			env[i] = prefix + value
			return env
		}
	}
	return append(env, prefix+value)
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

	env := append([]string(nil), os.Environ()...)
	env = setEnvOverride(env, "PMDOT_SCCACHE_BIN", sccachePath)
	env = setEnvOverride(env, "SCCACHE_DIR", sccacheDir)
	env = setEnvOverride(env, "SCCACHE_CACHE_SIZE", "30G")
	env = setEnvOverride(env, "SCCACHE_DIRECT", "true")
	return env, sccachePath, true
}

// stripANSI removes ANSI CSI escape sequences so SCons lines colored in CI are parsed accurately.
func stripANSI(s string) string {
	if !strings.ContainsRune(s, '\x1b') {
		return s
	}
	var b strings.Builder
	b.Grow(len(s))
	for i := 0; i < len(s); i++ {
		if s[i] == '\x1b' && i+1 < len(s) && s[i+1] == '[' {
			i += 2
			for i < len(s) && (s[i] < 0x40 || s[i] > 0x7E) {
				i++
			}
			continue
		}
		b.WriteByte(s[i])
	}
	return b.String()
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

func isProcessAlive(pid int) bool {
	if pid <= 0 {
		return false
	}
	if runtime.GOOS == "windows" {
		out, err := exec.Command("tasklist", "/FI", fmt.Sprintf("PID eq %d", pid), "/NH", "/FO", "CSV").Output()
		if err != nil {
			return true // Assume alive if tasklist unavailable.
		}
		return strings.Contains(string(out), fmt.Sprintf("\"%d\"", pid))
	}
	return exec.Command("kill", "-0", strconv.Itoa(pid)).Run() == nil
}

func parseLockPID(content string) int {
	for _, tok := range strings.Fields(content) {
		if strings.HasPrefix(tok, "pid=") {
			if pid, err := strconv.Atoi(strings.TrimPrefix(tok, "pid=")); err == nil {
				return pid
			}
		}
	}
	return 0
}

func acquireBuildLock(cacheDir string) (func(), error) {
	_ = os.MkdirAll(cacheDir, 0o755)
	lockPath := filepath.Join(cacheDir, "build.lock")
	f, err := os.OpenFile(lockPath, os.O_CREATE|os.O_EXCL|os.O_WRONLY, 0o644)
	if err != nil {
		// Reclaim lock automatically if > 4h old or if the recorded PID is no longer alive.
		stale := false
		if info, sErr := os.Stat(lockPath); sErr == nil && time.Since(info.ModTime()) > 4*time.Hour {
			stale = true
		} else if pidBytes, rErr := os.ReadFile(lockPath); rErr == nil {
			if pid := parseLockPID(string(pidBytes)); pid > 0 && !isProcessAlive(pid) {
				stale = true
			}
		}
		if stale {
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

	var once sync.Once
	sigCh := make(chan os.Signal, 1)
	signal.Notify(sigCh, os.Interrupt, syscall.SIGTERM)
	doneCh := make(chan struct{})
	release := func() {
		once.Do(func() {
			signal.Stop(sigCh)
			close(doneCh)
			_ = os.Remove(lockPath)
		})
	}
	go func() {
		select {
		case <-sigCh:
			release()
			os.Exit(130)
		case <-doneCh:
		}
	}()

	return release, nil
}

func ensureRustCoreBuilt(rootDir string, verbose bool) error {
	rustDir := filepath.Join(rootDir, "tools", "pmdot-rust-core")
	manifest := filepath.Join(rustDir, "Cargo.toml")
	if _, err := os.Stat(manifest); err != nil {
		return nil
	}
	cargoPath, err := exec.LookPath("cargo")
	if err != nil {
		fmt.Println("[pmdot-build] Rust: cargo not found on PATH (using C++ fallback kernels)")
		return nil
	}
	start := time.Now()
	cmd := exec.Command(cargoPath, "build", "--release", "--manifest-path", manifest)
	if verbose {
		cmd.Stdout = os.Stdout
		cmd.Stderr = os.Stderr
	}
	out, runErr := cmd.CombinedOutput()
	if runErr != nil {
		if !verbose && len(out) > 0 {
			fmt.Fprint(os.Stderr, string(out))
		}
		return fmt.Errorf("cargo build --release failed: %w", runErr)
	}
	fmt.Printf("[pmdot-build] Rust: pmdot-rust-core staticlib ready (%.1fs)\n", time.Since(start).Seconds())
	return nil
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
		rawLine := strings.TrimSpace(sc.Text())
		line := strings.TrimSpace(stripANSI(rawLine))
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
		case strings.Contains(line, "error ") || strings.Contains(line, "error:") || strings.Contains(line, "warning:") || strings.Contains(line, "Error ") || strings.HasPrefix(line, "ERROR:"):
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
	cmd := exec.Command(sccachePath, "--show-stats")
	cmd.Env = env
	out, err := cmd.Output()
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

type CLIOptions struct {
	Force          bool
	Scu            bool
	ScanOnly       bool
	Verbose        bool
	NoRust         bool
	Profile        string
	ExtraSconsArgs []string
}

func parseCLIOptions(cliArgs []string) (CLIOptions, error) {
	var opts CLIOptions
	for i := 0; i < len(cliArgs); i++ {
		arg := cliArgs[i]
		switch {
		case arg == "--":
			continue
		case arg == "--force":
			opts.Force = true
		case arg == "--scu" || arg == "--ci":
			opts.Scu = true
		case arg == "--scan-only":
			opts.ScanOnly = true
		case arg == "--verbose" || arg == "-v":
			opts.Verbose = true
		case arg == "--no-rust":
			opts.NoRust = true
		case arg == "--profile":
			if i+1 >= len(cliArgs) {
				return opts, fmt.Errorf("--profile requires a value (daily, dev, release)")
			}
			i++
			opts.Profile = strings.TrimSpace(cliArgs[i])
		case strings.HasPrefix(arg, "--profile="):
			opts.Profile = strings.TrimSpace(strings.TrimPrefix(arg, "--profile="))
		default:
			opts.ExtraSconsArgs = append(opts.ExtraSconsArgs, arg)
		}
	}
	if opts.Profile != "" && opts.Profile != "daily" && opts.Profile != "dev" && opts.Profile != "release" {
		return opts, fmt.Errorf("invalid profile %q (valid: daily, dev, release)", opts.Profile)
	}
	return opts, nil
}

func scanAllSegments(godotDir string, prevManifest Manifest, force bool, binMissing bool) (Manifest, []string, map[string]string) {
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
			isChanged := force || changedCount > 0 || (len(prevSeg) == 0 && len(files) > 0) || binMissing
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
	return currManifest, changedNames, layer1Hashes
}

func main() {
	rootDir := findRootDir()
	godotDir := filepath.Join(rootDir, "source-godot")
	cacheDir := filepath.Join(rootDir, ".pmdot_cache")
	manifestPath := filepath.Join(cacheDir, "go_build_manifest.json")
	statePath := filepath.Join(cacheDir, "pmdot_build_state.json")

	opts, parseErr := parseCLIOptions(os.Args[1:])
	if parseErr != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: %v\n", parseErr)
		os.Exit(1)
	}
	if opts.Profile != "" {
		profileFile := filepath.Join(godotDir, "profiles", opts.Profile+".py")
		if _, err := os.Stat(profileFile); err != nil {
			fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: profile file missing: %s\n", profileFile)
			os.Exit(1)
		}
	}

	plat := detectPlatform()
	prevManifest := loadManifest(manifestPath)
	prevState := loadBuildState(statePath)
	profileChanged := prevState.Profile != opts.Profile
	binPath := findTargetBinary(godotDir, plat)

	scanStart := time.Now()
	currManifest, changedNames, layer1Hashes := scanAllSegments(godotDir, prevManifest, opts.Force, binPath == "")
	scanElapsed := time.Since(scanStart)

	if opts.ScanOnly {
		fmt.Printf("[pmdot-build] Scan: %dms | changed: %v | profile_changed: %v\n",
			scanElapsed.Milliseconds(), changedNames, profileChanged)
		return
	}

	if len(changedNames) == 0 && !opts.Force && !profileChanged && len(opts.ExtraSconsArgs) == 0 {
		ensureGodotSharpAssemblies(godotDir, plat)
		fmt.Printf("[pmdot-build] UP TO DATE (0 changes, scanned in %dms). Binary: %s\n",
			scanElapsed.Milliseconds(), filepath.Base(binPath))
		return
	}

	if len(changedNames) > 0 {
		fmt.Printf("[pmdot-build] Scan: %dms | Changed: %s\n", scanElapsed.Milliseconds(), strings.Join(changedNames, ", "))
	} else if profileChanged {
		fmt.Printf("[pmdot-build] Scan: %dms | Profile changed (%q -> %q)\n",
			scanElapsed.Milliseconds(), prevState.Profile, opts.Profile)
	} else {
		fmt.Printf("[pmdot-build] Scan: %dms | Forced/flag rebuild\n", scanElapsed.Milliseconds())
	}

	releaseLock, lockErr := acquireBuildLock(cacheDir)
	if lockErr != nil {
		fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: %v\n", lockErr)
		os.Exit(1)
	}
	defer releaseLock()

	if !opts.NoRust {
		if err := ensureRustCoreBuilt(rootDir, opts.Verbose); err != nil {
			fmt.Fprintf(os.Stderr, "[pmdot-build] ERROR: %v\n", err)
			releaseLock()
			os.Exit(1)
		}
	}

	buildEnv, sccachePath, sccacheActive := configureSccache(cacheDir)
	if sccacheActive {
		fmt.Println("[pmdot-build] Cache: sccache active (direct mode, 30G)")
	}

	args := []string{
		fmt.Sprintf("platform=%s", plat),
		"target=editor",
		fmt.Sprintf("-j%d", runtime.NumCPU()),
	}
	if opts.Profile != "" {
		args = append(args, fmt.Sprintf("profile=profiles/%s.py", opts.Profile))
		fmt.Printf("[pmdot-build] Profile: %s (profiles/%s.py)\n", opts.Profile, opts.Profile)
	}
	if opts.Scu {
		args = append(args, "scu_build=yes", "scu_limit=8")
	}
	args = append(args, opts.ExtraSconsArgs...)

	buildStart := time.Now()
	cmd := exec.Command("scons", args...)
	cmd.Dir = godotDir
	cmd.Env = buildEnv
	if err := runSConsCompact(cmd, opts.Verbose); err != nil {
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
		Profile:         opts.Profile,
		DurationSeconds: buildElapsed.Seconds(),
		SccacheActive:   sccacheActive,
		ScuBuild:        opts.Scu,
		Layer1Hashes:    layer1Hashes,
	})
	fmt.Printf("[pmdot-build] OK in %.1fs\n", buildElapsed.Seconds())
}
