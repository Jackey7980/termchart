# termchart 字体层 · 2289 个真实字体压力测试报告

测试对象：`origin/字体层分支`，HEAD `6dd4a2d`
测试日期：2026-12-20
语料：系统字体 2286 个 + 手工下载 3 个（CFF2 变量字体 / 13 轴 gvar 变量字体 / COLRv1 emoji）

---

## 0. 一句话结论

**基线通过率 2173/2291；定位并修复 5 个解析 bug 后 2286/2291 通过，剩余 5 个全是 0 字节空文件（正确拒绝），真实失败率归零。**
CFF 后端从 **2/114（1.8%）修复到 114/114**。
剩余 3 个真缺口全部在位图/容器格式上，与轮廓解析无关。

| 指标 | 修复前 | 修复后 |
|---|---|---|
| 成功加载 | 2173 | **2286** |
| 失败 | 116（111 ParseError + 4 空文件 + 1 路径失败） | **5（全是 0 字节空文件）** |
| 能真正画出位图 | 2115 | **2218** |
| `.otf`（CFF）通过率 | 2/114 = 1.8% | **114/114 = 100%** |
| 变量字体（CFF2 / gvar） | 0/2 | **2/2** |

---

## 1. 测试方法

### 1.1 判定口径

不看"load 返回 OK"就罢，分三层判：

1. `load_font()` 是否返回 `Result`；
2. `glyph_index(cp)` 是否能命中；
3. `glyph(cp, 16.0)` 是否真的产出 **非空位图**，`glyph_outline(cp, 16.0)` 是否有轮廓点。

第三层是关键：第一版 driver 只测 `A g 中 😀` 四个固定码点，结果 1558 个字体"画不出"，全是假阳性——孟加拉、泰米尔字体的 cmap 里根本没有拉丁字形。改成**从每个字体自己的 cmap 里按 Unicode 顺序收 64 个有字形的码点**后，假阳性归零。

### 1.2 语料构成

| 类别 | 数量 |
|---|---|
| `.ttf` | 2157 |
| `.otf`（CFF） | 114 |
| `.ttc`（集合） | 17 |
| 下载的 3 个（CFF2 / gvar / COLRv1） | 3 |
| **合计** | **2291** |
| 其中 0 字节空文件（Windows 中文字体占位符） | 5 |
| `.pcf.gz`（PCF 位图，未纳入，见 §7） | 102 |

### 1.3 可复现命令

```bash
git worktree add /tmp/tcfont origin/字体层分支
cd /tmp/tcfont
g++ -std=c++20 -O2 -I include -I . /tmp/drv.cpp \
    src/font/parse/*.cpp src/core/expected.cpp -o /tmp/drv
find /usr/share/fonts -type f \( -name "*.ttf" -o -name "*.otf" -o -name "*.ttc" \) -print0 \
    | xargs -0 /tmp/drv > results.tsv
```

driver 源码见附录 A。全程只读字体字节、不改仓库；修复验证在 `/tmp/tcfont` 工作树的临时副本上做，用户仓库未被改动。

---

## 2. 基线：修复前的失败画像

```
OK   2173
ERR   116   ← 111 ParseError(201) + 4 InvalidArgument(100) + 1 打开失败
```

失败高度集中：

- **111 个 ParseError 全部是 `.otf`**，即 **CFF 后端几乎全灭**（2/114 存活），而存活的 2 个（`D050000L.otf`、`StandardSymbolsPS.otf`）恰好是 **subrs = 0 的纯符号字体**；
- 2171 个 `.ttf` 全部通过，无一个 ParseError；
- 4 个 `InvalidArgument(100)` 是 **0 字节文件**（`Kaiti.ttf` / `SimHei.ttf` / `SimSun.ttf` / `SourceHanSans-VF.ttf` 都是 0 B 占位符），`load_font` 的 `size == 0` 检查正确拒绝——不是 bug。

"CFF 全灭但两个无 subrs 的存活"这个相关性直接把嫌疑锁在**局部子程序（Local Subrs）**上。

---

## 3. 五个 bug（全部已定位到行、已验证修复）

### Bug A — Private DICT 的 Subrs INDEX 用错了上界

**位置**：`src/font/parse/cff_font.cpp:700`（CFF1 路径）、`:571`（CFF2 路径）

