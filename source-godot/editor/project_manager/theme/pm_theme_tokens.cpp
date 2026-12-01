/**************************************************************************/
/*  pm_theme_tokens.cpp                                                   */
/**************************************************************************/

#include "pm_theme_tokens.h"

#include "editor/editor_string_names.h"
#include "editor/themes/editor_scale.h"
#include "scene/animation/tween.h"
#include "scene/gui/dialogs.h"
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

void style_primary_purple_button(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	Ref<StyleBoxFlat> sb = make_stylebox(primary_purple(), primary_purple(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_h = make_stylebox(primary_purple_hover(), primary_purple_light(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_p = make_stylebox(Color::hex(0x7C3AEDFF), primary_purple_light(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_d = make_stylebox(bg_base(), border_hairline(), 1, 8, 16, 10);
	p_btn->set_custom_minimum_size(Size2(0, 44 * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), sb);
	p_btn->add_theme_style_override(SNAME("hover"), sb_h);
	p_btn->add_theme_style_override(SceneStringName(pressed), sb_p);
	p_btn->add_theme_style_override(SNAME("disabled"), sb_d);
	p_btn->add_theme_font_override(SceneStringName(font), p_btn->get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(15.5 * EDSCALE));
	p_btn->add_theme_color_override(SceneStringName(font_color), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), Color::hex(0xFFFFFFFF));
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("font_disabled_color"), text_muted());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), text_primary());
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), Color::hex(0xFFFFFFFF));
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("icon_disabled_color"), text_muted());
}

void style_accent_green_button(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	Ref<StyleBoxFlat> sb = make_stylebox(accent_green(), accent_green(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_h = make_stylebox(accent_green_hover(), accent_green_light(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_p = make_stylebox(Color::hex(0x059669FF), accent_green_light(), 1, 8, 16, 10);
	Ref<StyleBoxFlat> sb_d = make_stylebox(bg_base(), border_hairline(), 1, 8, 16, 10);
	p_btn->set_custom_minimum_size(Size2(0, 42 * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), sb);
	p_btn->add_theme_style_override(SNAME("hover"), sb_h);
	p_btn->add_theme_style_override(SceneStringName(pressed), sb_p);
	p_btn->add_theme_style_override(SNAME("disabled"), sb_d);
	p_btn->add_theme_font_override(SceneStringName(font), p_btn->get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(15.5 * EDSCALE));
	p_btn->add_theme_color_override(SceneStringName(font_color), bg_base());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), Color::hex(0x031A10FF));
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), bg_base());
	p_btn->add_theme_color_override(SNAME("font_disabled_color"), text_muted());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), bg_base());
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), Color::hex(0x031A10FF));
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), bg_base());
	p_btn->add_theme_color_override(SNAME("icon_disabled_color"), text_muted());
}

void style_secondary_button(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	Ref<StyleBoxFlat> sb = make_stylebox(bg_surface(), border_hairline(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_h = make_stylebox(purple_bg_hover(), purple_border_hover(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_p = make_stylebox(bg_selected(), primary_purple(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_d = make_stylebox(bg_base(), border_hairline(), 1, 8, 14, 9);
	p_btn->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), sb);
	p_btn->add_theme_style_override(SNAME("hover"), sb_h);
	p_btn->add_theme_style_override(SceneStringName(pressed), sb_p);
	p_btn->add_theme_style_override(SNAME("disabled"), sb_d);
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	p_btn->add_theme_color_override(SceneStringName(font_color), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), primary_purple_light());
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), primary_purple());
	p_btn->add_theme_color_override(SNAME("font_disabled_color"), text_muted());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), text_secondary());
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), primary_purple_icon());
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), primary_purple());
	p_btn->add_theme_color_override(SNAME("icon_disabled_color"), text_muted());
}

void style_danger_button(Button *p_btn) {
	if (!p_btn) {
		return;
	}
	Ref<StyleBoxFlat> sb = make_stylebox(danger_bg_normal(), danger_border_normal(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_h = make_stylebox(danger_bg_hover(), danger_red(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_p = make_stylebox(Color::hex(0x36141BFF), danger_red_hover(), 1, 8, 14, 9);
	Ref<StyleBoxFlat> sb_d = make_stylebox(bg_base(), border_hairline(), 1, 8, 14, 9);
	p_btn->set_custom_minimum_size(Size2(0, 40 * EDSCALE));
	p_btn->add_theme_constant_override("h_separation", Math::round(8 * EDSCALE));
	p_btn->add_theme_style_override(CoreStringName(normal), sb);
	p_btn->add_theme_style_override(SNAME("hover"), sb_h);
	p_btn->add_theme_style_override(SceneStringName(pressed), sb_p);
	p_btn->add_theme_style_override(SNAME("disabled"), sb_d);
	p_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	p_btn->add_theme_color_override(SceneStringName(font_color), text_primary());
	p_btn->add_theme_color_override(SNAME("font_hover_color"), danger_red_hover());
	p_btn->add_theme_color_override(SNAME("font_pressed_color"), danger_red());
	p_btn->add_theme_color_override(SNAME("font_disabled_color"), text_muted());
	p_btn->add_theme_color_override(SNAME("icon_normal_color"), danger_red());
	p_btn->add_theme_color_override(SNAME("icon_hover_color"), danger_red_hover());
	p_btn->add_theme_color_override(SNAME("icon_pressed_color"), danger_red());
	p_btn->add_theme_color_override(SNAME("icon_disabled_color"), text_muted());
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

static void _on_btn_down(Button *p_btn) {
	if (!p_btn || !p_btn->is_inside_tree() || p_btn->is_disabled()) {
		return;
	}
	p_btn->set_pivot_offset(p_btn->get_size() * 0.5f);
	Ref<Tween> tw = p_btn->create_tween();
	tw->set_trans(Tween::TRANS_CUBIC);
	tw->set_ease(Tween::EASE_OUT);
	tw->tween_property(p_btn, NodePath("scale"), Vector2(0.98f, 0.98f), 0.1);
}

static void _on_btn_up(Button *p_btn) {
	if (!p_btn || !p_btn->is_inside_tree()) {
		return;
	}
	p_btn->set_pivot_offset(p_btn->get_size() * 0.5f);
	Ref<Tween> tw = p_btn->create_tween();
	tw->set_trans(Tween::TRANS_CUBIC);
	tw->set_ease(Tween::EASE_OUT);
	tw->tween_property(p_btn, NodePath("scale"), Vector2(1.0f, 1.0f), 0.12);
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
