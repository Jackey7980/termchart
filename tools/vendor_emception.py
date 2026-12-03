#!/usr/bin/env python3

"""把 Emception 的浏览器适配层与核心包落成站点可直接静态托管的 ESM 子树。

只做"搬运 + 四处改写"，不改其它字节：

1. `from 'emception'`  ->  `from '../core/index.js'`
      适配层按 npm 包名引用核心，静态服务器没有 import map，必须改成相对路径。
2. `new URL('./worker-entry', import.meta.url)`  ->  `'./worker-entry.js'`
      上游省略了扩展名（Vite/webpack 会补），裸静态服务器会 404。
3. `./subprocess_shim.py?raw`  ->  `./subprocess_shim.py.js`
      `?raw` 是 Vite 特性；这里预先生成一个 `export default "...";` 的模块。
4. `new Worker('./worker-entry.js', …)`  ->  `new Worker(new URL('./worker-entry.js', import.meta.url), …)`
      Worker 构造器的相对路径按文档基址解析，嵌到子目录会找错位置。

用法（两个目录都指向 npm 包的 `dist/`）：

    npm pack emception@4.4.0 @gameguild/emception-browser@4.4.0
    python tools/vendor_emception.py \\
        --adapter build/emception_probe/package/dist \\
        --core D:/tools/emception_probe/package/dist

输出到 `tools/playground_emception/{adapter,core}/`，随仓库提交（MIT，见 NOTICE）。
重跑本脚本等价于升级版本：产物必须与脚本一致，勿手改输出目录。
"""

from __future__ import annotations

import argparse
import json
import re
import shutil
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parent.parent
DEFAULT_OUT = ROOT / "tools" / "playground_emception"

WRITE_REWRITES = (
    ("from 'emception'", "from '../core/index.js'"),
    ("new URL('./worker-entry', import.meta.url)", "'./worker-entry.js'"),
    ("import SUBPROCESS_SHIM from './subprocess_shim.py?raw';",
     "import SUBPROCESS_SHIM from './subprocess_shim.py.js';"),
    # Worker 构造器的相对路径按"文档基址"而不是模块 URL 解析：嵌到子目录后必须
    # 显式锚定到 import.meta.url，否则会去找站点根的 worker-entry.js 然后 404。
    ("new Worker('./worker-entry.js', {",
     "new Worker(new URL('./worker-entry.js', import.meta.url), {"),
    # lld 靠 argv[0]/-flavor 判定后端；emcc 内部 spawn 的 /usr/bin/wasm-ld 走
    # callMain(argv.slice(1)) 会丢 argv[0]，必须显式补 -flavor wasm，否则 trap。
    ("        if (toolBasename === 'wasm-ld' || toolBasename === 'lld') {\n"
     "            argv = argv.map((a) => a\n",
     "        if (toolBasename === 'wasm-ld' || toolBasename === 'lld') {\n"
     "            if (!argv.includes('-flavor')) {\n"
     "                argv = [argv[0], '-flavor', 'wasm', ...argv.slice(1)];\n"
     "            }\n"
     "            argv = argv.map((a) => a\n"),
    # emcc 默认链接 -lstandalonewasm，其 .a 是指向 cache-misc bundle 的 symlink；
    # lld 的 pre-warm 清单漏了 cache-misc，运行期读到的内容不是合法归档 → unknown file type。
    ("const coreLibBundles = ['cache-core', 'cache-crt', 'cache-libc-variants', 'cache-libcxx-variants'];",
     "const coreLibBundles = ['cache-core', 'cache-crt', 'cache-libc-variants', 'cache-libcxx-variants', 'cache-misc'];"),
    # -l<name> 由 lld 自己在 FS 里解析，对应的 .a 可能是 symlink（如 libstandalonewasm.a
    # → cache-misc 的 pure 版）；上面的 pre-warm 只覆盖 bundle 实体与 argv 里的 .a 路径。
    ("                console.log(`${LOG_PREFIX}   Pre-warmed ${symWarmed}/${symlinkArgPaths.length} symlink .a paths for lld in ${elapsed(tSym)}`);\n"
     "            }\n",
     "                console.log(`${LOG_PREFIX}   Pre-warmed ${symWarmed}/${symlinkArgPaths.length} symlink .a paths for lld in ${elapsed(tSym)}`);\n"
     "            }\n"
     "            // [playground patch] 按 -L/-l 枚举库的真实路径，解析 symlink 后写入 lld 的 FS。\n"
     "            const libDirs = argv.filter((a) => a.startsWith('-L')).map((a) => a.slice(2));\n"
     "            const libNames = argv.filter((a) => a.startsWith('-l')).map((a) => `lib${a.slice(2)}.a`);\n"
     "            const resolvedPaths = [];\n"
     "            for (const d of libDirs) for (const n of libNames) resolvedPaths.push(`${d}/${n}`);\n"
     "            const unresolved = resolvedPaths.filter((p) => !bundleWarmedSet.has(p));\n"
     "            if (unresolved.length > 0) {\n"
     "                const mResults = await Promise.all(unresolved.map((p) => this.vfs.fetchFile(p).catch(() => null)));\n"
     "                let mWarmed = 0;\n"
     "                for (let j = 0; j < unresolved.length; j++) {\n"
     "                    if (mResults[j]) {\n"
     "                        try {\n"
     "                            instance.FS.writeFile(unresolved[j], mResults[j]);\n"
     "                            mWarmed++;\n"
     "                        }\n"
     "                        catch {\n"
     "                            /* ignore */\n"
     "                        }\n"
     "                    }\n"
     "                }\n"
     "                console.log(`${LOG_PREFIX}   Pre-warmed ${mWarmed}/${unresolved.length} -l resolved libs for lld`);\n"
     "            }\n"),
)

