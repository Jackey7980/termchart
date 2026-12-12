// math/numeric/sparse.hpp —— CSR 稀疏矩阵 + 共轭梯度（header-only）
//
// 定位：图布局（Laplacian / 弹簧系统）、泊松式网格平滑这类"每行只有几个非零"的
// 线性系统。稠密求解在这个规模上是 O(n³)，不可用。
//
// 约定：
//   * 下标一律 uint32（4G 行/列远超本库场景，省一半带宽）；
//   * from_triplets 会**合并重复项并排序**，结果与输入顺序无关（golden 可复现）；
//   * CG 要求对称正定；不收敛返回 false，返回时 x 是最后一次迭代值（best effort）。
#ifndef TERMCHART_MATH_NUMERIC_SPARSE_HPP
#define TERMCHART_MATH_NUMERIC_SPARSE_HPP

#include <cmath>
#include <cstddef>
#include <cstdint>
#include <span>
#include <vector>

namespace termchart::math::numeric {

struct Triplet {
    std::uint32_t row = 0;
    std::uint32_t col = 0;
    double value = 0.0;
};

struct CsrMatrix {
    std::size_t rows = 0;
    std::size_t cols = 0;
    std::vector<std::uint32_t> row_ptr;  // 长度 rows + 1
    std::vector<std::uint32_t> col_idx;
    std::vector<double> values;

    [[nodiscard]] std::size_t nonzeros() const noexcept { return values.size(); }

    // 由三元组构造：按 (row, col) 排序后合并重复项。
    [[nodiscard]] static CsrMatrix from_triplets(std::size_t rows, std::size_t cols,
                                                 std::vector<Triplet> triplets) {
        CsrMatrix m;
        if (rows == 0 || cols == 0) return m;
        for (const Triplet& t : triplets) {
            if (t.row >= rows || t.col >= cols) return CsrMatrix{};  // 越界 -> 空矩阵
        }
        // 计数排序（O(nnz + rows)），再按列号在桶内排序。
        std::vector<std::uint32_t> counts(rows + 1, 0);
        for (const Triplet& t : triplets) ++counts[t.row + 1];
        for (std::size_t i = 0; i < rows; ++i) counts[i + 1] += counts[i];

        m.rows = rows;
        m.cols = cols;
        m.row_ptr.assign(counts.begin(), counts.end());
        m.col_idx.resize(triplets.size());
        m.values.assign(triplets.size(), 0.0);

        std::vector<std::uint32_t> cursor(counts.begin(), counts.end() - 1);
        std::vector<std::size_t> source(triplets.size());
        for (std::size_t i = 0; i < triplets.size(); ++i) {
            const std::size_t pos = cursor[triplets[i].row]++;
            source[pos] = i;
            m.col_idx[pos] = triplets[i].col;
        }
        // 桶内按列号稳定排序 + 合并同列。
        std::vector<std::uint32_t> out_row_ptr(rows + 1, 0);
        std::vector<std::uint32_t> out_col;
        std::vector<double> out_val;
        out_col.reserve(triplets.size());
        out_val.reserve(triplets.size());
        for (std::size_t r = 0; r < rows; ++r) {
            const std::uint32_t begin = m.row_ptr[r];
            const std::uint32_t end = m.row_ptr[r + 1];
            std::vector<std::uint32_t> row_cols(m.col_idx.begin() + begin, m.col_idx.begin() + end);
            std::vector<double> vals;
            vals.reserve(row_cols.size());
            for (std::uint32_t k = begin; k < end; ++k) vals.push_back(triplets[source[k]].value);
            // 插入排序：一行的非零通常很少。
            for (std::size_t i = 1; i < row_cols.size(); ++i) {
                const std::uint32_t c = row_cols[i];
                const double v = vals[i];
                std::size_t j = i;
                while (j > 0 && row_cols[j - 1] > c) {
                    row_cols[j] = row_cols[j - 1];
                    vals[j] = vals[j - 1];
                    --j;
                }
                row_cols[j] = c;
                vals[j] = v;
            }
            out_row_ptr[r] = static_cast<std::uint32_t>(out_col.size());
            for (std::size_t i = 0; i < row_cols.size(); ++i) {
                if (!out_col.empty() && out_col.size() > out_row_ptr[r] && out_col.back() == row_cols[i]) {
                    out_val.back() += vals[i];
                } else {
                    out_col.push_back(row_cols[i]);
                    out_val.push_back(vals[i]);
                }
            }
        }
        out_row_ptr[rows] = static_cast<std::uint32_t>(out_col.size());
        m.row_ptr = std::move(out_row_ptr);
        m.col_idx = std::move(out_col);
        m.values = std::move(out_val);
        return m;
    }

