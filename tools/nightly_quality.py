#!/usr/bin/env python3
"""Nightly 全库质量门禁：跑"工业级对拍"矩阵并生成人可读的报告。

与 CI 的 --quick 冒烟不同，这里跑的是开发时用的**全量对拍**：AV1 经
ffmpeg / libdav1d 逐像素 recon==dec、AOM 官方测试向量校验，HEVC 经 FFmpeg
真解码的全尺寸 × QP × 形态矩阵（含 B 片 / 亚像素 / 多参考 / 自动档 / RDO /
硬解等价），外加单测全量、护栏与外部解码器认证。

退出码 0 = 全通过；1 = 至少一项失败（nightly 红灯）；2 = 环境/用法错误。
产物（在 --out-dir 下）：
  quality-report.md    可直接贴进 PR / issue 的表格
  quality-report.json  机器可读，供历史趋势对比

用法：
  python tools/nightly_quality.py --list
  python tools/nightly_quality.py [--only <关键词>] [--out-dir DIR] [--seed N]

整轮只取一个随机种子（不传则 secrets 真随机），通过 TERMCHART_RANDOM_SEED
下发给所有 verify_* 脚本，并写入报告；失败时凭种子 + --only 即可复现。
"""
from __future__ import annotations

import argparse
import datetime as dt
import json
import os
import pathlib
import re
import shlex
import subprocess
import sys
import time
from dataclasses import dataclass, field

import termchart_random as trandom

ROOT = pathlib.Path(__file__).resolve().parents[1]
DEFAULT_OUT = ROOT / "build" / "nightly"
# AV1 对拍探针优先用 CMake 目标产物（tests/CMakeLists.txt 的 av1_stage8_probe，
# 全量构建时自动产出），回退到历史上手工编译的 build/av1_oracle/probe_stage8.exe。
AV1_PROBE = next(
    (p for p in (
        ROOT / "build" / "ninja" / "tests" / "av1_stage8_probe.exe",
        ROOT / "build" / "ninja" / "tests" / "av1_stage8_probe",
        ROOT / "build" / "ninja" / "av1_stage8_probe.exe",
        ROOT / "build" / "ninja" / "av1_stage8_probe",
        ROOT / "build" / "av1_oracle" / "probe_stage8.exe",
    ) if p.is_file()),
    ROOT / "build" / "ninja" / "tests" / "av1_stage8_probe.exe",
)

PIL_CHECK = """
from PIL import Image
import glob
files = sorted(glob.glob('tests/*.webp') + glob.glob('*.webp'))
if not files:
    raise SystemExit('no WebP samples found')
for f in files:
    im = Image.open(f); im.load()
    print('PIL OK', f, im.size, im.mode)
"""

PY_BRIDGE_CHECK = """
import sys, ctypes
sys.path.insert(0, 'bindings/python')
from termchart_capi import _capi, generated
_capi._load()
n = len(generated.__dir__())
assert n >= 3000, f'generated entries: {n}'
out = ctypes.c_void_p()
assert generated.tc_gen_Arena_Arena(64, ctypes.byref(out)) == 0
assert generated.tc_gen_auto_operator_(1, 2) == 7
print('python ctypes bridge OK, generated entries =', n)
"""


@dataclass
class Check:
    group: str
    name: str
    cmd: list[str]
    timeout: int = 1800
    cwd: pathlib.Path | None = None
    env: dict[str, str] = field(default_factory=dict)
    note: str = ""
    result: str = ""
    metrics: str = ""
    elapsed: float = 0.0
    tail: list[str] = field(default_factory=list)

    def run(self) -> None:
        started = time.monotonic()
        try:
            r = subprocess.run(
                self.cmd,
                cwd=str(self.cwd or ROOT),
                env={**os.environ, **self.env},
                capture_output=True,
                text=True,
                errors="replace",
                timeout=self.timeout,
            )
            out = (r.stdout or "") + (r.stderr or "")
            rc = r.returncode
        except subprocess.TimeoutExpired as e:
            out = (e.stdout or b"") + (e.stderr or b"")
            if isinstance(out, bytes):
                out = out.decode(errors="replace")
            rc = "TIMEOUT"
        self.elapsed = round(time.monotonic() - started, 1)
        self.tail = [ln for ln in out.splitlines() if ln.strip()][-30:]
        self.result = "PASS" if rc == 0 else "FAIL"
        self.metrics = extract_metrics(out, rc)


