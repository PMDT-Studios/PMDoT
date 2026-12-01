/**************************************************************************/
/*  pm_theme_tokens.cpp                                                   */
/**************************************************************************/

#include "pm_theme_tokens.h"

#include "editor/editor_string_names.h"
#include "editor/themes/editor_scale.h"
#include "scene/animation/tween.h"
#include "scene/gui/box_container.h"
#include "scene/gui/dialogs.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/resources/style_box_line.h"
#include "scene/resources/theme.h"
#include "scene/scene_string_names.h"

void PMCenteredButton::_update_centering() {
	Ref<Texture2D> ic = get_icon();
	if (ic.is_null() || get_text().is_empty()) {
		_set_internal_margin(SIDE_LEFT, 0.0f);
		_set_internal_margin(SIDE_RIGHT, 0.0f);
		set_text_alignment(HORIZONTAL_ALIGNMENT_CENTER);
		queue_redraw();
		return;
	}

	set_text_alignment(HORIZONTAL_ALIGNMENT_LEFT);
	set_icon_alignment(HORIZONTAL_ALIGNMENT_LEFT);

	float min_w = get_minimum_size().width;
	float cur_w = get_size().width;
	float extra = MAX(0.0f, (cur_w - min_w) * 0.5f);
	float h_sep = MAX(0, get_theme_constant(SNAME("h_separation")));
	float margin = (extra > h_sep) ? (extra - h_sep) : 0.0f;

	if (is_layout_rtl()) {
		_set_internal_margin(SIDE_LEFT, 0.0f);
		_set_internal_margin(SIDE_RIGHT, margin);
	} else {
		_set_internal_margin(SIDE_LEFT, margin);
		_set_internal_margin(SIDE_RIGHT, 0.0f);
	}
	queue_redraw();
}

void PMCenteredButton::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY:
		case NOTIFICATION_RESIZED:
		case NOTIFICATION_THEME_CHANGED:
		case NOTIFICATION_TRANSLATION_CHANGED:
		case NOTIFICATION_LAYOUT_DIRECTION_CHANGED: {
			_update_centering();
		} break;
	}
}

PMCenteredButton::PMCenteredButton(const String &p_text) :
		Button(p_text) {
	set_focus_mode(FOCUS_NONE);
	add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	connect("minimum_size_changed", callable_mp(this, &PMCenteredButton::_update_centering));
}

