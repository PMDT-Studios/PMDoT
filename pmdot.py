#!/usr/bin/env python3
"""
PMDoT Engine CLI & Installation Manager
Supports Windows, Linux, and macOS.

Commands:
  install, -i         Verify and install all system requirements and submodules
  version, -v         Check PMDoT and Godot release version information
  update, -u          Update PMDoT repositories and submodules to latest release
  build, -b           Build PMDoT Engine (incremental segmented build)
  run, -r             Launch the compiled PMDoT Engine editor
  bench, -B           Show startup phase timings from latest startup_trace.json
  doctor, -d          Run diagnostic report on tools and SDKs
  clean, -c           Clean temporary build cache and logs
  --project create    Create a new Godot project with architecture pattern & pixel art preset
  help, -h            Show help message
"""

import sys
import os
import glob
import platform
import subprocess
import shutil
import json
from datetime import datetime

# Force UTF-8 stdout if possible on Windows
if hasattr(sys.stdout, "reconfigure"):
    try:
        sys.stdout.reconfigure(encoding="utf-8")
    except Exception:
        pass

VERSION_PMDOT = "1.1.0-custom"
VERSION_GODOT = "4.3-stable"
VERSION_ASEPRITE_MODULE = "1.0.0"

ROOT_DIR = os.path.abspath(os.path.dirname(__file__))
CACHE_DIR = os.path.join(ROOT_DIR, ".pmdot_cache")
CACHE_FILE = os.path.join(CACHE_DIR, "cache.json")
BUILD_STATE_FILE = os.path.join(CACHE_DIR, "pmdot_build_state.json")
GO_BUILD_DIR = os.path.join(ROOT_DIR, "tools", "pmdot-build")
GODOT_DIR = os.path.join(ROOT_DIR, "source-godot")
MODULE_DIR = os.path.join(GODOT_DIR, "modules", "pmdot_aseprite")


# =============================================================================
# Terminal Colors
# =============================================================================

class Colors:
    GREEN = "\033[92m"
    CYAN = "\033[96m"
    YELLOW = "\033[93m"
    RED = "\033[91m"
    BOLD = "\033[1m"
    DIM = "\033[2m"
    MAGENTA = "\033[95m"
    END = "\033[0m"


def print_header(text):
    print(f"\n{Colors.BOLD}{Colors.CYAN}=== {text} ==={Colors.END}")


def print_success(text):
    print(f"{Colors.GREEN}[OK] {text}{Colors.END}")


def print_warning(text):
    print(f"{Colors.YELLOW}[WARN] {text}{Colors.END}")


def print_error(text):
    print(f"{Colors.RED}[FAIL] {text}{Colors.END}")


def print_info(text):
    print(f"{Colors.DIM}[INFO] {text}{Colors.END}")


def get_os_platform():
    system = platform.system().lower()
    if "windows" in system or "cygwin" in system:
        return "windows"
    elif "darwin" in system:
        return "macos"
    elif "linux" in system:
        return "linux"
    return system


def ensure_cache():
    if not os.path.exists(CACHE_DIR):
        os.makedirs(CACHE_DIR, exist_ok=True)

    gitignore_path = os.path.join(ROOT_DIR, ".gitignore")
    entry = ".pmdot_cache/"
    if os.path.exists(gitignore_path):
        with open(gitignore_path, "r", encoding="utf-8") as f:
            content = f.read()
        if entry not in content:
            with open(gitignore_path, "a", encoding="utf-8") as f:
                f.write(f"\n{entry}\n")
    else:
        with open(gitignore_path, "w", encoding="utf-8") as f:
            f.write(f"{entry}\n")

    os_info = {
        "os": get_os_platform(),
        "arch": platform.machine(),
        "python": sys.version.split()[0],
    }
    with open(CACHE_FILE, "w", encoding="utf-8") as f:
        json.dump(os_info, f, indent=2)

    return os_info


def run_command(cmd, cwd=None, check=True, env=None):
    try:
        res = subprocess.run(cmd, cwd=cwd, check=check, env=env)
        return res.returncode == 0
    except Exception as e:
        print_error(f"Failed executing {' '.join(cmd)}: {e}")
        return False


# =============================================================================
# Feature 1: --project create
# =============================================================================

