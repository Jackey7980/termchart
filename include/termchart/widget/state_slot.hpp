// @concept C-02 C-07
// state_slot.hpp —— 状态所有权挂在槽上，组件只有一套逻辑（规格 1.20.2–1.20.8，header-only）
//
// 受控/非受控不是组件的两种模式，而是槽的一个字段：组件永远只调 propose/get，
// 不知道自己是哪一种。External 的"待确认提议"是公开可观察的（a11y/golden/导出），
// 不是偷偷藏的第二份真值。
#ifndef TERMCHART_WIDGET_STATE_SLOT_HPP
#define TERMCHART_WIDGET_STATE_SLOT_HPP

#include <cassert>
#include <cstdint>
#include <functional>
#include <type_traits>
#include <utility>

namespace termchart::widget {

enum class Authority : std::uint8_t { Local, External };
enum class PropState : std::uint8_t { None, Pending, Rejected };

template <class T>
struct StateSlot {
    T value{};                 // 唯一真值：只有 owner（或 Local 的 propose）能写
    Authority authority = Authority::Local;
    std::uint32_t version = 0;      // value 每次落值 +1
    std::uint32_t propose_seq = 0;  // propose 每次 +1，拒绝按序号对号
    PropState prop = PropState::None;
    T prop_value{};                 // prop != None 时有效

    bool mounted = false;   // authority 只在挂载前可写
    bool sealed = false;    // set_value 回写期间禁止重入 propose
    std::uint32_t reentry_rejects = 0;  // debug 可观察的重入计数

    using Writer = std::function<void(const T&)>;
    Writer writer;  // External 槽的唯一 owner 回写口

    void set_authority(Authority a) noexcept {
        assert(!mounted && "Authority 运行期切换会让输入内容在某一帧突然清空");
        if (!mounted) {
            authority = a;
        }
    }
    void mount() noexcept { mounted = true; }

    [[nodiscard]] const T& get() const noexcept {
        return prop == PropState::None ? value : prop_value;
    }
    [[nodiscard]] const T& committed() const noexcept { return value; }

    // 不触发 debug 断言的探测版：供测试与 release 路径观察"重入被拒"。
    [[nodiscard]] bool propose_checked(const T& v) noexcept {
        if (sealed) {
            ++reentry_rejects;
            return false;
        }
        propose(v);
        return true;
    }

    // 组件侧唯一入口：Local 同帧生效；External 记提议并同步回调 owner。
    void propose(const T& v) {
        if (sealed) {
            ++reentry_rejects;
            assert(false && "owner 回写期间 propose 是重入：请下一帧再发");
            return;
        }
        if (authority == Authority::Local) {
            value = v;
            ++version;
            prop = PropState::None;
            return;
        }
        prop_value = v;
        prop = PropState::Pending;
        ++propose_seq;
        if (writer) {
            writer(prop_value);
        }
    }

    // owner 回写：sealed 期间任何 propose 被拒。缺 seq 时视为强制提交（初始化用）。
    void set_value(const T& v, std::uint32_t seq = 0) {
        if (seq != 0 && seq != propose_seq) {
            return;  // 旧回写不得覆盖新提议
        }
        sealed = true;
        struct Unseal {
            bool& flag;
            ~Unseal() { flag = false; }
        } unseal{sealed};
        value = v;
        ++version;
        prop = PropState::None;
        prop_value = T{};
    }

    // 拒绝：只有最新的一次 propose 可以被拒绝；画面继续显示 prop_value（不回弹）。
    void reject(std::uint32_t seq) noexcept {
        if (seq != propose_seq || prop == PropState::None) {
            return;  // 乱序到达的旧拒绝必须忽略
        }
        prop = PropState::Rejected;
        // value 不动；prop_value 保留给用户，组件据此显示错误态。
    }
    void reset() noexcept {
        prop = PropState::None;
        prop_value = T{};
    }

    // 虚拟化复用：清提议但不碰 version（它跟着节点走）。
    void clear_for_reuse() noexcept {
        prop = PropState::None;
        prop_value = T{};
    }

    [[nodiscard]] bool pending_commit() const noexcept { return prop != PropState::None; }
    [[nodiscard]] bool invalid() const noexcept { return prop == PropState::Rejected; }
};

// 派生态不许存槽：这里只提供计算，调用方每帧现算。
template <class T>
[[nodiscard]] constexpr bool computed_interactive(bool disabled, bool readonly,
                                                  const StateSlot<T>&) noexcept {
    return !disabled && !readonly;
}

}  // namespace termchart::widget

#endif  // TERMCHART_WIDGET_STATE_SLOT_HPP
