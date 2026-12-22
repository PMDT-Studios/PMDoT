import Reconciler from "react-reconciler";
import { DefaultEventPriority, NoEventPriority } from "react-reconciler/constants";
import { Children, createContext, type ReactNode } from "react";


const cpp = globalThis as any;

let nextId = 1;
let priority: number = NoEventPriority;
const handlers = new Map<number, any>();

const serialize = (type: string, props: any) => {
    const data = type === "ui-text"
        ? { ...props, text: Children.toArray(props.children).join("") }
        : props;

    return JSON.stringify(data, (key, value) =>
        key === "children"
            ? undefined
            : typeof value === "function"
                ? true
                : value
    );
};

const append = (parent: any, child: any) => cpp.append_child(parent.id, child.id);
const insert = (parent: any, child: any, before: any) => cpp.insert_before(parent.id, child.id, before.id);
const remove = (parent: any, child: any) => cpp.remove_child(parent.id, child.id);

const returnFalse  = () => false;
const noop  = () => {};
const returnNull  = () => null;

const HostConfig: any = {
    createInstance(type: string, props: any) {
        const id = nextId++;
        handlers.set(id, props);
        cpp.create_element(id, type, serialize(type, props));
        return { id };
    },

    createTextInstance(text: string) {
        throw new Error(`Texto "${text}" precisa estar dentro de <Text>`);
    },

    appendInitialChild: append,
    appendChild: append,
    appendChildToContainer: append,
    insertBefore: insert,
    insertInContainerBefore: insert,
    removeChild: remove,
    removeChildFromContainer: remove,

    commitUpdate(node: any, type: string, oldProps: any, newProps: any) {
        handlers.set(node.id, newProps);
        const next = serialize(type, newProps);
        if (serialize(type, oldProps) !== next) cpp.update_element(node.id, next);
    },

    commitTextUpdate(node: any, oldText: string, newText: string) {
        cpp.update_text(node.id, newText);
    },

    resetAfterCommit() {
        cpp.commit();
    },

    detachDeletedInstance(node: any) {
        handlers.delete(node.id);
    },

    // REACT NEEDS THESE, BUT THEY DON'T CALL C++
    supportsMutation: true, supportsPersistence: false, supportsHydration: false,
    isPrimaryRenderer: true, supportsMicrotasks: true, noTimeout: -1,
    scheduleTimeout: (fn: () => void, ms: number) => setTimeout(fn, ms),
    cancelTimeout: (id: any) => clearTimeout(id),
    scheduleMicrotask: (fn: () => void) => queueMicrotask(fn),
    setCurrentUpdatePriority: (p: number) => { priority = p; },
    getCurrentUpdatePriority: () => priority,
    resolveUpdatePriority: () => priority || DefaultEventPriority,
    resolveEventType: returnNull, resolveEventTimeStamp: () => -1.1,
    shouldAttemptEagerTransition: returnFalse, maySuspendCommit: returnFalse, preloadInstance: () => true,
    finalizeInitialChildren: returnFalse, shouldSetTextContent: (type: string) => type === "ui-text",
    getRootHostContext: () => ({}), getChildHostContext: (c: any) => c,
    getPublicInstance: (i: any) => i,
    prepareForCommit: returnNull, waitForCommitToBeReady: returnNull,
    getInstanceFromNode: returnNull, getInstanceFromScope: returnNull,
    NotPendingTransition: null, HostTransitionContext: createContext(null),
    clearContainer: noop, preparePortalMount: noop, trackSchedulerEvent: noop,
    startSuspendingCommit: noop, suspendInstance: noop, resetFormInstance: noop,
    requestPostPaintCallback: noop, beforeActiveInstanceBlur: noop,
    afterActiveInstanceBlur: noop, prepareScopeUpdate: noop,
};

const MyRenderer: any = Reconciler(HostConfig);
const onError = (error: any) => console.error(String(error?.stack ?? error));
const container = MyRenderer.createContainer(
    { id: 0 }, 0, null, false, null, "", onError, onError, onError, null, null,
);

const RendererPublicAPI = {
    render(element: ReactNode) {
        MyRenderer.updateContainerSync(element, container, null, null);
        MyRenderer.flushSyncWork();
    },

    onClick(id: number) {
        const props = handlers.get(id);
        if (props && !props.disable) props.onClick?.();
    },

    callFunction(id: number) {
        handlers.get(id)?.callFunction?.();
    },
};

export default RendererPublicAPI;