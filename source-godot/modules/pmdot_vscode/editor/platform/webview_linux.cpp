#ifdef LINUXBSD_ENABLED
#include "webview_linux.h"

#include "cef_client.h"

#include "core/input/input_event.h"
#include "core/io/dir_access.h"
#include "core/os/os.h"

#include "scene/gui/texture_rect.h"
#include "scene/resources/image_texture.h"

#include <cstring>
#include <vector>

static String _resolve_monaco_directory() {
	String exe_dir = OS::get_singleton()->get_executable_path().get_base_dir();
	String packaged = exe_dir.path_join("pmdot_vscode_ide");
	if (DirAccess::exists(packaged)) {
		return packaged;
	}
	String dev_path = exe_dir.get_base_dir().path_join("modules/pmdot_vscode/thirdparty/monaco-editor");
	if (DirAccess::exists(dev_path)) {
		return dev_path;
	}
	String cwd_path = OS::get_singleton()->get_resource_dir().path_join("../source-godot/modules/pmdot_vscode/thirdparty/monaco-editor");
	if (DirAccess::exists(cwd_path)) {
		return cwd_path;
	}
	return dev_path;
}

WebViewLinux::WebViewLinux() {
	client = new PMDOTCefClient();
	client->AddRef();

	set_mouse_filter(MOUSE_FILTER_STOP);
	set_focus_mode(FOCUS_ALL);
	set_expand_mode(EXPAND_IGNORE_SIZE);
	set_stretch_mode(STRETCH_SCALE);
}

WebViewLinux::~WebViewLinux() {
	shutdown();
	if (client) {
		client->Release();
		client = nullptr;
	}
}

bool WebViewLinux::initialize(int64_t p_native_window_handle, const Rect2i &p_bounds) {
	set_position(Vector2(p_bounds.position));
	set_size(Vector2(p_bounds.size));

	if (!PMDOTCefClient::is_cef_client_initialized()) {
		if (!PMDOTCefClient::initialize_cef()) {
			return false;
		}
	}

	return client->create_browser(p_bounds.size.x, p_bounds.size.y, "https://www.google.com");
}

void WebViewLinux::_update_texture() {
	std::vector<uint8_t> frame;
	int w = 0;
	int h = 0;
	if (!client->take_frame(frame, w, h)) {
		return;
	}

	Vector<uint8_t> data;
	data.resize((int)frame.size());
	memcpy(data.ptrw(), frame.data(), frame.size());

	Ref<Image> img = Image::create_from_data(w, h, false, Image::FORMAT_RGBA8, data);
	if (texture.is_null() || texture->get_width() != w || texture->get_height() != h) {
		texture = ImageTexture::create_from_image(img);
		set_texture(texture);
	} else {
		texture->update(img);
	}
}

void WebViewLinux::_notification(int p_what) {
	switch (p_what) {
		case NOTIFICATION_READY: {
			set_process(true);
		} break;

		case NOTIFICATION_PROCESS: {
			if (!client) {
				break;
			}

			PMDOTCefClient::cef_do_work();
			if (!ready && client->is_browser_saved()) {
				ready = true;
			}
			if (ready) {
				_update_texture();
			}
		} break;

		case NOTIFICATION_MOUSE_EXIT: {
			if (ready) {
				Vector2 pos = get_local_mouse_position();
				client->send_mouse_move(pos.x, pos.y, true, 0);
			}
		} break;

		case NOTIFICATION_FOCUS_ENTER: {
			if (ready) {
				client->set_focus();
			}
		} break;

		default:
			break;
	}
}

