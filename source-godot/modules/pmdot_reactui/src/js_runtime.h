#ifndef JS_RUNTIME_H
#define JS_RUNTIME_H

#include "quickjs.h"
#include "js_bindings.h"
#include "core/error/error_macros.h"

#include <cstring>
#include <memory>
 
class JSRuntimeHost {
    UITree* ui_tree = nullptr;
    JSRuntime* rt = nullptr;
    JSContext* ctx = nullptr;
    std::unique_ptr<JSBindings> bindings;
    void eval(const char *code, int length, const char *filename);
 
public:
    void init(const char *base_code, int length);
    void load_scene(const char *code, int length);
    void run_pending_jobs();
    void shutdown();
    void set_ui_tree(UITree *p_tree);
    void js_on_click(JSContext *ctx, int id);
    void js_call_function(JSContext *ctx, int id);
    JSContext *get_context() const { return ctx; }
    ~JSRuntimeHost() { shutdown(); }
};

#endif