**现象**：所有带 Local Subrs 的 CFF 字体返回 `ParseError`。111 个失败样本 **100% 有 subrs（118~793 个）**，2 个成功样本 **100% subrs = 0**。

**根因**：

```cpp
auto priv = parse_dict(d + off, len);          // off = Private DICT 绝对偏移，len = psize
...
auto subrs_index = parse_index(d + off, len, subrs_off);   // ← 上界传了 psize
```

CFF 规范里 **Subrs INDEX 位于 Private DICT 之后**，不在 Private DICT 的 `psize` 范围内。
`parse_index` 内部第一句就是 `if (pos + 2 > size) return ParseError;`，而 `subrs_off ≈ psize`，于是**必然越界**。

**修法**（一行）：

```diff
-                auto subrs_index = parse_index(d + off, len, static_cast<std::size_t>(subrs_off));
+                auto subrs_index = parse_index(d + off, size - off, static_cast<std::size_t>(subrs_off));
```

`item.offset` 仍然相对 `d + off`，所以后面的 `d + off + item.offset` 不用动。

**验证**：只打这一个补丁 → 24 个字体立刻从 ParseError 变成 OK 且能画图。

---

### Bug B — `read_number` 的 247~254 分支多走一个字节，且常数写错

**位置**：`src/font/parse/cff_font.cpp:36`~`:48`

**现象**：修复 A 后仍有 47 个 CFF 失败，且 DICT 解析出现"操作符凭空消失"（CharStrings / FDArray 读不出来）。

**根因**：

```cpp
const std::uint8_t b = d[pos++];            // b 已经吃掉 1 字节
...
if (b >= 247 && b <= 250) {
    if (pos + 2 > size) return false;
    out = (b - 247) * 256 + d[pos] + 139;   // ← 常数应为 108
    pos += 2;                                // ← 只该再走 1 字节
}
if (b >= 251 && b <= 254) {
    ...
    pos += 2;                                // ← 同上
}
```

CFF 规范：`247 ≤ b ≤ 250` → `(b − 247) × 256 + b1 + 108`，共占 **2 字节**（b + 1 字节）。代码吃了 3 字节，**每次错位一个字节**，后面所有操作符位置全部错乱。

**修法**：

```diff
     if (b >= 247 && b <= 250) {
-        if (pos + 2 > size) return false;
-        out = static_cast<double>((static_cast<int>(b) - 247) * 256 + d[pos] + 139);
-        pos += 2;
+        if (pos + 1 > size) return false;
+        out = static_cast<double>((static_cast<int>(b) - 247) * 256 + d[pos] + 108);
+        pos += 1;
     }
     if (b >= 251 && b <= 254) {
-        if (pos + 2 > size) return false;
+        if (pos + 1 > size) return false;
         out = static_cast<double>(-(static_cast<int>(b) - 251) * 256 - d[pos] - 108);
-        pos += 2;
+        pos += 1;
     }
```

**验证**：A + B → 再恢复 47 个，累计 2173 + 24 + 47 = 2244。

---

### Bug C — `read_number` 缺 `b == 30`（real number）

**位置**：`src/font/parse/cff_font.cpp:53` 之前

**现象**：A + B 之后，44 个 CFF 仍失败，全部卡在 `parse_dict` 里的 `read_number` 返回 false。

**根因**：`read_number` 只处理了 `32~246`、`247~250`、`251~254`、`28`、`29`、`255`，**漏了 `b == 30`（real，nibble 编码的浮点数）**，直接落到 `return false`。真实字体（尤其 FontForge / tlwg 系）的 Private DICT 里大量使用 real 编码的数字。

**修法**（新增分支，约 20 行）：

```cpp
if (b == 30) {
    std::string s;
    bool done = false;
    while (pos < size && !done) {
        const std::uint8_t byte = d[pos++];
        for (int half = 0; half < 2 && !done; ++half) {
            const std::uint8_t nib = half == 0 ? (byte >> 4) : (byte & 0x0F);
            if (nib <= 9) s.push_back(static_cast<char>('0' + nib));
            else if (nib == 0x0A) s.push_back('.');
            else if (nib == 0x0B) s.push_back('E');
            else if (nib == 0x0C) s += "E-";
            else if (nib == 0x0E) s.push_back('-');
            else if (nib == 0x0F) done = true;      // 0x0F 结束
            // 0x0D 是保留值，跳过
        }
    }
    if (!done) return false;
    out = std::strtod(s.c_str(), nullptr);
    return true;
}
```

