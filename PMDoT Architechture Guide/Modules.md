# Modules — Module Inventory (`source-godot/modules/`)

Status Key: ✅ Active · 🟣 Custom PMDoT · ⛔ Disabled · 🗑️ Purged / Removed (CHG-002)

---

## 1. PMDoT Modules

| Module | Status | Description | Key Files |
|---|---|---|---|
| `pmdot_aseprite` | 🟣 ✅ | Embedded Pixel Art workspace, `[Open PNG...]` & `[HOT-RELOAD]` live-reimport, 128 MiB COW delta undo, frame-coalesced GPU upload, runtime CPUID AVX2/SSE4.1/SSSE3 SIMD pipeline, and Pixel Art presets | `register_types.cpp`, `pmdot_pixel_pipeline.cpp/.h`, `editor/pmdot_pixel_simd.h`, `editor/aseprite_workspace.cpp/.h`, `editor/pixel_art_presets.cpp/.h`, `tests/test_pmdot_simd.h` |
| `pmdot_reactui` | 🟣 ⛔ | Retained in main repository tree as declarative React/QuickJS UI module architecture (Roadmap) | `register_types.cpp`, `src/js_bindings.cpp/.h`, `src/react_ui.cpp/.h`, `src/js_runtime.cpp/.h` |
| `pmdot_vscode` | 🟣 ✅ | Embedded Monaco IDE with lazy WebView2 + `TrySuspend`/`Resume`, async `WorkerThreadPool` Git/FS bridge, topological Git Graph, Conventional Commits, LSP/DAP/Error Lens, and 1 Hz CodeLens | `register_types.cpp`, `editor/vscode_editor_dock.cpp/.h`, `editor/vscode_bridge.cpp/.h`, `editor/vscode_async_helper.h`, `editor/platform/webview_windows.cpp`, `thirdparty/monaco-editor` |
| `pmdot_workbench` | 🟣 ✅ | Workbenches manager (`Cena`, `Code`, `Pixel`, `Game`), adaptive 2D/3D visibility, per-workbench dock layouts, `Live 2D` cross-workbench preview, and `Game` QA/telemetry workbench | `register_types.cpp`, `editor/workbench_manager_plugin.cpp/.h`, `editor/live_scene_preview_dock.cpp/.h`, `editor/game_workbench.cpp/.h`, `tests/test_workbench.h` |
| `pmdot_devtools` | 🟣 ✅ | Native visual utilities in Bottom Panel: topological `Git Graph` + Conventional Commits composer, `GraphEdit` `Scene Node Graph` (`Nós da Cena`: hierarchy + signals + scripts), and C#/C++ `Code Flowchart` (`Fluxograma`) | `register_types.cpp`, `editor/devtools_plugin.cpp/.h`, `editor/git_graph_panel.cpp/.h`, `editor/scene_node_graph_panel.cpp/.h`, `editor/code_flowchart_panel.cpp/.h`, `devtools_git_lanes.cpp/.h`, `devtools_flowchart_parser.cpp/.h`, `tests/test_devtools.h` |

For in-depth technical details, see `architecture-guidelines/aseprite_architecture_guide.md` and `architecture-guidelines/vscode_ide_architecture_guide.md`.

---

## 2. Scripting & Language Modules

| Module | Status | Description | Notes |
|---|---|---|---|
| `gdscript` | 🗑️ | Legacy GDScript language (tokenizer, parser, analyzer, compiler, VM, LSP, templates) | Completely removed (~71 MB, 1,343 files). See `Changes.md` (CHG-002). |
| `jsonrpc` | 🗑️ | JSON-RPC protocol implementation | Removed; sole consumer was GDScript language server protocol. See `Changes.md` (CHG-002). |
| `webxr` | 🗑️ | WebXR OpenXR translation layer | Removed along with Web platform purge. See `Changes.md` (CHG-004). |
| `mono` | 🔄 | C#/.NET engine integration (`module_mono_enabled=yes`) | Primary supported scripting language alongside native C++. |

---

## 3. Retained Upstream Godot Modules

| Category | Modules |
|---|---|
| Image / Texture | `astcenc`, `basis_universal`, `bmp`, `cvtt`, `dds`, `etcpak`, `hdr`, `jpg`, `ktx`, `squish`, `svg`, `tga`, `tinyexr`, `webp` |
| Audio | `interactive_music`, `minimp3`, `ogg`, `vorbis` |
| Video | `theora` |
| Typography / Font | `freetype`, `msdfgen`, `text_server_adv`, `text_server_fb` |
| 3D Scene / Import | `csg`, `fbx`, `gltf`, `gridmap`, `lightmapper_rd`, `meshoptimizer`, `raycast`, `vhacd`, `xatlas_unwrap` |
| Navigation / Math | `navigation`, `noise` |
| Networking | `enet`, `mbedtls`, `multiplayer`, `upnp`, `webrtc`, `websocket` |
| XR | `mobile_vr`, `openxr` |
| System Utilities | `camera`, `glslang`, `regex`, `zip` |

> [!NOTE]
> `websocket` is **retained** despite GDScript LSP removal, as it serves multiplayer networking, WebRTC signaling, and the remote debugger.
> `webxr` has been **purged** following the complete removal of the Web platform.

---

## 4. Platform Modules (`source-godot/platform/`)

| Platform | Status | Scope |
|---|---|---|
| `windows` | ✅ Active | Desktop Windows x86_64 / arm64 |
| `linuxbsd` | ✅ Active | Desktop Linux / BSD x86_64 / arm64 |
| `macos` | ✅ Active | Desktop macOS x86_64 / arm64 |
| `android` | 🗑️ Purged | Completely removed (CHG-004) |
| `ios` | 🗑️ Purged | Completely removed (CHG-004) |
| `web` | 🗑️ Purged | Completely removed (CHG-004) |

---

## 5. Module Registration Checklist

When creating a new module, add a record to Section 1 and log the change in `Changes.md`:

```markdown
| `pmdot_<name>` | 🟣 ✅ | <short description> | <key files> |
```

Verification Checklist:
- [ ] `config.py` with `can_build()`, `configure()`, and explicit dependency declarations (`env.module_add_dependencies`).
- [ ] `SCsub` appending sources to `env.modules_sources`.
- [ ] `register_types.cpp/.h` providing `initialize_pmdot_<name>_module` and `uninitialize_pmdot_<name>_module`.
- [ ] Unit tests in `tests/test_<name>.h` (see `Test guide.md`).
- [ ] Added to `custom_modules` in `source-godot/custom.py` and `segments` in `tools/pmdot-build/main.go`.
