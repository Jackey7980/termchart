// tests/unit/data/test_data_array.cpp —— L04 数据层核心 DataArray 及子模块测试。
//
// 覆盖：creation / indexing / ops / reshape / sort_search / transform / conversion。
// 规范口径见 data_layer_conventions v5.0（视图优先、无异常、Result 报错、
// 行主序遍历、编译期定秩）。conversion 是第 34 项（类型转换），测试最详尽。

#include "termchart/data/creation/create.hpp"
#include "termchart/data/indexing/indexing.hpp"
#include "termchart/data/indexing/take_put.hpp"
#include "termchart/data/ops/accumulate.hpp"
#include "termchart/data/ops/binary.hpp"
#include "termchart/data/ops/clip.hpp"
#include "termchart/data/ops/compare.hpp"
#include "termchart/data/ops/logic.hpp"
#include "termchart/data/ops/nan_ops.hpp"
#include "termchart/data/ops/outer.hpp"
#include "termchart/data/ops/reduce.hpp"
#include "termchart/data/ops/unary.hpp"
#include "termchart/data/ops/where.hpp"
#include "termchart/data/reshape/expand_squeeze.hpp"
#include "termchart/data/reshape/ravel_flatten.hpp"
#include "termchart/data/reshape/reshape.hpp"
#include "termchart/data/reshape/transpose.hpp"
#include "termchart/data/sort_search/search.hpp"
#include "termchart/data/sort_search/sort.hpp"
#include "termchart/data/sort_search/unique.hpp"
#include "termchart/data/transform/fillna.hpp"
#include "termchart/data/transform/normalize.hpp"
#include "termchart/data/transform/pad.hpp"
#include "termchart/data/transform/roll.hpp"
#include "termchart/data/transform/rolling.hpp"
#include "termchart/data/transform/sampling.hpp"
#include "termchart/data/conversion/conversion.hpp"

#include <doctest.h>

#include <cmath>
#include <limits>

using namespace termchart;
using namespace termchart::data;

namespace {

constexpr f64 kNaN = std::numeric_limits<f64>::quiet_NaN();

DataArray<f64, 2> make_2x3() {
    DataArray<f64, 2> a = DataArray<f64, 2>::create(Shape<2>{2, 3});
    f64* p = a.mutable_data();
    const f64 vals[6] = {1.0, 2.0, 3.0, 4.0, 5.0, 6.0};
    for (std::size_t i = 0; i < 6; ++i) {
        p[i] = vals[i];
    }
    return a;
}

}  // namespace

TEST_CASE("data: creation 与 core 不变量") {
    const DataArray<f64, 1> v = from_list<f64>({3.0, 1.0, 2.0});
    CHECK(v.size() == 3);
    CHECK(v.contiguous());
    CHECK(v.shape()[0] == 3);

    const DataArray<f64, 2> z = zeros<f64, 2>(Shape<2>{2, 3});
    CHECK(z.size() == 6);
    CHECK(z.data()[5] == 0.0);

    const auto ar = arange<f64>(0.0, 5.0, 2.0);
    REQUIRE(ar);
    CHECK(ar.value().size() == 3);
    CHECK(ar.value().data()[2] == 4.0);

    const DataArray<f64, 1> ls = linspace<f64>(0.0, 1.0, 5);
    CHECK(ls.data()[0] == 0.0);
    CHECK(ls.data()[4] == 1.0);
    CHECK(ls.data()[2] == doctest::Approx(0.5));

    // step == 0 是硬错误
    CHECK_FALSE(arange<f64>(0.0, 1.0, 0.0));
}

