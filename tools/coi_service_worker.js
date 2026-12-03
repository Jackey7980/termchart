/* GitHub Pages 不能下发自定义响应头，而 Emception 需要跨域隔离（SharedArrayBuffer）。
 * 这个 Service Worker 把同源响应重新包装，补上 COOP/COEP/CORP 三个头，效果等价于
 * 静态托管商替你发头。只在示例编辑器页面注册（见 tools/docs_site_assets/playground.js）。
 */

const HEADERS = {
  'Cross-Origin-Embedder-Policy': 'require-corp',
  'Cross-Origin-Opener-Policy': 'same-origin',
  'Cross-Origin-Resource-Policy': 'cross-origin',
};

self.addEventListener('install', () => self.skipWaiting());
self.addEventListener('activate', (event) => event.waitUntil(self.clients.claim()));

self.addEventListener('fetch', (event) => {
  const request = event.request;
  // 规范要求：only-if-cached 只允许同源模式，否则直接抛错。
  if (request.cache === 'only-if-cached' && request.mode !== 'same-origin') return;
  // 跨域请求不改写：拿到的可能是 opaque 响应，重包装会破坏它（CDN 资源自带 CORS）。
  if (new URL(request.url).origin !== self.location.origin) return;

  event.respondWith((async () => {
    const response = await fetch(request);
    // 304 / 204 这类响应不能带 body，原样放行。
    if (response.status === 204 || response.status === 205 || response.status === 304) return response;
    const headers = new Headers(response.headers);
    for (const [name, value] of Object.entries(HEADERS)) headers.set(name, value);
    return new Response(response.body, {
      status: response.status,
      statusText: response.statusText,
      headers,
    });
  })());
});
