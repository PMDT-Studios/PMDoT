/**************************************************************************/
/*  project_templates_view.h                                              */
/**************************************************************************/
/*  PMDoT Engine - Native Pixel Art & Architecture Templates View         */
/**************************************************************************/

#ifndef PROJECT_TEMPLATES_VIEW_H
#define PROJECT_TEMPLATES_VIEW_H

#include "scene/gui/scroll_container.h"
#include "scene/resources/style_box_flat.h"

class Button;
class GridContainer;
class Label;
class PanelContainer;

class ProjectTemplatesView : public ScrollContainer {
	GDCLASS(ProjectTemplatesView, ScrollContainer);

private:
	Label *header_title = nullptr;
	Label *header_subtitle = nullptr;
	GridContainer *cards_grid = nullptr;

	Ref<StyleBoxFlat> card_sb_normal;
	Ref<StyleBoxFlat> card_sb_hover;
	Vector<PanelContainer *> card_panels;
	Vector<Label *> card_titles;
	Vector<Label *> card_descs;
	Vector<Button *> card_buttons;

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

	ProjectTemplatesView();
};

#endif // PROJECT_TEMPLATES_VIEW_H
