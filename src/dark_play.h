// 影のある4つの物語（消灯係、十二戸、ノックのあとで、音量だけ、覚えている）の仕掛け。
// src/extra_play.h の途中から読み込む。共通の道具（drawMixed、feelHand、taleLed など）は、そちらにある。

namespace lights = extra::lights;
namespace village = extra::village;
namespace doorway = extra::doorway;
namespace loudness = extra::loudness;
constexpr int kLights = 4, kVillage = 5, kDoorway = 6, kLoudness = 7;  // kTales の中の番号

// 仕掛けの状態。センサーを使い始めるたびに、初めに戻す
struct {
    bool known, held, lifted, flag;
    float base, base2, v, v2, peak, low, sum;
    float avg[3];
    uint32_t at, msgAt, wrongAt, soundAt, lookAt;
    int n, x, y, dir;
} it;
uint8_t rubbed[4][7][24];       // 申請書の、こすった所。4つの行の数字や名前を、4ドットのマスに分けて 0-12
constexpr int kTrace = 72;
float trace[kTrace];            // グラフの、いまの線。負の数は、まだない所
int traced;
uint32_t traceAt;
constexpr int kHeard = 40;
float heardLevel[kHeard];       // 最後に記録した音の大きさ。電源を切ると消える

bool usesCamera(Play p) { return p == Play::Lens || p == Play::Hide || p == Play::Dodge || p == Play::Absent; }
bool usesNear(Play p) { return p == Play::Out || p == Play::Parting || p == Play::Apart; }
void resetDark() {
    it = {};
    memset(&eye, 0, sizeof(eye));
    std::fill(trace, trace + kTrace, -1.0f);
    traced = 0;
}

// ---------------------------------------------------------------- 共通の道具
float clamp01(float v) { return std::max(0.0f, std::min(1.0f, v)); }
void caption(const char* s, int y, uint32_t color = kText) {
    g->setFont(kFontUiS);
    int w = g->textWidth(s) + 16;
    g->fillRoundRect(160 - w / 2, y, w, 23, 5, kUiBg);
    g->setTextColor(color);
    centered(s, y + 4);
}
// 1点ずつ色を変える。fn は r,g,b（0-255）を書き換える
template <class F>
void recolor(int x0, int y0, int x1, int y1, F fn) {
    for (int y = std::max(0, y0); y < std::min(240, y1); ++y) {
        auto* c = reinterpret_cast<uint16_t*>(row(y));
        for (int x = std::max(0, x0); x < std::min(320, x1); ++x) {
            int v = __builtin_bswap16(c[x]), r = v >> 8 & 0xF8, gr = v >> 3 & 0xFC, b = v << 3 & 0xF8;
            fn(x, y, r, gr, b);
            c[x] = __builtin_bswap16(uint16_t((std::min(255, std::max(0, r)) >> 3) << 11 | (std::min(255, std::max(0, gr)) >> 2) << 5 | std::min(255, std::max(0, b)) >> 3));
        }
    }
}
// 人の形の影。足もと（座っているときは膝もと）の真ん中が (cx, bottom)、高さ h、濃さ a
struct Girth { float at, half; };  // 頭の上からの割合と、そこでの幅の半分
constexpr Girth kStanding[] = {{0.13f, 0.028f}, {0.17f, 0.03f}, {0.19f, 0.09f}, {0.23f, 0.125f}, {0.32f, 0.132f}, {0.5f, 0.122f},
                               {0.56f, 0.088f}, {0.75f, 0.078f}, {0.96f, 0.066f}, {1, 0.082f}};
constexpr Girth kSeated[] = {{0.27f, 0.07f}, {0.34f, 0.1f}, {0.4f, 0.22f}, {0.5f, 0.28f}, {0.75f, 0.31f}, {0.85f, 0.38f}, {1, 0.36f}};
template <size_t N>
void drawFigure(int cx, int bottom, int h, float a, uint32_t color, const Girth (&body)[N]) {
    if (a <= 0.02f) return;
    const bool seated = body == reinterpret_cast<const void*>(kSeated);
    const float hx = h * (seated ? 0.125f : 0.054f), hy = h * (seated ? 0.16f : 0.076f);
    const int top = bottom - h, wide = int(h * 0.4f) + 2, cr = color >> 16, cg = color >> 8 & 255, cb = color & 255;
    recolor(cx - wide, top, cx + wide + 1, bottom, [&](int x, int y, int& r, int& gr, int& b) {
        float dx = fabsf(x - cx), dy = y - top, t = dy / h;
        bool in = hypotf(dx / hx, (dy - hy) / hy) < 1;
        for (size_t i = 1; i < N && !in; ++i) {
            if (t < body[i - 1].at || t > body[i].at) continue;
            in = dx < h * (body[i - 1].half + (body[i].half - body[i - 1].half) * (t - body[i - 1].at) / (body[i].at - body[i - 1].at));
        }
        if (!seated && t > 0.56f && dx < h * 0.03f * (t - 0.5f)) in = false;  // 足の間
        if (!in) return;
        r += int((cr - r) * a);
        gr += int((cg - gr) * a);
        b += int((cb - b) * a);
    });
}
void readTilt(float& front, float& side) {  // 手前への傾きと、右が上がる傾き（度）
    hal::Accel a = hal::accel();
    front = atan2f(-a.z, std::max(0.2f, a.y)) * 180 / float(M_PI);
    side = atan2f(a.x, std::max(0.2f, a.y)) * 180 / float(M_PI);
}
float shakeNow() {  // 少し前までの平均と比べた、いまの揺れ（G）
    hal::Accel a = hal::accel();
    const float v[3] = {a.x, a.y, a.z};
    float d = 0;
    for (int i = 0; i < 3; ++i) {
        if (!it.flag) it.avg[i] = v[i];
        d += (v[i] - it.avg[i]) * (v[i] - it.avg[i]);
        it.avg[i] += (v[i] - it.avg[i]) * 0.2f;
    }
    it.flag = true;
    return sqrtf(d);
}
int gridX(int column) { return config::kCameraMirror ? kGridW - 1 - column : column; }  // 遊ぶ人から見て、左から何番目か
// カメラの映像を1枚調べる。明るさが落ち着いてから、新しい1枚が届いたときだけ true
bool look() {
    uint32_t now = hal::now();
    if (!sense.camera || now - eye.at < 90 || !hal::cameraReady()) return false;
    const uint8_t* f = hal::cameraFrame();
    if (!f) return false;
    eye.at = now;
    analyze(f);
    const auto* p = reinterpret_cast<const uint16_t*>(f);
    for (int i = 0; i < 60 * 80; ++i) {
        int x = i % 80;
        eye.view[i] = p[i / 80 * 4 * hal::kCamW + (config::kCameraMirror ? 79 - x : x) * 4];
    }
    if (now - senseAt < 1200) return false;
    it.peak = std::max(it.peak, float(camMean));
    eye.dark = it.peak < config::kSignalDark;
    return true;
}
// マイクの音の大きさ。200ミリ秒ぶんまとめて届くので、その平均を返す。届いたときだけ true
bool hear(float& level) {
    uint32_t now = hal::now();
    if (!ear.on) {  // 直前の音が鳴り終わってから聞き始める
        if (now - senseAt < 300) return false;
        ear.on = hal::micBegin();
        ear.noise = -1;
        senseAt = now;
        return false;
    }
    hal::MicChunk c;
    int sum = 0, n = 0;
    while (hal::micPoll(c)) {
        if (c.index < 15) continue;  // 動き始めは雑音が入る
        sum += c.rms;
        ++n;
    }
    if (!n) return false;
    level = float(sum) / n;
    if (ear.noise < 0) ear.noise = std::min(level, 80.0f);
    if (level < ear.noise * 1.5f + 20) ear.noise += (level - ear.noise) * (level < ear.noise ? 0.3f : 0.05f);
    return true;
}
// 掛けた時間だけ進み、やめると戻る
void charge(bool on, uint32_t dt, float up, float down) { gauge = toward(gauge, on ? 1 : 0, dt / (on ? up : down)); }

