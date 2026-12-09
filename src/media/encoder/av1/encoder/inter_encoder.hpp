// inter_encoder.hpp —— AV1 阶段八：INTER 帧块级编码主循环。
// 每个 16x16 单元 SPLIT 成 4 个 8x8 全 inter 子块，逐块
// ME（整像素全搜索 + 亚像素 refine）→ RDO（skip+GLOBALMV vs NEWMV+残差，
// 代价 = 重建 SSD + λ × 区间编码器实测比特数）→ 写码。
// 参考帧是 KEY 帧的重建（encode_intra_frame 的输出）。
#ifndef TERMCHART_SRC_IMAGE_CODEC_AV1_ENCODER_INTER_ENCODER_HPP_
#define TERMCHART_SRC_IMAGE_CODEC_AV1_ENCODER_INTER_ENCODER_HPP_

#include <cstdint>
#include <string>

#include "../bitstream/tile_group.hpp"
#include "../predict/inter_predict.hpp"
#include "intra_encoder.hpp"

namespace termchart::media::encoder::av1 {

struct InterEncodeOptions {
    int base_q_idx = 100;
    int lambda_div = 8;      // lambda = q_ac^2 / lambda_div（与帧内路径同款标定）
    int me_range = 12;       // 整像素全搜索半径
    InterpFilter filter = InterpFilter::Regular;  // 须与 INTER 帧头一致
};

struct InterEncodeResult {
    PlaneFrame420 recon;
    InterFramePlan plan;
    std::string tile_data;
};

// 编码一帧 INTER：输入当前帧与参考重建（两者尺寸一致，pad 到 64 对齐后
// 逐单元决策）。plan 与 tile_data 都返回，供 IVF 封装与本地重建对拍。
InterEncodeResult encode_inter_frame(const PlaneFrame420& src,
                                     const PlaneFrame420& ref_rec,
                                     const InterEncodeOptions& options,
                                     CdfShadowStore* adapt = nullptr);

// 解码端同构重建：按 plan 逐块 MC（skip 块 MV=0）+ 反量化残差叠加。
PlaneFrame420 reconstruct_inter_frame(const PlaneFrame420& ref_rec,
                                      const InterFramePlan& plan,
                                      int base_q_idx,
                                      InterpFilter filter = InterpFilter::Regular);

}  // namespace termchart::media::encoder::av1

#endif  // TERMCHART_SRC_IMAGE_CODEC_AV1_ENCODER_INTER_ENCODER_HPP_
