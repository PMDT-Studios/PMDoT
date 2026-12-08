
#ifdef LINUXBSD_ENABLED

#include "webview_node.h"
#include "webview_linux.h"

#include "core/input/input_event.h"
#include "core/os/keyboard.h"

#include <cstring>
#include <vector>

WebViewNode::WebViewNode() {
    set_mouse_filter(MOUSE_FILTER_STOP);
    set_focus_mode(FOCUS_ALL);
    set_expand_mode(EXPAND_IGNORE_SIZE);
    set_stretch_mode(STRETCH_SCALE);
}

WebViewNode::~WebViewNode() {
}

void WebViewNode::set_backend(WebViewLinux *p_backend) {
    webview_linux = p_backend;
}

void WebViewNode::_update_texture() {
    if (!webview_linux) {
        return;
    }

    std::vector<uint8_t> frame;
    int w = 0;
    int h = 0;

    if (!webview_linux->take_frame(frame, w, h)) {
        return;
    }

    Vector<uint8_t> data;
    data.resize((int)frame.size());

    memcpy(data.ptrw(), frame.data(), frame.size());

    Ref<Image> img = Image::create_from_data(
            w, h, false, Image::FORMAT_RGBA8, data);

    if (texture.is_null() || texture->get_width() != w || texture->get_height() != h) {
        texture = ImageTexture::create_from_image(img);
        set_texture(texture);
    } else {
        texture->update(img);
    }
}

void WebViewNode::_notification(int p_what) {
    switch (p_what) {
        case NOTIFICATION_READY: {
            set_process(true);
            ready = true;
        } break;

        case NOTIFICATION_PROCESS: {
            if (!ready || !webview_linux) {
                return;
            }

            webview_linux->do_process();
        } break;

        case NOTIFICATION_MOUSE_EXIT: {
            if (!ready || !webview_linux) {
                return;
            }

            Vector2 pos = get_local_mouse_position();
            webview_linux->send_mouse_move(pos.x, pos.y, true, 0);
        } break;

        case NOTIFICATION_FOCUS_ENTER: {
            if (!ready || !webview_linux) {
                return;
            }

            webview_linux->set_focus(true);
        } break;

        case NOTIFICATION_RESIZED: {
            if (!ready || !webview_linux) {
                return;
            }
            webview_linux->set_view_client_rect(get_size().x, get_size().y);
        } break;

        case NOTIFICATION_FOCUS_EXIT: {
            if (!ready || !webview_linux) {
                return;
            }

            webview_linux->set_focus(false);
        } break;

        default:
            break;
    }
}

void WebViewNode::gui_input(const Ref<InputEvent> &p_event) {
    if (!ready || !webview_linux) {
        return;
    }

    int mods = 0;

    Ref<InputEventWithModifiers> with_mods = p_event;

    if (with_mods.is_valid()) {
        if (with_mods->is_shift_pressed()) {
            mods |= MOD_SHIFT;
        }

        if (with_mods->is_ctrl_pressed()) {
            mods |= MOD_CTRL;
        }

        if (with_mods->is_alt_pressed()) {
            mods |= MOD_ALT;
        }

        if (with_mods->is_meta_pressed()) {
            mods |= MOD_META;
        }
    }


    Ref<InputEventMouse> mouse = p_event;
    if (mouse.is_valid()) {
        auto m = mouse->get_button_mask();
        if (m.has_flag(MouseButtonMask::LEFT)) mods |= MOD_LEFT_BUTTON;
        if (m.has_flag(MouseButtonMask::MIDDLE)) mods |= MOD_MIDDLE_BUTTON;
        if (m.has_flag(MouseButtonMask::RIGHT)) mods |= MOD_RIGHT_BUTTON;
    }
    
    //Mouse motion
    Ref<InputEventMouseMotion> motion = p_event;

    if (motion.is_valid()) {
        Vector2 pos = motion->get_position();

        webview_linux->send_mouse_move(pos.x, pos.y, false, mods);

        accept_event();
        return;
    }
    //Mouse motion

    //mouse button/wheel
    Ref<InputEventMouseButton> button = p_event;

    if (button.is_valid()) {
        Vector2 pos = button->get_position();
        MouseButton idx = button->get_button_index();

        if (idx == MouseButton::WHEEL_UP ||
                idx == MouseButton::WHEEL_DOWN ||
                idx == MouseButton::WHEEL_LEFT ||
                idx == MouseButton::WHEEL_RIGHT ) {

            if (button->is_pressed()) {
                int dx = idx == MouseButton::WHEEL_RIGHT ? 120 :
                        (idx == MouseButton::WHEEL_LEFT ? -120 : 0);

                int dy = idx == MouseButton::WHEEL_UP ? 120 :
                        (idx == MouseButton::WHEEL_DOWN ? -120 : 0);

                webview_linux->send_mouse_wheel(
                        pos.x, pos.y, dx, dy, mods);
            }

            accept_event();
            return;
        }

        int btn;

        switch (idx) {
            case MouseButton::LEFT:
                btn = WEBVIEW_MOUSE_LEFT;
                break;

            case MouseButton::MIDDLE:
                btn = WEBVIEW_MOUSE_MIDDLE;
                break;

            case MouseButton::RIGHT:
                btn = WEBVIEW_MOUSE_RIGHT;
                break;

            default:
                return;
        }

        if (button->is_pressed()) {
            grab_focus();
        }

        webview_linux->send_mouse_click(
                pos.x,
                pos.y,
                btn,
                !button->is_pressed(),
                button->is_double_click() ? 2 : 1,
                mods);

        accept_event();
        return;
    }
    //Mouse button/wheel

    //Keyboard
    Ref<InputEventKey> key = p_event;

    if (key.is_valid()) {
        webview_linux->send_key(
                key->is_pressed() ? WEBVIEW_KEY_RAW_DOWN : WEBVIEW_KEY_UP,
                (int)key->get_keycode(),
                (int)key->get_physical_keycode(),
                0,
                mods);

        if (key->is_pressed() && !key->is_echo() &&
                key->get_unicode() != 0 &&
                !key->is_ctrl_pressed() &&
                !key->is_alt_pressed() &&
                !key->is_meta_pressed()) {

            webview_linux->send_key(WEBVIEW_KEY_CHAR,
                    (int)key->get_keycode(),
                    (int)key->get_physical_keycode(),
                    (unsigned int)key->get_unicode(),
                    mods);
        }

        accept_event();
        return;
    }
    //Keyboard
}

#endif