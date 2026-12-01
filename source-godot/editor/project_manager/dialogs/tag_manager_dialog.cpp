/**************************************************************************/
/*  tag_manager_dialog.cpp                                                */
/**************************************************************************/

#include "tag_manager_dialog.h"

#include "core/config/project_settings.h"
#include "editor/editor_string_names.h"
#include "editor/project_manager/project_tag.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/flow_container.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/separator.h"

void TagManagerDialog::_add_project_tag(const String &p_tag) {
	if (current_project_tags.has(p_tag)) {
		return;
	}
	current_project_tags.append(p_tag);

	ProjectTag *tag_control = memnew(ProjectTag(p_tag, true));
	project_tags->add_child(tag_control);
	tag_control->connect_button_to(callable_mp(this, &TagManagerDialog::_delete_project_tag).bind(p_tag));
}

void TagManagerDialog::_delete_project_tag(const String &p_tag) {
	current_project_tags.erase(p_tag);
	for (int i = 0; i < project_tags->get_child_count(); i++) {
		ProjectTag *tag_control = Object::cast_to<ProjectTag>(project_tags->get_child(i));
		if (tag_control && tag_control->get_tag() == p_tag) {
			memdelete(tag_control);
			break;
		}
	}
}

void TagManagerDialog::_apply_project_tags() {
	PackedStringArray tags;
	for (int i = 0; i < project_tags->get_child_count(); i++) {
		ProjectTag *tag_control = Object::cast_to<ProjectTag>(project_tags->get_child(i));
		if (tag_control) {
			tags.append(tag_control->get_tag());
		}
	}

	const String project_godot = current_project_path.path_join("project.godot");
	ProjectSettings *cfg = memnew(ProjectSettings(project_godot));
	if (!cfg->is_project_loaded()) {
		memdelete(cfg);
		tag_edit_error->set_text(vformat(TTR("Couldn't load project at '%s'. It may be missing or corrupted."), project_godot));
		tag_edit_error->show();
		callable_mp((Window *)this, &Window::show).call_deferred();
		return;
	}

	tags.sort();
	cfg->set("application/config/tags", tags);
	Error err = cfg->save_custom(project_godot);
	memdelete(cfg);

	if (err != OK) {
		tag_edit_error->set_text(vformat(TTR("Couldn't save project at '%s' (error %d)."), project_godot, err));
		tag_edit_error->show();
		callable_mp((Window *)this, &Window::show).call_deferred();
		return;
	}

	emit_signal(SNAME("tags_updated"));
}

void TagManagerDialog::_set_new_tag_name(const String &p_name) {
	create_tag_dialog->get_ok_button()->set_disabled(true);
	if (p_name.is_empty()) {
		tag_error->set_text(TTR("Tag name can't be empty."));
		return;
	}
	if (p_name.contains(" ")) {
		tag_error->set_text(TTR("Tag name can't contain spaces."));
		return;
	}
	for (const String &c : forbidden_tag_characters) {
		if (p_name.contains(c)) {
			tag_error->set_text(vformat(TTR("These characters are not allowed in tags: %s."), String(" ").join(forbidden_tag_characters)));
			return;
		}
	}
	if (p_name.to_lower() != p_name) {
		tag_error->set_text(TTR("Tag name must be lowercase."));
		return;
	}

	tag_error->set_text("");
	create_tag_dialog->get_ok_button()->set_disabled(false);
}

void TagManagerDialog::_create_new_tag() {
	if (!tag_error->get_text().is_empty() || new_tag_name->get_text().is_empty()) {
		return;
	}
	create_tag_dialog->hide();
	add_known_tag(new_tag_name->get_text());
	_add_project_tag(new_tag_name->get_text());
}

