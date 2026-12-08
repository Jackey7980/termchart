// shaper_registry.cpp —— 整形器插件注册与选择
#include "termchart/text_shaping/shaper_registry.hpp"

#include <utility>

#include "termchart/text_shaping/builtin/basic_shaper.hpp"

namespace termchart::text_shaping {

ShaperRegistry::ShaperRegistry() { ensure_basic(); }

ShaperRegistry& ShaperRegistry::instance() {
    static ShaperRegistry registry;
    return registry;
}

void ShaperRegistry::ensure_basic() {
    const bool has_basic = !shapers_.empty() && shapers_.back() != nullptr &&
                           shapers_.back()->name() == "basic";
    if (!has_basic) {
        shapers_.push_back(std::make_unique<BasicShaper>());
    }
}

bool ShaperRegistry::add(std::unique_ptr<ITextShaper> shaper) {
    if (shaper == nullptr || frozen_) {
        return false;
    }
    // 插件插在 basic 之前：兜底必须永远最后，否则一个 coverage=all 的插件
    // 会把所有请求吸走（注册顺序 = 优先级，但 basic 不参与竞争）。
    if (!shapers_.empty()) {
        shapers_.insert(shapers_.end() - 1, std::move(shaper));
    } else {
        shapers_.push_back(std::move(shaper));
    }
    ensure_basic();
    return true;
}

ITextShaper* ShaperRegistry::select(Script script) noexcept {
    for (auto& shaper : shapers_) {
        if (shaper != nullptr && shaper->supports(script)) {
            return shaper.get();
        }
    }
    return nullptr;
}

std::vector<std::string> ShaperRegistry::names() const {
    std::vector<std::string> out;
    out.reserve(shapers_.size());
    for (const auto& shaper : shapers_) {
        if (shaper != nullptr) {
            out.emplace_back(shaper->name());
        }
    }
    return out;
}

std::size_t ShaperRegistry::size() const noexcept { return shapers_.size(); }

bool ShaperRegistry::frozen() const noexcept { return frozen_; }

void ShaperRegistry::freeze() noexcept { frozen_ = true; }

void ShaperRegistry::reset() noexcept {
    shapers_.clear();
    frozen_ = false;
    ensure_basic();
}

}  // namespace termchart::text_shaping
