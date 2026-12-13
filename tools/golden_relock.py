#!/usr/bin/env python3
"""golden_relock.py —— 概念版本升级时批量重锁 golden（规格 1.6.4 / 6.31）

概念语义变了、但编译器看不出来（例如 `dirty` 从"内容改了"扩成"内容或元数据改了"），
靠 golden 指纹定位受影响的快照并批量重录，成本按影响面走而不是固定 20 分钟。

安全契约（逐条对应规格）：
  * 前置校验在任何写操作**之前**全部做完；参数 / 版本 / 迁移说明任何一项不满足，
    一个字节都不写；
  * 每份 golden 由测试二进制按它自己的 case 重跑（fixture / 输入脚本 / 尺寸 /
    能力组合都写在 `.meta.json`），绝不拿"当前默认配置"重渲染一遍把 bug 固化进 golden；
  * 重录产物先落暂存目录，逐字节比对通过后才写 `.tmp`，全部成功再统一 rename；
    中途被 kill 最多留 `.tmp`，不会留下半份 golden；
  * 内容未变的 golden 不重写正文，只把 meta 里的概念版本推进到新版本（diff 为零）；
  * CI 只跑 `--check`（只读），写操作只在开发者本机跑。

用法：
    python tools/golden_relock.py --check
    python tools/golden_relock.py --concept C-02 --from 1 --to 2 [--dry-run]
    python tools/golden_relock.py --concept C-02 --from 1 --to 2 --only 'ansi_props/*'
    python tools/golden_relock.py --concept C-02 --from 1 --to 2 --rerun 'python my_rerun.py'

退出码：0 完成 / 1 参数 / 2 概念版本 / 3 目标空 / 4 指纹不一致 /
        5 重录失败 / 6 缺迁移说明 / 7 写入 IO 失败。
"""
from __future__ import annotations

import argparse
import difflib
import fnmatch
import json
import os
import shlex
import shutil
import subprocess
import sys
import tempfile
import time
import tomllib
from concurrent.futures import ThreadPoolExecutor
from pathlib import Path

REPO = Path(__file__).resolve().parents[1]
CONCEPTS_FILE = REPO / "docs" / "concepts.toml"
DEFAULT_ROOT = REPO / "tests" / "golden"

OK, BAD_ARGS, BAD_VERSION, EMPTY_TARGET, BAD_FINGERPRINT, RERUN_FAILED, NO_MIGRATION, IO_FAILED = range(8)


def load_concepts() -> dict[str, dict]:
    with CONCEPTS_FILE.open("rb") as stream:
        return tomllib.load(stream)


def migration_path(concept: str, version: int) -> Path:
    return REPO / "docs" / "migrations" / f"{concept}_v{version}.md"


def discover(root: Path) -> list[tuple[Path, dict]]:
    found = []
    for meta_path in sorted(root.rglob("*.meta.json")):
        try:
            data = json.loads(meta_path.read_text(encoding="utf-8"))
        except (OSError, json.JSONDecodeError) as exc:
            raise ValueError(f"元数据不可读：{meta_path.relative_to(REPO)} — {exc}") from exc
        golden = meta_path.with_name(meta_path.name[:-len(".meta.json")])
        if not golden.is_file():
            raise ValueError(f"元数据指向不存在的 golden：{golden.relative_to(REPO)}")
        found.append((golden, data))
    return found


def relpath(path: Path) -> str:
    return path.relative_to(REPO).as_posix()


def read_bytes(path: Path) -> bytes:
    return path.read_bytes()


def diff_summary(before: bytes, after: bytes, limit: int = 3) -> list[str]:
    old = before.decode("utf-8", errors="replace").splitlines()
    new = after.decode("utf-8", errors="replace").splitlines()
    # 跳过 unified diff 的三个头：报告要的是"前 3 行**内容**差异"，头会占满配额。
    lines = [line for line in difflib.unified_diff(old, new, lineterm="")
             if not line.startswith(("---", "+++", "@@"))]
    return lines[:limit]


