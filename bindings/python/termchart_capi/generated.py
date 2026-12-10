"""全覆盖 C 入口面 tc_gen_*（Python 侧公开入口）。

符号原型由 tools/gen_bindings.py 从 termchart_capi_generated.h 派生，禁止手改。
库构建时开启 TERMCHART_BUILD_CAPI_GENERATED=ON 才有这些符号；未开启时访问会
抛 AttributeError（显式失败，不静默降级）。

用法：
    from termchart_capi.generated import tc_gen_Chart_Chart
    code = tc_gen_Chart_Chart(...)
"""
from __future__ import annotations

from . import _capi as _c
from . import _capi_generated as _g


def __getattr__(name: str):
    if _c._LIB is None:
        _c._load()
    return getattr(_g, name)


def __dir__():
    return list(_g.__all__)