// ---------------------------------------------------------------- 消灯係
// 灯りの黄色だけを、消えた窓の色にする。k は 0（ついている）- 1（消えている）
void putOut(float k, int rows = 240) {
    if (k <= 0) return;
    recolor(0, 0, 320, rows, [k](int, int, int& r, int& gr, int& b) {
        int yellow = std::min(r, gr) - b;
        if (yellow < 24) return;
        float w = std::min(1.0f, yellow / 90.0f) * k;
        r += int((26 - r) * w);
        gr += int((28 - gr) * w);
        b += int((34 - b) * w);
    });
}
bool playLevel(uint32_t dt) {  // 水準器。机から離して、手の上で水平に保つ
    constexpr int kX = 160, kY = 138, kR = 54;
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool inHand = true;
    if (byTouch) {
        if (!it.known) it.v = 0.72f, it.v2 = 0.42f, it.known = true;
        int bx = kX + int(it.v * kR), by = kY + int(it.v2 * kR);
        if (t.pressed) it.held = hypotf(t.x - bx, t.y - by) < 32;
        if (!t.down) it.held = false;
        if (it.held) {
            it.v = (t.x - kX) / float(kR);
            it.v2 = (t.y - kY) / float(kR);
        }
        inHand = it.held;
    } else {
        float front, side;
        readTilt(front, side);
        if (!it.known) {
            it.known = true;
            it.base = std::max(-25.0f, std::min(5.0f, front));
            it.base2 = std::max(-6.0f, std::min(6.0f, side));
            it.at = now;
        }
        float shake = shakeNow();
        if (shake > config::kLiftG && !it.lifted) {
            it.lifted = true;
            hal::log("level lifted shake=%d/1000", int(shake * 1000));
        }
        if (shake > config::kDeskG) it.at = now;
        if (now - it.at > 2000) it.lifted = false;
        inHand = it.lifted;
        constexpr float kEdge = config::kLevelDeg / 0.32f;  // 泡が端に着く傾き
        it.v += ((side - it.base2) / kEdge - it.v) * 0.35f;
        it.v2 += (-(front - it.base) / kEdge - it.v2) * 0.35f;
    }
    float away = hypotf(it.v, it.v2), keep = away > 1 ? 1 / away : 1;
    bool level = inHand && away < 0.34f;
    charge(level, dt, byTouch ? 2500 : 4000, 2000);
    drawPicture(hal::Picture::Office);
    tint(14, 14, 14);
    g->fillSmoothCircle(kX, kY, kR + 9, rgb(20, 20, 22));
    g->fillSmoothCircle(kX, kY, kR + 5, rgb(214, 176, 70));
    g->fillSmoothCircle(kX, kY, kR, rgb(70, 62, 30));
    if (gauge > 0) g->fillArc(kX, kY, kR + 9, kR + 6, -90, -90 + 360 * gauge, kWhite);
    for (int r : {18, 19}) g->drawCircle(kX, kY, r, rgb(240, 220, 150));
    int bx = kX + int(it.v * keep * (kR - 13)), by = kY + int(it.v2 * keep * (kR - 13));
    g->fillSmoothCircle(bx, by, 12, level ? rgb(255, 250, 230) : rgb(226, 206, 120));
    g->fillSmoothCircle(bx - 4, by - 4, 3, kWhite);
    if (!byTouch && !inHand && now - senseAt > 3000) caption(lights::kOnDesk, 206);
    taleLed(dim(rgb(255, 250, 235), inHand ? 0.15f + 0.85f * clamp01(1 - away) : 0.1f));
    return gauge >= 1;
}

// 申請書。名前のほかは、消しても戻る
constexpr int kFormX = 40, kValueX = 190, kFormY = 52, kFormStep = 31;
int valueWidth(int i) {
    g->setFont(kFontM);
    return std::min<int>(96, g->textWidth(lights::kForm[i].value));
}
void drawForm(int y0, bool named) {
    const auto* paper = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Form));
    g->setTextColor(rgb(30, 27, 26));
    for (int i = 0; i < 4; ++i) {
        int y = kFormY + i * kFormStep + y0;
        if (y < 0) continue;
        g->setFont(kFontS);
        g->drawString(lights::kForm[i].label, kFormX, y + 4);
        g->drawFastHLine(kFormX, y + 27, 236, rgb(150, 146, 136));
        if (i == 0 && !named) continue;
        g->setFont(kFontM);
        g->drawString(lights::kForm[i].value, kValueX, y);
        if (at != At::Trial || !paper) continue;
        for (int j = 0; j < 7 * 4; ++j) {  // こすった分だけ、紙の色に戻す
            auto* c = reinterpret_cast<uint16_t*>(row(y - 1 + j));
            const uint16_t* from = paper + (y - 1 + j) * 320;
            for (int k = 0; k < 24 * 4; ++k) {
                int a = rubbed[i][j / 4][k / 4];
                if (!a) continue;
                int x = kValueX + k;
                uint16_t p = __builtin_bswap16(c[x]), q = __builtin_bswap16(from[x]);
                int r = (p >> 11) + ((q >> 11) - (p >> 11)) * a / 12, gr = (p >> 5 & 63) + ((q >> 5 & 63) - (p >> 5 & 63)) * a / 12;
                int b = (p & 31) + ((q & 31) - (p & 31)) * a / 12;
                c[x] = __builtin_bswap16(uint16_t(r << 11 | gr << 5 | b));
            }
        }
    }
}
bool playErase(uint32_t) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    if (!stage && t.down && t.y > 46) {
        if (t.pressed) it.x = t.x, it.y = t.y;
        int steps = int(hypotf(t.x - it.x, t.y - it.y) / 4);
        for (int s = 1; s <= steps; ++s) {
            int x = it.x + (t.x - it.x) * s / steps, y = it.y + (t.y - it.y) * s / steps;
            for (int i = 0; i < 4; ++i) {
                int top = kFormY + i * kFormStep;
                if (y < top - 2 || y > top + 29) continue;
                for (int j = 0; j < 7; ++j)
                    for (int k = 0; k < 24; ++k)
                        if (hypotf(kValueX + k * 4 + 2 - x, top + j * 4 + 2 - y) < 13) rubbed[i][j][k] = std::min(12, rubbed[i][j][k] + 1);
                if (i && x > kValueX - 10 && x < kValueX + valueWidth(i) + 10) it.held = true;
            }
        }
        if (steps) it.x = t.x, it.y = t.y;
    }
    if (!t.down) {
        if (it.held) {  // 数字は、指を離すと元に戻る
            it.held = false;
            it.msgAt = now;
            hal::tone(150, 160);
        }
        for (int i = 1; i < 4; ++i)
            for (auto& line : rubbed[i])
                for (auto& c : line) c = c > 2 ? c - 2 : 0;
    }
    int all = 0, done = 0, wide = std::max(1, valueWidth(0) / 4);
    for (int j = 1; j < 6; ++j)
        for (int k = 0; k < wide; ++k) ++all, done += rubbed[0][j][k] >= 9;
    if (!stage) gauge = done / (0.75f * all);
    if (!stage && gauge >= 1) {
        stage = 1;
        stageAt = now;
        memset(rubbed[0], 12, sizeof(rubbed[0]));
    }
    drawPicture(hal::Picture::Form);
    drawForm(0, true);
    for (int i = 0; i < int(std::min(1.0f, gauge) * 26); ++i) g->fillRect(kValueX - 4 + i * 37 % 92, kFormY + 24 + i * 13 % 9, 2 + i % 2, 1, rgb(120, 116, 108));
    if (it.msgAt && now - it.msgAt < 1800) caption(lights::kNeeded, 196);
    taleLed(dim(rgb(255, 210, 120), 0.5f - 0.4f * std::min(1.0f, gauge)));
    return stage && now - stageAt > 900;
}

// 判定機の目をふさぐ。カメラに映っているものが、窓の灯りにうっすら重なる
bool playLens(uint32_t dt) {
    constexpr int kTop = 46;
    uint32_t now = hal::now();
    auto t = hal::touch();
    drawPicture(hal::Picture::Window);
    if (byTouch) {
        if (t.pressed && t.y > kTop) it.held = true, it.y = t.y - int(gauge * 176);
        if (!t.down) it.held = false;
        if (it.held && !stage) gauge = clamp01((t.y - it.y) / 176.0f);
        else if (!stage) gauge = toward(gauge, 0, dt / 2500.0f);
        if (gauge >= 0.97f && !stage) stage = 1, stageAt = now;
        putOut(gauge * 0.7f);
        int lid = kTop + int((stage ? 1 : gauge) * (240 - kTop));
        if (lid > kTop) g->fillRect(0, 0, 320, lid, rgb(10, 10, 12));
        for (int i = 0; i < 17 && !stage; ++i) g->drawWideLine(i * 20, lid, i * 20 + (i - 8), lid + 9, 2, rgb(10, 10, 12));
        g->fillRect(0, std::max(0, lid - 3), 320, 3, rgb(214, 176, 70));
        taleLed(dim(rgb(255, 190, 50), 0.5f * (1 - gauge)));
        return stage && now - stageAt > 500;
    }
    bool fresh = look();
    if (fresh) {
        float limit = std::max(26.0f, it.peak * config::kLensDark);
        it.held = camMean < limit || (camDev < 4 && camMean < it.peak * 0.7f);
        if (!it.held && movingCells > 24) it.msgAt = now;
    }
    charge(it.held, dt, 2000, 700);
    if (sense.camera && now - senseAt > 600) {
        recolor(104, 58, 216, 173, [](int x, int y, int& r, int& gr, int& b) {
            if (std::min(r, gr) - b < 24) return;
            int v = luma(reinterpret_cast<const uint8_t*>(&eye.view[(y - 58) * 59 / 115 * 80 + (x - 104) * 79 / 112]));
            int k = 110 + std::min(146, v);
            r = r * k >> 8;
            gr = gr * k >> 8;
            b = b * k >> 8;
        });
    }
    putOut(gauge);
    if (it.msgAt && now - it.msgAt < 1200 && !it.held) caption(lights::kStillSeen, 206);
    taleLed(dim(rgb(255, 190, 50), 0.5f * (1 - gauge)));
    return gauge >= 1;
}

