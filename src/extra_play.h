// AI が書いた8つの物語を遊ぶ部分。文は src/extra.h と src/extra_dark.h。後の4つの仕掛けは src/dark_play.h。
// 画面を描く道具などを共用するので、game.cpp の無名の名前空間の中から読み込む。

using extra::Play;
using extra::Tale;
using extra::Trial;
namespace post = extra::post;
namespace midnight = extra::midnight;
namespace station = extra::station;
namespace table = extra::table;

enum class At { Talk, Shelf, Trial, Solved, Change, Card, Choice, Record };  // 物語のどこにいるか
enum class Then { Advance, Trial, Change, Card, Choice, Record };  // 会話が終わったら進む先
At at;
Then then;
int taleIndex, trialIndex;
int asking = -1;            // 続きからか、はじめからかを聞いている物語
int menuPage;               // 選ぶ画面の、何枚目を出しているか
const Tale& tale() { return extra::kTales[taleIndex]; }
const Trial& trial() { return tale().trials[trialIndex]; }
bool trialDone(int i) { return extraBits >> (taleShift(taleIndex) + i) & 1; }

const Page* talkPages;
int talks;
uint32_t atSince;           // 今のところに来た時刻

// ---- 仕掛けの共通の値 ----
bool byTouch;               // 画面で操作する
int hintsSeen;
int hintNext;               // ヒントを2つとも見た後に、次に見せるもの
const Page* notePages;      // 仕掛けの上に重ねて読んでいる、手がかりかヒント。なければ nullptr
int notes;
Page hintPage;
uint32_t senseAt, tickedAt; // センサーを使い始めた時刻 / 最後に調べた時刻
float gauge;                // 解けるまでの進み具合 0-1
int stage;                  // 仕掛けの中の段階
uint32_t stageAt;
uint32_t ledColor;

void taleLed(uint32_t c) {
    c &= 0xF0F0F0;  // 細かい変化のたびに送らない
    if (c == ledColor) return;
    ledColor = c;
    hal::led(c >> 16, c >> 8 & 255, c & 255);
}
uint32_t dim(uint32_t c, float k) {
    k = std::max(0.0f, std::min(1.0f, k));
    return rgb(int((c >> 16) * k), int((c >> 8 & 255) * k), int((c & 255) * k));
}
float toward(float v, float to, float step) { return v < to ? std::min(to, v + step) : std::max(to, v - step); }
float wrap180(float deg) { return deg - 360 * floorf((deg + 180) / 360); }

// ---------------------------------------------------------------- 絵の加工
// 画面全体の赤・緑・青に、32分のいくつかを掛ける
void tint(int r, int gr, int b) {
    auto* c = reinterpret_cast<uint16_t*>(row(0));
    for (int i = 0; i < 320 * 240; ++i) {
        uint32_t v = __builtin_bswap16(c[i]);
        c[i] = __builtin_bswap16((v >> 11) * r / 32 << 11 | (v >> 5 & 63) * gr / 32 << 5 | (v & 31) * b / 32);
    }
}

// 2枚の絵を混ぜて敷く。k は後の絵の割合（0-1）
void drawMixed(hal::Picture from, hal::Picture to, float k) {
    int a = std::max(0, std::min(32, int(k * 32 + 0.5f)));
    drawPicture(a == 32 ? to : from);
    if (a == 0 || a == 32) return;
    const auto* s = reinterpret_cast<const uint16_t*>(openPicture(to));
    if (!s) return;
    auto* c = reinterpret_cast<uint16_t*>(row(0));
    constexpr uint32_t kMask = 0x07E0F81F;  // 緑を上の16ビットに移して、3色を一度に計算する
    for (int i = 0; i < 320 * 240; ++i) {
        uint32_t p = __builtin_bswap16(c[i]), q = __builtin_bswap16(s[i]);
        p = (p | p << 16) & kMask;
        q = (q | q << 16) & kMask;
        p = ((p * (32 - a) + q * a) >> 5) & kMask;
        c[i] = __builtin_bswap16(uint16_t(p | p >> 16));
    }
}

// まわりに溶ける光を足す
void addLight(int cx, int cy, int radius, uint32_t color, float strength) {
    if (strength <= 0 || radius <= 0) return;
    float r = (color >> 19) * strength, gr = (color >> 10 & 63) * strength, b = (color >> 3 & 31) * strength;
    for (int y = std::max(0, cy - radius); y < std::min(240, cy + radius); ++y) {
        auto* c = reinterpret_cast<uint16_t*>(row(y));
        for (int x = std::max(0, cx - radius); x < std::min(320, cx + radius); ++x) {
            float k = 1 - float((x - cx) * (x - cx) + (y - cy) * (y - cy)) / (radius * radius);
            if (k <= 0) continue;
            k *= k;
            int v = __builtin_bswap16(c[x]);
            c[x] = __builtin_bswap16(std::min(31, (v >> 11) + int(r * k)) << 11 | std::min(63, (v >> 5 & 63) + int(gr * k)) << 5 |
                                     std::min(31, (v & 31) + int(b * k)));
        }
    }
}
void drawSpark(int x, int y, float k, uint32_t color = rgb(255, 240, 200)) {
    if (k <= 0) return;
    addLight(x, y, int(16 * k) + 2, color, 0.8f * k);
    g->fillCircle(x, y, std::max(1, int(3 * k)), dim(color, 0.5f + k / 2));
}

// 町の大時計の数字
constexpr int kClockX = 160, kClockY = 70;
void drawClock(const char* text) {
    g->setFont(&fonts::DejaVu18);
    int w = g->textWidth(text) + 12;
    g->fillRoundRect(kClockX - w / 2, kClockY - 12, w, 24, 5, rgb(18, 26, 44));
    g->setTextColor(rgb(255, 214, 140));
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString(text, kClockX, kClockY + 1);
    g->setTextDatum(textdatum_t::top_left);
}

// ---------------------------------------------------------------- センサー
struct {
    bool on;
    float noise;
    uint32_t loudAt;        // 最後に、大きな音がした時刻
    uint32_t windAt;        // 最後に、大きな音が続いていた時刻
} ear;
struct {
    int base;               // 何も近づけていないときの値
    float v;                // 近さ 0（遠い）- 1（触れている）
    float past[8];          // 少し前の近さ。50ミリ秒ごと
    uint32_t pastAt;
} hand;

struct {
    bool nfc, camera;       // 使えているか
} sense;
struct Spot { int x, y; };

// 雨の駅の絵の中の位置
constexpr int kGateLampX = 160, kGateLampY = 64;                           // 改札の、カードを感じる所
constexpr int kLampX[3] = {91, 160, 229}, kLampY = 85, kLampR = 19;        // 信号機の3つのランプ
constexpr int kPuddleX = 159, kPuddleY = 207;                              // 雨だれが落ちる水たまり
constexpr int kAlarmX[2] = {138, 182}, kAlarmY = 91;                         // 踏切の2つの明かり
constexpr Spot kMarkAt[] = {{244, 102}, {76, 182}, {64, 102}, {236, 182}};   // 地図の、改札、信号機、カエル、踏切
struct MarkArt { int x, y, size; };
constexpr MarkArt kMarkArt[] = {{110, 34, 100}, {66, 0, 188}, {124, 96, 72}, {112, 18, 96}};  // それぞれの絵の、切り取る所

// 雨の駅の仕掛けの状態
struct {
    uint32_t at, wrongAt;
    int run[3];             // その色が、続けて何回見えたか
    bool away[3];           // この色を待ち始めてから、一度は見えていないときがあったか
    bool dark;
    uint16_t view[60 * 80]; // カメラに映っているもの
} eye;
struct {
    bool on, armed;
    int32_t offset;
    float noise;
    uint8_t head;
    uint32_t at[8];         // 拍手の時刻
    int n;
    uint32_t ringAt;        // 最後に、波紋を出した時刻
    int shown;              // お手本の、何拍目まで進んだか
} clapper;
constexpr int kMarks = 4, kMarkR = 24;
struct {
    LGFX_Sprite* art;       // しるしの絵。前の場面の絵から切り取る
    std::vector<Spot> line;
    int reached;
    bool dragging;
    uint32_t wrongAt, soundAt;
} rail;
void openMarks() {
    if (!rail.art) {
        rail.art = new LGFX_Sprite;
        rail.art->setColorDepth(16);
        rail.art->setPsram(true);
        rail.art->createSprite(kMarks * kMarkR * 2, kMarkR * 2);
    }
    auto* to = static_cast<uint16_t*>(rail.art->getBuffer());
    for (int i = 0; i < kMarks && to; ++i) {
        const auto* from = reinterpret_cast<const uint16_t*>(openPicture(station::kTrials[i].before[0].picture));
        if (!from) continue;
        const MarkArt& m = kMarkArt[i];
        for (int y = 0; y < kMarkR * 2; ++y)
            for (int x = 0; x < kMarkR * 2; ++x)
                to[y * kMarks * kMarkR * 2 + i * kMarkR * 2 + x] = from[(m.y + y * m.size / (kMarkR * 2)) * 320 + m.x + x * m.size / (kMarkR * 2)];
    }
}

// 朝の食卓の仕掛けの状態
struct {
    uint32_t midFor;        // 真ん中に触れ続けている時間
    bool crushed, both;
    int pull[2], from, side; // 画面で操作するとき。左右のはしを引いた長さ / 触れ始めた所 / つかんでいるはし
    bool held;
} sail;
struct {
    bool on, topped;
    float low, high, water;  // 動いている所の、いちばん低かった行と高かった行 / 絵の中の水の高さ 0-3
    uint32_t at, last, topAt, splashAt, looked;
    int fromY;
} tide;
struct {
    bool known, wrong;
    float base, roll;
} bow;
struct {
    bool close, spoiled;     // 手が近くにある / 触れたか長すぎたので、数えない
    uint32_t closeAt, lastAt, shutAt;
    float open;              // 戸の開き具合 0-1
} knock;

bool usesCamera(Play p);    // dark_play.h
bool usesNear(Play p);
void resetDark();
void closeSense() {
    hal::micEnd();
    hal::nearEnd();
    if (sense.nfc) hal::nfcEnd();
    if (sense.camera) hal::cameraEnd();
    sense = {};
    ear.on = clapper.on = false;
    taleLed(0);
}
void openSense() {
    closeSense();
    senseAt = tickedAt = hal::now();
    ear = {};
    hand = {};
    hand.base = 2047;
    Play p = trial().play;
    if (!byTouch && (p == Play::Glow || p == Play::Boat || p == Play::Knock || usesNear(p))) hal::nearBegin();
    yawAt = yawStillAt = hal::now();
    if (p == Play::Frogs) {  // 手がかりを読み直した後は、お手本から
        stage = 0;
        stageAt = senseAt;
        memset(&clapper, 0, sizeof(clapper));
        clapper.shown = -1;
    }
    if (p == Play::Line) {
        openMarks();
        rail.line.clear();
        rail.reached = 0;
        rail.dragging = false;
        rail.wrongAt = 0;
    }
    if (p == Play::Signal || p == Play::Tide) memset(&eye, 0, sizeof(eye));
    if (taleIndex >= 4) {
        resetDark();
        if (p != Play::Breath) {  // 手がかりを読み直した後は、初めから。息の揺れだけは、数えた分を残す
            stage = 0;
            gauge = 0;
        }
    }
    if (p == Play::Tide) tide = {};
    if (p == Play::Sail) sail = {};
    if (p == Play::Bow) bow = {};
    if (p == Play::Knock) {  // 手がかりを読み直した後は、数え直す
        knock = {};
        stage = 0;
    }
    if (byTouch) return;
    if (p == Play::Gate) sense.nfc = hal::nfcBegin();
    if (p == Play::Crossing) remoteSeen = hal::remoteCount();
    if ((p == Play::Signal || p == Play::Tide || usesCamera(p)) && (sense.camera = hal::cameraBegin())) {
        hal::cameraAutoColor(true);
        camFrames = 0;
    }
}

// 仕掛けの途中のボタン。マイクを使っている間は音が出ないので、先に止める
bool tapped(const Rect& r) {
    if (!hit(r)) return false;
    closeSense();
    hal::tone(700, 25);
    return true;
}

// 画面で操作するとき、絵に触れているか。上のボタンは除く
bool onPicture() { return byTouch && hal::touch().down && hal::touch().y > 46; }

void listen(int minRms = config::kBreathMinRms) {
    uint32_t now = hal::now();
    if (byTouch) {
        if (onPicture()) ear.windAt = now;
        if (onPicture() && hal::touch().pressed) ear.loudAt = now;
        return;
    }
    if (!ear.on) {  // 直前の音が鳴り終わってから聞き始める
        if (now - senseAt < 300) return;
        ear.on = hal::micBegin();
        ear.noise = -1;
        senseAt = now;
        return;
    }
    hal::MicChunk c;
    int all = 0, loud = 0;
    while (hal::micPoll(c)) {
        if (c.index < 15) continue;  // 動き始めは雑音が入る
        if (ear.noise < 0) ear.noise = std::min<float>(c.rms, minRms / 2);
        ++all;
        if (c.rms >= std::max<float>(minRms, ear.noise * config::kBreathOverNoise)) {
            ++loud;
            ear.noise += (c.rms - ear.noise) * 0.002f;  // うるさい部屋には、少しずつ慣れる
        } else {
            ear.noise += (c.rms - ear.noise) * (c.rms < ear.noise ? 0.2f : 0.02f);
        }
    }
    if (loud) ear.loudAt = now;
    if (all && loud * 10 >= all * 4) ear.windAt = now;
}

