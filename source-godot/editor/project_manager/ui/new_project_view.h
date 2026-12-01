/**************************************************************************/
/*  new_project_view.h                                                    */
/**************************************************************************/
/*  PMDoT Engine - In-Window New Project Creation View (No Popup)         */
/**************************************************************************/

#ifndef NEW_PROJECT_VIEW_H
#define NEW_PROJECT_VIEW_H

#include "editor/project_manager/pm_project_presets.h"
#include "scene/gui/scroll_container.h"

class Button;
class ButtonGroup;
class CheckBox;
class CheckButton;
class EditorFileDialog;
class Label;
class LineEdit;
class OptionButton;

class NewProjectView : public ScrollContainer {
	GDCLASS(NewProjectView, ScrollContainer);

	Label *header_title = nullptr;
	Label *header_subtitle = nullptr;

	Label *name_label = nullptr;
	Label *path_label = nullptr;
	Label *preset_label = nullptr;
	Label *arch_label = nullptr;
	Label *lang_label = nullptr;
	Label *tags_label = nullptr;
	Label *vcs_label = nullptr;
	Label *renderer_label = nullptr;

	LineEdit *project_name = nullptr;
	LineEdit *project_path = nullptr;
	CheckButton *create_dir = nullptr;
	Button *browse_btn = nullptr;
	Label *msg_label = nullptr;

	Ref<ButtonGroup> renderer_group;
	Label *renderer_info = nullptr;

	OptionButton *pixel_preset_option = nullptr;
	Label *pixel_preset_preview = nullptr;
	OptionButton *arch_pattern_option = nullptr;
	OptionButton *language_option = nullptr;
	LineEdit *initial_tags_edit = nullptr;
	OptionButton *vcs_option = nullptr;

	Button *create_btn = nullptr;
	Button *cancel_btn = nullptr;

	EditorFileDialog *fdialog = nullptr;
	String auto_dir;
	String last_custom_dir;

	void _update_target_auto_dir();
	void _create_dir_toggled(bool p_pressed);
	void _validate_path();
	void _set_status(const String &p_text, bool p_error);
	void _browse_path();
	void _path_selected(const String &p_path);
	void _renderer_selected();
	void _pixel_preset_selected(int p_idx);
	void _create_pressed();
	void _cancel_pressed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void reset_form();
	void apply_template(const PMProjectPresets::ProjectTemplateDef &p_template);
	void update_translations();
	void apply_styles();

	NewProjectView();
};

#endif // NEW_PROJECT_VIEW_H
