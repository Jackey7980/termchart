// fuzz_font_ufo.cpp —— UFO 目录条目 fuzz（metainfo/fontinfo/contents/glif）
//
// UFO 只能按目录装载，故在系统临时目录构造固定 UFO 骨架，由输入首字节低 2 位
// 选择哪个目录条目被输入内容替换（0=metainfo.plist、1=fontinfo.plist、
// 2=glyphs/contents.plist、3=glyphs/A.glif），其余条目用最小合法模板；
// 每次调用覆盖对应文件后走 FontFace::load_file(目录) 与字形出口。
#include <cstddef>
#include <cstdint>
#include <filesystem>
#include <fstream>
#include <string>
#include <system_error>

#include "fuzz_common.hpp"
#include "termchart/font/font_face.hpp"

namespace {

const char* kMetaTemplate = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>creator</key><string>termchart-fuzz</string>
  <key>formatVersion</key><integer>3</integer>
</dict>
</plist>
)";

const char* kInfoTemplate = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>familyName</key><string>Fuzz UFO</string>
  <key>unitsPerEm</key><integer>1000</integer>
  <key>ascender</key><integer>800</integer>
  <key>descender</key><integer>-200</integer>
</dict>
</plist>
)";

const char* kContentsTemplate = R"(<?xml version="1.0" encoding="UTF-8"?>
<plist version="1.0">
<dict>
  <key>A</key><string>A.glif</string>
</dict>
</plist>
)";

const char* kGlifTemplate = R"(<glyph name="A" format="2">
  <advance width="600"/>
  <unicode hex="0041"/>
  <outline>
    <contour>
      <point x="200" y="0" type="line"/>
      <point x="400" y="0" type="line"/>
      <point x="400" y="200" type="line"/>
      <point x="200" y="200" type="line"/>
    </contour>
  </outline>
</glyph>)";

std::filesystem::path fuzz_ufo_dir() {
    return std::filesystem::temp_directory_path() / "termchart_fuzz_ufo";
}

bool write_text(const std::filesystem::path& path, const std::string& content) {
    std::ofstream out(path, std::ios::binary | std::ios::trunc);
    if (!out) {
        return false;
    }
    out.write(content.data(), static_cast<std::streamsize>(content.size()));
    return static_cast<bool>(out);
}

void target(const std::uint8_t* data, std::size_t size) {
    const unsigned selector = size == 0 ? 0u : (static_cast<unsigned>(data[0]) & 3u);
    const char* body_ptr = size > 1 ? reinterpret_cast<const char*>(data + 1) : "";
    const std::size_t body_size = size > 1 ? size - 1 : 0;
    const std::string body(body_ptr, body_size);

    std::string meta = kMetaTemplate;
    std::string info = kInfoTemplate;
    std::string contents = kContentsTemplate;
    std::string glif = kGlifTemplate;
    switch (selector) {
        case 0: meta = body; break;
        case 1: info = body; break;
        case 2: contents = body; break;
        default: glif = body; break;
    }

    const auto dir = fuzz_ufo_dir();
    std::error_code ec;
    std::filesystem::create_directories(dir / "glyphs", ec);
    if (ec) {
        return;
    }
    if (!write_text(dir / "metainfo.plist", meta) ||
        !write_text(dir / "fontinfo.plist", info) ||
        !write_text(dir / "glyphs" / "contents.plist", contents) ||
        !write_text(dir / "glyphs" / "A.glif", glif)) {
        return;
    }
    const std::string path = dir.string();
    const auto face = termchart::font::FontFace::load_file(path);
    if (face.has_value()) {
        (void)face->glyph_count();
        (void)face->units_per_em();
        (void)face->glyph_index(U'A');
        if (face->glyph_count() > 0) {
            (void)face->advance_units(0);
            (void)face->glyph(U'A', 16.0);
            (void)face->glyph_outline(U'A', 16.0);
        }
    }
}

std::vector<std::string> ufo_seeds() {
    std::vector<std::string> out;
    auto with_selector = [&out](char sel, const char* text) {
        std::string s;
        s.push_back(sel);
        s.append(text);
        out.push_back(std::move(s));
    };
    with_selector('\0', kMetaTemplate);
    with_selector('\1', kInfoTemplate);
    with_selector('\2', kContentsTemplate);
    with_selector('\3', kGlifTemplate);
    // 结构感知变异：截断的 glif / 坏 plist / 越界坐标
    std::string truncated(kGlifTemplate);
    truncated.resize(truncated.size() / 2);
    out.push_back(std::string(1, '\3') + truncated);
    out.emplace_back(std::string(1, '\0') + "not a plist");
    out.emplace_back(std::string(1, '\2') + "<plist><dict><key>A</key><string>missing.glif</string></dict></plist>");
    out.emplace_back(std::string(1, '\3') +
                     "<glyph name=\"A\" format=\"2\"><outline><contour>"
                     "<point x=\"999999999\" y=\"-999999999\" type=\"line\"/></contour></outline></glyph>");
    return out;
}

}  // namespace

TERMCHART_FUZZ_MAIN_WITH_SEEDS(target, ufo_seeds)
