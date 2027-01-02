// @concept C-12 —— 本文件落地：测试夹具（按名字保存测试前置数据）
// fixture.hpp —— 测试夹具
//   调用：Fixture::set()/get()（设置一个夹具值）；读取夹具值；不存在返回空串。
//   拒绝：无显式拒绝分支（输入即所给）。
//   出错：不抛异常；失败经返回值/空结果表达。
#ifndef TERMCHART_APP_TEST_FIXTURE_HPP
#define TERMCHART_APP_TEST_FIXTURE_HPP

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

// 测试夹具：名字到数据的映射。
class Fixture {
public:
    // 设置一个夹具值。
    void set(std::string_view name, std::string value) { data_[std::string(name)] = std::move(value); }
    // 读取夹具值；不存在返回空串。
    std::string_view get(std::string_view name) const {
        auto it = data_.find(std::string(name));
        return it == data_.end() ? std::string_view{} : std::string_view(it->second);
    }
private:
    std::unordered_map<std::string, std::string> data_;
};

}  // namespace termchart::app::test

#endif  // TERMCHART_APP_TEST_FIXTURE_HPP
