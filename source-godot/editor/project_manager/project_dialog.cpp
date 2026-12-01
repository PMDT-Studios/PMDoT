/**************************************************************************/
/*  project_dialog.cpp                                                    */
/**************************************************************************/
/*  PMDoT Engine - Import / Rename Project Dialog                         */
/**************************************************************************/

#include "project_dialog.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/version.h"
#include "editor/editor_settings.h"
#include "editor/editor_string_names.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/texture_rect.h"

void ProjectDialog::_set_message(const String &p_msg, MessageType p_type) {
	msg->set_text(p_msg);
	get_ok_button()->set_disabled(p_type == MESSAGE_ERROR);

	Ref<Texture2D> new_icon;
	switch (p_type) {
		case MESSAGE_ERROR: {
			msg->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::danger_red());
			new_icon = get_editor_theme_icon(SNAME("StatusError"));
		} break;
		case MESSAGE_WARNING: {
			msg->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::warning_amber());
			new_icon = get_editor_theme_icon(SNAME("StatusWarning"));
		} break;
		case MESSAGE_SUCCESS: {
			msg->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::accent_green());
			new_icon = get_editor_theme_icon(SNAME("StatusSuccess"));
		} break;
	}

	project_status_rect->set_texture(new_icon);
}

void ProjectDialog::_validate_path() {
	_set_message("", MESSAGE_SUCCESS);

	if (project_name->get_text().strip_edges().is_empty()) {
		_set_message(TTR("It would be a good idea to name your project."), MESSAGE_ERROR);
		return;
	}

	Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
	String path = project_path->get_text().simplify_path();

	if (mode == MODE_IMPORT) {
		if (path.get_file().strip_edges() == "project.godot") {
			path = path.get_base_dir();
			project_path->set_text(path);
		}

		if (d->dir_exists(path) && d->file_exists(path.path_join("project.godot"))) {
			_set_message(TTR("Valid project found at path."), MESSAGE_SUCCESS);
		} else {
			_set_message(TTR("Please choose a \"project.godot\" file or a directory containing one."), MESSAGE_ERROR);
			return;
		}
	}

	if (path.is_empty() || path.is_relative_path()) {
		_set_message(TTR("The path specified is invalid."), MESSAGE_ERROR);
		return;
	}

	if (path.get_file() != OS::get_singleton()->get_safe_dir_name(path.get_file())) {
		_set_message(TTR("The directory name specified contains invalid characters or trailing whitespace."), MESSAGE_ERROR);
		return;
	}

	String working_dir = d->get_current_dir();
	String executable_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	if (path == working_dir || path == executable_dir) {
		_set_message(TTR("Creating a project at the engine's working directory or executable directory is not allowed, as it would prevent the project manager from starting."), MESSAGE_ERROR);
		return;
	}

#ifdef WINDOWS_ENABLED
	String home_dir = OS::get_singleton()->get_environment("USERPROFILE");
#else
	String home_dir = OS::get_singleton()->get_environment("HOME");
#endif
	String documents_dir = OS::get_singleton()->get_system_dir(OS::SYSTEM_DIR_DOCUMENTS);
	if (path == home_dir || path == documents_dir) {
		_set_message(TTR("You cannot save a project at the selected path. Please create a subfolder or choose a new path."), MESSAGE_ERROR);
		return;
	}
}

void ProjectDialog::_project_name_changed() {
	_validate_path();
}

void ProjectDialog::_project_path_changed() {
	_validate_path();
}

void ProjectDialog::_browse_project_path() {
	String path = project_path->get_text();
	if (path.is_empty()) {
		path = EDITOR_GET("filesystem/directories/default_project_path");
	}
	fdialog_project->set_current_dir(path);

	if (mode == MODE_IMPORT) {
		fdialog_project->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_ANY);
		fdialog_project->clear_filters();
		fdialog_project->add_filter("project.godot", vformat("%s %s", VERSION_NAME, TTR("Project")));
		fdialog_project->set_title(TTR("Import Existing Project"));
	} else {
		fdialog_project->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
		fdialog_project->set_title(TTR("Select a Folder"));
	}

	hide();
	fdialog_project->popup_file_dialog();
}

