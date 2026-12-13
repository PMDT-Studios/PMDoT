#include "aseprite_workspace.h"
#include "pixel_art_presets.h"
#include "modules/pmdot_aseprite/pmdot_pixel_pipeline.h"
#include "core/config/project_settings.h"
#include "core/input/input_event.h"
#include "core/io/dir_access.h"
#include "core/io/file_access.h"
#include "core/io/image.h"
#include "core/io/resource_loader.h"
#include "core/object/class_db.h"
#include "core/os/keyboard.h"
#include "core/string/print_string.h"
#include "core/templates/hash_set.h"
#include "scene/gui/button.h"
#include "scene/gui/center_container.h"
#include "scene/gui/color_picker.h"
#include "scene/gui/grid_container.h"
#include "scene/gui/label.h"
#include "scene/gui/line_edit.h"
#include "scene/gui/margin_container.h"
#include "scene/gui/option_button.h"
#include "scene/gui/panel_container.h"
#include "scene/gui/scroll_container.h"
#include "scene/gui/separator.h"
#include "scene/gui/spin_box.h"
#include "scene/gui/texture_rect.h"
#include "scene/main/viewport.h"
#include "scene/resources/image_texture.h"
#include "scene/resources/style_box_flat.h"
#include "scene/resources/texture.h"
#include "aseprite_icons.h"
#include "pmdot_pixel_simd.h"

#ifdef TOOLS_ENABLED
#include "editor/editor_file_system.h"
#include "editor/editor_node.h"
#include "editor/gui/editor_file_dialog.h"
#include "editor/themes/editor_scale.h"
#include "editor/themes/pmdot_theme_tokens.h"
#endif

EditorAsepriteWorkspace::EditorAsepriteWorkspace() {
	set_v_size_flags(SIZE_EXPAND_FILL);
	set_h_size_flags(SIZE_EXPAND_FILL);

	_create_checkerboard_texture();

	// --- Top Toolbar ---
	toolbar = memnew(HBoxContainer);
	add_child(toolbar);

	Label *lbl_name = memnew(Label);
	lbl_name->set_text(" Sprite Name: ");
	toolbar->add_child(lbl_name);

	sprite_name_input = memnew(LineEdit);
	sprite_name_input->set_text("sprite_01");
	sprite_name_input->set_custom_minimum_size(Vector2(100, 0));
	toolbar->add_child(sprite_name_input);

	toolbar->add_child(memnew(VSeparator));

	Label *lbl_dir = memnew(Label);
	lbl_dir->set_text(" Target Folder: ");
	toolbar->add_child(lbl_dir);

	export_dir_input = memnew(LineEdit);
	export_dir_input->set_text("res://assets/sprites/");
	export_dir_input->set_custom_minimum_size(Vector2(160, 0));
	toolbar->add_child(export_dir_input);

	btn_browse_dir = memnew(Button);
	btn_browse_dir->set_text(" Browse... ");
	toolbar->add_child(btn_browse_dir);
	btn_browse_dir->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_browse_dir_pressed));

	btn_open = memnew(Button);
	btn_open->set_text(" Open PNG... ");
	btn_open->set_tooltip_text("Open an existing PNG/WebP/BMP sprite from res:// [Ctrl+O]");
	toolbar->add_child(btn_open);
	btn_open->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_open_sprite_pressed));

	toolbar->add_child(memnew(VSeparator));

	Label *lbl_dim = memnew(Label);
	lbl_dim->set_text(" Size: ");
	toolbar->add_child(lbl_dim);

	canvas_w_spin = memnew(SpinBox);
	canvas_w_spin->set_min(8);
	canvas_w_spin->set_max(2048);
	canvas_w_spin->set_value(64);
	canvas_w_spin->set_step(8);
	toolbar->add_child(canvas_w_spin);

	Label *lbl_x = memnew(Label);
	lbl_x->set_text("x");
	toolbar->add_child(lbl_x);

	canvas_h_spin = memnew(SpinBox);
	canvas_h_spin->set_min(8);
	canvas_h_spin->set_max(2048);
	canvas_h_spin->set_value(64);
	canvas_h_spin->set_step(8);
	toolbar->add_child(canvas_h_spin);

	quick_size_selector = memnew(OptionButton);
	quick_size_selector->add_item("Custom Size", 0);
	quick_size_selector->add_item("16 x 16", 1);
	quick_size_selector->add_item("32 x 32", 2);
	quick_size_selector->add_item("48 x 48", 3);
	quick_size_selector->add_item("64 x 64", 4);
	quick_size_selector->add_item("128 x 128", 5);
	quick_size_selector->add_item("256 x 256", 6);
	quick_size_selector->select(4);
	toolbar->add_child(quick_size_selector);
	quick_size_selector->connect("item_selected", callable_mp(this, &EditorAsepriteWorkspace::_on_quick_size_selected));

	btn_resize = memnew(Button);
	btn_resize->set_text(" Scale Canvas ");
	btn_resize->set_tooltip_text("Resizes and scales existing artwork to new dimensions");
	toolbar->add_child(btn_resize);
	btn_resize->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_resize_pressed));

	btn_new = memnew(Button);
	btn_new->set_text(" New Blank ");
	btn_new->set_tooltip_text("Creates a new blank canvas with current dimensions");
	toolbar->add_child(btn_new);
	btn_new->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_new_canvas_pressed));

	toolbar->add_child(memnew(VSeparator));

	btn_undo = memnew(Button);
	btn_undo->set_text(" Undo ");
	toolbar->add_child(btn_undo);
	btn_undo->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_undo));

	btn_redo = memnew(Button);
	btn_redo->set_text(" Redo ");
	toolbar->add_child(btn_redo);
	btn_redo->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_redo));

	toolbar->add_child(memnew(VSeparator));

	btn_export = memnew(Button);
	btn_export->set_text(" Export PNG ");
	btn_export->set_tooltip_text("Export sprite to target directory [Ctrl+S / Ctrl+E]");
