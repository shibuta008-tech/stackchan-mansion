"""対応表とダイヤルの絵柄。100x100 の座標で一度だけ定義し、画面用と印刷用の両方に使う。

python3 tools/icons.py で src/icons_data.h を生成する。
op: C=円(x,y,r) T=三角(x1,y1,x2,y2,x3,y3) R=四角(x,y,w,h)
最後の値は 1=絵の色 0=背景色
"""
from pathlib import Path

ICONS = [
    ("月", [("C", 50, 50, 38, 1), ("C", 66, 42, 32, 0)]),
    ("鍵", [("C", 30, 50, 20, 1), ("C", 30, 50, 10, 0), ("R", 48, 45, 42, 10, 1), ("R", 70, 55, 7, 14, 1), ("R", 83, 55, 7, 18, 1)]),
    ("眼", [("T", 6, 50, 50, 20, 94, 50, 1), ("T", 6, 50, 50, 80, 94, 50, 1), ("C", 50, 50, 19, 0), ("C", 50, 50, 11, 1)]),
    ("星", [("T", 50, 8, 26, 82, 65, 53, 1), ("T", 50, 8, 74, 82, 35, 53, 1), ("T", 8, 37, 92, 37, 50, 67, 1)]),
    ("館", [("T", 8, 46, 50, 12, 92, 46, 1), ("R", 18, 46, 64, 42, 1), ("R", 42, 62, 16, 26, 0), ("R", 26, 54, 11, 11, 0), ("R", 63, 54, 11, 11, 0)]),
    ("本", [("R", 8, 22, 39, 56, 1), ("R", 53, 22, 39, 56, 1), ("R", 47, 28, 6, 56, 1), ("R", 15, 34, 25, 5, 0), ("R", 15, 47, 25, 5, 0), ("R", 60, 34, 25, 5, 0), ("R", 60, 47, 25, 5, 0)]),
    ("鐘", [("C", 50, 16, 7, 1), ("C", 50, 42, 24, 1), ("R", 26, 42, 48, 26, 1), ("T", 26, 50, 12, 74, 26, 74, 1), ("T", 74, 50, 88, 74, 74, 74, 1), ("R", 26, 66, 48, 8, 1), ("C", 50, 82, 8, 1)]),
    ("蝋燭", [("C", 50, 25, 10, 1), ("T", 41, 21, 59, 21, 50, 4, 1), ("R", 48, 34, 4, 8, 1), ("R", 38, 42, 24, 38, 1), ("R", 20, 80, 60, 9, 1)]),
    ("砂時計", [("R", 20, 8, 60, 9, 1), ("R", 20, 83, 60, 9, 1), ("T", 26, 19, 74, 19, 50, 52, 1), ("T", 26, 81, 74, 81, 50, 48, 1), ("T", 38, 21, 62, 21, 50, 36, 0)]),
    ("王冠", [("T", 10, 26, 10, 74, 42, 74, 1), ("T", 50, 14, 24, 74, 76, 74, 1), ("T", 90, 26, 58, 74, 90, 74, 1), ("R", 10, 74, 80, 12, 1), ("C", 10, 24, 6, 1), ("C", 50, 14, 6, 1), ("C", 90, 24, 6, 1)]),
]


def svg(index, ink="#2b1d10", paper="#f3e7cb"):
    out = []
    for op in ICONS[index][1]:
        kind, *v, on = op
        c = ink if on else paper
        if kind == "C":
            out.append(f'<circle cx="{v[0]}" cy="{v[1]}" r="{v[2]}" fill="{c}"/>')
        elif kind == "T":
            out.append(f'<polygon points="{v[0]},{v[1]} {v[2]},{v[3]} {v[4]},{v[5]}" fill="{c}"/>')
        else:
            out.append(f'<rect x="{v[0]}" y="{v[1]}" width="{v[2]}" height="{v[3]}" fill="{c}"/>')
    return "".join(out)


def header():
    lines = ["// tools/icons.py が生成したファイル。直接編集しないこと。", "#pragma once", "#include <stdint.h>", "",
             "struct IconOp { char kind; int8_t v[6]; uint8_t ink; };", "struct Icon { const char* name; const IconOp* ops; uint8_t count; };", ""]
    for i, (_, ops) in enumerate(ICONS):
        body = ", ".join("{'%s', {%s}, %d}" % (o[0], ", ".join(map(str, (list(o[1:-1]) + [0] * 6)[:6])), o[-1]) for o in ops)
        lines.append(f"constexpr IconOp kIcon{i}[] = {{{body}}};")
    lines.append("constexpr Icon kIcons[10] = {")
    lines += [f'    {{"{name}", kIcon{i}, {len(ops)}}},' for i, (name, ops) in enumerate(ICONS)]
    return "\n".join(lines + ["};", ""])


if __name__ == "__main__":
    (Path(__file__).parent.parent / "src" / "icons_data.h").write_text(header(), encoding="utf-8")
