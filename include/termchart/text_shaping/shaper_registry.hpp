// shaper_registry.hpp —— 整形器注册表（与全库 registry 同构）
//
// 模型与 docs/design/registry.md 一致：
//   * instance() 是 function-local static；
//   * 注册的唯一安全时机是"任何整形发生之前"，freeze() 之后 add() 返回 false；
//   * 内置 BasicShaper 永远在链尾且 coverage = all，保证"插件全缺也能出字"；
//   * 选择顺序 = 注册顺序（先注册优先级高），不是"最后注册覆盖"。
//
// 为什么不自动静态注册：C++ 的跨 TU 静态初始化顺序不确定，sparkline 那种
// 玩法会让"basic 还没构造就有人查表"。显式 add() + freeze() 是可预测的。
#ifndef TERMCHART_TEXT_SHAPING_SHAPER_REGISTRY_HPP
#define TERMCHART_TEXT_SHAPING_SHAPER_REGISTRY_HPP

#include <cstddef>
#include <memory>
#include <string>
#include <vector>

#include "termchart/export.hpp"
#include "termchart/text_shaping/i_text_shaper.hpp"

namespace termchart::text_shaping {

class TERMCHART_API ShaperRegistry {
public:
    static ShaperRegistry& instance();

    // nullptr 或已冻结 → false（不抛异常：注册失败是可诊断的部署问题）。
    bool add(std::unique_ptr<ITextShaper> shaper);

    // 按注册顺序选第一个支持该脚本的；都不支持 → 内置 basic（非空）。
    [[nodiscard]] ITextShaper* select(Script script) noexcept;

    [[nodiscard]] std::vector<std::string> names() const;
    [[nodiscard]] std::size_t size() const noexcept;

    [[nodiscard]] bool frozen() const noexcept;
    void freeze() noexcept;

    // 清掉所有插件、恢复内置 basic、解冻。只给测试与"重配置"用。
    void reset() noexcept;

private:
    ShaperRegistry();
    void ensure_basic();

    std::vector<std::unique_ptr<ITextShaper>> shapers_{};
    bool frozen_ = false;
};

}  // namespace termchart::text_shaping

#endif  // TERMCHART_TEXT_SHAPING_SHAPER_REGISTRY_HPP
