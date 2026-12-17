// QuickJS does not have setTimeout and React needs it, so it ignores the delay.

(globalThis as any).setTimeout ??= (fn: any) => { Promise.resolve().then(fn); return 0; };
(globalThis as any).clearTimeout ??= () => {};
(globalThis as any).queueMicrotask ??= (fn: any) => { Promise.resolve().then(fn); };
(globalThis as any).console ??= { log() {}, warn() {}, error() {} };