# --- Pixel Art Presets ---
PIXEL_PRESETS = {
    "px128": {
        "name": "Ultra Retro (128x72)",
        "viewport_width": 128,
        "viewport_height": 72,
        "window_width": 1280,
        "window_height": 720,
        "scale": 10,
    },
    "px256": {
        "name": "Retro Low (256x144)",
        "viewport_width": 256,
        "viewport_height": 144,
        "window_width": 1280,
        "window_height": 720,
        "scale": 5,
    },
    "px320": {
        "name": "Retro Standard (320x180)",
        "viewport_width": 320,
        "viewport_height": 180,
        "window_width": 1280,
        "window_height": 720,
        "scale": 4,
    },
    "px480": {
        "name": "Retro HD (480x270)",
        "viewport_width": 480,
        "viewport_height": 270,
        "window_width": 1440,
        "window_height": 810,
        "scale": 3,
    },
    "px640": {
        "name": "Modern Pixel Art (640x360)",
        "viewport_width": 640,
        "viewport_height": 360,
        "window_width": 1920,
        "window_height": 1080,
        "scale": 3,
    },
}

# --- Architecture Patterns ---
ARCHITECTURE_PATTERNS = {
    "mvc": {
        "name": "Model-View-Controller",
        "description": "Separação por responsabilidade: models, views (scenes), controllers (scripts).",
        "folders": [
            "assets/sprites",
            "assets/sprites/characters",
            "assets/sprites/environment",
            "assets/sprites/ui",
            "assets/audio/sfx",
            "assets/audio/music",
            "assets/fonts",
            "assets/shaders",
            "models",
            "views/scenes",
            "views/ui",
            "controllers",
            "autoload",
        ],
    },
    "feature": {
        "name": "Feature-Based",
        "description": "Tudo organizado por feature/entidade. Cada feature contém seus próprios assets, scenes e scripts.",
        "folders": [
            "features/player/scenes",
            "features/player/scripts",
            "features/player/sprites",
            "features/enemy/scenes",
            "features/enemy/scripts",
            "features/enemy/sprites",
            "features/ui/scenes",
            "features/ui/scripts",
            "features/ui/sprites",
            "features/world/scenes",
            "features/world/scripts",
            "features/world/tilesets",
            "shared/assets/audio/sfx",
            "shared/assets/audio/music",
            "shared/assets/fonts",
            "shared/assets/shaders",
            "shared/scripts",
            "autoload",
        ],
    },
    "layer": {
        "name": "Layered Architecture",
        "description": "Camadas: presentation (UI/scenes), domain (game logic), data (save/load/config).",
        "folders": [
            "presentation/scenes",
            "presentation/ui",
            "presentation/sprites",
            "presentation/shaders",
            "domain/entities",
            "domain/systems",
            "domain/events",
            "data/save",
            "data/config",
            "data/resources",
            "assets/audio/sfx",
            "assets/audio/music",
            "assets/fonts",
            "autoload",
        ],
    },
    "ecs": {
        "name": "Entity-Component-System",
        "description": "Estrutura para padrão ECS: entities, components, systems separados.",
        "folders": [
            "entities",
            "components/physics",
            "components/rendering",
            "components/input",
            "components/ai",
            "components/stats",
            "systems",
            "resources/sprites",
            "resources/sprites/characters",
            "resources/sprites/environment",
            "resources/audio/sfx",
            "resources/audio/music",
            "resources/fonts",
            "resources/shaders",
            "scenes/levels",
            "scenes/ui",
            "autoload",
        ],
    },
    "minimal": {
        "name": "Minimal",
        "description": "Mínimo viável para protótipos rápidos e game jams.",
        "folders": [
            "src",
            "assets/sprites",
            "assets/audio",
            "assets/fonts",
            "scenes",
        ],
    },
    "modular": {
        "name": "Modular",
        "description": "Módulos independentes e reutilizáveis. Cada módulo é autocontido.",
        "folders": [
            "modules/core/scripts",
            "modules/core/scenes",
            "modules/gameplay/scripts",
            "modules/gameplay/scenes",
            "modules/ui/scripts",
            "modules/ui/scenes",
            "modules/ui/themes",
            "modules/audio/scripts",
            "modules/audio/resources",
            "assets/sprites",
            "assets/sprites/characters",
            "assets/sprites/environment",
            "assets/fonts",
            "assets/shaders",
            "autoload",
        ],
    },
    "standard": {
        "name": "Standard (Godot Convention)",
        "description": "Padrão amplamente adotado pela comunidade Godot.",
        "folders": [
            "scenes/actors",
            "scenes/levels",
            "scenes/ui",
            "scripts/global",
            "scripts/components",
            "scripts/resources",
            "assets/sprites/characters",
            "assets/sprites/environment",
            "assets/sprites/ui",
            "assets/audio/sfx",
            "assets/audio/music",
            "assets/fonts",
            "assets/shaders",
            "assets/themes",
            "autoload",
        ],
    },
}

PROJECT_TYPES = ["2d", "3d", "2d-top", "2d-plat"]


