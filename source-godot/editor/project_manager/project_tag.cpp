/**************************************************************************/
/*  project_tag.cpp                                                       */
/**************************************************************************/

#include "project_tag.h"

#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/button.h"
#include "scene/gui/color_rect.h"
#include "scene/resources/style_box_flat.h"

void ProjectTag::_notification(int p_what) {
	if (display_close && p_what == NOTIFICATION_THEME_CHANGED) {
		button->set_icon(get_theme_icon(SNAME("close"), SNAME("TabBar")));
	}
}

void ProjectTag::connect_button_to(const Callable &p_callable) {
	button->connect(SceneStringName(pressed), p_callable, CONNECT_DEFERRED);
}

const String ProjectTag::get_tag() const {
	return tag_string;
}

ProjectTag::ProjectTag(const String &p_text, bool p_display_close) {
	add_theme_constant_override(SNAME("separation"), 0);
	set_v_size_flags(SIZE_SHRINK_CENTER);
	tag_string = p_text;
	display_close = p_display_close;

	Color tag_color = PMThemeTokens::primary_purple();

	ColorRect *cr = memnew(ColorRect);
	add_child(cr);
	cr->set_custom_minimum_size(Vector2(3, 0) * EDSCALE);
	cr->set_color(tag_color);

	button = memnew(Button);
	add_child(button);
	button->set_auto_translate_mode(AUTO_TRANSLATE_MODE_DISABLED);
	button->set_text(p_text.capitalize());
	button->set_focus_mode(FOCUS_NONE);
	button->set_icon_alignment(HORIZONTAL_ALIGNMENT_RIGHT);
	button->set_theme_type_variation(SNAME("ProjectTag"));
	button->add_theme_font_size_override(SceneStringName(font_size), Math::round(12.5 * EDSCALE));
	button->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	button->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
	button->add_theme_color_override(SNAME("font_pressed_color"), PMThemeTokens::primary_purple());
	button->add_theme_color_override(SNAME("icon_normal_color"), PMThemeTokens::text_secondary());
	button->add_theme_color_override(SNAME("icon_hover_color"), PMThemeTokens::danger_red_hover());

	Ref<StyleBoxFlat> sb_normal;
	sb_normal.instantiate();
	sb_normal->set_bg_color(Color::hex(0x141720FF));
	sb_normal->set_border_width_all(1);
	sb_normal->set_border_color(PMThemeTokens::border_hairline());
	sb_normal->set_corner_radius(CORNER_TOP_RIGHT, 6 * EDSCALE);
	sb_normal->set_corner_radius(CORNER_BOTTOM_RIGHT, 6 * EDSCALE);
	sb_normal->set_content_margin_individual(6 * EDSCALE, 2 * EDSCALE, 7 * EDSCALE, 2 * EDSCALE);
	button->add_theme_style_override(CoreStringName(normal), sb_normal);

	Ref<StyleBoxFlat> sb_hover = sb_normal->duplicate();
	sb_hover->set_bg_color(PMThemeTokens::purple_bg_hover());
	sb_hover->set_border_color(PMThemeTokens::primary_purple());
	button->add_theme_style_override(SNAME("hover"), sb_hover);
	button->add_theme_style_override(SceneStringName(pressed), sb_hover);
}