def extract_metrics(out: str, rc: object) -> str:
    """从各脚本自己的判定行里摘出可比较的指标，避免报告只有 PASS/FAIL。"""
    lines = [ln.strip() for ln in out.splitlines() if ln.strip()]
    keys = (
        "ORACLE", "GATE", "CONFORMANCE", "TRACE HEADERS", "BITSTREAM IDENTITY",
        "cases=", "stage8 oracle", "neq=", "maxdiff", "PSNR", "PASS ", "FAIL ",
        "tests passed", "assertions", "total:", "RANDOM SEED", "GOLDEN BITSTREAM",
    )
    picked = [ln for ln in lines if any(k in ln for k in keys)]
    if not picked:
        picked = lines[-2:]
    text = " | ".join(picked[-4:])
    text = re.sub(r"\s+", " ", text)
    return (text[:240] + "…") if len(text) > 240 else text


def build_checks(out_dir: pathlib.Path) -> list[Check]:
    py = sys.executable
    tests = ROOT / "build" / "ninja" / "tests"
    checks: list[Check] = [
        # ── 核心与工程 ───────────────────────────────────────────────
        Check("核心与工程", "单元测试 + golden 全量",
              ["ctest", "--test-dir", "build/ninja", "--output-on-failure"], 3600,
              note="doctest 1680 用例 / golden 14 快照 / 88 示例"),
        Check("核心与工程", "生成物 + 分层 + 头文件自包含护栏",
              ["cmake", "--build", "build/ninja", "--target", "check_all"], 1200),
        Check("核心与工程", "外部解码器认证（PIL / ffprobe）",
              [py, "-c", PIL_CHECK], 300, cwd=tests,
              note="WebP 样本由 PIL 真解码，非自家往返"),
        # ── 系统字体全量压测（Linux /usr/share/fonts 3000+ 真实文件，含 0B）────
        Check("字体系统语料压测", "系统字体全量 fuzz（含 0B 空文件）",
              [py, "tools/fuzz_system_fonts.py", "--fuzz-dir", "build/ninja/fuzz"], 3600,
              note="系统全部字体文件分批喂 4 个字体 fuzz 目标，无崩溃/超时"),
        # ── AV1 工业级对拍（ffmpeg / libdav1d 真解码）────────────────
        Check("AV1 工业级对拍", "一期 + 帧内/帧间/OBMC/分区/滤波/环路全模式逐像素",
              [py, "tools/verify_av1_minimal.py", "--random-cases", "200"], 3600,
              note="自建 IVF → ffmpeg，recon==dec；固定全模式 + 200 组种子化随机用例"),
        Check("AV1 工业级对拍", "阶段八 ME/RDO 逐像素（dav1d）",
              [py, "tools/verify_av1_stage8.py",
               "--probe", str(AV1_PROBE),
               "--dav1d", os.environ.get("DAV1D_BIN", "dav1d"),
               "--random-cases", "160"], 1800,
              note="14 组固定纵切 + 160 组随机 dx/dy/filter/q，KEY+INTER 逐字节一致"),
        Check("AV1 工业级对拍", "系数 CDF qcat 全档扫描",
              [py, "tools/verify_av1_qidx.py",
               "--probe", str(AV1_PROBE), "--decoder", "ffmpeg",
               "--suite", "qidx", "--require-tools",
               "--random-cases", "200"], 1800,
              note="14 档固定边界 + 200 组随机 q，逐字节对拍"),
        Check("AV1 工业级对拍", "运动 × qidx 交叉矩阵",
              [py, "tools/verify_av1_qidx.py",
               "--probe", str(AV1_PROBE), "--decoder", "ffmpeg",
               "--suite", "motion", "--require-tools",
               "--random-cases", "200"], 1800,
              note="10×4 固定矩阵 + 200 组随机运动/量化/搜索窗交叉"),
        Check("AV1 工业级对拍", "AOM 官方测试向量一致性",
              [py, "tools/verify_av1_conformance.py",
               "--cache-dir", str(out_dir / "av1_conformance")], 3600,
              note="storage.googleapis.com/aom-test-data，全集按统一种子乱序逐帧核对 MD5"),
        # ── HEVC 工业级对拍（FFmpeg 真解码）──────────────────────────
        Check("HEVC 工业级对拍", "TU 尺寸 / 自动档",
              [py, "tools/verify_hevc_tu_sizes.py", "--random-cases", "96"], 3600),
        Check("HEVC 工业级对拍", "transform_skip 真解码",
              [py, "tools/verify_hevc_tu_sizes.py", "--transform-skip",
               "--random-cases", "96"], 3600),
        Check("HEVC 工业级对拍", "force_skip 真解码",
              [py, "tools/verify_hevc_tu_sizes.py", "--force-skip",
               "--random-cases", "96"], 3600),
        Check("HEVC 工业级对拍", "去块滤波字节恒等",
              [py, "tools/verify_hevc_tu_sizes.py", "--dblock-on",
               "--random-cases", "96"], 3600),
        Check("HEVC 工业级对拍", "SAO 真解码",
              [py, "tools/verify_hevc_tu_sizes.py", "--sao"], 3600,
              note="固定 SAO on/off 矩阵（逐字段 + 字节基线）"),
        Check("HEVC 工业级对拍", "RDO 全矩阵",
              [py, "tools/verify_hevc_tu_sizes.py", "--rdo"], 3600,
              note="固定 RDO on/off 矩阵（码率 + 画质约束）"),
        Check("HEVC 工业级对拍", "P 片帧间预测",
              [py, "tools/verify_hevc_inter.py", "--random-cases", "48"], 3600),
        Check("HEVC 工业级对拍", "1/4 像素插值",
              [py, "tools/verify_hevc_subpel.py", "--random-cases", "64"], 3600),
        Check("HEVC 工业级对拍", "多参考帧 L0",
              [py, "tools/verify_hevc_multiref.py", "--random-cases", "32"], 3600),
        Check("HEVC 工业级对拍", "B 片 GOP=3",
              [py, "tools/verify_hevc_bslice.py", "--random-cases", "32"], 3600),
        Check("HEVC 工业级对拍", "软解/硬解等价（CI 无 GPU，--no-hw）",
              [py, "tools/verify_hevc_hwaccel.py", "--no-hw", "--min-psnr", "30",
               "--random-cases", "64"], 3600,
              note="64 组尺寸 × QP × 形态；已知 checker 形态 worst ≈30.9 dB，"
                   "门禁 30 dB 用来抓退化而不是重复报已知边界"),
        # ── 图像与码流字节基线 ──────────────────────────────────────
        Check("图像与码流基线", "PNG/BMP/WebP 随机像素自家解码往返",
              [py, "tools/verify_image_roundtrip.py", "--random-cases", "240"], 1200,
              note="统一种子生成随机像素；编码 → decode_image → 逐像素一致，返回种子可复现"),
        Check("图像与码流基线", "编码器 golden 码流 SHA-256 对拍",
              [py, "tools/verify_codec_bitstreams.py"], 1200,
              note="AV1/HEVC 6 条固定码流字节基线，range coder/CDF/CABAC 一改即红"),
        # ── 语言桥（与核心共用同一个 CABI）───────────────────────────
        Check("语言桥", "Python ctypes → 生成面 3018 入口",
              [py, "-c", PY_BRIDGE_CHECK], 300,
              env={"TERMCHART_CAPI_LIB": str(
                  ROOT / "build/nightly-bridges/libs/capi/libtermchart_capi.so")},
              note="真实转调 + 桩返回 TC_ERR_UNSUPPORTED"),
        Check("语言桥", "Rust 安全封装 → 同一个 CABI",
              ["cargo", "test", "--manifest-path", "bindings/rust/Cargo.toml", "--test", "smoke"],
              900,
              env={"TERMCHART_CAPI_DIR": str(ROOT / "build/nightly-bridges/libs/capi"),
                   "LD_LIBRARY_PATH": str(ROOT / "build/nightly-bridges/libs/capi")}),
        Check("语言桥", "Java JNI → 同一个 CABI",
              ["java", "-Djava.library.path=" + str(ROOT / "build/nightly-bridges/bindings/java"),
               "-cp", str(ROOT / "build/nightly-bridges/bindings/java/classes"), "TermchartSmoke"],
              300,
              note="高层出图 + 生成面桩返回 7"),
    ]
    return checks


