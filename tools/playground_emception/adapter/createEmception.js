/**
 * Public, embedder-friendly entry point for Emception.
 *
 * The historical `boot()` and `bootInWorker()` exports return a grab-bag of
 * internal classes (`ToolRunner`, `MiniShell`, `TTYBridge`, `WorkerClient`)
 * which is great for the bundled IDE but overwhelming for an LMS course
 * widget that just wants to "compile and run this C file".
 *
 * `createEmception()` is the small, stable surface for those embedders:
 *
 *     import { createEmception } from '@gameguild/emception-browser';
 *
 *     const em = await createEmception({
 *         container: document.getElementById('terminal')!,
 *         manifestUrl: '/cdn/manifest.json',
 *     });
 *
 *     await em.workspace.writeFile('/home/user/main.c', 'int main(){return 0;}');
 *     const result = await em.run('clang', ['/home/user/main.c', '-o', '/home/user/a.wasm']);
 *     console.log(result.exitCode, result.stdout, result.stderr);
 *
 *     em.dispose();
 *
 * The implementation is a thin façade over `bootInWorker()`. The richer
 * `boot()` / `bootInWorker()` exports remain available for advanced use.
 */
import { HeadlessIOProvider, ToolchainPreset } from '../core/index.js';
import { WorkerClient } from './worker-client.js';
/**
 * Default manifest URL used when `manifestUrl` is omitted. Points at the
 * latest published `emception` package CDN payload on jsDelivr so a host can
 * boot emception with zero configuration:
 *
 *     await createEmception({ container: el }); // uses DEFAULT_MANIFEST_URL
 *
 * Pin to a specific version in production by passing `manifestUrl`
 * explicitly, e.g. `https://cdn.jsdelivr.net/npm/emception@1.2.3/cdn/manifest.json`.
 */
