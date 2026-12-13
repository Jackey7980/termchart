#include "termchart/api/print_image.hpp"

#include <memory>

#include "termchart/api/print.hpp"
#include "termchart/protocol/detect.hpp"
#include "termchart/protocol/fallback.hpp"
#include "termchart/protocol/halfblock_image.hpp"
#include "termchart/protocol/iterm2_inline.hpp"
#include "termchart/protocol/kitty_graphics.hpp"
#include "termchart/protocol/sixel.hpp"

namespace termchart::api {
namespace {

std::unique_ptr<protocol::Protocol> make_protocol(protocol::ProtocolKind kind) {
    using protocol::ProtocolKind;
    switch (kind) {
        case ProtocolKind::Kitty:
            return std::make_unique<protocol::KittyProtocol>();
        case ProtocolKind::Iterm2:
            return std::make_unique<protocol::Iterm2Inline>();
        case ProtocolKind::Sixel:
            return std::make_unique<protocol::SixelProtocol>();
        case ProtocolKind::HalfBlock:
            return std::make_unique<protocol::HalfBlockProtocol>();
        case ProtocolKind::None:
            break;
    }
    return nullptr;
}

}  // namespace

std::string render_image(const core::Bitmap& bitmap, const ImageDisplayOptions& opts) {
    if (bitmap.empty()) {
        return {};
    }
    // 自动模式只在"调用方没指定"时才探测：显式指定意味着调用方知道自己在什么终端上。
    const protocol::ProtocolKind kind =
        opts.protocol ? *opts.protocol : protocol::pick_protocol(protocol::detect_protocol_caps());
    if (kind == protocol::ProtocolKind::None) {
        return {};
    }
    const auto encoder = make_protocol(kind);
    if (!encoder) {
        return {};
    }
    std::string bytes = encoder->encode(bitmap, opts.encode);
    if (!bytes.empty() && bytes.back() != '\n') {
        bytes.push_back('\n');
    }
    return bytes;
}

Status print_image(const core::Bitmap& bitmap, const ImageDisplayOptions& opts, std::FILE* stream) {
    if (bitmap.empty()) {
        return ErrorCode::InvalidArgument;
    }
    const std::string bytes = render_image(bitmap, opts);
    if (bytes.empty()) {
        return ErrorCode::Unsupported;
    }
    return write_to(stream != nullptr ? stream : stdout, bytes);
}

}  // namespace termchart::api
