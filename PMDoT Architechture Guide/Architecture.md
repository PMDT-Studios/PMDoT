# Architecture — PMDoT Engine

PMDoT is a specialized fork of **Godot Engine 4.3-stable**, maintained by **PMDT Studios** for high-performance Pixel Art game development and compiled under the **C++20** standard (`/std:c++20` on MSVC, `-std=gnu++20` on GCC/Clang).

> Documented state: **Current** (post-CHG-002 through CHG-011: GDScript purged, Mobile/Web purged, C++20 core, Go `tools/pmdot-build` orchestrator, official PMDT Studios SVG identity, 4 Workbenches + `Live 2D` + `Game` QA, native `pmdot_devtools`, async `pmdot_vscode`, and runtime CPUID SIMD `pmdot_aseprite`).

---

## 1. High-Level Repository Architecture

```mermaid
flowchart TD
    subgraph Root["d:/PMDoT (Root)"]
        CLI["pmdot.py + pmdot / pmdot.bat / pmdot.ps1"]
        GoBuild["tools/pmdot-build/ (Go SHA-256 orchestrator)"]
        Branding["branding/ + tools/branding/generate_branding.py"]
        Docker["Dockerfile / docker-compose.yml"]
        Guide["PMDoT Architechture Guide/"]
        OldGuide["architecture-guidelines/"]
        Cache[".pmdot_cache/ (go_build_manifest.json, pmdot_build_state.json, sccache/)"]
    end
    subgraph Engine["source-godot/ (Godot 4.3 fork · C++20)"]
        Core["core/ (incl. PMDoTStartupTrace)"]
        Scene["scene/"]
        Servers["servers/"]
        Editor["editor/"]
        Main["main/"]
        Drivers["drivers/"]
        Platform["platform/ (windows, linuxbsd, macos)"]
        Modules["modules/"]
        Profiles["profiles/ (daily.py, dev.py, release.py) + custom.py"]
        Tests["tests/"]
        Third["thirdparty/"]
    end
    CLI -->|"delegates build"| GoBuild
    GoBuild -->|"scons + sccache + GodotSharp"| Engine
    GoBuild --> Cache
    Branding -->|"SVG paths, #07080B splash, .ico"| Editor
    Modules --> PMDoTMods["pmdot_aseprite · pmdot_vscode · pmdot_workbench · pmdot_devtools (+ pmdot_reactui roadmap)"]
```

| Path | Responsibility |
|---|---|
| `pmdot.py` | Unified CLI: `install`, `version`, `update`, `build` (delegated to `tools/pmdot-build`), `run`, `bench` (`-B`), `doctor`, `clean`, `--project create` |
| `tools/pmdot-build/` | Deterministic Go build orchestrator (`main.go`, `pmdot-build.exe`), parallel 14-segment SHA-256 scanner, `sccache` integration, build profiles, and `GodotSharp` .NET assembly compiler |
| `pmdot`, `pmdot.bat`, `pmdot.ps1` | CLI platform wrappers for Linux, macOS, and Windows |
| `branding/` & `tools/branding/generate_branding.py` | Official PMDT Studios branding source & Marching Squares pure `<path>` SVG/ICO/splash generator |
| `.pmdot_cache/` | Build manifest (`go_build_manifest.json`), build state (`pmdot_build_state.json`), and `sccache/` storage (git-ignored) |
| `architecture-guidelines/` | Low-level technical guidelines for Aseprite/SIMD, VS Code IDE, and CLI reference |
| `PMDoT Architechture Guide/` | Core architectural guide: Architecture, Modules, Path Guidelines, Testing, and Changes |
| `source-godot/` | Engine codebase (Godot 4.3 fork targeting Windows, Linux, macOS; compiled as C++20) |

---

## 2. Supported Target Platforms & Runtimes

PMDoT is exclusively engineered for desktop workstations and desktop game distribution:

