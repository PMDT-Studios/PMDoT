#ifndef WEBVIEW_NODE_H
#define WEBVIEW_NODE_H

#ifdef LINUXBSD_ENABLED

#include "webview_linux.h"

class WebViewNode;

class WebViewNode : public TextureRect{
    GDCLASS(WebViewNode, TextureRect);

private:
    //codes that have in cef doc verify this
    enum WebViewModifier {
        MOD_SHIFT = 1 << 1,
        MOD_CTRL = 1 << 2,
        MOD_ALT = 1 << 3,
        MOD_LEFT_BUTTON = 1 << 4,
        MOD_MIDDLE_BUTTON = 1 << 5,
        MOD_RIGHT_BUTTON = 1 << 6,
        MOD_META = 1 << 7
    };

    enum WebViewKeyEvent {
        WEBVIEW_KEY_RAW_DOWN = 0,
        WEBVIEW_KEY_UP = 2,
        WEBVIEW_KEY_CHAR = 3
    };

    enum WebViewMouseButton {
        WEBVIEW_MOUSE_LEFT = 0,
        WEBVIEW_MOUSE_MIDDLE = 1,
        WEBVIEW_MOUSE_RIGHT = 2
    };

    WebViewLinux *webview_linux = nullptr;
    Ref<ImageTexture> texture;

    bool ready = false;

protected:
    void _notification(int p_what);
    void gui_input(const Ref<InputEvent> &p_event) override;

public:
    WebViewNode(); 
	~WebViewNode();
        
    void _update_texture();

    void set_backend(WebViewLinux *p_backend);
};

#endif
#endif