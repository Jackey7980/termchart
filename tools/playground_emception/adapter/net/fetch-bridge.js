/**
 * Fetch bridge — direct fetch with no proxy.
 */
export class FetchBridge {
    async fetch(url, options = {}) {
        const redirect = options.followRedirects !== false ? 'follow' : 'manual';
        const response = await fetch(url, { redirect });
        return {
            status: response.status,
            headers: Object.fromEntries(response.headers.entries()),
            body: new Uint8Array(await response.arrayBuffer()),
        };
    }
}
//# sourceMappingURL=fetch-bridge.js.map