void feelHand(float touched, float follow = 0.4f) {
    uint32_t now = hal::now();
    float to = touched;
    if (!byTouch) {
        int n = hal::nearness();
        if (now - senseAt > 200) hand.base = std::min(hand.base, n);  // 測り始めの値は使わない
        to = std::min(1.0f, sqrtf(std::max(0, n - hand.base) / 1500.0f));
    }
    hand.v += (to - hand.v) * follow;
    if (now - hand.pastAt < 50) return;
    hand.pastAt = now;
    std::copy(hand.past + 1, std::end(hand.past), hand.past);
    *(std::end(hand.past) - 1) = hand.v;
}

// ---------------------------------------------------------------- 仕掛け。解けたら true
// 凧。息を吹いている間だけ上がる
void drawKite(int x, int y, float lean) {
    auto turn = [&](float px, float py, int& ox, int& oy) {
        ox = x + int(px * cosf(lean) - py * sinf(lean));
        oy = y + int(px * sinf(lean) + py * cosf(lean));
    };
    int p[4][2];
    constexpr float kShape[4][2] = {{0, -30}, {22, -6}, {0, 32}, {-22, -6}};
    for (int i = 0; i < 4; ++i) turn(kShape[i][0], kShape[i][1], p[i][0], p[i][1]);
    int px = p[2][0], py = p[2][1];
    for (int i = 1; i <= 16; ++i) {  // しっぽ
        int nx = p[2][0] + int(sinf(hal::now() / 260.0f + i * 0.5f) * i * 0.6f) - int(lean * i * 3), ny = p[2][1] + i * 3;
        g->drawWideLine(px, py, nx, ny, 1, rgb(250, 236, 200));
        if (i % 5 == 0) g->fillCircle(nx, ny, 3, kRed);
        px = nx;
        py = ny;
    }
    g->fillTriangle(p[0][0], p[0][1], p[1][0], p[1][1], x, y, rgb(232, 84, 64));
    g->fillTriangle(p[1][0], p[1][1], p[2][0], p[2][1], x, y, rgb(250, 206, 110));
    g->fillTriangle(p[2][0], p[2][1], p[3][0], p[3][1], x, y, rgb(232, 84, 64));
    g->fillTriangle(p[3][0], p[3][1], p[0][0], p[0][1], x, y, rgb(250, 206, 110));
    g->drawWideLine(p[0][0], p[0][1], p[2][0], p[2][1], 1, kInk);
    g->drawWideLine(p[3][0], p[3][1], p[1][0], p[1][1], 1, kInk);
}
bool playKite(uint32_t dt) {
    uint32_t now = hal::now();
    listen();
    bool wind = ear.windAt && now - ear.windAt < 280;
    gauge = toward(gauge, wind ? 1 : 0, dt / (wind ? 3500.0f : 9000.0f));
    drawPicture(trial().before[1].picture);
    if (wind) {
        for (int i = 0; i < 9; ++i) {
            int x = (now / 3 + i * 83) % 400 - 60, y = 60 + i * 47 % 150;
            g->drawWideLine(x, y, x + 34, y - 7, 1, rgb(220, 236, 240));
        }
    }
    float s = now / 700.0f;
    drawKite(160 + int(sinf(s) * (6 + 22 * gauge)), 190 - int(108 * gauge), wind ? 0.25f * sinf(s * 1.7f) : 0.7f * (1 - gauge));
    taleLed(wind ? rgb(60, 130, 170) : 0);
    return gauge >= 1;
}

// 光の生きもの。急に近づくか、触れると隠れる
bool playGlow(uint32_t dt) {
    constexpr int kX = 160, kY = 150;
    uint32_t now = hal::now();
    auto t = hal::touch();
    float away = std::hypot(float(t.x - kX), float(t.y - kY));
    feelHand(onPicture() ? std::max(0.0f, 1 - std::max(0.0f, away - 16) / 150) : 0);
    bool sudden = hand.v - hand.past[3] > config::kGlowSudden, touched = hand.v > config::kNearTouch;
    if (!stage && (sudden || touched) && now - senseAt > 600) {
        hal::log("glow hides v=%d/100 sudden=%d", int(hand.v * 100), sudden);
        stage = 1;
        stageAt = now;
        gauge *= 0.3f;
    }
    // 手を引くと戻ってくる。引かなくても、そのうち様子を見に来る
    if (stage && now - stageAt > (hand.v < config::kNearFelt ? 2200 : 9000) && !touched) stage = 0;
    bool close = !stage && hand.v > config::kNearFelt;
    if (!stage) gauge = toward(gauge, close ? 1 : 0, dt / (close ? 4000.0f : 8000.0f));
    drawPicture(trial().before[1].picture);
    if (stage) {  // 散って、草の陰に隠れる
        float k = std::min(1.0f, (now - stageAt) / 700.0f);
        for (int i = 0; i < 8; ++i) drawSpark(kX + int(cosf(i * 0.8f) * 120 * k), kY - 40 + int(sinf(i * 0.8f) * 60 * k), 0.8f * (1 - k), rgb(180, 255, 210));
        taleLed(0);
        return false;
    }
    float s = now / 900.0f, far = 1 - gauge;
    int x = kX + int(sinf(s) * (10 + 84 * far)), y = kY - int(76 * far) + int(cosf(s * 1.6f) * 6);
    float beat = 0.8f + 0.2f * sinf(now / 300.0f);
    addLight(x, y, int(24 + 44 * gauge), rgb(150, 255, 190), (0.5f + 0.4f * gauge) * beat);
    g->fillCircle(x, y, 5 + int(6 * gauge), rgb(236, 255, 236));
    for (int i = 0; i < 5; ++i) drawSpark(x + int(cosf(s * 2 + i * 1.26f) * (18 + 14 * gauge)), y + int(sinf(s * 2 + i * 1.26f) * (12 + 8 * gauge)), 0.4f, rgb(180, 255, 210));
    taleLed(dim(rgb(90, 220, 140), gauge * beat));
    return gauge >= 1;
}

// くじら。左右にゆっくり傾けるほど、まぶたが下りる
float asleep;               // 絵の中での眠り具合。gauge をなめらかに追う
bool playWhale(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    hal::Accel a = hal::accel();
    float roll = byTouch ? (onPicture() ? (t.x - 160) / 4.0f : 0) : atan2f(a.x, std::max(0.2f, a.y)) * 180 / float(M_PI);
    int side = roll > config::kSwayDeg ? 1 : roll < -config::kSwayDeg ? -1 : 0;
    if (side && side != stage) {
        bool first = stage == 0, fast = !first && now - stageAt < config::kSwayFastMs;
        hal::log("sway %d after %d", side, int(now - stageAt));
        stage = side;
        stageAt = now;
        gauge = fast ? std::max(0.0f, gauge - 0.34f) : gauge + 1.0f / config::kSways;
        hal::tone(fast ? 520 : side > 0 ? 262 : 330, fast ? 40 : 260);
    }
    asleep = toward(asleep, std::min(1.0f, gauge), dt / 1200.0f);
    drawMixed(hal::Picture::Whale, hal::Picture::WhaleSleep, asleep);
    // 上のボタンに隠れないよう、絵を下へずらす。空いた所には、下のほうの暗い空を写す
    memmove(row(36), row(0), 204 * kRowBytes);
    memcpy(row(0), row(170), 36 * kRowBytes);
    // ゆりかごの弧と、いまの傾き
    for (int i = -12; i <= 12; ++i) g->fillCircle(160 + i * 9, 204 - i * i * 24 / 144, 1, rgb(150, 160, 210));
    float p = std::max(-1.0f, std::min(1.0f, roll / 40));
    drawSpark(160 + int(p * 108), 204 - int(p * p * 24), 0.8f, rgb(255, 224, 160));
    taleLed(dim(rgb(60, 70, 190), 0.3f + 0.3f * sinf(now / 900.0f)));
    return gauge >= 0.99f && asleep >= 0.99f;
}

// 羅針盤の針。星のほうを向くか、磁石を近づけると応える
void drawCompass(int x, int y, int r, float deg, float sure) {
    g->fillCircle(x, y, r + 3, rgb(150, 112, 56));
    g->fillCircle(x, y, r, rgb(20, 26, 44));
    g->fillTriangle(x, y - r + 1, x - 5, y - r - 9, x + 5, y - r - 9, kGold);  // 五号の正面
    float a = deg * float(M_PI) / 180, s = sinf(a), c = cosf(a);
    int nx = x + int(s * (r - 5)), ny = y - int(c * (r - 5)), bx = x - int(s * (r - 9)), by = y + int(c * (r - 9));
    int wx = int(c * 5), wy = int(s * 5);
    g->fillTriangle(x - wx, y - wy, x + wx, y + wy, nx, ny, sure > 0.5f ? rgb(255, 190, 90) : rgb(230, 76, 60));
    g->fillTriangle(x - wx, y - wy, x + wx, y + wy, bx, by, rgb(190, 196, 206));
    g->fillCircle(x, y, 3, kGold);
}
void drawNeckNote() {  // 体ごと回す仕掛けで、首だけを回さないように
    g->setFont(kFontUiS);
    int w = g->textWidth(ui::kWarnTitle) + 16;
    g->fillRoundRect(160 - w / 2, 216, w, 23, 5, kUiBg);
    g->setTextColor(rgb(250, 204, 20));
    centered(ui::kWarnTitle, 220);
}
bool followTurn() {  // 向きを yaw に足す。止まっていれば true
    static int lastX = -1;  // -1 は、触れていない
    auto t = hal::touch();
    if (!byTouch) return trackYaw(hal::accel());
    bool held = onPicture();
    if (held && lastX >= 0) yaw += (t.x - lastX) * 1.2f;
    lastX = held ? t.x : -1;
    return !held;
}
bool playStar(uint32_t dt) {
    uint32_t now = hal::now();
    bool still = followTurn();
    float m[3] = {}, pull = 0;
    if (!byTouch && hal::magnet(m[0], m[1], m[2])) {
        if (stage < 8) {
            ++stage;
            for (int i = 0; i < 3; ++i) magBase[i] = stage == 1 ? m[i] : magBase[i] + (m[i] - magBase[i]) / stage;
        }
        for (int i = 0; i < 3; ++i) pull += (m[i] - magBase[i]) * (m[i] - magBase[i]);
        pull = sqrtf(pull);
    }
    // 体を回したり傾けたりしても磁気の値は変わるので、まっすぐ置いたままのときだけ、磁石とみなす
    bool magnet = pull > config::kMagnetPull && fabsf(wrap180(yaw)) < 25 && hal::accel().y > 0.85f;
    float rel = wrap180(config::kStarDeg - yaw);
    bool faced = fabsf(rel) < 15;
    bool good = magnet || (faced && still);
    gauge = toward(gauge, good ? 1 : 0, dt / (good ? 1300.0f : 700.0f));
    float lit = std::max(gauge, std::max(0.0f, 1 - fabsf(rel) / 120) * 0.6f);
    drawPicture(trial().before[1].picture);
    int k = 16 + int(16 * lit);
    tint(k, k, k);
    addLight(160, 74, 30 + int(80 * lit), rgb(255, 210, 140), 0.75f * lit);
    float shown = magnet ? sinf(now / 40.0f) * 40 * (1 - gauge) : rel + sinf(now / 170.0f) * 3;
    drawCompass(160, 180, 32, shown, gauge);
    if (!byTouch) drawNeckNote();
    taleLed(dim(rgb(255, 190, 110), lit * lit));
    return gauge >= 1;
}

// 冷たい紙。頭を手のひらで覆っている間、字が浮かぶ
bool playWarm(uint32_t dt) {
    uint8_t h = byTouch ? (onPicture() ? 7 : 0) : hal::head();
    int covered = (h & 1) + (h >> 1 & 1) + (h >> 2 & 1);
    gauge = toward(gauge, covered >= 2 ? 1 : 0, dt / (covered == 3 ? 5000.0f : covered == 2 ? 8000.0f : 12000.0f));
    drawPaper(44, 176);
    g->setFont(kFontM);
    int y = 84;
    for (int i = 0; i < 3; ++i) {  // 1行ずつ、紙の色から墨の色へ
        float k = std::max(0.0f, std::min(1.0f, gauge * 3.4f - i));
        if (k > 0) {
            auto part = [k](int shift) { return int((kPaper >> shift & 255) * (1 - k) + (kInk >> shift & 255) * k); };
            g->setTextColor(rgb(part(16), part(8), part(0)));
            centered(post::kHidden[i], y);
        }
        y += 34;
    }
    if (covered) addLight(160, 128, 60 + covered * 30, rgb(120, 60, 10), 0.12f * covered);
    taleLed(dim(rgb(255, 120, 30), covered ? 0.25f + 0.25f * covered : gauge * 0.2f));
    return gauge >= 1;
}

