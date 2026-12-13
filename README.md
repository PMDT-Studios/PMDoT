# PMDoT Engine

**PMDoT Engine** is the official custom fork/build of the Godot Engine (Godot 4.3-stable, compiled under **C++20**) developed by **PMDT Studios**, tailored and optimized for high-performance Pixel Art game development.

---

## Features and Main Modifications

### 1. Dedicated Workbenches (`pmdot_workbench`) & Live 2D Preview
- **4 Focused Workbenches** with independent persisted dock layouts:
  - **`Cena` (`Alt+1`)**: Adaptive 2D/3D scene authoring that dynamically switches 2D/3D tool visibility.
  - **`Code` (`Alt+2`)**: Full-width embedded Monaco IDE paired with the **`Live 2D`** dock to inspect your active 2D scene while coding.
  - **`Pixel` (`Alt+3`)**: Clean embedded Aseprite pixel canvas with **`[Open PNG...]`** and instant **`[HOT-RELOAD]`** scene reimport.
  - **`Game` (`Alt+4`)**: Dedicated QA workbench with Play/Pause/Stop controls, pixel art resolution simulator (`px128`–`px640`), and live runtime telemetry.

### 2. Native Visual DevTools (`pmdot_devtools`)
Mounted in the editor Bottom Panel using native Godot controls and `GraphEdit`:
- **`Git Graph`**: Topological multi-branch lane graph with a built-in Conventional Commits composer (`feat`, `fix`, `refactor`, etc.).
- **`Nós da Cena` (Scene Node Graph)**: Interactive `GraphEdit` displaying live scene hierarchy, attached scripts, and persistent signal connection edges.
- **`Fluxograma` (Code Flowchart)**: C#/C++ control-flow parser and interactive `GraphEdit` visualizer with direct jump-to-code support.

### 3. Embedded VS Code / Monaco IDE (`pmdot_vscode`)
- **Lazy WebView2 + Memory Suspension**: Defers WebView initialization until first visibility and invokes `TrySuspend()`/`Resume()` on Windows when hidden.
- **Async `WorkerThreadPool` I/O**: Executes Git and filesystem operations off the main editor thread.
- **Full DevEx Stack**: C#/C++/Java LSP, DAP breakpoints & stepping, debounced Error Lens, and 1 Hz Performance CodeLens.

### 4. Embedded Aseprite Workspace & Runtime CPUID SIMD Pipeline (`pmdot_aseprite`)
- **Drawing & Hot-Reload**: Pencil, Eraser, Bucket Fill, Color Picker, `[Open PNG...]` sprite editing, and `[HOT-RELOAD]` export to `res://assets/sprites/`.
- **128 MiB Copy-On-Write Undo & Coalesced GPU Upload**: Delta snapshot undo (`64` steps / `128 MiB`) and frame-coalesced `ImageTexture` updates.
- **Runtime CPUID + XCR0 SIMD Dispatch (`PMDoTSIMDCaps`)**: Safely dispatches AVX2, SSE4.1, SSSE3, SSE2, or exact scalar routines for indexed palette expansion, BGRA->RGBA swizzle, alpha premultiplication, and RGBA8 palette swaps.

### 5. Official PMDT Studios Identity & Clean Desktop Core
- **Marching Squares SVG Branding**: Pure `<path>` vector logos/icons (`branding/` + `tools/branding/generate_branding.py`), `#07080B` zero-flash splash screen, and multi-resolution `.ico`.
- **Purged Legacy Bloat**: Upstream `AssetLibraryEditorPlugin` and user-facing Godot branding/URLs removed (MIT copyright attribution preserved); Mobile (Android/iOS), Web, and GDScript completely removed.
- **C++20 Core & Fast Startup**: Compiled with `/std:c++20` / `-std=gnu++20`, Windows `MAX_PATH` `ShaderRD` cache fix, non-blocking `.NET` init, and `PMDoTStartupTrace` (`pmdot bench`).

### 6. Project Scaffolding (`--project create`)
Create production-ready projects from the terminal with pixel art presets and architecture patterns:

```bash
.\pmdot --project create 2d px320 mvc
.\pmdot --project create 2d-plat px640 feature --path D:\MyGame
```

- **5 Pixel Art Resolution Presets** with automatic upscaling (`Nearest` filter, `canvas_items` stretch, `keep` aspect):

  | Preset | Base Resolution | Window Override | Scale |
  |:---|:---|:---|:---|
  | `px128` | 128×72 | 1280×720 | 10x |
  | `px256` | 256×144 | 1280×720 | 5x |
  | `px320` | 320×180 | 1280×720 | 4x |
  | `px480` | 480×270 | 1440×810 | 3x |
  | `px640` | 640×360 | 1920×1080 | 3x |

