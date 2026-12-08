// shaper_plugin.hpp —— 从动态库装载 L08 整形器插件（可选能力）
//
// 为什么放在 L19 而不是 L08：text_shaping(L8) 不能依赖 plugin(L19)，而"打开
// 动态库"是宿主侧行为，天然属于插件层。L08 只认 ITextShaper 抽象——静态链接的
// 插件同样走 ShaperRegistry::add，本文件只是给"编译成 .so 塞给注册表"补上
// 装载这一步（多层扩容结构文档 §2.3）。
//
// 生命周期是本文件唯一真正要小心的地方：整形器实例的**代码**在动态库里。
// 若只把裸指针塞进注册表、随后卸载库，下一次 shape() 就是跳到已卸载的地址。
// 因此装载时用 PinnedShaper 包一层：它持有 shared_ptr<DynamicLibrary>，析构
// 顺序保证"先销毁实例、再卸载库"（见 shaper_plugin.cpp）。
//
// ABI 约定：入口符号返回宿主与插件**同编译器/同运行库**构造的对象。跨 ABI
// （不同 STL 版本、不同异常模型）不承诺兼容——与 plugin/manifest 的约定一致。
#ifndef TERMCHART_PLUGIN_SHAPER_PLUGIN_HPP
#define TERMCHART_PLUGIN_SHAPER_PLUGIN_HPP

#include <cstdint>
#include <string>
#include <string_view>

#include "termchart/core/expected.hpp"
#include "termchart/export.hpp"
#include "termchart/text_shaping/i_text_shaper.hpp"
#include "termchart/text_shaping/shaper_registry.hpp"

namespace termchart::plugin {

// 插件必须导出的入口：返回**堆上新实例**（宿主接管所有权），不得返回 nullptr。
inline constexpr const char* kShaperEntrySymbol = "termchart_shaper_entry";

// 装载结果：装饰性信息，宿主可据此日志/诊断。
struct ShaperPluginInfo {
    std::string name;
    std::uint64_t coverage = 0;
};

// 打开库 → 取入口 → 包成 PinnedShaper → 注册进注册表。
// 错误：空路径/打不开 → PlatformError；库内无入口符号 → Unsupported；
//       入口返回 nullptr → InvalidArgument；注册表已冻结 → NotInitialized。
[[nodiscard]] TERMCHART_API Result<ShaperPluginInfo> load_shaper_plugin(
    std::string_view library_path, text_shaping::ShaperRegistry& registry);

}  // namespace termchart::plugin

#endif  // TERMCHART_PLUGIN_SHAPER_PLUGIN_HPP