#ifdef TOOLS_ENABLED
	{
		Ref<StyleBoxFlat> exp_normal;
		exp_normal.instantiate();
		exp_normal->set_bg_color(PMDoTThemeTokens::accent_green());
		exp_normal->set_corner_radius_all(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
		exp_normal->set_content_margin_individual(10, 4, 10, 4);
		Ref<StyleBoxFlat> exp_hover = exp_normal->duplicate();
		exp_hover->set_bg_color(PMDoTThemeTokens::accent_green_hover());
		Ref<StyleBoxFlat> exp_pressed = exp_normal->duplicate();
		exp_pressed->set_bg_color(PMDoTThemeTokens::accent_green_pressed());
		btn_export->add_theme_style_override("normal", exp_normal);
		btn_export->add_theme_style_override("hover", exp_hover);
		btn_export->add_theme_style_override("pressed", exp_pressed);
		btn_export->add_theme_color_override("font_color", PMDoTThemeTokens::text_on_accent_hover());
		btn_export->add_theme_color_override("font_hover_color", PMDoTThemeTokens::text_on_accent_hover());
		btn_export->add_theme_color_override("font_pressed_color", PMDoTThemeTokens::text_white());
	}
#endif
	toolbar->add_child(btn_export);
	btn_export->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_export_pressed));

	toolbar->add_child(memnew(VSeparator));

	btn_zoom_out = memnew(Button);
	btn_zoom_out->set_text(" - ");
	toolbar->add_child(btn_zoom_out);
	btn_zoom_out->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_zoom_out));

	zoom_label = memnew(Label);
	zoom_label->set_text(" 8x ");
	toolbar->add_child(zoom_label);

	btn_zoom_in = memnew(Button);
	btn_zoom_in->set_text(" + ");
	toolbar->add_child(btn_zoom_in);
	btn_zoom_in->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_zoom_in));

	btn_zoom_reset = memnew(Button);
	btn_zoom_reset->set_text(" Reset ");
	toolbar->add_child(btn_zoom_reset);
	btn_zoom_reset->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_zoom_reset));

	toolbar->add_child(memnew(VSeparator));

	Label *lbl_preset = memnew(Label);
	lbl_preset->set_text(" Preset: ");
	toolbar->add_child(lbl_preset);

	preset_selector = memnew(OptionButton);
	Array presets = PMDoTPixelArtPresets::get_preset_names();
	for (int i = 0; i < presets.size(); ++i) {
		preset_selector->add_item(presets[i], i);
	}
	preset_selector->select(2);
	toolbar->add_child(preset_selector);
	preset_selector->connect("item_selected", callable_mp(this, &EditorAsepriteWorkspace::_on_preset_selected));

	// --- Pages / Frames Navigation Bar ---
	pages_bar = memnew(HBoxContainer);
	add_child(pages_bar);

	Label *lbl_pages = memnew(Label);
	lbl_pages->set_text(" Pages/Frames: ");
	pages_bar->add_child(lbl_pages);

	page_buttons_hb = memnew(HBoxContainer);
	pages_bar->add_child(page_buttons_hb);

	btn_add_page = memnew(Button);
	btn_add_page->set_text(" + ");
	btn_add_page->set_tooltip_text("Create new blank page/frame");
	pages_bar->add_child(btn_add_page);
	btn_add_page->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_add_page_pressed));

	btn_duplicate_page = memnew(Button);
	btn_duplicate_page->set_text(" Duplicate ");
	btn_duplicate_page->set_tooltip_text("Duplicate active page/frame");
	pages_bar->add_child(btn_duplicate_page);
	btn_duplicate_page->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_duplicate_page_pressed));

	btn_delete_page = memnew(Button);
	btn_delete_page->set_text(" Delete ");
	btn_delete_page->set_tooltip_text("Delete active page/frame");
	pages_bar->add_child(btn_delete_page);
	btn_delete_page->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_delete_page_pressed));

	// --- FPS AND PLAY ANIMATION ---
	animation_fps_line_edit = memnew(LineEdit);
	animation_fps_line_edit->set_placeholder("FPS");
	animation_fps_line_edit->set_custom_minimum_size(Vector2(100, 0));
	pages_bar->add_child(animation_fps_line_edit);

	btn_play_animation = memnew(Button);
	btn_play_animation->set_tooltip_text("Play the animation / see in canvas");
	btn_play_animation->set_icon(_load_svg_icon(AsepriteIcons::PLAY));
	pages_bar->add_child(btn_play_animation);
	btn_play_animation->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_play_animation_pressed));

	animation_status_label = memnew(Label);
	animation_status_label->set_text("");
	pages_bar->add_child(animation_status_label);

	// --- Main Workspace Body ---
	workspace_body = memnew(HBoxContainer);
	workspace_body->set_v_size_flags(SIZE_EXPAND_FILL);
	add_child(workspace_body);

	// --- Left Tools Panel ---
	tools_panel = memnew(VBoxContainer);
	tools_panel->set_custom_minimum_size(Vector2(110, 0));
	workspace_body->add_child(tools_panel);

	Label *lbl_tools = memnew(Label);
	lbl_tools->set_text("Tools");
	tools_panel->add_child(lbl_tools);

	btn_pencil = memnew(Button);
	btn_pencil->set_text("Pencil [P]");
	btn_pencil->set_icon(_load_svg_icon(AsepriteIcons::PENCIL));
	tools_panel->add_child(btn_pencil);
	btn_pencil->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_tool_selected).bind(TOOL_PENCIL));

	btn_eraser = memnew(Button);
	btn_eraser->set_text("Eraser [E]");
	btn_eraser->set_icon(_load_svg_icon(AsepriteIcons::ERASER));
	tools_panel->add_child(btn_eraser);
	btn_eraser->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_tool_selected).bind(TOOL_ERASER));

	btn_picker = memnew(Button);
	btn_picker->set_text("Picker [I]");
	btn_picker->set_icon(_load_svg_icon(AsepriteIcons::PIPETTE));
	tools_panel->add_child(btn_picker);
	btn_picker->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_tool_selected).bind(TOOL_PICKER));

	btn_fill = memnew(Button);
	btn_fill->set_text("Bucket [G]");
	btn_fill->set_icon(_load_svg_icon(AsepriteIcons::PAINT_BUCKET));
	tools_panel->add_child(btn_fill);
	btn_fill->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_tool_selected).bind(TOOL_FILL));

	tools_panel->add_child(memnew(HSeparator));

	Label *lbl_brush = memnew(Label);
	lbl_brush->set_text("Brush Size:");
	tools_panel->add_child(lbl_brush);

	brush_size_spin = memnew(SpinBox);
	brush_size_spin->set_min(1);
	brush_size_spin->set_max(16);
	brush_size_spin->set_value(1);
	tools_panel->add_child(brush_size_spin);

	tools_panel->add_child(memnew(HSeparator));

	btn_clear = memnew(Button);
	btn_clear->set_text("Clear Canvas");
	tools_panel->add_child(btn_clear);
	btn_clear->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_clear_pressed));

	// --- Center Canvas Viewport with Checkerboard Background ---
	ScrollContainer *scroll = memnew(ScrollContainer);
	scroll->set_h_size_flags(SIZE_EXPAND_FILL);
	scroll->set_v_size_flags(SIZE_EXPAND_FILL);
	workspace_body->add_child(scroll);

	canvas_center_container = memnew(CenterContainer);
	canvas_center_container->set_h_size_flags(SIZE_EXPAND_FILL);
	canvas_center_container->set_v_size_flags(SIZE_EXPAND_FILL);
	scroll->add_child(canvas_center_container);

	canvas_viewport_box = memnew(PanelContainer);
