// Shared kebab↔camel + DOM-event-name conventions.
//
// The webcomponent (`<emception-run kebab-attr>`) and the React component
// (`<EmceptionRun camelProp>`) both ultimately funnel into the same
// `normalizeViewConfig()` validator, but the *attribute* layer
// each consumes diverges:
//
//   - HTML attrs are kebab-case strings; booleans are presence-only or
//     "true"/"false"; nested values must be flattened.
//   - React props are camelCase JS values; booleans are real booleans;
//     nested objects pass through as-is.
//
// Centralizing the kebab↔camel conversion + the flat-attr → structured
// `ViewConfigInput` mapping here means both adapters consume one canonical
// schema. The same module also pins the DOM event-name registry
// (`emception-*`) so the webcomponent can derive CustomEvent names
// straight from the `EmceptionEventName` union without drift.
//
// Pure core: no DOM, no React, no Node. Inputs are plain string maps;
// outputs are plain JS objects.
// ─────────────── kebab ⇄ camel ───────────────
/** `'foo-bar-baz'` → `'fooBarBaz'`. Idempotent on already-camel input. */
export function kebabToCamel(s) {
    return s.replace(/-([a-z0-9])/g, (_, c) => c.toUpperCase());
}
/** `'fooBarBaz'` → `'foo-bar-baz'`. Idempotent on already-kebab input. */
export function camelToKebab(s) {
    return s.replace(/[A-Z]/g, (c) => '-' + c.toLowerCase());
}
/**
 * Parse an HTML-attribute value into a boolean per the
 * "presence = true, absence = false, explicit `'false'` = false" rule.
 *
 * - `null`/`undefined`        → `false` (attr not set)
 * - `''` (empty string)       → `true`  (attr present, no value)
 * - `'false'`/`'0'`/`'no'`    → `false`
 * - anything else             → `true`
 */
export function parseBooleanAttr(value) {
    if (value == null)
        return false;
    if (value === '')
        return true;
    const v = value.trim().toLowerCase();
    return v !== 'false' && v !== '0' && v !== 'no';
}
/** Parse a comma- or whitespace-separated list (e.g. `cflags="-O2 -Wall"`). */
export function parseListAttr(value) {
    if (value == null)
        return undefined;
    const parts = value.split(/[\s,]+/).filter(Boolean);
    return parts.length > 0 ? parts : undefined;
}
// ─────────────── DOM event names ───────────────
/**
 * Stable mapping from internal `EmceptionEventName` (lowercase, possibly
 * hyphenated already) to the DOM `CustomEvent` name the webcomponent
 * dispatches. All names are prefixed with `'emception-'`.
 *
 * This is a value (not a type-only) so it can be enumerated at runtime by
 * the webcomponent to wire one DOM listener per event.
 */
export const EVENT_DOM_NAMES = {
    progress: 'emception-progress',
    ready: 'emception-ready',
    'bundle-loaded': 'emception-bundle-loaded',
    stdout: 'emception-stdout',
    stderr: 'emception-stderr',
    exit: 'emception-exit',
    'test-case': 'emception-test-case',
    'test-report': 'emception-test-report',
};
/** `domEventNameFor('test-case') === 'emception-test-case'`. */
export function domEventNameFor(name) {
    return EVENT_DOM_NAMES[name];
}
/**
 * Single source of truth for which attributes both adapters honor and
 * how each maps into `ViewConfigInput`. Webcomponent reads kebab keys
 * directly; React converts camel props via `camelToKebab` first.
 */
export const ATTRIBUTE_SCHEMA = {
    // Top-level config.
    preset: { target: 'preset', kind: 'string' },
    'manifest-url': { target: 'manifestUrl', kind: 'string' },
    workspace: { target: 'workspace', kind: 'string' },
    source: { target: 'source', kind: 'string' },
    'seed-url': { target: 'seedUrl', kind: 'string' },
    'build-url': { target: 'buildUrl', kind: 'string' },
    'seed-policy': {
        target: 'seedPolicy',
        kind: 'enum',
        values: ['once', 'merge', 'overwrite'],
    },
    autorun: { target: 'autorun', kind: 'boolean' },
    canvas: { target: 'canvas', kind: 'boolean' },
    'show-hidden': { target: 'showHidden', kind: 'boolean' },
    'show-solution': { target: 'showSolution', kind: 'boolean' },
    // Build-config flatteners.
    output: { target: 'workspace.output', kind: 'string' },
    flags: { target: 'workspace.flags', kind: 'list' },
    ldflags: { target: 'workspace.ldflags', kind: 'list' },
    libs: { target: 'workspace.libs', kind: 'list' },
    'include-paths': { target: 'workspace.includePaths', kind: 'list' },
    'lib-paths': { target: 'workspace.libPaths', kind: 'list' },
};
/**
 * Parse a flat string-attribute map (kebab keys) into a `ViewConfigInput`.
 *
 * - Booleans use `parseBooleanAttr` semantics.
 * - List attributes split on whitespace / commas.
 * - Enum attributes are validated case-insensitively; bad values throw.
 * - Build-related attributes are folded into `workspace` directly even when
 *   `workspace` itself isn't set (the validator will invent a name).
 *
 * Returns the partial `ViewConfigInput`; callers should hand it straight
 * to `normalizeViewConfig`.
 */
export function parseAttributesToInput(attrs, opts = {}) {
    const out = {};
    for (const [rawName, value] of Object.entries(attrs)) {
        if (value === undefined)
            continue;
        // `Object.hasOwn` blocks lookups for keys like 'constructor' or
        // 'toString' that would otherwise resolve to Object.prototype
        // members and look like valid schema entries.
        const spec = Object.hasOwn(ATTRIBUTE_SCHEMA, rawName) ? ATTRIBUTE_SCHEMA[rawName] : undefined;
        if (!spec) {
            opts.onUnknown?.(rawName, value ?? '');
            continue;
        }
        const parsed = parseValue(rawName, value, spec);
        if (parsed === undefined)
            continue;
        setPath(out, spec.target, parsed);
    }
    return out;
}
// ─────────────── helpers ───────────────
function parseValue(name, value, spec) {
    switch (spec.kind) {
        case 'boolean':
            return parseBooleanAttr(value);
        case 'list':
            return parseListAttr(value);
        case 'string':
            return value === null || value === '' ? undefined : value;
        case 'enum': {
            if (value === null || value === '')
                return undefined;
            const lower = value.toLowerCase();
            if (!spec.values || !spec.values.includes(lower)) {
                throw new RangeError(`Attribute '${name}': expected one of ${spec.values?.join(', ') ?? '(none)'}, got '${value}'.`);
            }
            return lower;
        }
    }
}
/**
 * Set `obj[a.b.c] = value`, creating intermediate plain objects. Pure helper
 * — never inspects prototypes, so safe against prototype pollution from
 * crafted attribute names (we also gate via the schema, so attacker-supplied
 * names can't even reach this function).
 */
function setPath(obj, dotted, value) {
    const parts = dotted.split('.');
    let cur = obj;
    for (let i = 0; i < parts.length - 1; i++) {
        const key = parts[i];
        const next = cur[key];
        if (next == null || typeof next !== 'object') {
            const fresh = {};
            cur[key] = fresh;
            cur = fresh;
        }
        else {
            cur = next;
        }
    }
    cur[parts[parts.length - 1]] = value;
}
//# sourceMappingURL=adapters.js.map