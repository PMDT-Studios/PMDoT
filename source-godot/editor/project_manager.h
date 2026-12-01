/**************************************************************************/
/*  project_manager.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Coordinator                            */
/**************************************************************************/

#ifndef PROJECT_MANAGER_H
#define PROJECT_MANAGER_H

#include "scene/gui/dialogs.h"
#include "scene/gui/scroll_container.h"

class ColorRect;
class EditorAbout;
class EditorFileDialog;
class EditorTitleBar;
class GitCloneView;
class LineEdit;
class LinkButton;
class MarginContainer;
class NewProjectView;
class OptionButton;
class PanelContainer;
class ProjectDetailSidebar;
class ProjectDialog;
class ProjectList;
class ProjectTemplatesView;
class QuickSettingsDialog;
class RichTextLabel;
class TagManagerDialog;
class Tween;
class VBoxContainer;

class ProjectManager : public Control {
	GDCLASS(ProjectManager, Control);

	static ProjectManager *singleton;

	static Ref<Texture2D> _file_dialog_get_icon(const String &p_path);
	static Ref<Texture2D> _file_dialog_get_thumbnail(const String &p_path);

	HashMap<String, Ref<Texture2D>> icon_type_cache;
	void _build_icon_type_cache(Ref<Theme> p_theme);

	// Main layout.
	Ref<Theme> theme;
	void _update_size_limits();
	void _update_theme(bool p_skip_creation = false);
	void _titlebar_resized();

	MarginContainer *root_container = nullptr;
	Panel *background_panel = nullptr;
	VBoxContainer *main_vbox = nullptr;

	EditorTitleBar *title_bar = nullptr;
	Control *left_menu_spacer = nullptr;
	Control *left_spacer = nullptr;
	Control *right_menu_spacer = nullptr;
	Control *right_spacer = nullptr;
	Button *title_bar_logo = nullptr;
	PanelContainer *toggles_pill_panel = nullptr;
	HBoxContainer *main_view_toggles = nullptr;
	ColorRect *tab_indicator = nullptr;
	Ref<Tween> tab_indicator_tween;
	OptionButton *language_switcher = nullptr;

	enum MainViewTab {
		MAIN_VIEW_PROJECTS,
		MAIN_VIEW_TEMPLATES,
		MAIN_VIEW_NEW_PROJECT,
		MAIN_VIEW_GIT_CLONE,
		MAIN_VIEW_MAX
	};

	MainViewTab current_main_view = MAIN_VIEW_PROJECTS;
	HashMap<MainViewTab, Control *> main_view_map;
	HashMap<MainViewTab, Button *> main_view_toggle_map;

	PanelContainer *main_view_container = nullptr;
	Ref<ButtonGroup> main_view_toggles_group;

	Button *_add_main_view(MainViewTab p_id, const String &p_name, const Ref<Texture2D> &p_icon, Control *p_view_control);
	void _set_main_view_icon(MainViewTab p_id, const Ref<Texture2D> &p_icon);
	void _select_main_view(int p_id);

	VBoxContainer *local_projects_vb = nullptr;
	ProjectTemplatesView *templates_view = nullptr;
	NewProjectView *new_project_view = nullptr;
	GitCloneView *git_clone_view = nullptr;
	EditorAbout *about_dialog = nullptr;
	AcceptDialog *error_dialog = nullptr;
	QuickSettingsDialog *quick_settings_dialog = nullptr;
	LinkButton *version_btn = nullptr;

	void _show_about();
	void _on_template_selected(int p_index);
	void _show_error(const String &p_message, const Size2 &p_min_size = Size2());
	void _dim_window();
	void _show_quick_settings();
	void _restart_confirmed();
	void _version_button_pressed();

	// Project list & filters.
	VBoxContainer *empty_list_placeholder = nullptr;
	RichTextLabel *empty_list_message = nullptr;
	Button *empty_list_create_project = nullptr;
	Button *empty_list_import_project = nullptr;
	Button *empty_list_open_templates = nullptr;
	VBoxContainer *no_results_placeholder = nullptr;
	Label *no_results_label = nullptr;
	Button *clear_filters_btn = nullptr;
	void _update_list_placeholder();
	void _clear_filters();

	ProjectList *project_list = nullptr;
	ProjectDetailSidebar *detail_sidebar = nullptr;
	bool initialized = false;

	LineEdit *search_box = nullptr;
	Label *loading_label = nullptr;
	Label *sort_label = nullptr;
	OptionButton *filter_option = nullptr;
	PanelContainer *project_list_panel = nullptr;

	Ref<ButtonGroup> quick_filter_group;
	Vector<Button *> quick_filter_buttons;
	Button *remove_missing_bar_btn = nullptr;
	Label *project_count_label = nullptr;

	Button *create_btn = nullptr;
	Button *import_btn = nullptr;
	Button *git_clone_btn = nullptr;
	Button *scan_btn = nullptr;

	Label *footer_status_label = nullptr;
	bool has_dotnet_cli = false;
	bool has_git_cli = false;

	EditorFileDialog *scan_dir = nullptr;
	ConfirmationDialog *erase_ask = nullptr;
	Label *erase_ask_label = nullptr;
	Label *erase_ask_note = nullptr;
	ConfirmationDialog *erase_missing_ask = nullptr;
	ConfirmationDialog *multi_open_ask = nullptr;
	ConfirmationDialog *multi_run_ask = nullptr;

	ProjectDialog *project_dialog = nullptr;
	TagManagerDialog *tag_manager_dialog = nullptr;

	ConfirmationDialog *ask_full_convert_dialog = nullptr;
	ConfirmationDialog *ask_update_settings = nullptr;
	Button *full_convert_button = nullptr;

	bool _is_any_modal_open() const;

	void _scan_projects();
	void _run_project();
	void _run_project_confirm();
	void _open_selected_projects();
	void _open_selected_projects_ask();
	void _install_project(const String &p_zip_path, const String &p_title);
	void _import_project();
	void _new_project();
	void _rename_project();
	void _erase_project();
	void _erase_missing_projects();
	void _erase_project_confirm();
	void _erase_missing_projects_confirm();
	void _open_in_file_manager();
	void _manage_project_tags();
	void _show_git_clone_dialog();
	void _on_git_project_cloned(const String &p_dest_path);

	void _update_project_buttons();
	void _on_project_created(const String &dir);
	void _on_projects_updated();
	void _on_order_option_changed(int p_idx);
	void _on_quick_filter_pressed(int p_filter_id);
	void _on_search_term_changed(const String &p_term);
	void _on_search_term_submitted(const String &p_text);
	void _update_project_count_label();

	void _apply_pmdot_styles();
	void _on_language_selected(int p_idx);
	void _update_translations();
	void _update_tab_indicator(bool p_animate = true);
	void _detect_dev_tools();

	void _full_convert_button_pressed();
	void _perform_full_project_conversion();

	virtual void shortcut_input(const Ref<InputEvent> &p_ev) override;
	void _files_dropped(PackedStringArray p_files);

protected:
	void _notification(int p_what);

public:
	static ProjectManager *get_singleton() { return singleton; }

	bool is_initialized() const { return initialized; }
	LineEdit *get_search_box();
	void add_new_tag(const String &p_tag);

	ProjectManager();
	~ProjectManager();
};

#endif // PROJECT_MANAGER_H
