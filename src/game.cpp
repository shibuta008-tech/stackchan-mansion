#include "game.h"
#include "fonts.h"

#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <algorithm>
#include <iterator>
#include <string>
#include <vector>

#include "config.h"
#include "extra.h"
#include "hal.h"
#include "icons_data.h"
#include "rooms.h"
#include "color.h"
#include "sprite.h"
#include "star.h"
#include "story.h"
#include "synth.h"

namespace game {
namespace {

constexpr uint32_t rgb(uint8_t r, uint8_t g, uint8_t b) { return (uint32_t(r) << 16) | (uint32_t(g) << 8) | b; }
constexpr uint32_t kPaper = rgb(243, 231, 203);
constexpr uint32_t kInk = rgb(43, 29, 16);
constexpr uint32_t kGold = rgb(214, 170, 92);
constexpr uint32_t kText = rgb(238, 232, 218);
constexpr uint32_t kPanel = rgb(26, 22, 30);
constexpr uint32_t kRed = rgb(214, 62, 52);
constexpr uint32_t kGreen = rgb(74, 208, 130);
constexpr uint32_t kGray = rgb(70, 74, 80);
constexpr uint32_t kWhite = rgb(255, 255, 255), kBlack = rgb(0, 0, 0), kLightGray = rgb(190, 190, 190);
constexpr uint32_t kUiBg = rgb(16, 18, 22);


LGFX_Sprite* g;
Scene cur;
uint32_t t0;            // 場面が始まった時刻
size_t page;            // 会話のページ
uint32_t pageAt;
bool camOk, micOk;
bool memoRead;          // 一度メモを読み終えたか
uint32_t skipSince;

uint16_t brightRef;     // 明るいときの照度
uint32_t darkSince;
bool dozing;            // 暗いので目を閉じている
float darkLid;          // 暗さで決まるまぶた。1=開いている 0=閉じている
uint32_t darkLidAt;
int knocks;
uint32_t firstKnock;
uint8_t prevHead;
uint32_t headDownAt;

uint8_t dial[5];
int wrongCount;
uint32_t wrongAt;

// ---- マイク ----
constexpr int kVoiceWindow = 100;  // 2秒
bool voiced[kVoiceWindow];
int voicedCount, quietChunks, level;
float noise;            // 周囲の雑音の大きさ（-1=未測定）
bool heard;             // 名乗る声を検知した
int claps;
uint32_t lastClap;
float clapNoise;

// ---- カメラ ----
constexpr int kGridW = 16, kGridH = 12;
uint8_t grid[kGridW * kGridH], prevGrid[kGridW * kGridH];
bool moving[kGridW * kGridH];
int camFrames, camMean, camDev, movingCells, motion;
uint32_t lastMotion;
uint32_t doneAt;        // 検知が完了した時刻（0=まだ）
uint32_t strokeAt;
int strokeStep;

// ---- 顔 ----
uint32_t nextBlink, nextGaze;
int gazeX, gazeY;

// ---- 書斎 ----
bool solved[5];         // 手に入れた数字
bool windowsOpen;       // 五つの窓を一度開けたか
bool hasKey;
bool drawerOpen;        // 鍵で引き出しを開けたか
uint32_t openedAt;      // 引き出しを開けた時刻（0=閉じている）
int clueIndex;

// ---- 手がかりが現れる演出。目を閉じる → 光が集まる → 光がはじけて絵が浮かぶ ----
constexpr uint32_t kGatherAt = 900, kBurstAt = 2300, kShownAt = 3300;
uint32_t revealAt;      // 演出の始まり
int revealNote;         // 鳴らし終えた音の数
bool talking;           // 寝言を話しているところ。画面に触れると演出へ進む
int revealGlow;         // いまの LED の明るさ（0-16）
Scene operateFrom;      // 「戻る」で帰る画面
Scene room = Scene::Study;  // 書斎の、最後にいた画面。品を調べ終えるとここに帰る
bool authed;            // 認証を終えたか
bool everAuthed;        // このゲームで一度でも認証を終えたか。保存する
bool shortAuth;         // 続きから始めたので、認証を省く
uint32_t songMs;        // 歌の長さ
uint32_t playAt;        // テープの再生を始めた時刻（0=停止中）
float ballX, ballY, ballVx, ballVy;
uint32_t ballAt;

enum class Pose { None, Up, Side, Down };
Pose pose;
uint32_t poseAt;
hal::Accel poseRef;
int lightBase;
uint32_t lightAt;
bool ledOn;

// ---- 顔に描く星 ----
std::vector<star::Point> stroke;  // 指でなぞった線
bool drawing;           // 指が触れている
uint32_t liftedAt;      // 指を離した時刻

// ---- 首を手で回したときの警告 ----
float neckRef, neckLast;  // 基準の向きと、最後に動いたときの向き
uint32_t neckMovedAt;     // 最後に首が動いた時刻
uint32_t neckReadAt;
uint32_t neckOkAt;        // 最後に首の向きを読めた時刻
uint32_t warnAt;          // 警告を出した時刻（0=出していない）
bool neckTurned;          // 警告を出してから、まだ正面に戻していない
bool homeCheck;           // 「戻る」を押したので、首がずれていれば正面に戻す
uint32_t handsOnAt;       // 最後に、触れているか動いていた時刻
bool homing;              // 操作画面で、正面に戻り終えるのを待っている

// ---- 対応表（赤と青を写す / リモコンを向ける）----
bool camLive;            // カメラが起動した（映像が暗くて camOk が false のときも含む）
int whiteRun;            // 白いものが続けて見えた回数
bool whiteMoved;         // 認証の画面で、何かが動いた
bool whiteFailed;        // 時間内に白が見つからず、もう一度か、このまま進むかを選んでもらっている
int colorRun[2];         // 赤・青が続けて見えた回数
bool colorAway[2];       // 操作を始めてから、その色が見えていないときがあった
uint32_t colorAt[2];     // 赤・青を最後に認めた時刻（0=まだ）
float colorShare[2];     // 映像のうち、赤・青が占める割合（%）
uint32_t lookAt;         // 最後に映像を調べた時刻
uint32_t remoteSeen;     // これまでに数えたリモコンの信号
bool chartFound;
Scene notebookFrom;
int notebookTab;        // 0=父のメモ 1=手がかり 2=歌詞
int songHeard;          // わらべ歌を何行目まで聴いたか。1行でも聴くと歌詞のページが増える

// ---- ヒント ----
Scene settingsFrom;      // 設定を閉じたら帰る画面
int hintTab;            // 0=センサーの説明書 1=操作中のガイド 2=解答動画
int sensor = -1;        // 説明書で開いているセンサー。-1 は一覧
bool gearHeld;          // 右上のボタンに触れている。離したら開く
bool placesOpen;        // 行き先（父の書斎・紗世の部屋・設定）を選んでいるところ
const Page* sayoLine;   // 紗世がいま話していること。nullptr なら、尋ねることを選んでいる
uint32_t sayoAskAt;     // 選べるようになった時刻
int sayoAsked[std::size(story::kTopics)];  // 尋ねた回数。答えを順に言うため
bool sayoMet;           // 部屋を一度訪ねた
// 指で動かす一覧
struct List {
    float y, speed;       // 上にどれだけ送ったか（px）と、その速さ（px/秒）
    int startY, lastY;
    bool held, moved;     // 触れている / 触れてから動かした（離しても開かない）
    uint32_t at;
} list;                   // ヒント1の一覧
bool guide;             // 操作中のガイドを出す

uint32_t micResumeAt;   // 金庫の音を鳴らすために止めたマイクを再開する時刻（0=止めていない）

// ---- 金庫 ----
float yaw;              // 本体の向き（度）。右回りが正
float yawBias;          // 止まっているのに出る値
float yawStep;          // 最後に「カチッ」と鳴った向き
uint32_t yawAt, yawStillAt;
int8_t turns[8];        // 最近の回し方。1=右へ1つ -1=左へ1つ。新しいものが後ろ
uint32_t cycleAt;       // 光り始めた時刻
bool holdFrame;         // もうすぐ光るので、今回は画面を描かない
int judgedCycle;        // 判定を終えた周の番号
int32_t micOffset;
uint32_t beatAt[16];    // 最近の拍手の時刻。新しいものが後ろ
bool beatArmed;         // 前の拍手の音が静まったか
int beatPeak;

uint32_t elapsed() { return hal::now() - t0; }

// 進行役が早送りに使う右上の隅
bool inSkipCorner(const hal::Touch& t) { return t.x >= 270 && t.y < 36; }

struct Rect { int x, y, w, h; };
constexpr Rect kBackButton = {8, 8, 64, 32};
constexpr Rect kContinueButton = {20, 200, 132, 32}, kNewButton = {168, 200, 132, 32};
constexpr Rect kExtrasButton = {8, 8, 104, 32};
constexpr Rect kNameButton = {80, 207, 160, 30};

constexpr int kCell = 25;  // 迷路の1マス

// 指で押しやすいよう、見た目より少し広く反応させる
bool hit(const Rect& r) {
    auto t = hal::touch();
    return t.pressed && t.x >= r.x - 6 && t.x < r.x + r.w + 6 && t.y >= r.y - 4 && t.y < r.y + r.h + 4;
}

// ---------------------------------------------------------------- 文字
size_t utf8Len(char c) {
    uint8_t u = uint8_t(c);
    return u < 0x80 ? 1 : u < 0xE0 ? 2 : u < 0xF0 ? 3 : 4;
}

// 1文字を出す間隔。英語は文字の数が多いので速くする
int charMs(int ja) { return english() ? ja / 2 : ja; }

// 会話や解説の行の高さ。中国語と韓国語は文字が大きい
int lineHeight() { return bigText() ? 27 : 25; }

int countChars(const char* s) {
    int n = 0;
    for (; *s; s += utf8Len(*s)) ++n;
    return n;
}

// 折り返しながら先頭 limit 文字だけ描き、行の数を返す。句読点は行頭に置かない。英語と韓国語は単語の途中で折り返さない
int drawWrapped(const char* s, int x, int y, int width, int lineH, int limit) {
    int cx = x, lines = 1;
    char before = ' ';
    for (; *s && limit > 0; --limit) {
        if (spaced() && before == ' ' && *s != ' ' && *s != '\n') {  // 単語の頭で、行に収まるかを見る
            std::string whole(s, strcspn(s, " \n"));
            if (cx > x && cx + g->textWidth(whole.c_str()) > x + width) {
                cx = x;
                y += lineH;
                ++lines;
            }
        }
        before = *s == '\n' ? ' ' : *s;
        if (*s == '\n') {
            cx = x;
            y += lineH;
            ++lines;
            ++s;
            continue;
        }
        size_t n = utf8Len(*s);
        std::string ch(s, n);
        int w = g->textWidth(ch.c_str());
        bool closing = ch == "、" || ch == "。" || ch == "」" || ch == "』" || ch == "？" || ch == "，" || ch == "！";
        if (!spaced() && cx + w > x + width && !closing) {
            cx = x;
            y += lineH;
            ++lines;
        }
        g->drawString(ch.c_str(), cx, y);
        cx += w;
        s += n;
    }
    return lines;
}

// 幅に収まる大きさの文字を選ぶ。英語は長くなることがある
void setFontToFit(const char* text, int width) {
    g->setFont(kFontUi);
    if (g->textWidth(text) > width) g->setFont(kFontUiS);
}

void centered(const char* s, int y) {
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(s, 160, y);
    g->setTextDatum(textdatum_t::top_left);
}

void drawButton(const Rect& r, const char* label, const lgfx::IFont* font) {
    g->fillRoundRect(r.x, r.y, r.w, r.h, 7, kGold);
    g->setFont(font);
    g->setTextColor(kInk);
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString(label, r.x + r.w / 2, r.y + r.h / 2);
    g->setTextDatum(textdatum_t::top_left);
}

void drawButton(const Rect& r, const char* label) {
    setFontToFit(label, r.w - 8);
    drawButton(r, label, g->getFont());
}

// 枠だけの控えめなボタン
void drawBack(const Rect& r = kBackButton, const char* label = ui::kBack, const lgfx::IFont* font = kFontUiS) {
    g->fillRoundRect(r.x, r.y, r.w, r.h, 7, kUiBg);
    g->drawRoundRect(r.x, r.y, r.w, r.h, 7, kGold);
    g->setFont(font);
    g->setTextColor(kText);
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString(label, r.x + r.w / 2, r.y + r.h / 2);
    g->setTextDatum(textdatum_t::top_left);
}

// ---------------------------------------------------------------- 絵
void drawIcon(int index, int x, int y, int size, uint32_t ink, uint32_t paper) {
    const Icon& icon = kIcons[index];
    auto s = [size](int v) { return (v * size + 50) / 100; };
    for (int i = 0; i < icon.count; ++i) {
        const IconOp& o = icon.ops[i];
        uint32_t c = o.ink ? ink : paper;
        if (o.kind == 'C') g->fillCircle(x + s(o.v[0]), y + s(o.v[1]), s(o.v[2]), c);
        if (o.kind == 'T') g->fillTriangle(x + s(o.v[0]), y + s(o.v[1]), x + s(o.v[2]), y + s(o.v[3]), x + s(o.v[4]), y + s(o.v[5]), c);
        if (o.kind == 'R') g->fillRect(x + s(o.v[0]), y + s(o.v[1]), s(o.v[2]), s(o.v[3]), c);
    }
}

// 開いた絵（320x240、RGB565）。JPEG を開くのは時間がかかるので、最後に使った3枚を控えておく。開けなければ nullptr
const uint8_t* openPicture(hal::Picture p) {
    constexpr int kKeep = 3;
    static LGFX_Sprite* kept[kKeep];
    static int keptIndex[kKeep] = {-1, -1, -1}, last;
    static uint32_t usedAt[kKeep], uses;
    if (keptIndex[last] != int(p)) {
        int found = int(std::find(keptIndex, keptIndex + kKeep, int(p)) - keptIndex);
        last = found < kKeep ? found : int(std::min_element(usedAt, usedAt + kKeep) - usedAt);
    }
    usedAt[last] = ++uses;
    auto*& k = kept[last];
    if (!k) {
        k = new LGFX_Sprite;
        k->setColorDepth(16);
        k->setPsram(true);
        k->createSprite(320, 240);
    }
    if (!k->getBuffer()) return nullptr;
    if (keptIndex[last] != int(p)) {
        size_t size = 0;
        const uint8_t* data = hal::picture(p, size);
        bool ok = k->drawJpg(data, size, 0, 0);
        if (!ok) k->fillScreen(rgb(34, 24, 20));
        keptIndex[last] = int(p);
        hal::log("picture %d size=%d ok=%d", int(p), int(size), ok);
    }
    return static_cast<const uint8_t*>(k->getBuffer());
}

constexpr int kRowBytes = 320 * 2;
uint8_t* row(int y) { return static_cast<uint8_t*>(g->getBuffer()) + y * kRowBytes; }

// 場面の絵を、画面の上から rows 行だけ敷く。絵の先頭の skip 行は飛ばす
void drawPicture(hal::Picture p, int rows = 240, int skip = 0) {
    if (const uint8_t* from = openPicture(p)) memcpy(row(0), from + skip * kRowBytes, rows * kRowBytes);
    else g->fillRect(0, 0, 320, rows, rgb(34, 24, 20));
}

// 絵の上に文字を重ねるところを、半分の明るさにする
void shade(int y, int h) {
    auto* c = reinterpret_cast<uint16_t*>(row(y));
    for (int i = 0; i < 320 * h; ++i) {
        uint16_t v = __builtin_bswap16(c[i]);  // 上位バイトが先
        c[i] = __builtin_bswap16(v >> 1 & 0x7BEF);
    }
}

// 触れると次へ進めることを表す、点滅する下三角
void drawNext() {
    if ((hal::now() / 400) % 2) g->fillTriangle(298, 226, 310, 226, 304, 233, kGold);
}

// 大事なものが下のほうにある絵は、文章の欄に隠れないよう、上へずらして見せる
int picturePan(hal::Picture p) {
    switch (p) {
        case Pic::Fog: case Pic::Water: return 62;
        case Pic::Gate: case Pic::Frogs: return 50;
        case Pic::StationClear: return 24;
        case Pic::Harbor: case Pic::Breakfast: return 18;
        case Pic::Bridge: return 46;
        case Pic::Form: return 42;
        case Pic::Window: return 50;
        case Pic::Office: return 30;
        case Pic::Home: return 50;
        case Pic::Altar: return 80;
        case Pic::Homes: return 60;
        case Pic::Lattice: return 50;
        case Pic::Border: return 50;
        case Pic::Assembly: return 90;
        case Pic::ValleyNight: return 40;
        case Pic::Corridor: case Pic::Pale: case Pic::Tall: return 34;
        case Pic::Lock: return 52;
        case Pic::Handle: return 70;
        case Pic::Mist: return 76;
        case Pic::Entry: case Pic::Behind: return 24;
        case Pic::Room: case Pic::Left: case Pic::Exit: return 84;
        case Pic::Chair: case Pic::Hand: case Pic::Lying: return 70;
        case Pic::Wall: return 80;
        default: return 0;
    }
}

void lightStation(const Page& p);  // extra_play.h

// 下の欄に、話している人と文を出す
void drawWords(const Page& p, bool next = true) {
    g->fillRect(0, 136, 320, 104, kPanel);
    g->drawFastHLine(0, 136, 320, kGold);
    int y = 148;
    g->setFont(kFontS);
    if (p.who[0]) {
        g->fillRect(10, 125, g->textWidth(p.who) + 16, 22, kGold);
        g->setTextColor(kInk);
        g->drawString(p.who, 18, 128);
        y = 154;
    }
    g->setFont(kFontM);
    g->setTextColor(kText);
    int shown = (hal::now() - pageAt) / charMs(45);
    drawWrapped(p.text, 14, y, 294, lineHeight(), shown);
    if (next && shown >= countChars(p.text)) drawNext();
}

void drawDialog(const Page& p, bool next = true) {
    drawPicture(p.picture, 136, picturePan(p.picture));
    if (cur == Scene::Tale) lightStation(p);
    drawWords(p, next);
}

// 絵の上を、薄い霧が左から右へゆっくり流れる
void fogAt(uint8_t (&thick)[320]) {
    float t = hal::now() / 1000.0f;
    for (int x = 0; x < 320; ++x) {
        float v = sinf((x - t * 14) / 47) + sinf((x - t * 23) / 29 + 2) * 0.6f;
        thick[x] = uint8_t(std::max(0.0f, v + 0.4f) * 5);  // 0〜10（32 で真っ白な霧）
    }
}
void drawFog(int y, int h) {
    static uint8_t thick[320];
    fogAt(thick);
    constexpr int kR = 11, kG = 27, kB = 15;  // 霧の色（RGB565）
    for (int j = 0; j < h; ++j) {
        auto* c = reinterpret_cast<uint16_t*>(row(y + j));
        int edge = std::min(j, h - 1 - j) * 64 / h;  // 上下の端ほど薄い。0〜32
        for (int x = 0; x < 320; ++x) {
            int a = thick[x] * edge / 32;
            if (!a) continue;
            uint16_t v = __builtin_bswap16(c[x]);
            int r = v >> 11, gr = v >> 5 & 63, b = v & 31;
            r += (kR - r) * a / 32;
            gr += (kG - gr) * a / 32;
            b += (kB - b) * a / 32;
            c[x] = __builtin_bswap16(r << 11 | gr << 5 | b);
        }
    }
}

// 古い紙を、上端が y、高さが h になるよう縦に伸び縮みさせて敷く
void drawPaper(int y, int h) {
    constexpr int kTop = 14, kBottom = 232;  // 絵の中の、紙の上端と下端
    const uint8_t* from = openPicture(hal::Picture::Paper);
    if (!from) {
        g->fillScreen(rgb(24, 16, 14));
        g->fillRect(26, y, 268, h, kPaper);
        return;
    }
    for (int i = 0; i < 240; ++i) {
        int src = i < y ? i * kTop / y
                : i < y + h ? kTop + (i - y) * (kBottom - kTop) / h
                : kBottom + (i - y - h) * (240 - kBottom) / (240 - y - h);
        memcpy(row(i), from + src * kRowBytes, kRowBytes);
    }
}

void drawMemo(int top = 16, int lineH = 21) {
    g->setFont(kFontM);
    g->setTextColor(kInk);
    if (spaced()) {
        int y = top + (top < 40 ? 28 : 14);
        for (const char* line : yoko(story::kMemoEn, story::kMemoKo)) {
            centered(line, y);
            y += 31;
        }
        return;
    }
    if (chinese()) lineH = 25;
    int col = 0;
    for (const char* line : chinese() ? han(story::kMemoZh, story::kMemoTw) : story::kMemo) {
        int y = top;
        for (const char* s = line; *s; s += utf8Len(*s)) {
            g->drawString(std::string(s, utf8Len(*s)).c_str(), 252 - col * 48, y);
            y += lineH;
        }
        ++col;
    }
}

// 機械としての画面。手順の番号と案内だけを出す
void drawDevice(const char* step, const char* text, uint32_t color = kText) {
    g->fillScreen(kUiBg);
    g->setFont(kFontUiS);
    g->setTextColor(kGray + rgb(60, 60, 60));
    g->drawString("StackChan", 12, 8);
    g->setTextDatum(textdatum_t::top_right);
    g->drawString(step, 308, 8);
    g->setTextDatum(textdatum_t::top_left);
    g->drawFastHLine(0, 30, 320, kGray);
    g->setFont(kFontUi);
    g->setTextColor(color);
    drawWrapped(text, 20, 44, 288, 28, 1000);
}

// StackChan のいつもの顔。まばたき、視線の動き、呼吸だけをする。
// lid=まぶたの開き(0-1) round=口をすぼめる glow=顔の後ろに描く光の丸の半径
void drawFace(float lid = 1, bool round = false, int glow = 0, uint32_t glowColor = 0) {
    uint32_t now = hal::now();
    if (now > nextBlink + 130) nextBlink = now + 1800 + rand() % 2600;
    if (now > nextGaze) {
        gazeX = rand() % 9 - 4;
        gazeY = rand() % 7 - 3;
        nextGaze = now + 900 + rand() % 2000;
    }
    int breath = int(3 * sinf(now / 640.0f));
    bool closed = now >= nextBlink;
    g->fillScreen(TFT_BLACK);
    if (glow > 0) g->fillCircle(160, 120, glow, glowColor);
    for (int x : {90, 230}) {
        if (closed || lid < 0.2f) {
            g->fillRect(x - 8, 94 + breath, 17, 3, TFT_WHITE);
        } else {
            g->fillEllipse(x + gazeX, 95 + gazeY + breath, 8, std::max(2, int(8 * lid)), TFT_WHITE);
        }
    }
    if (round) g->fillEllipse(163, 152 + breath, 9, 11, TFT_WHITE);
    else g->fillRect(118, 150 + breath, 90, 4, TFT_WHITE);
}

// 目標の位置に印が付いた横棒
void drawMeter(int y, float value, float target, bool ok) {
    constexpr int kX = 20, kW = 280;
    g->fillRoundRect(kX, y, kW, 22, 4, kGray);
    int w = int(std::min(1.0f, std::max(0.0f, value)) * kW);
    if (w > 0) g->fillRoundRect(kX, y, std::max(8, w), 22, 4, ok ? kGreen : kGold);
    int tx = kX + int(std::min(1.0f, target) * kW);
    g->fillRect(tx - 1, y - 6, 3, 34, kText);
}

constexpr int kBellX = 160, kBellY = 164;  // 絵の中の、呼び鈴のボタンの中心
void drawIntercomPanel(bool pressed) {
    drawPicture(hal::Picture::Intercom);
    uint32_t lit = rgb(255, 206, 110);
    if (pressed) {
        for (int r = 19; r < 24; ++r) g->drawCircle(kBellX, kBellY, r, lit);
        g->fillCircle(kBellX, kBellY, 14, lit);
    }
    drawIcon(6, kBellX - 10, kBellY - 10, 20, kInk, pressed ? lit : rgb(232, 220, 190));
    g->fillRoundRect(102, 191, 116, 21, 3, rgb(40, 30, 18));  // 銘板
    g->setFont(kFontUiS);
    g->setTextColor(kPaper);
    centered(pressed ? tr("呼び出し中", "Calling...", "正在呼叫", "正在呼叫", "호출 중") : tr("御用の方は押す", "Please ring", "有事请按", "有事請按", "눌러 주세요"), 194);
}

// ---------------------------------------------------------------- カメラ映像
int luma(const uint8_t* p) {
    int r = p[0] & 0xF8, gr = ((p[0] & 7) << 5) | ((p[1] & 0xE0) >> 3), b = (p[1] & 0x1F) << 3;
    return (r * 77 + gr * 150 + b * 29) >> 8;
}

void analyze(const uint8_t* f) {
    memcpy(prevGrid, grid, sizeof(grid));
    int sum = 0;
    for (int gy = 0; gy < kGridH; ++gy) {
        for (int gx = 0; gx < kGridW; ++gx) {
            int s = 0;
            for (int j = 2; j < 20; j += 5)
                for (int i = 2; i < 20; i += 5) s += luma(f + ((gy * 20 + j) * hal::kCamW + gx * 20 + i) * 2);
            grid[gy * kGridW + gx] = s / 16;
            sum += s / 16;
        }
    }
    camMean = sum / (kGridW * kGridH);
    int dev = 0, shift = 0;
    for (int i = 0; i < kGridW * kGridH; ++i) {
        dev += abs(grid[i] - camMean);
        shift += grid[i] - prevGrid[i];
    }
    camDev = dev / (kGridW * kGridH);
    shift /= kGridW * kGridH;  // 自動露出などで全体の明るさが変わった分は動きに含めない
    movingCells = 0;
    bool settled = ++camFrames > 8;
    for (int i = 0; i < kGridW * kGridH; ++i) {
        moving[i] = settled && abs(grid[i] - prevGrid[i] - shift) >= config::kMotionCellDiff;
        movingCells += moving[i];
    }
}

// 白黒のインターホン映像風にしてキャンバスへ描く
void drawCamera(const uint8_t* f) {
    auto* dst = static_cast<uint8_t*>(g->getBuffer());
    int sweep = (hal::now() / 12) % hal::kCamH;
    for (int y = 0; y < hal::kCamH; ++y) {
        int gain = (y & 1) ? 176 : 256;
        if (abs(y - sweep) < 5) gain += 40;
        for (int x = 0; x < hal::kCamW; ++x, f += 2, dst += 2) {
            int l = std::min(255, (luma(f) * gain) >> 8);
            uint16_t c = ((l * 7 / 8 & 0xF8) << 8) | ((l & 0xFC) << 3) | (l * 7 / 8 >> 3);
            dst[0] = c >> 8;
            dst[1] = c & 0xFF;
        }
    }
}

void drawNoSignal() {
    for (int y = 0; y < 240; y += 4)
        for (int x = 0; x < 320; x += 8) {
            int v = 16 + rand() % 48;
            g->fillRect(x, y, 8, 4, rgb(v, v, v));
        }
}

// ---------------------------------------------------------------- 場面の切り替え
// StackChan を手で操作する場面か
bool onDevice(Scene s) { return s == Scene::Operate || s == Scene::Clue || s == Scene::Chart || s == Scene::Dials; }

// ---- 進み具合の保存 ----
// 書斎に入ってから、場面が変わるたびに調べ、変わっていれば保存する。「完」まで来たら消す。
// カメラの色の補正は電源とともに消えるので、続きからでも、白いものを写す認証だけはもう一度行う
enum class Stage : uint8_t { Study, Photo, Battle, Ending };
struct Save {
    uint8_t version;     // 中身を変えたら kSaveVersion を増やす。古い記録は読まない
    Stage stage;
    uint8_t clues;       // 手に入れた絵。1ビットが1つ。6ビット目は、操作中のガイドを出す設定
    uint8_t flags;
    uint8_t songHeard : 4;
    uint8_t seenRooms : 4;  // 初めて選んだときの解説を見たか（kIntros の9番目から）
    uint8_t seenItems;      // 同じく、1番目から8番目
    uint16_t bright;
};
constexpr uint8_t kSaveVersion = 1;
bool* const kSaveFlags[] = {&windowsOpen, &hasKey, &drawerOpen, &chartFound, &camOk, &micOk, &camLive, &everAuthed};
Save saved;
bool hasSave;

// 初めて選んだときだけ解説を出すもの。並び順は保存する記録に使うので、変えるときは kSaveVersion を増やす
struct Intro {
    Scene scene;
    Tr text;
};
constexpr Intro kIntros[] = {
    {Scene::Tape, story::kTapeIntro}, {Scene::Note, story::kNoteIntro},       {Scene::Tarot, story::kTarotIntro},
    {Scene::Safe, story::kSafeIntro}, {Scene::Glasses, story::kGlassesIntro}, {Scene::Book, story::kBookIntro},
    {Scene::Toy, story::kToyIntro},   {Scene::Drawer, story::kDrawerLocked},  {Scene::Desk, story::kDeskIntro},
    {Scene::Shelf, story::kShelfIntro},
};
uint16_t seen;           // 解説を見たもの。1ビットが kIntros の1つ。11番目のビットは、書斎の猫
constexpr uint16_t kCatSeen = 1 << 10;
static_assert(std::size(kIntros) <= 10, "kCatSeen と重なる");
const char* introText;   // いま出している解説。なければ nullptr
int introIndex(Scene s) {
    for (size_t i = 0; i < std::size(kIntros); ++i) {
        if (kIntros[i].scene == s) return int(i);
    }
    return -1;
}
bool wasSeen(Scene s) { return seen >> introIndex(s) & 1; }
uint16_t titleLight;     // タイトルを映している間の部屋の明るさ

// ---- 別の物語の記録 ----
// 1つの数にまとめて、本編の進み具合とは別に保存する
constexpr uint64_t kMansionCleared = 1;                    // 本編を最後まで進めた
constexpr uint64_t taleCleared(int i) { return uint64_t(1) << (i < 3 ? 1 + i : i < 4 ? 10 : 48 + i); }  // 物語を最後まで進めた
constexpr int taleShift(int i) { return i < 2 ? 4 + i * 8 : i < 4 ? 22 + (i - 2) * 5 : 32 + (i - 4) * 5; }  // ここから、解いた仕掛け。20は下の kWondered
constexpr uint64_t taleMask(int i) { return uint64_t(i == 0 ? 63 : 31) << taleShift(i); }  // 仕掛けの数は、いちばん上の物語だけ6つ
constexpr uint64_t kWondered = 1u << 20;                   // 五号のひとりごとを見た
constexpr uint64_t kNoted = uint64_t(1) << 56;             // 消灯係で、規則にない操作を「記録する」と答えた
uint64_t extraBits;
void setExtra(uint64_t bits) {
    if (bits == extraBits) return;
    extraBits = bits;
    hal::saveExtra(bits);
}
bool extrasOpen() { return config::kExtrasOpen || (extraBits & kMansionCleared); }

bool readSave() {
    hasSave = hal::load(&saved, sizeof(saved)) && saved.version == kSaveVersion && saved.stage <= Stage::Ending &&
              saved.songHeard <= std::size(story::kSong);
    if (hasSave) hal::log("progress found stage=%d clues=%02x flags=%02x", int(saved.stage), saved.clues, saved.flags);
    return hasSave;
}

void saveProgress() {
    const bool over = cur == Scene::Finale || cur == Scene::Afterword;
    if (over && hasSave) {
        hasSave = false;
        hal::save(nullptr, 0);
    }
    if (!memoRead || over) return;
    Save s = {};
    s.version = kSaveVersion;
    s.stage = cur == Scene::Photo || cur == Scene::Truth ? Stage::Photo
            : cur == Scene::Battle                       ? Stage::Battle
            : cur == Scene::Ending                       ? Stage::Ending
                                                         : Stage::Study;
    for (int i = 0; i < 5; ++i) s.clues |= solved[i] << i;
    s.clues |= guide << 5;
    for (size_t i = 0; i < std::size(kSaveFlags); ++i) s.flags |= *kSaveFlags[i] << i;
    s.songHeard = songHeard;
    s.seenItems = seen & 0xFF;
    s.seenRooms = seen >> 8;
    s.bright = brightRef;
    if (hasSave && memcmp(&s, &saved, sizeof(s)) == 0) return;
    saved = s;
    hasSave = true;
    hal::save(&saved, sizeof(saved));
}

void go(Scene next);
void resume() {
    for (int i = 0; i < 5; ++i) solved[i] = saved.clues >> i & 1;
    for (size_t i = 0; i < std::size(kSaveFlags); ++i) *kSaveFlags[i] = saved.flags >> i & 1;
    guide = saved.clues >> 5 & 1;
    songHeard = saved.songHeard;
    seen = saved.seenItems | saved.seenRooms << 8;
    memoRead = true;
    shortAuth = everAuthed;
    // 明るさは今の部屋に合わせる。暗くした部屋で始めたときだけ、前の値を使う
    brightRef = titleLight > saved.bright * config::kDarkRatio ? titleLight : saved.bright;
    hal::log("resume stage=%d clues=%02x flags=%02x bright=%d", int(saved.stage), saved.clues, saved.flags, brightRef);
    constexpr Scene kAt[] = {Scene::Study, Scene::Photo, Scene::Battle, Scene::Ending};
    go(kAt[int(saved.stage)]);
}

#include "title_play.h"

namespace phone { void begin(); void pickErrand(); }
void startBattle();
void closeSense();
bool keyFell;            // 迷路を解いて、いま鍵が落ちてきたところか
namespace cat { bool due(); void begin(); }
void go(Scene next) {
    if (next == Scene::Study && cat::due() && cur != Scene::Cat) next = Scene::Cat;
    if (onDevice(cur) && !onDevice(next) && next != Scene::Photo) homeCheck = true;
    bool fromFace = cur == Scene::Operate;
    keyFell = cur == Scene::Maze;
    if (cur == Scene::Intercom || cur == Scene::Wave || cur == Scene::Clap || cur == Scene::White ||
        cur == Scene::Operate || cur == Scene::Hint) {
        hal::cameraEnd();
        hal::micEnd();
    }
    if (cur == Scene::Hint) {
        hal::nearEnd();
        hal::nfcEnd();
        hal::wifiEnd();
    }
    if (cur == Scene::Battle || cur == Scene::Phone) hal::streamStop();
    if (cur == Scene::Title && next != Scene::Title) mansion::end();
    if (cur == Scene::Tale) closeSense();
    if (next == Scene::Finale) setExtra(extraBits | kMansionCleared);
    if (cur == Scene::Operate || cur == Scene::Clue || cur == Scene::Chart || cur == Scene::Battle ||
        cur == Scene::Hint) {
        ledOn = false;
        hal::led(0, 0, 0);
    }
    if (next == Scene::Study || next == Scene::Desk || next == Scene::Shelf) room = next;
    if (next == Scene::Title) room = Scene::Study;
    const bool fromSettings = cur == Scene::Settings;
    cur = next;
    int intro = introIndex(next);
    introText = nullptr;
    if (intro >= 0 && !(seen >> intro & 1)) introText = kIntros[intro].text;
    if (intro >= 0) seen |= 1 << intro;
    t0 = pageAt = hal::now();
    page = 0;
    gearHeld = placesOpen = false;
    sensor = -1;
    hal::log("scene %d", int(next));
    if (playAt) hal::songStop();
    playAt = 0;
    bool device = onDevice(next) || next == Scene::Boot || next == Scene::Photo || next == Scene::Battle;
    hal::brightness(device ? config::kFaceBrightness : 160);

    camFrames = motion = movingCells = camMean = camDev = 0;
    doneAt = 0;
    switch (next) {
        case Scene::Title:
            // 最初から正解にならないようにずらす
            for (int i = 0; i < 5; ++i) dial[i] = (config::kAnswer[i] + 3 + i) % 10;
            wrongCount = 0;
            wrongAt = 0;
            brightRef = 0;
            camOk = micOk = camLive = memoRead = false;
            titleLight = 0;
            mansion::begin();
            readSave();
            memset(solved, 0, sizeof(solved));
            windowsOpen = hasKey = drawerOpen = authed = everAuthed = shortAuth = chartFound = false;
            notebookTab = songHeard = 0;
            memset(sayoAsked, 0, sizeof(sayoAsked));
            sayoMet = false;
            seen = 0;
            guide = false;
            hintTab = 0;
            list = {};
            break;
        case Scene::Sayo: {
            const int found = int(std::count(solved, solved + 5, true));
            sayoLine = fromSettings ? nullptr : &story::kSayoGreet[!sayoMet ? 0 : windowsOpen || found == 5 ? 3 : found ? 2 : 1];
            sayoMet = true;
            sayoAskAt = hal::now();
            break;
        }
        case Scene::Cat: cat::begin(); break;
        case Scene::Office: phone::pickErrand(); break;
        case Scene::Phone: phone::begin(); break;
        case Scene::Maze:
            ballX = ballY = 0.5f * kCell;
            ballVx = ballVy = 0;
            ballAt = hal::now();
            break;
        case Scene::Key:
            if (keyFell) hal::tone(1175, 200);
            break;
        case Scene::Drawer:
            openedAt = 0;
            break;
        case Scene::Battle:
            startBattle();
            break;
        case Scene::Operate:
            pose = Pose::None;
            darkSince = 0;
            dozing = false;
            darkLid = 1;
            darkLidAt = hal::now();
            knocks = 0;
            prevHead = hal::head();
            memset(colorRun, 0, sizeof(colorRun));
            memset(colorAway, 0, sizeof(colorAway));
            memset(colorAt, 0, sizeof(colorAt));
            memset(colorShare, 0, sizeof(colorShare));
            lookAt = hal::now();
            remoteSeen = hal::remoteCount();
            if (camLive && !chartFound) hal::cameraBegin();
            stroke.clear();
            drawing = false;
            neckRef = neckLast = hal::neck();
            neckMovedAt = neckReadAt = neckOkAt = hal::now();
            hal::log("neck ref=%d", isnan(neckRef) ? -1 : int(neckRef));  // -1 なら、首の向きを読めていない
            warnAt = 0;
            cycleAt = hal::now() + 1000;
            judgedCycle = -1;
            nextBlink = hal::now() + 1500;
            break;
        case Scene::Dials:
            if (!windowsOpen) hal::tone(988, 250);
            windowsOpen = true;
            break;
        case Scene::Clue:
        case Scene::Chart:
            // 顔から始める。顔の画面を通らずに手に入れたときは、目を閉じる部分を飛ばす
            revealAt = hal::now() - (fromFace ? 0 : kGatherAt);
            revealNote = revealGlow = 0;
            talking = next == Scene::Clue && clueIndex == 1;
            if (talking) hal::tone(988, 250);
            break;
        case Scene::Intercom:
            hal::micBegin();
            camLive = hal::cameraBegin();
            if (camLive) hal::cameraAutoColor(true);
            t0 = hal::now();
            memset(voiced, 0, sizeof(voiced));
            voicedCount = quietChunks = level = 0;
            noise = -1;
            heard = false;
            break;
        case Scene::Wave:
            hal::cameraBegin();
            t0 = hal::now();
            break;
        case Scene::White:
            whiteRun = 0;
            whiteMoved = whiteFailed = false;
            hal::cameraBegin();
            t0 = hal::now();
            break;
        case Scene::Clap:
            claps = 0;
            clapNoise = -1;
            hal::micBegin();
            break;
        case Scene::Stroke:
            strokeStep = 0;
            break;
        default:
            break;
    }
    saveProgress();
}

// 会話を進める。最後のページを閉じたら true
bool hushed;             // 次へ進むときの音も鳴らさない
// 1ページを読み終えて、次へ進む操作をしたら true
bool read(const Page& p) {
    if (!hal::touch().pressed) return false;
    int full = countChars(p.text) * charMs(45);
    if (int(hal::now() - pageAt) < full) {
        pageAt = hal::now() - full;  // 1回目のタップは全文表示
        return false;
    }
    if (!hushed) hal::tone(700, 25);
    return true;
}
bool dialog(const Page* pages, size_t count) {
    drawDialog(pages[page]);
    if (!read(pages[page])) return false;
    if (page + 1 >= count) return true;
    ++page;
    pageAt = hal::now();
    return false;
}

// ---------------------------------------------------------------- インターホン
// 音量だけを見て、名乗ったかどうかを判断する。声そのものは残さない。
void pollVoice(bool asking) {
    hal::MicChunk c;
    while (hal::micPoll(c)) {
        if (c.index < 15) continue;  // 起動直後の雑音を捨てる
        level = c.rms;
        if (noise < 0) noise = c.rms;
        float limit = std::max<float>(config::kVoiceMinRms, noise * config::kVoiceOverNoise);
        bool loud = c.rms >= limit;
        // 静かになる方向には素早く、うるさくなる方向にはゆっくり追従する
        if (c.rms < noise) noise += (c.rms - noise) * 0.2f;
        else if (!loud) noise += (c.rms - noise) * 0.02f;

        bool& slot = voiced[c.index % kVoiceWindow];
        voicedCount += int(asking && loud) - int(slot);
        slot = asking && loud;
        quietChunks = loud ? 0 : quietChunks + 1;
        if (!heard && voicedCount >= config::kVoiceChunks) {
            heard = true;
            hal::log("voice rms=%d noise=%d", c.rms, int(noise));
        }
    }
}

void finishIntercom() {
    camOk = camFrames >= 5 && camMean >= config::kCameraMinMean && camDev >= config::kCameraMinDev;
    micOk = heard;
    hal::log("camera ok=%d frames=%d mean=%d dev=%d", camOk, camFrames, camMean, camDev);
    hal::log("mic ok=%d noise=%d", micOk, int(noise));
    go(Scene::Answer);
}

void tickIntercom() {
    constexpr uint32_t kAskAt = 2600;
    bool asking = elapsed() >= kAskAt;
    uint32_t waited = asking ? elapsed() - kAskAt : 0;
    pollVoice(asking);
    // 言い終わる（0.6秒静かになる）まで待つ
    if (heard && !doneAt && quietChunks >= 30) doneAt = hal::now();

    const uint8_t* f = hal::cameraFrame();
    if (f) {
        analyze(f);
        drawCamera(f);
    } else {
        drawNoSignal();
    }
    bool hint = !heard && waited >= config::kNameHintMs;
    bool button = !heard && waited >= config::kNameButtonMs;
    int top = button ? 144 : hint ? 164 : 190;
    g->setFont(kFontS);
    g->setTextColor(kText);
    g->drawString(tr("玄関", "Entrance", "玄关", "玄關", "현관"), 12, 8);
    g->fillRect(0, top, 320, 240 - top, kPanel);
    g->drawFastHLine(0, top, 320, kGold);
    g->setFont(kFontM);
    centered(doneAt ? story::kPleaseWait : asking ? story::kName : story::kWho, top + 7);
    if (hint) {
        g->setFont(kFontS);
        g->setTextColor(kGold);
        centered(story::kNameHint, top + (bigText() ? 35 : 33));
    }
    if (asking && !doneAt) {
        if ((hal::now() / 400) % 2) g->fillCircle(300, 16, 6, kRed);
        int y = button ? 197 : 226;
        g->fillRect(60, y, 200, 5, kInk);
        g->fillRect(60, y, std::min(200, level / 6), 5, heard ? kGreen : kGold);
    }
    if (button) drawButton(kNameButton, story::kNameButton);

    if (button && hit(kNameButton)) {
        hal::log("name button");
        finishIntercom();
    } else if (doneAt && hal::now() - doneAt > 1200) {
        finishIntercom();
    }
}

// ---------------------------------------------------------------- 暗闇で頭を叩くまで
int darkLimit() { return std::max<int>(config::kDarkFloor, brightRef * config::kDarkRatio); }

bool isDark() {
    if (!hal::ambientOk()) return true;  // センサーがなければ叩くだけで起きる
    return hal::ambient() <= darkLimit();
}

// 暗くなると目を閉じ、明るくなると開く。頭を叩いて数え始めるころに、ちょうど閉じ終わる
float dozeLid() {
    uint32_t now = hal::now();
    float step = float(now - darkLidAt) / config::kDarkHoldMs;
    darkLidAt = now;
    if (hal::ambientOk()) {
        int lux = hal::ambient();
        if (lux <= darkLimit()) dozing = true;
        else if (lux > darkLimit() + 1) dozing = false;  // 境目の明るさで、目がぱちぱちしないようにする
    }
    darkLid = std::min(1.0f, std::max(0.0f, darkLid + (dozing ? -step : step)));
    return darkLid;
}

// 暗い中で頭を決まった回数だけ叩いたら true。画面にも音にも手がかりは出さない
bool knocked() {
    if (!isDark()) {
        darkSince = 0;
        knocks = 0;
    } else if (!darkSince) {
        darkSince = hal::now();
    }
    uint8_t h = hal::head();
    bool ready = darkSince && hal::now() - darkSince >= config::kDarkHoldMs &&
                 hal::now() - yawStillAt > 500;  // 回しているときに頭へ触れた分は数えない
    if (h && !prevHead) headDownAt = hal::now();
    if (!h && prevHead && ready && hal::now() - headDownAt < 600) {
        if (knocks == 0 || hal::now() - firstKnock > config::kKnockWindowMs) {
            knocks = 0;
            firstKnock = hal::now();
        }
        ++knocks;
        hal::log("knock %d light=%d", knocks, hal::ambient());
    }
    prevHead = h;
    return knocks >= config::kKnockCount;
}

// ---------------------------------------------------------------- 手振り・手拍子・頭をなでる
// 初めて操作するときだけ認証を挟む。方法はインターホンでの動作確認の結果で選ぶ
void startOperate() {
    if (authed) {
        go(Scene::Operate);
        return;
    }
    go(Scene::Boot);
}

// 起動画面。小さな文字が流れ、棒が伸びきったら動作テスト（認証）を始める
void finishAuth();
void tickBoot() {
    constexpr int kLines = int(std::size(ui::kBoot));
    uint32_t t = elapsed();
    if (t >= config::kBootMs) {
        if (!shortAuth) go(camOk ? Scene::Wave : micOk ? Scene::Clap : Scene::Stroke);
        else if (camOk && !chartFound) go(Scene::White);  // 赤と青を見分けるための補正をやり直す
        else finishAuth();
        return;
    }
    float p = float(t) / config::kBootMs;
    // 読み込みらしく、すらすら進んだり、少しつかえたりする
    float uneven = std::min(1.0f, p * 1.12f + 0.035f * sinf(p * 25));
    int shown = std::min(kLines, 1 + int(uneven * kLines));
    g->fillScreen(TFT_BLACK);
    g->setFont(&fonts::Font0);
    for (int i = 0; i < shown; ++i) {
        const char* s = ui::kBoot[i];
        int x = 8, y = 10 + i * 11;
        if (*s == '[') {
            g->setTextColor(rgb(90, 220, 120));
            g->drawString("[ OK ]", x, y);
            x += 36;
            s += 6;
        }
        g->setTextColor(rgb(170, 200, 180));
        g->drawString(s, x, y);
    }
    if ((t / 160) % 2) g->fillRect(8, 10 + shown * 11, 6, 8, rgb(170, 200, 180));
    g->drawRect(8, 218, 304, 10, rgb(70, 110, 80));
    g->fillRect(10, 220, int(300 * std::max(0.0f, uneven)), 6, rgb(90, 220, 120));
}

void finishAuth() {
    authed = everAuthed = true;
    hal::log("auth ok");
    go(Scene::Operate);
}

// いくつかを続けて確かめるときだけ、何番目かを表示する
const char* authLabel(Scene s) {
    if (!camOk || shortAuth || s == Scene::Stroke) return tr("認証", "Check", "验证", "驗證", "인증");
    if (micOk) {
        return s == Scene::Wave   ? tr("認証 1/3", "Check 1/3", "验证 1/3", "驗證 1/3", "인증 1/3")
               : s == Scene::Clap ? tr("認証 2/3", "Check 2/3", "验证 2/3", "驗證 2/3", "인증 2/3")
                                  : tr("認証 3/3", "Check 3/3", "验证 3/3", "驗證 3/3", "인증 3/3");
    }
    return s == Scene::Wave ? tr("認証 1/2", "Check 1/2", "验证 1/2", "驗證 1/2", "인증 1/2") : tr("認証 2/2", "Check 2/2", "验证 2/2", "驗證 2/2", "인증 2/2");
}

// 最後に、カメラで白いものを確かめる。この後の色の見分けにも使う
void authWhite() {
    if (camOk) go(Scene::White);
    else finishAuth();
}

// 検知した瞬間に音と緑の表示で知らせ、少し待ってから次へ進む
void complete() {
    if (doneAt) return;
    hal::micEnd();
    doneAt = hal::now();
    hal::tone(988, 120);
}

bool completed() { return doneAt && hal::now() - doneAt > 1500; }

void tickWave() {
    if (const uint8_t* f = hal::cameraFrame()) {
        analyze(f);
        memcpy(g->getBuffer(), f, hal::kCamW * hal::kCamH * 2);
        if (!doneAt) {
            // 動きが続く間ためていき、止まったら少しずつ減らす
            if (movingCells >= config::kMotionCells) {
                motion = std::min(motion + 1, config::kMotionGoal);
                lastMotion = hal::now();
            } else if (motion > 0 && hal::now() - lastMotion > 600) {
                --motion;
                lastMotion = hal::now();
            }
            static int peak;
            peak = std::max(peak, movingCells);
            if (camFrames % 20 == 0) {
                hal::log("motion cells=%d progress=%d", peak, motion);
                peak = 0;
            }
        }
        // 動いた場所に印を付ける
        for (int i = 0; i < kGridW * kGridH; ++i) {
            if (moving[i]) g->drawRect((i % kGridW) * 20 + 1, (i / kGridW) * 20 + 1, 18, 18, kGreen);
        }
    } else if (camFrames == 0) {
        g->fillScreen(kUiBg);
    }
    g->fillRect(0, 176, 320, 64, doneAt ? rgb(12, 74, 42) : kUiBg);
    g->setFont(kFontUi);
    g->setTextColor(kText);
    centered(doneAt ? ui::kWaveOk : ui::kWave, 184);
    g->setFont(kFontUiS);
    g->fillRect(0, 0, std::max<int>(84, g->textWidth(authLabel(Scene::Wave)) + 16), 24, kUiBg);
    g->drawString(authLabel(Scene::Wave), 8, 4);
    g->fillRoundRect(40, 214, 240, 14, 4, kGray);
    int w = 240 * (doneAt ? config::kMotionGoal : motion) / config::kMotionGoal;
    if (w > 0) g->fillRoundRect(40, 214, std::max(8, w), 14, 4, kGreen);

    if (motion >= config::kMotionGoal) complete();
    if (completed()) {
        if (micOk) go(Scene::Clap);
        else authWhite();
    } else if (!doneAt && elapsed() > config::kTrialTimeoutMs) {
        hal::log("wave timeout");
        go(micOk ? Scene::Clap : Scene::Stroke);
    }
}

bool pressed(const Rect& r);
void tickWhite() {
    if (const uint8_t* f = hal::cameraFrame()) {
        analyze(f);
        memcpy(g->getBuffer(), f, hal::kCamW * hal::kCamH * 2);
        if (!doneAt && !whiteFailed) {
            // 白い壁が初めから映っているだけでは進まないように、何かが動いてから調べる
            if (movingCells >= config::kMotionCells) whiteMoved = true;
            float even;
            color::Hsv c = color::whiteBox(f, even);
            bool white = whiteMoved && color::isWhite(c) && even >= 0.8f;
            whiteRun = white ? whiteRun + 1 : std::max(0, whiteRun - 2);
            if (camFrames % 10 == 0) {
                hal::log("white s=%d v=%d even=%d%% moved=%d run=%d", int(c.s), int(c.v), int(even * 100), whiteMoved, whiteRun);
            }
        }
        uint32_t frame = doneAt || whiteRun ? kGreen : kText;
        for (int i = 0; i < 3; ++i) {
            g->drawRect(color::kWhiteX * color::kCell - i, color::kWhiteY * color::kCell - i,
                        color::kWhiteW * color::kCell + i * 2, color::kWhiteH * color::kCell + i * 2, frame);
        }
    } else if (camFrames == 0) {
        g->fillScreen(kUiBg);
    }
    if (whiteFailed) {
        g->fillRect(0, 140, 320, 100, kUiBg);
        g->setTextColor(kText);
        setFontToFit(ui::kWhiteFail, 312);
        centered(ui::kWhiteFail, 146);
        g->setFont(kFontUiS);
        g->setTextColor(kGold);
        centered(ui::kWhiteRisk, 174);
        drawButton(kContinueButton, ui::kRetry, kFontUiS);
        drawBack(kNewButton, ui::kGoAhead);
        if (pressed(kContinueButton)) {
            whiteRun = 0;
            whiteMoved = whiteFailed = false;
            t0 = hal::now();
        } else if (pressed(kNewButton)) {
            hal::cameraAutoColor(false);
            finishAuth();
        }
        return;
    }
    g->fillRect(0, 176, 320, 64, doneAt ? rgb(12, 74, 42) : kUiBg);
    g->setFont(kFontUi);
    g->setTextColor(kText);
    centered(doneAt ? ui::kWhiteOk : ui::kWhite, 184);
    g->setFont(kFontUiS);
    g->fillRect(0, 0, std::max<int>(84, g->textWidth(authLabel(Scene::White)) + 16), 24, kUiBg);
    g->drawString(authLabel(Scene::White), 8, 4);
    g->fillRoundRect(40, 214, 240, 14, 4, kGray);
    int w = 240 * (doneAt ? config::kWhiteGoal : whiteRun) / config::kWhiteGoal;
    if (w > 0) g->fillRoundRect(40, 214, std::max(8, w), 14, 4, kGreen);

    if (!doneAt && whiteRun >= config::kWhiteGoal) {
        hal::cameraAutoColor(false);  // 白が白に見えている、今の補正値に固定する
        complete();
    }
    if (completed()) {
        finishAuth();
    } else if (!doneAt && elapsed() > config::kTrialTimeoutMs) {
        hal::log("white timeout");
        whiteFailed = true;
    }
}

// 音量を 0-1 に変換する。小さな音も見えるように対数にする
float soundLevel(float v) { return log10f(std::max(1.0f, v / 10)) / 3; }

void tickClap() {
    static float shown;
    float limit = std::max<float>(config::kClapMinRms, std::max(0.0f, clapNoise) * config::kClapOverNoise);
    hal::MicChunk c;
    shown *= 0.85f;
    while (hal::micPoll(c)) {
        if (c.index < 25) continue;  // 起動直後の雑音を捨てる
        if (clapNoise < 0) clapNoise = c.rms;
        shown = std::max<float>(shown, c.rms);
        uint32_t t = c.index * hal::kMicChunkMs;
        if (c.rms <= limit) {
            clapNoise += (c.rms - clapNoise) * 0.05f;
            if (claps == 1 && t - lastClap > 1500) claps = 0;
        } else if (claps < 2 && (claps == 0 || t - lastClap > 150)) {
            ++claps;
            lastClap = t;
            hal::log("clap rms=%d noise=%d", c.rms, int(clapNoise));
        }
    }
    drawDevice(authLabel(Scene::Clap), doneAt ? ui::kClapOk : ui::kClap, doneAt ? kGreen : kText);
    for (int i = 0; i < 2; ++i) g->fillCircle(130 + i * 60, 114, 18, i < claps ? kGreen : kGray);
    drawMeter(160, doneAt ? 0 : soundLevel(shown), soundLevel(limit), shown > limit);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    centered(tr("音の大きさ", "Sound level", "声音大小", "聲音大小", "소리 크기"), 200);

    if (claps >= 2) complete();
    if (completed()) {
        authWhite();
    } else if (!doneAt && elapsed() > config::kTrialTimeoutMs) {
        hal::log("clap timeout noise=%d", int(clapNoise));
        go(Scene::Stroke);
    }
}

void tickStroke() {
    uint8_t h = hal::head();
    if (!doneAt) {
        if (strokeStep && hal::now() - strokeAt > 2000) strokeStep = 0;
        // 前(bit0) → 中央(bit1) → 後ろ(bit2)。前に触れた時点で後ろにも触れていれば、
        // 手を置いただけとみなす
        if (strokeStep < 3 && (h & (1 << strokeStep)) && !(strokeStep == 0 && (h & 4))) {
            if (strokeStep == 0) strokeAt = hal::now();
            ++strokeStep;
        }
    }
    drawDevice(authLabel(Scene::Stroke), doneAt ? ui::kStrokeOk : ui::kStroke, doneAt ? kGreen : kText);
    static constexpr Tr kZone[] = {{"前", "Front"}, {"中", "Mid"}, {"後", "Back"}};
    for (int i = 0; i < 3; ++i) {
        bool on = i < strokeStep || (h & (1 << i));
        g->fillRoundRect(40 + i * 84, 130, 72, 56, 8, i < strokeStep ? kGreen : on ? kGold : kGray);
        setFontToFit(kZone[i], 64);
        g->setTextColor(on ? kInk : kText);
        g->setTextDatum(textdatum_t::middle_center);
        g->drawString(kZone[i], 76 + i * 84, 158);
        g->setTextDatum(textdatum_t::top_left);
    }
    if (strokeStep == 3) complete();
    if (completed()) authWhite();
}


// ================================================================ 書斎
bool backTo(Scene s) {
    if (!hit(kBackButton)) return false;
    hal::tone(500, 25);
    go(s);
    return true;
}

bool pressed(const Rect& r) {
    if (!hit(r)) return false;
    hal::tone(700, 25);
    return true;
}

#include "phone_play.h"

// 手帳を開くボタン。開いたら true
bool notebookButton(const Rect& r) {
    drawButton(r, ui::kNotebook, kFontUiS);
    if (!pressed(r)) return false;
    notebookFrom = cur;
    go(Scene::Notebook);
    return true;
}

// 下端の「メモ」と「スタックチャンを操作する」。戻るボタンで元の画面に帰れるようにする
void operateButton(int y = 202, int h = 34) {
    if (notebookButton({8, y, 62, h})) return;
    Rect r = {78, y, 234, h};
    drawButton(r, story::kMenuOperate, kFontUiS);
    if (!pressed(r)) return;
    operateFrom = cur;
    startOperate();
}

void award(int index) {
    solved[index] = true;
    clueIndex = index;
    notebookTab = 1;
    hal::log("clue %d", index + 1);
    go(Scene::Clue);
}

void awardChart() {
    chartFound = true;
    notebookTab = 1;
    hal::log("chart");
    go(Scene::Chart);
}

// ---- 絵 ----
// 一筆書きの五芒星
void drawPentagram(int cx, int cy, int r, int thick, uint32_t color) {
    auto X = [&](int i) { return cx + r * sinf(i * 4 * float(M_PI) / 5); };
    auto Y = [&](int i) { return cy - r * cosf(i * 4 * float(M_PI) / 5); };
    for (int i = 0; i < 5; ++i) g->drawWideLine(X(i), Y(i), X(i + 1), Y(i + 1), thick, color);
}

// 迷路。S=始点 G=終点。画面を真上に向けたときが水平。
// 奇数の行と列がマス、偶数の行と列がマスの間の細い壁（#=壁 空白=通れる）
constexpr int kMazeW = 12, kMazeH = 7, kMazeX = 10, kMazeY = 54, kBallR = 7;
constexpr const char* kMaze[kMazeH * 2 + 1] = {
    "#########################",
    "#S    # #               #",
    "##### # # ############# #",
    "# #   #         #       #",
    "# # ### ######### ##### #",
    "# #   # #         #   # #",
    "# ### ### ########### # #",
    "#   #     # #         # #",
    "# ######### # ### ##### #",
    "#       #     # #       #",
    "# ### ### ##### #########",
    "# # #   # #     #     # #",
    "# # ### # ### # # ### # #",
    "#     #       #   #    G#",
    "#########################",
};
constexpr int kWallHalf = 2;  // 壁の厚さの半分

void drawMaze(int x, int y, int cell) {
    int half = cell * kWallHalf / kCell, t = std::max(1, half * 2);
    g->fillRect(x, y, kMazeW * cell, kMazeH * cell, rgb(196, 156, 100));
    for (int r = 0; r <= kMazeH * 2; ++r) {
        for (int c = 0; c <= kMazeW * 2; ++c) {
            char m = kMaze[r][c];
            int cx = x + c / 2 * cell, cy = y + r / 2 * cell;
            if (m == 'G') g->fillCircle(cx + cell / 2, cy + cell / 2, std::max(1, cell * 2 / 5), kInk);
            if (m != '#') continue;
            // 奇数はマスの長さ、偶数は壁の厚さだけ塗る
            g->fillRect(c % 2 ? cx : cx - half, r % 2 ? cy : cy - half, c % 2 ? cell : t, r % 2 ? cell : t, rgb(92, 60, 34));
        }
    }
}

// ---- 品を調べる画面に共通の部分 ----
void message(const char* text, int top = 136) {
    g->fillRect(0, top, 320, 240 - top, kPanel);
    g->drawFastHLine(0, top, 320, kGold);
    g->setFont(kFontM);
    g->setTextColor(kText);
    drawWrapped(text, 14, top + 8, 294, lineHeight(), 1000);
}

// 初めて選んだときの解説を、下半分に重ねる。画面に触れると消える。出している間は true
bool introduced() {
    if (!introText) return false;
    message(introText);
    drawBack();
    drawNext();
    if (!backTo(cur == room ? Scene::Study : room) && hal::touch().pressed) {
        hal::tone(700, 25);
        introText = nullptr;
    }
    return true;
}

// ---- 書斎を見回す画面 ----
// ダイヤルは、頭を叩いて一度開くまで書斎に現れない。「戻る」の二度押しと重ならない場所に置く
constexpr Rect kDialsButton = {84, 8, 100, 32};
constexpr Rect kGearButton = {272, 8, 40, 32};

// タイトルの右上の歯車を描く。離した瞬間に設定を開き、触れている間から true を返す（ほかの操作を受け付けない）。
// 右上は、押し続けると進行役の早送りになるので、触れただけでは開かない
void drawGear() {
    const Rect& r = kGearButton;
    drawBack(r, "");
    const int x = r.x + r.w / 2, y = r.y + r.h / 2;
    for (int i = 0; i < 8; ++i) {
        float a = i * float(M_PI) / 4;
        g->drawWideLine(x, y, x + cosf(a) * 9, y + sinf(a) * 9, 2, kText);
    }
    g->fillSmoothCircle(x, y, 7, kText);
    g->fillSmoothCircle(x, y, 3, kUiBg);
}
bool gearTouched() {
    if (hit(kGearButton)) gearHeld = true;
    if (!gearHeld) return false;
    if (hal::touch().down) return true;
    hal::tone(700, 25);
    settingsFrom = cur;
    go(Scene::Settings);
    return true;
}

// 書斎と紗世の部屋の右上。いまいる所の名前が出ていて、押すと行き先を選べる
constexpr Rect kPlaceButton = {196, 8, 116, 32};
void drawPlace(bool open) {
    const Rect& r = kPlaceButton;
    const char* name = cur == Scene::Sayo ? story::kSayoRoom : kRooms[0].title;
    if (open) drawButton(r, "", kFontUiS);
    else drawBack(r, "");
    g->setFont(kFontUiS);
    g->setTextColor(open ? kInk : kText);
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString(name, r.x + (r.w - 14) / 2, r.y + r.h / 2);
    g->setTextDatum(textdatum_t::top_left);
    const int x = r.x + r.w - 13, y = r.y + r.h / 2, up = open ? -1 : 1;
    g->fillTriangle(x - 5, y - 3 * up, x + 5, y - 3 * up, x, y + 4 * up, open ? kInk : kGold);
}

// 行き先を選ぶ。選んでいる間と、ボタンに触れている間は true（ほかの操作を受け付けない）。
// 歯車と同じく、離したときに開く（右上は、押し続けると進行役の早送りになる）
bool choosePlace() {
    if (!placesOpen) {
        if (hit(kPlaceButton)) gearHeld = true;
        if (!gearHeld) return false;
        if (hal::touch().down) return true;
        gearHeld = false;
        placesOpen = true;
        hal::tone(700, 25);
        return true;
    }
    shade(0, 240);
    drawPlace(true);
    const bool inSayo = cur == Scene::Sayo;
    const Tr kNames[] = {kRooms[0].title, story::kSayoRoom, ui::kSettings};
    constexpr Scene kTo[] = {Scene::Study, Scene::Sayo, Scene::Settings};
    int chosen = -1;
    for (int i = 0; i < 3; ++i) {
        const Rect r = {152, 52 + i * 50, 160, 40};
        if (i == int(inSayo)) drawButton(r, kNames[i], kFontUiS);  // いまいる所は金色
        else drawBack(r, kNames[i]);
        if (hit(r)) chosen = i;
    }
    if (!hal::touch().pressed) return true;
    hal::tone(700, 25);
    placesOpen = false;  // ほかの所に触れたら閉じる
    if (chosen < 0 || cur == kTo[chosen]) return true;
    if (chosen == 2) settingsFrom = cur;
    go(kTo[chosen]);
    return true;
}

// 手に入れた絵。まだなら「?」
void drawClueSlot(int i, int x, int y, int w, int h) {
    if (!solved[i]) g->fillRoundRect(x, y, w, h, 4, rgb(58, 44, 36));
    if (solved[i]) {
        int size = std::min(w, h) - 4;
        drawIcon(config::kAnswer[i], x + (w - size) / 2, y + (h - size) / 2, size, kInk, kPaper);
        return;
    }
    g->setFont(kFontUi);
    g->setTextColor(kGray);
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString("?", x + w / 2, y + h / 2 + 1);
    g->setTextDatum(textdatum_t::top_left);
}

// 絵と数の対応表。5個ずつ2段
void drawChart(int x, int y, int pitchX, int pitchY, int size, uint32_t ink, uint32_t paper, int count = 10) {
    g->setFont(kFontUi);
    g->setTextColor(ink);
    for (int i = 0; i < std::min(10, count); ++i) {
        int cx = x + i % 5 * pitchX, cy = y + i / 5 * pitchY;
        g->drawNumber(i, cx, cy + size / 2 - 10);
        drawIcon(i, cx + 14, cy, size, ink, paper);
    }
}

// 役目を終えた品か。対応表は、3Dメガネか念力研究のどちらかで手に入れたら、もう両方とも要らない
bool spent(Scene s) { return chartFound && (s == Scene::Glasses || s == Scene::Book); }

// 描いたものを、暗い灰色にする。四角く見えないよう、端はなだらかにつなぐ
void grayOut(const Rect& r) {
    constexpr int kEdge = 12;
    auto* p = static_cast<uint8_t*>(g->getBuffer());
    for (int y = r.y; y < r.y + r.h; ++y) {
        for (int x = r.x; x < r.x + r.w; ++x) {
            int in = std::min({x - r.x + 1, r.x + r.w - x, y - r.y + 1, r.y + r.h - y, kEdge});
            uint8_t* c = p + (y * 320 + x) * 2;  // RGB565。上位バイトが先
            int v = c[0] << 8 | c[1], red = v >> 11, green = v >> 5 & 63, blue = v & 31;
            int l = 6 + (red * 2 * 3 + green * 6 + blue * 2) / 11 * 2 / 5;  // 0-63
            red += (l / 2 - red) * in / kEdge;
            green += (l - green) * in / kEdge;
            blue += (l / 2 - blue) * in / kEdge;
            v = red << 11 | green << 5 | blue;
            c[0] = v >> 8;
            c[1] = v;
        }
    }
}

void tickRoom() {
    const Room& r = *std::find_if(std::begin(kRooms), std::end(kRooms), [](const Room& r) { return r.scene == cur; });
    bool whole = cur == Scene::Study;
    drawPicture(r.picture);
    g->setFont(kFontS);
    g->setTextColor(kGold);
    if (!whole && !windowsOpen) g->drawString(r.title, 84, 15);  // ダイヤルが出たら、場所を譲る
    if (!whole) drawBack();
    if (windowsOpen) drawButton(kDialsButton, tr("ダイヤル", "Dials", "密码盘", "密碼盤", "다이얼"), kFontUiS);
    drawPlace(false);
    for (const Spot& s : r.spots) {
        if (!s.label) continue;
        g->setFont(kFontS);
        int w = g->textWidth(s.label) + 14;
        g->fillRoundRect(s.labelX - w / 2, s.labelY - 10, w, 21, 5, rgb(20, 14, 12));
        g->drawRoundRect(s.labelX - w / 2, s.labelY - 10, w, 21, 5, rgb(120, 92, 52));
        g->setTextColor(kText);
        g->setTextDatum(textdatum_t::middle_center);
        g->drawString(s.label, s.labelX, s.labelY + 1);
        g->setTextDatum(textdatum_t::top_left);
        if (spent(s.to)) grayOut({s.x, s.y, s.w, s.h});
    }
    if (introduced()) return;
    if (choosePlace()) return;
    if (windowsOpen && pressed(kDialsButton)) {
        go(Scene::Dials);
        return;
    }
    if (!whole && backTo(Scene::Study)) return;
    auto t = hal::touch();
    for (const Spot& s : r.spots) {
        if (!s.label || !t.pressed || t.x < s.x || t.x >= s.x + s.w || t.y < s.y || t.y >= s.y + s.h) continue;
        if (spent(s.to)) return;
        hal::tone(700, 25);
        go(s.to == Scene::Toy && hasKey              ? Scene::Key
           : s.to == Scene::Toy && wasSeen(s.to)     ? Scene::Maze
           : s.to == Scene::Drawer && drawerOpen     ? Scene::Letter
                                                     : s.to);
        return;
    }
    operateButton(208, 28);
}

// ---- 紗世の部屋 ----
// 迎える言葉のあと、尋ねることを選ぶ。答えを読み終えて触れると、また選べる
void tickSayo() {
    const bool top = placesOpen || gearHeld || hit(kBackButton) || hit(kPlaceButton);  // 上のボタンを押しても、話は進めない
    if (sayoLine && top) {
        drawDialog(*sayoLine);
    } else if (sayoLine) {
        if (dialog(sayoLine, 1)) {
            sayoLine = nullptr;
            sayoAskAt = hal::now();
        }
    } else {
        drawPicture(hal::Picture::Saya, 136);
        g->fillRect(0, 136, 320, 104, kPanel);
        g->drawFastHLine(0, 136, 320, kGold);
        g->setFont(kFontS);
        g->setTextColor(kText);
        centered(story::kSayoAsk, 142);
    }
    const Page* picked = nullptr;
    if (!sayoLine) {
        constexpr Scene kItem[] = {Scene::Memo, Scene::Note, Scene::Tarot, Scene::Book};  // 父のメモは初めから尋ねられる
        int place = 0;
        for (size_t i = 0; i < std::size(story::kTopics); ++i) {
            if (i && !wasSeen(kItem[i])) continue;
            const Rect r = {12 + place % 2 * 152, 164 + place / 2 * 37, 144, 32};
            ++place;
            drawButton(r, story::kTopics[i].label, kFontUiS);
            // 話を終えるときの二度押しでは選ばない
            if (top || hal::now() - sayoAskAt < 250 || !pressed(r)) continue;
            picked = &story::kTopics[i].answers[sayoAsked[i]++ % story::kTopics[i].count];
        }
    }
    drawBack();
    drawPlace(false);
    if (picked) {
        sayoLine = picked;
        pageAt = hal::now();
        return;
    }
    if (choosePlace()) return;
    backTo(room);
}

// ---- カセットテープ ----
constexpr int kSongLines = int(std::size(story::kSong));

void tickTape() {
    uint32_t t = playAt ? hal::now() - playAt : 0;
    if (playAt && t >= songMs) playAt = 0;
    bool playing = playAt != 0;
    int lineNo = -1;  // -1=前奏
    while (lineNo + 1 < kSongLines && story::kSong[lineNo + 1].at <= t) ++lineNo;
    if (playing && lineNo >= songHeard) {
        songHeard = lineNo + 1;
        notebookTab = 2;  // 次に手帳を開いたとき、歌詞のページが出る
    }
    drawPicture(hal::Picture::Tape);
    if (playing) {  // 絵のリールに重ねて回す
        for (int cx : {91, 167}) {
            g->fillCircle(cx, 84, 9, rgb(38, 26, 20));
            for (int i = 0; i < 6; ++i) {
                float a = hal::now() / 260.0f + i * 1.0472f;
                g->fillCircle(cx + int(lroundf(cosf(a) * 7)), 84 + int(lroundf(sinf(a) * 7)), 1, rgb(236, 222, 186));
            }
        }
    }
    shade(150, 90);
    g->setFont(kFontS);
    g->setTextColor(kInk);
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(story::kTapeLabel, 129, 48);
    g->setTextDatum(textdatum_t::top_left);
    if (playing) {
        g->setFont(kFontM);
        g->setTextColor(kText);
        if (lineNo >= 0) centered(story::kSong[lineNo].text, 152);
        g->setFont(kFontS);
        g->setTextColor(rgb(176, 164, 144));
        if (lineNo + 1 < kSongLines) centered(story::kSong[lineNo + 1].text, bigText() ? 181 : 178);
    }
    if (introduced()) return;
    drawBack();
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    g->drawString(story::kSongCredit, 88, 14);
    constexpr Rect kPlayButton = {236, 72, 72, 38};
    drawButton(kPlayButton, playing ? ui::kStop : ui::kPlay);
    if (hit(kPlayButton)) {
        if (playing) {
            hal::songStop();
            playAt = 0;
        } else {
            songMs = hal::songPlay();
            playAt = hal::now();
        }
        return;
    }
    if (backTo(room)) return;
    operateButton();
}

// ---- 黒い手帳 ----
void tickNote() {
    drawPicture(hal::Picture::Note);
    drawBack();
    g->setFont(kFontM);
    g->setTextColor(kText);
    int y = 58;
    for (const char* s : story::kNote) {
        if (introText && y > 110) break;  // 解説の欄にかかる行は、まだ描かない
        g->drawString(s, 34, y);
        y += 32;
    }
    if (introduced()) return;
    if (backTo(room)) return;
    operateButton();
}

// ---- タロット ----
void tickTarot() {
    drawPicture(hal::Picture::Tarot);
    g->setFont(kFontS);
    g->setTextColor(kText);
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(story::kHanged, 107, 177);
    g->drawString(story::kSun, 211, 177);
    g->setTextDatum(textdatum_t::top_left);
    drawBack();
    if (introduced()) return;
    if (backTo(room)) return;
    operateButton();
}

// ---- 古い金庫 ----
void tickSafe() {
    drawPicture(hal::Picture::Safe);
    g->setFont(kFontS);
    g->setTextColor(kInk);
    int y = 21;
    for (const char* s : story::kSafe) {
        g->drawString(s, 169, y);
        y += *s ? 21 : 6;
    }
    drawBack();
    if (introduced()) return;
    if (backTo(room)) return;
    operateButton();
}

// ---- 3Dメガネ ----
void tickGlasses() {
    drawPicture(hal::Picture::Glasses);
    shade(138, 102);
    g->setFont(kFontM);
    g->setTextColor(kText);
    int y = 142;
    for (const char* line : story::kGlasses) {
        centered(line, y);
        y += 28;
    }
    drawBack();
    if (introduced()) return;
    if (backTo(room)) return;
    operateButton();
}

// ---- 念力研究 ----
void drawVertical(const char* text, int x, int y, int pitch) {
    for (const char* s = text; *s; s += utf8Len(*s)) {
        g->drawString(std::string(s, utf8Len(*s)).c_str(), x, y);
        y += pitch;
    }
}
void tickBook() {
    if (introText) {  // 解説の間は閉じた本
        drawPicture(hal::Picture::Book);
        g->setFont(kFontM);
        g->setTextColor(rgb(246, 226, 160));
        if (spaced()) {
            g->setTextDatum(textdatum_t::top_center);
            g->drawString(story::kBookTitle, 156, 58);
            g->setTextDatum(textdatum_t::top_left);
        } else {
            drawVertical(story::kBookTitle, 152, 26, 26);
        }
        introduced();
        return;
    }
    drawPicture(hal::Picture::BookOpen);
    g->setFont(kFontS);
    g->setTextColor(kInk);
    constexpr int kX[] = {248, 204, 122, 84};  // 右のページに2行、左のページに2行
    if (spaced()) {
        for (int i = 0; i < 2; ++i) drawWrapped(yoko(story::kBookEn, story::kBookKo)[i], i ? 174 : 40, i ? 48 : 58, 116, 22, 1000);
    } else {
        for (size_t i = 0; i < std::size(kX); ++i) drawVertical((chinese() ? han(story::kBookZh, story::kBookTw) : story::kBook)[i], kX[i], 24, 17);
    }
    drawBack();
    if (backTo(room)) return;
    operateButton();
}

// 「戻る」の右に並べる、2つか3つの見出し。触れると current が変わる
void tabs(const Tr* labels, int count, int& current) {
    const int pitch = count == 3 ? 76 : 116, shown = current;
    for (int i = 0; i < count; ++i) {
        const Rect r = {84 + i * pitch, 8, pitch - (count == 3 ? 4 : 8), 32};
        if (i == shown) drawButton(r, labels[i], kFontUiS);
        else drawBack(r, labels[i]);
        if (pressed(r)) current = i;
    }
}

// ---- 手帳。父のメモと、手に入れた手がかりを見返す ----
void tickNotebook() {
    drawPaper(46, 188);
    if (notebookTab == 0) {
        drawMemo(50, 20);
    } else if (notebookTab == 2) {
        g->setFont(kFontS);
        g->setTextColor(kInk);
        centered(story::kTapeLabel, 58);
        g->drawFastHLine(110, 80, 100, kInk);
        for (int i = 0; i < kSongLines; ++i) centered(i < songHeard ? story::kSong[i].text : ui::kNotHeard, 88 + i * 23);
    } else {
        for (int i = 0; i < 5; ++i) {
            int x = 38 + i * 50;
            drawClueSlot(i, x, 68, 44, 40);
            g->setFont(kFontS);
            g->setTextColor(kInk);
            g->setTextDatum(textdatum_t::top_center);
            g->drawString(ui::kNumeral[i], x + 22, 50);
            g->setTextDatum(textdatum_t::top_left);
        }
        g->drawFastHLine(38, 116, 244, kInk);
        g->setFont(kFontS);
        g->setTextColor(kInk);
        centered(ui::kChart, 121);
        if (chartFound) drawChart(38, 147, 51, 42, 28, kInk, kPaper);
        else centered(ui::kNoChart, 170);
    }
    drawBack();
    static constexpr Tr kLabels[] = {ui::kTabMemo, ui::kTabClues, ui::kTabSong};
    if (backTo(notebookFrom)) return;
    tabs(kLabels, songHeard ? 3 : 2, notebookTab);
}

// ---- 迷路の木箱 ----
void tickToy() {
    drawPicture(hal::Picture::Toy);
    message(story::kToyIntro);  // 2回目からは、この画面を通らず迷路に入る
    drawBack();
    constexpr Rect kStartButton = {80, 200, 160, 34};
    drawButton(kStartButton, ui::kStart);
    if (backTo(room)) return;
    if (pressed(kStartButton)) go(Scene::Maze);
}

// 盤の上の点が壁の中にあるか
bool solidAt(float x, float y) {
    auto line = [](float v) {
        int i = int(floorf(v / kCell));
        float rest = v - i * kCell;
        return rest < kWallHalf ? i * 2 : rest >= kCell - kWallHalf ? i * 2 + 2 : i * 2 + 1;
    };
    int c = line(x), r = line(y);
    return c < 0 || r < 0 || c > kMazeW * 2 || r > kMazeH * 2 || kMaze[r][c] == '#';
}

// (x, y) に置いた球が壁に触れるか
bool wallAt(float x, float y) {
    static float dx[16], dy[16];
    if (dx[0] == 0) {
        for (int i = 0; i < 16; ++i) {
            dx[i] = cosf(i * float(M_PI) / 8) * kBallR;
            dy[i] = sinf(i * float(M_PI) / 8) * kBallR;
        }
    }
    for (int i = 0; i < 16; ++i) {
        if (solidAt(x + dx[i], y + dy[i])) return true;
    }
    return false;
}

void tickMaze() {
    // いつも、画面を真上に向けたときを水平とする。机に置いたつもりでも動き続けないよう、わずかな傾きは無視する
    hal::Accel a = hal::accel();
    auto slope = [](float v) {
        constexpr float kLevel = 0.03f;
        return fabsf(v) < kLevel ? 0.0f : std::min(0.6f, std::max(-0.6f, v > 0 ? v - kLevel : v + kLevel));
    };
    float tiltX = slope(-a.x), tiltY = slope(a.y);

    uint32_t now = hal::now();
    float dt = std::min<uint32_t>(now - ballAt, 60) / 1000.0f;
    ballAt = now;
    float hitSpeed = 0;
    constexpr int kSub = 4;
    for (int i = 0; i < kSub; ++i) {
        float h = dt / kSub, keep = 1 - 1.5f * h;
        ballVx = (ballVx + tiltX * 620 * h) * keep;
        ballVy = (ballVy + tiltY * 620 * h) * keep;
        float nx = ballX + ballVx * h, ny = ballY + ballVy * h;
        if (wallAt(nx, ballY)) { hitSpeed = std::max(hitSpeed, fabsf(ballVx)); ballVx *= -0.25f; } else ballX = nx;
        if (wallAt(ballX, ny)) { hitSpeed = std::max(hitSpeed, fabsf(ballVy)); ballVy *= -0.25f; } else ballY = ny;
    }
    if (hitSpeed > 50) hal::tone(180, 15);

    g->fillScreen(rgb(34, 24, 20));
    drawMaze(kMazeX, kMazeY, kCell);
    int bx = kMazeX + int(ballX), by = kMazeY + int(ballY);
    g->fillCircle(bx, by, kBallR, rgb(170, 176, 186));
    g->fillCircle(bx - 2, by - 2, 2, TFT_WHITE);
    drawBack();

    int c = int(ballX / kCell), r = int(ballY / kCell);
    if (kMaze[r * 2 + 1][c * 2 + 1] == 'G' && hypotf(ballX - (c + 0.5f) * kCell, ballY - (r + 0.5f) * kCell) < 8) {
        hasKey = true;
        go(Scene::Key);
        return;
    }
    backTo(room);
}

void tickKey() {
    drawPicture(hal::Picture::Key);
    if (keyFell) message(story::kKeyFound, 152);
    else drawBack();
    if (hal::touch().pressed && elapsed() > 500) go(room);
}

// ---- 机の引き出し。鍵で開けると、星を描いた紙が入っている ----
void tickDrawer() {
    constexpr Rect kButton = {80, 196, 160, 36};
    constexpr uint32_t kSlideMs = 700;
    uint32_t t = openedAt ? hal::now() - openedAt : 0;
    float open = openedAt ? std::min(1.0f, std::max(0.0f, (float(t) - 250) / kSlideMs)) : 0;
    // 閉じた絵の上に、開いた絵を上から現して、手前に引き出したように見せる
    if (open < 1) drawPicture(hal::Picture::Drawer);
    if (open > 0) drawPicture(hal::Picture::DrawerOpen, int(240 * open * (2 - open)));
    if (!openedAt && introText) message(introText);
    if (open >= 1) message(story::kDrawerOpen, 160);
    drawBack();
    if (backTo(room)) return;
    if (!openedAt && hasKey) {
        drawButton(kButton, story::kDrawerKey);
        if (hit(kButton)) {
            hal::tone(1500, 25);  // 鍵が回る音
            openedAt = hal::now();
            drawerOpen = true;
        }
    } else if (open >= 1) {
        drawButton(kButton, story::kDrawerTake);
        if (pressed(kButton)) go(Scene::Letter);
    }
}

void tickLetter() {
    drawPaper(10, 182);
    drawPentagram(104, 116, 58, 2, kInk);
    g->setTextColor(kInk);
    int x = 254, top = 32;
    g->setFont(spaced() ? kFontS : kFontM);
    for (const char* line : yoko(story::kLetterEn, story::kLetterKo)) {
        if (!spaced()) break;
        g->drawString(line, 178, top);
        top += 21;
    }
    const char* const* lines = chinese() ? han(story::kLetterZh, story::kLetterTw) : story::kLetter;
    const size_t count = spaced() ? 0 : chinese() ? std::size(story::kLetterZh) : std::size(story::kLetter);
    for (size_t i = 0; i < count; ++i) {
        const char* line = lines[i];
        int y = 24;
        for (const char* s = line; *s; s += utf8Len(*s)) {
            g->drawString(std::string(s, utf8Len(*s)).c_str(), x, y);
            y += chinese() ? 25 : 22;
        }
        x -= chinese() ? 37 : 28;
    }
    drawBack();
    if (backTo(room)) return;
    operateButton();
}

// ================================================================ StackChan を操作する
constexpr int kCycleMs = config::kCycleMs;
constexpr int kBeatCount = int(std::size(config::kBeats));

// 操作中のガイド（ヒント2）で、この品の印を出すか。品を調べてから操作したら、その品の印だけを出す。
// 書斎から直に操作したら、どの印も出す
bool guideFor(Scene item) {
    return guide && (operateFrom == item || operateFrom == Scene::Study || operateFrom == Scene::Desk ||
                     operateFrom == Scene::Shelf);
}

void setLed(bool on) {
    if (on == ledOn) return;
    ledOn = on;
    if (on) hal::led(255, 170, 60);
    else hal::led(0, 0, 0);
}

void addBeat(uint32_t at) {
    for (uint32_t b : beatAt) {
        if (b && abs(int32_t(at - b)) < 180) return;  // 響きや、手と頭の二重の反応を1回にまとめる
    }
    std::copy(beatAt + 1, std::end(beatAt), beatAt);
    *(std::end(beatAt) - 1) = at;
}

// 光に合わせて拍手できたかを調べる。start から始まる1周が対象。
// リズムを先取りして叩く人も、光を見てから叩く人もいるので、全体が 0.16秒早い〜0.4秒遅い までを許す
struct BeatMatch {
    bool hit[kBeatCount] = {};  // 光に合った拍手があったか
    int hits = 0, claps = 0;
    int shift = 0;              // 全体のずれ（ミリ秒）
    bool ok = false;
};
BeatMatch matchBeats(uint32_t start) {
    BeatMatch best;
    best.hits = -1;
    int claps = 0;
    for (int shift = -160; shift <= 400 && !best.ok; shift += 20) {
        BeatMatch m;
        m.shift = shift;
        uint32_t at[kBeatCount] = {};
        for (uint32_t b : beatAt) {
            int32_t d = int32_t(b - start) - shift;
            if (!b || d < -150 || d >= kCycleMs - 150) continue;  // 前後の周の拍手は数えない
            ++m.claps;
            for (int i = 0; i < kBeatCount; ++i) {
                if (m.hit[i] || abs(d - config::kBeats[i].at) > config::kRhythmSlackMs) continue;
                at[i] = b;
                m.hit[i] = true;
                ++m.hits;
                break;
            }
        }
        // 余分に叩いていないことと、1つめと2つめの間が、2つめと3つめの間より長いことを確かめる
        m.ok = m.hits == kBeatCount && m.claps == kBeatCount && (at[1] - at[0]) * 10 > (at[2] - at[1]) * 12;
        claps = std::max(claps, m.claps);
        if (m.ok || m.hits > best.hits || (m.hits == best.hits && abs(shift) < abs(best.shift))) best = m;
    }
    best.claps = claps;
    return best;
}

void judgeBeats(uint32_t start) {
    BeatMatch m = matchBeats(start);
    if (m.claps) hal::log("beat %d/%d claps=%d rms=%d%s", m.hits, kBeatCount, m.claps, beatPeak, m.ok ? " ok" : "");
    beatPeak = 0;
    if (m.ok) award(3);
}

// 本体が上から見て回った分を yaw に足す。止まっていれば true
bool trackYaw(const hal::Accel& a) {
    uint32_t now = hal::now();
    float dt = std::min<uint32_t>(now - yawAt, 200) / 1000.0f;
    yawAt = now;
    hal::Gyro w = hal::gyro();
    float len = sqrtf(a.x * a.x + a.y * a.y + a.z * a.z);
    if (len < 0.3f) return false;
    float rate = -(w.x * a.x + w.y * a.y + w.z * a.z) / len;  // 重力の軸まわり。右回りを正にする
    if (fabsf(rate - yawBias) > 6) {
        yawStillAt = now;
        yaw += (rate - yawBias) * dt;
        return false;
    }
    if (now - yawStillAt <= 400) return false;
    yawBias += (rate - yawBias) * 0.05f;  // 止まっている間に、センサーの癖をならす
    return true;
}

// 本体が上から見てどれだけ回ったかを調べ、90度ごとに金庫のダイヤルのような音を鳴らす。
// 正しい順に回し終えたら true。音は回った数だけを表し、合っているかどうかは知らせない
bool turned(const hal::Accel& a) {
    if (trackYaw(a) && fabsf(yaw - yawStep) < 35) yaw = yawStep;  // 回しすぎ・回し足りない分をならす
    int step = yaw - yawStep > config::kSafeSnapDeg ? 1 : yaw - yawStep < -config::kSafeSnapDeg ? -1 : 0;
    if (!step) return false;
    yawStep += step * 90;
    std::copy(turns + 1, std::end(turns), turns);
    *(std::end(turns) - 1) = step;
    hal::log("turn %s yaw=%d bias=%d/100", step > 0 ? "R" : "L", int(yaw), int(yawBias * 100));

    // 最後の数回が正しい順なら成立。間違えても、続けて回し直せばよい。左右が丸ごと逆でも認める
    for (int dir : {1, -1}) {
        const int8_t* p = std::end(turns);
        bool ok = true;
        for (int k = int(std::size(config::kSafeTurns)) - 1; k >= 0; --k) {
            for (int n = abs(config::kSafeTurns[k]); n > 0 && ok; --n) {
                ok = p > turns && *--p == (config::kSafeTurns[k] > 0 ? dir : -dir);
            }
        }
        if (ok) return true;
    }
    // マイクを使っている間は音が出ないので、一瞬だけ止める
    hal::micEnd();
    hal::tone(1500, 25);
    micResumeAt = hal::now() + 140;
    return false;
}

void startListening() {
    micResumeAt = 0;
    if (pose != Pose::Up || solved[3]) return;
    hal::micBegin();
    micOffset = INT32_MAX;
    clapNoise = -1;
    beatArmed = false;
}

void enterPose(Pose next) {
    bool laid = next != pose && next != Pose::Up;
    pose = next;
    poseAt = hal::now();
    poseRef = hal::accel();
    lightBase = hal::ambient();
    lightAt = 0;
    hal::micEnd();
    memset(beatAt, 0, sizeof(beatAt));
    beatPeak = 0;
    startListening();
    if (laid && guideFor(next == Pose::Side ? Scene::Tape : Scene::Tarot)) hal::tone(next == Pose::Side ? 330 : 520, 60);
    memset(turns, 0, sizeof(turns));
    yaw = yawStep = 0;
    yawAt = yawStillAt = hal::now();
    hal::log("pose %d light=%d", int(pose), lightBase);
}

void tickBeats() {
    if (solved[3]) return;
    uint32_t now = hal::now();
    hal::MicChunk c;
    while (hal::micPoll(c)) {
        // 録音は200msずつ届くので、一番早く届いたときの差から、音が鳴った本当の時刻を求める
        micOffset = std::min<int32_t>(micOffset, int32_t(now - (c.index + 1) * hal::kMicChunkMs));
        if (c.index < 25) continue;
        if (clapNoise < 0) clapNoise = c.rms;
        float limit = std::max<float>(config::kRhythmMinRms, clapNoise * config::kClapOverNoise);
        if (c.rms <= limit) {
            clapNoise += (c.rms - clapNoise) * 0.05f;
            beatArmed = true;
        } else if (beatArmed) {
            beatArmed = false;
            addBeat(uint32_t(micOffset) + c.index * hal::kMicChunkMs);
        }
        if (c.rms > limit) beatPeak = std::max(beatPeak, c.rms);
    }
    // 拍手ができない人のために、光に合わせて頭に触れても成立する
    static bool touched;
    bool head = hal::head() != 0;
    if (head && !touched) addBeat(now);
    touched = head;
}

// LED はこの画面にいる間、いつも同じリズムで光り続ける
void tickPulse() {
    int32_t t = int32_t(hal::now() - cycleAt);
    if (t < 0) return;
    int cycle = t / kCycleMs, phase = t % kCycleMs;
    // 画面を描くのに0.07秒ほどかかる。その間に光る時刻が来ると遅れるので、直前は描かずに待つ
    for (auto& b : config::kBeats) {
        int wait = (b.at - phase + kCycleMs) % kCycleMs;
        if (wait > 0 && wait < 75) holdFrame = true;
    }
    bool on = false;
    for (auto& b : config::kBeats) on |= phase >= b.at && phase < b.at + b.on;
    setLed(on);
    // 遅れて叩いた分と録音の遅れ（0.2秒）を待ってから、1つ前の周を判定する
    if (phase >= 700 && cycle > 0 && judgedCycle < cycle - 1) {
        judgedCycle = cycle - 1;
        if (pose == Pose::Up && !solved[3]) judgeBeats(cycleAt + judgedCycle * kCycleMs);
    }
}

// カメラに赤と青を写したら true。同時でも、順番でもよい
bool sawColors() {
    uint32_t now = hal::now();
    if (now - lookAt < 150 || !hal::cameraReady()) return false;
    const uint8_t* f = hal::cameraFrame();
    if (!f) return false;
    bool settled = now - poseAt > 1000;  // 映し始めは明るさが落ち着かない
    lookAt = now;
    if (!settled) return false;
    color::View v = color::look(f);
    float share[] = {v.red, v.blue};
    for (int i = 0; i < 2; ++i) {
        colorShare[i] = share[i];
        if (share[i] < config::kColorShare) {
            colorRun[i] = 0;
            colorAway[i] = true;
        } else if (++colorRun[i] >= config::kColorLooks) {
            colorAt[i] = now;
            if (colorRun[i] == config::kColorLooks) hal::log("color red=%d%% blue=%d%%", int(v.red), int(v.blue));
        }
    }
    // 部屋に初めから赤と青があるだけでは進まないように、少なくとも片方は、後から写ったものに限る
    return colorAt[0] && colorAt[1] && now - colorAt[0] < config::kColorWindowMs &&
           now - colorAt[1] < config::kColorWindowMs && (colorAway[0] || colorAway[1]);
}

// リモコンの信号を受けたら true
bool remoteUsed() {
    uint32_t n = hal::remoteCount();
    if (n == remoteSeen) return false;
    remoteSeen = n;
    hal::log("remote");
    return true;
}

// ---- 首を手で回したときの警告 ----
void drawTape(int y, int h, int shift) {
    constexpr int kPitch = 40;
    g->fillRect(0, y, 320, h, rgb(250, 204, 20));
    g->setClipRect(0, y, 320, h);
    for (int x = -kPitch * 2 + shift % kPitch; x < 320 + kPitch; x += kPitch) {
        g->fillTriangle(x, y + h, x + kPitch / 2, y + h, x + h, y, TFT_BLACK);
        g->fillTriangle(x + kPitch / 2, y + h, x + h, y, x + h + kPitch / 2, y, TFT_BLACK);
    }
    g->clearClipRect();
}

// 台座に対して首が回ったかを調べる。体ごと回したときは、首の向きは変わらない
bool neckForced() {
    uint32_t now = hal::now();
    if (now - neckReadAt < 40) return false;
    neckReadAt = now;
    float deg = hal::neck();
    if (isnan(deg)) return false;
    // しばらく読めなかった間に動いた分は、手で回したとはみなさない
    if (isnan(neckRef) || now - neckOkAt > config::kNeckStillMs) neckRef = neckLast = deg;
    neckOkAt = now;
    if (fabsf(deg - neckLast) > 0.7f) {
        neckLast = deg;
        neckMovedAt = now;
    }
    if (fabsf(deg - neckRef) > (hal::touch().down ? config::kNeckTouchDeg : config::kNeckDeg)) return true;
    if (now - neckMovedAt > config::kNeckStillMs && fabsf(deg - neckRef) > 0.7f) {
        hal::log("neck moved=%d/10", int((deg - neckRef) * 10));  // 警告を出すほどではない動き。基準の調整用
        neckRef = deg;
    }
    return false;
}

void startWarning() {
    hal::log("neck warning moved=%d/10", int((neckLast - neckRef) * 10));
    warnAt = hal::now();
    neckTurned = true;
    stroke.clear();
    drawing = false;
    setLed(false);
    hal::micEnd();
    hal::tone(660, 160);
}

void tickWarning() {
    uint32_t now = hal::now(), t = now - warnAt;
    neckForced();  // 首が動いているかだけを見る
    g->fillScreen(rgb(20, 18, 16));
    drawTape(0, 34, t / 40);
    drawTape(206, 34, t / 40);
    g->setFont(kFontUiL);
    g->setTextColor(rgb(250, 204, 20));
    centered(ui::kWarnTitle, 48);
    g->setFont(kFontUi);
    g->setTextColor(kText);
    int y = 86;
    for (const char* s : ui::kWarn) {
        centered(s, y);
        y += 29;
    }
    bool still = now - neckMovedAt > config::kWarnMs;
    if (t < config::kWarnMinMs || !(hal::touch().pressed || (still && t > config::kWarnMs))) return;
    // 首を回した分が、金庫の回し方などに混ざらないように、すべて数え直す
    warnAt = 0;
    neckRef = neckLast = hal::neck();
    knocks = 0;
    enterPose(pose);
}

// ---- 顔に指で星を描く ----
bool canDraw() { return !solved[2] && pose == Pose::Up; }

// なぞった跡は、背景と同じ黒。目や口を横切ったところだけ、顔が欠けて見える
// ガイドを出しているときは、金色で見せる
constexpr int kTrail = 3;
uint32_t trailColor() { return guideFor(Scene::Letter) ? kGold : kBlack; }
void drawTrail() {
    for (size_t i = 1; i < stroke.size(); ++i) {
        g->drawWideLine(stroke[i - 1].x, stroke[i - 1].y, stroke[i].x, stroke[i].y, kTrail, trailColor());
    }
}

void leaveOperate() {
    hal::micEnd();
    hal::tone(500, 25);
    go(operateFrom);
}

void judgeStroke() {
    auto r = star::judge(stroke);
    stroke.clear();
    hal::log("star %s size=%d gap=%d%% turn=%d cross=%d bend=%d/1000", r.ok ? "ok" : "no", int(r.size), int(r.gap * 100),
             int(r.turn), r.cross, int(r.bend * 1000));
    if (r.ok) award(2);
}

// 指の動きを記録する
void followFinger() {
    auto t = hal::touch();
    uint32_t now = hal::now();
    if (t.down) {
        star::Point p{float(t.x), float(t.y)};
        if (t.pressed && !stroke.empty() && std::hypot(p.x - stroke.back().x, p.y - stroke.back().y) > config::kStarRejoin) {
            judgeStroke();  // 離れた所に触れたら、前の線はそこで終わり
            if (cur != Scene::Operate) return;
        }
        if (stroke.empty()) {
            if (!t.pressed) return;  // 前の画面から触れたままの指
            stroke.push_back(p);
        } else if (std::hypot(p.x - stroke.back().x, p.y - stroke.back().y) >= 2 && stroke.size() < 1500) {
            star::Point q = stroke.back();
            g->drawWideLine(q.x, q.y, p.x, p.y, kTrail, trailColor());
            drawBack();
            int x = std::max(0, int(std::min(p.x, q.x)) - 5), y = std::max(0, int(std::min(p.y, q.y)) - 5);
            hal::push(*g, x, y, int(std::max(p.x, q.x)) + 6 - x, int(std::max(p.y, q.y)) + 6 - y);
            stroke.push_back(p);
        }
        drawing = true;
        // 顔全体を描くのに0.07秒ほどかかる。指の位置を細かく読むため、触れている間は線の所だけを描く
        holdFrame = true;
    } else if (drawing) {
        drawing = false;
        liftedAt = now;
        float moved = 0;
        for (auto& p : stroke) moved = std::max(moved, std::hypot(p.x - stroke[0].x, p.y - stroke[0].y));
        if (moved < 14) {  // 触れただけ。左上なら「戻る」
            const Rect& b = kBackButton;
            star::Point p = stroke[0];
            stroke.clear();
            if (p.x >= b.x - 6 && p.x < b.x + b.w + 6 && p.y >= b.y - 4 && p.y < b.y + b.h + 4) leaveOperate();
        }
    } else if (!stroke.empty() && now - liftedAt >= config::kStarLiftMs) {
        judgeStroke();
    }
}

// 操作画面から「戻る」を押したら、手を離して机に置かれるのを待って、首を正面に戻す
bool taleHeld();
#include "cat_play.h"

void tickHome() {
    if (!homeCheck) return;
    uint32_t now = hal::now();
    hal::Accel a = hal::accel();
    hal::Gyro v = hal::gyro();
    // 迷路は傾きで遊ぶので、終わるまで待つ
    if (hal::touch().down || onDevice(cur) || cur == Scene::Maze || (cur == Scene::Cat && page) || taleHeld() || a.y < 0.8f ||
        std::max({fabsf(v.x), fabsf(v.y), fabsf(v.z)}) > 12) {
        handsOnAt = now;
        return;
    }
    if (now - handsOnAt < config::kHomeWaitMs) return;
    homeCheck = false;
    if (hal::neckAway() > (neckTurned ? 2 : config::kHomeDeg)) hal::neckHome();
    neckTurned = false;
}

// ---- 操作中のガイド（ヒント2でオンにしたときだけ）----
// 文字は使わず、感じ取ったことを画面の下の印で返す。灰色=まだ 緑=感じ取った
constexpr int kGuideY = 212;

void drawDots(int count, int done, int r, int pitch) {
    for (int i = 0; i < count; ++i) {
        g->fillCircle(160 - (count - 1) * pitch / 2 + i * pitch, kGuideY, r, i < done ? kGreen : kGray);
    }
}

// 父のメモ。暗くなると丸が3つ現れ、頭を叩いた数だけ緑になる
bool drawKnocks() {
    uint32_t now = hal::now();
    if (!guideFor(Scene::Study) || !hal::ambientOk() || !darkSince || now - darkSince < config::kDarkHoldMs) return false;
    drawDots(config::kKnockCount, now - firstKnock <= config::kKnockWindowMs ? knocks : 0, 9, 40);
    return true;
}

// 古い金庫。90度回すごとに、緑の点が1つ増える（新しいほうから8つまで）。向きを変えたところは間を空ける。
// 回した分だけを返し、正しい順番や、合っているかどうかは知らせない
bool drawTurns() {
    if (!guideFor(Scene::Safe) || solved[0] || !*(std::end(turns) - 1)) return false;
    // 書斎から直に操作しているときは、回し終えてしばらくしたら、ほかの印に場所を譲る
    if (operateFrom != Scene::Safe && hal::now() - yawStillAt > 6000) return false;
    constexpr int kPitch = 24, kGap = 16;
    const int8_t* first = std::find_if(std::begin(turns), std::end(turns), [](int8_t t) { return t != 0; });
    int width = 0;
    for (const int8_t* t = first + 1; t < std::end(turns); ++t) width += kPitch + (*t != t[-1] ? kGap : 0);
    int x = 160 - width / 2;
    for (const int8_t* t = first; t < std::end(turns); ++t, x += kPitch) {
        if (t > first && *t != t[-1]) x += kGap;
        g->fillCircle(x, kGuideY, 7, kGreen);
    }
    return true;
}

// 黒い手帳。拍手が聞こえると、光り方と同じ棒と丸が現れ、光に合った所が緑になる。
// 下の小さな印は、聞こえた拍手そのもの。光に合わなかったものはベージュ
void drawClaps() {
    uint32_t now = hal::now(), last = *(std::end(beatAt) - 1);
    int32_t t = int32_t(now - cycleAt);
    if (!guideFor(Scene::Note) || solved[3] || t < 0 || !last || now - last > kCycleMs * 3 / 2) return;
    // 録音は遅れて届くので、次の周に入っても、しばらくは前の周を見せる
    int cycle = t / kCycleMs - (t % kCycleMs < 600 ? 1 : 0);
    if (cycle < 0) return;
    uint32_t start = cycleAt + cycle * kCycleMs;
    BeatMatch m = matchBeats(start);
    constexpr int kX = 74, kMsPerDot = 7;
    for (int i = 0; i < kBeatCount; ++i) {
        const config::Beat& b = config::kBeats[i];
        uint32_t color = m.hit[i] ? kGreen : kGray;
        int x = kX + b.at / kMsPerDot;
        if (b.on > config::kEighthMs) g->fillRoundRect(x - 8, kGuideY - 8, b.on / kMsPerDot, 16, 8, color);
        else g->fillCircle(x, kGuideY, 8, color);
    }
    for (uint32_t b : beatAt) {
        int32_t d = int32_t(b - start) - m.shift;
        if (!b || d < -150 || d >= kCycleMs - 150) continue;
        bool fits = false;
        for (auto& k : config::kBeats) fits |= abs(d - k.at) <= config::kRhythmSlackMs;
        g->fillRect(kX + d / kMsPerDot - 1, kGuideY + 14, 4, 8, fits ? kGreen : kGold);
    }
}

// 3Dメガネ。赤と青の輪の中が、カメラに写った量だけ満ちていく。認めると白い縁が付く
void drawColors() {
    if (!guideFor(Scene::Glasses) || chartFound || !camLive) return;
    uint32_t now = hal::now();
    constexpr uint32_t kColors[] = {rgb(230, 50, 45), rgb(50, 110, 240)}, kDim[] = {rgb(96, 28, 26), rgb(26, 50, 104)};
    bool seen = operateFrom == Scene::Glasses;
    for (float v : colorShare) seen |= v > config::kColorShare / 2;
    for (int i = 0; i < 2; ++i) {
        bool ok = colorAt[i] && now - colorAt[i] < config::kColorWindowMs;
        if (!seen && !ok) continue;
        int x = i ? 290 : 30, r = ok ? 18 : int(18 * std::min(1.0f, colorShare[i] / config::kColorShare));
        if (r > 1) g->fillCircle(x, kGuideY - 4, r, kColors[i]);
        for (int k = 0; k < 2; ++k) g->drawCircle(x, kGuideY - 4, 19 + k, ok ? kWhite : kDim[i]);
    }
}

// 念力研究。受け取る所（頭の上）へ、目に見えない光が届く様子を、赤い波で表す
void drawWaves() {
    if (!guide || operateFrom != Scene::Book || chartFound) return;
    int t = hal::now() / 12 % 24;
    for (int i = 0; i < 3; ++i) {
        int r = 10 + (2 - i) * 24 + 24 - t, v = 220 - r * 2;
        for (int k = 0; k < 3; ++k) g->drawCircle(192, 0, r + k, rgb(v, v / 5, v / 6));
    }
}

void drawGuide() {
    if (!guide) return;
    if (pose == Pose::Side && guideFor(Scene::Tape)) {  // わらべ歌。動かさずにいると、1秒ごとに1つ緑になる
        drawDots(config::kSleepMs / 1000, (hal::now() - poseAt) / 1000, 7, 24);
    }
    if (pose != Pose::Up) return;
    drawWaves();
    drawColors();
    if (!drawKnocks() && !drawTurns()) drawClaps();
}

void tickOperate() {
    if (hal::neckMoving()) {
        // 正面に戻している間に、また操作を始めた。首の動きを操作と取り違えないように待つ
        homing = true;
        stroke.clear();
        drawing = false;
        setLed(false);
        drawFace();
        drawBack();
        if (hit(kBackButton)) leaveOperate();
        return;
    }
    if (homing) {
        homing = false;
        neckRef = neckLast = hal::neck();
        enterPose(pose);
    }
    if (warnAt) {
        tickWarning();
        return;
    }
    hal::Accel a = hal::accel();
    float side = pose == Pose::Side ? 0.6f : config::kTiltOver, down = pose == Pose::Down ? 0.6f : config::kTiltOver;
    Pose p = fabsf(a.x) > side ? Pose::Side : a.y < -down ? Pose::Down : Pose::Up;
    if (p != pose) enterPose(p);
    if (neckForced()) {
        startWarning();
        tickWarning();
        return;
    }

    // 対応表は、赤と青を写すか、リモコンを向けるか。どちらかで手に入れたら、もう片方は働かない
    if (!chartFound && (remoteUsed() || (pose == Pose::Up && sawColors()))) {
        awardChart();
        return;
    }

    uint32_t now = hal::now();
    float lid = 1;           // まぶた。1=開いている 0=閉じている
    bool heardClap = false;
    int glow = 0;            // タロットのガイド。光の丸の大きさと色
    uint32_t glowColor = 0;
    if (pose == Pose::Side) {
        if (std::max({fabsf(a.x - poseRef.x), fabsf(a.y - poseRef.y), fabsf(a.z - poseRef.z)}) > config::kStillG) {
            poseRef = a;
            poseAt = now;
        }
        uint32_t t = now - poseAt;
        if (t > config::kSleepCloseMs) {
            lid = std::max(0.0f, 1 - float(t - config::kSleepCloseMs) / config::kSleepClosingMs);
        }
        if (t >= config::kSleepMs) {
            award(1);
            return;
        }
    } else if (pose == Pose::Down) {
        int lux = hal::ambient();
        lightBase = std::min(lightBase, lux);
        bool lit = lux > config::kTarotLight;
        if (guideFor(Scene::Tarot)) {
            // ベージュの丸がゆっくり脈打って光を待ち、ライトが近づくほど広がる。まぶしそうに目を細める
            float light = !hal::ambientOk() ? 0 : lit ? 1 : float(lux - lightBase) / (config::kTarotLight + 1 - lightBase);
            float v = 0.62f + 0.13f * light;
            glow = 44 + int(6 * sinf(now / 300.0f) + light * 156);
            glowColor = rgb(int(222 * v), int(192 * v), int(136 * v));
            lid = 1 - light * 0.7f;
        }
        if (hal::ambientOk() && !lit) lightAt = 0;
        else if (!lightAt) lightAt = now;
        if (lightAt && now - lightAt > (hal::ambientOk() ? config::kLightHoldMs : 3000)) {
            hal::log("light=%d base=%d", lux, lightBase);
            award(4);
            return;
        }
    } else {
        if (!solved[0] && turned(a)) {
            award(0);
            return;
        }
        if (micResumeAt && now >= micResumeAt) startListening();
        if (knocked()) {
            go(Scene::Dials);
            return;
        }
        tickBeats();
        uint32_t last = *(std::end(beatAt) - 1);
        heardClap = last && now - last < 450;
    }

    tickPulse();
    if (cur != Scene::Operate) return;

    if (canDraw()) {
        followFinger();
        if (cur != Scene::Operate) return;
    } else {
        stroke.clear();
        drawing = false;
        if (hit(kBackButton)) {
            leaveOperate();
            return;
        }
    }

    float doze = dozeLid();
    if (pose == Pose::Side) doze = 1;  // 寝かせたときは、横になって陰ができても、決めた時刻まで目を開けておく
    if (holdFrame) return;
    drawFace(std::min(lid, doze), heardClap || glow, glow, glowColor);
    drawGuide();
    drawTrail();
    if (pose == Pose::Side && lid < 0.4f) {  // 寝かせたときだけ寝息を立てる
        g->setFont(kFontUi);
        g->setTextColor(rgb(120, 160, 220));
        g->drawString("Z z z", 246, 52);
    }
    drawBack();
}

// ================================================================ ヒント
// ---- ヒント1。センサーの説明書。右の枠で、実際のセンサーの値を見せる ----
using ui::Part;
constexpr int kSensorCount = int(std::size(ui::kSensors));
constexpr Rect kLive = {116, 48, 196, 106};
constexpr Rect kNextButton = {248, 8, 64, 32};
constexpr uint32_t kSwatch[] = {rgb(255, 40, 30), rgb(255, 170, 40), rgb(50, 220, 70), rgb(40, 110, 255), rgb(190, 60, 255), kBlack};
const uint8_t* camFrame;  // 最後に届いた映像
bool partOk;              // カメラやマイクが動き始めたか
uint32_t remoteAt;        // 最後にリモコンの信号を受けた時刻
uint32_t swatch;          // LED の色
int nearBase;             // 何も近づけていないときの近接センサーの値
float magBase[3];         // 開いたときの磁気。ここからの変化を見せる
hal::Card card;           // 見つけたカード
constexpr int kKeyHz[] = {523, 587, 659, 698, 784, 880, 988, 1047};
int keyDown;              // 押している鍵盤。-1 はなし

constexpr int kListTop = 46, kListPitch = 54, kListRow = 46;
int sounds[kLive.w / 4];  // 最近の音の大きさ。新しいものが後ろ

// 説明書の項目を開く。前の項目で使っていたものは止める。-1 は一覧
void openSensor(int next) {
    hal::cameraEnd();
    hal::micEnd();
    hal::nearEnd();
    hal::nfcEnd();
    hal::wifiEnd();
    hal::led(0, 0, 0);
    hal::tone(next < 0 ? 500 : 700, 25);
    sensor = next;
    page = 0;
    pageAt = hal::now();
    camFrame = nullptr;
    stroke.clear();
    swatch = kBlack;
    nearBase = 2047;
    memset(magBase, 0, sizeof(magBase));
    card = hal::Card::None;
    remoteSeen = hal::remoteCount();
    remoteAt = 0;
    yaw = 0;
    yawAt = yawStillAt = hal::now();
    memset(sounds, 0, sizeof(sounds));
    camFrames = 0;
    partOk = true;
    if (Part(next) == Part::Camera) partOk = hal::cameraBegin();
    if (Part(next) == Part::Near) partOk = hal::nearBegin();
    if (Part(next) == Part::Nfc) partOk = hal::nfcBegin();
    if (Part(next) == Part::Wifi) partOk = hal::wifiBegin();
    keyDown = -1;
}

// StackChan の図。いま説明している部分に印を付ける
void drawFigure(int x, int y, const ui::Sensor& s) {
    constexpr uint32_t kBody = rgb(214, 216, 220), kBase = rgb(96, 100, 108);
    bool lit = swatch != kBlack;
    if (lit) g->fillRoundRect(x - 3, y - 2, 102, 84, 12, swatch);
    g->fillRect(x + 34, y + 76, 28, 12, kBase);
    g->fillRoundRect(x + 12, y + 86, 72, 12, 4, kBase);
    g->fillRoundRect(x, y, 96, 80, 9, kBody);
    g->fillRoundRect(x + 5, y + 6, 86, 69, 5, kBlack);
    g->fillRect(x + 12, y + 11, 72, 48, rgb(30, 34, 42));
    for (int ex : {33, 63}) g->fillCircle(x + ex, y + 30, 3, TFT_WHITE);
    g->fillRect(x + 40, y + 42, 17, 2, TFT_WHITE);
    g->fillCircle(x + 48, y + 68, 4, rgb(70, 78, 96));   // カメラ
    g->fillCircle(x + 61, y + 68, 2, rgb(120, 70, 70));  // 照度センサー
    g->fillCircle(x + 71, y + 68, 1, rgb(150, 150, 150));  // マイク
    if (hal::now() / 400 % 3 == 2) return;  // 印は点滅させる
    for (int i = 0; i < 3; ++i) g->drawCircle(x + s.x, y + s.y, s.r + i, kRed);
}

void liveText(const char* text, int y, uint32_t color = kText) {
    g->setFont(kFontUi);
    g->setTextColor(color);
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(text, kLive.x + kLive.w / 2, y);
    g->setTextDatum(textdatum_t::top_left);
}

void drawLive(Part part) {
    const Rect& v = kLive;
    const int cx = v.x + v.w / 2, cy = v.y + v.h / 2;
    auto t = hal::touch();
    bool inside = t.down && t.x >= v.x && t.x < v.x + v.w && t.y >= v.y && t.y < v.y + v.h;
    char text[48];
    g->fillRoundRect(v.x, v.y, v.w, v.h, 6, kBlack);
    switch (part) {
        case Part::Screen:
            if (t.pressed) stroke.clear();
            if (inside && stroke.size() < 1500) stroke.push_back({float(t.x), float(t.y)});
            for (size_t i = 1; i < stroke.size(); ++i) {
                g->drawWideLine(stroke[i - 1].x, stroke[i - 1].y, stroke[i].x, stroke[i].y, 2, kGold);
            }
            if (inside) {
                g->fillCircle(t.x, t.y, 9, kGreen);
                snprintf(text, sizeof(text), tr("横 %d　縦 %d", "x %d   y %d", "横 %d  竖 %d", "橫 %d  直 %d", "가로 %d  세로 %d"), t.x, t.y);
                liveText(text, v.y + 6);
            }
            break;
        case Part::Head: {
            static constexpr Tr kZone[] = {{"前", "Front"}, {"中", "Mid"}, {"後", "Back"}};
            uint8_t h = hal::head();
            for (int i = 0; i < 3; ++i) {
                bool on = h >> i & 1;
                g->fillRoundRect(v.x + 10 + i * 60, v.y + 26, 54, 54, 8, on ? kGreen : kGray);
                setFontToFit(kZone[i], 48);
                g->setTextColor(on ? kInk : kText);
                g->setTextDatum(textdatum_t::middle_center);
                g->drawString(kZone[i], v.x + 37 + i * 60, v.y + 53);
                g->setTextDatum(textdatum_t::top_left);
            }
            break;
        }
        case Part::Light: {
            int lux = hal::ambient();
            snprintf(text, sizeof(text), tr("明るさ %d", "Light %d", "亮度 %d", "亮度 %d", "밝기 %d"), lux);
            liveText(text, v.y + 20);
            // 暗い所から明るい所まで広く測れるので、棒は桁数に合わせて伸ばす
            int w = std::min(v.w - 24, int(log10f(1 + lux) / 4 * (v.w - 24)));
            g->fillRoundRect(v.x + 12, v.y + 58, v.w - 24, 24, 5, kGray);
            if (w > 3) g->fillRoundRect(v.x + 12, v.y + 58, std::max(10, w), 24, 5, kGold);
            break;
        }
        case Part::Mic: {
            // 開いた合図の音が鳴り終わってから聞き始める。マイクを使っている間は音を出せない
            if (page == 0 && hal::now() - pageAt > 150) {
                partOk = hal::micBegin();
                page = 1;
            }
            hal::MicChunk c;
            while (page && partOk && hal::micPoll(c)) {
                if (c.index < 15) continue;  // 動き始めは雑音が入る
                std::copy(sounds + 1, std::end(sounds), sounds);
                *(std::end(sounds) - 1) = c.rms;
            }
            if (!partOk) {
                liveText(ui::kNoMic, cy - 10);
                break;
            }
            for (size_t i = 0; i < std::size(sounds); ++i) {
                int h = 1 + std::min(46, int(sqrtf(sounds[i]) * 0.8f));
                g->fillRect(v.x + int(i) * 4, cy - h, 3, h * 2, sounds[i] > config::kClapMinRms ? kGreen : kGold);
            }
            break;
        }
        case Part::Camera: {
            bool fresh = hal::cameraReady();
            if (fresh) {
                camFrame = hal::cameraFrame();
                if (camFrame) analyze(camFrame);
            }
            if (!partOk || !camFrame) {
                if (!partOk) liveText(ui::kNoCamera, cy - 10);
                break;
            }
            // 縦横を半分にして写す。上下は少し切れる
            constexpr int kW = hal::kCamW / 2, kTop = (hal::kCamH / 2 - kLive.h) / 2;
            auto* dst = static_cast<uint8_t*>(g->getBuffer());
            for (int y = 0; y < v.h; ++y) {
                const uint8_t* from = camFrame + (y + kTop) * 2 * hal::kCamW * 2;
                uint8_t* to = dst + ((v.y + y) * 320 + v.x) * 2;
                for (int x = 0; x < kW; ++x, from += 4, to += 2) {
                    to[0] = from[0];
                    to[1] = from[1];
                }
            }
            static color::View seenColor;
            if (fresh) seenColor = color::look(camFrame);
            const struct { const char* name; bool on; uint32_t color; } kChips[] = {
                {tr("動", "Move", "动", "動", "동작"), movingCells >= config::kMotionCells, kGold},
                {tr("赤", "Red", "红", "紅", "빨강"), seenColor.red >= config::kColorShare, rgb(255, 90, 80)},
                {tr("青", "Blue", "蓝", "藍", "파랑"), seenColor.blue >= config::kColorShare, rgb(90, 150, 255)}};
            for (int i = 0; i < 3; ++i) {
                g->fillRoundRect(v.x + kW + 2, v.y + 4 + i * 34, 34, 30, 5, kChips[i].on ? kChips[i].color : kGray);
                if (english()) g->setFont(&fonts::DejaVu9);
                else g->setFont(kFontUi);
                g->setTextColor(kChips[i].on ? kInk : kText);
                g->setTextDatum(textdatum_t::middle_center);
                g->drawString(kChips[i].name, v.x + kW + 19, v.y + 19 + i * 34);
                g->setTextDatum(textdatum_t::top_left);
            }
            break;
        }
        case Part::Tilt: {
            hal::Accel a = hal::accel();
            constexpr int kR = 42;
            int x = v.x + 56, bx = x - int(std::max(-1.1f, std::min(1.1f, a.x)) * kR),
                by = cy + int(std::max(-1.1f, std::min(1.1f, a.y)) * kR);
            g->drawCircle(x, cy, kR, kGray);
            g->drawWideLine(x, cy, bx, by, 1, kText);
            g->fillCircle(bx, by, 8, kGold);
            float len = std::max(0.3f, sqrtf(a.x * a.x + a.y * a.y + a.z * a.z));
            int deg = int(lroundf(acosf(std::max(-1.0f, std::min(1.0f, a.y / len))) * 180 / float(M_PI)));
            g->setFont(kFontUi);
            g->setTextColor(kText);
            g->drawString(tr("傾き", "Tilt", "倾斜", "傾斜", "기울기"), v.x + 118, cy - 26);
            snprintf(text, sizeof(text), tr("%d度", "%d deg", "%d度", "%d度", "%d도"), deg);
            g->drawString(text, v.x + 118, cy + 2);
            break;
        }
        case Part::Turn: {
            if (trackYaw(hal::accel()) && fabsf(yaw) < 5) yaw = 0;
            constexpr int kR = 42;
            int x = v.x + 56, deg = int(lroundf(yaw));
            float rad = yaw * float(M_PI) / 180;
            g->drawCircle(x, cy, kR, kGray);
            for (int i = 0; i < 4; ++i) g->fillCircle(x + int(kR * sinf(i * float(M_PI) / 2)), cy - int(kR * cosf(i * float(M_PI) / 2)), 3, kGray);
            g->drawWideLine(x, cy, x + kR * sinf(rad), cy - kR * cosf(rad), 3, kGold);
            g->setFont(kFontUi);
            g->setTextColor(kText);
            g->drawString(deg > 0 ? tr("右回り", "Right", "右转", "右轉", "시계 방향") : deg < 0 ? tr("左回り", "Left", "左转", "左轉", "반시계 방향") : tr("正面", "Front", "正面", "正面", "정면"), v.x + 118, cy - 26);
            snprintf(text, sizeof(text), tr("%d度", "%d deg", "%d度", "%d度", "%d도"), abs(deg));
            g->drawString(text, v.x + 118, cy + 2);
            break;
        }
        case Part::Remote: {
            uint32_t n = hal::remoteCount();
            if (n != remoteSeen) remoteAt = hal::now();
            remoteSeen = n;
            bool on = remoteAt && hal::now() - remoteAt < 500;
            for (int i = 0; i < 3; ++i) {
                g->drawCircle(cx, v.y + 40, 14 + i * 9, on ? kRed : kGray);
            }
            g->fillCircle(cx, v.y + 40, 9, on ? kRed : kGray);
            liveText(on ? tr("受け取りました", "Received", "已收到", "已收到", "받았습니다") : tr("待っています", "Waiting...", "等待中", "等待中", "기다리는 중"), v.y + 80, on ? kGreen : kText);
            break;
        }
        case Part::Led:
            for (int i = 0; i < 6; ++i) {
                Rect r = {v.x + 8 + i % 3 * 62, v.y + 6 + i / 3 * 49, 56, 44};
                g->fillRoundRect(r.x, r.y, r.w, r.h, 7, kSwatch[i]);
                g->drawRoundRect(r.x, r.y, r.w, r.h, 7, swatch == kSwatch[i] ? kWhite : kGray);
                if (t.pressed && t.x >= r.x && t.x < r.x + r.w && t.y >= r.y && t.y < r.y + r.h) {
                    swatch = kSwatch[i];
                    hal::led(swatch >> 16, swatch >> 8 & 255, swatch & 255);
                }
            }
            g->setFont(kFontUi);
            g->setTextColor(kText);
            g->setTextDatum(textdatum_t::middle_center);
            g->drawString(tr("消", "Off", "关", "關", "끔"), v.x + 8 + 124 + 28, v.y + 6 + 49 + 23);
            g->setTextDatum(textdatum_t::top_left);
            break;
        case Part::Speaker: {
            constexpr int kW = 24;
            int key = inside ? (t.x - v.x - 2) / kW : -1;
            if (key >= int(std::size(kKeyHz))) key = -1;
            if (key >= 0 && key != keyDown) hal::tone(kKeyHz[key], 260);
            keyDown = key;
            for (int i = 0; i < int(std::size(kKeyHz)); ++i) {
                g->fillRoundRect(v.x + 2 + i * kW, v.y + 4, kW - 2, v.h - 8, 4, i == key ? kGold : kWhite);
            }
            for (int i : {0, 1, 3, 4, 5}) g->fillRect(v.x + 2 + i * kW + 16, v.y + 4, 14, 54, kBlack);
            break;
        }
        case Part::Wifi: break;  // drawWifi
        case Part::Near: {
            if (!partOk) {
                liveText(ui::kNoSensor, cy - 10);
                break;
            }
            int n = hal::nearness();
            if (hal::now() - pageAt > 150) nearBase = std::min(nearBase, n);  // 測り始めの値は使わない
            n = std::max(0, n - nearBase);
            snprintf(text, sizeof(text), tr("近さ %d", "Closeness %d", "接近度 %d", "接近度 %d", "가까움 %d"), n);
            liveText(text, v.y + 20);
            // 近づくほど急に大きくなるので、遠いうちの変化も見えるように伸ばす
            int w = std::min(v.w - 24, int(sqrtf(n / 1500.0f) * (v.w - 24)));
            g->fillRoundRect(v.x + 12, v.y + 58, v.w - 24, 24, 5, kGray);
            if (w > 3) g->fillRoundRect(v.x + 12, v.y + 58, std::max(10, w), 24, 5, n > 40 ? kGreen : kGold);
            break;
        }
        case Part::Magnet: {
            float m[3];
            if (!hal::magnet(m[0], m[1], m[2])) {
                liveText(ui::kNoSensor, cy - 10);
                break;
            }
            constexpr int kR = 46, kSettle = 8;
            const int x = v.x + 56;
            if (int(page) < kSettle) {  // 開いた直後の平均を、もとの値にする
                ++page;
                for (int i = 0; i < 3; ++i) magBase[i] += (m[i] - magBase[i]) / page;
            }
            float d[3];
            for (int i = 0; i < 3; ++i) d[i] = m[i] - magBase[i];
            float all = sqrtf(d[0] * d[0] + d[1] * d[1] + d[2] * d[2]);
            // 上から見た磁気の変化を、点の動きで見せる。円の端が80μT。体ごと1周回すと、跡が輪になる
            float px = d[0] / 80 * kR, py = -d[2] / 80 * kR, far = std::hypot(px, py);
            if (far > kR) {
                px *= kR / far;
                py *= kR / far;
            }
            if (stroke.size() >= 60) stroke.erase(stroke.begin());
            stroke.push_back({x + px, cy + py});
            g->drawCircle(x, cy, kR, kGray);
            for (size_t i = 1; i < stroke.size(); ++i) {
                g->drawLine(int(stroke[i - 1].x), int(stroke[i - 1].y), int(stroke[i].x), int(stroke[i].y), kGold);
            }
            g->fillCircle(int(stroke.back().x), int(stroke.back().y), 7, all > 15 ? kGreen : kGold);
            g->setFont(kFontUi);
            g->setTextColor(kText);
            g->drawString(tr("変化", "Change", "变化", "變化", "변화"), v.x + 118, cy - 26);
            snprintf(text, sizeof(text), "%dμT", int(lroundf(all)));
            g->drawString(text, v.x + 118, cy + 2);
            break;
        }
        case Part::Nfc: {
            if (!partOk) {
                liveText(ui::kNoSensor, cy - 10);
                break;
            }
            hal::Card found = hal::nfcLook();
            if (found != card && found != hal::Card::None) hal::tone(1175, 120);
            card = found;
            bool on = card != hal::Card::None;
            g->fillRoundRect(cx - 40, v.y + 14, 80, 50, 7, on ? kGreen : kGray);
            g->fillRoundRect(cx - 30, v.y + 30, 16, 14, 3, on ? kInk : kBlack);
            for (int i = 0; i < 3; ++i) {  // 電波の印
                g->drawArc(cx + 4, v.y + 38, 8 + i * 8, 6 + i * 8, 315, 45, on ? kInk : kBlack);
            }
            liveText(on ? ui::kCards[int(card)] : ui::kNoCard, v.y + 76, on ? kGreen : kText);
            break;
        }
    }
}

// 白い箱の中に QRコードを描く。done なら、下の文が緑になる
void drawCode(int x, const char* code, int size, const Tr (&label)[2], bool done) {
    constexpr int kBox = 140, kTop = 48;
    g->fillRoundRect(x, kTop, kBox, kBox, 6, kWhite);
    g->qrcode(code, x + (kBox - size) / 2, kTop + (kBox - size) / 2, size, 2);
    g->setFont(kFontUiS);
    g->setTextDatum(textdatum_t::top_center);
    g->setTextColor(kText);
    g->drawString(label[0], x + kBox / 2, kTop + kBox + 6);
    g->setTextColor(kGreen);
    if (done) g->drawString(label[1], x + kBox / 2, kTop + kBox + 27);
    g->setTextDatum(textdatum_t::top_left);
}

void drawWifi() {
    if (!partOk) {
        g->setFont(kFontUi);
        g->setTextColor(kText);
        centered(ui::kNoSensor, 110);
        return;
    }
    const hal::Link link = hal::wifiLink();
    if (int(link) > int(page)) hal::tone(link == hal::Link::Opened ? 1175 : 880, 120);
    page = decltype(page)(int(link));
    drawCode(8, hal::wifiCode(), 29 * 4, ui::kJoin, link != hal::Link::Waiting);
    drawCode(172, hal::wifiUrl(), 25 * 4, ui::kOpen, link == hal::Link::Opened);
}

// センサーの一覧。指で上下に動かし、動かさずに離したら開く
void tickSensorList() {
    constexpr int kView = 240 - kListTop;
    constexpr float kEnd = 4 + kSensorCount * kListPitch - kView;
    const auto t = hal::touch();
    const float dt = std::min<uint32_t>(hal::now() - list.at, 100) / 1000.0f;
    list.at = hal::now();
    int open = -1;
    if (t.pressed && t.y >= kListTop) {
        list.held = true;
        list.moved = fabsf(list.speed) > 40;  // 流れている一覧に触れたら、止めるだけ
        list.speed = 0;
        list.startY = list.lastY = t.y;
    } else if (list.held && t.down) {
        if (abs(t.y - list.startY) > 8) list.moved = true;
        if (list.moved) {
            float move = list.lastY - t.y;
            list.y += move;
            if (dt > 0) list.speed = list.speed * 0.6f + move / dt * 0.4f;
            list.lastY = t.y;
        }
    } else if (list.held) {
        list.held = false;
        float at = list.startY - kListTop - 4 + list.y;
        int row = int(at) / kListPitch;
        if (!list.moved && at >= 0 && row < kSensorCount && at - row * kListPitch < kListRow) open = row;
    } else {
        list.y += list.speed * dt;
        list.speed *= expf(-dt * 4);
        if (fabsf(list.speed) < 8) list.speed = 0;
    }
    if (list.y < 0 || list.y > kEnd) {
        list.y = std::clamp(list.y, 0.0f, kEnd);
        list.speed = 0;
    }
    g->setClipRect(0, kListTop, 320, kView);
    g->setFont(kFontUi);
    g->setTextDatum(textdatum_t::middle_center);
    for (int i = 0; i < kSensorCount; ++i) {
        const int y = kListTop + 4 + i * kListPitch - int(list.y);
        if (y >= 240 || y + kListRow <= kListTop) continue;
        bool on = list.held && !list.moved && list.startY >= y && list.startY < y + kListRow;
        g->fillRoundRect(8, y, 288, kListRow, 8, on ? kGold : kGray);
        g->setTextColor(on ? kInk : kText);
        g->drawString(ui::kSensors[i].name, 152, y + kListRow / 2);
    }
    g->setTextDatum(textdatum_t::top_left);
    constexpr int kBar = kView * kView / int(kEnd + kView);
    g->fillRoundRect(306, kListTop + 2 + int(list.y / kEnd * (kView - 4 - kBar)), 6, kBar, 3, kGold);
    g->clearClipRect();
    if (open >= 0) openSensor(open);
}

void tickManual() {
    if (sensor < 0) {
        tickSensorList();
        return;
    }
    const ui::Sensor& s = ui::kSensors[sensor];
    if (Part(sensor) == Part::Wifi) {
        drawWifi();
    } else {
        drawFigure(10, 52, s);
        drawLive(Part(sensor));
    }
    g->setFont(kFontUi);
    g->setTextColor(kText);
    centered(s.name, 14);
    g->setFont(kFontUiS);
    drawWrapped(s.text, 10, 166, 308, 23, 1000);
    drawBack();
    drawBack(kNextButton, ui::kNext);
    bool back = hit(kBackButton);
    if (!back && !hit(kNextButton)) return;
    openSensor(back ? -1 : (sensor + 1) % kSensorCount);
}

// ---- ヒント2。操作中のガイドの切り替え ----
void tickGuideSwitch() {
    constexpr Rect kRow = {12, 54, 296, 46};
    g->fillRoundRect(kRow.x, kRow.y, kRow.w, kRow.h, 8, rgb(38, 40, 48));
    g->setFont(kFontUi);
    g->setTextColor(kText);
    g->drawString(ui::kGuide, 24, 67);
    constexpr int kX = 236, kY = 64, kH = 26;
    g->fillRoundRect(kX, kY, 60, kH, kH / 2, guide ? kGreen : kGray);
    g->fillCircle(guide ? kX + 47 : kX + 13, kY + kH / 2, 10, kWhite);
    g->setFont(kFontUiS);
    g->setTextColor(guide ? kGreen : kLightGray);
    g->drawString(guide ? ui::kOn : ui::kOff, 192, 69);
    g->setTextColor(kText);
    drawWrapped(ui::kGuideHelp, 20, 118, 296, 23, 1000);
    if (!pressed(kRow)) return;
    guide = !guide;
    hal::log("guide %d", guide);
    saveProgress();
}

// ---- ヒント3。解答動画のQRコード ----
void drawAnswer() {
    constexpr int kBox = 182, kSize = 150;
    g->fillRect(10, 50, kBox, kBox, kWhite);  // 読み取るには、まわりに白い余白が要る
    g->qrcode(config::kAnswerUrl, 10 + (kBox - kSize) / 2, 50 + (kBox - kSize) / 2, kSize, 2);
    int y = 56;
    for (const char* s : ui::kAnswer) {
        g->setFont(y == 56 ? kFontUi : kFontUiS);
        g->setTextColor(y == 56 ? kGold : kText);
        g->drawString(s, 202, y);
        y += y == 56 ? 32 : 22;
    }
    if (config::kAnswerReady) return;
    g->setFont(kFontUiS);
    g->setTextColor(rgb(255, 130, 110));
    y += 10;
    for (const char* s : ui::kAnswerSoon) {
        g->drawString(s, 202, y);
        y += 22;
    }
}

void tickHint() {
    g->fillScreen(kUiBg);
    const bool open = sensor >= 0;  // センサーを開いている間は、「戻る」で一覧に帰る
    if (hintTab == 0) tickManual();
    else if (hintTab == 1) tickGuideSwitch();
    else drawAnswer();
    if (open || sensor >= 0) return;
    drawBack();
    if (backTo(Scene::Settings)) return;
    tabs(ui::kHintTabs, 3, hintTab);
}

// 手がかりが現れる演出の背景を描き、絵を出し始めてからの時間（まだなら負）を返す
int drawReveal(bool rays) {
    uint32_t t = hal::now() - revealAt;
    constexpr int kX = 160, kY = 120;
    auto gold = [](float v) { return rgb(int(230 * v), int(180 * v), int(80 * v)); };

    // 音は少しずつ高くなり、絵が浮かぶところで和音になる
    struct Note { uint32_t at; int hz, ms; };
    constexpr Note kNotes[] = {{kGatherAt, 392, 260},       {kGatherAt + 450, 494, 260}, {kGatherAt + 900, 587, 260},
                               {kBurstAt, 784, 700}, {kBurstAt, 988, 700},        {kBurstAt + 120, 1175, 700}};
    while (revealNote < int(std::size(kNotes)) && t >= kNotes[revealNote].at) {
        hal::tone(kNotes[revealNote].hz, kNotes[revealNote].ms);
        ++revealNote;
    }
    // LED も一緒に明るくなり、絵が浮かんだら静かに消える
    float glow = t < kGatherAt ? 0 : t < kBurstAt ? float(t - kGatherAt) / (kBurstAt - kGatherAt) : std::max(0.0f, 1 - (t - kBurstAt) / 1600.0f);
    int step = int(glow * 16);
    if (step != revealGlow) {
        revealGlow = step;
        hal::led(step * 255 / 16, step * 170 / 16, step * 60 / 16);
    }

    if (t < kGatherAt) {
        drawFace(std::max(0.0f, 1 - t / 600.0f));
        return -1;
    }
    g->fillScreen(TFT_BLACK);
    if (t < kBurstAt) {
        float p = float(t - kGatherAt) / (kBurstAt - kGatherAt);
        for (int i = 0; i < 48; ++i) {
            // 粒ごとに出発を遅らせ、渦を巻きながら中心へ吸い込まれるようにする
            float q = p * 1.7f - (i * 7 % 48) / 48.0f * 0.7f;
            if (q <= 0 || q >= 1) continue;
            float r = 190 * (1 - q * q), a = i * i * 0.37f + q * 1.8f;
            g->fillCircle(kX + int(cosf(a) * r), kY + int(sinf(a) * r), 1 + i % 3, gold(0.35f + 0.65f * q));
        }
        for (int i = 3; i > 0; --i) g->fillCircle(kX, kY, int(p * (4 + i * 6)), gold(i == 1 ? 1 : 0.6f / i));
        return -1;
    }
    int shown = t - kBurstAt;
    float grow = std::min(1.0f, shown / 260.0f), settle = std::min(1.0f, std::max(0.0f, (shown - 150) / 700.0f));
    if (rays) {
        // 絵の後ろでゆっくり回る光の筋
        for (int i = 0; i < 12; ++i) {
            float a = i * float(M_PI) / 6 + shown / 2600.0f, r = 210 * grow;
            g->fillTriangle(kX, kY, kX + int(cosf(a - 0.11f) * r), kY + int(sinf(a - 0.11f) * r),
                            kX + int(cosf(a + 0.11f) * r), kY + int(sinf(a + 0.11f) * r), gold(0.55f - 0.33f * settle));
        }
    }
    if (settle < 1) g->fillCircle(kX, kY, int((rays ? 86 : 200) * grow), gold(1 - settle));  // はじけた光
    return shown;
}

// 演出の間も「戻る」を出しておく。押したら、または演出の後に画面へ触れたら、書斎へ帰る
void leaveReveal(uint32_t shownAt) {
    drawBack();
    uint32_t t = hal::now() - revealAt;
    if (t >= kGatherAt && backTo(room)) return;  // 直前の画面で押した分の二度押しでは帰らない
    if (hal::touch().pressed && t > shownAt) go(room);
}

// 手に入れた絵
void tickClue() {
    int index = config::kAnswer[clueIndex];
    // 「二番目」「The second」
    std::string nth = english() ? std::string("The ") + ui::kNthEn[clueIndex]
                    : korean() ? std::string(ui::kNthKo[clueIndex]) + " 번째"
                    : chinese() ? std::string("第") + std::string(ui::kNumeral[clueIndex]) + han("个", "個")
                                : std::string(ui::kNumeral[clueIndex]) + "番目";
    if (talking) {  // 寝言。操作画面と同じ顔のまま、下に文字を出す
        drawFace(0);
        drawBack();
        g->setFont(kFontUi);
        g->setTextColor(kText);
        uint32_t t = elapsed();
        centered(tr("むにゃ……", "Mmm...", "嗯……唔……", "嗯……唔……", "음냐......"), 174);
        if (t > 900) {
            std::string s = nth + tr("は……", " is...", "是……", "是……", "는......");
            if (t > 1900) s += spaced() ? std::string(" ") + yoko(ui::kIconEn, ui::kIconKo)[index] + "..." : std::string(chinese() ? han(ui::kIconZh, ui::kIconTw)[index] : kIcons[index].name) + "……";
            centered(s.c_str(), 204);
        }
        // 話し終えてから画面に触れるか、「戻る」を押すと、ほかの手がかりと同じように絵が浮かぶ
        if (hit(kBackButton) || (hal::touch().pressed && t > 2300)) {
            talking = false;
            revealAt = hal::now() - 600;  // もう目を閉じているので、閉じた顔から始める
        }
        return;
    } else {
        int shown = drawReveal(true);
        if (shown > 150) {
            // 少し行き過ぎてから落ち着く
            float p = std::min(1.0f, (shown - 150) / 450.0f) - 1;
            int size = std::max(8, int(104 * (1 + 2.7f * p * p * p + 1.7f * p * p)));
            g->fillCircle(160, 120, 80, TFT_BLACK);
            g->drawCircle(160, 120, 80, kGold);
            drawIcon(index, 160 - size / 2, 120 - size / 2, size, kGold, TFT_BLACK);
        }
        if (shown > 700) {
            g->setFont(kFontUi);
            g->setTextColor(kText);
            std::string name = nth + tr("の絵", " picture", "图案", "圖案", " 그림");
            int w = std::max<int>(120, g->textWidth(name.c_str()) + 20);
            g->fillRoundRect(160 - w / 2, 206, w, 30, 8, TFT_BLACK);
            centered(name.c_str(), 210);
        }
    }
    leaveReveal(kShownAt);
}

void tickChart() {
    int shown = drawReveal(false);
    if (shown > 850) {  // 光が消えたら、0 から順に現れる
        g->setFont(kFontUi);
        g->setTextColor(kText);
        centered(ui::kChart, 24);
        drawChart(11, 78, 62, 74, 40, kGold, TFT_BLACK, (shown - 850) / 90);
    }
    leaveReveal(kShownAt + 800);
}

// ---------------------------------------------------------------- ダイヤル
void tickDials() {
    constexpr int kX = 36, kPitch = 62, kY = 105;  // 左端のダイヤルの中心
    constexpr int kW = 40, kH = 42, kArrow = 11;    // ダイヤルの大きさと、矢印の幅の半分
    g->fillScreen(kBlack);  // StackChan の画面に現れたダイヤル。数字は顔と同じ白と黒で描く
    bool wrong = wrongAt && hal::now() - wrongAt < 2200;
    if (wrong) {
        g->setFont(kFontUiS);
        g->setTextColor(kWhite);
        g->setTextDatum(textdatum_t::top_center);
        g->drawString(ui::kWrong, 178, 16);
        g->setTextDatum(textdatum_t::top_left);
    }
    drawBack();
    int shake = wrongAt && hal::now() - wrongAt < 400 ? ((hal::now() / 40) % 2 ? 4 : -4) : 0;
    for (int i = 0; i < 5; ++i) {
        int x = kX + i * kPitch + shake;
        g->fillTriangle(x - kArrow, kY - 34, x + kArrow, kY - 34, x, kY - 47, kLightGray);
        g->fillTriangle(x - kArrow, kY + 34, x + kArrow, kY + 34, x, kY + 47, kLightGray);
        g->fillRoundRect(x - kW / 2, kY - kH / 2, kW, kH, 4, kWhite);
        g->setFont(&fonts::DejaVu40);
        g->setTextColor(kBlack);
        g->setTextDatum(textdatum_t::middle_center);
        g->drawNumber(dial[i], x, kY + 2);
        g->setTextDatum(textdatum_t::top_left);
    }
    bool hint = wrong && wrongCount >= 3;
    if (hint) {
        g->setFont(kFontUiS);
        g->setTextColor(kWhite);
        centered(ui::kWrongHint, 208);
    } else {
        g->fillRoundRect(100, 196, 120, 36, 8, kGold);
        g->setFont(kFontUi);
        g->setTextColor(kInk);
        centered(tr("決　定", "Enter", "确　定", "確　定", "확 인"), 204);
    }

    auto t = hal::touch();
    if (backTo(room)) return;
    if (!hint && notebookButton({8, 198, 70, 32})) return;
    if (!t.pressed || wrong) return;
    // 隣を回してしまわないよう、矢印の周りだけで受け付ける。数字と、ボタンの間に触れても回らない
    int col = std::max(0, std::min(4, (t.x - kX + kPitch / 2) / kPitch));
    int dy = abs(t.y - kY);
    if (abs(t.x - kX - col * kPitch) <= 23 && dy >= 24 && dy <= 58) {
        dial[col] = (dial[col] + (t.y < kY ? 1 : 9)) % 10;
        hal::tone(420, 20);
    } else if (t.y >= 192 && t.x >= 96 && t.x < 224) {
        if (memcmp(dial, config::kAnswer, 5) == 0) {
            hal::tone(1047, 500);
            go(Scene::Photo);
        } else {
            ++wrongCount;
            wrongAt = hal::now();
            hal::tone(140, 400);
        }
    }
}

// ---- 効果音の並び。鳴らし終わるのを待たずに進む ----
struct Note {
    uint16_t hz, ms;  // hz=0 は休み
};
const Note* tune;
int tuneLeft;
uint32_t tuneAt;
template <size_t N>
void play(const Note (&notes)[N]) {
    tune = notes;
    tuneLeft = N;
    tuneAt = hal::now();
}
void tickTune() {
    if (!tuneLeft || int32_t(hal::now() - tuneAt) < 0) return;
    if (tune->hz) hal::tone(tune->hz, tune->ms);
    tuneAt = hal::now() + tune->ms;
    ++tune;
    --tuneLeft;
}

// ---- ダイヤルの後。StackChan の画面に、写真と、遺産の在り処が映る ----
// 地名は書かない。道の先に印だけがある
void drawMap(uint32_t t) {
    drawPicture(hal::Picture::Map);
    uint32_t road = kPaper;
    constexpr int kWay[][2] = {{42, 190}, {86, 176}, {112, 138}, {150, 122}, {168, 88}, {206, 72}, {230, 60}};
    int shown = t / 14, at = 0;
    for (size_t i = 1; i < std::size(kWay); ++i) {
        int dx = kWay[i][0] - kWay[i - 1][0], dy = kWay[i][1] - kWay[i - 1][1], n = int(hypotf(dx, dy));
        for (int k = 0; k < n; ++k, ++at) {
            if (at < shown && at % 10 < 6) g->fillCircle(kWay[i - 1][0] + dx * k / n, kWay[i - 1][1] + dy * k / n, 1, road);
        }
    }
    g->fillRect(32, 186, 18, 12, kPaper);  // 館
    g->fillTriangle(29, 186, 53, 186, 41, 176, kPaper);
    if (shown > at && (t / 400) % 2) {
        for (int i = -1; i <= 1; ++i) {
            g->drawLine(222 + i, 50, 238 + i, 66, kRed);
            g->drawLine(238 + i, 50, 222 + i, 66, kRed);
        }
    }
    g->drawFastVLine(290, 150, 26, kText);
    g->fillTriangle(286, 156, 294, 156, 290, 144, kText);
}

void tickPhoto() {
    uint32_t t = hal::now() - pageAt;
    g->fillScreen(TFT_BLACK);
    if (page == 0) {
        drawPicture(hal::Picture::Photo);
        // 画像を読み込むように、上から少しずつ映る
        int shown = t * 160 / 1600;
        if (shown < 160) {
            g->fillRect(0, 8 + shown, 320, 232 - shown, TFT_BLACK);
            g->drawFastHLine(93, 8 + shown, 134, rgb(120, 200, 160));
        }
        g->setFont(kFontM);
        g->setTextColor(kText);
        int chars = t > 2000 ? int(t - 2000) / charMs(90) : 0, y = 166;
        for (const char* s : story::kPhoto) {
            drawWrapped(s, 160 - g->textWidth(s) / 2, y, 320, 28, chars);
            chars = std::max(0, chars - countChars(s));
            y += 28;
        }
    } else {
        drawMap(t);
        g->setFont(kFontM);
        g->setTextColor(kText);
        centered(story::kMapTitle, 212);
    }
    bool ready = t > (page == 0 ? 4500u : 4000u);
    if (ready) drawNext();
    if (!ready || !hal::touch().pressed) return;
    hal::tone(700, 25);
    if (page++ == 0) pageAt = hal::now();
    else go(Scene::Truth);
}

// ---- 偽の紗世との戦い ----
// 「こうげき」を kBattleHits 回選ぶと倒せる。「スタックチャンに たのむ」と「にげる」では、何も変わらない。
// とどめ以外は、選ぶたびに攻撃を受ける。HP は1より下がらないので、負けることはない
enum class Step { Enter, Appear, Menu, Attack, Spell, Run, Damage, Won };
Step step;
const char* battleText;
uint32_t stepAt;
int hits, hp;
int command;              // 指している項目
uint32_t commandAt;       // 項目に触れた時刻。0 なら、まだ選んでいない
Synth synth;              // 戦いの曲
constexpr int kMaxHp = 30;
constexpr int kMenuY = 138, kMenuRow = 30;

void say(Step next, const char* text) {
    step = next;
    battleText = text;
    stepAt = hal::now();
}
bool said() { return int(hal::now() - stepAt) >= countChars(battleText) * charMs(40); }

void window(int x, int y, int w, int h) {
    g->fillRoundRect(x, y, w, h, 5, TFT_WHITE);
    g->fillRoundRect(x + 3, y + 3, w - 6, h - 6, 3, TFT_BLACK);
}

// gone=倒れて消えていく割合(0-1)
void drawEnemy(int x, int y, int dot, float gone) {
    for (int r = 0; r < kEnemyH; ++r) {
        if (r < int(gone * kEnemyH)) continue;
        for (int c = 0; c < kEnemyW; ++c) {
            uint32_t color;
            switch (kEnemy[r][c]) {
                case 'H': color = rgb(104, 68, 200); break;
                case 'S': color = rgb(252, 188, 148); break;
                case 'E': color = rgb(248, 56, 40); break;
                case 'R': color = rgb(200, 24, 60); break;
                case 'D': color = rgb(184, 20, 52); break;
                case 'd': color = rgb(112, 0, 32); break;
                case 'K': color = rgb(236, 238, 240); break;
                case 'G': color = rgb(228, 160, 24); break;
                default: continue;
            }
            g->fillRect(x + c * dot, y + r * dot, dot, dot, color);
        }
    }
}

void act() {
    static constexpr Note kSlash[] = {{880, 50}, {440, 50}, {220, 120}};
    static constexpr Note kChant[] = {{392, 110}, {415, 110}, {392, 110}, {415, 110}, {311, 260}, {0, 120}, {196, 200}};
    static constexpr Note kSteps[] = {{330, 60}, {0, 40}, {330, 60}, {0, 40}, {330, 60}, {0, 120}, {165, 200}};
    static constexpr Note kWin[] = {{196, 120}, {0, 60}, {523, 120}, {523, 120}, {523, 120}, {659, 240},
                                    {587, 120}, {659, 120}, {784, 420}};
    if (command == 0) ++hits;
    hal::log("battle command=%d hits=%d hp=%d", command, hits, hp);
    if (command == 1) {
        hal::led(60, 0, 90);
        play(kChant);
        say(Step::Spell, story::kSpell);
    } else if (command == 2) {
        play(kSteps);
        say(Step::Run, story::kRun);
    } else if (hits < config::kBattleHits) {
        play(kSlash);
        say(Step::Attack, story::kAttack);
    } else {
        play(kWin);
        say(Step::Won, story::kWon);
    }
}

void openMenu() {
    commandAt = 0;
    say(Step::Menu, "");
}

// 戦いの曲
void tickMusic() {
    if (step == Step::Won && synth.playing()) {  // とどめの一撃と同時に止める
        synth = Synth();
        hal::streamStop();
    }
    if (config::kBgmLevel <= 0 || step == Step::Enter || step == Step::Won) return;
    if (!synth.playing()) synth.start(hal::kStreamRate);
    bool last = hits == config::kBattleHits - 1;
    synth.volume(config::kBgmLevel * (tuneLeft ? 0.7f : 1));        // 効果音の間は少し下げる
    synth.speed((last ? 1.08f : 1) * (hp <= 12 ? 1.1f : 1));  // 追い詰められるほど速く
    synth.transpose(last ? 2 : 0);
    while (int16_t* buf = hal::streamBuffer()) {
        synth.render(buf, hal::kStreamLen);
        hal::streamPush();
    }
}

void tickMenu() {
    uint32_t now = hal::now();
    window(8, kMenuY, 304, 98);
    for (int i = 0; i < 3; ++i) {
        int y = kMenuY + 4 + i * kMenuRow;
        g->setTextColor(TFT_WHITE);
        g->drawString(story::kCommands[i], 48, y + 7);
        if (i == command && (commandAt || (now / 300) % 2)) g->fillTriangle(28, y + 8, 28, y + 22, 38, y + 15, TFT_WHITE);
    }
    auto t = hal::touch();
    if (!commandAt && t.pressed && t.y >= kMenuY && now - stepAt > 250) {
        command = std::max(0, std::min(2, (t.y - kMenuY - 4) / kMenuRow));
        commandAt = now;
        hal::tone(1047, 40);
    }
    if (commandAt && now - commandAt > 300) act();
}

void tickBattle() {
    uint32_t now = hal::now(), t = now - stepAt;
    tickTune();
    tickMusic();
    g->fillScreen(TFT_BLACK);
    if (step == Step::Enter) {  // 白い帯が閉じていく
        for (int y = 0; y < 240; y += 16) {
            int w = std::min<int>(320, t * 320 / 700);
            g->fillRect((y / 16) % 2 ? 320 - w : 0, y, w, 16, (t / 80) % 2 ? rgb(255, 255, 255) : rgb(120, 120, 128));
        }
        if (t > 1000) say(Step::Appear, story::kAppear);
        return;
    }
    if (step == Step::Spell && t < 700) g->fillScreen((t / 90) % 2 ? rgb(72, 16, 112) : rgb(24, 0, 48));
    int shake = step == Step::Damage && t < 500 ? ((t / 50) % 2 ? 5 : -5) : 0;
    // 敵。攻撃が当たった直後は点滅する
    bool blink = (step == Step::Attack || step == Step::Won) && t < 420 && (now / 60) % 2;
    float gone = step == Step::Won ? std::max(0.0f, std::min(1.0f, (float(t) - 500) / 1100)) : 0;
    if (!blink) drawEnemy(156 + shake, 32, 4, gone);

    g->setFont(kFontBattle);
    window(8 + shake, 8, 116, 62);
    g->setTextColor(hp > 10 ? rgb(255, 255, 255) : rgb(252, 116, 96));
    g->drawString(story::kHero, 22 + shake, 18);
    g->setCursor(22 + shake, 42);
    g->printf("HP   %2d", hp);
    if (step == Step::Menu) {
        tickMenu();
        return;
    }
    window(8, 154, 304, 80);
    g->setTextColor(TFT_WHITE);
    drawWrapped(battleText, 18, 164, 288, 22, t / charMs(40));
    if (!said()) return;
    if ((now / 300) % 2) g->fillTriangle(290, 218, 302, 218, 296, 225, TFT_WHITE);
    if (!hal::touch().pressed) return;
    switch (step) {
        case Step::Appear:
        case Step::Damage:
            openMenu();
            break;
        case Step::Attack:
        case Step::Spell:
        case Step::Run: {
            static constexpr Note kHurt[] = {{220, 90}, {175, 90}, {139, 200}};
            hal::led(0, 0, 0);
            hp = std::max(1, hp - 9);
            play(kHurt);
            say(Step::Damage, hp > 1 ? story::kDamage : story::kEndure);
            break;
        }
        case Step::Won:
            if (t > 2500) go(Scene::Ending);
            break;
        default:
            break;
    }
}

// ---- 結び ----
void drawFinale() {
    drawPicture(hal::Picture::Fog);
    drawFog(76, 110);
    uint32_t t = elapsed();
    if (t < 3500) return;
    g->setFont(kFontL);
    g->setTextColor(kText);
    centered(story::kFin, 34);
}

// 「完」の後の案内。別の物語があることを伝えて、ボタンでタイトルに戻る
constexpr Rect kToMenuButton = {50, 200, 220, 32};
void tickAfterword() {
    drawPicture(hal::Picture::Mansion);
    shade(0, 240);
    shade(0, 240);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    int y = 26;
    for (const char* s : story::kAfterword) y += drawWrapped(s, 16, y, 296, 20, 1000) * 20 + 14;
    drawButton(kToMenuButton, story::kToMenu, kFontUiS);
    if (elapsed() > 500 && pressed(kToMenuButton)) go(Scene::Title);
}

void startBattle() {
    static constexpr Note kEncounter[] = {{880, 80}, {659, 80}, {880, 80}, {659, 80}, {784, 80}, {587, 80}, {698, 80}, {523, 240}};
    hits = command = 0;
    hp = kMaxHp;
    synth = Synth();
    play(kEncounter);
    say(Step::Enter, "");
}


// 言語のボタンを、y から3つと2つの2段に並べる。showNow なら今の言語だけを金色にする。選んだら true
bool chooseLanguage(int y, int h, bool showNow) {
    // 並び順は Lang と同じ。どの言語のときも、その言語の書体で書く
    constexpr const char* kNames[kLangs] = {"日本語", "English", "简体中文", "繁體中文", "한국어"};
    constexpr const lgfx::IFont* kFonts[kLangs] = {kFontUiS.ja, kFontUiS.ja, kFontUiS.zh, kFontUiS.tw, kFontUiS.ko};
    constexpr struct { int x, row; } kPlaces[kLangs] = {{20, 0}, {116, 0}, {68, 1}, {164, 1}, {212, 0}};
    int chosen = -1;
    for (int i = 0; i < kLangs; ++i) {
        const Rect r = {kPlaces[i].x, y + kPlaces[i].row * (h + 8), 88, h};
        if (!showNow || int(lang) == i) drawButton(r, kNames[i], kFonts[i]);
        else drawBack(r, kNames[i], kFonts[i]);
        if (pressed(r)) chosen = i;
    }
    if (chosen < 0) return false;
    lang = Lang(chosen);
    hal::saveLanguage(chosen);
    return true;
}

// 言語を選ぶ画面。初めて電源を入れたときは、タイトルより先に出る
void tickLanguage() {
    drawPicture(hal::Picture::Mansion);
    shade(0, 240);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    centered(ui::kLanguage, 82);
    if (chooseLanguage(114, 46, false)) go(Scene::Title);
}

// ---- 設定。タイトルの歯車か、書斎の右上のボタンで開く ----
constexpr int kVolumeTop = int(std::size(config::kVolumes)) - 1;
int volume;  // 音量の目盛り。0 は消音
void setVolume(int level) {
    volume = level;
    hal::setVolume(config::kVolumes[level]);
}

void chooseVolume() {
    constexpr Rect kDown = {116, 144, 44, 34}, kUp = {256, 144, 44, 34};
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    g->setTextDatum(textdatum_t::middle_left);
    g->drawString(ui::kVolume, 24, kDown.y + kDown.h / 2);
    g->setTextDatum(textdatum_t::top_left);
    drawBack(kDown, "-");
    drawBack(kUp, "+");
    for (int i = 0; i < kVolumeTop; ++i) {  // 右ほど高い目盛り
        int h = 8 + i * 5, x = 172 + i * 16;
        if (i < volume) g->fillRect(x, 175 - h, 11, h, kGold);
        else g->drawRect(x, 175 - h, 11, h, kGold);
    }
    int to = std::clamp(volume + int(pressed(kUp)) - int(pressed(kDown)), 0, kVolumeTop);
    if (to == volume) return;
    setVolume(to);
    hal::tone(880, 150);  // 変えた大きさを聞かせる
    hal::saveVolume(to);
}

void tickSettings() {
    constexpr Rect kHints = {20, 192, 120, 38}, kToTitle = {152, 192, 148, 38};
    const bool playing = settingsFrom != Scene::Title;  // 下の2つは、書斎に入ってから使える
    g->fillScreen(kUiBg);
    g->setFont(kFontUi);
    g->setTextColor(kText);
    centered(ui::kSettings, 14);
    chooseLanguage(50, 36, true);
    chooseVolume();
    if (playing) {
        drawButton(kHints, ui::kHint);
        drawBack(kToTitle, ui::kToTitle);
    }
    drawBack();
    if (backTo(settingsFrom)) return;
    if (playing && pressed(kHints)) go(Scene::Hint);
    else if (playing && pressed(kToTitle)) go(Scene::Title);  // 進み具合は保存してあるので、続きから遊べる
}

#include "extra_play.h"

// 進行役用: 右上を3秒押し続けると次の場面へ。
// 本体を手に持つ場面では、支える指が触れて誤作動するので受け付けない。
// 指を置いたまま次の場面へ移っても数え始めないよう、押した瞬間から数える
bool skipRequested() {
    auto t = hal::touch();
    bool held = cur == Scene::Maze || cur == Scene::Operate || taleHeld();
    if (held || !t.down || !inSkipCorner(t)) {
        skipSince = 0;
        return false;
    }
    if (t.pressed) skipSince = hal::now();
    if (!skipSince || hal::now() - skipSince < 3000) return false;
    skipSince = 0;
    return true;
}

// 電源を入れて最初に操作する画面。言語をまだ選んでいなければ、選ぶ画面
Scene firstScene() { return hal::loadLanguage() < 0 ? Scene::Language : Scene::Title; }

// ---- 起動時の動画 ----
// 前のコマから変わった点だけが並んでいる（形式は tools/make_opening.py）。画面に直接描き足していく

const uint8_t* openingAt;  // 次に読むところ
int openingShown;          // 描き終えたコマの数
int openingFade;           // 暗くした回数
bool chimed;               // 起動音を鳴らした

uint32_t openingNumber() {
    uint32_t n = 0;
    for (int shift = 0;; shift += 7) {
        uint8_t b = *openingAt++;
        n |= uint32_t(b & 127) << shift;
        if (b < 128) return n;
    }
}

void drawOpeningFrame() {
    uint32_t size = openingAt[0] | openingAt[1] << 8 | openingAt[2] << 16 | uint32_t(openingAt[3]) << 24;
    openingAt += 4;
    const uint8_t* end = openingAt + size;
    auto* to = reinterpret_cast<uint16_t*>(row(0));
    while (openingAt < end) {
        to += openingNumber();
        uint32_t n = openingNumber();
        for (uint32_t i = 0; i < n; ++i) {
            int v = (i % 2 ? *openingAt++ & 15 : *openingAt >> 4) * 17;
            *to++ = __builtin_bswap16(uint16_t((v >> 3) << 11 | (v >> 2) << 5 | v >> 3));  // 上位バイトが先
        }
        if (n % 2) ++openingAt;
    }
}

void tickOpening() {
    constexpr uint32_t kChimeAt = 2600;  // 起動音を鳴らし始める時刻。冠の先に点が付くのに合わせる
    constexpr uint32_t kHold = 2000, kFadeStep = 70;  // 描き終えた絵を見せる長さと、暗くしていく間隔
    constexpr int kFadeSteps = 5;
    size_t size = 0;
    const uint8_t* data = hal::openingVideo(size);
    if (size < 4 || hal::touch().pressed) {  // 触れると飛ばせる
        go(firstScene());
        return;
    }
    const int frames = data[0] | data[1] << 8, fps = data[2] | data[3] << 8;
    if (!page) {
        page = 1;
        openingAt = data + 4;
        openingShown = openingFade = 0;
        chimed = false;
        g->fillScreen(TFT_WHITE);
    }
    // 描くのが遅れたら、たまったコマをまとめて描き足して追いつく
    const int due = std::min<int>(frames, elapsed() * fps / 1000 + 1);
    while (openingShown < due) drawOpeningFrame(), ++openingShown;
    if (!chimed && elapsed() >= kChimeAt) {
        chimed = true;
        hal::chimePlay();
    }
    const uint32_t shownAll = frames * 1000 / fps + kHold;
    if (elapsed() < shownAll) return;
    const int dark = (elapsed() - shownAll) / kFadeStep;
    if (dark > kFadeSteps) {
        go(firstScene());
        return;
    }
    while (openingFade < dark) shade(0, 240), ++openingFade;
}

void skip() {
    hal::log("skip");
    switch (cur) {
        case Scene::Finale: go(Scene::Afterword); break;
        case Scene::Afterword:
        case Scene::Language: go(Scene::Title); break;
        case Scene::Boot:
        case Scene::Wave:
        case Scene::Clap:
        case Scene::White:
        case Scene::Stroke: finishAuth(); break;
        case Scene::Clue:
        case Scene::Chart: go(room); break;
        case Scene::Notebook: go(notebookFrom); break;
        case Scene::Hint:
        case Scene::Settings: go(settingsFrom); break;
        case Scene::Study:
        case Scene::Desk:
        case Scene::Shelf:
        case Scene::Operate: {
            // まだ手に入れていない絵か対応表を1つ渡す。そろっていればダイヤルへ
            int i = int(std::find(solved, solved + 5, false) - solved);
            if (i < 5) award(i);
            else if (!chartFound) awardChart();
            else go(Scene::Dials);
            break;
        }
        case Scene::Tape: songHeard = kSongLines; [[fallthrough]];
        case Scene::Note:
        case Scene::Tarot:
        case Scene::Safe:
        case Scene::Letter:
        case Scene::Glasses:
        case Scene::Book: go(room); break;
        case Scene::Toy:
        case Scene::Maze:
            hasKey = true;
            go(Scene::Key);
            break;
        case Scene::Sayo:
        case Scene::Key: go(room); break;
        case Scene::Drawer:
            drawerOpen = true;
            go(Scene::Letter);
            break;
        case Scene::Memo: go(memoRead ? room : Scene::Plea); break;
        case Scene::Intercom: finishIntercom(); break;
        case Scene::Missed:
        case Scene::Extras: go(Scene::Title); break;
        case Scene::Title: go(Scene::Office); break;
        case Scene::Cat: seen |= kCatSeen; go(Scene::Study); break;
        case Scene::Office: go(Scene::Phone); break;
        case Scene::Phone: go(Scene::Prologue); break;
        case Scene::Opening: go(firstScene()); break;
        case Scene::Tale: skipTale(); break;
        default: go(Scene(int(cur) + 1)); break;
    }
}

}  // namespace

void begin(LGFX_Sprite* canvas) {
    g = canvas;
    cur = Scene::Title;
    menuPage = 0;
    homeCheck = neckTurned = homing = false;
    extraBits = hal::loadExtra();
    const int level = hal::loadVolume();
    setVolume(level < 0 ? config::kVolumeDefault : std::min(level, kVolumeTop));
    const int chosen = hal::loadLanguage();
    lang = chosen >= 0 && chosen < kLangs ? Lang(chosen) : Lang::Ja;
    go(firstScene());
}

void playOpening() { go(Scene::Opening); }

void tick() {
    if (skipRequested()) {
        skip();
        return;
    }
    tickHome();
    bool tapped = hal::touch().pressed;
    switch (cur) {
        case Scene::Title: {
            if (hal::ambientOk() && !mansion::striking) titleLight = std::max(titleLight, hal::ambient());
            const bool blink = (hal::now() / 600) % 2, extras = extrasOpen();
            mansion::drawFlat();
            mansion::letter(int(lang) << 3 | hasSave << 2 | extras << 1 | (blink && !hasSave), [&] {
                drawGear();
                if (extras) drawBack(kExtrasButton, extra::kMenu);
                g->setFont(kFontL);
                g->setTextColor(kText);
                centered(story::kTitle, hasSave ? 158 : 176);
                if (hasSave) {
                    drawButton(kContinueButton, ui::kContinue);
                    drawBack(kNewButton, ui::kNewGame);
                } else if (blink) {
                    g->setFont(kFontS);
                    g->setTextColor(kGold);
                    centered(tr("画面に触れて始める", "Touch the screen to begin", "触摸屏幕开始", "觸碰螢幕開始", "화면을 터치해 시작"), 216);
                }
            });
            mansion::draw();
            if (gearTouched()) break;
            if (extras && pressed(kExtrasButton)) go(Scene::Extras);
            else if (hasSave) {
                if (hit(kContinueButton)) resume();
                else if (hit(kNewButton)) go(Scene::Office);
            } else if (tapped) go(Scene::Office);
            break;
        }
        case Scene::Opening: tickOpening(); break;
        case Scene::Language: tickLanguage(); break;
        case Scene::Extras: tickExtras(); break;
        case Scene::Tale: tickTale(); break;
        case Scene::Settings: tickSettings(); break;
        case Scene::Cat: cat::tick(); break;
        case Scene::Office: phone::tickOffice(); break;
        case Scene::Phone: phone::tick(); break;
        case Scene::Missed: phone::tickMissed(); break;
        case Scene::Prologue:
            if (dialog(story::kPrologue, std::size(story::kPrologue))) go(Scene::Gate);
            break;
        case Scene::Gate: {
            drawIntercomPanel(false);
            auto t = hal::touch();
            if (t.pressed && hypotf(t.x - kBellX, t.y - kBellY) < 44) go(Scene::Calling);
            break;
        }
        case Scene::Calling: {
            drawIntercomPanel(true);
            static int step;
            if (page == 0) {
                step = 0;
                page = 1;
            }
            if (step == 0) { hal::tone(659, 450); ++step; }
            if (step == 1 && elapsed() > 480) { hal::tone(523, 700); ++step; }
            if (elapsed() > 2200) go(Scene::Intercom);
            break;
        }
        case Scene::Intercom:
            tickIntercom();
            break;
        case Scene::Answer: {
            const Page& p = camOk ? (micOk ? story::kBothOk : story::kCamOnly) : (micOk ? story::kMicOnly : story::kNone);
            if (dialog(&p, 1)) go(Scene::Request);
            break;
        }
        case Scene::Request:
            // 会話中の部屋の明るさを基準にする
            if (hal::ambientOk()) brightRef = std::max(brightRef, hal::ambient());
            if (dialog(story::kRequest, std::size(story::kRequest))) {
                hal::log("bright=%d", brightRef);
                go(Scene::Memo);
            }
            break;
        case Scene::Memo:
            drawPaper(6, 228);
            drawMemo();
            if (elapsed() > 500) drawNext();
            if (tapped && elapsed() > 500) go(memoRead ? room : Scene::Plea);
            break;
        case Scene::Plea:
            memoRead = true;
            if (dialog(&story::kPlea, 1)) go(Scene::StudyIntro);
            break;
        case Scene::Wave:
            tickWave();
            break;
        case Scene::Clap:
            tickClap();
            break;
        case Scene::White:
            tickWhite();
            break;
        case Scene::Stroke:
            tickStroke();
            break;
        case Scene::StudyIntro:
            if (dialog(story::kStudy, std::size(story::kStudy))) go(room);
            break;
        case Scene::Study:
        case Scene::Desk:
        case Scene::Shelf: tickRoom(); break;
        case Scene::Sayo: tickSayo(); break;
        case Scene::Tape: tickTape(); break;
        case Scene::Note: tickNote(); break;
        case Scene::Tarot: tickTarot(); break;
        case Scene::Safe: tickSafe(); break;
        case Scene::Glasses: tickGlasses(); break;
        case Scene::Book: tickBook(); break;
        case Scene::Chart: tickChart(); break;
        case Scene::Notebook: tickNotebook(); break;
        case Scene::Hint: tickHint(); break;
        case Scene::Toy: tickToy(); break;
        case Scene::Maze: tickMaze(); break;
        case Scene::Boot: tickBoot(); break;
        case Scene::Key: tickKey(); break;
        case Scene::Drawer: tickDrawer(); break;
        case Scene::Letter: tickLetter(); break;
        case Scene::Operate: tickOperate(); break;
        case Scene::Clue:
            tickClue();
            break;
        case Scene::Dials:
            tickDials();
            break;
        case Scene::Ending:
            if (dialog(story::kEnding, std::size(story::kEnding))) go(Scene::Finale);
            break;
        case Scene::Photo: tickPhoto(); break;
        case Scene::Truth:
            if (dialog(story::kTruth, std::size(story::kTruth))) go(Scene::Battle);
            break;
        case Scene::Battle: tickBattle(); break;
        case Scene::Finale:
            drawFinale();
            // 余韻を残してから、案内へ。触れなくても進む
            if (elapsed() > (tapped ? 8000u : 15000u)) go(Scene::Afterword);
            break;
        case Scene::Afterword: tickAfterword(); break;
    }
    if (!holdFrame) hal::push(*g);
    holdFrame = false;
}

Scene scene() { return cur; }
int errand() { return phone::errand; }
bool cameraWorks() { return camOk; }
bool micWorks() { return micOk; }
bool hasClue(int index) { return solved[index]; }
bool hasChart() { return chartFound; }
bool guiding() { return guide; }
bool introducing() { return introText != nullptr; }
bool choosingPlace() { return placesOpen; }
bool asking() { return cur == Scene::Sayo && !sayoLine; }
void ball(float& x, float& y) {
    x = ballX / kCell;
    y = ballY / kCell;
}
const char* mazeRow(int row) { return kMaze[row]; }
bool clueOpen() { return notePages != nullptr; }
int talePart() { return int(at); }
int taleTrial() { return trialIndex; }
int wrappedLines(const char* text, int width) { return drawWrapped(text, 0, -9999, width, 0, 100000); }

}  // namespace game