def count_diff_lines(before: bytes, after: bytes) -> int:
    old = before.decode("utf-8", errors="replace").splitlines()
    new = after.decode("utf-8", errors="replace").splitlines()
    return sum(1 for line in difflib.unified_diff(old, new, lineterm="")
               if line.startswith(("+", "-")) and not line.startswith(("+++", "---")))


def parse_rerun(spec: str) -> list[str]:
    """rerun 命令支持 JSON 数组（Windows 路径含反斜杠时唯一可靠写法）或 shell 串。"""
    try:
        parsed = json.loads(spec)
        if isinstance(parsed, list) and parsed and all(isinstance(x, str) for x in parsed):
            return parsed
    except json.JSONDecodeError:
        pass
    return shlex.split(spec, posix=(os.name != "nt"))


def cmd_check(args: argparse.Namespace) -> int:
    concepts = load_concepts()
    root = Path(args.root).resolve()
    problems: list[str] = []
    checked = 0
    for golden, data in discover(root):
        for concept, version in data.get("concepts", {}).items():
            checked += 1
            if concept not in concepts:
                problems.append(f"{relpath(golden)}：未知概念 {concept}")
                continue
            expected = int(concepts[concept]["version"])
            if version != expected:
                problems.append(
                    f"{relpath(golden)}：{concept} 指纹 v{version} ≠ concepts.toml v{expected}"
                    f" —— 跑 python tools/golden_relock.py --concept {concept}"
                    f" --from {version} --to {expected}")
    for concept, spec in concepts.items():
        version = int(spec["version"])
        if spec.get("breaks") and version > 1:
            path = migration_path(concept, version)
            if not path.is_file() or not path.read_text(encoding="utf-8").strip():
                problems.append(f"{concept} breaks=true 但缺迁移说明：{relpath(path)}")

    if problems:
        print("概念版本一致性校验失败：", file=sys.stderr)
        for line in problems:
            print(f"  {line}", file=sys.stderr)
        return BAD_VERSION
    print(f"概念版本一致性校验通过：{checked} 个指纹 / {len(concepts)} 个概念")
    return OK


