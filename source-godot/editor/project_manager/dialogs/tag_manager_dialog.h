/**************************************************************************/
/*  tag_manager_dialog.h                                                  */
/**************************************************************************/
/*  PMDoT Engine - Project Tag Management Dialog                          */
/**************************************************************************/

#ifndef TAG_MANAGER_DIALOG_H
#define TAG_MANAGER_DIALOG_H

#include "scene/gui/dialogs.h"

class Button;
class HFlowContainer;
class Label;
class LineEdit;
class PanelContainer;

class TagManagerDialog : public ConfirmationDialog {
	GDCLASS(TagManagerDialog, ConfirmationDialog);

	HashSet<String> tag_set;
	PackedStringArray current_project_tags;
	PackedStringArray forbidden_tag_characters{ "/", "\\", "-" };
	String current_project_path;

	Label *project_tags_title = nullptr;
	Label *project_tags_hint = nullptr;
	PanelContainer *project_tags_panel = nullptr;
	HFlowContainer *project_tags = nullptr;

	Label *all_tags_title = nullptr;
	Label *all_tags_hint = nullptr;
	PanelContainer *all_tags_panel = nullptr;
	HFlowContainer *all_tags = nullptr;
	Label *tag_edit_error = nullptr;

	Button *create_tag_btn = nullptr;
	ConfirmationDialog *create_tag_dialog = nullptr;
	Label *create_tag_info = nullptr;
	LineEdit *new_tag_name = nullptr;
	Label *tag_error = nullptr;

	void _add_project_tag(const String &p_tag);
	void _delete_project_tag(const String &p_tag);
	void _apply_project_tags();
	void _set_new_tag_name(const String &p_name);
	void _create_new_tag();
	void _apply_styles();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void add_known_tag(const String &p_tag);
	void open_for_project(const String &p_project_path, const PackedStringArray &p_tags);
	void update_translations();

	TagManagerDialog();
};

#endif // TAG_MANAGER_DIALOG_H