def generate_project_godot(project_name, project_type, preset):
    """Generate a project.godot file as plain text with pixel art settings."""
    p = PIXEL_PRESETS[preset]

    # Determine renderer based on project type
    if project_type == "3d":
        renderer = "forward_plus"
    else:
        renderer = "gl_compatibility"

    contents = f"""; Engine configuration file.
; It's best edited using the editor UI and not directly,
; since the parameters that go here are not all obvious.
;
; Format:
;   [section] ; section goes between []
;   param=value ; assign values to parameters

config_version=5

[application]

config/name="{project_name}"
config/features=PackedStringArray("4.3", "GL Compatibility")

[display]

window/size/viewport_width={p['viewport_width']}
window/size/viewport_height={p['viewport_height']}
window/size/window_width_override={p['window_width']}
window/size/window_height_override={p['window_height']}
window/stretch/mode="canvas_items"
window/stretch/aspect="keep"

[rendering]

renderer/rendering_method="{renderer}"
textures/canvas_textures/default_texture_filter=0
"""
    return contents


def generate_default_env():
    """Generate a minimal default_env.tres."""
    return """[gd_resource type="Environment" format=3]

[resource]
background_mode = 0
"""


def cmd_project_create(args):
    """Handle: pmdot --project create <type> <px_preset> <arch_pattern> [--path <dir>]"""
    print_header("PMDoT Project Scaffolding")

    if not args or args[0] == "help":
        print_project_create_help()
        return

    if len(args) < 3:
        print_error("Usage: pmdot --project create <type> <px_preset> <architecture_pattern> [--path <dir>]")
        print(f"\n  Types:    {', '.join(PROJECT_TYPES)}")
        print(f"  Presets:  {', '.join(PIXEL_PRESETS.keys())}")
        print(f"  Patterns: {', '.join(ARCHITECTURE_PATTERNS.keys())}")
        sys.exit(1)

    project_type = args[0].lower()
    px_preset = args[1].lower()
    arch_pattern = args[2].lower()

    # Parse optional --path
    project_path = os.getcwd()
    if "--path" in args:
        idx = args.index("--path")
        if idx + 1 < len(args):
            project_path = os.path.abspath(args[idx + 1])
        else:
            print_error("--path requires a directory argument.")
            sys.exit(1)

    # Validate inputs
    if project_type not in PROJECT_TYPES:
        print_error(f"Unknown project type: '{project_type}'. Valid: {', '.join(PROJECT_TYPES)}")
        sys.exit(1)

    if px_preset not in PIXEL_PRESETS:
        print_error(f"Unknown pixel preset: '{px_preset}'. Valid: {', '.join(PIXEL_PRESETS.keys())}")
        sys.exit(1)

    if arch_pattern not in ARCHITECTURE_PATTERNS:
        print_error(f"Unknown architecture pattern: '{arch_pattern}'. Valid: {', '.join(ARCHITECTURE_PATTERNS.keys())}")
        sys.exit(1)

    preset_info = PIXEL_PRESETS[px_preset]
    pattern_info = ARCHITECTURE_PATTERNS[arch_pattern]
    project_name = os.path.basename(project_path)

    print(f"  Project Name:    {Colors.BOLD}{project_name}{Colors.END}")
    print(f"  Project Type:    {Colors.BOLD}{project_type}{Colors.END}")
    print(f"  Pixel Preset:    {Colors.BOLD}{preset_info['name']}{Colors.END}")
    print(f"    Base:          {preset_info['viewport_width']}x{preset_info['viewport_height']}")
    print(f"    Window:        {preset_info['window_width']}x{preset_info['window_height']} ({preset_info['scale']}x upscale)")
    print(f"  Architecture:    {Colors.BOLD}{pattern_info['name']}{Colors.END}")
    print(f"    {Colors.DIM}{pattern_info['description']}{Colors.END}")
    print(f"  Path:            {Colors.BOLD}{project_path}{Colors.END}")
    print()

    # Create project directory
    os.makedirs(project_path, exist_ok=True)

    # Create folder structure
    folders_created = 0
    for folder in pattern_info["folders"]:
        full_path = os.path.join(project_path, folder)
        os.makedirs(full_path, exist_ok=True)
        # Create .gdkeep so Git tracks empty directories
        gdkeep = os.path.join(full_path, ".gdkeep")
        if not os.path.exists(gdkeep):
            with open(gdkeep, "w", encoding="utf-8") as f:
                f.write("")
        folders_created += 1

    # Generate project.godot
    project_godot_path = os.path.join(project_path, "project.godot")
    if not os.path.exists(project_godot_path):
        with open(project_godot_path, "w", encoding="utf-8") as f:
            f.write(generate_project_godot(project_name, project_type, px_preset))
        print_success(f"Created project.godot ({preset_info['name']})")
    else:
        print_warning("project.godot already exists, skipping.")

    # Generate default_env.tres
    env_path = os.path.join(project_path, "default_env.tres")
    if not os.path.exists(env_path):
        with open(env_path, "w", encoding="utf-8") as f:
            f.write(generate_default_env())
        print_success("Created default_env.tres")

    # Generate .gitignore for the game project
    gitignore_path = os.path.join(project_path, ".gitignore")
    if not os.path.exists(gitignore_path):
        with open(gitignore_path, "w", encoding="utf-8") as f:
            f.write(
                "# Godot\n"
                ".godot/\n"
                "*.import\n"
                "\n"
                "# Export\n"
                "export/\n"
                "*.pck\n"
                "\n"
                "# OS\n"
                ".DS_Store\n"
                "Thumbs.db\n"
            )
        print_success("Created .gitignore")

    print_success(f"Created {folders_created} directories ({pattern_info['name']} pattern)")

    # Print folder tree summary
    print(f"\n{Colors.BOLD}Project Structure:{Colors.END}")
    print(f"  {project_name}/")
    for folder in pattern_info["folders"]:
        depth = folder.count("/")
        indent = "  " * (depth + 1)
        name = folder.split("/")[-1]
        connector = "├── " if folder != pattern_info["folders"][-1] else "└── "
        # Simple tree: show full relative path
        print(f"    {Colors.DIM}{folder}/{Colors.END}")

    print(f"\n{Colors.GREEN}{Colors.BOLD}Project '{project_name}' created successfully!{Colors.END}")
    print(f"Open with: {Colors.CYAN}.\\pmdot run -- --path \"{project_path}\"{Colors.END}")