| Platform | Status | Architecture | Notes |
|---|---|---|---|
| **Windows** | ✅ Active | x86_64, ARM64 | MSVC / clang-cl (`/std:c++20`), DirectX 12 / Vulkan / OpenGL 3.3 |
| **Linux / BSD** | ✅ Active | x86_64, ARM64 | GCC / Clang (`-std=gnu++20`), mold/lld, X11 / Wayland, Vulkan / OpenGL 3.3 |
| **macOS** | ✅ Active | x86_64, Apple Silicon (arm64) | Apple Clang (`-std=gnu++20`), MoltenVK / OpenGL 3.3 |
| **Android** | 🗑️ Purged | — | Removed completely (platform code, templates, gradle, JNI, OpenXR extension) |
| **iOS** | 🗑️ Purged | — | Removed completely (platform code, Xcode templates, codesign bundles, .NET AOT) |
| **Web (HTML5 / Wasm)** | 🗑️ Purged | — | Removed completely (platform code, Emscripten helpers, WebXR module, JS libraries) |

---

## 3. Deterministic Go Build System (`tools/pmdot-build`) & Profiles

`pmdot build` delegates orchestration to the compiled Go binary `tools/pmdot-build` (auto-built from `main.go` when missing or stale). It scans `source-godot` across **14 independent segments** in 3 dependency layers using parallel goroutines and hardware-accelerated SHA-256 content hashing over `.cpp`, `.c`, `.h`, `.hpp`, `.py`, `.inc`, and `.glsl` files:

- **Layer 1 (Engine Base):** `godot_core` · `godot_thirdparty` · `godot_scene` · `godot_servers` · `godot_drivers` · `godot_platform` · `godot_modules` (excluding `pmdot_*`)
- **Layer 2 (PMDoT Custom Modules):** `pmdot_aseprite` · `pmdot_reactui` · `pmdot_vscode` · `pmdot_workbench` · `pmdot_devtools`
- **Layer 3 (Editor & Entry):** `godot_editor` · `godot_main`

Key orchestrator capabilities:
- **`sccache` Direct Mode**: Auto-detects `sccache`, configures `SCCACHE_DIRECT=true` (`30G` cache in `.pmdot_cache/sccache`), and reports hit/miss statistics.
- **Build Profiles (`source-godot/custom.py` & `source-godot/profiles/`)**:
  - `daily` (default in `custom.py`, or `-- --profile=daily`): `optimize="speed_trace"` (`/O2` / `-O2`), `debug_symbols="no"`, `lto="none"`, `scu_build="no"` — fast runtime with readable stack traces and fast incremental rebuilds.
  - `dev` (`-- --profile=dev`): `optimize="none"`, `debug_symbols="yes"`, `lto="none"` — unoptimized C++ step-debugging build.
  - `release` (`-- --profile=release`): `optimize="speed"`, `debug_symbols="no"`, `lto="full"`, `production="yes"`, `scu_build="yes"` — maximum optimization production build.
- **Auto `GodotSharp` Compilation**: Automatically ensures C#/.NET `GodotSharp` API assemblies are compiled after the editor binary finishes linking.
- **C++20 Compilation Standard**: Enforced globally in `source-godot/SConstruct` (`/std:c++20` on Windows MSVC; `-std=gnu++20` on GCC/Clang).
- **Startup Telemetry**: `PMDoTStartupTrace` (`core/os/pmdot_startup_trace.h/.cpp`) writes `startup_trace.json`, inspected via `pmdot bench` (`-B`).

Default `custom.py` module configuration:
```python
custom_modules = "modules/pmdot_aseprite,modules/pmdot_vscode,modules/pmdot_workbench,modules/pmdot_devtools"
```

---

## 4. Editor Workbenches, DevTools & Official Branding

### Workbenches (`pmdot_workbench`)
The PMDoT Editor is organized around 4 dedicated Workbenches with saved per-workbench dock layouts:

| Workbench | Shortcut | Purpose |
|---|---|---|
| **Cena** | `Alt+1` | Adaptive 2D/3D scene authoring (automatically switches 2D/3D context visibility) |
| **Code** | `Alt+2` | Full-width embedded Monaco IDE (`pmdot_vscode`) paired with the `Live 2D` cross-workbench preview dock |
| **Pixel** | `Alt+3` | Clean `pmdot_aseprite` Pixel Art canvas with `[Open PNG...]` and instant `[HOT-RELOAD]` scene sync |
| **Game** | `Alt+4` | Runtime QA workbench with Play/Pause/Stop, pixel art resolution simulator (`px128`–`px640`), and live telemetry |

### Native Visual DevTools (`pmdot_devtools`)
Mounted in the editor Bottom Panel using native Godot controls and `GraphEdit` (zero WebView overhead):
- **Git Graph**: Topological multi-branch lane layout + Conventional Commits composer.
- **Nós da Cena** (`Scene Node Graph`): Interactive `GraphEdit` mapping scene hierarchy, attached scripts, and persistent signal edges.
- **Fluxograma** (`Code Flowchart`): C#/C++ control-flow parser and interactive `GraphEdit` visualizer with jump-to-code navigation.

