/**************************************************************************/
/*  project_detail_sidebar.cpp                                            */
/**************************************************************************/

#include "project_detail_sidebar.h"

#include "core/io/file_access.h"
#include "core/os/keyboard.h"
#include "editor/editor_settings.h"
#include "editor/editor_string_names.h"
#include "editor/project_manager/project_tag.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/animation/tween.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/flow_container.h"
#include "scene/gui/label.h"
#include "scene/gui/separator.h"
#include "scene/gui/texture_rect.h"
#include "scene/resources/image_texture.h"

void ProjectDetailSidebar::_on_tag_pressed(const String &p_tag) {
	emit_signal(SNAME("tag_clicked"), p_tag);
}

void ProjectDetailSidebar::_emit_action(const StringName &p_signal) {
	emit_signal(p_signal);
}

void ProjectDetailSidebar::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			apply_styles();
			update_icons();
		} break;
		case NOTIFICATION_TRANSLATION_CHANGED: {
			update_translations();
		} break;
	}
}

void ProjectDetailSidebar::_bind_methods() {
	ADD_SIGNAL(MethodInfo("edit_requested"));
	ADD_SIGNAL(MethodInfo("run_requested"));
	ADD_SIGNAL(MethodInfo("open_folder_requested"));
	ADD_SIGNAL(MethodInfo("rename_requested"));
	ADD_SIGNAL(MethodInfo("manage_tags_requested"));
	ADD_SIGNAL(MethodInfo("erase_requested"));
	ADD_SIGNAL(MethodInfo("erase_missing_requested"));
	ADD_SIGNAL(MethodInfo("tag_clicked", PropertyInfo(Variant::STRING, "tag")));
}

void ProjectDetailSidebar::apply_styles() {
	if (updating_styles) {
		return;
	}
	updating_styles = true;

	add_theme_style_override(SceneStringName(panel),
			PMThemeTokens::make_stylebox(PMThemeTokens::bg_surface(), PMThemeTokens::border_hairline(), 1, 10, 18, 18));

	if (icon_frame) {
		icon_frame->add_theme_style_override(SceneStringName(panel),
				PMThemeTokens::make_stylebox(PMThemeTokens::bg_base(), PMThemeTokens::border_hairline(), 1, 10, 4, 4));
	}

	if (path_panel) {
		path_panel->add_theme_style_override(SceneStringName(panel),
				PMThemeTokens::make_stylebox(PMThemeTokens::bg_base(), PMThemeTokens::border_hairline(), 1, 6, 8, 6));
	}

	title_label->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	title_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(18.5 * EDSCALE));
	title_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());

	path_label->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("source"), EditorStringName(EditorFonts)));
	path_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());

	PMThemeTokens::style_primary_purple_button(edit_btn);
	PMThemeTokens::style_accent_green_button(run_btn);
	PMThemeTokens::style_secondary_button(open_folder_btn);
	PMThemeTokens::style_secondary_button(rename_btn);
	PMThemeTokens::style_secondary_button(manage_tags_btn);
	PMThemeTokens::style_danger_button(erase_btn);
	PMThemeTokens::style_danger_button(erase_missing_btn);

	updating_styles = false;
}

void ProjectDetailSidebar::update_icons() {
	if (!is_inside_tree()) {
		return;
	}
	edit_btn->set_icon(get_editor_theme_icon(SNAME("Edit")));
	run_btn->set_icon(get_editor_theme_icon(SNAME("Play")));
	open_folder_btn->set_icon(get_editor_theme_icon(SNAME("FolderBrowse")));
	rename_btn->set_icon(get_editor_theme_icon(SNAME("Rename")));
	manage_tags_btn->set_icon(get_editor_theme_icon(SNAME("Script")));
	erase_btn->set_icon(get_editor_theme_icon(SNAME("Remove")));
	erase_missing_btn->set_icon(get_editor_theme_icon(SNAME("Clear")));
}

