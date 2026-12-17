#include "js_runtime.h"
#include "js_bindings.h"
#include "core/error/error_macros.h"
#include <cstring>

void JSRuntimeHost::eval(const char *code, int length, const char *filename) {
    JSValue result = JS_Eval(ctx, code, length, filename, JS_EVAL_TYPE_GLOBAL);
    if (JS_IsException(result)) {
        JSValue error = JS_GetException(ctx);
        const char *message = JS_ToCString(ctx, error);
        ERR_PRINT(message ? message : "JS error");
        JS_FreeCString(ctx, message);
        JS_FreeValue(ctx, error);
    }
    JS_FreeValue(ctx, result);
}

void JSRuntimeHost::init(const char *base_code, int length) {
    shutdown();
    rt = JS_NewRuntime();
    ctx = JS_NewContext(rt);
    register_bindings(ctx, tree); 
    eval(base_code, length, "bundle.js");
}

void JSRuntimeHost::load_scene(const char *code, int length) {
    eval(code, length, "scene.js");
    const char *mount = "PMDot.render(__scene.default)";
    eval(mount, strlen(mount), "mount.js");
}

void JSRuntimeHost::run_pending_jobs() {
    if (!rt) return;
    JSContext *job_ctx;
    while (JS_ExecutePendingJob(rt, &job_ctx) > 0) {
    }
}

void JSRuntimeHost::shutdown() {
    if (ctx) JS_FreeContext(ctx);
    if (rt) JS_FreeRuntime(rt);
    ctx = nullptr;
    rt = nullptr;
}

void JSRuntimeHost::set_ui_tree(UITree *p_tree){
    tree = p_tree;
}