#!/usr/bin/env python3
"""gen_golden_meta.py —— golden 旁挂元数据（概念指纹 + case 描述）

`--init` 只为**还没有** meta 的 golden 建初始指纹，绝不覆盖 relock 已推进的版本；
`--check` 校验每份 golden 都有 meta、case 描述与本表一致（版本一致性归
`golden_relock --check` 管，两处职责不重叠）。

case 描述是 relock 的"按原样重跑"依据：fixture、输入脚本、尺寸、能力组合。
golden_runner 的 check_or_update 每次调用都按这份 case 独立计算，不共享可变状态。
"""
from __future__ import annotations

import argparse
import json
import sys
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GOLDEN = ROOT / "tests" / "golden"

# 每组 golden 的概念依赖、输入脚本、尺寸与能力组合。概念版本初始都是 1，
# 与 docs/concepts.toml 对齐；升级由 golden_relock 推进，生成器不碰。
GROUPS = {
    "ansi_props": {
        "concepts": ["C-06", "C-09", "C-11"],
        "input": "tests/golden/test_golden_ansi_props.cpp",
        "size": [80, 24],
        "capabilities": {"color": "truecolor", "width": "east-asian"},
    },
    "scene_raster": {
        "concepts": ["C-09", "C-10", "C-11", "C-12"],
        "input": "tests/golden/test_golden_scene_raster.cpp",
        "size": [26, 11],
        "capabilities": {"color": "truecolor"},
    },
    "snapshot_json": {
        "concepts": ["C-06", "C-11", "C-12"],
        "input": "tests/golden/test_golden_exports.cpp",
        "size": [40, 12],
        "capabilities": {"color": "truecolor"},
    },
    "snapshot_text": {
        "concepts": ["C-11", "C-12"],
        "input": "tests/golden/test_golden_exports.cpp",
        "size": [40, 12],
        "capabilities": {"color": "none"},
    },
    "vector_svg": {
        "concepts": ["C-09", "C-11", "C-12"],
        "input": "tests/golden/test_golden_exports.cpp",
        "size": [40, 12],
        "capabilities": {"color": "truecolor", "vector": "svg"},
    },
    "spatial3d": {
        "concepts": ["C-09", "C-11", "C-12"],
        "input": "tests/golden/test_golden_chart_spatial.cpp",
        "size": [48, 20],
        "capabilities": {"color": "truecolor", "raster": "braille-halfblock"},
        "tolerance_lines": 16,
    },
    "spatial4d": {
        "concepts": ["C-09", "C-11", "C-12"],
        "input": "tests/golden/test_golden_chart_spatial.cpp",
        "size": [48, 20],
        "capabilities": {"color": "truecolor", "raster": "braille-halfblock"},
        "tolerance_lines": 16,
    },
}
DEFAULT_GROUP = {
    "concepts": ["C-11", "C-12"],
    "input": "tests/golden/golden_runner.cpp",
    "size": [80, 24],
    "capabilities": {"color": "truecolor"},
}


def make_meta(golden: Path) -> dict:
    group = GROUPS.get(golden.parent.name, DEFAULT_GROUP)
    return {
        "concepts": {cid: 1 for cid in group["concepts"]},
        "case": {
            "fixture": f"{golden.parent.name}/{golden.stem}",
            "input": group["input"],
            "size": group["size"],
            "capabilities": dict(group["capabilities"]),
            **({"tolerance_lines": group["tolerance_lines"]}
               if "tolerance_lines" in group else {}),
        },
    }


def main(argv: list[str]) -> int:
    parser = argparse.ArgumentParser(description="golden 概念指纹初始化/校验")
    parser.add_argument("--init", action="store_true", help="只为缺失的 meta 建初始指纹")
    parser.add_argument("--check", action="store_true", help="只读校验")
    args = parser.parse_args(argv)
    if args.init == args.check:
        print("必须且只能指定 --init 或 --check 之一", file=sys.stderr)
        return 2

    goldens = sorted(p for p in GOLDEN.rglob("*.txt") if not p.name.endswith(".tmp"))
    created = 0
    problems: list[str] = []
    for golden in goldens:
        path = golden.with_name(golden.name + ".meta.json")
        expected = make_meta(golden)
        if args.init:
            if path.exists():
                continue
            path.write_text(json.dumps(expected, ensure_ascii=False, indent=2) + "\n",
                            encoding="utf-8")
            created += 1
        else:
            if not path.exists():
                problems.append(f"缺元数据：{path.relative_to(ROOT).as_posix()}")
                continue
            try:
                actual = json.loads(path.read_text(encoding="utf-8"))
            except (OSError, json.JSONDecodeError) as exc:
                problems.append(f"元数据不可读：{path.relative_to(ROOT).as_posix()} — {exc}")
                continue
            if actual.get("case") != expected["case"]:
                problems.append(f"case 描述过期：{path.relative_to(ROOT).as_posix()}")
            if set(actual.get("concepts", {})) != set(expected["concepts"]):
                problems.append(f"概念集合不符：{path.relative_to(ROOT).as_posix()}")

    if args.init:
        print(f"已建 {created} 份初始指纹（共 {len(goldens)} 份 golden，不覆盖已有指纹）")
        return 0
    if problems:
        for line in problems:
            print(line, file=sys.stderr)
        return 1
    print(f"golden 元数据校验通过：{len(goldens)} 份")
    return 0


if __name__ == "__main__":
    raise SystemExit(main(sys.argv[1:]))