void ProjectDialog::_project_path_selected(const String &p_path) {
	opened_from_ask_path = false;
	show_dialog(false);

	project_path->set_text(p_path);
	_project_path_changed();

	get_ok_button()->grab_focus();
}

void ProjectDialog::_project_path_canceled() {
	if (opened_from_ask_path) {
		// User canceled initial import file picker; do not open an empty dialog.
		opened_from_ask_path = false;
		return;
	}
	show_dialog(false);
}

void ProjectDialog::_reset_name() {
	project_name->set_text(TTR("New Game Project"));
}

void ProjectDialog::_apply_styles() {
	if (!is_inside_tree()) {
		return;
	}
	project_browse->set_icon(get_editor_theme_icon(SNAME("FolderBrowse")));

	PMThemeTokens::style_secondary_button(project_browse);
	project_browse->set_custom_minimum_size(Size2(115 * EDSCALE, 40 * EDSCALE));

	PMThemeTokens::style_dialog_buttons(this, mode == MODE_RENAME ? PMThemeTokens::DIALOG_OK_PURPLE : PMThemeTokens::DIALOG_OK_GREEN);
	if (dialog_error) {
		PMThemeTokens::style_dialog_buttons(dialog_error, PMThemeTokens::DIALOG_OK_PURPLE);
	}
}

void ProjectDialog::ok_pressed() {
	String path = project_path->get_text();

	if (mode == MODE_RENAME) {
		ConfigFile cfg;
		String project_godot = path.path_join("project.godot");
		Error err = cfg.load(project_godot);
		if (err != OK) {
			dialog_error->set_title(TTR("Error"));
			dialog_error->set_text(vformat(TTR("Couldn't load project at '%s' (error %d). It may be missing or corrupted."), project_godot, err));
			PMThemeTokens::style_dialog_buttons(dialog_error, PMThemeTokens::DIALOG_OK_PURPLE);
			dialog_error->popup_centered();
			return;
		}
		cfg.set_value("application", "config/name", project_name->get_text().strip_edges());
		err = cfg.save(project_godot);
		if (err != OK) {
			dialog_error->set_title(TTR("Error"));
			dialog_error->set_text(vformat(TTR("Couldn't save project at '%s' (error %d)."), project_godot, err));
			PMThemeTokens::style_dialog_buttons(dialog_error, PMThemeTokens::DIALOG_OK_PURPLE);
			dialog_error->popup_centered();
			return;
		}
	}

	hide();
	if (mode == MODE_IMPORT) {
		emit_signal(SNAME("project_created"), path);
	} else if (mode == MODE_RENAME) {
		emit_signal(SNAME("projects_updated"));
	}
}

void ProjectDialog::set_mode(Mode p_mode) {
	mode = p_mode;
}

void ProjectDialog::set_project_name(const String &p_name) {
	project_name->set_text(p_name);
}

void ProjectDialog::set_project_path(const String &p_path) {
	project_path->set_text(p_path);
}

void ProjectDialog::update_translations() {
	if (name_label) {
		name_label->set_text(TTR("Project Name:"));
	}
	if (path_label) {
		path_label->set_text(TTR("Project Path:"));
	}
	if (project_browse) {
		project_browse->set_text(TTR("Browse"));
	}
	set_cancel_button_text(TTR("Cancel"));
	if (dialog_error) {
		dialog_error->set_title(TTR("Error"));
	}
}

void ProjectDialog::ask_for_path_and_show() {
	opened_from_ask_path = true;
	_reset_name();
	_browse_project_path();
}

