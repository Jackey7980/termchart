/**
 * Main-thread proxy client for the Worker-based toolchain.
 *
 * Thin shim over `WorkerOrchestrator` (emception).
 * This file contains only the browser-specific concerns:
 *   - SharedArrayBuffer stdin pump (feedStdin, feedShellStdin)
 *   - IOProvider wiring (xterm.js / TTYBridge)
 *   - Cleanup of SAB channels on terminate()
 *
 * All correlated request/response logic and notification routing live in
 * WorkerOrchestrator.
 */
import { WorkerOrchestrator, workerTransport } from '../core/index.js';
export class WorkerClient {
    orch;
    io;
    /** Shared-memory stdin channel used by shell-launched foreground WASI runs. */
    shellStdinChannel = null;
    /**
     * All currently-active SAB stdin channels (both per-run and shell),
     * tracked so terminate() can close them all.
     */
    activeStdinChannels = new Set();
    constructor(worker, io) {
        this.io = io;
        this.orch = new WorkerOrchestrator(workerTransport(worker), {
            onShellOutput: (t) => io.writeLine(t),
            onShellWrite: (t) => io.write(t),
            onShellClear: () => io.clear(),
            onShellSetEcho: (en) => io.setStdinEcho?.(en),
            onShellExclusiveStdin: (enter) => {
                if (!enter) {
                    if (this.shellStdinChannel) {
                        this.closeSharedChannel(this.shellStdinChannel);
                        this.activeStdinChannels.delete(this.shellStdinChannel);
                        this.shellStdinChannel = null;
                    }
                    io.setStdinEcho?.(false);
                    io.exitExclusiveStdin?.();
                }
            },
            onShellReadByte: () => this.readAndSendByte(),
            onShellStdinRequest: (ctrl, data) => this.feedShellStdin(ctrl, data),
            onLog: (level, args) => console[level](...args),
            onTransportError: (err) => console.error('[Emception:WorkerClient] Worker error:', err),
        });
    }
    /* ---------------------------------------------------------------- */
    /*  Boot                                                             */
    /* ---------------------------------------------------------------- */
    boot(manifestUrl, toolVersions) {
        return this.orch.boot(manifestUrl, {
            origin: self.location.origin,
            toolVersions,
        });
    }
    /* ---------------------------------------------------------------- */
    /*  ToolRunner-compatible API                                        */
    /* ---------------------------------------------------------------- */
    async run(tool, argv, options = {}) {
        return await this.orch.run(tool, argv, {
            env: options.env,
            cwd: options.cwd,
            onStdout: options.onStdout,
            onStderr: options.onStderr,
            wantStdin: !!options.stdin,
            onStdinRequest: options.stdin ? (ctrl, data) => this.feedStdin(ctrl, data, options.stdin) : undefined,
            hints: options.hints,
        });
    }
    async getFile(path) {
        return this.orch.getFile(path);
    }
    async writeFile(path, data) {
        return this.orch.writeFile(path, data);
    }
    async listDir(path) {
        return this.orch.listDir(path);
    }
    /** Reset the Worker VFS writable layers (clear /tmp, /home/user). */
    async resetVfs() {
        return this.orch.resetVfs();
    }
    /* ---------------------------------------------------------------- */
    /*  Cleanup                                                          */
    /* ---------------------------------------------------------------- */
    terminate() {
        // Close all active SAB channels so pending feed loops exit immediately.
        for (const ch of this.activeStdinChannels) {
            this.closeSharedChannel(ch);
        }
        this.activeStdinChannels.clear();
        this.shellStdinChannel = null;
        // Restore normal input mode.
        this.io.setStdinEcho?.(false);
        this.io.exitExclusiveStdin?.();
        // Dispose the orchestrator (terminates the worker transport).
        this.orch.dispose();
    }
    /* ---------------------------------------------------------------- */
    /*  SAB stdin pumps (browser-specific)                              */
    /* ---------------------------------------------------------------- */
    /**
     * Feed stdin bytes to the Worker for a specific run.
     * Called from the per-run onStdinRequest callback.
     */
    async feedStdin(controlBuffer, dataBuffer, stdinFn) {
        const channel = {
            control: new Int32Array(controlBuffer),
            data: new Uint8Array(dataBuffer),
        };
        this.activeStdinChannels.add(channel);
        // Enable exclusive stdin so the shell doesn't steal input.
        this.io.enterExclusiveStdin?.();
        this.io.setStdinEcho?.(true);
        const feed = async () => {
            while (this.activeStdinChannels.has(channel)) {
                const byteOrPromise = stdinFn();
                let byte;
                if (byteOrPromise !== null && typeof byteOrPromise === 'object' && 'then' in byteOrPromise) {
                    byte = await byteOrPromise;
                }
                else {
                    byte = byteOrPromise;
                }
                if (byte === null || byte === -1 || !this.activeStdinChannels.has(channel))
                    break;
                const wrote = await this.writeByteToSharedChannel(channel, byte);
                if (!wrote)
                    break;
            }
            this.io.setStdinEcho?.(false);
            this.io.exitExclusiveStdin?.();
            this.closeSharedChannel(channel);
            this.activeStdinChannels.delete(channel);
        };
        feed();
    }
    async feedShellStdin(controlBuffer, dataBuffer) {
        const channel = {
            control: new Int32Array(controlBuffer),
            data: new Uint8Array(dataBuffer),
        };
        this.shellStdinChannel = channel;
        this.activeStdinChannels.add(channel);
        this.io.enterExclusiveStdin?.();
        this.io.setStdinEcho?.(true);
        let lineBuf = '';
        let lineCursor = 0;
        const lineQueue = [];
        const nextByte = async () => {
            while (this.shellStdinChannel === channel) {
                if (lineQueue.length > 0) {
                    return lineQueue.shift();
                }
                const raw = this.io.readByteExclusive?.() ?? this.io.readByte();
                let byte;
                if (raw !== null && typeof raw === 'object' && 'then' in raw) {
                    byte = await raw;
                }
                else {
                    byte = raw;
                }
                if (byte === null || byte === -1) {
                    if (this.shellStdinChannel !== channel)
                        return null;
                    continue;
                }
                if (byte === 127 || byte === 8) {
                    if (lineCursor > 0) {
                        lineBuf = lineBuf.slice(0, lineCursor - 1) + lineBuf.slice(lineCursor);
                        lineCursor--;
                    }
                    continue;
                }
                if (byte === 13 || byte === 10) {
                    for (let i = 0; i < lineBuf.length; i++) {
                        lineQueue.push(lineBuf.charCodeAt(i));
                    }
                    lineQueue.push(10);
                    lineBuf = '';
                    lineCursor = 0;
                    return lineQueue.shift();
                }
                if (byte >= 32) {
                    const ch = String.fromCharCode(byte);
                    lineBuf = lineBuf.slice(0, lineCursor) + ch + lineBuf.slice(lineCursor);
                    lineCursor++;
                }
            }
            return null;
        };
        const feed = async () => {
            while (this.shellStdinChannel === channel) {
                const byte = await nextByte();
                if (byte === null)
                    break;
                const wrote = await this.writeByteToSharedChannel(channel, byte);
                if (!wrote)
                    break;
            }
            if (this.shellStdinChannel === channel) {
                this.io.setStdinEcho?.(false);
                this.io.exitExclusiveStdin?.();
                this.closeSharedChannel(channel);
                this.activeStdinChannels.delete(channel);
                this.shellStdinChannel = null;
            }
        };
        feed();
    }
    async writeByteToSharedChannel(channel, byte) {
        const readIndex = 0;
        const writeIndex = 1;
        const closedIndex = 2;
        const ringSize = channel.data.length;
        while (true) {
            if (Atomics.load(channel.control, closedIndex) === 1) {
                return false;
            }
            const read = Atomics.load(channel.control, readIndex);
            const write = Atomics.load(channel.control, writeIndex);
            const nextWrite = (write + 1) % ringSize;
            if (nextWrite !== read) {
                channel.data[write] = byte & 0xff;
                Atomics.store(channel.control, writeIndex, nextWrite);
                Atomics.notify(channel.control, writeIndex, 1);
                return true;
            }
            await new Promise((resolve) => setTimeout(resolve, 1));
        }
    }
    closeSharedChannel(channel) {
        const closedIndex = 2;
        const writeIndex = 1;
        Atomics.store(channel.control, closedIndex, 1);
        Atomics.notify(channel.control, writeIndex, 1);
    }
    /**
     * Read a byte from the IO provider and send it to the Worker for the shell.
     * Called from the onShellReadByte notification.
     */
    async readAndSendByte() {
        const result = this.io.readByte();
        let byte;
        if (result !== null && typeof result === 'object' && 'then' in result) {
            byte = await result;
        }
        else {
            byte = result;
        }
        if (byte !== null) {
            // Shell stdin uses id 0.
            this.orch.sendStdinByte(0, byte);
        }
    }
}
//# sourceMappingURL=worker-client.js.map