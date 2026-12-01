/**************************************************************************/
/*  git_clone_view.h                                                      */
/**************************************************************************/
/*  PMDoT Engine - In-Window Git Clone & Import View (No Popup)           */
/**************************************************************************/

#ifndef GIT_CLONE_VIEW_H
#define GIT_CLONE_VIEW_H

#include "scene/gui/scroll_container.h"

class Button;
class EditorFileDialog;
class Label;
class LineEdit;

class GitCloneView : public ScrollContainer {
	GDCLASS(GitCloneView, ScrollContainer);

	Label *header_title = nullptr;
	Label *header_subtitle = nullptr;
	Label *url_label = nullptr;
	LineEdit *url_edit = nullptr;
	Label *branch_label = nullptr;
	LineEdit *branch_edit = nullptr;
	Label *dest_label = nullptr;
	LineEdit *dest_edit = nullptr;
	Button *browse_btn = nullptr;
	Label *status_label = nullptr;
	Button *clone_btn = nullptr;
	Button *cancel_btn = nullptr;

	EditorFileDialog *dest_file_dialog = nullptr;

	void _set_status(const String &p_text, Color p_color);
	void _on_url_changed(const String &p_url);
	void _on_browse_pressed();
	void _on_dest_selected(const String &p_path);
	void _on_clone_pressed();
	void _on_cancel_pressed();

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void reset_form();
	void update_translations();
	void apply_styles();

	GitCloneView();
};

#endif // GIT_CLONE_VIEW_H
