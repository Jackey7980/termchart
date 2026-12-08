#pragma once
// data/conversion/conversion.hpp —— 类型转换子模块的聚合入口。
//
// 规范来源：data_layer_conventions v5.0 §19 / §20 / §21 / §31.7
//
// 内容与分工：
//   astype.hpp       数组级转换：astype<U> / astype<U>(a, Checked{}) /
//                    to_f32 / to_f64 / to_i32 / to_i64
//   mask_convert.hpp 带位图转换：astype_masked / to_float_nan / valid_from_nan
//
// 与 L04 结构文档的对应：frame/transform/astype.hpp（列类型转换）在 Series 落地后
// 直接转发这里的数组级实现，并原样搬运 Segment 的 Bitset；标量级
// saturate_cast / to<> / is_lossless 早已在 data/core/dtype.hpp，不在此重复。

#include "termchart/data/conversion/astype.hpp"
#include "termchart/data/conversion/mask_convert.hpp"
