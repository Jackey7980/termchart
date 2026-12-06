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
// 本地/自托管：?cdn=/emception 把工具链改走同源目录（本站 build/_site_server.py
// 把 /emception/ 指向 D:/tools/emception-4.4.0 的离线镜像），测试时不必每次拉公网。
const CDN_OVERRIDE = new URLSearchParams(location.search).get('cdn');
if (CDN_OVERRIDE) {
  MANIFEST_URLS.unshift(`${CDN_OVERRIDE.replace(/\/+$/, '')}/cdn/manifest.json`);
}
// 只探 manifest 不够：实测 cdn.jsdelivr.net 的 manifest 带 ACAO，但同一镜像的
// bundle（lld.tar.br）却丢头。bundle 与 manifest 同目录，按相对路径探一个即可。
const BUNDLE_PROBE = 'usr/lib/lld.tar.br';

const SDK_ROOT = '/home/user/sdk';
const SRC_PATH = '/home/user/main.cpp';
const OBJ_PATH = '/home/user/main.o';
const WASM_PATH = '/home/user/main.wasm';

// 直接调工具链里的 clang / wasm-ld，绕开 em++（python 驱动）：
// em++ 每次都要先把 5600+ 个 python 文件预热进 MEMFS，实测仅这一项就 27 秒，
// 再加上 python 自身 bundle 与子进程 shim，比真正编译还贵。下面这套 argv 抄自
// emcc.py 实际下发的命令，注释里写明来源，改动时对照 emcc 版本。
const CLANG = '/usr/bin/clang';
const LLD = '/usr/bin/wasm-ld';
// 后台预编译头：把示例用到的头文件整体编一次，用户代码只做增量解析。
const PRELUDE = `${SDK_ROOT}/include/termchart_prelude.hpp`;
const PCH = `/home/user/prelude.pch`;
// 统一链接：预热时把 libtermchart.a 合成单个可重定位对象，链接阶段只解析一个文件。
const LIB = `${SDK_ROOT}/lib/libtermchart.a`;
const COMBINED = '/home/user/termchart_all.o';

const state = {
  em: null, sdkReady: false, pchReady: false, combined: false, busy: false,
  examples: new Map(), warm: null,
  covered: null,           // PCH 已覆盖的头名（prelude-headers.json）
  prebuilt: new Map(),     // 示例名 → { src, wasm }：后台预编译产物，源码没改就直接跑
  prebuildQueue: [],       // 待预编译的示例名
  prebuilding: false,
};