namespace PMThemeTokens {

Ref<StyleBoxFlat> make_stylebox(Color p_bg, Color p_border, int p_border_w, int p_radius, int p_pad_x, int p_pad_y) {
	Ref<StyleBoxFlat> sb;
	sb.instantiate();
	sb->set_bg_color(p_bg);
	sb->set_border_width_all(p_border_w);
	sb->set_border_color(p_border);
	sb->set_corner_radius_all(Math::round(p_radius * EDSCALE));
	sb->set_content_margin_individual(Math::round(p_pad_x * EDSCALE), Math::round(p_pad_y * EDSCALE), Math::round(p_pad_x * EDSCALE), Math::round(p_pad_y * EDSCALE));
	return sb;
}

void apply_to_theme(const Ref<Theme> &p_theme) {
	ERR_FAIL_COND(p_theme.is_null());
	Theme *theme = p_theme.ptr();

	const Color border = border_hairline();
	const Color purple = primary_purple();

	theme->set_default_font_size(Math::round(15 * EDSCALE));
	theme->set_color("accent_color", EditorStringName(Editor), purple);
	theme->set_color("selection_color", EditorStringName(Editor), purple_selection());
	theme->set_color("font_hover_color", EditorStringName(Editor), primary_purple_light());
	theme->set_color("font_pressed_color", EditorStringName(Editor), purple);
	theme->set_color("icon_pressed_color", EditorStringName(Editor), purple);
	theme->set_color("icon_focus_color", EditorStringName(Editor), primary_purple_light());
	theme->set_color("icon_hover_color", EditorStringName(Editor), primary_purple_icon());

	Ref<StyleBoxFlat> sb_normal = make_stylebox(bg_surface(), border, 1, 8, 14, 8);
	Ref<StyleBoxFlat> sb_hover = make_stylebox(purple_bg_hover(), purple_border_hover(), 1, 8, 14, 8);
	Ref<StyleBoxFlat> sb_pressed = make_stylebox(purple_bg_pressed(), purple, 1, 8, 14, 8);
	Ref<StyleBoxFlat> sb_focus = make_stylebox(transparent(), purple, 1, 8, 0, 0);
	Ref<StyleBoxFlat> sb_disabled = make_stylebox(bg_base(), border, 1, 8, 14, 8);

	// Override Button-like controls (removes all Godot blue & enables colored hover).
	const char *btn_types[] = { "Button", "OptionButton", "CheckBox", "CheckButton", "MenuButton" };
	for (const char *bt : btn_types) {
		theme->set_stylebox("normal", bt, sb_normal);
		theme->set_stylebox("hover", bt, sb_hover);
		theme->set_stylebox("pressed", bt, sb_pressed);
		theme->set_stylebox("hover_pressed", bt, sb_pressed);
		theme->set_stylebox("focus", bt, sb_focus);
		theme->set_stylebox("disabled", bt, sb_disabled);
		theme->set_color("font_color", bt, text_primary());
		theme->set_color("font_hover_color", bt, primary_purple_light());
		theme->set_color("font_pressed_color", bt, primary_purple_light());
		theme->set_color("font_hover_pressed_color", bt, primary_purple_light());
		theme->set_color("font_focus_color", bt, text_primary());
		theme->set_color("font_disabled_color", bt, text_muted());
		theme->set_color("icon_normal_color", bt, text_secondary());
		theme->set_color("icon_hover_color", bt, primary_purple_icon());
		theme->set_color("icon_pressed_color", bt, purple);
		theme->set_color("icon_hover_pressed_color", bt, purple);
	}

	// LineEdit.
	theme->set_stylebox("normal", "LineEdit", make_stylebox(bg_base(), border, 1, 8, 12, 7));
	theme->set_stylebox("focus", "LineEdit", make_stylebox(bg_base(), purple, 1, 8, 12, 7));
	theme->set_color("font_color", "LineEdit", text_primary());
	theme->set_color("font_placeholder_color", "LineEdit", text_muted());
	theme->set_color("selection_color", "LineEdit", purple_selection_input());
	theme->set_color("caret_color", "LineEdit", purple);

	// PopupMenu (OptionButton dropdowns & context menus).
	theme->set_stylebox("panel", "PopupMenu", make_stylebox(bg_surface(), border_hover(), 1, 8, 8, 8));
	theme->set_stylebox("hover", "PopupMenu", make_stylebox(purple_bg_hover(), purple, 1, 6, 10, 6));
	theme->set_color("font_color", "PopupMenu", text_primary());
	theme->set_color("font_hover_color", "PopupMenu", primary_purple_light());
	theme->set_color("font_accelerator_color", "PopupMenu", text_secondary());

	// Separators.
	Ref<StyleBoxLine> hsep;
	hsep.instantiate();
	hsep->set_color(border);
	hsep->set_thickness(1);
	theme->set_stylebox("separator", "HSeparator", hsep);

	Ref<StyleBoxLine> vsep;
	vsep.instantiate();
	vsep->set_color(border);
	vsep->set_thickness(1);
	vsep->set_vertical(true);
	theme->set_stylebox("separator", "VSeparator", vsep);

	// ScrollBars.
	Ref<StyleBoxFlat> scroll_bg = make_stylebox(bg_base(), bg_base(), 0, 4, 2, 2);
	Ref<StyleBoxFlat> grabber_normal = make_stylebox(border_hover(), border_hover(), 0, 4, 3, 3);
	Ref<StyleBoxFlat> grabber_hover = make_stylebox(purple, purple, 0, 4, 3, 3);
	const char *sb_types[] = { "VScrollBar", "HScrollBar" };
	for (const char *sbt : sb_types) {
		theme->set_stylebox("scroll", sbt, scroll_bg);
		theme->set_stylebox("scroll_focus", sbt, scroll_bg);
		theme->set_stylebox("grabber", sbt, grabber_normal);
		theme->set_stylebox("grabber_highlight", sbt, grabber_hover);
		theme->set_stylebox("grabber_pressed", sbt, grabber_hover);
	}

	// TabContainer & TabBar (e.g. EditorAbout).
	Ref<StyleBoxFlat> tab_unselected = make_stylebox(bg_surface(), border, 1, 6, 12, 6);
	Ref<StyleBoxFlat> tab_hovered = make_stylebox(purple_bg_hover(), purple_border_hover(), 1, 6, 12, 6);
	Ref<StyleBoxFlat> tab_selected = make_stylebox(purple_bg_pressed(), purple, 1, 6, 12, 6);
	theme->set_stylebox("panel", "TabContainer", make_stylebox(bg_base(), border, 1, 8, 12, 12));
	const char *tab_types[] = { "TabContainer", "TabBar" };
	for (const char *tt : tab_types) {
		theme->set_stylebox("tab_unselected", tt, tab_unselected);
		theme->set_stylebox("tab_hovered", tt, tab_hovered);
		theme->set_stylebox("tab_selected", tt, tab_selected);
		theme->set_color("font_unselected_color", tt, text_secondary());
		theme->set_color("font_hovered_color", tt, primary_purple_light());
		theme->set_color("font_selected_color", tt, text_primary());
	}

	// Tooltips.
	theme->set_stylebox("panel", "TooltipPanel", make_stylebox(bg_surface(), border_hover(), 1, 6, 10, 6));
	theme->set_color("font_color", "TooltipLabel", text_primary());

	// Tree & ItemList (EditorFileDialog).
	Ref<StyleBoxFlat> list_sel = make_stylebox(purple_bg_pressed(), purple, 1, 6, 6, 4);
	Ref<StyleBoxFlat> list_hover = make_stylebox(bg_hover(), border, 0, 6, 6, 4);
	Ref<StyleBoxFlat> list_panel = make_stylebox(bg_base(), border, 1, 8, 8, 8);
	theme->set_stylebox("panel", "Tree", list_panel);
	theme->set_stylebox("selected", "Tree", list_sel);
	theme->set_stylebox("selected_focus", "Tree", list_sel);
	theme->set_stylebox("hover", "Tree", list_hover);
	theme->set_color("font_color", "Tree", text_primary());
	theme->set_color("font_selected_color", "Tree", primary_purple_light());

	theme->set_stylebox("panel", "ItemList", list_panel);
	theme->set_stylebox("selected", "ItemList", list_sel);
	theme->set_stylebox("selected_focus", "ItemList", list_sel);
	theme->set_stylebox("hovered", "ItemList", list_hover);
	theme->set_color("font_color", "ItemList", text_primary());
	theme->set_color("font_selected_color", "ItemList", primary_purple_light());

	// AcceptDialog & ConfirmationDialog.
	Ref<StyleBoxFlat> dlg_bg = make_stylebox(bg_surface(), border_hover(), 1, 10, 22, 20);
	theme->set_stylebox("panel", "AcceptDialog", dlg_bg);
	theme->set_stylebox("panel", "ConfirmationDialog", dlg_bg);
	theme->set_constant("buttons_min_height", "AcceptDialog", Math::round(40 * EDSCALE));
	theme->set_constant("buttons_min_width", "AcceptDialog", Math::round(115 * EDSCALE));
	theme->set_stylebox("Focus", EditorStringName(EditorStyles), sb_focus);
}

struct ButtonSkin {
	Color bg, border, bg_hover, border_hover, bg_pressed, border_pressed;
	int pad_x = 14;
	int pad_y = 9;
	int min_height = 40;
	float font_size = 14.5f;
	bool bold = false;
	Color font, font_hover, font_pressed;
	Color icon, icon_hover, icon_pressed;
};

static void _apply_button_skin(Button *p_btn, const ButtonSkin &p_skin) {
	if (!p_btn) {
		return;
	}
	p_btn->set_custom_minimum_size(Size2(0, p_skin.min_height * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));

	Ref<StyleBoxFlat> pressed = make_stylebox(p_skin.bg_pressed, p_skin.border_pressed, 1, 8, p_skin.pad_x, p_skin.pad_y);
	p_btn->add_theme_style_override(CoreStringName(normal), make_stylebox(p_skin.bg, p_skin.border, 1, 8, p_skin.pad_x, p_skin.pad_y));
	p_btn->add_theme_style_override(SNAME("hover"), make_stylebox(p_skin.bg_hover, p_skin.border_hover, 1, 8, p_skin.pad_x, p_skin.pad_y));
	p_btn->add_theme_style_override(SceneStringName(pressed), pressed);
	p_btn->add_theme_style_override(SNAME("disabled"), make_stylebox(bg_base(), border_hairline(), 1, 8, p_skin.pad_x, p_skin.pad_y));

	if (p_skin.bold) {
		p_btn->add_theme_font_override(SceneStringName(font), p_btn->get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	}
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(p_skin.font_size * EDSCALE));

	p_btn->add_theme_color_override(SceneStringName(font_color), p_skin.font);
	p_btn->add_theme_color_override(SNAME("font_hover_color"), p_skin.font_hover);
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), p_skin.font_pressed);
	p_btn->add_theme_color_override(SNAME("font_disabled_color"), text_muted());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), p_skin.icon);
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), p_skin.icon_hover);
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), p_skin.icon_pressed);
	p_btn->add_theme_color_override(SNAME("icon_disabled_color"), text_muted());
}

