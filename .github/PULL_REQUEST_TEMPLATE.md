> [!IMPORTANT]
> **收工门（请务必留意）**：本仓库任何改动合入前必须过这一关——
> 1. `ctest --preset ninja` 全绿，写具体数字（如 `ctest 96/96`），不写「应该没问题」；
> 2. `cmake --build --preset ninja --target check_all` 通过（分层 / 自洽 / 生成物 / 每头独立编译）；
> 3. 全量重编 0 warning；
> 4. 生成物只重跑生成器（`generate_all` / `gen_golden.py`），禁止手改；
> 5. 涉及进度同步 `ROADMAP.md` 修订记录，`CHANGELOG.md` 补条目；
> 6. 汇报诚实：没跑的检查明确写「未跑」及原因。
>
> 规则原文见 [CONTRIBUTING.md 的 PR 清单](https://github.com/Jackey7980/termchart/blob/master/CONTRIBUTING.md)。下面「验证」和「清单」两项必须逐条填写，不许留空。

## 改动内容

<!-- 写做了什么、为什么做；不要粘贴大段 diff。 -->

## 关联

<!-- 例如 Closes #123；进度类改动必须同步在 ROADMAP.md 顶部「修订记录」加一行。 -->

## 验证

<!-- 必须写具体数字与命令，不要写“应该没问题”。 -->

- `ctest --preset ninja`：___ / ___ 通过
- `cmake --build --preset ninja --target check_all`：通过 / 未通过
- 全量重编 warning 数：___
- 浏览器示例编辑器（若改动 `tools/docs_site_assets/` 或 `tools/gen_docs_site.py`）：本地实测结论 + 命令

## 清单

- [ ] 改动是单一主题，没有把生成物与源码混在同一笔提交
- [ ] 新增/修改公开头已同步 `src/` 同名实现、单测与 `cmake/header_only.txt`（如需）
- [ ] 改过公开头已重生成 `single_include/termchart.hpp` 并同笔提交
- [ ] 没有改 `include/termchart/detail/*.hpp`、`tests/golden/` 等生成物（只重跑生成器）
- [ ] 没有引入第三方强制依赖
- [ ] 新增示例已在 `examples/` 对应 CMake 清单登记
- [ ] 文档描述已与源码对照，引用处注明依据