void ProjectDetailSidebar::update_translations() {
	edit_btn->set_text(TTR("Edit Project"));
	edit_btn->set_tooltip_text(TTR("Edit selected project (Enter)"));
	run_btn->set_text(TTR("Run"));
	run_btn->set_tooltip_text(TTR("Run selected project (F5)"));
	open_folder_btn->set_text(TTR("Open Folder"));
	open_folder_btn->set_tooltip_text(TTR("Show in File Manager"));
	rename_btn->set_text(TTR("Rename"));
	rename_btn->set_tooltip_text(TTR("Rename Project") + " (F2)");
	manage_tags_btn->set_text(TTR("Manage Tags"));
	manage_tags_btn->set_tooltip_text(TTR("Manage Project Tags"));
	erase_btn->set_text(TTR("Remove"));
	erase_btn->set_tooltip_text(TTR("Remove Project") + " (Del)");
	erase_missing_btn->set_text(TTR("Remove Missing"));
	erase_missing_btn->set_tooltip_text(TTR("Remove Missing Projects"));
}

void ProjectDetailSidebar::update_selection(const Vector<ProjectList::Item> &p_selected, bool p_any_missing) {
	bool empty_selection = p_selected.is_empty();
	bool is_missing = false;
	for (int i = 0; i < p_selected.size(); i++) {
		if (p_selected[i].missing) {
			is_missing = true;
			break;
		}
	}

	bool multi_selection = p_selected.size() > 1;

	erase_btn->set_disabled(empty_selection);
	edit_btn->set_disabled(empty_selection || is_missing);
	run_btn->set_disabled(empty_selection || is_missing);
	rename_btn->set_disabled(empty_selection || is_missing || multi_selection);
	manage_tags_btn->set_disabled(empty_selection || is_missing || multi_selection);
	open_folder_btn->set_disabled(empty_selection || is_missing || multi_selection);
	erase_missing_btn->set_disabled(!p_any_missing);
	erase_missing_btn->set_visible(p_any_missing);

	if (empty_selection) {
		last_project_path = "";
		has_selection = false;
		hide();
		return;
	}

	bool was_hidden = !is_visible();
	has_selection = true;
	show();

	// Show only actions valid for the current selection.
	bool can_edit_run = !is_missing;
	bool can_single_manage = !is_missing && !multi_selection;
	edit_btn->set_visible(can_edit_run);
	run_btn->set_visible(can_edit_run);
	open_folder_btn->set_visible(can_single_manage);
	rename_btn->set_visible(can_single_manage);
	manage_tags_btn->set_visible(can_single_manage);
	danger_sep->set_visible(can_edit_run || can_single_manage);

	const ProjectList::Item &item = p_selected[0];
	bool selection_changed = was_hidden || (last_project_path != item.path);
	last_project_path = item.path;

	if (selection_changed && is_inside_tree()) {
		if (fade_tween.is_valid()) {
			fade_tween->kill();
		}
		root_vb->set_modulate(Color(1, 1, 1, 0.0f));
		fade_tween = create_tween();
		fade_tween->set_trans(Tween::TRANS_CUBIC);
		fade_tween->set_ease(Tween::EASE_OUT);
		fade_tween->tween_property(root_vb, NodePath("modulate:a"), 1.0f, 0.16);
	}

	for (int i = 0; i < tags_flow->get_child_count(); i++) {
		tags_flow->get_child(i)->queue_free();
	}

	if (multi_selection) {
		String multi_title = vformat("%d %s", p_selected.size(), TTR("projects"));
		title_label->set_text(multi_title);
		title_label->set_tooltip_text(multi_title);
		meta_label->set_text("");
		meta_label->hide();
		if (is_missing) {
			status_label->set_text(String::utf8("● ") + TTR("Missing on disk"));
			status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
		} else {
			status_label->set_text(String::utf8("● ") + TTR("Ready"));
			status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::accent_green());
		}
		description_label->set_text(TTR("Multiple projects selected."));
		description_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		description_label->show();
		path_panel->hide();
		tags_flow->hide();
		if (is_inside_tree()) {
			icon_rect->set_texture(get_editor_theme_icon(SNAME("DefaultProjectIcon")));
		}
		return;
	}

	String display_title = !item.missing ? item.project_name : TTR("Missing Project");
	title_label->set_text(display_title);
	title_label->set_tooltip_text(display_title);

	PackedStringArray meta_parts;
	if (!item.project_type.is_empty()) {
		meta_parts.push_back(item.project_type);
	}
	if (!item.pixel_preset.is_empty()) {
		meta_parts.push_back(item.pixel_preset);
	}
	if (!item.language.is_empty()) {
		meta_parts.push_back(item.language);
	}
	if (!item.renderer.is_empty()) {
		meta_parts.push_back(item.renderer);
	}
	if (!item.git_branch.is_empty()) {
		meta_parts.push_back(String::utf8("⎇ ") + item.git_branch);
	}
	String meta_str = String::utf8(" • ").join(meta_parts);
	meta_label->set_text(meta_str);
	meta_label->set_visible(!meta_str.is_empty());

	if (item.missing) {
		status_label->set_text(String::utf8("● ") + TTR("Missing on disk"));
		status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
	} else if (item.grayed) {
		status_label->set_text(String::utf8("● ") + TTR("Incompatible version"));
		status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::warning_amber());
	} else {
		status_label->set_text(String::utf8("● ") + TTR("Ready"));
		status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::accent_green());
	}

	if (item.description.is_empty()) {
		description_label->set_text(TTR("No description set."));
		description_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_muted());
	} else {
		description_label->set_text(item.description);
		description_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	}
	description_label->show();

	path_label->set_text(item.path);
	path_label->set_tooltip_text(item.path);
	path_panel->set_tooltip_text(item.path);
	path_panel->set_visible(!item.path.is_empty());

	Ref<Texture2D> icon_tex = is_inside_tree() ? get_editor_theme_icon(SNAME("DefaultProjectIcon")) : Ref<Texture2D>();
	if (!item.icon.is_empty() && !item.icon.begins_with("uid://")) {
		String file_path = item.icon.replace_first("res://", item.path + "/");
		if (FileAccess::exists(file_path)) {
			Ref<Image> img;
			img.instantiate();
			if (img->load(file_path) == OK) {
				img->resize(64 * EDSCALE, 64 * EDSCALE, Image::INTERPOLATE_NEAREST);
				icon_tex = ImageTexture::create_from_image(img);
			}
		}
	}
	icon_rect->set_texture(icon_tex);

	for (const String &tag : item.tags) {
		ProjectTag *t = memnew(ProjectTag(tag));
		tags_flow->add_child(t);
		t->connect_button_to(callable_mp(this, &ProjectDetailSidebar::_on_tag_pressed).bind(tag));
	}
	tags_flow->set_visible(!item.tags.is_empty());
}

