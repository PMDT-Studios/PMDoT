package main

import (
	"os"
	"path/filepath"
	"testing"
	"time"
)

func TestContentDiffIgnoresTouch(t *testing.T) {
	tmp := t.TempDir()
	coreDir := filepath.Join(tmp, "core")
	if err := os.MkdirAll(coreDir, 0o755); err != nil {
		t.Fatal(err)
	}
	sample := filepath.Join(coreDir, "engine.cpp")
	if err := os.WriteFile(sample, []byte("int main() { return 0; }\n"), 0o644); err != nil {
		t.Fatal(err)
	}

	seg := SegmentDef{Key: "godot_core", RelPath: "core", Layer: 1}
	first := scanSegment(tmp, seg, nil)
	if len(first) != 1 {
		t.Fatalf("expected 1 file, got %d", len(first))
	}
	origHash := first["core/engine.cpp"].Hash

	// Touch file (update mtime without modifying bytes) -> hash must remain identical!
	future := time.Now().Add(10 * time.Second)
	if err := os.Chtimes(sample, future, future); err != nil {
		t.Fatal(err)
	}
	second := scanSegment(tmp, seg, first)
	if second["core/engine.cpp"].Hash != origHash {
		t.Fatalf("touch without byte change altered hash: %s != %s", second["core/engine.cpp"].Hash, origHash)
	}

	// Modify actual bytes -> hash must change!
	if err := os.WriteFile(sample, []byte("int main() { return 1; }\n"), 0o644); err != nil {
		t.Fatal(err)
	}
	third := scanSegment(tmp, seg, second)
	if third["core/engine.cpp"].Hash == origHash {
		t.Fatal("content edit did not change hash")
	}
}

func TestStripANSI(t *testing.T) {
	colored := "\x1b[34mCompiling \x1b[1mcore/engine.cpp\x1b[0m ..."
	got := stripANSI(colored)
	want := "Compiling core/engine.cpp ..."
	if got != want {
		t.Fatalf("stripANSI(%q) = %q, want %q", colored, got, want)
	}
	plain := "Linking bin/godot.linuxbsd.editor.x86_64.llvm ..."
	if stripANSI(plain) != plain {
		t.Fatalf("stripANSI altered plain string")
	}
}

func TestParseCLIOptions(t *testing.T) {
	opts, err := parseCLIOptions([]string{"--ci", "--", "--profile=dev", "--no-rust", "tests=yes"})
	if err != nil {
		t.Fatalf("unexpected error: %v", err)
	}
	if !opts.Scu || !opts.NoRust || opts.Profile != "dev" {
		t.Fatalf("unexpected opts: %+v", opts)
	}
	if len(opts.ExtraSconsArgs) != 1 || opts.ExtraSconsArgs[0] != "tests=yes" {
		t.Fatalf("unexpected extra args: %v", opts.ExtraSconsArgs)
	}
	if _, err := parseCLIOptions([]string{"--profile=invalid"}); err == nil {
		t.Fatal("expected error for invalid profile")
	}
}

func TestBuildLockAcquireAndRelease(t *testing.T) {
	tmp := t.TempDir()
	release, err := acquireBuildLock(tmp)
	if err != nil {
		t.Fatalf("first acquire failed: %v", err)
	}
	if _, err := acquireBuildLock(tmp); err == nil {
		t.Fatal("expected second concurrent acquire to fail")
	}
	release()
	release2, err := acquireBuildLock(tmp)
	if err != nil {
		t.Fatalf("re-acquire after release failed: %v", err)
	}
	release2()
}
