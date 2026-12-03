/* 示例编辑器：用 Emception（浏览器内的 Emscripten 工具链）现场编译并运行 termchart 示例。
 *
 * 页面来源是 tools/gen_docs_site.py 的站点产物：
 *   playground/examples.json           示例清单（名 / 职责 / 是否可在浏览器内运行）
 *   playground/examples/<名>.cpp       示例源码
 *   playground/sdk.tar.gz              include/** + lib/libtermchart.a（emscripten 静态库）
 *   playground/emception/{adapter,core} Emception 运行时（vendored，见 tools/vendor_emception.py）
 *
 * 工具链二进制来自 CDN（manifest 里 pin 到 emception@4.4.0）。编译统一调 em++ driver
 *（python 运行时驱动），运行用 wasi-run；不用手搓 clang/wasm-ld 参数。
 */

// 工具链二进制来自 CDN（manifest 里 pin 到 emception@4.4.0）。bundle 的 URL 都相对
// manifest 所在目录，所以换镜像只需换 manifest 的 URL：按顺序探测，谁通用谁。
// （实测部分网络路径下 cdn.jsdelivr.net 会丢 Access-Control-Allow-Origin 头。）
const MANIFEST_URLS = [
  'https://fastly.jsdelivr.net/npm/emception@4.4.0/cdn/manifest.json',
  'https://unpkg.com/emception@4.4.0/cdn/manifest.json',
  'https://cdn.jsdelivr.net/npm/emception@4.4.0/cdn/manifest.json',
];
// 只探 manifest 不够：实测 cdn.jsdelivr.net 的 manifest 带 ACAO，但同一镜像的
// bundle（lld.tar.br）却丢头。bundle 与 manifest 同目录，按相对路径探一个即可。
const BUNDLE_PROBE = 'usr/lib/lld.tar.br';

const SDK_ROOT = '/home/user/sdk';
const SRC_PATH = '/home/user/main.cpp';
const WASM_PATH = '/home/user/main.wasm';

const state = { em: null, sdkReady: false, busy: false, examples: new Map() };

/* ---------------------------------------------------------------- ANSI → HTML */

const PALETTE = ['#3f444a', '#ff5f56', '#5af78e', '#f3f99d', '#57c7ff', '#ff6ac1', '#9aedfe', '#f1f1f0'];
const PALETTE_HI = ['#6e7681', '#ff8b85', '#8dffc0', '#ffffb5', '#8ad9ff', '#ff9ad5', '#bdf3ff', '#ffffff'];

function levelColor(n) {
  if (n < 16) return (n < 8 ? PALETTE : PALETTE_HI)[n % 8];
  if (n >= 232) {
    const v = 8 + (n - 232) * 10;
    return `rgb(${v},${v},${v})`;
  }
  const i = n - 16;
  const step = [0, 95, 135, 175, 215, 255];
  const r = step[Math.floor(i / 36) % 6];
  const g = step[Math.floor(i / 6) % 6];
  const b = step[i % 6];
  return `rgb(${r},${g},${b})`;
}

function esc(text) {
  return text.replace(/&/g, '&amp;').replace(/</g, '&lt;').replace(/>/g, '&gt;');
}

/** 把带 SGR 的终端字节流渲染成 HTML（只需要颜色 / 粗体 / 下划线 / 反显）。 */
function ansiToHtml(text) {
  const out = [];
  let style = [];
  const open = () => style.length ? `<span style="${style.join(';')}">` : '<span>';
  let buf = '';
  const flush = () => { if (buf) { out.push(open() + esc(buf) + '</span>'); buf = ''; } };

  for (let i = 0; i < text.length; i++) {
    const ch = text[i];
    if (ch === '\x1b') {
      const next = text[i + 1];
      if (next === '[') {
        let j = i + 2;
        while (j < text.length && !(text[j] >= '\x40' && text[j] <= '\x7e')) j++;
        const final = text[j];
        const params = text.slice(i + 2, j);
        if (final === 'm') {
          flush();
          style = applySgr(style, params);
        }
        i = j;
        continue;
      }
      if (next === ']') {                       // OSC：跳到 BEL 或 ST
        let j = i + 2;
        while (j < text.length && text[j] !== '\x07' && !(text[j] === '\x1b' && text[j + 1] === '\\')) j++;
        i = j + (text[j] === '\x1b' ? 1 : 0);
        continue;
      }
      i += 1;                                    // 其余单字符转义
      continue;
    }
    if (ch === '\r') continue;                   // 行内覆盖：静态展示直接丢弃
    buf += ch;
  }
  flush();
  return out.join('');
}

