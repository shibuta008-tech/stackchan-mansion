// AI が書いた2つの物語を遊ぶ部分。文は src/extra.h。
// 画面を描く道具などを共用するので、game.cpp の無名の名前空間の中から読み込む。

using extra::Play;
using extra::Tale;
using extra::Trial;
namespace post = extra::post;
namespace midnight = extra::midnight;

enum class At { Talk, Shelf, Trial, Solved, Change, Card };  // 物語のどこにいるか
enum class Then { Advance, Trial, Change, Card };            // 会話が終わったら進む先
At at;
Then then;
int taleIndex, trialIndex;
int asking = -1;            // 続きからか、はじめからかを聞いている物語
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

void closeSense() {
    hal::micEnd();
    hal::nearEnd();
    ear.on = false;
    taleLed(0);
}
void openSense() {
    closeSense();
    senseAt = tickedAt = hal::now();
    ear = {};
    hand = {};
    hand.base = 2047;
    Play p = trial().play;
    if (!byTouch && (p == Play::Glow || p == Play::Boat)) hal::nearBegin();
    yawAt = yawStillAt = hal::now();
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

void listen() {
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
        if (ear.noise < 0) ear.noise = std::min<float>(c.rms, config::kBreathMinRms / 2);
        ++all;
        if (c.rms >= std::max<float>(config::kBreathMinRms, ear.noise * config::kBreathOverNoise)) {
            ++loud;
            ear.noise += (c.rms - ear.noise) * 0.002f;  // うるさい部屋には、少しずつ慣れる
        } else {
            ear.noise += (c.rms - ear.noise) * (c.rms < ear.noise ? 0.2f : 0.02f);
        }
    }
    if (loud) ear.loudAt = now;
    if (all && loud * 10 >= all * 4) ear.windAt = now;
}