// Emception 内核不可重入：预热、后台预编译、手动编译、运行 wasm 都从同一个
// worker 进出，两个 em.run 同时在飞会直接 wasm trap（RuntimeError: unreachable）。
// 典型触发：切到示例 02 后后台正在预编译，用户立刻点「编译并运行」。
// 所有工具调用统一排队，任一时刻只允许一个 em.run。
let emTail = Promise.resolve();
function emRun(tool, args) {
  const result = emTail.then(() => state.em.run(tool, args));
  emTail = result.then(() => undefined, () => undefined);
  return result;
}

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
  for (const raw of MANIFEST_URLS) {
    // ?cdn= 传的是站内相对路径，先按当前页解析成绝对 URL 再探。
    const url = new URL(raw, location.href).href;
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

/** PCH 覆盖的头名清单：这些 #include 在编译前被剥离，由预编译头顶替。 */
async function loadCoveredHeaders() {
  if (state.covered) return state.covered;
  try {
    const data = await (await fetch('playground/prelude-headers.json')).json();
    state.covered = new Set(data.headers || []);
  } catch {
    state.covered = new Set();
  }
  return state.covered;
}

/** 剥掉已被预编译头覆盖的 #include：省一次头解析，也避免 include 顺序/宏让 PCH 失效。 */
function stripCoveredIncludes(source, covered) {
  if (!covered || covered.size === 0) return source;
  let removed = 0;
  const out = source.replace(/^[ \t]*#[ \t]*include[ \t]*[<"]([^>"\n]+)[>"][^\n]*\n/gm,
    (line, name) => {
      if (!covered.has(name)) return line;
      removed++;
      return `// [PCH] ${line.trim()}\n`;
    });
  if (removed) log(`用户代码的 ${removed} 个 #include 已交给预编译头`);
  return out;
}

/* -------------------------------------------------------------- 后台预热 */
// 页面一打开就串行把用到的东西全部烘热：工具链 → SDK → clang/lld 的 bundle
// → 预编译头。用户点「编译并运行」时只剩一次增量编译 + 链接，通常几秒。

function ensureWarm() {
  if (!state.warm) state.warm = warmup().catch((err) => {
    state.warm = null;
    throw err;
  });
  return state.warm;
}

async function warmup() {
  await bootToolchain();
  await ensureSdk();
  await loadCoveredHeaders();
  setStatus('预热编译器…');
  await emRun(CLANG, [CLANG, '--version']);
  setStatus('预热链接器…');
  await emRun(LLD, [LLD, '--version']);
  await buildPch();
  setStatus('合并静态库…');
  await buildCombinedLib();
  setStatus('工具链已就绪，点「编译并运行」');
  log(state.pchReady ? '工具链与预编译头已就绪' : '工具链已就绪（预编译头不可用）');
  // 预热完立刻把当前示例编好，用户点按钮时直接命中。
  schedulePrebuild($('pick').value);
}

/** 统一链接：把 libtermchart.a 合成单个可重定位对象。
 *  最终链接只需解析一个文件，省掉逐对象扫描（实测这是链接耗时的大头）。 */
async function buildCombinedLib() {
  const t = performance.now();
  try {
    // --whole-archive 全量拉入，库内确有同名弱重复定义（如 network::proxy::read_system），
    // 不放开 muldefs 会直接 duplicate symbol 失败。
    const res = await emRun(LLD, [LLD, '-r', '--whole-archive', LIB,
      '--no-whole-archive', '--allow-multiple-definition', '--allow-undefined',
      '-o', COMBINED]);
    if (res.exitCode === 0) {
      state.combined = true;
      log(`统一链接库就绪（${((performance.now() - t) / 1000).toFixed(1)}s）`);
      return true;
    }
    if (res.stderr) write(esc(res.stderr), 'diag');
    log('统一链接库合并失败，回退逐对象链接');
  } catch (err) {
    log('统一链接库合并失败，回退逐对象链接：' + String(err && (err.message || err)));
  }
  return false;
}

/** 用 sdk 里的 termchart_prelude.hpp 生成 PCH：既预热了头文件 bundle，
 *  也让用户代码只需增量解析。失败则退化为逐次全量编译。 */
async function buildPch() {
  setStatus('后台预编译头文件…');
  const t = performance.now();
  try {
    // -fno-pch-timestamp：Emception 的 VFS 不保证 mtime 稳定，带时间戳的 PCH 会在
    // 读取时被判为「已被修改」而整体失效（clang 直接 fatal error）。
    const res = await emRun(CLANG, [CLANG, ...CC1_FRONTEND, '-emit-pch',
      '-fno-pch-timestamp',
      ...CC1_CPP_INCLUDES, ...CC1_CPP_LANG,
      '-main-file-name', 'termchart_prelude.hpp', '-o', PCH,
      '-x', 'c++-header', PRELUDE]);
    if (res.exitCode === 0) {
      state.pchReady = true;
      log(`预编译头就绪（${((performance.now() - t) / 1000).toFixed(1)}s）`);
    } else {
      if (res.stderr) write(esc(res.stderr), 'diag');
      log('预编译头生成失败，改为逐次全量编译');
    }
  } catch (err) {
    log('预编译头生成失败，改为逐次全量编译：' + String(err && (err.message || err)));
  }
}

class CompileError extends Error {}

/** 编译 + 链接，返回 wasm 字节。quiet：后台预编译时不往输出区写诊断。 */
async function buildWasm(source, quiet = false) {
  // 只有 PCH 真的生成成功，剥离 #include 才安全：否则头文件全丢，必然编译失败。
  const covered = state.pchReady ? await loadCoveredHeaders() : null;
  await state.em.workspace.writeFile(SRC_PATH, stripCoveredIncludes(source, covered));
  const cc = await emRun(CLANG, clangArgs());
  const ccLog = (cc.stdout || '') + (cc.stderr || '');
  if (!quiet) {
    if (cc.stdout) write(esc(cc.stdout), 'diag');
    if (cc.stderr) write(esc(cc.stderr), 'diag');
  }
  if (cc.exitCode !== 0 || /error:/.test(ccLog)) {
    throw new CompileError(`编译失败（clang 退出码 ${cc.exitCode}）\n${ccLog.trim()}`);
  }

  const ld = await emRun(LLD, linkArgs());
  const ldLog = (ld.stdout || '') + (ld.stderr || '');
  if (!quiet) {
    if (ld.stdout) write(esc(ld.stdout), 'diag');
    if (ld.stderr) write(esc(ld.stderr), 'diag');
  }
  if (ld.exitCode !== 0) {
    throw new CompileError(`链接失败（wasm-ld 退出码 ${ld.exitCode}）\n${ldLog.trim()}`);
  }
  return state.em.workspace.readFile(WASM_PATH);
}

async function runWasm(baseline) {
  const run = await emRun('wasi-run', ['x', WASM_PATH]);
  const t = performance.now();
  write(ansiToHtml(run.stdout || ''));
  if (run.stderr) write(esc(run.stderr), 'diag');
  const total = ((t - baseline) / 1000).toFixed(1);
  if (run.exitCode === 0) setStatus(`运行结束（退出码 0，编译到输出 ${total}s）`);
  else setStatus(`运行结束（退出码 ${run.exitCode}，编译到输出 ${total}s）`, true);
}

async function compileAndRun(source) {
  const t0 = performance.now();
  await ensureWarm();
  const t1 = performance.now();
  const name = $('pick').value;

  // 后台已经把这份源码编好了：直接跑，省掉编译 + 链接。
  const hit = state.prebuilt.get(name);
  if (hit && hit.src === source) {
    await state.em.workspace.writeFile(WASM_PATH, hit.wasm);
    log(`命中后台预编译产物｜准备 ${((performance.now() - t0) / 1000).toFixed(1)}s`);
    await runWasm(t1);
    return;
  }

  const t2 = performance.now();
  let wasm;
  try {
    wasm = await buildWasm(source);
  } catch (err) {
    if (!(err instanceof CompileError)) throw err;
    setStatus(err.message.split('\n')[0], true);
    return;
  }
  log(`编译 + 链接 ${((performance.now() - t2) / 1000).toFixed(1)}s`
    + `｜准备 ${((t1 - t0) / 1000).toFixed(1)}s`);
  if (wasm) state.prebuilt.set(name, { src: source, wasm });
  await runWasm(t1);
}

/* ------------------------------------------------------- 后台预编译队列 */
// 切换示例 / 预热结束后，后台把该示例编好；用户点运行时若源码没改就秒出。

function schedulePrebuild(name) {
  if (!name) return;
  const item = state.examples.get(name);
  if (!item || !item.wasm) return;
  if (state.prebuilt.has(name) || state.prebuildQueue.includes(name)) return;
  state.prebuildQueue.push(name);
  pumpPrebuild();
}

async function pumpPrebuild() {
  if (state.prebuilding) return;
  state.prebuilding = true;
  try {
    while (state.prebuildQueue.length) {
      // 用户手动点运行时让出，别抢编译进程。
      if (state.busy) { await new Promise((r) => setTimeout(r, 400)); continue; }
      const name = state.prebuildQueue.shift();
      const item = state.examples.get(name);
      try {
        const src = await (await fetch(item.source)).text();
        const t = performance.now();
        const wasm = await buildWasm(src, true);
        state.prebuilt.set(name, { src, wasm });
        log(`后台预编译 ${name} 就绪（${((performance.now() - t) / 1000).toFixed(1)}s）`);
        if ($('pick').value === name) setStatus('已就绪，点「编译并运行」即刻出结果');
      } catch (err) {
        write(esc(`预编译跳过 ${name}：${String(err && (err.message || err)).split('\n')[0]}`), 'diag');
      }
    }
  } finally {
    state.prebuilding = false;
  }
}

/** clang -cc1 的公共前端参数（与 Emception 自带的 headless 预设同源）。 */
const CC1_FRONTEND = ['-cc1', '-triple', 'wasm32-unknown-emscripten',
  '-disable-free', '-clear-ast-before-backend', '-disable-llvm-verifier',
  '-discard-value-names', '-mrelocation-model', 'static', '-mframe-pointer=none',
  '-ffp-contract=on', '-fno-rounding-math', '-mconstructor-aliases',
  '-target-cpu', 'generic', '-fvisibility=hidden'];
// 关键：这个 Emception 镜像把头文件装在 /usr/include（libc++ 在 c++/v1），
// 没有 emsdk 的 cache/sysroot。libc++ 头必须排在 /usr/include 之前，
// 否则 <cctype> 会直接命中 C 版 <ctype.h> 而不走 libc++ 的转发层。
const CC1_CPP_INCLUDES = ['-internal-isystem', '/usr/include/c++/v1',
  '-internal-isystem', '/usr/include/compat',
  '-internal-isystem', '/usr/lib/clang/23/include',
  '-resource-dir', '/usr/lib/clang/23',
  '-internal-isystem', '/usr/include'];
// termchart 的 rgb.hpp / expected.hpp 会用 throw 做边界断言，必须开异常。
const CC1_CPP_LANG = ['-std=c++2c', '-fdeprecated-macro', '-fcxx-exceptions',
  '-fexceptions', '-fgnuc-version=4.2.1', '-ferror-limit', '19',
  '-I', `${SDK_ROOT}/include`];

function clangArgs() {
  const args = [CLANG, ...CC1_FRONTEND, '-emit-obj', ...CC1_CPP_INCLUDES,
    ...CC1_CPP_LANG, '-main-file-name', 'main.cpp'];
  if (state.pchReady) args.push('-include-pch', PCH);
  args.push('-o', OBJ_PATH, '-x', 'c++', SRC_PATH);
  return args;
}

function linkArgs() {
  // state.combined 时喂单个合并对象，否则退回原始 .a。
  return [LLD, OBJ_PATH, state.combined ? COMBINED : LIB, '-o', WASM_PATH,
    '-L/usr/lib/emscripten/cache-lib/wasm32-emscripten',
    '--entry=main', '--import-undefined', '--allow-undefined',
    '--export-table', '--table-base=1', '--export=__wasm_call_ctors',
    '-z', 'stack-size=65536',
    '-lc++-noexcept', '-lc++abi-noexcept', '-lc', '-ldlmalloc', '-lcompiler_rt', '-lsockets'];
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
  syncEditor();
  closeAc();
  $('out').replaceChildren();
  $('run').disabled = !item.wasm;
  if (!item.wasm) {
    write(esc('该示例使用 C++ 标准线程（pthread），浏览器内的 WASM 工具链不支持；\n' +
      '源码仍可编辑与阅读。'), 'note');
    setStatus('该示例不可在浏览器内运行');
  } else {
    setStatus(item.desc || '');
    write(esc(item.desc || ''), 'log');
    // 用户读源码的同时后台把它编好，点运行时直接命中。
    if (state.warm) schedulePrebuild(name);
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
      if (!state.warm) setStatus('预热中…');
      await ensureWarm();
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

/* ------------------------------------------------- 编辑器：语法着色 + 代码补全 */
// 着色用「pre 打底 + textarea 透明叠层」：不引 CodeMirror，纯本地实现、无额外请求。

const HL_KEYWORDS = new Set(('alignas alignof and asm auto bool break case catch char class const '
  + 'constexpr consteval const_cast continue co_await co_return co_yield decltype default delete do '
  + 'double dynamic_cast else enum explicit export extern false float for friend goto if inline int '
  + 'long mutable namespace new noexcept nullptr operator or private protected public register '
  + 'reinterpret_cast requires return short signed sizeof static static_assert static_cast struct '
  + 'switch template this thread_local throw true try typedef typeid typename union unsigned using '
  + 'virtual void volatile wchar_t while').split(' '));

const HL_TOKEN = /(\/\/[^\n]*|\/\*[\s\S]*?\*\/)|("(?:\\.|[^"\\\n])*"|'(?:\\.|[^'\\\n])*')|(^[ \t]*#[^\n]*)|(\b(?:0[xX][0-9a-fA-F]+|\d+(?:\.\d+)?(?:[eE][+-]?\d+)?)\b)|([A-Za-z_]\w*)/gm;

let apiTypes = new Set();
let apiAll = [];
let apiHeaders = [];

async function loadApi() {
  try {
    const data = await (await fetch('playground/api.json')).json();
    apiTypes = new Set(data.types || []);
    apiHeaders = (data.headers || []).filter((h) => h.startsWith('termchart/'));
    const seen = new Set();
    apiAll = [];
    for (const name of data.used || []) {
      const label = name.split('::').pop();
      const key = `${label}`;
      if (seen.has(key) || HL_KEYWORDS.has(label) || label.length < 2) continue;
      seen.add(key);
      apiAll.push({ label, kind: 'termchart' });
    }
    for (const name of data.types || []) {
      if (seen.has(name)) continue;
      seen.add(name);
      apiAll.push({ label: name, kind: '类型' });
    }
    apiAll.sort((a, b) => a.label.localeCompare(b.label));
  } catch {
    apiAll = [];
  }
}

function highlight(code) {
  let out = '';
  let last = 0;
  let m;
  HL_TOKEN.lastIndex = 0;
  while ((m = HL_TOKEN.exec(code))) {
    out += esc(code.slice(last, m.index));
    if (m[1]) out += `<span class="tok-com">${esc(m[1])}</span>`;
    else if (m[2]) out += `<span class="tok-str">${esc(m[2])}</span>`;
    else if (m[3]) out += `<span class="tok-pre">${esc(m[3])}</span>`;
    else if (m[4]) out += `<span class="tok-num">${esc(m[4])}</span>`;
    else {
      const word = m[5];
      const rest = code.slice(m.index + word.length);
      const cls = HL_KEYWORDS.has(word) ? 'tok-key'
        : apiTypes.has(word) ? 'tok-typ'
          : /^\s*\(/.test(rest) ? 'tok-fn' : '';
      out += cls ? `<span class="${cls}">${esc(word)}</span>` : esc(word);
    }
    last = m.index + m[0].length;
  }
  return out + esc(code.slice(last)) + '\n';
}

let hlTimer = 0;

function syncEditor() {
  const src = $('src');
  const hl = $('hl');
  if (!src || !hl) return;
  hl.innerHTML = highlight(src.value);
  hl.scrollTop = src.scrollTop;
  hl.scrollLeft = src.scrollLeft;
}

function scheduleHighlight() {
  clearTimeout(hlTimer);
  hlTimer = setTimeout(syncEditor, 50);
}

/* 补全：按当前 token 前缀匹配 api.json 的符号表。 */
const acState = { items: [], index: 0, start: 0, end: 0, open: false };

function closeAc() {
  const box = $('ac');
  if (box) box.hidden = true;
  acState.open = false;
}

function charWidth(srcEl) {
  if (charWidth.value) return charWidth.value;
  const cs = getComputedStyle(srcEl);
  const ctx = document.createElement('canvas').getContext('2d');
  ctx.font = `${cs.fontSize} ${cs.fontFamily}`;
  charWidth.value = ctx.measureText('M').width || 8;
  return charWidth.value;
}

function positionAc(pos) {
  const src = $('src');
  const box = $('ac');
  const cs = getComputedStyle(src);
  const lh = parseFloat(cs.lineHeight) || 20;
  const pad = parseFloat(cs.paddingLeft) || 12;
  const before = src.value.slice(0, pos);
  const line = before.split('\n').length - 1;
  const col = pos - (before.lastIndexOf('\n') + 1);
  const host = box.parentElement.getBoundingClientRect();
  let top = pad + (line + 1) * lh - src.scrollTop;
  let left = pad + col * charWidth(src) - src.scrollLeft;
  if (top + 170 > host.height) top = Math.max(pad, top - lh - 176);
  left = Math.max(4, Math.min(left, host.width - 200));
  box.style.top = `${top}px`;
  box.style.left = `${left}px`;
}

function openAc(items, start, end) {
  const box = $('ac');
  acState.items = items;
  acState.index = 0;
  acState.start = start;
  acState.end = end;
  acState.open = true;
  box.replaceChildren(...items.map((it, i) => {
    const div = document.createElement('div');
    div.className = 'ac-item';
    div.setAttribute('role', 'option');
    div.setAttribute('aria-selected', i === 0 ? 'true' : 'false');
    div.textContent = it.label;
    if (it.kind) {
      const kind = document.createElement('span');
      kind.className = 'kind';
      kind.textContent = it.kind;
      div.appendChild(kind);
    }
    // mousedown 抢在 blur 之前，否则点选时输入框先失焦、列表已关。
    div.addEventListener('mousedown', (e) => {
      e.preventDefault();
      acState.index = i;
      acceptAc();
    });
    return div;
  }));
  box.hidden = false;
  positionAc(end);
}

function moveAc(delta) {
  if (!acState.open) return false;
  const n = acState.items.length;
  acState.index = (acState.index + delta + n) % n;
  const box = $('ac');
  [...box.children].forEach((el, i) => el.setAttribute('aria-selected', i === acState.index ? 'true' : 'false'));
  box.children[acState.index]?.scrollIntoView({ block: 'nearest' });
  return true;
}

function acceptAc() {
  if (!acState.open) return false;
  const item = acState.items[acState.index];
  if (!item) return false;
  const src = $('src');
  src.setRangeText(item.label, acState.start, acState.end, 'end');
  closeAc();
  syncEditor();
  src.focus();
  return true;
}

function updateAc(force) {
  if (!force && !acState.open) {
    const src0 = $('src');
    const pos0 = src0.selectionStart;
    const word0 = /([A-Za-z_]\w*)$/.exec(src0.value.slice(0, pos0));
    const scope0 = src0.value.slice(Math.max(0, pos0 - 2), pos0) === '::'
      || (src0.value[pos0 - 1] === '.' && src0.value[pos0 - 2] !== '.');
    if (!scope0 && !(word0 && word0[1].length >= 3)) return closeAc();
  }
  if (!apiAll.length) return closeAc();

  const src = $('src');
  const pos = src.selectionStart;
  const before = src.value.slice(0, pos);
  const word = (/([A-Za-z_]\w*)$/.exec(before) || ['', ''])[1];
  const line = before.slice(before.lastIndexOf('\n') + 1);

  const pool = /^\s*#\s*include\s*[<"]/.test(line)
    ? apiHeaders.map((h) => ({ label: h, kind: '头文件' }))
    : apiAll;
  const lower = word.toLowerCase();
  const items = pool.filter((it) => it.label.toLowerCase().startsWith(lower)).slice(0, 40);
  if (!items.length) return closeAc();
  openAc(items, pos - word.length, pos);
}

function wireEditor() {
  const src = $('src');
  if (!src) return;
  src.addEventListener('input', (e) => {
    scheduleHighlight();
    if (e.isComposing) return;
    updateAc(false);
  });
  src.addEventListener('scroll', syncEditor);
  src.addEventListener('blur', () => setTimeout(closeAc, 120));
  src.addEventListener('compositionstart', closeAc);
  src.addEventListener('keydown', (e) => {
    if (e.ctrlKey && e.code === 'Space') { e.preventDefault(); updateAc(true); return; }
    if (acState.open) {
      if (e.key === 'ArrowDown') { e.preventDefault(); moveAc(1); return; }
      if (e.key === 'ArrowUp') { e.preventDefault(); moveAc(-1); return; }
      if (e.key === 'Enter' || e.key === 'Tab') { if (acceptAc()) e.preventDefault(); return; }
      if (e.key === 'Escape') { e.preventDefault(); closeAc(); return; }
    }
    if (e.key === 'Tab' && !e.shiftKey && !acState.open) {
      // 纯 Tab 保持缩进习惯（不拦截为接受补全）。
      e.preventDefault();
      src.setRangeText('  ', src.selectionStart, src.selectionEnd, 'end');
      syncEditor();
    }
  });
  syncEditor();
}

const COI_MAX_RELOADS = 2;

/** 用 URL 参数记重载次数（手机上 sessionStorage 在隐私模式/内置 WebView 里不可靠）。 */
function coiAttempt() {
  return Number(new URLSearchParams(location.search).get('coi') || 0) || 0;
}

function coiNextUrl() {
  const url = new URL(location.href);
  url.searchParams.set('coi', String(coiAttempt() + 1));
  return url.href;
}

/** 等 SW 接管当前页面；iOS 上 clients.claim() 有几个节拍的延迟。 */
function waitForController(timeoutMs) {
  if (navigator.serviceWorker.controller) return Promise.resolve(true);
  return new Promise((resolve) => {
    const timer = setTimeout(() => resolve(!!navigator.serviceWorker.controller), timeoutMs);
    navigator.serviceWorker.addEventListener('controllerchange', () => {
      clearTimeout(timer);
      resolve(true);
    }, { once: true });
  });
}

/** 手机上跨域隔离失败时要能一眼看出卡在哪一环。 */
function coiDiagnosis() {
  const ua = navigator.userAgent;
  const mobile = /Android|iPhone|iPad|iPod|Mobile/i.test(ua);
  const parts = [
    `crossOriginIsolated=${crossOriginIsolated}`,
    `SharedArrayBuffer=${typeof SharedArrayBuffer === 'function'}`,
    `controller=${!!navigator.serviceWorker.controller}`,
    `secure=${isSecureContext}`,
  ];
  if (mobile) parts.push('移动端');
  return parts.join('，');
}

async function ensureCrossOriginIsolation() {
  if (crossOriginIsolated) return true;

  // 有的浏览器（老 Safari）不暴露 crossOriginIsolated 但仍然给了 SAB：能用就先跑，
  // 真正缺 SAB 时 Emception 会自己报错，比在这里硬拦着更清楚。
  if (typeof SharedArrayBuffer === 'function') return true;

  if (!isSecureContext) {
    setStatus('需要 https 打开：跨域隔离（SharedArrayBuffer）只在安全上下文可用。', true);
    return false;
  }
  if (!('serviceWorker' in navigator)) {
    setStatus('浏览器不支持 Service Worker，无法开启跨域隔离；Emception 需要它才能跑。'
      + '请换用系统 Chrome / Safari（微信、QQ 等内置浏览器常拿不到）。', true);
    return false;
  }

  // GitHub Pages 不能下发 COOP/COEP 头，由 coi-sw.js 注入；首次装好后必须重载才生效。
  // 两条 await 都必须设上限：SW 停在 installing/waiting 时 ready 永远不 resolve，
  // 页面会卡在空白状态（移动端网络下尤其容易），用户只看到「什么都没发生」。
  const withTimeout = (promise, ms, fallback) =>
    Promise.race([promise, new Promise((resolve) => setTimeout(resolve, ms, fallback))]);
  try {
    await withTimeout(navigator.serviceWorker.register(new URL('coi-sw.js', location.href).href, {
      scope: new URL('./', location.href).pathname,
    }), 8000, null);
    await withTimeout(navigator.serviceWorker.ready, 2500, null);
  } catch (err) {
    setStatus(`跨域隔离注册失败：${err && err.message ? err.message : err}`, true);
    return false;
  }

  // 首次加载永远不隔离：必须等 SW 接管后再重载一次，重载后的文档才带 COOP/COEP。
  if (coiAttempt() < COI_MAX_RELOADS) {
    setStatus('正在启用跨域隔离，页面会自动刷新一次…');
    await waitForController(2000);
    location.replace(coiNextUrl());
    return false;
  }

  write(esc(`诊断：${navigator.userAgent}`), 'diag');
  setStatus(`跨域隔离未生效（${coiDiagnosis()}）：请确认 coi-sw.js 已部署在该路径下，`
    + '或换用系统 Chrome / Safari 打开（微信等内置浏览器不支持）。', true);
  return false;
}

// iOS 后退/前进命中 bfcache 恢复的文档可能不再隔离，此时重载一次。
addEventListener('pageshow', (event) => {
  if (event.persisted && !crossOriginIsolated && typeof SharedArrayBuffer !== 'function') {
    location.reload();
  }
});

const IS_MOBILE = /Android|iPhone|iPad|iPod|Mobile/i.test(navigator.userAgent);

(async function main() {
  try {
    const isolated = await ensureCrossOriginIsolation();
    // 代码浏览不依赖工具链：手机上即使隔离失败，也要能把示例源码看清楚。
    await loadExamples();
    await loadApi();       // 符号表：着色认类型名、补全出候选
    wire();
    wireEditor();
    const wanted = new URLSearchParams(location.search).get('example');
    const first = (wanted && state.examples.has(wanted)) ? wanted
      : [...state.examples.values()].find((e) => e.wasm)?.name;
    if (first) await selectExample(first);

    if (!isolated) {
      const run = $('run');
      if (run) run.disabled = true;
      setStatus('当前环境无法开启跨域隔离，只能浏览示例源码；在线编译请在电脑上用 Chrome / Safari 打开。', true);
      return;
    }
    if (IS_MOBILE) {
      // 工具链约 110MB，自动下载会直接打满手机内存/流量，改成用户点了才下。
      setStatus('可浏览示例源码；点「编译并运行」会下载约 110MB 工具链，手机内存可能不够。');
      return;
    }
    // 页面打开即后台预热（下载工具链、解包 SDK、生成 PCH），点按钮时基本就绪。
    ensureWarm().catch((err) => {
      write(esc('预热失败：' + String(err && (err.message || err))), 'diag');
      setStatus('工具链预热失败，点击重试', true);
    });
  } catch (err) {
    write(esc(String(err && (err.stack || err.message) || err)), 'diag');
    setStatus('初始化失败', true);
  }
}());
