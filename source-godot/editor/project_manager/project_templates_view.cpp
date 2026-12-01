/**************************************************************************/
/*  project_templates_view.cpp                                            */
/**************************************************************************/
/*  PMDoT Engine - Native Pixel Art & Architecture Templates View         */
/**************************************************************************/

#include "project_templates_view.h"

#include "editor/editor_string_names.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/themes/editor_scale.h"
#include "scene/gui/box_container.h"
#include "scene/gui/button.h"
#include "scene/gui/grid_container.h"
#include "scene/gui/label.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/panel_container.h"
#include "scene/resources/style_box_flat.h"

void ProjectTemplatesView::_populate_templates() {
	templates.clear();

	templates.push_back({ "px320_mvc",
			"Pixel Art Retro (320x180)",
			"Ideal for 16-bit platformers and action games. Integer 4x scaling with Nearest-Neighbor and MVC folders.",
			String::utf8("320×180 • 4x"),
			"C#",
			"MVC",
			3, 1, 0, false,
			"pixel-art, px320, 2d, mvc" });

	templates.push_back({ "px480_feature",
			"Pixel HD Action (480x270)",
			"Crisp modern pixel art with extra vertical room. Organized by independent game features.",
			String::utf8("480×270 • 3x"),
			"C#",
			"Feature-Based",
			4, 2, 0, false,
			"pixel-art, px480, action, 2d" });

	templates.push_back({ "px256_ecs",
			"Top-Down RPG (256x144)",
			"Classic handheld pixel density with Entity-Component-System folder layout for RPGs and roguelikes.",
			String::utf8("256×144 • 5x"),
			"C#",
			"ECS",
			2, 4, 0, false,
			"pixel-art, px256, rpg, ecs" });

	templates.push_back({ "px128_minimal",
			"Ultra Retro Jam (128x72)",
			"Minimalist 8-bit canvas for rapid prototypes and game jams. Zero boilerplate.",
			String::utf8("128×72 • 10x"),
			"PMDoT",
			"Minimal",
			1, 0, 3, false,
			"pixel-art, px128, jam, 2d" });

	templates.push_back({ "px640_layered",
			"Modern Pixel Art (640x360)",
			"High-detail 1080p-aligned 3x pixel art with Layered architecture and C# + C++ support.",
			String::utf8("640×360 • 3x"),
			"C# + C++",
			"Layered",
			5, 3, 2, false,
			"pixel-art, px640, layered" });

	templates.push_back({ "3d_forward_core",
			"3D Desktop Core (Forward+)",
			"Desktop 3D starter using Forward+ renderer, C# scripting and clean MVC project structure.",
			"1152x648",
			"C#",
			"Forward+",
			0, 1, 0, true,
			"3d, forward-plus" });
}