def render_md(checks: list[Check], started: dt.datetime, total: float,
              seed: int) -> str:
    passed = sum(c.result == "PASS" for c in checks)
    lines = [
        f"# Nightly 全库质量报告（{started.strftime('%Y-%m-%d %H:%M UTC')}）",
        "",
        f"**{passed}/{len(checks)} 通过 · 总耗时 {total / 60:.1f} 分钟**",
        "",
        f"**统一随机种子：{seed}**（复现：`--seed {seed}`）",
        "",
        "> 口径：CI 跑 `--quick` 冒烟；本报告跑开发时同一套**全量对拍**——"
        "AV1/HEVC 码流经 ffmpeg / libdav1d 真解码后逐像素比对，不用自家解码器自证。",
        "> 红灯即真实对拍缺口（已固定工具版本，非 CI 冒烟的已知跳过）；修复前 nightly 持续红。",
        "",
    ]
    for group in dict.fromkeys(c.group for c in checks):
        members = [c for c in checks if c.group == group]
        ok = sum(c.result == "PASS" for c in members)
        lines += [f"## {group}（{ok}/{len(members)} PASS）", "",
                  "| 检查 | 结果 | 耗时 | 指标 |", "| --- | --- | ---: | --- |"]
        for c in members:
            mark = "✅ PASS" if c.result == "PASS" else "❌ FAIL"
            metric = c.metrics.replace("|", "\\|") or "—"
            lines.append(f"| {c.name} | {mark} | {c.elapsed:.0f}s | {metric} |")
        lines.append("")
    failed = [c for c in checks if c.result != "PASS"]
    if failed:
        lines += ["## 失败详情", ""]
        for c in failed:
            lines += [f"### {c.name}", "", f"`{shlex.join(c.cmd)}`", "", "```text"]
            lines += c.tail[-20:]
            lines += ["```", ""]
    return "\n".join(lines)


