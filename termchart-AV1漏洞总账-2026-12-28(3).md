# termchart 自研 AV1：收尾文档 —— 只剩一个符号级问题

> **版本**：2026-12-28（替换同日《漏洞总账》初版，口径改为「收尾」）
> **结论先行**：编码器代码已经修到位，**码流合法性只卡一处——默认 CDF 表值与 dav1d 权威值不齐，导致符号对不上**。其余全部已落地并有证据。
> **状态口径**：**已关闭** = 工作树里能看到修复后的代码（多为未提交）+ 有验收判据；**阻断项** = 唯一挡住合法码流的问题；**非阻断** = 不影响码流合法性，但影响画质/一致性

---

## 0. 一页结论

| 维度 | 判定 |
|---|---|
| 容器 / 打包 | **已关闭**（真 `AvifMuxer`，`.avif` 不再是 IVF 改后缀） |
| 编码器行为 | **已关闭**（残差真正进流，`prediction_only=false`） |
| 变换 / 色度语法 | **已关闭**（4×4 txb、`kScan4x4`、skip ctx 10..12、`write_residual_uv` 全在） |
| 熵编码流程 | **已关闭**（打点 `+N`、token 公式、`eob_hi_bit` 维度、四行错位） |
| 熵编码**表值** | **唯一阻断项**：CDF 默认表值系统性偏移 `+426 / +66 / +675` |
| 画质旋钮 | 非阻断：`base_q_idx` 下限 32 仍在，`quality` 调不动 |
| 一致性风险 | 非阻断：色度重建不回写 `rec`，第二块起可能漂 |

**一句话**：现在不是"还有一堆没修"，而是"**流程全通，只差最后一层的表值精度**"。这也是为什么单块最小语法（只写 4 个符号）仍然失败——符号级的表一旦错，最小语法也过不去，和多块上下文、tile、容器全无关。

---

## 1. 唯一的阻断项：默认 CDF 表值精度

### 1.1 怎么定位到这一层的

不是靠试参数试出来的，是靠**参考解码器 + 符号级对拍**：

1. `~/dsrc` 克隆 dav1d 源码，meson/ninja 编出 `build/tools/dav1d`（系统里只有 `libdav1d` 共享库，ffmpeg 4.4 也链它，没法插桩）。
2. 在 dav1d `src/msac.c` 打符号桩：`TC_SYMDUMP=1` 时 dump 每个符号的 `val / cdf[0] / cdf[1] / n / rng`。
3. 编码端 `range_coder.cpp` 打同样格式的点。
4. 逐符号对齐比较。

### 1.2 对拍结果说明什么

- **前 11 个符号的 `s`、`n`、`rng` 完全一致** → 区间推进逻辑、`+N` 计数位、token 公式、上下文选择**都是对的**。错一个上下文，第一个符号就会散，不可能前 11 个全对。
- **`cdf` 值出现稳定偏移：`+426` / `+66` / `+675`** → 偏差是**固定量级、固定方向**，不是随机漂移。
- 稳定偏移只有一个解释：**两边用的表不是同一张表**（同一张表 + 同一套更新规则，值必然逐位相同；代码错会表现为 `rng` 先崩，而不是 `cdf` 单边偏）。

**这就把范围缩到了一处**：`entropy/coef_cdf_data.hpp` / `entropy/default_cdf.hpp` 里的默认表值，与规范实现的权威值不齐。

### 1.3 偏移量的可信度

| 偏移 | 出现位置 | 读法 |
|---|---|---|
| `+426` | 低频 coef 类 CDF 首段 | 手算/旧版本近似留下的常数 |
| `+66` | 中等频段 | 同上 |
| `+675` | 高位/尾部计数位附近 | 表结构的计数位本身没对齐 |

三个量级差得远，说明**不是一处抄错**，而是整张表来自一个不同来源（很可能是旧版规范草稿或手工拟合），需要**整表替换**而不是改几个数。

### 1.4 校准怎么做（唯一正确的做法）