// 五号への返事。声が途切れるまで待つ。録音はしない
bool playReply(uint32_t dt) {
    constexpr Rect kNod = {90, 196, 140, 34};
    uint32_t now = hal::now();
    listen();
    // 物音ではなく、少し続いた声だけを受け取る
    gauge = toward(gauge, ear.windAt && now - ear.windAt < 250 ? 1 : 0, dt / 350.0f);
    if (!stage && (gauge >= 1 || hal::head())) {
        stage = 1;
        stageAt = now;
    }
    if (stage && (ear.loudAt && now - ear.loudAt < 200 || hal::head())) stageAt = now;  // まだ続いている
    drawPicture(hal::Picture::PostInside);
    shade(0, 240);
    float beat = 0.5f + 0.5f * sinf(now / (stage ? 160.0f : 600.0f));
    addLight(160, 104, 50 + int(30 * beat), rgb(255, 200, 110), stage ? 0.9f : 0.5f);
    g->fillRoundRect(104, 70, 112, 78, 12, rgb(200, 204, 208));
    g->fillRoundRect(109, 75, 102, 68, 8, kBlack);
    for (int x : {130, 190}) g->fillEllipse(x, 102, 6, stage ? 3 : 6, TFT_WHITE);  // 五号の顔
    g->fillRect(142, 124, 38, 3, TFT_WHITE);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    bool helped = !stage && now - atSince > config::kReplyButtonMs;
    if (!stage) centered(post::kReplyNow, 168);
    if (helped) drawButton(kNod, post::kNod);
    taleLed(dim(rgb(255, 180, 90), 0.2f + 0.6f * beat * (stage ? 1 : 0.4f)));
    if (helped && tapped(kNod)) return true;
    return stage && now - stageAt > 1300;
}

// 昼の空。手で影を作ると星が現れ、光が戻ると朝になる
bool playEclipse(uint32_t dt) {
    constexpr int kSunX = 212, kSunY = 82;
    constexpr int kStars[5][2] = {{84, 74}, {110, 110}, {138, 64}, {166, 104}, {206, 126}};
    uint32_t now = hal::now();
    auto t = hal::touch();
    float lux = hal::ambient();
    static float bright;
    if (now - atSince < 60) bright = 0;
    if (stage == 0) bright = std::max(bright * (1 - dt / 20000.0f), lux);  // 明るいときの値。ゆっくり忘れる
    float k = byTouch ? (onPicture() && hypotf(t.x - kSunX, t.y - kSunY) < 46 ? 0 : 1) : bright > 0 ? lux / bright : 1;
    if (stage == 0) {
        bool dark = k < config::kShadeRatio && now - atSince >= 700;
        gauge = toward(gauge, dark ? 1 : 0, dt / (dark ? 2000.0f : 900.0f));
        if (gauge >= 1) {
            stage = 1;
            hal::log("eclipse lux=%d/%d", int(lux), int(bright));
        }
    } else if (stage == 1 && k > config::kLightAgain) {
        stage = 2;
        hal::tone(523, 260);
    } else if (stage == 2) {
        gauge = toward(gauge, 0, dt / 1600.0f);
    }
    const float n = gauge, dusk = 1 - fabsf(2 * n - 1);  // 夜の深さ、夕焼けの濃さ
    drawPicture(trial().before[0].picture);
    tint(int(32 - 24 * n), int(32 - 23 * n - 5 * dusk), int(32 - 12 * n - 12 * dusk));
    addLight(kSunX, kSunY, 60, rgb(255, 220, 130), 0.35f * (1 - n));
    g->fillSmoothCircle(kSunX, kSunY, 20, rgb(255, 232, 170));
    if (n > 0.02f) g->fillSmoothCircle(kSunX + int(42 * (1 - n)), kSunY, 21, rgb(26, 28, 52));  // 日食の影
    for (int i = 0; i < 5; ++i) drawSpark(kStars[i][0], kStars[i][1], std::max(0.0f, std::min(1.0f, n * 6 - i)));
    taleLed(stage == 2 ? dim(rgb(255, 150, 60), 1 - n) : dim(rgb(40, 70, 220), n));
    return stage == 2 && gauge <= 0;
}
bool darkRoom() { return (trial().play == Play::Eclipse || trial().play == Play::Out) && !stage && hal::now() - atSince > 700 && hal::ambient() < config::kEclipseMinLux && gauge <= 0; }

// 雨が一粒、星が三つ、雨が一粒
void drawDrop(uint32_t since) {
    uint32_t t = hal::now() - since;
    constexpr int kFall = 320, kWater = 186;
    if (t < kFall) {
        int y = 40 + int(t) * (kWater - 40) / kFall;
        g->fillCircle(160, y, 5, rgb(190, 226, 255));
        g->fillTriangle(155, y - 2, 165, y - 2, 160, y - 14, rgb(190, 226, 255));
        return;
    }
    for (int i = 0; i < 3; ++i) {
        int r = (int(t) - kFall) / 12 - i * 16;
        if (r > 0 && r < 110) g->drawEllipse(160, kWater, r, r / 4, dim(rgb(190, 226, 255), 1 - r / 110.0f));
    }
}
bool playRain(uint32_t) {
    constexpr int kStars[3][2] = {{104, 84}, {160, 66}, {216, 84}};
    static uint32_t deafUntil;     // やり直した直後の、同じ音の続きを数えない
    static uint32_t dropAt;
    uint32_t now = hal::now(), before = ear.loudAt;
    if (stage < 3) listen();
    bool sound = ear.loudAt != before;
    if (now - atSince < 100) deafUntil = dropAt = 0;
    if (int32_t(now - deafUntil) < 0) sound = false;
    int stars = stage == 1 ? std::min(3, int(std::max<int32_t>(0, int32_t(now - stageAt)) / 1000)) : stage >= 2 ? 3 : 0;
    if (stage == 0 && sound) {
        stage = 1;
        dropAt = now;
        stageAt = now + 500;       // 音の響きが消えてから数え始める
    } else if (stage == 1 && sound && now - dropAt > 700) {
        stage = 0;                 // 星がそろう前に鳴らした
        deafUntil = now + 700;
        hal::log("rain again stars=%d", stars);
    } else if (stage == 1 && stars == 3) {
        stage = 2;
    } else if (stage == 2 && sound) {
        stage = 3;
        dropAt = stageAt = now;
        closeSense();
    }
    gauge = stars / 3.0f;
    drawPicture(trial().before[0].picture);
    for (int i = 0; i < stars; ++i) drawSpark(kStars[i][0], kStars[i][1], 1, rgb(255, 236, 170));
    if (dropAt) drawDrop(dropAt);
    taleLed(dropAt && now - dropAt < 400 ? rgb(60, 130, 255) : dim(rgb(255, 210, 90), stars / 3.0f * 0.5f));
    return stage == 3 && now - stageAt > 1500;
}

// 夜行列車。頭の前、後ろ、前の順に触れる。真ん中は空けておく
constexpr int kSeatX[3] = {58, 160, 262}, kSeatY = 88;
bool playTrain(uint32_t dt) {
    static uint32_t felt[3];       // 触れ始めてから、それぞれの所に触れていた時間
    static uint32_t redAt;
    uint32_t now = hal::now();
    auto t = hal::touch();
    if (now - atSince < 100) {
        memset(felt, 0, sizeof(felt));
        redAt = 0;
    }
    int h = byTouch ? (onPicture() ? 1 << std::max(0, std::min(2, t.x / 107)) : 0) : hal::head();
    for (int i = 0; i < 3; ++i) felt[i] += h >> i & 1 ? std::max<uint32_t>(dt, 1) : 0;
    int longest = int(std::max_element(felt, felt + 3) - felt);
    if (!h && stage < 3 && felt[longest] >= 40) {  // 離したとき、いちばん長く触れていた所を数える
        uint32_t other = 0;
        for (int i = 0; i < 3; ++i) if (i != longest) other = std::max(other, felt[i]);
        hal::log("seat %d of %d,%d,%d", longest, int(felt[0]), int(felt[1]), int(felt[2]));
        if (other * 10 < felt[longest] * 7) {  // 2か所に同じくらい触れていたら、数えない
            constexpr int kOrder[] = {0, 2, 0};
            if (longest == 1) {
                redAt = now;
                stage = 0;
            } else if (longest == kOrder[stage]) {
                hal::tone(stage == 2 ? 330 : stage == 1 ? 392 : 523, stage == 2 ? 500 : 160);  // 最後は汽笛
                ++stage;
                stageAt = now;
            } else {
                stage = longest == 0 ? 1 : 0;
            }
        }
        memset(felt, 0, sizeof(felt));
    } else if (!h) {
        memset(felt, 0, sizeof(felt));
    }
    gauge = stage / 3.0f;
    // 解けたら、列車が画面の外へ走り出す
    int run = stage == 3 ? int((now - stageAt) * (now - stageAt) / 9000) : 0;
    drawPicture(trial().before[0].picture);
    uint32_t lamp = rgb(255, 206, 110);
    if (stage >= 1) addLight(kSeatX[0], kSeatY, 40, lamp, 0.8f);
    if (stage >= 2) addLight(kSeatX[2], kSeatY, 40, lamp, 0.8f);
    bool red = redAt && now - redAt < 1200;
    if (red) {
        addLight(kSeatX[1], kSeatY, 40, rgb(255, 40, 30), 0.8f);
        g->drawCircle(kSeatX[1], kSeatY, 16, kRed);
        g->drawCircle(kSeatX[1], kSeatY, 17, kRed);
    }
    if (run) {
        run = std::min(run, 319);
        for (int y = 0; y < 240; ++y) {
            memmove(row(y), row(y) + run * 2, (320 - run) * 2);
            auto* c = reinterpret_cast<uint16_t*>(row(y));
            std::fill(c + 320 - run, c + 320, c[319 - run]);  // 右端の景色を引き伸ばす
        }
    }
    for (int i = 0; i < 3 && !byTouch; ++i) {  // 頭の見取り図
        bool on = h >> i & 1;
        g->fillRoundRect(106 + i * 38, 212, 32, 16, 6, on ? (i == 1 ? kRed : kGold) : kUiBg);
        g->drawRoundRect(106 + i * 38, 212, 32, 16, 6, kLightGray);
    }
    taleLed(red ? rgb(120, 0, 0) : dim(lamp, gauge * 0.7f));
    return stage == 3 && now - stageAt > 1700;
}

// 四方向の地図。昼に背を向けて、何も描かれていないほうを向く
constexpr int kMapX = 160, kMapY = 120;
bool playRoad(uint32_t dt) {
    bool still = followTurn();
    float heading = wrap180(180 + yaw);  // 0=上（何もない） 90=右（朝） 180=下（昼） -90=左（夕方）
    bool good = fabsf(heading) < 18 && still;
    gauge = toward(gauge, good ? 1 : 0, dt / (good ? 1300.0f : 900.0f));
    drawPicture(trial().before[0].picture);
    if (gauge > 0) {
        addLight(kMapX, 62, int(46 * gauge), rgb(220, 226, 255), 0.9f * gauge);
        g->fillSmoothCircle(kMapX, 62, int(12 * gauge), rgb(246, 240, 214));
        for (int i = 0; i < int(gauge * 5); ++i) g->fillCircle(kMapX, kMapY - 18 - i * 7, 2, rgb(246, 240, 214));
    }
    float a = heading * float(M_PI) / 180, s = sinf(a), c = cosf(a);
    g->fillCircle(kMapX, kMapY, 17, rgb(20, 26, 44));
    g->fillCircle(kMapX, kMapY, 14, rgb(240, 236, 222));
    g->fillTriangle(kMapX + int(s * 27), kMapY - int(c * 27), kMapX + int(s * 14 + c * 9), kMapY - int(c * 14 - s * 9),
                    kMapX + int(s * 14 - c * 9), kMapY - int(c * 14 + s * 9), rgb(255, 166, 60));
    for (int e : {-1, 1}) g->fillCircle(kMapX + int(s * 6 + c * 5 * e), kMapY - int(c * 6 - s * 5 * e), 2, kInk);
    if (!byTouch) drawNeckNote();
    // 向いているほうの空の色で光る
    auto part = [&](float deg) { return std::max(0.0f, 1 - fabsf(wrap180(heading - deg)) / 70); };
    uint32_t led = 0;
    const struct { float deg; uint32_t color; } kSky[] = {{90, rgb(255, 130, 20)}, {180, rgb(200, 200, 190)}, {-90, rgb(230, 40, 20)}, {0, rgb(20, 40, 130)}};
    for (auto& k : kSky) led += dim(k.color, part(k.deg));  // 隣とは重ならないか、足しても255を超えない
    taleLed(led);
    return gauge >= 1;
}

// 明日を運ぶ舟。手の近さで水路の幅が変わる
bool playBoat(uint32_t dt) {
    static bool flowing;
    auto t = hal::touch();
    feelHand(onPicture() ? std::max(0.0f, 1 - fabsf(t.x - 160.0f) / 150) : 0);
    if (hal::now() - atSince < 100) flowing = false;
    const float slack = flowing ? 0.04f : 0;  // 手が少し揺れても、すぐには止まらない
    bool far = hand.v < config::kNearFelt - slack, close = hand.v > config::kBoatClose + slack;
    flowing = !far && !close;
    if (flowing) gauge = std::min(1.0f, gauge + dt / 3000.0f);  // 外れても、進んだ分は残る
    drawPicture(trial().before[0].picture);
    addLight(160, 60, 40 + int(110 * gauge), rgb(255, 160, 80), 0.75f * gauge);
    int w = 16 + int(118 * hand.v);
    for (int side : {-1, 1}) {
        int x = side < 0 ? 0 : 320;
        g->fillEllipse(x, 186, w + 4, 58, rgb(94, 132, 110));
        g->fillEllipse(x, 190, w, 56, rgb(30, 48, 58));
    }
    if (flowing) {
        for (int i = 0; i < 4; ++i) {
            int y = 150 + i * 20, x = 160 + int(sinf(i * 2.1f) * 18);
            int o = (hal::now() / 24 + i * 9) % 20;
            g->drawFastHLine(x - 12, y + o, 24, rgb(200, 226, 226));
        }
    }
    taleLed(gauge >= 1 ? rgb(255, 150, 70) : far ? rgb(0, 40, 160) : close ? rgb(200, 80, 0) : rgb(0, 160, 60));
    return gauge >= 1;
}