void feelHand(float touched) {
    uint32_t now = hal::now();
    float to = touched;
    if (!byTouch) {
        int n = hal::nearness();
        if (now - senseAt > 200) hand.base = std::min(hand.base, n);  // 測り始めの値は使わない
        to = std::min(1.0f, sqrtf(std::max(0, n - hand.base) / 1500.0f));
    }
    hand.v += (to - hand.v) * 0.4f;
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
bool darkRoom() { return trial().play == Play::Eclipse && !stage && hal::now() - atSince > 700 && hal::ambient() < config::kEclipseMinLux && gauge <= 0; }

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
        talk(s.ending, clock ? midnight::kMidnightPage : s.endings, clock ? Then::Change : Then::Card);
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
    setExtra(extraBits | 1u << (taleShift(taleIndex) + trialIndex));
    hal::log("solved %d", trialIndex);
    if (trial().play == Play::Reply) advance();
    else moveTo(At::Solved);
}
void startTale(int i, bool fresh) {
    taleIndex = i;
    asking = -1;
    if (fresh) setExtra(extraBits & ~(63u << taleShift(i)) & ~(i == 0 ? kWondered : 0));
    at = At::Talk;
    go(Scene::Tale);
    if (extraBits >> taleShift(i) & 63) advance();
    else talk(tale().opening, tale().openings, Then::Advance);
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
    bool offer = trial().befores && !byTouch && (hintsSeen >= 2 || darkRoom());
    Rect touchButton = kTouchButton;
    if (trial().play == Play::Eclipse) touchButton.y = 196;  // 太陽に重ねない
    if (offer) drawButton(touchButton, extra::kByTouch, kFontUiS);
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
    } else {  // 音を鳴らさず、静かに終わる
        drawPicture(hal::Picture::CitySleep);
        shade(160, 80);
        drawClock("00:00");
        if (t > 2500) drawTitleCard();
        taleLed(dim(rgb(255, 190, 90), std::max(0.0f, 1 - t / 7000.0f) * 0.7f));
    }
    if (t > 8000) drawNext();
    if (t > 8000 && hal::touch().pressed) {
        setExtra((extraBits & ~(63u << taleShift(taleIndex)) & ~(taleIndex == 0 ? kWondered : 0)) | taleCleared(taleIndex));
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

void tickTale() {
    switch (at) {
        case At::Talk: {
            Pic pic = talkPages[page].picture;
            bool guide = !strcmp(talkPages[page].who, tale().guide);
            bool over = dialog(talkPages, talks);
            if (pic == Pic::City || pic == Pic::CitySleep) drawClock(pic == Pic::City ? "23:59" : "00:00");
            if (taleIndex == 1 && at == At::Talk) {  // ヨハは黄色くゆっくり、市時計は白く規則正しく光る
                uint32_t now = hal::now();
                taleLed(guide ? dim(rgb(200, 150, 30), 0.35f + 0.3f * sinf(now / 700.0f)) : now / 500 % 2 ? rgb(80, 80, 80) : 0);
            } else {
                taleLed(guide ? rgb(60, 40, 16) : 0);
            }
            if (!over) break;
            switch (then) {
                case Then::Advance: advance(); break;
                case Then::Trial: enterTrial(); break;
                case Then::Change: moveTo(At::Change); break;
                case Then::Card: moveTo(At::Card); break;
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
                play(kSolved);
            }
            tickTune();
            taleLed(dim(rgb(255, 200, 90), 1 - t / 1300.0f));
            if (t < 1300) break;
            // 体を持って回す仕掛けの後は、首がずれていれば正面に戻す
            Play p = trial().play;
            if (p == Play::Whale || p == Play::Star || p == Play::Road) homeCheck = true;
            talk(trial().after, trial().afters, Then::Advance);
            break;
        }
        case At::Change: tickChange(); break;
        case At::Card: tickCard(); break;
    }
}
// 体を手で持つ仕掛けの途中か。その間は、首を動かさず、支える指で早送りもしない
bool taleHeld() {
    if (cur != Scene::Tale || (at != At::Trial && at != At::Solved)) return false;
    Play p = trial().play;
    return at == At::Solved || (!byTouch && (p == Play::Whale || p == Play::Star || p == Play::Road));
}

// ---------------------------------------------------------------- 物語を選ぶ画面
void drawThumb(hal::Picture p, int x, int y, int w, int h) {
    const auto* s = reinterpret_cast<const uint16_t*>(openPicture(p));
    if (!s) return;
    for (int j = 0; j < h; ++j) {
        auto* c = reinterpret_cast<uint16_t*>(row(y + j)) + x;
        const uint16_t* from = s + j * 320 / w * 320;
        for (int i = 0; i < w; ++i) c[i] = from[i * 320 / w];
    }
}
void tickExtras() {
    g->fillScreen(kUiBg);
    g->setFont(kFontUiS);
    g->setTextColor(kText);
    g->setTextDatum(textdatum_t::top_center);
    g->drawString(extra::kMenuHelp, 190, 16);
    g->setTextDatum(textdatum_t::top_left);
    drawBack();
    for (int i = 0; i < extra::kTaleCount; ++i) {
        const Tale& s = extra::kTales[i];
        const Rect r = {8 + i * 156, 50, 148, 182};
        g->fillRoundRect(r.x, r.y, r.w, r.h, 6, rgb(34, 38, 48));
        drawThumb(s.cover, r.x + 4, r.y + 4, r.w - 8, 86);
        g->setFont(kFontS);
        g->setTextColor(kText);
        drawWrapped(s.title, r.x + 2, r.y + 98, r.w - 3, 20, 1000);
        g->setFont(kFontUiS);
        g->setTextColor(kGold);
        g->drawString((std::string("by ") + s.author).c_str(), r.x + 6, r.y + 160);
        if (extraBits & taleCleared(i)) {
            int w = g->textWidth(extra::kCleared) + 12;
            g->fillRoundRect(r.x + r.w - w - 6, r.y + 156, w, 22, 5, kGold);
            g->setTextColor(kInk);
            g->drawString(extra::kCleared, r.x + r.w - w, r.y + 159);
        }
        if (asking < 0 && pressed(r)) {
            hal::tone(700, 25);
            if (extraBits >> taleShift(i) & 63) {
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
            else moveTo(then == Then::Change ? At::Change : At::Card);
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
        default: break;
    }
}