// 判定機が決めごとを読む。反対なら、5つの点が消える前に声を出す
bool playObject(uint32_t) {
    constexpr uint32_t kLead = 1800, kEach = 1000;
    constexpr Rect kTag = {98, 54, 124, 36};
    uint32_t now = hal::now();
    enum { Asking, Objected, SoBeIt, Passed };
    if (!it.known) it.known = true, it.at = now, it.n = Asking;
    uint32_t t = now - it.at;
    if (it.n == Asking) {
        if (!byTouch) listen(config::kObjectRms);
        bool voice = byTouch ? hit(kTag) : ear.on && ear.windAt > it.at;
        bool over = t > kLead + 5 * kEach;
        if (voice || over) {
            hal::log("motion %d voice=%d noise=%d", stage, voice, int(ear.noise));
            closeSense();
            it.n = voice ? (stage < 2 ? Objected : SoBeIt) : stage < 2 ? SoBeIt : Passed;
            it.flag = voice;
            it.at = now;
            t = 0;
            if (it.n != Passed) hal::tone(voice ? 123 : 98, 220);
        }
    } else if (t > (it.n == SoBeIt ? 2200u : 1600u)) {
        if (it.n == Passed) return true;
        stage = it.n == Objected ? stage + 1 : 0;
        it.n = Asking;
        it.at = senseAt = now;
        ear = {};
        t = 0;
    }
    gauge = stage / 3.0f;
    drawPicture(hal::Picture::Counter);
    shade(0, 240);
    g->fillRect(14, 104, 292, 62, rgb(240, 232, 212));
    g->drawRect(18, 108, 284, 54, rgb(40, 36, 32));
    g->setFont(kFontM);
    g->setTextColor(rgb(30, 27, 26));
    const char* motion = lights::kMotions[stage];
    bool two = spaced() ? g->textWidth(motion) > 270 : strchr(motion, '\n') != nullptr;
    drawWrapped(motion, 28, two ? 110 : 123, 270, 24, 1000);
    g->fillRoundRect(86, 176, 148, 24, 8, kUiBg);
    for (int i = 0; i < 5; ++i) {  // 1つずつ消えていく点
        bool on = it.n == Asking && t < kLead + (i + 1) * kEach;
        if (it.n == Passed || it.n == SoBeIt) on = false;
        int x = 160 + (i - 2) * 28;
        if (on) g->fillSmoothCircle(x, 188, 7, kGold);
        else g->drawCircle(x, 188, 7, kLightGray);
    }
    if (it.n == Objected || (it.n == SoBeIt && it.flag)) {  // 赤い印
        g->setFont(kFontM);
        int w = g->textWidth(lights::kObjection) + 26;
        for (int i = 0; i < 3; ++i) g->drawRoundRect(300 - w + i, 72 + i, w - 2 * i, 38 - 2 * i, 4, kRed);
        g->setTextColor(kRed);
        g->drawString(lights::kObjection, 313 - w, 79);
    }
    if (it.n == SoBeIt) caption(lights::kSoBeIt, 206);
    if (byTouch && it.n == Asking) drawButton(kTag, lights::kIObject);
    taleLed(it.n == Objected ? rgb(150, 20, 10) : it.n == SoBeIt ? 0 : dim(rgb(220, 170, 60), it.n == Passed ? 0.6f : 0.3f));
    return false;
}

// 表にない灯り。遊ぶ人がいる部屋の灯りを、本当に消す
bool playOut(uint32_t dt) {
    constexpr int kLampX = 160, kLampY = 66;
    uint32_t now = hal::now();
    auto t = hal::touch();
    // 絵の灯りは、いつでも指で押して消せる
    const bool onLamp = t.down && t.y > 42 && hypotf(t.x - kLampX, t.y - kLampY) < 50;
    bool dark = onLamp;
    if (!byTouch) {
        if (t.down) it.soundAt = now;  // 画面に触れている指を、影を作る手と取り違えない
        const bool touching = it.soundAt && now - it.soundAt < 800;
        float lux = hal::ambient();
        feelHand(0);
        bool hand1 = hand.v > config::kNearFelt;
        if (now - senseAt > 500 && gauge <= 0) it.peak = std::max(it.peak * (1 - dt / 30000.0f), lux);
        bool low = it.peak >= config::kEclipseMinLux && lux <= std::max<float>(config::kDarkFloor, it.peak * config::kRoomDark);
        dark = onLamp || (low && !hand1);
        if (hand1 && !touching && it.peak > 0 && lux < it.peak * 0.6f) it.msgAt = now;
        if (dark && gauge <= 0) hal::log("room out lamp=%d lux=%d/%d", onLamp, int(lux), int(it.peak));
    }
    charge(dark, dt, onLamp ? 2000 : 3000, 1500);
    drawMixed(hal::Picture::Office, hal::Picture::Home, gauge);
    if (gauge > 0) addLight(160, 142, 34, rgb(255, 200, 60), 0.5f * gauge);
    if (it.msgAt && now - it.msgAt < 1500 && !dark) caption(lights::kItIsHand, 206);
    taleLed(dark || gauge > 0 ? 0 : rgb(140, 100, 30));
    return gauge >= 1;
}

// ---------------------------------------------------------------- 十二戸
constexpr uint32_t kDullGold = rgb(120, 92, 36);
constexpr Spot kCushion[3] = {{78, 210}, {158, 210}, {238, 210}};  // 迎え、客、見送りの席
// 客の席。頭の真ん中に触れる。
// 指の幅で隣も少し反応するので、両端のどちらかより真ん中が強ければ、真ん中とみなす
bool playSeat(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    int h = 0;
    if (byTouch) {
        for (int i = 0; i < 3; ++i) if (onPicture() && abs(t.x - kCushion[i].x) < 40 && abs(t.y - kCushion[i].y) < 30) h = 1 << i;
    } else {
        int level[3];
        hal::headLevels(level);
        h = hal::head();
        if (level[1] > std::min(level[0], level[2])) h = 2;
        if (h != it.n) hal::log("seat %d,%d,%d -> %d", level[0], level[1], level[2], h);
        it.n = h;
    }
    if (!stage) {
        charge(h == 2, dt, 600, 900);  // 指が少し浮いても、すぐには消えない
        if (h & 5) it.dir = h, it.wrongAt = now;
        if (gauge >= 1) {
            stage = 1;
            stageAt = now;
            hal::tone(523, 120);
        }
    }
    drawPicture(hal::Picture::Altar);
    if (stage) tint(26, 26, 24);
    for (int i = 0; i < 3; ++i) {
        bool on = (h >> i & 1 || (i == 1 && gauge > 0)) && !stage, grey = it.wrongAt && now - it.wrongAt < 700 && it.dir >> i & 1;
        uint32_t c = stage && i == 1 ? kGold : grey ? rgb(120, 120, 120) : on ? rgb(250, 226, 160) : rgb(96, 82, 56);
        for (int k = 0; k < 2; ++k) g->drawRoundRect(kCushion[i].x - 39 + k, kCushion[i].y - 15 + k, 78 - 2 * k, 30 - 2 * k, 8, c);
        if (on && !grey) addLight(kCushion[i].x, kCushion[i].y, 42, rgb(255, 190, 90), 0.5f);
    }
    if (stage) {  // 客印
        addLight(kCushion[1].x, kCushion[1].y, 50, rgb(255, 180, 70), 0.6f);
        for (int r : {11, 12, 13}) g->drawCircle(kCushion[1].x, kCushion[1].y, r, kGold);
        g->fillSmoothCircle(kCushion[1].x, kCushion[1].y, 5, kGold);
    }
    taleLed(stage ? kDullGold : dim(kDullGold, h == 2 ? 0.6f : 0.2f));
    return stage && now - stageAt > 1100;
}

// 灯のない戸を隠す。右の家を、すき間の夜の色に溶かす
void fadeHouse(float k, int y0 = 0) {
    if (k <= 0) return;
    for (int y = 0; y < 196; ++y) {
        int at = y + y0;
        if (at < 0 || at >= 240) continue;
        auto* c = reinterpret_cast<uint16_t*>(row(at));
        int edge = y > 170 ? 196 - y : 26;
        for (int x = 168; x < 320; ++x) {
            float a = k * std::min(1.0f, (x - 168) / 16.0f) * edge / 26;
            int p = __builtin_bswap16(c[x]), q = __builtin_bswap16(c[154 + (x * 7 + y * 3) % 12]);
            int r = (p >> 11) + int(((q >> 11) - (p >> 11)) * a), gr = (p >> 5 & 63) + int(((q >> 5 & 63) - (p >> 5 & 63)) * a);
            int b = (p & 31) + int(((q & 31) - (p & 31)) * a);
            c[x] = __builtin_bswap16(uint16_t(r << 11 | gr << 5 | b));
        }
    }
}
bool playHide(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool good;
    if (byTouch) {
        if (!it.known) it.known = true, it.x = 78;  // 仕切り板は、灯のある家の前から始まる
        if (t.pressed) it.held = abs(t.x - it.x) < 74 && t.y > 60, it.y = t.x - it.x;
        if (!t.down) it.held = false;
        if (it.held) it.x = std::max(70, std::min(250, t.x - it.y));
        good = it.x >= 226;
    } else {
        if (look()) {
            float s[2] = {};
            for (int i = 0; i < kGridW * kGridH; ++i) {
                int x = gridX(i % kGridW);
                if (x < 7) s[0] += grid[i];
                if (x > 8) s[1] += grid[i];
            }
            for (int i = 0; i < 2; ++i) {
                float& v = i ? it.v2 : it.v;
                s[i] /= 7 * kGridH;
                v = it.known ? v + (s[i] - v) * 0.5f : s[i];
            }
            float ratio = (it.v2 + 6) / (it.v + 6);
            it.base = std::min(1.3f, std::max(it.base, ratio));  // 何も隠していないときの、左右の明るさの比
            if (!it.known) it.base = std::max(0.7f, it.base);
            it.known = true;
            bool was = it.held;
            it.held = it.v >= config::kSignalDark && ratio < it.base * config::kSideDark;
            if (it.held != was) hal::log("hide L=%d R=%d base=%d%%", int(it.v), int(it.v2), int(it.base * 100));
        }
        good = it.held;
    }
    charge(good, dt, 2200, 1800);
    drawPicture(hal::Picture::Homes);
    fadeHouse(gauge);
    if (byTouch) {
        for (int i = 0; i < 6; ++i) {
            g->fillRect(it.x - 72 + i * 24, 62, 23, 140, i % 2 ? rgb(88, 70, 50) : rgb(78, 62, 44));
            g->drawFastVLine(it.x - 72 + i * 24 + 8, 66, 130, rgb(66, 52, 38));
        }
        g->fillRect(it.x - 72, 84, 144, 8, rgb(58, 46, 34));
        g->fillRect(it.x - 72, 172, 144, 8, rgb(58, 46, 34));
    } else if (sense.camera) {
        for (int i = 0; i < 2; ++i) {  // 左右それぞれの明るさ
            int x = i ? 180 : 20;
            g->fillRoundRect(x, 216, 120, 12, 4, rgb(20, 20, 20));
            g->fillRoundRect(x + 2, 218, std::max(3, std::min(116, int((i ? it.v2 : it.v) * 0.8f))), 8, 3, rgb(220, 140, 60));
        }
    }
    taleLed(dim(kDullGold, 0.5f - 0.4f * gauge));
    return gauge >= 1;
}

