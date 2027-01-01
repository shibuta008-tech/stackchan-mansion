"""電源を入れたときに流す動画から、assets/opening.bin を作る。ffmpeg が必要。

  python3 tools/make_opening.py 動画.mp4 [確認用に最後のコマを保存する.pgm]

白地に黒で描いていく、数秒の動画が向いている（色は白黒16段階になる）。
絵のあるところだけを切り出し、画面を 3×3 に分けた真ん中のマスに収まる大きさに縮める。まわりは白。
前のコマから変わった点だけを記録するので小さい。

形式（数は下の桁から）:
  コマの数 u16、1秒あたりのコマの数 u16。続けてコマごとに、長さ u32 と中身。
  中身は「飛ばす点の数、書く点の数、明るさ（1点4ビット、先の点が上の桁）」の繰り返し。
  点の数は、7ビットずつ下の桁から並べ、続きがあるときは最上位のビットを立てる。初めの画面は真っ白。
"""
import struct
import subprocess
import sys
from pathlib import Path

W, H, FPS = 320, 240, 24
CELL = (107, 80, 106, 80)  # 絵を収めるマス。左、上、幅、高さ
INK = 170     # これより暗いところを絵とみなす（切り出す範囲を決めるため）
WHITE = 240   # これより明るいところは白とみなす（動画の背景のむらを消す）
KEEP = 14     # 前のコマとの差がこれ以下なら、変わっていないとみなす（ざらつきを記録しない）
OUT = Path(__file__).resolve().parent.parent / "assets/opening.bin"


def number(n):
    out = bytearray()
    while n > 127:
        out.append(n & 127 | 128)
        n >>= 7
    out.append(n)
    return out


def video(source, filters):
    return subprocess.run(["ffmpeg", "-loglevel", "error", "-i", source, "-an", "-vf", filters, "-pix_fmt", "gray",
                           "-f", "rawvideo", "-"], check=True, capture_output=True).stdout


def ink_area(source):
    """どのコマかで絵が描かれる範囲。左、上、幅、高さ"""
    size = subprocess.run(["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries", "stream=width,height",
                           "-of", "csv=p=0", source], check=True, capture_output=True, text=True).stdout
    w, h = map(int, size.strip().split(",")[:2])
    raw = video(source, "format=gray")
    darkest = bytes([255]) * (w * h)
    for at in range(0, len(raw), w * h):
        darkest = bytes(map(min, darkest, raw[at:at + w * h]))
    rows = [y for y in range(h) if min(darkest[y * w:(y + 1) * w]) < INK]
    columns = [x for x in range(w) if min(darkest[x::w]) < INK]
    if not rows:
        sys.exit("絵が見つかりません")
    return columns[0], rows[0], columns[-1] - columns[0] + 1, rows[-1] - rows[0] + 1


def main():
    source = sys.argv[1]
    x, y, w, h = ink_area(source)
    left, top, cell_w, cell_h = CELL
    scale = min(cell_w / w, cell_h / h)
    to_w, to_h = int(w * scale), int(h * scale)
    print(f"絵の範囲 {w}x{h} を {to_w}x{to_h} に縮めます")
    raw = video(source, f"format=gray,crop={w}:{h}:{x}:{y}:exact=1,scale={to_w}:{to_h}:flags=area,"
                f"pad={W}:{H}:{left + (cell_w - to_w) // 2}:{top + (cell_h - to_h) // 2}:white,fps={FPS}")
    size = W * H
    count = len(raw) // size
    level = [min(15, round(v * 15 / WHITE)) for v in range(256)]
    shown = [15] * size
    out = bytearray(struct.pack("<HH", count, FPS))
    for i in range(count):
        frame = raw[i * size:(i + 1) * size]
        changed = []
        for at, v in enumerate(frame):
            new = level[v]
            if new != shown[at] and (new == 15 or abs(v - shown[at] * WHITE / 15) > KEEP):
                changed.append((at, new))
        runs = []  # [始まり, 明るさ…]。間が短ければ、変わっていない点も書いてつなげる
        for at, new in changed:
            if runs and at - runs[-1][0] - len(runs[-1][1]) < 4:
                start, values = runs[-1]
                values += shown[start + len(values):at]
                values.append(new)
            else:
                runs.append((at, [new]))
        body = bytearray()
        pos = 0
        for start, values in runs:
            body += number(start - pos) + number(len(values))
            pos = start + len(values)
            shown[start:pos] = values
            if len(values) % 2:
                values.append(0)
            body += bytes(a << 4 | b for a, b in zip(values[::2], values[1::2]))
        out += struct.pack("<I", len(body)) + body
    OUT.write_bytes(out)
    print(f"{OUT.name}: {count}コマ {count / FPS:.1f}秒 {len(out)}バイト")
    if len(sys.argv) > 2:
        Path(sys.argv[2]).write_bytes(b"P5 %d %d 15\n" % (W, H) + bytes(shown))


main()
