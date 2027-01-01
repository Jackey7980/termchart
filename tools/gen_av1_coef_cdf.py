"""从 dav1d 的 cdf.c 生成 AV1 残差编码所需的 4 套 qcat 系数 CDF 头文件。

dav1d 的 CDF 存的是 32768 - libaom 累积概率（见 cdf.c 的 CDF1 宏），本项目
write_symbol_adaptive / write_bool_adaptive 也用同一口径，因此可直接取数值。

dav1d 的 default_coef_cdf[4] 用指定初始化器（.skip = {...}），字段顺序不等于
结构体顺序；且 eob_* / base_tok / br_tok / skip 的首维是 **tx size ctx(0..4)**
而不是 19 个 tx size，所以只有前 5 组被初始化。本脚本按字段名抓取平衡花括号块，
再按 (txctx, chroma, ctx) 索引取行，末尾按 dav1d 的「N-1 概率 + 1 count」补零。

需要 dav1d 源码（只在生成时用，构建期不需要）：默认 D:/tools/dav1d，可用
环境变量 DAV1D_SRC 覆盖。

用法：
    python tools/gen_av1_coef_cdf.py src/media/encoder/av1/entropy/coef_qcat_data.hpp

脚本自带自检：qcat=2 的若干个抽样值必须与仓内既有、已由真实解码器逐符号核对
过的表一致，不一致直接失败，避免把解析错误写进头文件。

本脚本刻意不进 check_generated —— 它依赖仓库外的 dav1d 源码，与 gen_gallery
同理属于「离线一次性生成」。
"""
import os
import re
import sys

DAV1D = os.environ.get('DAV1D_SRC', 'D:/tools/dav1d') + '/src'

# 只保留本仓需要的字段（8x8 亮度 + 4x4 色度，2D 变换类）。
# (字段名, 声明维度) —— 维度取自 dav1d src/cdf.h 的 CdfCoefContext。
SHAPES = [
    ('eob_bin_16', (2, 2, 8)),
    ('eob_bin_64', (2, 2, 8)),
    ('eob_base_tok', (5, 2, 4, 4)),
    ('base_tok', (5, 2, 41, 4)),
    ('br_tok', (4, 2, 21, 4)),
    ('eob_hi_bit', (5, 2, 11, 2)),
    ('skip', (5, 13, 2)),
    ('dc_sign', (2, 3, 2)),
]


def strip_comments(s):
    s = re.sub(r'/\*.*?\*/', ' ', s, flags=re.S)
    s = re.sub(r'//[^\n]*', ' ', s)
    return s


def expand_cdf(s):
    def repl(m):
        n = int(m.group(1))
        args = [int(x) for x in m.group(2).split(',')]
        if len(args) != n:
            raise SystemExit('CDF%d arity %d' % (n, len(args)))
        return ','.join(str(32768 - a) for a in args)

    return re.sub(r'CDF(\d+)\(([^()]*)\)', repl, s)


def parse_tree(text):
    """把花括号初始化器解析成嵌套 list（叶子是整数）。"""
    i = [0]
    n = len(text)

    def parse_list():
        assert text[i[0]] == '{'
        i[0] += 1
        out = []
        cur = ''
        while i[0] < n:
            c = text[i[0]]
            if c == '{':
                out.append(parse_list())
            elif c == '}':
                i[0] += 1
                if cur.strip():
                    out.extend(int(v) for v in cur.split(',') if v.strip())
                return out
            elif c == ',':
                if cur.strip():
                    out.extend(int(v) for v in cur.split(',') if v.strip())
                cur = ''
                i[0] += 1
            else:
                cur += c
                i[0] += 1
        raise SystemExit('unbalanced braces')

    while text[i[0]] != '{':
        i[0] += 1
    return parse_list()


def balanced(text, i):
    """text[i] == '{'，返回从 i 开始的平衡花括号子串。"""
    start = i
    depth = 0
    while i < len(text):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                return text[start:i + 1]
        i += 1
    raise SystemExit('unbalanced braces')