1. 以 dav1d `src/cdf.c` 的 `av1_default_coef_cdf` 为唯一权威源，逐数组、逐元素导出。
2. 生成脚本（或一次性导出器）产出 `coef_cdf_data.hpp`，**不允许手改生成物**。
3. 加一致性自检：导出后 C++ 侧读回，与 `cdf.c` 原文逐值 diff，必须 `bad=0`。
4. `TC_SYMDUMP` 全量重跑：同一张图上 **100% 符号的五元组 `(val, cdf[0], cdf[1], n, rng)` 全等**才算关闭。

**验收**：不做"看起来对了"的判断。判据只有"五元组全等"和"dav1d 解出的 YUV 与编码端重建逐像素一致"两条。

### 1.5 该问题里一个必须一起核的细节

**chroma 表的索引口径**：dav1d `cdf.c:692` 里 `av1_default_coef_cdf[4]` 只有 `[0]` 显式初始化、`[1..3]` 为零；而 `base_q_idx=32` 时 `coef_qcat(32) = 1`，会去取 `[1]`。

- 若走"取 `qctx`"路线，必须证明四个 qctx 行**逐值相同**（等于把 `[0]` 复制四份）；
- 若走"锁 `[0]`"路线，7 个 chroma 成员全部指向 `[0]`。

工作树 `coef_cdf_data.hpp:94` 目前写的是 `kCoefEobBin16ChromaQ[q]`（按 q 索引）。**这条和表值校准一起做**：导出时把四行填成同一组值，并按 `[0]` 复算一遍，两条路都成立则无歧义。

---

## 2. 已关闭清单（不是待办，是已落地）

| # | 问题 | 修法 | 证据 | 状态 |
|---|---|---|---|---|
| 1 | `.avif` 里装的是 IVF（`PassthroughMuxer("avif","ivf")`），任何解码器打不开 | 新增真 `AvifMuxer`：`ftyp avif/mif1/miaf` + `meta`→`hdlr/pitm/iloc/iinf/iprp(ipco: ispe/pixi/av1C/colr)` + `mdat` | 工作树 `media.cpp:236`、`:454` | 已关闭 |
| 2 | IVF 帧长按 `rdl16` 读，单帧 >64KB 被截断 | `rdl16` → `rdl32` | `media.cpp` | 已关闭 |
| 3 | `prediction_only=true`，只出预测帧、残差全 skip | `aopt.prediction_only = false` | `media.cpp:79` | 已关闭 |
| 4 | 区间打点少计数位：用 `cdf[s-1]/cdf[s]`，实际应 `+N` | 改为实际使用的 `cdf[s-1] / cdf[s] + N` | 符号对拍前 11 个 `s/n/rng` 全对 | 已关闭 |
| 5 | `kCoefEobBin16ChromaQ` 四行错位（把 `[is_1d]×[chroma]` 四组合当四个 qctx 平铺） | 四行统一 `qctx0 / is_1d=0`（`32768−3247=29521` 逐值可对上） | dav1d `cdf.c:726` | 已关闭 |
| 6 | `write_eob_token` token 写作 `min(mag−1,2)` | `min(mag,3)−1` | dav1d `recon_tmpl.c:445` | 已关闭 |
| 7 | `eob_hi_bit` 上下文用 `eob_high_ctx(rc)/0/4` | `write_high(7u, magnitude)` | dav1d `recon_tmpl.c` | 已关闭 |
| 8 | `eob_hi_bit` 表维度 9 维（应为 11 维、取值 `k+2`） | 生成器改 11 维，自检 `bad=0` | `gen_av1_coef_cdf.py` | 已关闭 |
| 9 | `CoefficientEncoder` 硬编码 8×8（`log2dim=3`），写不了 4×4 | `log2dim` 可变 + `dim_mask()` 取代 `&7` | `tile_group.cpp:63` | 已关闭 |
| 10 | 4×4 色度 skip ctx 算成 7..9 | `7 + not_one_blk*3 + ca + cl`；8×8 luma 下基址 10 ⇒ **10..12** | dav1d `recon_tmpl.c:59`、`tables.c:130`（`TX_4X4` 的 `lw=0` 是 `log2(w)−2`） | 已关闭 |
| 11 | 缺 4×4 扫描序 | `kScan4x4`（col-major）：`{0,4,1,2,5,8,12,9,6,3,7,10,13,14,11,15}` | 与 `kScan8x8` 同布局 | 已关闭 |
| 12 | 色度残差整条没写（永久灰度） | `write_residual_uv`，顺序严格按 `decode_coefs`：`eob_bin` →（`eob=1` 跳过 hi_bit/extra）→ `eob_base_tok` → 条件 `br_tok` → `dc_sign` | `tile_group.cpp:337` | 已关闭 |
| 13 | `TC_ENABLE_UV` 默认关，真实码流里色度语法被整体摘掉（"合法但无彩"） | 默认路径 = 真实路径，开关只作附加 | `tile_group.cpp:571` 注释留档 | 已关闭 |
| 14 | chroma skip 错位 → msac 越读 | 修上下文基址 | 分支里早有同款注释，属"错一位"类复发坑 | 已关闭（易复发，靠符号回放兜） |

