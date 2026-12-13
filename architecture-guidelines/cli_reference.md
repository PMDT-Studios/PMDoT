# PMDoT CLI Reference

Complete command reference for the **PMDoT Engine CLI** (`pmdot`). This document covers every command, parameter, flag, and provides usage examples.

---

## Overview

The PMDoT CLI (`pmdot.py`) is a cross-platform management tool that orchestrates the entire lifecycle of the PMDoT Engine: installing dependencies, delegating segmented C++20 builds to the Go `tools/pmdot-build` orchestrator, benchmarking startup telemetry, creating game projects, and launching the editor.

### How to Use

```bash
# Windows (CMD / PowerShell)
.\pmdot.bat <command> [options]
.\pmdot.ps1 <command> [options]
python pmdot.py <command> [options]

# Linux / macOS
./pmdot <command> [options]
python3 pmdot.py <command> [options]
```

---

## Core Commands

### `install` (alias: `-i`)

Verifies all system requirements and initializes Git submodules.

```bash
pmdot install
```

**What it does:**
1. Detects OS platform (Windows / Linux / macOS)
2. Checks for: Git, Python, SCons, CMake, Ninja
3. Checks for C++ compiler (MSVC on Windows, GCC on Linux, Clang on macOS)
4. Clones `source-godot` (Godot 4.3-stable) if not present
5. Clones Aseprite thirdparty submodules if not present
6. Creates `.pmdot_cache/` directory with environment info

---

### `version` (alias: `-v`)

Displays version information for all components.

```bash
pmdot version
```

**Output example:**
```
=== PMDoT Engine Version Info ===
PMDoT Version:            1.1.0-custom
Godot Base Release:       4.3-stable
Aseprite Module:          pmdot_aseprite v1.0.0
Detected System OS:       WINDOWS (AMD64)
```

---

### `update` (alias: `-u`)

Pulls latest changes for PMDoT and all submodules.

```bash
pmdot update
```

**What it does:**
1. `git pull` on the PMDoT repository
2. `git submodule update --init --recursive` on source-godot
3. `git submodule update --init --recursive` on Aseprite thirdparty

---

### `doctor` (alias: `-d`)

Runs a full system diagnostic report.

```bash
pmdot doctor
```

**Output includes:**
- OS platform and version
- Python executable and version
- Paths to Git, SCons, CMake, Ninja
- Status of Godot source directory
- Status of PMDoT module
- Build segment cache status (which segments are cached)

---

## Build Commands

### `build` (alias: `-b`)

Builds the PMDoT Engine (compiled under **C++20**) by delegating to the deterministic Go build orchestrator **`tools/pmdot-build`**.

```bash
pmdot build                        # Incremental daily build (custom.py speed_trace /O2)
pmdot build -- --profile=daily     # Explicit daily profile (speed_trace, no debug symbols)
pmdot build -- --profile=dev       # Developer debug build (/Od / -O0, full debug symbols)
pmdot build -- --profile=release   # Production release build (speed, full LTO, SCU)
pmdot build --profile dev          # Alternative --profile <name> syntax
pmdot build --force                # Force full rebuild, ignore manifest cache
```

#### Deterministic Go Build Orchestrator (`tools/pmdot-build`)

`pmdot build` auto-compiles `tools/pmdot-build/main.go` if missing/stale and runs parallel goroutine SHA-256 scanning across **14 logical segments** in 3 dependency layers (tracking `.cpp`, `.c`, `.h`, `.hpp`, `.py`, `.inc`, and `.glsl` files). Results are persisted in `.pmdot_cache/go_build_manifest.json` and `.pmdot_cache/pmdot_build_state.json`.

**Build segments (14):**

