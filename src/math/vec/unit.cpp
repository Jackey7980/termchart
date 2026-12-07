#include "termchart/math/vec/unit.hpp"

namespace termchart::math::vec {

// 主力四组集中实例化：其他维度/标量仍可隐式实例化，代价由调用方承担。
template struct Unit<2, float>;
template struct Unit<2, double>;
template struct Unit<3, float>;
template struct Unit<3, double>;

template float distance<2, float>(const Unit<2, float>&, const Unit<2, float>&);
template double distance<2, double>(const Unit<2, double>&, const Unit<2, double>&);
template float distance<3, float>(const Unit<3, float>&, const Unit<3, float>&);
template double distance<3, double>(const Unit<3, double>&, const Unit<3, double>&);

}  // namespace termchart::math::vec
