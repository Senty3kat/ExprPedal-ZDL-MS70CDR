#!/usr/bin/env python3
"""Build ExprPedal.ZDL from expr.c + manifest_pedal.json (7-knob expression pedal).

Requires the TI C6000 compiler set in paths.py (TI_CGT_C6000 env). Run from
anywhere:  python effects/exprpedal/build.py
Writes <ZDL_OUT>/ExprPedal.ZDL (+ .png for the Effect Manager).

The screen shows a pedal wedge drawn with Canvas lines - no external art.
"""

from __future__ import annotations

import json
import math
import subprocess
import sys
from pathlib import Path

HERE = Path(__file__).resolve().parent
ROOT = HERE.parents[1]                     # effects/<name>/build.py -> repo root
sys.path[:0] = [str(ROOT), str(ROOT / "toolchain" / "zdl")]
from paths import TI_ROOT, ZDL_OUT  # noqa: E402

from linker import LinkerConfig, link, params_from_manifest  # noqa: E402
from manifest_params import write_param_header  # noqa: E402
from screen_image import Canvas, encode_zoom_rle  # noqa: E402

CL6X = TI_ROOT / "bin" / "cl6x"

CFLAGS = [
    "--c99",
    "--opt_level=2",
    "-mv6740",
    "--abi=eabi",
    "--mem_model:data=far",
    f"--include_path={TI_ROOT}/include",
]

KNOBS = []                     # no value-box overlay: full-screen pedal art on Play
BOX = (2, 48, 24, 64)          # unused when KNOBS is empty (kept for reference)

EXPR_FRAMES = 8                # pedal position: heel down -> middle -> toe down


def _line(c, x0, y0, x1, y1):
    """Bresenham line, only Canvas.px is used."""
    x0 = int(round(x0)); y0 = int(round(y0))
    x1 = int(round(x1)); y1 = int(round(y1))
    dx = abs(x1 - x0)
    dy = -abs(y1 - y0)
    sx = 1 if x0 < x1 else -1
    sy = 1 if y0 < y1 else -1
    err = dx + dy
    while True:
        c.px(x0, y0, 1)
        if x0 == x1 and y0 == y1:
            break
        e2 = 2 * err
        if e2 >= dy:
            err += dy
            x0 += sx
        if e2 <= dx:
            err += dx
            y0 += sy


def _poly(c, pts):
    for i in range(len(pts)):
        a = pts[i]
        b = pts[(i + 1) % len(pts)]
        _line(c, a[0], a[1], b[0], b[1])


def _load_frame_png(path):
    """Load a 128x64 1-bit PNG produced from the ChatGPT sprite into Canvas."""
    from PIL import Image
    im = Image.open(path).convert('L')
    c = Canvas()
    for y in range(64):
        for x in range(128):
            c.px(x, y, 1 if im.getpixel((x, y)) < 128 else 0)
    return c


def draw_exprpedal(frame: int = 0, n: int = EXPR_FRAMES) -> Canvas:
    """One of the eight GPT-made pedal-position frames."""
    f = int(frame) % max(1, int(n))
    return _load_frame_png(HERE / f"gpt_frame{f}.png")


def frames_blob(n: int):
    rle = [encode_zoom_rle(draw_exprpedal(k, n)) for k in range(n)]
    size = (max(len(r) for r in rle) + 3) // 4 * 4
    return b"".join(r + bytes(size - len(r)) for r in rle), size, rle


