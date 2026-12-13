# Architecture Guidelines: Aseprite Integration & SIMD Pipeline in PMDoT Engine

This document provides a comprehensive technical overview of the **PMDoT Engine** internal architecture, native C++ module integration of the Aseprite codebase, real-time SIMD hardware acceleration pipeline, and Pixel Art project preset lifecycle.

---

## 1. High-Level Architecture Overview

PMDoT is a customized fork of **Godot Engine 4.3-stable** that embeds **Aseprite** (and its submodules `laf`, `pixman`, `freetype2`, etc.) directly into the editor core as a native high-performance C++ module (`pmdot_aseprite`).

```mermaid
flowchart TD
    subgraph AsepriteCore["Aseprite Engine & Submodules"]
        AsepriteSrc["Aseprite Core (src/)"]
        LAF["LAF (Layer App Framework)"]
        Pixman["Pixman / LibPNG / GIF"]
    end

    subgraph NativeModule["PMDoT Native C++ Module (pmdot_aseprite)"]
        Register["register_types.cpp (Module Init)"]
        WorkspaceUI["EditorAsepriteWorkspace (COW Undo + Coalesced Upload + Hot-Reload)"]
        SIMDCaps["PMDoTSIMDCaps (Runtime CPUID + XCR0)"]
        SIMDPipeline["PMDoTPixelPipeline (AVX2 / SSE4.1 / SSSE3 / Scalar)"]
        PresetManager["PMDoTPixelArtPresets"]
    end

    subgraph GodotCore["Godot Engine 4.3 Core & Editor"]
        ProjectSettings["ProjectSettings & DirAccess"]
        ImageTexture["Image & ImageTexture GPU Upload"]
        EditorNode["Godot Main Editor / Pixel Workbench"]
    end

    AsepriteSrc --> SIMDPipeline
    LAF --> WorkspaceUI
    Pixman --> SIMDPipeline
    SIMDCaps --> SIMDPipeline

    SIMDPipeline --> ImageTexture
    WorkspaceUI --> EditorNode
    PresetManager --> ProjectSettings
```

---

## 2. Internal Components & Mechanics

### A. Runtime CPUID SIMD Dispatch (`PMDoTSIMDCaps` & `PMDoTPixelPipeline`)

Pixel buffer conversion between Aseprite's internal formats (Indexed 8-bit, BGRA8888) and Godot Engine's render format (RGBA8888) uses runtime capability detection in `editor/pmdot_pixel_simd.h` and `pmdot_pixel_pipeline.cpp` (validated by `tests/test_pmdot_simd.h`):

1. **Runtime CPUID + OS XCR0 Detection (`PMDoTSIMDCaps`)**:
   - Queries CPUID leaves `0`, `1`, and `7` once on first use and checks OS `XSAVE` + `XCR0` (`_xgetbv`) XMM/YMM register state before enabling `AVX2`, `SSE4.1`, `SSSE3`, or `SSE2` paths, with an exact scalar fallback on non-SIMD/non-AVX2 hosts.
2. **Indexed Palette Expansion (AVX2 Gather + Scalar Fallback)**:
   - Uses `_mm256_i32gather_epi32` to expand **8 pixels simultaneously** from 8-bit indexed buffers into RGBA32.
3. **Channel Swizzling BGRA -> RGBA (AVX2 / SSSE3 / Scalar)**:
   - Uses 32-byte AVX2 or 16-byte SSSE3 `_mm_shuffle_epi8` byte-permutation masks to swap Blue and Red channels per clock cycle.
4. **Vectorized Alpha Premultiplication & RGBA8 Palette Swap**:
   - Uses AVX2 / SSE4.1 packed 16-bit integer scaling with an exact `/255` scalar tail, plus fixed RGBA8 `process_image_palette_swap()` color replacement.
5. **Sub-Rectangle Blitting**:
   - Performs low-overhead row-wise memory copy (`std::memcpy`) to composite active sprite layers on screen in real time.

### B. 128 MB Copy-On-Write Undo, Frame-Coalesced Upload & Live 2D Sync (`EditorAsepriteWorkspace`)

1. **128 MiB Copy-On-Write (COW) Delta Undo**:
   - Caps undo history at `MAX_UNDO_STEPS = 64` and `MAX_UNDO_BYTES = 128 MiB`, detaching only mutated page `Ref<Image>` buffers while retaining unchanged layers/frames by reference.
2. **Frame-Coalesced GPU Texture Upload**:
   - Marks `canvas_texture_dirty` during brush/tool strokes and uploads to `ImageTexture` once per editor frame instead of on every pointer event.
3. **Open Existing PNG & `[HOT-RELOAD]` Live 2D Scene Sync**:
   - Toolbar `[Open PNG...]` opens existing project PNG sprites directly on the canvas; saving exports back to `res://` and triggers `[HOT-RELOAD]` resource reimport so 2D scenes and the `Live 2D` preview dock update immediately.

---

## 3. Module Lifecycle & Editor Integration

### Module Initialization (`register_types.cpp`)
During engine bootstrap, the `pmdot_aseprite` module registers itself into Godot's class system across distinct initialization phases:

- **`MODULE_INITIALIZATION_LEVEL_SCENE` Phase**:
  - Binds `PMDoTPixelPipeline` to `ClassDB` for runtime script accessibility.
  - Registers `PMDoTPixelArtPresets`.
- **`MODULE_INITIALIZATION_LEVEL_EDITOR` Phase**:
  - Instantiates `EditorAsepriteWorkspace` as a native workspace tab in the Godot Editor interface.

---

## 4. Native Pixel Art Presets (`PMDoTPixelArtPresets`)

When creating or opening a project, `PMDoTPixelArtPresets` automatically applies best-practice Pixel Art rendering settings to `ProjectSettings`:

1. **Viewport Resolution & Window Override**:
   - `320x180` (Ultra Low Retro)
   - `480x270` (Standard Retro)
   - `640x360` (Modern Pixel Art)
2. **Texture Filtering**:
   - Sets `rendering/textures/canvas_textures/default_texture_filter = 0` (Nearest Point Filtering), guaranteeing crisp non-blurry sprites.
3. **Display Stretch**:
   - Configures `display/window/stretch/mode = "canvas_items"` and `aspect = "keep"`.
4. **Automated Directory Hierarchy Generator**:
   - Executes asynchronous `DirAccess` routines ensuring the existence of:
     - `res://assets/sprites/`
     - `res://assets/audio/`
     - `res://assets/fonts/`
     - `res://scenes/`
     - `res://scripts/`

---

## 5. Data Flow: From Canvas Input to Screen

```
[User Input on Canvas (Click / Drag)]
                  │
                  ▼
[On-Screen Pixel Coordinate Mapping]
                  │
                  ▼
[Image Buffer Modification (PMDoTPixelPipeline)]
                  │
                  ▼
[SIMD BGRA / Indexed -> RGBA8888 Conversion]
                  │
                  ▼
[Godot Image Texture Update (ImageTexture::update)]
                  │
                  ▼
[GPU Render via CanvasItem Shader (Nearest Filter)]
```

Through this zero-copy, SIMD-accelerated architecture, **PMDoT Engine** delivers zero-latency painting, immediate feedback, and seamless sprite importing directly inside the Godot Editor.