- **7 Architecture Patterns** for folder structure:

  | Pattern | Description |
  |:---|:---|
  | `mvc` | Model-View-Controller separation |
  | `feature` | Feature-based (player/, enemy/, ui/) |
  | `layer` | Layered (presentation/, domain/, data/) |
  | `ecs` | Entity-Component-System |
  | `minimal` | Minimal for prototypes and game jams |
  | `modular` | Independent reusable modules |
  | `standard` | Standard Godot community convention |

### 7. Deterministic Go Build Orchestrator & Profiles (`tools/pmdot-build`)
The CLI delegates builds to the Go `tools/pmdot-build` orchestrator, which scans **14 source segments** in parallel using SHA-256 hashes, enables `sccache` direct mode, selects build profiles, and compiles `GodotSharp` .NET assemblies automatically:

```bash
.\pmdot build                      # Daily incremental build (speed_trace /O2, default)
.\pmdot build -- --profile=dev     # Debug build (/Od / -O0 + full debug symbols)
.\pmdot build -- --profile=release # Production build (speed, full LTO, SCU unity)
.\pmdot build --force              # Force full rebuild
.\pmdot bench                      # Inspect startup phase timings (startup_trace.json)
```

### 8. Desktop-Only Target Architecture & Multi-Language Scripting
- **Dedicated Desktop Focus**: Exclusively targets **Windows**, **Linux**, and **macOS** (**Forward+** Vulkan and **Compatibility** OpenGL 3.3/GLES3 renderers).
- **Modern Scripting Runtimes**: Primary gameplay languages are **C#** (`mono` / .NET) and **C++** (GDExtension & native modules), with **Markdown** for project notes and **Java** planned on the roadmap (`pmdot_reactui` is also retained in-tree on the roadmap).

---

## PMDoT CLI Tool (`pmdot`)

The project includes an all-in-one cross-platform management utility supporting **Windows**, **Linux**, and **macOS**.

```bash
# Windows
.\pmdot.bat <command>

# Linux / macOS
./pmdot <command>
```

### CLI Command Reference

| Command | Short Flag | Description |
| :--- | :--- | :--- |
| `pmdot install` | `pmdot -i` | Verifies and installs all system dependencies and initializes submodules. |
| `pmdot version` | `pmdot -v` | Displays release version info for PMDoT, Godot, and Aseprite module. |
| `pmdot update` | `pmdot -u` | Updates PMDoT codebase and all submodules. |
| `pmdot build` | `pmdot -b` | Runs Go `tools/pmdot-build` (14-segment SHA-256 + `sccache` + `GodotSharp`). |
| `pmdot build -- --profile=dev` | | Builds with unoptimized debug symbols (`daily`, `dev`, or `release`). |
| `pmdot build --force` | | Forces a full rebuild ignoring manifest cache. |
| `pmdot run` | `pmdot -r` | Launches the compiled PMDoT Engine editor. |
| `pmdot bench` | `pmdot -B` | Displays startup phase timings from latest `startup_trace.json`. |
| `pmdot doctor` | `pmdot -d` | Runs diagnostic report on tools, SDKs, and build cache. |
| `pmdot clean` | `pmdot -c` | Cleans build caches (SCons + segment caches). |
| `pmdot --project create` | | Creates a new project with pixel art & architecture scaffolding. |
| `pmdot help` | `pmdot -h` | Shows help message. |

>  For complete documentation of all commands, parameters, and examples, see [`architecture-guidelines/cli_reference.md`](architecture-guidelines/cli_reference.md).

---

## Docker Container Support

You can build PMDoT Engine inside an isolated reproducible Linux container using Docker:

```bash
# Build and run container build
docker compose run pmdot-builder
```

Or build using Docker directly:
```bash
docker build -t pmdot-engine .
```

---

## Architecture Guidelines

For complete technical details regarding Aseprite integration, the runtime CPUID SIMD pipeline, the embedded Monaco IDE, and the CLI, refer to the [`architecture-guidelines/`](architecture-guidelines/) directory and [`PMDoT Architechture Guide/`](PMDoT%20Architechture%20Guide/).

- [Aseprite Architecture Guide](architecture-guidelines/aseprite_architecture_guide.md) — Runtime CPUID SIMD pipeline, COW undo, hot-reload, module lifecycle
- [VS Code IDE Architecture Guide](architecture-guidelines/vscode_ide_architecture_guide.md) — Lazy WebView2 + `TrySuspend`, async `WorkerThreadPool`, IPC protocol
- [CLI Reference](architecture-guidelines/cli_reference.md) — Full CLI command documentation, build profiles, and `pmdot bench`
