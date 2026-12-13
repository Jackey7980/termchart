/* 自动生成（tools/gen_capi.py），禁止手改。 */
#include "termchart_capi_generated.h"

#include "termchart/termchart_full.hpp"

#include <exception>
#include <span>
#include <string>
#include <string_view>
#include <utility>

tc_status tc_gen_Arena_Arena(uint64_t a0, tc_gen_Arena_handle *out) {
  try {
    auto *p = new termchart::Arena(static_cast<uint64_t>(a0));
    *out = reinterpret_cast<tc_gen_Arena_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena__Arena(tc_gen_Arena_handle self) {
  try {
    delete reinterpret_cast<termchart::Arena *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena_Arena_2(void * a0, tc_gen_Arena_handle *out) {
  /* 无法映射：termchart::Arena::Arena */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Arena_operator_(tc_gen_Arena_handle self, void * a0) {
  /* 无法映射：termchart::Arena::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Arena_Arena_3(void * a0, tc_gen_Arena_handle *out) {
  /* 无法映射：termchart::Arena::Arena */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Arena_operator__2(tc_gen_Arena_handle self, void * a0) {
  /* 无法映射：termchart::Arena::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Arena_allocate(tc_gen_Arena_handle self, uint64_t a0, uint64_t a1) {
  try {
    (void)reinterpret_cast<termchart::Arena *>(self)->allocate(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena_reset(tc_gen_Arena_handle self) {
  try {
    (void)reinterpret_cast<termchart::Arena *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena_used_bytes(tc_gen_Arena_handle self) {
  try {
    (void)reinterpret_cast<termchart::Arena *>(self)->used_bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena_capacity_bytes(tc_gen_Arena_handle self) {
  try {
    (void)reinterpret_cast<termchart::Arena *>(self)->capacity_bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arena_block_count(tc_gen_Arena_handle self) {
  try {
    (void)reinterpret_cast<termchart::Arena *>(self)->block_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_mask_of(int32_t a0) {
  try {
    (void)termchart::mask_of(static_cast<termchart::Attr>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_has_flag(uint16_t a0, int32_t a1) {
  try {
    (void)termchart::has_flag(static_cast<uint16_t>(a0), static_cast<termchart::Attr>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_operator_(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__2(uint16_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__3(int32_t a0, uint16_t a1) {
  /* 无法映射：termchart::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__(void * a0, int32_t a1) {
  /* 无法映射：termchart::::operator|= */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__4(uint16_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator& */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_without(uint16_t a0, int32_t a1) {
  try {
    (void)termchart::without(static_cast<uint16_t>(a0), static_cast<termchart::Attr>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_Rgb(tc_gen_Rgb_handle *out) {
  try {
    auto *p = new termchart::Rgb();
    *out = reinterpret_cast<tc_gen_Rgb_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_Rgb_2(uint8_t a0, uint8_t a1, uint8_t a2, tc_gen_Rgb_handle *out) {
  try {
    auto *p = new termchart::Rgb(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1), static_cast<uint8_t>(a2));
    *out = reinterpret_cast<tc_gen_Rgb_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_from_hex(tc_gen_Rgb_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::Rgb *>(self)->from_hex(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_to_hex(tc_gen_Rgb_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rgb *>(self)->to_hex();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_luma(tc_gen_Rgb_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rgb *>(self)->luma();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgb_operator__(tc_gen_Rgb_handle self, void * a0) {
  /* 无法映射：termchart::Rgb::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rgb_operator___2(tc_gen_Rgb_handle self, void * a0) {
  /* 无法映射：termchart::Rgb::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hex_nibble(char a0) {
  try {
    (void)termchart::detail::hex_nibble(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_operator___hex(const char * a0, uint64_t a1) {
  /* 无法映射：termchart::::operator""_hex */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___rgb(uint64_t a0) {
  /* 无法映射：termchart::::operator""_rgb */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_color_depth_count(int32_t a0) {
  try {
    (void)termchart::color_depth_count(static_cast<termchart::ColorDepth>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_operator__5(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator< */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___2(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator<= */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__6(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator> */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___3(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::::operator>= */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_ensures_at_least(int32_t a0, int32_t a1) {
  try {
    (void)termchart::ensures_at_least(static_cast<termchart::ColorDepth>(a0), static_cast<termchart::ColorDepth>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_Color(tc_gen_Color_handle *out) {
  try {
    auto *p = new termchart::Color();
    *out = reinterpret_cast<tc_gen_Color_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_none(tc_gen_Color_handle self) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->none();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_ansi16(tc_gen_Color_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->ansi16(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_indexed(tc_gen_Color_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->indexed(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_rgb(tc_gen_Color_handle self, void * a0) {
  /* 无法映射：termchart::Color::rgb */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Color_rgb_2(tc_gen_Color_handle self, uint8_t a0, uint8_t a1, uint8_t a2) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->rgb(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1), static_cast<uint8_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_kind(tc_gen_Color_handle self) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_is_none(tc_gen_Color_handle self) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->is_none();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_index(tc_gen_Color_handle self) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->index();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_rgb_3(tc_gen_Color_handle self) {
  try {
    (void)reinterpret_cast<termchart::Color *>(self)->rgb();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Color_operator__(tc_gen_Color_handle self, void * a0) {
  /* 无法映射：termchart::Color::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Color_operator___2(tc_gen_Color_handle self, void * a0) {
  /* 无法映射：termchart::Color::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Style_Style(tc_gen_Style_handle *out) {
  try {
    auto *p = new termchart::Style();
    *out = reinterpret_cast<tc_gen_Style_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_plain(tc_gen_Style_handle self) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->plain();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_set_attr(tc_gen_Style_handle self, int32_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->set_attr(static_cast<termchart::Attr>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_set_attrs(tc_gen_Style_handle self, uint16_t a0) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->set_attrs(static_cast<uint16_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_set_attrs_2(tc_gen_Style_handle self, uint16_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->set_attrs(static_cast<uint16_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_set_fg(tc_gen_Style_handle self, void * a0) {
  /* 无法映射：termchart::Style::set_fg */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Style_set_bg(tc_gen_Style_handle self, void * a0) {
  /* 无法映射：termchart::Style::set_bg */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Style_attrs(tc_gen_Style_handle self) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->attrs();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_fg(tc_gen_Style_handle self) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->fg();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_bg(tc_gen_Style_handle self) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->bg();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_has_attr(tc_gen_Style_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::Style *>(self)->has_attr(static_cast<termchart::Attr>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Style_operator__(tc_gen_Style_handle self, void * a0) {
  /* 无法映射：termchart::Style::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Style_operator___2(tc_gen_Style_handle self, void * a0) {
  /* 无法映射：termchart::Style::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Cell_Cell(tc_gen_Cell_handle *out) {
  try {
    auto *p = new termchart::Cell();
    *out = reinterpret_cast<tc_gen_Cell_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Cell_Cell_2(uint32_t a0, tc_gen_Cell_handle *out) {
  try {
    auto *p = new termchart::Cell(static_cast<uint32_t>(a0));
    *out = reinterpret_cast<tc_gen_Cell_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Cell_Cell_3(uint32_t a0, void * a1, tc_gen_Cell_handle *out) {
  /* 无法映射：termchart::Cell::Cell */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___4(void * a0, void * a1) {
  /* 无法映射：termchart::::operator== */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___5(void * a0, void * a1) {
  /* 无法映射：termchart::::operator!= */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_continuation(void * a0) {
  /* 无法映射：termchart::::is_continuation */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_blank(void * a0) {
  /* 无法映射：termchart::::is_blank */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GraphemeCluster_GraphemeCluster(tc_gen_GraphemeCluster_handle *out) {
  try {
    auto *p = new termchart::GraphemeCluster();
    *out = reinterpret_cast<tc_gen_GraphemeCluster_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_GraphemeCluster_2(uint32_t a0, tc_gen_GraphemeCluster_handle *out) {
  try {
    auto *p = new termchart::GraphemeCluster(static_cast<uint32_t>(a0));
    *out = reinterpret_cast<tc_gen_GraphemeCluster_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_base(tc_gen_GraphemeCluster_handle self) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->base();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_set_base(tc_gen_GraphemeCluster_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->set_base(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_add_side_bearing(tc_gen_GraphemeCluster_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->add_side_bearing(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_side_count(tc_gen_GraphemeCluster_handle self) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->side_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_sides(tc_gen_GraphemeCluster_handle self) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->sides();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_has_sides(tc_gen_GraphemeCluster_handle self) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->has_sides();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_clear_sides(tc_gen_GraphemeCluster_handle self) {
  try {
    (void)reinterpret_cast<termchart::GraphemeCluster *>(self)->clear_sides();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GraphemeCluster_operator__(tc_gen_GraphemeCluster_handle self, void * a0) {
  /* 无法映射：termchart::GraphemeCluster::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GraphemeCluster_operator___2(tc_gen_GraphemeCluster_handle self, void * a0) {
  /* 无法映射：termchart::GraphemeCluster::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CellBuffer_CellBuffer(tc_gen_CellBuffer_handle *out) {
  try {
    auto *p = new termchart::CellBuffer();
    *out = reinterpret_cast<tc_gen_CellBuffer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_CellBuffer_2(uint32_t a0, uint32_t a1, tc_gen_CellBuffer_handle *out) {
  try {
    auto *p = new termchart::CellBuffer(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    *out = reinterpret_cast<tc_gen_CellBuffer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_resize(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_clear(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_width(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_height(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_size(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_empty(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_contains(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->contains(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_at(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_at_2(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_try_at(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->try_at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_try_at_2(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->try_at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_index_of(tc_gen_CellBuffer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->index_of(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_row(tc_gen_CellBuffer_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->row(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_row_2(tc_gen_CellBuffer_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->row(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_cells(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->cells();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_cells_2(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->cells();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_has_sides(tc_gen_CellBuffer_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->has_sides(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_sides(tc_gen_CellBuffer_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->sides(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_set_sides(tc_gen_CellBuffer_handle self, uint64_t a0, const uint32_t * a1, uint64_t a2) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->set_sides(static_cast<uint64_t>(a0), reinterpret_cast<const char32_t *>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_clear_sides(tc_gen_CellBuffer_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->clear_sides(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_side_entry_count(tc_gen_CellBuffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::CellBuffer *>(self)->side_entry_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CellBuffer_operator__(tc_gen_CellBuffer_handle self, void * a0) {
  /* 无法映射：termchart::CellBuffer::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CellBuffer_operator___2(tc_gen_CellBuffer_handle self, void * a0) {
  /* 无法映射：termchart::CellBuffer::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_category_of(int32_t a0) {
  try {
    (void)termchart::category_of(static_cast<termchart::ErrorCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_string(int32_t a0) {
  try {
    (void)termchart::to_string(static_cast<termchart::ErrorCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_describe(int32_t a0) {
  try {
    (void)termchart::describe(static_cast<termchart::ErrorCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_ok(int32_t a0) {
  try {
    (void)termchart::is_ok(static_cast<termchart::ErrorCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_throw_bad_expected_access(const char * a0) {
  try {
    (void)termchart::throw_bad_expected_access(reinterpret_cast<const char *>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Unexpected_Unexpected_E_(void * a0, tc_gen_Unexpected_handle *out) {
  /* 无法映射：termchart::Unexpected::Unexpected<E> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unexpected_error(tc_gen_Unexpected_handle self) {
  /* 无法映射：termchart::Unexpected::error */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_Expected_T__E_(void * a0, tc_gen_Expected_handle *out) {
  /* 无法映射：termchart::Expected::Expected<T, E> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_Expected_T__E__2(void * a0, tc_gen_Expected_handle *out) {
  /* 无法映射：termchart::Expected::Expected<T, E> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_has_value(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::has_value */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_value(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::value */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_value_2(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::value */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_error(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::error */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_operator_(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::operator* */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_operator__2(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::operator* */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_operator__(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::operator-> */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_operator___2(tc_gen_Expected_handle self) {
  /* 无法映射：termchart::Expected::operator-> */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Expected_value_or(tc_gen_Expected_handle self, void * a0) {
  /* 无法映射：termchart::Expected::value_or */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_Point(tc_gen_Point_handle *out) {
  try {
    auto *p = new termchart::Point();
    *out = reinterpret_cast<tc_gen_Point_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Point_Point_2(double a0, double a1, tc_gen_Point_handle *out) {
  try {
    auto *p = new termchart::Point(static_cast<double>(a0), static_cast<double>(a1));
    *out = reinterpret_cast<tc_gen_Point_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Point_operator__(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator___2(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator_(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator+ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator__2(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator- */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator__3(tc_gen_Point_handle self, double a0) {
  /* 无法映射：termchart::Point::operator* */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator__4(tc_gen_Point_handle self, double a0) {
  /* 无法映射：termchart::Point::operator/ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator___3(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator+= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Point_operator___4(tc_gen_Point_handle self, void * a0) {
  /* 无法映射：termchart::Point::operator-= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_Rect(tc_gen_Rect_handle *out) {
  try {
    auto *p = new termchart::Rect();
    *out = reinterpret_cast<tc_gen_Rect_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_Rect_2(double a0, double a1, double a2, double a3, tc_gen_Rect_handle *out) {
  try {
    auto *p = new termchart::Rect(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    *out = reinterpret_cast<tc_gen_Rect_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_Rect_3(void * a0, void * a1, tc_gen_Rect_handle *out) {
  /* 无法映射：termchart::Rect::Rect */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_operator__(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_operator___2(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_right(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->right();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_bottom(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->bottom();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_origin(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->origin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_center(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->center();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_empty(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_area(tc_gen_Rect_handle self) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_contains(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_contains_2(tc_gen_Rect_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::Rect *>(self)->contains(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rect_intersects(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::intersects */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_intersection(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::intersection */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rect_union_with(tc_gen_Rect_handle self, void * a0) {
  /* 无法映射：termchart::Rect::union_with */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_assertion_failed(const char * a0, const char * a1, int32_t a2, const char * a3) {
  try {
    (void)termchart::util::assertion_failed(reinterpret_cast<const char *>(a0), reinterpret_cast<const char *>(a1), static_cast<int32_t>(a2), reinterpret_cast<const char *>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bit32(int32_t a0) {
  try {
    (void)termchart::util::bit32(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_low_mask(int32_t a0) {
  try {
    (void)termchart::util::low_mask(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotl8(uint8_t a0, int32_t a1) {
  try {
    (void)termchart::util::rotl8(static_cast<uint8_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_format_double(double a0, int32_t a1) {
  try {
    (void)termchart::util::format_double(static_cast<double>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_format_double_trimmed(double a0, int32_t a1) {
  try {
    (void)termchart::util::format_double_trimmed(static_cast<double>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_double(void * a0, double a1, int32_t a2) {
  /* 无法映射：termchart::util::::append_double */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_format_int(int64_t a0) {
  try {
    (void)termchart::util::format_int(static_cast<int64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_format_compact(double a0, int32_t a1) {
  try {
    (void)termchart::util::format_compact(static_cast<double>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_hex_string(void * a0) {
  /* 无法映射：termchart::util::::to_hex_string */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_next_boundary(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::next_boundary */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cluster_count(void * a0) {
  /* 无法映射：termchart::util::::cluster_count */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_next_boundary_2(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::next_boundary */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cluster_count_2(void * a0) {
  /* 无法映射：termchart::util::::cluster_count */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_split_clusters(void * a0) {
  /* 无法映射：termchart::util::::split_clusters */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_extended_pictographic(uint32_t a0) {
  try {
    (void)termchart::util::is_extended_pictographic(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_set_log_level(int32_t a0) {
  try {
    (void)termchart::util::set_log_level(static_cast<termchart::util::LogLevel>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_log_level(void) {
  try {
    (void)termchart::util::log_level();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_level_name(int32_t a0) {
  try {
    (void)termchart::util::level_name(static_cast<termchart::util::LogLevel>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_write_log(int32_t a0, void * a1) {
  /* 无法映射：termchart::util::::write_log */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_set_log_sink(void * a0) {
  /* 无法映射：termchart::util::::set_log_sink */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_capture_log_begin(void) {
  try {
    (void)termchart::util::capture_log_begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_capture_log_end(void) {
  try {
    (void)termchart::util::capture_log_end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_normalize(double a0, double a1, double a2) {
  try {
    (void)termchart::util::normalize(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_smoothstep(double a0) {
  try {
    (void)termchart::util::smoothstep(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_deg_to_rad(double a0) {
  try {
    (void)termchart::util::deg_to_rad(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rad_to_deg(double a0) {
  try {
    (void)termchart::util::rad_to_deg(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_Rng(uint64_t a0, tc_gen_Rng_handle *out) {
  try {
    auto *p = new termchart::util::Rng(static_cast<uint64_t>(a0));
    *out = reinterpret_cast<tc_gen_Rng_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_next(tc_gen_Rng_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->next();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_unit(tc_gen_Rng_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->unit();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_range(tc_gen_Rng_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_integer(tc_gen_Rng_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->integer(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_min(tc_gen_Rng_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_max(tc_gen_Rng_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Rng *>(self)->max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_codepoint_width(uint32_t a0, void * a1) {
  /* 无法映射：termchart::util::::codepoint_width */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cluster_width(void * a0, void * a1) {
  /* 无法映射：termchart::util::::cluster_width */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_display_width(void * a0, void * a1) {
  /* 无法映射：termchart::util::::display_width */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_prefix_by_width(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::util::::prefix_by_width */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_repeat(uint32_t a0, uint64_t a1) {
  try {
    (void)termchart::util::repeat(static_cast<uint32_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_pad(void * a0, int32_t a1, int32_t a2, uint32_t a3) {
  /* 无法映射：termchart::util::::pad */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_truncate(void * a0, int32_t a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::util::::truncate */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_wrap(void * a0, int32_t a1, uint8_t a2) {
  /* 无法映射：termchart::util::::wrap */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fit(void * a0, int32_t a1, int32_t a2) {
  /* 无法映射：termchart::util::::fit */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_decode(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::decode */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode(uint32_t a0, char * a1) {
  try {
    (void)termchart::util::encode(static_cast<uint32_t>(a0), reinterpret_cast<char *>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append(void * a0, uint32_t a1) {
  /* 无法映射：termchart::util::::append */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_to_utf8(uint32_t a0) {
  try {
    (void)termchart::util::to_utf8(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_codepoint_count(void * a0) {
  /* 无法映射：termchart::util::::codepoint_count */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_next_codepoint(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::next_codepoint */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_prev_codepoint(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::prev_codepoint */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_prefix_bytes(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::prefix_bytes */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_valid(void * a0) {
  /* 无法映射：termchart::util::::is_valid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sanitize(void * a0) {
  /* 无法映射：termchart::util::::sanitize */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sample(int32_t a0, double a1) {
  try {
    (void)termchart::color::sample(static_cast<termchart::color::ColormapKind>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_stops(int32_t a0, uint64_t a1) {
  try {
    (void)termchart::color::stops(static_cast<termchart::color::ColormapKind>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_colormap_name(int32_t a0) {
  try {
    (void)termchart::color::colormap_name(static_cast<termchart::color::ColormapKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_Gradient(tc_gen_Gradient_handle *out) {
  try {
    auto *p = new termchart::color::Gradient();
    *out = reinterpret_cast<tc_gen_Gradient_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_Gradient_2(void * a0, void * a1, tc_gen_Gradient_handle *out) {
  /* 无法映射：termchart::color::Gradient::Gradient */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Gradient_set_mode(tc_gen_Gradient_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->set_mode(static_cast<termchart::color::GradientMode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_add_stop(tc_gen_Gradient_handle self, double a0, void * a1) {
  /* 无法映射：termchart::color::Gradient::add_stop */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Gradient_clear_stops(tc_gen_Gradient_handle self) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->clear_stops();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_sample(tc_gen_Gradient_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->sample(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_generate(tc_gen_Gradient_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->generate(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_empty(tc_gen_Gradient_handle self) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Gradient_stop_count(tc_gen_Gradient_handle self) {
  try {
    (void)reinterpret_cast<termchart::color::Gradient *>(self)->stop_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_mix(void * a0, void * a1, double a2) {
  /* 无法映射：termchart::color::::mix */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_mix_2(void * a0, void * a1, double a2, int32_t a3) {
  /* 无法映射：termchart::color::::mix */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_contrasting_text_color(void * a0) {
  /* 无法映射：termchart::color::::contrasting_text_color */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_lookup_named_color(void * a0) {
  /* 无法映射：termchart::color::::lookup_named_color */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_palette(int32_t a0) {
  try {
    (void)termchart::color::palette(static_cast<termchart::color::PaletteKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_palette_by_name(void * a0) {
  /* 无法映射：termchart::color::::palette_by_name */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_series_color(int32_t a0, uint64_t a1) {
  try {
    (void)termchart::color::series_color(static_cast<termchart::color::PaletteKind>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_palette_size(int32_t a0) {
  try {
    (void)termchart::color::palette_size(static_cast<termchart::color::PaletteKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_palette_name(int32_t a0) {
  try {
    (void)termchart::color::palette_name(static_cast<termchart::color::PaletteKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_index_256(void * a0) {
  /* 无法映射：termchart::color::::to_index_256 */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_to_index_16(void * a0) {
  /* 无法映射：termchart::color::::to_index_16 */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_from_index_256(uint8_t a0) {
  try {
    (void)termchart::color::from_index_256(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_from_index_16(uint8_t a0) {
  try {
    (void)termchart::color::from_index_16(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_degrade(void * a0, int32_t a1) {
  /* 无法映射：termchart::color::::degrade */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_degrade_2(void * a0, int32_t a1) {
  /* 无法映射：termchart::color::::degrade */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_to(void * a0, int32_t a1, int32_t a2) {
  /* 无法映射：termchart::term::ansi::::append_cursor_to */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_up(void * a0, int32_t a1) {
  /* 无法映射：termchart::term::ansi::::append_cursor_up */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_down(void * a0, int32_t a1) {
  /* 无法映射：termchart::term::ansi::::append_cursor_down */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_forward(void * a0, int32_t a1) {
  /* 无法映射：termchart::term::ansi::::append_cursor_forward */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_back(void * a0, int32_t a1) {
  /* 无法映射：termchart::term::ansi::::append_cursor_back */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_cursor_home(void * a0) {
  /* 无法映射：termchart::term::ansi::::append_cursor_home */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cursor_to(int32_t a0, int32_t a1) {
  try {
    (void)termchart::term::ansi::cursor_to(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cursor_home(void) {
  try {
    (void)termchart::term::ansi::cursor_home();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_erase_to_end_of_line(void * a0) {
  /* 无法映射：termchart::term::ansi::::append_erase_to_end_of_line */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_erase_line(void * a0) {
  /* 无法映射：termchart::term::ansi::::append_erase_line */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_erase_display(void * a0) {
  /* 无法映射：termchart::term::ansi::::append_erase_display */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_erase_line(void) {
  try {
    (void)termchart::term::ansi::erase_line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_hide_cursor(void) {
  try {
    (void)termchart::term::ansi::hide_cursor();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_show_cursor(void) {
  try {
    (void)termchart::term::ansi::show_cursor();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_enter_alt_screen(void) {
  try {
    (void)termchart::term::ansi::enter_alt_screen();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_exit_alt_screen(void) {
  try {
    (void)termchart::term::ansi::exit_alt_screen();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_move(void * a0, int32_t a1, int32_t a2, int32_t a3, int32_t a4) {
  /* 无法映射：termchart::term::ansi::::append_move */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_detect(void * a0, uint8_t a1) {
  /* 无法映射：termchart::term::::detect */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_minimal(void) {
  try {
    (void)termchart::term::minimal();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_color_depth_for(void * a0) {
  /* 无法映射：termchart::term::::color_depth_for */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_image_protocol_for(void * a0) {
  /* 无法映射：termchart::term::::image_protocol_for */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_unicode_for(void * a0) {
  /* 无法映射：termchart::term::::unicode_for */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_image_protocol_name(int32_t a0) {
  try {
    (void)termchart::term::image_protocol_name(static_cast<termchart::term::ImageProtocolKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode_RawMode(tc_gen_RawMode_handle *out) {
  try {
    auto *p = new termchart::term::RawMode();
    *out = reinterpret_cast<tc_gen_RawMode_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode_enter(tc_gen_RawMode_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::RawMode *>(self)->enter();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode_leave(tc_gen_RawMode_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::RawMode *>(self)->leave();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode__RawMode(tc_gen_RawMode_handle self) {
  try {
    delete reinterpret_cast<termchart::term::RawMode *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode_RawMode_2(void * a0, tc_gen_RawMode_handle *out) {
  /* 无法映射：termchart::term::RawMode::RawMode */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawMode_operator_(tc_gen_RawMode_handle self, void * a0) {
  /* 无法映射：termchart::term::RawMode::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawMode_RawMode_3(void * a0, tc_gen_RawMode_handle *out) {
  /* 无法映射：termchart::term::RawMode::RawMode */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawMode_operator__2(tc_gen_RawMode_handle self, void * a0) {
  /* 无法映射：termchart::term::RawMode::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawMode_active(tc_gen_RawMode_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::RawMode *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawMode_make_noop(tc_gen_RawMode_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::term::RawMode *>(self)->make_noop(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TerminalSize_operator__(tc_gen_TerminalSize_handle self, void * a0) {
  /* 无法映射：termchart::term::TerminalSize::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TerminalSize_operator___2(tc_gen_TerminalSize_handle self, void * a0) {
  /* 无法映射：termchart::term::TerminalSize::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TerminalSize_valid(tc_gen_TerminalSize_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::TerminalSize *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TerminalSize_as_point(tc_gen_TerminalSize_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::TerminalSize *>(self)->as_point();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_query_size(void) {
  try {
    (void)termchart::term::query_size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_size_from_env(void) {
  try {
    (void)termchart::term::size_from_env();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_Terminal(void * a0, tc_gen_Terminal_handle *out) {
  /* 无法映射：termchart::term::Terminal::Terminal */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal__Terminal(tc_gen_Terminal_handle self) {
  try {
    delete reinterpret_cast<termchart::term::Terminal *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_Terminal_2(void * a0, tc_gen_Terminal_handle *out) {
  /* 无法映射：termchart::term::Terminal::Terminal */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal_operator_(tc_gen_Terminal_handle self, void * a0) {
  /* 无法映射：termchart::term::Terminal::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal_Terminal_3(void * a0, tc_gen_Terminal_handle *out) {
  /* 无法映射：termchart::term::Terminal::Terminal */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal_operator__2(tc_gen_Terminal_handle self, void * a0) {
  /* 无法映射：termchart::term::Terminal::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal_enter(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->enter();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_leave(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->leave();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_restore(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->restore();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_entered(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->entered();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_options(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_write(tc_gen_Terminal_handle self, void * a0) {
  /* 无法映射：termchart::term::Terminal::write */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Terminal_flush(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->flush();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_size(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_caps(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->caps();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_stdout_is_tty(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->stdout_is_tty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Terminal_stdin_is_tty(tc_gen_Terminal_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Terminal *>(self)->stdin_is_tty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_daemon_safe_for(uint8_t a0, uint8_t a1) {
  try {
    (void)termchart::term::daemon_safe_for(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_apply(void * a0, void * a1) {
  /* 无法映射：termchart::term::::apply */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_apply_2(void * a0, void * a1) {
  /* 无法映射：termchart::term::::apply */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Waker_Waker(tc_gen_Waker_handle *out) {
  try {
    auto *p = new termchart::term::Waker();
    *out = reinterpret_cast<tc_gen_Waker_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker__Waker(tc_gen_Waker_handle self) {
  try {
    delete reinterpret_cast<termchart::term::Waker *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker_Waker_2(void * a0, tc_gen_Waker_handle *out) {
  /* 无法映射：termchart::term::Waker::Waker */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Waker_operator_(tc_gen_Waker_handle self, void * a0) {
  /* 无法映射：termchart::term::Waker::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Waker_Waker_3(void * a0, tc_gen_Waker_handle *out) {
  /* 无法映射：termchart::term::Waker::Waker */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Waker_operator__2(tc_gen_Waker_handle self, void * a0) {
  /* 无法映射：termchart::term::Waker::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Waker_notify(tc_gen_Waker_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Waker *>(self)->notify();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker_wait(tc_gen_Waker_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::term::Waker *>(self)->wait(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker_drain(tc_gen_Waker_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Waker *>(self)->drain();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker_valid(tc_gen_Waker_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Waker *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Waker_native_handle(tc_gen_Waker_handle self) {
  try {
    (void)reinterpret_cast<termchart::term::Waker *>(self)->native_handle();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_install_resize_forwarding(void * a0) {
  /* 无法映射：termchart::term::::install_resize_forwarding */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_uninstall_resize_forwarding(void) {
  try {
    (void)termchart::term::uninstall_resize_forwarding();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_take_resize_flag(void) {
  try {
    (void)termchart::term::take_resize_flag();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_simulate_resize_for_test(void) {
  try {
    (void)termchart::term::simulate_resize_for_test();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Run_operator__(tc_gen_Run_handle self, void * a0) {
  /* 无法映射：termchart::render::Run::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Run_empty(tc_gen_Run_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker::Run *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RowRun_operator__(tc_gen_RowRun_handle self, void * a0) {
  /* 无法映射：termchart::render::RowRun::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DamageTracker_resize(tc_gen_DamageTracker_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_clear(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_mark(tc_gen_DamageTracker_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->mark(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_mark_run(tc_gen_DamageTracker_handle self, uint32_t a0, uint32_t a1, uint32_t a2) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->mark_run(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_mark_row(tc_gen_DamageTracker_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->mark_row(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_mark_all(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->mark_all();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_dirty(tc_gen_DamageTracker_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->dirty(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_dirty_row(tc_gen_DamageTracker_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->dirty_row(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_runs(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->runs();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_runs_of(tc_gen_DamageTracker_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->runs_of(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_run_count(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->run_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_width(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DamageTracker_height(tc_gen_DamageTracker_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DamageTracker *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DiffRegion_operator__(tc_gen_DiffRegion_handle self, void * a0) {
  /* 无法映射：termchart::render::DiffRegion::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DiffRegion_empty(tc_gen_DiffRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::DiffRegion *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_identical(void * a0, void * a1) {
  /* 无法映射：termchart::render::::identical */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_diff(void * a0, void * a1, uint32_t a2) {
  /* 无法映射：termchart::render::::diff */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_Renderer(int32_t a0, tc_gen_Renderer_handle *out) {
  try {
    auto *p = new termchart::render::Renderer(static_cast<termchart::ColorDepth>(a0));
    *out = reinterpret_cast<tc_gen_Renderer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer__Renderer(tc_gen_Renderer_handle self) {
  try {
    delete reinterpret_cast<termchart::render::Renderer *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_Renderer_2(void * a0, tc_gen_Renderer_handle *out) {
  /* 无法映射：termchart::render::Renderer::Renderer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_operator_(tc_gen_Renderer_handle self, void * a0) {
  /* 无法映射：termchart::render::Renderer::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_Renderer_3(void * a0, tc_gen_Renderer_handle *out) {
  /* 无法映射：termchart::render::Renderer::Renderer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_operator__2(tc_gen_Renderer_handle self, void * a0) {
  /* 无法映射：termchart::render::Renderer::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_set_depth(tc_gen_Renderer_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->set_depth(static_cast<termchart::ColorDepth>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_depth(tc_gen_Renderer_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->depth();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_render(tc_gen_Renderer_handle self, void * a0) {
  /* 无法映射：termchart::render::Renderer::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_render_full(tc_gen_Renderer_handle self, void * a0) {
  /* 无法映射：termchart::render::Renderer::render_full */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Renderer_reset(tc_gen_Renderer_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_previous(tc_gen_Renderer_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->previous();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_damage(tc_gen_Renderer_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->damage();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Renderer_damage_2(tc_gen_Renderer_handle self) {
  try {
    (void)reinterpret_cast<termchart::render::Renderer *>(self)->damage();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_style(void * a0, void * a1, int32_t a2) {
  /* 无法映射：termchart::render::sgr::::append_style */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_style_sequence(void * a0, int32_t a1) {
  /* 无法映射：termchart::render::sgr::::style_sequence */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_style_delta(void * a0, void * a1, void * a2, int32_t a3) {
  /* 无法映射：termchart::render::sgr::::append_style_delta */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_reset(void) {
  try {
    (void)termchart::render::sgr::reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_attr_off(void * a0, uint16_t a1) {
  /* 无法映射：termchart::render::sgr::::append_attr_off */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_attr_on(void * a0, uint16_t a1) {
  /* 无法映射：termchart::render::sgr::::append_attr_on */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_append_color_params(void * a0, void * a1, uint8_t a2, int32_t a3) {
  /* 无法映射：termchart::render::sgr::::append_color_params */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ApiOptions_width(tc_gen_ApiOptions_handle self, uint16_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->width(static_cast<uint16_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_height(tc_gen_ApiOptions_handle self, uint16_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->height(static_cast<uint16_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_width_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_height_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_color_depth(tc_gen_ApiOptions_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->color_depth(static_cast<termchart::ColorDepth>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_color_depth_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->color_depth();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_unicode(tc_gen_ApiOptions_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->unicode(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_ascii_only(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->ascii_only();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_unicode_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->unicode();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_newline(tc_gen_ApiOptions_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->newline(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_newline_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->newline();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_reset_at_end(tc_gen_ApiOptions_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->reset_at_end(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ApiOptions_reset_at_end_2(tc_gen_ApiOptions_handle self) {
  try {
    (void)reinterpret_cast<termchart::api::ApiOptions *>(self)->reset_at_end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_write_to(void * a0, void * a1) {
  /* 无法映射：termchart::api::::write_to */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_write_stdout(void * a0) {
  /* 无法映射：termchart::api::::write_stdout */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_write_stderr(void * a0) {
  /* 无法映射：termchart::api::::write_stderr */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_flush(void * a0) {
  /* 无法映射：termchart::api::::flush */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_flush_stdout(void) {
  try {
    (void)termchart::api::flush_stdout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_escape_for_debug(void * a0) {
  /* 无法映射：termchart::api::::escape_for_debug */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_init_core(void) {
  try {
    (void)termchart::api::init_core();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_core_initialized(void) {
  try {
    (void)termchart::api::core_initialized();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_line(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::render_line */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_print_line(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::print_line */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hello(void * a0) {
  /* 无法映射：termchart::api::::hello */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_plot(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::render_plot */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_plot(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::plot */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_scatter(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::render_scatter */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_scatter(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::scatter */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_bar(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::render_bar */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bar(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::api::::bar */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_version_string(void) {
  try {
    (void)termchart::version_string();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_operator__7(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::data::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__8(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::data::::operator& */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_flag_2(int32_t a0, int32_t a1) {
  try {
    (void)termchart::data::has_flag(static_cast<termchart::data::ScalarFlag>(a0), static_cast<termchart::data::ScalarFlag>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_scalar(void * a0) {
  /* 无法映射：termchart::data::::parse_scalar */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_missing_token(void * a0) {
  /* 无法映射：termchart::data::::is_missing_token */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__9(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::data::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__10(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::data::::operator& */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_cell_flag(int32_t a0, int32_t a1) {
  try {
    (void)termchart::data::has_cell_flag(static_cast<termchart::data::CellFlag>(a0), static_cast<termchart::data::CellFlag>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Cell_is_numeric(tc_gen_Cell_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Cell *>(self)->is_numeric();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Cell_is_text(tc_gen_Cell_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Cell *>(self)->is_text();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Cell_is_missing(tc_gen_Cell_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Cell *>(self)->is_missing();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_dataframe(void * a0, void * a1) {
  /* 无法映射：termchart::data::::parse_dataframe */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_tier_of(uint64_t a0, void * a1) {
  /* 无法映射：termchart::data::::tier_of */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cardinality_tier_name(int32_t a0) {
  try {
    (void)termchart::data::cardinality_tier_name(static_cast<termchart::data::CardinalityTier>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_column_kind_name(int32_t a0) {
  try {
    (void)termchart::data::column_kind_name(static_cast<termchart::data::ColumnKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ColumnProfile_is_plottable_value(tc_gen_ColumnProfile_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::ColumnProfile *>(self)->is_plottable_value();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ColumnProfile_is_categorical(tc_gen_ColumnProfile_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::ColumnProfile *>(self)->is_categorical();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_profile_columns(void * a0, void * a1) {
  /* 无法映射：termchart::data::::profile_columns */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_null_rate_by_bucket(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::data::::null_rate_by_bucket */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_split_timestamp_shape(void * a0, void * a1) {
  /* 无法映射：termchart::data::::split_timestamp_shape */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_looks_like_timestamp(void * a0) {
  /* 无法映射：termchart::data::::looks_like_timestamp */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_looks_like_boolean(void * a0) {
  /* 无法映射：termchart::data::::looks_like_boolean */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_pipeline_name(int32_t a0) {
  try {
    (void)termchart::autoviz::pipeline_name(static_cast<termchart::autoviz::PipelineKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_auto_plot(void * a0, void * a1) {
  /* 无法映射：termchart::api::::auto_plot */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Backend__Backend(tc_gen_Backend_handle self) {
  try {
    delete reinterpret_cast<termchart::backend::Backend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Backend_begin(tc_gen_Backend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::Backend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Backend_end(tc_gen_Backend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::Backend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Backend_bytes(tc_gen_Backend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::Backend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MoveTo_operator__(tc_gen_MoveTo_handle self, void * a0) {
  /* 无法映射：termchart::scene::MoveTo::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineTo_operator__(tc_gen_LineTo_handle self, void * a0) {
  /* 无法映射：termchart::scene::LineTo::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RectOp_operator__(tc_gen_RectOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::RectOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArcOp_operator__(tc_gen_ArcOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::ArcOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FillOp_operator__(tc_gen_FillOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::FillOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StrokeOp_operator__(tc_gen_StrokeOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::StrokeOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TextOp_operator__(tc_gen_TextOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::TextOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ImageOp_operator__(tc_gen_ImageOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::ImageOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GroupOp_operator__(tc_gen_GroupOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::GroupOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CurveTo_operator__(tc_gen_CurveTo_handle self, void * a0) {
  /* 无法映射：termchart::scene::CurveTo::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_operator__(tc_gen_Transform_handle self, void * a0) {
  /* 无法映射：termchart::scene::Transform::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PushTransformOp_operator__(tc_gen_PushTransformOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::PushTransformOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PopTransformOp_operator__(tc_gen_PopTransformOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::PopTransformOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClipOp_operator__(tc_gen_ClipOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::ClipOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BeginPathOp_operator__(tc_gen_BeginPathOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::BeginPathOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClosePathOp_operator__(tc_gen_ClosePathOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::ClosePathOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GradientStop_operator__(tc_gen_GradientStop_handle self, void * a0) {
  /* 无法映射：termchart::scene::GradientStop::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LinearGradientOp_operator__(tc_gen_LinearGradientOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::LinearGradientOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadialGradientOp_operator__(tc_gen_RadialGradientOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::RadialGradientOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GlobalAlphaOp_operator__(tc_gen_GlobalAlphaOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::GlobalAlphaOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DashOp_operator__(tc_gen_DashOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::DashOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SetLineWidthOp_operator__(tc_gen_SetLineWidthOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::SetLineWidthOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SetStrokeCapOp_operator__(tc_gen_SetStrokeCapOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::SetStrokeCapOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlendModeOp_operator__(tc_gen_BlendModeOp_handle self, void * a0) {
  /* 无法映射：termchart::scene::BlendModeOp::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_kind_of(void * a0) {
  /* 无法映射：termchart::scene::::kind_of */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scene_Scene(tc_gen_Scene_handle *out) {
  try {
    auto *p = new termchart::scene::Scene();
    *out = reinterpret_cast<tc_gen_Scene_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_clear(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_reserve(tc_gen_Scene_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->reserve(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_push(tc_gen_Scene_handle self, void * a0) {
  /* 无法映射：termchart::scene::Scene::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scene_size(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_empty(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_commands(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->commands();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_commands_2(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->commands();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_bounds(tc_gen_Scene_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::Scene *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scene_operator__(tc_gen_Scene_handle self, void * a0) {
  /* 无法映射：termchart::scene::Scene::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scene_operator___2(tc_gen_Scene_handle self, void * a0) {
  /* 无法映射：termchart::scene::Scene::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VectorBackend__VectorBackend(tc_gen_VectorBackend_handle self) {
  try {
    delete reinterpret_cast<termchart::backend::vector::VectorBackend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VectorBackend_set_options(tc_gen_VectorBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::VectorBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VectorBackend_options(tc_gen_VectorBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::VectorBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VectorBackend_render(tc_gen_VectorBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::VectorBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VectorBackend_begin(tc_gen_VectorBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::VectorBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VectorBackend_end(tc_gen_VectorBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::VectorBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VectorBackend_bytes(tc_gen_VectorBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::VectorBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VectorBackend_str(tc_gen_VectorBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::VectorBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_vector(void * a0, void * a1) {
  /* 无法映射：termchart::backend::vector::::render_vector */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__11(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::detail::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_box_char(uint8_t a0, int32_t a1) {
  try {
    (void)termchart::detail::box_char(static_cast<uint8_t>(a0), static_cast<termchart::detail::BoxWeight>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_Canvas(tc_gen_Canvas_handle *out) {
  try {
    auto *p = new termchart::canvas::Canvas();
    *out = reinterpret_cast<tc_gen_Canvas_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_Canvas_2(uint32_t a0, uint32_t a1, tc_gen_Canvas_handle *out) {
  try {
    auto *p = new termchart::canvas::Canvas(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    *out = reinterpret_cast<tc_gen_Canvas_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_resize(tc_gen_Canvas_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_clear(tc_gen_Canvas_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_width(tc_gen_Canvas_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_height(tc_gen_Canvas_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_put(tc_gen_Canvas_handle self, void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::canvas::Canvas::put */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_put_2(tc_gen_Canvas_handle self, uint32_t a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::canvas::Canvas::put */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_fill_rect(tc_gen_Canvas_handle self, void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::canvas::Canvas::fill_rect */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_draw_line(tc_gen_Canvas_handle self, void * a0, void * a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::canvas::Canvas::draw_line */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_draw_polyline(tc_gen_Canvas_handle self, void * a0, int32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::canvas::Canvas::draw_polyline */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_draw_text(tc_gen_Canvas_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::canvas::Canvas::draw_text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Canvas_at(tc_gen_Canvas_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Canvas_to_buffer(tc_gen_Canvas_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Canvas *>(self)->to_buffer();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ease(int32_t a0, double a1) {
  try {
    (void)termchart::math::ease(static_cast<termchart::math::Easing>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_AnimationState(tc_gen_AnimationState_handle *out) {
  try {
    auto *p = new termchart::chart::AnimationState();
    *out = reinterpret_cast<tc_gen_AnimationState_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_AnimationState_2(void * a0, tc_gen_AnimationState_handle *out) {
  /* 无法映射：termchart::chart::AnimationState::AnimationState */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AnimationState_tick(tc_gen_AnimationState_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->tick(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_reset(tc_gen_AnimationState_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_progress(tc_gen_AnimationState_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->progress();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_finished(tc_gen_AnimationState_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->finished();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_started(tc_gen_AnimationState_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->started();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AnimationState_elapsed(tc_gen_AnimationState_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AnimationState *>(self)->elapsed();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DrawContext_DrawContext(void * a0, tc_gen_DrawContext_handle *out) {
  /* 无法映射：termchart::chart::DrawContext::DrawContext */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ThemePalette_operator__(tc_gen_ThemePalette_handle self, void * a0) {
  /* 无法映射：termchart::color::ThemePalette::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ThemePalette_operator___2(tc_gen_ThemePalette_handle self, void * a0) {
  /* 无法映射：termchart::color::ThemePalette::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_default_palette_slot(void) {
  try {
    (void)termchart::chart::default_palette_slot();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_set_default_palette(void * a0) {
  /* 无法映射：termchart::chart::::set_default_palette */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_default_palette(void) {
  try {
    (void)termchart::chart::default_palette();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_default_color(int32_t a0) {
  try {
    (void)termchart::chart::default_color(static_cast<termchart::chart::DefaultColor>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Series_set_points(tc_gen_Series_handle self, void * a0) {
  /* 无法映射：termchart::chart::Series::set_points */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_format_tick(double a0) {
  try {
    (void)termchart::layout::format_tick(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale__Scale(tc_gen_Scale_handle self) {
  try {
    delete reinterpret_cast<termchart::scale::Scale *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_forward(tc_gen_Scale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_inverse(tc_gen_Scale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_invertible(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->invertible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_valid(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_domain_min(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_domain_max(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_range_min(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scale_range_max(tc_gen_Scale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::Scale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_LinearScale(tc_gen_LinearScale_handle *out) {
  /* 无法映射：termchart::scale::LinearScale::LinearScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LinearScale_LinearScale_2(double a0, double a1, double a2, double a3, uint8_t a4, tc_gen_LinearScale_handle *out) {
  /* 无法映射：termchart::scale::LinearScale::LinearScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LinearScale_set_domain(tc_gen_LinearScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->set_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_set_range(tc_gen_LinearScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_set_clamp(tc_gen_LinearScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_forward(tc_gen_LinearScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_inverse(tc_gen_LinearScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_valid(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_domain_min(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_domain_max(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_range_min(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_range_max(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LinearScale_clamped(tc_gen_LinearScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LinearScale *>(self)->clamped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PlotArea_PlotArea(double a0, double a1, void * a2, double a3, double a4, double a5, double a6, tc_gen_PlotArea_handle *out) {
  /* 无法映射：termchart::layout::PlotArea::PlotArea */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PlotArea_inner_rect(tc_gen_PlotArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::layout::PlotArea *>(self)->inner_rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PlotArea_x_scale(tc_gen_PlotArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::layout::PlotArea *>(self)->x_scale();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PlotArea_y_scale(tc_gen_PlotArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::layout::PlotArea *>(self)->y_scale();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PlotArea_margin(tc_gen_PlotArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::layout::PlotArea *>(self)->margin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PlotArea_cell_of(tc_gen_PlotArea_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::layout::PlotArea *>(self)->cell_of(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_nice_domain(double a0, double a1, uint8_t a2) {
  try {
    (void)termchart::scale::nice_domain(static_cast<double>(a0), static_cast<double>(a1), static_cast<uint8_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_data_bounds(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::chart::::data_bounds */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_make_area(void * a0, void * a1, double a2, double a3, double a4, double a5, uint8_t a6, uint8_t a7, void * a8) {
  /* 无法映射：termchart::chart::::make_area */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_make_area_2(uint32_t a0, uint32_t a1, void * a2, double a3, double a4, double a5, double a6, uint8_t a7, uint8_t a8, void * a9) {
  /* 无法映射：termchart::chart::::make_area */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  (void)a9;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend_for(void * a0, void * a1, void * a2, uint8_t a3) {
  /* 无法映射：termchart::chart::::draw_legend_for */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend_for_2(void * a0, void * a1, void * a2, uint8_t a3) {
  /* 无法映射：termchart::chart::::draw_legend_for */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_title_for(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::::draw_title_for */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_title_for_2(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::::draw_title_for */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_plot_line(void * a0, void * a1, void * a2, uint32_t a3, void * a4) {
  /* 无法映射：termchart::chart::::plot_line */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_plot_fill(void * a0, void * a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::::plot_fill */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart__Chart(tc_gen_Chart_handle self) {
  try {
    delete reinterpret_cast<termchart::chart::Chart *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_draw(tc_gen_Chart_handle self, void * a0) {
  /* 无法映射：termchart::chart::Chart::draw */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_to_scene(tc_gen_Chart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Chart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_to_scene_2(tc_gen_Chart_handle self, void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::chart::Chart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_set_title(tc_gen_Chart_handle self, void * a0) {
  /* 无法映射：termchart::chart::Chart::set_title */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_title(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->title();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_add_animation(tc_gen_Chart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::Chart::add_animation */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_add_animation_2(tc_gen_Chart_handle self, void * a0, double a1, int32_t a2, double a3) {
  /* 无法映射：termchart::chart::Chart::add_animation */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_clear_animations(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->clear_animations();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_animation_count(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->animation_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_tick(tc_gen_Chart_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->tick(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_restart_animations(tc_gen_Chart_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->restart_animations(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_progress_of(tc_gen_Chart_handle self, void * a0) {
  /* 无法映射：termchart::chart::Chart::progress_of */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_animating(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->animating();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_animation_groups(tc_gen_Chart_handle self, void * a0) {
  /* 无法映射：termchart::chart::Chart::animation_groups */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Chart_set_margins(tc_gen_Chart_handle self, double a0, double a1, double a2, double a3) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->set_margins(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_margin_top(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->margin_top();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_margin_right(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->margin_right();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_margin_bottom(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->margin_bottom();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Chart_margin_left(tc_gen_Chart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Chart *>(self)->margin_left();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_chart(void * a0, void * a1) {
  /* 无法映射：termchart::api::::render_chart */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_print_chart(void * a0, void * a1) {
  /* 无法映射：termchart::api::::print_chart */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_chart_to_scene(void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::api::::chart_to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_chart_to_svg(void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::api::::chart_to_svg */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Bitmap_Bitmap(tc_gen_Bitmap_handle *out) {
  try {
    auto *p = new termchart::core::Bitmap();
    *out = reinterpret_cast<tc_gen_Bitmap_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_Bitmap_2(uint32_t a0, uint32_t a1, uint8_t a2, tc_gen_Bitmap_handle *out) {
  try {
    auto *p = new termchart::core::Bitmap(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint8_t>(a2));
    *out = reinterpret_cast<tc_gen_Bitmap_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_resize(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1, uint8_t a2) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint8_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_width(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_height(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_channels(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->channels();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_row_bytes(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->row_bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_size(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_empty(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_data(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_data_2(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_at(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1, uint8_t a2) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint8_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_set(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1, uint8_t a2, uint8_t a3) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->set(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint8_t>(a2), static_cast<uint8_t>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_fill(tc_gen_Bitmap_handle self, uint8_t a0, uint8_t a1, uint8_t a2, uint8_t a3) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->fill(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1), static_cast<uint8_t>(a2), static_cast<uint8_t>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_contains(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->contains(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_fill_rect(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1, uint32_t a2, uint32_t a3, uint8_t a4, uint8_t a5, uint8_t a6, uint8_t a7) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->fill_rect(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2), static_cast<uint32_t>(a3), static_cast<uint8_t>(a4), static_cast<uint8_t>(a5), static_cast<uint8_t>(a6), static_cast<uint8_t>(a7));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_blit_over(tc_gen_Bitmap_handle self, void * a0, int32_t a1, int32_t a2) {
  /* 无法映射：termchart::core::Bitmap::blit_over */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Bitmap_scaled_to(tc_gen_Bitmap_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->scaled_to(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_with_alpha(tc_gen_Bitmap_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->with_alpha(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_without_alpha(tc_gen_Bitmap_handle self) {
  try {
    (void)reinterpret_cast<termchart::core::Bitmap *>(self)->without_alpha();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitmap_operator__(tc_gen_Bitmap_handle self, void * a0) {
  /* 无法映射：termchart::core::Bitmap::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Bitmap_operator___2(tc_gen_Bitmap_handle self, void * a0) {
  /* 无法映射：termchart::core::Bitmap::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_video_codec_supported(int32_t a0) {
  try {
    (void)termchart::media::image::is_video_codec_supported(static_cast<termchart::media::image::VideoCodec>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_encode_2(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::media::image::::encode */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_3(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::media::image::::encode */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_save_image(void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::api::::save_image */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_save_image_2(void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::api::::save_image */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Loop_Loop(void * a0, tc_gen_Loop_handle *out) {
  /* 无法映射：termchart::app::Loop::Loop */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Loop_add_tick(tc_gen_Loop_handle self, void * a0) {
  /* 无法映射：termchart::app::Loop::add_tick */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Loop_add_interval(tc_gen_Loop_handle self, double a0, void * a1) {
  /* 无法映射：termchart::app::Loop::add_interval */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Loop_call_later(tc_gen_Loop_handle self, double a0, void * a1) {
  /* 无法映射：termchart::app::Loop::call_later */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Loop_remove_timer(tc_gen_Loop_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->remove_timer(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_timer_count(tc_gen_Loop_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->timer_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_remove_tick(tc_gen_Loop_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->remove_tick(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_stop(tc_gen_Loop_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->stop();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_run(tc_gen_Loop_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->run(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_max_delta(tc_gen_Loop_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->max_delta();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_set_max_delta(tc_gen_Loop_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->set_max_delta(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Loop_iterations(tc_gen_Loop_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Loop *>(self)->iterations();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_Animation(double a0, int32_t a1, void * a2, tc_gen_Animation_handle *out) {
  /* 无法映射：termchart::app::Animation::Animation */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Animation_start(tc_gen_Animation_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->start();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_start_at(tc_gen_Animation_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->start_at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_value(tc_gen_Animation_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->value();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_value_at(tc_gen_Animation_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->value_at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_finished(tc_gen_Animation_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->finished();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_finished_at(tc_gen_Animation_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->finished_at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_duration(tc_gen_Animation_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->duration();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Animation_easing(tc_gen_Animation_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Animation *>(self)->easing();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Config_global(tc_gen_Config_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Config *>(self)->global();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Config_Config(tc_gen_Config_handle *out) {
  try {
    auto *p = new termchart::app::Config();
    *out = reinterpret_cast<tc_gen_Config_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Config_Config_2(void * a0, tc_gen_Config_handle *out) {
  /* 无法映射：termchart::app::Config::Config */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_operator_(tc_gen_Config_handle self, void * a0) {
  /* 无法映射：termchart::app::Config::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_set(tc_gen_Config_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::app::Config::set */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_get(tc_gen_Config_handle self, void * a0) {
  /* 无法映射：termchart::app::Config::get */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_has(tc_gen_Config_handle self, void * a0) {
  /* 无法映射：termchart::app::Config::has */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_remove(tc_gen_Config_handle self, void * a0) {
  /* 无法映射：termchart::app::Config::remove */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_clear(tc_gen_Config_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Config *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Config_get_string(tc_gen_Config_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::app::Config::get_string */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_get_int(tc_gen_Config_handle self, void * a0, int64_t a1) {
  /* 无法映射：termchart::app::Config::get_int */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_get_double(tc_gen_Config_handle self, void * a0, double a1) {
  /* 无法映射：termchart::app::Config::get_double */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_get_bool(tc_gen_Config_handle self, void * a0, uint8_t a1) {
  /* 无法映射：termchart::app::Config::get_bool */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Config_size(tc_gen_Config_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Config *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_set_config(void * a0, void * a1) {
  /* 无法映射：termchart::app::::set_config */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_get_config(void * a0) {
  /* 无法映射：termchart::app::::get_config */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_manifest_valid(void * a0) {
  /* 无法映射：termchart::plugin::::manifest_valid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_describe_2(void * a0) {
  /* 无法映射：termchart::plugin::::describe */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plugin_Plugin(tc_gen_Plugin_handle *out) {
  /* 无法映射：termchart::plugin::Plugin::Plugin */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plugin__Plugin(tc_gen_Plugin_handle self) {
  try {
    delete reinterpret_cast<termchart::plugin::Plugin *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Plugin_Plugin_2(void * a0, tc_gen_Plugin_handle *out) {
  /* 无法映射：termchart::plugin::Plugin::Plugin */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plugin_operator_(tc_gen_Plugin_handle self, void * a0) {
  /* 无法映射：termchart::plugin::Plugin::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plugin_manifest(tc_gen_Plugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::Plugin *>(self)->manifest();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Plugin_on_load(tc_gen_Plugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::Plugin *>(self)->on_load();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Plugin_on_unload(tc_gen_Plugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::Plugin *>(self)->on_unload();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_name_equals(void * a0, void * a1) {
  /* 无法映射：termchart::plugin::::name_equals */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_instance(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PluginRegistry_PluginRegistry(void * a0, tc_gen_PluginRegistry_handle *out) {
  /* 无法映射：termchart::plugin::PluginRegistry::PluginRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_operator_(tc_gen_PluginRegistry_handle self, void * a0) {
  /* 无法映射：termchart::plugin::PluginRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_add(tc_gen_PluginRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::plugin::PluginRegistry::add */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_find(tc_gen_PluginRegistry_handle self, void * a0) {
  /* 无法映射：termchart::plugin::PluginRegistry::find */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_create(tc_gen_PluginRegistry_handle self, void * a0) {
  /* 无法映射：termchart::plugin::PluginRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_supports(tc_gen_PluginRegistry_handle self, void * a0) {
  /* 无法映射：termchart::plugin::PluginRegistry::supports */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PluginRegistry_snapshot(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->snapshot();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PluginRegistry_names(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PluginRegistry_size(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PluginRegistry_empty(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PluginRegistry_clear_for_test(tc_gen_PluginRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::PluginRegistry *>(self)->clear_for_test();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_App_App(tc_gen_App_handle *out) {
  try {
    auto *p = new termchart::app::App();
    *out = reinterpret_cast<tc_gen_App_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_App_App_2(void * a0, tc_gen_App_handle *out) {
  /* 无法映射：termchart::app::App::App */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_App_operator_(tc_gen_App_handle self, void * a0) {
  /* 无法映射：termchart::app::App::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_App_create_plugin(tc_gen_App_handle self, void * a0) {
  /* 无法映射：termchart::app::App::create_plugin */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_App_supports_plugin(tc_gen_App_handle self, void * a0) {
  /* 无法映射：termchart::app::App::supports_plugin */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_App_plugins(tc_gen_App_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::App *>(self)->plugins();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_App_plugin_descriptors(tc_gen_App_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::App *>(self)->plugin_descriptors();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_App_config(tc_gen_App_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::App *>(self)->config();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_once(uint32_t a0, uint32_t a1, void * a2, int32_t a3) {
  /* 无法映射：termchart::app::::render_once */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HeadlessSession_HeadlessSession(uint32_t a0, uint32_t a1, int32_t a2, tc_gen_HeadlessSession_handle *out) {
  try {
    auto *p = new termchart::app::HeadlessSession(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<termchart::ColorDepth>(a2));
    *out = reinterpret_cast<tc_gen_HeadlessSession_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_canvas(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->canvas();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_canvas_2(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->canvas();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_frame(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->frame();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_frame_full(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->frame_full();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_reset(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_width(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeadlessSession_height(tc_gen_HeadlessSession_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::HeadlessSession *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_ImmediateApp(uint32_t a0, uint32_t a1, void * a2, void * a3, tc_gen_ImmediateApp_handle *out) {
  /* 无法映射：termchart::app::ImmediateApp::ImmediateApp */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ImmediateApp_run(tc_gen_ImmediateApp_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->run(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_stop(tc_gen_ImmediateApp_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->stop();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_frames(tc_gen_ImmediateApp_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->frames();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_frame_count(tc_gen_ImmediateApp_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->frame_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_loop(tc_gen_ImmediateApp_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->loop();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateApp_session(tc_gen_ImmediateApp_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::ImmediateApp *>(self)->session();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PostQueue_PostQueue(tc_gen_PostQueue_handle *out) {
  try {
    auto *p = new termchart::app::PostQueue();
    *out = reinterpret_cast<tc_gen_PostQueue_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PostQueue_PostQueue_2(void * a0, tc_gen_PostQueue_handle *out) {
  /* 无法映射：termchart::app::PostQueue::PostQueue */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PostQueue_operator_(tc_gen_PostQueue_handle self, void * a0) {
  /* 无法映射：termchart::app::PostQueue::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PostQueue_post(tc_gen_PostQueue_handle self, void * a0) {
  /* 无法映射：termchart::app::PostQueue::post */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PostQueue_pending(tc_gen_PostQueue_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::PostQueue *>(self)->pending();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PostQueue_take(tc_gen_PostQueue_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::PostQueue *>(self)->take();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PostQueue_drain(tc_gen_PostQueue_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::PostQueue *>(self)->drain();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mailbox_Mailbox_T_(tc_gen_Mailbox_handle *out) {
  /* 无法映射：termchart::app::Mailbox::Mailbox<T> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mailbox_Mailbox_T__2(void * a0, tc_gen_Mailbox_handle *out) {
  /* 无法映射：termchart::app::Mailbox::Mailbox<T> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mailbox_operator_(tc_gen_Mailbox_handle self, void * a0) {
  /* 无法映射：termchart::app::Mailbox::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mailbox_post(tc_gen_Mailbox_handle self, void * a0) {
  /* 无法映射：termchart::app::Mailbox::post */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mailbox_consume(tc_gen_Mailbox_handle self, void * a0) {
  /* 无法映射：termchart::app::Mailbox::consume */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mailbox_empty(tc_gen_Mailbox_handle self) {
  /* 无法映射：termchart::app::Mailbox::empty */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_mod(uint8_t a0, uint8_t a1) {
  try {
    (void)termchart::interaction::has_mod(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_kind_of_2(void * a0) {
  /* 无法映射：termchart::interaction::::kind_of */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_kind_name(int32_t a0) {
  try {
    (void)termchart::interaction::kind_name(static_cast<termchart::interaction::EventKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dispatcher_subscribe(tc_gen_Dispatcher_handle self, int32_t a0, void * a1) {
  /* 无法映射：termchart::interaction::Dispatcher::subscribe */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dispatcher_subscribe_all(tc_gen_Dispatcher_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Dispatcher::subscribe_all */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dispatcher_dispatch(tc_gen_Dispatcher_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Dispatcher::dispatch */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dispatcher_handler_count(tc_gen_Dispatcher_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Dispatcher *>(self)->handler_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dispatcher_clear(tc_gen_Dispatcher_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Dispatcher *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Pilot_Pilot(void * a0, void * a1, tc_gen_Pilot_handle *out) {
  /* 无法映射：termchart::app::Pilot::Pilot */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pilot_press(tc_gen_Pilot_handle self, uint32_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::app::Pilot *>(self)->press(static_cast<uint32_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Pilot_post(tc_gen_Pilot_handle self, void * a0) {
  /* 无法映射：termchart::app::Pilot::post */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pilot_post_task(tc_gen_Pilot_handle self, void * a0) {
  /* 无法映射：termchart::app::Pilot::post_task */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pilot_pending(tc_gen_Pilot_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Pilot *>(self)->pending();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Pilot_await_idle(tc_gen_Pilot_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::app::Pilot *>(self)->await_idle(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription_Subscription(tc_gen_Subscription_handle *out) {
  try {
    auto *p = new termchart::widget::Subscription();
    *out = reinterpret_cast<tc_gen_Subscription_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription__Subscription(tc_gen_Subscription_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::Subscription *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription_Subscription_2(void * a0, tc_gen_Subscription_handle *out) {
  /* 无法映射：termchart::widget::Subscription::Subscription */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Subscription_operator_(tc_gen_Subscription_handle self, void * a0) {
  /* 无法映射：termchart::widget::Subscription::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Subscription_Subscription_3(void * a0, tc_gen_Subscription_handle *out) {
  /* 无法映射：termchart::widget::Subscription::Subscription */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Subscription_operator__2(tc_gen_Subscription_handle self, void * a0) {
  /* 无法映射：termchart::widget::Subscription::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Subscription_valid(tc_gen_Subscription_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Subscription *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription_id(tc_gen_Subscription_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Subscription *>(self)->id();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription_release(tc_gen_Subscription_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Subscription *>(self)->release();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Subscription_swap(tc_gen_Subscription_handle self, void * a0) {
  /* 无法映射：termchart::widget::Subscription::swap */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ListenerBook_ListenerBook(tc_gen_ListenerBook_handle *out) {
  try {
    auto *p = new termchart::widget::ListenerBook();
    *out = reinterpret_cast<tc_gen_ListenerBook_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ListenerBook__ListenerBook(tc_gen_ListenerBook_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::ListenerBook *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ListenerBook_ListenerBook_2(void * a0, tc_gen_ListenerBook_handle *out) {
  /* 无法映射：termchart::widget::ListenerBook::ListenerBook */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ListenerBook_operator_(tc_gen_ListenerBook_handle self, void * a0) {
  /* 无法映射：termchart::widget::ListenerBook::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ListenerBook_add(tc_gen_ListenerBook_handle self, void * a0) {
  /* 无法映射：termchart::widget::ListenerBook::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ListenerBook_remove(tc_gen_ListenerBook_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::ListenerBook *>(self)->remove(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ListenerBook_size(tc_gen_ListenerBook_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ListenerBook *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ListenerBook_notify(tc_gen_ListenerBook_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::ListenerBook::notify */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_Observable_T_(tc_gen_Observable_handle *out) {
  /* 无法映射：termchart::widget::Observable::Observable<T> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_Observable_T__2(void * a0, tc_gen_Observable_handle *out) {
  /* 无法映射：termchart::widget::Observable::Observable<T> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_Observable_T__3(void * a0, tc_gen_Observable_handle *out) {
  /* 无法映射：termchart::widget::Observable::Observable<T> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_operator_(tc_gen_Observable_handle self, void * a0) {
  /* 无法映射：termchart::widget::Observable::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_Observable_T__4(void * a0, tc_gen_Observable_handle *out) {
  /* 无法映射：termchart::widget::Observable::Observable<T> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_operator__2(tc_gen_Observable_handle self, void * a0) {
  /* 无法映射：termchart::widget::Observable::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_subscribe(tc_gen_Observable_handle self, void * a0) {
  /* 无法映射：termchart::widget::Observable::subscribe */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_set(tc_gen_Observable_handle self, void * a0) {
  /* 无法映射：termchart::widget::Observable::set */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_get(tc_gen_Observable_handle self) {
  /* 无法映射：termchart::widget::Observable::get */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Observable_listener_count(tc_gen_Observable_handle self) {
  /* 无法映射：termchart::widget::Observable::listener_count */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Worker_Worker(tc_gen_Worker_handle *out) {
  try {
    auto *p = new termchart::app::Worker();
    *out = reinterpret_cast<tc_gen_Worker_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker__Worker(tc_gen_Worker_handle self) {
  try {
    delete reinterpret_cast<termchart::app::Worker *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_Worker_2(void * a0, tc_gen_Worker_handle *out) {
  /* 无法映射：termchart::app::Worker::Worker */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Worker_operator_(tc_gen_Worker_handle self, void * a0) {
  /* 无法映射：termchart::app::Worker::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Worker_start(tc_gen_Worker_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::app::Worker::start */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Worker_cancel(tc_gen_Worker_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->cancel();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_cancelled(tc_gen_Worker_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->cancelled();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_state(tc_gen_Worker_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->state();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_state_observable(tc_gen_Worker_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->state_observable();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_progress_observable(tc_gen_Worker_handle self) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->progress_observable();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_report_progress(tc_gen_Worker_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::app::Worker *>(self)->report_progress(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Worker_sync(tc_gen_Worker_handle self, void * a0) {
  /* 无法映射：termchart::app::Worker::sync */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartCandidate_final_clip_count(tc_gen_ChartCandidate_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::ChartCandidate *>(self)->final_clip_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartCandidate_viable(tc_gen_ChartCandidate_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::ChartCandidate *>(self)->viable();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartCandidate_total_score(tc_gen_ChartCandidate_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::ChartCandidate *>(self)->total_score();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RobustDomain_usable(tc_gen_RobustDomain_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::RobustDomain *>(self)->usable();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RobustDomain_active(tc_gen_RobustDomain_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::RobustDomain *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RobustDomain_abandoned(tc_gen_RobustDomain_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::RobustDomain *>(self)->abandoned();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RobustDomain_extreme(tc_gen_RobustDomain_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::RobustDomain *>(self)->extreme();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_robust_y_domain(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::autoviz::robust_y_domain(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_merge_domains(void * a0, void * a1) {
  /* 无法映射：termchart::autoviz::::merge_domains */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DatasetFeatures_profile(tc_gen_DatasetFeatures_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->profile(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_column_count(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->column_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_has_time(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->has_time();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_has_geo(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->has_geo();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_has_category(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->has_category();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_has_numeric(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->has_numeric();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DatasetFeatures_has_text(tc_gen_DatasetFeatures_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::DatasetFeatures *>(self)->has_text();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_detect_features(void * a0, void * a1) {
  /* 无法映射：termchart::autoviz::::detect_features */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_latitude_name(void * a0) {
  /* 无法映射：termchart::autoviz::::is_latitude_name */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_longitude_name(void * a0) {
  /* 无法映射：termchart::autoviz::::is_longitude_name */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AutoVizResult_chosen(tc_gen_AutoVizResult_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::AutoVizResult *>(self)->chosen();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AutoVizResult_build_chosen(tc_gen_AutoVizResult_handle self) {
  try {
    (void)reinterpret_cast<termchart::autoviz::AutoVizResult *>(self)->build_chosen();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_auto_visualize(void * a0, void * a1) {
  /* 无法映射：termchart::autoviz::::auto_visualize */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_auto_visualize_jsonl(void * a0, void * a1) {
  /* 无法映射：termchart::autoviz::::auto_visualize_jsonl */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_route(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::autoviz::::route */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_analytic_score(void * a0) {
  /* 无法映射：termchart::autoviz::::analytic_score */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_raster_confirm(void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::autoviz::::raster_confirm */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_raster_stats(void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::autoviz::::raster_stats */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_semantic_check(void * a0) {
  /* 无法映射：termchart::autoviz::::semantic_check */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_timestamp(void * a0) {
  /* 无法映射：termchart::autoviz::::parse_timestamp */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_nice_bucket_seconds(double a0, double a1, uint64_t a2) {
  try {
    (void)termchart::autoviz::nice_bucket_seconds(static_cast<double>(a0), static_cast<double>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_format_timestamp_short(double a0, double a1, double a2) {
  try {
    (void)termchart::autoviz::format_timestamp_short(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_format_span_human(double a0) {
  try {
    (void)termchart::autoviz::format_span_human(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend__SnapshotBackend(tc_gen_SnapshotBackend_handle self) {
  try {
    delete reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend_set_options(tc_gen_SnapshotBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::SnapshotBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SnapshotBackend_options(tc_gen_SnapshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend_render(tc_gen_SnapshotBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::SnapshotBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SnapshotBackend_begin(tc_gen_SnapshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend_end(tc_gen_SnapshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend_bytes(tc_gen_SnapshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SnapshotBackend_str(tc_gen_SnapshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::SnapshotBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_snapshot(void * a0, void * a1) {
  /* 无法映射：termchart::backend::snapshot::::render_snapshot */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AnsiBackend_render(tc_gen_AnsiBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::AnsiBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HtmlPreBackend_render(tc_gen_HtmlPreBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::HtmlPreBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonBackend_render(tc_gen_JsonBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::JsonBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PngScreenshotBackend_set_cell_size(tc_gen_PngScreenshotBackend_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::PngScreenshotBackend *>(self)->set_cell_size(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PngScreenshotBackend_cell_width(tc_gen_PngScreenshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::PngScreenshotBackend *>(self)->cell_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PngScreenshotBackend_cell_height(tc_gen_PngScreenshotBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::snapshot::PngScreenshotBackend *>(self)->cell_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PngScreenshotBackend_render(tc_gen_PngScreenshotBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::PngScreenshotBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_png_screenshot(void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::backend::snapshot::::render_png_screenshot */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TextBackend_render(tc_gen_TextBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::snapshot::TextBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Span_Span(tc_gen_Span_handle *out) {
  try {
    auto *p = new termchart::document::Span();
    *out = reinterpret_cast<tc_gen_Span_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Span_Span_2(void * a0, void * a1, tc_gen_Span_handle *out) {
  /* 无法映射：termchart::document::Span::Span */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TableModel_set_header(tc_gen_TableModel_handle self, void * a0) {
  /* 无法映射：termchart::document::TableModel::set_header */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TableModel_add_row(tc_gen_TableModel_handle self, void * a0) {
  /* 无法映射：termchart::document::TableModel::add_row */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TableModel_header(tc_gen_TableModel_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::TableModel *>(self)->header();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TableModel_rows(tc_gen_TableModel_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::TableModel *>(self)->rows();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TableModel_row_count(tc_gen_TableModel_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::TableModel *>(self)->row_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TableModel_column_count(tc_gen_TableModel_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::TableModel *>(self)->column_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TableModel_empty(tc_gen_TableModel_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::TableModel *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_Block(tc_gen_Block_handle *out) {
  try {
    auto *p = new termchart::document::Block();
    *out = reinterpret_cast<tc_gen_Block_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_paragraph(tc_gen_Block_handle self, void * a0) {
  /* 无法映射：termchart::document::Block::paragraph */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Block_heading(tc_gen_Block_handle self, void * a0, int32_t a1) {
  /* 无法映射：termchart::document::Block::heading */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Block_code(tc_gen_Block_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::document::Block::code */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Block_table(tc_gen_Block_handle self, void * a0) {
  /* 无法映射：termchart::document::Block::table */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Block_chart(tc_gen_Block_handle self, void * a0) {
  /* 无法映射：termchart::document::Block::chart */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Block_kind(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_spans(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->spans();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_text(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->text();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_language(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->language();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_level(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->level();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_table_2(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->table();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Block_scene(tc_gen_Block_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Block *>(self)->scene();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Document_add_block(tc_gen_Document_handle self, void * a0) {
  /* 无法映射：termchart::document::Document::add_block */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Document_blocks(tc_gen_Document_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Document *>(self)->blocks();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Document_size(tc_gen_Document_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Document *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Document_empty(tc_gen_Document_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Document *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Document_kind_of(tc_gen_Document_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::document::Document *>(self)->kind_of(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Document_to_plain_text(tc_gen_Document_handle self) {
  try {
    (void)reinterpret_cast<termchart::document::Document *>(self)->to_plain_text();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend__StructuredBackend(tc_gen_StructuredBackend_handle self) {
  try {
    delete reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend_set_options(tc_gen_StructuredBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::structured::StructuredBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StructuredBackend_options(tc_gen_StructuredBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend_render(tc_gen_StructuredBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::structured::StructuredBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StructuredBackend_begin(tc_gen_StructuredBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend_end(tc_gen_StructuredBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend_bytes(tc_gen_StructuredBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StructuredBackend_str(tc_gen_StructuredBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::structured::StructuredBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_structured(void * a0, void * a1) {
  /* 无法映射：termchart::backend::structured::::render_structured */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HtmlBackend_render(tc_gen_HtmlBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::structured::HtmlBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MarkdownBackend_render(tc_gen_MarkdownBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::structured::MarkdownBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EpsBackend_set_options(tc_gen_EpsBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::EpsBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EpsBackend_options(tc_gen_EpsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::EpsBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EpsBackend_begin(tc_gen_EpsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::EpsBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EpsBackend_end(tc_gen_EpsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::EpsBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EpsBackend_bytes(tc_gen_EpsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::EpsBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EpsBackend_str(tc_gen_EpsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::EpsBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EpsBackend_render(tc_gen_EpsBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::EpsBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_eps(void * a0, void * a1) {
  /* 无法映射：termchart::backend::vector::::render_eps */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LatexBackend_set_options(tc_gen_LatexBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::LatexBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LatexBackend_options(tc_gen_LatexBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::LatexBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LatexBackend_begin(tc_gen_LatexBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::LatexBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LatexBackend_end(tc_gen_LatexBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::LatexBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LatexBackend_bytes(tc_gen_LatexBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::LatexBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LatexBackend_str(tc_gen_LatexBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::LatexBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LatexBackend_render(tc_gen_LatexBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::LatexBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_latex(void * a0, void * a1) {
  /* 无法映射：termchart::backend::vector::::render_latex */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PdfBackend_set_options(tc_gen_PdfBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::PdfBackend::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PdfBackend_options(tc_gen_PdfBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::PdfBackend *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PdfBackend_begin(tc_gen_PdfBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::PdfBackend *>(self)->begin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PdfBackend_end(tc_gen_PdfBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::PdfBackend *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PdfBackend_bytes(tc_gen_PdfBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::PdfBackend *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PdfBackend_str(tc_gen_PdfBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::backend::vector::PdfBackend *>(self)->str();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PdfBackend_render(tc_gen_PdfBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::PdfBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_pdf(void * a0, void * a1) {
  /* 无法映射：termchart::backend::vector::::render_pdf */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SvgBackend_render(tc_gen_SvgBackend_handle self, void * a0) {
  /* 无法映射：termchart::backend::vector::SvgBackend::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_xml_escape(void * a0) {
  /* 无法映射：termchart::backend::vector::::xml_escape */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_rgb_hex(void * a0) {
  /* 无法映射：termchart::backend::vector::::rgb_hex */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_svg_color(void * a0) {
  /* 无法映射：termchart::backend::vector::::svg_color */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_num(double a0) {
  try {
    (void)termchart::backend::vector::num(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_ClipRegion(tc_gen_ClipRegion_handle *out) {
  try {
    auto *p = new termchart::canvas::ClipRegion();
    *out = reinterpret_cast<tc_gen_ClipRegion_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_rect(tc_gen_ClipRegion_handle self, void * a0) {
  /* 无法映射：termchart::canvas::ClipRegion::rect */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClipRegion_polygon(tc_gen_ClipRegion_handle self, void * a0) {
  /* 无法映射：termchart::canvas::ClipRegion::polygon */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClipRegion_unconstrained(tc_gen_ClipRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::ClipRegion *>(self)->unconstrained();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_is_rect(tc_gen_ClipRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::ClipRegion *>(self)->is_rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_contains(tc_gen_ClipRegion_handle self, void * a0) {
  /* 无法映射：termchart::canvas::ClipRegion::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClipRegion_rect_bounds(tc_gen_ClipRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::ClipRegion *>(self)->rect_bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_supports_polygon_clip(tc_gen_ClipRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::ClipRegion *>(self)->supports_polygon_clip();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ClipRegion_clip_polygon(tc_gen_ClipRegion_handle self, void * a0) {
  /* 无法映射：termchart::canvas::ClipRegion::clip_polygon */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ClipRegion_clip_segment(tc_gen_ClipRegion_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::canvas::ClipRegion::clip_segment */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_scanline_spans(void * a0) {
  /* 无法映射：termchart::canvas::::scanline_spans */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fill_polygon(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::canvas::::fill_polygon */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Layer_Layer(tc_gen_Layer_handle *out) {
  try {
    auto *p = new termchart::canvas::Layer();
    *out = reinterpret_cast<tc_gen_Layer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_Layer_2(uint32_t a0, uint32_t a1, tc_gen_Layer_handle *out) {
  try {
    auto *p = new termchart::canvas::Layer(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    *out = reinterpret_cast<tc_gen_Layer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_resize(tc_gen_Layer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_clear(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_width(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_height(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_canvas(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->canvas();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_canvas_2(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->canvas();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_at(tc_gen_Layer_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_to_buffer(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->to_buffer();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_composite_to(tc_gen_Layer_handle self, void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::canvas::Layer::composite_to */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Layer_mark_clean(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->mark_clean();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Layer_dirty_bounds(tc_gen_Layer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Layer *>(self)->dirty_bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_move_to(tc_gen_Path_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Path::move_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_line_to(tc_gen_Path_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Path::line_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_quadratic_to(tc_gen_Path_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::canvas::Path::quadratic_to */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_cubic_to(tc_gen_Path_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::canvas::Path::cubic_to */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_close(tc_gen_Path_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_add_rect(tc_gen_Path_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Path::add_rect */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_add_circle(tc_gen_Path_handle self, void * a0, double a1) {
  /* 无法映射：termchart::canvas::Path::add_circle */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_add_polyline(tc_gen_Path_handle self, void * a0, uint8_t a1) {
  /* 无法映射：termchart::canvas::Path::add_polyline */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_empty(tc_gen_Path_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_command_count(tc_gen_Path_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->command_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_commands(tc_gen_Path_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->commands();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_flatten(tc_gen_Path_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->flatten(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_bounds(tc_gen_Path_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Path *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Path_stroke(tc_gen_Path_handle self, void * a0, uint32_t a1, void * a2, double a3) {
  /* 无法映射：termchart::canvas::Path::stroke */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Path_fill(tc_gen_Path_handle self, void * a0, void * a1, double a2) {
  /* 无法映射：termchart::canvas::Path::fill */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_line_points(void * a0, void * a1) {
  /* 无法映射：termchart::canvas::::line_points */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_rect_outline_points(void * a0) {
  /* 无法映射：termchart::canvas::::rect_outline_points */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_circle_points(void * a0, double a1) {
  /* 无法映射：termchart::canvas::::circle_points */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_arc_points(void * a0, double a1, double a2, double a3) {
  /* 无法映射：termchart::canvas::::arc_points */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_scene(void * a0, void * a1) {
  /* 无法映射：termchart::canvas::::render_scene */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_Transform(tc_gen_Transform_handle *out) {
  try {
    auto *p = new termchart::canvas::Transform();
    *out = reinterpret_cast<tc_gen_Transform_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_translation(tc_gen_Transform_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->translation(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_scaling(tc_gen_Transform_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->scaling(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_rotation(tc_gen_Transform_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->rotation(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_shearing(tc_gen_Transform_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->shearing(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_rotation_around(tc_gen_Transform_handle self, void * a0, double a1) {
  /* 无法映射：termchart::canvas::Transform::rotation_around */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_aspect_correction(tc_gen_Transform_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->aspect_correction(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_then(tc_gen_Transform_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Transform::then */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_determinant(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->determinant();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_invertible(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->invertible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_inverse(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->inverse();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_apply(tc_gen_Transform_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Transform::apply */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_apply_bounds(tc_gen_Transform_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Transform::apply_bounds */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_apply_all(tc_gen_Transform_handle self, void * a0) {
  /* 无法映射：termchart::canvas::Transform::apply_all */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Transform_m00(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m00();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_m01(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m01();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_m02(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m02();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_m10(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m10();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_m11(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m11();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_m12(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->m12();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Transform_is_identity(tc_gen_Transform_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::Transform *>(self)->is_identity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_UnitOps_operator_(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator+ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator__2(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator- */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator__3(tc_gen_UnitOps_handle self) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator- */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator__4(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator* */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator__5(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator/ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator__(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator+= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator___2(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator-= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_operator___3(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::operator*= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_dot(tc_gen_UnitOps_handle self, void * a0) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::dot */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_length(tc_gen_UnitOps_handle self) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::length */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_UnitOps_normalized(tc_gen_UnitOps_handle self) {
  /* 无法映射：termchart::math::vec::detail::UnitOps::normalized */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_Unit_Dim__Scalar_(tc_gen_Unit_handle *out) {
  /* 无法映射：termchart::math::vec::Unit::Unit<Dim, Scalar> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator__(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator___2(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_size(tc_gen_Unit_handle self) {
  /* 无法映射：termchart::math::vec::Unit::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_Unit_2__type_parameter_0_0_(tc_gen_Unit_handle *out) {
  /* 无法映射：termchart::math::vec::Unit::Unit<2, type-parameter-0-0> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_Unit_2__type_parameter_0_0__2(void * a0, void * a1, tc_gen_Unit_handle *out) {
  /* 无法映射：termchart::math::vec::Unit::Unit<2, type-parameter-0-0> */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator___3(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator___4(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_size_2(tc_gen_Unit_handle self) {
  /* 无法映射：termchart::math::vec::Unit::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_Unit_3__type_parameter_0_0_(tc_gen_Unit_handle *out) {
  /* 无法映射：termchart::math::vec::Unit::Unit<3, type-parameter-0-0> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_Unit_3__type_parameter_0_0__2(void * a0, void * a1, void * a2, tc_gen_Unit_handle *out) {
  /* 无法映射：termchart::math::vec::Unit::Unit<3, type-parameter-0-0> */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator___5(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_operator___6(tc_gen_Unit_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::vec::Unit::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Unit_size_3(tc_gen_Unit_handle self) {
  /* 无法映射：termchart::math::vec::Unit::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat4_Mat4(tc_gen_Mat4_handle *out) {
  try {
    auto *p = new termchart::math::spatial3d::Mat4();
    *out = reinterpret_cast<tc_gen_Mat4_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_identity(tc_gen_Mat4_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->identity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_at(tc_gen_Mat4_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->at(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_at_2(tc_gen_Mat4_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->at(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_transform(tc_gen_Mat4_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial3d::Mat4::transform */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat4_transform_vec4(tc_gen_Mat4_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial3d::Mat4::transform_vec4 */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat4_clip_w(tc_gen_Mat4_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial3d::Mat4::clip_w */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat4_translate(tc_gen_Mat4_handle self, double a0, double a1, double a2) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->translate(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_scale(tc_gen_Mat4_handle self, double a0, double a1, double a2) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->scale(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_rotate_axis(tc_gen_Mat4_handle self, void * a0, double a1) {
  /* 无法映射：termchart::math::spatial3d::Mat4::rotate_axis */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat4_perspective_mutable(tc_gen_Mat4_handle self, double a0, double a1, double a2, double a3) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->perspective_mutable(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_ortho(tc_gen_Mat4_handle self, double a0, double a1, double a2, double a3, double a4, double a5) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Mat4 *>(self)->ortho(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3), static_cast<double>(a4), static_cast<double>(a5));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat4_look_at(tc_gen_Mat4_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::math::spatial3d::Mat4::look_at */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__12(void * a0, void * a1) {
  /* 无法映射：termchart::math::spatial3d::::operator* */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_translate(double a0, double a1, double a2) {
  try {
    (void)termchart::math::spatial3d::translate(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_scale(double a0, double a1, double a2) {
  try {
    (void)termchart::math::spatial3d::scale(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_x(double a0) {
  try {
    (void)termchart::math::spatial3d::rotate_x(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_y(double a0) {
  try {
    (void)termchart::math::spatial3d::rotate_y(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_z(double a0) {
  try {
    (void)termchart::math::spatial3d::rotate_z(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_perspective(double a0, double a1, double a2, double a3) {
  try {
    (void)termchart::math::spatial3d::perspective(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_look_at(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::math::spatial3d::::look_at */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Camera_invalidate(tc_gen_Camera_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Camera *>(self)->invalidate();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Camera_orbit(tc_gen_Camera_handle self, double a0, double a1, double a2) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Camera *>(self)->orbit(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Camera_look_at(tc_gen_Camera_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::math::spatial3d::Camera::look_at */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Camera_basis(tc_gen_Camera_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::spatial3d::Camera *>(self)->basis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Camera_project(tc_gen_Camera_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::math::spatial3d::Camera::project */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Camera_project_batch(tc_gen_Camera_handle self, void * a0, uint64_t a1, double a2, double a3, void * a4) {
  /* 无法映射：termchart::math::spatial3d::Camera::project_batch */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_should_materialize(uint64_t a0, double a1) {
  try {
    (void)termchart::math::should_materialize(static_cast<uint64_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StridedSpan_StridedSpan_T__Rank_(tc_gen_StridedSpan_handle *out) {
  /* 无法映射：termchart::math::StridedSpan::StridedSpan<T, Rank> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_StridedSpan_T__Rank__2(void * a0, void * a1, void * a2, tc_gen_StridedSpan_handle *out) {
  /* 无法映射：termchart::math::StridedSpan::StridedSpan<T, Rank> */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_contiguous_view(tc_gen_StridedSpan_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::math::StridedSpan::contiguous_view */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_from_span(tc_gen_StridedSpan_handle self, void * a0) {
  /* 无法映射：termchart::math::StridedSpan::from_span */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_data(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::data */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_shape(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::shape */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_strides(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::strides */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_shape_2(tc_gen_StridedSpan_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::StridedSpan::shape */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_stride(tc_gen_StridedSpan_handle self, uint64_t a0) {
  /* 无法映射：termchart::math::StridedSpan::stride */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_size(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_bytes(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::bytes */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_empty(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::empty */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_contiguous(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::contiguous */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_unit_innermost(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::unit_innermost */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_broadcast(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::broadcast */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_as_span(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::as_span */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StridedSpan_materialize(tc_gen_StridedSpan_handle self) {
  /* 无法映射：termchart::math::StridedSpan::materialize */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Notes_set(tc_gen_Notes_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::spatial3d::Notes::set */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Notes_has(tc_gen_Notes_handle self, void * a0) {
  /* 无法映射：termchart::chart::spatial3d::Notes::has */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Notes_get(tc_gen_Notes_handle self, void * a0) {
  /* 无法映射：termchart::chart::spatial3d::Notes::get */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Notes_empty(tc_gen_Notes_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::spatial3d::Notes *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Notes_size(tc_gen_Notes_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::spatial3d::Notes *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartOutput_empty(tc_gen_ChartOutput_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::spatial3d::ChartOutput *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_add_note(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::spatial3d::::add_note */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_valid_coord(double a0) {
  try {
    (void)termchart::chart::spatial3d::valid_coord(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_valid(void * a0) {
  /* 无法映射：termchart::chart::spatial3d::::valid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_rejected(const char * a0) {
  try {
    (void)termchart::chart::spatial3d::rejected(reinterpret_cast<const char *>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_shade(double a0) {
  try {
    (void)termchart::chart::spatial3d::shade(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_make_camera(double a0, double a1, double a2, double a3, double a4, void * a5, double a6) {
  /* 无法映射：termchart::chart::spatial3d::::make_camera */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_IProjector__IProjector(tc_gen_IProjector_handle self) {
  try {
    delete reinterpret_cast<termchart::chart::spatial3d::IProjector *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IProjector_project(tc_gen_IProjector_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::chart::spatial3d::IProjector::project */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Projector3D_Projector3D(void * a0, tc_gen_Projector3D_handle *out) {
  /* 无法映射：termchart::chart::spatial3d::Projector3D::Projector3D */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Projector3D_project(tc_gen_Projector3D_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::chart::spatial3d::Projector3D::project */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bounding(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::chart::spatial3d::::bounding */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_scatter3d(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::spatial3d::::scatter3d */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scatter_operator__(tc_gen_Scatter_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::spatial3d::Scatter::operator() */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_surface3d(void * a0, double a1, double a2, double a3, double a4, void * a5, void * a6) {
  /* 无法映射：termchart::chart::spatial3d::::surface3d */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Surface_operator__(tc_gen_Surface_handle self, void * a0, double a1, double a2, double a3, double a4, void * a5, void * a6) {
  /* 无法映射：termchart::chart::spatial3d::Surface::operator() */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat5_Mat5(tc_gen_Mat5_handle *out) {
  try {
    auto *p = new termchart::math::spatial4d::Mat5();
    *out = reinterpret_cast<tc_gen_Mat5_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat5_identity(tc_gen_Mat5_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::spatial4d::Mat5 *>(self)->identity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat5_at(tc_gen_Mat5_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::math::spatial4d::Mat5 *>(self)->at(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat5_at_2(tc_gen_Mat5_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::math::spatial4d::Mat5 *>(self)->at(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Mat5_transform(tc_gen_Mat5_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial4d::Mat5::transform */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Mat5_clip_h(tc_gen_Mat5_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial4d::Mat5::clip_h */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__13(void * a0, void * a1) {
  /* 无法映射：termchart::math::spatial4d::::operator* */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_translate_2(double a0, double a1, double a2, double a3) {
  try {
    (void)termchart::math::spatial4d::translate(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_scale_2(double a0, double a1, double a2, double a3) {
  try {
    (void)termchart::math::spatial4d::scale(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_plane(int32_t a0, int32_t a1, double a2) {
  try {
    (void)termchart::math::spatial4d::rotate_plane(static_cast<int32_t>(a0), static_cast<int32_t>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_xy(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_xy(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_xz(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_xz(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_xw(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_xw(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_yz(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_yz(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_yw(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_yw(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rotate_zw(double a0) {
  try {
    (void)termchart::math::spatial4d::rotate_zw(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Camera4_project(tc_gen_Camera4_handle self, void * a0) {
  /* 无法映射：termchart::math::spatial4d::Camera4::project */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_focal_from_fov_deg(double a0) {
  try {
    (void)termchart::math::spatial4d::focal_from_fov_deg(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Projector4D_Projector4D(void * a0, void * a1, void * a2, tc_gen_Projector4D_handle *out) {
  /* 无法映射：termchart::chart::spatial4d::Projector4D::Projector4D */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Projector4D_project(tc_gen_Projector4D_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::chart::spatial4d::Projector4D::project */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Projector4D_project_2(tc_gen_Projector4D_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::chart::spatial4d::Projector4D::project */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_wire4d(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::spatial4d::::wire4d */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AreaChart_set_values(tc_gen_AreaChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::AreaChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AreaChart_set_baseline(tc_gen_AreaChart_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::AreaChart *>(self)->set_baseline(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AreaChart_set_fill_char(tc_gen_AreaChart_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::AreaChart *>(self)->set_fill_char(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AreaChart_set_show_legend(tc_gen_AreaChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::AreaChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AreaChart_to_scene(tc_gen_AreaChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::AreaChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AreaChart_last_area(tc_gen_AreaChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AreaChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BarChart_set_values(tc_gen_BarChart_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::BarChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BarChart_set_show_legend(tc_gen_BarChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::BarChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BarChart_set_y_domain(tc_gen_BarChart_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::chart::BarChart *>(self)->set_y_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BarChart_has_y_domain(tc_gen_BarChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BarChart *>(self)->has_y_domain();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BarChart_to_scene(tc_gen_BarChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::BarChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BarChart_animation_groups(tc_gen_BarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BarChart::animation_groups */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BarChart_last_area(tc_gen_BarChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BarChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxPlotChart_set_options(tc_gen_BoxPlotChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BoxPlotChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxPlotChart_set_data(tc_gen_BoxPlotChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BoxPlotChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxPlotChart_set_labels(tc_gen_BoxPlotChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BoxPlotChart::set_labels */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxPlotChart_labels(tc_gen_BoxPlotChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BoxPlotChart *>(self)->labels();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxPlotChart_to_scene(tc_gen_BoxPlotChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::BoxPlotChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxPlotChart_last_area(tc_gen_BoxPlotChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BoxPlotChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BubbleChart_set_options(tc_gen_BubbleChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BubbleChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BubbleChart_set_data(tc_gen_BubbleChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BubbleChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BubbleChart_to_scene(tc_gen_BubbleChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::BubbleChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BubbleChart_last_area(tc_gen_BubbleChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BubbleChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BulletChart_set_rows(tc_gen_BulletChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BulletChart::set_rows */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BulletChart_set_options(tc_gen_BulletChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BulletChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BulletChart_options(tc_gen_BulletChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BulletChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BulletChart_to_scene(tc_gen_BulletChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::BulletChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BulletChart_last_area(tc_gen_BulletChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BulletChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CandlestickChart_set_options(tc_gen_CandlestickChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::CandlestickChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CandlestickChart_set_data(tc_gen_CandlestickChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::CandlestickChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CandlestickChart_to_scene(tc_gen_CandlestickChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::CandlestickChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CandlestickChart_last_area(tc_gen_CandlestickChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::CandlestickChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ContourChart_set_options(tc_gen_ContourChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ContourChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ContourChart_set_field(tc_gen_ContourChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ContourChart::set_field */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ContourChart_to_scene(tc_gen_ContourChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ContourChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ContourChart_last_area(tc_gen_ContourChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ContourChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DumbbellChart_set_rows(tc_gen_DumbbellChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::DumbbellChart::set_rows */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DumbbellChart_set_options(tc_gen_DumbbellChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::DumbbellChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DumbbellChart_options(tc_gen_DumbbellChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DumbbellChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DumbbellChart_to_scene(tc_gen_DumbbellChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DumbbellChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DumbbellChart_last_area(tc_gen_DumbbellChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DumbbellChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ErrorBarChart_set_options(tc_gen_ErrorBarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ErrorBarChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ErrorBarChart_set_data(tc_gen_ErrorBarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ErrorBarChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ErrorBarChart_to_scene(tc_gen_ErrorBarChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ErrorBarChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ErrorBarChart_last_area(tc_gen_ErrorBarChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ErrorBarChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GanttChart_set_options(tc_gen_GanttChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::GanttChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GanttChart_set_data(tc_gen_GanttChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::GanttChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GanttChart_to_scene(tc_gen_GanttChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::GanttChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GanttChart_last_area(tc_gen_GanttChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::GanttChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeatmapChart_set_values(tc_gen_HeatmapChart_handle self, void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::chart::HeatmapChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HeatmapChart_set_cell_size(tc_gen_HeatmapChart_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::HeatmapChart *>(self)->set_cell_size(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeatmapChart_set_show_legend(tc_gen_HeatmapChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::HeatmapChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HeatmapChart_to_scene(tc_gen_HeatmapChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::HeatmapChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HeatmapChart_last_area(tc_gen_HeatmapChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HeatmapChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_set_values(tc_gen_HistChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::HistChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HistChart_set_bins(tc_gen_HistChart_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->set_bins(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_set_show_legend(tc_gen_HistChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_to_scene(tc_gen_HistChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::HistChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HistChart_last_area(tc_gen_HistChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_bin_count(tc_gen_HistChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->bin_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_bin_edges(tc_gen_HistChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->bin_edges();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HistChart_bin_counts(tc_gen_HistChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HistChart *>(self)->bin_counts();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_add_series(tc_gen_LineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::LineChart::add_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_set_series(tc_gen_LineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::LineChart::set_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_series(tc_gen_LineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->series();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_auto_domain(tc_gen_LineChart_handle self, uint8_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->set_auto_domain(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_y_domain(tc_gen_LineChart_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->set_y_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_has_y_domain(tc_gen_LineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->has_y_domain();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_show_legend(tc_gen_LineChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_emphasize_zero(tc_gen_LineChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->set_emphasize_zero(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_shade_negative(tc_gen_LineChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->set_shade_negative(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_set_x_tick_formatter(tc_gen_LineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::LineChart::set_x_tick_formatter */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_set_x_ticks(tc_gen_LineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::LineChart::set_x_ticks */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_has_x_ticks(tc_gen_LineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->has_x_ticks();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_x_ticks(tc_gen_LineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->x_ticks();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineChart_to_scene(tc_gen_LineChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::LineChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_animation_groups(tc_gen_LineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::LineChart::animation_groups */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineChart_last_area(tc_gen_LineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::LineChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MosaicChart_set_counts(tc_gen_MosaicChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::MosaicChart::set_counts */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MosaicChart_set_options(tc_gen_MosaicChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::MosaicChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MosaicChart_options(tc_gen_MosaicChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::MosaicChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MosaicChart_to_scene(tc_gen_MosaicChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::MosaicChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MosaicChart_last_area(tc_gen_MosaicChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::MosaicChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParallelChart_set_axes(tc_gen_ParallelChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::ParallelChart::set_axes */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ParallelChart_set_options(tc_gen_ParallelChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ParallelChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ParallelChart_options(tc_gen_ParallelChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ParallelChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParallelChart_to_scene(tc_gen_ParallelChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ParallelChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ParallelChart_last_area(tc_gen_ParallelChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ParallelChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QQChart_set_sample(tc_gen_QQChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::QQChart::set_sample */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_QQChart_set_options(tc_gen_QQChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::QQChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_QQChart_options(tc_gen_QQChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::QQChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QQChart_to_scene(tc_gen_QQChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::QQChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_QQChart_last_area(tc_gen_QQChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::QQChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RidgelineChart_set_groups(tc_gen_RidgelineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RidgelineChart::set_groups */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RidgelineChart_set_options(tc_gen_RidgelineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RidgelineChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RidgelineChart_options(tc_gen_RidgelineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RidgelineChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RidgelineChart_to_scene(tc_gen_RidgelineChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RidgelineChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RidgelineChart_last_area(tc_gen_RidgelineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RidgelineChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScatterChart_add_series(tc_gen_ScatterChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ScatterChart::add_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScatterChart_add_bubble_series(tc_gen_ScatterChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::ScatterChart::add_bubble_series */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScatterChart_set_series(tc_gen_ScatterChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ScatterChart::set_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScatterChart_series(tc_gen_ScatterChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ScatterChart *>(self)->series();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScatterChart_set_auto_domain(tc_gen_ScatterChart_handle self, uint8_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::chart::ScatterChart *>(self)->set_auto_domain(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScatterChart_set_show_legend(tc_gen_ScatterChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::ScatterChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScatterChart_to_scene(tc_gen_ScatterChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ScatterChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScatterChart_last_area(tc_gen_ScatterChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ScatterChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SparklineChart_set_values(tc_gen_SparklineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::SparklineChart::set_values */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SparklineChart_set_options(tc_gen_SparklineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::SparklineChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SparklineChart_options(tc_gen_SparklineChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SparklineChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SparklineChart_to_scene(tc_gen_SparklineChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::SparklineChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StepChart_set_values(tc_gen_StepChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::StepChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StepChart_set_where(tc_gen_StepChart_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::StepChart *>(self)->set_where(static_cast<termchart::chart::StepChart::Where>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StepChart_set_show_legend(tc_gen_StepChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::StepChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StepChart_to_scene(tc_gen_StepChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::StepChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StepChart_last_area(tc_gen_StepChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::StepChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StreamgraphChart_add_series(tc_gen_StreamgraphChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::StreamgraphChart::add_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamgraphChart_set_series(tc_gen_StreamgraphChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::StreamgraphChart::set_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamgraphChart_series(tc_gen_StreamgraphChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::StreamgraphChart *>(self)->series();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StreamgraphChart_set_options(tc_gen_StreamgraphChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::StreamgraphChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamgraphChart_options(tc_gen_StreamgraphChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::StreamgraphChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StreamgraphChart_to_scene(tc_gen_StreamgraphChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::StreamgraphChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamgraphChart_last_area(tc_gen_StreamgraphChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::StreamgraphChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ViolinChart_set_options(tc_gen_ViolinChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ViolinChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ViolinChart_set_data(tc_gen_ViolinChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ViolinChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ViolinChart_to_scene(tc_gen_ViolinChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ViolinChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ViolinChart_last_area(tc_gen_ViolinChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ViolinChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WaterfallChart_set_options(tc_gen_WaterfallChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::WaterfallChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_WaterfallChart_set_data(tc_gen_WaterfallChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::WaterfallChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_WaterfallChart_to_scene(tc_gen_WaterfallChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::WaterfallChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_WaterfallChart_last_area(tc_gen_WaterfallChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::WaterfallChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WaterfallChart_cumulative(tc_gen_WaterfallChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::WaterfallChart *>(self)->cumulative();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_Dataset(tc_gen_Dataset_handle *out) {
  try {
    auto *p = new termchart::chart::Dataset();
    *out = reinterpret_cast<tc_gen_Dataset_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_add(tc_gen_Dataset_handle self, void * a0) {
  /* 无法映射：termchart::chart::Dataset::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dataset_add_2(tc_gen_Dataset_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::Dataset::add */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dataset_add_3(tc_gen_Dataset_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::Dataset::add */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dataset_empty(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_size(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_point_count(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->point_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_series(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->series();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_series_2(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->series();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_set_x_label(tc_gen_Dataset_handle self, void * a0) {
  /* 无法映射：termchart::chart::Dataset::set_x_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dataset_set_y_label(tc_gen_Dataset_handle self, void * a0) {
  /* 无法映射：termchart::chart::Dataset::set_y_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dataset_x_label(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->x_label();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_y_label(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->y_label();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_bounds(tc_gen_Dataset_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->bounds(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dataset_clear(tc_gen_Dataset_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Dataset *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DepthChart_set_book(tc_gen_DepthChart_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::DepthChart::set_book */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DepthChart_to_scene(tc_gen_DepthChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DepthChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DepthChart_last_area(tc_gen_DepthChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DepthChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DrawdownChart_set_prices(tc_gen_DrawdownChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::DrawdownChart::set_prices */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DrawdownChart_set_options(tc_gen_DrawdownChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::DrawdownChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DrawdownChart_to_scene(tc_gen_DrawdownChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DrawdownChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DrawdownChart_drawdown(tc_gen_DrawdownChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DrawdownChart *>(self)->drawdown();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DrawdownChart_max_drawdown(tc_gen_DrawdownChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DrawdownChart *>(self)->max_drawdown();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DrawdownChart_last_area(tc_gen_DrawdownChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DrawdownChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sma(const double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::chart::financial::sma(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ema(const double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::chart::financial::ema(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bollinger(const double * a0_data, size_t a0_size, uint64_t a1, double a2) {
  try {
    (void)termchart::chart::financial::bollinger(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_macd(const double * a0_data, size_t a0_size, uint64_t a1, uint64_t a2, uint64_t a3) {
  try {
    (void)termchart::chart::financial::macd(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<uint64_t>(a2), static_cast<uint64_t>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_KagiChart_set_prices(tc_gen_KagiChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::KagiChart::set_prices */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KagiChart_to_scene(tc_gen_KagiChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::KagiChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KagiChart_last_area(tc_gen_KagiChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::KagiChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PointFigureChart_set_prices(tc_gen_PointFigureChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PointFigureChart::set_prices */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PointFigureChart_to_scene(tc_gen_PointFigureChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PointFigureChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PointFigureChart_columns(tc_gen_PointFigureChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::PointFigureChart *>(self)->columns();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PointFigureChart_last_area(tc_gen_PointFigureChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::PointFigureChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RenkoChart_set_prices(tc_gen_RenkoChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RenkoChart::set_prices */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RenkoChart_to_scene(tc_gen_RenkoChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RenkoChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RenkoChart_last_area(tc_gen_RenkoChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RenkoChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VolumeChart_set_values(tc_gen_VolumeChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::VolumeChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VolumeChart_to_scene(tc_gen_VolumeChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::VolumeChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VolumeChart_last_area(tc_gen_VolumeChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::VolumeChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_YieldCurveChart_set_curve(tc_gen_YieldCurveChart_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::YieldCurveChart::set_curve */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_YieldCurveChart_set_options(tc_gen_YieldCurveChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::YieldCurveChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_YieldCurveChart_set_show_legend(tc_gen_YieldCurveChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::YieldCurveChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_YieldCurveChart_to_scene(tc_gen_YieldCurveChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::YieldCurveChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_YieldCurveChart_points(tc_gen_YieldCurveChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::YieldCurveChart *>(self)->points();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_YieldCurveChart_last_area(tc_gen_YieldCurveChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::YieldCurveChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FunnelChart_set_stages(tc_gen_FunnelChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::FunnelChart::set_stages */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FunnelChart_set_options(tc_gen_FunnelChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::FunnelChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FunnelChart_options(tc_gen_FunnelChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::FunnelChart *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FunnelChart_to_scene(tc_gen_FunnelChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::FunnelChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamChart_set_series(tc_gen_StreamChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::StreamChart::set_series */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StreamChart_to_scene(tc_gen_StreamChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::StreamChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Choropleth_add_region(tc_gen_Choropleth_handle self, void * a0) {
  /* 无法映射：termchart::chart::Choropleth::add_region */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Choropleth_set_options(tc_gen_Choropleth_handle self, void * a0) {
  /* 无法映射：termchart::chart::Choropleth::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Choropleth_region_count(tc_gen_Choropleth_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Choropleth *>(self)->region_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Choropleth_to_scene(tc_gen_Choropleth_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Choropleth::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DotDensity_add_region(tc_gen_DotDensity_handle self, void * a0) {
  /* 无法映射：termchart::chart::DotDensity::add_region */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DotDensity_set_options(tc_gen_DotDensity_handle self, void * a0) {
  /* 无法映射：termchart::chart::DotDensity::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DotDensity_region_count(tc_gen_DotDensity_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DotDensity *>(self)->region_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DotDensity_to_scene(tc_gen_DotDensity_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DotDensity::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_geojson(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::geo::::parse_geojson */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_geojson_file(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::geo::::parse_geojson_file */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compute_bounds(void * a0) {
  /* 无法映射：termchart::util::geo::::compute_bounds */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend(void * a0, void * a1, void * a2, int32_t a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_legend */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend_2(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_legend */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend_3(void * a0, void * a1, void * a2, int32_t a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_legend */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_legend_4(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_legend */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_legend_rows(void * a0, double a1) {
  /* 无法映射：termchart::layout::::legend_rows */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_geo_projection_name(int32_t a0) {
  try {
    (void)termchart::chart::geo_projection_name(static_cast<termchart::chart::GeoProjection>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_geo_raster_style_name(int32_t a0) {
  try {
    (void)termchart::chart::geo_raster_style_name(static_cast<termchart::chart::GeoRasterStyle>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_geo_raster_subpixel_width(int32_t a0) {
  try {
    (void)termchart::chart::geo_raster_subpixel_width(static_cast<termchart::chart::GeoRasterStyle>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_geo_raster_subpixel_height(int32_t a0) {
  try {
    (void)termchart::chart::geo_raster_subpixel_height(static_cast<termchart::chart::GeoRasterStyle>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_GeoMap(tc_gen_GeoMap_handle *out) {
  /* 无法映射：termchart::chart::GeoMap::GeoMap */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap__GeoMap(tc_gen_GeoMap_handle self) {
  try {
    delete reinterpret_cast<termchart::chart::GeoMap *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_GeoMap_2(void * a0, tc_gen_GeoMap_handle *out) {
  /* 无法映射：termchart::chart::GeoMap::GeoMap */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_operator_(tc_gen_GeoMap_handle self, void * a0) {
  /* 无法映射：termchart::chart::GeoMap::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_load_geojson(tc_gen_GeoMap_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::GeoMap::load_geojson */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_load_geojson_file(tc_gen_GeoMap_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::GeoMap::load_geojson_file */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_add_overlay_geojson(tc_gen_GeoMap_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::GeoMap::add_overlay_geojson */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_add_overlay_geojson_file(tc_gen_GeoMap_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::GeoMap::add_overlay_geojson_file */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_set_value(tc_gen_GeoMap_handle self, void * a0, double a1) {
  /* 无法映射：termchart::chart::GeoMap::set_value */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_clear_values(tc_gen_GeoMap_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->clear_values();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_set_options(tc_gen_GeoMap_handle self, void * a0) {
  /* 无法映射：termchart::chart::GeoMap::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_options(tc_gen_GeoMap_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_polygon_count(tc_gen_GeoMap_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->polygon_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_feature_names(tc_gen_GeoMap_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->feature_names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_to_scene(tc_gen_GeoMap_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::GeoMap::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_rasterize(tc_gen_GeoMap_handle self, uint32_t a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::chart::GeoMap::rasterize */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_render_bitmap(tc_gen_GeoMap_handle self, uint32_t a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::chart::GeoMap::render_bitmap */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GeoMap_legend_bins(tc_gen_GeoMap_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->legend_bins(static_cast<termchart::color::ColormapKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_render_legend(tc_gen_GeoMap_handle self, int32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->render_legend(static_cast<termchart::color::ColormapKind>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GeoMap_hit_test(tc_gen_GeoMap_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::chart::GeoMap *>(self)->hit_test(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Hexbin_add_point(tc_gen_Hexbin_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::chart::Hexbin *>(self)->add_point(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Hexbin_set_options(tc_gen_Hexbin_handle self, void * a0) {
  /* 无法映射：termchart::chart::Hexbin::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Hexbin_point_count(tc_gen_Hexbin_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Hexbin *>(self)->point_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Hexbin_to_scene(tc_gen_Hexbin_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Hexbin::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TileGrid_add_tile(tc_gen_TileGrid_handle self, void * a0) {
  /* 无法映射：termchart::chart::TileGrid::add_tile */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TileGrid_set_options(tc_gen_TileGrid_handle self, void * a0) {
  /* 无法映射：termchart::chart::TileGrid::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TileGrid_tile_count(tc_gen_TileGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::TileGrid *>(self)->tile_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TileGrid_to_scene(tc_gen_TileGrid_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::TileGrid::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HierNode_is_leaf(tc_gen_HierNode_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::hier::HierNode *>(self)->is_leaf();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_aggregate_values(void * a0) {
  /* 无法映射：termchart::chart::hier::::aggregate_values */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hier_palette(uint64_t a0) {
  try {
    (void)termchart::chart::hier::hier_palette(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_assign_colors(void * a0, uint64_t a1, uint64_t a2) {
  /* 无法映射：termchart::chart::hier::::assign_colors */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_first_codepoint(void * a0) {
  /* 无法映射：termchart::chart::hier::::first_codepoint */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dendrogram_set_root(tc_gen_Dendrogram_handle self, void * a0) {
  /* 无法映射：termchart::chart::Dendrogram::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dendrogram_to_scene(tc_gen_Dendrogram_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Dendrogram::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Icicle_set_root(tc_gen_Icicle_handle self, void * a0) {
  /* 无法映射：termchart::chart::Icicle::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Icicle_to_scene(tc_gen_Icicle_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Icicle::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PackChart_set_root(tc_gen_PackChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PackChart::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PackChart_to_scene(tc_gen_PackChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PackChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sunburst_set_root(tc_gen_Sunburst_handle self, void * a0) {
  /* 无法映射：termchart::chart::Sunburst::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sunburst_to_scene(tc_gen_Sunburst_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Sunburst::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TreeView_set_root(tc_gen_TreeView_handle self, void * a0) {
  /* 无法映射：termchart::chart::TreeView::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TreeView_to_scene(tc_gen_TreeView_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::TreeView::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Treemap_set_root(tc_gen_Treemap_handle self, void * a0) {
  /* 无法映射：termchart::chart::Treemap::set_root */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Treemap_to_scene(tc_gen_Treemap_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Treemap::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitRegion_HitRegion(tc_gen_HitRegion_handle *out) {
  try {
    auto *p = new termchart::chart::HitRegion();
    *out = reinterpret_cast<tc_gen_HitRegion_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitRegion_rect(tc_gen_HitRegion_handle self, void * a0, uint32_t a1) {
  /* 无法映射：termchart::chart::HitRegion::rect */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitRegion_circle(tc_gen_HitRegion_handle self, void * a0, double a1, uint32_t a2) {
  /* 无法映射：termchart::chart::HitRegion::circle */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitRegion_polygon(tc_gen_HitRegion_handle self, void * a0, uint32_t a1) {
  /* 无法映射：termchart::chart::HitRegion::polygon */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitRegion_shape(tc_gen_HitRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HitRegion *>(self)->shape();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitRegion_payload(tc_gen_HitRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HitRegion *>(self)->payload();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitRegion_bounds(tc_gen_HitRegion_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::HitRegion *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitRegion_contains(tc_gen_HitRegion_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::chart::HitRegion *>(self)->contains(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GaugeKpi_set_label(tc_gen_GaugeKpi_handle self, void * a0) {
  /* 无法映射：termchart::chart::GaugeKpi::set_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeKpi_set_value(tc_gen_GaugeKpi_handle self, void * a0) {
  /* 无法映射：termchart::chart::GaugeKpi::set_value */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeKpi_set_delta(tc_gen_GaugeKpi_handle self, void * a0, uint8_t a1) {
  /* 无法映射：termchart::chart::GaugeKpi::set_delta */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeKpi_set_options(tc_gen_GaugeKpi_handle self, void * a0) {
  /* 无法映射：termchart::chart::GaugeKpi::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeKpi_to_scene(tc_gen_GaugeKpi_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::GaugeKpi::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ProgressRing_set_fraction(tc_gen_ProgressRing_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::ProgressRing *>(self)->set_fraction(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ProgressRing_set_color(tc_gen_ProgressRing_handle self, void * a0) {
  /* 无法映射：termchart::chart::ProgressRing::set_color */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ProgressRing_set_options(tc_gen_ProgressRing_handle self, void * a0) {
  /* 无法映射：termchart::chart::ProgressRing::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ProgressRing_to_scene(tc_gen_ProgressRing_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ProgressRing::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StarRating_set_rating(tc_gen_StarRating_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::StarRating *>(self)->set_rating(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StarRating_set_options(tc_gen_StarRating_handle self, void * a0) {
  /* 无法映射：termchart::chart::StarRating::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StarRating_to_scene(tc_gen_StarRating_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::StarRating::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatusLight_set_state(tc_gen_StatusLight_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::StatusLight *>(self)->set_state(static_cast<termchart::chart::LightState>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StatusLight_set_label(tc_gen_StatusLight_handle self, void * a0) {
  /* 无法映射：termchart::chart::StatusLight::set_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatusLight_set_options(tc_gen_StatusLight_handle self, void * a0) {
  /* 无法映射：termchart::chart::StatusLight::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatusLight_to_scene(tc_gen_StatusLight_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::StatusLight::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Thermometer_set_value(tc_gen_Thermometer_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Thermometer *>(self)->set_value(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Thermometer_set_options(tc_gen_Thermometer_handle self, void * a0) {
  /* 无法映射：termchart::chart::Thermometer::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Thermometer_to_scene(tc_gen_Thermometer_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Thermometer::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DonutChart_set_values(tc_gen_DonutChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::DonutChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DonutChart_set_options(tc_gen_DonutChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::DonutChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DonutChart_to_scene(tc_gen_DonutChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DonutChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeChart_GaugeChart(tc_gen_GaugeChart_handle *out) {
  /* 无法映射：termchart::chart::GaugeChart::GaugeChart */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeChart_set_value(tc_gen_GaugeChart_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::chart::GaugeChart *>(self)->set_value(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GaugeChart_set_color(tc_gen_GaugeChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::GaugeChart::set_color */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeChart_set_options(tc_gen_GaugeChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::GaugeChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GaugeChart_to_scene(tc_gen_GaugeChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::GaugeChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PieChart_set_values(tc_gen_PieChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::PieChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PieChart_set_options(tc_gen_PieChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PieChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PieChart_to_scene(tc_gen_PieChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PieChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarBarChart_set_values(tc_gen_PolarBarChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::PolarBarChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarBarChart_set_options(tc_gen_PolarBarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarBarChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarBarChart_to_scene(tc_gen_PolarBarChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PolarBarChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarHeatChart_set_points(tc_gen_PolarHeatChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarHeatChart::set_points */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarHeatChart_set_options(tc_gen_PolarHeatChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarHeatChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarHeatChart_to_scene(tc_gen_PolarHeatChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PolarHeatChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarLineChart_set_points(tc_gen_PolarLineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarLineChart::set_points */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarLineChart_set_color(tc_gen_PolarLineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarLineChart::set_color */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarLineChart_set_options(tc_gen_PolarLineChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PolarLineChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PolarLineChart_to_scene(tc_gen_PolarLineChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PolarLineChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_RadarChart(tc_gen_RadarChart_handle *out) {
  /* 无法映射：termchart::chart::RadarChart::RadarChart */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_set_values(tc_gen_RadarChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::RadarChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_set_series_name(tc_gen_RadarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RadarChart::set_series_name */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_set_color(tc_gen_RadarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RadarChart::set_color */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_set_options(tc_gen_RadarChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RadarChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RadarChart_to_scene(tc_gen_RadarChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RadarChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RoseChart_set_values(tc_gen_RoseChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::RoseChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RoseChart_set_options(tc_gen_RoseChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RoseChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RoseChart_to_scene(tc_gen_RoseChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RoseChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_instance(tc_gen_ChartRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ChartRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartRegistry_ChartRegistry(void * a0, tc_gen_ChartRegistry_handle *out) {
  /* 无法映射：termchart::chart::ChartRegistry::ChartRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_operator_(tc_gen_ChartRegistry_handle self, void * a0) {
  /* 无法映射：termchart::chart::ChartRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_register_chart(tc_gen_ChartRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::ChartRegistry::register_chart */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_create(tc_gen_ChartRegistry_handle self, void * a0) {
  /* 无法映射：termchart::chart::ChartRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_supports(tc_gen_ChartRegistry_handle self, void * a0) {
  /* 无法映射：termchart::chart::ChartRegistry::supports */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartRegistry_names(tc_gen_ChartRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ChartRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartRegistry_size(tc_gen_ChartRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ChartRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartRegistry_empty(tc_gen_ChartRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ChartRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_apply_animation(void * a0, double a1, void * a2) {
  /* 无法映射：termchart::chart::::apply_animation */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_apply_animation_2(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::::apply_animation */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sink__Sink(tc_gen_Sink_handle self) {
  try {
    delete reinterpret_cast<termchart::layout::Sink *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sink_put(tc_gen_Sink_handle self, void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::layout::Sink::put */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sink_text(tc_gen_Sink_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::Sink::text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sink_line(tc_gen_Sink_handle self, void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::layout::Sink::line */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sink_enter_channel(tc_gen_Sink_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::layout::Sink *>(self)->enter_channel(static_cast<termchart::layout::SinkChannel>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sink_leave_channel(tc_gen_Sink_handle self) {
  try {
    (void)reinterpret_cast<termchart::layout::Sink *>(self)->leave_channel();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChannelScope_ChannelScope(void * a0, int32_t a1, tc_gen_ChannelScope_handle *out) {
  /* 无法映射：termchart::layout::ChannelScope::ChannelScope */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChannelScope__ChannelScope(tc_gen_ChannelScope_handle self) {
  try {
    delete reinterpret_cast<termchart::layout::ChannelScope *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChannelScope_ChannelScope_2(void * a0, tc_gen_ChannelScope_handle *out) {
  /* 无法映射：termchart::layout::ChannelScope::ChannelScope */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChannelScope_operator_(tc_gen_ChannelScope_handle self, void * a0) {
  /* 无法映射：termchart::layout::ChannelScope::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChannelScope_ChannelScope_3(void * a0, tc_gen_ChannelScope_handle *out) {
  /* 无法映射：termchart::layout::ChannelScope::ChannelScope */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChannelScope_operator__2(tc_gen_ChannelScope_handle self, void * a0) {
  /* 无法映射：termchart::layout::ChannelScope::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_SceneBuilder(void * a0, tc_gen_SceneBuilder_handle *out) {
  /* 无法映射：termchart::scene::SceneBuilder::SceneBuilder */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_move_to(tc_gen_SceneBuilder_handle self, void * a0) {
  /* 无法映射：termchart::scene::SceneBuilder::move_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_move_to_2(tc_gen_SceneBuilder_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scene::SceneBuilder *>(self)->move_to(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneBuilder_line_to(tc_gen_SceneBuilder_handle self, void * a0) {
  /* 无法映射：termchart::scene::SceneBuilder::line_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_line_to_2(tc_gen_SceneBuilder_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scene::SceneBuilder *>(self)->line_to(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneBuilder_rect(tc_gen_SceneBuilder_handle self, void * a0) {
  /* 无法映射：termchart::scene::SceneBuilder::rect */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_arc(tc_gen_SceneBuilder_handle self, void * a0, double a1, double a2, double a3) {
  /* 无法映射：termchart::scene::SceneBuilder::arc */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_fill(tc_gen_SceneBuilder_handle self, void * a0) {
  /* 无法映射：termchart::scene::SceneBuilder::fill */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_stroke(tc_gen_SceneBuilder_handle self, void * a0, double a1) {
  /* 无法映射：termchart::scene::SceneBuilder::stroke */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_text(tc_gen_SceneBuilder_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::scene::SceneBuilder::text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_image(tc_gen_SceneBuilder_handle self, void * a0, uint32_t a1) {
  /* 无法映射：termchart::scene::SceneBuilder::image */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_begin_group(tc_gen_SceneBuilder_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::scene::SceneBuilder *>(self)->begin_group(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneBuilder_end_group(tc_gen_SceneBuilder_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::scene::SceneBuilder *>(self)->end_group(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneBuilder_push(tc_gen_SceneBuilder_handle self, void * a0) {
  /* 无法映射：termchart::scene::SceneBuilder::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneBuilder_scene(tc_gen_SceneBuilder_handle self) {
  try {
    (void)reinterpret_cast<termchart::scene::SceneBuilder *>(self)->scene();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneSink_SceneSink(void * a0, void * a1, tc_gen_SceneSink_handle *out) {
  /* 无法映射：termchart::chart::SceneSink::SceneSink */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneSink_put(tc_gen_SceneSink_handle self, void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::chart::SceneSink::put */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneSink_text(tc_gen_SceneSink_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::SceneSink::text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneSink_line(tc_gen_SceneSink_handle self, void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::chart::SceneSink::line */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneSink_enter_channel(tc_gen_SceneSink_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::SceneSink *>(self)->enter_channel(static_cast<termchart::layout::SinkChannel>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneSink_leave_channel(tc_gen_SceneSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SceneSink *>(self)->leave_channel();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SceneSink_builder(tc_gen_SceneSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SceneSink *>(self)->builder();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sparkline_set_values(tc_gen_Sparkline_handle self, void * a0) {
  /* 无法映射：termchart::chart::Sparkline::set_values */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sparkline_set_color(tc_gen_Sparkline_handle self, void * a0) {
  /* 无法映射：termchart::chart::Sparkline::set_color */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Sparkline_set_marker(tc_gen_Sparkline_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Sparkline *>(self)->set_marker(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sparkline_set_zero_baseline(tc_gen_Sparkline_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::Sparkline *>(self)->set_zero_baseline(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sparkline_size(tc_gen_Sparkline_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Sparkline *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Sparkline_draw(tc_gen_Sparkline_handle self, void * a0) {
  /* 无法映射：termchart::chart::Sparkline::draw */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AutocorrChart_set_values(tc_gen_AutocorrChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::AutocorrChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AutocorrChart_set_options(tc_gen_AutocorrChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::AutocorrChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AutocorrChart_to_scene(tc_gen_AutocorrChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::AutocorrChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AutocorrChart_acf(tc_gen_AutocorrChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AutocorrChart *>(self)->acf();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AutocorrChart_conf_band(tc_gen_AutocorrChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AutocorrChart *>(self)->conf_band();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AutocorrChart_last_area(tc_gen_AutocorrChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::AutocorrChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_set_pairs(tc_gen_BlandAltmanChart_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::BlandAltmanChart::set_pairs */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlandAltmanChart_set_options(tc_gen_BlandAltmanChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::BlandAltmanChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlandAltmanChart_set_show_legend(tc_gen_BlandAltmanChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_to_scene(tc_gen_BlandAltmanChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::BlandAltmanChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlandAltmanChart_valid(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_mean_diff(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->mean_diff();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_sd_diff(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->sd_diff();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_upper_limit(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->upper_limit();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_lower_limit(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->lower_limit();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_pairs(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->pairs();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlandAltmanChart_last_area(tc_gen_BlandAltmanChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::BlandAltmanChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CorrMatrixChart_set_matrix(tc_gen_CorrMatrixChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::CorrMatrixChart::set_matrix */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CorrMatrixChart_set_options(tc_gen_CorrMatrixChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::CorrMatrixChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CorrMatrixChart_to_scene(tc_gen_CorrMatrixChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::CorrMatrixChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CorrMatrixChart_r_matrix(tc_gen_CorrMatrixChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::CorrMatrixChart *>(self)->r_matrix();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DistributionChart_set_values(tc_gen_DistributionChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::DistributionChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DistributionChart_set_options(tc_gen_DistributionChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::DistributionChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DistributionChart_set_show_legend(tc_gen_DistributionChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::DistributionChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DistributionChart_to_scene(tc_gen_DistributionChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::DistributionChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DistributionChart_last_area(tc_gen_DistributionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DistributionChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DistributionChart_curve_x(tc_gen_DistributionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DistributionChart *>(self)->curve_x();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DistributionChart_curve_y(tc_gen_DistributionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::DistributionChart *>(self)->curve_y();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EcdfChart_set_values(tc_gen_EcdfChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::EcdfChart::set_values */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EcdfChart_set_options(tc_gen_EcdfChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::EcdfChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EcdfChart_set_show_legend(tc_gen_EcdfChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::EcdfChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EcdfChart_to_scene(tc_gen_EcdfChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::EcdfChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EcdfChart_last_area(tc_gen_EcdfChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::EcdfChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EcdfChart_sorted_values(tc_gen_EcdfChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::EcdfChart *>(self)->sorted_values();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ForestChart_set_studies(tc_gen_ForestChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ForestChart::set_studies */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ForestChart_set_total(tc_gen_ForestChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ForestChart::set_total */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ForestChart_set_options(tc_gen_ForestChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::ForestChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ForestChart_to_scene(tc_gen_ForestChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::ForestChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ForestChart_last_area(tc_gen_ForestChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::ForestChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PcaChart_set_data(tc_gen_PcaChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PcaChart::set_data */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PcaChart_set_options(tc_gen_PcaChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::PcaChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PcaChart_to_scene(tc_gen_PcaChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::PcaChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PcaChart_last_area(tc_gen_PcaChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::PcaChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PcaChart_projected(tc_gen_PcaChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::PcaChart *>(self)->projected();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PcaChart_explained_ratio(tc_gen_PcaChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::PcaChart *>(self)->explained_ratio();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_set_points(tc_gen_RegressionChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::RegressionChart::set_points */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RegressionChart_set_options(tc_gen_RegressionChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RegressionChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RegressionChart_set_show_legend(tc_gen_RegressionChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_to_scene(tc_gen_RegressionChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RegressionChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RegressionChart_fitted(tc_gen_RegressionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->fitted();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_slope(tc_gen_RegressionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->slope();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_intercept(tc_gen_RegressionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->intercept();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_r_squared(tc_gen_RegressionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->r_squared();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RegressionChart_last_area(tc_gen_RegressionChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RegressionChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_set_scores(tc_gen_RocChart_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::chart::RocChart::set_scores */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RocChart_set_options(tc_gen_RocChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::RocChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RocChart_set_show_legend(tc_gen_RocChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_to_scene(tc_gen_RocChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::RocChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RocChart_roc_curve(tc_gen_RocChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->roc_curve();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_pr_curve(tc_gen_RocChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->pr_curve();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_auc_roc(tc_gen_RocChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->auc_roc();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_auc_pr(tc_gen_RocChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->auc_pr();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RocChart_last_area(tc_gen_RocChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::RocChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SeasonalChart_set_values(tc_gen_SeasonalChart_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::chart::SeasonalChart::set_values */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SeasonalChart_set_options(tc_gen_SeasonalChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::SeasonalChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SeasonalChart_to_scene(tc_gen_SeasonalChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::SeasonalChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SeasonalChart_trend(tc_gen_SeasonalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SeasonalChart *>(self)->trend();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SeasonalChart_seasonal(tc_gen_SeasonalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SeasonalChart *>(self)->seasonal();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SeasonalChart_remainder(tc_gen_SeasonalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SeasonalChart *>(self)->remainder();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SeasonalChart_last_area(tc_gen_SeasonalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SeasonalChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SurvivalChart_set_data(tc_gen_SurvivalChart_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::chart::SurvivalChart::set_data */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SurvivalChart_set_options(tc_gen_SurvivalChart_handle self, void * a0) {
  /* 无法映射：termchart::chart::SurvivalChart::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SurvivalChart_set_show_legend(tc_gen_SurvivalChart_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::chart::SurvivalChart *>(self)->set_show_legend(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SurvivalChart_to_scene(tc_gen_SurvivalChart_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::SurvivalChart::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SurvivalChart_curve(tc_gen_SurvivalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SurvivalChart *>(self)->curve();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SurvivalChart_last_area(tc_gen_SurvivalChart_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::SurvivalChart *>(self)->last_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Progress_add_bar(tc_gen_Progress_handle self, void * a0, double a1, void * a2) {
  /* 无法映射：termchart::chart::Progress::add_bar */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Progress_set_options(tc_gen_Progress_handle self, void * a0) {
  /* 无法映射：termchart::chart::Progress::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Progress_bar_count(tc_gen_Progress_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Progress *>(self)->bar_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Progress_to_scene(tc_gen_Progress_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Progress::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Table_add_column(tc_gen_Table_handle self, void * a0) {
  /* 无法映射：termchart::chart::Table::add_column */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Table_add_row(tc_gen_Table_handle self, void * a0) {
  /* 无法映射：termchart::chart::Table::add_row */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Table_column_count(tc_gen_Table_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Table *>(self)->column_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Table_row_count(tc_gen_Table_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Table *>(self)->row_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Table_to_scene(tc_gen_Table_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Table::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TagCloud_add_tag(tc_gen_TagCloud_handle self, void * a0, double a1) {
  /* 无法映射：termchart::chart::TagCloud::add_tag */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TagCloud_set_options(tc_gen_TagCloud_handle self, void * a0) {
  /* 无法映射：termchart::chart::TagCloud::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TagCloud_placed_count(tc_gen_TagCloud_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::TagCloud *>(self)->placed_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TagCloud_to_scene(tc_gen_TagCloud_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::TagCloud::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Wordcloud_add_word(tc_gen_Wordcloud_handle self, void * a0, double a1) {
  /* 无法映射：termchart::chart::Wordcloud::add_word */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Wordcloud_set_options(tc_gen_Wordcloud_handle self, void * a0) {
  /* 无法映射：termchart::chart::Wordcloud::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Wordcloud_placed_count(tc_gen_Wordcloud_handle self) {
  try {
    (void)reinterpret_cast<termchart::chart::Wordcloud *>(self)->placed_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Wordcloud_to_scene(tc_gen_Wordcloud_handle self, void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::chart::Wordcloud::to_scene */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_resolve_color(void * a0, void * a1) {
  /* 无法映射：termchart::color::::resolve_color */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_resolve_background(void * a0, void * a1) {
  /* 无法映射：termchart::color::::resolve_background */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_resolve_style(void * a0, void * a1) {
  /* 无法映射：termchart::color::::resolve_style */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rgba_Rgba(tc_gen_Rgba_handle *out) {
  try {
    auto *p = new termchart::color::Rgba();
    *out = reinterpret_cast<tc_gen_Rgba_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgba_Rgba_2(uint8_t a0, uint8_t a1, uint8_t a2, uint8_t a3, tc_gen_Rgba_handle *out) {
  try {
    auto *p = new termchart::color::Rgba(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1), static_cast<uint8_t>(a2), static_cast<uint8_t>(a3));
    *out = reinterpret_cast<tc_gen_Rgba_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgba_Rgba_3(void * a0, tc_gen_Rgba_handle *out) {
  /* 无法映射：termchart::color::Rgba::Rgba */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rgba_to_rgb(tc_gen_Rgba_handle self) {
  try {
    (void)reinterpret_cast<termchart::color::Rgba *>(self)->to_rgb();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rgba_operator__(tc_gen_Rgba_handle self, void * a0) {
  /* 无法映射：termchart::color::Rgba::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rgba_operator___2(tc_gen_Rgba_handle self, void * a0) {
  /* 无法映射：termchart::color::Rgba::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_blend(void * a0, void * a1) {
  /* 无法映射：termchart::color::::blend */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_theme_by_name(void * a0) {
  /* 无法映射：termchart::color::::theme_by_name */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_scalar_size_of(int32_t a0) {
  try {
    (void)termchart::data::scalar_size_of(static_cast<termchart::data::ScalarCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_scalar_code_name(int32_t a0) {
  try {
    (void)termchart::data::scalar_code_name(static_cast<termchart::data::ScalarCode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Shape_operator__(tc_gen_Shape_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::Shape::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Shape_operator___2(tc_gen_Shape_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::Shape::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Shape_size(tc_gen_Shape_handle self) {
  /* 无法映射：termchart::data::Shape::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Shape_empty(tc_gen_Shape_handle self) {
  /* 无法映射：termchart::data::Shape::empty */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Shape_operator___3(tc_gen_Shape_handle self, void * a0) {
  /* 无法映射：termchart::data::Shape::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Shape_operator___4(tc_gen_Shape_handle self, void * a0) {
  /* 无法映射：termchart::data::Shape::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Stride_operator__(tc_gen_Stride_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::Stride::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Stride_operator___2(tc_gen_Stride_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::Stride::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Stride_operator___3(tc_gen_Stride_handle self, void * a0) {
  /* 无法映射：termchart::data::Stride::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Buffer_Buffer(tc_gen_Buffer_handle *out) {
  /* 无法映射：termchart::data::Buffer::Buffer */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Buffer_Buffer_2(uint64_t a0, tc_gen_Buffer_handle *out) {
  try {
    auto *p = new termchart::data::Buffer(static_cast<uint64_t>(a0));
    *out = reinterpret_cast<tc_gen_Buffer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer__Buffer(tc_gen_Buffer_handle self) {
  try {
    delete reinterpret_cast<termchart::data::Buffer *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_Buffer_3(void * a0, tc_gen_Buffer_handle *out) {
  /* 无法映射：termchart::data::Buffer::Buffer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Buffer_operator_(tc_gen_Buffer_handle self, void * a0) {
  /* 无法映射：termchart::data::Buffer::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Buffer_allocate(tc_gen_Buffer_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->allocate(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_data(tc_gen_Buffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_data_2(tc_gen_Buffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_bytes(tc_gen_Buffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_valid(tc_gen_Buffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Buffer_clone(tc_gen_Buffer_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Buffer *>(self)->clone();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_Bitset(tc_gen_Bitset_handle *out) {
  try {
    auto *p = new termchart::data::Bitset();
    *out = reinterpret_cast<tc_gen_Bitset_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_Bitset_2(uint64_t a0, uint8_t a1, tc_gen_Bitset_handle *out) {
  try {
    auto *p = new termchart::data::Bitset(static_cast<uint64_t>(a0), static_cast<uint8_t>(a1));
    *out = reinterpret_cast<tc_gen_Bitset_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_all_valid(tc_gen_Bitset_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->all_valid(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_all_invalid(tc_gen_Bitset_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->all_invalid(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_size(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_empty(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_test(tc_gen_Bitset_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->test(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_set(tc_gen_Bitset_handle self, uint64_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->set(static_cast<uint64_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_set_all(tc_gen_Bitset_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->set_all(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_valid_count(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->valid_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_invalid_count(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->invalid_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_all_valid_2(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->all_valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_any_invalid(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->any_invalid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_any_valid(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->any_valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_words(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->words();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_words_2(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->words();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_word_count(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->word_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_operator__(tc_gen_Bitset_handle self, void * a0) {
  /* 无法映射：termchart::data::Bitset::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Bitset_operator___2(tc_gen_Bitset_handle self, void * a0) {
  /* 无法映射：termchart::data::Bitset::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Bitset_resize(tc_gen_Bitset_handle self, uint64_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->resize(static_cast<uint64_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Bitset_clear(tc_gen_Bitset_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::Bitset *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_valid_count(void * a0) {
  /* 无法映射：termchart::data::::valid_count */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_all_valid(void * a0) {
  /* 无法映射：termchart::data::::all_valid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_any_invalid(void * a0) {
  /* 无法映射：termchart::data::::any_invalid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_DataArray_T__Rank_(tc_gen_DataArray_handle *out) {
  /* 无法映射：termchart::data::DataArray::DataArray<T, Rank> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_create(tc_gen_DataArray_handle self, void * a0) {
  /* 无法映射：termchart::data::DataArray::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_borrow(tc_gen_DataArray_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::data::DataArray::borrow */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_borrow_2(tc_gen_DataArray_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::data::DataArray::borrow */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_share(tc_gen_DataArray_handle self, void * a0, void * a1, void * a2, int64_t a3) {
  /* 无法映射：termchart::data::DataArray::share */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_size(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_rank_size(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::rank_size */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_empty(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::empty */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_shape(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::shape */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_stride(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::stride */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_offset(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::offset */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_read_only(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::read_only */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_contiguous(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::contiguous */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_shared(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::shared */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_buffer(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::buffer */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_data(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::data */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_as_span(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::as_span */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_to_span(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::to_span */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_operator__(tc_gen_DataArray_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::DataArray::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_mutable_data(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::mutable_data */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_operator___2(tc_gen_DataArray_handle self, uint64_t a0) {
  /* 无法映射：termchart::data::DataArray::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_clone(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::clone */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_share_view(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::share_view */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_slice(tc_gen_DataArray_handle self, uint64_t a0, uint64_t a1) {
  /* 无法映射：termchart::data::DataArray::slice */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataArray_flip(tc_gen_DataArray_handle self) {
  /* 无法映射：termchart::data::DataArray::flip */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_ArrayIterator_T__Rank_(tc_gen_ArrayIterator_handle *out) {
  /* 无法映射：termchart::data::ArrayIterator::ArrayIterator<T, Rank> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_ArrayIterator_T__Rank__2(void * a0, uint8_t a1, tc_gen_ArrayIterator_handle *out) {
  /* 无法映射：termchart::data::ArrayIterator::ArrayIterator<T, Rank> */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator_(tc_gen_ArrayIterator_handle self) {
  /* 无法映射：termchart::data::ArrayIterator::operator* */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator__(tc_gen_ArrayIterator_handle self) {
  /* 无法映射：termchart::data::ArrayIterator::operator-> */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator___2(tc_gen_ArrayIterator_handle self) {
  /* 无法映射：termchart::data::ArrayIterator::operator++ */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator___3(tc_gen_ArrayIterator_handle self, int32_t a0) {
  /* 无法映射：termchart::data::ArrayIterator::operator++ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator___4(tc_gen_ArrayIterator_handle self, void * a0) {
  /* 无法映射：termchart::data::ArrayIterator::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ArrayIterator_operator___5(tc_gen_ArrayIterator_handle self, void * a0) {
  /* 无法映射：termchart::data::ArrayIterator::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SliceSpec_is_slice(tc_gen_SliceSpec_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::SliceSpec *>(self)->is_slice();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SliceSpec_is_index(tc_gen_SliceSpec_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::SliceSpec *>(self)->is_index();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SliceSpec_is_newaxis(tc_gen_SliceSpec_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::SliceSpec *>(self)->is_newaxis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SliceSpec_is_ellipsis(tc_gen_SliceSpec_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::SliceSpec *>(self)->is_ellipsis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_all(void) {
  try {
    (void)termchart::data::all();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_range(int64_t a0, int64_t a1, int64_t a2) {
  try {
    (void)termchart::data::range(static_cast<int64_t>(a0), static_cast<int64_t>(a1), static_cast<int64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_from(int64_t a0) {
  try {
    (void)termchart::data::from(static_cast<int64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_upto(int64_t a0) {
  try {
    (void)termchart::data::upto(static_cast<int64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_every(int64_t a0) {
  try {
    (void)termchart::data::every(static_cast<int64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_index(int64_t a0) {
  try {
    (void)termchart::data::index(static_cast<int64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_newaxis(void) {
  try {
    (void)termchart::data::newaxis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ellipsis(void) {
  try {
    (void)termchart::data::ellipsis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_flip_all(void) {
  try {
    (void)termchart::data::flip_all();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_normalize_2(void * a0, uint64_t a1) {
  /* 无法映射：termchart::data::::normalize */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_slice(void * a0) {
  /* 无法映射：termchart::data::::parse_slice */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_window_range(uint64_t a0, uint64_t a1, uint64_t a2, uint8_t a3, void * a4, void * a5) {
  /* 无法映射：termchart::data::detail::::window_range */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_wrap_shift(int64_t a0, uint64_t a1) {
  try {
    (void)termchart::data::detail::wrap_shift(static_cast<int64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_dataframe_from_jsonl(void * a0, void * a1) {
  /* 无法映射：termchart::data::::dataframe_from_jsonl */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_dataframe_from_json(void * a0, void * a1) {
  /* 无法映射：termchart::data::::dataframe_from_json */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_rolling_stat_name(int32_t a0) {
  try {
    (void)termchart::data::rolling_stat_name(static_cast<termchart::data::RollingStat>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rolling(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::data::::rolling */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_rolling_2(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::data::::rolling */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_ema_2(void * a0, uint64_t a1) {
  /* 无法映射：termchart::data::::ema */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_ema_3(void * a0, uint64_t a1) {
  /* 无法映射：termchart::data::::ema */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fill_strategy_name(int32_t a0) {
  try {
    (void)termchart::data::fill_strategy_name(static_cast<termchart::data::FillStrategy>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_fill_missing(void * a0, int32_t a1) {
  /* 无法映射：termchart::data::::fill_missing */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_drop_missing(void * a0) {
  /* 无法映射：termchart::data::::drop_missing */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_count_missing(void * a0) {
  /* 无法映射：termchart::data::::count_missing */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fill_missing_2(void * a0, int32_t a1) {
  /* 无法映射：termchart::data::::fill_missing */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_drop_missing_2(void * a0) {
  /* 无法映射：termchart::data::::drop_missing */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_count_missing_2(void * a0) {
  /* 无法映射：termchart::data::::count_missing */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataView_as_array(tc_gen_DataView_handle self) {
  try {
    (void)reinterpret_cast<termchart::data::DataView *>(self)->as_array();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_reducer_name(int32_t a0) {
  try {
    (void)termchart::data::reducer_name(static_cast<termchart::data::Reducer>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_group_reduce(void * a0, void * a1, int32_t a2) {
  /* 无法映射：termchart::data::::group_reduce */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_group_reduce_multi(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::data::::group_reduce_multi */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_histogram(void * a0, uint64_t a1) {
  /* 无法映射：termchart::data::::histogram */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_quartiles(void * a0) {
  /* 无法映射：termchart::data::::quartiles */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_linspace_edges(double a0, double a1, uint64_t a2) {
  try {
    (void)termchart::data::linspace_edges(static_cast<double>(a0), static_cast<double>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_resample(void * a0, void * a1, int32_t a2) {
  /* 无法映射：termchart::data::::resample */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_ohlc(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, void * a2) {
  /* 无法映射：termchart::data::::ohlc */
  (void)a0_data;
  (void)a0_size;
  (void)a1_data;
  (void)a1_size;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_c0(uint8_t a0) {
  try {
    (void)termchart::detail::is_c0(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_c0_name(uint8_t a0) {
  try {
    (void)termchart::detail::c0_name(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_c0_caret_letter(uint8_t a0) {
  try {
    (void)termchart::detail::c0_caret_letter(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_lower_eighth(int32_t a0) {
  try {
    (void)termchart::detail::lower_eighth(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_left_eighth(int32_t a0) {
  try {
    (void)termchart::detail::left_eighth(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_density_char(double a0) {
  try {
    (void)termchart::detail::density_char(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_braille_char(uint8_t a0) {
  try {
    (void)termchart::detail::braille_char(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_braille_dots_for_cell(int32_t a0, int32_t a1) {
  try {
    (void)termchart::detail::braille_dots_for_cell(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_grapheme_class(uint32_t a0) {
  try {
    (void)termchart::detail::grapheme_class(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sixel_char(uint8_t a0) {
  try {
    (void)termchart::detail::sixel_char(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sixel_value(char a0) {
  try {
    (void)termchart::detail::sixel_value(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_in_any_range(void * a0, uint64_t a1, uint32_t a2) {
  /* 无法映射：termchart::detail::::in_any_range */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_east_asian_wide(uint32_t a0) {
  try {
    (void)termchart::detail::is_east_asian_wide(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_east_asian_ambiguous(uint32_t a0) {
  try {
    (void)termchart::detail::is_east_asian_ambiguous(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_combining(uint32_t a0) {
  try {
    (void)termchart::detail::is_combining(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_format(uint32_t a0) {
  try {
    (void)termchart::detail::is_format(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_control(uint32_t a0) {
  try {
    (void)termchart::detail::is_control(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_zero_width(uint32_t a0) {
  try {
    (void)termchart::detail::is_zero_width(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_naive_width(uint32_t a0) {
  try {
    (void)termchart::detail::naive_width(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Attributes_set(tc_gen_Attributes_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::graph::Attributes::set */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Attributes_has(tc_gen_Attributes_handle self, void * a0) {
  /* 无法映射：termchart::graph::Attributes::has */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Attributes_get(tc_gen_Attributes_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::graph::Attributes::get */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Attributes_erase(tc_gen_Attributes_handle self, void * a0) {
  /* 无法映射：termchart::graph::Attributes::erase */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Attributes_clear(tc_gen_Attributes_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Attributes *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Attributes_size(tc_gen_Attributes_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Attributes *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Attributes_empty(tc_gen_Attributes_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Attributes *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_Node(uint32_t a0, void * a1, tc_gen_Node_handle *out) {
  /* 无法映射：termchart::graph::Node::Node */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Node_id(tc_gen_Node_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Node *>(self)->id();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_label(tc_gen_Node_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Node *>(self)->label();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_set_label(tc_gen_Node_handle self, void * a0) {
  /* 无法映射：termchart::graph::Node::set_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Node_attributes(tc_gen_Node_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Node *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_attributes_2(tc_gen_Node_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Node *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_box(tc_gen_Node_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Node *>(self)->box();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Node_set_box(tc_gen_Node_handle self, void * a0) {
  /* 无法映射：termchart::graph::Node::set_box */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Edge_Edge(uint32_t a0, uint32_t a1, void * a2, tc_gen_Edge_handle *out) {
  /* 无法映射：termchart::graph::Edge::Edge */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Edge_from(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->from();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_to(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->to();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_label(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->label();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_set_label(tc_gen_Edge_handle self, void * a0) {
  /* 无法映射：termchart::graph::Edge::set_label */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Edge_attributes(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_attributes_2(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_arrow(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->arrow();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_set_arrow(tc_gen_Edge_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->set_arrow(static_cast<termchart::graph::ArrowStyle>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_route(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->route();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_set_route(tc_gen_Edge_handle self, void * a0) {
  /* 无法映射：termchart::graph::Edge::set_route */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Edge_route_failed(tc_gen_Edge_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->route_failed();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Edge_set_route_failed(tc_gen_Edge_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Edge *>(self)->set_route_failed(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_add_node(tc_gen_Graph_handle self, void * a0) {
  /* 无法映射：termchart::graph::Graph::add_node */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Graph_find(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->find(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_find_2(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->find(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_remove_node(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->remove_node(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_add_edge(tc_gen_Graph_handle self, uint32_t a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::graph::Graph::add_edge */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Graph_find_edge(tc_gen_Graph_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->find_edge(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_find_edge_2(tc_gen_Graph_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->find_edge(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_remove_edge(tc_gen_Graph_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->remove_edge(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_nodes(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->nodes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_edges(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->edges();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_nodes_2(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->nodes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_edges_2(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->edges();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_node_count(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->node_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_edge_count(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->edge_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_edges_of(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->edges_of(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_out_degree(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->out_degree(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_in_degree(tc_gen_Graph_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->in_degree(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_bounds(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_attributes(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_attributes_2(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->attributes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Graph_clear(tc_gen_Graph_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::Graph *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TransparentStringHash_operator__(tc_gen_TransparentStringHash_handle self, void * a0) {
  /* 无法映射：termchart::dsl::TransparentStringHash::operator() */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TransparentStringEqual_operator__(tc_gen_TransparentStringEqual_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::dsl::TransparentStringEqual::operator() */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstGraph_find_node(tc_gen_AstGraph_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstGraph::find_node */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstGraph_find_node_2(tc_gen_AstGraph_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstGraph::find_node */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstGraph_has_node(tc_gen_AstGraph_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstGraph::has_node */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstGraph_ensure_node(tc_gen_AstGraph_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstGraph::ensure_node */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstGraph_rebuild_node_index(tc_gen_AstGraph_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::AstGraph *>(self)->rebuild_node_index();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_graph(void * a0) {
  /* 无法映射：termchart::dsl::::to_graph */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CssSelector_specificity(tc_gen_CssSelector_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::CssSelector *>(self)->specificity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_css(void * a0) {
  /* 无法映射：termchart::dsl::::parse_css */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_resolve_css_var(void * a0, void * a1) {
  /* 无法映射：termchart::dsl::::resolve_css_var */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Token_is(tc_gen_Token_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::dsl::Token *>(self)->is(static_cast<termchart::dsl::TokenKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Token_is_punct(tc_gen_Token_handle self, void * a0) {
  /* 无法映射：termchart::dsl::Token::is_punct */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KeywordSet_KeywordSet(tc_gen_KeywordSet_handle *out) {
  try {
    auto *p = new termchart::dsl::KeywordSet();
    *out = reinterpret_cast<tc_gen_KeywordSet_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_KeywordSet_KeywordSet_2(void * a0, tc_gen_KeywordSet_handle *out) {
  /* 无法映射：termchart::dsl::KeywordSet::KeywordSet */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KeywordSet_contains(tc_gen_KeywordSet_handle self, void * a0) {
  /* 无法映射：termchart::dsl::KeywordSet::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KeywordSet_size(tc_gen_KeywordSet_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::KeywordSet *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lexer_Lexer(void * a0, void * a1, void * a2, tc_gen_Lexer_handle *out) {
  /* 无法映射：termchart::dsl::Lexer::Lexer */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Lexer_next(tc_gen_Lexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::Lexer *>(self)->next();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lexer_tokenize(tc_gen_Lexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::Lexer *>(self)->tokenize();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lexer_offset(tc_gen_Lexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::Lexer *>(self)->offset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lexer_source(tc_gen_Lexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::Lexer *>(self)->source();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_tokenize(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::tokenize */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ParseDiagnostic_ok(tc_gen_ParseDiagnostic_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::ParseDiagnostic *>(self)->ok();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParserBase_ParserBase(void * a0, void * a1, void * a2, tc_gen_ParserBase_handle *out) {
  /* 无法映射：termchart::dsl::ParserBase::ParserBase */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ParserBase__ParserBase(tc_gen_ParserBase_handle self) {
  try {
    delete reinterpret_cast<termchart::dsl::ParserBase *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParserBase_diagnostic(tc_gen_ParserBase_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::ParserBase *>(self)->diagnostic();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParserBase_failed(tc_gen_ParserBase_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::ParserBase *>(self)->failed();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ParserBase_error_count(tc_gen_ParserBase_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::ParserBase *>(self)->error_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_csv(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_csv */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sniff_columns(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::sniff_columns */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvRowSink__CsvRowSink(tc_gen_CsvRowSink_handle self) {
  try {
    delete reinterpret_cast<termchart::dsl::CsvRowSink *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowSink_on_row(tc_gen_CsvRowSink_handle self, void * a0) {
  /* 无法映射：termchart::dsl::CsvRowSink::on_row */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_csv_stream(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::dsl::::parse_csv_stream */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_d2(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_d2 */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DslRegistry_instance(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DslRegistry_add(tc_gen_DslRegistry_handle self, void * a0) {
  /* 无法映射：termchart::dsl::DslRegistry::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DslRegistry_find(tc_gen_DslRegistry_handle self, void * a0) {
  /* 无法映射：termchart::dsl::DslRegistry::find */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DslRegistry_parse(tc_gen_DslRegistry_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::DslRegistry::parse */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DslRegistry_names(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DslRegistry_snapshot(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->snapshot();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DslRegistry_size(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DslRegistry_empty(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DslRegistry_clear_for_test(tc_gen_DslRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::dsl::DslRegistry *>(self)->clear_for_test();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_register_builtin_dsls(void) {
  try {
    (void)termchart::dsl::register_builtin_dsls();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_builtin_descriptors(void) {
  try {
    (void)termchart::dsl::builtin_descriptors();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_dot(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_dot */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_detect_diagram(void * a0) {
  /* 无法映射：termchart::dsl::::detect_diagram */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_diagram_name(int32_t a0) {
  try {
    (void)termchart::dsl::diagram_name(static_cast<termchart::dsl::MermaidDiagram>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_mermaid(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_mermaid */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_class_diagram(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_class_diagram */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_flowchart(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_flowchart */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstSequence_find_participant(tc_gen_AstSequence_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstSequence::find_participant */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstSequence_find_participant_2(tc_gen_AstSequence_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstSequence::find_participant */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstSequence_has_participant(tc_gen_AstSequence_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstSequence::has_participant */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AstSequence_ensure_participant(tc_gen_AstSequence_handle self, void * a0) {
  /* 无法映射：termchart::dsl::AstSequence::ensure_participant */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_sequence(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_sequence */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_message_kind_name(int32_t a0) {
  try {
    (void)termchart::dsl::message_kind_name(static_cast<termchart::dsl::MessageKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_state_diagram(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_state_diagram */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_plantuml(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::dsl::::parse_plantuml */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_markdown_table(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::dsl::::parse_markdown_table */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_port_anchor(void * a0, int32_t a1, double a2) {
  /* 无法映射：termchart::graph::::port_anchor */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_opposite(int32_t a0) {
  try {
    (void)termchart::graph::opposite(static_cast<termchart::graph::PortSide>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_side_towards(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::side_towards */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_arrow_head_char(int32_t a0) {
  try {
    (void)termchart::graph::arrow_head_char(static_cast<termchart::graph::PortSide>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_arrow_head_cells(void * a0, int32_t a1) {
  /* 无法映射：termchart::graph::::arrow_head_cells */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_segments_cross(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::segments_cross */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_count_crossings(void * a0) {
  /* 无法映射：termchart::graph::::count_crossings */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_adjacency_matrix(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::render_adjacency_matrix */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_arc_diagram(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::render_arc_diagram */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_chord(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::render_chord */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_circuit(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::render_circuit */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_node_box_for(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::node_box_for */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_grid(void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::graph::::layout_grid */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_layered(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_layered */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_WireGrid_WireGrid(tc_gen_WireGrid_handle *out) {
  try {
    auto *p = new termchart::graph::WireGrid();
    *out = reinterpret_cast<tc_gen_WireGrid_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_WireGrid_2(uint32_t a0, uint32_t a1, tc_gen_WireGrid_handle *out) {
  try {
    auto *p = new termchart::graph::WireGrid(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    *out = reinterpret_cast<tc_gen_WireGrid_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_resize(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_width(tc_gen_WireGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_height(tc_gen_WireGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_occupied_count(tc_gen_WireGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->occupied_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_empty(tc_gen_WireGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_in_bounds(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->in_bounds(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_occupied(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->occupied(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_occupy(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->occupy(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_release(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->release(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_clear(tc_gen_WireGrid_handle self) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_can_occupy_h(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1, uint32_t a2) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->can_occupy_h(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_can_occupy_v(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1, uint32_t a2) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->can_occupy_v(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_occupy_h(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1, uint32_t a2) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->occupy_h(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_WireGrid_occupy_v(tc_gen_WireGrid_handle self, uint32_t a0, uint32_t a1, uint32_t a2) {
  try {
    (void)reinterpret_cast<termchart::graph::WireGrid *>(self)->occupy_v(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<uint32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_route_edges(void * a0, int32_t a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::route_edges */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_shape_outline(int32_t a0, void * a1) {
  /* 无法映射：termchart::graph::::shape_outline */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_shape(void * a0, int32_t a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::draw_shape */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_acyclic(void * a0) {
  /* 无法映射：termchart::graph::::is_acyclic */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_dag(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_dag */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_dependency(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_dependency */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_er_cardinality(void * a0) {
  /* 无法映射：termchart::graph::::parse_er_cardinality */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_er_diagram(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_er_diagram */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_flowchart(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_flowchart */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_force(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_force */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_knowledge_graph(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_knowledge_graph */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer_ConnectorLayer(void * a0, int32_t a1, tc_gen_ConnectorLayer_handle *out) {
  /* 无法映射：termchart::canvas::ConnectorLayer::ConnectorLayer */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer__ConnectorLayer(tc_gen_ConnectorLayer_handle self) {
  try {
    delete reinterpret_cast<termchart::canvas::ConnectorLayer *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ConnectorLayer_ConnectorLayer_2(void * a0, tc_gen_ConnectorLayer_handle *out) {
  /* 无法映射：termchart::canvas::ConnectorLayer::ConnectorLayer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer_operator_(tc_gen_ConnectorLayer_handle self, void * a0) {
  /* 无法映射：termchart::canvas::ConnectorLayer::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer_polyline(tc_gen_ConnectorLayer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::canvas::ConnectorLayer::polyline */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer_segment(tc_gen_ConnectorLayer_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::canvas::ConnectorLayer::segment */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ConnectorLayer_flush(tc_gen_ConnectorLayer_handle self) {
  try {
    (void)reinterpret_cast<termchart::canvas::ConnectorLayer *>(self)->flush();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_layout_metro(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_metro */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_route_metro(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::route_metro */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_metro_map(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_metro_map */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_tree(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_tree */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_node_link(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_node_link */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MindmapOptions_MindmapOptions(tc_gen_MindmapOptions_handle *out) {
  try {
    auto *p = new termchart::graph::MindmapOptions();
    *out = reinterpret_cast<tc_gen_MindmapOptions_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_mindmap(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_mindmap */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_orgchart(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_orgchart */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PetriNet_place(tc_gen_PetriNet_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::PetriNet *>(self)->place(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PetriNet_transition(tc_gen_PetriNet_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::graph::PetriNet *>(self)->transition(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_render_petri_net(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_petri_net */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_sankey(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::render_sankey */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_social_network(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_social_network */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_state_machine(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_state_machine */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_syntax_tree(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_syntax_tree */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_uml_activity(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_uml_activity */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_uml_class(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_uml_class */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SeqModel_index_of(tc_gen_SeqModel_handle self, void * a0) {
  /* 无法映射：termchart::graph::SeqModel::index_of */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_uml_sequence(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_uml_sequence */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_uml_usecase(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::render_uml_usecase */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_place_label(void * a0, uint32_t a1, uint32_t a2, void * a3) {
  /* 无法映射：termchart::graph::::place_label */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_circular(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_circular */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_cluster(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_cluster */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_kamada_kawai(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_kamada_kawai */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_radial(void * a0, void * a1) {
  /* 无法映射：termchart::graph::::layout_radial */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_layout_sugiyama(void * a0, void * a1, uint32_t a2) {
  /* 无法映射：termchart::graph::::layout_sugiyama */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_route_arc(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::route_arc */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_route_bundled(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::route_bundled */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_junction_char(uint8_t a0, uint8_t a1, uint8_t a2, uint8_t a3) {
  try {
    (void)termchart::graph::junction_char(static_cast<uint8_t>(a0), static_cast<uint8_t>(a1), static_cast<uint8_t>(a2), static_cast<uint8_t>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_route_avoiding(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::graph::::route_avoiding */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_route_spline(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::graph::::route_spline */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_render_cells_to_bitmap(void * a0, void * a1) {
  /* 无法映射：termchart::gui::::render_cells_to_bitmap */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FontBackend__FontBackend(tc_gen_FontBackend_handle self) {
  try {
    delete reinterpret_cast<termchart::gui::FontBackend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FontBackend_has_glyph(tc_gen_FontBackend_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::gui::FontBackend *>(self)->has_glyph(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FontBackend_measure_width(tc_gen_FontBackend_handle self, uint32_t a0, double a1, double a2) {
  try {
    (void)reinterpret_cast<termchart::gui::FontBackend *>(self)->measure_width(static_cast<uint32_t>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FontBackend_draw_glyph(tc_gen_FontBackend_handle self, void * a0, uint32_t a1, void * a2, void * a3, int32_t a4, double a5, double a6) {
  /* 无法映射：termchart::gui::FontBackend::draw_glyph */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_glyph(uint32_t a0) {
  try {
    (void)termchart::gui::has_glyph(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_measure_text(void * a0, double a1, double a2) {
  /* 无法映射：termchart::gui::::measure_text */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_text(void * a0, void * a1, void * a2, void * a3, double a4, double a5) {
  /* 无法映射：termchart::gui::::draw_text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_set_font_file(void * a0) {
  /* 无法映射：termchart::gui::::set_font_file */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_clear_font_file(void) {
  try {
    (void)termchart::gui::clear_font_file();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CommandVisitor__CommandVisitor(tc_gen_CommandVisitor_handle self) {
  try {
    delete reinterpret_cast<termchart::scene::CommandVisitor *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CommandVisitor_visit(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_2(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_3(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_4(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_5(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_6(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_7(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_8(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_9(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_10(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_11(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_12(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_13(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_14(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_15(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_16(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_17(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_18(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_19(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_20(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_21(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CommandVisitor_visit_22(tc_gen_CommandVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::CommandVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_accept(void * a0, void * a1) {
  /* 无法映射：termchart::scene::::accept */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_accept_all(void * a0, void * a1) {
  /* 无法映射：termchart::scene::::accept_all */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_2(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_3(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_4(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_5(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_6(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_7(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_8(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_9(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_10(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_11(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_12(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_13(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_14(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_15(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_16(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_17(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_18(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_19(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_20(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_21(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_visit_22(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::visit */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StatefulVisitor_run(tc_gen_StatefulVisitor_handle self, void * a0) {
  /* 无法映射：termchart::scene::StatefulVisitor::run */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneRenderer_SceneRenderer(void * a0, tc_gen_SceneRenderer_handle *out) {
  /* 无法映射：termchart::gui::SceneRenderer::SceneRenderer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SceneRenderer_render(tc_gen_SceneRenderer_handle self, void * a0) {
  /* 无法映射：termchart::gui::SceneRenderer::render */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HoverLayer_HoverLayer(void * a0, void * a1, void * a2, void * a3, tc_gen_HoverLayer_handle *out) {
  /* 无法映射：termchart::gui::HoverLayer::HoverLayer */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HoverLayer_render_base(tc_gen_HoverLayer_handle self) {
  try {
    (void)reinterpret_cast<termchart::gui::HoverLayer *>(self)->render_base();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HoverLayer_render_at(tc_gen_HoverLayer_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::gui::HoverLayer *>(self)->render_at(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HoverLayer_hit_label(tc_gen_HoverLayer_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::gui::HoverLayer *>(self)->hit_label(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_dtype_name(int32_t a0) {
  try {
    (void)termchart::ingest::dtype_name(static_cast<termchart::ingest::RawDtype>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_RawColumn(tc_gen_RawColumn_handle *out) {
  try {
    auto *p = new termchart::ingest::RawColumn();
    *out = reinterpret_cast<tc_gen_RawColumn_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_RawColumn_2(void * a0, tc_gen_RawColumn_handle *out) {
  /* 无法映射：termchart::ingest::RawColumn::RawColumn */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_name(tc_gen_RawColumn_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_dtype(tc_gen_RawColumn_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->dtype();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_typed(tc_gen_RawColumn_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->typed();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_size(tc_gen_RawColumn_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_push(tc_gen_RawColumn_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawColumn::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_push_null(tc_gen_RawColumn_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->push_null();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_reserve(tc_gen_RawColumn_handle self, uint64_t a0, uint64_t a1) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->reserve(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_resize(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->resize(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_set_null(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->set_null(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_assign(tc_gen_RawColumn_handle self, int32_t a0, void * a1) {
  /* 无法映射：termchart::ingest::RawColumn::assign */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_assign_ints(tc_gen_RawColumn_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawColumn::assign_ints */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_assign_datetimes(tc_gen_RawColumn_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawColumn::assign_datetimes */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_assign_doubles(tc_gen_RawColumn_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawColumn::assign_doubles */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_assign_bools(tc_gen_RawColumn_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawColumn::assign_bools */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawColumn_is_null(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->is_null(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_string_view_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->string_view_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_string_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->string_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_int_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->int_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_double_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->double_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_bool_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->bool_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawColumn_text_at(tc_gen_RawColumn_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawColumn *>(self)->text_at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_RawTable(tc_gen_RawTable_handle *out) {
  try {
    auto *p = new termchart::ingest::RawTable();
    *out = reinterpret_cast<tc_gen_RawTable_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_set_columns(tc_gen_RawTable_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawTable::set_columns */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawTable_append_row(tc_gen_RawTable_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawTable::append_row */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawTable_append_row_2(tc_gen_RawTable_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawTable::append_row */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawTable_append_null_row(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->append_null_row();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_reserve_rows(tc_gen_RawTable_handle self, uint64_t a0, uint64_t a1) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->reserve_rows(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_set_source_line(tc_gen_RawTable_handle self, uint64_t a0, uint64_t a1) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->set_source_line(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_source_line(tc_gen_RawTable_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->source_line(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_rows(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->rows();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_cols(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->cols();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_empty(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_columns(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->columns();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_column(tc_gen_RawTable_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->column(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RawTable_column_2(tc_gen_RawTable_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawTable::column */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawTable_column_index(tc_gen_RawTable_handle self, void * a0) {
  /* 无法映射：termchart::ingest::RawTable::column_index */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RawTable_aligned(tc_gen_RawTable_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::RawTable *>(self)->aligned();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CallbackStream_CallbackStream_F_(void * a0, int32_t a1, tc_gen_CallbackStream_handle *out) {
  /* 无法映射：termchart::io::CallbackStream::CallbackStream<F> */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CallbackStream_read_chunk(tc_gen_CallbackStream_handle self, void * a0) {
  /* 无法映射：termchart::io::CallbackStream::read_chunk */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CallbackStream_eof(tc_gen_CallbackStream_handle self) {
  /* 无法映射：termchart::io::CallbackStream::eof */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CallbackStream_kind(tc_gen_CallbackStream_handle self) {
  /* 无法映射：termchart::io::CallbackStream::kind */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvLexer_CsvLexer(void * a0, tc_gen_CsvLexer_handle *out) {
  /* 无法映射：termchart::ingest::CsvLexer::CsvLexer */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvLexer_feed(tc_gen_CsvLexer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::ingest::CsvLexer::feed */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvLexer_finish(tc_gen_CsvLexer_handle self, void * a0) {
  /* 无法映射：termchart::ingest::CsvLexer::finish */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvLexer_rows(tc_gen_CsvLexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvLexer *>(self)->rows();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvLexer_line(tc_gen_CsvLexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvLexer *>(self)->line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_CsvRowCollector(void * a0, tc_gen_CsvRowCollector_handle *out) {
  /* 无法映射：termchart::ingest::CsvRowCollector::CsvRowCollector */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvRowCollector_on_field(tc_gen_CsvRowCollector_handle self, void * a0) {
  /* 无法映射：termchart::ingest::CsvRowCollector::on_field */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvRowCollector_finish(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->finish();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_lexer(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->lexer();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_table(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->table();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_set_source_bytes(tc_gen_CsvRowCollector_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->set_source_bytes(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_table_2(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->table();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_take(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->take();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CsvRowCollector_reset_window(tc_gen_CsvRowCollector_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::CsvRowCollector *>(self)->reset_window();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_csv_to_table(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::csv_to_table */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_excel_to_table(void * a0) {
  /* 无法映射：termchart::ingest::::excel_to_table */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_JsonValue(tc_gen_JsonValue_handle *out) {
  try {
    auto *p = new termchart::ingest::JsonValue();
    *out = reinterpret_cast<tc_gen_JsonValue_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_null(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->null();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_boolean(tc_gen_JsonValue_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->boolean(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_number(tc_gen_JsonValue_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->number(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_string(tc_gen_JsonValue_handle self, void * a0) {
  /* 无法映射：termchart::ingest::JsonValue::string */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_array(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->array();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_object(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->object();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_type(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->type();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_null(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_null();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_bool(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_bool();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_number(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_number();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_string(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_string();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_array(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_array();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_is_object(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->is_object();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_as_bool(tc_gen_JsonValue_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->as_bool(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_as_number(tc_gen_JsonValue_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->as_number(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_as_string(tc_gen_JsonValue_handle self, void * a0) {
  /* 无法映射：termchart::ingest::JsonValue::as_string */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_size(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_at(tc_gen_JsonValue_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->at(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_operator__(tc_gen_JsonValue_handle self, uint64_t a0) {
  /* 无法映射：termchart::ingest::JsonValue::operator[] */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_find(tc_gen_JsonValue_handle self, void * a0) {
  /* 无法映射：termchart::ingest::JsonValue::find */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_at_2(tc_gen_JsonValue_handle self, void * a0) {
  /* 无法映射：termchart::ingest::JsonValue::at */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_keys(tc_gen_JsonValue_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonValue *>(self)->keys();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonValue_push(tc_gen_JsonValue_handle self, void * a0) {
  /* 无法映射：termchart::ingest::JsonValue::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonValue_set(tc_gen_JsonValue_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::ingest::JsonValue::set */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_json(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::ingest::::parse_json */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_json_to_table(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::json_to_table */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parquet_to_table(void * a0) {
  /* 无法映射：termchart::ingest::::parquet_to_table */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sql_result_to_table(void * a0) {
  /* 无法映射：termchart::ingest::::sql_result_to_table */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvWindowReader_CsvWindowReader_S_(void * a0, uint64_t a1, void * a2, tc_gen_CsvWindowReader_handle *out) {
  /* 无法映射：termchart::ingest::CsvWindowReader::CsvWindowReader<S> */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvWindowReader_window_rows(tc_gen_CsvWindowReader_handle self) {
  /* 无法映射：termchart::ingest::CsvWindowReader::window_rows */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CsvWindowReader_next(tc_gen_CsvWindowReader_handle self) {
  /* 无法映射：termchart::ingest::CsvWindowReader::next */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_csv_2(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::ingest::::parse_csv */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonLexer_JsonLexer(void * a0, void * a1, tc_gen_JsonLexer_handle *out) {
  /* 无法映射：termchart::ingest::JsonLexer::JsonLexer */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_JsonLexer_next(tc_gen_JsonLexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonLexer *>(self)->next();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonLexer_depth(tc_gen_JsonLexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonLexer *>(self)->depth();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_JsonLexer_last_error(tc_gen_JsonLexer_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::JsonLexer *>(self)->last_error();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_unescape_json_string(void * a0) {
  /* 无法映射：termchart::ingest::::unescape_json_string */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_parse_datetime_utc(void * a0) {
  /* 无法映射：termchart::ingest::::parse_datetime_utc */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_looks_like_datetime(void * a0) {
  /* 无法映射：termchart::ingest::::looks_like_datetime */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_missing(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::is_missing */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_infer_dtype(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::infer_dtype */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_materialize_column(void * a0, int32_t a1, void * a2, uint8_t a3, uint64_t * a4) {
  /* 无法映射：termchart::ingest::::materialize_column */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_infer_one(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::infer_one */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SchemaReport_ok(tc_gen_SchemaReport_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::SchemaReport *>(self)->ok();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SchemaBuilder_add(tc_gen_SchemaBuilder_handle self, void * a0, int32_t a1, uint8_t a2) {
  /* 无法映射：termchart::ingest::SchemaBuilder::add */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SchemaBuilder_policy(tc_gen_SchemaBuilder_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::SchemaBuilder *>(self)->policy(static_cast<termchart::ingest::SchemaPolicy>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SchemaBuilder_allow_missing_columns(tc_gen_SchemaBuilder_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::SchemaBuilder *>(self)->allow_missing_columns(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SchemaBuilder_build(tc_gen_SchemaBuilder_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::SchemaBuilder *>(self)->build();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_validate_schema(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::ingest::::validate_schema */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_coerce_violations(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::coerce_violations */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_check_alignment(void * a0) {
  /* 无法映射：termchart::ingest::::check_alignment */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pipeline_csv(tc_gen_Pipeline_handle self, void * a0) {
  /* 无法映射：termchart::ingest::Pipeline::csv */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pipeline_json(tc_gen_Pipeline_handle self, void * a0) {
  /* 无法映射：termchart::ingest::Pipeline::json */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pipeline_with_schema(tc_gen_Pipeline_handle self, void * a0) {
  /* 无法映射：termchart::ingest::Pipeline::with_schema */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pipeline_with_infer(tc_gen_Pipeline_handle self, void * a0) {
  /* 无法映射：termchart::ingest::Pipeline::with_infer */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Pipeline_disable_infer(tc_gen_Pipeline_handle self) {
  try {
    (void)reinterpret_cast<termchart::ingest::Pipeline *>(self)->disable_infer();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Pipeline_strict(tc_gen_Pipeline_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::ingest::Pipeline *>(self)->strict(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Pipeline_run(tc_gen_Pipeline_handle self, void * a0) {
  /* 无法映射：termchart::ingest::Pipeline::run */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_read_csv(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::read_csv */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_read_json(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::read_json */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_format_raw_table(void * a0, uint64_t a1) {
  /* 无法映射：termchart::ingest::::format_raw_table */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_print_raw_table(void * a0, void * a1, uint64_t a2) {
  /* 无法映射：termchart::ingest::::print_raw_table */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fnv1a64(void * a0) {
  /* 无法映射：termchart::ingest::detail::::fnv1a64 */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fnv1a64_lower(void * a0) {
  /* 无法映射：termchart::ingest::detail::::fnv1a64_lower */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_ascii_lower(char a0) {
  try {
    (void)termchart::ingest::ascii_lower(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_equals_ignore_case(void * a0, void * a1) {
  /* 无法映射：termchart::ingest::::equals_ignore_case */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_ascii_digit(char a0) {
  try {
    (void)termchart::ingest::is_ascii_digit(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_digit_value(char a0) {
  try {
    (void)termchart::ingest::digit_value(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_ascii_space(char a0) {
  try {
    (void)termchart::ingest::is_ascii_space(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_trim_left(void * a0) {
  /* 无法映射：termchart::ingest::::trim_left */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_trim_right(void * a0) {
  /* 无法映射：termchart::ingest::::trim_right */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_trim(void * a0) {
  /* 无法映射：termchart::ingest::::trim */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Brush_Brush(void * a0, tc_gen_Brush_handle *out) {
  /* 无法映射：termchart::interaction::Brush::Brush */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Brush_set_items(tc_gen_Brush_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Brush::set_items */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Brush_begin(tc_gen_Brush_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Brush::begin */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Brush_stroke(tc_gen_Brush_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Brush::stroke */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Brush_end(tc_gen_Brush_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Brush_clear(tc_gen_Brush_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Brush_active(tc_gen_Brush_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Brush_selected(tc_gen_Brush_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->selected();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Brush_selected_2(tc_gen_Brush_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->selected(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Brush_options(tc_gen_Brush_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Brush *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Crosshair_Crosshair(tc_gen_Crosshair_handle *out) {
  try {
    auto *p = new termchart::interaction::Crosshair();
    *out = reinterpret_cast<tc_gen_Crosshair_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Crosshair_Crosshair_2(void * a0, tc_gen_Crosshair_handle *out) {
  /* 无法映射：termchart::interaction::Crosshair::Crosshair */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Crosshair_set_options(tc_gen_Crosshair_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Crosshair::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Crosshair_options(tc_gen_Crosshair_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Crosshair *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Crosshair_draw(tc_gen_Crosshair_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::interaction::Crosshair::draw */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Crosshair_clear(tc_gen_Crosshair_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Crosshair::clear */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Crosshair_active(tc_gen_Crosshair_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Crosshair *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Crosshair_patch_count(tc_gen_Crosshair_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Crosshair *>(self)->patch_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_DataZoom(tc_gen_DataZoom_handle *out) {
  try {
    auto *p = new termchart::interaction::DataZoom();
    *out = reinterpret_cast<tc_gen_DataZoom_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_DataZoom_2(double a0, double a1, double a2, double a3, void * a4, int32_t a5, void * a6, tc_gen_DataZoom_handle *out) {
  /* 无法映射：termchart::interaction::DataZoom::DataZoom */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataZoom_set_data_range(tc_gen_DataZoom_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->set_data_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_set_track(tc_gen_DataZoom_handle self, void * a0) {
  /* 无法映射：termchart::interaction::DataZoom::set_track */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataZoom_set_axis(tc_gen_DataZoom_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->set_axis(static_cast<termchart::interaction::ZoomAxis>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_set_options(tc_gen_DataZoom_handle self, void * a0) {
  /* 无法映射：termchart::interaction::DataZoom::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DataZoom_set_window(tc_gen_DataZoom_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->set_window(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_reset(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_value_at(tc_gen_DataZoom_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->value_at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_screen_pos_of(tc_gen_DataZoom_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->screen_pos_of(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_hit_test(tc_gen_DataZoom_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->hit_test(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_begin(tc_gen_DataZoom_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->begin(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_move(tc_gen_DataZoom_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->move(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_end(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_dragging(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->dragging();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_data_min(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->data_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_data_max(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->data_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_window_min(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->window_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_window_max(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->window_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_track(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->track();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_axis(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->axis();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_options(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_window_lo_frac(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->window_lo_frac();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DataZoom_window_hi_frac(tc_gen_DataZoom_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::DataZoom *>(self)->window_hi_frac();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_NodeHandle_NodeHandle(tc_gen_NodeHandle_handle *out) {
  try {
    auto *p = new termchart::NodeHandle();
    *out = reinterpret_cast<tc_gen_NodeHandle_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_NodeHandle_NodeHandle_2(uint32_t a0, uint32_t a1, tc_gen_NodeHandle_handle *out) {
  try {
    auto *p = new termchart::NodeHandle(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    *out = reinterpret_cast<tc_gen_NodeHandle_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_NodeHandle_valid(tc_gen_NodeHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::NodeHandle *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_NodeHandle_operator__(tc_gen_NodeHandle_handle self, void * a0) {
  /* 无法映射：termchart::NodeHandle::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_NodeHandle_operator___2(tc_gen_NodeHandle_handle self, void * a0) {
  /* 无法映射：termchart::NodeHandle::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_NodeHandle_raw(tc_gen_NodeHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::NodeHandle *>(self)->raw();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_NodeHandle_from_raw(tc_gen_NodeHandle_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::NodeHandle *>(self)->from_raw(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_hash_operator__(tc_gen_hash_handle self, void * a0) {
  /* 无法映射：std::hash::operator() */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FocusChain_set(tc_gen_FocusChain_handle self, void * a0) {
  /* 无法映射：termchart::interaction::FocusChain::set */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FocusChain_current(tc_gen_FocusChain_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::FocusChain *>(self)->current();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FocusChain_is_focused(tc_gen_FocusChain_handle self, void * a0) {
  /* 无法映射：termchart::interaction::FocusChain::is_focused */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FocusChain_clear(tc_gen_FocusChain_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::FocusChain *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FocusChain_empty(tc_gen_FocusChain_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::FocusChain *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FocusChain_next(tc_gen_FocusChain_handle self, void * a0) {
  /* 无法映射：termchart::interaction::FocusChain::next */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FocusChain_prev(tc_gen_FocusChain_handle self, void * a0) {
  /* 无法映射：termchart::interaction::FocusChain::prev */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Highlight_Highlight(void * a0, tc_gen_Highlight_handle *out) {
  /* 无法映射：termchart::interaction::Highlight::Highlight */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Highlight_set_hover(tc_gen_Highlight_handle self, uint32_t a0, void * a1) {
  /* 无法映射：termchart::interaction::Highlight::set_hover */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Highlight_clear(tc_gen_Highlight_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Highlight *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Highlight_active(tc_gen_Highlight_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Highlight *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Highlight_payload(tc_gen_Highlight_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Highlight *>(self)->payload();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Highlight_anchor(tc_gen_Highlight_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Highlight *>(self)->anchor();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Highlight_options(tc_gen_Highlight_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Highlight *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Highlight_magnified_around(tc_gen_Highlight_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Highlight::magnified_around */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_topmost_hit(void * a0, double a1, double a2) {
  /* 无法映射：termchart::interaction::::topmost_hit */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hit_payloads(void * a0, double a1, double a2) {
  /* 无法映射：termchart::interaction::::hit_payloads */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Viewport_Viewport(tc_gen_Viewport_handle *out) {
  try {
    auto *p = new termchart::interaction::Viewport();
    *out = reinterpret_cast<tc_gen_Viewport_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_Viewport_2(void * a0, tc_gen_Viewport_handle *out) {
  /* 无法映射：termchart::interaction::Viewport::Viewport */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Viewport_Viewport_3(void * a0, double a1, uint8_t a2, tc_gen_Viewport_handle *out) {
  /* 无法映射：termchart::interaction::Viewport::Viewport */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Viewport_reset(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_zoom_at(tc_gen_Viewport_handle self, double a0, void * a1) {
  /* 无法映射：termchart::interaction::Viewport::zoom_at */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Viewport_pan_by(tc_gen_Viewport_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->pan_by(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_visible(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->visible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_data_bounds(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->data_bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_options(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_normalized_x(tc_gen_Viewport_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->normalized_x(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_normalized_y(tc_gen_Viewport_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->normalized_y(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_scale_x(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->scale_x();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Viewport_scale_y(tc_gen_Viewport_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Viewport *>(self)->scale_y();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_press(tc_gen_PanGesture_handle self, void * a0) {
  /* 无法映射：termchart::interaction::PanGesture::press */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PanGesture_release(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->release();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_dragging(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->dragging();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_drag_to(tc_gen_PanGesture_handle self, void * a0) {
  /* 无法映射：termchart::interaction::PanGesture::drag_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PanGesture_drag_into(tc_gen_PanGesture_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::interaction::PanGesture::drag_into */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_PanGesture_origin(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->origin();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_last(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->last();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_pointer_displacement(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->pointer_displacement();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PanGesture_reset(tc_gen_PanGesture_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::PanGesture *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_BoxSelect(tc_gen_BoxSelect_handle *out) {
  try {
    auto *p = new termchart::interaction::BoxSelect();
    *out = reinterpret_cast<tc_gen_BoxSelect_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_begin(tc_gen_BoxSelect_handle self, void * a0) {
  /* 无法映射：termchart::interaction::BoxSelect::begin */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxSelect_update(tc_gen_BoxSelect_handle self, void * a0) {
  /* 无法映射：termchart::interaction::BoxSelect::update */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BoxSelect_end(tc_gen_BoxSelect_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::BoxSelect *>(self)->end();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_cancel(tc_gen_BoxSelect_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::BoxSelect *>(self)->cancel();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_active(tc_gen_BoxSelect_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::BoxSelect *>(self)->active();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_has_rect(tc_gen_BoxSelect_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::BoxSelect *>(self)->has_rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_rect(tc_gen_BoxSelect_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::BoxSelect *>(self)->rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BoxSelect_payloads_inside(tc_gen_BoxSelect_handle self, void * a0) {
  /* 无法映射：termchart::interaction::BoxSelect::payloads_inside */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ImmediateContext_ImmediateContext(void * a0, tc_gen_ImmediateContext_handle *out) {
  /* 无法映射：termchart::interaction::ImmediateContext::ImmediateContext */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ImmediateContext_feed(tc_gen_ImmediateContext_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::interaction::ImmediateContext::feed */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ImmediateContext_mouse(tc_gen_ImmediateContext_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::ImmediateContext *>(self)->mouse();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateContext_dragging(tc_gen_ImmediateContext_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::ImmediateContext *>(self)->dragging();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ImmediateContext_bindings(tc_gen_ImmediateContext_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::ImmediateContext *>(self)->bindings();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Input_push(tc_gen_Input_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Input::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Input_push_2(tc_gen_Input_handle self, char a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::Input *>(self)->push(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Input_pending(tc_gen_Input_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Input *>(self)->pending();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Input_empty(tc_gen_Input_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Input *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Input_size(tc_gen_Input_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Input *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Input_clear(tc_gen_Input_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Input *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_InputParser_feed(tc_gen_InputParser_handle self, void * a0) {
  /* 无法映射：termchart::interaction::InputParser::feed */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_InputParser_flush(tc_gen_InputParser_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::InputParser *>(self)->flush();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_InputParser_pending(tc_gen_InputParser_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::InputParser *>(self)->pending();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_InputParser_reset(tc_gen_InputParser_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::InputParser *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_register_series(tc_gen_LegendToggle_handle self, uint32_t a0, void * a1) {
  /* 无法映射：termchart::interaction::LegendToggle::register_series */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LegendToggle_series_count(tc_gen_LegendToggle_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->series_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_visible(tc_gen_LegendToggle_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->visible(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_set_visible(tc_gen_LegendToggle_handle self, uint32_t a0, uint8_t a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->set_visible(static_cast<uint32_t>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_toggle(tc_gen_LegendToggle_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->toggle(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_show_all(tc_gen_LegendToggle_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->show_all();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_hide_all(tc_gen_LegendToggle_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->hide_all();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_click(tc_gen_LegendToggle_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->click(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_click_at(tc_gen_LegendToggle_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::interaction::LegendToggle::click_at */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LegendToggle_hidden(tc_gen_LegendToggle_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->hidden();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LegendToggle_label(tc_gen_LegendToggle_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::interaction::LegendToggle *>(self)->label(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RouteNode__RouteNode(tc_gen_RouteNode_handle self) {
  try {
    delete reinterpret_cast<termchart::interaction::RouteNode *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RouteNode_on_capture(tc_gen_RouteNode_handle self, void * a0) {
  /* 无法映射：termchart::interaction::RouteNode::on_capture */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RouteNode_on_event(tc_gen_RouteNode_handle self, void * a0) {
  /* 无法映射：termchart::interaction::RouteNode::on_event */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RouteNode_on_bubble(tc_gen_RouteNode_handle self, void * a0) {
  /* 无法映射：termchart::interaction::RouteNode::on_bubble */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_dispatch_two_phase(void * a0, void * a1) {
  /* 无法映射：termchart::interaction::::dispatch_two_phase */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_clipboard_set(void * a0, int32_t a1) {
  /* 无法映射：termchart::term::::clipboard_set */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_clipboard_request(int32_t a0) {
  try {
    (void)termchart::term::clipboard_request(static_cast<termchart::term::ClipboardTarget>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_clipboard_reply(void * a0, void * a1) {
  /* 无法映射：termchart::term::::parse_clipboard_reply */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TextSelection_empty(tc_gen_TextSelection_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TextSelection_left(tc_gen_TextSelection_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->left();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TextSelection_right(tc_gen_TextSelection_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->right();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TextSelection_top(tc_gen_TextSelection_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->top();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TextSelection_bottom(tc_gen_TextSelection_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->bottom();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TextSelection_contains(tc_gen_TextSelection_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::TextSelection *>(self)->contains(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_begin_selection(void * a0, void * a1) {
  /* 无法映射：termchart::interaction::::begin_selection */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_update_selection(void * a0, void * a1) {
  /* 无法映射：termchart::interaction::::update_selection */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_end_selection(void * a0) {
  /* 无法映射：termchart::interaction::::end_selection */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_extract_text(void * a0, void * a1) {
  /* 无法映射：termchart::interaction::::extract_text */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_copy_selection(void * a0, void * a1, int32_t a2) {
  /* 无法映射：termchart::interaction::::copy_selection */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitIndex_HitIndex(tc_gen_HitIndex_handle *out) {
  try {
    auto *p = new termchart::interaction::HitIndex();
    *out = reinterpret_cast<tc_gen_HitIndex_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitIndex_HitIndex_2(void * a0, tc_gen_HitIndex_handle *out) {
  /* 无法映射：termchart::interaction::HitIndex::HitIndex */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitIndex_reset(tc_gen_HitIndex_handle self, void * a0) {
  /* 无法映射：termchart::interaction::HitIndex::reset */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HitIndex_size(tc_gen_HitIndex_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::HitIndex *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitIndex_empty(tc_gen_HitIndex_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::HitIndex *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitIndex_topmost(tc_gen_HitIndex_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::HitIndex *>(self)->topmost(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HitIndex_payloads(tc_gen_HitIndex_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::interaction::HitIndex *>(self)->payloads(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Tooltip_Tooltip(tc_gen_Tooltip_handle *out) {
  try {
    auto *p = new termchart::interaction::Tooltip();
    *out = reinterpret_cast<tc_gen_Tooltip_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Tooltip_Tooltip_2(void * a0, tc_gen_Tooltip_handle *out) {
  /* 无法映射：termchart::interaction::Tooltip::Tooltip */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Tooltip_set_options(tc_gen_Tooltip_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Tooltip::set_options */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Tooltip_options(tc_gen_Tooltip_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Tooltip *>(self)->options();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Tooltip_draw(tc_gen_Tooltip_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::interaction::Tooltip::draw */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Tooltip_draw_2(tc_gen_Tooltip_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::interaction::Tooltip::draw */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Tooltip_clear(tc_gen_Tooltip_handle self, void * a0) {
  /* 无法映射：termchart::interaction::Tooltip::clear */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Tooltip_visible(tc_gen_Tooltip_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Tooltip *>(self)->visible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Tooltip_patch_count(tc_gen_Tooltip_handle self) {
  try {
    (void)reinterpret_cast<termchart::interaction::Tooltip *>(self)->patch_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_byte_swap(uint16_t a0) {
  try {
    (void)termchart::io::byte_swap(static_cast<uint16_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_byte_swap_2(uint32_t a0) {
  try {
    (void)termchart::io::byte_swap(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_byte_swap_3(uint64_t a0) {
  try {
    (void)termchart::io::byte_swap(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_BinaryReader(void * a0, int32_t a1, tc_gen_BinaryReader_handle *out) {
  /* 无法映射：termchart::io::BinaryReader::BinaryReader */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BinaryReader_eof(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->eof();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_remaining(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->remaining();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_position(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->position();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_order(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->order();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_skip(tc_gen_BinaryReader_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->skip(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_seek(tc_gen_BinaryReader_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->seek(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_rewind(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->rewind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_bytes(tc_gen_BinaryReader_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_bytes(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_u8(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_u8();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_u16(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_u16();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_u32(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_u32();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_u64(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_u64();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_i8(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_i8();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_i16(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_i16();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_i32(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_i32();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_i64(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_i64();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_f32(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_f32();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BinaryReader_read_f64(tc_gen_BinaryReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BinaryReader *>(self)->read_f64();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease_Lease(tc_gen_Lease_handle *out) {
  try {
    auto *p = new termchart::io::BufferPool::Lease();
    *out = reinterpret_cast<tc_gen_Lease_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease__Lease(tc_gen_Lease_handle self) {
  try {
    delete reinterpret_cast<termchart::io::BufferPool::Lease *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease_Lease_2(void * a0, tc_gen_Lease_handle *out) {
  /* 无法映射：termchart::io::Lease::Lease */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Lease_operator_(tc_gen_Lease_handle self, void * a0) {
  /* 无法映射：termchart::io::Lease::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Lease_Lease_3(void * a0, tc_gen_Lease_handle *out) {
  /* 无法映射：termchart::io::Lease::Lease */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Lease_operator__2(tc_gen_Lease_handle self, void * a0) {
  /* 无法映射：termchart::io::Lease::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Lease_bytes(tc_gen_Lease_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool::Lease *>(self)->bytes();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease_capacity(tc_gen_Lease_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool::Lease *>(self)->capacity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease_valid(tc_gen_Lease_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool::Lease *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Lease_release(tc_gen_Lease_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool::Lease *>(self)->release();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BufferPool_thread_instance(tc_gen_BufferPool_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool *>(self)->thread_instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BufferPool_borrow(tc_gen_BufferPool_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool *>(self)->borrow(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BufferPool_idle_slots(tc_gen_BufferPool_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool *>(self)->idle_slots();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BufferPool_set_max_idle(tc_gen_BufferPool_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::io::BufferPool *>(self)->set_max_idle(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_digit(char a0) {
  try {
    (void)termchart::io::is_digit(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_upper(char a0) {
  try {
    (void)termchart::io::is_upper(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_lower(char a0) {
  try {
    (void)termchart::io::is_lower(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_alpha(char a0) {
  try {
    (void)termchart::io::is_alpha(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_alnum(char a0) {
  try {
    (void)termchart::io::is_alnum(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_hex_digit(char a0) {
  try {
    (void)termchart::io::is_hex_digit(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_space(char a0) {
  try {
    (void)termchart::io::is_space(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_line_break(char a0) {
  try {
    (void)termchart::io::is_line_break(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_hex_value(char a0) {
  try {
    (void)termchart::io::hex_value(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_lower(char a0) {
  try {
    (void)termchart::io::to_lower(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_upper(char a0) {
  try {
    (void)termchart::io::to_upper(static_cast<char>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_equals_ignore_case_2(const char * a0, const char * a1, uint64_t a2) {
  try {
    (void)termchart::io::equals_ignore_case(reinterpret_cast<const char *>(a0), reinterpret_cast<const char *>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_open(tc_gen_FileStream_handle self, void * a0, uint64_t a1, uint8_t a2) {
  /* 无法映射：termchart::io::FileStream::open */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_FileStream(tc_gen_FileStream_handle *out) {
  try {
    auto *p = new termchart::io::FileStream();
    *out = reinterpret_cast<tc_gen_FileStream_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream__FileStream(tc_gen_FileStream_handle self) {
  try {
    delete reinterpret_cast<termchart::io::FileStream *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_FileStream_2(void * a0, tc_gen_FileStream_handle *out) {
  /* 无法映射：termchart::io::FileStream::FileStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_operator_(tc_gen_FileStream_handle self, void * a0) {
  /* 无法映射：termchart::io::FileStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_FileStream_3(void * a0, tc_gen_FileStream_handle *out) {
  /* 无法映射：termchart::io::FileStream::FileStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_operator__2(tc_gen_FileStream_handle self, void * a0) {
  /* 无法映射：termchart::io::FileStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_read_chunk(tc_gen_FileStream_handle self, void * a0) {
  /* 无法映射：termchart::io::FileStream::read_chunk */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileStream_eof(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->eof();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_kind(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_whole(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->whole();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_is_mapped(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->is_mapped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_size(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_position(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->position();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileStream_close(tc_gen_FileStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::FileStream *>(self)->close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineReader_LineReader(tc_gen_LineReader_handle *out) {
  try {
    auto *p = new termchart::io::LineReader();
    *out = reinterpret_cast<tc_gen_LineReader_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineReader__LineReader(tc_gen_LineReader_handle self) {
  try {
    delete reinterpret_cast<termchart::io::LineReader *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineReader_LineReader_2(void * a0, tc_gen_LineReader_handle *out) {
  /* 无法映射：termchart::io::LineReader::LineReader */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_operator_(tc_gen_LineReader_handle self, void * a0) {
  /* 无法映射：termchart::io::LineReader::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_LineReader_3(void * a0, tc_gen_LineReader_handle *out) {
  /* 无法映射：termchart::io::LineReader::LineReader */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_operator__2(tc_gen_LineReader_handle self, void * a0) {
  /* 无法映射：termchart::io::LineReader::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_valid(tc_gen_LineReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::LineReader *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LineReader_open(tc_gen_LineReader_handle self, void * a0) {
  /* 无法映射：termchart::io::LineReader::open */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_from_string(tc_gen_LineReader_handle self, void * a0) {
  /* 无法映射：termchart::io::LineReader::from_string */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_next(tc_gen_LineReader_handle self, void * a0) {
  /* 无法映射：termchart::io::LineReader::next */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LineReader_close(tc_gen_LineReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::LineReader *>(self)->close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_MemoryStream(void * a0, uint64_t a1, tc_gen_MemoryStream_handle *out) {
  /* 无法映射：termchart::io::MemoryStream::MemoryStream */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_MemoryStream_2(void * a0, uint64_t a1, tc_gen_MemoryStream_handle *out) {
  /* 无法映射：termchart::io::MemoryStream::MemoryStream */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_MemoryStream_3(void * a0, tc_gen_MemoryStream_handle *out) {
  /* 无法映射：termchart::io::MemoryStream::MemoryStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_operator_(tc_gen_MemoryStream_handle self, void * a0) {
  /* 无法映射：termchart::io::MemoryStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_MemoryStream_4(void * a0, tc_gen_MemoryStream_handle *out) {
  /* 无法映射：termchart::io::MemoryStream::MemoryStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_operator__2(tc_gen_MemoryStream_handle self, void * a0) {
  /* 无法映射：termchart::io::MemoryStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream__MemoryStream(tc_gen_MemoryStream_handle self) {
  try {
    delete reinterpret_cast<termchart::io::MemoryStream *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_read_chunk(tc_gen_MemoryStream_handle self, void * a0) {
  /* 无法映射：termchart::io::MemoryStream::read_chunk */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemoryStream_eof(tc_gen_MemoryStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::MemoryStream *>(self)->eof();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_kind(tc_gen_MemoryStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::MemoryStream *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_remaining(tc_gen_MemoryStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::MemoryStream *>(self)->remaining();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_view(tc_gen_MemoryStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::MemoryStream *>(self)->view();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemoryStream_rewind(tc_gen_MemoryStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::MemoryStream *>(self)->rewind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StdinStream_StdinStream(tc_gen_StdinStream_handle *out) {
  try {
    auto *p = new termchart::io::StdinStream();
    *out = reinterpret_cast<tc_gen_StdinStream_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StdinStream_StdinStream_2(void * a0, uint64_t a1, tc_gen_StdinStream_handle *out) {
  /* 无法映射：termchart::io::StdinStream::StdinStream */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_StdinStream_3(void * a0, tc_gen_StdinStream_handle *out) {
  /* 无法映射：termchart::io::StdinStream::StdinStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_operator_(tc_gen_StdinStream_handle self, void * a0) {
  /* 无法映射：termchart::io::StdinStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_StdinStream_4(void * a0, tc_gen_StdinStream_handle *out) {
  /* 无法映射：termchart::io::StdinStream::StdinStream */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_operator__2(tc_gen_StdinStream_handle self, void * a0) {
  /* 无法映射：termchart::io::StdinStream::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_read_chunk(tc_gen_StdinStream_handle self, void * a0) {
  /* 无法映射：termchart::io::StdinStream::read_chunk */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StdinStream_eof(tc_gen_StdinStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::StdinStream *>(self)->eof();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StdinStream_kind(tc_gen_StdinStream_handle self) {
  try {
    (void)reinterpret_cast<termchart::io::StdinStream *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_ascii(void * a0) {
  /* 无法映射：termchart::io::::is_ascii */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_is_valid_utf8(void * a0) {
  /* 无法映射：termchart::io::::is_valid_utf8 */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_decode_text(void * a0, void * a1, int32_t a2) {
  /* 无法映射：termchart::io::::decode_text */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_reference_line(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::::draw_reference_line */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_highlight_band(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::::draw_highlight_band */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_annotation(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::draw_annotation */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compute_margins(void * a0) {
  /* 无法映射：termchart::layout::::compute_margins */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compute_margins_for(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::compute_margins_for */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_x(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_x */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_x_2(void * a0, void * a1, void * a2, void * a3, void * a4, void * a5) {
  /* 无法映射：termchart::layout::::draw_axis_x */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_y(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_y_right(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_y_right */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_x_3(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_x */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_x_4(void * a0, void * a1, void * a2, void * a3, void * a4, void * a5) {
  /* 无法映射：termchart::layout::::draw_axis_x */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_y_2(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_y_right_2(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_axis_y_right */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CanvasSink_CanvasSink(void * a0, tc_gen_CanvasSink_handle *out) {
  /* 无法映射：termchart::layout::CanvasSink::CanvasSink */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CanvasSink_put(tc_gen_CanvasSink_handle self, void * a0, uint32_t a1, void * a2) {
  /* 无法映射：termchart::layout::CanvasSink::put */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CanvasSink_text(tc_gen_CanvasSink_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::CanvasSink::text */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CanvasSink_line(tc_gen_CanvasSink_handle self, void * a0, void * a1, int32_t a2, void * a3) {
  /* 无法映射：termchart::layout::CanvasSink::line */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_split_rect(void * a0, void * a1) {
  /* 无法映射：termchart::layout::::split_rect */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_facet_cell(void * a0, void * a1, uint32_t a2, uint32_t a3) {
  /* 无法映射：termchart::layout::::facet_cell */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_grid(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_grid */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_grid_2(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_grid */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_label(void * a0, void * a1, void * a2, int32_t a3, int32_t a4, void * a5, uint64_t a6) {
  /* 无法映射：termchart::layout::::draw_axis_label */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_axis_label_2(void * a0, void * a1, void * a2, int32_t a3, int32_t a4, void * a5, uint64_t a6) {
  /* 无法映射：termchart::layout::::draw_axis_label */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_thin_tick_labels(void * a0, double a1) {
  /* 无法映射：termchart::layout::::thin_tick_labels */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_thin_tick_labels_2(void * a0, void * a1, double a2) {
  /* 无法映射：termchart::layout::::thin_tick_labels */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_place_label_avoiding(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::::place_label_avoiding */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_place_labels(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::layout::::place_labels */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_zero_line_y(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::draw_zero_line_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_zero_line_y_2(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::draw_zero_line_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_zero_line_y_3(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::draw_zero_line_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_zero_line_y_4(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::draw_zero_line_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_shade_negative_y(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::shade_negative_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_shade_negative_y_2(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::layout::::shade_negative_y */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_title(void * a0, void * a1, void * a2, int32_t a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_title */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_title_2(void * a0, void * a1, void * a2, int32_t a3, void * a4) {
  /* 无法映射：termchart::layout::::draw_title */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fast_sqrt(float a0) {
  try {
    (void)termchart::math::approx::fast_sqrt(static_cast<float>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_atan_series(double a0) {
  try {
    (void)termchart::math::approx::detail::atan_series(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_fast_atan(double a0) {
  try {
    (void)termchart::math::approx::fast_atan(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_int_pow(double a0, int32_t a1) {
  try {
    (void)termchart::math::int_pow(static_cast<double>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cbrt(double a0) {
  try {
    (void)termchart::math::cbrt(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_gamma(double a0) {
  try {
    (void)termchart::math::gamma(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ln_gamma(double a0) {
  try {
    (void)termchart::math::ln_gamma(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_erf(double a0) {
  try {
    (void)termchart::math::erf(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_erfc(double a0) {
  try {
    (void)termchart::math::erfc(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_asym_p(double a0, double a1) {
  try {
    (void)termchart::math::detail::bessel_asym_p(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_asym_q(double a0, double a1) {
  try {
    (void)termchart::math::detail::bessel_asym_q(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_asym_j(int32_t a0, double a1) {
  try {
    (void)termchart::math::detail::bessel_asym_j(static_cast<int32_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_j0(double a0) {
  try {
    (void)termchart::math::bessel_j0(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_j1(double a0) {
  try {
    (void)termchart::math::bessel_j1(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bessel_j(int32_t a0, double a1) {
  try {
    (void)termchart::math::bessel_j(static_cast<int32_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sigmoid(double a0) {
  try {
    (void)termchart::math::special::sigmoid(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_logit(double a0) {
  try {
    (void)termchart::math::special::logit(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_softplus(double a0) {
  try {
    (void)termchart::math::special::softplus(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sinc(double a0) {
  try {
    (void)termchart::math::special::sinc(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_factorial(uint32_t a0) {
  try {
    (void)termchart::math::special::factorial(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_binomial(uint64_t a0, uint64_t a1) {
  try {
    (void)termchart::math::special::binomial(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_deg_to_rad_2(double a0) {
  try {
    (void)termchart::math::trig::deg_to_rad(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rad_to_deg_2(double a0) {
  try {
    (void)termchart::math::trig::rad_to_deg(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_wrap_angle(double a0) {
  try {
    (void)termchart::math::trig::wrap_angle(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_pingpong(double a0, double a1) {
  try {
    (void)termchart::math::trig::pingpong(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sawtooth(double a0, double a1) {
  try {
    (void)termchart::math::trig::sawtooth(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_triangle_wave(double a0, double a1) {
  try {
    (void)termchart::math::trig::triangle_wave(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_xy(void * a0) {
  /* 无法映射：termchart::math::vec::::xy */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_xyz(void * a0) {
  /* 无法映射：termchart::math::vec::::xyz */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_multiply(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, uint64_t a2, double * a3_data, size_t a3_size) {
  try {
    (void)termchart::math::multiply(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size), static_cast<uint64_t>(a2), std::span<double>(a3_data, a3_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_inverse(const double * a0_data, size_t a0_size, uint64_t a1, double * a2_data, size_t a2_size) {
  try {
    (void)termchart::math::inverse(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), std::span<double>(a2_data, a2_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_solve(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, uint64_t a2, double * a3_data, size_t a3_size) {
  try {
    (void)termchart::math::solve(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size), static_cast<uint64_t>(a2), std::span<double>(a3_data, a3_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_determinant(const double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::math::determinant(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_euclidean_distance(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size) {
  try {
    (void)termchart::math::euclidean_distance(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cosine_similarity(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size) {
  try {
    (void)termchart::math::cosine_similarity(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Matrix_Matrix_Rows__Cols__Scalar_(tc_gen_Matrix_handle *out) {
  /* 无法映射：termchart::math::matrix::Matrix::Matrix<Rows, Cols, Scalar> */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_Matrix_Rows__Cols__Scalar__2(void * a0, tc_gen_Matrix_handle *out) {
  /* 无法映射：termchart::math::matrix::Matrix::Matrix<Rows, Cols, Scalar> */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_operator__(tc_gen_Matrix_handle self, uint64_t a0, uint64_t a1) {
  /* 无法映射：termchart::math::matrix::Matrix::operator() */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_operator___2(tc_gen_Matrix_handle self, uint64_t a0, uint64_t a1) {
  /* 无法映射：termchart::math::matrix::Matrix::operator() */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_operator_(tc_gen_Matrix_handle self, void * a0) {
  /* 无法映射：termchart::math::matrix::Matrix::operator+ */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_operator__2(tc_gen_Matrix_handle self, void * a0) {
  /* 无法映射：termchart::math::matrix::Matrix::operator- */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_operator__3(tc_gen_Matrix_handle self, void * a0) {
  /* 无法映射：termchart::math::matrix::Matrix::operator* */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_transposed(tc_gen_Matrix_handle self) {
  /* 无法映射：termchart::math::matrix::Matrix::transposed */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_rows(tc_gen_Matrix_handle self) {
  /* 无法映射：termchart::math::matrix::Matrix::rows */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Matrix_cols(tc_gen_Matrix_handle self) {
  /* 无法映射：termchart::math::matrix::Matrix::cols */
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Aabb2_expand(tc_gen_Aabb2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Aabb2::expand */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Aabb2_contains(tc_gen_Aabb2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Aabb2::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Aabb2_intersects(tc_gen_Aabb2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Aabb2::intersects */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Aabb2_center(tc_gen_Aabb2_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Aabb2 *>(self)->center();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Segment2_length(tc_gen_Segment2_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Segment2 *>(self)->length();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Segment2_closest_point(tc_gen_Segment2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Segment2::closest_point */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Segment2_distance(tc_gen_Segment2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Segment2::distance */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_intersects(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::math::geom::::intersects */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Circle_contains(tc_gen_Circle_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Circle::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Circle_bounds(tc_gen_Circle_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Circle *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Circle_circumference(tc_gen_Circle_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Circle *>(self)->circumference();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Circle_area(tc_gen_Circle_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Circle *>(self)->area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_intersects_2(void * a0, void * a1) {
  /* 无法映射：termchart::math::geom::::intersects */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Ellipse_valid(tc_gen_Ellipse_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Ellipse *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Ellipse_contains(tc_gen_Ellipse_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Ellipse::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Ellipse_bounds(tc_gen_Ellipse_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Ellipse *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Ellipse_at(tc_gen_Ellipse_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Ellipse *>(self)->at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arc_length(tc_gen_Arc_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Arc *>(self)->length();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arc_sector_area(tc_gen_Arc_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Arc *>(self)->sector_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arc_segment_area(tc_gen_Arc_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Arc *>(self)->segment_area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Arc_sample(tc_gen_Arc_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Arc *>(self)->sample(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sample_ellipse_arc(void * a0, double a1, double a2, uint64_t a3) {
  /* 无法映射：termchart::math::geom::::sample_ellipse_arc */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bezier2(void * a0, void * a1, void * a2, double a3) {
  /* 无法映射：termchart::math::geom::::bezier2 */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bezier3(void * a0, void * a1, void * a2, void * a3, double a4) {
  /* 无法映射：termchart::math::geom::::bezier3 */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bezier2_derivative(void * a0, void * a1, void * a2, double a3) {
  /* 无法映射：termchart::math::geom::::bezier2_derivative */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bezier2_bounds(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::math::geom::::bezier2_bounds */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bezier_length(void * a0, void * a1, void * a2, uint64_t a3) {
  /* 无法映射：termchart::math::geom::::bezier_length */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plane2_signed_distance(tc_gen_Plane2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Plane2::signed_distance */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Plane2_project(tc_gen_Plane2_handle self, void * a0) {
  /* 无法映射：termchart::math::geom::Plane2::project */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_signed_area(void * a0) {
  /* 无法映射：termchart::math::geom::::signed_area */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_polygon_area(void * a0) {
  /* 无法映射：termchart::math::geom::::polygon_area */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_centroid(void * a0) {
  /* 无法映射：termchart::math::geom::::centroid */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_point_in_polygon(void * a0, void * a1) {
  /* 无法映射：termchart::math::geom::::point_in_polygon */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Ray2_at(tc_gen_Ray2_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::geom::Ray2 *>(self)->at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_intersects_3(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::math::geom::::intersects */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_catmull_rom(void * a0, void * a1, void * a2, void * a3, double a4) {
  /* 无法映射：termchart::math::geom::::catmull_rom */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hermite(void * a0, void * a1, void * a2, void * a3, double a4) {
  /* 无法映射：termchart::math::geom::::hermite */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rng_Rng_2(uint64_t a0, tc_gen_Rng_handle *out) {
  try {
    auto *p = new termchart::math::random::Rng(static_cast<uint64_t>(a0));
    *out = reinterpret_cast<tc_gen_Rng_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_next_u64(tc_gen_Rng_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->next_u64();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_uniform_real(tc_gen_Rng_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->uniform_real(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_uniform_int(tc_gen_Rng_handle self, int64_t a0, int64_t a1) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->uniform_int(static_cast<int64_t>(a0), static_cast<int64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_gaussian(tc_gen_Rng_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->gaussian(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_exponential(tc_gen_Rng_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->exponential(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_poisson(tc_gen_Rng_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->poisson(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rng_seed(tc_gen_Rng_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::math::random::Rng *>(self)->seed(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sample_disk(void * a0, double a1) {
  /* 无法映射：termchart::math::random::::sample_disk */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sample_annulus(void * a0, double a1, double a2) {
  /* 无法映射：termchart::math::random::::sample_annulus */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sample_sphere(void * a0) {
  /* 无法映射：termchart::math::random::::sample_sphere */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sample_hemisphere(void * a0) {
  /* 无法映射：termchart::math::random::::sample_hemisphere */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sample_polygon(void * a0, void * a1) {
  /* 无法映射：termchart::math::random::::sample_polygon */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_mean(const double * a0_data, size_t a0_size) {
  try {
    (void)termchart::math::mean(std::span<const double>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sum(const double * a0_data, size_t a0_size) {
  try {
    (void)termchart::math::sum(std::span<const double>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_median(const double * a0_data, size_t a0_size) {
  try {
    (void)termchart::math::median(std::span<const double>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_variance(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::variance(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_stddev(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::stddev(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_covariance(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, double a2) {
  try {
    (void)termchart::math::covariance(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_covariance_matrix(const double * a0_data, size_t a0_size, uint64_t a1, uint64_t a2, double * a3_data, size_t a3_size, double a4) {
  try {
    (void)termchart::math::covariance_matrix(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<uint64_t>(a2), std::span<double>(a3_data, a3_size), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_pearson(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size) {
  try {
    (void)termchart::math::pearson(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_quantile_of(void * a0, double a1) {
  /* 无法映射：termchart::math::detail_stats::::quantile_of */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_quickselect(double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::math::quickselect(std::span<double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_quantile(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::quantile(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TukeyFence_contains(tc_gen_TukeyFence_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::TukeyFence *>(self)->contains(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_tukey_fence(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::tukey_fence(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_linear_fit(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size) {
  try {
    (void)termchart::math::stats::linear_fit(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_r_squared(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, void * a2) {
  /* 无法映射：termchart::math::stats::::r_squared */
  (void)a0_data;
  (void)a0_size;
  (void)a1_data;
  (void)a1_size;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_polynomial_fit(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, uint64_t a2) {
  try {
    (void)termchart::math::stats::polynomial_fit(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_moving_average(const double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::math::stats::moving_average(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_gaussian_smooth(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::stats::gaussian_smooth(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_median_filter(const double * a0_data, size_t a0_size, uint64_t a1) {
  try {
    (void)termchart::math::stats::median_filter(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Histogram_total(tc_gen_Histogram_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::stats::Histogram *>(self)->total();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Histogram_density(tc_gen_Histogram_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::stats::Histogram *>(self)->density();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_histogram_2(const double * a0_data, size_t a0_size, uint64_t a1, double a2, double a3) {
  try {
    (void)termchart::math::stats::histogram(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_sturges_bins(uint64_t a0) {
  try {
    (void)termchart::math::stats::sturges_bins(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_histogram_auto(const double * a0_data, size_t a0_size) {
  try {
    (void)termchart::math::stats::histogram_auto(std::span<const double>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_linear_at(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, double a2) {
  try {
    (void)termchart::math::linear_at(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CubicSpline_CubicSpline(tc_gen_CubicSpline_handle *out) {
  try {
    auto *p = new termchart::math::CubicSpline();
    *out = reinterpret_cast<tc_gen_CubicSpline_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CubicSpline_CubicSpline_2(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, tc_gen_CubicSpline_handle *out) {
  try {
    auto *p = new termchart::math::CubicSpline(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    *out = reinterpret_cast<tc_gen_CubicSpline_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CubicSpline_valid(tc_gen_CubicSpline_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::CubicSpline *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CubicSpline_size(tc_gen_CubicSpline_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::CubicSpline *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CubicSpline_at(tc_gen_CubicSpline_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::CubicSpline *>(self)->at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PchipSpline_PchipSpline(tc_gen_PchipSpline_handle *out) {
  try {
    auto *p = new termchart::math::PchipSpline();
    *out = reinterpret_cast<tc_gen_PchipSpline_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PchipSpline_PchipSpline_2(const double * a0_data, size_t a0_size, const double * a1_data, size_t a1_size, tc_gen_PchipSpline_handle *out) {
  try {
    auto *p = new termchart::math::PchipSpline(std::span<const double>(a0_data, a0_size), std::span<const double>(a1_data, a1_size));
    *out = reinterpret_cast<tc_gen_PchipSpline_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PchipSpline_valid(tc_gen_PchipSpline_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::PchipSpline *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PchipSpline_size(tc_gen_PchipSpline_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::PchipSpline *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_PchipSpline_at(tc_gen_PchipSpline_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::math::PchipSpline *>(self)->at(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_smooth_step(double a0, double a1, double a2) {
  try {
    (void)termchart::math::smooth_step(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_catmull_rom_2(double a0, double a1, double a2, double a3, double a4) {
  try {
    (void)termchart::math::catmull_rom(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_catmull_rom_3(void * a0, void * a1, void * a2, void * a3, double a4) {
  /* 无法映射：termchart::math::::catmull_rom */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_quadratic_bezier(double a0, double a1, double a2, double a3) {
  try {
    (void)termchart::math::quadratic_bezier(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_quadratic_bezier_2(void * a0, void * a1, void * a2, double a3) {
  /* 无法映射：termchart::math::::quadratic_bezier */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_cubic_bezier(double a0, double a1, double a2, double a3, double a4) {
  try {
    (void)termchart::math::cubic_bezier(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cubic_bezier_2(void * a0, void * a1, void * a2, void * a3, double a4) {
  /* 无法映射：termchart::math::::cubic_bezier */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bilinear(const double * a0_data, size_t a0_size, uint64_t a1, uint64_t a2, double a3, double a4) {
  try {
    (void)termchart::math::interpolate2d::bilinear(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<uint64_t>(a2), static_cast<double>(a3), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cubic1d(double a0, double a1, double a2, double a3, double a4) {
  try {
    (void)termchart::math::interpolate2d::cubic1d(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_bicubic(const double * a0_data, size_t a0_size, uint64_t a1, uint64_t a2, double a3, double a4) {
  try {
    (void)termchart::math::interpolate2d::bicubic(std::span<const double>(a0_data, a0_size), static_cast<uint64_t>(a1), static_cast<uint64_t>(a2), static_cast<double>(a3), static_cast<double>(a4));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_next_pow2(uint64_t a0) {
  try {
    (void)termchart::math::next_pow2(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_fft(double * a0_data, size_t a0_size, double * a1_data, size_t a1_size, uint8_t a2) {
  try {
    (void)termchart::math::fft(std::span<double>(a0_data, a0_size), std::span<double>(a1_data, a1_size), static_cast<uint8_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_derivative(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::signal::derivative(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cumulative_integral(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::signal::cumulative_integral(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_total_integral(const double * a0_data, size_t a0_size, double a1) {
  try {
    (void)termchart::math::signal::total_integral(std::span<const double>(a0_data, a0_size), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_window_value(int32_t a0, uint64_t a1, uint64_t a2) {
  try {
    (void)termchart::math::signal::window_value(static_cast<termchart::math::signal::WindowType>(a0), static_cast<uint64_t>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_window(int32_t a0, uint64_t a1) {
  try {
    (void)termchart::math::signal::window(static_cast<termchart::math::signal::WindowType>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_grid_plane(uint64_t a0, uint64_t a1, double a2, double a3) {
  try {
    (void)termchart::math::mesh::grid_plane(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_uv_sphere(uint64_t a0, uint64_t a1, double a2) {
  try {
    (void)termchart::math::mesh::uv_sphere(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cylinder(uint64_t a0, double a1, double a2) {
  try {
    (void)termchart::math::mesh::cylinder(static_cast<uint64_t>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_torus(uint64_t a0, uint64_t a1, double a2, double a3) {
  try {
    (void)termchart::math::mesh::torus(static_cast<uint64_t>(a0), static_cast<uint64_t>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MeshLoad_ok(tc_gen_MeshLoad_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::MeshLoad *>(self)->ok();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_TokenReader(void * a0, tc_gen_TokenReader_handle *out) {
  /* 无法映射：termchart::math::mesh::detail::TokenReader::TokenReader */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TokenReader_eof(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->eof();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_skip_spaces(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->skip_spaces();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_skip_line(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->skip_line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_token(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->token();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_token_on_line(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->token_on_line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_rest_of_line(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->rest_of_line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_read_double(tc_gen_TokenReader_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::TokenReader::read_double */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TokenReader_read_int(tc_gen_TokenReader_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::TokenReader::read_int */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TokenReader_consume_line(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->consume_line();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_set_position(tc_gen_TokenReader_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->set_position(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TokenReader_position(tc_gen_TokenReader_handle self) {
  try {
    (void)reinterpret_cast<termchart::math::mesh::detail::TokenReader *>(self)->position();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_read_u32_le(const uint8_t * a0) {
  try {
    (void)termchart::math::mesh::detail::read_u32_le(reinterpret_cast<const unsigned char *>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_read_f32_le(const uint8_t * a0) {
  try {
    (void)termchart::math::mesh::detail::read_f32_le(reinterpret_cast<const unsigned char *>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_append_fan(void * a0, void * a1) {
  /* 无法映射：termchart::math::mesh::detail::::append_fan */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_load_obj(void * a0) {
  /* 无法映射：termchart::math::mesh::::load_obj */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_write_obj(void * a0) {
  /* 无法映射：termchart::math::mesh::::write_obj */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_load_ply(void * a0) {
  /* 无法映射：termchart::math::mesh::::load_ply */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_load_stl(void * a0) {
  /* 无法映射：termchart::math::mesh::::load_stl */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_triangle_area2(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::math::mesh::detail::::triangle_area2 */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CellKey_operator__(tc_gen_CellKey_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::CellKey::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CellKeyHash_operator__(tc_gen_CellKeyHash_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::CellKeyHash::operator() */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_directed_edge(uint32_t a0, uint32_t a1) {
  try {
    (void)termchart::math::mesh::detail::directed_edge(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_undirected_edge(uint32_t a0, uint32_t a1) {
  try {
    (void)termchart::math::mesh::detail::undirected_edge(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_weld_vertices(void * a0, double a1) {
  /* 无法映射：termchart::math::mesh::::weld_vertices */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_remove_degenerate_faces(void * a0, double a1) {
  /* 无法映射：termchart::math::mesh::::remove_degenerate_faces */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_remove_duplicate_faces(void * a0) {
  /* 无法映射：termchart::math::mesh::::remove_duplicate_faces */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_orient_faces_consistently(void * a0) {
  /* 无法映射：termchart::math::mesh::::orient_faces_consistently */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fill_holes(void * a0, uint64_t a1, uint64_t * a2) {
  /* 无法映射：termchart::math::mesh::::fill_holes */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compact_mesh(void * a0) {
  /* 无法映射：termchart::math::mesh::::compact_mesh */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_repair_mesh(void * a0, void * a1) {
  /* 无法映射：termchart::math::mesh::::repair_mesh */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Quadric_add_plane(tc_gen_Quadric_handle self, void * a0, double a1, double a2) {
  /* 无法映射：termchart::math::mesh::detail::Quadric::add_plane */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Quadric_add(tc_gen_Quadric_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::Quadric::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Quadric_error(tc_gen_Quadric_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::Quadric::error */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_optimal_position(void * a0, void * a1) {
  /* 无法映射：termchart::math::mesh::detail::::optimal_position */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EdgeCandidate_operator_(tc_gen_EdgeCandidate_handle self, void * a0) {
  /* 无法映射：termchart::math::mesh::detail::EdgeCandidate::operator< */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_simplify_qem(void * a0, uint64_t a1, double a2) {
  /* 无法映射：termchart::math::mesh::::simplify_qem */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compute_normals(void * a0) {
  /* 无法映射：termchart::math::mesh::::compute_normals */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_compute_tangents(void * a0) {
  /* 无法映射：termchart::math::mesh::::compute_tangents */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_bounds_xy(void * a0) {
  /* 无法映射：termchart::math::mesh::::bounds_xy */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_remove_degenerate(void * a0) {
  /* 无法映射：termchart::math::mesh::::remove_degenerate */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_srgb_to_linear(double a0) {
  try {
    (void)termchart::math::srgb_to_linear(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_linear_to_srgb(double a0) {
  try {
    (void)termchart::math::linear_to_srgb(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_srgb8_to_linear_table(void) {
  try {
    (void)termchart::math::srgb8_to_linear_table();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_srgb8_to_linear(uint8_t a0) {
  try {
    (void)termchart::math::srgb8_to_linear(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_linear_to_srgb8(double a0) {
  try {
    (void)termchart::math::linear_to_srgb8(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_clamp01(double a0) {
  try {
    (void)termchart::math::detail::clamp01(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_normalize_hue(double a0) {
  try {
    (void)termchart::math::detail::normalize_hue(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_to_byte(double a0) {
  try {
    (void)termchart::math::detail::to_byte(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_absd(double a0) {
  try {
    (void)termchart::math::detail::absd(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_hsv_to_rgb(double a0, double a1, double a2) {
  try {
    (void)termchart::math::hsv_to_rgb(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rgb_to_hsv(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::math::::rgb_to_hsv */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hsl_to_rgb(double a0, double a1, double a2) {
  try {
    (void)termchart::math::hsl_to_rgb(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rgb_to_hsl(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::math::::rgb_to_hsl */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_lab_f(double a0) {
  try {
    (void)termchart::math::detail::lab_f(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_lab_f_inv(double a0) {
  try {
    (void)termchart::math::detail::lab_f_inv(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rgb_to_lab(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::math::::rgb_to_lab */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_lab_to_rgb(double a0, double a1, double a2) {
  try {
    (void)termchart::math::lab_to_rgb(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_clip3(int32_t a0, int32_t a1, int32_t a2) {
  try {
    (void)termchart::media::encoder::gpa::clip3(static_cast<int32_t>(a0), static_cast<int32_t>(a1), static_cast<int32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_clip_pixel(int32_t a0) {
  try {
    (void)termchart::media::encoder::gpa::clip_pixel(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_reverse_bits(uint32_t a0, int32_t a1) {
  try {
    (void)termchart::media::encoder::gpa::reverse_bits(static_cast<uint32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ssd(const uint8_t * a0, const uint8_t * a1, uint64_t a2) {
  try {
    (void)termchart::media::encoder::gpa::ssd(reinterpret_cast<const unsigned char *>(a0), reinterpret_cast<const unsigned char *>(a1), static_cast<uint64_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IEncoder__IEncoder(tc_gen_IEncoder_handle self) {
  try {
    delete reinterpret_cast<termchart::media::IEncoder *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IEncoder_encode(tc_gen_IEncoder_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::media::IEncoder::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_IEncoder_name(tc_gen_IEncoder_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IEncoder *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EncoderRegistry_instance(tc_gen_EncoderRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::EncoderRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EncoderRegistry_register_encoder(tc_gen_EncoderRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::media::EncoderRegistry::register_encoder */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EncoderRegistry_create(tc_gen_EncoderRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::EncoderRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EncoderRegistry_has(tc_gen_EncoderRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::EncoderRegistry::has */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EncoderRegistry_names(tc_gen_EncoderRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::EncoderRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_EncoderRegistry_EncoderRegistry(void * a0, tc_gen_EncoderRegistry_handle *out) {
  /* 无法映射：termchart::media::EncoderRegistry::EncoderRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_EncoderRegistry_operator_(tc_gen_EncoderRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::EncoderRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_decode_bmp(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::decode_bmp(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_decode_bmp_2(void * a0) {
  /* 无法映射：termchart::media::image::::decode_bmp */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_decode_bmp_3(void * a0) {
  /* 无法映射：termchart::media::image::::decode_bmp */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FloatField_FloatField(tc_gen_FloatField_handle *out) {
  try {
    auto *p = new termchart::media::image::FloatField();
    *out = reinterpret_cast<tc_gen_FloatField_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_FloatField_2(uint32_t a0, uint32_t a1, float a2, tc_gen_FloatField_handle *out) {
  try {
    auto *p = new termchart::media::image::FloatField(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<float>(a2));
    *out = reinterpret_cast<tc_gen_FloatField_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_resize(tc_gen_FloatField_handle self, uint32_t a0, uint32_t a1, float a2) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->resize(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<float>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_width(tc_gen_FloatField_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_height(tc_gen_FloatField_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_empty(tc_gen_FloatField_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_at(tc_gen_FloatField_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_at_2(tc_gen_FloatField_handle self, uint32_t a0, uint32_t a1) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->at(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_set(tc_gen_FloatField_handle self, uint32_t a0, uint32_t a1, float a2) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->set(static_cast<uint32_t>(a0), static_cast<uint32_t>(a1), static_cast<float>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_fill(tc_gen_FloatField_handle self, float a0) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->fill(static_cast<float>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FloatField_data(tc_gen_FloatField_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::image::FloatField *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_luminance_field(void * a0) {
  /* 无法映射：termchart::media::image::::luminance_field */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_luminance_field_2(void * a0, uint32_t a1, uint32_t a2) {
  /* 无法映射：termchart::media::image::::luminance_field */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_field_to_bitmap(void * a0, void * a1, void * a2, double a3, uint8_t a4) {
  /* 无法映射：termchart::media::image::::field_to_bitmap */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sniff_image_format(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::sniff_image_format(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_image_format_name(int32_t a0) {
  try {
    (void)termchart::media::image::image_format_name(static_cast<termchart::media::image::DetectedFormat>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_decode_image(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::decode_image(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_decode_image_2(void * a0) {
  /* 无法映射：termchart::media::image::::decode_image */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_gif(void * a0, void * a1) {
  /* 无法映射：termchart::media::image::::encode_gif */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_h264_annexb(void * a0, void * a1) {
  /* 无法映射：termchart::media::image::::encode_h264_annexb */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_hevc_annexb(void * a0, void * a1) {
  /* 无法映射：termchart::media::image::::encode_hevc_annexb */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_jpeg(void * a0, int32_t a1) {
  /* 无法映射：termchart::media::image::::encode_jpeg */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encode_mp4(void * a0, void * a1) {
  /* 无法映射：termchart::media::image::::encode_mp4 */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_decode_png(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::decode_png(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_decode_png_2(void * a0) {
  /* 无法映射：termchart::media::image::::decode_png */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_crc32(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::crc32(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_adler32(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::adler32(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_encode_png(void * a0) {
  /* 无法映射：termchart::media::image::::encode_png */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfMetrics_line_height(tc_gen_TtfMetrics_handle self) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfMetrics *>(self)->line_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_load(tc_gen_TtfFont_handle self, const uint8_t * a0, uint64_t a1) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->load(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_load_2(tc_gen_TtfFont_handle self, void * a0) {
  /* 无法映射：termchart::font::parse::TtfFont::load */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont_load_3(tc_gen_TtfFont_handle self, void * a0) {
  /* 无法映射：termchart::font::parse::TtfFont::load */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont_TtfFont(tc_gen_TtfFont_handle *out) {
  try {
    auto *p = new termchart::font::parse::TtfFont();
    *out = reinterpret_cast<tc_gen_TtfFont_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_TtfFont_2(void * a0, tc_gen_TtfFont_handle *out) {
  /* 无法映射：termchart::font::parse::TtfFont::TtfFont */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont_operator_(tc_gen_TtfFont_handle self, void * a0) {
  /* 无法映射：termchart::font::parse::TtfFont::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont_TtfFont_3(void * a0, tc_gen_TtfFont_handle *out) {
  /* 无法映射：termchart::font::parse::TtfFont::TtfFont */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont_operator__2(tc_gen_TtfFont_handle self, void * a0) {
  /* 无法映射：termchart::font::parse::TtfFont::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TtfFont__TtfFont(tc_gen_TtfFont_handle self) {
  try {
    delete reinterpret_cast<termchart::font::parse::TtfFont *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_metrics(tc_gen_TtfFont_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->metrics(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_glyph(tc_gen_TtfFont_handle self, uint32_t a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->glyph(static_cast<uint32_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_advance(tc_gen_TtfFont_handle self, uint32_t a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->advance(static_cast<uint32_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_valid(tc_gen_TtfFont_handle self) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_units_per_em(tc_gen_TtfFont_handle self) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->units_per_em();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_glyph_count(tc_gen_TtfFont_handle self) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->glyph_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_glyph_index(tc_gen_TtfFont_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->glyph_index(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_advance_units(tc_gen_TtfFont_handle self, uint16_t a0) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->advance_units(static_cast<uint16_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_identity(tc_gen_TtfFont_handle self) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->identity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TtfFont_glyph_outline(tc_gen_TtfFont_handle self, uint32_t a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::font::parse::TtfFont *>(self)->glyph_outline(static_cast<uint32_t>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_decode_webp(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::media::image::decode_webp(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_encode_webp(void * a0, void * a1) {
  /* 无法映射：termchart::media::image::::encode_webp */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_IByteSink__IByteSink(tc_gen_IByteSink_handle self) {
  try {
    delete reinterpret_cast<termchart::media::IByteSink *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IByteSink_write(tc_gen_IByteSink_handle self, void * a0) {
  /* 无法映射：termchart::media::IByteSink::write */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_IByteSink_tell(tc_gen_IByteSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IByteSink *>(self)->tell();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IByteSink_seek(tc_gen_IByteSink_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::media::IByteSink *>(self)->seek(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IByteSink_empty(tc_gen_IByteSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IByteSink *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_FileSink(void * a0, tc_gen_FileSink_handle *out) {
  /* 无法映射：termchart::media::FileSink::FileSink */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileSink__FileSink(tc_gen_FileSink_handle self) {
  try {
    delete reinterpret_cast<termchart::media::FileSink *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_write(tc_gen_FileSink_handle self, void * a0) {
  /* 无法映射：termchart::media::FileSink::write */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileSink_tell(tc_gen_FileSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::FileSink *>(self)->tell();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_seek(tc_gen_FileSink_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::media::FileSink *>(self)->seek(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_opened(tc_gen_FileSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::FileSink *>(self)->opened();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_error(tc_gen_FileSink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::FileSink *>(self)->error();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FileSink_FileSink_2(void * a0, tc_gen_FileSink_handle *out) {
  /* 无法映射：termchart::media::FileSink::FileSink */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FileSink_operator_(tc_gen_FileSink_handle self, void * a0) {
  /* 无法映射：termchart::media::FileSink::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemorySink_write(tc_gen_MemorySink_handle self, void * a0) {
  /* 无法映射：termchart::media::MemorySink::write */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MemorySink_tell(tc_gen_MemorySink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::MemorySink *>(self)->tell();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemorySink_seek(tc_gen_MemorySink_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::media::MemorySink *>(self)->seek(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemorySink_data(tc_gen_MemorySink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::MemorySink *>(self)->data();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MemorySink_clear(tc_gen_MemorySink_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::MemorySink *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IVideoMuxer__IVideoMuxer(tc_gen_IVideoMuxer_handle self) {
  try {
    delete reinterpret_cast<termchart::media::IVideoMuxer *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IVideoMuxer_kind(tc_gen_IVideoMuxer_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IVideoMuxer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IVideoMuxer_name(tc_gen_IVideoMuxer_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IVideoMuxer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IVideoMuxer_extension(tc_gen_IVideoMuxer_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::IVideoMuxer *>(self)->extension();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_IVideoMuxer_mux(tc_gen_IVideoMuxer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::media::IVideoMuxer::mux */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MuxerRegistry_instance(tc_gen_MuxerRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::MuxerRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MuxerRegistry_register_muxer(tc_gen_MuxerRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::media::MuxerRegistry::register_muxer */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MuxerRegistry_create(tc_gen_MuxerRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::MuxerRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MuxerRegistry_has(tc_gen_MuxerRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::MuxerRegistry::has */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MuxerRegistry_names(tc_gen_MuxerRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::media::MuxerRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_MuxerRegistry_MuxerRegistry(void * a0, tc_gen_MuxerRegistry_handle *out) {
  /* 无法映射：termchart::media::MuxerRegistry::MuxerRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_MuxerRegistry_operator_(tc_gen_MuxerRegistry_handle self, void * a0) {
  /* 无法映射：termchart::media::MuxerRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_register_all_builtin_codecs(void) {
  try {
    (void)termchart::media::register_all_builtin_codecs();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_encode_4(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::media::::encode */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_encoder(void * a0) {
  /* 无法映射：termchart::media::::has_encoder */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_encoder_names(void) {
  try {
    (void)termchart::media::encoder_names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_multiframe(void * a0) {
  /* 无法映射：termchart::media::::is_multiframe */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_extension_for(void * a0) {
  /* 无法映射：termchart::media::::extension_for */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_TcpSocket(tc_gen_TcpSocket_handle *out) {
  try {
    auto *p = new termchart::network::TcpSocket();
    *out = reinterpret_cast<tc_gen_TcpSocket_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TcpSocket__TcpSocket(tc_gen_TcpSocket_handle self) {
  try {
    delete reinterpret_cast<termchart::network::TcpSocket *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TcpSocket_TcpSocket_2(void * a0, tc_gen_TcpSocket_handle *out) {
  /* 无法映射：termchart::network::TcpSocket::TcpSocket */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_operator_(tc_gen_TcpSocket_handle self, void * a0) {
  /* 无法映射：termchart::network::TcpSocket::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_TcpSocket_3(void * a0, tc_gen_TcpSocket_handle *out) {
  /* 无法映射：termchart::network::TcpSocket::TcpSocket */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_operator__2(tc_gen_TcpSocket_handle self, void * a0) {
  /* 无法映射：termchart::network::TcpSocket::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_connect(tc_gen_TcpSocket_handle self, void * a0, uint16_t a1, void * a2) {
  /* 无法映射：termchart::network::TcpSocket::connect */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TcpSocket_read(tc_gen_TcpSocket_handle self, char * a0_data, size_t a0_size) {
  try {
    (void)reinterpret_cast<termchart::network::TcpSocket *>(self)->read(std::span<char>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TcpSocket_write(tc_gen_TcpSocket_handle self, const char * a0_data, size_t a0_size) {
  try {
    (void)reinterpret_cast<termchart::network::TcpSocket *>(self)->write(std::span<const char>(a0_data, a0_size));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TcpSocket_close(tc_gen_TcpSocket_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::TcpSocket *>(self)->close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TcpSocket_valid(tc_gen_TcpSocket_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::TcpSocket *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Uri_parse(tc_gen_Uri_handle self, void * a0) {
  /* 无法映射：termchart::network::http::Uri::parse */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Uri_default_port(tc_gen_Uri_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::http::Uri *>(self)->default_port();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Response_header(tc_gen_Response_handle self, void * a0) {
  /* 无法映射：termchart::network::http::Response::header */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Response_content_type(tc_gen_Response_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::http::Response *>(self)->content_type();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_execute(void * a0, void * a1) {
  /* 无法映射：termchart::network::http::::execute */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_get(void * a0, void * a1) {
  /* 无法映射：termchart::network::http::::get */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsBackend__TlsBackend(tc_gen_TlsBackend_handle self) {
  try {
    delete reinterpret_cast<termchart::network::tls::TlsBackend *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsBackend_handshake(tc_gen_TlsBackend_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::network::tls::TlsBackend::handshake */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsBackend_read(tc_gen_TlsBackend_handle self, void * a0, char * a1_data, size_t a1_size) {
  /* 无法映射：termchart::network::tls::TlsBackend::read */
  (void)a0;
  (void)a1_data;
  (void)a1_size;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsBackend_write(tc_gen_TlsBackend_handle self, void * a0, const char * a1_data, size_t a1_size) {
  /* 无法映射：termchart::network::tls::TlsBackend::write */
  (void)a0;
  (void)a1_data;
  (void)a1_size;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsBackend_shutdown(tc_gen_TlsBackend_handle self, void * a0) {
  /* 无法映射：termchart::network::tls::TlsBackend::shutdown */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsBackend_name(tc_gen_TlsBackend_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::tls::TlsBackend *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsRegistry_instance(tc_gen_TlsRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::tls::TlsRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsRegistry_TlsRegistry(void * a0, tc_gen_TlsRegistry_handle *out) {
  /* 无法映射：termchart::network::tls::TlsRegistry::TlsRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_operator_(tc_gen_TlsRegistry_handle self, void * a0) {
  /* 无法映射：termchart::network::tls::TlsRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_TlsRegistry_2(void * a0, tc_gen_TlsRegistry_handle *out) {
  /* 无法映射：termchart::network::tls::TlsRegistry::TlsRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_operator__2(tc_gen_TlsRegistry_handle self, void * a0) {
  /* 无法映射：termchart::network::tls::TlsRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_register_backend(tc_gen_TlsRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::network::tls::TlsRegistry::register_backend */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_supports(tc_gen_TlsRegistry_handle self, void * a0) {
  /* 无法映射：termchart::network::tls::TlsRegistry::supports */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TlsRegistry_names(tc_gen_TlsRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::tls::TlsRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsRegistry_size(tc_gen_TlsRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::tls::TlsRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsRegistry_empty(tc_gen_TlsRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::network::tls::TlsRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TlsRegistry_create(tc_gen_TlsRegistry_handle self, void * a0) {
  /* 无法映射：termchart::network::tls::TlsRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_create_backend(void) {
  try {
    (void)termchart::network::tls::schannel::create_backend();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_register_backend(void) {
  try {
    (void)termchart::network::tls::schannel::register_backend();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_credentials_available(void) {
  try {
    (void)termchart::network::tls::schannel::credentials_available();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DynamicLibrary_DynamicLibrary(tc_gen_DynamicLibrary_handle *out) {
  try {
    auto *p = new termchart::plugin::DynamicLibrary();
    *out = reinterpret_cast<tc_gen_DynamicLibrary_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DynamicLibrary__DynamicLibrary(tc_gen_DynamicLibrary_handle self) {
  try {
    delete reinterpret_cast<termchart::plugin::DynamicLibrary *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DynamicLibrary_DynamicLibrary_2(void * a0, tc_gen_DynamicLibrary_handle *out) {
  /* 无法映射：termchart::plugin::DynamicLibrary::DynamicLibrary */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DynamicLibrary_operator_(tc_gen_DynamicLibrary_handle self, void * a0) {
  /* 无法映射：termchart::plugin::DynamicLibrary::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DynamicLibrary_DynamicLibrary_3(void * a0, tc_gen_DynamicLibrary_handle *out) {
  /* 无法映射：termchart::plugin::DynamicLibrary::DynamicLibrary */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DynamicLibrary_operator__2(tc_gen_DynamicLibrary_handle self, void * a0) {
  /* 无法映射：termchart::plugin::DynamicLibrary::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DynamicLibrary_open(tc_gen_DynamicLibrary_handle self, void * a0) {
  /* 无法映射：termchart::plugin::DynamicLibrary::open */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_DynamicLibrary_symbol(tc_gen_DynamicLibrary_handle self, const char * a0) {
  try {
    (void)reinterpret_cast<termchart::plugin::DynamicLibrary *>(self)->symbol(reinterpret_cast<const char *>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DynamicLibrary_is_open(tc_gen_DynamicLibrary_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::DynamicLibrary *>(self)->is_open();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_DynamicLibrary_close(tc_gen_DynamicLibrary_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::DynamicLibrary *>(self)->close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_read_manifest(void * a0) {
  /* 无法映射：termchart::plugin::::read_manifest */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartPlugin_ChartPlugin(void * a0, void * a1, void * a2, tc_gen_ChartPlugin_handle *out) {
  /* 无法映射：termchart::plugin::ChartPlugin::ChartPlugin */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ChartPlugin_manifest(tc_gen_ChartPlugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::ChartPlugin *>(self)->manifest();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartPlugin_on_load(tc_gen_ChartPlugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::ChartPlugin *>(self)->on_load();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ChartPlugin_create_chart(tc_gen_ChartPlugin_handle self) {
  try {
    (void)reinterpret_cast<termchart::plugin::ChartPlugin *>(self)->create_chart();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_register_chart_plugin(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::plugin::::register_chart_plugin */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_add_static(void * a0) {
  /* 无法映射：termchart::plugin::::add_static */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_load_static_plugins(void) {
  try {
    (void)termchart::plugin::load_static_plugins();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Protocol__Protocol(tc_gen_Protocol_handle self) {
  try {
    delete reinterpret_cast<termchart::protocol::Protocol *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Protocol_kind(tc_gen_Protocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::Protocol *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Protocol_name(tc_gen_Protocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::Protocol *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Protocol_encode(tc_gen_Protocol_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::protocol::Protocol::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_protocol_name(int32_t a0) {
  try {
    (void)termchart::protocol::protocol_name(static_cast<termchart::protocol::ProtocolKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_pick_protocol(void * a0) {
  /* 无法映射：termchart::protocol::::pick_protocol */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_detect_protocol_caps(void) {
  try {
    (void)termchart::protocol::detect_protocol_caps();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockProtocol_kind(tc_gen_HalfBlockProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::HalfBlockProtocol *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockProtocol_name(tc_gen_HalfBlockProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::HalfBlockProtocol *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockProtocol_encode(tc_gen_HalfBlockProtocol_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::protocol::HalfBlockProtocol::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Iterm2Inline_kind(tc_gen_Iterm2Inline_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::Iterm2Inline *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Iterm2Inline_name(tc_gen_Iterm2Inline_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::Iterm2Inline *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Iterm2Inline_encode(tc_gen_Iterm2Inline_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::protocol::Iterm2Inline::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_KittyProtocol_kind(tc_gen_KittyProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::KittyProtocol *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_KittyProtocol_name(tc_gen_KittyProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::KittyProtocol *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_KittyProtocol_encode(tc_gen_KittyProtocol_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::protocol::KittyProtocol::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SixelProtocol_kind(tc_gen_SixelProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::SixelProtocol *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SixelProtocol_name(tc_gen_SixelProtocol_handle self) {
  try {
    (void)reinterpret_cast<termchart::protocol::SixelProtocol *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SixelProtocol_encode(tc_gen_SixelProtocol_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::protocol::SixelProtocol::encode */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rasterizer__Rasterizer(tc_gen_Rasterizer_handle self) {
  try {
    delete reinterpret_cast<termchart::raster::Rasterizer *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rasterizer_rasterize(tc_gen_Rasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::Rasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Rasterizer_subpixel_width(tc_gen_Rasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::Rasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rasterizer_subpixel_height(tc_gen_Rasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::Rasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rasterizer_kind(tc_gen_Rasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::Rasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Rasterizer_name(tc_gen_Rasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::Rasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_rasterize(void * a0, int32_t a1, void * a2) {
  /* 无法映射：termchart::raster::::rasterize */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_raster_name(int32_t a0) {
  try {
    (void)termchart::raster::raster_name(static_cast<termchart::raster::RasterKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AsciiRasterizer_rasterize(tc_gen_AsciiRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::AsciiRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_AsciiRasterizer_subpixel_width(tc_gen_AsciiRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::AsciiRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AsciiRasterizer_subpixel_height(tc_gen_AsciiRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::AsciiRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AsciiRasterizer_kind(tc_gen_AsciiRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::AsciiRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_AsciiRasterizer_name(tc_gen_AsciiRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::AsciiRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_pick_raster(void * a0, int32_t a1) {
  /* 无法映射：termchart::raster::::pick_raster */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlockRasterizer_rasterize(tc_gen_BlockRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::BlockRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BlockRasterizer_subpixel_width(tc_gen_BlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BlockRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlockRasterizer_subpixel_height(tc_gen_BlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BlockRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlockRasterizer_kind(tc_gen_BlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BlockRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BlockRasterizer_name(tc_gen_BlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BlockRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BrailleRasterizer_rasterize(tc_gen_BrailleRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::BrailleRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BrailleRasterizer_subpixel_width(tc_gen_BrailleRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BrailleRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BrailleRasterizer_subpixel_height(tc_gen_BrailleRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BrailleRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BrailleRasterizer_kind(tc_gen_BrailleRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BrailleRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BrailleRasterizer_name(tc_gen_BrailleRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::BrailleRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockRasterizer_rasterize(tc_gen_HalfBlockRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::HalfBlockRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HalfBlockRasterizer_subpixel_width(tc_gen_HalfBlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::HalfBlockRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockRasterizer_subpixel_height(tc_gen_HalfBlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::HalfBlockRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockRasterizer_kind(tc_gen_HalfBlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::HalfBlockRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HalfBlockRasterizer_name(tc_gen_HalfBlockRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::HalfBlockRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QuadrantRasterizer_rasterize(tc_gen_QuadrantRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::QuadrantRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_QuadrantRasterizer_subpixel_width(tc_gen_QuadrantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::QuadrantRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QuadrantRasterizer_subpixel_height(tc_gen_QuadrantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::QuadrantRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QuadrantRasterizer_kind(tc_gen_QuadrantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::QuadrantRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_QuadrantRasterizer_name(tc_gen_QuadrantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::QuadrantRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_instance(tc_gen_RasterRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_RasterRegistry(void * a0, tc_gen_RasterRegistry_handle *out) {
  /* 无法映射：termchart::raster::RasterRegistry::RasterRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RasterRegistry_operator_(tc_gen_RasterRegistry_handle self, void * a0) {
  /* 无法映射：termchart::raster::RasterRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RasterRegistry_register_raster(tc_gen_RasterRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::RasterRegistry::register_raster */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RasterRegistry_supports_name(tc_gen_RasterRegistry_handle self, void * a0) {
  /* 无法映射：termchart::raster::RasterRegistry::supports_name */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RasterRegistry_create(tc_gen_RasterRegistry_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->create(static_cast<termchart::raster::RasterKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_create_2(tc_gen_RasterRegistry_handle self, void * a0) {
  /* 无法映射：termchart::raster::RasterRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_RasterRegistry_supports(tc_gen_RasterRegistry_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->supports(static_cast<termchart::raster::RasterKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_name(tc_gen_RasterRegistry_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->name(static_cast<termchart::raster::RasterKind>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_names(tc_gen_RasterRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_size(tc_gen_RasterRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_RasterRegistry_empty(tc_gen_RasterRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::RasterRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SextantRasterizer_subpixel_width(tc_gen_SextantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::SextantRasterizer *>(self)->subpixel_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SextantRasterizer_subpixel_height(tc_gen_SextantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::SextantRasterizer *>(self)->subpixel_height();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SextantRasterizer_kind(tc_gen_SextantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::SextantRasterizer *>(self)->kind();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SextantRasterizer_name(tc_gen_SextantRasterizer_handle self) {
  try {
    (void)reinterpret_cast<termchart::raster::SextantRasterizer *>(self)->name();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SextantRasterizer_rasterize(tc_gen_SextantRasterizer_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::raster::SextantRasterizer::rasterize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Compositor_composite(tc_gen_Compositor_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::render::Compositor::composite */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Compositor_composite_2(tc_gen_Compositor_handle self, void * a0) {
  /* 无法映射：termchart::render::Compositor::composite */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BandScale_BandScale(tc_gen_BandScale_handle *out) {
  /* 无法映射：termchart::scale::BandScale::BandScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BandScale_BandScale_2(uint64_t a0, double a1, double a2, double a3, tc_gen_BandScale_handle *out) {
  /* 无法映射：termchart::scale::BandScale::BandScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BandScale_set_categories(tc_gen_BandScale_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->set_categories(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_set_range(tc_gen_BandScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_set_padding(tc_gen_BandScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->set_padding(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_set_clamp(tc_gen_BandScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_forward(tc_gen_BandScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_inverse(tc_gen_BandScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_valid(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_domain_min(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_domain_max(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_range_min(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_range_max(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_band_width(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->band_width();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_categories(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->categories();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BandScale_clamped(tc_gen_BandScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::BandScale *>(self)->clamped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_CategoryScale(tc_gen_CategoryScale_handle *out) {
  /* 无法映射：termchart::scale::CategoryScale::CategoryScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CategoryScale_CategoryScale_2(uint64_t a0, double a1, double a2, tc_gen_CategoryScale_handle *out) {
  /* 无法映射：termchart::scale::CategoryScale::CategoryScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CategoryScale_set_categories(tc_gen_CategoryScale_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->set_categories(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_set_range(tc_gen_CategoryScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_set_clamp(tc_gen_CategoryScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_forward(tc_gen_CategoryScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_inverse(tc_gen_CategoryScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_valid(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_domain_min(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_domain_max(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_range_min(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_range_max(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_categories(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->categories();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CategoryScale_clamped(tc_gen_CategoryScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::CategoryScale *>(self)->clamped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_LogScale(tc_gen_LogScale_handle *out) {
  /* 无法映射：termchart::scale::LogScale::LogScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LogScale_LogScale_2(double a0, double a1, double a2, double a3, double a4, uint8_t a5, tc_gen_LogScale_handle *out) {
  /* 无法映射：termchart::scale::LogScale::LogScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_LogScale_set_domain(tc_gen_LogScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->set_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_set_range(tc_gen_LogScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_set_base(tc_gen_LogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->set_base(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_set_clamp(tc_gen_LogScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_forward(tc_gen_LogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_inverse(tc_gen_LogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_valid(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_domain_min(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_domain_max(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_range_min(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_range_max(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_LogScale_base(tc_gen_LogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::LogScale *>(self)->base();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_nice_number(double a0, uint8_t a1) {
  try {
    (void)termchart::scale::nice_number(static_cast<double>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_nice_step(double a0, int32_t a1) {
  try {
    (void)termchart::scale::nice_step(static_cast<double>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScaleRegistry_instance(tc_gen_ScaleRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::ScaleRegistry *>(self)->instance();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScaleRegistry_ScaleRegistry(void * a0, tc_gen_ScaleRegistry_handle *out) {
  /* 无法映射：termchart::scale::ScaleRegistry::ScaleRegistry */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScaleRegistry_operator_(tc_gen_ScaleRegistry_handle self, void * a0) {
  /* 无法映射：termchart::scale::ScaleRegistry::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScaleRegistry_register_scale(tc_gen_ScaleRegistry_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::scale::ScaleRegistry::register_scale */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScaleRegistry_create(tc_gen_ScaleRegistry_handle self, void * a0) {
  /* 无法映射：termchart::scale::ScaleRegistry::create */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScaleRegistry_supports(tc_gen_ScaleRegistry_handle self, void * a0) {
  /* 无法映射：termchart::scale::ScaleRegistry::supports */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScaleRegistry_names(tc_gen_ScaleRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::ScaleRegistry *>(self)->names();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScaleRegistry_size(tc_gen_ScaleRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::ScaleRegistry *>(self)->size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScaleRegistry_empty(tc_gen_ScaleRegistry_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::ScaleRegistry *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_SymLogScale(tc_gen_SymLogScale_handle *out) {
  /* 无法映射：termchart::scale::SymLogScale::SymLogScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SymLogScale_SymLogScale_2(double a0, double a1, double a2, double a3, double a4, uint8_t a5, tc_gen_SymLogScale_handle *out) {
  /* 无法映射：termchart::scale::SymLogScale::SymLogScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SymLogScale_set_domain(tc_gen_SymLogScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->set_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_set_range(tc_gen_SymLogScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_set_linthresh(tc_gen_SymLogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->set_linthresh(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_set_clamp(tc_gen_SymLogScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_transform(tc_gen_SymLogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->transform(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_forward(tc_gen_SymLogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_inverse(tc_gen_SymLogScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_valid(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_domain_min(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_domain_max(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_range_min(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_range_max(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_linthresh(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->linthresh();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SymLogScale_clamped(tc_gen_SymLogScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::SymLogScale *>(self)->clamped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_nice_ticks(double a0, double a1, int32_t a2) {
  try {
    (void)termchart::scale::nice_ticks(static_cast<double>(a0), static_cast<double>(a1), static_cast<int32_t>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ticks_for(void * a0, int32_t a1) {
  /* 无法映射：termchart::scale::::ticks_for */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_symlog_ticks(void * a0, int32_t a1) {
  /* 无法映射：termchart::scale::::symlog_ticks */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TimeScale_TimeScale(tc_gen_TimeScale_handle *out) {
  /* 无法映射：termchart::scale::TimeScale::TimeScale */
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TimeScale_TimeScale_2(double a0, double a1, double a2, double a3, uint8_t a4, tc_gen_TimeScale_handle *out) {
  /* 无法映射：termchart::scale::TimeScale::TimeScale */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_TimeScale_set_domain(tc_gen_TimeScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->set_domain(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_set_range(tc_gen_TimeScale_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->set_range(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_set_clamp(tc_gen_TimeScale_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->set_clamp(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_forward(tc_gen_TimeScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->forward(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_inverse(tc_gen_TimeScale_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->inverse(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_valid(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_domain_min(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->domain_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_domain_max(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->domain_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_range_min(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->range_min();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_range_max(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->range_max();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TimeScale_clamped(tc_gen_TimeScale_handle self) {
  try {
    (void)reinterpret_cast<termchart::scale::TimeScale *>(self)->clamped();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_scene_bounds(void * a0) {
  /* 无法映射：termchart::scene::::scene_bounds */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_query_da1(void) {
  try {
    (void)termchart::term::query_da1();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_query_da2(void) {
  try {
    (void)termchart::term::query_da2();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_parse_device_attributes(void * a0, void * a1) {
  /* 无法映射：termchart::term::::parse_device_attributes */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_da1_features(void * a0) {
  /* 无法映射：termchart::term::::da1_features */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_depth_of(void * a0) {
  /* 无法映射：termchart::term::::depth_of */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_apply_fallback(void * a0, void * a1) {
  /* 无法映射：termchart::term::::apply_fallback */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_apply_fallback_2(void * a0, void * a1) {
  /* 无法映射：termchart::term::::apply_fallback */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hyperlink_open(void * a0, void * a1) {
  /* 无法映射：termchart::term::::hyperlink_open */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_hyperlink_close(void) {
  try {
    (void)termchart::term::hyperlink_close();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_hyperlink(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::term::::hyperlink */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_set_mouse_mode(int32_t a0) {
  try {
    (void)termchart::term::set_mouse_mode(static_cast<termchart::term::MouseMode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_set_mouse_encoding(int32_t a0) {
  try {
    (void)termchart::term::set_mouse_encoding(static_cast<termchart::term::MouseEncoding>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_enable_mouse(int32_t a0, int32_t a1) {
  try {
    (void)termchart::term::enable_mouse(static_cast<termchart::term::MouseMode>(a0), static_cast<termchart::term::MouseEncoding>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_disable_mouse(int32_t a0, int32_t a1) {
  try {
    (void)termchart::term::disable_mouse(static_cast<termchart::term::MouseMode>(a0), static_cast<termchart::term::MouseEncoding>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_disable_all_mouse(int32_t a0) {
  try {
    (void)termchart::term::disable_all_mouse(static_cast<termchart::term::MouseEncoding>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_suspend(void * a0, void * a1) {
  /* 无法映射：termchart::term::::suspend */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_base64_encode(const uint8_t * a0, uint64_t a1) {
  try {
    (void)termchart::util::base64_encode(reinterpret_cast<const unsigned char *>(a0), static_cast<uint64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_base64_encode_2(void * a0) {
  /* 无法映射：termchart::util::::base64_encode */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_base64_decode(void * a0, void * a1) {
  /* 无法映射：termchart::util::::base64_decode */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_fopen_utf8(void * a0, const char * a1) {
  /* 无法映射：termchart::util::::fopen_utf8 */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_equirectangular(double a0, double a1) {
  try {
    (void)termchart::util::geo::equirectangular(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_web_mercator(double a0, double a1) {
  try {
    (void)termchart::util::geo::web_mercator(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_orthographic(double a0, double a1, double a2, double a3) {
  try {
    (void)termchart::util::geo::orthographic(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_lambert_cylindrical(double a0, double a1, double a2) {
  try {
    (void)termchart::util::geo::lambert_cylindrical(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_cross(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::::cross */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_signed_distance_to_line(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::::signed_distance_to_line */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_distance_to_segment(void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::::distance_to_segment */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_segments_cross_2(void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::util::::segments_cross */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_segment_intersection(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::util::::segment_intersection */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_polygon_area_2(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::polygon_area */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_polygon_centroid(void * a0, uint64_t a1) {
  /* 无法映射：termchart::util::::polygon_centroid */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_point_in_polygon_2(void * a0, void * a1, uint64_t a2) {
  /* 无法映射：termchart::util::::point_in_polygon */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_convex_hull(void * a0) {
  /* 无法映射：termchart::util::::convex_hull */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_monotonic_start(void) {
  try {
    (void)termchart::util::monotonic_start();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_now(void) {
  try {
    (void)termchart::util::now();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_seconds_since_start(void) {
  try {
    (void)termchart::util::seconds_since_start();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Stopwatch_Stopwatch(tc_gen_Stopwatch_handle *out) {
  try {
    auto *p = new termchart::util::Stopwatch();
    *out = reinterpret_cast<tc_gen_Stopwatch_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Stopwatch_restart(tc_gen_Stopwatch_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Stopwatch *>(self)->restart();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Stopwatch_elapsed_ms(tc_gen_Stopwatch_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Stopwatch *>(self)->elapsed_ms();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Stopwatch_elapsed_seconds(tc_gen_Stopwatch_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Stopwatch *>(self)->elapsed_seconds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_FrameTimer(double a0, tc_gen_FrameTimer_handle *out) {
  try {
    auto *p = new termchart::util::FrameTimer(static_cast<double>(a0));
    *out = reinterpret_cast<tc_gen_FrameTimer_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_tick(tc_gen_FrameTimer_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::FrameTimer *>(self)->tick();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_tick_at(tc_gen_FrameTimer_handle self, void * a0) {
  /* 无法映射：termchart::util::FrameTimer::tick_at */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_FrameTimer_delta_seconds(tc_gen_FrameTimer_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::FrameTimer *>(self)->delta_seconds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_fps(tc_gen_FrameTimer_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::FrameTimer *>(self)->fps();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_frame_count(tc_gen_FrameTimer_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::FrameTimer *>(self)->frame_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_FrameTimer_reset(tc_gen_FrameTimer_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::FrameTimer *>(self)->reset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Timeout_Timeout(void * a0, tc_gen_Timeout_handle *out) {
  /* 无法映射：termchart::util::Timeout::Timeout */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Timeout_restart(tc_gen_Timeout_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Timeout *>(self)->restart();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Timeout_restart_at(tc_gen_Timeout_handle self, void * a0) {
  /* 无法映射：termchart::util::Timeout::restart_at */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Timeout_expired_at(tc_gen_Timeout_handle self, void * a0) {
  /* 无法映射：termchart::util::Timeout::expired_at */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Timeout_expired(tc_gen_Timeout_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Timeout *>(self)->expired();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Timeout_remaining_seconds(tc_gen_Timeout_handle self, void * a0) {
  /* 无法映射：termchart::util::Timeout::remaining_seconds */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Timeout_limit(tc_gen_Timeout_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Timeout *>(self)->limit();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scheduler_after(tc_gen_Scheduler_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::util::Scheduler::after */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scheduler_every(tc_gen_Scheduler_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::util::Scheduler::every */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scheduler_after_at(tc_gen_Scheduler_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::Scheduler::after_at */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scheduler_every_at(tc_gen_Scheduler_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::util::Scheduler::every_at */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Scheduler_cancel(tc_gen_Scheduler_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::util::Scheduler *>(self)->cancel(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scheduler_contains(tc_gen_Scheduler_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::util::Scheduler *>(self)->contains(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scheduler_pending(tc_gen_Scheduler_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Scheduler *>(self)->pending();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scheduler_next_due(tc_gen_Scheduler_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::Scheduler *>(self)->next_due();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Scheduler_tick(tc_gen_Scheduler_handle self, void * a0) {
  /* 无法映射：termchart::util::Scheduler::tick */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_CancellationToken_CancellationToken(tc_gen_CancellationToken_handle *out) {
  try {
    auto *p = new termchart::util::CancellationToken();
    *out = reinterpret_cast<tc_gen_CancellationToken_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CancellationToken_cancelled(tc_gen_CancellationToken_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::CancellationToken *>(self)->cancelled();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CancellationToken_finished(tc_gen_CancellationToken_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::CancellationToken *>(self)->finished();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_CancellationToken_valid(tc_gen_CancellationToken_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::CancellationToken *>(self)->valid();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_TaskHandle(tc_gen_TaskHandle_handle *out) {
  try {
    auto *p = new termchart::util::TaskHandle();
    *out = reinterpret_cast<tc_gen_TaskHandle_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_token(tc_gen_TaskHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::TaskHandle *>(self)->token();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_cancel(tc_gen_TaskHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::TaskHandle *>(self)->cancel();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_cancelled(tc_gen_TaskHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::TaskHandle *>(self)->cancelled();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_finish(tc_gen_TaskHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::TaskHandle *>(self)->finish();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_TaskHandle_finished(tc_gen_TaskHandle_handle self) {
  try {
    (void)reinterpret_cast<termchart::util::TaskHandle *>(self)->finished();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BindingBase__BindingBase(tc_gen_BindingBase_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::BindingBase *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BindingBase_BindingBase(tc_gen_BindingBase_handle *out) {
  try {
    auto *p = new termchart::widget::BindingBase();
    *out = reinterpret_cast<tc_gen_BindingBase_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_BindingBase_BindingBase_2(void * a0, tc_gen_BindingBase_handle *out) {
  /* 无法映射：termchart::widget::BindingBase::BindingBase */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_BindingBase_operator_(tc_gen_BindingBase_handle self, void * a0) {
  /* 无法映射：termchart::widget::BindingBase::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sub_from_cells(double a0) {
  try {
    (void)termchart::detail::sub_from_cells(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_floor_sub_from_cells(double a0) {
  try {
    (void)termchart::detail::floor_sub_from_cells(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_floor_div(int64_t a0, int64_t a1) {
  try {
    (void)termchart::detail::floor_div(static_cast<int64_t>(a0), static_cast<int64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_ceil_div(int64_t a0, int64_t a1) {
  try {
    (void)termchart::detail::ceil_div(static_cast<int64_t>(a0), static_cast<int64_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_SubRect(tc_gen_SubRect_handle *out) {
  try {
    auto *p = new termchart::SubRect();
    *out = reinterpret_cast<tc_gen_SubRect_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_SubRect_2(int32_t a0, int32_t a1, int32_t a2, int32_t a3, tc_gen_SubRect_handle *out) {
  try {
    auto *p = new termchart::SubRect(static_cast<int32_t>(a0), static_cast<int32_t>(a1), static_cast<int32_t>(a2), static_cast<int32_t>(a3));
    *out = reinterpret_cast<tc_gen_SubRect_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_from_cells(tc_gen_SubRect_handle self, double a0, double a1, double a2, double a3) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->from_cells(static_cast<double>(a0), static_cast<double>(a1), static_cast<double>(a2), static_cast<double>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_from_rect(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::from_rect */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_from_cell_units(tc_gen_SubRect_handle self, int32_t a0, int32_t a1, int32_t a2, int32_t a3) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->from_cell_units(static_cast<int32_t>(a0), static_cast<int32_t>(a1), static_cast<int32_t>(a2), static_cast<int32_t>(a3));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_operator__(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_operator___2(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_right(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->right();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_bottom(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->bottom();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_empty(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_area(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->area();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_to_rect(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->to_rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_cells(tc_gen_SubRect_handle self) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->cells();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_contains(tc_gen_SubRect_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->contains(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_contains_2(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::contains */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_contains_sub(tc_gen_SubRect_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->contains_sub(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_intersects(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::intersects */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_intersection(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::intersection */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_union_with(tc_gen_SubRect_handle self, void * a0) {
  /* 无法映射：termchart::SubRect::union_with */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_SubRect_translated(tc_gen_SubRect_handle self, int32_t a0, int32_t a1) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->translated(static_cast<int32_t>(a0), static_cast<int32_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_SubRect_snapped(tc_gen_SubRect_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::SubRect *>(self)->snapped(static_cast<termchart::SnapMode>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_operator__14(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::widget::::operator| */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator__15(int32_t a0, int32_t a1) {
  /* 无法映射：termchart::widget::::operator& */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_operator___6(void * a0, int32_t a1) {
  /* 无法映射：termchart::widget::::operator|= */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_contain(int32_t a0, int32_t a1) {
  try {
    (void)termchart::widget::has_contain(static_cast<termchart::widget::Contain>(a0), static_cast<termchart::widget::Contain>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_contain_name(int32_t a0) {
  try {
    (void)termchart::widget::contain_name(static_cast<termchart::widget::Contain>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_participates_in_tab_order(void * a0) {
  /* 无法映射：termchart::widget::::participates_in_tab_order */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_order_tab_stops(void * a0) {
  /* 无法映射：termchart::widget::::order_tab_stops */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_next_tab_index(void * a0, void * a1) {
  /* 无法映射：termchart::widget::::next_tab_index */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_prev_tab_index(void * a0, void * a1) {
  /* 无法映射：termchart::widget::::prev_tab_index */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_next_tab_stop(void * a0, void * a1) {
  /* 无法映射：termchart::widget::::next_tab_stop */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_prev_tab_stop(void * a0, void * a1) {
  /* 无法映射：termchart::widget::::prev_tab_stop */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_has_focus(int32_t a0) {
  try {
    (void)termchart::widget::has_focus(static_cast<termchart::widget::FocusState>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_focus_within(int32_t a0) {
  try {
    (void)termchart::widget::focus_within(static_cast<termchart::widget::FocusState>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_focus_visual_for(int32_t a0, uint8_t a1) {
  try {
    (void)termchart::widget::focus_visual_for(static_cast<termchart::widget::FocusState>(a0), static_cast<uint8_t>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_focus_pseudo_class(int32_t a0) {
  try {
    (void)termchart::widget::focus_pseudo_class(static_cast<termchart::widget::FocusState>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_focus_visible_pseudo_class(int32_t a0) {
  try {
    (void)termchart::widget::focus_visible_pseudo_class(static_cast<termchart::widget::FocusVisual>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_bump_paint(tc_gen_Invalidation_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->bump_paint();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_bump_measure(tc_gen_Invalidation_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->bump_measure();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_bump_structure(tc_gen_Invalidation_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->bump_structure();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_structure_changed(tc_gen_Invalidation_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->structure_changed(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_measure_changed(tc_gen_Invalidation_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->measure_changed(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_paint_changed(tc_gen_Invalidation_handle self, uint32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Invalidation *>(self)->paint_changed(static_cast<uint32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Invalidation_operator__(tc_gen_Invalidation_handle self, void * a0) {
  /* 无法映射：termchart::widget::Invalidation::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_role_name(int32_t a0) {
  try {
    (void)termchart::widget::role_name(static_cast<termchart::widget::Role>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_label_source_name(int32_t a0) {
  try {
    (void)termchart::widget::label_source_name(static_cast<termchart::widget::LabelSource>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_is_decorative(int32_t a0, int32_t a1) {
  try {
    (void)termchart::widget::is_decorative(static_cast<termchart::widget::Role>(a0), static_cast<termchart::widget::LabelSource>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_style_fg(void * a0) {
  /* 无法映射：termchart::widget::::style_fg */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_style_fg_bg(void * a0, void * a1) {
  /* 无法映射：termchart::widget::::style_fg_bg */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_Widget(void * a0, int32_t a1, tc_gen_Widget_handle *out) {
  /* 无法映射：termchart::widget::Widget::Widget */
  (void)a0;
  (void)a1;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget__Widget(tc_gen_Widget_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::Widget *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_Widget_2(void * a0, tc_gen_Widget_handle *out) {
  /* 无法映射：termchart::widget::Widget::Widget */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_operator_(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_Widget_3(void * a0, tc_gen_Widget_handle *out) {
  /* 无法映射：termchart::widget::Widget::Widget */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_operator__2(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_id(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->id();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_handle_fn(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->handle();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_handle(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::set_handle */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_bounds_sub(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->bounds_sub();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_bounds_cells(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->bounds_cells();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_bounds(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->bounds();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_bounds(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::set_bounds */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_set_bounds_sub(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::set_bounds_sub */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_visible(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->visible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_visible(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_visible(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_enabled(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->enabled();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_enabled(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_enabled(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focusable(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focusable();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_focusable(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_focusable(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focus_state(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focus_state();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_focus_state(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_focus_state(static_cast<termchart::widget::FocusState>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focus_visual(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focus_visual();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_focus_visual(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_focus_visual(static_cast<termchart::widget::FocusVisual>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focused(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focused();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_focus(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_focus(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focus_by_keyboard(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focus_by_keyboard(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_focus_within(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->focus_within();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_collect_tab_stops(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::collect_tab_stops */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_tab_stops(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->tab_stops();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_tabindex(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->tabindex();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_tabindex(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_tabindex(static_cast<int32_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_containment(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->containment();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_containment(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_containment(static_cast<termchart::widget::Contain>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_overflow_visible(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->overflow_visible();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_overflow_visible(tc_gen_Widget_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_overflow_visible(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_role(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->role();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_role(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_role(static_cast<termchart::widget::Role>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_label_source(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->label_source();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_set_label_source(tc_gen_Widget_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->set_label_source(static_cast<termchart::widget::LabelSource>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_path_to_nodes(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::path_to_nodes */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_path_to(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::path_to */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_invalidation(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->invalidation();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_touch_paint(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->touch_paint();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_touch_measure(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->touch_measure();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_touch_structure(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->touch_structure();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_hit_test(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::hit_test */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_relayout(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->relayout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_on_mount(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->on_mount();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_on_unmount(tc_gen_Widget_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Widget *>(self)->on_unmount();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Widget_on_resize(tc_gen_Widget_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::Widget::on_resize */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Widget_on_event(tc_gen_Widget_handle self, void * a0) {
  /* 无法映射：termchart::widget::Widget::on_event */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_draw_border(void * a0, void * a1, void * a2, int32_t a3) {
  /* 无法映射：termchart::widget::::draw_border */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_Container(void * a0, tc_gen_Container_handle *out) {
  /* 无法映射：termchart::widget::Container::Container */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container__Container(tc_gen_Container_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::Container *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_add(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_add_2(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::add */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_remove(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::remove */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_clear(tc_gen_Container_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_children(tc_gen_Container_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->children();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_hit_test(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::hit_test */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_path_to_nodes(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::path_to_nodes */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_collect_tab_stops(tc_gen_Container_handle self, void * a0) {
  /* 无法映射：termchart::widget::Container::collect_tab_stops */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Container_layout(tc_gen_Container_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_relayout(tc_gen_Container_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->relayout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_set_dirty(tc_gen_Container_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->set_dirty(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Container_dirty(tc_gen_Container_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Container *>(self)->dirty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ControlState_operator__(tc_gen_ControlState_handle self, void * a0) {
  /* 无法映射：termchart::widget::ControlState::operator== */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ControlState_operator___2(tc_gen_ControlState_handle self, void * a0) {
  /* 无法映射：termchart::widget::ControlState::operator!= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_button_clicked(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::widget::::button_clicked */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_checkbox_toggled(void * a0, void * a1, void * a2, uint8_t a3, void * a4, void * a5) {
  /* 无法映射：termchart::widget::::checkbox_toggled */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_dropdown(void * a0, void * a1, void * a2, uint64_t a3, uint8_t a4, uint64_t a5, void * a6, void * a7, void * a8) {
  /* 无法映射：termchart::widget::::dropdown */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_dropdown_row_at(void * a0, uint64_t a1, uint32_t a2, uint32_t a3) {
  /* 无法映射：termchart::widget::::dropdown_row_at */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_textbox(void * a0, void * a1, void * a2, void * a3, void * a4, void * a5) {
  /* 无法映射：termchart::widget::::textbox */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_radio_group_clicked(void * a0, void * a1, void * a2, uint64_t a3, uint64_t a4, uint8_t a5, uint8_t a6, uint8_t a7, void * a8) {
  /* 无法映射：termchart::widget::::radio_group_clicked */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_radio_row_at(void * a0, uint64_t a1, void * a2) {
  /* 无法映射：termchart::widget::::radio_row_at */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_data_table(void * a0, void * a1, void * a2, uint64_t a3, void * a4) {
  /* 无法映射：termchart::widget::::data_table */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_data_table_height(void * a0) {
  /* 无法映射：termchart::widget::::data_table_height */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dock_Dock(void * a0, tc_gen_Dock_handle *out) {
  /* 无法映射：termchart::widget::Dock::Dock */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dock_add(tc_gen_Dock_handle self, int32_t a0, void * a1) {
  /* 无法映射：termchart::widget::Dock::add */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dock_add_2(tc_gen_Dock_handle self, int32_t a0, void * a1) {
  /* 无法映射：termchart::widget::Dock::add */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Dock_docked(tc_gen_Dock_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Dock *>(self)->docked();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Dock_layout(tc_gen_Dock_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Dock *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_GridLayout(void * a0, tc_gen_GridLayout_handle *out) {
  /* 无法映射：termchart::widget::GridLayout::GridLayout */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GridLayout_set_columns(tc_gen_GridLayout_handle self, uint64_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->set_columns(static_cast<uint64_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_columns(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->columns();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_set_spacing(tc_gen_GridLayout_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->set_spacing(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_spacing(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->spacing();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_set_padding(tc_gen_GridLayout_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->set_padding(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_padding(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->padding();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_set_alignment(tc_gen_GridLayout_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->set_alignment(static_cast<termchart::widget::Alignment>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_alignment(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->alignment();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_set_column_weights(tc_gen_GridLayout_handle self, void * a0) {
  /* 无法映射：termchart::widget::GridLayout::set_column_weights */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_GridLayout_column_weights(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->column_weights();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_GridLayout_layout(tc_gen_GridLayout_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::GridLayout *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_HBox(void * a0, tc_gen_HBox_handle *out) {
  /* 无法映射：termchart::widget::HBox::HBox */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_HBox_set_spacing(tc_gen_HBox_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->set_spacing(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_spacing(tc_gen_HBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->spacing();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_set_padding(tc_gen_HBox_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->set_padding(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_padding(tc_gen_HBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->padding();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_set_alignment(tc_gen_HBox_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->set_alignment(static_cast<termchart::widget::Alignment>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_alignment(tc_gen_HBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->alignment();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_HBox_layout(tc_gen_HBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::HBox *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_log_view(void * a0, void * a1, void * a2, uint64_t a3, void * a4) {
  /* 无法映射：termchart::widget::::log_view */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_markdown_lines(void * a0) {
  /* 无法映射：termchart::widget::::markdown_lines */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_markdown(void * a0, void * a1, void * a2, void * a3, uint64_t a4) {
  /* 无法映射：termchart::widget::::markdown */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Panel_Panel(void * a0, tc_gen_Panel_handle *out) {
  /* 无法映射：termchart::widget::Panel::Panel */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Panel_set_border_style(tc_gen_Panel_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Panel *>(self)->set_border_style(static_cast<termchart::widget::BorderStyle>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Panel_border_style(tc_gen_Panel_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Panel *>(self)->border_style();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Panel_content_rect(tc_gen_Panel_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Panel *>(self)->content_rect();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Panel_draw_border(tc_gen_Panel_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::Panel::draw_border */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Panel_layout(tc_gen_Panel_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Panel *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_progress_bar(void * a0, void * a1, double a2, void * a3, void * a4) {
  /* 无法映射：termchart::widget::::progress_bar */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_Screen(void * a0, tc_gen_Screen_handle *out) {
  /* 无法映射：termchart::widget::Screen::Screen */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen__Screen(tc_gen_Screen_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::Screen *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_Screen_2(void * a0, tc_gen_Screen_handle *out) {
  /* 无法映射：termchart::widget::Screen::Screen */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_operator_(tc_gen_Screen_handle self, void * a0) {
  /* 无法映射：termchart::widget::Screen::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_modal(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->modal();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_set_modal(tc_gen_Screen_handle self, uint8_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->set_modal(static_cast<uint8_t>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_on_mount(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->on_mount();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_on_unmount(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->on_unmount();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_render(tc_gen_Screen_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::Screen::render */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_handle_event(tc_gen_Screen_handle self, void * a0) {
  /* 无法映射：termchart::widget::Screen::handle_event */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_layout(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_focus_node(tc_gen_Screen_handle self, void * a0, uint8_t a1) {
  /* 无法映射：termchart::widget::Screen::focus_node */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_Screen_focused_node(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->focused_node();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_focus_next(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->focus_next();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_Screen_focus_prev(tc_gen_Screen_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::Screen *>(self)->focus_prev();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_ScreenStack(tc_gen_ScreenStack_handle *out) {
  try {
    auto *p = new termchart::widget::ScreenStack();
    *out = reinterpret_cast<tc_gen_ScreenStack_handle>(p);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack__ScreenStack(tc_gen_ScreenStack_handle self) {
  try {
    delete reinterpret_cast<termchart::widget::ScreenStack *>(self);
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_ScreenStack_2(void * a0, tc_gen_ScreenStack_handle *out) {
  /* 无法映射：termchart::widget::ScreenStack::ScreenStack */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScreenStack_operator_(tc_gen_ScreenStack_handle self, void * a0) {
  /* 无法映射：termchart::widget::ScreenStack::operator= */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScreenStack_push(tc_gen_ScreenStack_handle self, void * a0) {
  /* 无法映射：termchart::widget::ScreenStack::push */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScreenStack_pop(tc_gen_ScreenStack_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScreenStack *>(self)->pop();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_top(tc_gen_ScreenStack_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScreenStack *>(self)->top();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_top_2(tc_gen_ScreenStack_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScreenStack *>(self)->top();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_depth(tc_gen_ScreenStack_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScreenStack *>(self)->depth();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScreenStack_render_all(tc_gen_ScreenStack_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::ScreenStack::render_all */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScreenStack_dispatch(tc_gen_ScreenStack_handle self, void * a0) {
  /* 无法映射：termchart::widget::ScreenStack::dispatch */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScrollArea_ScrollArea(void * a0, tc_gen_ScrollArea_handle *out) {
  /* 无法映射：termchart::widget::ScrollArea::ScrollArea */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ScrollArea_set_content_size(tc_gen_ScrollArea_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->set_content_size(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_content_size(tc_gen_ScrollArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->content_size();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_set_offset(tc_gen_ScrollArea_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->set_offset(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_offset(tc_gen_ScrollArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->offset();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_scroll_by(tc_gen_ScrollArea_handle self, double a0, double a1) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->scroll_by(static_cast<double>(a0), static_cast<double>(a1));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_viewport(tc_gen_ScrollArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->viewport();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ScrollArea_layout(tc_gen_ScrollArea_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ScrollArea *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_select(void * a0, void * a1, void * a2, void * a3, uint64_t a4, uint8_t a5, uint64_t a6, void * a7, void * a8) {
  /* 无法映射：termchart::widget::::select */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  (void)a6;
  (void)a7;
  (void)a8;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_sparkline(void * a0, void * a1, const double * a2_data, size_t a2_size, void * a3) {
  /* 无法映射：termchart::widget::::sparkline */
  (void)a0;
  (void)a1;
  (void)a2_data;
  (void)a2_size;
  (void)a3;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_button_style(void * a0) {
  /* 无法映射：termchart::widget::::button_style */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_panel_style(void * a0) {
  /* 无法映射：termchart::widget::::panel_style */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_label_style(void * a0) {
  /* 无法映射：termchart::widget::::label_style */
  (void)a0;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_style_for(void * a0, int32_t a1) {
  /* 无法映射：termchart::widget::::style_for */
  (void)a0;
  (void)a1;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSelector_specificity(tc_gen_StyleSelector_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::StyleSelector *>(self)->specificity();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StyleSheet_add_class(tc_gen_StyleSheet_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::StyleSheet::add_class */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_find(tc_gen_StyleSheet_handle self, void * a0) {
  /* 无法映射：termchart::widget::StyleSheet::find */
  (void)a0;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_style_of(tc_gen_StyleSheet_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::StyleSheet::style_of */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_merge_into(tc_gen_StyleSheet_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::StyleSheet::merge_into */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_add_rule(tc_gen_StyleSheet_handle self, void * a0, void * a1) {
  /* 无法映射：termchart::widget::StyleSheet::add_rule */
  (void)a0;
  (void)a1;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_style_for(tc_gen_StyleSheet_handle self, void * a0, void * a1, void * a2, void * a3) {
  /* 无法映射：termchart::widget::StyleSheet::style_for */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_StyleSheet_rule_count(tc_gen_StyleSheet_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::StyleSheet *>(self)->rule_count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_StyleSheet_empty(tc_gen_StyleSheet_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::StyleSheet *>(self)->empty();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_text_area(void * a0, void * a1, void * a2, void * a3, void * a4, void * a5) {
  /* 无法映射：termchart::widget::::text_area */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  (void)a5;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ToastLayer_notify(tc_gen_ToastLayer_handle self, void * a0, int32_t a1, double a2) {
  /* 无法映射：termchart::widget::ToastLayer::notify */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ToastLayer_tick(tc_gen_ToastLayer_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::ToastLayer *>(self)->tick(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ToastLayer_render(tc_gen_ToastLayer_handle self, void * a0, void * a1, void * a2) {
  /* 无法映射：termchart::widget::ToastLayer::render */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)self;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_ToastLayer_count(tc_gen_ToastLayer_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ToastLayer *>(self)->count();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_ToastLayer_clear(tc_gen_ToastLayer_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::ToastLayer *>(self)->clear();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_auto_tree(void * a0, void * a1, void * a2, void * a3, void * a4) {
  /* 无法映射：termchart::widget::::tree */
  (void)a0;
  (void)a1;
  (void)a2;
  (void)a3;
  (void)a4;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_auto_tree_path_at(void * a0, void * a1, uint64_t a2) {
  /* 无法映射：termchart::widget::::tree_path_at */
  (void)a0;
  (void)a1;
  (void)a2;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VBox_VBox(void * a0, tc_gen_VBox_handle *out) {
  /* 无法映射：termchart::widget::VBox::VBox */
  (void)a0;
  (void)out;
  return TC_ERR_UNSUPPORTED;
}

tc_status tc_gen_VBox_set_spacing(tc_gen_VBox_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->set_spacing(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_spacing(tc_gen_VBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->spacing();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_set_padding(tc_gen_VBox_handle self, double a0) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->set_padding(static_cast<double>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_padding(tc_gen_VBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->padding();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_set_alignment(tc_gen_VBox_handle self, int32_t a0) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->set_alignment(static_cast<termchart::widget::Alignment>(a0));
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_alignment(tc_gen_VBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->alignment();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}

tc_status tc_gen_VBox_layout(tc_gen_VBox_handle self) {
  try {
    (void)reinterpret_cast<termchart::widget::VBox *>(self)->layout();
    return TC_OK;
  } catch (...) { return TC_ERR_RENDER; }
}
