// transform_fixture.hpp —— L06 字体写侧测试用：给合成字体补齐必需表（name / OS/2 / post）。
#pragma once

#include <cstdint>
#include <vector>

#include "termchart/font/transform/sfnt_writer.hpp"
#include "unit/font/synthetic_font.hpp"

namespace termchart::testing {

inline void append_required_tables(std::vector<font::transform::SfntTable>& tables) {
    using font::transform::SfntTable;
    using font::transform::font_tag;

    // name：format 0，0 条记录，stringOffset = 6。
    std::vector<std::uint8_t> name;
    put_u16(name, 0);
    put_u16(name, 0);
    put_u16(name, 6);
    tables.push_back(SfntTable{font_tag("name"), name});

    // OS/2：version 0，最小长度 78 字节。
    tables.push_back(SfntTable{font_tag("OS/2"), std::vector<std::uint8_t>(78, 0)});

    // post：version 3.0，长度 32 字节。
    std::vector<std::uint8_t> post(32, 0);
    post[0] = 0;
    post[1] = 3;
    post[2] = 0;
    post[3] = 0;
    tables.push_back(SfntTable{font_tag("post"), post});
}

}  // namespace termchart::testing