    [[nodiscard]] std::vector<double> diagonal() const {
        std::vector<double> d(rows, 0.0);
        for (std::size_t r = 0; r < rows; ++r) {
            for (std::uint32_t k = row_ptr[r]; k < row_ptr[r + 1]; ++k) {
                if (col_idx[k] == r) {
                    d[r] += values[k];
                    break;
                }
            }
        }
        return d;
    }

    // y = A x（y 必须预先清零或长度 >= rows，本函数会覆盖前 rows 项）。
    void spmv(std::span<const double> x, std::span<double> y) const {
        for (std::size_t r = 0; r < rows; ++r) {
            double acc = 0.0;
            for (std::uint32_t k = row_ptr[r]; k < row_ptr[r + 1]; ++k) acc += values[k] * x[col_idx[k]];
            y[r] = acc;
        }
    }
};

// Jacobi 预条件共轭梯度：A x = b，A 对称正定，x 兼作初值。
[[nodiscard]] inline bool conjugate_gradient(const CsrMatrix& a, std::span<const double> b,
                                             std::span<double> x, double tol = 1e-10,
                                             int max_iter = 2000) {
    const std::size_t n = a.rows;
    if (n == 0 || b.size() < n || x.size() < n) return false;

    const std::vector<double> diag = a.diagonal();
    for (std::size_t i = 0; i < n; ++i) {
        if (!(std::abs(diag[i]) > 1e-300)) return false;  // 对角为 0 无法预条件
    }

    std::vector<double> r(n), z(n), p(n), ap(n);
    a.spmv(x, ap);
    for (std::size_t i = 0; i < n; ++i) r[i] = b[i] - ap[i];
    double rz = 0.0;
    for (std::size_t i = 0; i < n; ++i) {
        z[i] = r[i] / diag[i];
        p[i] = z[i];
        rz += r[i] * z[i];
    }
    double bnorm = 0.0;
    for (std::size_t i = 0; i < n; ++i) bnorm += b[i] * b[i];
    bnorm = std::sqrt(bnorm);
    if (bnorm == 0.0) {
        for (std::size_t i = 0; i < n; ++i) x[i] = 0.0;
        return true;
    }

    for (int it = 0; it < max_iter; ++it) {
        a.spmv(p, ap);
        double pap = 0.0;
        for (std::size_t i = 0; i < n; ++i) pap += p[i] * ap[i];
        if (!(std::abs(pap) > 1e-300)) return false;
        const double alpha = rz / pap;
        double rnorm = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            x[i] += alpha * p[i];
            r[i] -= alpha * ap[i];
            rnorm += r[i] * r[i];
        }
        if (std::sqrt(rnorm) <= tol * bnorm) return true;
        double rz_new = 0.0;
        for (std::size_t i = 0; i < n; ++i) {
            z[i] = r[i] / diag[i];
            rz_new += r[i] * z[i];
        }
        const double beta = rz_new / rz;
        rz = rz_new;
        for (std::size_t i = 0; i < n; ++i) p[i] = z[i] + beta * p[i];
    }
    return false;
}

}  // namespace termchart::math::numeric

#endif  // TERMCHART_MATH_NUMERIC_SPARSE_HPP
