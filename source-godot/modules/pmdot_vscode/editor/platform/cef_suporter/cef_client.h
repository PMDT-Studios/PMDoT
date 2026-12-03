#ifndef CEF_CLIENT_H
#define CEF_CLIENT_H

#include "include/cef_app.h"
#include "include/cef_client.h"
#include "include/cef_render_handler.h"
#include <vector>

class PMDOTCefClient : public CefClient, public CefRenderHandler, public CefLifeSpanHandler{
private:
    CefRefPtr<CefBrowser> browser;
    CefRect view_rect = CefRect(0, 0, 1, 1);

    std::vector<uint8_t> frame;
    int frame_w = 0;
    int frame_h = 0;
    bool new_frame = false;

    bool ready = false;

    //We need browser count to count how many browser we have when close godot
    //In CEF doc in life cicle we have to run CefRunMessageloop
    //But we dont use that, so when we close godot
    //We need to close the browsers that are still open to not crash
    //This we do with while in main();
    int active_browser = 0;
    bool cef_initialized = false;

public:
	PMDOTCefClient() = default;

	static bool initialize_cef();
	static bool is_cef_initialized() { return cef_initialized; }
	static void shutdown_cef();


	CefRefPtr<CefRenderHandler> GetRenderHandler() override { return this; }
    CefRefPtr<CefLifeSpanHandler> GetLifeSpanHandler() override { return this; }

	void GetViewRect(CefRefPtr<CefBrowser> browser, CefRect &rect) override;
	void OnAfterCreated(CefRefPtr<CefBrowser> browser) override;
	void OnBeforeClose(CefRefPtr<CefBrowser> browser) override;
	void OnPaint(
			CefRefPtr<CefBrowser> browser,
			PaintElementType type,
			const RectList &dirtyRects,
			const void *buffer,
			int width,
			int height)
        override;


	void set_view_rect(const CefRect &rect);
	bool is_browser_saved() const;
	CefRefPtr<CefBrowser> get_browser() const;
	static int get_active_browser();

	bool create_browser(int width, int height, const char *url);
	void do_message_loop_work();

	void send_mouse_move(int x, int y, bool mouse_leave, int modifiers);
	void send_mouse_click(int x, int y, int button, bool mouse_up, int click_count, int modifiers);
	void send_mouse_wheel(int x, int y, int delta_x, int delta_y, int modifiers);
	void send_key(int type, int key_code, int native_key_code, unsigned int character, int modifiers);
	void set_focus(bool focus);

	void resize_browser(int width, int height);
	void navigate_browser(const char *url);
	void close_browser();

	bool take_frame(std::vector<uint8_t> &r_data, int &r_width, int &r_height);

    IMPLEMENT_REFCOUNTING(PMDOTCefClient);
};


#endif