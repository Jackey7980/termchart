// svg_backend —— 把 Scene 命令流转成 SVG 文档（逐条路径语义见正文）。
// 拒绝：空 Scene 产出最小空文档；出错：不抛异常，坐标按浮点直出。
// backend/vector/svg_backend.hpp —— Scene → SVG
#ifndef TERMCHART_BACKEND_VECTOR_SVG_BACKEND_HPP
#define TERMCHART_BACKEND_VECTOR_SVG_BACKEND_HPP

#include "termchart/backend/vector/backend.hpp"

namespace termchart::backend::vector {

class SvgBackend final : public VectorBackend {
public:
    void render(const scene::Scene& scene) override;
};

}  // namespace termchart::backend::vector

#endif  // TERMCHART_BACKEND_VECTOR_SVG_BACKEND_HPP
