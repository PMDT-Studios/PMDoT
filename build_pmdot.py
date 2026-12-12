#!/usr/bin/env python3
"""
PMDoT Engine Build Automation Script
Builds the custom Godot 4.3-stable engine with pmdot_aseprite module.
Supports incremental segmented builds and per-segment changelog tracking.
"""

import os
import subprocess
import sys


def main():
    root_dir = os.path.abspath(os.path.dirname(__file__))
    if root_dir not in sys.path:
        sys.path.insert(0, root_dir)

    # Prefer the compiled Go orchestrator when available (parallel SHA-256 + <50ms warm scan)
    go_bin_name = "pmdot-build.exe" if sys.platform == "win32" else "pmdot-build"
    go_bin = os.path.join(root_dir, "tools", "pmdot-build", go_bin_name)
    if os.path.isfile(go_bin) and "--python" not in sys.argv:
        res = subprocess.run([go_bin] + sys.argv[1:], cwd=root_dir)
        sys.exit(res.returncode)

    args = [a for a in sys.argv[1:] if a != "--python"]
    try:
        from pmdot import cmd_build
        cmd_build(args)
    except ImportError as e:
        print(f"[PMDoT Build] Error importing pmdot: {e}")
        sys.exit(1)


if __name__ == "__main__":
    main()