// ---- ここから Gemini 版（雨の駅）----
// 改札。IC カードを頭の上にかざすと、目を覚ます
constexpr int kPunchX = 262, kPunchY = 176;  // 画面で操作するときの、きっぷの印
void drawTicketMark(float pressed) {
    g->fillRoundRect(kPunchX - 34, kPunchY - 20, 68, 40, 5, rgb(246, 226, 180));
    g->drawRoundRect(kPunchX - 31, kPunchY - 17, 62, 34, 4, rgb(176, 110, 60));
    for (int i = 0; i < 3; ++i) g->drawFastHLine(kPunchX - 22, kPunchY - 8 + i * 8, 24, rgb(176, 110, 60));
    g->fillCircle(kPunchX + 18, kPunchY, 2 + int(7 * pressed), pressed > 0 ? rgb(60, 44, 34) : rgb(214, 180, 130));
}
bool playGate(uint32_t) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    if (!stage) {
        bool held = onPicture() && abs(t.x - kPunchX) < 46 && abs(t.y - kPunchY) < 34;
        if (!held) stageAt = now;
        gauge = byTouch ? std::min(1.0f, (now - stageAt) / 1000.0f) : 0;
        if (gauge >= 1 || (sense.nfc && hal::nfcLook() != hal::Card::None)) {
            closeSense();
            hal::tone(1568, 70);
            stage = 1;
            stageAt = now;
        }
    } else if (stage == 1 && now - stageAt > 120) {
        hal::tone(2093, 110);
        stage = 2;
    }
    float woke = stage ? std::min(1.0f, (now - stageAt) / 600.0f) : 0;
    drawPicture(trial().before[0].picture);
    tint(18 + int(14 * woke), 19 + int(13 * woke), 24 + int(8 * woke));
    addLight(kGateLampX, kGateLampY, 46, stage ? rgb(90, 255, 140) : rgb(255, 235, 200), stage ? 0.9f : 0.25f + 0.2f * sinf(now / 600.0f));
    if (byTouch && !stage) drawTicketMark(gauge);
    if (stage) {
        g->setFont(kFontM);
        int w = g->textWidth(station::kBeep) + 24;
        g->fillRoundRect(244 - w / 2, 56, w, 38, 10, kPaper);
        g->setTextColor(kInk);
        g->drawString(station::kBeep, 256 - w / 2, 63);
    }
    taleLed(stage ? rgb(40, 200, 90) : dim(rgb(190, 190, 190), 0.25f + 0.2f * sinf(now / 600.0f)));
    return stage && now - stageAt > 1400;
}

// 色をなくした信号機。カメラに赤、青、白の順で見せる
constexpr uint32_t kSignalColor[] = {rgb(255, 70, 60), rgb(70, 130, 255), rgb(250, 250, 250), rgb(250, 210, 60)};
bool lookFor(int want) {
    uint32_t now = hal::now();
    if (now - eye.at < 150 || !hal::cameraReady()) return false;
    const uint8_t* f = hal::cameraFrame();
    if (!f) return false;
    eye.at = now;
    analyze(f);
    const auto* p = reinterpret_cast<const uint16_t*>(f);
    for (int i = 0; i < 60 * 80; ++i) eye.view[i] = p[i / 80 * 4 * hal::kCamW + i % 80 * 4];
    if (now - senseAt < 1200) return false;  // 映し始めは、明るさが落ち着かない
    eye.dark = camMean < config::kSignalDark;
    color::View v = color::look(f, config::kPaleBlue);
    float even;
    color::Hsv c = color::whiteBox(f, even);
    const bool seen[] = {v.red >= config::kColorShare, v.blue >= config::kColorShare, color::isWhite(c) && even >= 0.8f};
    bool found = false;
    for (int i = 0; i < 3; ++i) {
        eye.run[i] = seen[i] ? eye.run[i] + 1 : 0;
        if (!seen[i]) eye.away[i] = true;
        if (eye.run[i] != (i == 2 ? config::kColorLooks * 2 : config::kColorLooks)) continue;
        hal::log("signal sees %d want %d red=%d%% blue=%d%% white s=%d", i, want, int(v.red), int(v.blue), int(c.s));
        if (i == want) found = true;
        else if (i != 2 && eye.away[i]) eye.wrongAt = now;  // 白は、壁や紙が映っているだけかもしれないので責めない
    }
    return found || eye.run[want] > config::kColorLooks * 2;
}
void drawLamp(int i, int x) {
    addLight(x, kLampY, 52, kSignalColor[i], 0.9f);
    g->fillSmoothCircle(x, kLampY, kLampR, kSignalColor[i]);
    g->fillSmoothCircle(x - kLampR / 3, kLampY - kLampR / 3, kLampR / 4, kWhite);
}
bool playSignal(uint32_t) {
    constexpr int kPaletteY = 184;
    uint32_t now = hal::now(), wrongBefore = eye.wrongAt;
    auto t = hal::touch();
    bool found = false;
    if (stage < 3 && now - stageAt > 500) {
        if (byTouch) {
            for (int i = 0; i < 4 && t.pressed; ++i) {
                if (hypotf(t.x - (70 + i * 60), t.y - kPaletteY) > 26) continue;
                if (i == stage) found = true;
                else eye.wrongAt = now;
            }
        } else if (sense.camera) {
            found = lookFor(stage);
        }
    }
    if (found) {
        constexpr int kTones[] = {523, 659, 784};
        hal::tone(kTones[stage++], 260);
        stageAt = now;
        memset(eye.run, 0, sizeof(eye.run));
        memset(eye.away, 0, sizeof(eye.away));
    } else if (eye.wrongAt != wrongBefore) {
        hal::tone(150, 220);
    }
    bool wrong = eye.wrongAt && now - eye.wrongAt < 600;
    gauge = stage / 3.0f;
    drawPicture(trial().before[0].picture);
    int shake = wrong ? int(sinf(now / 25.0f) * 4) : 0;
    for (int i = 0; i < 3; ++i) {
        int x = kLampX[i] + shake;
        if (i < stage) {
            drawLamp(i, x);
        } else if (i == stage) {
            g->drawCircle(x, kLampY, kLampR + 2, wrong ? kGold : dim(kWhite, 0.5f + 0.4f * sinf(now / 300.0f)));
        }
    }
    if (byTouch) {
        for (int i = 0; i < 4; ++i) {
            g->fillSmoothCircle(70 + i * 60, kPaletteY, 20, kInk);
            g->fillSmoothCircle(70 + i * 60, kPaletteY, 17, kSignalColor[i]);
        }
    } else if (sense.camera) {
        for (int y = 0; y < 60; ++y) memcpy(row(172 + y) + 232 * 2, eye.view + y * 80, 80 * 2);
        g->drawRect(231, 171, 82, 62, kGold);
        if (eye.dark) {
            g->setFont(kFontUiS);
            g->fillRoundRect(8, 210, g->textWidth(station::kDark) + 16, 22, 5, kUiBg);
            g->setTextColor(kText);
            g->drawString(station::kDark, 16, 213);
        }
    }
    taleLed(wrong ? rgb(160, 120, 0) : stage ? dim(kSignalColor[stage - 1], now - stageAt < 700 ? 0.9f : 0.3f) : 0);
    return stage == 3 && now - stageAt > 1300;
}

// カエルのお手本と同じ間で、拍手する。速さは問わない
constexpr bool kFrogBeat[] = {true, true, false, true};
void addClap(uint32_t at) {
    if (clapper.n && int32_t(at - clapper.at[clapper.n - 1]) < 150) return;  // 響きを数えない
    if (clapper.n < int(std::size(clapper.at))) clapper.at[clapper.n++] = at;
    clapper.ringAt = hal::now();
}
void hearClaps() {
    uint32_t now = hal::now();
    if (!clapper.on) {
        if (now - stageAt < 250) return;  // お手本の音が鳴り終わってから
        clapper.on = hal::micBegin();
        clapper.offset = INT32_MAX;
        clapper.noise = -1;
        clapper.armed = false;
        return;
    }
    hal::MicChunk c;
    while (hal::micPoll(c)) {
        clapper.offset = std::min<int32_t>(clapper.offset, int32_t(now - (c.index + 1) * hal::kMicChunkMs));
        if (c.index < 15) continue;
        if (clapper.noise < 0) clapper.noise = c.rms;
        float limit = std::max<float>(config::kRhythmMinRms, clapper.noise * config::kClapOverNoise);
        if (c.rms <= limit) {
            clapper.noise += (c.rms - clapper.noise) * 0.05f;
            clapper.armed = true;
        } else if (clapper.armed) {
            clapper.armed = false;
            addClap(uint32_t(clapper.offset) + c.index * hal::kMicChunkMs);
        }
    }
    uint8_t h = hal::head();  // 拍手ができない人は、頭に触れてもよい
    if (h && !clapper.head) addClap(now);
    clapper.head = h;
}
bool frogBeatOk() {
    if (clapper.n != 3 && clapper.n != 6) return false;  // 続けて2回叩いてもよい
    for (const uint32_t* at = clapper.at; at < clapper.at + clapper.n; at += 3) {
        int a = at[1] - at[0], b = at[2] - at[1];
        hal::log("frogs %d %d", a, b);
        if (a < 180 || a > 1300 || b * 10 < a * 14 || b * 10 > a * 29) return false;  // 2つめの間が、ほぼ2倍
    }
    return true;
}
constexpr int kDrumX = 274, kDrumY = 156;  // 画面で操作するときの、たいこ
void drawDrum(bool hit) {
    g->fillEllipse(kDrumX, kDrumY + 14, 40, 26, rgb(150, 70, 50));
    g->fillEllipse(kDrumX, kDrumY, 40, 22, rgb(120, 84, 50));
    g->fillEllipse(kDrumX, kDrumY, 34, 17, hit ? kGold : rgb(246, 232, 200));
}
bool playFrogs(uint32_t) {
    constexpr int kLead = 1000, kStep = 480, kSteps = int(std::size(kFrogBeat)), kShow = kLead + kStep * kSteps;
    uint32_t now = hal::now();
    int t = int(now - stageAt);
    auto enter = [&](int next) {
        stage = next;
        stageAt = now;
        clapper.n = 0;
        clapper.shown = -1;
    };
    if (stage == 0) {  // お手本は1回だけ。2回流すと、拍手も2回ぶん要ると思わせてしまう
        int beat = t < kLead ? -1 : (t - kLead) / kStep;
        if (beat != clapper.shown && beat >= 0 && beat < kSteps) {
            clapper.shown = beat;
            if (kFrogBeat[beat]) {
                clapper.ringAt = now;
                hal::tone(880, 60);
            }
        }
        if (t > kShow) enter(1);
    } else if (stage == 1) {
        if (!byTouch) hearClaps();
        else if (hal::touch().pressed && hypotf(hal::touch().x - kDrumX, hal::touch().y - kDrumY - 6) < 54) {
            addClap(now);
            hal::tone(220, 50);
        }
        uint32_t quiet = clapper.n ? now - clapper.at[clapper.n - 1] : 0;
        if (quiet > (byTouch ? 1100u : 1400u) || clapper.n > 5) {
            closeSense();
            bool ok = frogBeatOk();
            enter(ok ? 3 : 2);
            if (!ok) hal::tone(196, 200);
        } else if (!clapper.n && t > 10000) {
            closeSense();
            enter(0);
        }
    } else if (stage == 2) {
        if (t > 1700) enter(0);
    } else {  // 発車のベル
        int ring = t / 130;
        if (ring != clapper.shown && ring < 8) hal::tone(ring % 2 ? 1319 : 1568, 90);
        clapper.shown = ring;
    }
    bool rings = clapper.ringAt && now - clapper.ringAt < 800;
    int age = rings ? int(now - clapper.ringAt) : 0;
    drawPicture(trial().before[0].picture);
    if (stage == 1) tint(24, 25, 28);
    if (stage == 0 && t > kLead - 260) {  // 次の雨だれが落ちてくる
        int next = (t - kLead + kStep * kSteps) / kStep - kSteps + 1, left = kLead + next * kStep - t;
        if (next >= 0 && next < kSteps && kFrogBeat[next] && left < 260) {
            int y = kPuddleY - left * (kPuddleY - 50) / 260;
            addLight(kPuddleX, y, 20, rgb(150, 220, 255), 0.8f);
            g->fillSmoothCircle(kPuddleX, y, 5, rgb(220, 244, 255));
        }
    }
    if (byTouch && stage == 1) drawDrum(age && age < 160);
    if (rings) {
        float k = 1 - age / 800.0f;
        if (!byTouch || stage != 1) {
            addLight(kPuddleX, kPuddleY, 60, rgb(150, 220, 255), 0.7f * k);
            for (int i = 0; i < 3; ++i) {
                int r = age / 9 - i * 15;
                if (r > 0) g->drawEllipse(kPuddleX, kPuddleY, r, r / 4, dim(rgb(210, 240, 255), 0.3f + 0.7f * k));
            }
        }
    }
    if (stage < 3) {
        g->setFont(kFontUiS);
        const char* s = stage == 0 ? station::kWatch : stage == 1 ? station::kListening : station::kAgain;
        int y = 78, w = g->textWidth(s) + 16;
        g->fillRoundRect(160 - w / 2, y, w, 23, 5, kUiBg);
        g->setTextColor(stage == 1 ? kGold : kText);
        centered(s, y + 4);
        for (int i = 0; i < clapper.n && stage == 1; ++i) g->fillSmoothCircle(160 + w / 2 + 14 + i * 14, y + 11, 5, kGold);
    }
    constexpr uint32_t kRainbow[] = {rgb(255, 60, 60), rgb(255, 170, 40), rgb(90, 220, 90), rgb(70, 150, 255), rgb(180, 90, 240)};
    taleLed(stage == 3 ? kRainbow[t / 130 % 5] : stage == 2 ? dim(rgb(50, 90, 255), 0.4f + 0.4f * sinf(now / 300.0f))
          : stage == 1 ? rgb(60, 60, 60) : age && age < 220 ? rgb(70, 200, 255) : 0);
    return stage == 3 && t > 1500;
}

