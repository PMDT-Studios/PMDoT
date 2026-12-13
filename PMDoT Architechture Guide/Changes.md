# Changes — PMDoT Modification Log

> Every structural modification to the repository (module removal, module addition, build system changes) **must** be recorded here, ordered from newest to oldest.
> Record schema: Date · ID · Status (`PLANNED` | `IN PROGRESS` | `COMPLETED` | `REVERTED`) · Affected files · Reason · Validation.

---

## 2026-12-12 · CHG-011 · C++20 Standard Upgrade & Runtime CPUID SIMD Dispatch · `COMPLETED`

**Reason:** Upgrade the PMDoT C++ compilation baseline to C++20 and replace compile-time-only SIMD assumptions with runtime CPUID + OS XCR0 detection so AVX2, SSE4.1, and SSSE3 routines execute safely across all x86_64 desktop CPUs, while fixing RGBA8 palette swap behavior and adding SIMD regression coverage.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Build Standard | ✅ | `source-godot/SConstruct`: Upgraded compiler flags to `/std:c++20` (`/Zc:__cplusplus`, `/Zc:char8_t-`) on MSVC and `-std=gnu++20` (`-fno-char8_t`) on GCC/Clang. |
| Runtime CPUID Dispatch | ✅ | `source-godot/modules/pmdot_aseprite/editor/pmdot_pixel_simd.h` & `pmdot_pixel_pipeline.cpp`: Added `PMDoTSIMDCaps` runtime CPUID + XCR0 (`_xgetbv`) capability detection for AVX2, SSE4.1, SSSE3, and SSE2 with scalar fallback. |
| Palette Swap Fix | ✅ | `pmdot_pixel_pipeline.cpp`: Fixed `process_image_palette_swap` RGBA8 color matching and channel handling. |
| Validation | ✅ | `source-godot/modules/pmdot_aseprite/tests/test_pmdot_simd.h`: Added unit tests covering CPUID capability flags, indexed expansion, BGRA->RGBA swizzle, alpha premultiplication, and RGBA8 palette swap. |

---

## 2026-12-12 · CHG-010 · Native Visual DevTools Module (`pmdot_devtools`) · `COMPLETED`

**Reason:** Provide native, zero-WebView C++ visual developer tools inside the editor Bottom Panel for multi-branch Git history inspection, live scene/signal/script topology visualization, and C#/C++ method control-flow analysis.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Module & Build | ✅ | Added `source-godot/modules/pmdot_devtools/` (`PMDoTDevToolsPlugin`) and registered it in `source-godot/custom.py` and `tools/pmdot-build/main.go`. |
| Git Graph | ✅ | `editor/git_graph_panel.cpp/.h` & `devtools_git_lanes.cpp/.h`: Implemented native topological multi-branch lane layout (`Git Graph` tab) with Conventional Commits composer (`feat`, `fix`, `refactor`, etc.). |
| Scene Node Graph | ✅ | `editor/scene_node_graph_panel.cpp/.h`: Implemented interactive `GraphEdit` (`Nós da Cena` tab) rendering node hierarchy, attached scripts, and persistent signal connection edges. |
| Code Flowchart | ✅ | `editor/code_flowchart_panel.cpp/.h` & `devtools_flowchart_parser.cpp/.h`: Implemented C#/C++ control-flow graph parser and interactive `GraphEdit` visualizer (`Fluxograma` tab) with jump-to-code support. |
| Validation | ✅ | `source-godot/modules/pmdot_devtools/tests/test_devtools.h`: Added unit tests for Git lane topology and C#/C++ flowchart parsing. |

---

## 2026-12-12 · CHG-009 · Workbenches Architecture, Live 2D Preview & Game QA Tab (`pmdot_workbench`) · `COMPLETED`

