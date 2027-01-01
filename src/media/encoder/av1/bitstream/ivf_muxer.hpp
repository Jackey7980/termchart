// ivf_muxer.hpp —— IVF（IVF 1.0）容器：32 字节文件头 + 每帧 12 字节头
//
// 小端字段，fourcc = "AV01"。测试期用 ffmpeg/libdav1d 直接解该容器。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_BITSTREAM_IVF_MUXER_HPP
#define TERMCHART_SRC_IMAGE_CODEC_AV1_BITSTREAM_IVF_MUXER_HPP

#include <cstdint>
#include <string>
#include <string_view>

namespace termchart::media::encoder::av1 {

// frame_rate 是帧率分子，timebase_den 是分母（IVF 头里的 timebase scale）。
// 20fps 素材传 frame_rate=20、timebase_den=1；旧调用不传分母时按 1 处理。
std::string write_ivf_header(int width, int height, int frame_rate = 30,
                             std::uint32_t frame_count = 1, int timebase_den = 1);
std::string write_ivf_frame(std::string_view obu_stream, std::uint64_t timestamp = 0);

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_BITSTREAM_IVF_MUXER_HPP