def print_project_create_help():
    """Print detailed help for --project create."""
    print(f"\n{Colors.BOLD}Usage:{Colors.END} pmdot --project create <type> <px_preset> <arch_pattern> [--path <dir>]\n")

    print(f"{Colors.BOLD}Project Types:{Colors.END}")
    for t in PROJECT_TYPES:
        print(f"  {Colors.CYAN}{t:12s}{Colors.END}")

    print(f"\n{Colors.BOLD}Pixel Art Presets:{Colors.END}")
    print(f"  {'Preset':<10} {'Base Resolution':<18} {'Window Override':<18} {'Scale'}")
    print(f"  {'─'*10} {'─'*18} {'─'*18} {'─'*5}")
    for key, p in PIXEL_PRESETS.items():
        base = f"{p['viewport_width']}x{p['viewport_height']}"
        window = f"{p['window_width']}x{p['window_height']}"
        print(f"  {Colors.CYAN}{key:<10}{Colors.END} {base:<18} {window:<18} {p['scale']}x")

    print(f"\n{Colors.BOLD}Architecture Patterns:{Colors.END}")
    for key, p in ARCHITECTURE_PATTERNS.items():
        print(f"  {Colors.CYAN}{key:<12}{Colors.END} {p['name']}")
        print(f"  {' '*12} {Colors.DIM}{p['description']}{Colors.END}")

    print(f"\n{Colors.BOLD}Examples:{Colors.END}")
    print(f"  pmdot --project create 2d px320 mvc")
    print(f"  pmdot --project create 2d-plat px640 feature --path D:\\MyGame")
    print(f"  pmdot --project create 2d px128 ecs")
    print(f"  pmdot --project create 2d-top px256 standard")


# =============================================================================
# Feature 2: Build Orchestration (Delegated to Go pmdot-build — SPEC-BUILD-001)
# =============================================================================

def cmd_build(extra_args=None):
    """Invoke the compiled Go build orchestrator (auto-builds it if missing)."""
    if extra_args is None:
        extra_args = []

    exe_name = "pmdot-build.exe" if get_os_platform() == "windows" else "pmdot-build"
    go_bin = os.path.join(GO_BUILD_DIR, exe_name)
    go_src = os.path.join(GO_BUILD_DIR, "main.go")

    needs_compile = (not os.path.isfile(go_bin)) or (
        os.path.isfile(go_src) and os.path.getmtime(go_src) > os.path.getmtime(go_bin)
    )
    if needs_compile:
        if not shutil.which("go"):
            print_error("Go toolchain not found on PATH. Install Go to build tools/pmdot-build.")
            sys.exit(1)
        print_info("Compiling Go build orchestrator (tools/pmdot-build)...")
        if not run_command(["go", "build", "-ldflags=-s -w", "-o", exe_name, "."], cwd=GO_BUILD_DIR, check=False):
            sys.exit(1)

    res = subprocess.run([go_bin] + list(extra_args), cwd=ROOT_DIR)
    if res.returncode != 0:
        sys.exit(res.returncode)


# =============================================================================
# Existing Commands (preserved from original)
# =============================================================================