| Layer | Segment | Directory | Description |
|:---|:---|:---|:---|
| Layer 1 | `godot_core` | `source-godot/core/` | Godot Engine Core (incl. `PMDoTStartupTrace`) |
| Layer 1 | `godot_thirdparty` | `source-godot/thirdparty/` | Third-Party Libraries |
| Layer 1 | `godot_scene` | `source-godot/scene/` | Scene System |
| Layer 1 | `godot_servers` | `source-godot/servers/` | Rendering, Physics, Audio Servers |
| Layer 1 | `godot_drivers` | `source-godot/drivers/` | GPU / Audio Drivers |
| Layer 1 | `godot_platform` | `source-godot/platform/` | Desktop Platform Code (`windows`, `linuxbsd`, `macos`) |
| Layer 1 | `godot_modules` | `source-godot/modules/` (excl. `pmdot_*`) | Godot Built-in Modules |
| Layer 2 | `pmdot_aseprite` | `source-godot/modules/pmdot_aseprite/` | PMDoT Aseprite & Runtime SIMD Module |
| Layer 2 | `pmdot_reactui` | `source-godot/modules/pmdot_reactui/` | PMDoT ReactUI Module (Roadmap) |
| Layer 2 | `pmdot_vscode` | `source-godot/modules/pmdot_vscode/` | PMDoT VS Code (Monaco) IDE Module |
| Layer 2 | `pmdot_workbench` | `source-godot/modules/pmdot_workbench/` | PMDoT Workbenches & Game QA Module |
| Layer 2 | `pmdot_devtools` | `source-godot/modules/pmdot_devtools/` | PMDoT Visual DevTools Module |
| Layer 3 | `godot_editor` | `source-godot/editor/` | Editor UI & Branding |
| Layer 3 | `godot_main` | `source-godot/main/` | Main Entry Point |

**Behavior:**
- **No changes & matching profile:** skips SCons immediately and verifies `GodotSharp` .NET assemblies.
- **Profile change or source delta:** invokes SCons with `custom.py` defaults + selected profile (`source-godot/profiles/<name>.py`).
- **`sccache` Direct Mode:** auto-detects `sccache`, enables `SCCACHE_DIRECT=true` (`30G` cache in `.pmdot_cache/sccache`), and prints cache hit/miss stats.
- **Auto `GodotSharp` Build:** automatically compiles C#/.NET `GodotSharp` assemblies after linking when missing.

#### Build Profiles (`source-godot/profiles/`)

| Profile | Optimization | Debug Symbols | LTO | SCU | Use Case |
|:---|:---|:---|:---|:---|:---|
| `daily` *(default)* | `speed_trace` (`/O2` / `-O2`) | `no` | `none` | `no` | Fast runtime + readable stack traces + fast incremental rebuilds |
| `dev` | `none` (`/Od` / `-O0`) | `yes` | `none` | `no` | Unoptimized C++ step-debugging |
| `release` | `speed` | `no` | `full` | `yes` | Maximum optimization production binary |

#### Flags

| Flag | Description |
|:---|:---|
| `--profile <name>` / `--profile=<name>` | Selects build profile: `daily`, `dev`, or `release`. |
| `--force` | Ignores the SHA-256 manifest cache and forces SCons to run. |
| `--scu` / `--ci` | Enables SCU unity compilation (`scu_build=yes scu_limit=8`). |
| `--scan-only` | Scans segments and prints changed status without invoking SCons. |
| `--verbose` / `-v` | Prints full SCons compiler command lines. |

#### Examples

```bash
# Standard incremental daily build
pmdot build

# Developer debug build with symbols
pmdot build -- --profile=dev

# Production release build with LTO and SCU
pmdot build -- --profile=release

# Force full rebuild
pmdot build --force

# Pass extra flags to SCons
pmdot build vsprops=yes
```

---

### `clean` (alias: `-c`)

Cleans all build caches and temporary files.

```bash
pmdot clean
```

