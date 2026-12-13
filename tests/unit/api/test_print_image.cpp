// print_image —— 位图 → 终端统一出口的回归测试
//
// 不测"终端里长什么样"（那要靠真终端），只测契约：
//   * 每个协议都能编码出非空字节，且以换行结尾（不粘连提示符）；
//   * 空位图不产生字节、print_image 报 InvalidArgument；
//   * 强制协议时会真的用那个协议（kitty 的首字节是 APC 序列）。
#include <doctest.h>

#include <string>

#include "termchart/api/print_image.hpp"
#include "termchart/core/bitmap.hpp"
#include "termchart/protocol/protocol.hpp"

using namespace termchart;

namespace {

core::Bitmap solid_bitmap(std::uint32_t width, std::uint32_t height) {
    core::Bitmap bmp(width, height, 4);
    bmp.fill(200, 60, 20, 255);
    return bmp;
}

}  // namespace

TEST_CASE("api::render_image 四种协议都能产出以换行结尾的字节") {
    const core::Bitmap bmp = solid_bitmap(8, 4);
    for (const protocol::ProtocolKind kind :
         {protocol::ProtocolKind::Kitty, protocol::ProtocolKind::Iterm2,
          protocol::ProtocolKind::Sixel, protocol::ProtocolKind::HalfBlock}) {
        api::ImageDisplayOptions opts;
        opts.protocol = kind;
        const std::string bytes = api::render_image(bmp, opts);
        CHECK(bytes.empty() == false);
        CHECK(bytes.back() == '\n');
    }
}

TEST_CASE("api::render_image 强制 kitty 时走 APC 序列") {
    const core::Bitmap bmp = solid_bitmap(4, 4);
    api::ImageDisplayOptions opts;
    opts.protocol = protocol::ProtocolKind::Kitty;
    const std::string bytes = api::render_image(bmp, opts);
    REQUIRE(bytes.size() > 2);
    CHECK(bytes[0] == '\x1b');
    CHECK(bytes[1] == '_');
}

TEST_CASE("api::render_image 空位图返回空串且不崩") {
    const core::Bitmap empty;
    const std::string bytes = api::render_image(empty, api::ImageDisplayOptions{});
    CHECK(bytes.empty());
}

TEST_CASE("api::print_image 空位图报 InvalidArgument") {
    const core::Bitmap empty;
    const Status st = api::print_image(empty, api::ImageDisplayOptions{});
    CHECK(st == ErrorCode::InvalidArgument);
}

TEST_CASE("api::print_image 写到临时流的内容与 render_image 一致") {
    const core::Bitmap bmp = solid_bitmap(4, 2);
    api::ImageDisplayOptions opts;
    opts.protocol = protocol::ProtocolKind::Sixel;
    const std::string expected = api::render_image(bmp, opts);

    std::FILE* sink = std::tmpfile();
    REQUIRE(sink != nullptr);
    const Status st = api::print_image(bmp, opts, sink);
    CHECK(st == ErrorCode::Ok);
    std::fflush(sink);
    std::rewind(sink);
    std::string written;
    char buffer[256];
    std::size_t got = 0;
    while ((got = std::fread(buffer, 1, sizeof(buffer), sink)) > 0) {
        written.append(buffer, got);
    }
    std::fclose(sink);
    CHECK(written == expected);
}