def cmd_install():
    print_header("PMDoT Environment & Dependencies Installer")
    os_name = get_os_platform()
    print(f"Detected OS Platform: {Colors.BOLD}{os_name.upper()}{Colors.END} ({platform.machine()})")

    ensure_cache()

    if shutil.which("git"):
        print_success("Git is installed")
    else:
        print_error("Git not found. Please install Git: https://git-scm.com/")

    print_success(f"Python {sys.version.split()[0]} is active")

    if shutil.which("scons"):
        print_success("SCons build tool is installed")
    else:
        print_warning("SCons not found. Installing SCons via pip...")
        subprocess.run([sys.executable, "-m", "pip", "install", "scons"], check=True)
        print_success("SCons installed successfully")

    if shutil.which("cmake"):
        print_success("CMake is installed")
    else:
        print_warning("CMake not found in PATH")

    if shutil.which("ninja"):
        print_success("Ninja is installed")
    else:
        print_warning("Ninja not found in PATH")

    if os_name == "windows":
        vs_path = os.path.expandvars(
            "%ProgramFiles(x86)%\\Microsoft Visual Studio\\Installer\\vswhere.exe"
        )
        if os.path.exists(vs_path):
            print_success("Visual Studio C++ Build Tools detected")
        else:
            print_warning(
                "Visual Studio C++ compiler (MSVC) recommended for Windows builds"
            )

    elif os_name == "linux":
        if shutil.which("gcc") and shutil.which("g++"):
            print_success("GCC / G++ compilers detected")
        else:
            print_warning(
                "Compilers missing. Run: sudo apt-get install -y build-essential pkg-config"
            )
        linux_tools = [
            ("pkg-config", "pkg-config"),
            ("wayland-scanner", "libwayland-bin"),
        ]
        missing_tools = [pkg for tool, pkg in linux_tools if not shutil.which(tool)]
        if missing_tools:
            print_warning(f"Missing Linux build dependencies: {', '.join(missing_tools)}")
            print_info(
                "Install with: sudo apt-get update && sudo apt-get install -y build-essential scons pkg-config "
                "libx11-dev libxcursor-dev libxinerama-dev libgl1-mesa-dev libglu1-mesa-dev "
                "libasound2-dev libpulse-dev libudev-dev libxi-dev libxrandr-dev "
                "libwayland-dev libwayland-bin libxkbcommon-dev libdbus-1-dev libfontconfig1-dev"
            )
        else:
            print_success("Linux display & platform build dependencies detected")

    elif os_name == "macos":
        if shutil.which("clang"):
            print_success("Apple Clang / Xcode Command Line Tools detected")
        else:
            print_warning("Run: xcode-select --install")

    print_header("Submodule Initialization")
    if os.path.exists(GODOT_DIR):
        print_success("source-godot (Godot 4.3-stable) repository present")
    else:
        print("Cloning Godot 4.3-stable source...")
        run_command(
            [
                "git",
                "clone",
                "--recursive",
                "-b",
                "4.3-stable",
                "https://github.com/godotengine/godot.git",
                "source-godot",
            ],
            cwd=ROOT_DIR,
        )

    aseprite_sub_dir = os.path.join(MODULE_DIR, "thirdparty", "aseprite")
    if os.path.exists(aseprite_sub_dir):
        print_success("Aseprite thirdparty submodules present")
    else:
        print("Cloning Aseprite source and submodules...")
        os.makedirs(os.path.dirname(aseprite_sub_dir), exist_ok=True)
        run_command(
            [
                "git",
                "clone",
                "--recursive",
                "https://github.com/aseprite/aseprite.git",
                aseprite_sub_dir,
            ],
            cwd=ROOT_DIR,
        )

    print_header("Installation Check Complete!")


def cmd_version():
    print_header("PMDoT Engine Version Info")
    print(
        f"PMDoT Version:            {Colors.BOLD}{VERSION_PMDOT}{Colors.END}"
    )
    print(
        f"Godot Base Release:       {Colors.BOLD}{VERSION_GODOT}{Colors.END}"
    )
    print(
        f"Aseprite Module:          {Colors.BOLD}pmdot_aseprite v{VERSION_ASEPRITE_MODULE}{Colors.END}"
    )
    print(
        f"Detected System OS:       {Colors.BOLD}{get_os_platform().upper()}{Colors.END} ({platform.machine()})"
    )

    if os.path.exists(CACHE_FILE):
        with open(CACHE_FILE, "r", encoding="utf-8") as f:
            cache = json.load(f)
            print(f"Cached Config:            {cache}")


def cmd_update():
    print_header("Updating PMDoT Repositories & Submodules")
    print("Pulling PMDoT repository updates...")
    run_command(["git", "pull"], cwd=ROOT_DIR, check=False)

    if os.path.exists(GODOT_DIR):
        print("Updating Godot submodules...")
        run_command(
            ["git", "submodule", "update", "--init", "--recursive"],
            cwd=GODOT_DIR,
            check=False,
        )

    aseprite_sub_dir = os.path.join(MODULE_DIR, "thirdparty", "aseprite")
    if os.path.exists(aseprite_sub_dir):
        print("Updating Aseprite submodules...")
        run_command(
            ["git", "submodule", "update", "--init", "--recursive"],
            cwd=aseprite_sub_dir,
            check=False,
        )

    print_success("PMDoT source tree updated successfully!")