**What it removes:**
- `.sconsign.dblite` / `.sconsign5.dblite` (SCons dependency database)
- `.sconf_temp/` (SCons configuration cache)
- `.pmdot_cache/go_build_manifest.json` & `.pmdot_cache/pmdot_build_state.json` (Go build segment manifest and state)
- `.pmdot_cache/sconsign/` (SConsign cache directory)

> **Note:** This does NOT remove compiled `.obj` or `.lib` files. For a truly clean rebuild, run `pmdot clean` followed by `pmdot build --force`.

---

## Project Commands

### `--project create`

Creates a new Godot project with a pre-configured folder structure, pixel art resolution preset, and automatic `project.godot` generation.

```bash
pmdot --project create <type> <px_preset> <arch_pattern> [--path <dir>]
pmdot --project create help    # Show detailed help
```

#### Parameters

| Parameter | Required | Description |
|:---|:---|:---|
| `type` | Yes | Game type: `2d`, `3d`, `2d-top`, `2d-plat` |
| `px_preset` | Yes | Pixel art resolution preset |
| `arch_pattern` | Yes | Folder architecture pattern |
| `--path <dir>` | No | Directory to create project in (default: current directory) |

#### Pixel Art Presets

All presets configure: Nearest texture filtering, `canvas_items` stretch mode, `keep` aspect ratio.

| Preset | Base Resolution | Window Override | Scale | Best For |
|:---|:---|:---|:---|:---|
| `px128` | 128×72 | 1280×720 | 10x | NES/Game Boy style |
| `px256` | 256×144 | 1280×720 | 5x | SNES/GBA style |
| `px320` | 320×180 | 1280×720 | 4x | Classic retro (recommended) |
| `px480` | 480×270 | 1440×810 | 3x | High-detail retro |
| `px640` | 640×360 | 1920×1080 | 3x | Modern pixel art |

#### Architecture Patterns

##### `mvc` — Model-View-Controller

```
project/
├── assets/sprites/{characters,environment,ui}/
├── assets/audio/{sfx,music}/
├── assets/fonts/
├── assets/shaders/
├── models/
├── views/{scenes,ui}/
├── controllers/
└── autoload/
```

##### `feature` — Feature-Based

```
project/
├── features/player/{scenes,scripts,sprites}/
├── features/enemy/{scenes,scripts,sprites}/
├── features/ui/{scenes,scripts,sprites}/
├── features/world/{scenes,scripts,tilesets}/
├── shared/assets/{audio,fonts,shaders}/
├── shared/scripts/
└── autoload/
```

##### `layer` — Layered Architecture

```
project/
├── presentation/{scenes,ui,sprites,shaders}/
├── domain/{entities,systems,events}/
├── data/{save,config,resources}/
├── assets/audio/{sfx,music}/
├── assets/fonts/
└── autoload/
```

##### `ecs` — Entity-Component-System

```
project/
├── entities/
├── components/{physics,rendering,input,ai,stats}/
├── systems/
├── resources/{sprites,audio,fonts,shaders}/
├── scenes/{levels,ui}/
└── autoload/
```

##### `minimal` — Minimal

```
project/
├── src/
├── assets/{sprites,audio,fonts}/
└── scenes/
```

##### `modular` — Modular

```
project/
├── modules/core/{scripts,scenes}/
├── modules/gameplay/{scripts,scenes}/
├── modules/ui/{scripts,scenes,themes}/
├── modules/audio/{scripts,resources}/
├── assets/{sprites,fonts,shaders}/
└── autoload/
```

##### `standard` — Standard (Godot Convention)

```
project/
├── scenes/{actors,levels,ui}/
├── scripts/{global,components,resources}/
├── assets/sprites/{characters,environment,ui}/
├── assets/audio/{sfx,music}/
├── assets/{fonts,shaders,themes}/
└── autoload/
```

#### Generated Files

Each `--project create` command generates:

