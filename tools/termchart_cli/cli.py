"""termchart-cli 的 argparse 入口与四个子命令的编排。

子命令分工（互相不重叠）：
  doctor  只读：体检环境，给出可执行的建议
  init    写新目录：空目录 → 能编译的起步项目
  add     写已有项目：注入依赖，绝不生成跑不通的配置
  vendor  只搬文件：把 single_include/termchart.hpp 放到指定位置

`setup` 不在这里：那是仓库原有的环境安装流程，仍由 `tools/setup_env.py`
自己处理；本模块只在 argv 命中新子命令时被调用。
"""

from __future__ import annotations

import argparse
import sys
from pathlib import Path
from typing import List, Optional, Sequence

from .log import Log, confirm, default_log_path
from .modules import downloader, injector, probe, scaffolder
from .project import git_dirty

SUBCOMMANDS = ("doctor", "init", "add", "vendor")


def _common() -> argparse.ArgumentParser:
    common = argparse.ArgumentParser(add_help=False)
    common.add_argument("--no-color", action="store_true", help="禁用 ANSI 颜色")
    common.add_argument("-q", "--quiet", action="store_true", help="只输出警告与错误")
    common.add_argument("-v", "--verbose", action="store_true", help="输出命令原文等调试细节")
    return common


def build_parser(prog: str = "termchart-cli") -> argparse.ArgumentParser:
    parser = argparse.ArgumentParser(
        prog=prog,
        description="termchart 开发者工具链：体检环境、生成项目、接入已有工程。",
        epilog="示例：\n"
               "  %(prog)s doctor\n"
               "  %(prog)s init my-chart --deps fetchcontent\n"
               "  %(prog)s add --dry-run\n"
               "  %(prog)s vendor third_party/termchart\n",
        formatter_class=argparse.RawDescriptionHelpFormatter,
    )
    subparsers = parser.add_subparsers(dest="command", metavar="<子命令>")

    doctor = subparsers.add_parser("doctor", parents=[_common()], help="体检：编译器 / CMake / 终端能力")
    doctor.add_argument("path", nargs="?", default=None, help="要体检的目录（默认当前目录）")
    doctor.add_argument("--json", action="store_true", help="输出机器可读 JSON（CI 用）")
    doctor.add_argument("--strict", action="store_true", help="把 WARN 也当失败（退出码 1）")
    doctor.add_argument("--no-compile-check", action="store_true", help="跳过真实 C++20 编译验证（更快）")

    init = subparsers.add_parser("init", parents=[_common()], help="在空目录生成可编译的起步项目")
    init.add_argument("dir", nargs="?", default=None, help="目标目录（默认询问）")
    init.add_argument("--name", default=None, help="项目名（默认取目录名，清洗成合法 CMake target）")
    init.add_argument("--deps", choices=scaffolder.VALID_DEPS, default="fetchcontent",
                     help="termchart 接入方式")
    init.add_argument("--termchart-dir", type=Path, default=None, help="--deps subdir 时的源码目录")
    init.add_argument("--header", type=Path, default=None, dest="header_path",
                     help="--deps header 时用本地 termchart.hpp（离线）")
    init.add_argument("--ref", default=injector.DEFAULT_REF, help=f"git 引用（默认 {injector.DEFAULT_REF}）")
    init.add_argument("--yes", "-y", action="store_true", help="全部取默认值，不交互")
    init.add_argument("--dry-run", action="store_true", help="只打印将创建的文件")
    init.add_argument("--force", action="store_true", help="覆盖已存在文件（先备份 .bak）")

    add = subparsers.add_parser("add", parents=[_common()], help="把 termchart 接进已有项目")
    add.add_argument("dir", nargs="?", default=None, help="已有项目目录（默认当前目录）")
    add.add_argument("--mode", choices=injector.VALID_MODES, default="auto", help="接入方式（默认自动识别）")
    add.add_argument("--ref", default=injector.DEFAULT_REF, help=f"git 引用（默认 {injector.DEFAULT_REF}）")
    add.add_argument("--from", dest="from_path", type=Path, default=None,
                     help="本地 single_include/termchart.hpp 路径（离线）")
    add.add_argument("--yes", "-y", action="store_true", help="不询问，直接应用")
    add.add_argument("--dry-run", action="store_true", help="只打印将修改哪一行，不动硬盘")
    add.add_argument("--no-backup", action="store_true", help="不生成 .bak（不推荐）")
    add.add_argument("--force", action="store_true", help="已存在注入块时也重写")

    vendor = subparsers.add_parser("vendor", parents=[_common()], help="把单头文件放到指定目录")
    vendor.add_argument("dir", nargs="?", default=str(injector.HEADER_DIR), help="目标目录")
    vendor.add_argument("--from", dest="from_path", type=Path, default=None, help="本地单头路径")
    vendor.add_argument("--ref", default=injector.DEFAULT_REF, help="从 GitHub 取时的 ref")
    vendor.add_argument("--dry-run", action="store_true", help="只打印，不写文件")
    return parser