### PMDT Studios Vector SVG Branding Pipeline
`tools/branding/generate_branding.py` processes `branding/source/Logo-PMDT.png` via Marching Squares + Ramer-Douglas-Peucker simplification into pure geometric `<path>` SVGs, a `#07080B` zero-flash `splash.png`, and a multi-resolution Windows `.ico` (`16`–`256` px). Editor icons reside under `source-godot/editor/icons/` (`PMDoT.svg`, `PMDoTLogo.svg`, `PMDoTBrandMark.svg`, and Workbench/DevTools icons). User-facing Godot branding/URLs and `AssetLibraryEditorPlugin` have been removed/disabled while retaining upstream MIT copyright attribution.

---

## 5. Scripting and Gameplay Runtime Layer

```mermaid
flowchart LR
    SS["ScriptServer / ScriptLanguage (core)"]
    CS["CSharpLanguage (modules/mono)"]
    GDE["GDExtension (core/extension)"]
    CPP["Native C++ Modules (pmdot_*)"]
    SS --> CS
    SS --> GDE
    CPP --> SS
```

| State | Supported Gameplay Languages |
|---|---|
| Target / Current | **C# (`mono` module / .NET)** and **C++ (GDExtension & Native Engine Modules)**. Script creation dialog natively supports **C#**, **C++**, **Java** (roadmap notice), and **Markdown**. |
| Planned / Roadmap | Native **Java** language and runtime support. |
| Legacy (Removed) | GDScript (`modules/gdscript`) and JSON-RPC (`modules/jsonrpc`) have been completely decoupled and removed. |

The core script abstraction layer (`core/object/script_language*`, `ScriptServer`, `core/extension/`) remains in place to serve C# and GDExtension bindings. The `ScriptCreateDialog` and editor docks provide default authoring for C#, C++, Java, and Markdown without requiring GDScript module presence.

---

## 6. Renderer & Project Creation Architecture

PMDoT standardizes on two desktop rendering backends:
1. **Forward+** (`forward_plus`): High-end desktop renderer leveraging the Vulkan RenderingDevice.
2. **Compatibility** (`gl_compatibility`): Lightweight OpenGL 3.3/GLES3 renderer optimal for 2D pixel art and legacy GPUs.

Legacy Godot "Mobile" rendering checkboxes and `.mobile` / `.web` project setting overrides have been completely removed from project scaffolding and the editor UI.

---

## 7. Module Initialization Lifecycle

1. `modules/SCsub` scans `config.py` in every module (`can_build`, `configure`) and dynamically generates `modules_enabled.gen.h` with `MODULE_<NAME>_ENABLED` preprocessor macros.
2. `register_module_types.gen.cpp` executes `initialize_<module>_module(level)` for each lifecycle phase (`CORE`, `SERVERS`, `SCENE`, `EDITOR`).
3. External code depending on any module must be guarded with `#ifdef MODULE_<NAME>_ENABLED`.

---

## 8. Aseprite & Runtime CPUID SIMD Pixel Art Pipeline
For low-level runtime CPUID SIMD dispatch (`PMDoTSIMDCaps`, AVX2/SSE4.1/SSSE3/SSE2), 128 MiB Copy-On-Write delta undo, frame-coalesced GPU upload, `[Open PNG...]` + `[HOT-RELOAD]` sync, and `PMDoTPixelArtPresets`, refer to `architecture-guidelines/aseprite_architecture_guide.md`.

---

## 9. Architectural Rules
- All new PMDoT features must reside in dedicated custom modules under `source-godot/modules/pmdot_<name>/`. Avoid direct modifications to upstream Godot directories (`core/`, `scene/`, `editor/`).
- Any unavoidable modification to upstream Godot files must be recorded in `Changes.md` with exact file paths and reasoning.
- Inter-module dependencies must be declared in `config.py` using `env.module_add_dependencies()`.
- Module deprecation and removal must follow the standard decoupling and verification lifecycle (flag disablement, source tree cleanup, macro scrubbing, and test suite adjustment).
- PMDoT remains strictly desktop-focused. Never re-introduce mobile or web dependencies, export platforms, or build chains.
