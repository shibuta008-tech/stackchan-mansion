"""中国語と韓国語の書体 src/font_han.h を作る。 python3 tools/make_font_han.py M5GFXのフォルダ

M5GFX に入っている書体 efont から、ゲームの文に出てくる字だけを取り出す（全部入れると3MBを超える）。
"""
import ast
import re
import sys
from pathlib import Path

SRC = Path(__file__).parent.parent / "src"
FONT = Path(sys.argv[1]) / "src/lgfx/Fonts/efont"
HEADER = 23  # u8g2 形式の見出しの長さ。続けて、英数字、漢字の索引、漢字が並ぶ

STR = r'"((?:[^"\\\n]|\\.)*)"'
TEXTS = r"[{(]\s*((?:%s\s*)+),\s*%s,\s*%s,\s*%s,\s*%s[})]" % ((STR,) * 5)  # 日本語, 英語, 簡体字, 繁体字, 韓国語
code = "".join((SRC / f).read_text(encoding="utf-8") for f in ("story.h", "rooms.h", "extra.h", "extra_dark.h", "game.cpp"))
code = re.sub(r"(?m)(^|\s)//.*$", "", code)
code = re.sub(r"(const char\* k\w+\[\w*\] = \{)", r"\1,", code)  # 1つの言語だけの配列を、TEXTS と見分ける
rest = "".join(re.findall(STR, re.sub(TEXTS, "", code)))  # 言語ごとの配列など。どの書体にも入れてみる


def kanji(s):
    return {ord(c) for c in s if 0xFF < ord(c) < 0xFFFF}


def load(kind, size):
    c = (FONT / f"lgfx_efont_{kind}.c").read_text(encoding="latin-1")
    start = c.index(f"lgfx_efont_{kind}_{size}[")
    body = c[c.index("=", start):c.index(";\n", start)]
    parts = re.findall(r'"((?:[^"\\]|\\.)*)"', body)
    # C の8進の書き方は Python と同じ
    return b"".join(ast.literal_eval('b"' + p + '"') for p in parts) + b"\0"


def subset(kind, size, wanted):
    data = load(kind, size)
    table = HEADER + int.from_bytes(data[21:23], "big")
    pos = table + int.from_bytes(data[table:table + 2], "big")
    glyphs = []
    while code := int.from_bytes(data[pos:pos + 2], "big"):
        if code in wanted:
            glyphs.append((code, data[pos:pos + data[pos + 2]]))
        pos += data[pos + 2]
    # 索引は [次のかたまりまでの距離, そのかたまりの最後の字] の繰り返し
    blocks = [glyphs[i:i + 32] for i in range(0, len(glyphs), 32)]
    index, step = b"", 4 * len(blocks)
    for i, b in enumerate(blocks):
        last = 0xFFFF if i == len(blocks) - 1 else b[-1][0]
        index += step.to_bytes(2, "big") + last.to_bytes(2, "big")
        step = sum(len(g) for _, g in b)
    return data[:table] + index + b"".join(g for b in blocks for _, g in b) + b"\0\0\0", {c for c, _ in glyphs}


out = ["// tools/make_font_han.py が生成したファイル。直接編集しないこと。",
       "// /efont/ の書体の一部。著作権表示と使用条件は次のとおり。", "//"]
out += [("// " + l).rstrip() for l in (FONT / "COPYRIGHT.txt").read_text(encoding="utf-8").strip().splitlines()]
out += ["#pragma once", "#include <M5GFX.h>", ""]
for name, kind, column in (("Zh", "cn", 3), ("Tw", "tw", 4), ("Ko", "kr", 5)):
    own = kanji("".join(m[column + 1] for m in re.finditer(TEXTS, code)))
    for size in (16, 24):
        data, have = subset(kind, size, own | kanji(rest))
        out.append(f"inline constexpr uint8_t kFont{name}{size}Data[] = {{")
        out += ["    " + ",".join(map(str, data[i:i + 32])) + "," for i in range(0, len(data), 32)]
        out += ["};", f"inline constexpr lgfx::U8g2font kFont{name}{size}{{kFont{name}{size}Data}};", ""]
        print(f"{name} {size}ドット: {len(have)}字 {len(data) / 1024:.0f}KB  書体に無い字:", "".join(map(chr, own - have)) or "なし")
(SRC / "font_han.h").write_text("\n".join(out), encoding="utf-8")