void ProjectDialog::show_dialog(bool p_reset_name) {
	opened_from_ask_path = false;
	update_translations();

	if (mode == MODE_RENAME) {
		project_path->set_editable(false);

		set_title(TTR("Rename Project"));
		set_ok_button_text(TTR("Rename"));

		project_status_rect->hide();
		project_browse->hide();
		name_container->show();

		callable_mp((Control *)project_name, &Control::grab_focus).call_deferred();
		callable_mp(project_name, &LineEdit::select_all).call_deferred();
	} else {
		if (p_reset_name) {
			_reset_name();
		}
		project_path->set_editable(true);

		String fav_dir = EDITOR_GET("filesystem/directories/default_project_path");
		if (!fav_dir.is_empty()) {
			project_path->set_text(fav_dir);
			fdialog_project->set_current_dir(fav_dir);
		} else {
			Ref<DirAccess> d = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
			project_path->set_text(d->get_current_dir());
			fdialog_project->set_current_dir(d->get_current_dir());
		}

		project_status_rect->show();
		project_browse->show();

		set_title(TTR("Import Existing Project"));
		set_ok_button_text(TTR("Import & Edit"));
		name_container->hide();
	}

	_apply_styles();
	_validate_path();

	popup_centered(Size2(580, 0) * EDSCALE);
}

void ProjectDialog::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_THEME_CHANGED: {
			_apply_styles();
		} break;
		case NOTIFICATION_TRANSLATION_CHANGED: {
			update_translations();
		} break;
		case NOTIFICATION_READY: {
			fdialog_project = memnew(EditorFileDialog);
			fdialog_project->set_previews_enabled(false);
			fdialog_project->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
			fdialog_project->connect("dir_selected", callable_mp(this, &ProjectDialog::_project_path_selected));
			fdialog_project->connect("file_selected", callable_mp(this, &ProjectDialog::_project_path_selected));
			fdialog_project->connect("canceled", callable_mp(this, &ProjectDialog::_project_path_canceled), CONNECT_DEFERRED);
			callable_mp((Node *)this, &Node::add_sibling).call_deferred(fdialog_project, false);
		} break;
	}
}

void ProjectDialog::_bind_methods() {
	ADD_SIGNAL(MethodInfo("project_created"));
	ADD_SIGNAL(MethodInfo("projects_updated"));
}

ProjectDialog::ProjectDialog() {
	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
	add_child(vb);

	name_container = memnew(VBoxContainer);
	name_container->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
	vb->add_child(name_container);

	name_label = memnew(Label);
	name_container->add_child(name_label);

	project_name = memnew(LineEdit);
	project_name->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	project_name->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	project_name->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	name_container->add_child(project_name);

	project_path_container = memnew(VBoxContainer);
	project_path_container->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
	vb->add_child(project_path_container);

	path_label = memnew(Label);
	project_path_container->add_child(path_label);

	HBoxContainer *pphb = memnew(HBoxContainer);
	pphb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	project_path_container->add_child(pphb);

	project_path = memnew(LineEdit);
	project_path->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	project_path->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	project_path->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	project_path->set_structured_text_bidi_override(TextServer::STRUCTURED_TEXT_FILE);
	pphb->add_child(project_path);

	project_status_rect = memnew(TextureRect);
	project_status_rect->set_stretch_mode(TextureRect::STRETCH_KEEP_CENTERED);
	pphb->add_child(project_status_rect);

	project_browse = memnew(PMCenteredButton);
	project_browse->connect(SceneStringName(pressed), callable_mp(this, &ProjectDialog::_browse_project_path));
	PMThemeTokens::attach_button_feedback(project_browse);
	pphb->add_child(project_browse);

	msg = memnew(Label);
	msg->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
	msg->set_custom_minimum_size(Size2(200, 0) * EDSCALE);
	msg->set_autowrap_mode(TextServer::AUTOWRAP_WORD_SMART);
	msg->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	vb->add_child(msg);

	project_name->connect(SceneStringName(text_changed), callable_mp(this, &ProjectDialog::_project_name_changed).unbind(1));
	project_path->connect(SceneStringName(text_changed), callable_mp(this, &ProjectDialog::_project_path_changed).unbind(1));

	set_hide_on_ok(false);

	dialog_error = memnew(AcceptDialog);
	add_child(dialog_error);

	update_translations();
}