void style_primary_purple_button(Button *p_btn) {
	ButtonSkin s;
	s.bg = s.border = primary_purple();
	s.bg_hover = primary_purple_hover();
	s.border_hover = primary_purple_light();
	s.bg_pressed = primary_purple_pressed();
	s.border_pressed = primary_purple_light();
	s.pad_x = 16;
	s.pad_y = 10;
	s.min_height = 44;
	s.font_size = 15.5f;
	s.bold = true;
	s.font = s.icon = text_primary();
	s.font_hover = s.icon_hover = text_white();
	s.font_pressed = s.icon_pressed = primary_purple_light();
	_apply_button_skin(p_btn, s);
}

void style_accent_green_button(Button *p_btn) {
	ButtonSkin s;
	s.bg = s.border = accent_green();
	s.bg_hover = accent_green_hover();
	s.border_hover = accent_green_light();
	s.bg_pressed = accent_green_pressed();
	s.border_pressed = accent_green_light();
	s.pad_x = 16;
	s.pad_y = 10;
	s.min_height = 42;
	s.font_size = 15.5f;
	s.bold = true;
	s.font = s.icon = bg_base();
	s.font_hover = s.icon_hover = text_on_accent_hover();
	s.font_pressed = s.icon_pressed = bg_base();
	_apply_button_skin(p_btn, s);
}

