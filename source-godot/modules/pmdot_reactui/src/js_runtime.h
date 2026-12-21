#ifndef JS_RUNTIME_H
#define JS_RUNTIME_H

#include "quickjs.h"
#include "js_bindings.h"
#include "core/error/error_macros.h"

#include <cstring>
#include <memory>
 
class JSRuntimeHost {
    UITree* tree = nullptr;
    std::unique_ptr<JSRuntime> rt;
    std::unique_ptr<JSContext> ctx;
    void eval(const char *code, int length, const char *filename);
 
public:
    void init(UITree *tree, const char *base_code, int length);
    void load_scene(const char *code, int length);
    void run_pending_jobs();
    void shutdown();
    void set_ui_tree(UITree *p_tree);
    JSContext *get_context() const { return ctx.get(); }
    ~JSRuntimeHost() { shutdown(); }
};

#endif