# 开发者 CLI：doctor / init / add / vendor

四个子命令共用一个入口 `python tools/setup_env.py <子命令>`，不需要安装额外 Python 包（只用标准库）。

```bash
python tools/setup_env.py doctor                     # 体检环境
python tools/setup_env.py init my-chart --deps header --yes   # 生成一个能编译的起步项目
python tools/setup_env.py add . --dry-run            # 先看会改哪些文件
python tools/setup_env.py vendor third_party/termchart        # 只取单头文件
```

也可以直接 `python -m termchart_cli`（在 `tools/` 目录下）。`setup_env.py` 原有的
`--profile` / `--features` / `--probe` 等参数行为完全不变：只有第一个参数命中
`doctor|init|add|vendor` 时才转交给 CLI。

## doctor：环境体检

```bash
python tools/setup_env.py doctor
python tools/setup_env.py doctor --json --strict     # CI：JSON + WARN 也判失败
python tools/setup_env.py doctor --no-compile-check  # 跳过 C++20 真编译，更快
```

检查项：编译器是否存在、能否真编译一段 C++20（concepts + ranges）、CMake / Ninja /
Python / git 版本、终端颜色能力、当前控制台编码。退出码：`0` 全通过，`1` 有 FAIL
（`--strict` 下 WARN 也算），`2` 目录不存在。

终端颜色判定只认明确标记（`TERM` / `COLORTERM` / `TERM_PROGRAM` / `CI`），不臆测真彩；
检测到非 UTF-8 编码会给出切换建议，但不会改你的 shell 配置。

## init：从空目录到能编译的项目

```bash
python tools/setup_env.py init my-chart --deps fetchcontent --yes
cd my-chart && cmake -S . -B build -G Ninja && cmake --build build
```

生成 `CMakeLists.txt` / `src/main.cpp` / `build.sh` / `build.bat` / `README.md` /
`.gitignore`。三种 `--deps`：

| 方式 | 生成物 | 适用场景 |
| --- | --- | --- |
| `fetchcontent`（默认） | CMake FetchContent 拉源码，自动 `TERMCHART_BUILD_TESTS/EXAMPLES/BENCH/CAPI=OFF` | 新项目、无本地源码 |
| `subdir` | `add_subdirectory(<termchart 源码目录>)`，可用 `--termchart-dir` 指定 | 已 clone 了 termchart、想改库本身 |
| `header` | 复制 `single_include/termchart.hpp` + FetchContent 静态库 | 想用单头，但知道单头只有声明与内联 |

**`header` 必须配静态库。** `single_include/termchart.hpp` 不是完整的 header-only：
非内联实现仍在 `libtermchart.a` 里。脚手架因此同时接上了 FetchContent 库，并把单头目录
用 `target_include_directories(... BEFORE ...)` 排在库的 `include/` 之前——否则
`#include "termchart.hpp"` 会命中库里那个极简伞形头（`examples/42` 踩过这个坑）。

`--deps header` 可用 `--header <本地 termchart.hpp>` 离线取文件；`--force` 覆盖已存在
文件（自动留 `.bak`），`--dry-run` 一个字节都不写。`--name` 可指定合法 CMake target 名。

**`init` 只支持 CMake。** xmake 没有 termchart 的 xrepo 包，单头又必须链静态库——生成
出来的 `xmake.lua` 一定跑不通，所以 CLI 直接拒绝，而不是给一份看起来能用的配置。已有
xmake 工程请用 `add --mode xmake` 只注入 include 目录。

## add：接入已有工程

```bash
python tools/setup_env.py add . --dry-run        # 先预览 diff
python tools/setup_env.py add .                  # 应用（自动 .bak）
python tools/setup_env.py add . --mode header --from /path/to/termchart.hpp
```

`--mode` 可选 `auto`（默认，按工程里的构建文件识别）/ `fetchcontent` / `header` /
`vcpkg` / `conan` / `xmake`。

- 注入用固定标记块 `# >>> termchart-cli >>> … # <<< termchart-cli <<<`，重复运行是
  **替换**而不是追加；位置固定在 `project()` 之后，避免 `add_executable` 出现在库目标之前。
- 默认先写 `<file>.bak`；`--no-backup` 关闭（不推荐）。`--dry-run` 只打印 diff。
- `header` 模式会检查 `TERMCHART_LIB_DIR`（指向 `libtermchart.a` 所在目录）；没给就
  **CMake 当场 FATAL_ERROR**，不会拖到链接期再报一堆 undefined reference。
- `vcpkg` 模式要求工程已有 `vcpkg.json`：写入本地 overlay port（`vcpkg-ports/termchart`）
  并在 manifest 里加 `termchart` 依赖；没有 manifest 时明确降级并提示，不假装成功。
- `conan` 模式写 `conan/recipes/termchart/{conanfile.py,conandata.yml}` 与
  `conanfile.txt` 的 `[requires]`。这份 recipe 在 Conan 2.30 上真跑过
  `conan create`（源码 zip 下载 → CMake 构建 → 打包 546 个头 + `libtermchart.a`）。
- `xmake` 模式只注入 `add_includedirs`，并在注释里写明还要自己 `add_linkdirs` /
  `add_links`（这是 xmake 无包管理器的现实，CLI 不会假装它自动解决）。
- `--ref` 指定 git 分支/tag（默认 `master`），`--force` 在已有注入块时也重写。
- 退出码：`0` 成功，`2` 用法/目录错误，`3` 部分降级（例如显式要 vcpkg 但缺 `vcpkg.json`）。

## vendor：只搬单头

```bash
python tools/setup_env.py vendor third_party/termchart
python tools/setup_env.py vendor third_party/termchart --from ./single_include/termchart.hpp
python tools/setup_env.py vendor third_party/termchart --dry-run
```

优先用仓库内的 `single_include/termchart.hpp`（离线、零等待），否则从 GitHub raw 下载，
校验文件存在且不小于 4 KiB。内容相同的重复运行不会写文件，也不会产生 `.bak`；内容变化
会先备份再覆盖。下载失败时给出 `curl` 命令作兜底，不静默留一个坏文件。

## 测试与 CI

```bash
python tools/tests/test_termchart_cli.py                    # 21 项离线回归
TERMCHART_CLI_E2E=1 python tools/tests/test_termchart_cli.py # 追加真 configure + build
cmake --build --preset ninja --target check_cli             # 已接进 check_all
```

回归锁住的是「改别人工程不翻车」：注入幂等、注入点位置、dry-run 不落盘、覆盖前备份、
单头必须显式要静态库、生成物不残留 `@@PLACEHOLDER@@`。E2E 会真的编译 termchart 静态库，
所以默认关闭。

## 常见坑

- **Windows + 中文用户名**：Conan 默认的 MinGW Makefiles 会把含中文的路径按 ANSI 破坏；
  加 `-c tools.cmake.cmaketoolchain:generator=Ninja`。CLI 自身的 `init` 一律生成 Ninja 命令。
- **控制台乱码**：设 `PYTHONUTF8=1`，或在 Windows Terminal / VS Code 终端里运行。
  库本身输出的是 UTF-8，CLI 在无法解码时会降级为 `?` 而不是抛异常。
- **改了公开头**：重新生成 `single_include/termchart.hpp`（`generate_all`），否则 `vendor`
  拿到的单头会跟库版本不一致。