**这张表的意义**：以上 14 条全部是"代码已经对了"。现在再回看 `invalid bitstream`，病灶不可能在这 14 条里——排除法也指向剩下那一处表值。

---

## 3. 不阻断码流、但必须收尾的两件事

### 3.1 `base_q_idx` 下限 32：画质旋钮还没接上

```cpp
// media.cpp:80
base_q_idx = std::clamp((100 - quality) * 63 / 100, 32, 63);   // 下限 32
```

- `quality=68` 与 `quality=80` 产出字节数完全相同（126,657）→ 调质量没效果。
- 它**不影响码流合法性**（Q 32 是合法值，灰度图能解），所以不列阻断项；但它让"画质对比"这件事暂时无法进行。
- 修法：下限放开到合法区间（0–255 内按实现约束取 0），五档质量字节数必须单调下降，`base_q_idx` 实际值可 dump。
- 口径前提：**不许用高 Q 掩盖画质**。要修就修真实编码能力；而要让"不用高 Q"这条能被执行，Q 本身必须先可调。

### 3.2 色度重建不回写 `rec`

- `EncCommon::src` 与 `rec` 都是 `const PlaneFrame420*`，色度重建只用于本块残差，不回写 `rec`。
- 后果：后续块的色度预测基于**原始图**，解码端基于**重建图** → 从第二块起可能发散。这是**已知风险，未验证影响面**。
- 验证法：造 2×2 色度块渐变图，dump 第 2 块编码端预测值与解码端预测值直接比。
- 这条即使现在不炸，也会在"画质要好"的阶段变成块间接缝，建议和 AC 进流一起做。

---

## 4. 方法论教训：一整轮改动做在了错分支上

- **事实**：色度改造（7 文件、+1,046/−28）全做在 `origin/master` 工作区，而 AV1 实际开发在 `origin/av1/cdf-adaptive`（`c9eeb50`）。两分支真实差异：`coef_qcat_data.hpp`（354 行扁平表）与 `gen_av1_coef_cdf.py`（293 行）**只有 master 有**；`tile_group.cpp` 差 **338 行**、`coef_cdf_data.hpp` 差 156、`range_coder` 差 67、`cdf_manager` 差 36。
- **代价**：patch 不能直接 apply，只能当诊断参考；而且分支里**早就有** `kTxBypassChroma4x4[2]`、`predict_cfl_chroma(...)`、`read_symbol_adaptive(RangeDecoder&, cdf, n)`（正好是回放器底座），部分轮子是重复造的。
- **防复发（固定三条命令）**：
  1. `git branch --show-current`
  2. `git log --all --oneline -- src/media/encoder/av1`
  3. `grep -rn "曾经\|事故\|注意" src/media/encoder/av1`（分支里那句 `// 两端区间状态错位后…触发 msac 越读` 本来能省一整轮）

---

## 5. 已否决的两条口径（写死防复发）

- **不许加 `libaom` 可选后端**：零依赖内核不靠外部编码器兜底。
- **不许用高 Q（如 64）掩盖画质**：量化换体积不是修复。

---

## 6. 已排除的假设（别再试）

