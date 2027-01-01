#!/usr/bin/env python3
"""戦いの曲の MIDI（assets/battle.mid）を、StackChan で鳴らすデータ（src/bgm_data.h）に変換する。

  python3 tools/make_bgm.py [MIDIファイル]

- チャンネル 1=メロディ 2=ハモり 3=ベース 10=ドラム（36=バスドラム 38=スネア 42=ハイハット）。ほかは無視する
- 1つのチャンネルで同時に鳴るのは1音。重なったときは、後の音が前の音を止める
- マーカー loopStart から loopEnd までを繰り返す。なければ、曲全体を繰り返す
- 音色と音の大きさは src/synth.h で作る。MIDI の音色番号や、途中で変わるテンポは使わない
"""
import pathlib
import sys

root = pathlib.Path(__file__).resolve().parent.parent
data = pathlib.Path(sys.argv[1] if len(sys.argv) > 1 else root / "assets/battle.mid").read_bytes()
if data[:4] != b"MThd":
    sys.exit("MIDI ファイルではありません")
ppq = int.from_bytes(data[12:14], "big")
if ppq & 0x8000:
    sys.exit("この MIDI の時間の表し方（SMPTE）には対応していません")
PPQ = 96  # 書き出すときの、4分音符の長さ
VOICE = {0: 0, 1: 1, 2: 2}
DRUM = {35: 3, 36: 3, 38: 4, 40: 4, 42: 5, 44: 5, 46: 5}
notes, marks, tempo, end = [], {}, None, 0
pos = 14
while pos + 8 <= len(data):
    size = int.from_bytes(data[pos + 4:pos + 8], "big")
    i, stop, at, status, held = pos + 8, pos + 8 + size, 0, 0, {}
    if data[pos:pos + 4] != b"MTrk":
        pos = stop
        continue

    def number():
        global i
        v = 0
        while True:
            v = v << 7 | data[i] & 127
            i += 1
            if not data[i - 1] & 128:
                return v

    while i < stop:
        at += number()
        if data[i] & 128:
            status = data[i]
            i += 1
        if status == 0xFF:
            kind = data[i]
            i += 1
            n = number()
            body = data[i:i + n]
            i += n
            if kind == 0x51 and tempo is None:
                tempo = int.from_bytes(body, "big")
            if kind == 6:
                marks[body.decode("utf-8", "replace").strip()] = at
        elif status in (0xF0, 0xF7):
            i += number()
        else:
            kind, ch = status >> 4, status & 15
            a = data[i]
            b = 0 if kind in (12, 13) else data[i + 1]
            i += 1 if kind in (12, 13) else 2
            if kind in (8, 9) and (ch, a) in held:
                t, v = held.pop((ch, a))
                voice = DRUM.get(a) if ch == 9 else VOICE.get(ch)
                if voice is not None:
                    notes.append((t, voice, a, at - t, v))
            if kind == 9 and b:
                held[ch, a] = at, b
    end = max(end, at)
    pos = stop
if not notes:
    sys.exit("鳴らせる音がありません（チャンネル 1・2・3・10 だけを使います）")
scale = lambda t: round(t * PPQ / ppq)
start, stop = scale(marks.get("loopStart", 0)), scale(marks.get("loopEnd", end))
notes = sorted((scale(t), v, n, max(1, scale(l)), vel) for t, v, n, l, vel in notes if scale(t) < stop)
if stop > 65535 or stop <= start:
    sys.exit("曲が長すぎるか、繰り返しの位置が正しくありません")
bpm = 60e6 / (tempo or 500000)
rows = [", ".join("{%d, %d, %d, %d, %d}" % (t, min(l, 65535), v, n, vel) for t, v, n, l, vel in notes[k:k + 6])
        for k in range(0, len(notes), 6)]
(root / "src/bgm_data.h").write_text(f"""// tools/make_bgm.py が assets/battle.mid から作るファイル。直接は書き換えない
#pragma once
#include <stdint.h>

namespace bgm {{
struct Note {{
    uint16_t at, len;  // 4分音符 = {PPQ}
    uint8_t voice;     // 0=メロディ 1=ハモり 2=ベース 3=バスドラム 4=スネア 5=ハイハット
    uint8_t note, vel;
}};
constexpr float kTicksPerSecond = {bpm * PPQ / 60:.3f}f;  // テンポ {bpm:.0f}
constexpr uint16_t kLoopStart = {start}, kLoopEnd = {stop};
constexpr Note kNotes[] = {{
    {(chr(44) + chr(10) + "    ").join(rows)},
}};
}}  // namespace bgm
""")
print(f"src/bgm_data.h {len(notes)}音 {len(notes) * 8 / 1024:.1f}KB テンポ{bpm:.0f} "
      f"前奏{start / PPQ * 60 / bpm:.1f}秒 繰り返し{(stop - start) / PPQ * 60 / bpm:.1f}秒")
