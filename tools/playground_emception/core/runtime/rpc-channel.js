/**
 * RpcChannel.
 *
 * Thin transport-agnostic wrapper that pairs a `RequestCorrelator` with a
 * postMessage-style channel (Web Worker, Node `MessagePort`, anything with
 * `postMessage(msg)` + a message subscription). Knows how to:
 *
 *   - Allocate an id, post a request envelope, await the matching reply.
 *   - Route incoming envelopes either to the correlator (terminal responses)
 *     or to a caller-supplied notification handler (streaming/incremental
 *     messages — stdout chunks, stdin requests, log forwards).
 *   - Tear down: terminate the channel (if it has `terminate()`), unsubscribe
 *     the listener, and dispose the correlator (rejecting any in-flight
 *     requests).
 *
 * Out of scope:
 *   - Knowing the message schema. Caller supplies request type, response type,
 *     and a `responseId` extractor that returns the correlation id (or
 *     `undefined` for notifications).
 *
 * Validated with real `node:worker_threads` `MessageChannel`s — no mocks.
 */
import { CorrelatorDisposedError, RequestCorrelator } from './request-correlator.js';
/**
 * Generic request/response channel built on top of `RequestCorrelator`.
 *
 * Typical use:
 *
 * ```ts
 * const rpc = new RpcChannel<MyMsg, MyMsg>(transport, {
 *   responseId: (m) => (m.kind === 'response' ? m.id : undefined),
 *   onNotification: (m) => routeNotification(m),
 * });
 * const reply = await rpc.request((id) => ({ kind: 'request', id, op: 'foo' }));
 * await rpc.dispose();
 * ```
 */
export class RpcChannel {
    transport;
    correlator;
    unsubscribe;
    opts;
    disposed = false;
    constructor(transport, opts) {
        this.transport = transport;
        this.opts = opts;
        this.correlator = new RequestCorrelator({ startId: opts.startId });
        this.unsubscribe = transport.onMessage((raw) => {
            const msg = raw;
            const id = opts.responseId(msg);
            if (id !== undefined) {
                this.correlator.complete(id, msg);
            }
            else {
                opts.onNotification?.(msg);
            }
        });
    }
    /** Number of in-flight requests awaiting a response. */
    get inFlightCount() {
        return this.correlator.pendingCount;
    }
    get isDisposed() {
        return this.disposed;
    }
    /**
     * Issue a request and await its terminal response.
     *
     * The `build` callback receives the freshly allocated id so the caller can
     * embed it in the request envelope. Optional `transfer` array is forwarded
     * to `postMessage` for zero-copy ArrayBuffer / MessagePort handoff.
     */
    async request(build, transfer, label) {
        if (this.disposed) {
            throw new CorrelatorDisposedError('Cannot issue request: RpcChannel already disposed.');
        }
        const { id, promise } = this.correlator.allocate(label);
        this.transport.postMessage(build(id), transfer);
        return promise;
    }
    /**
     * Send a fire-and-forget message (no correlation id, no response). Useful
     * for notifications back to the worker (e.g. stdin bytes, cancellation
     * signals).
     */
    notify(message, transfer) {
        if (this.disposed) {
            throw new CorrelatorDisposedError('Cannot notify: RpcChannel already disposed.');
        }
        this.transport.postMessage(message, transfer);
    }
    /**
     * Surface a transport-level error (caller wires this from Worker `onerror`
     * / MessagePort `messageerror`). Routes through `onTransportError`.
     */
    reportTransportError(error) {
        if (this.opts.onTransportError) {
            this.opts.onTransportError(error);
        }
        else {
            console.error('[Emception:RpcChannel] transport error', error);
        }
    }
    /**
     * Tear down: unsubscribe the listener, dispose the correlator (rejecting
     * every in-flight request), and call `transport.terminate()` if available.
     * Idempotent.
     */
    async dispose(reason) {
        if (this.disposed)
            return;
        this.disposed = true;
        this.unsubscribe();
        this.correlator.dispose(reason);
        if (this.transport.terminate) {
            await this.transport.terminate();
        }
    }
}
/* ------------------------------------------------------------------------- */
/*  Transport adapters                                                        */
/* ------------------------------------------------------------------------- */
/**
 * Wrap a Web `Worker` (or anything with `postMessage` + `addEventListener`)
 * as an `RpcTransport`. Subscribes via `addEventListener('message', …)` and
 * returns a matching `removeEventListener` unsubscribe.
 */
export function workerTransport(worker) {
    return {
        postMessage(message, transfer) {
            worker.postMessage(message, (transfer ?? []));
        },
        onMessage(handler) {
            const listener = (ev) => handler(ev.data);
            worker.addEventListener('message', listener);
            return () => worker.removeEventListener('message', listener);
        },
        terminate: worker.terminate ? () => worker.terminate() : undefined,
    };
}
/**
 * Wrap a Node `MessagePort` (from `node:worker_threads`) as an `RpcTransport`.
 * Subscribes via `port.on('message', …)` and returns an `off('message', …)`
 * unsubscribe; calls `port.close()` on terminate.
 */
export function messagePortTransport(port) {
    return {
        postMessage(message, transfer) {
            port.postMessage(message, transfer);
        },
        onMessage(handler) {
            const listener = (msg) => handler(msg);
            port.on('message', listener);
            return () => port.off('message', listener);
        },
        terminate: () => port.close(),
    };
}
//# sourceMappingURL=rpc-channel.js.map