#ifdef TOOLS_ENABLED
	{
		Ref<StyleBoxFlat> vp_style;
		vp_style.instantiate();
		vp_style->set_bg_color(PMDoTThemeTokens::bg_base());
		vp_style->set_border_width_all(1);
		vp_style->set_border_color(PMDoTThemeTokens::border_hairline());
		vp_style->set_corner_radius_all(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
		vp_style->set_content_margin_all(4);
		canvas_viewport_box->add_theme_style_override("panel", vp_style);

		style_tool_active.instantiate();
		style_tool_active->set_bg_color(PMDoTThemeTokens::bg_selected());
		style_tool_active->set_border_width_all(1);
		style_tool_active->set_border_width(SIDE_LEFT, 3);
		style_tool_active->set_border_color(PMDoTThemeTokens::primary_purple());
		style_tool_active->set_corner_radius_all(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
		style_tool_active->set_content_margin_individual(8, 5, 8, 5);

		style_tool_inactive.instantiate();
		style_tool_inactive->set_bg_color(PMDoTThemeTokens::bg_card());
		style_tool_inactive->set_border_width_all(1);
		style_tool_inactive->set_border_color(PMDoTThemeTokens::border_hairline());
		style_tool_inactive->set_corner_radius_all(PMDoTThemeTokens::DEFAULT_CORNER_RADIUS);
		style_tool_inactive->set_content_margin_individual(8, 5, 8, 5);
	}
#endif
	canvas_center_container->add_child(canvas_viewport_box);

	canvas_bg_texture_rect = memnew(TextureRect);
	canvas_bg_texture_rect->set_texture(checkerboard_texture);
	canvas_bg_texture_rect->set_stretch_mode(TextureRect::STRETCH_TILE);
	canvas_bg_texture_rect->set_texture_filter(CanvasItem::TEXTURE_FILTER_NEAREST);
	canvas_viewport_box->add_child(canvas_bg_texture_rect);

	canvas_texture_rect = memnew(TextureRect);
	canvas_texture_rect->set_expand_mode(TextureRect::EXPAND_IGNORE_SIZE);
	canvas_texture_rect->set_stretch_mode(TextureRect::STRETCH_SCALE);
	canvas_texture_rect->set_texture_filter(CanvasItem::TEXTURE_FILTER_NEAREST);
	canvas_viewport_box->add_child(canvas_texture_rect);
	canvas_texture_rect->connect("gui_input", callable_mp(this, &EditorAsepriteWorkspace::_gui_input_canvas));

	// --- Right Palette Panel ---
	palette_panel = memnew(VBoxContainer);
	palette_panel->set_custom_minimum_size(Vector2(140, 0));
	workspace_body->add_child(palette_panel);

	Label *lbl_palette = memnew(Label);
	lbl_palette->set_text("Color Palette");
	palette_panel->add_child(lbl_palette);

	color_picker_btn = memnew(ColorPickerButton);
	color_picker_btn->set_pick_color(current_color);
	color_picker_btn->set_custom_minimum_size(Vector2(0, 30));
	palette_panel->add_child(color_picker_btn);
	color_picker_btn->connect("color_changed", callable_mp(this, &EditorAsepriteWorkspace::_on_color_changed));

	palette_panel->add_child(memnew(HSeparator));

	palette_grid = memnew(GridContainer);
	palette_grid->set_columns(4);
	palette_panel->add_child(palette_grid);

	_setup_palette();

	// --- Bottom Status Bar ---
	status_bar = memnew(HBoxContainer);
	add_child(status_bar);

	status_label = memnew(Label);
	status_label->set_text(" PMDoT Embedded Aseprite Ready ");
	status_bar->add_child(status_label);

	status_bar->add_child(memnew(VSeparator));

	cursor_pos_label = memnew(Label);
	cursor_pos_label->set_text("Cursor: (0, 0)");
	status_bar->add_child(cursor_pos_label);

	status_bar->add_child(memnew(VSeparator));

	canvas_size_label = memnew(Label);
	canvas_size_label->set_text("Canvas: 64x64");
	status_bar->add_child(canvas_size_label);

	initialize_workspace(64, 64);
	_update_tool_buttons();
	_update_process_mode();
}

EditorAsepriteWorkspace::~EditorAsepriteWorkspace() {}

void EditorAsepriteWorkspace::_bind_methods() {
	ClassDB::bind_method(D_METHOD("initialize_workspace", "width", "height"), &EditorAsepriteWorkspace::initialize_workspace);
	ClassDB::bind_method(D_METHOD("load_sprite_file", "res_path"), &EditorAsepriteWorkspace::load_sprite_file);
	ClassDB::bind_method(D_METHOD("update_canvas_texture"), &EditorAsepriteWorkspace::update_canvas_texture);
}

void EditorAsepriteWorkspace::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_VISIBILITY_CHANGED: {
			_update_process_mode();
		} break;
		case NOTIFICATION_PROCESS: {
			if (canvas_texture_dirty) {
				update_canvas_texture();
			}
			if (!is_animation || pages.size() <= 1 || frame_duration_ms <= 0.0) {
				return;
			}

			const double delta_ms = MIN(get_process_delta_time() * 1000.0, 250.0);
			time_accumulator += delta_ms;

			if (time_accumulator >= frame_duration_ms) {
				const int steps = static_cast<int>(time_accumulator / frame_duration_ms);
				time_accumulator = Math::fmod(time_accumulator, frame_duration_ms);

				animation_index = (animation_index + steps) % pages.size();
				_update_canvas_page(animation_index);
			}
		} break;
	}
}

void EditorAsepriteWorkspace::_update_process_mode() {
	set_process(is_visible_in_tree() && (is_animation || canvas_texture_dirty));
}

void EditorAsepriteWorkspace::_create_checkerboard_texture() {
	Ref<Image> checker_img = Image::create_empty(16, 16, false, Image::FORMAT_RGBA8);
#ifdef TOOLS_ENABLED
	const uint32_t col_a = PMDoTPixelSIMD::pack_rgba8(PMDoTThemeTokens::bg_surface());
	const uint32_t col_b = PMDoTPixelSIMD::pack_rgba8(PMDoTThemeTokens::bg_hover());
#else
	const uint32_t col_a = PMDoTPixelSIMD::pack_rgba8(Color::hex(0x101218FF));
	const uint32_t col_b = PMDoTPixelSIMD::pack_rgba8(Color::hex(0x171A23FF));
#endif
	uint32_t *pixels = reinterpret_cast<uint32_t *>(checker_img->ptrw());
	for (int y = 0; y < 16; ++y) {
		for (int x = 0; x < 16; ++x) {
			const bool is_a = ((x / 8) + (y / 8)) % 2 == 0;
			pixels[y * 16 + x] = is_a ? col_a : col_b;
		}
	}
	checkerboard_texture = ImageTexture::create_from_image(checker_img);
}

Ref<Texture2D> EditorAsepriteWorkspace::_load_svg_icon(const char *p_svg) {
	if (!p_svg) {
		return Ref<Texture2D>();
	}
	if (const Ref<Texture2D> *cached = icon_cache.getptr(static_cast<const void *>(p_svg))) {
		return *cached;
	}

	float scale = 1.0f;
#ifdef TOOLS_ENABLED
	scale = EDSCALE > 0.0f ? EDSCALE : 1.0f;
#endif

	Ref<Image> image;
	image.instantiate();

	Error err = image->load_svg_from_string(String::utf8(p_svg), scale);
	if (err != OK) {
		ERR_PRINT("Failed to parse embedded SVG");
		return Ref<Texture2D>();
	}

	Ref<Texture2D> tex = ImageTexture::create_from_image(image);
	if (tex.is_valid()) {
		icon_cache.insert(static_cast<const void *>(p_svg), tex);
	}
	return tex;
}