void style_secondary_button(Button *p_btn) {
	ButtonSkin s;
	s.bg = bg_surface();
	s.border = border_hairline();
	s.bg_hover = purple_bg_hover();
	s.border_hover = purple_border_hover();
	s.bg_pressed = bg_selected();
	s.border_pressed = primary_purple();
	s.font = text_primary();
	s.font_hover = primary_purple_light();
	s.font_pressed = primary_purple();
	s.icon = text_secondary();
	s.icon_hover = primary_purple_icon();
	s.icon_pressed = primary_purple();
	_apply_button_skin(p_btn, s);
}

void style_danger_button(Button *p_btn) {
	ButtonSkin s;
	s.bg = danger_bg_normal();
	s.border = danger_border_normal();
	s.bg_hover = danger_bg_hover();
	s.border_hover = danger_red();
	s.bg_pressed = danger_bg_pressed();
	s.border_pressed = danger_red_hover();
	s.font = text_primary();
	s.font_hover = danger_red_hover();
	s.font_pressed = danger_red();
	s.icon = danger_red();
	s.icon_hover = danger_red_hover();
	s.icon_pressed = danger_red();
	_apply_button_skin(p_btn, s);
}

void style_option_button(OptionButton *p_btn, int p_min_width, int p_min_height, float p_font_size) {
	if (!p_btn) {
		return;
	}
	p_btn->set_custom_minimum_size(Size2(p_min_width * EDSCALE, p_min_height * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), make_stylebox(bg_surface(), border_hairline(), 1, 8, 12, 7));
	p_btn->add_theme_style_override(SNAME("hover"), make_stylebox(purple_bg_hover(), purple_border_hover(), 1, 8, 12, 7));
	p_btn->add_theme_color_override(SceneStringName(font_color), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), primary_purple_light());
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(p_font_size * EDSCALE));
}

