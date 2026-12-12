/**************************************************************************/
/*  pm_project_presets.cpp                                                */
/**************************************************************************/

#include "pm_project_presets.h"

#include "core/io/dir_access.h"
#include "editor/editor_settings.h"

namespace PMProjectPresets {

static PixelPresetDef _px(PixelPresetId p_id, const char *p_tag, const char *p_label_utf8, int p_vp_w, int p_vp_h, int p_win_w, int p_win_h, int p_scale) {
	PixelPresetDef d;
	d.id = p_id;
	d.tag = p_tag;
	d.label = p_label_utf8;
	d.vp_w = p_vp_w;
	d.vp_h = p_vp_h;
	d.win_w = p_win_w;
	d.win_h = p_win_h;
	d.scale = p_scale;
	return d;
}

const Vector<PixelPresetDef> &get_pixel_presets() {
	static Vector<PixelPresetDef> presets;
	if (presets.is_empty()) {
		PixelPresetDef none;
		none.label = "None (Standard 2D/3D)";
		none.translatable_label = true;
		presets.push_back(none);
		presets.push_back(_px(PIXEL_PRESET_128, "px128", "px128 — Ultra Retro (128×72 • 10x)", 128, 72, 1280, 720, 10));
		presets.push_back(_px(PIXEL_PRESET_256, "px256", "px256 — Retro Low (256×144 • 5x)", 256, 144, 1280, 720, 5));
		presets.push_back(_px(PIXEL_PRESET_320, "px320", "px320 — Retro Standard (320×180 • 4x)", 320, 180, 1280, 720, 4));
		presets.push_back(_px(PIXEL_PRESET_480, "px480", "px480 — Retro HD (480×270 • 3x)", 480, 270, 1440, 810, 3));
		presets.push_back(_px(PIXEL_PRESET_640, "px640", "px640 — Modern Pixel Art (640×360 • 3x)", 640, 360, 1920, 1080, 3));
	}
	return presets;
}

const PixelPresetDef &get_pixel_preset(int p_index) {
	const Vector<PixelPresetDef> &presets = get_pixel_presets();
	if (p_index < 0 || p_index >= presets.size()) {
		return presets[PIXEL_PRESET_NONE];
	}
	return presets[p_index];
}

String detect_pixel_preset_tag(int p_vp_w, int p_vp_h) {
	for (const PixelPresetDef &d : get_pixel_presets()) {
		if (d.id != PIXEL_PRESET_NONE && d.vp_w == p_vp_w && d.vp_h == p_vp_h) {
			return d.tag;
		}
	}
	return String();
}

String format_pixel_preset_preview(const PixelPresetDef &p_preset) {
	return String::utf8("Viewport: ") + itos(p_preset.vp_w) + String::utf8("×") + itos(p_preset.vp_h) +
			String::utf8(" • Window: ") + itos(p_preset.win_w) + String::utf8("×") + itos(p_preset.win_h) +
			" (" + itos(p_preset.scale) + String::utf8("x) • Nearest-Neighbor");
}

String format_pixel_preset_badge(const PixelPresetDef &p_preset) {
	if (p_preset.id == PIXEL_PRESET_NONE) {
		return "1152x648";
	}
	return itos(p_preset.vp_w) + String::utf8("×") + itos(p_preset.vp_h) + String::utf8(" • ") + itos(p_preset.scale) + "x";
}

static ArchPatternDef _arch(ArchPatternId p_id, const char *p_label, const char *p_badge, bool p_translatable, const Vector<String> &p_folders) {
	ArchPatternDef d;
	d.id = p_id;
	d.label = p_label;
	d.short_badge = p_badge;
	d.translatable_label = p_translatable;
	d.folders = p_folders;
	return d;
}

const Vector<ArchPatternDef> &get_arch_patterns() {
	static Vector<ArchPatternDef> patterns;
	if (patterns.is_empty()) {
		patterns.push_back(_arch(ARCH_MINIMAL, "Minimal (Quick Prototype)", "Minimal", true,
				{ "assets/sprites", "assets/audio", "scenes", "scripts" }));
		patterns.push_back(_arch(ARCH_MVC, "MVC (Model-View-Controller)", "MVC", false,
				{ "assets/sprites/characters", "assets/sprites/environment", "assets/sprites/ui", "assets/audio/sfx", "assets/audio/music", "assets/fonts", "assets/shaders", "models", "views/scenes", "views/ui", "controllers", "autoload" }));
		patterns.push_back(_arch(ARCH_FEATURE_BASED, "Feature-Based", "Feature-Based", false,
				{ "features/player/scenes", "features/player/scripts", "features/player/sprites", "features/ui/scenes", "features/ui/scripts", "features/world/scenes", "features/world/tilesets", "shared/assets/audio", "shared/scripts", "autoload" }));
		patterns.push_back(_arch(ARCH_LAYERED, "Layered (Presentation / Domain / Data)", "Layered", false,
				{ "presentation/scenes", "presentation/ui", "presentation/sprites", "domain/entities", "domain/systems", "data/save", "data/config", "assets/audio", "autoload" }));
		patterns.push_back(_arch(ARCH_ECS, "ECS (Entity-Component-System)", "ECS", false,
				{ "entities", "components/physics", "components/rendering", "components/input", "systems", "resources/sprites", "resources/audio", "scenes/levels", "scenes/ui", "autoload" }));
	}
	return patterns;
}

const ArchPatternDef &get_arch_pattern(int p_index) {
	const Vector<ArchPatternDef> &patterns = get_arch_patterns();
	if (p_index < 0 || p_index >= patterns.size()) {
		return patterns[ARCH_MINIMAL];
	}
	return patterns[p_index];
}

static ScriptLangDef _lang(ScriptLangId p_id, const char *p_label, const char *p_badge, bool p_translatable, bool p_dotnet, const Vector<String> &p_tags) {
	ScriptLangDef d;
	d.id = p_id;
	d.label = p_label;
	d.short_badge = p_badge;
	d.translatable_label = p_translatable;
	d.uses_dotnet = p_dotnet;
	d.tags = p_tags;
	return d;
}

const Vector<ScriptLangDef> &get_script_languages() {
	static Vector<ScriptLangDef> langs;
	if (langs.is_empty()) {
		langs.push_back(_lang(LANG_CSHARP, "C# (.NET)", "C#", false, true, { "csharp" }));
		langs.push_back(_lang(LANG_CPP, "C++ (GDExtension)", "C++", false, false, { "cpp" }));
		langs.push_back(_lang(LANG_CSHARP_CPP, "C# + C++", "C# + C++", false, true, { "csharp", "cpp" }));
		langs.push_back(_lang(LANG_PMDOT_NONE, "PMDoT (No Initial Script)", "PMDoT", true, false, {}));
	}
	return langs;
}

const ScriptLangDef &get_script_language(int p_index) {
	const Vector<ScriptLangDef> &langs = get_script_languages();
	if (p_index < 0 || p_index >= langs.size()) {
		return langs[LANG_CSHARP];
	}
	return langs[p_index];
}

const Vector<ProjectTemplateDef> &get_project_templates() {
	static Vector<ProjectTemplateDef> templates;
	if (templates.is_empty()) {
		templates.push_back({ "Pixel Art Retro (320x180)",
				"Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.",
				PIXEL_PRESET_320, ARCH_MVC, LANG_CSHARP, false, "pixel-art, px320, 2d, mvc" });
		templates.push_back({ "Pixel HD Action (480x270)",
				"Crisp modern pixel art with extra vertical room. Organized by independent game features.",
				PIXEL_PRESET_480, ARCH_FEATURE_BASED, LANG_CSHARP, false, "pixel-art, px480, action, 2d" });
		templates.push_back({ "Top-Down RPG (256x144)",
				"Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.",
				PIXEL_PRESET_256, ARCH_ECS, LANG_CSHARP, false, "pixel-art, px256, rpg, ecs" });
		templates.push_back({ "Ultra Retro Jam (128x72)",
				"Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.",
				PIXEL_PRESET_128, ARCH_MINIMAL, LANG_PMDOT_NONE, false, "pixel-art, px128, jam, 2d" });
		templates.push_back({ "Modern Pixel Art (640x360)",
				"High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.",
				PIXEL_PRESET_640, ARCH_LAYERED, LANG_CSHARP_CPP, false, "pixel-art, px640, layered" });
		templates.push_back({ "3D Desktop Core (Forward+)",
				"Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.",
				PIXEL_PRESET_NONE, ARCH_MVC, LANG_CSHARP, true, "3d, forward-plus" });
	}
	return templates;
}

String get_default_projects_dir() {
	String dir = EDITOR_GET("filesystem/directories/default_project_path");
	if (dir.is_empty()) {
		Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		dir = d->get_current_dir();
	}
	return dir;
}

} // namespace PMProjectPresets