def find_editor_binary(bin_dir, os_name):
    """Find the most recently modified PMDoT/Godot editor binary for the current OS."""
    if not os.path.isdir(bin_dir):
        return None

    plat_map = {
        "windows": "windows",
        "linux": "linuxbsd",
        "macos": "macos",
    }
    plat_token = plat_map.get(os_name, os_name)
    prefixes = (f"pmdot.{plat_token}.editor", f"godot.{plat_token}.editor")
    non_exec_exts = (".exp", ".lib", ".pdb", ".ilk", ".so", ".dll", ".dylib", ".debugsymbols", ".a", ".o")

    candidates = []
    for entry in os.listdir(bin_dir):
        full_path = os.path.join(bin_dir, entry)
        if not os.path.isfile(full_path):
            continue
        if not entry.startswith(prefixes):
            continue
        if ".console." in entry:
            continue
        if os_name == "windows":
            if not entry.endswith(".exe"):
                continue
        else:
            if entry.endswith(non_exec_exts) or not os.access(full_path, os.X_OK):
                continue
        candidates.append(full_path)

    if not candidates:
        return None
    return max(candidates, key=os.path.getmtime)


def cmd_run(extra_args=None):
    print_header("Launching PMDoT Engine Editor")
    os_name = get_os_platform()
    bin_dir = os.path.join(GODOT_DIR, "bin")
    exec_name = find_editor_binary(bin_dir, os_name)

    if not exec_name:
        print_error(f"No compiled editor binary found in: {bin_dir}")
        print(
            "Run 'python pmdot.py build' or 'pmdot build' first to compile the engine."
        )
        sys.exit(1)

    args = list(extra_args) if extra_args else []
    if args and args[0] == "--":
        args = args[1:]

    launch_args = []
    if "--project-manager" not in args and "--test" not in args and "--editor" not in args:
        launch_args.append("--editor")
    launch_args.extend(args)

    cmd = [exec_name] + launch_args
    print(f"Running: {' '.join(cmd)}")
    subprocess.run(cmd)


def _find_latest_startup_trace():
    """Search standard PMDoT/Godot user data directories for the newest startup_trace.json."""
    patterns = []

    appdata = os.environ.get("APPDATA")
    if appdata:
        for app in ("PMDoT", "Godot"):
            patterns.append(os.path.join(appdata, app, "logs", "startup_trace.json"))
            patterns.append(os.path.join(appdata, app, "app_userdata", "*", "logs", "startup_trace.json"))

    xdg_data = os.environ.get("XDG_DATA_HOME") or os.path.expanduser("~/.local/share")
    for app in ("pmdot", "PMDoT", "godot", "Godot"):
        patterns.append(os.path.join(xdg_data, app, "logs", "startup_trace.json"))
        patterns.append(os.path.join(xdg_data, app, "app_userdata", "*", "logs", "startup_trace.json"))

    mac_support = os.path.expanduser("~/Library/Application Support")
    for app in ("PMDoT", "Godot"):
        patterns.append(os.path.join(mac_support, app, "logs", "startup_trace.json"))
        patterns.append(os.path.join(mac_support, app, "app_userdata", "*", "logs", "startup_trace.json"))

    found = set()
    for pat in patterns:
        for match in glob.glob(pat):
            if os.path.isfile(match):
                found.add(os.path.abspath(match))

    if not found:
        return None
    return max(found, key=os.path.getmtime)


def _extract_ram_mb(entry):
    for key in ("ram_mb", "RAM MB", "memory_mb", "rss_mb"):
        if key in entry and entry[key] is not None:
            return entry[key]
    for key in ("ram_bytes", "memory_bytes", "rss_bytes", "static_mem_bytes"):
        if key in entry and entry[key] is not None:
            return float(entry[key]) / (1024.0 * 1024.0)
    return None


def _fmt_num(val, decimals=1):
    if val is None:
        return "-"
    try:
        return f"{float(val):.{decimals}f}"
    except (TypeError, ValueError):
        return str(val)


