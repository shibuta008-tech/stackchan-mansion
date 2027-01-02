#!/usr/bin/env python3
"""書斎の猫の場面に使うものを作る。ffmpeg が必要。

  python3 tools/make_cat.py 動画.mp4 物音.m4a   → assets/cat.bin（絵） meow.wav（動画の鳴き声） bang.wav（物音）

切り取るところと鳴き声の区間は、今の動画に合わせてある。別の動画に替えるときは、下の数を直し、
鳴き始める時刻を src/config.h の kMeowAtMs に書く。

cat.bin の形式（数は下の桁から）: コマの数 u16、1秒あたりのコマの数 u16。続けてコマごとに、長さ u32 と JPEG。
"""
import array
import io
import pathlib
import struct
import subprocess
import sys
import tempfile
import wave

CROP = "800:600:400:100"   # 幅、高さ、左、上（元の動画は 1280x720）
FPS, QUALITY = 10, 9       # QUALITY は小さいほどきれいで大きい
MEOW = (1.72, 1.0)         # 鳴き声の始まりと長さ（秒）
RATE, PEAK = 16000, 20000  # 鳴き声の細かさと、いちばん大きいところ
# 物音。本体のスピーカーは低い音が弱いので、そこを除いてから、小さいところを持ち上げる
BANG = (0.19, 0.75)        # 使うところの始まりと長さ（秒）
if len(sys.argv) != 3:
    sys.exit(__doc__)
out = pathlib.Path(__file__).resolve().parent.parent / "assets"
run = lambda *a: subprocess.run(["ffmpeg", "-loglevel", "error", "-y", *a], check=True, capture_output=True).stdout

with tempfile.TemporaryDirectory() as d:
    run("-i", sys.argv[1], "-vf", f"fps={FPS},crop={CROP},scale=320:240:flags=lanczos,eq=gamma=1.15", "-pix_fmt", "yuvj420p",
        "-q:v", str(QUALITY), f"{d}/%03d.jpg")
    frames = [p.read_bytes() for p in sorted(pathlib.Path(d).glob("*.jpg"))]
(out / "cat.bin").write_bytes(struct.pack("<HH", len(frames), FPS) + b"".join(struct.pack("<I", len(f)) + f for f in frames))



def sound(name, source, start, length, rate, peak, effects):
    raw = array.array("h", run("-ss", str(start), "-t", str(length), "-i", source, "-af", effects, "-ac", "1", "-ar", str(rate), "-f", "s16le", "-"))
    gain = peak / max(map(abs, raw))
    b = io.BytesIO()
    with wave.open(b, "wb") as w:
        w.setnchannels(1), w.setsampwidth(2), w.setframerate(rate)
        w.writeframes(array.array("h", (int(v * gain) for v in raw)).tobytes())
    (out / name).write_bytes(b.getvalue())


sound("meow.wav", sys.argv[1], *MEOW, RATE, PEAK, f"highpass=f=250,afade=t=in:d=0.02,afade=t=out:st={MEOW[1] - 0.15}:d=0.15")
sound("bang.wav", sys.argv[2], *BANG, 24000, 29000,
      f"highpass=f=240,highpass=f=240,volume=14dB,acompressor=threshold=-20dB:ratio=4:attack=2:release=60:makeup=4,alimiter=limit=0.9,afade=t=in:d=0.004,afade=t=out:st={BANG[1] - 0.2}:d=0.2")
print(*(f"{n} {(out / n).stat().st_size / 1024:.0f}KB" for n in ("cat.bin", "meow.wav", "bang.wav")), f"{len(frames)}コマ")