// 霧の向こうの踏切。リモコンの見えない光で点ける
bool playCrossing(uint32_t) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    if (stage < 3) {
        bool bulb = byTouch && t.pressed && hypotf(t.x - 160, t.y - 168) < 36;
        bool lit = !byTouch && remoteUsed();
        if (bulb) hal::tone(660 + stage * 110, 60);
        if (bulb) ++stage;
        if (lit) stage = 3;
        if (stage == 3) stageAt = now;
    } else {
        int ring = (now - stageAt) / 420;
        if (ring + 4 > stage && ring < 4) {  // カン、カン、カン
            stage = ring + 4;
            hal::tone(ring % 2 ? 880 : 1047, 150);
        }
    }
    bool lit = stage >= 3;
    float clear = lit ? std::min(1.0f, (now - stageAt) / 1400.0f) : 0;
    drawPicture(trial().before[0].picture);
    tint(17 + int(15 * clear), 18 + int(14 * clear), 22 + int(10 * clear));
    bool left = (now - stageAt) / 420 % 2 == 0;
    if (lit) {
        for (int i = 0; i < 2; ++i) {
            bool on = left == (i == 0);
            addLight(kAlarmX[i], kAlarmY, on ? 60 : 20, rgb(255, 130, 40), on ? 1.0f : 0.3f);
            if (on) g->fillSmoothCircle(kAlarmX[i], kAlarmY, 7, rgb(255, 220, 170));
        }
    }
    if (byTouch && !lit) {
        float k = 0.25f + stage * 0.3f;
        g->fillSmoothCircle(160, 168, 28, kUiBg);
        g->fillSmoothCircle(160, 163, 13, dim(rgb(255, 210, 90), k));
        g->fillRect(154, 175, 13, 8, kLightGray);
    }
    taleLed(lit ? (left ? rgb(255, 120, 20) : rgb(70, 30, 0)) : rgb(0, 10, 48));
    return lit && now - stageAt > 2300;
}

// 消えた線路。今日出会った順に、一筆でつなぐ
void drawMark(int i, bool on) {
    const int cx = kMarkAt[i].x, cy = kMarkAt[i].y;
    if (on) addLight(cx, cy, 46, rgb(255, 210, 110), 0.8f);
    const auto* from = rail.art ? static_cast<const uint16_t*>(rail.art->getBuffer()) : nullptr;
    for (int y = -kMarkR; y < kMarkR && from; ++y) {
        auto* to = reinterpret_cast<uint16_t*>(row(cy + y));
        for (int x = -kMarkR; x < kMarkR; ++x) {
            if (x * x + y * y < (kMarkR - 1) * (kMarkR - 1)) to[cx + x] = from[(y + kMarkR) * kMarks * kMarkR * 2 + i * kMarkR * 2 + x + kMarkR];
        }
    }
    for (int r = kMarkR - 1; r <= kMarkR + 1; ++r) g->drawCircle(cx, cy, r, on ? kGold : rgb(110, 76, 48));
}
void drawRails(bool gold) {
    uint32_t c = gold ? rgb(224, 128, 16) : rgb(92, 62, 44);
    float since = 0;
    for (size_t i = 1; i < rail.line.size(); ++i) {
        float ax = rail.line[i - 1].x, ay = rail.line[i - 1].y, dx = rail.line[i].x - ax, dy = rail.line[i].y - ay, d = hypotf(dx, dy);
        if (d < 0.5f) continue;
        float nx = -dy / d, ny = dx / d;
        for (float at = 9 - since; at <= d; at += 9) {  // 枕木
            float x = ax + dx * at / d, y = ay + dy * at / d;
            g->drawWideLine(int(x - nx * 7), int(y - ny * 7), int(x + nx * 7), int(y + ny * 7), 1, c);
        }
        since = fmodf(since + d, 9);
        for (int e : {-4, 4}) g->drawLine(int(ax + nx * e), int(ay + ny * e), int(rail.line[i].x + nx * e), int(rail.line[i].y + ny * e), c);
    }
}
// 仕掛けを解いた後の会話でも、点いた明かりやつながった線路を、絵に重ねる
void changeTable(hal::Picture p);
void drawOver(const Page& p);
void lightStation(const Page& shown) {
    const hal::Picture p = shown.picture;
    if (taleIndex >= 4) drawOver(shown);
    if (taleIndex == 3) changeTable(p);
    auto done = [](int i) { return taleIndex == 2 && trialDone(i); };
    if (p == hal::Picture::Gate && done(0)) addLight(kGateLampX, kGateLampY - picturePan(p), 46, rgb(90, 255, 140), 0.9f);
    if (p == hal::Picture::Signal && done(1)) {
        for (int i = 0; i < 3; ++i) drawLamp(i, kLampX[i]);
    }
    if (p == hal::Picture::Crossing && done(3)) {
        int on = hal::now() / 420 % 2;
        addLight(kAlarmX[on], kAlarmY, 60, rgb(255, 130, 40), 1.0f);
        g->fillSmoothCircle(kAlarmX[on], kAlarmY, 7, rgb(255, 220, 170));
    }
    if (p == hal::Picture::RailMap && done(4) && rail.reached == kMarks) {
        drawRails(true);
        for (int i = 0; i < kMarks; ++i) drawMark(i, true);
    }
}
bool playLine(uint32_t) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool held = t.down && t.y > 46 && !stage;
    bool wrong = false;
    if (held && (t.pressed || rail.dragging)) {
        int mark = -1;
        for (int i = 0; i < kMarks; ++i) if (hypotf(t.x - kMarkAt[i].x, t.y - kMarkAt[i].y) < kMarkR + 2) mark = i;
        if (byTouch) {  // 1つずつ触れるだけで、線路がつながる
            if (mark >= 0 && t.pressed && mark >= rail.reached) {
                if (mark == rail.reached) rail.line.push_back(kMarkAt[mark]);
                else wrong = true;
            }
        } else {
            if (t.pressed) {
                rail.line.clear();
                rail.reached = 0;
                rail.dragging = mark >= 0;
            }
            if (rail.dragging) {
                Spot p = {t.x, t.y};
                float moved = rail.line.empty() ? 99 : hypotf(p.x - rail.line.back().x, p.y - rail.line.back().y);
                if (moved >= 6 && rail.line.size() < 600) {
                    rail.line.push_back(p);
                    if (now - rail.soundAt > 150) {  // コトコト
                        hal::tone(170, 18);
                        rail.soundAt = now;
                    }
                }
                wrong = mark > rail.reached;
            }
        }
        if (mark >= 0 && mark == rail.reached && !wrong && (rail.dragging || t.pressed)) {
            constexpr int kTones[] = {523, 587, 659, 784};
            hal::tone(kTones[rail.reached++], 120);
        }
    } else if (!t.down && rail.dragging && !stage) {
        rail.dragging = false;
        wrong = rail.reached < kMarks;  // 途中で指を離した
    }
    if (wrong) {
        hal::tone(150, 200);
        hal::log("line wrong at %d", rail.reached);
        rail.wrongAt = now;
        rail.line.clear();
        rail.reached = 0;
        rail.dragging = false;
    }
    if (rail.reached == kMarks && !stage) {
        stage = 1;
        stageAt = now;
        rail.dragging = false;
    }
    gauge = rail.reached / float(kMarks);
    drawPicture(trial().before[0].picture);
    drawRails(stage);
    for (int i = 0; i < kMarks; ++i) drawMark(i, i < rail.reached);
    if (rail.wrongAt && now - rail.wrongAt < 1600) {
        g->setFont(kFontUiS);
        int w = g->textWidth(station::kWrongWay) + 16;
        g->fillRoundRect(160 - w / 2, 130, w, 24, 5, kUiBg);
        g->setTextColor(kText);
        centered(station::kWrongWay, 134);
    }
    taleLed(stage ? rgb(255, 200, 80) : dim(rgb(255, 150, 60), gauge * 0.8f));
    return stage && now - stageAt > 1100;
}

// ---- ここから Muse 版（朝の食卓の海）----
// 絵を少し下げて、上のボタンに大事な所が隠れないようにする
constexpr int kLower = 42;
void lowerPicture() {
    memmove(row(kLower), row(0), (240 - kLower) * kRowBytes);
    g->fillRect(0, 0, 320, kLower, kUiBg);
}
// 絵を z 倍に広げて敷く。絵の中の (sx, sy) を、画面の (dx, dy) に置く
void drawZoom(hal::Picture p, float z, float sx, float sy, float dx, float dy) {
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(p));
    if (!from) return;
    int column[320];
    for (int x = 0; x < 320; ++x) column[x] = std::max(0, std::min(319, int(sx + (x - dx) / z)));
    for (int y = 0; y < 240; ++y) {
        const uint16_t* line = from + std::max(0, std::min(239, int(sy + (y - dy) / z))) * 320;
        auto* to = reinterpret_cast<uint16_t*>(row(y));
        for (int x = 0; x < 320; ++x) to[x] = line[column[x]];
    }
}

// くっついた帆のはし。頭の前と後ろに同時に触れて、しばらく待つ。真ん中は空けておく
constexpr Spot kSailEnd[2] = {{154, 46 + kLower}, {226, 40 + kLower}};
bool playSail(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    int side = 0;  // 触れているはし。1=前（左） 2=後ろ（右）
    if (stage) {
        gauge = 1;
    } else if (byTouch) {
        if (t.down && t.pressed) {
            sail.held = false;
            for (int i = 0; i < 2; ++i) {
                int x = kSailEnd[i].x + (i ? sail.pull[i] : -sail.pull[i]);
                if (hypotf(t.x - x, t.y - kSailEnd[i].y) > 40 || (i && sail.held && t.x < 190)) continue;
                sail.held = true;
                sail.side = i;
                sail.from = t.x - (i ? sail.pull[i] : -sail.pull[i]);
            }
        }
        if (!t.down) sail.held = false;
        if (sail.held) sail.pull[sail.side] = std::max(0, std::min(50, (t.x - sail.from) * (sail.side ? 1 : -1)));
        gauge = (sail.pull[0] + sail.pull[1]) / 100.0f;
    } else {
        int h = hal::head();
        sail.midFor = h & 2 ? sail.midFor + dt : 0;
        bool crushed = sail.midFor > 150, both = (h & 5) == 5 && !(h & 2);
        if (crushed && !sail.crushed && now - senseAt > 400) hal::tone(150, 200);
        if (both && !sail.both) hal::log("sail both");
        if (both && !sail.both && gauge < 0.1f) hal::tone(523, 90);
        sail.crushed = crushed;
        sail.both = both;
        side = crushed ? 0 : (h & 1) | (h & 4) >> 1;
        gauge = crushed ? 0 : both ? std::min(1.0f, gauge + dt / 1500.0f) : toward(gauge, 0, dt / 1200.0f);
    }
    if (!stage && gauge >= 0.99f) {
        stage = 1;
        stageAt = now;
        hal::tone(784, 160);
    }
    drawMixed(hal::Picture::Pocha, hal::Picture::PochaOpen, stage ? 1 : gauge * 0.8f);
    lowerPicture();
    for (int i = 0; i < 2 && !stage; ++i) {
        int x = kSailEnd[i].x + (i ? 1 : -1) * (byTouch ? sail.pull[i] : int(50 * gauge));
        if (byTouch) {
            addLight(x, kSailEnd[i].y, 26, rgb(255, 220, 120), 0.7f);
            g->fillSmoothCircle(x, kSailEnd[i].y, 9, kInk);
            g->fillSmoothCircle(x, kSailEnd[i].y, 7, kGold);
        } else if (side >> i & 1) {
            addLight(x, kSailEnd[i].y, 30, rgb(255, 170, 90), 0.9f);
        }
    }
    taleLed(sail.crushed ? 0 : stage ? rgb(255, 150, 110) : dim(rgb(255, 110, 80), side == 3 || byTouch ? 0.3f + 0.7f * gauge : side ? 0.2f : 0));
    return stage && now - stageAt > 700;
}

