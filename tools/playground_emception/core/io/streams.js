/**
 * Stream normalizers — convert the various `StdinInput` /
 * `StdoutSink` shapes accepted by RunOptions into canonical WHATWG streams
 * that the worker / tool runner can consume uniformly.
 *
 * Lives in @emception/core because both browser and node need the same
 * normalization. xterm-flavored shapes (`{ xterm }`) are NOT handled here —
 * @emception/xterm provides an adapter that wraps a Terminal into a
 * Readable/Writable byte stream and then passes the result through these
 * helpers.
 *
 * SSR-safe: only uses ReadableStream / WritableStream (available in Node 18+
 * and every modern browser) and TextEncoder. No DOM types.
 */
const encoder = new TextEncoder();
const toBytes = (data) => (typeof data === 'string' ? encoder.encode(data) : data);
/** Empty stdin (used for `'none'` and missing input). */
function emptyReadable() {
    return new ReadableStream({
        start(controller) {
            controller.close();
        },
    });
}
/** Wrap a single string/bytes value into a one-chunk readable. */
function singleChunkReadable(data) {
    return new ReadableStream({
        start(controller) {
            controller.enqueue(toBytes(data));
            controller.close();
        },
    });
}
/** Wrap an AsyncIterable of string/bytes chunks. */
function asyncIterableReadable(it) {
    const iter = it[Symbol.asyncIterator]();
    return new ReadableStream({
        async pull(controller) {
            try {
                const { value, done } = await iter.next();
                if (done) {
                    controller.close();
                    return;
                }
                controller.enqueue(toBytes(value));
            }
            catch (err) {
                controller.error(err);
            }
        },
    });
}
/** Wrap a pull-style callback `() => chunk | null | Promise<...>`. */
function callbackReadable(fn) {
    return new ReadableStream({
        async pull(controller) {
            try {
                const value = await fn();
                if (value === null) {
                    controller.close();
                    return;
                }
                controller.enqueue(toBytes(value));
            }
            catch (err) {
                controller.error(err);
            }
        },
    });
}
/**
 * Normalize any `StdinInput` shape into a `ReadableStream<Uint8Array>`.
 *
 * Falls back to an empty stream for `undefined` / `'none'`. The xterm shape
 * is rejected here — @emception/xterm must convert it first.
 */
export function normalizeStdin(input) {
    if (input == null || input === 'none')
        return emptyReadable();
    if (typeof input === 'string' || input instanceof Uint8Array)
        return singleChunkReadable(input);
    if (typeof input === 'function')
        return callbackReadable(input);
    if (typeof input.getReader === 'function')
        return input;
    if (typeof input[Symbol.asyncIterator] === 'function') {
        return asyncIterableReadable(input);
    }
    throw new TypeError('normalizeStdin: unsupported StdinInput shape');
}
function captureWritable() {
    const chunks = [];
    const writable = new WritableStream({
        write(chunk) {
            chunks.push(chunk);
        },
    });
    return {
        writable,
        collect() {
            let total = 0;
            for (const c of chunks)
                total += c.byteLength;
            const out = new Uint8Array(total);
            let off = 0;
            for (const c of chunks) {
                out.set(c, off);
                off += c.byteLength;
            }
            return out;
        },
    };
}
function discardWritable() {
    return {
        writable: new WritableStream({ write() { } }),
        collect: () => null,
    };
}
function callbackWritable(fn) {
    return {
        writable: new WritableStream({
            async write(chunk) {
                await fn(chunk);
            },
        }),
        collect: () => null,
    };
}
/**
 * Normalize any `StdoutSink` shape into a `WritableStream<Uint8Array>`
 * (plus an optional `collect()` for `'capture'` mode).
 *
 * Falls back to a discard sink for `undefined`. The xterm sink shape
 * is rejected here — @emception/xterm must convert it first.
 */
export function normalizeStdout(sink) {
    if (sink == null || sink === 'none')
        return discardWritable();
    if (sink === 'capture')
        return captureWritable();
    if (typeof sink === 'function')
        return callbackWritable(sink);
    if (typeof sink.getWriter === 'function') {
        return { writable: sink, collect: () => null };
    }
    throw new TypeError('normalizeStdout: unsupported StdoutSink shape');
}
/** Decode collected stdout/stderr bytes into a string (UTF-8, lossy). */
export function decodeCollected(bytes) {
    if (!bytes || bytes.byteLength === 0)
        return '';
    return new TextDecoder('utf-8', { fatal: false }).decode(bytes);
}
//# sourceMappingURL=streams.js.map