void EditorAsepriteWorkspace::_update_canvas_rect_size() {
	Vector2 sz = Vector2(canvas_width * zoom_level, canvas_height * zoom_level);
	if (canvas_bg_texture_rect) {
		canvas_bg_texture_rect->set_custom_minimum_size(sz);
	}
	if (canvas_texture_rect) {
		canvas_texture_rect->set_custom_minimum_size(sz);
	}
}

void EditorAsepriteWorkspace::_update_canvas_page(int p_index){
	current_page_index = p_index;
	canvas_image = pages[current_page_index];

	update_canvas_texture();
	_update_pages_ui();
}

void EditorAsepriteWorkspace::_setup_palette() {
	const Color colors[32] = {
		Color::hex(0x000000FF), Color::hex(0x1D2B53FF), Color::hex(0x7E2553FF), Color::hex(0x008751FF),
		Color::hex(0xAB5236FF), Color::hex(0x5F574FFF), Color::hex(0xC2C3C7FF), Color::hex(0xFFF1E8FF),
		Color::hex(0xFF004DFF), Color::hex(0xFFA300FF), Color::hex(0xFFEC27FF), Color::hex(0x00E436FF),
		Color::hex(0x29ADFFFF), Color::hex(0x83769CFF), Color::hex(0xFF77A8FF), Color::hex(0xFFCCAAFF),
		Color::hex(0x00E756FF), Color::hex(0xFFC700FF), Color::hex(0xFF6C6AFF), Color::hex(0x77AEFFFF),
		Color::hex(0x80FFDBFF), Color::hex(0x480CA8FF), Color::hex(0x7209B7FF), Color::hex(0xF72585FF),
		Color::hex(0x2B2D42FF), Color::hex(0xD8F3DCFF), Color::hex(0x118AB2FF), Color::hex(0x06D6A0FF),
		Color::hex(0xFFD166FF), Color::hex(0xEF476FFF), Color::hex(0x073B4CFF), Color::hex(0xF8F9FAFF)
	};

	for (int i = 0; i < 32; ++i) {
		Button *b = memnew(Button);
		b->set_custom_minimum_size(Vector2(28, 28));
		b->set_modulate(colors[i]);
		b->set_tooltip_text(vformat("#%s", colors[i].to_html(false)));
		palette_grid->add_child(b);
		b->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_on_palette_color_clicked).bind(colors[i]));
	}
}

void EditorAsepriteWorkspace::initialize_workspace(int p_width, int p_height) {
	if (is_animation) {
		is_animation = false;
		if (btn_play_animation) {
			btn_play_animation->set_icon(_load_svg_icon(AsepriteIcons::PLAY));
		}
		_update_process_mode();
	}

	canvas_width = CLAMP(p_width, 1, 8192);
	canvas_height = CLAMP(p_height, 1, 8192);

	pages.clear();
	Ref<Image> first_page = Image::create_empty(canvas_width, canvas_height, false, Image::FORMAT_RGBA8);
	first_page->fill(Color(0, 0, 0, 0));
	pages.push_back(first_page);
	current_page_index = 0;
	canvas_image = pages[0];

	if (!canvas_texture.is_valid()) {
		canvas_texture = ImageTexture::create_from_image(canvas_image);
	} else {
		canvas_texture->set_image(canvas_image);
	}
	if (canvas_texture_rect) {
		canvas_texture_rect->set_texture(canvas_texture);
	}

	_update_canvas_rect_size();
	_update_pages_ui();

	if (canvas_size_label) {
		canvas_size_label->set_text(vformat("Canvas: %dx%d", canvas_width, canvas_height));
	}
}

bool EditorAsepriteWorkspace::load_sprite_file(const String &p_res_path) {
	if (p_res_path.is_empty()) {
		return false;
	}

	Ref<Image> loaded_img;
	String disk_path = p_res_path;
	if (ProjectSettings::get_singleton() && p_res_path.begins_with("res://")) {
		disk_path = ProjectSettings::get_singleton()->globalize_path(p_res_path);
	}
	if (FileAccess::exists(disk_path)) {
		loaded_img = Image::load_from_file(disk_path);
	}
	if (loaded_img.is_null() || loaded_img->is_empty()) {
		Ref<Resource> res = ResourceLoader::load(p_res_path, "Texture2D");
		Ref<Texture2D> tex = res;
		if (tex.is_valid()) {
			Ref<Image> tex_img = tex->get_image();
			if (tex_img.is_valid()) {
				loaded_img = tex_img->duplicate();
			}
		}
	}

	if (loaded_img.is_null() || loaded_img->is_empty()) {
		if (status_label) {
			status_label->set_text("Failed to load: " + p_res_path);
		}
		return false;
	}

	if (loaded_img->is_compressed()) {
		loaded_img->decompress();
	}
	if (loaded_img->get_format() != Image::FORMAT_RGBA8) {
		loaded_img->convert(Image::FORMAT_RGBA8);
	}

	if (is_animation) {
		is_animation = false;
		if (btn_play_animation) {
			btn_play_animation->set_icon(_load_svg_icon(AsepriteIcons::PLAY));
		}
	}

	if (!pages.is_empty()) {
		_save_undo_state(true);
	}

	canvas_width = loaded_img->get_width();
	canvas_height = loaded_img->get_height();

	pages.clear();
	pages.push_back(loaded_img);
	current_page_index = 0;
	canvas_image = pages[0];

	if (sprite_name_input) {
		sprite_name_input->set_text(p_res_path.get_file().get_basename());
	}
	if (export_dir_input) {
		String base_dir = p_res_path.get_base_dir();
		if (!base_dir.ends_with("/")) {
			base_dir += "/";
		}
		export_dir_input->set_text(base_dir);
	}

	zoom_level = CLAMP(384.0f / MAX(canvas_width, canvas_height), 1.0f, 16.0f);
	if (zoom_label) {
		if (Math::is_equal_approx(zoom_level, Math::round(zoom_level))) {
			zoom_label->set_text(vformat(" %.0fx ", zoom_level));
		} else {
			zoom_label->set_text(vformat(" %.1fx ", zoom_level));
		}
	}

	if (canvas_w_spin) {
		canvas_w_spin->set_value(canvas_width);
	}
	if (canvas_h_spin) {
		canvas_h_spin->set_value(canvas_height);
	}
	if (canvas_size_label) {
		canvas_size_label->set_text(vformat("Canvas: %dx%d", canvas_width, canvas_height));
	}

	if (!canvas_texture.is_valid()) {
		canvas_texture = ImageTexture::create_from_image(canvas_image);
	} else {
		canvas_texture->set_image(canvas_image);
	}
	if (canvas_texture_rect) {
		canvas_texture_rect->set_texture(canvas_texture);
	}
	canvas_texture_dirty = false;

	_update_canvas_rect_size();
	_update_pages_ui();
	_update_process_mode();

	if (status_label) {
		status_label->set_text("Loaded: " + p_res_path);
	}
	return true;
}