def cmd_relock(args: argparse.Namespace) -> int:
    if not args.concept or args.from_version is None or args.to is None or args.jobs <= 0:
        print("参数错误：--concept / --from / --to 必填，--jobs 必须为正", file=sys.stderr)
        return BAD_ARGS
    if args.from_version >= args.to:
        print(f"参数错误：--from ({args.from_version}) 必须小于 --to ({args.to})", file=sys.stderr)
        return BAD_ARGS

    concepts = load_concepts()
    spec = concepts.get(args.concept)
    if spec is None or int(spec["version"]) != args.to:
        current = spec and int(spec["version"])
        print(f"概念版本不匹配：{args.concept} 当前 v{current}，--to={args.to}", file=sys.stderr)
        return BAD_VERSION

    if spec.get("breaks") and args.to > 1:
        path = migration_path(args.concept, args.to)
        if not path.is_file() or not path.read_text(encoding="utf-8").strip():
            print(f"{args.concept} breaks=true 但缺非空迁移说明：{relpath(path)}", file=sys.stderr)
            return NO_MIGRATION

    root = Path(args.root).resolve()
    try:
        all_golden = discover(root)
    except ValueError as exc:
        print(exc, file=sys.stderr)
        return BAD_FINGERPRINT

    targets: list[tuple[Path, dict]] = []
    inconsistent: list[str] = []
    for golden, data in all_golden:
        version = data.get("concepts", {}).get(args.concept)
        if version is None:
            continue
        if version == args.from_version:
            targets.append((golden, data))
        elif version != args.to:
            inconsistent.append(f"{relpath(golden)}: v{version}")

    if inconsistent:
        print("指纹版本不一致（既不是 from 也不是 to），必须人看：", file=sys.stderr)
        for line in inconsistent:
            print(f"  {line}", file=sys.stderr)
        return BAD_FINGERPRINT

    if args.only:
        targets = [(g, d) for g, d in targets
                   if fnmatch.fnmatch(relpath(g), args.only)
                   or fnmatch.fnmatch(g.relative_to(root).as_posix(), args.only)]

    if not targets:
        report = root / "_relock" / f"{args.concept}_v{args.from_version}_to_{args.to}.md"
        print(f"目标集为空（--concept {args.concept} v{args.from_version}→v{args.to}）", file=sys.stderr)
        if report.is_file():
            print(f"已经做过：报告存在 {relpath(report)}", file=sys.stderr)
        else:
            print("可能原因：该概念没有 golden 依赖，或元数据缺字段。最近修改的 5 份 golden：", file=sys.stderr)
            recent = sorted((g for g, _ in all_golden), key=lambda p: p.stat().st_mtime, reverse=True)[:5]
            for path in recent:
                print(f"  {relpath(path)}", file=sys.stderr)
        return EMPTY_TARGET

    started = time.monotonic()
    tmp_root = Path(tempfile.mkdtemp(prefix="termchart-relock-"))
    try:
        rerun = (parse_rerun(args.rerun) if args.rerun else
                 [sys.executable, str(REPO / "tools" / "gen_golden.py"), "--out-dir"])
        # 自定义 rerun：每份 golden 独立进程（参数：暂存目录、golden 相对仓库路径）。
        # 默认 rerun：测试二进制一次跑完全部 golden 用例，每份 check_or_update 仍按
        # 自己的 case 独立计算（不共享可变状态），产物全部落暂存目录。
        if args.rerun:
            def run_one(item: tuple[Path, dict]) -> subprocess.CompletedProcess[str]:
                return subprocess.run(rerun + [str(tmp_root), relpath(item[0])],
                                      cwd=str(REPO), capture_output=True,
                                      encoding="utf-8", errors="replace", check=False)

            with ThreadPoolExecutor(max_workers=args.jobs) as pool:
                results = list(pool.map(run_one, targets))
            failures = []
            for (golden, _), result in zip(targets, results):
                if result.returncode != 0:
                    tail = (result.stderr or result.stdout).strip().splitlines()[-3:]
                    failures.append(f"{relpath(golden)}：退出码 {result.returncode}；" +
                                    " / ".join(tail))
        else:
            result = subprocess.run(rerun + [str(tmp_root)], cwd=str(REPO),
                                    capture_output=True, encoding="utf-8",
                                    errors="replace", check=False)
            failures = [] if result.returncode == 0 else [
                f"默认重录命令失败：退出码 {result.returncode}；" +
                " / ".join((result.stderr or result.stdout).strip().splitlines()[-3:])]

        if failures:
            print("重录失败（未写任何文件）：", file=sys.stderr)
            for line in failures:
                print(f"  {line}", file=sys.stderr)
            return RERUN_FAILED

        # 比对与失败清单全部先算完；任何一份产物缺失都归到 5，绝不部分写入。
        missing = [f"{relpath(g)}：暂存目录缺少重录产物"
                   for g, _ in targets if not (tmp_root / g.relative_to(root)).is_file()]
        if missing:
            print("重录产物缺失（未写任何文件）：", file=sys.stderr)
            for line in missing:
                print(f"  {line}", file=sys.stderr)
            return RERUN_FAILED

        plans = []
        for golden, data in targets:
            produced = read_bytes(tmp_root / golden.relative_to(root))
            current = read_bytes(golden)
            tolerance = int(data.get("case", {}).get("tolerance_lines", 0))
            changed = produced != current and count_diff_lines(current, produced) > tolerance
            plans.append((golden, data, produced, changed,
                          diff_summary(current, produced) if changed else [], tolerance))

        summary = (f"{len(plans)} 份，changed="
                   f"{sum(1 for p in plans if p[3])}, unchanged="
                   f"{sum(1 for p in plans if not p[3])}, failed=0")
        print(f"{'[dry-run] ' if args.dry_run else ''}重锁 {args.concept} "
              f"v{args.from_version}→v{args.to}：{summary}")

        if not args.dry_run:
            write_errors = commit(plans, args.concept, args.to, root)
            if write_errors:
                print("写入阶段 IO 失败（报告可续跑）：", file=sys.stderr)
                for line in write_errors:
                    print(f"  {line}", file=sys.stderr)
                return IO_FAILED

            elapsed = time.monotonic() - started
            report = root / "_relock" / f"{args.concept}_v{args.from_version}_to_{args.to}.md"
            lines = [
                f"# {args.concept} v{args.from_version} → v{args.to} 重锁报告",
                "",
                f"- 目标数：{len(plans)}",
                f"- changed={sum(1 for p in plans if p[3])}",
                f"- unchanged={sum(1 for p in plans if not p[3])}",
                "- failed=0",
                f"- 总耗时：{elapsed:.2f}s",
                "",
            ]
            for golden, _, _, changed, sample, tolerance in plans:
                if changed:
                    lines.append(f"## {relpath(golden)}（容差 {tolerance} 行）")
                    lines.append("```diff")
                    lines.extend(sample)
                    lines.append("```")
                    lines.append("")
            if elapsed > 600:
                lines.append("> 超过 10 分钟：fixture 太重，属于测试设计问题，应拆解。")
            try:
                report.parent.mkdir(parents=True, exist_ok=True)
                report.write_text("\n".join(lines), encoding="utf-8")
            except OSError as exc:
                print(f"报告写入失败：{exc}", file=sys.stderr)
                return IO_FAILED
            print(f"报告：{relpath(report)}")
        return OK
    finally:
        shutil.rmtree(tmp_root, ignore_errors=True)


