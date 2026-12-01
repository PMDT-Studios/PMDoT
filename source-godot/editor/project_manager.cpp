/**************************************************************************/
/*  project_manager.cpp                                                   */
/**************************************************************************/
/*  PMDoT Engine - Project Manager Coordinator                            */
/**************************************************************************/

#include "project_manager.h"

#include "core/config/project_settings.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/os/keyboard.h"
#include "core/os/os.h"
#include "core/os/time.h"
#include "core/string/translation.h"
#include "core/version.h"
#include "editor/editor_about.h"
#include "editor/editor_settings.h"
#include "editor/editor_string_names.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/gui/editor_title_bar.h"
#include "editor/project_manager/dialogs/tag_manager_dialog.h"
#include "editor/project_manager/project_dialog.h"
#include "editor/project_manager/project_list.h"
#include "editor/project_manager/project_templates_view.h"
#include "editor/project_manager/quick_settings_dialog.h"
#include "editor/project_manager/theme/pm_theme_tokens.h"
#include "editor/project_manager/theme/pm_translations.h"
#include "editor/project_manager/ui/git_clone_view.h"
#include "editor/project_manager/ui/new_project_view.h"
#include "editor/project_manager/ui/project_detail_sidebar.h"
#include "editor/themes/editor_icons.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/editor_theme_manager.h"
#include "main/main.h"
#include "scene/animation/tween.h"
#include "scene/gui/center_container.h"
#include "scene/gui/color_rect.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/link_button.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/rich_text_label.h"
#include "scene/main/window.h"
#include "scene/resources/style_box_line.h"
#include "scene/theme/theme_db.h"
#include "servers/display_server.h"
#include "servers/navigation_server_3d.h"
#include "servers/physics_server_2d.h"
#include "servers/physics_server_3d.h"

constexpr int GODOT4_CONFIG_VERSION = 5;

ProjectManager *ProjectManager::singleton = nullptr;

void ProjectManager::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_ENTER_TREE: {
			Engine::get_singleton()->set_editor_hint(false);

			Window *main_window = get_window();
			if (main_window) {
				main_window->connect("titlebar_changed", callable_mp(this, &ProjectManager::_titlebar_resized));
			}

			_update_theme(true);
		} break;

		case NOTIFICATION_READY: {
			const int default_sorting = (int)EDITOR_GET("project_manager/sorting_order");
			filter_option->select(default_sorting);
			project_list->set_order_option(default_sorting);

			_select_main_view(MAIN_VIEW_PROJECTS);
			_update_list_placeholder();
			_titlebar_resized();
			callable_mp(this, &ProjectManager::_update_tab_indicator).call_deferred(false);
		} break;

		case NOTIFICATION_TRANSLATION_CHANGED: {
			_update_translations();
		} break;

		case NOTIFICATION_VISIBILITY_CHANGED: {
			set_process_shortcut_input(is_visible_in_tree());
		} break;

		case NOTIFICATION_WM_CLOSE_REQUEST: {
			_dim_window();
		} break;

		case NOTIFICATION_WM_ABOUT: {
			_show_about();
		} break;

		case EditorSettings::NOTIFICATION_EDITOR_SETTINGS_CHANGED: {
			if (EditorThemeManager::is_generated_theme_outdated()) {
				_update_theme();
			}
			_update_list_placeholder();
		} break;
	}
}

Ref<Texture2D> ProjectManager::_file_dialog_get_icon(const String &p_path) {
	if (p_path.get_extension().to_lower() == "godot") {
		return singleton->icon_type_cache["GodotMonochrome"];
	}
	return singleton->icon_type_cache["Object"];
}

Ref<Texture2D> ProjectManager::_file_dialog_get_thumbnail(const String &p_path) {
	if (p_path.get_extension().to_lower() == "godot") {
		return singleton->icon_type_cache["GodotFile"];
	}
	return Ref<Texture2D>();
}

void ProjectManager::_build_icon_type_cache(Ref<Theme> p_theme) {
	if (p_theme.is_null()) {
		return;
	}
	List<StringName> tl;
	p_theme->get_icon_list(EditorStringName(EditorIcons), &tl);
	for (List<StringName>::Element *E = tl.front(); E; E = E->next()) {
		icon_type_cache[E->get()] = p_theme->get_icon(E->get(), EditorStringName(EditorIcons));
	}
}

void ProjectManager::_update_size_limits() {
	const Size2 minimum_size = Size2(900, 560) * EDSCALE;
	const Size2 default_size = Size2(1280, 760) * EDSCALE;

	Window *w = Object::cast_to<Window>(SceneTree::get_singleton()->get_root());
	if (w) {
		w->set_min_size(minimum_size);
		DisplayServer::get_singleton()->window_set_min_size(minimum_size);
		w->set_size(default_size);
		DisplayServer::get_singleton()->window_set_size(default_size);
		w->set_mode(Window::MODE_MAXIMIZED);
		DisplayServer::get_singleton()->window_set_mode(DisplayServer::WINDOW_MODE_MAXIMIZED);
	}

	Rect2i screen_rect = DisplayServer::get_singleton()->screen_get_usable_rect(DisplayServer::get_singleton()->window_get_current_screen());
	if (screen_rect.size != Vector2i()) {
		Size2 half_screen_rect = (screen_rect.size * EDSCALE) / 2;
		Size2 maximum_popup_size = MAX(half_screen_rect, minimum_size);
		quick_settings_dialog->update_size_limits(maximum_popup_size);
	}
}

