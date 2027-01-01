"""起動音 assets/chime.wav を作る。 python3 tools/make_chime.py

動画で冠の3つの点が付くのに合わせて3つの音が上がり、描き終わりで和音が響く。
鳴らし始める時刻は src/game.cpp の kChimeAt。小さなスピーカーで割れないよう、低い音は使わない。
"""
import array
import math
import sys
import wave
from pathlib import Path

RATE, SECONDS, PEAK = 24000, 1.9, 0.42
LEAD = 0.04  # スピーカーが起き上がるのを待つ無音
# 始まり（秒）、高さ（Hz）、大きさ、響きの長さ（秒）
NOTES = [(0.00, 587.3, 0.55, 0.28), (0.08, 880.0, 0.60, 0.32), (0.16, 1174.7, 0.65, 0.40),
         (0.27, 587.3, 0.45, 0.60), (0.27, 880.0, 0.45, 0.60), (0.28, 1480.0, 0.60, 0.55), (0.30, 1760.0, 0.35, 0.50)]
# 鐘に似た音色。倍音の高さ、大きさ、響きの長さの割合
PARTIALS = [(1, 1.0, 1.0), (2, 0.28, 0.55), (3.01, 0.10, 0.30), (5.4, 0.05, 0.10)]

n = int(RATE * SECONDS)
mix = [0.0] * n
for start, hz, level, decay in NOTES:
    first = int((LEAD + start) * RATE)
    for ratio, share, length in PARTIALS:
        w = 2 * math.pi * hz * ratio / RATE
        for i in range(first, n):
            t = (i - first) / RATE
            mix[i] += level * share * min(1, t / 0.004) * math.exp(-t / (decay * length)) * math.sin(w * (i - first))
# 響きを少し足す
for delay, gain in ((0.071, 0.16), (0.113, 0.11)):
    d = int(delay * RATE)
    for i in range(n - 1, d - 1, -1):
        mix[i] += mix[i - d] * gain
fade = int(0.35 * RATE)
for i in range(fade):
    mix[n - 1 - i] *= 0.5 - 0.5 * math.cos(math.pi * i / fade)
top = max(map(abs, mix))
samples = array.array("h", (round(v / top * PEAK * 32767) for v in mix))
if sys.byteorder == "big":
    samples.byteswap()
out = Path(__file__).resolve().parent.parent / "assets/chime.wav"
with wave.open(str(out), "wb") as f:
    f.setparams((1, 2, RATE, n, "NONE", ""))
    f.writeframes(samples.tobytes())
print(f"{out.name}: {SECONDS}秒 {out.stat().st_size}バイト")