**Reason:** Reorganize the editor into four focused, keyboard-accessible Workbenches (`Cena`, `Code`, `Pixel`, `Game`) with adaptive 2D/3D visibility, dedicated dock layouts, cross-workbench `Live 2D` preview while coding, direct PNG open + hot-reload in Pixel, and a dedicated runtime QA workbench.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Module & Build | ✅ | Added `source-godot/modules/pmdot_workbench/` (`PMDoTWorkbenchPlugin`) and registered it in `source-godot/custom.py` and `tools/pmdot-build/main.go`. |
| Workbenches & Layouts | ✅ | `editor/workbench_manager_plugin.cpp/.h`: Implemented `Cena` (`Alt+1`) adaptive 2D/3D visibility, `Code` (`Alt+2`) full-width coding layout, `Pixel` (`Alt+3`) clean canvas layout, and `Game` (`Alt+4`) QA layout with per-workbench dock state persistence. |
| Live 2D Preview | ✅ | `editor/live_scene_preview_dock.cpp/.h`: Added `Live 2D` dock slot for inspecting the active 2D scene alongside the `Code` workbench. |
| Pixel PNG & Hot-Reload | ✅ | `pmdot_aseprite/editor/aseprite_workspace.cpp/.h`: Added `[Open PNG...]` to load existing PNG sprites and `[HOT-RELOAD]` sync on export to immediately reimport updated textures in active scenes. |
| Game QA Workbench | ✅ | `editor/game_workbench.cpp/.h`: Added `PMDoTGameWorkbench` with Play/Pause/Stop controls, pixel art resolution preset simulator (`px128`–`px640`), and live runtime telemetry cards. |
| Validation | ✅ | `source-godot/modules/pmdot_workbench/tests/test_workbench.h`: Added unit tests for workbench state transitions and preset metrics. |

---

## 2026-12-12 · CHG-008 · Official PMDT Studios Vector SVG Identity & Godot/AssetLib Purge · `COMPLETED`

**Reason:** Establish an authentic, cohesive PMDT Studios visual identity across splash screens, window icons, and editor workbenches using pure geometric vector SVGs, while removing user-facing legacy Godot branding/URLs and disabling the upstream AssetLib plugin (preserving MIT copyright attribution).

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| SVG Vector Pipeline | ✅ | `tools/branding/generate_branding.py`: Implemented Marching Squares + Ramer-Douglas-Peucker pure `<path>` SVG vectorization pipeline consuming `branding/source/Logo-PMDT.png` into `branding/generated/`. |
| Official SVG Assets | ✅ | `source-godot/editor/icons/`: Integrated `PMDoT.svg`, `PMDoTLogo.svg`, `PMDoTBrandMark.svg`, and custom Workbench/DevTools vector icons. |
| Splash & Windows ICO | ✅ | Configured `#07080B` zero-flash dark splash screen (`branding/generated/splash.png`) and multi-resolution Windows `.ico` (`16`–`256` px in `branding/generated/pmdot.ico`). |
| Branding & AssetLib Purge | ✅ | Disabled `AssetLibraryEditorPlugin` in editor initialization and purged user-facing Godot branding/URLs (`godotengine.org`) while retaining required upstream MIT copyright attribution. |

---

## 2026-12-12 · CHG-007 · Startup Performance, Build Profiles, Shader Cache Fix & Async WebView2/Aseprite · `COMPLETED`

**Reason:** Eliminate editor startup bottlenecks, slow daily rebuilds, Windows `MAX_PATH` shader cache failures, and UI thread stalls across `.NET` init, `pmdot_vscode` WebView2/Git I/O, and `pmdot_aseprite` undo/GPU uploads.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Startup Telemetry | ✅ | `source-godot/core/os/pmdot_startup_trace.h/.cpp` & `pmdot.py`: Added `PMDoTStartupTrace` phase profiling (`startup_trace.json`) and `pmdot bench` (`-B`) CLI report. |
| Go Build & Profiles | ✅ | `tools/pmdot-build/main.go`, `source-godot/custom.py`, `source-godot/profiles/{daily,dev,release}.py`: Replaced legacy build script with Go `pmdot-build` orchestrator (`sccache` direct mode, `--profile daily\|dev\|release` with `daily` `speed_trace` `/O2` default, and automatic `GodotSharp` `.NET` build). |
| Shader Cache Fix | ✅ | Fixed Windows `MAX_PATH` `ShaderRD` cache path truncation and recursive cache directory creation failures. |
| Non-Blocking .NET | ✅ | Made `.NET` / `mono` initialization non-blocking during editor startup. |
| Async WebView2 & I/O | ✅ | `pmdot_vscode`: Switched `VSCodeEditorDock` to lazy WebView2 initialization on first visibility, wired `ICoreWebView2_3::TrySuspend()` / `Resume()` on tab hide/show in `webview_windows.cpp`, and moved Git/FS I/O onto `WorkerThreadPool` via `vscode_async_helper.h`. |
| Aseprite Undo & Upload | ✅ | `pmdot_aseprite/editor/aseprite_workspace.cpp/.h`: Implemented 128 MiB Copy-On-Write (`MAX_UNDO_BYTES`, `MAX_UNDO_STEPS = 64`) delta undo and frame-coalesced GPU texture upload (`canvas_texture_dirty`). |