def commit(plans: list, concept: str, version: int, root: Path) -> list[str]:
    """先把全部改动写成 .tmp，再统一 rename；失败清单返回给调用方（码 7）。"""
    staged: list[tuple[Path, Path, bytes]] = []
    errors: list[str] = []
    for golden, data, produced, changed, _, _ in plans:
        try:
            # 指纹两种情形都要推进：正文变了覆盖正文，正文没变只动 meta（diff 为零）。
            meta_target = golden.with_name(golden.name + ".meta.json")
            updated = dict(data)
            updated["concepts"] = dict(data.get("concepts", {}))
            updated["concepts"][concept] = version
            meta_content = (json.dumps(updated, ensure_ascii=False, indent=2) + "\n").encode("utf-8")
            tmp = meta_target.with_name(meta_target.name + ".tmp")
            tmp.write_bytes(meta_content)
            staged.append((tmp, meta_target, meta_content))
            if changed:
                body_tmp = golden.with_name(golden.name + ".tmp")
                body_tmp.write_bytes(produced)
                staged.append((body_tmp, golden, produced))
        except OSError as exc:
            errors.append(f"{relpath(golden)}：写暂存失败 — {exc}")
    if errors:
        for tmp, _, _ in staged:
            tmp.unlink(missing_ok=True)
        return errors

    for tmp, target, _ in staged:
        try:
            os.replace(tmp, target)
        except OSError as exc:
            errors.append(f"{relpath(target)}：改名失败 — {exc}")
    return errors


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="概念驱动 golden 批量重锁")
    parser.add_argument("--check", action="store_true", help="只读校验（CI 用）")
    parser.add_argument("--concept", help="概念 id，如 C-02")
    parser.add_argument("--from", dest="from_version", type=int, help="旧版本")
    parser.add_argument("--to", type=int, help="新版本（必须等于 concepts.toml 当前版本）")
    parser.add_argument("--dry-run", action="store_true", help="只打印计划，不写文件")
    parser.add_argument("--only", help="仅处理匹配 glob 的 golden")
    parser.add_argument("--jobs", type=int, default=min(8, (os.cpu_count() or 1)),
                        help="并发重录进程数，默认 min(8, CPU 核数)")
    parser.add_argument("--root", default=str(DEFAULT_ROOT), help="golden 根目录")
    parser.add_argument("--rerun", help="自定义重录命令（接收暂存目录与 golden 路径）")
    args = parser.parse_args(argv)
    return cmd_check(args) if args.check else cmd_relock(args)


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
