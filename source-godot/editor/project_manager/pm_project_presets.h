/**************************************************************************/
/*  pm_project_presets.h                                                  */
/**************************************************************************/
/*  PMDoT Engine - Shared Pixel Art Presets, Architectures & Templates    */
/**************************************************************************/

#ifndef PM_PROJECT_PRESETS_H
#define PM_PROJECT_PRESETS_H

#include "core/string/ustring.h"
#include "core/templates/vector.h"

namespace PMProjectPresets {

enum PixelPresetId {
	PIXEL_PRESET_NONE = 0,
	PIXEL_PRESET_128 = 1,
	PIXEL_PRESET_256 = 2,
	PIXEL_PRESET_320 = 3,
	PIXEL_PRESET_480 = 4,
	PIXEL_PRESET_640 = 5,
	PIXEL_PRESET_MAX = 6,
};

enum ArchPatternId {
	ARCH_MINIMAL = 0,
	ARCH_MVC = 1,
	ARCH_FEATURE_BASED = 2,
	ARCH_LAYERED = 3,
	ARCH_ECS = 4,
	ARCH_MAX = 5,
};

enum ScriptLangId {
	LANG_CSHARP = 0,
	LANG_CPP = 1,
	LANG_CSHARP_CPP = 2,
	LANG_PMDOT_NONE = 3,
	LANG_MAX = 4,
};

struct PixelPresetDef {
	PixelPresetId id = PIXEL_PRESET_NONE;
	const char *tag = "";
	const char *label = ""; // UTF-8 display label
	bool translatable_label = false;
	int vp_w = 0;
	int vp_h = 0;
	int win_w = 0;
	int win_h = 0;
	int scale = 1;
};

struct ArchPatternDef {
	ArchPatternId id = ARCH_MINIMAL;
	const char *label = "";
	bool translatable_label = false;
	const char *short_badge = "";
	Vector<String> folders;
};

struct ScriptLangDef {
	ScriptLangId id = LANG_CSHARP;
	const char *label = "";
	bool translatable_label = false;
	const char *short_badge = "";
	bool uses_dotnet = false;
	Vector<String> tags;
};

struct ProjectTemplateDef {
	const char *title_key = "";
	const char *desc_key = "";
	PixelPresetId preset = PIXEL_PRESET_NONE;
	ArchPatternId arch = ARCH_MINIMAL;
	ScriptLangId lang = LANG_CSHARP;
	bool forward_plus = false;
	const char *default_tags = "";
};

const Vector<PixelPresetDef> &get_pixel_presets();
const PixelPresetDef &get_pixel_preset(int p_index);
String detect_pixel_preset_tag(int p_vp_w, int p_vp_h);
String format_pixel_preset_preview(const PixelPresetDef &p_preset);
String format_pixel_preset_badge(const PixelPresetDef &p_preset);

const Vector<ArchPatternDef> &get_arch_patterns();
const ArchPatternDef &get_arch_pattern(int p_index);

const Vector<ScriptLangDef> &get_script_languages();
const ScriptLangDef &get_script_language(int p_index);

const Vector<ProjectTemplateDef> &get_project_templates();
String format_template_arch_badge(const ProjectTemplateDef &p_tpl);

String get_default_projects_dir();

} // namespace PMProjectPresets

#endif // PM_PROJECT_PRESETS_H