// 軒の裏。体を後ろへ傾けて見上げると、十三枚目の札がある
constexpr int kTagX = 205, kTagY = 64;  // 絵の中の、隠れた札の位置
void drawHiddenTag(int cx, int cy, float z, float name) {
    int w = int(46 * z), h = int(26 * z);
    g->drawWideLine(cx, cy - h, cx, cy - h / 2, 1, rgb(50, 42, 34));
    g->fillRoundRect(cx - w / 2 - 2, cy - h / 2 - 2, w + 4, h + 4, 3, rgb(40, 32, 24));
    g->fillRoundRect(cx - w / 2, cy - h / 2, w, h, 2, rgb(196, 158, 108));
    g->fillTriangle(cx + w / 2 - 9, cy - h / 2, cx + w / 2, cy - h / 2, cx + w / 2, cy - h / 2 + 9, rgb(140, 106, 68));  // 折り返した角
    if (name <= 0) return;
    auto part = [name](int to, int from) { return int(from + (to - from) * name); };
    g->setFont(kFontS);
    g->setTextColor(rgb(part(40, 196), part(28, 158), part(20, 108)));
    g->setTextDatum(textdatum_t::middle_center);
    g->drawString(village::kNameTag, cx, cy + 1);
    g->setTextDatum(textdatum_t::top_left);
}
bool playEaves(uint32_t dt) {
    auto t = hal::touch();
    bool good;
    float side = 0;
    if (byTouch) {
        if (t.pressed) it.held = t.y > 46, it.y = t.y;
        if (!t.down) it.held = false;
        if (it.held) it.v = std::max(0.0f, std::min(40.0f, it.v + (t.y - it.y) * 0.35f)), it.y = t.y;
        good = it.v > 30;
    } else {
        float front;
        readTilt(front, side);
        if (!it.known) it.known = true, it.base = std::max(-25.0f, std::min(5.0f, front));
        it.v = it.base - front;
        good = it.v >= config::kEavesDeg && it.v <= config::kEavesMaxDeg && fabsf(side) < 22;
    }
    it.v2 += (std::max(-20.0f, std::min(40.0f, it.v)) - it.v2) * 0.3f;
    it.low += (std::max(-25.0f, std::min(25.0f, side)) - it.low) * 0.3f;
    if (good && gauge <= 0) hal::log("eaves back=%d side=%d", int(it.v), int(side));
    charge(good, dt, 1300, 1000);
    constexpr float kZoom = 1.5f;
    float top = std::max(0.0f, std::min(80.0f, 78 - it.v2 * 78 / 30)), mid = 168 + it.low;
    drawZoom(hal::Picture::Tags, kZoom, mid, top, 160, 0);
    int tx = 160 + int((kTagX - mid) * kZoom), ty = int((kTagY - top) * kZoom);
    if (ty > 0) {
        addLight(tx, ty, 50, rgb(255, 190, 100), 0.35f * gauge);
        drawHiddenTag(tx, ty, kZoom * 0.9f, gauge);
    }
    taleLed(dim(kDullGold, 0.2f + 0.7f * gauge));
    return gauge >= 1;
}

// 声合わせ。小さな音から始めて、だんだん大きくする。村人の影が増えていく
constexpr Spot kSitting[12] = {{158, 190}, {117, 190}, {201, 190}, {76, 190}, {243, 190},
                               {160, 214}, {122, 214}, {198, 214}, {84, 214}, {236, 214}, {46, 214}, {274, 214}};
void drawVillagers(float people, int y0 = 0) {
    for (int i = 0; i < 12; ++i) {  // 奥の人から
        if (kSitting[i].y + y0 > 0) {
            drawFigure(kSitting[i].x, std::min(240, kSitting[i].y + y0), i < 5 ? 50 : 60, 0.92f * clamp01(people - i), rgb(12, 12, 16), kSeated);
        }
    }
}
bool playChorus(uint32_t dt) {
    constexpr int kL = 44, kR = 276, kY = 192;
    uint32_t now = hal::now();
    auto t = hal::touch();
    float partly = 0;
    if (stage < 3 && byTouch) {
        if (!it.known) it.known = true, it.v = 0;
        int x = kL + int(it.v * (kR - kL));
        if (t.pressed) it.held = hypotf(t.x - x, t.y - kY) < 34;
        if (!t.down) it.held = false;
        if (it.held) it.v = toward(it.v, clamp01((t.x - kL) / float(kR - kL)), dt / 1800.0f);
        stage = std::min(3, int(it.v * 3 + 0.03f));
        partly = it.v * 3 - stage;
    } else if (stage < 3) {
        float level;
        if (hear(level)) {
            float need = stage ? std::min(2200.0f, it.base * config::kChorusStep) : std::max<float>(config::kChorusRms, ear.noise * 2);
            bool ok = level >= need && (stage || level < config::kChorusLoud);
            it.v = std::max(0.0f, level < ear.noise * 1.5f + 20 ? 0 : std::min(1.0f, level / need));
            it.n = ok ? it.n + 1 : 0;
            it.sum = ok ? it.sum + level : 0;
            if (it.n >= 2) {  // 0.4秒続いたら、次の段階へ
                it.base = it.sum / it.n;
                hal::log("chorus %d level=%d noise=%d", stage, int(it.base), int(ear.noise));
                ++stage;
                it.n = 0;
                it.sum = 0;
            }
        }
        partly = it.v * 0.8f;
    }
    if (stage == 3 && !it.lifted) {
        it.lifted = true;
        stageAt = now;
        closeSense();
    }
    gauge = stage / 3.0f;
    it.v2 = toward(it.v2, stage >= 3 ? 12 : stage * 4 + clamp01(partly) * 3, dt / 110.0f);
    drawPicture(hal::Picture::Assembly);
    tint(20, 20, 20);
    drawVillagers(it.v2);
    if (byTouch && stage < 3) {
        int x = kL + int(it.v * (kR - kL));
        g->fillTriangle(kL, kY + 3, kR, kY - 9, kR, kY + 9, rgb(60, 48, 34));
        g->fillSmoothCircle(x, kY, 13, kInk);
        g->fillSmoothCircle(x, kY, 11, kGold);
    }
    if (!byTouch) {
        for (int i = 0; i < 3; ++i) {  // 一人、数人、村じゅう
            int r = 4 + i * 2, x = 136 + i * 24;
            if (i < stage) g->fillSmoothCircle(x, 226, r, kGold);
            else g->drawCircle(x, 226, r, kLightGray);
        }
    }
    taleLed(dim(rgb(190, 130, 40), 0.08f + it.v2 / 13));
    return stage == 3 && now - stageAt > 1600;
}

// 村境の戸。手を近づけると開き、引くと閉じる。音は鳴らさない
constexpr int kGateL = 117, kGateR = 205, kGateMid = 161, kGateTop = 60, kGateBottom = 194;
void drawGate(float open) {
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Border));
    const auto* night = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::ValleyNight));
    if (!from || !night || open <= 0.02f) return;
    int gap = int((kGateMid - kGateL - 10) * std::min(1.0f, open)), wide = kGateMid - kGateL - gap;
    for (int y = kGateTop; y < kGateBottom; ++y) {
        auto* to = reinterpret_cast<uint16_t*>(row(y));
        const uint16_t* line = from + y * 320;
        for (int x = kGateMid - gap; x < kGateMid + gap; ++x) to[x] = night[y * 320 + x];  // 戸の向こうは、夜の谷
        for (int i = 0; i < wide; ++i) {
            int sx = i * (kGateMid - kGateL) / wide;
            to[kGateL + i] = line[kGateL + sx];
            to[kGateR - 1 - i] = line[kGateR - 1 - sx];
        }
    }
}
bool playParting(uint32_t dt) {
    auto t = hal::touch();
    float close;
    if (byTouch) {
        constexpr int kHome = 214;
        if (!it.known) it.known = true, it.y = kHome;
        if (t.pressed) it.held = abs(t.x - 160) < 50 && abs(t.y - it.y) < 40;
        if (!t.down) it.held = false;
        if (it.held) it.y = std::max(150, std::min(kHome, t.y));
        close = (kHome - it.y) / 64.0f;
    } else {
        feelHand(0);
        close = hal::now() - senseAt < 500 ? 0 : hand.v / 0.5f;
    }
    if (!stage && close >= 0.95f) {
        it.at += dt;
        if (it.at > 200) {
            stage = 1;  // 戸口を訪ねた
            hal::log("gate visited v=%d/100", int(hand.v * 100));
        }
    }
    bool away = close < (byTouch ? 0.15f : config::kNearFelt * 0.9f / 0.5f);
    it.v = toward(it.v, away ? 0 : clamp01(close), dt / 700.0f);
    gauge = stage ? 0.5f + 0.5f * (1 - it.v) : 0.5f * it.v;
    drawPicture(hal::Picture::Border);
    drawGate(it.v);
    if (byTouch) {  // 客の駒
        g->fillTriangle(146, it.y + 16, 174, it.y + 16, 160, it.y - 14, rgb(214, 186, 130));
        g->fillSmoothCircle(160, it.y - 14, 8, rgb(214, 186, 130));
    }
    taleLed(dim(kDullGold, 0.15f + 0.7f * it.v));
    return stage && away && it.v <= 0;
}

