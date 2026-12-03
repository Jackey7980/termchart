/**
 * Cancellation primitives.
 *
 * Runtime-agnostic helpers that wrap an in-flight tool invocation with a
 * `timeoutMs` deadline and/or an `AbortSignal`. The helper resolves with
 * a discriminated outcome so both Browser and Node adapters share the
 * same termination semantics:
 *
 *   - `kind: 'ok'`     → the underlying promise settled in time.
 *   - `kind: 'timeout'`→ `timeoutMs` elapsed first; cleanup ran.
 *   - `kind: 'abort'` → caller's `AbortSignal` fired first; cleanup ran.
 *
 * The caller supplies a `cleanup` callback (typically: terminate the WASM
 * tool instance / worker thread) which is invoked exactly once on the
 * losing path. The helper does NOT mutate the underlying promise — it
 * just stops waiting for it. Adapters are responsible for tearing the
 * tool down inside `cleanup` so the next `run()` gets a fresh instance.
 *
 * Lives in `@emception/core` so test harnesses, adapters, and the test
 * engine all dispatch on the same outcome shape; no DOM, no Node APIs.
 */
import { TimeoutError } from '../errors.js';
/**
 * Race `op` against `timeoutMs` and `signal`. Returns a discriminated
 * outcome describing which side won. The outcome always carries
 * `durationMs` (wall-clock from entry to resolution).
 */
export async function withCancellation(op, opts = {}) {
    const { timeoutMs, signal, cleanup, now = Date.now } = opts;
    const start = now();
    if (signal?.aborted) {
        await safeCleanup(cleanup);
        return {
            kind: 'abort',
            durationMs: 0,
            reason: signal.reason,
        };
    }
    let timer;
    let abortHandler;
    try {
        return await new Promise((resolve) => {
            let settled = false;
            const finish = (outcome) => {
                if (settled)
                    return;
                settled = true;
                resolve(outcome);
            };
            op.then((value) => finish({ kind: 'ok', value, durationMs: now() - start }), 
            // Surface op rejections as a thrown error to keep symmetry with
            // a normal `await op` — adapters usually want stack-trace fidelity
            // when the tool crashes vs. when the deadline expired.
            (err) => {
                if (settled)
                    return;
                settled = true;
                resolve(Promise.reject(err));
            });
            if (typeof timeoutMs === 'number' && timeoutMs > 0) {
                timer = setTimeout(() => {
                    void safeCleanup(cleanup).then(() => {
                        finish({
                            kind: 'timeout',
                            durationMs: now() - start,
                            timeoutMs,
                        });
                    });
                }, timeoutMs);
            }
            if (signal) {
                abortHandler = () => {
                    void safeCleanup(cleanup).then(() => {
                        finish({
                            kind: 'abort',
                            durationMs: now() - start,
                            reason: signal.reason,
                        });
                    });
                };
                signal.addEventListener('abort', abortHandler, { once: true });
            }
        });
    }
    finally {
        if (timer !== undefined)
            clearTimeout(timer);
        if (signal && abortHandler)
            signal.removeEventListener('abort', abortHandler);
    }
}
/**
 * Convenience wrapper: throws `TimeoutError` on timeout, re-throws
 * `signal.reason` on abort, and returns the value on success. Useful
 * for callers that don't want to switch on the discriminated outcome.
 */
export async function withTimeoutOrThrow(op, opts = {}) {
    const outcome = await withCancellation(op, opts);
    switch (outcome.kind) {
        case 'ok':
            return outcome.value;
        case 'timeout':
            throw new TimeoutError(`Operation exceeded ${outcome.timeoutMs}ms (ran ${outcome.durationMs}ms before cleanup).`);
        case 'abort':
            // Preserve the caller's reason verbatim (DOMException, Error, string, …).
            throw outcome.reason ?? new Error('Operation aborted.');
    }
}
async function safeCleanup(cleanup) {
    if (!cleanup)
        return;
    try {
        await cleanup();
    }
    catch {
        // Cleanup failures are intentionally swallowed: the caller is already
        // on a losing path (timeout / abort) and we don't want to mask the
        // termination reason with a teardown error.
    }
}
//# sourceMappingURL=cancellation.js.map