def cmd_bench():
    print_header("PMDoT Startup Benchmark")
    trace_path = _find_latest_startup_trace()
    if not trace_path:
        print_warning("No startup_trace.json found in PMDoT/Godot user data log directories.")
        print_info("Launch the editor once to generate startup trace telemetry, then run 'pmdot bench'.")
        return

    mtime_str = datetime.fromtimestamp(os.path.getmtime(trace_path)).strftime("%Y-%m-%d %H:%M:%S")
    print(f"Trace File: {Colors.BOLD}{trace_path}{Colors.END}")
    print(f"Recorded:   {Colors.DIM}{mtime_str}{Colors.END}\n")

    try:
        with open(trace_path, "r", encoding="utf-8") as f:
            data = json.load(f)
    except Exception as e:
        print_error(f"Failed to parse {trace_path}: {e}")
        sys.exit(1)

    total_ms = None
    if isinstance(data, list):
        phases = data
    elif isinstance(data, dict):
        phases = (
            data.get("phases")
            or data.get("events")
            or data.get("steps")
            or data.get("trace")
            or []
        )
        total_ms = data.get("total_ms") or data.get("total_elapsed_ms") or data.get("startup_ms")
    else:
        print_error("Unexpected JSON structure in startup_trace.json.")
        sys.exit(1)

    if not phases:
        print_warning("startup_trace.json contains no startup phase entries.")
        return

    rows = []
    delta_sum = 0.0
    last_elapsed = None
    for entry in phases:
        if not isinstance(entry, dict):
            continue
        phase = str(entry.get("phase") or entry.get("name") or entry.get("label") or "<unknown>")
        delta = entry.get("delta_ms", entry.get("duration_ms", entry.get("delta")))
        elapsed = entry.get("elapsed_ms", entry.get("total_ms", entry.get("elapsed")))
        ram_mb = _extract_ram_mb(entry)

        if delta is not None:
            try:
                delta_sum += float(delta)
            except (TypeError, ValueError):
                pass
        if elapsed is not None:
            last_elapsed = elapsed

        rows.append((phase, _fmt_num(delta, 2), _fmt_num(elapsed, 2), _fmt_num(ram_mb, 1)))

    phase_w = max([len("Phase")] + [len(r[0]) for r in rows])
    delta_w = max([len("Delta (ms)")] + [len(r[1]) for r in rows])
    elapsed_w = max([len("Elapsed (ms)")] + [len(r[2]) for r in rows])
    ram_w = max([len("RAM (MB)")] + [len(r[3]) for r in rows])

    header = f"  {'Phase':<{phase_w}}  {'Delta (ms)':>{delta_w}}  {'Elapsed (ms)':>{elapsed_w}}  {'RAM (MB)':>{ram_w}}"
    sep = f"  {'-' * phase_w}  {'-' * delta_w}  {'-' * elapsed_w}  {'-' * ram_w}"
    print(f"{Colors.BOLD}{header}{Colors.END}")
    print(sep)
    for phase, delta_s, elapsed_s, ram_s in rows:
        print(f"  {phase:<{phase_w}}  {delta_s:>{delta_w}}  {elapsed_s:>{elapsed_w}}  {ram_s:>{ram_w}}")
    print(sep)

    if total_ms is None:
        total_ms = last_elapsed if last_elapsed is not None else delta_sum
    try:
        total_val = float(total_ms)
        print(f"\n  {Colors.GREEN}{Colors.BOLD}Total Startup Time: {total_val:.2f} ms ({total_val / 1000.0:.3f} s){Colors.END}")
    except (TypeError, ValueError):
        print(f"\n  {Colors.GREEN}{Colors.BOLD}Total Startup Time: {total_ms}{Colors.END}")


def cmd_doctor():
    print_header("PMDoT System Doctor & Diagnostics")
    os_name = get_os_platform()
    print(f"Operating System:   {os_name.upper()} ({platform.platform()})")
    print(f"Python Executable:  {sys.executable} ({sys.version.split()[0]})")
    print(f"Go Path:            {shutil.which('go') or 'Not Found'}")
    print(f"Git Path:           {shutil.which('git') or 'Not Found'}")
    print(f"SCons Path:         {shutil.which('scons') or 'Not Found'}")
    print(f"sccache Path:       {shutil.which('sccache') or 'Not Found'}")
    print(f"Ninja Path:         {shutil.which('ninja') or 'Not Found'}")
    print(f"Godot Directory:    {os.path.exists(GODOT_DIR)}")
    print(f"PMDoT Module:       {os.path.exists(MODULE_DIR)}")

    print_header("Last Build State (SPEC-BUILD-001)")
    if os.path.exists(BUILD_STATE_FILE):
        with open(BUILD_STATE_FILE, "r", encoding="utf-8") as f:
            state = json.load(f)
        print(f"  Timestamp:  {state.get('timestamp')}")
        print(f"  Duration:   {state.get('duration_seconds')}s")
        print(f"  sccache:    {state.get('sccache_active')}")
        print(f"  SCU Build:  {state.get('scu_build')}")
    else:
        print("  No build state found. Run 'pmdot build' to initialize.")


