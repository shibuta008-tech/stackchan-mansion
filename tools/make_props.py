"""印刷用の小道具 props/props.html（日本語）、props_en.html（英語）、props_zh.html（簡体字）、props_tw.html（繁体字）、props_ko.html（韓国語）を作る。 python3 tools/make_props.py"""
import math
import re
from pathlib import Path

from icons import ICONS, svg

ROOT = Path(__file__).parent.parent
INK, PAPER = "#2b1d10", "#f3e7cb"


def c_strings(name, lang):
    """story.h の配列 name に書かれた文字列を順に返す（画面と印刷物の文章を1か所で管理する）"""
    body = re.search(name + r"\[\] = \{(.*?)\n\};", STORY, re.S)[1]
    texts = re.findall(r'\{' + ", ".join(['"([^"]*)"'] * 5) + r'\}', body)  # {日本語, 英語, 簡体字, 繁体字, 韓国語}
    return [t[lang] for t in texts] if texts else re.findall(r'"([^"]*)"', body)


STORY = (ROOT / "src" / "story.h").read_text(encoding="utf-8")
CONFIG = (ROOT / "src" / "config.h").read_text(encoding="utf-8")
answer = [int(n) for n in re.search(r"kAnswer\[5\] = \{([^}]*)\}", CONFIG)[1].split(",")]


def hanged():
    wood, coat, leg = "#684828", "#96342e", "#304670"
    return (f'<path d="M22 300 V24 H198 V300" fill="none" stroke="{wood}" stroke-width="12"/>'
            f'<path d="M110 30 V62" stroke="{INK}" stroke-width="3"/>'
            f'<path d="M104 60 H118 V150 H104Z" fill="{leg}"/>'
            f'<path d="M106 148 L66 112 L104 84" fill="none" stroke="{leg}" stroke-width="14" stroke-linejoin="round"/>'
            f'<path d="M86 144 H134 L138 216 H82Z M84 208 L54 176 L86 158Z M136 208 L166 176 L134 158Z" fill="{coat}"/>'
            f'<circle cx="110" cy="240" r="24" fill="#e8c49c"/>'
            f'<path d="M88 250 Q110 282 132 250 Q110 262 88 250" fill="{INK}"/>'
            f'<circle cx="102" cy="240" r="2.5" fill="{INK}"/><circle cx="118" cy="240" r="2.5" fill="{INK}"/>')


def sun():
    s = ""
    for i in range(16):
        a, r = i * math.pi / 8, 98 if i % 2 else 80
        pts = [(110 + math.cos(a + d) * q, 150 + math.sin(a + d) * q) for d, q in ((-.17, 46), (0, r), (.17, 46))]
        s += '<polygon fill="#de8028" points="' + " ".join(f"{x:.1f},{y:.1f}" for x, y in pts) + '"/>'
    return s + (f'<circle cx="110" cy="150" r="50" fill="#f0ba3c"/><circle cx="93" cy="142" r="4" fill="{INK}"/>'
                f'<circle cx="127" cy="142" r="4" fill="{INK}"/><path d="M92 164 Q110 180 128 164" fill="none" stroke="{INK}" stroke-width="3"/>')


def pentagram():
    pts = [(110 + 100 * math.sin(i * 4 * math.pi / 5), 110 - 100 * math.cos(i * 4 * math.pi / 5)) for i in range(5)]
    return (f'<svg viewBox="0 0 220 210"><polygon points="{" ".join(f"{x:.1f},{y:.1f}" for x, y in pts)}" fill="none" '
            f'stroke="{INK}" stroke-width="4" stroke-linejoin="round"/></svg>')


def tarot(number, name, art):
    return f'<div class="tarot"><b>{number}</b><svg viewBox="0 0 220 310">{art}</svg><span>{name}</span></div>'


def half(indices):
    cells = "".join(f'<div class="cell"><b>{i}</b><svg viewBox="0 0 100 100">{svg(i, INK, PAPER)}</svg></div>' for i in indices)
    return f'<div class="half">{cells}</div>'


