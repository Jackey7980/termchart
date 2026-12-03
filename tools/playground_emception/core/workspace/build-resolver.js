/**
 * Build config resolver.
 *
 * Resolves a final, flat `WorkspaceBuildConfig` from three optional layers,
 * lowest precedence first:
 *
 *   1. Preset defaults (e.g. `cpp` -> `clang++ -std=c++20`).
 *   2. Workspace persisted config (`.emception/build.json`).
 *   3. Call-site overrides (`compileAndRun({ build, flags, sources })`).
 *
 * Merge rules:
 *   - Arrays concat + dedup (preserve insertion order).
 *   - Scalars overwrite (later wins).
 *   - Records (`defines`, `env`, `cmake`) merge by key, later wins.
 *
 * Throws `BuildConfigError` (re-exported from @emception/core/errors) on
 * impossible combos (e.g. cmake + sources both set).
 */
import { BUILD_PRESETS } from '../build-presets.js';
import { BuildConfigError } from '../errors.js';
import { ToolchainPreset } from '../types.js';
function dedup(arr) {
    const seen = new Set();
    const out = [];
    for (const v of arr) {
        if (!seen.has(v)) {
            seen.add(v);
            out.push(v);
        }
    }
    return out;
}
function mergeArrays(a, b) {
    if (!a && !b)
        return undefined;
    return dedup([...(a ?? []), ...(b ?? [])]);
}
function mergeRecord(a, b) {
    if (!a && !b)
        return undefined;
    return { ...(a ?? {}), ...(b ?? {}) };
}
function isNativeKind(toolchain) {
    return toolchain !== ToolchainPreset.CMake && toolchain !== ToolchainPreset.Python;
}
function mergeLayer(base, layer) {
    if (layer.toolchain !== undefined && layer.toolchain !== base.toolchain) {
        throw new BuildConfigError(`resolveBuild: cannot merge build configs of different toolchains ('${base.toolchain}' and '${layer.toolchain}'). Use the same toolchain for workspace and callsite overrides.`);
    }
    if (isNativeKind(base.toolchain)) {
        const l = layer;
        return {
            toolchain: base.toolchain,
            compiler: l.compiler ?? base.compiler,
            flags: mergeArrays(base.flags, l.flags),
            ldflags: mergeArrays(base.ldflags, l.ldflags),
            defines: mergeRecord(base.defines, l.defines),
            includePaths: mergeArrays(base.includePaths, l.includePaths),
            libPaths: mergeArrays(base.libPaths, l.libPaths),
            libs: mergeArrays(base.libs, l.libs),
            sources: mergeArrays(base.sources, l.sources),
            output: l.output ?? base.output,
            env: mergeRecord(base.env, l.env),
        };
    }
    else if (base.toolchain === ToolchainPreset.CMake) {
        const l = layer;
        return {
            toolchain: ToolchainPreset.CMake,
            sourceDir: l.sourceDir ?? base.sourceDir,
            buildDir: l.buildDir ?? base.buildDir,
            configureArgs: mergeArrays(base.configureArgs, l.configureArgs),
            buildArgs: mergeArrays(base.buildArgs, l.buildArgs),
            targets: mergeArrays(base.targets, l.targets),
            env: mergeRecord(base.env, l.env),
        };
    }
    else {
        const l = layer;
        return { toolchain: ToolchainPreset.Python, env: mergeRecord(base.env, l.env) };
    }
}
/** Resolve the final build config given the three optional layers. */
export function resolveBuild(input) {
    const presetBuild = input.preset ? BUILD_PRESETS[input.preset] : { toolchain: ToolchainPreset.CPP };
    if (!presetBuild) {
        throw new BuildConfigError(`resolveBuild: unknown toolchain preset '${input.preset}'.`);
    }
    const merged = [input.workspace ?? {}, input.callsite ?? {}].reduce(mergeLayer, presetBuild);
    validate(merged);
    return merged;
}
function validate(b) {
    if (b.toolchain === ToolchainPreset.CMake && b.targets && b.targets.length > 0) {
        const empty = b.targets.find((t) => typeof t !== 'string' || t.trim() === '');
        if (empty !== undefined) {
            throw new BuildConfigError('resolveBuild: `targets` entries must be non-empty strings (CMake target names).');
        }
    }
    if (isNativeKind(b.toolchain) && b.compiler && !['clang', 'clang++', 'emcc', 'em++'].includes(b.compiler)) {
        throw new BuildConfigError(`resolveBuild: unknown compiler '${b.compiler}'.`);
    }
}
//# sourceMappingURL=build-resolver.js.map