// ---------------------------------------------------------------- ノックのあとで
constexpr uint32_t kPaleGlow = rgb(90, 130, 160);
void drawNoise(float k, int rows = 240) {  // 砂嵐
    if (k <= 0) return;
    for (int i = 0, n = int(k * rows * 16); i < n; ++i) {
        int v = rand() % 90 + 20, x = rand() % 318, y = rand() % rows;
        auto* c = reinterpret_cast<uint16_t*>(row(y));
        c[x] = c[x + 1] = __builtin_bswap16(uint16_t((v >> 3) << 11 | (v >> 2) << 5 | (v + 20) >> 3));
    }
    int band = hal::now() / 9 % (rows + 60) - 30;  // 上から下へ流れる乱れ
    for (int y = std::max(0, band); y < std::min(rows, band + 18); ++y) memmove(row(y), row(y) + 24, kRowBytes - 24);
}
bool playShine(uint32_t dt) {  // 部屋の灯りか、スマートフォンの灯りで照らす
    constexpr int kSunX = 284, kSunY = 74;
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool lit;
    if (byTouch) {
        lit = t.down && hypotf(t.x - kSunX, t.y - kSunY) < 36;
    } else {
        float lux = hal::ambient();
        if (!it.known) it.known = true, it.base = lux;
        it.base = std::min(lux, it.base * (1 + dt / 60000.0f));  // 灯りを消してからつけ直してもよい
        lit = lux >= std::max(it.base * config::kShineTimes, it.base + config::kShineAdd);
        if (lit && gauge <= 0) hal::log("shine lux=%d/%d", int(lux), int(it.base));
    }
    charge(lit, dt, 2000, 1200);
    drawPicture(hal::Picture::Corridor);
    int k = 10 + int(22 * gauge);
    tint(k, k, k + 2);
    drawNoise(0.75f * (1 - gauge));
    if (byTouch) {
        addLight(kSunX, kSunY, 34, rgb(255, 220, 140), 0.3f + 0.6f * gauge);
        g->fillSmoothCircle(kSunX, kSunY, 10, rgb(255, 232, 170));
        for (int i = 0; i < 8; ++i) {
            float a = i * 0.785f;
            g->drawWideLine(kSunX + int(cosf(a) * 14), kSunY + int(sinf(a) * 14), kSunX + int(cosf(a) * 19), kSunY + int(sinf(a) * 19), 1, rgb(255, 232, 170));
        }
    }
    if (!lit && now - atSince > 6000 && (now - atSince) / 2500 % 2 == 0) caption(doorway::kTooDark, 186, rgb(190, 206, 214));
    taleLed(dim(rgb(200, 215, 225), 0.05f + 0.6f * gauge));
    return gauge >= 1;
}

// 手前のつまみ。頭の前だけに、手を添え続ける
constexpr int kKnobX = 160, kKnobY = 120, kKnobR = 29;
void turnKnob(float deg, int y0 = 0) {
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Lock));
    if (!from || fabsf(deg) < 1) return;
    float a = deg * float(M_PI) / 180, s = sinf(a), c = cosf(a);
    for (int y = -kKnobR; y <= kKnobR; ++y) {
        int at = kKnobY + y + y0;
        if (at < 0 || at >= 240) continue;
        auto* to = reinterpret_cast<uint16_t*>(row(at));
        for (int x = -kKnobR; x <= kKnobR; ++x) {
            if (x * x + y * y > kKnobR * kKnobR) continue;
            to[kKnobX + x] = from[(kKnobY + int(lroundf(y * c - x * s))) * 320 + kKnobX + int(lroundf(x * c + y * s))];
        }
    }
}
bool playLatch(uint32_t dt) {
    constexpr int kMarkY = 196;
    uint32_t now = hal::now();
    auto t = hal::touch();
    int h = hal::head();
    // 手のひらの端が真ん中にかかるのは許す。後ろまで触れていたら、手前だけではない
    bool held = byTouch ? t.down && hypotf(t.x - kKnobX, t.y - kMarkY) < 38 : (h & 1) && !(h & 4);
    if (held && now - it.soundAt > 450) {
        hal::tone(98, 90);
        it.soundAt = now;
    }
    if (!held && it.held && gauge < 1) it.msgAt = now;
    if (!held && h && !byTouch) it.msgAt = now;
    it.held = held;
    charge(held, dt, 3000, 500);
    drawPicture(hal::Picture::Lock);
    turnKnob(66 * gauge + (held ? 0 : 2 * sinf(now / 220.0f)));
    addLight(kKnobX, kKnobY, 60, rgb(90, 150, 220), 0.35f * gauge);
    if (byTouch) {
        g->fillSmoothCircle(kKnobX, kMarkY, 17, rgb(20, 26, 34));
        for (int r : {16, 17}) g->drawCircle(kKnobX, kMarkY, r, held ? rgb(150, 200, 255) : kPaleGlow);
        g->drawCircle(kKnobX - 5, kMarkY, 5, kText);  // 鍵
        g->drawFastHLine(kKnobX, kMarkY, 11, kText);
        g->drawFastVLine(kKnobX + 9, kMarkY, 5, kText);
    }
    if (it.msgAt && now - it.msgAt < 1500 && !held) caption(doorway::kLoose, 60, rgb(190, 206, 214));
    taleLed(rgb(int(150 * (1 - gauge)), int(110 * (1 - gauge) + 50 * gauge), int(190 * gauge)));
    return gauge >= 1;
}

// 押されてくる戸。画面を押さえて、押し返す
constexpr int kDoorEdge = 247;  // 絵の中の、戸の右の端
void drawPushed(int gap) {      // 戸が押されて開いた幅
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Handle));
    if (!from || gap <= 0) return;
    int wide = kDoorEdge - gap;
    for (int y = 0; y < 240; ++y) {
        auto* to = reinterpret_cast<uint16_t*>(row(y));
        const uint16_t* line = from + y * 320;
        for (int x = 0; x < wide; ++x) to[x] = line[x * kDoorEdge / wide];
        for (int x = wide; x < kDoorEdge; ++x) to[x] = __builtin_bswap16(uint16_t(0x0841));
    }
}
bool playPush(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool held = t.down && t.y > 46;
    if (!it.known) it.known = true, it.v = 10;
    if (held && now - it.soundAt > 380) {
        hal::tone(70, 80);
        it.soundAt = now;
    }
    if (!held && it.held && gauge < 1) it.msgAt = now;
    it.held = held;
    charge(held, dt, 3000, 900);
    it.v = held ? toward(it.v, 0, dt * it.v / std::max(200.0f, (1 - gauge) * 3000)) : toward(it.v, 92, dt / 110.0f);
    drawPicture(hal::Picture::Handle);
    drawPushed(int(it.v) + (held ? rand() % 3 : 0) * (gauge < 0.9f));
    if (held) addLight(t.x, t.y, 50, rgb(120, 170, 220), 0.35f);
    if (it.msgAt && now - it.msgAt < 1800 && !held) caption(doorway::kPushed, 60, rgb(190, 206, 214));
    float k = std::min(1.0f, gauge * 1.3f);  // 赤、橙、白
    taleLed(held || gauge > 0 ? rgb(200, int(30 + 160 * k), int(180 * k * k)) : dim(rgb(200, 20, 10), 0.5f + 0.4f * sinf(now / 260.0f)));
    return gauge >= 1;
}

// 息をひそめる。体にも机にも触れずに、じっと待つ。音は鳴らさない（動いたときだけ鳴る）
bool playFreeze(uint32_t dt) {
    constexpr Rect kStill = {186, 176, 124, 34};
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool waiting = byTouch ? it.known : now - senseAt > 1500;  // 触れた指を離して、揺れが収まるまで
    if (byTouch && !it.known && hit(kStill)) it.known = true, it.held = true;
    if (!t.down) it.held = false;
    float shake = byTouch ? 0 : shakeNow();
    bool moved = waiting && ((t.down && t.y > 46 && !it.held) || (!byTouch && (shake > config::kFreezeG || hal::head())));
    if (moved && now - it.wrongAt > 1500) {
        if (gauge > 0.04f) {
            hal::tone(82, 180);
            hal::log("moved shake=%d/1000 gauge=%d%%", int(shake * 1000), int(gauge * 100));
            it.msgAt = now;
        }
        it.wrongAt = now;
    }
    if (moved) it.wrongAt = std::max(it.wrongAt, now - 700), gauge = 0;
    bool sorry = it.wrongAt && now - it.wrongAt < 1500;
    if (waiting && !sorry && !it.held) gauge = std::min(1.0f, gauge + dt / 5000.0f);
    drawPicture(hal::Picture::Mist);
    drawFog(90, 150);
    if (gauge > 0.3f) drawFog(40, 120);
    bool said = it.msgAt && now - it.msgAt < 1500;
    if (said) {
        recolor(0, 0, 320, 240, [](int, int, int& r, int& gr, int& b) { r += 50; gr = gr * 3 / 4; b = b * 3 / 4; });
        g->setFont(kFontM);
        int w = g->textWidth(doorway::kRattle) + 28;
        g->fillRoundRect(160 - w / 2, 88, w, 34, 5, rgb(40, 0, 0));
        g->setTextColor(rgb(255, 220, 210));
        centered(doorway::kRattle, 93);
        caption(doorway::kMoved, 130, rgb(190, 206, 214));
    }
    if (byTouch && !it.known) drawButton(kStill, doorway::kKeepStill);
    taleLed(said ? (now / 150 % 2 ? rgb(190, 0, 0) : 0) : dim(kPaleGlow, 0.25f + 0.2f * sinf(now / 900.0f)));
    return gauge >= 1;
}

