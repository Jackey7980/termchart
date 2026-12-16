#!/usr/bin/env python3
"""nightly 各验证脚本共用的随机种子与随机数流。

种子来源顺序：命令行 --seed > 环境变量 TERMCHART_RANDOM_SEED > secrets 真随机。
每次运行都把种子打到 stdout（RANDOM SEED: ...），失败时凭这一行即可无损复现；
nightly 整轮只生成一个种子，通过环境变量传给所有脚本，报告里也回写该种子。

下游随机数用 random.Random 从「种子 + 脚本标签」派生，互不干扰且跨脚本可复现。
"""
from __future__ import annotations

import argparse
import hashlib
import os
import random
import secrets

ENV_SEED = "TERMCHART_RANDOM_SEED"
MASK64 = (1 << 64) - 1


def add_random_args(ap: argparse.ArgumentParser, default_cases: int = 0) -> None:
    ap.add_argument("--seed", type=int, default=None,
                    help="随机种子；不传则取环境变量或真随机，运行时会打印")
    ap.add_argument("--random-cases", type=int, default=default_cases,
                    help="在固定矩阵之外追加的种子化随机用例数")


def resolve_seed(explicit: int | None = None) -> int:
    if explicit is not None:
        return explicit & MASK64
    raw = os.environ.get(ENV_SEED, "").strip()
    if raw:
        try:
            return int(raw, 0) & MASK64
        except ValueError:
            pass
    return secrets.randbits(64)


def announce(seed: int, name: str, cases: int | None = None) -> None:
    line = f"RANDOM SEED: {seed} ({name})"
    if cases is not None:
        line += f" random_cases={cases}"
    print(line, flush=True)


def rng_for(seed: int, label: str) -> random.Random:
    digest = hashlib.sha256(f"{seed}:{label}".encode("utf-8")).digest()
    return random.Random(int.from_bytes(digest[:8], "big"))