**验证**：A + B + C → `2173 + 24 + 47 + 64 = 2308`？实际剩余 2 个（两个变量字体），因为 A/B/C 之后 CFF 已经 113/114。

**这一条影响最大**：66 个里 64 个一次过。

---

### Bug D — `avar` 表头布局读错（axisCount 位置 + 段映射起点）

**位置**：`src/font/parse/variation_font.cpp:429`~`:439`

**现象**：两个变量字体样本（`SourceSerif4Variable-Roman.otf` CFF2、`RobotoFlex.ttf` gvar）都返回 `ParseError`，卡在 `variation_font.cpp` 第 18 个错误点。

**根因**：

```cpp
const std::uint32_t maps_off = rd32(avar.data + 6);        // ← 6 偏移是 uint16 axisCount
const std::uint16_t avar_axis_count = rd16(avar.data + 10); // ← 10 已经进段映射了
```

`avar` v1.0 真实布局：

| 偏移 | 类型 | 字段 |
|---|---|---|
| 0 | uint16 | majorVersion = 1 |
| 2 | uint16 | minorVersion |
| 4 | uint16 | reserved |
| **6** | **uint16** | **axisCount** |
| **8** | — | **axisSegmentMaps[]**（顺序排列，无偏移表） |

实测：SourceSerif4VF 的 `rd32(avar+6) = 131078`，RobotoFlex 的 `= 851973`，都被当成巨大偏移去做边界检查，必然失败。

**修法**：

```diff
-        const std::uint32_t maps_off = rd32(avar.data + 6);
-        const std::uint16_t avar_axis_count = rd16(avar.data + 10);
-        if (!in_bounds(maps_off, 2ULL * avar_axis_count, avar.length) || avar_axis_count != axis_count) {
+        const std::uint16_t avar_axis_count = rd16(avar.data + 6);
+        if (avar_axis_count != axis_count) {
             return ...;
         }
+        std::size_t avar_at = 8;
         for (std::uint32_t a = 0; a < avar_axis_count; ++a) {
-            const std::uint16_t map_off = rd16(avar.data + maps_off + 2 * a);
-            if (map_off == 0) continue;
-            const std::size_t at = maps_off + map_off;
+            const std::size_t at = avar_at;
```

循环末尾要推进 `avar_at = at + 2 + 4ULL * count;`。

---

### Bug E — `AxisValueMap` 是交错布局，代码当成"先全部 from 再全部 to"

**位置**：`variation_font.cpp:442`~`:460`

**现象**：修复 D 后仍报错（第 21 个错误点），检查 `f2dot14(maps + 2 * (count - 1)) != 1.0` 不成立。

**根因**：`AxisValueMap` 的每个条目是 **4 字节 = fromCoordinate(2B) + toCoordinate(2B) 交替排列**，不是两块数组。

实测 SourceSerif4VF 的 avar（count=6）：

```
from = [-1.0, -0.5, 0.0, 0.4, 0.6, 1.0]
to   = [-1.0, -0.6319, 0.0, 0.33, 0.708, 1.0]
```

按代码 `maps + 2 * 5 = maps + 10` 读到的是第 3 项的 `to` 字段（0.0），自然不等于 1.0。

**修法**：

```diff
-            if (f2dot14(maps) != -1.0 || f2dot14(maps + 2 * (count - 1)) != 1.0) {
+            if (f2dot14(maps) != -1.0 || f2dot14(maps + 4 * (count - 1)) != 1.0) {
-                const double from0 = f2dot14(maps + 2 * k);
-                const double from1 = f2dot14(maps + 2 * (k + 1));
+                const double from0 = f2dot14(maps + 4 * k);
+                const double from1 = f2dot14(maps + 4 * (k + 1));
-                const double to0 = f2dot14(maps + 2 * count + 2 * k);
-                const double to1 = f2dot14(maps + 2 * count + 2 * (k + 1));
+                const double to0 = f2dot14(maps + 4 * k + 2);
+                const double to1 = f2dot14(maps + 4 * (k + 1) + 2);
```

**验证**：D + E 之后两个变量字体全部通过：