ProjectDetailSidebar::ProjectDetailSidebar() {
	set_custom_minimum_size(Size2(320 * EDSCALE, 0));
	hide();

	root_vb = memnew(VBoxContainer);
	root_vb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	root_vb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	add_child(root_vb);

	details_vb = memnew(VBoxContainer);
	details_vb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	details_vb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	root_vb->add_child(details_vb);

	HBoxContainer *preview_hb = memnew(HBoxContainer);
	preview_hb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	preview_hb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	details_vb->add_child(preview_hb);

	icon_frame = memnew(PanelContainer);
	icon_frame->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
	preview_hb->add_child(icon_frame);

	icon_rect = memnew(TextureRect);
	icon_rect->set_custom_minimum_size(Size2(52, 52) * EDSCALE);
	icon_rect->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	icon_rect->set_stretch_mode(TextureRect::STRETCH_KEEP_ASPECT_CENTERED);
	icon_frame->add_child(icon_rect);

	VBoxContainer *preview_title_vb = memnew(VBoxContainer);
	preview_title_vb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	preview_title_vb->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
	preview_title_vb->add_theme_constant_override("separation", Math::round(2 * EDSCALE));
	preview_hb->add_child(preview_title_vb);

	title_label = memnew(Label);
	title_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	title_label->set_custom_minimum_size(Size2(1, 0));
	title_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	title_label->set_mouse_filter(Control::MOUSE_FILTER_PASS);
	preview_title_vb->add_child(title_label);

	status_label = memnew(Label);
	status_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	preview_title_vb->add_child(status_label);

	meta_label = memnew(Label);
	meta_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	meta_label->set_custom_minimum_size(Size2(1, 0));
	meta_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	meta_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	meta_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	details_vb->add_child(meta_label);

	description_label = memnew(Label);
	description_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	description_label->set_custom_minimum_size(Size2(1, 0));
	description_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	description_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	description_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	details_vb->add_child(description_label);

	path_panel = memnew(PanelContainer);
	path_panel->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	path_panel->set_mouse_filter(Control::MOUSE_FILTER_PASS);
	details_vb->add_child(path_panel);

	path_label = memnew(Label);
	path_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	path_label->set_custom_minimum_size(Size2(1, 0));
	path_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(12.5 * EDSCALE));
	path_label->set_autowrap_mode(TextServer::AUTOWRAP_ARBITRARY);
	path_label->set_mouse_filter(Control::MOUSE_FILTER_PASS);
	path_panel->add_child(path_label);

	tags_flow = memnew(HFlowContainer);
	tags_flow->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	tags_flow->add_theme_constant_override("h_separation", Math::round(4 * EDSCALE));
	tags_flow->add_theme_constant_override("v_separation", Math::round(4 * EDSCALE));
	details_vb->add_child(tags_flow);

	top_sep = memnew(HSeparator);
	root_vb->add_child(top_sep);

	edit_btn = memnew(PMCenteredButton);
	edit_btn->set_shortcut(ED_SHORTCUT("project_manager/edit_project", TTR("Edit Project"), KeyModifierMask::CMD_OR_CTRL | Key::E));
	edit_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("edit_requested")));
	PMThemeTokens::attach_button_feedback(edit_btn);
	root_vb->add_child(edit_btn);

	run_btn = memnew(PMCenteredButton);
	run_btn->set_shortcut(ED_SHORTCUT("project_manager/run_project", TTR("Run Project"), KeyModifierMask::CMD_OR_CTRL | Key::R));
	run_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("run_requested")));
	PMThemeTokens::attach_button_feedback(run_btn);
	root_vb->add_child(run_btn);

	open_folder_btn = memnew(PMCenteredButton);
	open_folder_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("open_folder_requested")));
	PMThemeTokens::attach_button_feedback(open_folder_btn);
	root_vb->add_child(open_folder_btn);

	rename_btn = memnew(PMCenteredButton);
	rename_btn->set_shortcut(ED_SHORTCUT("project_manager/rename_project", TTR("Rename Project"), Key::F2));
	rename_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("rename_requested")));
	PMThemeTokens::attach_button_feedback(rename_btn);
	root_vb->add_child(rename_btn);

	manage_tags_btn = memnew(PMCenteredButton);
	manage_tags_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("manage_tags_requested")));
	PMThemeTokens::attach_button_feedback(manage_tags_btn);
	root_vb->add_child(manage_tags_btn);

	danger_sep = memnew(HSeparator);
	root_vb->add_child(danger_sep);

	erase_btn = memnew(PMCenteredButton);
	erase_btn->set_shortcut(ED_SHORTCUT("project_manager/remove_project", TTR("Remove Project"), Key::KEY_DELETE));
	erase_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("erase_requested")));
	PMThemeTokens::attach_button_feedback(erase_btn);
	root_vb->add_child(erase_btn);

	Control *filler = memnew(Control);
	filler->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	root_vb->add_child(filler);

	erase_missing_btn = memnew(PMCenteredButton);
	erase_missing_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectDetailSidebar::_emit_action).bind(SNAME("erase_missing_requested")));
	PMThemeTokens::attach_button_feedback(erase_missing_btn);
	erase_missing_btn->hide();
	root_vb->add_child(erase_missing_btn);

	update_translations();
}
