/**************************************************************************/
/*  new_project_view.cpp                                                  */
/**************************************************************************/

#include "new_project_view.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/os.h"
#include "editor/editor_settings.h"
#include "editor/editor_string_names.h"
#include "editor/editor_vcs_interface.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_icons.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/check_box.h"
#include "scene/gui/check_button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/separator.h"

void NewProjectView::_update_target_auto_dir() {
	String new_auto_dir = OS::get_singleton()->get_safe_dir_name(project_name->get_text().strip_edges());
	if (new_auto_dir.is_empty()) {
		new_auto_dir = "NewGameProject";
	}
	if (create_dir->is_pressed()) {
		String target = project_path->get_text();
		if (target.get_file() == auto_dir) {
			target = target.get_base_dir().path_join(new_auto_dir);
		}
		project_path->set_text(target);
	}
	auto_dir = new_auto_dir;
}

void NewProjectView::_create_dir_toggled(bool p_pressed) {
	String target = project_path->get_text();
	if (p_pressed) {
		target = target.path_join(last_custom_dir.is_empty() ? auto_dir : last_custom_dir);
	} else {
		target = target.rstrip("/\\");
		last_custom_dir = (target.get_file() == auto_dir) ? "" : target.get_file();
		target = target.get_base_dir();
	}
	project_path->set_text(target);
	_validate_path();
}

void NewProjectView::_validate_path() {
	bool ok = true;
	if (project_name->get_text().strip_edges().is_empty()) {
		msg_label->set_text(TTR("It would be a good idea to name your project."));
		msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
		ok = false;
	} else {
		String path = project_path->get_text().simplify_path();
		Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		if (path.is_empty() || path.is_relative_path()) {
			msg_label->set_text(TTR("The path specified is invalid."));
			msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
			ok = false;
		} else if (create_dir->is_pressed() && !d->dir_exists(path.get_base_dir())) {
			msg_label->set_text(TTR("The parent directory of the path specified doesn't exist."));
			msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
			ok = false;
		} else if (!create_dir->is_pressed() && !d->dir_exists(path)) {
			msg_label->set_text(TTR("The path specified doesn't exist."));
			msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
			ok = false;
		} else {
			msg_label->set_text(String::utf8("● ") + TTR("Ready"));
			msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::accent_green());
		}
	}
	create_btn->set_disabled(!ok);
}

void NewProjectView::_browse_path() {
	String path = project_path->get_text();
	if (path.is_empty()) {
		path = EDITOR_GET("filesystem/directories/default_project_path");
	}
	fdialog->set_current_dir(create_dir->is_pressed() ? path.get_base_dir() : path);
	fdialog->set_title(TTR("Select a Folder"));
	fdialog->popup_file_dialog();
}

void NewProjectView::_path_selected(const String &p_path) {
	if (create_dir->is_pressed()) {
		project_path->set_text(p_path.path_join(project_path->get_text().get_file()));
	} else {
		project_path->set_text(p_path);
	}
	_validate_path();
}

void NewProjectView::_renderer_selected() {
	if (renderer_group.is_null() || !renderer_group->get_pressed_button()) {
		return;
	}
	String method = renderer_group->get_pressed_button()->get_meta(SNAME("rendering_method"));
	if (method == "forward_plus") {
		renderer_info->set_text(String::utf8("• ") + TTR("Supports desktop platforms.") + String::utf8("\n• ") + TTR("Advanced 3D graphics available.") + String::utf8("\n• ") + TTR("Uses RenderingDevice backend."));
	} else {
		renderer_info->set_text(String::utf8("• ") + TTR("Supports desktop platforms.") + String::utf8("\n• ") + TTR("Fastest rendering of 2D & Pixel Art scenes.") + String::utf8("\n• ") + TTR("Uses OpenGL 3 backend."));
	}
}

