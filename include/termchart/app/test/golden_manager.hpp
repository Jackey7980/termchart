// @concept C-12 —— 本文件落地：基准管理器（核对实际文本与基准文本）
// golden_manager.hpp —— 基准管理器
//   调用：GoldenManager::set()/matches()（登记基准文本）；核对实际值是否与基准一致。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_GOLDEN_MANAGER_HPP
#define TERMCHART_APP_TEST_GOLDEN_MANAGER_HPP

#include <cstddef>
#include <cstdint>
#include <string>
#include <string_view>
#include <unordered_map>
#include <utility>
#include <vector>
#include <functional>
#include <algorithm>

namespace termchart::app::test {

// 基准管理器：保存基准并核对实际值。
class GoldenManager {
public:
    // 登记基准文本。
    void set(std::string_view name, std::string text) { goldens_[std::string(name)] = std::move(text); }
    // 核对实际值是否与基准一致。
    bool matches(std::string_view name, std::string_view actual) const {
        auto it = goldens_.find(std::string(name));
        return it != goldens_.end() && it->second == actual;
    }
private:
    std::unordered_map<std::string, std::string> goldens_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_GOLDEN_MANAGER_HPP
