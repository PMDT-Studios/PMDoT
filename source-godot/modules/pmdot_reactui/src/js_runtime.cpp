#include "js_runtime.h"


void JSRuntimeHost::init(const char *base_code, int length) {
    shutdown();
    rt = JS_NewRuntime();
    ctx = JS_NewContext(rt);
    bindings = std::make_unique<JSBindings>();
    if (!bindings) return; 
    bindings->register_bindings(ctx, ui_tree); 
    eval(base_code, length, "bundle.js");
}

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
    ui_tree = nullptr;
    bindings = nullptr;
}

void JSRuntimeHost::set_ui_tree(UITree *p_tree){
    ui_tree = p_tree;
}

// ---------- C++ -> JS ----------

void JSRuntimeHost::js_on_click(JSContext *ctx, int id) {
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue pmdot = JS_GetPropertyStr(ctx, global, "PMDot");
    JSValue func = JS_GetPropertyStr(ctx, pmdot, "onClick");
    JSValue arg = JS_NewInt32(ctx, id);
    JS_FreeValue(ctx, JS_Call(ctx, func, pmdot, 1, &arg));
    JS_FreeValue(ctx, func);
    JS_FreeValue(ctx, pmdot);
    JS_FreeValue(ctx, global);
}

void JSRuntimeHost::js_call_function(JSContext *ctx, int id) {
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue func = JS_GetPropertyStr(ctx, global, "callFunction");
    JSValue arg = JS_NewInt32(ctx, id);
    JS_FreeValue(ctx, JS_Call(ctx, func, global, 1, &arg));
    JS_FreeValue(ctx, func);
    JS_FreeValue(ctx, global);
}