void NewProjectView::_pixel_preset_selected(int p_idx) {
	switch (p_idx) {
		case 1:
			pixel_preset_preview->set_text(String::utf8("Viewport: 128×72 • Window: 1280×720 (10x) • Nearest-Neighbor"));
			break;
		case 2:
			pixel_preset_preview->set_text(String::utf8("Viewport: 256×144 • Window: 1280×720 (5x) • Nearest-Neighbor"));
			break;
		case 3:
			pixel_preset_preview->set_text(String::utf8("Viewport: 320×180 • Window: 1280×720 (4x) • Nearest-Neighbor"));
			break;
		case 4:
			pixel_preset_preview->set_text(String::utf8("Viewport: 480×270 • Window: 1440×810 (3x) • Nearest-Neighbor"));
			break;
		case 5:
			pixel_preset_preview->set_text(String::utf8("Viewport: 640×360 • Window: 1920×1080 (3x) • Nearest-Neighbor"));
			break;
		default:
			pixel_preset_preview->set_text(TTR("Default resolution 1152x648 (No Pixel Art preset)"));
			break;
	}
}

void NewProjectView::_create_pressed() {
	String path = project_path->get_text().simplify_path();
	if (create_dir->is_pressed()) {
		Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		if (!d->dir_exists(path) && d->make_dir_recursive(path) != OK) {
			msg_label->set_text(TTR("Couldn't create project directory, check permissions."));
			msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
			return;
		}
	}

	PackedStringArray project_features = ProjectSettings::get_required_features();
	ProjectSettings::CustomMap initial_settings;

	String renderer_type = renderer_group->get_pressed_button()->get_meta(SNAME("rendering_method"));
	initial_settings["rendering/renderer/rendering_method"] = renderer_type;
	if (renderer_type == "forward_plus") {
		project_features.push_back("Forward Plus");
	} else {
		project_features.push_back("GL Compatibility");
	}

	project_features.sort();
	initial_settings["application/config/features"] = project_features;
	initial_settings["application/config/name"] = project_name->get_text().strip_edges();
	initial_settings["application/config/icon"] = "res://icon.svg";

	PackedStringArray auto_tags;
	int preset_idx = pixel_preset_option->get_selected();
	if (preset_idx > 0 && preset_idx < 6) {
		struct PresetCfg {
			int vp_w, vp_h, win_w, win_h;
			const char *tag;
		};
		static const PresetCfg presets[] = {
			{ 0, 0, 0, 0, "" },
			{ 128, 72, 1280, 720, "px128" },
			{ 256, 144, 1280, 720, "px256" },
			{ 320, 180, 1280, 720, "px320" },
			{ 480, 270, 1440, 810, "px480" },
			{ 640, 360, 1920, 1080, "px640" },
		};
		const PresetCfg &pc = presets[preset_idx];
		initial_settings["display/window/size/viewport_width"] = pc.vp_w;
		initial_settings["display/window/size/viewport_height"] = pc.vp_h;
		initial_settings["display/window/size/window_width_override"] = pc.win_w;
		initial_settings["display/window/size/window_height_override"] = pc.win_h;
		initial_settings["display/window/stretch/mode"] = "viewport";
		initial_settings["rendering/textures/canvas_textures/default_texture_filter"] = 0;
		auto_tags.push_back("pixel-art");
		auto_tags.push_back(pc.tag);
	}

	int lang_idx = language_option->get_selected();
	if (lang_idx == 0) {
		initial_settings["dotnet/project/assembly_name"] = project_name->get_text().strip_edges().replace(" ", "");
		auto_tags.push_back("csharp");
	} else if (lang_idx == 1) {
		auto_tags.push_back("cpp");
	} else if (lang_idx == 2) {
		initial_settings["dotnet/project/assembly_name"] = project_name->get_text().strip_edges().replace(" ", "");
		auto_tags.push_back("csharp");
		auto_tags.push_back("cpp");
	}

	if (!initial_tags_edit->get_text().strip_edges().is_empty()) {
		PackedStringArray user_tags = initial_tags_edit->get_text().split(",", false);
		for (const String &t : user_tags) {
			String clean = t.strip_edges().to_lower().replace(" ", "-");
			if (!clean.is_empty() && !auto_tags.has(clean)) {
				auto_tags.push_back(clean);
			}
		}
	}
	if (!auto_tags.is_empty()) {
		auto_tags.sort();
		initial_settings["application/config/tags"] = auto_tags;
	}

	Error err = ProjectSettings::get_singleton()->save_custom(path.path_join("project.godot"), initial_settings, Vector<String>(), false);
	if (err != OK) {
		msg_label->set_text(TTR("Couldn't create project.godot in project path."));
		msg_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
		return;
	}

	Vector<String> arch_folders;
	switch (arch_pattern_option->get_selected()) {
		case 1:
			arch_folders = { "assets/sprites/characters", "assets/sprites/environment", "assets/sprites/ui", "assets/audio/sfx", "assets/audio/music", "assets/fonts", "assets/shaders", "models", "views/scenes", "views/ui", "controllers", "autoload" };
			break;
		case 2:
			arch_folders = { "features/player/scenes", "features/player/scripts", "features/player/sprites", "features/ui/scenes", "features/ui/scripts", "features/world/scenes", "features/world/tilesets", "shared/assets/audio", "shared/scripts", "autoload" };
			break;
		case 3:
			arch_folders = { "presentation/scenes", "presentation/ui", "presentation/sprites", "domain/entities", "domain/systems", "data/save", "data/config", "assets/audio", "autoload" };
			break;
		case 4:
			arch_folders = { "entities", "components/physics", "components/rendering", "components/input", "systems", "resources/sprites", "resources/audio", "scenes/levels", "scenes/ui", "autoload" };
			break;
		default:
			arch_folders = { "assets/sprites", "assets/audio", "scenes", "scripts" };
			break;
	}
	{
		Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		for (const String &folder : arch_folders) {
			da->make_dir_recursive(path.path_join(folder));
		}
	}

	Ref<FileAccess> fa_icon = FileAccess::open(path.path_join("icon.svg"), FileAccess::WRITE, &err);
	if (err == OK) {
		fa_icon->store_string(get_default_project_icon());
	}

	EditorVCSInterface::create_vcs_metadata_files(EditorVCSInterface::VCSMetadata(vcs_option->get_selected()), path);
	emit_signal(SNAME("project_created"), path);
}