TEST_CASE("data: indexing 视图共享缓冲") {
    const DataArray<f64, 2> a = make_2x3();

    const auto sub = subview(a, range(0, 2), range(1, 3));
    REQUIRE(sub);
    CHECK(sub.value().shape()[0] == 2);
    CHECK(sub.value().shape()[1] == 2);
    CHECK(sub.value().data()[0] == 2.0);
    CHECK(sub.value().stride()[0] == a.stride()[0]);

    const auto r = row(a, 1);
    REQUIRE(r);
    CHECK(r.value().size() == 3);
    CHECK(r.value().data()[0] == 4.0);

    const auto c = column(a, 2);
    REQUIRE(c);
    CHECK(c.value().size() == 2);
    CHECK(c.value().data()[c.value().stride()[0]] == 6.0);  // 视图按步长取值，不是连续下标
    CHECK_FALSE(c.value().contiguous());                    // 列视图跨行

    const auto sc = index(a, -1, -1);
    REQUIRE(sc);
    CHECK(sc.value() == 6.0);
    CHECK_FALSE(index(a, 2, 0));

    // take / put
    const DataArray<f64, 1> one_d = from_list<f64>({1.0, 2.0, 3.0});
    const DataArray<i64, 1> idx = from_list<i64>({2, 0, 1});
    const auto t = take(one_d, idx);
    REQUIRE(t);
    CHECK(t.value().data()[0] == 3.0);
    CHECK(t.value().data()[1] == 1.0);
    CHECK(t.value().data()[2] == 2.0);

    const DataArray<i64, 1> bad = from_list<i64>({0, 9});
    CHECK_FALSE(take(one_d, bad));

    DataArray<f64, 1> w = from_list<f64>({0.0, 0.0, 0.0});
    const DataArray<i64, 1> widx = from_list<i64>({2, 0});
    const DataArray<f64, 1> wval = from_list<f64>({7.0, 8.0});
    CHECK(put(w, widx, wval) == ErrorCode::Ok);
    CHECK(w.data()[0] == 8.0);
    CHECK(w.data()[2] == 7.0);

    const DataArray<bool, 1> mask = from_list<bool>({true, false, true});
    const auto cmp = compress(from_list<f64>({1.0, 2.0, 3.0}), mask);
    REQUIRE(cmp);
    CHECK(cmp.value().size() == 2);
    CHECK(cmp.value().data()[1] == 3.0);
}

TEST_CASE("data: 逐元素运算与广播") {
    const DataArray<f64, 1> a = from_list<f64>({1.0, 2.0, 3.0});

    // 标量路径无失败可能 → 返回裸数组（§30）
    const DataArray<f64, 1> s = add(a, 10.0);
    CHECK(s.data()[0] == 11.0);
    CHECK(s.data()[2] == 13.0);

    const auto m = mul(a, a);  // 数组路径可能广播失败 → Result
    REQUIRE(m);
    CHECK(m.value().data()[2] == 9.0);

    // 浮点除零按 IEEE 放行（inf），整型除零显式失败（§25.4）
    const auto df = div(a, from_list<f64>({1.0, 0.0, 1.0}));
    REQUIRE(df);
    CHECK(std::isinf(df.value().data()[1]));
    const auto di = div(from_list<i32>({1, 2}), from_list<i32>({1, 0}));
    CHECK_FALSE(di);

    const DataArray<f64, 1> sq = sqrt(a);  // 浮点一元无失败路径
    CHECK(sq.data()[1] == doctest::Approx(std::sqrt(2.0)));

    const auto cl = clip(a, 1.5, 2.5);
    REQUIRE(cl);
    CHECK(cl.value().data()[0] == 1.5);
    CHECK(cl.value().data()[2] == 2.5);
    CHECK_FALSE(clip(a, 3.0, 1.0));  // 界颠倒

    const auto wh = where(greater(a, 1.5), a, 0.0);
    REQUIRE(wh);
    CHECK(wh.value().data()[0] == 0.0);
    CHECK(wh.value().data()[2] == 3.0);

    const DataArray<bool, 1> eq = equal(a, 2.0);
    CHECK(eq.data()[1]);
    CHECK_FALSE(eq.data()[0]);
}