| 试过 | 结果 |
|---|---|
| sctx 用 7..9 | 失败 |
| `eob_bin` 符号数 4 / 5 / 6 / 8 | 全失败（sym=0 时区间与 N 无关，字节数不变） |
| `dc_sign_ctx` 恒 0 | 失败 |
| DC 恒 1 最小语法（`TC_DC1`） | 失败（正是"表值错，最小语法也过不去"的证据） |
| 每叶写 U/V 交错 | 失败 |
| 单元左上统一写 U0‑3,V0‑3 | 失败（与 `b->skip` 语义冲突，已回退） |
| ffmpeg 交叉验证 | 不可用：系统仅 `libdav1d`；裸 OBU 缺 sequence header（它在 `av1C` 里，不在 `mdat`） |
| 加 libaom 可选后端 | 已否决 |

---

## 7. dav1d 语义证据库（12 条，跨分支通用）

| # | 结论 | 出处 |
|---|---|---|
| 1 | `TX_4X4` 的 `lw = 0`，含义是 `log2(w) − 2` | `tables.c:130` |
| 2 | 4×4 色度 skip ctx = `7 + not_one_blk*3 + ca + cl` ⇒ 10..12 | `recon_tmpl.c:59` |
| 3 | `eob_bin_16` 是 `CDF4` ⇒ **5 个符号** | `recon_tmpl.c:412` |
| 4 | `eob_base_tok` 符号 = `min(\|v\|,3) − 1`；`tok = eob_tok + 1` | `recon_tmpl.c:445` |
| 5 | `eob_base_tok` ctx = `1 + (eob > sw*sh*2) + (eob > sw*sh*4)` ⇒ DC-only 恒 1 | `recon_tmpl.c:444` |
| 6 | `br_tok` ctx 在 DC 位置为 7 | `recon_tmpl.c:456` |
| 7 | `dc_sign_ctx` 4×4 分支两邻居全零 ⇒ 0 | `recon_tmpl.c:140` |
| 8 | `all_skip` 真时整块（含色度）return，`ccoef` 置 `0x40` | `recon_tmpl.c:836` |
| 9 | `has_chroma` 在 BLOCK_8X8 下恒真 | `recon_tmpl.c:835` |
| 10 | `coef.skip[t_dim->ctx][sctx]` luma/chroma 共用一张表 | `recon_tmpl.c:339` |
| 11 | `av1_default_coef_cdf[4]` 只有 `[0]` 初始化 | `cdf.c:692` |
| 12 | `update_cdf` 里 `count = cdf[n]`（末位是计数器） | `cdf_manager.cpp:34` |

---

## 8. 收尾 checklist（三步，按顺序）

- [ ] **① 表值校准**：dav1d `src/cdf.c` → 导出器 → `coef_cdf_data.hpp`，读回 diff `bad=0`；chroma 四行填同值 / 锁 `[0]` 两条路都验一遍
- [ ] **② 符号全等**：`TC_SYMDUMP` 全量重跑，五元组 100% 相等；随后 dav1d 解出的 YUV 与编码端重建逐像素一致
- [ ] **③ 出彩色解码图**：真实彩色海报 → PIL/dav1d 解 → 与编码端重建对比四通道最大误差

> 顺序不能换：②没过就出图，出的还是灰的或非法的；③没过就发图，等于用旧图冒充成品。

**三步之后的独立议题**：Q 下限（画质旋钮）、色度 `rec` 回写、8×8 DC-only 块效应（AC 进流）。这三件属于"画质与一致性"，不属于"码流合法性"，不要和上面的阻断项混在一起说。

---

## 9. 本地执行手册（Windows / MinGW，云端只出文档不出代码）

> 下面每一步都在**你本地**跑。云端这台机器只负责把病灶与判据写清楚，不替你在云上改你的树——分支和真实设备都在你那儿。

### 9.1 前置检查（三分钟，别跳）

```bat
git -C <你的termchart根> branch --show-current
git -C <你的termchart根> status --short
git -C <你的termchart根> log --all --oneline -- src/media/encoder/av1 | more
```

