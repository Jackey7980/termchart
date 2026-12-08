"""termchart-cli：termchart 的开发者工具链（环境体检 / 脚手架 / 依赖注入 / 单头分发）。

只依赖 Python 标准库，原因见 `log.py` 顶部说明。
入口：`python tools/setup_env.py <doctor|init|add|vendor>`，或
`python -m termchart_cli`（把 `tools/` 放进 PYTHONPATH 时）。
"""

from __future__ import annotations

__version__ = "1.0.0"
__all__ = ["__version__"]