TEXT = ({
    "code": "ja", "title": "洋館の遺言 小道具", "song": "1973年録音 童歌", "hanged": "吊るされた男", "sun": "太陽",
    "diary": ("操作覚書　宗一郎",
              "五ツノ数字錠ハ、我ガ末期ノ覚書ニ従ヒシ時ノミ現ル。",
              "此ノ機械ハ、己ノ傾キト向キヲ知リ、光ト色ヲ見、音ヲ聴キ、触ルル手ヲ覚ユ。",
              "五ツノ絵ハ、我ガ書斎ノ品々ガ教フ。品ノ示ス通リニ機械ヲ扱フベシ。",
              "錠ニハ数ヲ入レルベシ。絵ノママニテハ開カズ。",
              "絵ト数ヲ結ブ表ハ、赤ト青ノ眼鏡ニ預ケタリ。"),
}, {
    "code": "en", "title": "The Mansion's Will - props", "song": "Lullaby, rec. 1973", "hanged": "Hanged Man", "sun": "Sun",
    "diary": ("On the Use of the Machine<br>Soichiro",
              "The five number dials appear only to one who follows my dying memorandum.",
              "This machine knows how it leans and which way it faces. It sees light and color, hears sound, "
              "and feels the hand that touches it.",
              "The things in my study shall teach thee the five pictures. Handle the machine as each of them bids.",
              "Set numbers upon the dials. The pictures alone will not open them.",
              "The chart that binds pictures to numbers I have entrusted to the glasses of red and blue."),
}, {
    "code": "zh-CN", "title": "洋馆的遗言 小道具", "song": "1973年录音 童谣", "hanged": "倒吊人", "sun": "太阳",
    "diary": ("操作备忘　宗一郎",
              "五枚数字锁，唯有依吾临终便条而行之时方现。",
              "此机械能知己身之倾斜与朝向，能见光与色，能闻声，能觉触摸之手。",
              "五幅图案，由吾书房诸物告之。当依各物所示操作机械。",
              "锁中须入数字。仅凭图案，不能开之。",
              "连结图案与数字之表，已托付于红蓝之眼镜。"),
}, {
    "code": "zh-TW", "title": "洋館的遺言 小道具", "song": "1973年錄音 童謠", "hanged": "吊人", "sun": "太陽",
    "diary": ("操作備忘　宗一郎",
              "五枚數字鎖，唯有依吾臨終字條而行之時方現。",
              "此機械能知己身之傾斜與朝向，能見光與色，能聞聲，能覺觸摸之手。",
              "五幅圖案，由吾書房諸物告之。當依各物所示操作機械。",
              "鎖中須入數字。僅憑圖案，不能開之。",
              "連結圖案與數字之表，已託付於紅藍之眼鏡。"),
}, {
    "code": "ko", "title": "저택의 유언 소도구", "song": "1973년 녹음 동요", "hanged": "매달린 남자", "sun": "태양",
    "diary": ("조작 비망록<br>소이치로",
              "다섯 개의 숫자 자물쇠는 나의 마지막 쪽지를 따른 자에게만 나타난다.",
              "이 기계는 제 몸의 기울기와 방향을 알고, 빛과 색을 보고, 소리를 듣고, 만지는 손을 느낀다.",
              "다섯 개의 그림은 내 서재의 물건들이 가르쳐 준다. 물건이 이르는 대로 기계를 다루어라.",
              "자물쇠에는 숫자를 넣어라. 그림 그대로는 열리지 않는다.",
              "그림과 숫자를 잇는 표는 붉고 푸른 안경에 맡겨 두었다."),
})
# 英語と韓国語は横書きにする
ENGLISH = """.memo, .diary, .letter div { writing-mode: horizontal-tb; letter-spacing: 0 }
body { font-family: Georgia, "Times New Roman", serif }
.memo { display: flex; align-items: center; justify-content: center; text-align: center; font-size: 30pt }
.diary { line-height: 1.8 }
.diary h2 { margin: 0 0 8mm }
.diary p { margin: 0 0 6mm }
.letter div { font-size: 22pt; line-height: 1.7 }
"""


CHINESE = 'body { font-family: "Songti SC", "Noto Serif SC", "SimSun", serif }\n'
TAIWAN = 'body { font-family: "Songti TC", "Noto Serif TC", "PMingLiU", serif }\n'
KOREAN = ENGLISH.replace('Georgia, "Times New Roman"', '"AppleMyungjo", "Noto Serif KR", "Batang"') + "body { word-break: keep-all }\n"