void EditorAsepriteWorkspace::request_canvas_texture_update() {
	canvas_texture_dirty = true;
	_update_process_mode();
}

void EditorAsepriteWorkspace::update_canvas_texture() {
	if (canvas_image.is_valid() && canvas_texture.is_valid()) {
		if (canvas_texture->get_width() != canvas_image->get_width() ||
				canvas_texture->get_height() != canvas_image->get_height() ||
				canvas_texture->get_format() != canvas_image->get_format()) {
			canvas_texture->set_image(canvas_image);
		} else {
			canvas_texture->update(canvas_image);
		}
	}
	canvas_texture_dirty = false;
	_update_process_mode();
}

int64_t EditorAsepriteWorkspace::_compute_undo_bytes() const {
	HashSet<const Image *> seen;
	int64_t total_bytes = 0;
	auto accumulate_stack = [&seen, &total_bytes](const Vector<WorkspaceUndoState> &p_stack) {
		for (int s = 0; s < p_stack.size(); ++s) {
			const Vector<Ref<Image>> &backup = p_stack[s].pages_backup;
			for (int i = 0; i < backup.size(); ++i) {
				const Ref<Image> &img = backup[i];
				if (img.is_valid() && !seen.has(img.ptr())) {
					seen.insert(img.ptr());
					total_bytes += (int64_t)img->get_width() * (int64_t)img->get_height() * 4LL;
				}
			}
		}
	};
	accumulate_stack(undo_stack);
	accumulate_stack(redo_stack);
	return total_bytes;
}

void EditorAsepriteWorkspace::_enforce_undo_budget() {
	while (undo_stack.size() > MAX_UNDO_STEPS) {
		undo_stack.remove_at(0);
	}
	while (redo_stack.size() > MAX_UNDO_STEPS) {
		redo_stack.remove_at(0);
	}
	while (_compute_undo_bytes() > MAX_UNDO_BYTES) {
		if (undo_stack.size() > MIN_UNDO_STEPS) {
			undo_stack.remove_at(0);
		} else if (!redo_stack.is_empty()) {
			redo_stack.remove_at(0);
		} else {
			break;
		}
	}
}

void EditorAsepriteWorkspace::_save_undo_state(bool p_all_pages) {
	WorkspaceUndoState state;
	state.width = canvas_width;
	state.height = canvas_height;
	state.page_index = current_page_index;
	for (int i = 0; i < pages.size(); ++i) {
		if (pages[i].is_valid()) {
			state.pages_backup.push_back(pages[i]);
		}
	}
	undo_stack.push_back(state);
	redo_stack.clear();

	// Copy-On-Write: detach only the page(s) about to be mutated while snapshots keep original Refs intact.
	if (p_all_pages) {
		for (int i = 0; i < pages.size(); ++i) {
			if (pages[i].is_valid()) {
				pages.write[i] = pages[i]->duplicate();
			}
		}
	} else if (current_page_index >= 0 && current_page_index < pages.size() && pages[current_page_index].is_valid()) {
		pages.write[current_page_index] = pages[current_page_index]->duplicate();
	}

	if (current_page_index >= 0 && current_page_index < pages.size()) {
		canvas_image = pages[current_page_index];
	}

	_enforce_undo_budget();
}

void EditorAsepriteWorkspace::_undo() {
	if (undo_stack.is_empty()) {
		if (status_label) status_label->set_text(" Nothing to Undo ");
		return;
	}

	WorkspaceUndoState curr;
	curr.width = canvas_width;
	curr.height = canvas_height;
	curr.page_index = current_page_index;
	for (int i = 0; i < pages.size(); ++i) {
		if (pages[i].is_valid()) {
			curr.pages_backup.push_back(pages[i]);
		}
	}
	redo_stack.push_back(curr);

	WorkspaceUndoState prev = undo_stack[undo_stack.size() - 1];
	undo_stack.remove_at(undo_stack.size() - 1);
	_enforce_undo_budget();

	canvas_width = prev.width;
	canvas_height = prev.height;
	pages = prev.pages_backup;
	if (pages.is_empty()) {
		Ref<Image> blank = Image::create_empty(canvas_width, canvas_height, false, Image::FORMAT_RGBA8);
		blank->fill(Color(0, 0, 0, 0));
		pages.push_back(blank);
	}
	current_page_index = CLAMP(prev.page_index, 0, (int)pages.size() - 1);
	canvas_image = pages[current_page_index];

	if (canvas_w_spin) canvas_w_spin->set_value(canvas_width);
	if (canvas_h_spin) canvas_h_spin->set_value(canvas_height);
	if (canvas_size_label) canvas_size_label->set_text(vformat("Canvas: %dx%d", canvas_width, canvas_height));

	_update_canvas_rect_size();
	update_canvas_texture();
	_update_pages_ui();
	if (status_label) status_label->set_text(" Undo ");
}

void EditorAsepriteWorkspace::_redo() {
	if (redo_stack.is_empty()) {
		if (status_label) status_label->set_text(" Nothing to Redo ");
		return;
	}

	WorkspaceUndoState curr;
	curr.width = canvas_width;
	curr.height = canvas_height;
	curr.page_index = current_page_index;
	for (int i = 0; i < pages.size(); ++i) {
		if (pages[i].is_valid()) {
			curr.pages_backup.push_back(pages[i]);
		}
	}
	undo_stack.push_back(curr);
	_enforce_undo_budget();

	WorkspaceUndoState next = redo_stack[redo_stack.size() - 1];
	redo_stack.remove_at(redo_stack.size() - 1);

	canvas_width = next.width;
	canvas_height = next.height;
	pages = next.pages_backup;
	if (pages.is_empty()) {
		Ref<Image> blank = Image::create_empty(canvas_width, canvas_height, false, Image::FORMAT_RGBA8);
		blank->fill(Color(0, 0, 0, 0));
		pages.push_back(blank);
	}
	current_page_index = CLAMP(next.page_index, 0, (int)pages.size() - 1);
	canvas_image = pages[current_page_index];

	if (canvas_w_spin) canvas_w_spin->set_value(canvas_width);
	if (canvas_h_spin) canvas_h_spin->set_value(canvas_height);
	if (canvas_size_label) canvas_size_label->set_text(vformat("Canvas: %dx%d", canvas_width, canvas_height));

	_update_canvas_rect_size();
	update_canvas_texture();
	_update_pages_ui();
	if (status_label) status_label->set_text(" Redo ");
}

