# Architecture Guidelines: Embedded VS Code (Monaco) IDE (`pmdot_vscode`)

Technical reference for the `pmdot_vscode` module in **PMDoT Engine (Godot 4.3-stable)**.

---

## 1. High-Level Architecture

```mermaid
flowchart TD
    Dock["VSCodeEditorDock (Control)"] --> WebView["WebViewBackend (Win32 WebView2 / POSIX)"]
    Dock --> Bridge["VSCodeBridge (JSON IPC)"]
    Dock --> Async["vscode_async_helper (WorkerThreadPool)"]
    Dock --> LSP["VSCodeLSPManager (C# / C++ / Java)"]
    Dock --> DAP["VSCodeDAPClient (Breakpoints / Stack)"]
    Dock --> Diag["VSCodeDiagnosticHub (Error Lens)"]
    Dock --> Perf["VSCodeCodeLensProfiler (1Hz CPU)"]
    Dock --> Git["VSCodeGitTracker (Gutter / Diff / Graph)"]

    WebView <--> Monaco["thirdparty/monaco-editor (index.html + bridge.js + plugins/)"]
```

---

## 2. Performance Design

1. **Lazy WebView2 Initialization**: `VSCodeEditorDock` defers creating the native WebView backend (`_ensure_backend_initialized()`) until `NOTIFICATION_VISIBILITY_CHANGED` makes the `Code` workbench visible for the first time, keeping editor cold-startup fast when opening directly into 2D/3D scenes.
2. **Active Memory Suspension (`TrySuspend` / `Resume`)**: On Windows, hiding the IDE (`WebViewWindows::set_visible(false)`) invokes `ICoreWebView2_3::TrySuspend()` to pause WebView2 renderer/script memory and CPU usage; switching back to `Code` calls `Resume()` while preserving open tabs and Monaco state.
3. **Async `WorkerThreadPool` Bridge (`vscode_async_helper.h`)**: Git status/diff/graph commands and filesystem directory traversals execute asynchronously on Godot's `WorkerThreadPool` and marshal results safely back to the main thread, preventing editor UI stalls.
4. **Debounced Diagnostics (Error Lens)**: `error_lens.js` debounces updates by `150ms` and uses `editor.deltaDecorations()` to preserve 60+ FPS typing.
5. **1 Hz Telemetry Polling**: `VSCodeCodeLensProfiler` throttles `Performance::get_singleton()` queries to `1000ms` and pauses when the IDE tab is hidden.
6. **Zero-Binary Windows Overhead**: `WebViewWindows` dynamically binds `WebView2Loader.dll` and uses `#1e1e1e` native background erase to prevent white flicker.

---

## 3. IPC Message Protocol (`VSCodeBridge`)

| Method | Direction | Payload |
|---|---|---|
| `open_script` | C++ -> JS | `{ path, content, language }` |
| `save_script` | JS -> C++ | `{ path, content }` |
| `content_changed` | JS -> C++ | `{ path, dirty }` |
| `apply_config` | C++ -> JS | `{ theme, fontSize, minimap, fontLigatures }` |
| `dap_breakpoints_updated` | C++ -> JS | `{ path, lines }` |
| `diagnostics_update` | C++ -> JS | `{ path, diagnostics }` |
| `perf_codelens_update` | C++ -> JS | `{ path, metrics }` |
| `git_gutter_update` | C++ -> JS | `{ path, hunks }` |
| `git_open_diff` | C++ -> JS | `{ path, original, modified, language }` |
| `git_status_update` | C++ -> JS | `{ branch, changes }` |
| `git_graph_update` | C++ -> JS | `{ commits }` |
| `tests_discovered` | C++ -> JS | `{ tests }` |
| `tests_finished` | C++ -> JS | `{ filter, passed, output }` |
| `logs_update` | C++ -> JS | `{ logs }` |
| `scene_graph_update` | C++ -> JS | `{ scenes }` |
| `todos_update` | C++ -> JS | `{ todos }` |

---

## 4. IDE Views & DevEX Extensions

- **SVG Codicons (`icons.js`)**: Monochrome VS Code-style vector icons across Activity Bar, File Explorer, Tabs, and Outline.
- **Explorer & Outline**: Project tree, Breadcrumbs, Quick Open (`Ctrl+P`), Command Palette (`Ctrl+Shift+P`), and debounced Symbol Outline.
- **Extensions Manager**: Toggleable *Error Lens*, *Performance CodeLens*, *Color Swatches*, *Bracket Colorizer*, and *Todo Tree*.
- **Run & Debug + Testing**: Clickable breakpoint gutter, DAP controls, and unified Unit (`--test`) / Integration (`.tscn`) test runner.
- **Source Control + Git Graph**: Stage/Unstage/Commit, Side-by-Side Diff Editor, and SVG commit timeline graph.
- **Remote, Docs & Scene Graph**: Runtime log stream, direct C#/C++/Godot/Google search links, `.tscn` Node Tree viewer, and `TODO`/`FIXME` scanner.