void NewProjectView::_cancel_pressed() {
	emit_signal(SNAME("canceled"));
}

void NewProjectView::reset_form() {
	project_name->set_text(TTR("New Game Project"));
	String fav_dir = EDITOR_GET("filesystem/directories/default_project_path");
	if (fav_dir.is_empty()) {
		Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
		fav_dir = d->get_current_dir();
	}
	project_path->set_text(fav_dir);
	auto_dir = "";
	last_custom_dir = "";
	_update_target_auto_dir();
	if (create_dir->is_pressed()) {
		_create_dir_toggled(true);
	}
	_validate_path();
	callable_mp((Control *)project_name, &Control::grab_focus).call_deferred();
	callable_mp(project_name, &LineEdit::select_all).call_deferred();
}

void NewProjectView::apply_template(int p_preset_idx, int p_arch_idx, int p_lang_idx, bool p_forward_plus, const String &p_tags) {
	if (p_preset_idx >= 0 && p_preset_idx < pixel_preset_option->get_item_count()) {
		pixel_preset_option->select(p_preset_idx);
		_pixel_preset_selected(p_preset_idx);
	}
	if (p_arch_idx >= 0 && p_arch_idx < arch_pattern_option->get_item_count()) {
		arch_pattern_option->select(p_arch_idx);
	}
	if (p_lang_idx >= 0 && p_lang_idx < language_option->get_item_count()) {
		language_option->select(p_lang_idx);
	}
	initial_tags_edit->set_text(p_tags);
	if (renderer_group.is_valid()) {
		String target_method = p_forward_plus ? "forward_plus" : "gl_compatibility";
		List<BaseButton *> btns;
		renderer_group->get_buttons(&btns);
		for (BaseButton *b : btns) {
			if (b && b->get_meta(SNAME("rendering_method")) == target_method) {
				b->set_pressed(true);
				_renderer_selected();
				break;
			}
		}
	}
}