void TagManagerDialog::_apply_styles() {
	if (!is_inside_tree()) {
		return;
	}
	Ref<Font> bold_font = get_theme_font(SNAME("bold"), EditorStringName(EditorFonts));
	if (project_tags_title) {
		project_tags_title->add_theme_font_override(SceneStringName(font), bold_font);
		project_tags_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(16 * EDSCALE));
		project_tags_title->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	}
	if (all_tags_title) {
		all_tags_title->add_theme_font_override(SceneStringName(font), bold_font);
		all_tags_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(16 * EDSCALE));
		all_tags_title->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	}
	if (project_tags_hint) {
		project_tags_hint->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
		project_tags_hint->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	}
	if (all_tags_hint) {
		all_tags_hint->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
		all_tags_hint->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	}

	Ref<StyleBoxFlat> box_sb = PMThemeTokens::make_stylebox(PMThemeTokens::bg_base(), PMThemeTokens::border_hairline(), 1, 8, 12, 10);
	if (project_tags_panel) {
		project_tags_panel->add_theme_style_override(SceneStringName(panel), box_sb);
	}
	if (all_tags_panel) {
		all_tags_panel->add_theme_style_override(SceneStringName(panel), box_sb);
	}

	create_tag_btn->set_icon(get_editor_theme_icon(SNAME("Add")));
	PMThemeTokens::style_secondary_button(create_tag_btn);
	create_tag_btn->set_custom_minimum_size(Size2(0, 32 * EDSCALE));
	create_tag_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));

	tag_error->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
	tag_error->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));
	tag_edit_error->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
	tag_edit_error->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	if (create_tag_info) {
		create_tag_info->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		create_tag_info->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	}

	PMThemeTokens::style_dialog_buttons(this, PMThemeTokens::DIALOG_OK_PURPLE);
	PMThemeTokens::style_dialog_buttons(create_tag_dialog, PMThemeTokens::DIALOG_OK_PURPLE);
}

void TagManagerDialog::add_known_tag(const String &p_tag) {
	if (!tag_set.has(p_tag)) {
		tag_set.insert(p_tag);
		ProjectTag *tag_control = memnew(ProjectTag(p_tag));
		all_tags->add_child(tag_control);
		all_tags->move_child(tag_control, -2);
		tag_control->connect_button_to(callable_mp(this, &TagManagerDialog::_add_project_tag).bind(p_tag));
	}
}

void TagManagerDialog::open_for_project(const String &p_project_path, const PackedStringArray &p_tags) {
	current_project_path = p_project_path;
	for (int i = 0; i < project_tags->get_child_count(); i++) {
		project_tags->get_child(i)->queue_free();
	}

	current_project_tags = p_tags;
	for (const String &tag : current_project_tags) {
		ProjectTag *tag_control = memnew(ProjectTag(tag, true));
		project_tags->add_child(tag_control);
		tag_control->connect_button_to(callable_mp(this, &TagManagerDialog::_delete_project_tag).bind(tag));
	}

	tag_edit_error->hide();
	update_translations();
	_apply_styles();
	popup_centered(Vector2i(540, 0) * EDSCALE);
}

void TagManagerDialog::update_translations() {
	set_title(TTR("Manage Project Tags"));
	set_ok_button_text(TTR("Save Tags"));
	set_cancel_button_text(TTR("Cancel"));
	if (project_tags_title) {
		project_tags_title->set_text(TTR("Project Tags"));
	}
	if (project_tags_hint) {
		project_tags_hint->set_text(TTR("Click tag to remove it from the project."));
	}
	if (all_tags_title) {
		all_tags_title->set_text(TTR("All Tags"));
	}
	if (all_tags_hint) {
		all_tags_hint->set_text(TTR("Click tag to add it to the project."));
	}
	if (create_tag_btn) {
		create_tag_btn->set_text(TTR("New Tag"));
		create_tag_btn->set_tooltip_text(TTR("Create New Tag"));
	}
	if (create_tag_dialog) {
		create_tag_dialog->set_title(TTR("Create New Tag"));
		create_tag_dialog->set_ok_button_text(TTR("Create Tag"));
		create_tag_dialog->set_cancel_button_text(TTR("Cancel"));
	}
	if (create_tag_info) {
		create_tag_info->set_text(TTR("Tags are capitalized automatically when displayed."));
	}
	if (new_tag_name) {
		new_tag_name->set_placeholder(TTR("e.g. rpg, pixelart, coop"));
	}
}

