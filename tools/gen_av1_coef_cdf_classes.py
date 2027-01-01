"""把 tools/av1_cdf_dump.c 导出的默认 CDF 文本转成仓内头文件。

上游不再解析 dav1d 的 cdf.c 文本——那堆指定初始化器加 CDFn(...) 宏的嵌套层数
不齐（叶子外面常有多余的一层花括号），按文本猜行列会把行号错开一位；错一位就是
换了一张概率表，码流从第一个残差符号起就和解码端分叉。这里改成读「数组下标直接
打出来」的文本，行号无可猜。

文本行格式（dav1d 源码根目录下编译运行 tools/av1_cdf_dump.c 得到）：

    eob    <qcat> <szctx> <plane> <is_1d> <值...>
    hi     <qcat> <tx_ctx 0..9> <值...>        # 行号 = t_dim->ctx*2 + chroma
    gob    <qcat> <tx_ctx> <值...>             # eob_base_tok
    base   <qcat> <tx_ctx> <值...>             # base_tok_2d，26 个上下文 × 4
    skip   <qcat> <tx_ctx 0..4> <值...>
    br     <qcat> <ctx 0..3> <plane> <值...>   # 21 个上下文 × 4
    dcsign <qcat> <值...>                      # 2 个 plane × 3 个 ctx

用法：
    python tools/gen_av1_coef_cdf_classes.py <dump.txt> <输出.hpp>
"""
import sys

USAGE = 'python tools/gen_av1_coef_cdf_classes.py <dump.txt> <out.hpp>'


def load(path):
    data = {'eob': [[[[[0] * 16 for _ in range(2)] for _ in range(2)]
                     for _ in range(7)] for _ in range(4)],
            'hi': [[[0] * 9 for _ in range(10)] for _ in range(4)],
            'gob': [[[0] * 4 for _ in range(10)] for _ in range(4)],
            'base': [[[[0] * 4 for _ in range(26)] for _ in range(10)]
                     for _ in range(4)],
            'skip': [[[[0] * 2 for _ in range(13)] for _ in range(5)]
                     for _ in range(4)],
            'br': [[[[[0] * 4 for _ in range(21)] for _ in range(2)]
                    for _ in range(4)] for _ in range(4)],
            'dcsign': [[[[0] * 2 for _ in range(3)] for _ in range(2)]
                       for _ in range(4)]}
    for line in open(path, encoding='utf-8'):
        parts = line.split()
        if not parts:
            continue
        tag = parts[0]
        if tag == 'eob':
            q, sz, p, d = (int(v) for v in parts[1:5])
            for i, v in enumerate(int(x) for x in parts[5:]):
                data['eob'][q][sz][p][d][i] = v
        elif tag == 'hi':
            q, t = int(parts[1]), int(parts[2])
            data['hi'][q][t] = [int(v) for v in parts[3:12]]
        elif tag == 'gob':
            q, t = int(parts[1]), int(parts[2])
            vals = [int(v) for v in parts[3:]]
            for i in range(4):
                data['gob'][q][t][i] = vals[i * 4:i * 4 + 4]
        elif tag == 'base':
            q, t = int(parts[1]), int(parts[2])
            vals = [int(v) for v in parts[3:]]
            for i in range(26):
                data['base'][q][t][i] = vals[i * 4:i * 4 + 4]
        elif tag == 'skip':
            q, t = int(parts[1]), int(parts[2])
            vals = [int(v) for v in parts[3:]]
            for i in range(13):
                data['skip'][q][t][i] = [vals[i], 0]
        elif tag == 'br':
            q, b, p = int(parts[1]), int(parts[2]), int(parts[3])
            vals = [int(v) for v in parts[4:]]
            for i in range(21):
                data['br'][q][b][p][i] = vals[i * 4:i * 4 + 4]
        elif tag == 'dcsign':
            q = int(parts[1])
            vals = [int(v) for v in parts[2:]]
            for p in range(2):
                for i in range(3):
                    data['dcsign'][q][p][i] = [vals[p * 3 + i], 0]
        else:
            raise SystemExit('unknown tag %r' % tag)
    return data