// 横へよける。白い影は自分と一緒に動き、動かない黒い影が残る
// 廊下の絵との違いだけを取り出して、別の所へ重ねる
void addDifference(hal::Picture p, int x0, int y0, int x1, int y1, int dx, float k) {
    if (k <= 0) return;
    const auto* base = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Corridor));
    const auto* with = reinterpret_cast<const uint16_t*>(openPicture(p));
    if (!base || !with) return;
    for (int y = y0; y < y1; ++y) {
        auto* to = reinterpret_cast<uint16_t*>(row(y));
        for (int x = x0; x < x1; ++x) {
            int at = x + dx;
            if (at < 0 || at >= 320) continue;
            float edge = std::min(1.0f, std::min(std::min(x - x0, x1 - 1 - x), std::min(y - y0, y1 - 1 - y)) / 6.0f) * k;
            int p0 = __builtin_bswap16(base[y * 320 + x]), p1 = __builtin_bswap16(with[y * 320 + x]), c = __builtin_bswap16(to[at]);
            int r = (c >> 11) + int(((p1 >> 11) - (p0 >> 11)) * edge), gr = (c >> 5 & 63) + int(((p1 >> 5 & 63) - (p0 >> 5 & 63)) * edge);
            int b = (c & 31) + int(((p1 & 31) - (p0 & 31)) * edge);
            to[at] = __builtin_bswap16(uint16_t(std::max(0, std::min(31, r)) << 11 | std::max(0, std::min(63, gr)) << 5 | std::max(0, std::min(31, b))));
        }
    }
}
bool playDodge(uint32_t dt) {
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool quiet = false;
    if (byTouch) {
        int x = 193 + int(it.v);
        if (t.pressed) it.held = abs(t.x - x) < 44 && t.y > 60, it.x = t.x - int(it.v);
        if (!t.down) it.held = false;
        if (it.held) {
            float to = std::max(-170.0f, std::min(100.0f, float(t.x - it.x)));
            if (fabsf(to - it.v) > 4) it.at = now;
            it.v = to;
        } else if (fabsf(it.v) < 74) {
            it.v = toward(it.v, 0, dt / 8.0f);
        }
        it.lifted = fabsf(it.v) >= 74;
        quiet = it.lifted && now - it.at > 300;
    } else {
        if (look()) {
            if (movingCells >= 5 && movingCells < kGridW * kGridH * 4 / 5) {
                float x = 0;
                for (int i = 0; i < kGridW * kGridH; ++i) x += moving[i] ? gridX(i % kGridW) : 0;
                x /= movingCells;
                if (now - it.at > 900) it.low = it.sum = x, it.lookAt = now;  // 動き始め。low と sum は、いちばん左と右
                it.at = now;
                it.low = std::min(it.low, x);
                it.sum = std::max(it.sum, x);
                if (it.sum - it.low >= config::kDodgeCells) {
                    if (!it.lifted) hal::log("dodge %d->%d in %d", int(it.low * 10), int(it.sum * 10), int(now - it.lookAt));
                    it.lifted = true;
                    it.dir = x - it.low > it.sum - x ? 1 : -1;
                }
            }
        }
        if (it.lifted && now - it.at > 9000) it.lifted = false;
        it.v = toward(it.v, it.lifted ? it.dir * (it.dir > 0 ? 92 : 130) : 0, dt / 4.0f);
        quiet = it.lifted && now - it.at > 350;
    }
    charge(quiet, dt, 2000, 500);
    drawPicture(hal::Picture::Corridor);
    addDifference(hal::Picture::Tall, 166, 30, 220, 184, 0, gauge);
    addDifference(hal::Picture::Pale, 172, 62, 216, 184, int(it.v), 1);
    if (!it.lifted && now - atSince > 6000 && (now - atSince) / 2500 % 2 == 0) caption(doorway::kWatched, 186, rgb(190, 206, 214));
    taleLed(gauge > 0.5f ? dim(rgb(200, 0, 0), gauge) : dim(kPaleGlow, 0.3f));
    return gauge >= 1;
}

// ---------------------------------------------------------------- 音量だけ、覚えている
constexpr uint32_t kOldLine = rgb(122, 140, 152), kNewLine = rgb(250, 242, 222), kGraphBg = rgb(34, 46, 58);
// 一年前の記録の形。which は仕掛けの番号、t は 0-1
float oldShape(int which, float t) {
    switch (which) {
        case 0: return 0.24f + 0.62f * clamp01((t - 0.28f) / 0.22f) + 0.03f * sinf(t * 31);
        case 1: return 0.12f + 0.68f * (1 - t) * (0.86f + 0.14f * sinf(t * 43));
        case 2: return 0.5f - 0.3f * cosf(t * 8 * float(M_PI));
        case 3: return 0.1f + 0.78f * (t < 0.15f ? 1 : 0.5f + 0.5f * cosf((t - 0.15f) / 0.85f * float(M_PI)));
        default: return t > 0.2f && t < 0.38f ? 0.14f + 0.6f * sinf((t - 0.2f) / 0.18f * float(M_PI)) * (0.7f + 0.3f * sinf(t * 130)) : 0.14f;
    }
}
void drawLine(const Rect& r, float (*value)(int, float), int which, int n, uint32_t color) {
    int px = 0, py = 0;
    for (int i = 0; i < n; ++i) {
        float v = value(which, i / float(n - 1));
        if (v < 0) break;
        int x = r.x + 6 + i * (r.w - 12) / (n - 1), y = r.y + r.h - 5 - int(clamp01(v) * (r.h - 10));
        if (i) g->drawWideLine(px, py, x, y, 1, color);
        px = x;
        py = y;
    }
}
void drawBars(const Rect& r, int n, const float* v, uint32_t color) {
    float step = (r.w - 12) / float(n);
    for (int i = 0; i < n; ++i) {
        if (v[i] < 0) continue;
        int h = std::max(2, int(clamp01(v[i]) * (r.h - 10)));
        g->fillRect(r.x + 6 + int(i * step), r.y + r.h - 5 - h, std::max(2, int(step) - 2), h, color);
    }
}
void drawGraph(const Rect& r, int which) {
    g->fillRoundRect(r.x, r.y, r.w, r.h, 5, kGraphBg);
    if (which == 1) {
        float v[24];
        for (int i = 0; i < 24; ++i) v[i] = oldShape(1, i / 23.0f);
        drawBars(r, 24, v, kOldLine);
    } else {
        drawLine(r, oldShape, which, kTrace, kOldLine);
    }
}
void addTrace(float v, uint32_t every) {  // いっぱいになったら、左へ流す
    uint32_t now = hal::now();
    if (now - traceAt < every) return;
    traceAt = now;
    if (traced == kTrace) std::copy(trace + 1, trace + kTrace, trace), --traced;
    trace[traced++] = clamp01(v);
}
void drawTrace(const Rect& r) {
    drawLine(r, [](int, float t) { return trace[int(t * (kTrace - 1) + 0.5f)]; }, 0, kTrace, kNewLine);
}
void drawRobot(int x, int y) {
    g->fillRoundRect(x - 15, y - 13, 30, 26, 4, rgb(226, 214, 192));
    g->fillRoundRect(x - 11, y - 9, 22, 18, 2, rgb(34, 44, 56));
}
bool playCarry(uint32_t dt) {  // 明るい場所へ運ぶ
    constexpr Rect kGraph = {16, 48, 200, 52};
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool bright;
    if (byTouch) {
        if (!it.known) it.known = true, it.x = 46, it.y = 140;
        if (t.pressed) it.held = hypotf(t.x - it.x, t.y - it.y) < 40;
        if (!t.down) it.held = false;
        if (it.held) it.x = std::max(16, std::min(300, t.x)), it.y = std::max(112, std::min(204, t.y));
        bright = it.y > 180 && it.x > 80 && it.x < 260;
        it.v = bright ? 0.88f : 0.26f + 0.2f * clamp01((it.y - 130) / 60.0f);
    } else {
        float lux = hal::ambient();
        if (now - senseAt < 1500) {  // 始めた所の明るさ
            it.base = it.known ? it.base + (lux - it.base) * 0.2f : lux;
            it.known = true;
            bright = false;
            it.v = 0.26f;
        } else {
            float goal = std::max(it.base * config::kCarryTimes, it.base + 40);
            bright = lux >= goal;
            float to = 0.26f + 0.5f * logf(std::max(0.2f, (lux + 1) / (it.base + 1))) / logf((goal + 1) / (it.base + 1));
            it.v += (std::max(0.04f, std::min(0.98f, to)) - it.v) * 0.3f;
            if (bright && !it.lifted) hal::log("carry lux=%d/%d", int(lux), int(it.base));
        }
    }
    if (bright && !it.lifted) hal::tone(147, 130);
    it.lifted = bright;
    addTrace(it.v, 110);
    charge(bright, dt, byTouch ? 2200 : 3000, 1500);
    drawPicture(hal::Picture::Beam);
    addLight(278, 90, 70, rgb(255, 220, 160), 0.15f + 0.6f * gauge);
    addLight(150, 206, 110, rgb(255, 220, 160), 0.4f * gauge);
    drawGraph(kGraph, 0);
    g->fillRect(kGraph.x + 4, kGraph.y + 4, kGraph.w - 8, 13, rgb(70, 78, 76));  // 明るさの帯
    drawLine(kGraph, oldShape, 0, kTrace, kOldLine);
    drawTrace(kGraph);
    if (byTouch) drawRobot(it.x, it.y);
    float k = clamp01(it.v);
    taleLed(rgb(int(50 + 170 * k), int(66 + 130 * k), int(84 + 20 * k)));
    return gauge >= 1;
}

