#!/usr/bin/env bash
# precommit.sh —— 提交前刷新机器生成口径，并跑完生成物一致性校验流程
#
# 用法：
#   scripts/precommit.sh            # 更新 README 统计口径 + 跑全部生成物校验
#   scripts/precommit.sh --check    # 只校验，不写文件（CI/只读环境用）
#
# 退出码：0 全绿；任一生成物（含 README 统计表）过期或校验失败即 1。

set -euo pipefail

repo_root="$(cd "$(dirname "${BASH_SOURCE[0]}")/.." && pwd)"
cd "$repo_root"

python_bin="python3"
command -v "$python_bin" >/dev/null 2>&1 || python_bin="python"

check_only=0
if [ "${1:-}" = "--check" ]; then
    check_only=1
fi

if [ "$check_only" -eq 0 ]; then
    # 口径由源码树实时统计；先刷新，后续 check_generated 再验证其余产物。
    "$python_bin" tools/gen_stats.py
else
    "$python_bin" tools/gen_stats.py --check
fi

# 生成物与生成器必须一致（清单与 CMake / CI 对齐）。
bash scripts/check_generated.sh
