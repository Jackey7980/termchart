/**
 * VFS manager: exposes fetchFile and getUrl for the tool runner.
 * Composes OverlayFS (unified view, from `emception`) with LazyFS (CDN URLs).
 */
export { mountVFSFS } from './emscripten-vfsfs.js';
export { IDBFS } from './idb.js';
export { LazyFS } from './lazy.js';
export function createVFSManager(overlay, lazyFs) {
    return {
        overlay,
        lazyFs,
        async fetchFile(path) {
            const overlayData = overlay.readFile(path);
            if (overlayData)
                return overlayData;
            return lazyFs.readFile(path);
        },
        getUrl(path) {
            return lazyFs.getUrl(path);
        },
        async getUrlAsync(path) {
            return lazyFs.getUrlAsync(path);
        },
        async preloadBundle(bundleName) {
            return lazyFs.preloadBundle(bundleName);
        },
        getBundleForFile(path) {
            return lazyFs.getBundleForFile(path);
        },
        getBundleFilePaths(bundleName) {
            return lazyFs.getBundleFilePaths(bundleName);
        },
        // Sync methods delegate to overlay's sync methods
        readFileSync(path) {
            return overlay.readFileSync(path);
        },
        writeFileSync(path, data) {
            overlay.writeFileSync(path, data);
        },
        statSync(path) {
            return overlay.statSync(path);
        },
        readdirSync(path) {
            return overlay.readdirSync(path);
        },
        existsSync(path) {
            return overlay.existsSync(path);
        },
        mkdirSync(path) {
            overlay.mkdirSync(path);
        },
        deleteFileSync(path) {
            return overlay.deleteFileSync(path);
        },
        async preloadDir(path) {
            return lazyFs.preloadDir(path);
        },
    };
}
//# sourceMappingURL=index.js.map