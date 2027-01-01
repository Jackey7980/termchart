// 把 dav1d 编译期默认的系数 CDF（default_coef_cdf[4] 与 default_cdf.m.dc_sign）
// 原样打印成「一行一个字段」的文本，交给 tools/gen_av1_coef_cdf_classes.py 转成
// 本仓头文件。之所以不在 Python 里解析 cdf.c 文本：那份源码用的是指定初始化器
// 加 CDFn(...) 宏，嵌套层数不齐（叶子有时多包一层花括号），按文本猜行列很容易
// 把行号错开一位——错一位等于换了一张概率表，码流从第一个残差符号就开始分叉。
// 直接把数组打出来，行号就是数组下标，没有猜的余地。
//
// 行号口径（关键）：dav1d recon_tmpl.c 里 eob_hi_bit / eob_base_tok /
// base_tok_2d 的第一维是 tx_ctx = t_dim->ctx * 2 + chroma，不是 t_dim->ctx。
// 8x8 亮度用第 2 行、4x4 色度用第 1 行，与仓内既有表对得上就是这个缘故；
// 16x16 亮度是第 4 行、16x16 色度第 5 行、32x32 是 6/7、64x64 是 8/9。
//
// 编译（在 dav1d 源码根目录，需要先 meson 配置出 build/config.h）：
//   gcc -x c -std=gnu99 -D_GNU_SOURCE -I. -Isrc -Iinclude -Ibuild -DHAVE_CONFIG_H \
//       tools/av1_cdf_dump.c -o /tmp/av1_cdf_dump
//   /tmp/av1_cdf_dump > /tmp/av1_cdf_dump.txt
#include "src/cdf.c"

#include <stdio.h>

Dav1dRef* dav1d_ref_create_using_pool(Dav1dMemPool*, size_t) { return NULL; }
void dav1d_ref_dec(Dav1dRef**) {}

int main() {
    for (int q = 0; q < 4; ++q) {
        const CdfCoefContext* c = &default_coef_cdf[q];
        // eob_bin_*：按「系数个数档」分开的字段，统一成 sz=0..6。
        for (int p = 0; p < 2; ++p) {
            for (int d = 0; d < 2; ++d) {
                const uint16_t* v = NULL;
                int n = 0;
                switch (0) { default: break; }
                for (int sz = 0; sz < 7; ++sz) {
                    switch (sz) {
                    case 0: v = &c->eob_bin_16[p][d][0]; n = 8; break;
                    case 1: v = &c->eob_bin_32[p][d][0]; n = 8; break;
                    case 2: v = &c->eob_bin_64[p][d][0]; n = 8; break;
                    case 3: v = &c->eob_bin_128[p][d][0]; n = 8; break;
                    case 4: v = &c->eob_bin_256[p][d][0]; n = 9; break;
                    case 5:
                        if (d != 0) continue;
                        v = &c->eob_bin_512[p][0]; n = 10; break;
                    case 6:
                        if (d != 0) continue;
                        v = &c->eob_bin_1024[p][0]; n = 11; break;
                    }
                    printf("eob %d %d %d %d", q, sz, p, d);
                    for (int i = 0; i < n; ++i) printf(" %u", v[i]);
                    printf("\n");
                }
            }
        }
        // 其余字段按 tx_ctx = ctx*2+chroma 打 10 行。
        for (int t = 0; t < 10; ++t) {
            printf("hi %d %d", q, t);
            for (int i = 0; i < 9; ++i) printf(" %u", c->eob_hi_bit[t][i][0]);
            printf("\n");
            printf("gob %d %d", q, t);
            for (int i = 0; i < 4; ++i)
                for (int j = 0; j < 4; ++j) printf(" %u", c->eob_base_tok[t][i][j]);
            printf("\n");
            printf("base %d %d", q, t);
            for (int i = 0; i < 26; ++i)
                for (int j = 0; j < 4; ++j) printf(" %u", c->base_tok_2d[t][i][j]);
            printf("\n");
        }
        for (int t = 0; t < 5; ++t) {
            printf("skip %d %d", q, t);
            for (int i = 0; i < 13; ++i) printf(" %u", c->skip[t][i][0]);
            printf("\n");
        }
        for (int b = 0; b < 4; ++b) {
            for (int p = 0; p < 2; ++p) {
                printf("br %d %d %d", q, b, p);
                for (int i = 0; i < 21; ++i)
                    for (int j = 0; j < 4; ++j) printf(" %u", c->br_tok[b][p][i][j]);
                printf("\n");
            }
        }
        printf("dcsign %d", q);
        for (int p = 0; p < 2; ++p)
            for (int i = 0; i < 3; ++i) printf(" %u", default_cdf.m.dc_sign[p][i][0]);
        printf("\n");
    }
    return 0;
}
