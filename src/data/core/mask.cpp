#include "termchart/data/core/mask.hpp"

#include <algorithm>
#include <utility>

namespace termchart::data {
namespace {

constexpr std::size_t kWordBits = 64;

[[nodiscard]] constexpr std::size_t words_for(std::size_t n) noexcept {
    return (n + kWordBits - 1) / kWordBits;
}

}  // namespace

Bitset::Bitset(std::size_t n, bool init_valid) : n_(n) {
    if (n != 0 && !init_valid) {
        materialize(false);
    }
}

Bitset Bitset::all_valid(std::size_t n) { return Bitset{n, true}; }

Bitset Bitset::all_invalid(std::size_t n) { return Bitset{n, false}; }

void Bitset::materialize(bool init_valid) noexcept {
    const std::size_t need = words_for(n_);
    const bool untouched = w_.empty();
    if (!untouched && w_.size() == need) {
        return;
    }
    w_.assign(need, init_valid ? ~std::uint64_t{0} : std::uint64_t{0});
    // 尾部超出 n_ 的位统一清 0，避免 valid_count / 遍历看到不存在的元素
    if (const std::size_t tail = n_ % kWordBits; tail != 0 && !w_.empty()) {
        w_.back() &= (std::uint64_t{1} << tail) - 1u;
    }
}

bool Bitset::test(std::size_t i) const noexcept {
    if (i >= n_) {
        return false;
    }
    if (w_.empty()) {
        return true;  // 零成本态：无位图即全有效
    }
    return (w_[i / kWordBits] >> (i % kWordBits)) & 1u;
}

void Bitset::set(std::size_t i, bool value) noexcept {
    if (i >= n_) {
        return;
    }
    if (w_.empty()) {
        if (value) {
            return;  // 已经是全有效
        }
        materialize(true);  // 先把整张位图物化成全 1，再清掉该位
    }
    std::uint64_t& word = w_[i / kWordBits];
    const std::uint64_t bit = std::uint64_t{1} << (i % kWordBits);
    if (value) {
        word |= bit;
    } else {
        word &= ~bit;
    }
}

void Bitset::set_all(bool value) noexcept {
    if (n_ == 0) {
        w_.clear();
        return;
    }
    materialize(false);
    std::fill(w_.begin(), w_.end(), value ? ~std::uint64_t{0} : std::uint64_t{0});
    if (const std::size_t tail = n_ % kWordBits; tail != 0) {
        w_.back() &= (std::uint64_t{1} << tail) - 1u;
    }
}

std::size_t Bitset::valid_count() const noexcept {
    if (n_ == 0) {
        return 0;
    }
    if (w_.empty()) {
        return n_;
    }
    std::size_t total = 0;
    for (std::uint64_t word : w_) {
#if defined(__GNUC__) || defined(__clang__)
        total += static_cast<std::size_t>(__builtin_popcountll(word));
#else
        while (word != 0) {
            word &= word - 1u;
            ++total;
        }
#endif
    }
    return std::min(total, n_);
}

std::size_t Bitset::invalid_count() const noexcept {
    const std::size_t total = (n_ == 0) ? 0 : n_;
    return total - valid_count();
}

bool Bitset::all_valid() const noexcept { return n_ == 0 || w_.empty() || valid_count() == n_; }

bool Bitset::any_invalid() const noexcept { return !all_valid(); }

bool Bitset::any_valid() const noexcept { return valid_count() != 0; }

bool Bitset::operator==(const Bitset& other) const noexcept {
    if (n_ != other.n_) {
        return false;
    }
    const bool self_empty = w_.empty();
    const bool other_empty = other.w_.empty();
    if (self_empty && other_empty) {
        return true;
    }
    if (self_empty) {
        return other.all_valid();
    }
    if (other_empty) {
        return all_valid();
    }
    return w_ == other.w_;
}

void Bitset::resize(std::size_t n, bool init_valid) {
    if (n == n_) {
        return;
    }
    const bool cost_free = w_.empty();

    if (cost_free && init_valid) {
        n_ = n;  // 仍是「全有效无位图」态
        return;
    }

    Bitset grown{n, init_valid};
    if (!cost_free) {
        // 已有区段保持原值，新增区段取 init_valid
        const std::size_t keep = std::min(grown.w_.size(), w_.size());
        for (std::size_t i = 0; i < keep; ++i) {
            grown.w_[i] = w_[i];
        }
        if (const std::size_t tail = n_ % kWordBits; tail != 0 && keep != 0 && keep == grown.w_.size()) {
            grown.w_.back() = (grown.w_.back() & ((std::uint64_t{1} << tail) - 1u)) |
                              (w_.back() & ~((std::uint64_t{1} << tail) - 1u));
        }
    } else {
        // 原为零成本态（全有效）：保留旧区段的有效位
        for (std::size_t i = 0; i < n_ && i < n; ++i) {
            grown.set(i, true);
        }
    }
    *this = std::move(grown);
}

void Bitset::clear() noexcept {
    n_ = 0;
    w_.clear();
}

std::size_t valid_count(const Bitset& bits) noexcept { return bits.valid_count(); }

bool all_valid(const Bitset& bits) noexcept { return bits.all_valid(); }

bool any_invalid(const Bitset& bits) noexcept { return bits.any_invalid(); }

}  // namespace termchart::data