// だんだん小さくなる声。言葉は調べない。音の大きさだけを見る
bool playFade(uint32_t dt) {
    constexpr Rect kGraph = {14, 60, 176, 120};
    constexpr int kBars = 24;  // 1本が 250 ミリ秒
    static float live[kBars];
    uint32_t now = hal::now();
    auto t = hal::touch();
    if (!it.known) {
        it.known = true;
        std::fill(live, live + kBars, -1.0f);
    }
    float level = 0;
    bool fresh = false, sound = false;
    if (stage) {
        if (stage == 1 && now - stageAt > 350) {  // マイクを止めてから鳴らす
            hal::tone(147, 300);
            stage = 2;
        }
    } else if (byTouch) {
        fresh = now - it.lookAt >= 100;
        sound = t.down && t.y > 50;
        level = clamp01((226 - t.y) / 160.0f) * 1000;
        if (fresh && sound) level = std::max(60.0f, level);
    } else {
        fresh = hear(level);
        sound = level >= (it.at ? std::max(90.0f, ear.noise * 1.5f) : std::max<float>(config::kFadeRms, ear.noise * 2.5f));
    }
    bool broken = false, done = false;
    if (fresh) {
        uint32_t since = it.at ? now - it.at : 0;
        it.lookAt = now;
        if (sound) {
            if (!it.at) {
                if (++it.n >= 2) {  // 2回続いたら、声の始まり
                    it.at = now;
                    it.base = it.v = it.low = level;
                    std::fill(live, live + kBars, -1.0f);
                    hal::log("fade starts %d noise=%d", int(level), int(ear.noise));
                }
            } else {
                it.v += (level - it.v) * 0.45f;
                if (since < 900) it.base = it.low = std::max(it.base, it.v);
                else broken = it.v > it.low * (byTouch ? 1.3f : 1.8f);  // また大きくなった
                it.low = std::min(it.low, it.v);
                live[std::min(kBars - 1, int(since / 250))] = it.v / it.base * 0.8f;
                broken = broken || (byTouch && it.v < it.base * (1 - since / 3200.0f));  // 速すぎる
                done = since >= 5000 && it.v <= it.base * config::kFadeTo;
                broken = broken || since > 15000;
            }
            it.lookAt = it.soundAt = now;
        } else if (!it.at) {
            it.n = 0;
        } else if (now - it.soundAt > 700) {  // 途切れた
            done = since >= 4200 && it.low <= it.base * config::kFadeTo;
            broken = !done;
        }
        if (it.at) gauge = std::min(0.95f, since / 5000.0f);
    }
    if (broken) {
        hal::log("fade broken after %d low=%d base=%d", int(now - it.at), int(it.low), int(it.base));
        it.at = 0;
        it.n = 0;
        it.wrongAt = now;
        gauge = 0;
    }
    if (done && !stage) {
        closeSense();
        gauge = 1;
        stage = 1;
        stageAt = now;
    }
    bool sorry = it.wrongAt && now - it.wrongAt < 900;
    drawPicture(hal::Picture::Wall);
    drawGraph(kGraph, 1);
    drawBars(kGraph, kBars, live, sorry ? rgb(90, 92, 96) : kNewLine);
    if (sorry) for (int i = 0; i < 5; ++i) g->fillRect(kGraph.x + 4 + i * 36, kGraph.y + 30 + i * 41 % 70, 30, 4, kGraphBg);
    if (byTouch && !stage) g->fillSmoothCircle(210, t.down ? std::max(66, std::min(226, t.y)) : 74, 9, kNewLine);
    float loud = it.at && it.base > 0 ? clamp01(it.v / it.base) : 0;
    taleLed(sorry ? (now / 200 % 2 ? rgb(70, 70, 70) : 0) : dim(rgb(210, 210, 210), stage ? 0.1f : loud * 0.8f));
    return stage == 2 && now - stageAt > 1000;
}

// 息の揺れ。前後に小さく、ゆっくり4回
bool playBreath(uint32_t) {
    constexpr Rect kGraph = {16, 50, 288, 56};
    uint32_t now = hal::now();
    auto t = hal::touch();
    float front = 0, side = 0;
    bool active = true;
    if (byTouch) {
        if (t.pressed) it.held = t.y > 50, it.y = t.y;
        if (!t.down) it.held = false;
        active = it.held;
        front = active ? (t.y - it.y) / 5.0f : it.v;
    } else {
        readTilt(front, side);
    }
    if (!it.known) it.known = true, it.v = it.peak = it.low = it.base = front, it.dir = 0, it.at = now;
    it.v += (front - it.v) * 0.4f;
    it.base += (it.v - it.base) * 0.02f;
    if (fabsf(side) > 22) it.flag = true;  // 左右に傾けた
    it.peak = std::max(it.peak, it.v);
    it.low = std::min(it.low, it.v);
    if (it.dir >= 0 && it.v < it.peak - config::kBreathDeg) {  // 山を越えた
        it.dir = -1;
        it.sum = it.peak;
        it.low = it.v;
    } else if (it.dir <= 0 && it.v > it.low + config::kBreathDeg) {  // 谷を越えた。谷から谷までで、ひと揺れ
        float deep = it.sum - it.low;
        uint32_t took = now - it.at;
        bool ok = it.dir < 0 && took >= 1500 && took <= 7000 && deep <= 34 && !it.flag;
        if (it.dir < 0) hal::log("breath %d deep=%d took=%d ok=%d", stage, int(deep), int(took), ok);
        if (ok && stage < 4) {
            ++stage;
            stageAt = now;
            hal::tone(165, 260);
        } else if (it.dir < 0 && stage < 4) {
            it.wrongAt = now;
        }
        it.flag = false;
        it.dir = 1;
        it.at = now;
        it.peak = it.v;
    }
    gauge = stage / 4.0f;
    bool sorry = it.wrongAt && now - it.wrongAt < 600;
    addTrace(0.5f + (it.v - it.base) / 26, 110);
    drawPicture(hal::Picture::Lying);
    drawGraph(kGraph, 2);
    drawTrace(kGraph);
    for (int i = 0; i < 4; ++i) {
        if (i < stage) g->fillSmoothCircle(124 + i * 24, 120, 5, kNewLine);
        else g->drawCircle(124 + i * 24, 120, 5, kNewLine);
    }
    taleLed(sorry ? rgb(150, 120, 0) : dim(rgb(150, 170, 190), 0.3f + 0.3f * clamp01(0.5f + (it.v - it.base) / 20)));
    return stage == 4 && now - stageAt > 900;
}

// 離れていく手。近づけて1秒、それからゆっくり遠ざける
constexpr int kShadeL = 184, kShadeTop = 72, kShadeBottom = 172;  // 絵の中の、手の影
void moveShade(int dx, float a) {
    const auto* from = reinterpret_cast<const uint16_t*>(openPicture(hal::Picture::Hand));
    if (!from) return;
    for (int y = kShadeTop; y < kShadeBottom; ++y) {
        auto* to = reinterpret_cast<uint16_t*>(row(y));
        const uint16_t* line = from + y * 320;
        for (int x = kShadeL; x < 320; ++x) to[x] = line[150 + x % 24];
        for (int x = std::max(0, kShadeL + dx); x < 320; ++x) {
            int sx = std::min(319, x - dx);
            if (sx < kShadeL) continue;
            int p = __builtin_bswap16(line[sx]), q = __builtin_bswap16(to[x]);
            if ((q >> 5 & 63) - (p >> 5 & 63) < 5) continue;
            int r = (q >> 11) + int(((p >> 11) - (q >> 11)) * a), gr = (q >> 5 & 63) + int(((p >> 5 & 63) - (q >> 5 & 63)) * a);
            int b = (q & 31) + int(((p & 31) - (q & 31)) * a);
            to[x] = __builtin_bswap16(uint16_t(r << 11 | gr << 5 | b));
        }
    }
}
bool playApart(uint32_t dt) {
    constexpr Rect kGraph = {14, 48, 160, 56};
    constexpr float kClose = 0.5f, kFar = 0.13f;
    uint32_t now = hal::now();
    auto t = hal::touch();
    float v;
    if (byTouch) {  // 手の影は左の、ロボットのそばから始まる
        if (!it.known) it.known = true, it.x = 0;
        if (t.pressed) it.held = t.y > 60 && t.y < 212 && abs(t.x - (130 + it.x)) < 70, it.y = t.x - it.x;
        if (!t.down) it.held = false;
        if (it.held) it.x = std::max(0, std::min(170, t.x - it.y));
        v = it.v = 1 - it.x / 170.0f;
    } else {
        feelHand(0);
        v = now - senseAt < 600 ? 0 : hand.v;
        it.v += (v - it.v) * 0.5f;
    }
    bool broken = false;
    if (stage == 0) {  // 近くで待つ
        bool near = v > kClose && v < (byTouch ? 2 : config::kNearTouch);
        it.sum = near ? it.sum + dt : 0;
        gauge = std::min(0.2f, it.sum / 5000);
        if (it.sum >= (byTouch ? 300 : 1000)) {
            stage = 1;
            it.at = now;
            it.low = v;
            it.n = 0;
            traced = 0;
            std::fill(trace, trace + kTrace, -1.0f);
            hal::log("apart near v=%d/100", int(v * 100));
        }
    } else if (stage == 1) {
        if (v > kClose) it.at = now;  // 離し始めた時刻
        it.low = std::min(it.low, v);
        float far = clamp01((kClose - it.low) / (kClose - kFar));
        gauge = 0.2f + 0.8f * far;
        if (int(far * 4) > it.n && far < 1) {
            constexpr int kTones[] = {262, 220, 196};
            hal::tone(kTones[std::min(2, it.n++)], 90);
        }
        if (v > it.low + 0.2f) broken = true;  // 手を戻した
        if (v < kFar) {
            uint32_t took = now - it.at;
            hal::log("apart took %d", int(took));
            if (took >= (byTouch ? 1400 : config::kApartMs)) stage = 2, stageAt = now;
            else broken = true;  // 速すぎた
        }
    }
    if (broken) {
        stage = 0;
        it.sum = 0;
        it.wrongAt = now;
        it.x = 0;
        it.held = false;
        gauge = 0;
        hal::tone(110, 200);
    }
    if (stage == 1) addTrace(0.1f + 0.78f * std::min(1.0f, v / kClose), 120);
    bool sorry = it.wrongAt && now - it.wrongAt < 700;
    drawPicture(hal::Picture::Hand);
    float away = stage == 2 ? 1 : byTouch ? it.x / 170.0f : 1 - std::min(1.0f, it.v / kClose);
    moveShade(-54 + int(190 * away), stage == 2 ? 0 : 1 - 0.5f * away);
    for (int i = 0; i < 5; ++i) {  // 広がっていく輪
        float r = 16 + i * 26 * (stage == 2 ? 1 : away) + i * 3;
        if (i <= 1 + away * 4) g->drawArc(62, 198, int(r), int(r) + 1, sorry ? 200 + i * 20 : 180, sorry ? 290 + i * 14 : 360, rgb(90, 112, 128));
    }
    drawGraph(kGraph, 3);
    drawTrace(kGraph);
    taleLed(dim(rgb(190, 200, 210), sorry ? 0 : stage == 2 ? 0.05f : 0.7f * (1 - away) + 0.05f));
    return stage == 2 && now - stageAt > 900;
}