void WebViewLinux::_gui_input(const Ref<InputEvent> &p_event) {
	if (!ready || !client) {
		return;
	}

	int mods = 0;

	Ref<InputEventWithModifiers> with_mods = p_event;
	if (with_mods.is_valid()) {
		if (with_mods->is_shift_pressed()) {
			mods |= EVENTFLAG_SHIFT_DOWN;
		}
		if (with_mods->is_ctrl_pressed()) {
			mods |= EVENTFLAG_CONTROL_DOWN;
		}
		if (with_mods->is_alt_pressed()) {
			mods |= EVENTFLAG_ALT_DOWN;
		}
		if (with_mods->is_meta_pressed()) {
			mods |= EVENTFLAG_COMMAND_DOWN;
		}
	}

	// mouse move -----
	Ref<InputEventMouseMotion> motion = p_event;

	if (motion.is_valid()) {
		Vector2 pos = motion->get_position();
		client->send_mouse_move(pos.x, pos.y, false, mods);
		accept_event();
		return;
	}

    // ------- move

	// mouse button / wheel -----
	Ref<InputEventMouseButton> button = p_event;

	if (button.is_valid()) {
		Vector2 pos = button->get_position();
		MouseButton idx = button->get_button_index();

		if (idx == MOUSE_BUTTON_WHEEL_UP || idx == MOUSE_BUTTON_WHEEL_DOWN ||
				idx == MOUSE_BUTTON_WHEEL_LEFT || idx == MOUSE_BUTTON_WHEEL_RIGHT) {
			if (button->is_pressed()) {
				int dx = idx == MOUSE_BUTTON_WHEEL_RIGHT ? 120 : (idx == MOUSE_BUTTON_WHEEL_LEFT ? -120 : 0);
				int dy = idx == MOUSE_BUTTON_WHEEL_UP ? 120 : (idx == MOUSE_BUTTON_WHEEL_DOWN ? -120 : 0);
				client->send_mouse_wheel(pos.x, pos.y, dx, dy, mods);
			}
			accept_event();
			return;
		}

		int btn;
		switch (idx) {
			case MOUSE_BUTTON_LEFT:
				btn = MBT_LEFT;
				break;
			case MOUSE_BUTTON_MIDDLE:
				btn = MBT_MIDDLE;
				break;
			case MOUSE_BUTTON_RIGHT:
				btn = MBT_RIGHT;
				break;
			default:
				return;
		}

		if (button->is_pressed()) {
			grab_focus();
		}
		client->send_mouse_click(pos.x, pos.y, btn, !button->is_pressed(), button->is_double_click() ? 2 : 1, mods);
		accept_event();
		return;
	}

    // ---------- mouse click

	// keyboard -----
	Ref<InputEventKey> key = p_event;

	if (key.is_valid()) {
		client->send_key(
				key->is_pressed() ? KEYEVENT_RAWKEYDOWN : KEYEVENT_KEYUP,
				(int)key->get_keycode(),
				(int)key->get_physical_keycode(),
				0,
				mods);

		if (key->is_pressed() && !key->is_echo() &&
				key->get_unicode() != 0 &&
				!key->is_ctrl_pressed() &&
				!key->is_alt_pressed() &&
				!key->is_meta_pressed()) {
			client->send_key(
					KEYEVENT_CHAR,
					(int)key->get_keycode(),
					(int)key->get_physical_keycode(),
					(unsigned int)key->get_unicode(),
					mods);
		}

		accept_event();
		return;
	}

    // ----------- keyboard
}

void WebViewLinux::set_bounds(const Rect2i &p_bounds) {
	set_position(Vector2(p_bounds.position));
	set_size(Vector2(p_bounds.size));
	client->set_view_rect(p_bounds.size.x, p_bounds.size.y);
}

void WebViewLinux::set_visible(bool p_visible) {
	TextureRect::set_visible(p_visible);
}

void WebViewLinux::navigate(const String &p_url) {
	CharString url = p_url.utf8();
	client->load_url(url.get_data());
}

void WebViewLinux::set_message_callback(MessageCallback p_callback) {
	message_callback = p_callback;
}

Node *WebViewLinux::get_view_node() {
	return this;
}

// TODO
void WebViewLinux::execute_script(const String &p_js) {
	return;
}

void WebViewLinux::post_message(const String &p_json) {
	return;
}
// ----------------------

void WebViewLinux::shutdown() {
	ready = false;
	if (client) {
		client->close_browser();
	}
}

WebViewBackend *WebViewBackend::create() {
	return memnew(WebViewLinux);
}

#endif // LINUXBSD_ENABLED