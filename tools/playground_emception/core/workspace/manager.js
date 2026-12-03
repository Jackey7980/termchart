// WorkspaceManager interface (runtime-agnostic skeleton).
//
// The interface defined here is what every storage backend
// (`@emception/browser` IDB store, in-memory store
// in core) must implement. Concrete implementations live in those packages;
// keeping the contract here means the core test engine, build resolver, and
// EmceptionAPI surface can talk about workspaces without importing platform
// code and without breaking SSR.
//
// Sidecar layout under each workspace mount root:
//   .emception/meta.json   — file metadata (visibility/readonly/executable)
//   .emception/build.json  — WorkspaceBuildConfig
//   .emception/seed.lock   — seed-hash marker ('once' policy)
export {};
//# sourceMappingURL=manager.js.map