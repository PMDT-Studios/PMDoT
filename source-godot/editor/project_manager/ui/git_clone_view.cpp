/**************************************************************************/
/*  git_clone_view.cpp                                                    */
/**************************************************************************/

#include "git_clone_view.h"

#include "core/io/dir_access.h"
#include "core/os/os.h"
#include "editor/editor_settings.h"
#include "editor/editor_string_names.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/project_manager/pm_project_presets.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/separator.h"

static String _repo_name_from_url(const String &p_url) {
	String repo_name = p_url.strip_edges().rstrip("/").get_file().trim_suffix(".git");
	return OS::get_singleton()->get_safe_dir_name(repo_name);
}

void GitCloneView::_set_status(const String &p_text, Color p_color) {
	status_label->set_text(p_text);
	status_label->add_theme_color_override(SceneStringName(font_color), p_color);
}

void GitCloneView::_on_url_changed(const String &p_url) {
	if (p_url.strip_edges().is_empty()) {
		return;
	}
	const String repo_name = _repo_name_from_url(p_url);
	if (!repo_name.is_empty()) {
		String default_dir = EDITOR_GET("filesystem/directories/default_project_path");
		if (!default_dir.is_empty()) {
			dest_edit->set_text(default_dir.path_join(repo_name));
		}
	}
}

void GitCloneView::_on_browse_pressed() {
	dest_file_dialog->set_current_dir(dest_edit->get_text().get_base_dir());
	dest_file_dialog->set_title(TTR("Select a Folder"));
	dest_file_dialog->popup_file_dialog();
}

void GitCloneView::_on_dest_selected(const String &p_path) {
	const String repo_name = _repo_name_from_url(url_edit->get_text());
	if (!repo_name.is_empty()) {
		dest_edit->set_text(p_path.path_join(repo_name));
	} else {
		dest_edit->set_text(p_path);
	}
}

void GitCloneView::_on_clone_pressed() {
	String url = url_edit->get_text().strip_edges();
	String branch = branch_edit->get_text().strip_edges();
	String dest = dest_edit->get_text().strip_edges().simplify_path();

	if (url.is_empty()) {
		_set_status(TTR("Error: Please enter a Git repository URL."), PMThemeTokens::danger_red());
		return;
	}
	if (dest.is_empty()) {
		_set_status(TTR("Error: Please choose a destination folder."), PMThemeTokens::danger_red());
		return;
	}

	List<String> args;
	args.push_back("clone");
	if (!branch.is_empty()) {
		args.push_back("--branch");
		args.push_back(branch);
	}
	args.push_back(url);
	args.push_back(dest);

	String output;
	int exit_code = -1;
	Error err = OS::get_singleton()->execute("git", args, &output, &exit_code, true);
	if (err != OK || exit_code != 0) {
		_set_status(vformat(TTR("Failed to clone (code %d): %s"), exit_code, output.strip_edges().left(220)), PMThemeTokens::danger_red());
		return;
	}

	emit_signal(SNAME("project_cloned"), dest);
}

void GitCloneView::_on_cancel_pressed() {
	emit_signal(SNAME("canceled"));
}

void GitCloneView::reset_form() {
	url_edit->clear();
	branch_edit->clear();
	dest_edit->set_text(PMProjectPresets::get_default_projects_dir());
	_set_status(TTR("Enter a Git repository URL (.git) to clone and import automatically."), PMThemeTokens::text_secondary());
	callable_mp((Control *)url_edit, &Control::grab_focus).call_deferred();
}

void GitCloneView::update_translations() {
	header_title->set_text(TTR("Clone & Import via Git"));
	header_subtitle->set_text(TTR("Clone a remote Git repository and automatically import its PMDoT project."));
	url_label->set_text(TTR("Git Repository URL:"));
	branch_label->set_text(TTR("Branch (optional):"));
	dest_label->set_text(TTR("Destination Folder:"));
	browse_btn->set_text(TTR("Browse"));
	clone_btn->set_text(TTR("Clone & Import"));
	cancel_btn->set_text(TTR("Cancel"));
	if (status_label && status_label->get_text().is_empty()) {
		status_label->set_text(TTR("Enter a Git repository URL (.git) to clone and import automatically."));
	}
}