def cmd_clean():
    print_header("Cleaning Build Cache & Artifacts")
    for rel in (
        os.path.join(GODOT_DIR, ".sconsign.dblite"),
        os.path.join(GODOT_DIR, ".sconsign5.dblite"),
        os.path.join(CACHE_DIR, "go_build_manifest.json"),
        BUILD_STATE_FILE,
    ):
        if os.path.exists(rel):
            os.remove(rel)
            print_success(f"Removed {os.path.basename(rel)}")

    for d in (
        os.path.join(GODOT_DIR, ".sconf_temp"),
        os.path.join(CACHE_DIR, "sconsign"),
    ):
        if os.path.exists(d):
            shutil.rmtree(d)
            print_success(f"Removed {os.path.basename(d)}")

    print_success("Clean operation finished!")


# =============================================================================
# Help & Main
# =============================================================================

def print_help():
    print(f"{Colors.BOLD}{Colors.CYAN}PMDoT Engine Management CLI v{VERSION_PMDOT}{Colors.END}")
    print(f"Usage: pmdot <command> [options]\n")

    print(f"{Colors.BOLD}Core Commands:{Colors.END}")
    print("  install, -i              Verify and install all system requirements and submodules")
    print("  version, -v              Check PMDoT and Godot release version information")
    print("  update, -u               Update PMDoT repositories and submodules to latest release")
    print("  doctor, -d               Run diagnostic report on tools and SDKs")

    print(f"\n{Colors.BOLD}Build Commands:{Colors.END}")
    print("  build, -b                Build PMDoT Engine (incremental segmented)")
    print("  build --profile <name>   Build using profile: daily (default), dev, or release")
    print("  build --force            Force full rebuild ignoring cache")
    print("  build --only <segments>  Rebuild only specific segments (comma-separated)")
    print("  clean, -c                Clean temporary build cache and logs")

    print(f"\n{Colors.BOLD}Project Commands:{Colors.END}")
    print("  --project create <type> <px_preset> <arch_pattern> [--path <dir>]")
    print("                           Create a new Godot project with scaffolding")
    print("  --project create help    Show detailed project creation help")

    print(f"\n{Colors.BOLD}Run & Benchmark Commands:{Colors.END}")
    print("  run, -r [args...]        Launch the compiled PMDoT Engine editor (forwards CLI args)")
    print("  bench, -B                Display startup phase timings from latest startup_trace.json")

    print(f"\n{Colors.BOLD}Help:{Colors.END}")
    print("  help, -h                 Show this help message")

    print(f"\n{Colors.BOLD}Examples:{Colors.END}")
    print(f"  {Colors.CYAN}pmdot install{Colors.END}")
    print(f"  {Colors.CYAN}pmdot build{Colors.END}")
    print(f"  {Colors.CYAN}pmdot build --profile dev{Colors.END}")
    print(f"  {Colors.CYAN}pmdot build --force{Colors.END}")
    print(f"  {Colors.CYAN}pmdot build --only pmdot_aseprite,godot_editor{Colors.END}")
    print(f"  {Colors.CYAN}pmdot --project create 2d px320 mvc{Colors.END}")
    print(f"  {Colors.CYAN}pmdot --project create 2d-plat px640 feature --path D:\\MyGame{Colors.END}")
    print(f"  {Colors.CYAN}pmdot run --path D:\\MyGame{Colors.END}")
    print(f"  {Colors.CYAN}pmdot bench{Colors.END}")
    print(f"\n  See {Colors.CYAN}architecture-guidelines/cli_reference.md{Colors.END} for full documentation.")


def main():
    if len(sys.argv) < 2:
        print_help()
        sys.exit(0)

    raw_arg = sys.argv[1]
    arg = raw_arg.lower()
    extra = sys.argv[2:]

    # Handle --project flag
    if arg == "--project":
        if len(extra) < 1:
            print_error("Usage: pmdot --project create <type> <px_preset> <architecture_pattern>")
            sys.exit(1)
        subcmd = extra[0].lower()
        if subcmd == "create":
            cmd_project_create(extra[1:])
        else:
            print_error(f"Unknown project subcommand: '{subcmd}'. Use 'create'.")
            sys.exit(1)
    elif raw_arg == "-B" or arg == "bench":
        cmd_bench()
    elif arg in ["install", "-i"]:
        cmd_install()
    elif arg in ["version", "-v"]:
        cmd_version()
    elif arg in ["update", "-u"]:
        cmd_update()
    elif arg in ["build", "-b"]:
        cmd_build(extra)
    elif arg in ["run", "-r"]:
        cmd_run(extra)
    elif arg in ["doctor", "-d"]:
        cmd_doctor()
    elif arg in ["clean", "-c"]:
        cmd_clean()
    elif arg in ["help", "-h", "--help"]:
        print_help()
    else:
        print_error(f"Unknown command: {arg}")
        print_help()
        sys.exit(1)


if __name__ == "__main__":
    main()