function applySgr(style, params) {
  const raw = params.split(';');
  // 空参数等价于 0
  const args = raw.map((p) => (p === '' ? 0 : Number(p)));
  let fg = null;
  let bg = null;
  let attrs = [];
  for (const s of style) {
    // 只保留可继承的三种属性；颜色每段独立解析
    if (s.startsWith('color:')) fg = s;
    else if (s.startsWith('background:')) bg = s;
    else attrs.push(s);
  }
  for (let k = 0; k < args.length; k++) {
    const a = args[k];
    if (a === 0) { fg = null; bg = null; attrs = []; }
    else if (a === 1) attrs.push('font-weight:700');
    else if (a === 2) attrs.push('opacity:.65');
    else if (a === 3) attrs.push('font-style:italic');
    else if (a === 4) attrs.push('text-decoration:underline');
    else if (a === 7) attrs.push('filter:invert(1)');
    else if (a === 22 || a === 23 || a === 24 || a === 27) {
      attrs = attrs.filter((s) => !s.includes('font-weight') && !s.includes('opacity') &&
                                  !s.includes('italic') && !s.includes('underline') && !s.includes('invert'));
    } else if (a >= 30 && a <= 37) fg = 'color:' + PALETTE[a - 30];
    else if (a === 39) fg = null;
    else if (a >= 40 && a <= 47) bg = 'background:' + PALETTE[a - 40];
    else if (a === 49) bg = null;
    else if (a >= 90 && a <= 97) fg = 'color:' + PALETTE_HI[a - 90];
    else if (a >= 100 && a <= 107) bg = 'background:' + PALETTE_HI[a - 100];
    else if (a === 38 || a === 48) {
      const target = a === 38 ? 'color:' : 'background:';
      let value = null;
      if (args[k + 1] === 5) { value = levelColor(args[k + 2]); k += 2; }
      else if (args[k + 1] === 2) { value = `rgb(${args[k + 2]},${args[k + 3]},${args[k + 4]})`; k += 4; }
      if (value) { if (a === 38) fg = target + value; else bg = target + value; }
    }
  }
  const merged = [];
  if (fg) merged.push(fg);
  if (bg) merged.push(bg);
  return merged.concat(attrs);
}

/* ------------------------------------------------------------------ 输出面板 */

const $ = (id) => document.getElementById(id);

function write(html, cls) {
  const node = document.createElement('div');
  if (cls) node.className = cls;
  node.innerHTML = html;
  $('out').appendChild(node);
  $('out').scrollTop = $('out').scrollHeight;
}

function log(text) { write(esc(text), 'log'); }

function setStatus(text, isError) {
  const node = $('status');
  node.textContent = text || '';
  node.classList.toggle('error', !!isError);
}

/* -------------------------------------------------------------------- SDK 解包 */

async function untar(url, dest) {
  const stream = (await fetch(url)).body.pipeThrough(new DecompressionStream('gzip'));
  const bytes = new Uint8Array(await new Response(stream).arrayBuffer());
  const decoder = new TextDecoder();
  let offset = 0;
  let files = 0;
  while (offset + 512 <= bytes.length) {
    const name = decoder.decode(bytes.subarray(offset, offset + 100)).replace(/\0.*$/, '');
    if (!name) break;
    const prefix = decoder.decode(bytes.subarray(offset + 345, offset + 500)).replace(/\0.*$/, '');
    const size = parseInt(decoder.decode(bytes.subarray(offset + 124, offset + 136)).replace(/\0.*$/, '').trim(), 8) || 0;
    const full = prefix ? `${prefix}/${name}` : name;
    if (!full.endsWith('/') && size > 0) {
      await state.em.workspace.writeFile(`${dest}/${full}`, bytes.slice(offset + 512, offset + 512 + size));
      files++;
    }
    offset += 512 + Math.ceil(size / 512) * 512;
  }
  return files;
}

/* ------------------------------------------------------------------ 编译运行 */
// 编译统一走工具链里的 em++ driver（python 运行时驱动）：异常模型、sysroot、
// 链接库清单全部由 driver 自洽决定，不手搓 clang -cc1 / wasm-ld 参数
//（手搓漏掉 -exception-model=emscripten 时，运行期一抛异常就 wasm trap）。

async function bootToolchain() {
  log('准备 Emception 工具链（首次约需 20–40 秒，之后复用）…');
  const mod = await import('../playground/emception/adapter/createEmception.js');
  const manifestUrl = await pickManifestUrl();
  log(`工具链源：${new URL(manifestUrl).host}`);
  state.em = await mod.createEmception({ manifestUrl, tty: 'none' });
  log('工具链就绪');
}

/** 依次探测镜像：manifest 与一个真实 bundle 都能取到，才算这个镜像可用。 */
async function pickManifestUrl() {
  for (const url of MANIFEST_URLS) {
    const host = new URL(url).host;
    try {
      const response = await fetch(url, { method: 'GET', cache: 'no-store' });
      if (!response.ok) { log(`跳过 ${host}（manifest HTTP ${response.status}）`); continue; }
      const probe = await fetch(new URL(BUNDLE_PROBE, url).href, { method: 'HEAD' });
      if (!probe.ok) { log(`跳过 ${host}（bundle HTTP ${probe.status}）`); continue; }
      return url;
    } catch {
      log(`跳过 ${host}（CORS/网络不可达）`);
    }
  }
  throw new Error('所有 Emception 工具链 CDN 都不可达：' + MANIFEST_URLS.join(', '));
}