// 満ちてくる海。カメラの前で、手や紙を下から上へ上げて、少し止める。3回
void raiseWater(float to, uint32_t dt) {
    tide.water = toward(tide.water, to, dt / (to > tide.water ? 500.0f : 900.0f));
    uint32_t now = hal::now();
    drawPicture(hal::Picture::Shallow);
    const auto* wet = openPicture(hal::Picture::PochaOpen);
    if (!wet) return;
    float k = tide.water / 3;  // 3つ目で、絵のいちばん上まで満ちる
    float line = k < 0.67f ? 196 - k / 0.67f * 66 : 130 - (k - 0.67f) / 0.33f * 140;
    for (int x = 0; x < 320; ++x) {
        int y0 = int(line + 3 * sinf(x / 17.0f + now / 420.0f) + 2 * sinf(x / 7.0f - now / 300.0f));
        for (int y = std::max(0, y0); y < 240; ++y) {
            auto* to16 = reinterpret_cast<uint16_t*>(row(y)) + x;
            *to16 = y < y0 + 3 ? 0xFFFF : reinterpret_cast<const uint16_t*>(wet)[y * 320 + x];  // 波がしら
        }
    }
}
// 手が上がったか。動いたマスのうち、上から4分の1にあたる行を、手の先とみなす
void watchRise() {
    uint32_t now = hal::now();
    if (now - tide.looked < 80 || !hal::cameraReady()) return;
    const uint8_t* f = hal::cameraFrame();
    if (!f) return;
    tide.looked = now;
    analyze(f);
    if (hintsSeen >= 2) {  // ヒントを2つ見た後は、映っているものも見せる
        const auto* p = reinterpret_cast<const uint16_t*>(f);
        for (int i = 0; i < 60 * 80; ++i) eye.view[i] = p[i / 80 * 4 * hal::kCamW + i % 80 * 4];
    }
    if (now - senseAt < 1200) return;
    eye.dark = camMean < config::kSignalDark;
    if (tide.on && now - tide.last > 1500 && !tide.topped) tide.on = false;
    if (movingCells < config::kTideCells || movingCells > kGridW * kGridH * 3 / 4) return;
    int seen = 0;
    float y = kGridH;
    for (int i = 0; i < kGridW * kGridH; ++i) {
        if (moving[i] && ++seen * 4 >= movingCells) {
            y = i / kGridW;
            break;
        }
    }
    tide.last = now;
    if (!tide.on || (!tide.topped && y > tide.low)) {  // いちばん低い所から数える
        tide.on = true;
        tide.topped = false;
        tide.low = tide.high = y;
        tide.at = now;
    }
    tide.high = std::min(tide.high, y);
    if (!tide.topped && tide.low >= config::kTideLow && tide.high <= config::kTideHigh) {
        bool fast = now - tide.at < config::kTideFastMs;
        hal::log("tide %s %d->%d in %d", fast ? "too fast" : "up", int(tide.low), int(tide.high), int(now - tide.at));
        if (fast) {
            tide.on = false;
            tide.splashAt = now;
        } else {
            tide.topped = true;
            tide.topAt = now;
        }
    } else if (tide.topped && y > tide.high + 3) {  // 止めずに下ろした
        hal::log("tide fell after %d", int(now - tide.topAt));
        tide.on = tide.topped = false;
        tide.splashAt = now;
    }
}
bool playTide(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool filled = false;
    float partly = 0;
    if (stage < 3) {
        if (byTouch) {
            if (t.pressed) tide.fromY = t.y > 130 ? t.y : 0;
            if (t.down && tide.fromY) {
                partly = std::max(0.0f, std::min(1.0f, (tide.fromY - t.y) / 90.0f));
                if (partly >= 1) {
                    filled = true;
                    tide.fromY = 0;
                }
            }
        } else if (sense.camera) {
            watchRise();
            if (tide.on) partly = tide.topped ? 0.9f : tide.low >= config::kTideLow ? std::min(0.8f, (tide.low - tide.high) / kGridH) : 0;
            if (tide.topped && now - tide.topAt >= config::kTideHoldMs) {
                filled = true;
                tide.on = tide.topped = false;
            }
        }
    }
    if (filled) {
        constexpr int kTones[] = {392, 494, 587};
        hal::tone(kTones[stage++], 260);
        stageAt = now;
    }
    gauge = stage / 3.0f;
    raiseWater(stage + partly, dt);
    if (tide.splashAt && now - tide.splashAt < 500) {  // 水しぶき
        float k = (now - tide.splashAt) / 500.0f;
        for (int i = 0; i < 9; ++i) g->fillCircle(40 + i * 30, 190 - int(sinf(k * float(M_PI)) * (18 + i * 7 % 20)), 3, rgb(150, 200, 240));
    }
    if (!byTouch && sense.camera && hintsSeen >= 2 && stage < 3) {
        for (int y = 0; y < 60; ++y) memcpy(row(172 + y) + 232 * 2, eye.view + y * 80, 80 * 2);
        g->drawRect(231, 171, 82, 62, kGold);
    }
    if (!byTouch && sense.camera && eye.dark && stage < 3) {
        g->setFont(kFontUiS);
        g->fillRoundRect(8, 210, g->textWidth(station::kDark) + 16, 22, 5, kUiBg);
        g->setTextColor(kText);
        g->drawString(station::kDark, 16, 213);
    }
    taleLed(dim(rgb(50, 130, 255), 0.1f + tide.water * 0.3f));
    return stage == 3 && now - stageAt > 1500;
}

// しおりの橋。台座ごと持って手前へ傾け、おじぎをしたまま、くぐりぬける
constexpr float kBoatX = 158, kBoatY = 130;  // 絵の中の船の位置
bool playBow(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool down = false, wrong = false;
    float sway = 0;
    if (byTouch) {
        down = onPicture() && t.y > 176;
    } else {
        hal::Accel a = hal::accel();
        float front = atan2f(-a.z, std::max(0.2f, a.y)) * 180 / float(M_PI), side = atan2f(a.x, std::max(0.2f, a.y)) * 180 / float(M_PI);
        if (!bow.known) {
            bow.known = true;
            bow.base = std::max(-20.0f, std::min(5.0f, front));
        }
        float lean = front - bow.base;
        bow.roll += (side - bow.roll) * 0.3f;
        sway = bow.roll;
        bool tilted = fabsf(side) > 20;
        down = !tilted && lean >= config::kBowDeg && lean <= config::kBowMaxDeg;
        wrong = tilted || lean < -config::kBowDeg || lean > config::kBowMaxDeg;
        if (down && !stage) hal::log("bow front=%d base=%d side=%d", int(front), int(bow.base), int(side));
    }
    if (wrong && !bow.wrong) hal::tone(150, 180);
    bow.wrong = wrong;
    if (down) gauge = std::min(1.0f, gauge + dt / 3000.0f);
    if (int(gauge * 3 + 0.01f) > stage) {
        constexpr int kTones[] = {440, 523, 659};
        hal::tone(kTones[std::min(2, stage++)], 200);
        stageAt = now;
    }
    // 進むほど橋に近づき、橋は頭の上へ流れていく
    float z = 1 + 0.6f * gauge, shake = wrong ? sinf(now / 25.0f) * 4 : 0;
    drawZoom(hal::Picture::Bridge, z, kBoatX, kBoatY, kBoatX + shake + std::max(-20.0f, std::min(20.0f, sway)) * 0.5f, kBoatY + 4 * sinf(now / 600.0f) + (down ? 10 : 0));
    taleLed(wrong ? rgb(170, 120, 0) : dim(rgb(90, 220, 120), down ? 0.3f + 0.7f * gauge : 0.3f * gauge));
    return stage >= 3 && now - stageAt > 500;
}

// 湯気の海。静かにしていると晴れてくる。マイクを使っている間は、音を出さない
constexpr int kEarX = 160, kEarY = 184;
bool playHush(uint32_t dt) {
    static int lastX, lastY;
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool quiet = false, loud = false;
    if (stage) {  // スプーンの音が、とん、とん、と2回届く
        if (stage < 3 && now - stageAt > (stage == 1 ? 350u : 480u)) {
            hal::tone(config::kSpoonHz, 90);
            ++stage;
            stageAt = now;
        }
    } else if (byTouch) {
        bool held = t.down && hypotf(t.x - kEarX, t.y - kEarY) < 40;
        if (t.pressed || (held && hypotf(t.x - lastX, t.y - lastY) > 12)) {
            loud = held && !t.pressed;
            ear.loudAt = now;
            lastX = t.x;
            lastY = t.y;
        }
        quiet = held && now - ear.loudAt > 300;
    } else {
        listen(config::kHushRms);
        loud = ear.loudAt && now - ear.loudAt < 1000;
        quiet = ear.on && !loud && now - senseAt > 2500;
    }
    if (quiet) gauge += dt / 5000.0f;  // 音がしても、たまった分は減らない
    if (!stage && gauge >= 1) {
        gauge = 1;
        closeSense();
        stage = 1;
        stageAt = now;
    }
    drawMixed(hal::Picture::Steam, hal::Picture::SteamWay, gauge);
    lowerPicture();
    float thick = (1 - gauge) * (loud ? 0.26f : 0.08f);  // ゆれる湯気。音がすると渦を巻く
    for (int i = 0; i < 6 && !stage; ++i) {
        float a = now / (loud ? 160.0f : 1100.0f) + i * 1.05f;
        addLight(215 + int(cosf(a) * (loud ? 62 : 80)), 110 + int(sinf(a * (loud ? 1 : 1.3f)) * 42), 46, rgb(255, 255, 255), thick);
    }
    if (byTouch && !stage) {
        g->fillSmoothCircle(kEarX, kEarY, 24, kInk);
        g->fillSmoothCircle(kEarX, kEarY, 21, rgb(255, 232, 214));
        for (int r = 11; r <= 13; ++r) g->drawArc(kEarX, kEarY - 2, r, r, 180, 60, rgb(150, 90, 70));
        g->drawArc(kEarX - 1, kEarY, 6, 5, 200, 40, rgb(150, 90, 70));
        g->drawLine(kEarX + 5, kEarY + 9, kEarX - 2, kEarY + 15, rgb(150, 90, 70));
    }
    taleLed(dim(rgb(220, 220, 220), loud ? 0.1f : gauge));
    return stage == 3 && now - stageAt > 700;
}

// 港の戸。触れずに手を2回近づけて離し、そのまま待つ。3回目を近づけると、数え直し
constexpr int kDoorL = 90, kDoorR = 230, kDoorTop = 50, kDoorBottom = 166, kDoorMid = 160;  // 絵の中の戸
void drawDoor(float open, int y0, int shake) {  // y0 は、絵の上端を置いた高さ
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Harbor));
    if (!from || (open <= 0 && !shake)) return;
    int gap = int((kDoorMid - kDoorL - 12) * std::min(1.0f, open)), wide = kDoorMid - kDoorL - gap;
    for (int y = kDoorTop; y < kDoorBottom; ++y) {
        int at = y + y0;
        if (at < 0 || at >= 240) continue;
        auto* to = reinterpret_cast<uint16_t*>(row(at));
        const uint16_t* line = from + y * 320;
        for (int x = kDoorMid - gap; x < kDoorMid + gap; ++x) {  // すき間からもれる朝の光
            float k = 1 - fabsf(x - kDoorMid) / (gap + 1.0f);
            to[x] = __builtin_bswap16(uint16_t(31 << 11 | (54 + int(8 * k)) << 5 | (16 + int(12 * k))));
        }
        for (int i = 0; i < wide; ++i) {
            int sx = i * (kDoorMid - kDoorL) / wide;
            to[kDoorL + i + shake] = line[kDoorL + sx];
            to[kDoorR - 1 - i + shake] = line[kDoorR - 1 - sx];
        }
    }
}
bool playKnock(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool counted = false;
    if (stage < 3) {
        if (byTouch) {
            counted = onPicture() && t.pressed && t.x > kDoorL - 10 && t.x < kDoorR + 10 && t.y > kDoorTop + kLower;
        } else {
            feelHand(0, 0.7f);
            bool near = knock.close ? hand.v > config::kNearFelt : hand.v > config::kKnockNear;
            if (near && !knock.close) {
                knock.closeAt = now;
                knock.spoiled = now - senseAt < 500;
            }
            if (near && (hand.v > config::kNearTouch || t.down || now - knock.closeAt > config::kKnockLongMs)) knock.spoiled = true;
            if (!near && knock.close) {
                hal::log("knock %d ms spoiled=%d", int(now - knock.closeAt), knock.spoiled);
                counted = !knock.spoiled;
            }
            knock.close = near;
            if (near && stage == 2) counted = !knock.shutAt;  // 待てずに、もう一度近づけた
        }
        if (knock.shutAt) {  // 閉まった戸は、手を離して少し待つと、また数え始める
            if (counted || knock.close) knock.shutAt = now;
            else if (now - knock.shutAt > 1500) knock.shutAt = 0;
            counted = false;
        }
    }
    if (counted && stage < 2) {
        hal::tone(config::kSpoonHz, 90);
        knock.lastAt = now;
        ++stage;
    } else if (counted) {
        hal::tone(150, 220);
        knock.shutAt = knock.lastAt = now;
        stage = 0;
    } else if (stage == 1 && now - knock.lastAt > 4000) {
        stage = 0;  // 1回だけなら、そのうち忘れる
    } else if (stage == 2 && !knock.close && now - knock.lastAt > config::kKnockWaitMs) {
        stage = 3;
        stageAt = now;
    }
    bool waiting = stage == 2;
    float wait = waiting ? std::min(1.0f, (now - knock.lastAt) / float(config::kKnockWaitMs)) : 0;
    knock.open = toward(knock.open, stage == 3 ? 1 : 0.1f * wait, dt / (stage == 3 ? 1000.0f : 500.0f));
    gauge = stage == 3 ? 1 : stage / 3.0f + wait / 3;
    uint32_t since = now - knock.lastAt;
    drawPicture(hal::Picture::Harbor);
    lowerPicture();
    drawDoor(knock.open, kLower, knock.lastAt && since < 260 ? int(sinf(since / 20.0f) * 3) : 0);
    for (int i = 0; i < stage && stage < 3; ++i) {  // 叩いた数だけ、波紋が残る
        float r = 14 + i * 12 + (i == stage - 1 ? std::min(1.0f, since / 300.0f) * 4 : 4);
        for (int w = 0; w < 2; ++w) g->drawEllipse(250, 212, int(r) + w, int(r * 0.4f) + w, rgb(70, 130, 190));
    }
    taleLed(knock.shutAt ? rgb(120, 60, 0) : dim(rgb(255, 190, 90), gauge));
    return stage == 3 && now - stageAt > 1300;
}
// 仕掛けを解いた後の会話で、開いた戸を見せる
void changeTable(hal::Picture p) {
    if (p == hal::Picture::Harbor && trialDone(4)) drawDoor(1, -picturePan(p), 0);
}