void style_tab_button(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	const Color clear = transparent();
	p_btn->set_custom_minimum_size(Size2(0, 36 * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(6 * EDSCALE));
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(15 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), make_stylebox(clear, clear, 0, 6, 14, 5));
	p_btn->add_theme_style_override(SNAME("hover"), make_stylebox(purple_bg_hover(), clear, 0, 6, 14, 5));
	p_btn->add_theme_style_override(SceneStringName(pressed), make_stylebox(purple_bg_pressed(), clear, 0, 6, 14, 5));
	p_btn->add_theme_style_override(SNAME("hover_pressed"), make_stylebox(purple_bg_hover_pressed(), clear, 0, 6, 14, 5));
	p_btn->add_theme_color_override(SceneStringName(font_color), text_secondary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_pressed_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), text_secondary());
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), primary_purple_icon());
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), primary_purple());
	p_btn->add_theme_color_override(SNAME("icon_hover_pressed_color"), primary_purple_light());
}

void style_filter_pill(Button *p_btn, const Ref<StyleBoxFlat> &p_normal, const Ref<StyleBoxFlat> &p_hover, const Ref<StyleBoxFlat> &p_pressed) {
	if (!p_btn) {
		return;
	}
	p_btn->set_custom_minimum_size(Size2(0, 34 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), p_normal);
	p_btn->add_theme_style_override(SNAME("hover"), p_hover);
	p_btn->add_theme_style_override(SceneStringName(pressed), p_pressed);
	p_btn->add_theme_style_override(SNAME("hover_pressed"), p_pressed);
	p_btn->add_theme_color_override(SceneStringName(font_color), text_secondary());
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("font_hover_pressed_color"), primary_purple_light());
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
}

void style_input_field(LineEdit *p_edit, float p_font_size, int p_min_height, bool p_surface_skin) {
	if (!p_edit) {
		return;
	}
	p_edit->set_custom_minimum_size(Size2(0, p_min_height * EDSCALE));
	p_edit->add_theme_font_size_override(SceneStringName(font_size), Math::round(p_font_size * EDSCALE));
	if (p_surface_skin) {
		p_edit->add_theme_style_override(CoreStringName(normal), make_stylebox(bg_surface(), border_hairline(), 1, 8, 14, 8));
		p_edit->add_theme_style_override(SNAME("focus"), make_stylebox(bg_surface(), primary_purple(), 1, 8, 14, 8));
		p_edit->add_theme_color_override(SceneStringName(font_color), text_primary());
		p_edit->add_theme_color_override(SNAME("font_placeholder_color"), text_muted());
	}
}

void style_badge_label(Label *p_lbl, const Ref<StyleBoxFlat> &p_style, Color p_text_color, float p_font_size) {
	if (!p_lbl) {
		return;
	}
	p_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(p_font_size * EDSCALE));
	p_lbl->add_theme_color_override(SceneStringName(font_color), p_text_color);
	if (p_style.is_valid()) {
		p_lbl->add_theme_style_override(CoreStringName(normal), p_style);
	}
}

void style_header_labels(Label *p_title, Label *p_subtitle) {
	if (p_title) {
		p_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(22 * EDSCALE));
		p_title->add_theme_color_override(SceneStringName(font_color), text_primary());
	}
	if (p_subtitle) {
		p_subtitle->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
		p_subtitle->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
		p_subtitle->add_theme_color_override(SceneStringName(font_color), text_secondary());
	}
}

