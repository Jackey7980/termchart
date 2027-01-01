// WOFF2 编码对拍探针：调库内 to_woff2 / write_woff2_collection 把源 TTF 写成
// WOFF2 字节，供 verify_woff2_encode_parity.py 用 fontTools 解压后语义对拍。
//
// 用法：
//   woff2_encode_probe <in.ttf> <out.woff2>                 # 单字体
//   woff2_encode_probe --collection <a.ttf> <b.ttf> <out.woff2>
#include "termchart/font/transform/sfnt_writer.hpp"
#include "termchart/font/transform/woff_writer.hpp"

#include <cstdint>
#include <fstream>
#include <iostream>
#include <iterator>
#include <string>
#include <vector>

namespace {
std::vector<std::uint8_t> read_all(const std::string& path, bool& ok) {
    std::ifstream in(path, std::ios::binary);
    if (!in) {
        ok = false;
        return {};
    }
    std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                    std::istreambuf_iterator<char>());
    ok = true;
    return bytes;
}

bool write_all(const std::string& path, const std::vector<std::uint8_t>& bytes) {
    std::ofstream out(path, std::ios::binary);
    if (!out) {
        return false;
    }
    out.write(reinterpret_cast<const char*>(bytes.data()),
              static_cast<std::streamsize>(bytes.size()));
    return static_cast<bool>(out);
}
}  // namespace

int main(int argc, char** argv) {
    namespace tf = termchart::font::transform;
    try {
        if (argc == 3) {
            bool ok = false;
            const auto bytes = read_all(argv[1], ok);
            if (!ok) {
                std::cerr << "cannot open input: " << argv[1] << "\n";
                return 2;
            }
            auto out = tf::to_woff2(bytes.data(), bytes.size());
            if (!out) {
                std::cerr << "to_woff2 failed: error=" << static_cast<int>(out.error()) << "\n";
                return 1;
            }
            return write_all(argv[2], *out) ? 0 : 2;
        }
        if (argc == 5 && std::string(argv[1]) == "--collection") {
            bool ok0 = false;
            bool ok1 = false;
            const auto a = read_all(argv[2], ok0);
            const auto b = read_all(argv[3], ok1);
            if (!ok0 || !ok1) {
                std::cerr << "cannot open collection inputs\n";
                return 2;
            }
            auto ta = tf::read_tables(a.data(), a.size());
            auto tb = tf::read_tables(b.data(), b.size());
            if (!ta || !tb) {
                std::cerr << "read_tables failed\n";
                return 1;
            }
            std::vector<tf::SfntFace> faces;
            faces.push_back(tf::SfntFace{0x00010000u, *ta});
            faces.push_back(tf::SfntFace{0x00010000u, *tb});
            auto out = tf::write_woff2_collection(faces);
            if (!out) {
                std::cerr << "write_woff2_collection failed: error="
                          << static_cast<int>(out.error()) << "\n";
                return 1;
            }
            return write_all(argv[4], *out) ? 0 : 2;
        }
        std::cerr << "usage: woff2_encode_probe <in.ttf> <out.woff2> | "
                     "--collection <a.ttf> <b.ttf> <out.woff2>\n";
        return 2;
    } catch (...) {
        return 2;
    }
}
