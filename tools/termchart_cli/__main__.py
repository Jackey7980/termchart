"""支持 `python -m termchart_cli`（需把 tools/ 加入 sys.path 或 PYTHONPATH）。"""

from __future__ import annotations

import sys

from .cli import main

if __name__ == "__main__":
    sys.exit(main())
