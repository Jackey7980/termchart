// @emception/browser — Web Worker + IDB + OffscreenCanvas adapter.
// Exports the boot surface (createEmception, boot, bootInWorker) plus VFS, shell,
// tool-runner, loader, emscripten bridge, and async-strategy helpers.
export { boot, bootInWorker, clearModuleCache, createBrowserBridge, createEmception, createVFSManager, decompressBrotli, detectAsyncStrategy, isBrotliSupported, LineBuffer, loadModuleFactory, MiniShell, SUBPROCESS_SHIM, ToolRunner, TTYBridge } from './boot.js';
// Lower-level VFS surface (LazyFS, IDBFS, mountVFSFS) for advanced consumers
// that want to compose their own VFSManager.
export { IDBFS, LazyFS, mountVFSFS } from './vfs/index.js';
export const DEFAULT_MANIFEST_URL = 'https://cdn.jsdelivr.net/npm/emception/cdn/manifest.json';
// Headless build presets + compileAndRun helper.
export { compileAndRun, TOOLCHAIN_PRESETS } from './presets.js';
// Façade wrapper for hosts that boot the worker themselves (e.g. the IDE).
export { wrapWorkerClient } from './createEmception.js';
//# sourceMappingURL=index.js.map