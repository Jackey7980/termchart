#pragma once
// data.hpp —— L04 数据层唯一入口（新数值内核 + 旧表/序列层的融合）。
//
// 分层（自下而上）：
//   core/           DataArray<T,Rank>、Shape/Stride、dtype、Bitset
//   utils/          逐元素骨架、广播、游标（被上层全部复用）
//   creation/       构造（constants / sequences / meshgrid / from_buffer）
//   indexing/       视图切片、take/put/compress
//   ops/            ufunc / 归约 / 累积 / where / clip / nan 感知
//   reshape/        reshape / transpose / expand_squeeze / ravel
//   sort_search/    排序、argsort、搜索、去重
//   transform/      归一化、滚动、重采样、pad、roll、fillna
//   conversion/     astype / 位图转换（第 34 项）
//   parse/          标量容错解析（表层入口）
//   frame/          容错 DataFrame（Cell/列主序/JSON）
//   series/         序列级算法（rolling / fill_missing / aggregate / resample / ohlc）
//
// 旧层（frame/series/parse）曾经平铺在 data/ 根目录、自持一套 vector<double> 算法；
// 现统一归位到新层之下，并以 DataArray 视图为共同数据面（series 层可直接吃
// transform/ops 的实现，frame 层负责把 Cell 列摊成数值数组）。

// ── core ──
#include "termchart/data/core/dtype.hpp"
#include "termchart/data/core/shape_stride.hpp"
#include "termchart/data/core/storage.hpp"
#include "termchart/data/core/mask.hpp"
#include "termchart/data/core/data_array.hpp"
#include "termchart/data/core/array_iterator.hpp"

// ── utils ──
#include "termchart/data/utils/data_algo_aux.hpp"

// ── creation ──
#include "termchart/data/creation/constants.hpp"
#include "termchart/data/creation/sequences.hpp"
#include "termchart/data/creation/meshgrid.hpp"
#include "termchart/data/creation/from_buffer.hpp"
#include "termchart/data/creation/create.hpp"

// ── indexing ──
#include "termchart/data/indexing/slice_spec.hpp"
#include "termchart/data/indexing/indexing.hpp"
#include "termchart/data/indexing/take_put.hpp"

// ── ops ──
#include "termchart/data/ops/unary.hpp"
#include "termchart/data/ops/binary.hpp"
#include "termchart/data/ops/compare.hpp"
#include "termchart/data/ops/logic.hpp"
#include "termchart/data/ops/where.hpp"
#include "termchart/data/ops/clip.hpp"
#include "termchart/data/ops/reduce.hpp"
#include "termchart/data/ops/accumulate.hpp"
#include "termchart/data/ops/outer.hpp"
#include "termchart/data/ops/nan_ops.hpp"

// ── reshape ──
#include "termchart/data/reshape/reshape.hpp"
#include "termchart/data/reshape/transpose.hpp"
#include "termchart/data/reshape/expand_squeeze.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"

// ── sort_search ──
#include "termchart/data/sort_search/sort.hpp"
#include "termchart/data/sort_search/search.hpp"
#include "termchart/data/sort_search/unique.hpp"

// ── transform ──
#include "termchart/data/transform/normalize.hpp"
#include "termchart/data/transform/rolling.hpp"
#include "termchart/data/transform/sampling.hpp"
#include "termchart/data/transform/pad.hpp"
#include "termchart/data/transform/roll.hpp"
#include "termchart/data/transform/fillna.hpp"

// ── conversion ──
#include "termchart/data/conversion/conversion.hpp"

// ── parse / frame / series（原 data 根目录平铺层） ──
#include "termchart/data/parse/scalar_parse.hpp"
#include "termchart/data/frame/dataframe.hpp"
#include "termchart/data/frame/dataframe_json.hpp"
#include "termchart/data/frame/column_profile.hpp"
#include "termchart/data/series/rolling.hpp"
#include "termchart/data/series/fill_missing.hpp"
#include "termchart/data/series/aggregate.hpp"
#include "termchart/data/series/resample.hpp"
#include "termchart/data/series/ohlc.hpp"
