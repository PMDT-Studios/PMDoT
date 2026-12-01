/**************************************************************************/
/*  project_dialog.h                                                      */
/**************************************************************************/
/*  PMDoT Engine - Import / Rename Project Dialog                         */
/**************************************************************************/

#ifndef PROJECT_DIALOG_H
#define PROJECT_DIALOG_H

#include "scene/gui/dialogs.h"

class Button;
class EditorFileDialog;
class Label;
class LineEdit;
class TextureRect;

class ProjectDialog : public ConfirmationDialog {
	GDCLASS(ProjectDialog, ConfirmationDialog);

public:
	enum Mode {
		MODE_IMPORT,
		MODE_RENAME,
	};

private:
	enum MessageType {
		MESSAGE_ERROR,
		MESSAGE_WARNING,
		MESSAGE_SUCCESS,
	};

	Mode mode = MODE_IMPORT;
	bool opened_from_ask_path = false;

	Label *name_label = nullptr;
	Label *path_label = nullptr;

	Button *project_browse = nullptr;
	VBoxContainer *name_container = nullptr;
	VBoxContainer *project_path_container = nullptr;

	Label *msg = nullptr;
	LineEdit *project_name = nullptr;
	LineEdit *project_path = nullptr;
	TextureRect *project_status_rect = nullptr;

	EditorFileDialog *fdialog_project = nullptr;
	AcceptDialog *dialog_error = nullptr;

	void _set_message(const String &p_msg, MessageType p_type);
	void _validate_path();

	void _project_name_changed();
	void _project_path_changed();

	void _browse_project_path();
	void _project_path_selected(const String &p_path);
	void _project_path_canceled();

	void _reset_name();
	void _apply_styles();

	void ok_pressed() override;

protected:
	static void _bind_methods();
	void _notification(int p_what);

public:
	void set_mode(Mode p_mode);
	void set_project_name(const String &p_name);
	void set_project_path(const String &p_path);
	void update_translations();

	void ask_for_path_and_show();
	void show_dialog(bool p_reset_name = true);

	ProjectDialog();
};

#endif // PROJECT_DIALOG_H
