// shaper_plugin.cpp —— 动态库整形器装载
#include "termchart/plugin/shaper_plugin.hpp"

#include <memory>
#include <utility>

#include "termchart/plugin/dynamic.hpp"

namespace termchart::plugin {
namespace {

// 把"库里的实例"和"库句柄"绑成一条命：实例先死、库后卸载。
// 成员声明顺序即析构逆序——library_ 在前 → 最后销毁；inner_ 在后 → 最先销毁。
class PinnedShaper final : public text_shaping::ITextShaper {
public:
    PinnedShaper(std::unique_ptr<text_shaping::ITextShaper> inner,
                 std::shared_ptr<DynamicLibrary> library)
        : library_(std::move(library)), inner_(std::move(inner)) {}

    [[nodiscard]] std::string_view name() const noexcept override { return inner_->name(); }

    [[nodiscard]] std::uint64_t coverage() const noexcept override { return inner_->coverage(); }

    [[nodiscard]] Result<text_shaping::ShapeOutput> shape(
        const text_shaping::ShapeInput& input, text_shaping::GlyphResource* alloc) override {
        return inner_->shape(input, alloc);
    }

private:
    std::shared_ptr<DynamicLibrary> library_;
    std::unique_ptr<text_shaping::ITextShaper> inner_;
};

using ShaperEntry = text_shaping::ITextShaper* (*)();

}  // namespace

Result<ShaperPluginInfo> load_shaper_plugin(std::string_view library_path,
                                            text_shaping::ShaperRegistry& registry) {
    auto opened = DynamicLibrary::open(library_path);
    if (!opened) {
        return Unexpected<ErrorCode>(opened.error());
    }
    auto library = std::make_shared<DynamicLibrary>(std::move(*opened));

    void* raw = library->symbol(kShaperEntrySymbol);
    if (raw == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::Unsupported);
    }
    const auto entry = reinterpret_cast<ShaperEntry>(raw);
    std::unique_ptr<text_shaping::ITextShaper> instance(entry());
    if (instance == nullptr) {
        return Unexpected<ErrorCode>(ErrorCode::InvalidArgument);
    }

    ShaperPluginInfo info;
    info.name = std::string(instance->name());
    info.coverage = instance->coverage();

    auto pinned = std::make_unique<PinnedShaper>(std::move(instance), std::move(library));
    if (!registry.add(std::move(pinned))) {
        // 已冻结：注册失败，pinned 在返回时销毁（实例删掉、库卸载），不留半装载状态。
        return Unexpected<ErrorCode>(ErrorCode::NotInitialized);
    }
    return info;
}

}  // namespace termchart::plugin
