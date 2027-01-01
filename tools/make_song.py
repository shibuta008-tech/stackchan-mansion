"""カセットテープで流す assets/warabe.wav を、手持ちの音源から作る（ffmpeg が必要）。

  python3 tools/make_song.py 歌の音源.mp3

音源を替えたら、歌詞と歌い始めの時刻（src/story.h の kSong）も合わせる。
"""
import array
import pathlib
import subprocess
import sys
import wave

RATE = 16000
OUT = pathlib.Path(__file__).resolve().parent.parent / "assets" / "warabe.wav"


def load(path):
    raw = subprocess.run(
        ["ffmpeg", "-loglevel", "error", "-i", path, "-ac", "1", "-ar", str(RATE), "-f", "s16le", "-"],
        check=True, capture_output=True).stdout
    data = array.array("h", raw)
    if not data or max(map(abs, data)) < 100:
        sys.exit(f"{path} は無音です。書き出しの設定を確かめてください。")
    return data


if len(sys.argv) != 2:
    sys.exit(__doc__)
samples = load(sys.argv[1])
gain = 0.8 * 32767 / max(map(abs, samples))
OUT.parent.mkdir(exist_ok=True)
with wave.open(str(OUT), "wb") as w:
    w.setnchannels(1)
    w.setsampwidth(2)
    w.setframerate(RATE)
    w.writeframes(array.array("h", (int(v * gain) for v in samples)).tobytes())
print(f"{OUT.name}: {len(samples) / RATE:.2f}秒 {OUT.stat().st_size / 1e6:.2f}MB")