void EditorAsepriteWorkspace::unhandled_key_input(const Ref<InputEvent> &p_event) {
	if (!is_visible_in_tree()) {
		return;
	}
	Ref<InputEventKey> k = p_event;
	if (k.is_valid() && k->is_pressed() && !k->is_echo()) {
		if (k->is_command_or_control_pressed()) {
			if (k->get_keycode() == Key::Z) {
				if (k->is_shift_pressed()) {
					_redo();
				} else {
					_undo();
				}
				if (Viewport *vp = get_viewport()) {
					vp->set_input_as_handled();
				}
				return;
			} else if (k->get_keycode() == Key::Y) {
				_redo();
				if (Viewport *vp = get_viewport()) {
					vp->set_input_as_handled();
				}
				return;
			} else if (k->get_keycode() == Key::O) {
				_on_open_sprite_pressed();
				if (Viewport *vp = get_viewport()) {
					vp->set_input_as_handled();
				}
				return;
			} else if (k->get_keycode() == Key::S || k->get_keycode() == Key::E) {
				_on_export_pressed();
				if (Viewport *vp = get_viewport()) {
					vp->set_input_as_handled();
				}
				return;
			}
		} else if (!k->is_alt_pressed()) {
			if (k->get_keycode() == Key::P) {
				_on_tool_selected(TOOL_PENCIL);
			} else if (k->get_keycode() == Key::E) {
				_on_tool_selected(TOOL_ERASER);
			} else if (k->get_keycode() == Key::I) {
				_on_tool_selected(TOOL_PICKER);
			} else if (k->get_keycode() == Key::G) {
				_on_tool_selected(TOOL_FILL);
			}
		}
	}
}

void EditorAsepriteWorkspace::_gui_input_canvas(const Ref<InputEvent> &p_event) {
	Ref<InputEventMouseButton> mb = p_event;
	Ref<InputEventMouseMotion> mm = p_event;

	if (mb.is_valid()){
		if(mb->get_button_index() == MouseButton::LEFT){
			if(is_animation == true) return;
			if (mb->is_pressed()) {
				if (current_tool != TOOL_PICKER) {
					_save_undo_state();
				}
				is_drawing = (current_tool == TOOL_PENCIL || current_tool == TOOL_ERASER);
				Vector2 local_pos = canvas_texture_rect->get_local_mouse_position();
				int px = Math::floor(local_pos.x / zoom_level);
				int py = Math::floor(local_pos.y / zoom_level);
				px = CLAMP(px, 0, canvas_width - 1);
				py = CLAMP(py, 0, canvas_height - 1);

				_apply_tool_at(px, py);
				last_mouse_px = Vector2i(px, py);
				if (current_tool != TOOL_PICKER) {
					request_canvas_texture_update();
				}
			} else {
				is_drawing = false;
				last_mouse_px = Vector2i(-1, -1);
			}
			return;
		}

		if(mb->is_pressed()){
			if (mb->get_button_index() == MouseButton::WHEEL_UP) {
				_on_zoom_in();
			} else if (mb->get_button_index() == MouseButton::WHEEL_DOWN) {
				_on_zoom_out();
			}
		}

		return;
	}

	if (mm.is_valid()) {
		Vector2 local_pos = canvas_texture_rect->get_local_mouse_position();
		int px = Math::floor(local_pos.x / zoom_level);
		int py = Math::floor(local_pos.y / zoom_level);

		if (px >= 0 && px < canvas_width && py >= 0 && py < canvas_height) {
			cursor_pos_label->set_text(vformat("Cursor: (%d, %d)", px, py));
		}

		if (is_drawing && mm->get_button_mask().has_flag(MouseButtonMask::LEFT)) {
			px = CLAMP(px, 0, canvas_width - 1);
			py = CLAMP(py, 0, canvas_height - 1);

			if (last_mouse_px.x >= 0 && last_mouse_px.y >= 0) {
				_draw_line_brush(last_mouse_px.x, last_mouse_px.y, px, py, current_color);
			} else {
				_apply_tool_at(px, py);
			}
			last_mouse_px = Vector2i(px, py);
			request_canvas_texture_update();
		}
	}
}

void EditorAsepriteWorkspace::_apply_tool_at(int p_x, int p_y) {
	if (p_x < 0 || p_x >= canvas_width || p_y < 0 || p_y >= canvas_height) return;

	if (current_tool == TOOL_PENCIL) {
		_draw_brush_at(p_x, p_y, current_color);
	} else if (current_tool == TOOL_ERASER) {
		_draw_brush_at(p_x, p_y, Color(0, 0, 0, 0));
	} else if (current_tool == TOOL_PICKER) {
		current_color = canvas_image->get_pixel(p_x, p_y);
		color_picker_btn->set_pick_color(current_color);
	} else if (current_tool == TOOL_FILL) {
		Color target = canvas_image->get_pixel(p_x, p_y);
		_flood_fill(p_x, p_y, target, current_color);
	}
}

void EditorAsepriteWorkspace::_draw_line_brush(int p_x0, int p_y0, int p_x1, int p_y1, Color p_color) {
	int dx = Math::abs(p_x1 - p_x0);
	int dy = Math::abs(p_y1 - p_y0);
	int sx = (p_x0 < p_x1) ? 1 : -1;
	int sy = (p_y0 < p_y1) ? 1 : -1;
	int err = dx - dy;

	int x = p_x0;
	int y = p_y0;

	while (true) {
		_apply_tool_at(x, y);
		if (x == p_x1 && y == p_y1) break;
		int e2 = 2 * err;
		if (e2 > -dy) {
			err -= dy;
			x += sx;
		}
		if (e2 < dx) {
			err += dx;
			y += sy;
		}
	}
}

void EditorAsepriteWorkspace::_draw_brush_at(int p_x, int p_y, Color p_color) {
	if (!canvas_image.is_valid()) {
		return;
	}

	const int img_w = canvas_image->get_width();
	const int img_h = canvas_image->get_height();
	const int size = MAX(1, (int)brush_size_spin->get_value());
	if (canvas_image->get_format() == Image::FORMAT_RGBA8) {
		uint32_t *pixels = reinterpret_cast<uint32_t *>(canvas_image->ptrw());
		const uint32_t rgba = PMDoTPixelSIMD::pack_rgba8(p_color);
		// Preserve top-left anchor behavior for even/odd sizes by centering on p_x + size/2.
		PMDoTPixelSIMD::draw_brush_rect_rgba8(pixels, img_w, img_h, p_x + size / 2, p_y + size / 2, size, rgba);
		return;
	}

	for (int dx = 0; dx < size; ++dx) {
		for (int dy = 0; dy < size; ++dy) {
			const int target_x = p_x + dx;
			const int target_y = p_y + dy;
			if (target_x >= 0 && target_x < img_w && target_y >= 0 && target_y < img_h) {
				canvas_image->set_pixel(target_x, target_y, p_color);
			}
		}
	}
}

void EditorAsepriteWorkspace::_flood_fill(int p_x, int p_y, Color p_target, Color p_replacement) {
	if (!canvas_image.is_valid()) {
		return;
	}
	if (canvas_image->get_format() == Image::FORMAT_RGBA8) {
		uint32_t *pixels = reinterpret_cast<uint32_t *>(canvas_image->ptrw());
		const uint32_t target_rgba = PMDoTPixelSIMD::pack_rgba8(p_target);
		const uint32_t repl_rgba = PMDoTPixelSIMD::pack_rgba8(p_replacement);
		PMDoTPixelSIMD::flood_fill_scanline_rgba8(pixels, canvas_image->get_width(), canvas_image->get_height(), p_x, p_y, target_rgba, repl_rgba);
	}
}