---

## 2026-11-15 · CHG-006 · Embedded VS Code (Monaco) Script IDE · `COMPLETED`

**Reason:** Replace legacy script editing with an embedded Monaco Editor IDE (`pmdot_vscode`) accelerated by native platform WebViews (WebView2 on Windows, POSIX WebKit fallback) with pre-warming (<16ms tab switch), LSP integration, DAP debugging, inline Error Lens diagnostics, 1Hz Performance CodeLens, and Git diff visualization.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Module & Build | ✅ | Added `source-godot/modules/pmdot_vscode` (with vendorized `monaco-editor` 0.57.0 and `WebView2` SDK) and registered `pmdot_vscode` segment in `pmdot.py`. |
| Editor Integration | ✅ | `source-godot/editor/editor_node.cpp`: Guarded `ScriptEditorPlugin` with `#ifndef MODULE_PMDOT_VSCODE_ENABLED`, replacing the legacy `"Script"` tab with the `"Code"` IDE tab. |
| Native WebView | ✅ | Implemented `WebViewBackend` for Windows (`WebView2`/Win32) and POSIX with pre-warmed dock initialization. |
| Monaco & IPC Bridge | ✅ | Implemented `VSCodeBridge` C++ <-> JS messaging for `open_script`, `save_script`, and dirty tracking. |
| Language & LSP | ✅ | Added `VSCodeLSPManager` and `EditorSettings` for C#, C++, Java, and Markdown. |
| DAP Debugger | ✅ | Added `VSCodeDAPClient` and breakpoint glyph margin decorations. |
| Error Lens | ✅ | Added `VSCodeDiagnosticHub` and debounced (150ms) inline diagnostic rendering. |
| Performance CodeLens | ✅ | Added `VSCodeCodeLensProfiler` (1Hz polling) displaying method CPU metrics. |
| Git Diff & Graph | ✅ | Added `VSCodeGitTracker`, Source Control view (stage/commit/diff), and interactive SVG Git Graph. |
| Remote, Docs & DevEx | ✅ | Added `VSCodeDevExHub` (live logs, C#/C++/Godot/Google search, `.tscn` Scene Node Graph, Todo Tree) and `VSCodeTestRunner` (Unit & Integration tests). |

---

## 2026-11-12 · CHG-005 · Added React support for building UI in Godot · `IN PROGRESS`

**Reason:** PMDoT introduces React as a declarative UI development layer, allowing developers to build and manage user interfaces using JSX/TSX instead of manually constructing UI nodes through code. By integrating QuickJS as JavaScript runtime and implementing a custom React Renderer, React components are converting into native C++ Ui Tree managed by PMDoT.   
  
**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| React Base Components | ✅ | Implemented five foundational React components: `Text`, `Image`, `View`, `CustomShader`, and `Scroll`. |
| C++ Core Structure | ✅ | Created the foundational C++ source files for the UI system. |
| Third-Party Dependencies | ✅ | Integrated esbuild for TSX bundling, QuickJS as the JavaScript runtime, and React with React Reconciler. |
| Custom React Renderer | ⏳ | Implement a custom React Renderer and establish communication with the native C++ layer. |
| Native UI Tree Implementation | ⏳ | Implement the C++ logic responsible for creating and managing the native UI tree. |
| Godot Rendering Integration | ⏳ | Integrate the UI tree with Godot's `TextServer` and `RenderingServer` APIs. |

---

## 2026-11-07 · CHG-004 · Complete Removal of Mobile (Android, iOS) & Web Platforms · `COMPLETED`

**Reason:** PMDoT is strictly a desktop-oriented game engine optimized for high-performance Pixel Art development. Mobile targets (Android, iOS) and Web (HTML5/WebAssembly) added extreme maintenance overhead, thousands of platform files, external toolchain dependencies (Gradle, NDK, Xcode, Emscripten), and complex preprocessor branches across core and rendering drivers. Their elimination dramatically reduces codebase surface area, cuts compilation time, and simplifies reviewer cognitive load.

**Execution Scope (by Subsystem):**

| Subsystem | Status | Modification |
|---|---|---|
| Platform Purge | ✅ | Deleted `source-godot/platform/android/` (Java/Gradle wrappers, JNI bindings, OpenSL audio, export plugin, permissions, ~5,000 files). |
| Platform Purge | ✅ | Deleted `source-godot/platform/ios/` (Xcode project templates, CocoaTouch display server, CoreAudio driver, export plugin, codesigning scripts). |
| Platform Purge | ✅ | Deleted `source-godot/platform/web/` (Emscripten helpers, JS runtime libraries, AudioWorklet, WebGL2 glue, HTTP server, ~22,000 lines). |
| Modules Purge | ✅ | Deleted `source-godot/modules/webxr/` (WebXR OpenXR translation layer). Cleaned `openxr` Android extension references. |
| Core Preprocessors | ✅ | Purged `ANDROID_ENABLED`, `IOS_ENABLED`, and `WEB_ENABLED` across `core/`, `drivers/gles3/`, `servers/`, `modules/mono/`, `modules/websocket/`. |
| Project Creation | ✅ | `source-godot/editor/project_manager/project_dialog.cpp`: Removed the "Mobile" renderer checkbox option. Renderers for new projects are strictly desktop (**Forward+** and **Compatibility**). Cleaned descriptions to remove references to mobile and web platforms. |
| Editor Settings | ✅ | `editor_settings.cpp`: Enum `project_manager/default_renderer` narrowed to `"forward_plus,gl_compatibility"`. Removed `web_macos` and `web_ios` shortcut hacks. |
| Editor UI & Restarts | ✅ | `editor_node.cpp`: Purged restart dialog strings and tooltips referencing mobile/web platforms. Stripped `.mobile` override synchronization. |
| Debugger & DAP | ✅ | `editor/debugger/debug_adapter/debug_adapter_parser.cpp`: Generic export platform lookup, removing hardcoded Android and Web special casing. Cleaned tooltips in `debugger_editor_plugin.cpp`. |
| GDExtension Export | ✅ | `editor/plugins/gdextension_export_plugin.h`: Removed Android `.aar` plugin checks, `wasm32` arch tag, and iOS `.xcframework` dynamic linker wrappers. |
| ProjectSettings & Main | ✅ | `main/main.cpp`: Removed `--install-android-build-template`, `rendering/renderer/rendering_method.mobile`, `rendering_method.web`, `driver.android`, `driver.ios`, `driver.web`, `display/window/ios/*`, and `input_devices/pointing/android/*`. |
| ProjectSettings Core | ✅ | `core/config/project_settings.cpp`: Removed `default_playback_type.web` and `audio/general/ios/*`. Added C#, C++, Java, Markdown to default script search extensions. |
| SCons Build Tools | ✅ | `SConstruct`, `methods.py`, `core/SCsub`: Cleaned platform tool detection for android/web, darwin SDK paths, and removed obsolete `iphone` and `javascript` aliases. |
| Metadata & CI | ✅ | Purged mobile and web workflows from CI (`.github/workflows/`), updated `.github/CODEOWNERS`, and refreshed READMEs. |

---

## 2026-11-07 · CHG-003 · Multi-Language Script Creation Defaults (C#, C++, Java, Markdown) · `COMPLETED`

**Reason:** Following the removal of GDScript (CHG-002), script authoring in the PMDoT editor must provide seamless out-of-the-box workflows for C# and C++ (GDExtension), early template scaffolding for roadmap-targeted Java, and project notes via Markdown, without requiring any legacy `.gd` language definitions.

**Execution Scope:**

| Subsystem | Status | Modification |
|---|---|---|
| Script Create Dialog | ✅ | `editor/script_create_dialog.cpp`: Added C#, C++, Java, and Markdown as default selectable language options in `language_menu`. |
| Language Templates | ✅ | Built-in standard class boilerplate provided for C# (`Godot.Node`), C++ (`godot::Node`), Java (with development/roadmap warning banner), and Markdown (`.md` notes). |
| Editor Docks | ✅ | `scene_tree_dock.cpp` & `filesystem_dock.cpp`: Removed gating checks that required registered script language count > 0 to allow script creation. |
| Script File Extensions | ✅ | Proper casing and file extension generation: `.cs` (PascalCase), `.cpp` (snake_case), `.java` (PascalCase), `.md` (snake_case). |

---

## 2026-11-06 · CHG-002 · Complete Removal of GDScript & JSON-RPC · `COMPLETED`

**Reason:** GDScript is no longer used for game development within PMDoT. The repository runtime is focused on **C#** and **C++ (GDExtension and native modules)**, with future roadmap planning for **Java**. The removal wiped 1,343 versioned GDScript files and 9 JSON-RPC files (~71 MB on disk), eliminating heavy parser/compiler overhead and significantly reducing engine compilation time.

**Execution Scope (by Phase):**

| Phase | Status | Modification |
|---|---|---|
| F0 | ✅ | Baseline: verification of work branch `GDSCRIPT-KILLING`. |
| F1 | ✅ | `pmdot.py` & `build_pmdot.py`: added compilation flags `module_gdscript_enabled=no` and `module_jsonrpc_enabled=no`. |
| F2 | ✅ | Deleted `source-godot/modules/gdscript/` (1,343 versioned files + compiled object artifacts). |
| F2 | ✅ | Deleted `source-godot/modules/jsonrpc/` (direct dependency used solely by GDScript LSP). |
| F2 | ✅ | Deleted `misc/dist/document_icons/gdscript*.svg` and `misc/dist/macos_tools.app/Contents/Resources/GDScript.icns`. |
| F2 | ✅ | `scu_builders.py` (lines 327–329 removed); `.github/CODEOWNERS` (lines 119–120 removed); `.gd` MIME types removed from Linux XML and macOS plists. |
| F3 | ✅ | `main/main.cpp`: cleaned all `#ifdef MODULE_GDSCRIPT_ENABLED` blocks (LSP, `--lsp-port`, `--gdscript-docs`, `get_files_with_extension`). |
| F3 | ✅ | `editor/editor_help.cpp/.h` & `editor/editor_node.cpp`: stripped `LANGUAGE_GDSCRIPT` enum and GDScript headers, retaining C# (`MODULE_MONO_ENABLED`). |
| F3 | ✅ | `editor/code_editor.cpp`: clean fallback for string and editor theme colors (removed obsolete calls to `text_editor/theme/highlighting/gdscript/*`). |
| F3 | ✅ | `editor/plugins/script_text_editor.cpp`: safe fallback lookup for `debug/gdscript/warnings/enable` via `ProjectSettings::get_setting()`. |
| F4 | ✅ | `tests/core/config/test_project_settings.h`: decoupled static dependency on `"GDScript Integration Test Suite"` by assigning dynamically during runtime tests. |
| F4 | ✅ | `doc/classes/ProjectSettings.xml`: deleted 50+ orphaned documentation nodes under `<member name="debug/gdscript/*">`. |
| F5 | ✅ | SCons and codebase validation (SConscript parsing passes cleanly without orphaned module references). |

**Retained Components (Preserved for Compatibility):**
- `TextServer::STRUCTURED_TEXT_GDSCRIPT` (public enum API exposed across GDExtension bindings).
- Example `[gdscript]` doc tags within internal engine documentation XMLs.
- `project_converter_3_to_4` and generic script architecture bindings (`ScriptServer`/`ScriptLanguage`) required by C# and GDExtension.

**Decisions and Target Runtimes:**
- Currently supported gameplay languages: **C#** and **C++**.
- Future roadmap: **Java** support.
- `modules/jsonrpc`: Cleaned up along with GDScript.

---

## 2026-11-06 · CHG-001 · Creation of the *PMDoT Architechture Guide* · `COMPLETED`

**Created Files:**
- `PMDoT Architechture Guide/Changes.md`
- `PMDoT Architechture Guide/Folders Path creation guide.md`
- `PMDoT Architechture Guide/Test guide.md`
- `PMDoT Architechture Guide/Architecture.md`
- `PMDoT Architechture Guide/Modules.md`

**Reason:** Centralize architectural specifications, module inventories, testing standards, and historical modifications into an authoritative guide.
**Note:** `architecture-guidelines/` (Aseprite SIMD and CLI reference) remains active and is cross-referenced from this guide.
