"""カセットテープで流す assets/warabe.mp3 と src/song.h を、手持ちの音源から作る（ffmpeg が必要）。

  python3 tools/make_song.py 歌の音源.mp3

48kbps 以下のモノラルの mp3 は、音を変えずに曲名などの情報だけを除いて使う。ほかは 32kbps に変換する。
音源を替えたら、歌詞と歌い始めの時刻（src/story.h の kSong）も合わせる。
"""
import array
import json
import pathlib
import subprocess
import sys

ROOT = pathlib.Path(__file__).resolve().parent.parent
OUT = ROOT / "assets" / "warabe.mp3"
HEADER = ROOT / "src" / "song.h"
PEAK = 0.8  # いちばん大きいところを、最大の何倍にするか


def run(*args):
    return subprocess.run(args, check=True, capture_output=True).stdout


if len(sys.argv) != 2:
    sys.exit(__doc__)
source = sys.argv[1]
if pathlib.Path(source).resolve() == OUT:
    sys.exit("assets/warabe.mp3 そのものは指定できません。元の音源を指定してください。")
info = json.loads(run("ffprobe", "-v", "error", "-select_streams", "a:0", "-show_streams", "-of", "json", source))
info = info["streams"][0]
small = info["codec_name"] == "mp3" and info["channels"] == 1 and int(info.get("bit_rate", 10**9)) <= 48000
codec = ["-c:a", "copy"] if small else ["-ac", "1", "-ar", "22050", "-c:a", "libmp3lame", "-b:a", "32k"]
run("ffmpeg", "-loglevel", "error", "-y", "-i", source, "-map", "0:a:0", *codec,
    "-map_metadata", "-1", "-id3v2_version", "0", "-write_xing", "0", str(OUT))

info = json.loads(run("ffprobe", "-v", "error", "-show_streams", "-of", "json", str(OUT)))["streams"][0]
rate = int(info["sample_rate"])
samples = array.array("h", run("ffmpeg", "-loglevel", "error", "-i", str(OUT), "-f", "s16le", "-"))
peak = max(map(abs, samples), default=0)
if peak < 100:
    sys.exit(f"{source} は無音です。書き出しの設定を確かめてください。")
gain = PEAK * 32767 / peak
HEADER.write_text(f"""// tools/make_song.py が assets/warabe.mp3 から作る。直接書き替えない。
#pragma once
#include <stdint.h>

constexpr uint32_t kSongRate = {rate};
constexpr uint32_t kSongSamples = {len(samples)};
constexpr float kSongGain = {gain:.2f}f;  // 小さく録れた音源を、ほかの音とそろえる
""", encoding="utf-8")
print(f"{OUT.name}: {len(samples) / rate:.2f}秒 {OUT.stat().st_size / 1000:.0f}KB"
      f"（{'音はそのまま' if small else '32kbps に変換'}、音量 {gain:.1f} 倍で再生）")
