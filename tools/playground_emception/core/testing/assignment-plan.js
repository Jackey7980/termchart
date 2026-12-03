/**
 * CodingAssignmentContent (v1 backend DTO) → emception TestPlan mapper.
 *
 * Pure data transformation: no EmceptionAPI dependency, no IO. The caller
 * (Task 11 grader IDE) writes each {@link GeneratedFile} into the workspace
 * and feeds the {@link TestPlan} to `EmceptionAPI.runTests`.
 *
 * Wire shape mirrors the v1 backend DTOs under
 * `apps/api/.../Models/CodingAssignmentContent/` (PascalCase JSON field names
 * per Task 1 learnings — EXCEPT the lowercase `kind` discriminator and the
 * lowercase `FunctionParameterType` enum values serialized via
 * `CamelCaseEnumConverter`).
 *
 * The harness generator (`functional/harness.ts`, Task 6) consumes a
 * camelCase descriptor with PascalCase `type` enum values; this mapper
 * performs both transforms.
 */
import { generateDoctestHarness, } from './functional/harness.js';
// --- Internals ---------------------------------------------------------------
/** Emception workspace mount path (per Task 5 learnings). */
const WORKSPACE_MOUNT = '/home/user';
/**
 * Capitalize a lowercase wire enum value to match the harness's PascalCase
 * `FunctionParameterType` union. Single-purpose: do not generalize.
 */
function capitalize(s) {
    return s.charAt(0).toUpperCase() + s.slice(1).toLowerCase();
}
/** Map a wire FunctionParameter → harness descriptor FunctionParameter. */
function toHarnessParam(wire) {
    return {
        type: capitalize(wire.Type),
        content: wire.Content,
    };
}
/**
 * Convert one wire Test → one plan TestCase, recording any generated harness.
 *
 * `index` is the position of `test` within the concatenated test list — it
 * seeds the harness filename + doctest TEST_CASE name uniqueness.
 */
function mapTest(test, index, generatedFiles) {
    switch (test.kind) {
        case 'standard':
            return {
                kind: 'stdio',
                stdin: test.Stdin ?? '',
                expectedStdout: test.Stdout,
                // undefined → engine's matcher skips stderr/exit checks.
                expectedStderr: test.Stderr === undefined ? undefined : test.Stderr,
                expectedExit: test.ExitCode,
                weight: test.Weight,
                name: test.Name,
            };
        case 'functional': {
            // Metis M5: 0-case group is invalid (avoids divide-by-zero below
            // AND matches the upstream DTO's `required` Cases). The harness
            // also enforces this at its own boundary.
            if (test.Cases.length === 0) {
                throw new Error('FunctionalTestGroup requires \u22651 case');
            }
            const fn = test.Function;
            const signature = {
                functionName: fn.FunctionName,
                parameters: (fn.Parameters ?? []).map((p) => ({ ...toHarnessParam(p), name: p.Name })),
                returnType: toHarnessParam(fn.ReturnType),
            };
            const cases = test.Cases.map((c) => ({
                Inputs: c.Inputs.map(toHarnessParam),
                Expected: toHarnessParam(c.Expected),
            }));
            const harness = generateDoctestHarness(signature, cases, { index, name: test.Name });
            const path = `${WORKSPACE_MOUNT}/${harness.filename}`;
            generatedFiles.push({ path, content: harness.source });
            // ponytail: equal-split per case; per-case weight deferred.
            // Weight 0 is valid (compiles + runs, contributes 0 to score).
            const caseWeight = test.Weight === undefined ? undefined : test.Weight / test.Cases.length;
            return {
                kind: 'doctest',
                sourceFiles: [path],
                weight: caseWeight,
                name: test.Name,
            };
        }
        default: {
            // Exhaustiveness guard — runtime safety against hand-built input
            // smuggling a non-v1 kind past TS.
            const _exhaustive = test;
            throw new Error(`Unsupported test kind: ${String(_exhaustive.kind ?? _exhaustive)}`);
        }
    }
}
// --- Public API --------------------------------------------------------------
/**
 * Build an emception {@link TestPlan} from a v1 {@link CodingAssignmentContent}.
 *
 * - `'public-only'` mode uses only `Tests.Public[]` (student-visible grading).
 * - `'full'` mode concatenates `Tests.Public[] + Tests.Private[]` (full grading).
 *
 * For each `StandardTest` → one `'stdio'` case. For each `FunctionalTestGroup`
 * → one generated `.cpp` harness (collected in `generatedFiles`) with N CHECK
 * blocks + one `'doctest'` case referencing it. The group's `Weight` is split
 * equally across cases (lazy default; per-case weight deferred).
 *
 * `plan.build.sources` is set to ALL text-encoded `Data.Files` paths so the
 * engine's `doctest` handler compiles+links student code with each harness
 * via `compileAndRun`. Base64-encoded files are excluded (binary assets).
 *
 * Throws on unknown `kind` values — never silently drops a test.
 */
export function buildTestPlan(assignment, options) {
    const publicTests = assignment.Tests.Public ?? [];
    const privateTests = options.mode === 'full' ? (assignment.Tests.Private ?? []) : [];
    const tests = [...publicTests, ...privateTests];
    const generatedFiles = [];
    const cases = tests.map((test, index) => mapTest(test, index, generatedFiles));
    const sources = Object.entries(assignment.Data.Files)
        .filter(([, meta]) => (meta.Encoding ?? 'text') === 'text')
        .map(([path]) => path);
    const plan = {
        build: { sources },
        cases,
    };
    return { plan, generatedFiles };
}
//# sourceMappingURL=assignment-plan.js.map