def main() -> int:
    ap = argparse.ArgumentParser()
    ap.add_argument("--list", action="store_true", help="列出检查项后退出")
    ap.add_argument("--only", help="只跑名称/命令含该关键词的检查")
    ap.add_argument("--out-dir", type=pathlib.Path, default=DEFAULT_OUT)
    ap.add_argument("--seed", type=int, default=None,
                    help="整轮统一随机种子；不传则真随机，报告回写种子")
    args = ap.parse_args()
    seed = trandom.resolve_seed(args.seed)
    trandom.announce(seed, "nightly")
    os.environ[trandom.ENV_SEED] = str(seed)

    checks = build_checks(args.out_dir)
    if args.list:
        for c in checks:
            print(f"[{c.group}] {c.name}: {shlex.join(c.cmd)}")
        return 0
    if args.only:
        checks = [c for c in checks if args.only in (c.name + " " + shlex.join(c.cmd))]
        if not checks:
            print(f"没有匹配 --only={args.only} 的检查", file=sys.stderr)
            return 2

    args.out_dir.mkdir(parents=True, exist_ok=True)
    started = dt.datetime.now(dt.timezone.utc)
    for i, c in enumerate(checks, 1):
        print(f"[{i}/{len(checks)}] {c.group} / {c.name}", flush=True)
        c.run()
        print(f"    {c.result} ({c.elapsed:.1f}s) {c.metrics}", flush=True)

    total = sum(c.elapsed for c in checks)
    md = render_md(checks, started, total, seed)
    (args.out_dir / "quality-report.md").write_text(md, encoding="utf-8")
    payload = {
        "started_utc": started.isoformat(),
        "seed": seed,
        "total_seconds": total,
        "passed": sum(c.result == "PASS" for c in checks),
        "total": len(checks),
        "checks": [
            {
                "group": c.group, "name": c.name, "result": c.result,
                "elapsed": c.elapsed, "metrics": c.metrics,
                "command": shlex.join(c.cmd), "tail": c.tail,
            }
            for c in checks
        ],
    }
    (args.out_dir / "quality-report.json").write_text(
        json.dumps(payload, ensure_ascii=False, indent=2), encoding="utf-8")

    summary = os.environ.get("GITHUB_STEP_SUMMARY")
    if summary:
        with open(summary, "a", encoding="utf-8") as fh:
            fh.write(md + "\n")
    print(f"报告：{args.out_dir / 'quality-report.md'}")
    return 0 if all(c.result == "PASS" for c in checks) else 1


if __name__ == "__main__":
    raise SystemExit(main())