void ProjectTemplatesView::_build_ui() {
	MarginContainer *margin = memnew(MarginContainer);
	margin->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	margin->add_theme_constant_override("margin_left", Math::round(12 * EDSCALE));
	margin->add_theme_constant_override("margin_right", Math::round(12 * EDSCALE));
	margin->add_theme_constant_override("margin_top", Math::round(6 * EDSCALE));
	margin->add_theme_constant_override("margin_bottom", Math::round(16 * EDSCALE));
	add_child(margin);

	root_vb = memnew(VBoxContainer);
	root_vb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	root_vb->add_theme_constant_override("separation", Math::round(16 * EDSCALE));
	margin->add_child(root_vb);

	VBoxContainer *hdr_vb = memnew(VBoxContainer);
	hdr_vb->add_theme_constant_override("separation", Math::round(4 * EDSCALE));
	root_vb->add_child(hdr_vb);

	header_title = memnew(Label);
	header_title->add_theme_font_size_override(SceneStringName(font_size), Math::round(22 * EDSCALE));
	header_title->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	hdr_vb->add_child(header_title);

	header_subtitle = memnew(Label);
	header_subtitle->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));
	header_subtitle->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
	header_subtitle->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
	hdr_vb->add_child(header_subtitle);

	cards_grid = memnew(GridContainer);
	cards_grid->set_columns(3);
	cards_grid->set_h_size_flags(Control::SIZE_EXPAND_FILL);
	cards_grid->add_theme_constant_override("h_separation", Math::round(14 * EDSCALE));
	cards_grid->add_theme_constant_override("v_separation", Math::round(14 * EDSCALE));
	root_vb->add_child(cards_grid);

	Ref<StyleBoxFlat> card_sb = PMThemeTokens::make_stylebox(PMThemeTokens::bg_surface(), PMThemeTokens::border_hairline(), 1, 10, 18, 16);
	Ref<StyleBoxFlat> pill_sb = PMThemeTokens::make_stylebox(PMThemeTokens::bg_base(), PMThemeTokens::border_hairline(), 1, 6, 8, 2);

	for (int i = 0; i < templates.size(); i++) {
		const TemplateDef &tpl = templates[i];

		PanelContainer *card = memnew(PanelContainer);
		card->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		card->add_theme_style_override(SceneStringName(panel), card_sb);
		card->connect(SceneStringName(mouse_entered), callable_mp(this, &ProjectTemplatesView::_on_card_hover).bind(i, true));
		card->connect(SceneStringName(mouse_exited), callable_mp(this, &ProjectTemplatesView::_on_card_hover).bind(i, false));
		cards_grid->add_child(card);
		card_panels.push_back(card);

		VBoxContainer *card_vb = memnew(VBoxContainer);
		card_vb->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
		card->add_child(card_vb);

		// Title + Resolution pill
		HBoxContainer *top_hb = memnew(HBoxContainer);
		top_hb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
		card_vb->add_child(top_hb);

		Label *title_lbl = memnew(Label);
		title_lbl->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		title_lbl->set_custom_minimum_size(Size2(1, 0));
		title_lbl->set_clip_text(true);
		title_lbl->set_text_overrun_behavior(TextServer::OVERRUN_TRIM_ELLIPSIS);
		title_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(16.5 * EDSCALE));
		title_lbl->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
		top_hb->add_child(title_lbl);
		card_titles.push_back(title_lbl);

		Label *res_lbl = memnew(Label);
		res_lbl->set_text(tpl.resolution_badge);
		res_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(12.5 * EDSCALE));
		res_lbl->add_theme_color_override(SceneStringName(font_color), tpl.forward_plus ? PMThemeTokens::primary_purple_light() : PMThemeTokens::accent_green());
		res_lbl->add_theme_style_override(CoreStringName(normal), pill_sb);
		top_hb->add_child(res_lbl);

		// Description
		Label *desc_lbl = memnew(Label);
		desc_lbl->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
		desc_lbl->set_custom_minimum_size(Size2(1, 54 * EDSCALE));
		desc_lbl->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		desc_lbl->set_v_size_flags(Control::SIZE_EXPAND_FILL);
		desc_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
		desc_lbl->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		card_vb->add_child(desc_lbl);
		card_descs.push_back(desc_lbl);

		// Badges row + Use Template button
		HBoxContainer *bot_hb = memnew(HBoxContainer);
		bot_hb->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
		card_vb->add_child(bot_hb);

		Label *lang_lbl = memnew(Label);
		lang_lbl->set_text(tpl.language_badge);
		lang_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(12.5 * EDSCALE));
		lang_lbl->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		lang_lbl->add_theme_style_override(CoreStringName(normal), pill_sb);
		bot_hb->add_child(lang_lbl);

		Label *arch_lbl = memnew(Label);
		arch_lbl->set_text(tpl.arch_badge);
		arch_lbl->add_theme_font_size_override(SceneStringName(font_size), Math::round(12.5 * EDSCALE));
		arch_lbl->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		arch_lbl->add_theme_style_override(CoreStringName(normal), pill_sb);
		bot_hb->add_child(arch_lbl);

		Control *sp = memnew(Control);
		sp->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		bot_hb->add_child(sp);

		PMCenteredButton *use_btn = memnew(PMCenteredButton);
		use_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectTemplatesView::_on_use_template_pressed).bind(i));
		PMThemeTokens::attach_button_feedback(use_btn);
		bot_hb->add_child(use_btn);
		card_buttons.push_back(use_btn);
	}

	update_translations();
}