TEST_CASE("data: 归约与沿轴归约") {
    const DataArray<f64, 1> a = from_list<f64>({1.0, 2.0, 3.0, 4.0});
    CHECK(sum(a) == 10.0);
    CHECK(prod(a) == 24.0);
    REQUIRE(mean(a));
    CHECK(mean(a).value() == doctest::Approx(2.5));
    REQUIRE(var(a));
    CHECK(var(a).value() == doctest::Approx(1.25));
    REQUIRE(min(a));
    CHECK(min(a).value() == 1.0);
    REQUIRE(argmax(a));
    CHECK(argmax(a).value() == 3);

    // 并列取第一个
    const DataArray<f64, 1> tie = from_list<f64>({2.0, 2.0, 1.0, 1.0});
    REQUIRE(argmin(tie));
    CHECK(argmin(tie).value() == 2);

    const DataArray<f64, 2> m = make_2x3();
    const auto cs = sum(m, 0);  // 沿行压缩 → 每列和
    REQUIRE(cs);
    CHECK(cs.value().size() == 3);
    CHECK(cs.value().data()[0] == 5.0);
    CHECK(cs.value().data()[2] == 9.0);

    const auto rs = sum(m, 1);  // 每行和
    REQUIRE(rs);
    CHECK(rs.value().data()[0] == 6.0);
    CHECK(rs.value().data()[1] == 15.0);

    const auto acc = cumsum_flat(a);
    CHECK(acc.data()[3] == 10.0);
}

TEST_CASE("data: reshape 与转置") {
    const DataArray<f64, 2> m = make_2x3();

    const auto t = transpose(m);
    CHECK(t.shape()[0] == 3);
    CHECK(t.shape()[1] == 2);
    CHECK(t.data()[0] == 1.0);
    CHECK(t.data()[1] == 2.0);         // 列方向步长为 1：[0,1] == 原 [0,1]
    CHECK(t.data()[t.stride()[1]] == 4.0);  // [1,0] == 原 [0,1] 行偏移一个原行
    CHECK_FALSE(t.contiguous());

    const auto sw = swap_axes<0, 1>(m);
    CHECK(sw.shape()[0] == 3);

    const DataArray<f64, 1> flat = flatten(m);
    CHECK(flat.size() == 6);
    const auto r = reshape_to(flat, Shape<2>{3, 2});  // 新秩由 Shape 实参推导
    REQUIRE(r);
    CHECK(r.value().shape()[0] == 3);
    CHECK(r.value().data()[5] == 6.0);

    const auto rv = ravel(t);
    REQUIRE(rv);
    CHECK(rv.value().size() == 6);  // 非连续 → 拷贝
    CHECK(rv.value().contiguous());
}

TEST_CASE("data: 排序 / 搜索 / 去重") {
    const DataArray<f64, 1> a = from_list<f64>({3.0, kNaN, 1.0, 2.0, 1.0});

    const DataArray<f64, 1> s = sort_flat(a);
    CHECK(s.data()[0] == 1.0);
    CHECK(s.data()[1] == 1.0);
    CHECK(s.data()[3] == 3.0);
    CHECK(std::isnan(s.data()[4]));  // NaN 排末尾

    const DataArray<i64, 1> ix = argsort(a);
    CHECK(ix.data()[0] == 2);  // 稳定：先出现的 1.0
    CHECK(ix.data()[1] == 4);

    const auto u = unique(from_list<f64>({3.0, 1.0, 3.0, 2.0}));
    CHECK(u.size() == 3);
    CHECK(u.data()[0] == 1.0);

    const auto [vals, counts] = unique_counts(from_list<f64>({1.0, 1.0, 2.0}));
    CHECK(vals.size() == 2);
    CHECK(counts.data()[0] == 2);

    const auto ss = search_sorted(from_list<f64>({1.0, 3.0, 5.0}), 3.0);
    REQUIRE(ss);
    CHECK(ss.value() == 1);
}

