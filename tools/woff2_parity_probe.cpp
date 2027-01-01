// WOFF2 对拍探针：调用库内 unwoff2 把输入文件解包成 sfnt 字节。
#include "src/font/parse/woff2_font.hpp"

#include <fstream>
#include <iostream>
#include <iterator>
#include <vector>

int main(int argc, char** argv) {
    if (argc != 3) {
        std::cerr << "usage: woff2_parity_probe <in.woff2> <out.ttf>\n";
        return 2;
    }
    std::ifstream in(argv[1], std::ios::binary);
    if (!in) {
        std::cerr << "cannot open input: " << argv[1] << "\n";
        return 2;
    }
    const std::vector<std::uint8_t> bytes((std::istreambuf_iterator<char>(in)),
                                          std::istreambuf_iterator<char>());
    auto out = termchart::font::parse::detail::unwoff2(bytes.data(), bytes.size());
    if (!out) {
        std::cerr << "unwoff2 failed: error=" << static_cast<int>(out.error()) << "\n";
        return 1;
    }
    std::ofstream ofs(argv[2], std::ios::binary);
    if (!ofs) {
        std::cerr << "cannot open output: " << argv[2] << "\n";
        return 2;
    }
    ofs.write(reinterpret_cast<const char*>(out->data()),
              static_cast<std::streamsize>(out->size()));
    return ofs ? 0 : 2;
}