def _make_log(args: argparse.Namespace, target: Optional[Path]) -> Log:
    return Log(
        default_log_path(target),
        color=None if not getattr(args, "no_color", False) else False,
        quiet=getattr(args, "quiet", False),
        verbose=getattr(args, "verbose", False),
    )


# ─────────────────────────────────────────────────────────────────────────────
# doctor
# ─────────────────────────────────────────────────────────────────────────────

def _cmd_doctor(args: argparse.Namespace) -> int:
    target = Path(args.path).resolve() if args.path else Path.cwd()
    log = _make_log(args, target if target.exists() else None)
    if not target.exists():
        log.err(f"目录不存在：{target}")
        return 2

    with log:
        report = probe.run_doctor(target, log=log, compile_check=not args.no_compile_check)
        if args.json:
            print(probe.report_json(report))
            return probe.doctor_exit_code(report, strict=args.strict)

        log.step(f"环境体检：{target}")
        for finding in report.findings:
            line = f"[{finding.status}] {finding.name}: {finding.detail}"
            if finding.hint:
                line += f"  -> {finding.hint}"
            {"OK": log.ok, "WARN": log.warn, "FAIL": log.err}.get(finding.status, log.info)(line)

        print("", file=sys.stdout)
        if report.failed:
            log.err(f"有 {len(report.failed)} 项阻塞问题，先修它们再继续")
        elif report.warnings:
            log.warn(f"可用，但有 {len(report.warnings)} 条警告")
        else:
            log.ok("全部通过：可以 `init` 新项目或 `add` 接入已有工程")
        return probe.doctor_exit_code(report, strict=args.strict)


# ─────────────────────────────────────────────────────────────────────────────
# init
# ─────────────────────────────────────────────────────────────────────────────

_DEPS_CHOICES = {"1": "fetchcontent", "2": "subdir", "3": "header"}


def _prompt_init(args: argparse.Namespace) -> Optional[str]:
    """交互式补齐关键参数；返回 None 表示用户放弃。"""
    if args.yes or not sys.stdin.isatty():
        if args.dir is None:
            args.dir = "termchart-demo"
        return None
    try:
        if args.dir is None:
            answer = input("项目目录名 [termchart-demo]: ").strip()
            args.dir = answer or "termchart-demo"
        if args.deps == "fetchcontent":
            answer = input("接入方式 [1] FetchContent（联网）  [2] 本地源码  [3] 单头文件（默认 1）: ").strip()
            if answer:
                args.deps = _DEPS_CHOICES.get(answer, args.deps)
    except (EOFError, KeyboardInterrupt):
        print("", file=sys.stderr)
        return "已取消"
    return None


