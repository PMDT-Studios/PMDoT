
#include "js_bindings.h"

static int to_int(JSContext *ctx, JSValueConst value) {
    int32_t result = 0;
    JS_ToInt32(ctx, &result, value);
    return result;
}

JSBindings *JSBindings::get_instance(JSContext *ctx, JSValue *func_data) {
    int64_t ptr = 0;

    JS_ToInt64(ctx, &ptr, func_data[0]);

    return reinterpret_cast<JSBindings *>(static_cast<intptr_t>(ptr));
}

JSValue JSBindings::js_create_element(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    const char *type = JS_ToCString(ctx, argv[1]);
    const char *props = JS_ToCString(ctx, argv[2]);

    if (type && props) self->create_element(to_int(ctx, argv[0]), type, props);

    JS_FreeCString(ctx, type);
    JS_FreeCString(ctx, props);

    return JS_UNDEFINED;
}

JSValue JSBindings::js_create_text(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    const char *text = JS_ToCString(ctx, argv[1]);

    if (text) self->create_text(to_int(ctx, argv[0]), text);

    JS_FreeCString(ctx, text);

    return JS_UNDEFINED;
}

JSValue JSBindings::js_append_child(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    self->append_child(to_int(ctx, argv[0]), to_int(ctx, argv[1]));

    return JS_UNDEFINED;
}

JSValue JSBindings::js_insert_before(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    self->insert_before(to_int(ctx, argv[0]), to_int(ctx, argv[1]), to_int(ctx, argv[2]));

    return JS_UNDEFINED;
}

JSValue JSBindings::js_remove_child(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    self->remove_child(to_int(ctx, argv[0]), to_int(ctx, argv[1]));

    return JS_UNDEFINED;
}

JSValue JSBindings::js_update_element(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    const char *props = JS_ToCString(ctx, argv[1]);

    if (props) self->update_element(to_int(ctx, argv[0]), props);

    JS_FreeCString(ctx, props);

    return JS_UNDEFINED;
}

JSValue JSBindings::js_update_text(JSContext *ctx, JSValueConst, int, JSValueConst *argv, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    const char *text = JS_ToCString(ctx, argv[1]);

    if (text) self->update_text(to_int(ctx, argv[0]), text);

    JS_FreeCString(ctx, text);

    return JS_UNDEFINED;
}

JSValue JSBindings::js_commit(JSContext *ctx, JSValueConst, int, JSValueConst *, int, JSValue *func_data) {
    JSBindings *self = get_instance(ctx, func_data);

    self->commit();

    return JS_UNDEFINED;
}

bool JSBindings::create_element(int id, const char *type, const char *props) {
    if (!ui_tree) return false;

    ui_tree->create_element(id, type, props);
    return true;
}

bool JSBindings::create_text(int id, const char *text) {
    if (!ui_tree) return false;

    ui_tree->create_text(id, text);
    return true;
}

bool JSBindings::append_child(int parent, int child) {
    if (!ui_tree) return false;

    ui_tree->append_child(parent, child);
    return true;
}

bool JSBindings::insert_before(int parent, int child, int before) {
    if (!ui_tree) return false;

    ui_tree->insert_before(parent, child, before);
    return true;
}

bool JSBindings::remove_child(int parent, int child) {
    if (!ui_tree) return false;

    ui_tree->remove_child(parent, child);
    return true;
}

bool JSBindings::update_element(int id, const char *props) {
    if (!ui_tree) return false;

    ui_tree->update_element(id, props);
    return true;
}

bool JSBindings::update_text(int id, const char *text) {
    if (!ui_tree) return false;

    ui_tree->update_text(id, text);
    return true;
}

bool JSBindings::commit() {
    if (!ui_tree) return false;

    ui_tree->commit();
    return true;
}

void JSBindings::register_bindings(JSContext *ctx, UITree *p_tree) {
    ui_tree = p_tree;

    JSValue global = JS_GetGlobalObject(ctx);

    JSValue data = JS_NewInt64(ctx, static_cast<int64_t>(reinterpret_cast<intptr_t>(this)));

    JS_SetPropertyStr(ctx, global, "create_element", JS_NewCFunctionData(ctx, js_create_element, 3, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "create_text", JS_NewCFunctionData(ctx, js_create_text, 2, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "append_child", JS_NewCFunctionData(ctx, js_append_child, 2, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "insert_before", JS_NewCFunctionData(ctx, js_insert_before, 3, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "remove_child", JS_NewCFunctionData(ctx, js_remove_child, 2, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "update_element", JS_NewCFunctionData(ctx, js_update_element, 2, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "update_text", JS_NewCFunctionData(ctx, js_update_text, 2, 0, 1, &data));

    JS_SetPropertyStr(ctx, global, "commit", JS_NewCFunctionData(ctx, js_commit, 0, 0, 1, &data));

    JS_FreeValue(ctx, data);
    JS_FreeValue(ctx, global);
}

JSBindings::~JSBindings() {
    ui_tree = nullptr;
}
