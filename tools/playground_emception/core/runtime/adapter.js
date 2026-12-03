/**
 * RuntimeAdapter.
 *
 * Plugs platform-specific primitives (worker spawn, manifest fetch, workspace
 * persistence, transferable detection) into the runtime-agnostic
 * `@emception/core` so the same orchestration code can run in browsers
 * (`@emception/browser`).
 *
 * The browser adapter wraps `Worker` + `fetch` + IndexedDB; the Node adapter
 * wraps `worker_threads` + `node:fs` + a fs-backed workspace store.
 *
 * Pure types — no runtime dependencies.
 */
export {};
//# sourceMappingURL=adapter.js.map