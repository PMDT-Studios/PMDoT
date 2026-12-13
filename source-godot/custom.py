# custom.py — PMDoT Engine Default Development Build Configuration (SPEC-BUILD-001)
# Loaded automatically by SCons. Any option here can be overridden via CLI arguments
# (e.g. `scons scu_build=yes` for clean/CI builds or `scons debug_symbols=yes`).

import os
import shutil
import sys

# Core daily build defaults (fast optimized runtime + readable stack traces + sccache-friendly)
production = "no"
dev_build = "no"          # Keeps standard .editor.x86_64.obj artifacts and avoids 1024-file SCU stalls
optimize = "speed_trace"  # /O2 / -O2 gives full runtime speed while preserving stack traces & fast sccache rebuilds
debug_symbols = "no"      # Enable on demand (e.g. --profile dev or debug_symbols=yes)
lto = "none"              # LTO is strictly disabled for daily/dev builds
deprecated = "yes"
disable_exceptions = "no"

# Unity build: disabled for local incremental builds, override with scu_build=yes in CI/clean builds.
# Capped at 8 includes per SCU so parallel cores stay saturated instead of stalling on mega-TUs.
scu_build = "no"
scu_limit = "8"

# PMDoT native modules
custom_modules = "modules/pmdot_aseprite,modules/pmdot_vscode,modules/pmdot_workbench,modules/pmdot_devtools"

# Enable C# / .NET support automatically when dotnet SDK is available
_custom_dir = os.path.dirname(__file__) if "__file__" in globals() else os.getcwd()
if shutil.which("dotnet") and (
    os.path.isdir(os.path.join(_custom_dir, "bin", "GodotSharp"))
    or os.environ.get("PMDOT_ENABLE_MONO", "1") == "1"
):
    module_mono_enabled = "yes"

# Toolchain & fast linker auto-detection (cross-platform safe)
if sys.platform.startswith("linux"):
    if shutil.which("clang++"):
        use_llvm = "yes"
    if shutil.which("mold"):
        linker = "mold"
    elif shutil.which("ld.lld") or shutil.which("lld"):
        linker = "lld"
elif sys.platform == "win32":
    # Use LLVM/clang-cl on Windows only when installed; otherwise fall back cleanly to MSVC.
    if shutil.which("clang-cl") and shutil.which("lld-link"):
        use_llvm = "yes"

# Prune unused Godot native modules to slash clean & partial build times
module_openxr_enabled = "no"
module_webrtc_enabled = "no"
module_websocket_enabled = "no"
module_upnp_enabled = "no"
module_mobile_vr_enabled = "no"
module_theora_enabled = "no"
module_vorbis_enabled = "no"
module_dds_enabled = "no"
module_ktx_enabled = "no"
module_tinyexr_enabled = "no"
module_vhacd_enabled = "no"
module_xatlas_unwrap_enabled = "no"
module_navigation_enabled = "no"
module_gridmap_enabled = "no"
module_csg_enabled = "no"
module_multiplayer_enabled = "no"
module_enet_enabled = "no"
module_raycast_enabled = "no"          # Avoids compiling heavy thirdparty/embree (~3+ min)
module_lightmapper_rd_enabled = "no"   # 3D lightmap baker not needed for fast dev loop
module_astcenc_enabled = "no"          # Mobile ASTC texture encoder
module_basis_universal_enabled = "no"  # BasisU transcoder/encoder
module_cvtt_enabled = "no"             # BC6H/BC7 texture compressor
module_etcpak_enabled = "no"           # Mobile ETC2 texture compressor
module_squish_enabled = "no"           # Legacy DXT compressor
module_interactive_music_enabled = "no"
module_camera_enabled = "no"           # Webcam/mobile camera feed

# Lightweight TextServer fallback (avoids compiling full ICU data/library)
module_text_server_adv_enabled = "no"
module_text_server_fb_enabled = "yes"