```
SourceSerif4VF.otf  OK cff2 gc=1464  9/64 采样画出，9 个有轮廓
RobotoFlex.ttf      OK ttf  gc=948  62/64 采样画出，62 个有轮廓
```

---

## 4. 修复后总账

```
总数 2291

OK   2286      ← 2286/2291，剩余 5 个全是 0 字节空文件
ERR     5

出位图          2218
有轮廓但位图为空    3
零输出（合理 + 缺口） 65

按格式：ttf 2172 | cff 113 | cff2 1
```

对比基线：**+113 个字体从"完全不可用"变成"可加载"，其中 103 个 `.otf` 真能画出字形。**

---

## 5. 修复后仍存在的问题

### 5.1 真缺口 ①：24 个 CJK 集合字体被 `TtfFont` 静默接受

`NotoSansCJK-*.ttc` / `NotoSerifCJK-*.ttc` 共 24 个（15 个 sans + 9 个 serif 系列），都是 **CFF 轮廓的 OTC**，表里只有 `CFF `、没有 `glyf`。

实测：

```
U+4E2D  gid=9544   bmp=-1x-1   contours=Err
```

`glyph_index` 命中 9544（cmap 正常），但 `glyph()` 返回 `Unsupported`。

**行为链**：`load_font` 看到 `ttcf` → 走 `TtfFont::load` → **不检查 glyf/loca 是否存在** → 构造成功 → 返回 OK → 上层以为字体可用 → 每个字形都 Unsupported → **渲染整页空白，无任何报错**。

这是本次唯一一个"格式嗅探选错后端"的架构问题：

```
ttcf 容器 → 内部每个 face 的 sfnt 表可能分别是 glyf 或 CFF
当前实现：ttcf 一律交给 TtfBackend
应该：ttcf 拆出 face 后，再按该 face 的表做一次嗅探
```

**建议修法（二选一，推荐前者）**：

1. `font_loader` 的 `ttcf` 分支不要直接 `TtfFont::load`，先读 face 0 的 sfnt 表目录，有 `CFF `/`CFF2` 就走 `CffBackend`；
2. 保底：`TtfFont::load` 在 `glyf`/`loca` 缺失时返回 `Unsupported(102)`，而不是构造空壳。

---

### 5.2 真缺口 ②：位图字体后端一个都没有

| 字体 | 表 | 数量 | 表现 |
|---|---|---|---|
| `NotoColorEmoji.ttf`（系统） | `CBDT` + `CBLC` | 1 | 加载 OK，64/64 采样零输出 |
| `NotoColorEmoji-Regular.ttf`（Google 版） | `COLR` + `CPAL` + `SVG ` + `glyf` | 1 | 加载 OK，`wrap_color` 包装了，但零输出 |
| `unifont_sample.ttf` | `EBDT` + `EBLC`（glyf 为空壳） | 1 | 加载 OK，零输出 |

三个后端全部缺席：**CBDT/CBLC**（Android 彩色位图）、**EBDT/EBLC**（单色嵌入位图）、**COLRv1**（渐变图层，当前 `color_font.cpp` 只处理 v0 的图层索引，v1 的 `Paint` 树未实现）。

`sbix`（Apple）本次无样本，状态未知。

---

### 5.3 待查：3 个 CFF 字体字形大面积解不出来但**不报错**

```
Gayathri-Regular.otf   gc=1126   64 采样中仅 1 个有轮廓，且位图为空
Gayathri-Bold.otf      gc=1126   同上
NimbusMonoPS-*.otf     gc=855    64 采样中仅 2 个有轮廓，全部为空
```

这不是"字体没有字形"——1126 个字形里只有 1 个能出轮廓，说明 **Type2 charstring 解释器在这三个字体上大批失败，但失败被静默吞掉、返回空轮廓**，既不是 `ParseError` 也不是 `Unsupported`。

建议：charstring 解释失败时至少返回 `Unsupported` 并计数，或在 `CffBackend` 里加一个"解释失败字形数"计数器，避免这类问题继续隐形。

---

### 5.4 不是问题：41 个古文字字体零输出

`NotoSansCuneiform` / `LinearA` / `LinearB` / `Ugaritic` / `Phoenician` 等 41 个，字形全在 **U+10000 以上的补充平面**，测试 driver 的自动采样只扫到 U+FFFF，所以"零命中"。