void ProjectTemplatesView::_apply_styles() {
	if (!is_inside_tree()) {
		return;
	}
	Ref<Font> bold_font = get_theme_font(SNAME("bold"), EditorStringName(EditorFonts));
	if (header_title) {
		header_title->add_theme_font_override(SceneStringName(font), bold_font);
	}
	for (Label *tl : card_titles) {
		tl->add_theme_font_override(SceneStringName(font), bold_font);
	}
	for (Button *btn : card_buttons) {
		PMThemeTokens::style_accent_green_button(btn);
		btn->set_custom_minimum_size(Size2(124 * EDSCALE, 36 * EDSCALE));
		btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	}
}

void ProjectTemplatesView::_update_grid_columns() {
	if (!cards_grid) {
		return;
	}
	float w = get_size().width;
	int cols = (w < 960 * EDSCALE) ? 2 : 3;
	if (cards_grid->get_columns() != cols) {
		cards_grid->set_columns(cols);
	}
}

void ProjectTemplatesView::_on_card_hover(int p_index, bool p_hover) {
	if (p_index < 0 || p_index >= card_panels.size()) {
		return;
	}
	if (p_hover) {
		card_panels[p_index]->add_theme_style_override(SceneStringName(panel),
				PMThemeTokens::make_stylebox(PMThemeTokens::bg_hover(), PMThemeTokens::purple_border_hover(), 1, 10, 18, 16));
		card_titles[p_index]->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::primary_purple_light());
	} else {
		card_panels[p_index]->add_theme_style_override(SceneStringName(panel),
				PMThemeTokens::make_stylebox(PMThemeTokens::bg_surface(), PMThemeTokens::border_hairline(), 1, 10, 18, 16));
		card_titles[p_index]->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	}
}

void ProjectTemplatesView::_on_use_template_pressed(int p_index) {
	ERR_FAIL_INDEX(p_index, templates.size());
	emit_signal(SNAME("template_selected"), p_index);
}

void ProjectTemplatesView::update_translations() {
	if (header_title) {
		header_title->set_text(TTR("PMDoT Pixel Art & Engine Templates"));
	}
	if (header_subtitle) {
		header_subtitle->set_text(TTR("Start with a curated Pixel Art preset, folder architecture and language configuration."));
	}
	for (int i = 0; i < templates.size() && i < card_titles.size(); i++) {
		String t = TTR(templates[i].title_key);
		card_titles[i]->set_text(t);
		card_titles[i]->set_tooltip_text(t);
		card_descs[i]->set_text(TTR(templates[i].desc_key));
		card_buttons[i]->set_text(TTR("Use Template"));
	}
}

void ProjectTemplatesView::_notification(int p_what) {
	if (p_what == NOTIFICATION_TRANSLATION_CHANGED) {
		update_translations();
	} else if (p_what == NOTIFICATION_THEME_CHANGED) {
		_apply_styles();
	} else if (p_what == NOTIFICATION_RESIZED) {
		_update_grid_columns();
	}
}

void ProjectTemplatesView::_bind_methods() {
	ADD_SIGNAL(MethodInfo("template_selected", PropertyInfo(Variant::INT, "index")));
}

ProjectTemplatesView::ProjectTemplatesView() {
	set_horizontal_scroll_mode(SCROLL_MODE_DISABLED);
	_populate_templates();
	_build_ui();
}
