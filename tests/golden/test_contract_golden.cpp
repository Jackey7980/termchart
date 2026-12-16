// test_contract_golden.cpp —— S0–S12 行为契约对拍（防止后续扩容把既有功劳改散）
//
// 这份快照只锁定**跨阶段的稳定语义**：单位定点、代际句柄、余数守恒、簇宽、
// 提议/拒绝、差分呈现、生命周期。改任何一条都必须显式重录 golden，不能悄悄漂移。
#include <doctest.h>

#include <array>
#include <cstdint>
#include <sstream>
#include <string>
#include <vector>

#include "golden/golden_runner.hpp"
#include "termchart/app/runtime/lifecycle.hpp"
#include "termchart/core/node_handle.hpp"
#include "termchart/core/unit.hpp"
#include "termchart/layout/core/solver.hpp"
#include "termchart/render/present.hpp"
#include "termchart/text_shaping/cluster_width.hpp"
#include "termchart/widget/node_arena.hpp"
#include "termchart/widget/state_slot.hpp"

using namespace termchart;
using namespace termchart::core;

namespace {

std::string contract_dump() {
    std::ostringstream os;
    using namespace termchart::layout::core;

    // S0/S1：一格 64 亚格；三精度档按整除判定；换档零误差。
    os << "unit 1cell=" << CellLength::cell(1).fixed()
       << " half=" << CellLength::half(1).fixed()
       << " quarter=" << CellLength::quarter(1).fixed()
       << " floor(-32)=" << CellLength::from_fixed(-32).floor_units() << "\n";

    // S0/S3：槽复用推进代际，旧句柄立即失效。
    widget::NodeArena arena;
    widget::Widget a("a"), b("b");
    const NodeHandle h1 = arena.adopt(&a, widget::NodeArena::type_id<widget::Widget>());
    arena.queue_destroy(h1);
    arena.flush_destroy();
    const NodeHandle h2 = arena.adopt(&b, widget::NodeArena::type_id<widget::Widget>());
    os << "arena same_slot=" << (h1.index == h2.index)
       << " version_advanced=" << (h2.version == h1.version + 1)
       << " old_deref_null=" << (arena.deref(h1) == nullptr) << "\n";

    // S4：余数按权重精确守恒，1 格分 3 份不丢格。
    const std::array<std::uint32_t, 3> weights{1, 1, 1};
    std::array<std::int32_t, 3> parts{};
    distribute_fixed(1, std::span<const std::uint32_t>(weights),
                     std::span<std::int32_t>(parts));
    os << "solver parts=" << parts[0] << "," << parts[1] << "," << parts[2]
       << " sum=" << parts[0] + parts[1] + parts[2] << "\n";

    // S1/S1.7：簇宽真值（ZWJ 家族 2 格、缺字 1 格）。
    const std::array<char32_t, 3> family{0x1F468u, 0x200Du, 0x1F469u};
    const auto family_width = text_shaping::cluster_cell_width(
        std::span<const char32_t>(family)).cell_width;
    const std::array<char32_t, 1> cjk{U'中'};
    const auto missing_width = text_shaping::cluster_cell_width(
        std::span<const char32_t>(cjk), true).cell_width;
    os << "cluster family=" << static_cast<int>(family_width)
       << " missing_cjk=" << static_cast<int>(missing_width) << "\n";

    // S5：External 提议显示 prop_value，拒绝不回弹且对号 seq。
    widget::StateSlot<int> slot;
    slot.set_authority(widget::Authority::External);
    slot.mount();
    slot.propose(7);
    slot.reject(slot.propose_seq);
    os << "state show=" << slot.get() << " committed=" << slot.committed()
       << " rejected=" << slot.invalid() << "\n";

    // S10：真实差分只报变化段。
    CellBuffer previous(8, 2), current(8, 2);
    current.at(3, 1) = Cell(U'X');
    const auto regions = render::diff_present(previous, current);
    os << "present regions=" << regions.size();
    if (!regions.empty()) {
        os << " row=" << regions[0].row << " begin=" << regions[0].begin;
    }
    os << "\n";

    // S12：生命周期只前进，注册表构造后冻结。
    app::runtime::Lifecycle life;
    life.freeze_registries();
    const bool advanced = life.transition(app::runtime::AppPhase::Ready) &&
                          life.transition(app::runtime::AppPhase::Running);
    os << "lifecycle advanced=" << advanced
       << " no_back=" << !life.transition(app::runtime::AppPhase::Ready) << "\n";
    return os.str();
}

}  // namespace

TEST_CASE("golden: S0–S12 行为契约对拍") {
    golden::check_or_update("contracts", "s0_s12", contract_dump());
}
