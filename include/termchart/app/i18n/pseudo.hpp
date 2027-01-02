// @concept C-12 —— 本文件落地：伪本地化（把消息包裹标记以测试国际化通路）
// pseudo.hpp —— 伪本地化
//   调用：Pseudo::localize()（生成伪本地化文本）。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_I18N_PSEUDO_HPP
#define TERMCHART_APP_I18N_PSEUDO_HPP

#include <algorithm>
#include <functional>

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>

namespace termchart::app::i18n {

// 伪本地化：给消息加前后标记。
class Pseudo {
public:
    // 生成伪本地化文本。
    static std::string localize(std::string_view msg) {
        std::string out{"["}; out.append(msg).append("]"); return out;
    }
};

}  // namespace termchart::app::i18n

#endif  // TERMCHART_APP_I18N_PSEUDO_HPP
