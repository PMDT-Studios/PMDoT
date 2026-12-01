/**************************************************************************/
/*  project_templates_view.h                                              */
/**************************************************************************/
/*  PMDoT Engine - Native Pixel Art & Architecture Templates View         */
/**************************************************************************/

#ifndef PROJECT_TEMPLATES_VIEW_H
#define PROJECT_TEMPLATES_VIEW_H

#include "scene/gui/scroll_container.h"

class Button;
class GridContainer;
class Label;
class PanelContainer;
class VBoxContainer;

class ProjectTemplatesView : public ScrollContainer {
	GDCLASS(ProjectTemplatesView, ScrollContainer);

public:
	struct TemplateDef {
		String id;
		String title_key;
		String desc_key;
		String resolution_badge;
		String language_badge;
		String arch_badge;
		int preset_idx = 0;
		int arch_idx = 0;
		int lang_idx = 0;
		bool forward_plus = false;
		String default_tags;
	};

private:
	VBoxContainer *root_vb = nullptr;
	Label *header_title = nullptr;
	Label *header_subtitle = nullptr;
	GridContainer *cards_grid = nullptr;

	Vector<TemplateDef> templates;
	Vector<PanelContainer *> card_panels;
	Vector<Label *> card_titles;
	Vector<Label *> card_descs;
	Vector<Button *> card_buttons;

	void _populate_templates();
	void _build_ui();
	void _apply_styles();
	void _update_grid_columns();
	void _on_card_hover(int p_index, bool p_hover);
	void _on_use_template_pressed(int p_index);

protected:
	void _notification(int p_what);
	static void _bind_methods();

public:
	void update_translations();
	const Vector<TemplateDef> &get_templates() const { return templates; }

	ProjectTemplatesView();
};

#endif // PROJECT_TEMPLATES_VIEW_H