def page(lang):
    t, spaced = TEXT[lang], lang in (1, 4)  # 単語の間を空けて横書きにする言語
    own = ("", "En", "Zh", "Tw", "Ko")[lang]  # 言語ごとに別の配列になっている文
    lyrics = "<br>".join(s if spaced else s.replace(" ", "　") for s in c_strings("kSong", lang))
    note_html = "<br>".join(c_strings("kNote", lang))
    safe_html = "<br>".join(c_strings("kSafe", lang))
    memo_html = "<br>".join(c_strings("kMemo" + own, lang))
    letter = "<br>".join(c_strings("kLetter" + own, lang))
    if spaced:
        memo_html = f"<div>{memo_html}</div>"
    diary = "\n".join(f"<p>{p}</p>" for p in t["diary"][1:])
    return f"""<!DOCTYPE html>
<html lang="{t["code"]}"><head><meta charset="utf-8"><title>{t["title"]}</title>
<style>
@page {{ size: A4; margin: 0 }}
* {{ box-sizing: border-box; margin: 0 }}
body {{ background: #777; color: {INK}; font-family: "Hiragino Mincho ProN", "Yu Mincho", "Noto Serif JP", serif;
  -webkit-print-color-adjust: exact; print-color-adjust: exact }}
section {{ width: 210mm; height: 297mm; margin: 8mm auto; padding: 18mm; background: {PAPER}; position: relative; overflow: hidden; break-after: page }}
@media print {{ body {{ background: none }} section {{ margin: 0 }} }}
.memo, .diary {{ writing-mode: vertical-rl; height: 100%; width: 100% }}
.memo {{ font-size: 34pt; line-height: 2.1; letter-spacing: .12em; padding: 8mm 6mm }}
.diary {{ font-size: 18pt; line-height: 2.15; letter-spacing: .08em; border: 1px solid {INK}; padding: 12mm }}
.diary h2 {{ font-size: 24pt; font-weight: normal; margin-left: 6mm }}
.diary p {{ margin-left: 5mm }}
.song {{ height: 118mm; border: 1px dashed {INK}; padding: 8mm 12mm; font-size: 15pt; line-height: 1.95; text-align: center }}
.song h2 {{ font-size: 18pt; font-weight: normal; margin-bottom: 2mm }}
.black {{ height: 72mm; margin-top: 10mm; background: #0c0a10; color: #e8e0f4; padding: 11mm 13mm; font-size: 19pt; line-height: 2 }}
.plate {{ width: 100mm; border: 1px dashed {INK}; background: #ceb076; text-align: center; padding: 8mm 0; font-size: 17pt; line-height: 1.65 }}
.tarots {{ display: flex; flex-wrap: wrap; align-content: center; gap: 10mm; justify-content: center; align-items: center }}
.tarot {{ width: 80mm; height: 138mm; border: 1px dashed {INK}; text-align: center; padding: 5mm; font-size: 17pt; display: flex; flex-direction: column; justify-content: space-between }}
.tarot b {{ font-weight: normal }} .tarot svg {{ height: 98mm }}
.letter {{ display: flex; align-items: center; justify-content: center; gap: 14mm }}
.letter svg {{ width: 80mm }}
.letter div {{ writing-mode: vertical-rl; font-size: 26pt; line-height: 2; letter-spacing: .12em }}
.chart {{ display: flex; flex-direction: column; justify-content: center }}
.half {{ display: grid; grid-template-columns: repeat(5, 1fr); height: 95mm; align-items: center }}
.cell {{ text-align: center }} .cell b {{ font-size: 30pt; font-weight: normal; display: block }} .cell svg {{ width: 27mm }}
{('', ENGLISH, CHINESE, TAIWAN, KOREAN)[lang]}</style></head><body>
<section><div class="memo">{memo_html}</div></section>
<section><div class="diary"><h2>{t["diary"][0]}</h2>
{diary}</div></section>
<section><div class="song"><h2>{t["song"]}</h2>{lyrics}</div>
<div class="black">{note_html}</div></section>
<section class="tarots">{tarot("XII", t["hanged"], hanged())}{tarot("XIX", t["sun"], sun())}<div class="plate">{safe_html}</div></section>
<section class="letter">{pentagram()}<div>{letter}</div></section>
<section class="chart">{half(range(5))}{half(range(5, 10))}</section>
</body></html>
"""


for lang, name in enumerate(("props.html", "props_en.html", "props_zh.html", "props_tw.html", "props_ko.html")):
    (ROOT / "props" / name).write_text(page(lang), encoding="utf-8")
print("props/props.html props_en.html props_zh.html props_tw.html props_ko.html", "答え:", "・".join(ICONS[n][0] for n in answer))