#include "dark_play.h"

bool playTrial(uint32_t dt) {
    switch (trial().play) {
        case Play::Kite: return playKite(dt);
        case Play::Glow: return playGlow(dt);
        case Play::Whale: return playWhale(dt);
        case Play::Star: return playStar(dt);
        case Play::Warm: return playWarm(dt);
        case Play::Reply: return playReply(dt);
        case Play::Eclipse: return playEclipse(dt);
        case Play::Rain: return playRain(dt);
        case Play::Train: return playTrain(dt);
        case Play::Road: return playRoad(dt);
        case Play::Boat: return playBoat(dt);
        case Play::Gate: return playGate(dt);
        case Play::Signal: return playSignal(dt);
        case Play::Frogs: return playFrogs(dt);
        case Play::Crossing: return playCrossing(dt);
        case Play::Line: return playLine(dt);
        case Play::Sail: return playSail(dt);
        case Play::Tide: return playTide(dt);
        case Play::Bow: return playBow(dt);
        case Play::Hush: return playHush(dt);
        case Play::Knock: return playKnock(dt);
        case Play::Level: return playLevel(dt);
        case Play::Erase: return playErase(dt);
        case Play::Lens: return playLens(dt);
        case Play::Object: return playObject(dt);
        case Play::Out: return playOut(dt);
        case Play::Seat: return playSeat(dt);
        case Play::Hide: return playHide(dt);
        case Play::Eaves: return playEaves(dt);
        case Play::Chorus: return playChorus(dt);
        case Play::Parting: return playParting(dt);
        case Play::Shine: return playShine(dt);
        case Play::Latch: return playLatch(dt);
        case Play::Push: return playPush(dt);
        case Play::Freeze: return playFreeze(dt);
        case Play::Dodge: return playDodge(dt);
        case Play::Carry: return playCarry(dt);
        case Play::Fade: return playFade(dt);
        case Play::Breath: return playBreath(dt);
        case Play::Apart: return playApart(dt);
        case Play::Absent: return playAbsent(dt);
    }
    return false;
}

// ---------------------------------------------------------------- 進行
void moveTo(At next) {
    if (at == At::Trial) closeSense();
    at = next;
    atSince = pageAt = hal::now();
    page = 0;
    hal::log("tale %d at %d trial %d", taleIndex, int(at), trialIndex);
}
void talk(const Page* pages, int n, Then next) {
    moveTo(At::Talk);
    talkPages = pages;
    talks = n;
    then = next;
}
void enterTrial() {
    moveTo(At::Trial);
    byTouch = false;
    hintsSeen = hintNext = 0;
    notePages = nullptr;
    gauge = asleep = 0;
    stage = 0;
    stageAt = hal::now();
    yaw = 0;
    memset(rubbed, 0, sizeof(rubbed));
    openSense();
}
void openTrial(int i) {
    trialIndex = i;
    if (trial().befores) talk(trial().before, trial().befores, Then::Trial);
    else enterTrial();
}
void advance() {
    const Tale& s = tale();
    int done = 0, next = -1;
    for (int i = 0; i < s.count; ++i) {
        if (trialDone(i)) ++done;
        else if (next < 0) next = i;
    }
    if (next < 0) {
        bool clock = taleIndex == 1;  // 途中で時計が０時に変わる
        talk(s.ending, clock ? midnight::kMidnightPage : s.endings,
             clock ? Then::Change : taleIndex == kLights ? Then::Choice : taleIndex == kLoudness ? Then::Record : Then::Card);
    } else if (next < s.shelf) {
        if (done == 2 && !(extraBits & kWondered)) {
            setExtra(extraBits | kWondered);
            talk(post::kWonder, 1, Then::Advance);
        } else {
            moveTo(At::Shelf);
        }
    } else {
        openTrial(next);
    }
}
void solveTrial() {
    setExtra(extraBits | uint64_t(1) << (taleShift(taleIndex) + trialIndex));
    hal::log("solved %d", trialIndex);
    if (trial().play == Play::Reply) advance();
    else moveTo(At::Solved);
}
void startTale(int i, bool fresh) {
    taleIndex = i;
    asking = -1;
    menuPage = i / 4;
    trialIndex = 0;
    if (fresh) setExtra(extraBits & ~taleMask(i) & ~(i == 0 ? kWondered : 0));
    at = At::Talk;
    go(Scene::Tale);
    if (extraBits & taleMask(i)) advance();
    else talk(i == kLights && (extraBits & kNoted) ? lights::kOpeningAgain : tale().opening, tale().openings, Then::Advance);  // 記録した人には、判定機が気づく
}

constexpr Rect kClueButton = {156, 8, 44, 32}, kBulbButton = {208, 8, 44, 32}, kTouchButton = {70, 46, 180, 28};

void drawTaleBar() {
    drawBack();
    if (trial().befores) {
        drawBack(kClueButton, "");
        g->drawRect(168, 17, 20, 14, kText);
        g->drawLine(168, 17, 178, 25, kText);
        g->drawLine(187, 17, 178, 25, kText);
        drawBack(kBulbButton, "");
        g->fillSmoothCircle(230, 21, 7, hintsSeen < 2 ? kGold : kLightGray);
        g->fillRect(227, 28, 7, 5, kText);
    }
    const int n = 5;  // 五つの手紙、五つの証明
    if (taleIndex >= 2) g->fillRoundRect(260, 15, 57, 18, 5, kUiBg);  // 明るい絵の上でも見えるように
    for (int i = 0; i < n; ++i) {
        if (trialDone(i)) g->fillCircle(268 + i * 10, 24, 3, kGold);
        else g->drawCircle(268 + i * 10, 24, 3, kLightGray);
    }
}

void readNote(const Page* pages, int n) {
    notePages = pages;
    notes = n;
    page = 0;
    pageAt = hal::now();
}

void tickTrial() {
    uint32_t now = hal::now();
    if (notePages) {
        if (!byTouch) trackYaw(hal::accel());  // 読んでいる間に体が回っても、向きを見失わない
        if (!dialog(notePages, notes)) return;
        notePages = nullptr;
        openSense();
        return;
    }
    uint32_t dt = std::min<uint32_t>(now - tickedAt, 200);
    tickedAt = now;
    if (playTrial(dt)) {
        solveTrial();
        return;
    }
    drawTaleBar();
    const Play p = trial().play;
    bool unable = darkRoom() || (p == Play::Gate && !sense.nfc && !stage) ||
                  ((p == Play::Signal || p == Play::Tide) && (!sense.camera || eye.dark) && stage < 3 && now - atSince > 2500);
    unable = unable || (usesCamera(p) && (!sense.camera || eye.dark) && !stage && now - atSince > 2500);
    const bool screenOnly = p == Play::Erase || p == Play::Push;  // 初めから、画面だけで解く
    bool offer = trial().befores && !byTouch && !screenOnly && (hintsSeen >= 2 || unable);
    Rect touchButton = kTouchButton;
    if (p == Play::Eclipse || p == Play::Out) touchButton.y = 196;  // 太陽や灯りに重ねない
    if (p == Play::Seat) touchButton.y = 150;
    if (offer) drawButton(touchButton, p == Play::Line ? station::kOneByOne : extra::kByTouch, kFontUiS);
    if (byTouch) {
        g->setFont(kFontUiS);
        const char* help = extra::kTouchHelp[int(trial().play)];
        int w = g->textWidth(help) + 16;
        g->fillRoundRect(160 - w / 2, 214, w, 22, 5, kUiBg);
        g->setTextColor(kText);
        centered(help, 217);
    }
    if (tapped(kBackButton)) {
        if (tale().shelf > trialIndex) moveTo(At::Shelf);
        else go(Scene::Extras);
        return;
    }
    if (!trial().befores) return;
    if (tapped(kClueButton)) {
        readNote(trial().before, trial().befores);
    } else if (tapped(kBulbButton)) {
        int i = hintsSeen < 2 ? hintsSeen++ : (hintNext = !hintNext, !hintNext);
        hintPage = {tale().guide, trial().hints[i], trial().before[trial().befores - 1].picture};
        readNote(&hintPage, 1);
    } else if (offer && tapped(touchButton)) {
        byTouch = true;
        gauge = 0;
        stage = 0;
        yaw = 0;
        atSince = now;
        openSense();
    }
}

// 届いていない手紙の並ぶ棚。好きな順に選ぶ
void tickShelf() {
    drawPicture(hal::Picture::PostInside);
    shade(0, 240);
    drawBack();
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    centered(post::kNext, 50);
    for (int i = 0; i < tale().shelf; ++i) {
        const Rect r = {24, 74 + i * 40, 272, 34};
        bool done = trialDone(i);
        g->fillRoundRect(r.x, r.y, r.w, r.h, 4, done ? rgb(74, 70, 66) : kPaper);
        g->setFont(kFontUiS);
        g->setTextColor(done ? kLightGray : kInk);
        g->drawString(tale().trials[i].name, r.x + 14, r.y + 9);
        if (done) {  // 消印
            g->drawCircle(r.x + r.w - 24, r.y + 17, 12, kRed);
            g->drawCircle(r.x + r.w - 24, r.y + 17, 9, kRed);
        } else if (pressed(r)) {
            hal::tone(700, 25);
            openTrial(i);
            return;
        }
    }
    if (pressed(kBackButton)) {
        hal::tone(500, 25);
        go(Scene::Extras);
    }
}

void drawTitleCard() {
    g->setFont(kFontM);
    g->setTextColor(kText);
    if (g->textWidth(tale().title) > 312) g->setFont(kFontUiS);
    centered(tale().title, 176);
    g->setFont(kFontUiS);
    g->setTextColor(kGold);
    centered((std::string("Story by ") + tale().author).c_str(), 208);
}

// 影のある物語の終わり
void drawDarkCard(uint32_t t) {
    static int knocks;
    if (taleIndex == kLights) {
        drawPicture(hal::Picture::Town);
        shade(160, 80);
        shade(176, 64);
        shade(184, 50);
        if (t > 2000) drawTitleCard();
        taleLed(dim(rgb(255, 190, 60), std::max(0.0f, 1 - t / 7000.0f) * 0.6f));
    } else if (taleIndex == kVillage) {  // 最後の文だけが残り、灯りがゆっくり消える
        g->fillScreen(rgb(0, 0, 0));
        const Page& last = tale().ending[tale().endings - 1];
        g->setFont(kFontM);
        g->setTextColor(rgb(196, 190, 176));
        drawWrapped(last.text, 22, 62, 276, 30, 1000);
        if (t > 6000) drawTitleCard();
        taleLed(dim(kDullGold, std::max(0.0f, 1 - t / 7500.0f)));
    } else if (taleIndex == kDoorway) {  // 真っ暗な中で、コン、コン
        g->fillScreen(rgb(0, 0, 0));
        if (t < 200) knocks = 0;
        if (knocks < 2 && t > 1300 + knocks * 520u) {
            hal::tone(104, 70);
            ++knocks;
        }
        if (t > 4500) drawTitleCard();
        taleLed(0);
    } else {
        drawTwoRecords(36, 110);
        if (t > 2500) drawTitleCard();
        taleLed(dim(rgb(190, 190, 180), std::max(0.0f, 1 - t / 7000.0f) * 0.4f));
    }
}