void GitCloneView::apply_styles() {
	if (is_inside_tree()) {
		header_title->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
		browse_btn->set_icon(get_editor_theme_icon(SNAME("FolderBrowse")));
		clone_btn->set_icon(get_editor_theme_icon(SNAME("VcsBranches")));
	}
	PMThemeTokens::style_primary_purple_button(clone_btn);
	PMThemeTokens::style_secondary_button(cancel_btn);
	PMThemeTokens::style_secondary_button(browse_btn);
	clone_btn->set_custom_minimum_size(Size2(190 * EDSCALE, 44 * EDSCALE));
	cancel_btn->set_custom_minimum_size(Size2(140 * EDSCALE, 44 * EDSCALE));
	browse_btn->set_custom_minimum_size(Size2(120 * EDSCALE, 40 * EDSCALE));
}

void GitCloneView::_notification(int p_what) {
	if (p_what == NOTIFICATION_TRANSLATION_CHANGED) {
		update_translations();
	} else if (p_what == NOTIFICATION_THEME_CHANGED) {
		apply_styles();
	}
}

void GitCloneView::_bind_methods() {
	ADD_SIGNAL(MethodInfo("project_cloned", PropertyInfo(Variant::STRING, "dest_path")));
	ADD_SIGNAL(MethodInfo("canceled"));
}

GitCloneView::GitCloneView() {
	set_horizontal_scroll_mode(SCROLL_MODE_DISABLED);

	VBoxContainer *vb = PMThemeTokens::create_centered_card(this, 680, 24, 24);

	header_title = memnew(Label);
	vb->add_child(header_title);

	header_subtitle = memnew(Label);
	vb->add_child(header_subtitle);
	PMThemeTokens::style_header_labels(header_title, header_subtitle);

	vb->add_child(memnew(HSeparator));

	url_label = memnew(Label);
	vb->add_child(url_label);
	url_edit = memnew(LineEdit);
	PMThemeTokens::style_input_field(url_edit, 15);
	url_edit->set_placeholder("https://github.com/user/my-game.git");
	url_edit->connect(SceneStringName(text_changed), callable_mp(this, &GitCloneView::_on_url_changed));
	vb->add_child(url_edit);

	branch_label = memnew(Label);
	vb->add_child(branch_label);
	branch_edit = memnew(LineEdit);
	PMThemeTokens::style_input_field(branch_edit, 15);
	branch_edit->set_placeholder("main");
	vb->add_child(branch_edit);

	dest_label = memnew(Label);
	vb->add_child(dest_label);
	HBoxContainer *dest_hb = memnew(HBoxContainer);
	dest_hb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
	vb->add_child(dest_hb);

	dest_edit = memnew(LineEdit);
	dest_edit->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	PMThemeTokens::style_input_field(dest_edit, 14);
	dest_hb->add_child(dest_edit);

	browse_btn = memnew(PMCenteredButton);
	browse_btn->connect(SceneStringName(pressed), callable_mp(this, &GitCloneView::_on_browse_pressed));
	PMThemeTokens::attach_button_feedback(browse_btn);
	dest_hb->add_child(browse_btn);

	status_label = memnew(Label);
	status_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	status_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	vb->add_child(status_label);

	vb->add_child(memnew(HSeparator));

	HBoxContainer *actions_hb = memnew(HBoxContainer);
	actions_hb->set_alignment(BoxContainer::ALIGNMENT_END);
	actions_hb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	vb->add_child(actions_hb);

	cancel_btn = memnew(PMCenteredButton);
	cancel_btn->connect(SceneStringName(pressed), callable_mp(this, &GitCloneView::_on_cancel_pressed));
	PMThemeTokens::attach_button_feedback(cancel_btn);
	actions_hb->add_child(cancel_btn);

	clone_btn = memnew(PMCenteredButton);
	clone_btn->connect(SceneStringName(pressed), callable_mp(this, &GitCloneView::_on_clone_pressed));
	PMThemeTokens::attach_button_feedback(clone_btn);
	actions_hb->add_child(clone_btn);

	dest_file_dialog = memnew(EditorFileDialog);
	dest_file_dialog->set_previews_enabled(false);
	dest_file_dialog->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
	dest_file_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
	dest_file_dialog->connect("dir_selected", callable_mp(this, &GitCloneView::_on_dest_selected));
	add_child(dest_file_dialog);

	update_translations();
}