void ProjectManager::_update_theme(bool p_skip_creation) {
	if (!p_skip_creation) {
		theme = EditorThemeManager::generate_theme(theme);
		DisplayServer::set_early_window_clear_color_override(true, PMThemeTokens::bg_base());
	}
	if (theme.is_valid()) {
		const Color bg_base = PMThemeTokens::bg_base();
		const Color bg_surface = PMThemeTokens::bg_surface();
		const Color bg_hover = PMThemeTokens::bg_hover();
		const Color border = PMThemeTokens::border_hairline();
		const Color purple = PMThemeTokens::primary_purple();
		const Color purple_light = PMThemeTokens::primary_purple_light();
		const Color purple_icon = PMThemeTokens::primary_purple_icon();
		const Color text_pri = PMThemeTokens::text_primary();
		const Color text_sec = PMThemeTokens::text_secondary();
		const Color text_mut = PMThemeTokens::text_muted();

		theme->set_default_font_size(Math::round(15 * EDSCALE));
		theme->set_color("accent_color", EditorStringName(Editor), purple);
		theme->set_color("selection_color", EditorStringName(Editor), Color::hex(0x8B5CF645));
		theme->set_color("font_hover_color", EditorStringName(Editor), purple_light);
		theme->set_color("font_pressed_color", EditorStringName(Editor), purple);
		theme->set_color("icon_pressed_color", EditorStringName(Editor), purple);
		theme->set_color("icon_focus_color", EditorStringName(Editor), purple_light);
		theme->set_color("icon_hover_color", EditorStringName(Editor), purple_icon);

		Ref<StyleBoxFlat> sb_normal = PMThemeTokens::make_stylebox(bg_surface, border, 1, 8, 14, 8);
		Ref<StyleBoxFlat> sb_hover = PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), PMThemeTokens::purple_border_hover(), 1, 8, 14, 8);
		Ref<StyleBoxFlat> sb_pressed = PMThemeTokens::make_stylebox(Color::hex(0x1B1630FF), purple, 1, 8, 14, 8);
		Ref<StyleBoxFlat> sb_focus = PMThemeTokens::make_stylebox(Color(0, 0, 0, 0), purple, 1, 8, 0, 0);
		Ref<StyleBoxFlat> sb_disabled = PMThemeTokens::make_stylebox(bg_base, border, 1, 8, 14, 8);

		// Override Button, OptionButton, CheckBox, CheckButton (removes all Godot blue & enables colored hover).
		const char *btn_types[] = { "Button", "OptionButton", "CheckBox", "CheckButton", "MenuButton" };
		for (const char *bt : btn_types) {
			theme->set_stylebox("normal", bt, sb_normal);
			theme->set_stylebox("hover", bt, sb_hover);
			theme->set_stylebox("pressed", bt, sb_pressed);
			theme->set_stylebox("hover_pressed", bt, sb_pressed);
			theme->set_stylebox("focus", bt, sb_focus);
			theme->set_stylebox("disabled", bt, sb_disabled);
			theme->set_color("font_color", bt, text_pri);
			theme->set_color("font_hover_color", bt, purple_light);
			theme->set_color("font_pressed_color", bt, purple_light);
			theme->set_color("font_hover_pressed_color", bt, purple_light);
			theme->set_color("font_focus_color", bt, text_pri);
			theme->set_color("font_disabled_color", bt, text_mut);
			theme->set_color("icon_normal_color", bt, text_sec);
			theme->set_color("icon_hover_color", bt, purple_icon);
			theme->set_color("icon_pressed_color", bt, purple);
			theme->set_color("icon_hover_pressed_color", bt, purple);
		}

		// LineEdit & TextEdit.
		theme->set_stylebox("normal", "LineEdit", PMThemeTokens::make_stylebox(bg_base, border, 1, 8, 12, 7));
		theme->set_stylebox("focus", "LineEdit", PMThemeTokens::make_stylebox(bg_base, purple, 1, 8, 12, 7));
		theme->set_color("font_color", "LineEdit", text_pri);
		theme->set_color("font_placeholder_color", "LineEdit", text_mut);
		theme->set_color("selection_color", "LineEdit", Color::hex(0x8B5CF655));
		theme->set_color("caret_color", "LineEdit", purple);

		// PopupMenu (OptionButton dropdowns & context menus).
		Ref<StyleBoxFlat> popup_bg = PMThemeTokens::make_stylebox(bg_surface, PMThemeTokens::border_hover(), 1, 8, 8, 8);
		Ref<StyleBoxFlat> popup_hover = PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), purple, 1, 6, 10, 6);
		theme->set_stylebox("panel", "PopupMenu", popup_bg);
		theme->set_stylebox("hover", "PopupMenu", popup_hover);
		theme->set_color("font_color", "PopupMenu", text_pri);
		theme->set_color("font_hover_color", "PopupMenu", purple_light);
		theme->set_color("font_accelerator_color", "PopupMenu", text_sec);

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
		Ref<StyleBoxFlat> scroll_bg = PMThemeTokens::make_stylebox(bg_base, bg_base, 0, 4, 2, 2);
		Ref<StyleBoxFlat> grabber_normal = PMThemeTokens::make_stylebox(PMThemeTokens::border_hover(), PMThemeTokens::border_hover(), 0, 4, 3, 3);
		Ref<StyleBoxFlat> grabber_hover = PMThemeTokens::make_stylebox(purple, purple, 0, 4, 3, 3);
		const char *sb_types[] = { "VScrollBar", "HScrollBar" };
		for (const char *sbt : sb_types) {
			theme->set_stylebox("scroll", sbt, scroll_bg);
			theme->set_stylebox("scroll_focus", sbt, scroll_bg);
			theme->set_stylebox("grabber", sbt, grabber_normal);
			theme->set_stylebox("grabber_highlight", sbt, grabber_hover);
			theme->set_stylebox("grabber_pressed", sbt, grabber_hover);
		}

		// TabContainer & TabBar (e.g. EditorAbout).
		Ref<StyleBoxFlat> tab_panel = PMThemeTokens::make_stylebox(bg_base, border, 1, 8, 12, 12);
		Ref<StyleBoxFlat> tab_unselected = PMThemeTokens::make_stylebox(bg_surface, border, 1, 6, 12, 6);
		Ref<StyleBoxFlat> tab_hovered = PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), PMThemeTokens::purple_border_hover(), 1, 6, 12, 6);
		Ref<StyleBoxFlat> tab_selected = PMThemeTokens::make_stylebox(Color::hex(0x1B1630FF), purple, 1, 6, 12, 6);
		theme->set_stylebox("panel", "TabContainer", tab_panel);
		const char *tab_types[] = { "TabContainer", "TabBar" };
		for (const char *tt : tab_types) {
			theme->set_stylebox("tab_unselected", tt, tab_unselected);
			theme->set_stylebox("tab_hovered", tt, tab_hovered);
			theme->set_stylebox("tab_selected", tt, tab_selected);
			theme->set_color("font_unselected_color", tt, text_sec);
			theme->set_color("font_hovered_color", tt, purple_light);
			theme->set_color("font_selected_color", tt, text_pri);
		}

		// Tooltips.
		theme->set_stylebox("panel", "TooltipPanel", PMThemeTokens::make_stylebox(bg_surface, PMThemeTokens::border_hover(), 1, 6, 10, 6));
		theme->set_color("font_color", "TooltipLabel", text_pri);

		// Tree & ItemList (EditorFileDialog).
		Ref<StyleBoxFlat> tree_sel = PMThemeTokens::make_stylebox(Color::hex(0x1B1630FF), purple, 1, 6, 6, 4);
		theme->set_stylebox("panel", "Tree", PMThemeTokens::make_stylebox(bg_base, border, 1, 8, 8, 8));
		theme->set_stylebox("selected", "Tree", tree_sel);
		theme->set_stylebox("selected_focus", "Tree", tree_sel);
		theme->set_stylebox("hover", "Tree", PMThemeTokens::make_stylebox(bg_hover, border, 0, 6, 6, 4));
		theme->set_color("font_color", "Tree", text_pri);
		theme->set_color("font_selected_color", "Tree", purple_light);

		theme->set_stylebox("panel", "ItemList", PMThemeTokens::make_stylebox(bg_base, border, 1, 8, 8, 8));
		theme->set_stylebox("selected", "ItemList", tree_sel);
		theme->set_stylebox("selected_focus", "ItemList", tree_sel);
		theme->set_stylebox("hovered", "ItemList", PMThemeTokens::make_stylebox(bg_hover, border, 0, 6, 6, 4));
		theme->set_color("font_color", "ItemList", text_pri);
		theme->set_color("font_selected_color", "ItemList", purple_light);

		// AcceptDialog & ConfirmationDialog.
		Ref<StyleBoxFlat> dlg_bg = PMThemeTokens::make_stylebox(bg_surface, PMThemeTokens::border_hover(), 1, 10, 22, 20);
		theme->set_stylebox("panel", "AcceptDialog", dlg_bg);
		theme->set_stylebox("panel", "ConfirmationDialog", dlg_bg);
		theme->set_constant("buttons_min_height", "AcceptDialog", Math::round(40 * EDSCALE));
		theme->set_constant("buttons_min_width", "AcceptDialog", Math::round(115 * EDSCALE));
		theme->set_stylebox("Focus", EditorStringName(EditorStyles), sb_focus);
	}

	List<Ref<Theme>> editor_themes;
	editor_themes.push_back(theme);
	editor_themes.push_back(ThemeDB::get_singleton()->get_default_theme());

	ThemeContext *node_tc = ThemeDB::get_singleton()->get_theme_context(this);
	if (node_tc) {
		node_tc->set_themes(editor_themes);
	} else {
		ThemeDB::get_singleton()->create_theme_context(this, editor_themes);
	}

	Window *owner_window = get_window();
	if (owner_window) {
		ThemeContext *window_tc = ThemeDB::get_singleton()->get_theme_context(owner_window);
		if (window_tc) {
			window_tc->set_themes(editor_themes);
		} else {
			ThemeDB::get_singleton()->create_theme_context(owner_window, editor_themes);
		}
	}

	const int top_bar_separation = get_theme_constant(SNAME("top_bar_separation"), EditorStringName(Editor));
	root_container->add_theme_constant_override("margin_left", Math::round(12 * EDSCALE));
	root_container->add_theme_constant_override("margin_top", top_bar_separation);
	root_container->add_theme_constant_override("margin_bottom", Math::round(10 * EDSCALE));
	root_container->add_theme_constant_override("margin_right", Math::round(12 * EDSCALE));
	main_vbox->add_theme_constant_override("separation", Math::round(10 * EDSCALE));

	title_bar_logo->set_icon(Ref<Texture2D>());
	_set_main_view_icon(MAIN_VIEW_PROJECTS, get_editor_theme_icon(SNAME("ProjectList")));
	_set_main_view_icon(MAIN_VIEW_TEMPLATES, get_editor_theme_icon(SNAME("AssetLib")));
	_set_main_view_icon(MAIN_VIEW_NEW_PROJECT, get_editor_theme_icon(SNAME("Add")));
	_set_main_view_icon(MAIN_VIEW_GIT_CLONE, get_editor_theme_icon(SNAME("VcsBranches")));

	loading_label->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	empty_list_create_project->set_icon(get_editor_theme_icon(SNAME("Add")));
	empty_list_import_project->set_icon(get_editor_theme_icon(SNAME("Load")));
	empty_list_open_templates->set_icon(get_editor_theme_icon(SNAME("AssetLib")));

	search_box->set_right_icon(get_editor_theme_icon(SNAME("Search")));

	create_btn->set_icon(get_editor_theme_icon(SNAME("Add")));
	import_btn->set_icon(get_editor_theme_icon(SNAME("Load")));
	git_clone_btn->set_icon(get_editor_theme_icon(SNAME("VcsBranches")));
	scan_btn->set_icon(get_editor_theme_icon(SNAME("Search")));
	if (remove_missing_bar_btn) {
		remove_missing_bar_btn->set_icon(get_editor_theme_icon(SNAME("Clear")));
	}
	if (clear_filters_btn) {
		clear_filters_btn->set_icon(get_editor_theme_icon(SNAME("Clear")));
	}

	int sep = get_theme_constant(SNAME("sidebar_button_icon_separation"), SNAME("ProjectManager"));
	create_btn->add_theme_constant_override("h_separation", sep);
	import_btn->add_theme_constant_override("h_separation", sep);
	git_clone_btn->add_theme_constant_override("h_separation", sep);
	scan_btn->add_theme_constant_override("h_separation", sep);

	_apply_pmdot_styles();
}

