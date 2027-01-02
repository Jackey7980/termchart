#!/usr/bin/env bash
# precommit.sh —— 提交前检查，按检查项性质分两类：
#
#   1. 派生自全仓库的生成物校验（gen_stats / gen_bindings / gen_gallery 等）：
#      必须全量一致，不按暂存区过滤（它们本质上是全仓库的函数）；
#   2. 只涉及单个文件的检查（分层/include 依赖、单位字面量、裸指针成员、
#      状态通道纪律、文档覆盖率）：只校验暂存区里本次要提交的文件，
#      这样分批提交不会被工作树里未暂存的其他改动误伤。
#
# 用法：
#   scripts/precommit.sh            # 刷新 README 统计 + 全量生成物校验 + 暂存区单文件检查
#   scripts/precommit.sh --check    # 只校验不写文件（CI/只读环境；单文件检查全量跑）
#
# 退出码：0 全绿；任一检查失败即 1。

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

# 第一类：全仓库派生的生成物一致性（清单与 CMake / CI 对齐）。
bash scripts/check_generated.sh

# 第二类：单文件类检查。
if [ "$check_only" -eq 1 ]; then
    # 只读模式没有"暂存区"语义：全量跑，与 CI guardrails 对齐。
    "$python_bin" tools/check_layers.py
    "$python_bin" tools/check_unit_literal.py
    "$python_bin" tools/check_no_raw_pointer_member.py
    "$python_bin" tools/check_state_channel.py
    "$python_bin" tools/check_doc_coverage.py
    exit 0
fi

staged_list="$(git diff --cached --name-only --diff-filter=ACMR 2>/dev/null || true)"
if [ -z "$staged_list" ]; then
    exit 0
fi

run_staged() {
    local script="$1"
    local pattern="$2"
    local -a files=()
    while IFS= read -r name; do
        [ -n "$name" ] || continue
        if [[ "$name" =~ $pattern ]] && [ -f "$name" ]; then
            files+=("$name")
        fi
    done <<< "$staged_list"
    if [ "${#files[@]}" -gt 0 ]; then
        echo "── $script（暂存区 ${#files[@]} 个文件）"
        # Windows CreateProcess 命令行上限约 32KB；一次传 700+ 路径会
        # "Argument list too long"，按批调用保持原有的逐文件校验语义。
        local batch=128
        local i
        for ((i = 0; i < ${#files[@]}; i += batch)); do
            "$python_bin" "tools/$script" --files "${files[@]:i:batch}"
        done
    fi
}

run_staged check_layers.py '^include/termchart/.*\.hpp$'
run_staged check_unit_literal.py '^(include/termchart/(layout|chart|widget|app|api)|src/(layout|chart|widget|app|api))/.*\.(hpp|cpp)$'
run_staged check_no_raw_pointer_member.py '^include/termchart/widget/.*\.(hpp|cpp)$'
run_staged check_state_channel.py '^(include/termchart/widget|src/widget)/.*\.(hpp|cpp)$'
run_staged check_comment_semantics.py '^include/termchart(_gui)?/.*\.hpp$'
run_staged check_doc_coverage.py '^include/termchart(_gui)?/.*\.hpp$'
