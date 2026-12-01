/**************************************************************************/
/*  pm_theme_tokens.h                                                     */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Design Tokens & Reusable UI Helpers    */
/**************************************************************************/

#ifndef PM_THEME_TOKENS_H
#define PM_THEME_TOKENS_H

#include "core/math/color.h"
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

// Palette tokens (single source of truth for Project Manager colors).
inline Color bg_base() { return Color::hex(0x07080BFF); }
inline Color bg_surface() { return Color::hex(0x101218FF); }
inline Color bg_tag() { return Color::hex(0x141720FF); }
inline Color bg_hover() { return Color::hex(0x171A23FF); }
inline Color bg_selected() { return Color::hex(0x151422FF); }
inline Color border_hairline() { return Color::hex(0x1F2330FF); }
inline Color border_hover() { return Color::hex(0x2E3446FF); }

inline Color primary_purple() { return Color::hex(0x8B5CF6FF); }
inline Color primary_purple_hover() { return Color::hex(0x9D74F7FF); }
inline Color primary_purple_pressed() { return Color::hex(0x7C3AEDFF); }
inline Color primary_purple_light() { return Color::hex(0xC4B5FDFF); }
inline Color primary_purple_icon() { return Color::hex(0xA78BFAFF); }
inline Color purple_bg_hover() { return Color::hex(0x1A162DFF); }
inline Color purple_bg_pressed() { return Color::hex(0x1B1630FF); }
inline Color purple_bg_hover_pressed() { return Color::hex(0x221C3BFF); }
inline Color purple_border_hover() { return Color::hex(0x7C5CE6FF); }
inline Color purple_selection() { return Color::hex(0x8B5CF645); }
inline Color purple_selection_input() { return Color::hex(0x8B5CF655); }

inline Color accent_green() { return Color::hex(0x10B981FF); }
inline Color accent_green_hover() { return Color::hex(0x34D399FF); }
inline Color accent_green_pressed() { return Color::hex(0x059669FF); }
inline Color accent_green_light() { return Color::hex(0xA7F3D0FF); }
inline Color text_on_accent_hover() { return Color::hex(0x031A10FF); }

inline Color danger_red() { return Color::hex(0xEF4444FF); }
inline Color danger_red_hover() { return Color::hex(0xF87171FF); }
inline Color danger_bg_normal() { return Color::hex(0x141016FF); }
inline Color danger_border_normal() { return Color::hex(0x2C1F28FF); }
inline Color danger_bg_hover() { return Color::hex(0x261319FF); }
inline Color danger_bg_pressed() { return Color::hex(0x36141BFF); }

inline Color warning_amber() { return Color::hex(0xF59E0BFF); }

inline Color text_white() { return Color::hex(0xFFFFFFFF); }
inline Color text_primary() { return Color::hex(0xF9FAFBFF); }
inline Color text_secondary() { return Color::hex(0xA8B0C0FF); }
inline Color text_muted() { return Color::hex(0x788296FF); }
inline Color favorite_inactive() { return Color(0.61f, 0.64f, 0.69f, 0.35f); }
inline Color transparent() { return Color(0, 0, 0, 0); }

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