void ProjectManager::_apply_pmdot_styles() {
	const Color bg_base = PMThemeTokens::bg_base();
	const Color bg_surface = PMThemeTokens::bg_surface();
	const Color border = PMThemeTokens::border_hairline();

	background_panel->add_theme_style_override(SceneStringName(panel), PMThemeTokens::make_stylebox(bg_base, bg_base, 0, 0, 0, 0));
	main_view_container->add_theme_style_override(SceneStringName(panel), PMThemeTokens::make_stylebox(bg_base, border, 1, 10, 16, 16));
	project_list_panel->add_theme_style_override(SceneStringName(panel), PMThemeTokens::make_stylebox(bg_base, border, 0, 10, 0, 0));

	if (toggles_pill_panel) {
		toggles_pill_panel->add_theme_style_override(SceneStringName(panel), PMThemeTokens::make_stylebox(bg_surface, border, 1, 9, 4, 3));
	}

	title_bar_logo->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	title_bar_logo->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
	title_bar_logo->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("bold"), EditorStringName(EditorFonts)));
	title_bar_logo->add_theme_font_size_override(SceneStringName(font_size), Math::round(21 * EDSCALE));

	MainViewTab tabs[] = { MAIN_VIEW_PROJECTS, MAIN_VIEW_TEMPLATES, MAIN_VIEW_NEW_PROJECT, MAIN_VIEW_GIT_CLONE };
	for (MainViewTab tab_id : tabs) {
		if (main_view_toggle_map.has(tab_id)) {
			Button *tb = main_view_toggle_map[tab_id];
			tb->set_custom_minimum_size(Size2(0, 36 * EDSCALE));
			tb->add_theme_constant_override("h_separation", Math::round(6 * EDSCALE));
			tb->add_theme_font_size_override(SceneStringName(font_size), Math::round(15 * EDSCALE));
			tb->add_theme_style_override(CoreStringName(normal), PMThemeTokens::make_stylebox(Color(0, 0, 0, 0), Color(0, 0, 0, 0), 0, 6, 14, 5));
			tb->add_theme_style_override(SNAME("hover"), PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), Color(0, 0, 0, 0), 0, 6, 14, 5));
			tb->add_theme_style_override(SceneStringName(pressed), PMThemeTokens::make_stylebox(Color::hex(0x1B1630FF), Color(0, 0, 0, 0), 0, 6, 14, 5));
			tb->add_theme_style_override(SNAME("hover_pressed"), PMThemeTokens::make_stylebox(Color::hex(0x221C3BFF), Color(0, 0, 0, 0), 0, 6, 14, 5));
			tb->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
			tb->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
			tb->add_theme_color_override(SNAME("font_pressed_color"), PMThemeTokens::text_primary());
			tb->add_theme_color_override(SNAME("font_hover_pressed_color"), PMThemeTokens::primary_purple_light());
			tb->add_theme_color_override(SNAME("icon_normal_color"), PMThemeTokens::text_secondary());
			tb->add_theme_color_override(SNAME("icon_hover_color"), PMThemeTokens::primary_purple_icon());
			tb->add_theme_color_override(SNAME("icon_pressed_color"), PMThemeTokens::primary_purple());
			tb->add_theme_color_override(SNAME("icon_hover_pressed_color"), PMThemeTokens::primary_purple_light());
		}
	}

	if (tab_indicator) {
		tab_indicator->set_color(PMThemeTokens::primary_purple());
	}

	if (language_switcher) {
		language_switcher->set_custom_minimum_size(Size2(0, 38 * EDSCALE));
		language_switcher->add_theme_style_override(CoreStringName(normal), PMThemeTokens::make_stylebox(bg_surface, border, 1, 8, 12, 6));
		language_switcher->add_theme_style_override(SNAME("hover"), PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), PMThemeTokens::purple_border_hover(), 1, 8, 12, 6));
		language_switcher->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
		language_switcher->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
		language_switcher->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	}

	PMThemeTokens::style_accent_green_button(create_btn);
	PMThemeTokens::style_secondary_button(import_btn);
	PMThemeTokens::style_secondary_button(git_clone_btn);
	PMThemeTokens::style_secondary_button(scan_btn);

	PMThemeTokens::style_accent_green_button(empty_list_create_project);
	PMThemeTokens::style_secondary_button(empty_list_import_project);
	PMThemeTokens::style_secondary_button(empty_list_open_templates);
	if (clear_filters_btn) {
		PMThemeTokens::style_secondary_button(clear_filters_btn);
	}
	if (remove_missing_bar_btn) {
		PMThemeTokens::style_danger_button(remove_missing_bar_btn);
		remove_missing_bar_btn->set_custom_minimum_size(Size2(0, 32 * EDSCALE));
		remove_missing_bar_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));
	}

	search_box->set_custom_minimum_size(Size2(0, 42 * EDSCALE));
	search_box->add_theme_style_override(CoreStringName(normal), PMThemeTokens::make_stylebox(bg_surface, border, 1, 8, 14, 8));
	search_box->add_theme_style_override(SNAME("focus"), PMThemeTokens::make_stylebox(bg_surface, PMThemeTokens::primary_purple(), 1, 8, 14, 8));
	search_box->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	search_box->add_theme_color_override(SNAME("font_placeholder_color"), PMThemeTokens::text_muted());
	search_box->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));

	filter_option->set_custom_minimum_size(Size2(170 * EDSCALE, 42 * EDSCALE));
	filter_option->add_theme_style_override(CoreStringName(normal), PMThemeTokens::make_stylebox(bg_surface, border, 1, 8, 12, 8));
	filter_option->add_theme_style_override(SNAME("hover"), PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), PMThemeTokens::purple_border_hover(), 1, 8, 12, 8));
	filter_option->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_primary());
	filter_option->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
	filter_option->add_theme_font_size_override(SceneStringName(font_size), Math::round(14.5 * EDSCALE));

	Ref<StyleBoxFlat> sb_pill = PMThemeTokens::make_stylebox(Color(0, 0, 0, 0), Color(0, 0, 0, 0), 1, 14, 14, 6);
	Ref<StyleBoxFlat> sb_pill_hover = PMThemeTokens::make_stylebox(PMThemeTokens::purple_bg_hover(), PMThemeTokens::purple_border_hover(), 1, 14, 14, 6);
	Ref<StyleBoxFlat> sb_pill_pressed = PMThemeTokens::make_stylebox(Color::hex(0x1B1630FF), PMThemeTokens::primary_purple(), 1, 14, 14, 6);
	for (Button *pb : quick_filter_buttons) {
		pb->set_custom_minimum_size(Size2(0, 34 * EDSCALE));
		pb->add_theme_style_override(CoreStringName(normal), sb_pill);
		pb->add_theme_style_override(SNAME("hover"), sb_pill_hover);
		pb->add_theme_style_override(SceneStringName(pressed), sb_pill_pressed);
		pb->add_theme_style_override(SNAME("hover_pressed"), sb_pill_pressed);
		pb->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		pb->add_theme_color_override(SNAME("font_pressed_color"), PMThemeTokens::text_primary());
		pb->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
		pb->add_theme_color_override(SNAME("font_hover_pressed_color"), PMThemeTokens::primary_purple_light());
		pb->add_theme_font_size_override(SceneStringName(font_size), Math::round(14 * EDSCALE));
	}

	if (footer_status_label) {
		footer_status_label->add_theme_font_override(SceneStringName(font), get_theme_font(SNAME("source"), EditorStringName(EditorFonts)));
		footer_status_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		footer_status_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));
	}

	if (version_btn) {
		version_btn->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_muted());
		version_btn->add_theme_color_override(SNAME("font_hover_color"), PMThemeTokens::primary_purple_light());
		version_btn->add_theme_color_override(SNAME("font_pressed_color"), PMThemeTokens::primary_purple());
		version_btn->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));
	}

	if (detail_sidebar) {
		detail_sidebar->apply_styles();
		detail_sidebar->update_icons();
	}

	// Style all remaining dialogs with PMDoT tokens.
	PMThemeTokens::style_dialog_buttons(erase_ask, PMThemeTokens::DIALOG_OK_DANGER);
	PMThemeTokens::style_dialog_buttons(erase_missing_ask, PMThemeTokens::DIALOG_OK_DANGER);
	PMThemeTokens::style_dialog_buttons(multi_open_ask, PMThemeTokens::DIALOG_OK_PURPLE);
	PMThemeTokens::style_dialog_buttons(multi_run_ask, PMThemeTokens::DIALOG_OK_GREEN);
	PMThemeTokens::style_dialog_buttons(ask_update_settings, PMThemeTokens::DIALOG_OK_PURPLE);
	PMThemeTokens::style_dialog_buttons(ask_full_convert_dialog, PMThemeTokens::DIALOG_OK_PURPLE);
	PMThemeTokens::style_dialog_buttons(error_dialog, PMThemeTokens::DIALOG_OK_PURPLE);
	if (full_convert_button) {
		PMThemeTokens::style_secondary_button(full_convert_button);
	}
	if (erase_ask_note) {
		erase_ask_note->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
		erase_ask_note->add_theme_font_size_override(SceneStringName(font_size), Math::round(13.5 * EDSCALE));
	}
}

Button *ProjectManager::_add_main_view(MainViewTab p_id, const String &p_name, const Ref<Texture2D> &p_icon, Control *p_view_control) {
	ERR_FAIL_INDEX_V(p_id, MAIN_VIEW_MAX, nullptr);
	ERR_FAIL_COND_V(main_view_map.has(p_id), nullptr);
	ERR_FAIL_COND_V(main_view_toggle_map.has(p_id), nullptr);

	Button *toggle_button = memnew(Button);
	toggle_button->set_flat(true);
	toggle_button->set_toggle_mode(true);
	toggle_button->set_button_group(main_view_toggles_group);
	toggle_button->set_focus_mode(FOCUS_NONE);
	toggle_button->set_text(p_name);
	toggle_button->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_select_main_view).bind((int)p_id));

	main_view_toggles->add_child(toggle_button);
	main_view_toggle_map[p_id] = toggle_button;

	_set_main_view_icon(p_id, p_icon);

	p_view_control->set_visible(false);
	main_view_container->add_child(p_view_control);
	main_view_map[p_id] = p_view_control;

	return toggle_button;
}

void ProjectManager::_set_main_view_icon(MainViewTab p_id, const Ref<Texture2D> &p_icon) {
	ERR_FAIL_INDEX(p_id, MAIN_VIEW_MAX);
	ERR_FAIL_COND(!main_view_toggle_map.has(p_id));

	Button *toggle_button = main_view_toggle_map[p_id];
	Ref<Texture2D> old_icon = toggle_button->get_icon();
	if (old_icon.is_valid()) {
		old_icon->disconnect_changed(callable_mp((Control *)toggle_button, &Control::update_minimum_size));
	}

	if (p_icon.is_valid()) {
		toggle_button->set_icon(p_icon);
		p_icon->connect_changed(callable_mp((Control *)toggle_button, &Control::update_minimum_size));
	} else {
		toggle_button->set_icon(Ref<Texture2D>());
	}
}

void ProjectManager::_select_main_view(int p_id) {
	MainViewTab view_id = (MainViewTab)p_id;
	ERR_FAIL_INDEX(view_id, MAIN_VIEW_MAX);
	ERR_FAIL_COND(!main_view_map.has(view_id));
	ERR_FAIL_COND(!main_view_toggle_map.has(view_id));

	if (current_main_view != view_id) {
		main_view_toggle_map[current_main_view]->set_pressed_no_signal(false);
		main_view_map[current_main_view]->set_visible(false);
		current_main_view = view_id;
	}
	main_view_toggle_map[current_main_view]->set_pressed_no_signal(true);
	main_view_map[current_main_view]->set_visible(true);

	if (current_main_view == MAIN_VIEW_PROJECTS && search_box->is_inside_tree()) {
		search_box->grab_focus();
	}

	_update_tab_indicator(true);
}

void ProjectManager::_update_tab_indicator(bool p_animate) {
	if (!tab_indicator || !main_view_toggle_map.has(current_main_view)) {
		return;
	}
	Button *active_btn = main_view_toggle_map[current_main_view];
	if (!active_btn || !active_btn->is_inside_tree()) {
		return;
	}
	float target_x = active_btn->get_position().x;
	float target_w = active_btn->get_size().x;
	float target_y = 0.0f;

	if (!p_animate || !tab_indicator->is_inside_tree()) {
		tab_indicator->set_position(Vector2(target_x, target_y));
		tab_indicator->set_size(Vector2(target_w, Math::round(2 * EDSCALE)));
		return;
	}

	if (tab_indicator_tween.is_valid()) {
		tab_indicator_tween->kill();
	}
	tab_indicator_tween = create_tween();
	tab_indicator_tween->set_parallel(true);
	tab_indicator_tween->set_trans(Tween::TRANS_CUBIC);
	tab_indicator_tween->set_ease(Tween::EASE_OUT);
	tab_indicator_tween->tween_property(tab_indicator, NodePath("position"), Vector2(target_x, target_y), 0.18);
	tab_indicator_tween->tween_property(tab_indicator, NodePath("size"), Vector2(target_w, Math::round(2 * EDSCALE)), 0.18);
}

void ProjectManager::_show_about() {
	about_dialog->popup_centered(Size2(780, 500) * EDSCALE);
}

void ProjectManager::_on_template_selected(int p_index) {
	if (!templates_view || !new_project_view) {
		return;
	}
	const Vector<ProjectTemplatesView::TemplateDef> &tpls = templates_view->get_templates();
	ERR_FAIL_INDEX(p_index, tpls.size());
	const ProjectTemplatesView::TemplateDef &tpl = tpls[p_index];

	new_project_view->reset_form();
	new_project_view->apply_template(tpl.preset_idx, tpl.arch_idx, tpl.lang_idx, tpl.forward_plus, tpl.default_tags);
	_select_main_view(MAIN_VIEW_NEW_PROJECT);
}

void ProjectManager::_show_error(const String &p_message, const Size2 &p_min_size) {
	error_dialog->set_text(p_message);
	Size2 min_sz = (p_min_size == Size2()) ? Size2(460, 0) * EDSCALE : p_min_size;
	error_dialog->popup_centered(min_sz);
}

void ProjectManager::_dim_window() {
	Color dim_color = Color(0.5f, 0.5f, 0.5f);
	set_modulate(dim_color);
}

