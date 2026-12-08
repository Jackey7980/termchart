// i_text_shaper.cpp —— 纯虚基类的 key function（虚表锚点，保证 ABI 唯一）
#include "termchart/text_shaping/i_text_shaper.hpp"

namespace termchart::text_shaping {

ITextShaper::~ITextShaper() = default;

}  // namespace termchart::text_shaping
