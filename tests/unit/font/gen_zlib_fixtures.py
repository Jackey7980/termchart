#!/usr/bin/env python3
"""生成 zlib_fixtures.hpp：用 Python zlib 离线产出 inflate 对拍夹具。

负例 kBadDistance 由固定 Huffman 位流手工构造：首个字面量只有 1 字节输出，
随后引用距离 32768，合法实现必须拒绝而不是读未初始化窗口。
"""
from __future__ import annotations

import random
import zlib
from pathlib import Path

OUT = Path(__file__).with_name("zlib_fixtures.hpp")


def fnv(data: bytes) -> int:
    h = 0x811C9DC5
    for b in data:
        h ^= b
        h = (h * 0x01000193) & 0xFFFFFFFF
    return h


class Bits:
    def __init__(self) -> None:
        self.bits: list[int] = []

    def put(self, value: int, n: int) -> None:
        for i in range(n):
            self.bits.append((value >> i) & 1)

    def code(self, value: int, n: int) -> None:
        # Deflate 的 Huffman 码按 MSB 先发送，而位流按 LSB 优先装字节，故反转。
        for i in range(n - 1, -1, -1):
            self.bits.append((value >> i) & 1)

    def bytes(self) -> bytes:
        out = bytearray()
        for i in range(0, len(self.bits), 8):
            b = 0
            for j, bit in enumerate(self.bits[i:i + 8]):
                b |= bit << j
            out.append(b)
        return bytes(out)


def bad_distance_stream() -> bytes:
    b = Bits()
    b.put(1, 1)       # BFINAL
    b.put(1, 2)       # BTYPE=01（fixed Huffman），发送位为 1,0
    b.code(0x71, 8)   # 字面量 'A'
    b.code(1, 7)      # 长度码 257 → length 3
    b.code(29, 5)     # 距离码 29 → base 32768
    b.put(31, 5)      # extra → distance 32768，超出当前 1 字节输出
    b.code(0, 7)      # end-of-block
    return b"\x78\x01" + b.bytes() + zlib.adler32(b"A").to_bytes(4, "big")


def main() -> None:
    rng = random.Random(20261217)
    cases = [
        ("stored", b"HELLO stored block\n", 0),
        ("fixed", b"A" * 256, 1),
        ("dynamic", bytes(range(256)) * 2 + b"dynamic huffman table", 9),
        ("empty", b"", 6),
        ("zeros_64k", b"\x00" * 65536, 9),
        ("random_512", bytes(rng.randrange(256) for _ in range(512)), 9),
        ("single", b"Z", 6),
    ]

    lines = [
        "// 由 tests/unit/font/gen_zlib_fixtures.py 生成，勿手改。",
        "#pragma once",
        "#include <cstddef>",
        "#include <cstdint>",
        "",
        "struct ZlibFixture {",
        "    const char* name;",
        "    const std::uint8_t* compressed;",
        "    std::size_t compressed_size;",
        "    std::size_t raw_size;",
        "    std::uint32_t raw_fnv1a;",
        "};",
        "",
    ]

    def emit(name: str, data: bytes) -> str:
        arr = "kZ_" + name
        lines.append(f"inline constexpr std::uint8_t {arr}[] = {{")
        for i in range(0, len(data), 12):
            lines.append("    " + ",".join(f"0x{b:02X}" for b in data[i:i + 12]) + ",")
        lines.extend(("};", ""))
        return arr

    arrays = []
    for name, raw, level in cases:
        comp = zlib.compress(raw, level)
        arrays.append((name, emit(name, comp), comp, raw))
    emit("bad_distance", bad_distance_stream())

    lines.append("inline constexpr ZlibFixture kZlibFixtures[] = {")
    for name, arr, comp, raw in arrays:
        lines.append(f'    {{"{name}", {arr}, {len(comp)}, {len(raw)}, 0x{fnv(raw):08X}u}},')
    lines.extend(("};", ""))
    OUT.write_text("\n".join(lines), encoding="utf-8")
    print(f"wrote {OUT} ({OUT.stat().st_size} bytes)")


if __name__ == "__main__":
    main()