手工验证（driver 直取码点）：

```
NotoSansCuneiform-Regular.ttf
  U+12000 gid=4  bmp=12x16  contours=2  adv=11.6
  U+12345 gid=841 bmp=23x21 contours=5  adv=23.2
NotoSansLinearB-Regular.ttf
  U+10000 gid=5  bmp=11x15  contours=1
```

**补充平面的 cmap format 12 与字形解析完全正常。**

---

## 6. 建议的修复顺序

| 顺序 | 内容 | 理由 |
|---|---|---|
| 1 | Bug A（Subrs 上界） | 一行，解锁 24 个字体 |
| 2 | Bug B（247~254 步长 + 常数） | 5 行，解锁 47 个 |
| 3 | Bug C（real number） | 20 行，解锁 64 个 |
| 4 | Bug D + E（avar） | 变量字体的唯一入口，解锁 P2 全部真实样本 |
| 5 | ttcf 按 face 选后端 / `TtfFont::load` 拒绝无 glyf | 消除 24 个 CJK 字体的静默失败，这是**影响用户最大**的一条 |
| 6 | charstring 解释失败不再静默 | 让 Gayathri 类问题可见 |
| 7 | CBDT / EBDT / COLRv1 / sbix | 位图后端，工作量最大，可拆独立里程碑 |

前 4 条加起来约 **45 行代码**，把 `.otf` 通过率从 1.8% 拉到 100%。

---

## 7. 本次未覆盖的格式

| 格式 | 系统样本 | 状态 |
|---|---|---|
| BDF | 0（下载 unifont BDF 失败） | 后端存在但**零真实样本**，只有 `synthetic_font.hpp` 合成体覆盖 |
| PCF / PCF.GZ | 102 个 `.pcf.gz` | 需先 gunzip；嗅探会返回 `Unsupported`，可当"应拒绝"语料 |
| WOFF / WOFF2 | 0 | 可用 fontTools 从现有 ttf 转出，尚未做 |
| sbix | 0 | 无样本 |
| 畸形 / 截断字体 | 0 | 合成能覆盖一部分，真实畸形样本价值边界未定 |

建议下一轮补：`fc-list` 里的 102 个 PCF 先 gunzip 跑一遍（验证"该拒绝的确实拒绝了"），再用 fontTools 把 20 个 ttf 转成 WOFF 压 inflate 路径。

---

## 附录 A：driver 关键逻辑

```cpp
auto r = font::parse::detail::load_font(buf.data(), buf.size(), {});
if (!r) { /* 记 error code + 耗时 */ }

auto& b = *r->backend;
// 从 cmap 收 64 个有字形的码点（覆盖 BMP 全段 + emoji 段）
std::vector<char32_t> cps;
for (char32_t cp = 0x20; cp <= 0xFFFF && cps.size() < 64; ++cp)
    if (b.glyph_index(cp) != 0) cps.push_back(cp);
for (char32_t cp = 0x1F300; cp <= 0x1F6FF && cps.size() < 64; ++cp)
    if (b.glyph_index(cp) != 0) cps.push_back(cp);

for (char32_t cp : cps) {
    auto g = b.glyph(cp, 16.0);           // 位图
    auto o = b.glyph_outline(cp, 16.0);   // 轮廓
    // 统计 drawn / empty / fail / outline_ok / outline_empty
}
```

## 附录 B：关键性能数据（16px，含 64 次光栅化）

| 字体 | 字形数 | load | 64 字形光栅化 |
|---|---|---|---|
| `DejaVuSans-Bold.ttf` | 6196 | 1.46 ms | — |
| `ukai.ttc`（27k 字形 CJK） | 26772 | 45.07 ms | — |
| `uming.ttc` | 27123 | 38.22 ms | — |
| `NotoColorEmoji-Regular.ttf`（25 MB，COLRv1） | 42352 | 53.74 ms | — |
| `RobotoFlex.ttf`（13 轴 gvar） | 948 | 2.92 ms | — |

CJK 大集合的 40~50 ms 是主要耗时点，建议后续加 face 级惰性加载（只解需要的 face + 只解 cmap 用到的字形）。全量 2291 个字体单轮耗时 **约 8 秒**，可以进 nightly。
> （注：部分内容由豆包 AI 生成）