#ifndef WEBVIEW_LINUX_H
#define WEBVIEW_LINUX_H

#ifdef LINUXBSD_ENABLED

#include "webview_backend.h"

#include "scene/gui/texture_rect.h"
#include "scene/resources/image_texture.h"

class PMDOTCefClient;
class WebViewNode;

class WebViewLinux : public WebViewBackend{
private:
    PMDOTCefClient *client = nullptr;
	WebViewNode *webview_node = nullptr;
    bool ready = false;
	MessageCallback message_callback;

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

	void do_process();

	bool take_frame(std::vector<uint8_t> &frame, int &w, int &h);

	void set_focus(bool p_focus);

	void set_view_client_rect(int w, int h);

	void send_mouse_move(int x, int y, bool mouse_leave, int modifiers);
	void send_mouse_click(int x, int y, int button, bool mouse_up, int click_count, int mods);
	void send_mouse_wheel(int x, int y, int delta_x, int delta_y, int mods);
	void send_key(int type, int key_code, int physical_key_code, unsigned int character, int mods);

	Control *get_view_node() override;
};

#endif //LINUXBSD_ENABLED
#endif