export const DEFAULT_MANIFEST_URL = 'https://cdn.jsdelivr.net/npm/emception/cdn/manifest.json';
export async function createEmception(opts = {}) {
    const manifestUrl = opts.manifestUrl ?? DEFAULT_MANIFEST_URL;
    const tty = opts.tty ?? (opts.container ? 'xterm' : 'none');
    if (tty === 'xterm') {
        if (!opts.container) {
            throw new Error("createEmception: tty: 'xterm' requires a `container` (HTMLElement or Terminal). " +
                "Pass `tty: 'none'` for headless mode.");
        }
        // Lazy import: avoid pulling the heavy boot chain (which transitively
        // references a `*.py?raw` asset via the emscripten subprocess shim)
        // into hosts that only need headless mode, and to keep this module
        // loadable from pure-Node test runners.
        const { bootInWorker } = await import('./index.js');
        const { client } = await bootInWorker(manifestUrl, opts.container);
        return wrap(client);
    }
    // tty: 'none' — headless: spawn worker + WorkerClient directly with
    // a HeadlessIOProvider. No xterm, no DOM.
    const io = new HeadlessIOProvider({ onStdout: opts.onStdout, onStderr: opts.onStderr });
    const worker = new Worker(new URL('./worker-entry.js', import.meta.url), {
        type: 'module',
        name: 'emception-toolchain-headless',
    });
    const client = new WorkerClient(worker, io);
    const absoluteManifestUrl = new URL(manifestUrl, self.location.href).href;
    await client.boot(absoluteManifestUrl);
    return wrap(client);
}
function wrap(client) {
    const encoder = new TextEncoder();
    const decoder = new TextDecoder();
    const toBytes = (data) => typeof data === 'string' ? encoder.encode(data) : data;
    // Minimal in-closure event emitter.
    const listeners = new Map();
    function on(event, listener) {
        if (!listeners.has(event))
            listeners.set(event, new Set());
        listeners.get(event).add(listener);
        return () => listeners.get(event)?.delete(listener);
    }
    function emit(event, payload) {
        listeners.get(event)?.forEach((fn) => fn(payload));
    }
    // Local workspace state.
    let currentBuild = { toolchain: ToolchainPreset.CPP };
    let currentWorkspaceName = 'default';
    const mountPath = () => `/home/user/${currentWorkspaceName}`;
    /** Translate a core RunOptions into the browser WorkerClient RunOptions. */
    function toBrowserOpts(opts) {
        const browser = { cwd: opts.cwd ?? mountPath(), env: { ...currentBuild.env, ...opts.env } };
        if (typeof opts.stdout === 'function') {
            const fn = opts.stdout;
            browser.onStdout = (text) => { fn(encoder.encode(text)); };
        }
        if (typeof opts.stderr === 'function') {
            const fn = opts.stderr;
            browser.onStderr = (text) => { fn(encoder.encode(text)); };
        }
        if (typeof opts.stdin === 'string') {
            const bytes = encoder.encode(opts.stdin.endsWith('\n') ? opts.stdin : opts.stdin + '\n');
            let i = 0;
            browser.stdin = () => (i < bytes.length ? bytes[i++] : null);
        }
        else if (opts.stdin instanceof Uint8Array) {
            const bytes = opts.stdin;
            let i = 0;
            browser.stdin = () => (i < bytes.length ? bytes[i++] : null);
        }
        else if (typeof opts.stdin === 'function') {
            browser.stdin = opts.stdin;
        }
        return browser;
    }
    async function run(cmd, argv, opts) {
        const start = Date.now();
        const result = await client.run(cmd, [...(argv ?? [])], toBrowserOpts(opts ?? {}));
        const toolResult = { ...result, durationMs: Date.now() - start, timedOut: false };
        emit('exit', { exitCode: toolResult.exitCode, durationMs: toolResult.durationMs });
        return toolResult;
    }
    // Recursive VFS listing helper.
    async function walkDir(dir) {
        const names = await client.listDir(dir);
        const entries = [];
        for (const name of names) {
            const p = dir === '/' ? `/${name}` : `${dir}/${name}`;
            const children = await client.listDir(p);
            if (children.length > 0) {
                entries.push(...(await walkDir(p)));
            }
            else {
                entries.push({ path: p, content: '', visibility: 'public' });
            }
        }
        return entries;
    }
    const workspace = {
        list: async () => ['default'],
        switch: async (name) => { currentWorkspaceName = name; },
        reset: async () => client.resetVfs(),
        readFile: (path) => client.getFile(path),
        writeFile: async (path, data, _meta) => client.writeFile(path, toBytes(data)),
        listFiles: async (_opts) => walkDir(mountPath()),
        setVisibility: async (_path, _v) => { },
        getBuild: async () => currentBuild,
        setBuild: async (build) => { currentBuild = build; },
        exportZip: async () => { throw new Error('exportZip is not supported in the browser embedder'); },
        importZip: async (_blob) => { throw new Error('importZip is not supported in the browser embedder'); },
    };
    const api = {
        workspace,
        run,
        compileAndRun: async (sourceOrFiles, opts) => {
            const { compileAndRun: pipeline } = await import('./presets.js');
            const stdinStr = typeof opts?.stdin === 'string' && opts.stdin !== 'none' ? opts.stdin : undefined;
            let stdoutBuf = '';
            let stderrBuf = '';
            const onStdout = sinkToCallback(opts?.stdout, encoder, (s) => { stdoutBuf += s; });
            const onStderr = sinkToCallback(opts?.stderr, encoder, (s) => { stderrBuf += s; });
            const toolchain = opts?.build?.toolchain ?? currentBuild.toolchain;
            // ponytail: CompileAndRunOptions has no timeoutMs field; the
            // underlying free-fn does not plumb timeouts through. Skip
            // silently until presets gains a timeout hook.
            const pipelineOpts = {
                toolchain,
                source: typeof sourceOrFiles === 'string'
                    ? sourceOrFiles
                    : Array.isArray(sourceOrFiles) && sourceOrFiles.length > 0
                        ? sourceOrFiles[0]
                        : (opts?.sources?.[0] ?? ''),
                cwd: opts?.cwd,
                stdin: stdinStr,
                onStdout,
                onStderr,
            };
            const result = await pipeline(api, pipelineOpts);
            if (result.finalPhase === 'run' && result.run) {
                // presets types `.run` as the browser ToolResult (no timing);
                // api.run actually enriches it at runtime, so cast is sound.
                const r = result.run;
                return {
                    exitCode: r.exitCode,
                    stdout: stdoutBuf || r.stdout,
                    stderr: stderrBuf || r.stderr,
                    durationMs: r.durationMs,
                    timedOut: r.timedOut,
                };
            }
            const failed = (result.compile ?? result.link ?? result.run);
            return {
                exitCode: result.exitCode,
                stdout: stdoutBuf || failed?.stdout || '',
                stderr: stderrBuf || failed?.stderr || '',
                durationMs: failed?.durationMs ?? 0,
                timedOut: false,
            };
        },
        runTests: async (plan, opts) => {
            const { runTests: engine } = await import('emception/testing');
            return engine(api, plan, opts);
        },
        on,
        dispose: () => {
            emit('exit', { exitCode: -1, durationMs: 0 });
            client.terminate();
        },
    };
    return api;
}
/**
 * Build an {@link EmceptionAPI} façade on top of an already-booted
 * {@link WorkerClient}. Exposed for hosts (e.g. the bundled IDE) that boot
 * the worker themselves via {@link bootInWorker} and need the same
 * high-level surface that {@link createEmception} returns.
 */
export function wrapWorkerClient(client) {
    return wrap(client);
}
/**
 * Translate a `stdout`/`stderr` RunOptions sink into the `(text: string) => void`
 * callback shape that `presets.compileAndRun` expects. `'capture'` accumulates
 * into the supplied `onCapture` setter; function sinks receive encoded bytes.
 */
function sinkToCallback(sink, encoder, onCapture) {
    if (sink === undefined || sink === 'none')
        return undefined;
    if (sink === 'capture')
        return onCapture;
    if (typeof sink === 'function') {
        const fn = sink;
        return (text) => { fn(encoder.encode(text)); };
    }
    return undefined;
}
//# sourceMappingURL=createEmception.js.map