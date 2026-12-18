# 端 × 能力位矩阵（生成物，禁手改）

> 由 `tools/gen_capability_matrix.py` 从 `backend/host/host.hpp` 的能力位
> 与 `backend/adapter/<端>/` 的端清单导出。缺能力位一律记 `—`，
> 不静默当作支持；降级路径见 `backend/host/host.hpp::fallback_for`。

| 端 | Color | Mouse | Clipboard | Cpr | Timer |
| --- | :---: | :---: | :---: | :---: | :---: |
| `ansi` | ✓ | ✓ | ✓ | ✓ | ✓ |
| `headless` | ✓ | — | — | — | ✓ |
| `png` | ✓ | — | — | — | ✓ |
| `tk` | ✓ | ✓ | ✓ | — | ✓ |
| `web` | ✓ | ✓ | ✓ | — | ✓ |

## 能力缺失时的降级路径

| 能力位 | 降级 |
| --- | --- |
| `Color` | `sgr-bold-reverse` |
| `Mouse` | `keyboard-navigation` |
| `Clipboard` | `selection-buffer` |
| `Cpr` | `query-size-once` |
| `Timer` | `external-pump` |
