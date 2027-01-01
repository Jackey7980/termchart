"""从 dav1d 的 src/scan.c 抽出 16x16 / 32x32 默认扫描顺序，生成仓内头文件。

仓内 kScan4x4 / kScan8x8 的数值口径是「反扫描位置 i 对应的列主序系数下标
（rc = col*h + row）」，与 dav1d 的 scan_4x4 / scan_8x8 完全同口径（dav1d 解码时
`rc = scan[eob]; x = rc >> shift, y = rc & mask`，低 2 位以上是列号）。所以这里直接
抄 dav1d 的表，不做任何转置——转置一次就等于换了扫描顺序，eob 之后每个系数
的上下文全部错位，而且编码端自己和自己对拍永远是 0 差，只有换解码器才看得出来。

64x64 不单独生成：dav1d 里 TX_64X64 用的就是 scan_32x32（AV1 规定 64x64 只编
左上 32x32 那 1024 个系数），接到 64 时复用 kScan32x32 即可。

用法：
    python tools/gen_av1_scan_tables.py <dav1d 源码根目录> <输出.hpp>
"""
import re
import sys

USAGE = 'python tools/gen_av1_scan_tables.py <dav1d-src-root> <out.hpp>'


def read_scan(text, name, count):
    m = re.search(r'scan_' + name + r'\[\]\s*[,)]\s*(?:ALIGN\([^)]*\)\s*)?=\s*\{', text)
    if not m:
        m = re.search(r'ALIGN\(scan_' + name + r'\[\]\s*,\s*\d+\)\s*=\s*\{', text)
    if not m:
        raise SystemExit('scan_%s not found' % name)
    depth = 0
    i = m.end() - 1
    start = i
    while i < len(text):
        if text[i] == '{':
            depth += 1
        elif text[i] == '}':
            depth -= 1
            if depth == 0:
                break
        i += 1
    vals = [int(v) for v in re.findall(r'\d+', text[start:i + 1])]
    if len(vals) != count:
        raise SystemExit('scan_%s has %d values, want %d' % (name, len(vals), count))
    return vals


def emit(A, decl, vals, width):
    A('%s = {' % decl)
    for i in range(0, len(vals), width):
        chunk = vals[i:i + width]
        A('    ' + ', '.join(str(v) for v in chunk) + ',')
    A('};')


def main():
    if len(sys.argv) != 3:
        raise SystemExit(USAGE)
    src = open(sys.argv[1].rstrip('/') + '/src/scan.c', encoding='utf-8').read()

    s8 = read_scan(src, '8x8', 64)
    s16 = read_scan(src, '16x16', 256)
    s32 = read_scan(src, '32x32', 1024)

    # 自检：8x8 必须与仓内既有、已被真实解码器核对过的表逐值一致。
    if s8 != [0, 8, 1, 2, 9, 16, 24, 17, 10, 3, 4, 11, 18, 25, 32, 40,
              33, 26, 19, 12, 5, 6, 13, 20, 27, 34, 41, 48, 56, 49, 42, 35,
              28, 21, 14, 7, 15, 22, 29, 36, 43, 50, 57, 58, 51, 44, 37, 30,
              23, 31, 38, 45, 52, 59, 60, 53, 46, 39, 47, 54, 61, 62, 55, 63]:
        print('MISMATCH: scan_8x8 dose not match the in-repo table', file=sys.stderr)
        return 1

    L = []
    A = L.append
    A('// AV1 默认扫描顺序（16x16 / 32x32），数值口径与 kScan4x4 / kScan8x8 相同：')
    A('// 第 i 个扫描位置对应的列主序系数下标 rc = col * h + row。')
    A('//')
    A('// 直接从 dav1d src/scan.c 的 scan_16x16 / scan_32x32 抄数值（AV1 规范')
    A('// 7.11.2 的 Default_Scan_*，与解码端逐值一致）。64x64 复用 kScan32x32：')
    A('// AV1 规定 64x64 只编左上 32x32 的 1024 个系数（dav1d 里 TX_64X64 直接')
    A('// 指向 scan_32x32），所以不存在独立的 64x64 扫描表。')
    A('//')
    A('// 生成器：tools/gen_av1_scan_tables.py，禁止手改。')
    A('#ifndef TERMCHART_AV1_SCAN_TABLES_HPP')
    A('#define TERMCHART_AV1_SCAN_TABLES_HPP')
    A('#include <cstdint>')
    A('')
    A('namespace termchart::media::encoder::av1 {')
    A('')
    emit(A, 'inline constexpr std::uint16_t kScan16x16[256]', s16, 16)
    A('')
    emit(A, 'inline constexpr std::uint16_t kScan32x32[1024]', s32, 16)
    A('')
    A('// 变换尺寸 -> 扫描表；64x64 与 32x64 / 64x32 都退回 32x32 表。')
    A('inline const std::uint16_t* av1_scan_table(int w, int h) {')
    A('    const int m = w < h ? w : h;')
    A('    if (m >= 32) return kScan32x32;')
    A('    if (m >= 16) return kScan16x16;')
    A('    return nullptr;   // 4x4 / 8x8 走 coef_cdf_data.hpp 里的老表')
    A('}')
    A('')
    A('}  // namespace termchart::media::encoder::av1')
    A('#endif  // TERMCHART_AV1_SCAN_TABLES_HPP')

    text = '\n'.join(L) + '\n'
    with open(sys.argv[2], 'w', encoding='utf-8', newline='\n') as f:
        f.write(text)
    print('wrote %s (%d bytes)' % (sys.argv[2], len(text)), file=sys.stderr)
    return 0


if __name__ == '__main__':
    raise SystemExit(main())