def find_qcat(body, q):
    m = re.search(r'\[\s*%d\s*\]\s*=\s*\{' % q, body)
    if not m:
        raise SystemExit('qcat index %d not found' % q)
    return m.end() - 1


def flatten(node, out):
    for v in node:
        if isinstance(v, list):
            flatten(v, out)
        else:
            out.append(v)
    return out


def row_of(tree, idx, n):
    """取 tree[idx...] 的一行，压平后按 n 补零。"""
    node = tree
    for k in idx:
        node = node[k]
    # 剥掉 `{ CDFk(...) }` 这类单元素包装
    while isinstance(node, list) and len(node) == 1 and isinstance(node[0], list):
        node = node[0]
    vals = flatten(node, []) if isinstance(node, list) else [node]
    if len(vals) > n:
        raise SystemExit('row %s has %d > %d' % (idx, len(vals), n))
    return vals + [0] * (n - len(vals))


def coef_cdfs():
    src = strip_comments(open(DAV1D + '/cdf.c', encoding='utf-8').read())
    m = re.search(r'default_coef_cdf\[4\]\s*=\s*', src)
    if not m:
        raise SystemExit('default_coef_cdf not found in %s/cdf.c' % DAV1D)
    body = expand_cdf(src[m.end():])

    qcats = []
    for q in range(4):
        start = find_qcat(body, q)
        end = find_qcat(body, q + 1) if q < 3 else len(body)
        block = body[start:end]
        fields = {}
        for name, _ in SHAPES:
            fm = re.search(r'\.' + name + r'\s*=\s*\{', block)
            if not fm:
                raise SystemExit('qcat %d: field %s missing' % (q, name))
            fields[name] = parse_tree(balanced(block, fm.end() - 1))
        qcats.append(fields)
    return qcats