TEST_CASE("data: 变换（归一化 / 滚动 / 采样 / 填充）") {
    const DataArray<f64, 1> a = from_list<f64>({1.0, 2.0, 3.0, 4.0});

    const auto mm = min_max_scale(a);
    REQUIRE(mm);
    CHECK(mm.value().data()[0] == doctest::Approx(0.0));
    CHECK(mm.value().data()[3] == doctest::Approx(1.0));

    const auto zs = zscore(a, /*ddof=*/1);
    REQUIRE(zs);
    CHECK(zs.value().data()[0] == doctest::Approx(-1.161895));
    CHECK(zs.value().data()[3] == doctest::Approx(1.161895));

    // 常量输入不产 NaN
    const auto zc = zscore(from_list<f64>({5.0, 5.0, 5.0}));
    REQUIRE(zc);
    CHECK(zc.value().data()[0] == 0.0);

    const auto rm = rolling_mean(a, 2);
    REQUIRE(rm);
    CHECK(rm.value().data()[0] == doctest::Approx(1.0));  // partial window
    CHECK(rm.value().data()[1] == doctest::Approx(1.5));
    CHECK(rm.value().data()[3] == doctest::Approx(3.5));

    const auto p = pad(a, 2, 1, -1.0, PadMode::Constant);
    REQUIRE(p);
    CHECK(p.value().size() == 7);
    CHECK(p.value().data()[0] == -1.0);
    CHECK(p.value().data()[2] == 1.0);
    CHECK(p.value().data()[6] == -1.0);

    const DataArray<f64, 1> rl = roll(a, 1);
    CHECK(rl.data()[0] == 4.0);
    CHECK(rl.data()[1] == 1.0);

    const DataArray<f64, 1> with_nan = from_list<f64>({1.0, kNaN, 3.0});
    const DataArray<f64, 1> filled = fillna(with_nan, 9.0);
    CHECK(filled.data()[1] == 9.0);

    const auto ds = downsample_mean(a, 2);
    REQUIRE(ds);
    CHECK(ds.value().size() == 2);
    CHECK(ds.value().data()[0] == doctest::Approx(1.5));
}

TEST_CASE("data conversion: astype 基本语义") {
    const DataArray<i32, 1> i = from_list<i32>({1, 2, 3});

    const auto to64 = astype<f64>(i);
    REQUIRE(to64);
    CHECK(to64.value().data()[2] == 3.0);

    // 同类型 = 显式深拷贝（独立缓冲）
    const auto copy = astype<i32>(i);
    REQUIRE(copy);
    CHECK(copy.value().data() != i.data());
    CHECK(copy.value().data()[1] == 2);

    // 浮点 → 整型：截断到零
    const DataArray<f64, 1> f = from_list<f64>({1.9, -1.9, 0.4});
    const auto trunc = astype<i32>(f);
    REQUIRE(trunc);
    CHECK(trunc.value().data()[0] == 1);
    CHECK(trunc.value().data()[1] == -1);
    CHECK(trunc.value().data()[2] == 0);

    // 越界饱和（不产 UB、不回绕）
    const DataArray<f64, 1> big = from_list<f64>({1e30, -1e30});
    const auto sat = astype<i32>(big);
    REQUIRE(sat);
    CHECK(sat.value().data()[0] == std::numeric_limits<i32>::max());
    CHECK(sat.value().data()[1] == std::numeric_limits<i32>::min());

    const auto u8sat = astype<u8>(from_list<i32>({300, -5}));
    REQUIRE(u8sat);
    CHECK(u8sat.value().data()[0] == 255);
    CHECK(u8sat.value().data()[1] == 0);

    // NaN 任何模式都失败（§20）
    const auto nan_cast = astype<i32>(from_list<f64>({kNaN}));
    CHECK_FALSE(nan_cast);
    CHECK(nan_cast.error() == ErrorCode::InvalidArgument);

    // inf：默认按方向钳位，Checked 失败（§20 Checked = inf 也拦）
    const f64 inf = std::numeric_limits<f64>::infinity();
    const auto inf_default = astype<i32>(from_list<f64>({inf}));
    REQUIRE(inf_default);
    CHECK(inf_default.value().data()[0] == std::numeric_limits<i32>::max());
    CHECK_FALSE(astype<i32>(from_list<f64>({inf}), Checked{}));
    CHECK_FALSE(astype<i32, Checked>(from_list<f64>({kNaN})));

    // 浮点 → 浮点：IEEE 传播，NaN 不报错
    const auto f32_nan = astype<f32>(from_list<f64>({kNaN, 1.5}));
    REQUIRE(f32_nan);
    CHECK(std::isnan(f32_nan.value().data()[0]));
    CHECK(f32_nan.value().data()[1] == doctest::Approx(1.5f));
}