void NewProjectView::update_translations() {
	header_title->set_text(TTR("New PMDoT Project"));
	header_subtitle->set_text(TTR("Start with a curated Pixel Art preset, folder architecture and language configuration."));
	if (name_label) {
		name_label->set_text(TTR("Project Name:"));
	}
	if (path_label) {
		path_label->set_text(TTR("Project Path:"));
	}
	if (create_dir) {
		create_dir->set_text(TTR("Create Folder"));
	}
	if (preset_label) {
		preset_label->set_text(TTR("Pixel Art Preset:"));
	}
	if (arch_label) {
		arch_label->set_text(TTR("Architecture:"));
	}
	if (lang_label) {
		lang_label->set_text(TTR("Language:"));
	}
	if (tags_label) {
		tags_label->set_text(TTR("Initial Tags:"));
	}
	if (vcs_label) {
		vcs_label->set_text(TTR("Version Control:"));
	}
	if (renderer_label) {
		renderer_label->set_text(TTR("Renderer:"));
	}
	if (pixel_preset_option && pixel_preset_option->get_item_count() > 0) {
		pixel_preset_option->set_item_text(0, TTR("None (Standard 2D/3D)"));
	}
	if (arch_pattern_option && arch_pattern_option->get_item_count() > 0) {
		arch_pattern_option->set_item_text(0, TTR("Minimal (Quick Prototype)"));
	}
	if (language_option && language_option->get_item_count() > 3) {
		language_option->set_item_text(3, TTR("PMDoT (No Initial Script)"));
	}
	if (vcs_option && vcs_option->get_item_count() > 0) {
		vcs_option->set_item_text(0, TTR("None"));
	}
	if (initial_tags_edit) {
		initial_tags_edit->set_placeholder(TTR("e.g. 2d, rpg, action (comma-separated)"));
	}
	create_btn->set_text(TTR("Create & Edit"));
	cancel_btn->set_text(TTR("Cancel"));
	browse_btn->set_text(TTR("Browse"));
	_pixel_preset_selected(pixel_preset_option->get_selected());
	_renderer_selected();
	_validate_path();
}

void NewProjectView::apply_styles() {
	if (is_inside_tree()) {
		header_title->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
		browse_btn->set_icon(get_editor_theme_icon(SNAME("FolderBrowse")));
		create_btn->set_icon(get_editor_theme_icon(SNAME("Add")));
	}
	PMThemeTokens::style_accent_green_button(create_btn);
	PMThemeTokens::style_secondary_button(cancel_btn);
	PMThemeTokens::style_secondary_button(browse_btn);
	create_btn->set_custom_minimum_size(Size2(190 * EDSCALE, 44 * EDSCALE));
	cancel_btn->set_custom_minimum_size(Size2(140 * EDSCALE, 44 * EDSCALE));
	browse_btn->set_custom_minimum_size(Size2(120 * EDSCALE, 40 * EDSCALE));
}

void NewProjectView::_notification(int p_what) {
	if (p_what == NOTIFICATION_TRANSLATION_CHANGED) {
		update_translations();
	} else if (p_what == NOTIFICATION_THEME_CHANGED) {
		apply_styles();
	}
}

void NewProjectView::_bind_methods() {
	ADD_SIGNAL(MethodInfo("project_created", PropertyInfo(Variant::STRING, "path")));
	ADD_SIGNAL(MethodInfo("canceled"));
}