def _cmd_init(args: argparse.Namespace) -> int:
    if (message := _prompt_init(args)) is not None:
        print(message, file=sys.stderr)
        return 1
    root = Path(args.dir).expanduser()
    log = _make_log(args, root)

    with log:
        log.step(f"初始化项目：{root.resolve()}")
        if root.exists():
            info = probe.probe_dir(root)
            if info.state is probe.ProjectState.EXISTING_PROJECT and not args.force:
                log.err(f"{root} 已经是项目（构建系统：{', '.join(info.build_systems)}）："
                        f"接进已有工程请用 `add`，确实要覆盖请加 --force")
                return 2
            if info.state is probe.ProjectState.UNKNOWN and not args.force:
                log.warn(f"{root} 里有 {len(info.files)} 个文件但不识别构建系统，继续会只新增文件、不改动已有文件")

        try:
            result = scaffolder.scaffold(
                root,
                name=args.name,
                deps=args.deps,
                termchart_dir=args.termchart_dir,
                ref=args.ref,
                from_header=args.header_path,
                dry_run=args.dry_run,
                force=args.force,
                log=log,
            )
        except (RuntimeError, FileNotFoundError, ValueError) as exc:
            log.err(str(exc))
            return 2

        print("", file=sys.stdout)
        log.ok(f"生成 {len(result.created)} 个文件（跳过 {len(result.skipped)} 个已存在的）")
        if args.dry_run:
            log.step("dry-run：以上文件都没有真正写入")
            return 0
        log.step("下一步：")
        for step in result.next_steps():
            log.info("    " + step)
        return 0


# ─────────────────────────────────────────────────────────────────────────────
# add
# ─────────────────────────────────────────────────────────────────────────────

def _cmd_add(args: argparse.Namespace) -> int:
    root = Path(args.dir).resolve() if args.dir else Path.cwd()
    log = _make_log(args, root)
    if not root.is_dir():
        log.err(f"目录不存在：{root}")
        return 2

    with log:
        info = probe.probe_dir(root)
        log.step(f"目标：{root}")
        log.info(f"目录状态：{info.state.value}；构建系统：{', '.join(info.build_systems) or '未识别'}；"
                 f"包管理器：{', '.join(info.package_managers) or '无'}")

        if info.state is probe.ProjectState.EMPTY_DIR:
            log.err("这是空目录，没有可注入的构建文件。用 `init` 从零生成项目，或先建好 CMakeLists.txt")
            return 2

        dirty = git_dirty(root)
        if dirty:
            log.warn(f"检测到 {len(dirty)} 个未提交改动，工具会修改构建文件，建议先 commit")
            if not args.dry_run and not confirm("仍然继续？", assume_yes=args.yes, default=False):
                log.info("已取消，未改动任何文件")
                return 0

        try:
            plan = injector.build_plan(
                root, info, mode=args.mode, ref=args.ref, log=log,
                from_path=args.from_path, force=args.force, dry_run=args.dry_run,
            )
        except ValueError as exc:
            log.err(str(exc))
            return 2

        for note in plan.notes:
            log.info(note)

        if plan.empty():
            log.warn("没有需要改动的内容")
            return 0 if not plan.degraded else 3

        print("", file=sys.stdout)
        if not args.dry_run and not confirm(f"应用 {len(plan.changes)} 处改动？", assume_yes=args.yes):
            log.info("已取消，未改动任何文件")
            return 0

        written = injector.apply_plan(
            plan, log, dry_run=args.dry_run, backup=not args.no_backup
        )
        if args.dry_run:
            log.step("dry-run：以上 diff 都没有落地")
        else:
            log.ok(f"完成：写入 {written} 个文件；原文件备份为 *.bak")
        return 3 if plan.degraded else 0


# ─────────────────────────────────────────────────────────────────────────────
# vendor
# ─────────────────────────────────────────────────────────────────────────────

def _cmd_vendor(args: argparse.Namespace) -> int:
    dest = Path(args.dir).expanduser()
    log = _make_log(args, dest)
    with log:
        header = downloader.ensure_single_header(
            dest, log=log, from_path=args.from_path, ref=args.ref, dry_run=args.dry_run
        )
        if header is None:
            return 2
        log.step(f"来源优先级：--from > 仓库内 single_include > GitHub（当前：{downloader.describe_source()}）")
        log.info("用法：把该目录加入 include 路径，然后 `#include \"termchart.hpp\"`，并开启 C++20")
    return 0


# ─────────────────────────────────────────────────────────────────────────────

_HANDLERS = {
    "doctor": _cmd_doctor,
    "init": _cmd_init,
    "add": _cmd_add,
    "vendor": _cmd_vendor,
}


def main(argv: Optional[Sequence[str]] = None) -> int:
    argv_list: List[str] = list(sys.argv[1:] if argv is None else argv)
    parser = build_parser()
    args = parser.parse_args(argv_list)
    if args.command is None:
        parser.print_help()
        return 0
    return _HANDLERS[args.command](args)