async function ensureSdk() {
  if (state.sdkReady) return;
  log('解包 SDK（termchart 头文件 + wasm 静态库）…');
  const files = await untar('playground/sdk.tar.gz', SDK_ROOT);
  state.sdkReady = true;
  log(`SDK 就绪：${files} 个文件`);
}

async function compileAndRun(source) {
  await ensureSdk();
  await state.em.workspace.writeFile(SRC_PATH, source);

  const cc = await state.em.run('em++', ['x', '-std=c++20', '-O1',
    '-I', `${SDK_ROOT}/include`, SRC_PATH, `${SDK_ROOT}/lib/libtermchart.a`,
    '-o', WASM_PATH]);
  if (cc.stdout) write(esc(cc.stdout), 'diag');
  if (cc.stderr) write(esc(cc.stderr), 'diag');
  // emcc 内部 wasm-ld 失败时仍可能返回 0，光看退出码会误报"运行成功"。
  const compileFailed = /emcc: error:|wasm-ld: error:|clang: error:/.test(
    (cc.stdout || '') + '\n' + (cc.stderr || ''));
  if (cc.exitCode !== 0 || compileFailed) {
    setStatus('编译失败（em++ 退出码 ' + cc.exitCode + '）', true);
    return;
  }

  const run = await state.em.run('wasi-run', ['x', WASM_PATH]);
  write(ansiToHtml(run.stdout || ''));
  if (run.stderr) write(esc(run.stderr), 'diag');
  if (run.exitCode === 0) setStatus('运行结束（退出码 0）');
  else setStatus('运行结束（退出码 ' + run.exitCode + '）', true);
}

/* ------------------------------------------------------------------- 页面装配 */

async function loadExamples() {
  const data = await (await fetch('playground/examples.json')).json();
  for (const item of data.examples) {
    const option = document.createElement('option');
    option.value = item.name;
    option.textContent = item.wasm ? item.name : item.name + '（需桌面后端）';
    $('pick').appendChild(option);
    state.examples.set(item.name, item);
  }
}

async function selectExample(name) {
  const item = state.examples.get(name);
  if (!item) return;
  $('pick').value = name;
  const text = await (await fetch(item.source)).text();
  $('src').value = text;
  $('out').replaceChildren();
  $('run').disabled = !item.wasm;
  if (!item.wasm) {
    write(esc('该示例使用 C++ 标准线程（pthread），浏览器内的 WASM 工具链不支持；\n' +
      '源码仍可编辑与阅读。'), 'note');
    setStatus('该示例不可在浏览器内运行');
  } else {
    setStatus(item.desc || '');
    write(esc(item.desc || ''), 'log');
  }
}

function wire() {
  $('pick').addEventListener('change', (e) => selectExample(e.target.value));
  $('run').addEventListener('click', async () => {
    if (state.busy) return;
    state.busy = true;
    $('run').disabled = true;
    $('out').replaceChildren();
    try {
      if (!state.em) await bootToolchain();
      setStatus('编译中…');
      await compileAndRun($('src').value);
    } catch (err) {
      write(esc(String(err && (err.stack || err.message) || err)), 'diag');
      setStatus('出错了', true);
    } finally {
      state.busy = false;
      $('run').disabled = !(state.examples.get($('pick').value) || {}).wasm;
    }
  });
}

async function ensureCrossOriginIsolation() {
  if (crossOriginIsolated) return true;
  if (!('serviceWorker' in navigator)) {
    setStatus('浏览器不支持 Service Worker，无法开启跨域隔离；Emception 需要它才能跑。', true);
    return false;
  }
  // GitHub Pages 不能下发 COOP/COEP 头，由 coi-sw.js 注入；装好后重载一次才生效。
  const reg = await navigator.serviceWorker.register('coi-sw.js', { scope: './' });
  await navigator.serviceWorker.ready;
  if (navigator.serviceWorker.controller || reg.active) {
    if (!sessionStorage.getItem('coi-reloaded')) {
      sessionStorage.setItem('coi-reloaded', '1');
      location.reload();
      return false;
    }
  }
  setStatus('跨域隔离未生效：请确认 coi-sw.js 已部署在该路径下。', true);
  return false;
}

(async function main() {
  try {
    const isolated = await ensureCrossOriginIsolation();
    if (!isolated) return;
    await loadExamples();
    wire();
    const wanted = new URLSearchParams(location.search).get('example');
    const first = (wanted && state.examples.has(wanted)) ? wanted
      : [...state.examples.values()].find((e) => e.wasm)?.name;
    if (first) await selectExample(first);
  } catch (err) {
    write(esc(String(err && (err.stack || err.message) || err)), 'diag');
    setStatus('初始化失败', true);
  }
}());
