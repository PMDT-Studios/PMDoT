#ifdef JS_RUNTIME_H
#define JS_RUNTIME_H
#include "quickjs.h"
 
class JSRuntimeHost {
    UITree *tree = nullptr;
    JSRuntime *rt = nullptr;
    JSContext *ctx = nullptr;
    void eval(const char *code, int length, const char *filename);
 
public:
    void init(UITree *tree, const char *base_code, int length);
    void load_scene(const char *code, int length);
    void run_pending_jobs();
    void shutdown();
    void set_ui_tree(UITree *p_tree);
    JSContext *get_context() const { return ctx; }
    ~JSRuntimeHost() { shutdown(); }
};

#endif