void tickCard() {
    uint32_t t = hal::now() - atSince;
    if (taleIndex == 0) {
        drawPicture(hal::Picture::PostDawn);
        shade(136, 104);
        if (t < 5500) {
            g->setFont(kFontM);
            g->setTextColor(kText);
            if (t > 800) centered(post::kReport[0], 160);
            if (t > 2200) centered(post::kReport[1], 192);
        } else {
            drawTitleCard();
        }
        taleLed(dim(rgb(90, 140, 220), std::min(1.0f, t / 4000.0f) * 0.6f));
    } else if (taleIndex >= 4) {
        drawDarkCard(t);
    } else {  // 音を鳴らさず、静かに終わる
        drawPicture(taleIndex == 1 ? hal::Picture::CitySleep : taleIndex == 2 ? hal::Picture::StationClear : hal::Picture::Breakfast);
        shade(160, 80);
        if (taleIndex == 1) drawClock("00:00");
        if (t > 2500) drawTitleCard();
        taleLed(dim(rgb(255, 190, 90), std::max(0.0f, 1 - t / 7000.0f) * 0.7f));
    }
    if (t > 8000) drawNext();
    if (t > 8000 && hal::touch().pressed) {
        setExtra((extraBits & ~taleMask(taleIndex) & ~(taleIndex == 0 ? kWondered : 0)) | taleCleared(taleIndex));
        go(Scene::Extras);
    }
}

// 23時59分から０時へ。町の明かりが消えて、星が見える
void tickChange() {
    uint32_t t = hal::now() - atSince;
    drawMixed(hal::Picture::City, hal::Picture::CitySleep, std::max(0.0f, std::min(1.0f, (float(t) - 1800) / 2600)));
    drawClock(t < 1500 ? "23:59" : "00:00");
    taleLed(t < 1500 ? (t / 500 % 2 ? 0 : rgb(160, 160, 160)) : dim(rgb(255, 190, 90), std::min(1.0f, (t - 1500) / 2000.0f) * 0.7f));
    if (t > 5200) talk(tale().ending + midnight::kMidnightPage, tale().endings - midnight::kMidnightPage, Then::Card);
}

// 体を手で持つ仕掛け
bool heldPlay(Play p) {
    return p == Play::Whale || p == Play::Star || p == Play::Road || p == Play::Bow || p == Play::Level || p == Play::Eaves ||
           p == Play::Carry || p == Play::Breath;
}
void enterRecord() {
    moveTo(At::Record);
    startRecord();
}
// 影のある物語では、明るい音を鳴らさない。低い音を1つだけか、無音
void darkSolved() {
    switch (trial().play) {
        case Play::Level: case Play::Erase: case Play::Lens: case Play::Object: hal::tone(196, 140); break;  // 判を押す
        case Play::Hide: case Play::Eaves: hal::tone(165, 160); break;
        case Play::Shine: hal::tone(988, 420); break;    // モニターが目を覚ます
        case Play::Latch: hal::tone(1760, 30); break;    // カチリ
        case Play::Carry: case Play::Apart: hal::tone(147, 300); break;
        default: break;
    }
}
// 規則にない操作を記録するか。どちらを選んでも、正しいとも間違いとも言わない
constexpr uint32_t kDarkGlow = rgb(18, 22, 28);  // 灯りを消した部屋での、判定機の画面の光
void tickChoice() {
    constexpr Rect kYes = {14, 178, 142, 38}, kNo = {164, 178, 142, 38};
    drawPicture(hal::Picture::Office, 240);
    drawDarkOffice(0, 240);
    const Page& last = tale().ending[tale().endings - 1];
    g->fillRect(0, 60, 320, 104, kPanel);
    g->setFont(kFontM);
    g->setTextColor(kText);
    drawWrapped(last.text, 14, 74, 294, lineHeight(), 1000);
    drawButton(kYes, lights::kRecord);
    drawButton(kNo, lights::kNoRecord);
    taleLed(kDarkGlow);
    if (hal::now() - atSince < 300) return;
    bool yes = pressed(kYes), no = pressed(kNo);
    if (!yes && !no) return;
    hal::tone(yes ? 196 : 131, 140);
    setExtra(yes ? extraBits | kNoted : extraBits & ~kNoted);
    if (yes) talk(lights::kNoted, extra::count(lights::kNoted), Then::Card);
    else talk(lights::kUnnoted, extra::count(lights::kUnnoted), Then::Card);
}

void tickTale() {
    switch (at) {
        case At::Talk: {
            Pic pic = talkPages[page].picture;
            bool guide = !strcmp(talkPages[page].who, tale().guide);
            hushed = taleIndex == kVillage && then == Then::Card && page + 1 == size_t(talks);  // 十二戸は、音を鳴らさずに終わる
            bool over = dialog(talkPages, talks);
            hushed = false;
            if (pic == Pic::City || pic == Pic::CitySleep) drawClock(pic == Pic::City ? "23:59" : "00:00");
            if (taleIndex == 1 && at == At::Talk) {  // ヨハは黄色くゆっくり、市時計は白く規則正しく光る
                uint32_t now = hal::now();
                taleLed(guide ? dim(rgb(200, 150, 30), 0.35f + 0.3f * sinf(now / 700.0f)) : now / 500 % 2 ? rgb(80, 80, 80) : 0);
            } else if (taleIndex >= 4) {
                const char* who = talkPages[page].who;
                static const Page* shown;
                if (shown != &talkPages[page] && at == At::Talk) {  // モニターの「ピッ」
                    shown = &talkPages[page];
                    if (taleIndex == kDoorway && !strcmp(who, extra::kMonitor)) hal::tone(1319, 60);
                }
                constexpr uint32_t kGlow[] = {rgb(60, 44, 12), rgb(50, 38, 14), rgb(20, 34, 48), rgb(34, 38, 42)};
                bool lit = taleIndex == kDoorway ? *who : taleIndex == kLoudness ? !strcmp(who, extra::kScreen) : guide;
                taleLed(!lit ? 0 : taleIndex == kLights && trialDone(4) ? kDarkGlow : kGlow[taleIndex - 4]);
            } else {
                taleLed(guide ? rgb(60, 40, 16) : 0);
            }
            if (!over) break;
            switch (then) {
                case Then::Advance: advance(); break;
                case Then::Trial: enterTrial(); break;
                case Then::Change: moveTo(At::Change); break;
                case Then::Card: moveTo(At::Card); break;
                case Then::Choice: moveTo(At::Choice); break;
                case Then::Record: enterRecord(); break;
            }
            break;
        }
        case At::Shelf:
            taleLed(0);
            tickShelf();
            break;
        case At::Trial: tickTrial(); break;
        case At::Solved: {  // 解けた瞬間の画面のまま、ひと呼吸おく
            static constexpr Note kSolved[] = {{523, 110}, {659, 110}, {784, 260}};
            uint32_t t = hal::now() - atSince;
            if (page == 0) {
                page = 1;
                if (taleIndex < 4) play(kSolved);
                else darkSolved();
            }
            if (taleIndex < 4) tickTune();
            constexpr uint32_t kGlow[] = {rgb(255, 200, 90), rgb(255, 200, 90), rgb(255, 200, 90), rgb(255, 200, 90),
                                          rgb(255, 190, 60), kDullGold, kPaleGlow, rgb(190, 190, 176)};
            taleLed(trial().play == Play::Dodge ? rgb(200, 0, 0) : dim(kGlow[taleIndex], 1 - t / 1300.0f));
            if (t < 1300) break;
            // 体を持って回す仕掛けの後は、首がずれていれば正面に戻す
            if (heldPlay(trial().play)) homeCheck = true;
            talk(trial().after, trial().afters, Then::Advance);
            break;
        }
        case At::Change: tickChange(); break;
        case At::Card: tickCard(); break;
        case At::Choice: tickChoice(); break;
        case At::Record:
            if (tickRecord()) talk(loudness::kLast, extra::count(loudness::kLast), Then::Card);
            break;
    }
}
// 体を手で持つ仕掛けの途中か。その間は、首を動かさず、支える指で早送りもしない
bool taleHeld() {
    if (cur != Scene::Tale || (at != At::Trial && at != At::Solved)) return false;
    Play p = trial().play;
    return heldPlay(p) ? at == At::Solved || !byTouch : at == At::Solved;
}

// ---------------------------------------------------------------- 物語を選ぶ画面
// 物語の表紙を縮めたもの。絵を開いている間は指に気づけないので、縮めた絵を全部とっておき、開くのは1コマに1枚だけにする
constexpr int kThumbW = 71, kThumbH = 40;
void drawThumb(int i, int x, int y, bool& opened) {
    static LGFX_Sprite* kept;
    static bool ready[extra::kTaleCount];
    if (!kept) {
        kept = new LGFX_Sprite;
        kept->setColorDepth(16);
        kept->setPsram(true);
        kept->createSprite(kThumbW, kThumbH * extra::kTaleCount);
    }
    auto* to = static_cast<uint16_t*>(kept->getBuffer());
    if (!to) return;
    to += i * kThumbW * kThumbH;
    if (!ready[i] && !opened) {
        opened = true;
        const auto* from = reinterpret_cast<const uint16_t*>(openPicture(extra::kTales[i].cover));
        if (!from) return;
        for (int j = 0; j < kThumbW * kThumbH; ++j) to[j] = from[j / kThumbW * 320 / kThumbW * 320 + j % kThumbW * 320 / kThumbW];
        ready[i] = true;
    }
    if (!ready[i]) return;
    for (int j = 0; j < kThumbH; ++j) memcpy(row(y + j) + x * 2, to + j * kThumbW, kThumbW * 2);
}
void tickExtras() {
    g->fillScreen(kUiBg);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(extra::kMenuHelp, 164, 16);
    g->setTextDatum(textdatum_t::top_left);
    drawBack();
    constexpr int kPerPage = 4, kPages = (extra::kTaleCount + kPerPage - 1) / kPerPage;
    constexpr Rect kTurn = {258, 8, 54, 32};  // 次の4つ
    drawBack(kTurn, "");
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    g->drawString((std::to_string(menuPage + 1) + "/" + std::to_string(kPages)).c_str(), kTurn.x + 8, 16);
    g->fillTriangle(298, 18, 298, 30, 305, 24, kGold);
    if (asking < 0 && pressed(kTurn)) {
        menuPage = (menuPage + 1) % kPages;
        return;
    }
    bool opened = false;
    for (int i = menuPage * kPerPage; i < std::min(extra::kTaleCount, (menuPage + 1) * kPerPage); ++i) {
        const Tale& s = extra::kTales[i];
        const Rect r = {8, 44 + i % kPerPage * 49, 304, 46};
        g->fillRoundRect(r.x, r.y, r.w, r.h, 6, rgb(34, 38, 48));
        drawThumb(i, r.x + 3, r.y + 3, opened);
        g->setFont(kFontUiS);
        if (extraBits & taleCleared(i)) {  // 読み終えた印は、絵の隅に
            int w = g->textWidth(extra::kCleared) + 8;
            g->fillRoundRect(r.x + 74 - w, r.y + 25, w, 18, 4, kGold);
            g->setTextColor(kInk);
            g->drawString(extra::kCleared, r.x + 78 - w, r.y + 26);
        }
        g->setTextColor(kGold);  // 作者は右下。題名が2行でも、2行目は短い
        std::string by = std::string("by ") + s.author;
        g->drawString(by.c_str(), r.x + r.w - 7 - g->textWidth(by.c_str()), r.y + 25);
        g->setFont(kFontS);
        g->setTextColor(kText);
        std::string title = static_cast<const char*>(s.title);
        constexpr int kTitleW = 218;
        if (!spaced() && g->textWidth(title.c_str()) > kTitleW) std::replace(title.begin(), title.end(), ' ', '\n');
        drawWrapped(title.c_str(), r.x + 81, r.y + 4, kTitleW, 19, 1000);
        if (asking < 0 && pressed(r)) {
            if (extraBits & taleMask(i)) {
                asking = i;
                pageAt = hal::now();
            } else {
                startTale(i, true);
            }
            return;
        }
    }
    if (asking >= 0) {  // 途中の記録がある
        shade(0, 240);
        g->fillRect(0, 186, 320, 54, kPanel);
        g->drawFastHLine(0, 186, 320, kGold);
        drawButton(kContinueButton, ui::kContinue);
        drawBack(kNewButton, ui::kNewGame);
        if (hal::now() - pageAt < 200) return;
        bool more = pressed(kContinueButton), fresh = pressed(kNewButton);
        if (more || fresh) startTale(asking, fresh);
        else if (hal::touch().pressed) asking = -1;
        return;
    }
    if (backTo(Scene::Title)) return;
}

void skipTale() {
    switch (at) {
        case At::Talk:
            if (then == Then::Trial) enterTrial();
            else if (then == Then::Advance) advance();
            else if (then == Then::Record) enterRecord();
            else moveTo(then == Then::Change ? At::Change : then == Then::Choice ? At::Choice : At::Card);
            break;
        case At::Shelf:
            for (int i = 0; i < tale().shelf; ++i) {
                if (!trialDone(i)) {
                    openTrial(i);
                    break;
                }
            }
            break;
        case At::Trial: solveTrial(); break;
        case At::Change: talk(tale().ending + midnight::kMidnightPage, tale().endings - midnight::kMidnightPage, Then::Card); break;
        case At::Choice: talk(lights::kUnnoted, extra::count(lights::kUnnoted), Then::Card); break;
        case At::Record:
            closeSense();
            talk(loudness::kLast, extra::count(loudness::kLast), Then::Card);
            break;
        default: break;
    }
}