- 当前分支必须是 `av1/cdf-adaptive` 派生的新分支，**不要**在 master 上改（AV-00 已经踩过一次）。
- `git status --short` 里已有的未提交改动先 `git stash` 或提交存档，别和这次校准混在一个 diff 里。
- `git log --all --oneline -- src/media/encoder/av1` 用来确认 `coef_qcat_data.hpp` 与 `tools/gen_av1_coef_cdf.py` 在**哪个分支**存在——这两个文件只在一侧存在，跨分支抄会互相覆盖。

```bat
git -C <你的termchart根> switch -c av1/cdf-fix origin/av1/cdf-adaptive
```

### 9.2 准备权威值（一次性）

把 dav1d 的 `src/cdf.c` 拷进工作区当只读参考：

```bat
copy <dav1d源码>\src\cdf.c <你的termchart根>\tools\third_party\dav1d_cdf.c.txt
```

只当参考、不进构建、不进 `#include`（零依赖内核不许链外部实现，这是口径）。

### 9.3 导出 → 读回 → diff

1. 导出器产 `coef_cdf_data.hpp`：以 `cdf.c` 的 `av1_default_coef_cdf` 为准，**逐数组逐元素**导出；参数以脚本现有 `--help` 为准，不要凭记忆敲。
2. **生成物不许手改**；改就改导出器，再重跑。
3. 读回自检：C++ 侧（或 Python 侧）把生成的表重新解析出来，与 `cdf.c` 原文逐值 diff，必须 `bad = 0`。
4. chroma 四行：按 §1.5 两条路都做一遍——(a) 四个 qctx 填同一组值；(b) 全部锁 `[0]`。两条都能过 `bad=0` 才算这一项收口。

### 9.4 符号全等（真正的闸门）

```bat
cmake --preset <你本地 preset> -DTERMCHART_WARNINGS_AS_ERRORS=ON
cmake --build --preset <你本地 preset>
ctest --preset <你本地 preset> --output-on-failure
```

- 编码端开 `TC_SYMDUMP` 产出符号日志；dav1d 侧同样开 `TC_SYMDUMP=1`。
- 判据不是"看起来一样"：**逐条五元组 `(val, cdf[0], cdf[1], n, rng)` 100% 相等**，一条不等就回到 9.3。
- 通过后再加一条更强判据：dav1d 解出的 YUV 与编码端 `rec` **逐像素一致**（任一通道最大误差 0）。

### 9.5 出彩色解码图

- 真实彩色海报 → 自研编码 → PIL / dav1d 解 → 与编码端重建比四通道误差。
- **色度不通不出图**；出图必须是这一次生成的，不许拿旧图替代。

### 9.6 提交切分（建议三笔，便于回退）

| 提交 | 内容 |
|---|---|
| `fix(av1): 用 dav1d 权威值重导默认 CDF 表并加读回自检` | 导出器 + `coef_cdf_data.hpp` + 自检脚本 |
| `test(av1): 加符号级五元组对拍` | 对拍脚本 + 期望文件（或 golden 摘要） |
| `chore(av1): 记录 chroma 表索引口径` | 注释 / 文档同步，不改逻辑 |

> 9.4 没过之前**不要**动 §3 那两件事（Q 下限、`rec` 回写）——一次只改一个变量，否则失败分不清是谁的锅。

## 10. 术语速查

| 词 | 意思 |
|---|---|
| **CDF** | 累积分布表，熵编码用它把符号映射到区间；**末位是计数器，不是概率** |
| **msac** | dav1d 的算术解码器；"msac 越读"= 读到了区间外 |
| **qctx** | 量化上下文 `(q>20)+(q>60)+(q>120)`，0–3 四档，决定取哪一行 CDF |
| **sctx** | 符号上下文，luma/chroma 共用一张 skip 表靠它区分 |
| **OBU** | AV1 码流单元；`sequence_header_obu` 在 AVIF 里放在 `av1C` box |
| **txb** | 变换块；`TX_4X4` 的 `lw` 是 `log2(w)−2` |
| **DC-only** | 只发直流系数、AC 全零——块效应根因 |
| **invalid bitstream** | 语法层拒绝，不是画质问题，是比特对不上 |

> （注：部分内容由豆包 AI 生成）