void EditorAsepriteWorkspace::_update_tool_buttons() {
	auto apply_tool_style = [this](Button *p_btn, bool p_active) {
		if (!p_btn) {
			return;
		}
		p_btn->set_flat(false);
		if (style_tool_active.is_valid() && style_tool_inactive.is_valid()) {
			p_btn->add_theme_style_override("normal", p_active ? style_tool_active : style_tool_inactive);
#ifdef TOOLS_ENABLED
			p_btn->add_theme_color_override("font_color", p_active ? PMDoTThemeTokens::primary_purple_light() : PMDoTThemeTokens::text_secondary());
#endif
		}
	};

	apply_tool_style(btn_pencil, current_tool == TOOL_PENCIL);
	apply_tool_style(btn_eraser, current_tool == TOOL_ERASER);
	apply_tool_style(btn_picker, current_tool == TOOL_PICKER);
	apply_tool_style(btn_fill, current_tool == TOOL_FILL);
}

void EditorAsepriteWorkspace::_on_tool_selected(int p_tool_id) {
	current_tool = (ToolType)p_tool_id;
	_update_tool_buttons();
}

void EditorAsepriteWorkspace::_on_preset_selected(int p_index) {
	PMDoTPixelArtPresets::apply_preset((PMDoTPixelArtPresets::PresetResolution)p_index);
	if (status_label) status_label->set_text(" PMDoT Preset Applied ");
}

void EditorAsepriteWorkspace::_on_quick_size_selected(int p_index) {
	switch (p_index) {
		case 1: canvas_w_spin->set_value(16); canvas_h_spin->set_value(16); break;
		case 2: canvas_w_spin->set_value(32); canvas_h_spin->set_value(32); break;
		case 3: canvas_w_spin->set_value(48); canvas_h_spin->set_value(48); break;
		case 4: canvas_w_spin->set_value(64); canvas_h_spin->set_value(64); break;
		case 5: canvas_w_spin->set_value(128); canvas_h_spin->set_value(128); break;
		case 6: canvas_w_spin->set_value(256); canvas_h_spin->set_value(256); break;
		default: break;
	}
}

void EditorAsepriteWorkspace::_on_play_animation_pressed(){
	if(is_animation){
		is_animation = false;
		btn_play_animation->set_icon(_load_svg_icon(AsepriteIcons::PLAY));
		_update_process_mode();
		return;
	}

	String fps_text = animation_fps_line_edit->get_text();

	if(!fps_text.is_valid_int() || fps_text.to_int() <= 0){
		animation_status_label->set_text("Invalid FPS. Enter a positive integer.");
		return;
	}

	if(pages.size() == 1){
		animation_status_label->set_text("No frames available.");
		return;
	}

	int fps = fps_text.to_int();
	frame_duration_ms = 1000.0 / fps;
	is_animation = true;
	is_drawing = false;
	animation_status_label->set_text("");
	btn_play_animation->set_icon(_load_svg_icon(AsepriteIcons::STOP));
	_update_process_mode();
}

void EditorAsepriteWorkspace::_on_add_page_pressed() {
	_save_undo_state();

	Ref<Image> new_page = Image::create_empty(canvas_width, canvas_height, false, Image::FORMAT_RGBA8);
	new_page->fill(Color(0, 0, 0, 0));
	pages.push_back(new_page);

	current_page_index = pages.size() - 1;
	canvas_image = pages[current_page_index];

	update_canvas_texture();
	_update_pages_ui();
	if (status_label) status_label->set_text(vformat(" Created Page %d ", current_page_index + 1));
}

void EditorAsepriteWorkspace::_on_duplicate_page_pressed() {
	if (!canvas_image.is_valid()) return;
	_save_undo_state();

	Ref<Image> dup_page = canvas_image->duplicate();
	pages.push_back(dup_page);

	current_page_index = pages.size() - 1;
	canvas_image = pages[current_page_index];

	update_canvas_texture();
	_update_pages_ui();
	if (status_label) status_label->set_text(vformat(" Duplicated Page %d ", current_page_index + 1));
}

void EditorAsepriteWorkspace::_on_delete_page_pressed() {
	if (pages.size() <= 1) {
		if (status_label) status_label->set_text(" Cannot delete sole remaining page ");
		return;
	}

	_save_undo_state();
	pages.remove_at(current_page_index);
	if (current_page_index >= pages.size()) {
		current_page_index = pages.size() - 1;
	}
	canvas_image = pages[current_page_index];

	update_canvas_texture();
	_update_pages_ui();
	if (status_label) status_label->set_text(vformat(" Page deleted (Active: %d) ", current_page_index + 1));
}

void EditorAsepriteWorkspace::_select_page(int p_index) {
	if (p_index >= 0 && p_index < pages.size()) {
		current_page_index = p_index;
		canvas_image = pages[current_page_index];
		update_canvas_texture();
		_update_pages_ui();
	}
}

void EditorAsepriteWorkspace::_update_pages_ui() {
	if (!page_buttons_hb) return;

	// Fast path: reuse existing page buttons in-place (eliminates 24-60 FPS UI allocation churn during playback).
	if (page_buttons_hb->get_child_count() == pages.size()) {
		for (int i = 0; i < pages.size(); ++i) {
			Button *pb = Object::cast_to<Button>(page_buttons_hb->get_child(i));
			if (pb) {
				pb->set_flat(i != current_page_index);
			}
		}
		return;
	}

	while (page_buttons_hb->get_child_count() > 0) {
		Node *child = page_buttons_hb->get_child(0);
		page_buttons_hb->remove_child(child);
		child->queue_free();
	}

	for (int i = 0; i < pages.size(); ++i) {
		Button *pb = memnew(Button);
		pb->set_text(vformat(" Page %d ", i + 1));
		pb->set_flat(i != current_page_index);
		page_buttons_hb->add_child(pb);
		pb->connect("pressed", callable_mp(this, &EditorAsepriteWorkspace::_select_page).bind(i));
	}
}

void EditorAsepriteWorkspace::_on_browse_dir_pressed() {
#ifdef TOOLS_ENABLED
	if (!export_file_dialog) {
		export_file_dialog = memnew(EditorFileDialog);
		export_file_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_DIR);
		export_file_dialog->set_access(EditorFileDialog::ACCESS_RESOURCES);
		export_file_dialog->connect("dir_selected", callable_mp(this, &EditorAsepriteWorkspace::_on_export_dir_selected));
		add_child(export_file_dialog);
	}
	export_file_dialog->popup_file_dialog();
#endif
}

void EditorAsepriteWorkspace::_on_export_dir_selected(const String &p_dir) {
	if (export_dir_input) {
		String formatted = p_dir;
		if (!formatted.ends_with("/")) {
			formatted += "/";
		}
		export_dir_input->set_text(formatted);
	}
}

