# 组件契约卡（保留面）

> **v0.5k 起本页不再是生成物**（错误清单修正 + P0：447 个 `*Component` 壳删除，
> 原生成器 `gen_contract_cards.py` 退役至 `devtools/archive/`）。契约的真源是
> 代码本身：`widget/contract.hpp`（Role / LabelSource / WidgetContract 13 字段）、
> `widget/behavior.hpp`（Behavior 基类与键位表）、`widget/behavior/*.hpp`（8 类真算法）。
> 机检：`tools/gen_components.py --check`（注册面 = 0 + 保留面 12 项齐）。

## 保留面 12 文件

| 文件 | 内容 | 行数 |
|---|---|---|
| `widget/behavior.hpp` | Behavior 基类：value/selected/scroll_top/rows/cols/text/cursor/expanded/pressed 状态 + 方向/Home/End/Enter/Esc 键位表 + measure/build 协议 | 293 |
| `widget/behavior/common.hpp` | 8 类共用的 Node IR 构建工具（AddContent / set_box） | 32 |
| `widget/behavior/continuous.hpp` | 连续值（slider/progress/scrollbar）：轨道约束、游标钳位 | 60 |
| `widget/behavior/discrete.hpp` | 离散选择（tabs/radio）：选中位 + 文本宽测量 | 61 |
| `widget/behavior/table.hpp` | 二维滚动表：表头/列线/视口行数 | 109 |
| `widget/behavior/tree.hpp` | 层级树：折叠可见性、缩进 2 格/层 | 84 |
| `widget/behavior/text_edit.hpp` | 文本编辑：真实光标 Fill 节点 | 45 |
| `widget/behavior/chart.hpp` | 图表：Y/X 轴 + 刻度标签 + 按宽均分柱 | 100 |
| `widget/behavior/push.hpp` | 按钮：label 宽 + 2 格内边距 | 42 |
| `widget/behavior/container.hpp` | 容器：HBox/VBox/Grid/Dock 聚合测量 | 122 |
| `widget/contract.hpp` | Role 28 值 / LabelSource 4 值 / WidgetContract 13 字段 + valid_contract | 160 |
| `termchart/node_handle.hpp` | 64 位代际句柄（32+32），槽 0 为空、raw/from_raw 往返 | 62 |

## 三问（每份契约必须答）

1. **符号问**：名字对应什么真实状态与真实方法？（→ 上表逐一有类有方法）
2. **golden 问**：能单独出图吗？（→ `tests/unit/widget/test_behavior_layer.cpp` /
   `test_contract_behavior.cpp` / `tests/unit/core/test_component_identity.cpp`）
3. **删除问**：删掉它能力会少吗？（→ 447 个壳删除后 97/97 全绿、golden 逐字节一致）

## 历史

- 2026-12-20 起 741 → 445 壳按位置审查收敛（§3.9.1）。
- 2027-01-02 §17.32 实扫：447 个 `*Component` 全是注册面（236 空壳 + 211 转发壳）。
- 2027-01-02 P0 执行：448 个文件删除（447 壳 + `command_spec.hpp` 重复实现 +
  `plugin_registry.hpp` 零消费注册表），能力数 0 减少。