NOTICE = """Emception 浏览器运行时（vendored）

- emception 4.4.0        (核心包，tools/playground_emception/core)
- @gameguild/emception-browser 4.4.0（适配层，tools/playground_emception/adapter）

两者均由 https://www.npmjs.com/ 分发，许可 MIT。
本目录是其 `dist/` 的逐字节副本，仅做四处路径改写（见 tools/vendor_emception.py），
以便静态托管时无需 import map / Vite 的 `?raw` 支持。
"""


def copy_js(src: Path, dst: Path) -> int:
    count = 0
    for path in src.rglob("*.js"):
        if "__tests__" in path.parts:
            continue
        target = dst / path.relative_to(src)
        target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(path, target)
        count += 1
    return count


def rewrite_tree(tree: Path) -> None:
    for path in tree.rglob("*.js"):
        text = path.read_text(encoding="utf-8", errors="surrogateescape")
        for old, new in WRITE_REWRITES:
            text = text.replace(old, new)
        path.write_text(text, encoding="utf-8", errors="surrogateescape")


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--adapter", type=Path, required=True, help="适配层包的 dist/ 目录")
    parser.add_argument("--core", type=Path, required=True, help="核心包的 dist/ 目录")
    parser.add_argument("--out", type=Path, default=DEFAULT_OUT, help="输出目录")
    args = parser.parse_args(argv)

    for name, path in (("adapter", args.adapter), ("core", args.core)):
        if not path.is_dir():
            raise SystemExit(f"[缺少输入] {name}: {path}")

    if args.out.exists():
        shutil.rmtree(args.out)

    adapter_n = copy_js(args.adapter, args.out / "adapter")
    core_n = copy_js(args.core, args.out / "core")

    raw_py = args.out / "adapter" / "emscripten" / "subprocess_shim.py"
    if raw_py.is_file():
        raw_py.unlink()
    source_py = args.adapter / "emscripten" / "subprocess_shim.py"
    if not source_py.is_file():
        raise SystemExit(f"[缺少输入] {source_py}")
    module = args.out / "adapter" / "emscripten" / "subprocess_shim.py.js"
    module.write_text(
        "export default " + json.dumps(source_py.read_text(encoding="utf-8")) + ";\n",
        encoding="utf-8",
    )

    rewrite_tree(args.out)
    (args.out / "NOTICE.txt").write_text(NOTICE, encoding="utf-8")

    leftover_re = re.compile(r"from\s+['\"]emception['\"]|\.py\?raw['\"]|new Worker\(\s*['\"]")
    comment_re = re.compile(r"^\s*(\*|//)")
    leftovers = []
    for path in args.out.rglob("*.js"):
        for line in path.read_text(encoding="utf-8", errors="surrogateescape").splitlines():
            if comment_re.match(line):
                continue
            if leftover_re.search(line):
                leftovers.append(f"{path.relative_to(args.out).as_posix()}: {line.strip()[:60]}")
                break
    if leftovers:
        print("改写不完整:", *leftovers, sep="\n  ", file=sys.stderr)
        return 1

    print(f"vendored adapter={adapter_n} core={core_n} -> {args.out}")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
