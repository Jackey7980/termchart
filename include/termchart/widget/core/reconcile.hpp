// @concept C-01 —— 本文件落地：同层调和（按键比较新旧两列，产出增删保留决策）
// reconcile.hpp.hpp —— 同层调和
// 本文件：按键比较新旧两列，产出增删保留决策。
#ifndef TERMCHART_WIDGET_CORE_RECONCILE_HPP
#define TERMCHART_WIDGET_CORE_RECONCILE_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::widget::core {

// 调和决策：保留、新增、删除。
enum class ReconcileOp : std::uint8_t { Keep, Add, Remove };

// 同层 keyed 调和：只比较同层键，不跨层搬移。
class Reconcile {
public:
    // 一条决策：键与操作。
    struct Decision { std::string key; ReconcileOp op; };
    // 比较旧键列与新键列。
    std::vector<Decision> diff(const std::vector<std::string>& old_keys,
                                const std::vector<std::string>& new_keys) const {
        std::vector<Decision> out;
        for (const auto& k : new_keys) {
            bool found = std::find(old_keys.begin(), old_keys.end(), k) != old_keys.end();
            out.push_back({k, found ? ReconcileOp::Keep : ReconcileOp::Add});
        }
        for (const auto& k : old_keys) {
            if (std::find(new_keys.begin(), new_keys.end(), k) == new_keys.end())
                out.push_back({k, ReconcileOp::Remove});
        }
        return out;
    }
};

}  // namespace termchart::widget::core

#endif  // TERMCHART_WIDGET_CORE_RECONCILE_HPP