void TagManagerDialog::_notification(int p_what) {
	if (p_what == NOTIFICATION_THEME_CHANGED) {
		_apply_styles();
	} else if (p_what == NOTIFICATION_TRANSLATION_CHANGED) {
		update_translations();
	}
}

void TagManagerDialog::_bind_methods() {
	ADD_SIGNAL(MethodInfo("tags_updated"));
}

TagManagerDialog::TagManagerDialog() {
	get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &TagManagerDialog::_apply_project_tags));

	VBoxContainer *tag_vb = memnew(VBoxContainer);
	tag_vb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	add_child(tag_vb);

	project_tags_title = memnew(Label);
	project_tags_title->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	tag_vb->add_child(project_tags_title);

	project_tags_hint = memnew(Label);
	project_tags_hint->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	tag_vb->add_child(project_tags_hint);

	project_tags_panel = memnew(PanelContainer);
	project_tags_panel->set_custom_minimum_size(Vector2(0, 96) * EDSCALE);
	tag_vb->add_child(project_tags_panel);

	project_tags = memnew(HFlowContainer);
	project_tags->add_theme_constant_override("h_separation", Math::round(6 * EDSCALE));
	project_tags->add_theme_constant_override("v_separation", Math::round(6 * EDSCALE));
	project_tags_panel->add_child(project_tags);

	tag_vb->add_child(memnew(HSeparator));

	all_tags_title = memnew(Label);
	all_tags_title->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	tag_vb->add_child(all_tags_title);

	all_tags_hint = memnew(Label);
	all_tags_hint->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	tag_vb->add_child(all_tags_hint);

	all_tags_panel = memnew(PanelContainer);
	all_tags_panel->set_custom_minimum_size(Vector2(0, 110) * EDSCALE);
	tag_vb->add_child(all_tags_panel);

	all_tags = memnew(HFlowContainer);
	all_tags->add_theme_constant_override("h_separation", Math::round(6 * EDSCALE));
	all_tags->add_theme_constant_override("v_separation", Math::round(6 * EDSCALE));
	all_tags_panel->add_child(all_tags);

	tag_edit_error = memnew(Label);
	tag_edit_error->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	tag_edit_error->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	tag_vb->add_child(tag_edit_error);

	create_tag_dialog = memnew(ConfirmationDialog);
	add_child(create_tag_dialog);
	create_tag_dialog->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &TagManagerDialog::_create_new_tag));

	VBoxContainer *create_vb = memnew(VBoxContainer);
	create_vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	create_tag_dialog->add_child(create_vb);

	create_tag_info = memnew(Label);
	create_tag_info->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	create_vb->add_child(create_tag_info);

	new_tag_name = memnew(LineEdit);
	new_tag_name->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	new_tag_name->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	create_vb->add_child(new_tag_name);
	new_tag_name->connect(SceneStringName(text_changed), callable_mp(this, &TagManagerDialog::_set_new_tag_name));
	new_tag_name->connect("text_submitted", callable_mp(this, &TagManagerDialog::_create_new_tag).unbind(1));
	create_tag_dialog->connect("about_to_popup", callable_mp(new_tag_name, &LineEdit::clear));
	create_tag_dialog->connect("about_to_popup", callable_mp(this, &TagManagerDialog::_set_new_tag_name).bind(""));
	create_tag_dialog->connect("about_to_popup", callable_mp((Control *)new_tag_name, &Control::grab_focus), CONNECT_DEFERRED);

	tag_error = memnew(Label);
	tag_error->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	create_vb->add_child(tag_error);

	create_tag_btn = memnew(PMCenteredButton);
	all_tags->add_child(create_tag_btn);
	PMThemeTokens::attach_button_feedback(create_tag_btn);
	create_tag_btn->connect(SceneStringName(pressed), callable_mp((Window *)create_tag_dialog, &Window::popup_centered).bind(Vector2i(460, 0) * EDSCALE));

	update_translations();
}