def main():
    q = coef_cdfs()

    # ---- 自检：qcat=2 必须与仓内既有、已被真实解码器 trace 核对过的值一致 ----
    q2 = q[2]
    bad = 0

    def chk(label, got, want):
        nonlocal bad
        if got != want:
            print('MISMATCH %s got %s want %s' % (label, got, want))
            bad += 1

    chk('eob_bin_64[0][0]', row_of(q2['eob_bin_64'], (0, 0), 8),
        [30394, 29996, 28185, 25492, 20480, 13062, 0, 0])
    chk('eob_hi_bit[1][0][0..4]',
        [row_of(q2['eob_hi_bit'], (1, 0, k + 2), 2)[0] for k in range(5)],
        [13629, 11281, 13809, 11858, 13679])
    chk('eob_base_tok[1][0][0]', row_of(q2['eob_base_tok'], (1, 0, 0), 4),
        [14719, 2279, 0, 0])
    chk('base_tok[1][0][0]', row_of(q2['base_tok'], (1, 0, 0), 4),
        [23064, 15474, 11636, 0])
    chk('br_tok[1][0][0]', row_of(q2['br_tok'], (1, 0, 0), 4),
        [16554, 10388, 6998, 0])
    chk('dc_sign[0][0]', row_of(q2['dc_sign'], (0, 0), 2), [16768, 0])
    chk('skip[1][0]', row_of(q2['skip'], (1, 0), 2), [811, 0])
    chk('skip[0][7] (chroma 4x4)', row_of(q2['skip'], (0, 7), 2), [28649, 0])

    print('self-check bad=%d' % bad, file=sys.stderr)
    if bad:
        return 1

    L = []
    A = L.append
    A('// AV1 8x8 残差熵编码的系数 CDF，按 qcat 分 4 套。')
    A('// qcat = (qidx>20)+(qidx>60)+(qidx>120)，与 dav1d dav1d_cdf_thread_init_static')
    A('// 的 default_coef_cdf[qcat] 选表一致。')
    A('//')
    A('// 数值口径 = dav1d cdf.c 的逆累积（32768 - libaom 累积概率），与本仓')
    A('// write_symbol_adaptive / write_bool_adaptive 的入参口径相同；每行末尾按')
    A('// dav1d 的「N-1 个概率 + 1 个 count(初值 0)」补零。')
    A('//')
    A('// 生成器：tools/gen_av1_coef_cdf.py（参数为输出路径），禁止手改。')
    A('#ifndef TERMCHART_AV1_COEF_QCAT_DATA_HPP')
    A('#define TERMCHART_AV1_COEF_QCAT_DATA_HPP')
    A('#include <cstdint>')
    A('')
    A('namespace termchart::media::encoder::av1 {')
    A('')

    # eob_bin_64[chroma=0][class=2D][8]
    A('// eob_bin_64[chroma=0][class=2D][8]；7 个符号，前 6 项是切分点。')
    A('inline constexpr std::uint16_t kCoefEobBin64Q[4][8] = {')
    for qc in range(4):
        A('    {' + ', '.join(str(v) for v in row_of(q[qc]['eob_bin_64'], (0, 0), 8)) + '},')
    A('};')
    A('')

    # eob_hi_bit[txctx=1(8x8)][chroma=0][bin][2]
    A('// eob_hi_bit[txctx=1 (TX_8X8)][chroma=0][bin][2]（bool：概率 + count）')
    A('inline constexpr std::uint16_t kCoefEobHiBitQ[4][9][2] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['eob_hi_bit'], (1, 0, k + 2), 2)) + '}'
                for k in range(9)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    # eob_base_tok[txctx=1][chroma=0][ctx=4][4]
    A('// eob_base_tok[txctx=1][chroma=0][eob_ctx=4][4]；3 个符号。')
    A('inline constexpr std::uint16_t kCoefEobBaseTokQ[4][4][4] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['eob_base_tok'], (1, 0, j), 4)) + '}'
                for j in range(4)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    # base_tok[txctx=1][chroma=0][lo ctx=41][4]
    A('// base_tok[txctx=1][chroma=0][level ctx=41][4]；4 个符号。')
    A('inline constexpr std::uint16_t kCoefBaseTokQ[4][41][4] = {')
    for qc in range(4):
        A('    {')
        for j in range(41):
            A('        {' + ', '.join(str(v) for v in row_of(q[qc]['base_tok'], (1, 0, j), 4)) + '},')
        A('    },')
    A('};')
    A('')

    # br_tok[min(txctx,3)=1][chroma=0][hi ctx=21][4]
    A('// br_tok[min(txctx,3)=1][chroma=0][high ctx=21][4]；4 个符号。')
    A('inline constexpr std::uint16_t kCoefBrTokQ[4][21][4] = {')
    for qc in range(4):
        A('    {')
        for j in range(21):
            A('        {' + ', '.join(str(v) for v in row_of(q[qc]['br_tok'], (1, 0, j), 4)) + '},')
        A('    },')
    A('};')
    A('')

    # dc_sign[chroma=0][ctx=3][2]
    A('// dc_sign[chroma=0][dc_sign_ctx=3][2]（bool：概率 + count）')
    A('inline constexpr std::uint16_t kCoefDcSignQ[4][3][2] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['dc_sign'], (0, j), 2)) + '}'
                for j in range(3)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    # skip[txctx][sctx=13][2]：txctx 0 = TX_4X4（色度），1 = TX_8X8（亮度）
    A('// skip[txctx][txb_skip_ctx=13][2]；txctx 0 = TX_4X4（色度块）、')
    A('// 1 = TX_8X8（亮度块）。bool：概率 + count。')
    A('inline constexpr std::uint16_t kCoefSkipQ[4][5][13][2] = {')
    for qc in range(4):
        A('    {')
        for t in range(5):
            rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['skip'], (t, s), 2)) + '}'
                    for s in range(13)]
            A('        {' + ', '.join(rows) + '},')
        A('    },')
    A('};')
    A('')

    # ---------------------------------------------------------------
    # 色度 4x4（TX_4X4，chroma=1）。
    # 4:2:0 下每个 8x8 亮度块对应一个 4x4 色度块，txctx=0。
    # 此前 CoefCdfSet 只搬了亮度那一套，色度残差没有可用的 CDF，
    # 编码器只能在 tile_group 里恒写 txb_skip=1，画面因此丢色成灰。
    # ---------------------------------------------------------------
    A('// ---- 色度 4x4（TX_4X4，chroma=1）----')
    A('// 4:2:0 下 8x8 亮度块对应 4x4 色度块，txctx=0。亮度那套 CDF 不能复用到')
    A('// 色度：AV1 的 coeff_base/eob/br 三族 CDF 首维就是 plane，两侧分布不同。')
    A('')

    A('// eob_bin_16[chroma=1][class=2D][8]；4x4 变换块的 eob 基数（最大 16）')
    A('inline constexpr std::uint16_t kCoefEobBin16ChromaQ[4][8] = {')
    for qc in range(4):
        A('    {' + ', '.join(str(v) for v in row_of(q[qc]['eob_bin_16'], (1, 0), 8)) + '},')
    A('};')
    A('')

    A('// eob_bin_64[chroma=1][class=2D][8]')
    A('inline constexpr std::uint16_t kCoefEobBin64ChromaQ[4][8] = {')
    for qc in range(4):
        A('    {' + ', '.join(str(v) for v in row_of(q[qc]['eob_bin_64'], (1, 0), 8)) + '},')
    A('};')
    A('')

    A('// eob_hi_bit[txctx=0 (TX_4X4)][chroma=1][bin][2]')
    A('inline constexpr std::uint16_t kCoefEobHiBitChromaQ[4][9][2] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['eob_hi_bit'], (0, 1, k + 2), 2)) + '}'
                for k in range(9)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    A('// eob_base_tok[txctx=0][chroma=1][eob_ctx=4][4]')
    A('inline constexpr std::uint16_t kCoefEobBaseTokChromaQ[4][4][4] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['eob_base_tok'], (0, 1, j), 4)) + '}'
                for j in range(4)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    A('// base_tok[txctx=0][chroma=1][level ctx=41][4]')
    A('inline constexpr std::uint16_t kCoefBaseTokChromaQ[4][41][4] = {')
    for qc in range(4):
        A('    {')
        for j in range(41):
            A('        {' + ', '.join(str(v) for v in
                                     row_of(q[qc]['base_tok'], (0, 1, j), 4)) + '},')
        A('    },')
    A('};')
    A('')

    A('// br_tok[txctx=0][chroma=1][high ctx=21][4]')
    A('inline constexpr std::uint16_t kCoefBrTokChromaQ[4][21][4] = {')
    for qc in range(4):
        A('    {')
        for j in range(21):
            A('        {' + ', '.join(str(v) for v in
                                     row_of(q[qc]['br_tok'], (0, 1, j), 4)) + '},')
        A('    },')
    A('};')
    A('')

    A('// dc_sign[chroma=1][dc_sign_ctx=3][2]（bool：概率 + count）')
    A('inline constexpr std::uint16_t kCoefDcSignChromaQ[4][3][2] = {')
    for qc in range(4):
        rows = ['{' + ', '.join(str(v) for v in row_of(q[qc]['dc_sign'], (1, j), 2)) + '}'
                for j in range(3)]
        A('    {' + ', '.join(rows) + '},')
    A('};')
    A('')

    A('}  // namespace termchart::media::encoder::av1')
    A('#endif  // TERMCHART_AV1_COEF_QCAT_DATA_HPP')
    out = sys.argv[1] if len(sys.argv) > 1 else 'coef_qcat_data.hpp'
    open(out, 'w', encoding='utf-8', newline='\n').write('\n'.join(L) + '\n')
    print('wrote %s (%d lines)' % (out, len(L)), file=sys.stderr)
    return 0


if __name__ == '__main__':
    sys.exit(main())