void EditorAsepriteWorkspace::_on_open_sprite_pressed() {
#ifdef TOOLS_ENABLED
	if (!open_file_dialog) {
		open_file_dialog = memnew(EditorFileDialog);
		open_file_dialog->set_file_mode(EditorFileDialog::FILE_MODE_OPEN_FILE);
		open_file_dialog->set_access(EditorFileDialog::ACCESS_RESOURCES);
		open_file_dialog->add_filter("*.png, *.webp, *.bmp", "Sprite Images");
		open_file_dialog->set_current_dir("res://");
		open_file_dialog->connect("file_selected", callable_mp(this, &EditorAsepriteWorkspace::_on_open_sprite_selected));
		add_child(open_file_dialog);
	}
	open_file_dialog->popup_file_dialog();
#endif
}

void EditorAsepriteWorkspace::_on_open_sprite_selected(const String &p_path) {
	load_sprite_file(p_path);
}

void EditorAsepriteWorkspace::_resize_canvas(int p_new_width, int p_new_height, bool p_scale) {
	if (p_new_width <= 0 || p_new_height <= 0) return;
	_save_undo_state(true);

	canvas_width = p_new_width;
	canvas_height = p_new_height;

	for (int i = 0; i < pages.size(); ++i) {
		if (pages[i].is_valid()) {
			if (p_scale) {
				pages.write[i]->resize(canvas_width, canvas_height, Image::INTERPOLATE_NEAREST);
			} else {
				Ref<Image> new_img = Image::create_empty(canvas_width, canvas_height, false, Image::FORMAT_RGBA8);
				new_img->fill(Color(0, 0, 0, 0));
				new_img->blit_rect(pages[i], Rect2i(0, 0, MIN(pages[i]->get_width(), canvas_width), MIN(pages[i]->get_height(), canvas_height)), Vector2i(0, 0));
				pages.write[i] = new_img;
			}
		}
	}

	if (current_page_index >= 0 && current_page_index < pages.size()) {
		canvas_image = pages[current_page_index];
	}

	if (canvas_w_spin) canvas_w_spin->set_value(canvas_width);
	if (canvas_h_spin) canvas_h_spin->set_value(canvas_height);
	if (canvas_size_label) canvas_size_label->set_text(vformat("Canvas: %dx%d", canvas_width, canvas_height));

	_update_canvas_rect_size();
	update_canvas_texture();
	if (status_label) status_label->set_text(vformat(" Canvas Resized (%dx%d, Ctrl+Z to Undo) ", canvas_width, canvas_height));
}

void EditorAsepriteWorkspace::_on_resize_pressed() {
	int w = (int)canvas_w_spin->get_value();
	int h = (int)canvas_h_spin->get_value();
	_resize_canvas(w, h, true);
}

void EditorAsepriteWorkspace::_on_new_canvas_pressed() {
	int w = (int)canvas_w_spin->get_value();
	int h = (int)canvas_h_spin->get_value();
	_save_undo_state(true);
	initialize_workspace(w, h);
	if (status_label) status_label->set_text(vformat(" New Canvas Created (%dx%d) ", w, h));
}

void EditorAsepriteWorkspace::_on_export_pressed() {
	if (!canvas_image.is_valid()) return;

	String sname = sprite_name_input->get_text().strip_edges();
	if (sname.is_empty()) sname = "sprite_01";
	if (sname.ends_with(".png")) sname = sname.left(sname.length() - 4);

	String dir_path = export_dir_input ? export_dir_input->get_text().strip_edges() : "res://assets/sprites/";
	if (!dir_path.ends_with("/")) dir_path += "/";

	String base_dir = dir_path.replace("res://", "");
	Ref<DirAccess> da = DirAccess::open("res://");
	if (da.is_valid()) {
		da->make_dir_recursive(base_dir);
	}

	String main_export_path = dir_path + sname + ".png";
	Error err = canvas_image->save_png(main_export_path);

	if (err == OK && pages.size() > 1) {
		for (int i = 0; i < pages.size(); ++i) {
			if (pages[i].is_valid()) {
				String page_path = dir_path + sname + vformat("_page_%d.png", i + 1);
				Error page_err = pages[i]->save_png(page_path);
				if (page_err != OK) {
					err = page_err;
				}
			}
		}
	}

	if (err == OK) {
		if (status_label) status_label->set_text(vformat(" Exported (%d pages) to %s ", pages.size(), main_export_path));
#ifdef TOOLS_ENABLED
		if (EditorFileSystem::get_singleton()) {
			EditorFileSystem::get_singleton()->update_file(main_export_path);
			if (pages.size() > 1) {
				for (int i = 0; i < pages.size(); ++i) {
					if (pages[i].is_valid()) {
						String page_path = dir_path + sname + vformat("_page_%d.png", i + 1);
						EditorFileSystem::get_singleton()->update_file(page_path);
					}
				}
			}
			EditorFileSystem::get_singleton()->scan_changes();
		}
#endif
		print_line(vformat("[HOT-RELOAD] Sprite exported and synced: %s", main_export_path));
	} else {
		if (status_label) status_label->set_text(vformat(" Failed to export PNG (Error: %d) ", (int)err));
	}
}

void EditorAsepriteWorkspace::_on_clear_pressed() {
	if (canvas_image.is_valid()) {
		_save_undo_state();
		canvas_image->fill(Color(0, 0, 0, 0));
		update_canvas_texture();
		if (status_label) status_label->set_text(" Canvas Cleared ");
	}
}

void EditorAsepriteWorkspace::_on_color_changed(const Color &p_color) {
	current_color = p_color;
}

void EditorAsepriteWorkspace::_on_palette_color_clicked(const Color &p_color) {
	current_color = p_color;
	color_picker_btn->set_pick_color(current_color);
}

void EditorAsepriteWorkspace::_on_zoom_in() {
	if (zoom_level < 32.0f) {
		zoom_level *= 2.0f;
		zoom_label->set_text(vformat(" %.0fx ", zoom_level));
		_update_canvas_rect_size();
	}
}

void EditorAsepriteWorkspace::_on_zoom_out() {
	if (zoom_level > 1.0f) {
		zoom_level /= 2.0f;
		zoom_label->set_text(vformat(" %.0fx ", zoom_level));
		_update_canvas_rect_size();
	}
}

void EditorAsepriteWorkspace::_on_zoom_reset() {
	zoom_level = 8.0f;
	zoom_label->set_text(" 8x ");
	_update_canvas_rect_size();
}

#ifdef TOOLS_ENABLED
void AsepriteEditorPlugin::make_visible(bool p_visible) {
	if (aseprite_workspace) {
		if (p_visible) {
			aseprite_workspace->show();
		} else {
			aseprite_workspace->hide();
		}
	}
}

AsepriteEditorPlugin::AsepriteEditorPlugin() {
	if (!EditorNode::get_singleton() || !EditorNode::get_singleton()->get_main_screen_control()) {
		return;
	}
	aseprite_workspace = memnew(EditorAsepriteWorkspace);
	aseprite_workspace->set_v_size_flags(Control::SIZE_EXPAND_FILL);
	EditorNode::get_singleton()->get_main_screen_control()->add_child(aseprite_workspace);
	aseprite_workspace->set_anchors_and_offsets_preset(Control::PRESET_FULL_RECT);
	aseprite_workspace->hide();
}

AsepriteEditorPlugin::~AsepriteEditorPlugin() {
}
#endif
