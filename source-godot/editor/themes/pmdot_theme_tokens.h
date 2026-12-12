/**************************************************************************/
/*  pmdot_theme_tokens.h                                                  */
/**************************************************************************/
/*  PMDoT Engine - Shared Editor & Project Manager Design Tokens          */
/**************************************************************************/

#ifndef PMDOT_THEME_TOKENS_H
#define PMDOT_THEME_TOKENS_H

#include "core/math/color.h"

namespace PMDoTThemeTokens {

// Surface & Elevation layers (High-Contrast Dark Mode).
inline Color bg_base() { return Color::hex(0x07080BFF); }         // Viewports, canvas, code, inputs, logs.
inline Color bg_surface() { return Color::hex(0x101218FF); }      // Docks, top bar, bottom bar, panels.
inline Color bg_card() { return Color::hex(0x141720FF); }         // Cards, tags, inspector groups, modals, active tabs.
inline Color bg_hover() { return Color::hex(0x171A23FF); }        // Hover surface on list/tree/buttons.
inline Color bg_selected() { return Color::hex(0x151422FF); }     // Selected row/card surface.

// Borders & Dividers.
inline Color border_hairline() { return Color::hex(0x1F2330FF); } // 1px subtle panel & card divider.
inline Color border_hover() { return Color::hex(0x2E3446FF); }    // Hovered / elevated border.

// Primary Accent (Purple).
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

// Semantic Accents.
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
inline Color semantic_info() { return Color::hex(0x38BDF8FF); }

// Typography & Neutral States.
inline Color text_white() { return Color::hex(0xFFFFFFFF); }
inline Color text_primary() { return Color::hex(0xF9FAFBFF); }
inline Color text_secondary() { return Color::hex(0xA8B0C0FF); }
inline Color text_muted() { return Color::hex(0x788296FF); }
inline Color favorite_inactive() { return Color(0.61f, 0.64f, 0.69f, 0.35f); }
inline Color transparent() { return Color(0, 0, 0, 0); }

// Standard geometry tokens.
constexpr int DEFAULT_CORNER_RADIUS = 6;
constexpr int DEFAULT_BORDER_WIDTH = 1;
constexpr float DEFAULT_CONTRAST = 0.3f;

} // namespace PMDoTThemeTokens

#endif // PMDOT_THEME_TOKENS_H