def emit_top(A, node, dims, indent=4):
    """node 是完整嵌套 list，dims[0] 是声明里已经给出的最外层维度。"""
    for it in node:
        emit(A, it, dims[1:], indent)


def emit(A, node, dims, indent=4):
    if len(dims) == 1:
        A(' ' * indent + '{' + ', '.join(str(v) for v in node) + '},')
        return
    A(' ' * indent + '{')
    for it in node:
        emit(A, it, dims[1:], indent + 4)
    A(' ' * indent + '},')


def main():
    if len(sys.argv) != 3:
        raise SystemExit(USAGE)
    data = load(sys.argv[1])

    # 自检：与仓内已验证的 8x8 亮度 / 4x4 色度表逐值对齐（任何一项不符就停，
    # 宁可不出头文件，也不要把错一位的 CDF 交出去）。
    bad = 0

    def chk(label, got, want):
        nonlocal bad
        if got != want:
            print('MISMATCH %s got %s want %s' % (label, got, want))
            bad += 1

    chk('eob_bin_64 q2 lum', data['eob'][2][2][0][0][:8],
        [30394, 29996, 28185, 25492, 20480, 13062, 0, 0])
    chk('eob_hi_bit q2 8x8', data['hi'][2][2][:5],
        [13629, 11281, 13809, 11858, 13679])
    chk('eob_base_tok q2 8x8', data['gob'][2][2][0], [14719, 2279, 0, 0])
    chk('base_tok_2d q2 8x8', data['base'][2][2][0], [23064, 15474, 11636, 0])
    chk('br_tok q2', data['br'][2][1][0][0], [16554, 10388, 6998, 0])
    chk('skip q2 8x8', data['skip'][2][1][0], [811, 0])
    chk('skip q2 4x4 chroma', data['skip'][2][0][7], [28649, 0])
    chk('dc_sign q2', data['dcsign'][2][0][0], [16768, 0])
    print('self-check bad=%d' % bad, file=sys.stderr)
    if bad:
        return 1

    L = []
    A = L.append
    A('// AV1 系数熵编码 CDF，按「qcat × 变换尺寸分类」整理，供 16x16/32x32/64x64')
    A('// 残差使用；8x8 亮度与 4x4 色度仍走 coef_cdf_data.hpp 那套按用途切好的旧表。')
    A('//')
    A('// 行号口径来自 dav1d recon_tmpl.c：')
    A('//   qcat  = (qidx>20)+(qidx>60)+(qidx>120)')
    A('//   txctx = t_dim->ctx（0=4x4 1=8x8 2=16x16 3=32x32 4=64x64）')
    A('//   tx_ctx 行号 = txctx*2 + chroma（8x8 亮度是第 2 行、4x4 色度第 1 行）')
    A('//   szctx = imin(lw,3)+imin(lh,3)，决定 eob_bin 档位')
    A('//           （0→16 1→32 2→64 3→128 4→256 5→512 6→1024）')
    A('//')
    A('// 数值口径 = dav1d 编译期默认表（spec 7.11.2 的缺省 CDF）原样拷贝；')
    A('// dav1d 存的就是「32768 - libaom 累积概率」，与本仓 write_symbol_adaptive /')
    A('// write_bool_adaptive 的入参口径相同；每行末尾那一项是 count，初值 0。')
    A('//')
    A('// 生成器：tools/gen_av1_coef_cdf_classes.py <av1_cdf_dump 的输出> <输出路径>')
    A('// 上游数据来自 tools/av1_cdf_dump.c 直接打印 dav1d 编译期数组，禁止手改。')
    A('#ifndef TERMCHART_AV1_COEF_CDF_CLASSES_HPP')
    A('#define TERMCHART_AV1_COEF_CDF_CLASSES_HPP')
    A('#include <cstdint>')
    A('')
    A('namespace termchart::media::encoder::av1 {')
    A('')
    A('// [qcat][szctx][plane][is_1d][16]；窄档只在前面有效。')
    A('inline constexpr std::uint16_t kCoefEobBin[4][7][2][2][16] = {')
    emit_top(A, data['eob'], (4, 7, 2, 2, 16))
    A('};')
    A('')
    A('// [qcat][tx_ctx 行号][9 个 eob_bin][prob + count]')
    A('inline constexpr std::uint16_t kCoefEobHiBit[4][10][9][2] = {')
    emit_top(A, [[[[v, 0] for v in row] for row in data['hi'][q]] for q in range(4)],
             (4, 10, 9, 2))
    A('};')
    A('')
    A('// [qcat][tx_ctx][4 个 eob 上下文][4 个符号]')
    A('inline constexpr std::uint16_t kCoefEobBaseTok[4][10][4][4] = {')
    emit_top(A, data['gob'], (4, 10, 4, 4))
    A('};')
    A('')
    A('// [qcat][tx_ctx][26 个 lo 上下文][4 个符号]')
    A('inline constexpr std::uint16_t kCoefBaseTok2d[4][10][26][4] = {')
    emit_top(A, data['base'], (4, 10, 26, 4))
    A('};')
    A('')
    A('// [qcat][imin(txctx,3)][plane][21 个 hi 上下文][4 个符号]')
    A('inline constexpr std::uint16_t kCoefBrTok[4][4][2][21][4] = {')
    emit_top(A, data['br'], (4, 4, 2, 21, 4))
    A('};')
    A('')
    A('// [qcat][txctx][13 个 skip 上下文][prob]')
    A('inline constexpr std::uint16_t kCoefSkip[4][5][13][2] = {')
    emit_top(A, data['skip'], (4, 5, 13, 2))
    A('};')
    A('')
    A('// [qcat][plane][3 个 dc_sign 上下文][prob]；与变换尺寸无关。')
    A('inline constexpr std::uint16_t kCoefDcSign[4][2][3][2] = {')
    emit_top(A, data['dcsign'], (4, 2, 3, 2))
    A('};')
    A('')
    A('// 一次拿齐某个（qcat, 变换分类, eob 分类, 平面）要用的整包 CDF 指针。')
    A('struct CoefCdfClass {')
    A('    const std::uint16_t* eob_bin = nullptr;   // 本 szctx 档的切分点')
    A('    int eob_ns = 7;                            // 本档符号个数 = 4+szctx+1')
    A('    const std::uint16_t (*eob_hi_bit)[2] = nullptr;   // [9]')
    A('    const std::uint16_t (*eob_base_tok)[4] = nullptr;')
    A('    const std::uint16_t (*base_tok)[4] = nullptr;     // [26]')
    A('    const std::uint16_t (*br_tok)[4] = nullptr;       // [21]')
    A('    const std::uint16_t (*dc_sign)[2] = nullptr;      // [3]')
    A('    const std::uint16_t (*skip)[2] = nullptr;         // [13]')
    A('};')
    A('')
    A('// szctx 由变换尺寸推：imin(lw,3)+imin(lh,3)；tx_ctx = t_dim->ctx。')
    A('inline CoefCdfClass coef_class(int qcat, int tx_ctx, int szctx, int chroma) {')
    A('    const int q = qcat < 0 ? 0 : (qcat > 3 ? 3 : qcat);')
    A('    const int row = tx_ctx * 2 + (chroma ? 1 : 0);')
    A('    const int sz = szctx < 0 ? 0 : (szctx > 6 ? 6 : szctx);')
    A('    CoefCdfClass c;')
    A('    c.eob_bin = &kCoefEobBin[q][sz][chroma ? 1 : 0][0][0];')
    A('    c.eob_ns = 4 + sz + 1;')
    A('    c.eob_hi_bit = kCoefEobHiBit[q][row];')
    A('    c.eob_base_tok = kCoefEobBaseTok[q][row];')
    A('    c.base_tok = kCoefBaseTok2d[q][row];')
    A('    c.br_tok = kCoefBrTok[q][tx_ctx > 3 ? 3 : tx_ctx][chroma ? 1 : 0];')
    A('    c.dc_sign = kCoefDcSign[q][chroma ? 1 : 0];')
    A('    c.skip = kCoefSkip[q][tx_ctx];')
    A('    return c;')
    A('}')
    A('')
    A('}  // namespace termchart::media::encoder::av1')
    A('#endif  // TERMCHART_AV1_COEF_CDF_CLASSES_HPP')

    text = '\n'.join(L) + '\n'
    with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('wrote %s (%d bytes)' % (sys.argv[2], len(text)), file=sys.stderr)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