void style_dialog_buttons(AcceptDialog *p_dialog, DialogButtonRole p_ok_role) {
	if (!p_dialog) {
		return;
	}
	Button *ok_btn = p_dialog->get_ok_button();
	if (ok_btn) {
		switch (p_ok_role) {
			case DIALOG_OK_GREEN:
				style_accent_green_button(ok_btn);
				break;
			case DIALOG_OK_DANGER:
				style_danger_button(ok_btn);
				ok_btn->add_theme_font_override(SceneStringName(font), ok_btn->get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
				break;
			case DIALOG_OK_PURPLE:
			default:
				style_primary_purple_button(ok_btn);
				break;
		}
		ok_btn->set_custom_minimum_size(Size2(120 * EDSCALE, 40 * EDSCALE));
	}

	ConfirmationDialog *conf = Object::cast_to<ConfirmationDialog>(p_dialog);
	if (conf) {
		Button *cancel_btn = conf->get_cancel_button();
		if (cancel_btn) {
			style_secondary_button(cancel_btn);
			cancel_btn->set_custom_minimum_size(Size2(110 * EDSCALE, 40 * EDSCALE));
		}
	}
}

VBoxContainer *create_centered_card(Control *p_parent, int p_card_min_width, int p_margin_top, int p_margin_bottom) {
	ERR_FAIL_NULL_V(p_parent, nullptr);

	MarginContainer *margin = memnew(MarginContainer);
	margin->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	margin->add_theme_constant_override("margin_left", Math::round(24 * EDSCALE));
	margin->add_theme_constant_override("margin_right", Math::round(24 * EDSCALE));
	margin->add_theme_constant_override("margin_top", Math::round(p_margin_top * EDSCALE));
	margin->add_theme_constant_override("margin_bottom", Math::round(p_margin_bottom * EDSCALE));
	p_parent->add_child(margin);

	HBoxContainer *center_hb = memnew(HBoxContainer);
	center_hb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	margin->add_child(center_hb);

	Control *left_sp = memnew(Control);
	left_sp->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_hb->add_child(left_sp);

	PanelContainer *card = memnew(PanelContainer);
	card->set_custom_minimum_size(Size2(p_card_min_width * EDSCALE, 0));
	card->add_theme_style_override(SceneStringName(panel), make_stylebox(bg_surface(), border_hairline(), 1, 12, 28, 24));
	center_hb->add_child(card);

	Control *right_sp = memnew(Control);
	right_sp->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	center_hb->add_child(right_sp);

	VBoxContainer *vb = memnew(VBoxContainer);
	vb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
	card->add_child(vb);
	return vb;
}

static void _tween_scale(Button *p_btn, float p_target, double p_duration) {
	p_btn->set_pivot_offset(p_btn->get_size() * 0.5f);
	Ref<Tween> tw = p_btn->create_tween();
	tw->set_trans(Tween::TRANS_CUBIC);
	tw->set_ease(Tween::EASE_OUT);
	tw->tween_property(p_btn, NodePath("scale"), Vector2(p_target, p_target), p_duration);
}

static void _on_btn_down(Button *p_btn) {
	if (!p_btn || !p_btn->is_inside_tree() || p_btn->is_disabled()) {
		return;
	}
	_tween_scale(p_btn, 0.98f, 0.1);
}

static void _on_btn_up(Button *p_btn) {
	if (!p_btn || !p_btn->is_inside_tree()) {
		return;
	}
	_tween_scale(p_btn, 1.0f, 0.12);
}

void attach_button_feedback(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	Callable down_cb = callable_mp_static(&_on_btn_down).bind(p_btn);
	Callable up_cb = callable_mp_static(&_on_btn_up).bind(p_btn);
	if (!p_btn->is_connected("button_down", down_cb)) {
		p_btn->connect("button_down", down_cb);
	}
	if (!p_btn->is_connected("button_up", up_cb)) {
		p_btn->connect("button_up", up_cb);
	}
}

} // namespace PMThemeTokens
