/**
 * WorkerOrchestrator.
 *
 * Assembles `RpcChannel` + `BootHandshake` into a complete main-thread proxy
 * for the Worker-based toolchain. Exposes:
 *
 *   boot()          — handshake (booted / bootError notifications → BootHandshake)
 *   run()           — correlated request/response + per-run stdout/stderr callbacks
 *   getFile()       — correlated VFS read
 *   writeFile()     — correlated VFS write (zero-copy buffer transfer)
 *   listDir()       — correlated VFS directory listing
 *   resetVfs()      — correlated VFS reset
 *   sendStdinByte() — fire-and-forget stdin byte to the worker
 *   dispose()       — tear down channel, cancel pending boot
 *
 * Shell I/O (shellOutput, shellWrite, shellClear, etc.) and SAB stdin pump
 * (stdinRequest / shellStdinRequest handling) are **not** implemented here —
 * they stay in `@emception/browser/worker-client.ts` which is the platform
 * adapter that has access to the DOM IOProvider and SharedArrayBuffer APIs.
 * The orchestrator merely routes those notifications to optional callbacks.
 */
import { BootHandshake } from './boot-handshake.js';
import { RpcChannel } from './rpc-channel.js';
/* ------------------------------------------------------------------ */
/*  WorkerOrchestrator                                                  */
/* ------------------------------------------------------------------ */
/**
 * Main-thread orchestrator for the Worker-based toolchain.
 *
 * Constructed with an `RpcTransport` (use `workerTransport(worker)` for
 * browser Web Workers or `messagePortTransport(port)` for Node
 * `worker_threads`).
 *
 * ```ts
 * // Browser:
 * const worker = new Worker(new URL('./worker-entry.js', import.meta.url), { type: 'module' });
 * const orch = new WorkerOrchestrator(workerTransport(worker), { onShellOutput: (t) => tty.writeLine(t) });
 * await orch.boot('/cdn/manifest.json', { origin: location.origin });
 * const result = await orch.run('clang', ['/home/user/main.c', '-o', '/home/user/a.out']);
 *
 * // Node (worker_threads):
 * import { Worker, MessageChannel } from 'node:worker_threads';
 * const worker = new Worker('./dist/worker-entry.mjs');
 * const orch = new WorkerOrchestrator(workerTransport(worker));
 * await orch.boot(require.resolve('emception/cdn/manifest.json'));
 * ```
 */