void ProjectManager::_show_quick_settings() {
	quick_settings_dialog->popup_centered(Size2(640, 200) * EDSCALE);
}

void ProjectManager::_restart_confirmed() {
	List<String> args = OS::get_singleton()->get_cmdline_args();
	Error err = OS::get_singleton()->create_instance(args);
	ERR_FAIL_COND(err);

	_dim_window();
	get_tree()->quit();
}

void ProjectManager::_version_button_pressed() {
	DisplayServer::get_singleton()->clipboard_set(version_btn->get_text());
}

void ProjectManager::_update_list_placeholder() {
	int total = project_list->get_project_count();
	int visible_projects = project_list->get_visible_project_count();
	if (total == 0) {
		empty_list_open_templates->set_visible(templates_view != nullptr);
		empty_list_open_templates->set_text(TTR("Browse PMDoT Templates"));
		empty_list_placeholder->show();
		if (no_results_placeholder) {
			no_results_placeholder->hide();
		}
		return;
	}
	empty_list_placeholder->hide();
	if (no_results_placeholder) {
		no_results_placeholder->set_visible(visible_projects == 0);
	}
}

void ProjectManager::_clear_filters() {
	search_box->clear();
	if (!quick_filter_buttons.is_empty()) {
		quick_filter_buttons[0]->set_pressed(true);
	}
	project_list->set_search_term("");
	project_list->set_quick_filter(ProjectList::FILTER_ALL);
	project_list->sort_projects();
	_update_project_buttons();
	_update_list_placeholder();
}

bool ProjectManager::_is_any_modal_open() const {
	const Window *dialogs[] = {
		project_dialog,
		tag_manager_dialog,
		erase_ask,
		erase_missing_ask,
		multi_open_ask,
		multi_run_ask,
		ask_update_settings,
		ask_full_convert_dialog,
		quick_settings_dialog,
		about_dialog,
		error_dialog,
		scan_dir,
	};
	for (const Window *w : dialogs) {
		if (w && w->is_visible()) {
			return true;
		}
	}
	return false;
}

void ProjectManager::_scan_projects() {
	scan_dir->popup_file_dialog();
}

void ProjectManager::_run_project() {
	const HashSet<String> &selected_list = project_list->get_selected_project_keys();
	if (selected_list.size() < 1) {
		return;
	}
	if (selected_list.size() > 1) {
		multi_run_ask->set_text(vformat(TTR("Are you sure to run %d projects at once?"), selected_list.size()));
		multi_run_ask->popup_centered(Size2i(420.0 * EDSCALE, 0));
	} else {
		_run_project_confirm();
	}
}

void ProjectManager::_run_project_confirm() {
	Vector<ProjectList::Item> selected_list = project_list->get_selected_projects();
	for (int i = 0; i < selected_list.size(); ++i) {
		const String &selected_main = selected_list[i].main_scene;
		if (selected_main.is_empty()) {
			_show_error(TTR("Can't run project: Project has no main scene defined.\nPlease edit the project and set the main scene in the Project Settings under the \"Application\" category."));
			continue;
		}
		const String &path = selected_list[i].path;
		if (!DirAccess::exists(path.path_join(ProjectSettings::get_singleton()->get_imported_files_path().substr(6)))) {
			_show_error(TTR("Can't run project: Assets need to be imported first.\nPlease edit the project to trigger the initial import."));
			continue;
		}

		List<String> args;
		for (const String &a : Main::get_forwardable_cli_arguments(Main::CLI_SCOPE_PROJECT)) {
			args.push_back(a);
		}
		args.push_back("--path");
		args.push_back(path);

		Error err = OS::get_singleton()->create_instance(args);
		ERR_FAIL_COND(err);
	}
}

void ProjectManager::_open_selected_projects() {
	loading_label->show();
	const HashSet<String> &selected_list = project_list->get_selected_project_keys();
	for (const String &path : selected_list) {
		String conf = path.path_join("project.godot");
		if (!FileAccess::exists(conf)) {
			loading_label->hide();
			_show_error(vformat(TTR("Can't open project at '%s'.\nProject file doesn't exist or is inaccessible."), path));
			return;
		}

		List<String> args;
		for (const String &a : Main::get_forwardable_cli_arguments(Main::CLI_SCOPE_TOOL)) {
			args.push_back(a);
		}
		args.push_back("--path");
		args.push_back(path);
		args.push_back("--editor");

		Error err = OS::get_singleton()->create_instance(args);
		if (err != OK) {
			loading_label->hide();
			_show_error(vformat(TTR("Can't open project at '%s'.\nFailed to start the editor."), path));
			return;
		}
	}

	project_list->project_opening_initiated = true;
	_dim_window();
	get_tree()->quit();
}

void ProjectManager::_open_selected_projects_ask() {
	const HashSet<String> &selected_list = project_list->get_selected_project_keys();
	if (selected_list.size() < 1) {
		return;
	}
	const Size2i popup_min_size = Size2i(400.0 * EDSCALE, 0);

	if (selected_list.size() > 1) {
		multi_open_ask->set_text(vformat(TTR("You requested to open %d projects in parallel. Do you confirm?\nNote that usual checks for engine version compatibility will be bypassed."), selected_list.size()));
		multi_open_ask->popup_centered(popup_min_size);
		return;
	}

	ProjectList::Item project = project_list->get_selected_projects()[0];
	if (project.missing) {
		return;
	}

	const int config_version = project.version;
	PackedStringArray unsupported_features = project.unsupported_features;

	Label *ask_update_label = ask_update_settings->get_label();
	ask_update_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_LEFT);
	full_convert_button->hide();
	ask_update_settings->get_ok_button()->set_text("OK");

	if (config_version == 0 || config_version < ProjectSettings::CONFIG_VERSION) {
		ask_update_settings->set_title(TTR("Convert Project"));
		if (config_version == GODOT4_CONFIG_VERSION - 1 && ProjectSettings::CONFIG_VERSION == GODOT4_CONFIG_VERSION) {
			full_convert_button->show();
			ask_update_settings->set_text(vformat(TTR("The selected project \"%s\" was generated by Godot 3.x, and needs to be converted for Godot 4.x.\n\nProject path: %s"), project.project_name, project.path));
			ask_update_settings->get_ok_button()->set_text(TTR("Convert project.godot Only"));
		} else {
			ask_update_settings->set_text(vformat(TTR("The selected project \"%s\" needs to be converted for this version.\n\nProject path: %s"), project.project_name, project.path));
			ask_update_settings->get_ok_button()->set_text(TTR("Convert project.godot"));
		}
		ask_update_settings->popup_centered(popup_min_size);
		ask_update_settings->get_cancel_button()->grab_focus();
		return;
	}
	if (config_version > ProjectSettings::CONFIG_VERSION) {
		_show_error(vformat(TTR("Can't open project \"%s\" at the following path:\n\n%s\n\nThe project settings were created by a newer engine version."), project.project_name, project.path), popup_min_size);
		return;
	}
	if (!unsupported_features.is_empty()) {
		String unsupported_features_str = String(", ").join(unsupported_features);
		ask_update_settings->set_title(TTR("Unsupported Features"));
		ask_update_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
		ask_update_settings->set_text(vformat(TTR("Warning: This project uses features not supported by this build:\n\n%s\n\nOpen anyway?"), unsupported_features_str));
		ask_update_settings->popup_centered(popup_min_size);
		return;
	}

	_open_selected_projects();
}

void ProjectManager::_install_project(const String &p_zip_path, const String &p_title) {
	project_dialog->set_mode(ProjectDialog::MODE_INSTALL);
	project_dialog->set_zip_path(p_zip_path);
	project_dialog->set_zip_title(p_title);
	project_dialog->show_dialog();
}

void ProjectManager::_import_project() {
	project_dialog->set_mode(ProjectDialog::MODE_IMPORT);
	project_dialog->ask_for_path_and_show();
}

void ProjectManager::_new_project() {
	if (new_project_view) {
		new_project_view->reset_form();
		_select_main_view(MAIN_VIEW_NEW_PROJECT);
	}
}

void ProjectManager::_rename_project() {
	const Vector<ProjectList::Item> &selected_list = project_list->get_selected_projects();
	if (selected_list.is_empty()) {
		return;
	}
	for (const ProjectList::Item &E : selected_list) {
		project_dialog->set_project_name(E.project_name);
		project_dialog->set_project_path(E.path);
		project_dialog->set_mode(ProjectDialog::MODE_RENAME);
		project_dialog->show_dialog();
	}
}

void ProjectManager::_erase_project() {
	const HashSet<String> &selected_list = project_list->get_selected_project_keys();
	if (selected_list.is_empty()) {
		return;
	}
	String confirm_message = selected_list.size() >= 2
			? vformat(TTR("Remove %d projects from the list?"), selected_list.size())
			: TTR("Remove this project from the list?");
	erase_ask_label->set_text(confirm_message);
	erase_ask->popup_centered();
}

void ProjectManager::_erase_missing_projects() {
	erase_missing_ask->set_text(TTR("Remove all missing projects from the list?\nThe project folders' contents won't be modified."));
	erase_missing_ask->popup_centered(Size2i(440.0 * EDSCALE, 0));
}

void ProjectManager::_erase_project_confirm() {
	project_list->erase_selected_projects(false);
	_update_project_buttons();
	_update_list_placeholder();
}

void ProjectManager::_erase_missing_projects_confirm() {
	project_list->erase_missing_projects();
	_update_project_buttons();
	_update_list_placeholder();
}

void ProjectManager::_open_in_file_manager() {
	Vector<ProjectList::Item> selected = project_list->get_selected_projects();
	if (!selected.is_empty()) {
		OS::get_singleton()->shell_show_in_file_manager(selected[0].path, true);
	}
}

void ProjectManager::_manage_project_tags() {
	Vector<ProjectList::Item> selected = project_list->get_selected_projects();
	if (selected.size() == 1 && tag_manager_dialog) {
		tag_manager_dialog->open_for_project(selected[0].path, selected[0].tags);
	}
}

void ProjectManager::_show_git_clone_dialog() {
	if (git_clone_view) {
		git_clone_view->reset_form();
		_select_main_view(MAIN_VIEW_GIT_CLONE);
	}
}

void ProjectManager::_on_git_project_cloned(const String &p_dest_path) {
	_select_main_view(MAIN_VIEW_PROJECTS);
	project_list->find_projects(p_dest_path);
	_update_project_buttons();
	_update_list_placeholder();
}

void ProjectManager::_update_project_buttons() {
	Vector<ProjectList::Item> selected_projects = project_list->get_selected_projects();
	bool any_missing = project_list->is_any_project_missing();
	if (detail_sidebar) {
		detail_sidebar->update_selection(selected_projects, any_missing);
	}
	if (remove_missing_bar_btn) {
		remove_missing_bar_btn->set_visible(any_missing);
	}
	_update_project_count_label();
}

