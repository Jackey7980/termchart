// Typed tools surface.
//
// TOOL_REGISTRY enumerates every tool callable through em.run(). The ToolName
// union is derived from the registry so consumers get autocomplete and bad
// names become compile-time errors. The Tools interface gives a typed
// `em.tools.<tool>(args, opts)` shorthand that just delegates to em.run().
//
// The registry is a pure data table; no behavior, no DOM, no runtime deps —
// safe to import from any package and any environment.
export const TOOL_REGISTRY = {
    clang: {
        name: 'clang',
        bundles: ['llvm'],
        description: 'C compiler driver (LLVM/clang).',
    },
    'clang++': {
        name: 'clang++',
        bundles: ['llvm'],
        description: 'C++ compiler driver (LLVM/clang).',
    },
    'wasm-ld': {
        name: 'wasm-ld',
        bundles: ['llvm'],
        description: 'WebAssembly linker (LLVM lld).',
    },
    emcc: {
        name: 'emcc',
        bundles: ['llvm'],
        description: 'Emscripten C compiler driver.',
    },
    'em++': {
        name: 'em++',
        bundles: ['llvm'],
        description: 'Emscripten C++ compiler driver.',
    },
    cmake: {
        name: 'cmake',
        bundles: ['cmake'],
        description: 'Cross-platform build-system generator.',
    },
    python3: {
        name: 'python3',
        bundles: ['cpython'],
        description: 'CPython 3 interpreter.',
    },
};
/**
 * Build a `Tools` object that delegates each property to a single
 * `run(name, argv, opts)` function. Runtime adapters use this to expose the
 * typed surface without hand-writing one wrapper per tool.
 */
export function createTools(run) {
    const out = {};
    for (const key of Object.keys(TOOL_REGISTRY)) {
        out[key] = (argv, opts) => run(key, argv, opts);
    }
    return out;
}
//# sourceMappingURL=tools.js.map