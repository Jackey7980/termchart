// bitmap.hpp —— 转发头：Bitmap 的真身已下沉到 core/bitmap.hpp（值类型，见那里的注释）。
//
// 旧名 media::image::Bitmap 保留为别名（同一类型，签名兼容），既有调用方无需改动；
// 新代码建议直接 include "termchart/core/bitmap.hpp" 并用 core::Bitmap —— 这样引用链
// 不会因为 media 层改动而重编。
#ifndef TERMCHART_IMAGE_BITMAP_HPP
#define TERMCHART_IMAGE_BITMAP_HPP

#include "termchart/core/bitmap.hpp"

namespace termchart::media::image {

using termchart::core::Bitmap;

}  // namespace termchart::media::image

#endif  // TERMCHART_IMAGE_BITMAP_HPP