TEST_CASE("data conversion: 便捷入口与形状保持") {
    const DataArray<f64, 2> m = make_2x3();

    const auto f = to_f32(m);
    REQUIRE(f);
    CHECK(f.value().shape()[0] == 2);
    CHECK(f.value().shape()[1] == 3);
    CHECK(f.value().data()[5] == 6.0f);

    const auto i = to_i64(m);
    REQUIRE(i);
    CHECK(i.value().data()[4] == 5);

    const auto back = to_f64(i.value());
    REQUIRE(back);
    CHECK(back.value().data()[4] == 5.0);

    // Unit 元素逐分量同规则
    using U2f = termchart::math::vec::Unit<2, f32>;
    DataArray<U2f, 1> pts = DataArray<U2f, 1>::create(Shape<1>{2});
    pts.mutable_data()[0] = U2f{1.5f, 2.5f};
    pts.mutable_data()[1] = U2f{-3.5f, 4.5f};
    const auto pts64 = astype<termchart::math::vec::Unit<2, f64>>(pts);
    REQUIRE(pts64);
    CHECK(pts64.value().data()[1][0] == doctest::Approx(-3.5));
    CHECK(pts64.value().data()[1][1] == doctest::Approx(4.5));
}

TEST_CASE("data conversion: 位图（mask）随转换一并处理") {
    const DataArray<f64, 1> a = from_list<f64>({1.0, kNaN, 3.0});

    // 位图覆盖：第 1 位无效，缺失位不参与转换 → 不因 NaN 失败
    Bitset valid(3, true);
    valid.set(1, false);

    const auto conv = astype_masked<i32>(a, valid, -1);
    REQUIRE(conv);
    CHECK(conv.value().data()[0] == 1);
    CHECK(conv.value().data()[1] == -1);
    CHECK(conv.value().data()[2] == 3);

    // 位图太短 → 硬错误
    Bitset too_short(2, true);
    const auto bad = astype_masked<i32>(a, too_short, 0);
    CHECK_FALSE(bad);
    CHECK(bad.error() == ErrorCode::InvalidArgument);

    // 空位图 = 全有效（零成本态）
    const auto all_valid_conv = astype_masked<i32>(from_list<f64>({1.0, 2.0}), Bitset{}, 0);
    REQUIRE(all_valid_conv);
    CHECK(all_valid_conv.value().data()[1] == 2);

    // to_float_nan：升格 + NaN 标记缺失
    const auto f = to_float_nan(from_list<i32>({7, 8, 9}), valid);
    REQUIRE(f);
    CHECK(f.value().data()[0] == 7.0);
    CHECK(std::isnan(f.value().data()[1]));
    CHECK(f.value().data()[2] == 9.0);

    // 逆向：NaN → 位图
    const auto bits = valid_from_nan(a);
    REQUIRE(bits);
    CHECK(bits.value().size() == 3);
    CHECK_FALSE(bits.value().test(1));
    CHECK(bits.value().test(0));
    CHECK(bits.value().test(2));

    // 全有限 → 零成本空位图
    const auto none = valid_from_nan(from_list<f64>({1.0, 2.0}));
    REQUIRE(none);
    CHECK(none.value().empty());
}
