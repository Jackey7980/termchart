// export_image.cpp —— 位图导出高层入口实现
#include "termchart/api/export_image.hpp"

#include <cstdio>
#include <span>
#include <string>

#include "termchart/api/print.hpp"
#include "termchart/media/image/encode.hpp"
#include "termchart/util/file.hpp"

namespace termchart::api {

namespace {

// 视频容器请求了尚未实现的码流（如 AV1）→ 显式 Unsupported。与"位图为空/格式未实现"
// 区分开，避免调用方把"这个码流编不出来"误判成"你的图是空的"。
bool is_unsupported_video_codec(termchart::media::image::ImageFormat format, const termchart::media::image::EncodeOptions& opts) {
    // MP4 封装只接 H.264 / H.265；AV1 虽已实现，但走 IVF 容器，不能混进 MP4。
return format == termchart::media::image::ImageFormat::Mp4 &&
       opts.video_codec != termchart::media::image::VideoCodec::H264 &&
       opts.video_codec != termchart::media::image::VideoCodec::H265;
}

}  // namespace

Status save_image(const termchart::media::image::Bitmap& bitmap, std::string_view path,
                  termchart::media::image::ImageFormat format, const termchart::media::image::EncodeOptions& opts) {
    if (is_unsupported_video_codec(format, opts)) return ErrorCode::Unsupported;
    const std::string bytes = termchart::media::image::encode(bitmap, format, opts);
    if (bytes.empty()) {
        return ErrorCode::InvalidArgument;  // 空位图 / 格式未实现
    }
    const std::string path_str(path);
    std::FILE* fp = util::fopen_utf8(path_str, "wb");
    if (fp == nullptr) {
        return ErrorCode::IoError;
    }
    const Status st = write_to(fp, bytes);
    std::fclose(fp);
    return st;
}

Status save_image(std::span<const termchart::media::image::Bitmap> frames, std::string_view path,
                  termchart::media::image::ImageFormat format, const termchart::media::image::EncodeOptions& opts) {
    if (is_unsupported_video_codec(format, opts)) return ErrorCode::Unsupported;
    const std::string bytes = termchart::media::image::encode(frames, format, opts);
    if (bytes.empty()) {
        return ErrorCode::InvalidArgument;  // 空帧序列 / 格式未实现
    }
    const std::string path_str(path);
    std::FILE* fp = util::fopen_utf8(path_str, "wb");
    if (fp == nullptr) {
        return ErrorCode::IoError;
    }
    const Status st = write_to(fp, bytes);
    std::fclose(fp);
    return st;
}

}  // namespace termchart::api