| File | Description |
|:---|:---|
| `project.godot` | Godot project file with pixel art settings pre-configured |
| `default_env.tres` | Default environment resource |
| `.gitignore` | Git ignore rules for Godot projects |
| `.gdkeep` (in each folder) | Empty files so Git tracks empty directories |

#### Examples

```bash
# Create a 2D platformer with 320x180 resolution and MVC architecture
pmdot --project create 2d-plat px320 mvc

# Create in a specific directory
pmdot --project create 2d px640 feature --path D:\Projects\MyPixelGame

# Create a minimal prototype with ultra-retro resolution
pmdot --project create 2d px128 minimal

# Create a top-down game with ECS pattern
pmdot --project create 2d-top px256 ecs

# Show detailed help
pmdot --project create help
```

---

## Run & Benchmark Commands

### `run` (alias: `-r`)

Launches the compiled PMDoT Engine editor (forwards extra CLI arguments).

```bash
pmdot run
pmdot run --path D:\MyGame
```

**What it does:**
1. Looks for the compiled executable in `source-godot/bin/`
2. Platform-specific binary names:
   - Windows: `godot.windows.editor.x86_64.exe`
   - Linux: `godot.linuxbsd.editor.x86_64`
   - macOS: `godot.macos.editor.x86_64`
3. Launches with `--editor` flag

> **Note:** You must run `pmdot build` at least once before `pmdot run`.

---

### `bench` (alias: `-B`)

Displays startup phase timings and memory footprint from the latest `startup_trace.json` telemetry file generated by `PMDoTStartupTrace`.

```bash
pmdot bench
pmdot -B
```

**What it does:**
1. Searches PMDoT/Godot user data log directories for the most recent `startup_trace.json`.
2. Prints each recorded startup phase with delta duration (`ms`), cumulative elapsed time (`ms`), and RAM usage (`MB`).
3. Highlights bottlenecks so startup regressions can be diagnosed immediately.

> **Note:** Launch the editor at least once via `pmdot run` to generate `startup_trace.json`.

---

## Help

### `help` (alias: `-h`, `--help`)

Shows the command overview and usage examples.

```bash
pmdot help
```

---

## Troubleshooting

### Build fails with `_Mtx_init_in_situ` error (MSVC)

This occurs with MSVC toolset 14.44+ (Visual Studio 2022 17.14+). The fix (`_DISABLE_CONSTEXPR_MUTEX_CONSTRUCTOR`) is already applied in `platform/windows/detect.py`. If you still see this error:
1. Run `pmdot clean`
2. Run `pmdot build --force`

### Build says "up to date" but I changed a file

The segment manifest tracks `.cpp`, `.c`, `.h`, `.hpp`, `.py`, `.inc`, and `.glsl` files. If you changed a different file type (e.g., `.gdshader`, `.xml`, `.svg`), use:
```bash
pmdot build --force
```

### SCons not found

```bash
pip install scons
# or
pmdot install
```

### `--project create` won't overwrite existing project.godot

This is intentional. The scaffolding command will NOT overwrite an existing `project.godot`. Delete it manually first if you want to regenerate.

### Segment hash scan performance

`tools/pmdot-build` scans all 14 segments in parallel using Go goroutines and caches file modification timestamps + sizes alongside SHA-256 digests in `.pmdot_cache/go_build_manifest.json`. Use `--scan-only` to inspect detected segment changes without invoking SCons.

---

## Configuration Files

| File | Location | Description |
|:---|:---|:---|
| `cache.json` | `.pmdot_cache/cache.json` | OS/Python environment info |
| `go_build_manifest.json` | `.pmdot_cache/go_build_manifest.json` | Parallel SHA-256 file hashes for all 14 build segments |
| `pmdot_build_state.json` | `.pmdot_cache/pmdot_build_state.json` | Last build profile, duration, `sccache` status, and Layer 1 hashes |
| `sccache/` | `.pmdot_cache/sccache/` | Local compiler object cache (`SCCACHE_DIRECT=true`) |
