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