void ProjectManager::_on_projects_updated() {
	Vector<ProjectList::Item> selected_projects = project_list->get_selected_projects();
	int index = 0;
	for (int i = 0; i < selected_projects.size(); ++i) {
		index = project_list->refresh_project(selected_projects[i].path);
	}
	if (index != -1) {
		project_list->ensure_project_visible(index);
	}
	project_list->update_dock_menu();
	_update_project_buttons();
}

void ProjectManager::_on_project_created(const String &dir) {
	project_list->add_project(dir, false);
	project_list->save_config();
	search_box->clear();
	int i = project_list->refresh_project(dir);
	project_list->select_project(i);
	project_list->ensure_project_visible(i);
	_open_selected_projects_ask();
	project_list->update_dock_menu();
}

void ProjectManager::_on_order_option_changed(int p_idx) {
	if (is_inside_tree()) {
		project_list->set_order_option(p_idx);
	}
}

void ProjectManager::_on_quick_filter_pressed(int p_filter_id) {
	project_list->set_quick_filter((ProjectList::QuickFilter)p_filter_id);
	project_list->select_first_visible_project();
	_update_project_buttons();
	_update_list_placeholder();
}

void ProjectManager::_on_search_term_changed(const String &p_term) {
	project_list->set_search_term(p_term);
	project_list->sort_projects();
	project_list->select_first_visible_project();
	_update_project_buttons();
	_update_list_placeholder();
}

void ProjectManager::_on_search_term_submitted(const String &p_text) {
	if (current_main_view == MAIN_VIEW_PROJECTS) {
		_open_selected_projects_ask();
	}
}

void ProjectManager::_update_project_count_label() {
	if (!project_count_label || !project_list) {
		return;
	}
	int total = project_list->get_project_count();
	int visible_count = project_list->get_visible_project_count();
	if (visible_count == total) {
		project_count_label->set_text(vformat("%d %s", total, TTR("projects")));
	} else {
		project_count_label->set_text(vformat("%d / %d %s", visible_count, total, TTR("projects")));
	}
}

LineEdit *ProjectManager::get_search_box() {
	return search_box;
}

void ProjectManager::add_new_tag(const String &p_tag) {
	if (tag_manager_dialog) {
		tag_manager_dialog->add_known_tag(p_tag);
	}
}

void ProjectManager::_on_language_selected(int p_idx) {
	String locale = "pt_BR";
	if (p_idx == 1) {
		locale = "en";
	} else if (p_idx == 2) {
		locale = "es";
	}
	PMTranslations::apply_locale(locale);
	if (EditorSettings::get_singleton()) {
		EditorSettings::get_singleton()->set("interface/editor/editor_language", locale);
		EditorSettings::get_singleton()->save();
	}
	if (get_tree() && get_tree()->get_root()) {
		get_tree()->get_root()->propagate_notification(NOTIFICATION_TRANSLATION_CHANGED);
	}
	_update_translations();
}

void ProjectManager::_update_translations() {
	if (!initialized) {
		return;
	}
	DisplayServer::get_singleton()->window_set_title(String("PMDoT Engine - ") + TTR("Projects"));
	if (main_view_toggle_map.has(MAIN_VIEW_PROJECTS)) {
		main_view_toggle_map[MAIN_VIEW_PROJECTS]->set_text(TTR("Projects"));
	}
	if (main_view_toggle_map.has(MAIN_VIEW_TEMPLATES)) {
		main_view_toggle_map[MAIN_VIEW_TEMPLATES]->set_text(TTR("Templates"));
	}
	if (main_view_toggle_map.has(MAIN_VIEW_NEW_PROJECT)) {
		main_view_toggle_map[MAIN_VIEW_NEW_PROJECT]->set_text(TTR("New Project"));
	}
	if (main_view_toggle_map.has(MAIN_VIEW_GIT_CLONE)) {
		main_view_toggle_map[MAIN_VIEW_GIT_CLONE]->set_text(TTR("Clone Git"));
	}
	if (templates_view) {
		templates_view->update_translations();
	}
	if (new_project_view) {
		new_project_view->update_translations();
	}
	if (git_clone_view) {
		git_clone_view->update_translations();
	}

	create_btn->set_text(TTR("New Project"));
	import_btn->set_text(TTR("Import"));
	git_clone_btn->set_text(TTR("Clone Git"));
	scan_btn->set_text(TTR("Scan"));
	loading_label->set_text(TTR("Loading, please wait..."));
	search_box->set_placeholder(TTR("Search projects..."));

	if (sort_label) {
		sort_label->set_text(TTR("Sort:"));
	}
	if (filter_option && filter_option->get_item_count() >= 5) {
		filter_option->set_item_text(0, TTR("Last Edited"));
		filter_option->set_item_text(1, TTR("Name"));
		filter_option->set_item_text(2, TTR("Path"));
		filter_option->set_item_text(3, TTR("Tags"));
		filter_option->set_item_text(4, TTR("Language"));
	}

	static const char *pill_keys[] = { "All", "2D Pixel Art", "3D", "C#", "C++", "Favorites", "Git" };
	for (int i = 0; i < quick_filter_buttons.size() && i < 7; i++) {
		quick_filter_buttons[i]->set_text(TTR(pill_keys[i]));
	}

	if (detail_sidebar) {
		detail_sidebar->update_translations();
	}
	if (remove_missing_bar_btn) {
		remove_missing_bar_btn->set_text(TTR("Remove Missing"));
		remove_missing_bar_btn->set_tooltip_text(TTR("Remove Missing Projects"));
	}
	if (empty_list_message) {
		empty_list_message->set_text(vformat("[center][b]%s[/b]\n%s[/center]", TTR("You don't have any projects yet."), TTR("Create a new project, import one, or start from a PMDoT template.")));
	}
	if (empty_list_create_project) {
		empty_list_create_project->set_text(TTR("New Project"));
	}
	if (empty_list_import_project) {
		empty_list_import_project->set_text(TTR("Import"));
	}
	if (empty_list_open_templates) {
		empty_list_open_templates->set_text(TTR("Browse PMDoT Templates"));
	}
	if (no_results_label) {
		no_results_label->set_text(TTR("No projects match the current filter."));
	}
	if (clear_filters_btn) {
		clear_filters_btn->set_text(TTR("Clear Filters"));
	}
	if (version_btn) {
		version_btn->set_tooltip_text(TTR("Click to copy version"));
	}
	if (scan_dir) {
		scan_dir->set_title(TTR("Select a Folder to Scan"));
	}
	if (erase_ask) {
		erase_ask->set_title(TTR("Remove Project"));
		erase_ask->set_ok_button_text(TTR("Remove"));
		erase_ask->set_cancel_button_text(TTR("Cancel"));
	}
	if (erase_ask_note) {
		erase_ask_note->set_text(TTR("The project folder's contents won't be modified."));
	}
	if (erase_missing_ask) {
		erase_missing_ask->set_title(TTR("Remove Missing Projects"));
		erase_missing_ask->set_ok_button_text(TTR("Remove All"));
		erase_missing_ask->set_cancel_button_text(TTR("Cancel"));
	}
	if (multi_open_ask) {
		multi_open_ask->set_title(TTR("Open Multiple Projects"));
		multi_open_ask->set_ok_button_text(TTR("Edit"));
		multi_open_ask->set_cancel_button_text(TTR("Cancel"));
	}
	if (multi_run_ask) {
		multi_run_ask->set_title(TTR("Run Multiple Projects"));
		multi_run_ask->set_ok_button_text(TTR("Run"));
		multi_run_ask->set_cancel_button_text(TTR("Cancel"));
	}
	if (ask_update_settings) {
		ask_update_settings->set_cancel_button_text(TTR("Cancel"));
	}
	if (full_convert_button) {
		full_convert_button->set_text(TTR("Convert Full Project"));
	}
	if (ask_full_convert_dialog) {
		ask_full_convert_dialog->set_title(TTR("Convert Full Project"));
		ask_full_convert_dialog->set_text(TTR("This option will perform full project conversion from Godot 3 to Godot 4."));
		ask_full_convert_dialog->set_cancel_button_text(TTR("Cancel"));
	}
	if (error_dialog) {
		error_dialog->set_title(TTR("Error"));
		error_dialog->set_ok_button_text(TTR("OK"));
	}
	if (project_dialog) {
		project_dialog->update_translations();
	}
	if (tag_manager_dialog) {
		tag_manager_dialog->update_translations();
	}
	_update_project_buttons();
	callable_mp(this, &ProjectManager::_update_tab_indicator).call_deferred(false);
}

void ProjectManager::_detect_dev_tools() {
	String out;
	int exit_code = -1;
	List<String> args;
	args.push_back("--version");

	has_dotnet_cli = (OS::get_singleton()->execute("dotnet", args, &out, &exit_code, true) == OK && exit_code == 0);
	out = "";
	exit_code = -1;
	has_git_cli = (OS::get_singleton()->execute("git", args, &out, &exit_code, true) == OK && exit_code == 0);

	if (footer_status_label) {
		String status_str = String::utf8("● PMDoT   •   ") +
				(has_dotnet_cli ? String::utf8("✓ .NET OK") : String::utf8("○ .NET N/A")) +
				String::utf8("   •   ") +
				(has_git_cli ? String::utf8("✓ Git OK") : String::utf8("○ Git N/A"));
		footer_status_label->set_text(status_str);
	}
}

void ProjectManager::_full_convert_button_pressed() {
	ask_update_settings->hide();
	ask_full_convert_dialog->popup_centered(Size2i(600.0 * EDSCALE, 0));
	ask_full_convert_dialog->get_cancel_button()->grab_focus();
}

void ProjectManager::_perform_full_project_conversion() {
	Vector<ProjectList::Item> selected_list = project_list->get_selected_projects();
	if (selected_list.is_empty()) {
		return;
	}
	const String &path = selected_list[0].path;
	List<String> args;
	args.push_back("--path");
	args.push_back(path);
	args.push_back("--convert-3to4");
	args.push_back("--rendering-driver");
	args.push_back(Main::get_rendering_driver_name());

	Error err = OS::get_singleton()->create_instance(args);
	ERR_FAIL_COND(err);

	project_list->set_project_version(path, GODOT4_CONFIG_VERSION);
}