export class WorkerOrchestrator {
    rpc;
    bootHandshake = new BootHandshake();
    opts;
    /** Per-run callbacks, keyed by run id. */
    runCallbacks = new Map();
    constructor(transport, opts = {}) {
        this.opts = opts;
        this.rpc = new RpcChannel(transport, {
            responseId: extractResponseId,
            onNotification: (msg) => this.handleNotification(msg),
            onTransportError: opts.onTransportError,
        });
    }
    /** `true` after `dispose()` has been called. */
    get isDisposed() {
        return this.rpc.isDisposed;
    }
    /**
     * Boot the toolchain inside the Worker.
     *
     * Sends a `boot` message and returns a Promise that resolves when the
     * worker emits `booted`, or rejects with a `BootError` when it emits
     * `bootError`.
     *
     * @param manifestUrl  URL of the toolchain manifest JSON.
     * @param opts.origin  Page origin for the worker to resolve relative URLs.
     *   Pass `location.origin` in a browser context; omit (or pass `''`) in Node.
     */
    boot(manifestUrl, opts) {
        const promise = this.bootHandshake.start();
        this.rpc.notify({
            type: 'boot',
            manifestUrl,
            origin: opts?.origin ?? '',
            toolVersions: opts?.toolVersions,
        });
        return promise;
    }
    /**
     * Run a tool (emcc, clang, wasi-run, …) inside the Worker.
     *
     * Returns a `WorkerToolResult` when the worker responds with `runResult`.
     * Per-run `onStdout` / `onStderr` callbacks are invoked for each chunk
     * before the final result is resolved.
     */
    async run(tool, argv, options = {}) {
        let capturedId = -1;
        const responsePromise = this.rpc.request((id) => {
            capturedId = id;
            if (options.onStdout !== undefined || options.onStderr !== undefined || options.onStdinRequest !== undefined) {
                this.runCallbacks.set(id, {
                    onStdout: options.onStdout,
                    onStderr: options.onStderr,
                    onStdinRequest: options.onStdinRequest,
                });
            }
            return {
                type: 'run',
                id,
                tool,
                argv,
                options: {
                    env: options.env,
                    cwd: options.cwd,
                    wantStdin: options.wantStdin ?? false,
                    hints: options.hints,
                },
            };
        }, undefined, `run(${tool})`);
        try {
            const msg = (await responsePromise);
            return {
                exitCode: msg.exitCode,
                stdout: msg.stdout,
                stderr: msg.stderr,
                durationMs: 0,
                timedOut: false,
            };
        }
        finally {
            if (capturedId !== -1) {
                this.runCallbacks.delete(capturedId);
            }
        }
    }
    /**
     * Read a file from the Worker VFS.
     *
     * Returns `null` when the file does not exist.
     */
    async getFile(path) {
        const msg = (await this.rpc.request((id) => ({ type: 'getFile', id, path }), undefined, `getFile(${path})`));
        return msg.data ?? null;
    }
    /**
     * Write a file to the Worker VFS overlay.
     *
     * The buffer is copied before transfer so the caller can reuse `data`
     * after the call returns.
     */
    async writeFile(path, data) {
        const copy = new Uint8Array(data);
        const msg = (await this.rpc.request((id) => ({ type: 'writeFile', id, path, data: copy }), [copy.buffer], `writeFile(${path})`));
        if (!msg.ok) {
            throw new Error(msg.error ?? 'writeFile failed');
        }
    }
    /** List the entries in a VFS directory. */
    async listDir(path) {
        const msg = (await this.rpc.request((id) => ({ type: 'listDir', id, path }), undefined, `listDir(${path})`));
        return msg.entries;
    }
    /** Reset the Worker VFS writable layers (clears /tmp, /home/user). */
    async resetVfs() {
        const msg = (await this.rpc.request((id) => ({ type: 'resetVfs', id }), undefined, 'resetVfs()'));
        if (!msg.ok) {
            throw new Error(msg.error ?? 'resetVfs failed');
        }
    }
    /**
     * Send a single stdin byte to the Worker for a specific run.
     *
     * Used by the browser Worker client's `readAndSendByte()` helper
     * (shell `shellReadByte` response path).
     */
    sendStdinByte(id, byte) {
        this.rpc.notify({ type: 'stdin', id, byte });
    }
    /**
     * Tear down: cancel any pending boot, dispose the RPC channel (rejecting
     * all in-flight requests), and terminate the transport.
     *
     * Idempotent — safe to call multiple times.
     */
    async dispose(reason) {
        if (this.bootHandshake.currentState === 'booting') {
            this.bootHandshake.cancel(reason);
        }
        await this.rpc.dispose(reason);
    }
    /* ---------------------------------------------------------------- */
    /*  Internal — notification routing                                  */
    /* ---------------------------------------------------------------- */
    handleNotification(msg) {
        switch (msg.type) {
            case 'booted':
                this.bootHandshake.succeed();
                break;
            case 'bootError':
                this.bootHandshake.fail(msg.error);
                break;
            case 'stdout': {
                const cb = this.runCallbacks.get(msg.id);
                cb?.onStdout?.(msg.text);
                this.opts.onStdout?.(msg.id, msg.text);
                break;
            }
            case 'stderr': {
                const cb = this.runCallbacks.get(msg.id);
                cb?.onStderr?.(msg.text);
                this.opts.onStderr?.(msg.id, msg.text);
                break;
            }
            case 'stdinRequest': {
                const stdinCb = this.runCallbacks.get(msg.id);
                if (stdinCb?.onStdinRequest) {
                    stdinCb.onStdinRequest(msg.controlBuffer, msg.dataBuffer);
                }
                else {
                    this.opts.onStdinRequest?.(msg.id, msg.controlBuffer, msg.dataBuffer);
                }
                break;
            }
            case 'shellStdinRequest':
                this.opts.onShellStdinRequest?.(msg.controlBuffer, msg.dataBuffer);
                break;
            case 'shellOutput':
                this.opts.onShellOutput?.(msg.text);
                break;
            case 'shellWrite':
                this.opts.onShellWrite?.(msg.text);
                break;
            case 'shellClear':
                this.opts.onShellClear?.();
                break;
            case 'shellSetEcho':
                this.opts.onShellSetEcho?.(msg.enabled);
                break;
            case 'shellExclusiveStdin':
                this.opts.onShellExclusiveStdin?.(msg.enter);
                break;
            case 'shellReadByte':
                this.opts.onShellReadByte?.();
                break;
            case 'log': {
                if (this.opts.onLog) {
                    this.opts.onLog(msg.level, msg.args);
                }
                else {
                    console[msg.level](...msg.args);
                }
                break;
            }
            default:
                // Exhaustive guard — should not happen if protocol is correct.
                break;
        }
    }
}
/* ------------------------------------------------------------------ */
/*  Helpers                                                             */
/* ------------------------------------------------------------------ */
/**
 * Extract the correlation id from a Worker-to-Main terminal response.
 * Returns `undefined` for notification-only messages (boot events,
 * streaming chunks, shell I/O, logs).
 */
function extractResponseId(msg) {
    switch (msg.type) {
        case 'runResult':
        case 'getFileResult':
        case 'writeFileResult':
        case 'listDirResult':
        case 'resetVfsResult':
            return msg.id;
        default:
            return undefined;
    }
}
//# sourceMappingURL=worker-orchestrator.js.map