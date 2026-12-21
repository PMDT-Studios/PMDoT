#include "js_bindings.h"

static int to_int(JSContext *ctx, JSValueConst value) {
    int32_t result = 0;
    JS_ToInt32(ctx, &result, value);
    return result;
}

// ---------- React reconciler -> UITree ----------

static JSValue js_create_element(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    const char *type = JS_ToCString(ctx, argv[1]);
    const char *props = JS_ToCString(ctx, argv[2]);
    if (type && props) ui_tree->create_element(to_int(ctx, argv[0]), type, props);
    JS_FreeCString(ctx, type);
    JS_FreeCString(ctx, props);
    return JS_UNDEFINED;
}

static JSValue js_create_text(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    const char *text = JS_ToCString(ctx, argv[1]);
    if (text) ui_tree->create_text(to_int(ctx, argv[0]), text);
    JS_FreeCString(ctx, text);
    return JS_UNDEFINED;
}

static JSValue js_append_child(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    ui_tree->append_child(to_int(ctx, argv[0]), to_int(ctx, argv[1]));
    return JS_UNDEFINED;
}

static JSValue js_insert_before(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    ui_tree->insert_before(to_int(ctx, argv[0]), to_int(ctx, argv[1]), to_int(ctx, argv[2]));
    return JS_UNDEFINED;
}

static JSValue js_remove_child(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    ui_tree->remove_child(to_int(ctx, argv[0]), to_int(ctx, argv[1]));
    return JS_UNDEFINED;
}

static JSValue js_update_element(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    const char *props = JS_ToCString(ctx, argv[1]);
    if (props) ui_tree->update_element(to_int(ctx, argv[0]), props);
    JS_FreeCString(ctx, props);
    return JS_UNDEFINED;
}

static JSValue js_update_text(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    const char *text = JS_ToCString(ctx, argv[1]);
    if (text) ui_tree->update_text(to_int(ctx, argv[0]), text);
    JS_FreeCString(ctx, text);
    return JS_UNDEFINED;
}

static JSValue js_commit(JSContext *ctx, JSValueConst, int, JSValueConst *argv) {
    ui_tree->commit();
    return JS_UNDEFINED;
}

void register_bindings(JSContext *ctx, UITree *tree) {
    ui_tree = tree;
    JSValue global = JS_GetGlobalObject(ctx);
    JS_SetPropertyStr(ctx, global, "create_element", JS_NewCFunction(ctx, js_create_element, "create_element", 3));
    JS_SetPropertyStr(ctx, global, "create_text", JS_NewCFunction(ctx, js_create_text, "create_text", 2));
    JS_SetPropertyStr(ctx, global, "append_child", JS_NewCFunction(ctx, js_append_child, "append_child", 2));
    JS_SetPropertyStr(ctx, global, "insert_before", JS_NewCFunction(ctx, js_insert_before, "insert_before", 3));
    JS_SetPropertyStr(ctx, global, "remove_child", JS_NewCFunction(ctx, js_remove_child, "remove_child", 2));
    JS_SetPropertyStr(ctx, global, "update_element", JS_NewCFunction(ctx, js_update_element, "update_element", 2));
    JS_SetPropertyStr(ctx, global, "update_text", JS_NewCFunction(ctx, js_update_text, "update_text", 2));
    JS_SetPropertyStr(ctx, global, "commit", JS_NewCFunction(ctx, js_commit, "commit", 0));
    JS_FreeValue(ctx, global);
}

// ---------- C++ -> JS ----------

void JSBindings::js_on_click(JSContext *ctx, int id) {
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue pmdot = JS_GetPropertyStr(ctx, global, "PMDot");
    JSValue func = JS_GetPropertyStr(ctx, pmdot, "onClick");
    JSValue arg = JS_NewInt32(ctx, id);
    JS_FreeValue(ctx, JS_Call(ctx, func, pmdot, 1, &arg));
    JS_FreeValue(ctx, func);
    JS_FreeValue(ctx, pmdot);
    JS_FreeValue(ctx, global);
}

void JSBindings::js_call_function(JSContext *ctx, int id) {
    JSValue global = JS_GetGlobalObject(ctx);
    JSValue func = JS_GetPropertyStr(ctx, global, "callFunction");
    JSValue arg = JS_NewInt32(ctx, id);
    JS_FreeValue(ctx, JS_Call(ctx, func, global, 1, &arg));
    JS_FreeValue(ctx, func);
    JS_FreeValue(ctx, global);
}

JSBindings::~JSBindings(){
    ui_tree = nullptr;
}