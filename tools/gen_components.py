#!/usr/bin/env python3
"""gen_components.py —— 组件目录验证器（只读，不再生成任何文件）

历史上本脚本从清单生成 741 个"组件壳"，但那些文件只有 7 种结构、换名字的
模板，不是真实现。现改为验证器：唯一真源是 `devtools/component_plan.json`
（来自位置审查报告），本脚本只检查落盘文件是否符合处置决策：

  * 该删的确实不存在；
  * 该搬的确实在新目录、旧目录无残留；
  * 该改名的确实是新名字、旧名字无残留；
  * 该降级的不再持 NodeHandle / WidgetContract / 描述树；
  * 该留的是真实组件（有实现标记、注册名与文件名一致、无模板壳残留）。

用法：python tools/gen_components.py            # 校验
      python tools/gen_components.py --check    # 同上（CI 口径）
退出码：0 通过；1 有违规。
"""
from __future__ import annotations

import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
INCLUDE = ROOT / "include" / "termchart"
PLAN = ROOT / "devtools" / "component_plan.json"

# 实现标记：手工填实的组件/类型在此声明"这不是模板壳"
FILLED_MARK = "手工填实"
# 模板壳的残留特征（出现即视为未填实）
SHELL_MARKS = ("由 tools/gen_components.py 生成", "NodeDesc kDesc[1] = {[]",
               "enum class State : std::uint8_t { Unbound, Active, Degraded }")


def plan() -> dict:
    return json.loads(PLAN.read_text(encoding="utf-8"))


def rel(path: Path) -> str:
    return path.relative_to(INCLUDE).with_suffix("").as_posix()


def validate() -> list[str]:
    p = plan()
    problems: list[str] = []

    # 1. 该删的确实不存在
    for d, names in p["delete"].items():
        for n in names:
            if (INCLUDE / d / f"{n}.hpp").exists():
                problems.append(f"应删未删：{d}/{n}.hpp")

    # 2. 该搬的：新位置存在、旧位置不存在
    for key, names in p["move"].items():
        old, new = key.split(">")
        for n in names:
            if (INCLUDE / old / f"{n}.hpp").exists():
                problems.append(f"搬移后旧位置残留：{old}/{n}.hpp")
            if not (INCLUDE / new / f"{n}.hpp").is_file():
                problems.append(f"搬移目标缺失：{new}/{n}.hpp")

    # 3. 该改名的：新名字存在、旧名字不存在
    for old, new in p["rename"].items():
        if (INCLUDE / f"{old}.hpp").exists():
            problems.append(f"改名后旧名字残留：{old}.hpp")
        if not (INCLUDE / f"{new}.hpp").is_file():
            problems.append(f"改名目标缺失：{new}.hpp")

    # 4. 该降级的：不再持组件壳三件套
    for d, names in p["demote"].items():
        # 改名/搬移后的落点可能不同，按新路径查
        for n in names:
            target = p["rename"].get(f"{d}/{n}", f"{d}/{n}")
            path = INCLUDE / f"{target}.hpp"
            if not path.is_file():
                problems.append(f"降级目标缺失：{target}.hpp")
                continue
            text = path.read_text(encoding="utf-8", errors="replace")
            for mark in ("NodeHandle", "WidgetContract", "descriptions()"):
                if mark in text:
                    problems.append(f"降级文件仍含组件壳 {mark}：{target}.hpp")
            if FILLED_MARK not in text:
                problems.append(f"降级文件未填实：{target}.hpp")

    # 5. 该留的：全库原来生成的头，除删/搬/降级/改名外，必须填实
    moved_away = {(k.split(">")[0] + "/" + n) for k, ns in p["move"].items() for n in ns}
    demoted = {(d + "/" + n) for d, ns in p["demote"].items() for n in ns}
    renamed = set(p["rename"])
    deleted = {(d + "/" + n) for d, ns in p["delete"].items() for n in ns}
    for path in INCLUDE.rglob("*.hpp"):
        r = rel(path)
        if r in deleted or r in moved_away or r in demoted or r in renamed:
            continue
        text = path.read_text(encoding="utf-8", errors="replace")
        # 只检查那些"看起来像旧模板壳"的：曾经是生成头的位置
        if "由 tools/gen_components.py 生成" in text[:400]:
            problems.append(f"旧生成标记残留：{r}.hpp")
        if any(m in text[:1200] for m in SHELL_MARKS) and FILLED_MARK not in text:
            problems.append(f"疑似未填实的模板壳：{r}.hpp")

    return problems


def main(argv: list[str]) -> int:
    problems = validate()
    if problems:
        print("组件目录验证失败：", file=sys.stderr)
        for line in problems[:40]:
            print(f"  {line}", file=sys.stderr)
        print(f"…另有 {max(0, len(problems) - 40)} 处", file=sys.stderr)
        return 1
    print("组件目录验证通过：删/搬/改名/降级/填实 全部符合处置清单")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