NewProjectView::NewProjectView() {
	set_horizontal_scroll_mode(SCROLL_MODE_DISABLED);

	MarginContainer *center_margin = memnew(MarginContainer);
	center_margin->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_margin->add_theme_constant_override("margin_left", Math::round(24 * EDSCALE));
	center_margin->add_theme_constant_override("margin_right", Math::round(24 * EDSCALE));
	center_margin->add_theme_constant_override("margin_top", Math::round(16 * EDSCALE));
	center_margin->add_theme_constant_override("margin_bottom", Math::round(24 * EDSCALE));
	add_child(center_margin);

	HBoxContainer *center_hb = memnew(HBoxContainer);
	center_hb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_margin->add_child(center_hb);

	Control *left_sp = memnew(Control);
	left_sp->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_hb->add_child(left_sp);

	PanelContainer *card = memnew(PanelContainer);
	card->set_custom_minimum_size(Size2(760 * EDSCALE, 0));
	card->add_theme_style_override(SceneStringName(panel), PMThemeTokens::make_stylebox(PMThemeTokens::bg_surface(), PMThemeTokens::border_hairline(), 1, 12, 28, 24));
	center_hb->add_child(card);

	Control *right_sp = memnew(Control);
	right_sp->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_hb->add_child(right_sp);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	card->add_child(vb);

	header_title = memnew(Label);
	header_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(22 * EDSCALE));
	header_title->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	vb->add_child(header_title);

	header_subtitle = memnew(Label);
	header_subtitle->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	header_subtitle->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	header_subtitle->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	vb->add_child(header_subtitle);

	vb->add_child(memnew(HSeparator));

	// Project Name
	name_label = memnew(Label);
	vb->add_child(name_label);
	project_name = memnew(LineEdit);
	project_name->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	project_name->add_theme_font_size_override(SceneStringName(font_size), Math::round(15 * EDSCALE));
	project_name->connect(SceneStringName(text_changed), callable_mp(this, &NewProjectView::_update_target_auto_dir).unbind(1));
	project_name->connect(SceneStringName(text_changed), callable_mp(this, &NewProjectView::_validate_path).unbind(1));
	vb->add_child(project_name);

	// Project Path
	HBoxContainer *path_top = memnew(HBoxContainer);
	vb->add_child(path_top);
	path_label = memnew(Label);
	path_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	path_top->add_child(path_label);

	create_dir = memnew(CheckButton);
	create_dir->set_pressed(true);
	create_dir->connect("toggled", callable_mp(this, &NewProjectView::_create_dir_toggled));
	path_top->add_child(create_dir);

	HBoxContainer *path_hb = memnew(HBoxContainer);
	path_hb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	vb->add_child(path_hb);
	project_path = memnew(LineEdit);
	project_path->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	project_path->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	project_path->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	project_path->connect(SceneStringName(text_changed), callable_mp(this, &NewProjectView::_validate_path).unbind(1));
	path_hb->add_child(project_path);

	browse_btn = memnew(PMCenteredButton);
	browse_btn->connect(SceneStringName(pressed), callable_mp(this, &NewProjectView::_browse_path));
	PMThemeTokens::attach_button_feedback(browse_btn);
	path_hb->add_child(browse_btn);

	msg_label = memnew(Label);
	msg_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	vb->add_child(msg_label);

	vb->add_child(memnew(HSeparator));

	auto add_row = [&](Label **r_label, Control *p_ctrl) {
		HBoxContainer *row = memnew(HBoxContainer);
		row->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
		vb->add_child(row);
		*r_label = memnew(Label);
		(*r_label)->set_custom_minimum_size(Size2(170 * EDSCALE, 0));
		row->add_child(*r_label);
		p_ctrl->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		p_ctrl->set_custom_minimum_size(Size2(0, 38 * EDSCALE));
		row->add_child(p_ctrl);
	};

	pixel_preset_option = memnew(OptionButton);
	pixel_preset_option->add_item(TTR("None (Standard 2D/3D)"));
	pixel_preset_option->add_item(String::utf8("px128 — Ultra Retro (128×72 • 10x)"));
	pixel_preset_option->add_item(String::utf8("px256 — Retro Low (256×144 • 5x)"));
	pixel_preset_option->add_item(String::utf8("px320 — Retro Standard (320×180 • 4x)"));
	pixel_preset_option->add_item(String::utf8("px480 — Retro HD (480×270 • 3x)"));
	pixel_preset_option->add_item(String::utf8("px640 — Modern Pixel Art (640×360 • 3x)"));
	pixel_preset_option->select(3);
	pixel_preset_option->connect(SceneStringName(item_selected), callable_mp(this, &NewProjectView::_pixel_preset_selected));
	add_row(&preset_label, pixel_preset_option);

	pixel_preset_preview = memnew(Label);
	pixel_preset_preview->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::primary_purple_light());
	pixel_preset_preview->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	vb->add_child(pixel_preset_preview);

	arch_pattern_option = memnew(OptionButton);
	arch_pattern_option->add_item(TTR("Minimal (Quick Prototype)"));
	arch_pattern_option->add_item("MVC (Model-View-Controller)");
	arch_pattern_option->add_item("Feature-Based");
	arch_pattern_option->add_item("Layered (Presentation / Domain / Data)");
	arch_pattern_option->add_item("ECS (Entity-Component-System)");
	arch_pattern_option->select(1);
	add_row(&arch_label, arch_pattern_option);

	language_option = memnew(OptionButton);
	language_option->add_item("C# (.NET)");
	language_option->add_item("C++ (GDExtension)");
	language_option->add_item("C# + C++");
	language_option->add_item(TTR("PMDoT (No Initial Script)"));
	language_option->select(0);
	add_row(&lang_label, language_option);

	initial_tags_edit = memnew(LineEdit);
	add_row(&tags_label, initial_tags_edit);

	vcs_option = memnew(OptionButton);
	vcs_option->add_item(TTR("None"), (int)EditorVCSInterface::VCSMetadata::NONE);
	vcs_option->add_item("Git", (int)EditorVCSInterface::VCSMetadata::GIT);
	vcs_option->select((int)EditorVCSInterface::VCSMetadata::GIT);
	add_row(&vcs_label, vcs_option);

	// Renderer
	renderer_label = memnew(Label);
	vb->add_child(renderer_label);

	HBoxContainer *r_hb = memnew(HBoxContainer);
	r_hb->add_theme_constant_override("separation", Math::round(16 * EDSCALE));
	vb->add_child(r_hb);
	renderer_group.instantiate();

	VBoxContainer *r_btns = memnew(VBoxContainer);
	r_btns->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
	r_hb->add_child(r_btns);

	CheckBox *fwd_cb = memnew(CheckBox);
	fwd_cb->set_button_group(renderer_group);
	fwd_cb->set_text("Forward+");
	fwd_cb->set_meta(SNAME("rendering_method"), "forward_plus");
	fwd_cb->connect(SceneStringName(pressed), callable_mp(this, &NewProjectView::_renderer_selected));
	r_btns->add_child(fwd_cb);

	CheckBox *compat_cb = memnew(CheckBox);
	compat_cb->set_button_group(renderer_group);
	compat_cb->set_text("Compatibility");
	compat_cb->set_meta(SNAME("rendering_method"), "gl_compatibility");
	compat_cb->set_pressed(true);
	compat_cb->connect(SceneStringName(pressed), callable_mp(this, &NewProjectView::_renderer_selected));
	r_btns->add_child(compat_cb);

	renderer_info = memnew(Label);
	renderer_info->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	renderer_info->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	renderer_info->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	r_hb->add_child(renderer_info);

	vb->add_child(memnew(HSeparator));

	// Actions
	HBoxContainer *actions_hb = memnew(HBoxContainer);
	actions_hb->set_alignment(BoxContainer::ALIGNMENT_END);
	actions_hb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	vb->add_child(actions_hb);

	cancel_btn = memnew(PMCenteredButton);
	cancel_btn->connect(SceneStringName(pressed), callable_mp(this, &NewProjectView::_cancel_pressed));
	PMThemeTokens::attach_button_feedback(cancel_btn);
	actions_hb->add_child(cancel_btn);

	create_btn = memnew(PMCenteredButton);
	create_btn->connect(SceneStringName(pressed), callable_mp(this, &NewProjectView::_create_pressed));
	PMThemeTokens::attach_button_feedback(create_btn);
	actions_hb->add_child(create_btn);

	fdialog = memnew(EditorFileDialog);
	fdialog->set_previews_enabled(false);
	fdialog->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
	fdialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
	fdialog->connect("dir_selected", callable_mp(this, &NewProjectView::_path_selected));
	add_child(fdialog);

	update_translations();
	reset_form();
}
