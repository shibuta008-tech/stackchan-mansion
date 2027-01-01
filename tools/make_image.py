#!/usr/bin/env python3
"""手持ちの絵を、StackChan の画面用（320x240 の JPEG）に変換する。ffmpeg が必要。

  python3 tools/make_image.py 絵のファイル study      → assets/img/study.jpg

縦横の比が違うときは、中央を残して切り取る。名前の一覧と、品の位置が変わったときに
合わせるところは、README の「絵を替える」を参照。
"""
import pathlib
import subprocess
import sys

LIMIT = 40 * 1024  # 1枚の上限（バイト）
root = pathlib.Path(__file__).resolve().parent.parent
if len(sys.argv) != 3:
    sys.exit(__doc__)
out = root / "assets/img" / (sys.argv[2] + ".jpg")
if not out.exists():
    print("新しい名前です。platformio.ini と src/hal_stackchan.cpp にも加えてください")
for q in range(2, 12):  # 2 がいちばんきれい。大きすぎれば少しずつ落とす
    subprocess.run(["ffmpeg", "-loglevel", "error", "-y", "-i", sys.argv[1], "-vf",
                    "scale=320:240:force_original_aspect_ratio=increase:flags=lanczos,crop=320:240",
                    "-frames:v", "1", "-pix_fmt", "yuvj420p", "-q:v", str(q), str(out)], check=True)
    if out.stat().st_size <= LIMIT:
        break
print(f"{out.relative_to(root)} {out.stat().st_size / 1024:.1f}KB")