void ProjectManager::shortcut_input(const Ref<InputEvent> &p_ev) {
	ERR_FAIL_COND(p_ev.is_null());
	Ref<InputEventKey> k = p_ev;
	if (k.is_valid() && k->is_pressed()) {
#ifndef MACOS_ENABLED
		if (k->get_keycode_with_modifiers() == (KeyModifierMask::META | Key::Q)) {
			_dim_window();
			get_tree()->quit();
		}
#endif
		if (current_main_view != MAIN_VIEW_PROJECTS || _is_any_modal_open()) {
			return;
		}
		bool keycode_handled = true;
		switch (k->get_keycode()) {
			case Key::ENTER: {
				if (!project_list->get_selected_project_keys().is_empty()) {
					_open_selected_projects_ask();
				} else {
					keycode_handled = false;
				}
			} break;
			case Key::F5: {
				if (!project_list->get_selected_project_keys().is_empty()) {
					_run_project();
				} else {
					keycode_handled = false;
				}
			} break;
			case Key::KEY_DELETE: {
				if (!search_box->has_focus() && !project_list->get_selected_project_keys().is_empty()) {
					_erase_project();
				} else {
					keycode_handled = false;
				}
			} break;
			case Key::G: {
				if (k->is_command_or_control_pressed()) {
					_show_git_clone_dialog();
				} else {
					keycode_handled = false;
				}
			} break;
			case Key::HOME: {
				if (project_list->get_project_count() > 0) {
					project_list->select_project(0);
					_update_project_buttons();
				}
			} break;
			case Key::END: {
				if (project_list->get_project_count() > 0) {
					project_list->select_project(project_list->get_project_count() - 1);
					_update_project_buttons();
				}
			} break;
			case Key::UP: {
				if (!k->is_shift_pressed()) {
					int index = project_list->get_single_selected_index();
					if (index < 0) {
						project_list->select_first_visible_project();
						_update_project_buttons();
					} else if (index > 0) {
						project_list->select_project(index - 1);
						project_list->ensure_project_visible(index - 1);
						_update_project_buttons();
					}
				}
			} break;
			case Key::DOWN: {
				if (!k->is_shift_pressed()) {
					int index = project_list->get_single_selected_index();
					if (index < 0) {
						project_list->select_first_visible_project();
						_update_project_buttons();
					} else if (index + 1 < project_list->get_project_count()) {
						project_list->select_project(index + 1);
						project_list->ensure_project_visible(index + 1);
						_update_project_buttons();
					}
				}
			} break;
			case Key::F: {
				if (k->is_command_or_control_pressed()) {
					search_box->grab_focus();
				} else {
					keycode_handled = false;
				}
			} break;
			default: {
				keycode_handled = false;
			} break;
		}
		if (keycode_handled) {
			accept_event();
		}
	}
}

void ProjectManager::_files_dropped(PackedStringArray p_files) {
	if (p_files.size() == 1 && p_files[0].ends_with(".zip")) {
		const String &file = p_files[0];
		_install_project(file, file.get_file().get_basename().capitalize());
		return;
	}
	HashSet<String> folders_set;
	Ref<DirAccess> da = DirAccess::create(DirAccess::ACCESS_FILESYSTEM);
	for (int i = 0; i < p_files.size(); i++) {
		const String &file = p_files[i];
		folders_set.insert(da->dir_exists(file) ? file : file.get_base_dir());
	}
	ERR_FAIL_COND(folders_set.is_empty());

	PackedStringArray folders;
	for (const String &E : folders_set) {
		folders.push_back(E);
	}
	project_list->find_projects_multiple(folders);
}

void ProjectManager::_titlebar_resized() {
	DisplayServer::get_singleton()->window_set_window_buttons_offset(Vector2i(title_bar->get_global_position().y + title_bar->get_size().y / 2, title_bar->get_global_position().y + title_bar->get_size().y / 2), DisplayServer::MAIN_WINDOW_ID);
	const Vector3i &margin = DisplayServer::get_singleton()->window_get_safe_title_margins(DisplayServer::MAIN_WINDOW_ID);
	if (left_menu_spacer) {
		int w = (root_container->is_layout_rtl()) ? margin.y : margin.x;
		left_menu_spacer->set_custom_minimum_size(Size2(w, 0));
		right_spacer->set_custom_minimum_size(Size2(w, 0));
	}
	if (right_menu_spacer) {
		int w = (root_container->is_layout_rtl()) ? margin.x : margin.y;
		right_menu_spacer->set_custom_minimum_size(Size2(w, 0));
		left_spacer->set_custom_minimum_size(Size2(w, 0));
	}
	if (title_bar) {
		title_bar->set_custom_minimum_size(Size2(0, margin.z - title_bar->get_global_position().y));
	}
}

