/**
 * WASM module loader with cache. Used by the tool runner to load Emscripten
 * JS glue (and optionally pre-compiled WebAssembly.Module) without re-fetching.
 */
const moduleFactoryCache = new Map();
const P = '[Emception:WasmLoader]';
/**
 * Load the Emscripten module factory for a given WASM path. Caches by path.
 * The factory is the default export of the Emscripten-generated .mjs glue.
 */
export async function loadModuleFactory(wasmPath, options) {
    const cached = moduleFactoryCache.get(wasmPath);
    if (cached) {
        console.log(`${P} loadModuleFactory: ${wasmPath} — CACHE HIT`);
        return cached;
    }
    const t0 = performance.now();
    const importFn = options.importFn ?? ((url) => import(/* @vite-ignore */ /* webpackIgnore: true */ url));
    let glueUrl = options.getGlueUrl(wasmPath);
    console.log(`${P} loadModuleFactory: ${wasmPath} — importing glue from ${glueUrl}...`);
    // If a patchGlueContent transform is provided, fetch the glue source,
    // apply the patch, and create a new blob URL to import from.
    if (options.patchGlueContent) {
        try {
            const resp = await fetch(glueUrl);
            if (!resp.ok)
                throw new Error(`HTTP ${resp.status}`);
            let source = await resp.text();
            source = options.patchGlueContent(source);
            const blob = new Blob([source], { type: 'application/javascript' });
            glueUrl = URL.createObjectURL(blob);
            console.log(`${P}   Glue patched at runtime, new blob URL created`);
        }
        catch (err) {
            console.warn(`${P}   Failed to patch glue content, using original:`, err);
        }
    }
    let factory;
    try {
        const tImport = performance.now();
        const mod = await importFn(glueUrl);
        console.log(`${P}   Glue JS imported in ${(performance.now() - tImport).toFixed(1)}ms`);
        const fn = mod.default
            ?? mod.createModule;
        if (typeof fn !== 'function') {
            const keys = Object.keys(mod).join(', ') || '(none)';
            console.error(`${P}   Glue at ${glueUrl} did not export a factory. Found keys: ${keys}`);
            throw new Error(`WASM glue at ${glueUrl} did not export a factory function. ` +
                `Found keys: ${keys}`);
        }
        factory = fn;
    }
    catch (err) {
        console.error(`${P} ❌ Failed to load WASM module factory for ${wasmPath}:`, err);
        throw new Error(`Could not load WASM module at ${glueUrl}: ${err instanceof Error ? err.message : String(err)}`);
    }
    moduleFactoryCache.set(wasmPath, factory);
    console.log(`${P} loadModuleFactory: ${wasmPath} — ready in ${(performance.now() - t0).toFixed(1)}ms`);
    return factory;
}
/** Clear the module factory cache (e.g. for tests or manifest updates). */
export function clearModuleCache() {
    moduleFactoryCache.clear();
}
//# sourceMappingURL=wasm-module.js.map