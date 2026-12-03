/*
 * Manages the lifecycle of the Chromium Embedded Framework (CEF).
 *
 * This class is responsible for initializing and shutting down CEF, acting
 * as an interface bridge between Godot's main loop and the WebView backend.

*/

#ifndef CEF_LIFECYCLE_MANAGER_H
#define CEF_LIFECYCLE_MANAGER_H

class CEFLifeCycleManager {

public:
	enum class InitResult {
		SUCCESS,
		SUBPROCESS_EXIT,
		FAILED
	};

    void initialize_cef(int argc, const char* const argv[]);
    void shutdown_cef();
}


#endif