// いなくなる。カメラの前から離れて、そのまま待つ
bool playAbsent(uint32_t dt) {
    constexpr Rect kGraph = {12, 48, 96, 52};
    static uint8_t first[kGridW * kGridH];
    uint32_t now = hal::now();
    auto t = hal::touch();
    bool gone = false, changed = true;
    if (byTouch) {
        if (!it.known) it.known = true, it.x = 160;
        if (t.pressed) it.held = abs(t.x - it.x) < 50 && t.y > 60, it.y = t.x - it.x;
        if (!t.down) it.held = false;
        if (it.held) it.x = std::max(-60, std::min(380, t.x - it.y));
        bool out = it.x < 30 || it.x > 290;
        gone = out && !t.down;
        if (!out && !t.down) it.x = int(toward(float(it.x), 160, dt / 4.0f));
        if (out && !it.held) it.x = it.x < 160 ? -60 : 380;
        if (t.down) gauge = 0;
    } else {
        if (look()) {
            if (!it.known) {  // 初めの2秒ほどの、そこにいる姿
                memcpy(first, grid, sizeof(first));
                if (now - senseAt > 2000) it.known = true;
            } else if (movingCells >= 5) {
                it.at = now;
                if (++it.n == 3) hal::log("absent: moving");
                gauge = 0;
            }
            int diff = 0;
            for (int i = 0; i < kGridW * kGridH; ++i) diff += abs(grid[i] - camMean - first[i]) > 0 && abs(int(grid[i]) - first[i]) > 16;
            it.lifted = diff >= 8;
            it.sum = std::min(1.0f, movingCells / 40.0f);
        }
        gone = it.known && it.n >= 3 && now - it.at > 500;
        changed = it.lifted;  // 同じ所に戻っていそうなら、長めに待つ
    }
    if (gone) gauge = std::min(1.0f, gauge + dt / (byTouch ? 5000.0f : changed ? 5500.0f : 9500.0f));
    if (!stage && gauge >= 1) {
        stage = 1;
        stageAt = now;
        hal::tone(73, 300);  // 遠くで、戸が閉まる
    }
    addTrace(byTouch ? (it.held ? 0.5f : 0.14f) : 0.14f + 0.7f * it.sum, 130);
    drawPicture(hal::Picture::Exit);
    tint(32 - int(8 * gauge), 32 - int(8 * gauge), 32 - int(6 * gauge));
    float a = byTouch ? 0.85f : 0.85f * (1 - gauge);
    if (!stage) drawFigure(byTouch ? it.x : 160, 204, 126, a, rgb(10, 14, 20), kStanding);
    drawGraph(kGraph, 4);
    drawTrace(kGraph);
    taleLed(dim(rgb(150, 160, 170), 0.5f * (1 - gauge)));
    return stage && now - stageAt > 1100;
}

// 最後の2つの画面。古い記録と、いま記録した音の大きさだけが並ぶ
void drawTwoRecords(int top, int h) {
    for (int y = 0; y < 240; ++y) {
        float k = y / 239.0f;
        g->drawFastHLine(0, y, 320, rgb(int(96 - 40 * k), int(114 - 46 * k), int(128 - 46 * k)));
    }
    float old[24];
    for (int i = 0; i < 24; ++i) old[i] = oldShape(1, i / 23.0f);
    drawBars({12, top, 144, h}, 24, old, rgb(72, 86, 98));
    drawBars({164, top, 144, h}, kHeard, heardLevel, kNewLine);
}
void startRecord() {
    std::fill(heardLevel, heardLevel + kHeard, -1.0f);
    senseAt = hal::now();
    ear = {};
}
// 8秒間だけ、音の大きさの形を取る。声そのものは残さない
bool tickRecord() {
    constexpr uint32_t kFor = 8000;
    uint32_t t = hal::now() - atSince;
    float level;
    if (t < kFor && hear(level)) {
        int i = std::min<int>(kHeard - 1, t * kHeard / kFor);
        for (int k = i; k >= 0 && heardLevel[k] < 0; --k) heardLevel[k] = std::max(0.03f, std::min(1.0f, sqrtf(level / 2500)));
    }
    if (t >= kFor) closeSense();
    drawPicture(hal::Picture::Left);
    drawGraph({16, 20, 288, 70}, 9);
    g->fillRoundRect(16, 20, 288, 70, 5, kGraphBg);
    drawBars({16, 20, 288, 70}, kHeard, heardLevel, kNewLine);
    if (t < kFor) caption(loudness::kRecording, 96, kNewLine);
    taleLed(t < kFor ? dim(rgb(200, 200, 200), 0.4f) : 0);
    return t > kFor + 700;
}

// ---------------------------------------------------------------- 会話の絵に重ねるもの
// 自分の部屋の灯りを消した後の消灯室。判定機の画面だけが、ぼんやり光る
void drawDarkOffice(int pan, int rows) {
    recolor(0, 0, 320, rows, [](int, int, int& r, int& gr, int& b) {
        float lit = std::max(0.0f, 1 - std::max(0, std::min(r, gr) - b - 12) / 60.0f);  // 灯りの黄色は、闇と同じ色に
        r = int(r * 0.5f * lit) + 4;
        gr = int(gr * 0.5f * lit) + 4;
        b = int(b * 0.5f * lit) + 6;
    });
    const int y = 136 - pan;
    if (y + 10 < rows) g->fillRoundRect(148, y - 9, 25, 18, 3, rgb(150, 176, 196));
    recolor(118, y - 42, 204, std::min(rows, y + 42), [y](int x, int at, int& r, int& gr, int& b) {
        float k = std::max(0.0f, 1 - hypotf(x - 160, at - y) / 42) * 0.3f;
        r += int(90 * k);
        gr += int(108 * k);
        b += int(126 * k);
    });
}
void drawOver(const Page& p) {
    const hal::Picture pic = p.picture;
    const int pan = picturePan(pic);
    auto is = [&](int tale, hal::Picture q) { return taleIndex == tale && pic == q; };
    if (is(kLights, Pic::Form)) drawForm(-pan, !trialDone(1));
    if (is(kLights, Pic::Office) && trialDone(4)) drawDarkOffice(pan, 136);
    if (is(kLights, Pic::Window) && trialDone(2) && !trialDone(4)) putOut(1, 136);
    if (is(kVillage, Pic::Homes) && trialDone(1)) fadeHouse(1, -pan);
    if (is(kVillage, Pic::Tags) && trialDone(2)) {  // 結びでは、名が薄れて白紙になる
        drawHiddenTag(kTagX, kTagY - pan, 1, trialDone(4) ? clamp01(1.4f - (hal::now() - pageAt) / 2500.0f) : 1);
    }
    if (is(kVillage, Pic::Assembly) && trialDone(3) && &p == trial().after) drawVillagers(12, -pan);
    if (is(kDoorway, Pic::Corridor) && !trialDone(0)) {
        recolor(0, 0, 320, 136, [](int, int, int& r, int& gr, int& b) { r = r * 2 / 5; gr = gr * 2 / 5; b = b / 2; });
        drawNoise(0.6f, 136);
    }
    if (is(kDoorway, Pic::Lock) && trialDone(1)) turnKnob(66, -pan);
    if (taleIndex == kLoudness) {
        if (pic == Pic::Wall && trialDone(4)) drawTwoRecords(14, 104);
        else if (&p == trial().before) drawGraph({16, 12, 288, 62}, trialIndex);
    }
}
