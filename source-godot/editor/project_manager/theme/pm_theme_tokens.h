/**************************************************************************/
/*  pm_theme_tokens.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Design Tokens & Reusable UI Helpers    */
/**************************************************************************/

#ifndef PM_THEME_TOKENS_H
#define PM_THEME_TOKENS_H

#include "core/math/color.h"
#include "editor/themes/pmdot_theme_tokens.h"
#include "scene/gui/button.h"
#include "scene/resources/style_box_flat.h"
#include "scene/resources/theme.h"

class AcceptDialog;
class Label;
class LineEdit;
class OptionButton;
class VBoxContainer;

class PMCenteredButton : public Button {
	GDCLASS(PMCenteredButton, Button);

	void _update_centering();

protected:
	void _notification(int p_what);

public:
	PMCenteredButton(const String &p_text = String());
};

namespace PMThemeTokens {

enum DialogButtonRole {
	DIALOG_OK_PURPLE,
	DIALOG_OK_GREEN,
	DIALOG_OK_DANGER,
};

// Palette tokens (forwarded from shared PMDoTThemeTokens single source of truth).
inline Color bg_base() { return PMDoTThemeTokens::bg_base(); }
inline Color bg_surface() { return PMDoTThemeTokens::bg_surface(); }
inline Color bg_tag() { return PMDoTThemeTokens::bg_card(); }
inline Color bg_hover() { return PMDoTThemeTokens::bg_hover(); }
inline Color bg_selected() { return PMDoTThemeTokens::bg_selected(); }
inline Color border_hairline() { return PMDoTThemeTokens::border_hairline(); }
inline Color border_hover() { return PMDoTThemeTokens::border_hover(); }

inline Color primary_purple() { return PMDoTThemeTokens::primary_purple(); }
inline Color primary_purple_hover() { return PMDoTThemeTokens::primary_purple_hover(); }
inline Color primary_purple_pressed() { return PMDoTThemeTokens::primary_purple_pressed(); }
inline Color primary_purple_light() { return PMDoTThemeTokens::primary_purple_light(); }
inline Color primary_purple_icon() { return PMDoTThemeTokens::primary_purple_icon(); }
inline Color purple_bg_hover() { return PMDoTThemeTokens::purple_bg_hover(); }
inline Color purple_bg_pressed() { return PMDoTThemeTokens::purple_bg_pressed(); }
inline Color purple_bg_hover_pressed() { return PMDoTThemeTokens::purple_bg_hover_pressed(); }
inline Color purple_border_hover() { return PMDoTThemeTokens::purple_border_hover(); }
inline Color purple_selection() { return PMDoTThemeTokens::purple_selection(); }
inline Color purple_selection_input() { return PMDoTThemeTokens::purple_selection_input(); }

inline Color accent_green() { return PMDoTThemeTokens::accent_green(); }
inline Color accent_green_hover() { return PMDoTThemeTokens::accent_green_hover(); }
inline Color accent_green_pressed() { return PMDoTThemeTokens::accent_green_pressed(); }
inline Color accent_green_light() { return PMDoTThemeTokens::accent_green_light(); }
inline Color text_on_accent_hover() { return PMDoTThemeTokens::text_on_accent_hover(); }

inline Color danger_red() { return PMDoTThemeTokens::danger_red(); }
inline Color danger_red_hover() { return PMDoTThemeTokens::danger_red_hover(); }
inline Color danger_bg_normal() { return PMDoTThemeTokens::danger_bg_normal(); }
inline Color danger_border_normal() { return PMDoTThemeTokens::danger_border_normal(); }
inline Color danger_bg_hover() { return PMDoTThemeTokens::danger_bg_hover(); }
inline Color danger_bg_pressed() { return PMDoTThemeTokens::danger_bg_pressed(); }

inline Color warning_amber() { return PMDoTThemeTokens::warning_amber(); }
inline Color semantic_info() { return PMDoTThemeTokens::semantic_info(); }

inline Color text_white() { return PMDoTThemeTokens::text_white(); }
inline Color text_primary() { return PMDoTThemeTokens::text_primary(); }
inline Color text_secondary() { return PMDoTThemeTokens::text_secondary(); }
inline Color text_muted() { return PMDoTThemeTokens::text_muted(); }
inline Color favorite_inactive() { return PMDoTThemeTokens::favorite_inactive(); }
inline Color transparent() { return PMDoTThemeTokens::transparent(); }

// Theme & StyleBox builders.
Ref<StyleBoxFlat> make_stylebox(Color p_bg, Color p_border, int p_border_w = 1, int p_radius = 8, int p_pad_x = 12, int p_pad_y = 7);
void apply_to_theme(const Ref<Theme> &p_theme);

// Reusable control stylers & layout builders.
void style_primary_purple_button(Button *p_btn);
void style_accent_green_button(Button *p_btn);
void style_secondary_button(Button *p_btn);
void style_danger_button(Button *p_btn);
void style_option_button(OptionButton *p_btn, int p_min_width = 0, int p_min_height = 38, float p_font_size = 14.0f);
void style_tab_button(Button *p_btn);
void style_filter_pill(Button *p_btn, const Ref<StyleBoxFlat> &p_normal, const Ref<StyleBoxFlat> &p_hover, const Ref<StyleBoxFlat> &p_pressed);
void style_input_field(LineEdit *p_edit, float p_font_size = 14.5f, int p_min_height = 40, bool p_surface_skin = false);
void style_badge_label(Label *p_lbl, const Ref<StyleBoxFlat> &p_style, Color p_text_color, float p_font_size = 12.5f);
void style_header_labels(Label *p_title, Label *p_subtitle);
void style_dialog_buttons(AcceptDialog *p_dialog, DialogButtonRole p_ok_role = DIALOG_OK_PURPLE);
VBoxContainer *create_centered_card(Control *p_parent, int p_card_min_width, int p_margin_top = 16, int p_margin_bottom = 24);
void attach_button_feedback(Button *p_btn);

} // namespace PMThemeTokens

#endif // PM_THEME_TOKENS_H
