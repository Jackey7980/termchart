// @emception/core — runtime-agnostic surface.
// Public surface (pure VFS / TTY / worker-protocol types).
export * from './build-presets.js';
export * from './errors.js';
export * from './events.js';
export * from './tools.js';
export * from './types.js';
export * from './workspace-config.js';
export * from './workspace-presets.js';
// Subsystem namespaces (full surface).
export * as io from './io/index.js';
export * as runtime from './runtime/index.js';
export * as testing from './testing/index.js';
export * as tty from './tty/index.js';
export * as ui from './ui/index.js';
export * as vfs from './vfs/index.js';
export * as workerProtocol from './worker-protocol.js';
export * as workspace from './workspace/index.js';
// Top-level exports for the most commonly imported helpers.
export { decodeCollected, normalizeStdin, normalizeStdout } from './io/streams.js';
export { BootCancelledError, BootError, BootHandshake } from './runtime/boot-handshake.js';
export { withCancellation, withTimeoutOrThrow } from './runtime/cancellation.js';
export { assertCanvasUnsupported, assertNoBrowserOnlyFeatures, assertXtermStdinUnsupported, looksLikeCanvas, looksLikeXtermTerminal } from './runtime/feature-guards.js';
export { CorrelatorDisposedError, RequestCorrelator } from './runtime/request-correlator.js';
export { messagePortTransport, RpcChannel, workerTransport } from './runtime/rpc-channel.js';
export { assertToolResult, isToolResult } from './runtime/tool-result.js';
export { WorkerOrchestrator } from './runtime/worker-orchestrator.js';
export { compileMatcher, queryClangAst, runMatcher } from './testing/clang-query/matcher.js';
export { parseDoctestConsole } from './testing/doctest/parse.js';
export { runTests } from './testing/engine.js';
export { HeadlessIOProvider } from './tty/headless.js';
export { LineBuffer } from './tty/line-buffer.js';
export { ATTRIBUTE_SCHEMA, camelToKebab, domEventNameFor, EVENT_DOM_NAMES, kebabToCamel, parseAttributesToInput, parseBooleanAttr, parseListAttr } from './ui/adapters.js';
export { diffViewConfigs, normalizeViewConfig, toAttributes } from './ui/config.js';
export { OverlayFS } from './vfs/overlay.js';
export { resolveBuild } from './workspace/build-resolver.js';
export { buildArgv } from './workspace/compile-argv.js';
export { hashSeed, normalizeSeedEntry } from './workspace/seed.js';
export { createMemoryWorkspaceManager, MemoryWorkspaceManager } from './workspace/store-memory.js';
//# sourceMappingURL=index.js.map