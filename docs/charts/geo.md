# 地理图族（chart/geo/，5 个）

## 已落地图表

| 图表 | 类 | 头文件 | Options |
| --- | --- | --- | --- |
| 真地图 | `GeoMap` | geo_map.hpp | `GeoMapOptions` + `GeoRasterOptions` + `GeoBitmapOptions` |
| 填色地图 | `Choropleth` | choropleth.hpp | `ChoroplethOptions` + `GeoRegion` |
| 点密度 | `DotDensity` | dot_density.hpp | `DotDensityOptions` + `DotDensityRegion` |
| 六边形聚合 | `Hexbin` | hexbin.hpp | `HexbinOptions` |
| 瓦片网格 | `TileGrid` | tile_grid.hpp | `TileGridOptions` + `GeoTile` |

## 数据模型

- `GeoRegion`：一个地理区域（多边形顶点 + 值），Choropleth / DotDensity 的输入；
- `GeoTile`：瓦片网格的一个格（行列坐标 + 值），TileGrid 的输入——
  把地理简化成等值格网（如国家级"网格地图"）；
- **GeoJSON FeatureCollection**：`GeoMap` 直接吃 `assets/maps/*.json`（`util/geo/geojson.hpp`
  解析），支持 `add_overlay_*` 叠加图层（国家轮廓当底图 + 城市点当数据层，见 `examples/69_city_plot`）。

## 呈现策略

- **Choropleth**：区域内按值着色/密度填充；区域边界的格粒度多边形走
  解析落格（不做假精度）；
- **DotDensity**：区域内按值撒点（点数 ∝ 值），点的落位是确定性的
  （同输入同输出，可测试）；
- **Hexbin**：把散点聚到六边形格——终端里六边形由字符近似表达，
  聚合统计在数据侧完成；
- **TileGrid**：最朴素的"等值瓦片"地图，每格一个字符/色。

## 坐标系

两条路并存，别混用：

- **Choropleth / DotDensity / Hexbin / TileGrid 不做投影**：区域顶点是调用方给的
  格坐标或归一化坐标，经纬度 → 平面不在这四个类的职责内；
- **GeoMap 自己做投影**：`GeoProjection{Equirectangular, WebMercator, Orthographic,
  LambertCylindrical}`，输入是经纬度，内部按投影后 bbox 等比取景（正射/兰勃特还带
  `ortho_center_*` / `lambert_ref_lat` 中心参数）。

## 呈现策略（GeoMap）

三条出口共用同一份投影几何，不重复实现投影：

1. `to_scene(...)` → `canvas/scene_renderer`：字符格描边，最低清（与全库图表同一个入口）；
2. `rasterize(cols, rows)`：子像素栅格化，`GeoRasterStyle{Braille 2×4, Quadrant 2×2,
   HalfBlock 1×2}`，逐格取"覆盖面积最大的区域"的颜色；
3. `render_bitmap(w, h)`：真彩色位图（横向精确重叠 + 纵向超采样），GUI / PNG / sixel 的数据源。

此外 GeoMap 作为 `chart::Chart` 也实现 `to_scene(Scene&, w, h)`（见 `chart/chart.hpp`）：与全库图表一致，同一份 Scene 既能被 `canvas/scene_renderer` 收口成终端字符图，又能被 `backend/vector` 收口成 SVG/PDF/TikZ——这是 GeoMap 接入统一渲染管线的首选路径。

`examples/67_world_map`（四投影 + 三种 style + `--png`）、`68_cn_province`（省界分级着色）、
`69_city_plot`（国家轮廓底图 + 城市点叠加）是这三条出口的活文档。

## 配色

连续值配色用 `color/colormap.hpp`（viridis/turbo 等），离散分级用
`color/palette.hpp`；降级链与全库一致（先按 ColorDepth 量化）。
GeoMap 的 `bins` 是"分级数"，三条出口（字符格 / Scene / 位图）共用同一套
`geo_bin_of` + `geo_bin_center`，同值在三出口取同一级色（回归测试覆盖 bins=1/2）。分级图例由
`legend_bins(kind)` + `render_legend(...)` 给出，位图出口另有 `GeoBitmapOptions::draw_legend`。

## 数据来源

`assets/maps/{world,cn,cities}.json` 随仓库走（已进 git），由 `tools/fetch_map_data.py`
抓 Natural Earth 50m + DataV 省界后量化生成；`tools/topojson_to_geojson.py` 负责 TopoJSON
缝合。产物合法性由 `tools/gen_geojson_samples.py --check`（已接进 `check_generated`）守。

## 已闭合的早期缺口

- 图例 / 色标：`legend_bins()` + `render_legend()`，位图出口 `draw_legend`（2026-10-28）；
- 命中原语：`hit_test(lon, lat)` 走 even-odd 射线法，返回最上层 feature 名（未直接产出
  `chart/hit_region.hpp` 的 `HitRegion` 结构体；上层交互按需包装）；
- 地图数据随安装包分发：`install(DIRECTORY assets/maps DESTINATION ${CMAKE_INSTALL_DATADIR}/termchart)`。

## 未做

- 瓦片服务、缩放平移联动（`interaction/zoom` 可配合但未预组装）；
- `hit_test` 尚未自动产出 `HitRegion` 供 tooltip / `legend_toggle` 直接消费。

逐条待办与验收口径见 `docs/reference/backlog.md` 第六节，质量项见 `quality_todo.md` P5。
