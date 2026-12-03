#ifndef WEBVIEW_LINUX_H
#define WEBVIEW_LINUX_H

#ifdef LINUXBSD_ENABLED

#include "webview_backend.h"

class PMDOTCefClient;

class WebViewLinux : public WebViewBackend, public TextureRect {
    GDCLASS(WebViewLinux, TextureRect);

private:
    PMDOTCefClient *client = nullptr;

    Ref<ImageTexture> texture;
    bool ready = false;
	MessageCallback message_callback;

    void _update_texture();

protected:
    void _notification(int p_what);
    void _gui_input(const Ref<InputEvent> &p_event) override;

public:
    WebViewLinux(); 
	~WebViewLinux();

	virtual bool initialize(int64_t p_native_window_handle, const Rect2i &p_bounds) override;
	virtual void shutdown() override;
	virtual void set_bounds(const Rect2i &p_bounds) override;
	virtual void set_visible(bool p_visible) override;
	virtual void navigate(const String &p_url) override;
	virtual void execute_script(const String &p_js) override;
	virtual void post_message(const String &p_json) override;
	virtual void set_message_callback(MessageCallback p_callback) override;
	virtual bool is_ready() const override { return ready; }

    Node *WebViewLinux::get_view_node();
};

#endif //LINUXBSD_ENABLED
#endif