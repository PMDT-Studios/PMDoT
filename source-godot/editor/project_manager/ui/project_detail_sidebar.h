/**************************************************************************/
/*  project_detail_sidebar.h                                              */
/**************************************************************************/
/*  PMDoT Engine - Right Inspector Sidebar for Project Manager            */
/**************************************************************************/

#ifndef PROJECT_DETAIL_SIDEBAR_H
#define PROJECT_DETAIL_SIDEBAR_H

#include "editor/project_manager/project_list.h"
#include "scene/gui/panel_container.h"

class Button;
class HFlowContainer;
class HSeparator;
class Label;
class PMCenteredButton;
class TextureRect;
class Tween;
class VBoxContainer;

class ProjectDetailSidebar : public PanelContainer {
	GDCLASS(ProjectDetailSidebar, PanelContainer);

	VBoxContainer *root_vb = nullptr;
	VBoxContainer *details_vb = nullptr;

	PanelContainer *icon_frame = nullptr;
	TextureRect *icon_rect = nullptr;
	Label *title_label = nullptr;
	Label *status_label = nullptr;
	Label *meta_label = nullptr;
	Label *description_label = nullptr;
	PanelContainer *path_panel = nullptr;
	Label *path_label = nullptr;
	HFlowContainer *tags_flow = nullptr;

	HSeparator *top_sep = nullptr;
	HSeparator *danger_sep = nullptr;

	PMCenteredButton *edit_btn = nullptr;
	PMCenteredButton *run_btn = nullptr;
	PMCenteredButton *open_folder_btn = nullptr;
	PMCenteredButton *rename_btn = nullptr;
	PMCenteredButton *manage_tags_btn = nullptr;
	PMCenteredButton *erase_btn = nullptr;
	PMCenteredButton *erase_missing_btn = nullptr;

	String last_project_path;
	bool has_selection = false;
	Ref<Tween> fade_tween;
	bool updating_styles = false;

	void _on_tag_pressed(const String &p_tag);
	void _emit_action(const StringName &p_signal);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void apply_styles();
	void update_icons();
	void update_translations();
	void update_selection(const Vector<ProjectList::Item> &p_selected, bool p_any_missing);

	ProjectDetailSidebar();
};

#endif // PROJECT_DETAIL_SIDEBAR_H