ProjectManager::ProjectManager() {
	singleton = this;

	NavigationServer3D::get_singleton()->set_active(false);
	PhysicsServer3D::get_singleton()->set_active(false);
	PhysicsServer2D::get_singleton()->set_active(false);

	if (!EditorSettings::get_singleton()) {
		EditorSettings::create();
	}
	EditorSettings::get_singleton()->set_optimize_save(false);

	Input::get_singleton()->set_agile_input_event_flushing(EDITOR_GET("input/buffering/agile_event_flushing"));
	Input::get_singleton()->set_use_accumulated_input(EDITOR_GET("input/buffering/use_accumulated_input"));

	int display_scale = EDITOR_GET("interface/editor/display_scale");
	switch (display_scale) {
		case 0:
			EditorScale::set_scale(EditorSettings::get_singleton()->get_auto_display_scale());
			break;
		case 1:
			EditorScale::set_scale(0.75);
			break;
		case 2:
			EditorScale::set_scale(1.0);
			break;
		case 3:
			EditorScale::set_scale(1.25);
			break;
		case 4:
			EditorScale::set_scale(1.5);
			break;
		case 5:
			EditorScale::set_scale(1.75);
			break;
		case 6:
			EditorScale::set_scale(2.0);
			break;
		default:
			EditorScale::set_scale(EDITOR_GET("interface/editor/custom_display_scale"));
			break;
	}

	EditorFileDialog::get_icon_func = &ProjectManager::_file_dialog_get_icon;
	EditorFileDialog::get_thumbnail_func = &ProjectManager::_file_dialog_get_thumbnail;
	EditorFileDialog::set_default_show_hidden_files(EDITOR_GET("filesystem/file_dialog/show_hidden_files"));
	EditorFileDialog::set_default_display_mode((EditorFileDialog::DisplayMode)EDITOR_GET("filesystem/file_dialog/display_mode").operator int());

	int swap_cancel_ok = EDITOR_GET("interface/editor/accept_dialog_cancel_ok_buttons");
	if (swap_cancel_ok != 0) {
		AcceptDialog::set_swap_cancel_ok(swap_cancel_ok == 2);
	}
	OS::get_singleton()->set_low_processor_usage_mode(true);

	{
		String saved_locale = EDITOR_GET("interface/editor/editor_language");
		if (saved_locale != "en" && saved_locale != "es" && saved_locale != "pt_BR") {
			saved_locale = "pt_BR";
		}
		PMTranslations::apply_locale(saved_locale);
	}
	DisplayServer::get_singleton()->window_set_title(String("PMDoT Engine - ") + TTR("Projects"));
	SceneTree::get_singleton()->get_root()->connect("files_dropped", callable_mp(this, &ProjectManager::_files_dropped));

	{
		int pm_root_dir = EDITOR_GET("interface/editor/ui_layout_direction");
		Control::set_root_layout_direction(pm_root_dir);
		Window::set_root_layout_direction(pm_root_dir);

		EditorThemeManager::initialize();
		theme = EditorThemeManager::generate_theme();
		DisplayServer::set_early_window_clear_color_override(true, PMThemeTokens::bg_base());

		set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
		_build_icon_type_cache(theme);
	}

	background_panel = memnew(Panel);
	add_child(background_panel);
	background_panel->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);

	root_container = memnew(MarginContainer);
	add_child(root_container);
	root_container->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);

	main_vbox = memnew(VBoxContainer);
	root_container->add_child(main_vbox);

	// Title bar (Apple-style Segmented Control).
	bool can_expand = bool(EDITOR_GET("interface/editor/expand_to_title")) && DisplayServer::get_singleton()->has_feature(DisplayServer::FEATURE_EXTEND_TO_TITLE);
	{
		title_bar = memnew(EditorTitleBar);
		main_vbox->add_child(title_bar);

		if (can_expand) {
			left_menu_spacer = memnew(Control);
			left_menu_spacer->set_mouse_filter(Control::MOUSE_FILTER_PASS);
			title_bar->add_child(left_menu_spacer);
		}

		HBoxContainer *left_hbox = memnew(HBoxContainer);
		left_hbox->set_alignment(BoxContainer::ALIGNMENT_BEGIN);
		left_hbox->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		left_hbox->set_stretch_ratio(1.0);
		title_bar->add_child(left_hbox);

		title_bar_logo = memnew(Button);
		title_bar_logo->set_flat(true);
		title_bar_logo->set_focus_mode(FOCUS_NONE);
		title_bar_logo->set_text("PMDoT Engine");
		left_hbox->add_child(title_bar_logo);
		title_bar_logo->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_show_about));

		if (can_expand) {
			left_spacer = memnew(Control);
			left_spacer->set_mouse_filter(Control::MOUSE_FILTER_PASS);
			title_bar->add_child(left_spacer);
		}

		CenterContainer *toggles_center = memnew(CenterContainer);
		toggles_center->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		toggles_center->set_stretch_ratio(2.0);
		title_bar->add_child(toggles_center);

		toggles_pill_panel = memnew(PanelContainer);
		toggles_center->add_child(toggles_pill_panel);

		VBoxContainer *toggles_stack = memnew(VBoxContainer);
		toggles_stack->add_theme_constant_override("separation", 0);
		toggles_pill_panel->add_child(toggles_stack);

		main_view_toggles = memnew(HBoxContainer);
		main_view_toggles->set_alignment(BoxContainer::ALIGNMENT_CENTER);
		main_view_toggles->add_theme_constant_override("separation", Math::round(4 * EDSCALE));
		main_view_toggles->connect(SceneStringName(resized), callable_mp(this, &ProjectManager::_update_tab_indicator).bind(false));
		toggles_stack->add_child(main_view_toggles);

		Control *indicator_rail = memnew(Control);
		indicator_rail->set_custom_minimum_size(Size2(0, Math::round(2 * EDSCALE)));
		indicator_rail->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
		toggles_stack->add_child(indicator_rail);

		tab_indicator = memnew(ColorRect);
		tab_indicator->set_mouse_filter(Control::MOUSE_FILTER_IGNORE);
		tab_indicator->set_color(PMThemeTokens::primary_purple());
		indicator_rail->add_child(tab_indicator);

		if (can_expand) {
			right_spacer = memnew(Control);
			right_spacer->set_mouse_filter(Control::MOUSE_FILTER_PASS);
			title_bar->add_child(right_spacer);
		}

		main_view_toggles_group.instantiate();

		HBoxContainer *right_hbox = memnew(HBoxContainer);
		right_hbox->set_alignment(BoxContainer::ALIGNMENT_END);
		right_hbox->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		right_hbox->set_stretch_ratio(1.0);
		right_hbox->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
		title_bar->add_child(right_hbox);

		language_switcher = memnew(OptionButton);
		language_switcher->set_focus_mode(FOCUS_NONE);
		language_switcher->add_item(String::utf8("🌐 PT-BR"), 0);
		language_switcher->add_item(String::utf8("🌐 English (US)"), 1);
		language_switcher->add_item(String::utf8("🌐 Español"), 2);
		String cur_loc = TranslationServer::get_singleton()->get_locale();
		language_switcher->select(cur_loc.begins_with("en") ? 1 : (cur_loc.begins_with("es") ? 2 : 0));
		language_switcher->connect(SceneStringName(item_selected), callable_mp(this, &ProjectManager::_on_language_selected));
		right_hbox->add_child(language_switcher);

		if (can_expand) {
			right_menu_spacer = memnew(Control);
			right_menu_spacer->set_mouse_filter(Control::MOUSE_FILTER_PASS);
			title_bar->add_child(right_menu_spacer);
		}
	}

	main_view_container = memnew(PanelContainer);
	main_view_container->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	main_vbox->add_child(main_view_container);

	// Projects view.
	{
		local_projects_vb = memnew(VBoxContainer);
		local_projects_vb->set_name("LocalProjectsTab");
		local_projects_vb->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
		_add_main_view(MAIN_VIEW_PROJECTS, TTR("Projects"), Ref<Texture2D>(), local_projects_vb);

		// Action & Search bar.
		{
			HBoxContainer *hb = memnew(HBoxContainer);
			hb->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			hb->add_theme_constant_override("separation", Math::round(8 * EDSCALE));
			local_projects_vb->add_child(hb);

			create_btn = memnew(PMCenteredButton);
			create_btn->set_text(TTR("New Project"));
			create_btn->set_tooltip_text("Ctrl+N");
			create_btn->set_shortcut(ED_SHORTCUT("project_manager/new_project", TTR("New Project"), KeyModifierMask::CMD_OR_CTRL | Key::N));
			create_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_new_project));
			PMThemeTokens::attach_button_feedback(create_btn);
			hb->add_child(create_btn);

			import_btn = memnew(PMCenteredButton);
			import_btn->set_text(TTR("Import"));
			import_btn->set_tooltip_text("Ctrl+I");
			import_btn->set_shortcut(ED_SHORTCUT("project_manager/import_project", TTR("Import Project"), KeyModifierMask::CMD_OR_CTRL | Key::I));
			import_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_import_project));
			PMThemeTokens::attach_button_feedback(import_btn);
			hb->add_child(import_btn);

			git_clone_btn = memnew(PMCenteredButton);
			git_clone_btn->set_text(TTR("Clone Git"));
			git_clone_btn->set_tooltip_text("Ctrl+G");
			git_clone_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_show_git_clone_dialog));
			PMThemeTokens::attach_button_feedback(git_clone_btn);
			hb->add_child(git_clone_btn);

			scan_btn = memnew(PMCenteredButton);
			scan_btn->set_text(TTR("Scan"));
			scan_btn->set_tooltip_text("Ctrl+S");
			scan_btn->set_shortcut(ED_SHORTCUT("project_manager/scan_projects", TTR("Scan Projects"), KeyModifierMask::CMD_OR_CTRL | Key::S));
			scan_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_scan_projects));
			PMThemeTokens::attach_button_feedback(scan_btn);
			hb->add_child(scan_btn);

			loading_label = memnew(Label(TTR("Loading, please wait...")));
			loading_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			loading_label->hide();
			hb->add_child(loading_label);

			search_box = memnew(LineEdit);
			search_box->set_placeholder(TTR("Search projects..."));
			search_box->set_tooltip_text("Ctrl+F");
			search_box->set_clear_button_enabled(true);
			search_box->connect(SceneStringName(text_changed), callable_mp(this, &ProjectManager::_on_search_term_changed));
			search_box->connect("text_submitted", callable_mp(this, &ProjectManager::_on_search_term_submitted));
			search_box->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			hb->add_child(search_box);

			sort_label = memnew(Label);
			sort_label->set_text(TTR("Sort:"));
			sort_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
			hb->add_child(sort_label);

			filter_option = memnew(OptionButton);
			filter_option->set_custom_minimum_size(Size2(160 * EDSCALE, 0));
			filter_option->set_clip_text(false);
			filter_option->connect(SceneStringName(item_selected), callable_mp(this, &ProjectManager::_on_order_option_changed));
			hb->add_child(filter_option);

			filter_option->add_item(TTR("Last Edited"));
			filter_option->add_item(TTR("Name"));
			filter_option->add_item(TTR("Path"));
			filter_option->add_item(TTR("Tags"));
			filter_option->add_item(TTR("Language"));
		}

		// Quick filter pills bar.
		{
			HBoxContainer *filter_bar = memnew(HBoxContainer);
			filter_bar->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
			local_projects_vb->add_child(filter_bar);

			quick_filter_group.instantiate();
			struct FilterPillDef {
				const char *label;
				ProjectList::QuickFilter id;
			};
			static const FilterPillDef pills[] = {
				{ "All", ProjectList::FILTER_ALL },
				{ "2D Pixel Art", ProjectList::FILTER_2D_PIXEL },
				{ "3D", ProjectList::FILTER_3D },
				{ "C#", ProjectList::FILTER_CSHARP },
				{ "C++", ProjectList::FILTER_CPP },
				{ "Favorites", ProjectList::FILTER_FAVORITES },
				{ "Git", ProjectList::FILTER_GIT },
			};
			for (int i = 0; i < 7; i++) {
				Button *pill = memnew(Button);
				pill->set_text(TTR(pills[i].label));
				pill->set_toggle_mode(true);
				pill->set_button_group(quick_filter_group);
				pill->set_focus_mode(FOCUS_NONE);
				if (i == 0) {
					pill->set_pressed(true);
				}
				pill->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_on_quick_filter_pressed).bind((int)pills[i].id));
				filter_bar->add_child(pill);
				quick_filter_buttons.push_back(pill);
			}

			Control *spacer = memnew(Control);
			spacer->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			filter_bar->add_child(spacer);

			remove_missing_bar_btn = memnew(PMCenteredButton);
			remove_missing_bar_btn->set_text(TTR("Remove Missing"));
			remove_missing_bar_btn->set_tooltip_text(TTR("Remove Missing Projects"));
			remove_missing_bar_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_erase_missing_projects));
			PMThemeTokens::attach_button_feedback(remove_missing_bar_btn);
			remove_missing_bar_btn->hide();
			filter_bar->add_child(remove_missing_bar_btn);

			project_count_label = memnew(Label);
			project_count_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_muted());
			project_count_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(13 * EDSCALE));
			filter_bar->add_child(project_count_label);
		}

		// Project list + Right Detail Sidebar.
		{
			HBoxContainer *project_list_hbox = memnew(HBoxContainer);
			project_list_hbox->add_theme_constant_override("separation", Math::round(14 * EDSCALE));
			project_list_hbox->set_v_size_flags(Control::SIZE_EXPAND_FILL);
			local_projects_vb->add_child(project_list_hbox);

			project_list_panel = memnew(PanelContainer);
			project_list_panel->set_h_size_flags(Control::SIZE_EXPAND_FILL);
			project_list_hbox->add_child(project_list_panel);

			project_list = memnew(ProjectList);
			project_list->set_horizontal_scroll_mode(ScrollContainer::SCROLL_MODE_DISABLED);
			project_list_panel->add_child(project_list);
			project_list->connect(ProjectList::SIGNAL_LIST_CHANGED, callable_mp(this, &ProjectManager::_update_project_buttons));
			project_list->connect(ProjectList::SIGNAL_LIST_CHANGED, callable_mp(this, &ProjectManager::_update_list_placeholder));
			project_list->connect(ProjectList::SIGNAL_SELECTION_CHANGED, callable_mp(this, &ProjectManager::_update_project_buttons));
			project_list->connect(ProjectList::SIGNAL_PROJECT_ASK_OPEN, callable_mp(this, &ProjectManager::_open_selected_projects_ask));

			// Empty list placeholder.
			empty_list_placeholder = memnew(VBoxContainer);
			empty_list_placeholder->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
			empty_list_placeholder->add_theme_constant_override("separation", Math::round(16 * EDSCALE));
			empty_list_placeholder->hide();
			project_list_panel->add_child(empty_list_placeholder);

			empty_list_message = memnew(RichTextLabel);
			empty_list_message->set_use_bbcode(true);
			empty_list_message->set_fit_content(true);
			empty_list_message->set_h_size_flags(SIZE_EXPAND_FILL);
			empty_list_message->add_theme_style_override(CoreStringName(normal), memnew(StyleBoxEmpty));
			empty_list_message->set_text(vformat("[center][b]%s[/b]\n%s[/center]", TTR("You don't have any projects yet."), TTR("Create a new project, import one, or start from a PMDoT template.")));
			empty_list_placeholder->add_child(empty_list_message);

			HBoxContainer *empty_list_actions = memnew(HBoxContainer);
			empty_list_actions->set_alignment(BoxContainer::ALIGNMENT_CENTER);
			empty_list_actions->add_theme_constant_override("separation", Math::round(10 * EDSCALE));
			empty_list_placeholder->add_child(empty_list_actions);

			empty_list_create_project = memnew(PMCenteredButton);
			empty_list_create_project->set_text(TTR("New Project"));
			PMThemeTokens::attach_button_feedback(empty_list_create_project);
			empty_list_actions->add_child(empty_list_create_project);
			empty_list_create_project->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_new_project));

			empty_list_import_project = memnew(PMCenteredButton);
			empty_list_import_project->set_text(TTR("Import"));
			PMThemeTokens::attach_button_feedback(empty_list_import_project);
			empty_list_actions->add_child(empty_list_import_project);
			empty_list_import_project->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_import_project));

			empty_list_open_templates = memnew(PMCenteredButton);
			empty_list_open_templates->set_text(TTR("Browse PMDoT Templates"));
			PMThemeTokens::attach_button_feedback(empty_list_open_templates);
			empty_list_actions->add_child(empty_list_open_templates);
			empty_list_open_templates->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_select_main_view).bind((int)MAIN_VIEW_TEMPLATES));

			// No-results placeholder (when filters match 0 projects).
			no_results_placeholder = memnew(VBoxContainer);
			no_results_placeholder->set_v_size_flags(Control::SIZE_SHRINK_CENTER);
			no_results_placeholder->add_theme_constant_override("separation", Math::round(12 * EDSCALE));
			no_results_placeholder->hide();
			project_list_panel->add_child(no_results_placeholder);

			no_results_label = memnew(Label);
			no_results_label->set_text(TTR("No projects match the current filter."));
			no_results_label->set_horizontal_alignment(HORIZONTAL_ALIGNMENT_CENTER);
			no_results_label->add_theme_color_override(SceneStringName(font_color), PMThemeTokens::text_secondary());
			no_results_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(15 * EDSCALE));
			no_results_placeholder->add_child(no_results_label);

			HBoxContainer *clear_filter_hb = memnew(HBoxContainer);
			clear_filter_hb->set_alignment(BoxContainer::ALIGNMENT_CENTER);
			no_results_placeholder->add_child(clear_filter_hb);

			clear_filters_btn = memnew(PMCenteredButton);
			clear_filters_btn->set_text(TTR("Clear Filters"));
			clear_filters_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_clear_filters));
			PMThemeTokens::attach_button_feedback(clear_filters_btn);
			clear_filter_hb->add_child(clear_filters_btn);

			// Extracted Right Inspector Sidebar.
			detail_sidebar = memnew(ProjectDetailSidebar);
			project_list_hbox->add_child(detail_sidebar);
			detail_sidebar->connect("edit_requested", callable_mp(this, &ProjectManager::_open_selected_projects_ask));
			detail_sidebar->connect("run_requested", callable_mp(this, &ProjectManager::_run_project));
			detail_sidebar->connect("open_folder_requested", callable_mp(this, &ProjectManager::_open_in_file_manager));
			detail_sidebar->connect("rename_requested", callable_mp(this, &ProjectManager::_rename_project));
			detail_sidebar->connect("manage_tags_requested", callable_mp(this, &ProjectManager::_manage_project_tags));
			detail_sidebar->connect("erase_requested", callable_mp(this, &ProjectManager::_erase_project));
			detail_sidebar->connect("erase_missing_requested", callable_mp(this, &ProjectManager::_erase_missing_projects));
			detail_sidebar->connect("tag_clicked", callable_mp(project_list, &ProjectList::add_search_tag));
		}
	}

	// Native PMDoT Templates view.
	{
		templates_view = memnew(ProjectTemplatesView);
		templates_view->set_name("PMDoTTemplatesTab");
		_add_main_view(MAIN_VIEW_TEMPLATES, TTR("Templates"), Ref<Texture2D>(), templates_view);
		templates_view->connect("template_selected", callable_mp(this, &ProjectManager::_on_template_selected));
	}

	// In-window New Project view (replaces popup).
	{
		new_project_view = memnew(NewProjectView);
		new_project_view->set_name("PMDoTNewProjectTab");
		_add_main_view(MAIN_VIEW_NEW_PROJECT, TTR("New Project"), Ref<Texture2D>(), new_project_view);
		new_project_view->connect("project_created", callable_mp(this, &ProjectManager::_on_project_created));
		new_project_view->connect("canceled", callable_mp(this, &ProjectManager::_select_main_view).bind((int)MAIN_VIEW_PROJECTS));
	}

	// In-window Git Clone & Import view (replaces popup).
	{
		git_clone_view = memnew(GitCloneView);
		git_clone_view->set_name("PMDoTGitCloneTab");
		_add_main_view(MAIN_VIEW_GIT_CLONE, TTR("Clone Git"), Ref<Texture2D>(), git_clone_view);
		git_clone_view->connect("project_cloned", callable_mp(this, &ProjectManager::_on_git_project_cloned));
		git_clone_view->connect("canceled", callable_mp(this, &ProjectManager::_select_main_view).bind((int)MAIN_VIEW_PROJECTS));
	}

	// Footer bar.
	{
		HBoxContainer *footer_bar = memnew(HBoxContainer);
		footer_bar->add_theme_constant_override("separation", 16 * EDSCALE);
		main_vbox->add_child(footer_bar);

		footer_status_label = memnew(Label);
		footer_status_label->set_h_size_flags(Control::SIZE_EXPAND_FILL);
		footer_status_label->add_theme_font_size_override(SceneStringName(font_size), Math::round(11.5 * EDSCALE));
		footer_status_label->set_text("PMDoT Engine");
		footer_bar->add_child(footer_status_label);

		version_btn = memnew(LinkButton);
		String hash = String(VERSION_HASH);
		if (hash.length() != 0) {
			hash = " " + vformat("[%s]", hash.left(9));
		}
		version_btn->set_text("v" VERSION_FULL_BUILD + hash);
		version_btn->set_tooltip_text(TTR("Click to copy version"));
		version_btn->set_underline_mode(LinkButton::UNDERLINE_MODE_ON_HOVER);
		version_btn->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_version_button_pressed));
		footer_bar->add_child(version_btn);
	}

	// Dialogs.
	{
		quick_settings_dialog = memnew(QuickSettingsDialog);
		add_child(quick_settings_dialog);
		quick_settings_dialog->connect("restart_required", callable_mp(this, &ProjectManager::_restart_confirmed));

		scan_dir = memnew(EditorFileDialog);
		scan_dir->set_previews_enabled(false);
		scan_dir->set_access(EditorFileDialog::ACCESS_FILESYSTEM);
		scan_dir->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
		scan_dir->set_title(TTR("Select a Folder to Scan"));
		scan_dir->set_current_dir(EDITOR_GET("filesystem/directories/default_project_path"));
		add_child(scan_dir);
		scan_dir->connect("dir_selected", callable_mp(project_list, &ProjectList::find_projects));

		erase_missing_ask = memnew(ConfirmationDialog);
		erase_missing_ask->set_title(TTR("Remove Missing Projects"));
		erase_missing_ask->set_autowrap(true);
		erase_missing_ask->set_ok_button_text(TTR("Remove All"));
		erase_missing_ask->set_cancel_button_text(TTR("Cancel"));
		erase_missing_ask->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_erase_missing_projects_confirm));
		add_child(erase_missing_ask);

		erase_ask = memnew(ConfirmationDialog);
		erase_ask->set_title(TTR("Remove Project"));
		erase_ask->set_ok_button_text(TTR("Remove"));
		erase_ask->set_cancel_button_text(TTR("Cancel"));
		erase_ask->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_erase_project_confirm));
		add_child(erase_ask);

		VBoxContainer *erase_vb = memnew(VBoxContainer);
		erase_vb->add_theme_constant_override("separation", Math::round(6 * EDSCALE));
		erase_ask->add_child(erase_vb);

		erase_ask_label = memnew(Label);
		erase_ask_label->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
		erase_ask_label->set_custom_minimum_size(Size2(340 * EDSCALE, 0));
		erase_vb->add_child(erase_ask_label);

		erase_ask_note = memnew(Label);
		erase_ask_note->set_text(TTR("The project folder's contents won't be modified."));
		erase_ask_note->set_autowrap_mode(TextServer::AUTOWRAP_WORD);
		erase_vb->add_child(erase_ask_note);

		multi_open_ask = memnew(ConfirmationDialog);
		multi_open_ask->set_title(TTR("Open Multiple Projects"));
		multi_open_ask->set_autowrap(true);
		multi_open_ask->set_ok_button_text(TTR("Edit"));
		multi_open_ask->set_cancel_button_text(TTR("Cancel"));
		multi_open_ask->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_open_selected_projects));
		add_child(multi_open_ask);

		multi_run_ask = memnew(ConfirmationDialog);
		multi_run_ask->set_title(TTR("Run Multiple Projects"));
		multi_run_ask->set_autowrap(true);
		multi_run_ask->set_ok_button_text(TTR("Run"));
		multi_run_ask->set_cancel_button_text(TTR("Cancel"));
		multi_run_ask->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_run_project_confirm));
		add_child(multi_run_ask);

		ask_update_settings = memnew(ConfirmationDialog);
		ask_update_settings->set_title(TTR("Convert Project"));
		ask_update_settings->set_autowrap(true);
		ask_update_settings->set_cancel_button_text(TTR("Cancel"));
		ask_update_settings->get_ok_button()->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_open_selected_projects));
		full_convert_button = ask_update_settings->add_button(TTR("Convert Full Project"), !GLOBAL_GET("gui/common/swap_cancel_ok"));
		full_convert_button->connect(SceneStringName(pressed), callable_mp(this, &ProjectManager::_full_convert_button_pressed));
		add_child(ask_update_settings);

		ask_full_convert_dialog = memnew(ConfirmationDialog);
		ask_full_convert_dialog->set_title(TTR("Convert Full Project"));
		ask_full_convert_dialog->set_autowrap(true);
		ask_full_convert_dialog->set_cancel_button_text(TTR("Cancel"));
		ask_full_convert_dialog->set_text(TTR("This option will perform full project conversion from Godot 3 to Godot 4."));
		ask_full_convert_dialog->connect(SceneStringName(confirmed), callable_mp(this, &ProjectManager::_perform_full_project_conversion));
		add_child(ask_full_convert_dialog);

		project_dialog = memnew(ProjectDialog);
		project_dialog->connect("projects_updated", callable_mp(this, &ProjectManager::_on_projects_updated));
		project_dialog->connect("project_created", callable_mp(this, &ProjectManager::_on_project_created));
		add_child(project_dialog);

		tag_manager_dialog = memnew(TagManagerDialog);
		tag_manager_dialog->connect("tags_updated", callable_mp(this, &ProjectManager::_on_projects_updated));
		add_child(tag_manager_dialog);

		error_dialog = memnew(AcceptDialog);
		error_dialog->set_title(TTR("Error"));
		error_dialog->set_autowrap(true);
		error_dialog->set_ok_button_text(TTR("OK"));
		add_child(error_dialog);

		about_dialog = memnew(EditorAbout);
		add_child(about_dialog);
	}

	// Initialize project list.
	{
		project_list->load_project_list();
		Ref<DirAccess> dir_access = DirAccess::create(DirAccess::AccessType::ACCESS_FILESYSTEM);

		String default_project_path = EDITOR_GET("filesystem/directories/default_project_path");
		if (!default_project_path.is_empty() && !dir_access->dir_exists(default_project_path)) {
			dir_access->make_dir_recursive(default_project_path);
		}
		String autoscan_path = EDITOR_GET("filesystem/directories/autoscan_project_path");
		if (!autoscan_path.is_empty()) {
			if (dir_access->dir_exists(autoscan_path)) {
				project_list->find_projects(autoscan_path);
			} else {
				dir_access->make_dir_recursive(autoscan_path);
			}
		}
		project_list->update_project_list();
		initialized = true;
		_detect_dev_tools();
		_update_project_buttons();
	}

	if (can_expand) {
		DisplayServer::get_singleton()->process_events();
		DisplayServer::get_singleton()->window_set_flag(DisplayServer::WINDOW_FLAG_EXTEND_TO_TITLE, true, DisplayServer::MAIN_WINDOW_ID);
		title_bar->set_can_move_window(true);
		title_bar->connect(SceneStringName(item_rect_changed), callable_mp(this, &ProjectManager::_titlebar_resized));
	}

	_update_size_limits();
}

ProjectManager::~ProjectManager() {
	singleton = nullptr;
	if (EditorSettings::get_singleton()) {
		EditorSettings::destroy();
	}
	EditorThemeManager::finalize();
}
