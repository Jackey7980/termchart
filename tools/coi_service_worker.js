/* GitHub Pages 不能下发自定义响应头，而 Emception 需要跨域隔离（SharedArrayBuffer）。
 * 这个 Service Worker 把同源响应重新包装，补上 COOP/COEP/CORP 三个头，效果等价于
 * 静态托管商替你发头。只在示例编辑器页面注册（见 tools/docs_site_assets/playground.js）。
 *
 * 注意几个移动端踩过的坑：
 * - 导航请求（request.mode === 'navigate'）也必须走到这里，否则文档拿不到 COOP/COEP；
 * - 304/204/205 不能带 body，且 304 直接放行会丢头 → 用 cache: 'reload' 重取一次；
 * - opaque 响应（跨域无 CORS）不能重建，原样放行。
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
    let response = await fetch(request);

    if (response.status === 304) {
      // 导航被浏览器条件缓存命中时会是 304，直接放行就拿不到 COOP/COEP。
      response = await fetch(request, { cache: 'reload' });
    }
    if (response.status === 204 || response.status === 205 || response.status === 304) return response;
    if (response.type === 'opaque' || response.type === 'opaqueredirect') return response;

    const headers = new Headers(response.headers);
    for (const [name, value] of Object.entries(HEADERS)) headers.set(name, value);
    return new Response(response.body, {
      status: response.status,
      statusText: response.statusText,
      headers,
    });
  })());
});