def write_frames_png(frames, path: Path, scale: int = 3) -> None:
    """Horizontal strip of all frames, for visual inspection only."""
    import struct
    import zlib
    w = Canvas.W * len(frames) * scale
    h = Canvas.H * scale
    rows = []
    for y in range(h):
        row = bytearray(b"\x00")
        for k, canvas in enumerate(frames):
            for x in range(Canvas.W * scale):
                v = canvas.pixels[y // scale][x // scale]
                row.append(0 if v else 255)
        rows.append(bytes(row))

    def chunk(tag: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 0, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
                     + chunk(b"IEND", b""))


def write_png(c: Canvas, path: Path, scale: int = 4) -> None:
    import struct
    import zlib
    w, h = 128 * scale, 64 * scale
    rows = []
    for y in range(h):
        row = bytearray(b"\x00")
        for x in range(w):
            row.append(0 if c.pixels[y // scale][x // scale] else 255)
        rows.append(bytes(row))

    def chunk(tag: bytes, data: bytes) -> bytes:
        return (struct.pack(">I", len(data)) + tag + data
                + struct.pack(">I", zlib.crc32(tag + data) & 0xFFFFFFFF))

    path.write_bytes(b"\x89PNG\r\n\x1a\n"
                     + chunk(b"IHDR", struct.pack(">IIBBBBB", w, h, 8, 0, 0, 0, 0))
                     + chunk(b"IDAT", zlib.compress(b"".join(rows), 9))
                     + chunk(b"IEND", b""))


def main() -> None:
    if "--preview" in sys.argv:
        frames = [draw_exprpedal(k) for k in range(EXPR_FRAMES)]
        write_png(frames[0], HERE / "exprpedal_preview.png")
        write_frames_png(frames, HERE / "exprpedal_frames.png")
        print(f"[exprpedal] preview -> {HERE / 'exprpedal_preview.png'}")
        print(f"[exprpedal] frames  -> {HERE / 'exprpedal_frames.png'}")
        return

    manifest = json.loads((HERE / "manifest_pedal.json").read_text())
    write_param_header(manifest, HERE / "exprpedal_params.h", "EXPR")

    src_c = HERE / "expr.c"
    out_dir = ZDL_OUT
    out_dir.mkdir(exist_ok=True)

    effect_name = manifest["effect_name"]
    audio_func = manifest["audio_func_name"]
    obj = HERE / f"{effect_name.lower()}.obj"
    out_zdl = out_dir / f"{effect_name}.ZDL"

    blob, pic_bytes, rle = frames_blob(EXPR_FRAMES)
    pic_words = pic_bytes // 4
    print(f"[exprpedal] {EXPR_FRAMES} frames x {pic_words} RLE words")
    print(f"[exprpedal] compiling {src_c.name} -> {obj.name}")
    subprocess.run(
        [
            str(CL6X),
            *CFLAGS,
            f"--define=EXPR_AUDIO_FUNC={audio_func}",
            f"--define=EXPR_FRAMES={EXPR_FRAMES}",
            f"--define=EXPR_PIC_WORDS={pic_words}",
            "-c",
            str(src_c),
            f"--output_file={obj}",
        ],
        check=True,
        cwd=HERE,
    )

    for junk in ("compiler.opt", "linker.cmd"):
        p = HERE / junk
        if p.exists():
            p.unlink()

    cfg = LinkerConfig(
        materialize_init=True,
        effect_name=effect_name,
        screen_image=rle[0],
        audio_func_name=audio_func,
        gid=manifest["gid"],
        fxid=manifest["fxid"],
        params=params_from_manifest(manifest["params"]),
        obj_path=obj,
        output_path=out_zdl,
        fxid_version=manifest.get("fxid_version", "1.00").encode("ascii"),
        flags_byte=manifest.get("flags_byte", 0x01),
        audio_nop=manifest.get("audio_nop", False),
        dsp_cost=manifest.get("dsp_cost", 20.0),
        knob_positions=KNOBS,
        allow_fewer_knob_boxes=True,
        image_info_knob_count=0,       # no Play-screen knob boxes (firmware draws none)
        image_info_header_words=(28, 17),  # LineSel pattern for zero visible knobs
        use_object_edit_handlers=False,
        synthesize_linesel_edit_handlers=True,
        synth_edit_start_index=2,
        knob3_blob_path="/tmp/__nonexistent__",
        extra_const={"Expr_Frames": blob},
        pic_symbol="Expr_Pic",
    )
    link(cfg)

    print(f"\n[exprpedal] done -> {out_zdl}")


if __name__ == "__main__":
    main()
