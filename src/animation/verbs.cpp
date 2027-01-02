// animation/verbs.cpp —— 8 算子元数据表（见头文件）
//
// M0 的"接口占位"落在这里：算子名与结束语义只有这一份（R16），M1 起的
// 几何施加按表逐个接进 chart/scene_animation 的后处理路径。
#include "termchart/animation/verbs.hpp"

namespace termchart::animation {

const VerbOpInfo* verb_op_table() noexcept {
    // 8 条与 VerbOp 枚举一一对应；end_restores 全 true——"动画结束 ==
    // 没有动画"是算子层的统一结束语义（§2 不变式 1）。
    static const VerbOpInfo kTable[verb_op_count()] = {
        {VerbOp::Clip, "clip", true},
        {VerbOp::Scale, "scale", true},
        {VerbOp::Translate, "translate", true},
        {VerbOp::Alpha, "alpha", true},
        {VerbOp::Morph, "morph", true},
        {VerbOp::Texture, "texture", true},
        {VerbOp::Path, "path", true},
        {VerbOp::Light, "light", true},
    };
    return kTable;
}

const VerbOpInfo* verb_op_info(VerbOp op) noexcept {
    const int index = static_cast<int>(op);
    if (index < 0 || index >= verb_op_count()) {
        return nullptr;
    }
    return &verb_op_table()[index];
}

}  // namespace termchart::animation
