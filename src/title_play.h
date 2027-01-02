// 題名の画面の洋館。奥行きごとに分けた4枚の絵（assets/title.bin、tools/make_title.mjs で作る）を、
// 傾きに合わせて違う量だけずらして重ね、ときどき雷を落とす。game.cpp から読み込む。
#pragma GCC push_options
#pragma GCC optimize("O3")
namespace mansion {

constexpr int kW = 344, kH = 258;            // 絵の大きさ。画面のまわりに、ずらすための余白がある
constexpr int kPadX = 12, kPadY = 9;
constexpr float kStill = 0.4f;               // 動かない奥行き（洋館のあたり）。0=空 1=手前の木。これより手前と奥は逆へ動く
constexpr float kHouse = 0.38f, kGate = 0.8f;
constexpr int kHillTop = 120, kHillEnd = 179;  // 丘は、この行からこの行へ向かって手前になる
constexpr int kSkyRows = 150;                // 稲妻を描く高さ
enum { kSky, kMid, kFence, kTrees, kLayers };

uint16_t* color[kLayers];
uint8_t* cover[kLayers];                     // 透け具合 0-15。空にはない
// 絵の1行を横8点ずつに区切り、区切りごとに1ビットで持つ。何も描いていない所と、透けない所の計算を省く
struct Blocks { uint64_t any, full; };       // 何か描いてある／全部が透けない
Blocks* blocks[kLayers];
// 絵の上に重ねる題名とボタン。変わったときだけ描き直す
constexpr uint16_t kClear = 0x1FF8;          // 何も描いていないところの色（紫 0xF81F。画面の絵は上位バイトが先）
LGFX_Sprite* label;
struct Span { int16_t from, to; } labelSpan[240];  // その行で、何か描いてある範囲
int labelKey;
// 画面へ送る前の数行。2つを交互に使い、片方を送っている間にもう片方を描く
constexpr int kStrip = 16;
uint16_t strips[2][kStrip * 320];
uint16_t* strip;
int stripY;
uint8_t* bolt;                               // 稲妻の明るさ
int state;                                   // 0=まだ 1=使える -1=読み込めない

float yaw, leanX, leanY, restX, restY, panX, panY;
uint32_t tickAt, strikeAt, nextAt, rumbleAt;
int boltX;
bool striking, ledLit;
int rumbleLeft;
float rumbleSize, rumbleTo, rollSize, rollTo, rumbleFar;
uint32_t seed = 1;

float chance() { return ((seed = seed * 1664525 + 1013904223) >> 8) / 16777216.0f; }  // 0-1

bool load() {  // 大きいので、malloc は外付けのメモリー（PSRAM）から取られる
    size_t size = 0;
    const uint8_t* at = hal::titleLayers(size);
    const uint8_t* end = at + size;
    bolt = static_cast<uint8_t*>(malloc(320 * kSkyRows));
    label = new LGFX_Sprite;
    label->setColorDepth(16);
    label->setPsram(true);
    if (!bolt || !label->createSprite(320, 240)) return false;
    for (int i = 0; i < kLayers; ++i) {
        if (end - at < 4) return false;
        const uint32_t n = at[0] | at[1] << 8 | at[2] << 16 | uint32_t(at[3]) << 24;
        at += 4;
        if (n > uint32_t(end - at)) return false;
        auto* s = new LGFX_Sprite;  // 起動中ずっと使うので、消さない
        s->setColorDepth(16);
        s->setPsram(true);
        if (!s->createSprite(kW, kH) || !s->drawJpg(at, n, 0, 0)) return false;
        at += n;
        color[i] = static_cast<uint16_t*>(s->getBuffer());
        for (int k = 0; k < kW * kH; ++k) color[i][k] = __builtin_bswap16(color[i][k]);
    }
    for (int i = kMid; i < kLayers; ++i) {
        cover[i] = static_cast<uint8_t*>(malloc(kW * kH));
        blocks[i] = static_cast<Blocks*>(calloc(kH, sizeof(Blocks)));
        if (!cover[i] || !blocks[i]) return false;
        for (int k = 0; k < kW * kH;) {
            if (at >= end) return false;
            for (int n = (*at & 15) + 1; n-- && k < kW * kH; ++k) cover[i][k] = *at >> 4;
            ++at;
        }
        for (int y = 0; y < kH; ++y) {
            blocks[i][y].full = ~0ull;
            for (int x = 0; x < kW; ++x) {
                const int v = cover[i][y * kW + x];
                if (v) blocks[i][y].any |= 1ull << (x >> 3);
                if (v < 15) blocks[i][y].full &= ~(1ull << (x >> 3));
            }
        }
    }
    return true;
}

// RGB565 の2色を w/32 の割合で混ぜる
inline uint32_t spread(uint16_t c) { return (c | uint32_t(c) << 16) & 0x07E0F81F; }
inline uint32_t mix(uint32_t a, uint32_t b, int w) { return ((a << 5) + (b - a) * w) >> 5 & 0x07E0F81F; }

// 1枚の絵の、今の行を横8点ずつ読む。画素の間の位置も、まわりの4点から作る
struct Reader {
    const uint16_t *c0, *c1;
    const uint8_t *a0, *a1;
    int x0, u, v;
    uint64_t any, full;

    void open(int layer, int y, float depth) {
        const float sx = kPadX - panX * config::kTitleShiftX * (depth - kStill);
        const float sy = std::min(kH - 1.01f, std::max(0.0f, y + kPadY - panY * config::kTitleShiftY * (depth - kStill)));
        const int fx = std::min((kW - 321) * 32, std::max(0, int(floorf(sx * 32)))), fy = int(sy * 32);
        x0 = fx >> 5, u = fx & 31, v = fy & 31;
        const int y0 = fy >> 5;
        c0 = color[layer] + y0 * kW + x0;
        c1 = c0 + kW;
        any = full = ~0ull;
        if (layer == kSky) {
            v = 0;  // 空はぼんやりしているので、上下の間は作らなくても分からない
            return;
        }
        a0 = cover[layer] + y0 * kW + x0;
        a1 = a0 + kW;
        any = blocks[layer][y0].any | blocks[layer][y0 + 1].any;
        full = blocks[layer][y0].full & blocks[layer][y0 + 1].full;
    }
    uint64_t reach(int x) const { return 1ull << ((x0 + x) >> 3) | 1ull << ((x0 + x + 8) >> 3); }
    bool empty(int x) const { return !(any & reach(x)); }
    bool solid(int x) const { return (full & reach(x)) == reach(x); }

    void colors(int x, uint32_t* out) const {
        const uint16_t *p = c0 + x, *q = c1 + x;
        uint32_t c[9];
        if (v) for (int i = 0; i < 9; ++i) c[i] = mix(spread(p[i]), spread(q[i]), v);
        else for (int i = 0; i < 9; ++i) c[i] = spread(p[i]);
        if (u) for (int i = 0; i < 8; ++i) out[i] = mix(c[i], c[i + 1], u);
        else for (int i = 0; i < 8; ++i) out[i] = c[i];
    }
    // この絵を、透け具合に合わせて out に重ねる
    void cover8(int x, const uint32_t* c, uint32_t* out) const {
        const uint8_t *p = a0 + x, *q = a1 + x;
        int left = p[0] * (32 - v) + q[0] * v;
        for (int i = 0; i < 8; ++i) {
            const int right = p[i + 1] * (32 - v) + q[i + 1] * v;
            const int w = ((left * (32 - u) + right * u) * 34 + 8192) >> 14;  // 0-15360 を 0-32 に
            left = right;
            if (w) out[i] = mix(out[i], c[i], w);
        }
    }
};

// ---- 雷 ----
void spark(float x, float y, float size) {
    static float soft[40];  // 中心からの距離（1/8点ごと）と明るさ
    if (!soft[0]) for (int i = 0; i < 40; ++i) soft[i] = i < 7 ? 255 : 87 * expf(-0.1f * i);
    for (int j = -3; j <= 3; ++j) for (int i = -3; i <= 3; ++i) {
        const int px = int(lroundf(x)) + i, py = int(lroundf(y)) + j;
        if (px < 0 || py < 0 || px >= 320 || py >= kSkyRows) continue;
        const int v = int(size * soft[std::min(39, int(sqrtf((px - x) * (px - x) + (py - y) * (py - y)) * 8))]);
        uint8_t& to = bolt[py * 320 + px];
        if (v > to) to = v;
    }
}
void branch(float x, float y, float to, float size, int depth) {
    while (y < to) {
        const float nx = x + (chance() - 0.5f) * 15, ny = y + 5 + chance() * 9;
        const int n = int(hypotf(nx - x, ny - y) * 1.5f) + 1;
        for (int i = 0; i < n; ++i) spark(x + (nx - x) * i / n, y + (ny - y) * i / n, size);
        x = nx, y = ny;
        if (depth < 2 && chance() < 0.16f) branch(x, y, y + 25 + chance() * 40, size * 0.5f, depth + 1);
    }
}

void strike(uint32_t now) {
    striking = true;
    strikeAt = now;
    nextAt = now + config::kThunderMinMs + uint32_t(chance() * (config::kThunderMaxMs - config::kThunderMinMs));
    memset(bolt, 0, 320 * kSkyRows);
    boltX = int(chance() < 0.6f ? 84 + chance() * 48 : 212 + chance() * 34);  // 塔に隠れないところ
    branch(boltX, -4, 128, 1, 0);
    rumbleAt = now + 500 + uint32_t(chance() * 1100);
    rumbleFar = std::min(1.0f, (rumbleAt - now - 500) / 1100.0f);
    hal::log("lightning x=%d", boltX);
}

// 1回の雷で2度だけ光る（2度目は弱い）。0-1
float flash(uint32_t now) {
    if (!striking) return 0;
    const float t = now - strikeAt;
    auto pulse = [t](float at, float rise, float fall) {
        return t < at ? 0 : t < at + rise ? (t - at) / rise : expf(-(t - at - rise) / fall);
    };
    if (t > 1600) {
        striking = false;
        return 0;
    }
    return std::max(pulse(0, 35, 70), 0.75f * pulse(210, 40, 260));
}

// 音の高さで振り分ける（2次）。low なら hz より高い音を、そうでなければ低い音を削る
struct Filter {
    float b0, b1, a1, a2, x1, x2, y1, y2;
    void set(float hz, bool low) {
        const float w = 2 * float(M_PI) * hz / hal::kStreamRate, c = cosf(w), k = sinf(w) * 0.7071f, n = 1 / (1 + k);
        b0 = (low ? 1 - c : 1 + c) / 2 * n;
        b1 = low ? 2 * b0 : -2 * b0;
        a1 = -2 * c * n, a2 = (1 - k) * n;
        x1 = x2 = y1 = y2 = 0;
    }
    float operator()(float x) {
        const float y = b0 * (x + x2) + b1 * x1 - a1 * y1 - a2 * y2;
        x2 = x1, x1 = x, y2 = y1, y1 = y;
        return y;
    }
};

// 遠くの雷鳴。本来の低い音は本体の小さなスピーカーでは鳴らないので、鳴らせる高さの雑音だけを残し（上は3重に削る）、
// 大きさを細かく不規則に揺らして「ゴロゴロ」を、ゆっくり変えてうねりを作る
void rumble(uint32_t now) {
    constexpr int kAll = hal::kStreamRate * 5;
    static Filter cut[3], lift;
    if (rumbleAt && now >= rumbleAt) {
        hal::streamStop();
        rumbleAt = 0;
        rumbleLeft = kAll;
        rumbleSize = rollSize = 0;
        rumbleTo = 1;
        for (auto& f : cut) f.set(config::kThunderHighHz * (1 - 0.2f * rumbleFar), true);  // 遠いほど低い
        lift.set(config::kThunderLowHz, false);
    }
    while (rumbleLeft > 0) {
        int16_t* out = hal::streamBuffer();
        if (!out) return;
        float fade = 0;
        for (size_t i = 0; i < hal::kStreamLen; ++i) {
            const int n = kAll - rumbleLeft--;
            if (n % 4800 == 0) rumbleTo = 0.3f + chance() * 0.7f;
            rumbleSize += (rumbleTo - rumbleSize) * 0.0003f;
            if (n % 1100 == 0) {  // 1秒に約22回
                rollTo = chance();
                rollTo = 0.12f + 0.88f * rollTo * rollTo;
            }
            rollSize += (rollTo - rollSize) * 0.0035f;
            if (i % 32 == 0) {
                const float t = float(n) / hal::kStreamRate;
                fade = std::min(1.0f, t * 3) * expf(-0.5f * t) * std::min(1.0f, (5 - t) * 0.7f) * config::kThunderLevel * (1 - 0.35f * rumbleFar) * 32767 * 40;
            }
            const float v = lift(cut[2](cut[1](cut[0](chance() * 2 - 1)))) * rumbleSize * rollSize * fade;
            out[i] = int16_t(26000 * v / (26000 + fabsf(v)));  // 大きいところは、割れないように丸める
        }
        hal::streamPush();
    }
}

// ---- 傾き ----
// 左右は、首をかしげる向き（重力）と、向きを変えたとき（回る速さ）の両方で動く。持ち直したら、数秒かけて正面とみなし直す
void lean(uint32_t now) {
    const float dt = std::min(0.2f, (now - tickAt) / 1000.0f);
    tickAt = now;
    const hal::Accel a = hal::accel();
    const float turn = hal::gyro().y, back = std::min(1.0f, dt / config::kTitleRestS);
    if (fabsf(turn) > 1.5f) yaw += turn * dt;
    yaw = std::max(-config::kTitleTurnDeg, std::min(config::kTitleTurnDeg, yaw * (1 - back)));
    const float near = std::min(1.0f, dt * 8);
    leanX += (a.x - leanX) * near;
    leanY += (a.z - leanY) * near;
    restX += (leanX - restX) * back;
    restY += (leanY - restY) * back;
    auto unit = [](float v) { return std::max(-1.0f, std::min(1.0f, v)); };
    panX += (unit(yaw / config::kTitleTurnDeg - (leanX - restX) / config::kTitleLean) - panX) * near;
    panY += (unit(-(leanY - restY) / config::kTitleLean) - panY) * near;
}

void begin() {
    if (!state) {
        const uint32_t from = hal::now();
        state = load() ? 1 : -1;
        hal::log("title layers ok=%d ms=%u", state > 0, unsigned(hal::now() - from));
    }
    const uint32_t now = tickAt = hal::now();
    seed = now | 1;
    const hal::Accel a = hal::accel();
    leanX = restX = a.x;
    leanY = restY = a.z;
    yaw = panX = panY = 0;
    striking = false;
    labelKey = -1;
    nextAt = now + 4000;  // 起動音が鳴り終わってから
    rumbleAt = rumbleLeft = 0;
}

void end() {
    if (ledLit) hal::led(0, 0, 0);
    ledLit = striking = false;
    hal::streamStop();
    rumbleAt = rumbleLeft = 0;
}

// 1コマを描くための値。2つのコアで上半分と下半分を分けて描く
int light8;                // 稲光の強さ 0-256
uint8_t side[320];         // 稲妻に近い空ほど明るい
uint8_t fog[320];          // 霧の濃さ 0-10
int boltDx, boltDy;

inline void unpack(uint32_t c, int& r, int& gr, int& b) { r = c >> 11 & 31, gr = c >> 21 & 63, b = c & 31; }
inline uint32_t pack(int r, int gr, int b) { return uint32_t(std::min(31, r)) << 11 | uint32_t(std::min(63, gr)) << 21 | uint32_t(std::min(31, b)); }

void lightSky(int x, int y, int up, uint32_t* c) {
    const int by = y - boltDy;
    const uint8_t* glow = by >= 0 && by < kSkyRows ? bolt + by * 320 - boltDx : nullptr;
    for (int i = 0; i < 8; ++i, ++x) {
        const int n = light8 * (115 + (side[x] * up >> 8)) >> 8;  // 0-307
        int r, gr, b;
        unpack(c[i], r, gr, b);
        c[i] = pack(r + ((r * n * 11 / 10 + 3 * n) >> 8), gr + ((gr * n * 23 / 20 + 8 * n) >> 8), b + ((b * n * 13 / 10 + 7 * n) >> 8));
        if (glow && x >= boltDx && x < 320 + boltDx && glow[x]) c[i] = mix(c[i], spread(0xEF9F), glow[x] * light8 >> 11);
    }
}
void lightMid(int lit, uint32_t* c) {
    for (int i = 0; i < 8; ++i) {
        int r, gr, b;
        unpack(c[i], r, gr, b);
        if (r >= b + 6) continue;  // 灯りのついた窓は、そのまま
        const int mist = std::max(0, std::min(32, (gr - 13) * 3));
        const int dark = (20 - lit * 29 / 32) * (32 - mist) / 32 - mist / 2;  // 32 で真っ黒
        const int q = 256 - light8 * dark / 32;
        c[i] = pack(r * q >> 8, gr * q >> 8, (b * q + light8 * 2) >> 8);
    }
}

void drawRows(int from, int to) {
    Reader sky, mid, fence, trees;
    const int f = light8;
    for (int y = from; y < to; ++y) {
        const float hill = std::max(0.0f, std::min(1.0f, float(y - kHillTop) / (kHillEnd - kHillTop)));
        sky.open(kSky, y, 0);
        mid.open(kMid, y, kHouse + (1 - kHouse) * hill);
        fence.open(kFence, y, kGate);
        trees.open(kTrees, y, 1);
        const int up = f ? int(256 * expf(-(y - 50) * (y - 50) / 14400.0f)) : 0;
        const int lit = std::max(0, std::min(32, (y - 118) * 32 / 20));  // 丘は、影にしないで照らす
        const int mist = y >= 96 && y < 196 ? std::min(y - 96, 195 - y) * 64 / 100 : 0;
        uint16_t* line = strip + (y - stripY) * 320;
        for (int x = 0; x < 320; x += 8) {
            uint32_t c[8], m[8];
            if (!trees.solid(x)) {
                if (!mid.solid(x)) {
                    sky.colors(x, c);
                    if (f) lightSky(x, y, up, c);
                }
                if (!mid.empty(x)) {
                    uint32_t* to = mid.solid(x) ? c : m;
                    mid.colors(x, to);
                    if (f) lightMid(lit, to);
                    if (to == m) mid.cover8(x, m, c);
                }
                if (!fence.empty(x)) {
                    fence.colors(x, m);
                    if (f) for (auto& v : m) v = mix(v, 0, f * 19 >> 8);
                    fence.cover8(x, m, c);
                }
            }
            if (!trees.empty(x)) {
                uint32_t* to = trees.solid(x) ? c : m;
                trees.colors(x, to);
                if (f) for (int i = 0; i < 8; ++i) to[i] = mix(to[i], 0, f * 14 >> 8);
                if (to == m) trees.cover8(x, m, c);
            }
            for (int i = 0; i < 8; ++i) {
                const int a = fog[x + i] * mist >> 5;
                const uint32_t v = a ? mix(c[i], spread(11 << 11 | 27 << 5 | 15), a) : c[i];
                line[x + i] = __builtin_bswap16(uint16_t(v | v >> 16));
            }
        }
        const auto* over = static_cast<const uint16_t*>(label->getBuffer()) + y * 320;
        for (int x = labelSpan[y].from; x < labelSpan[y].to; ++x) if (over[x] != kClear) line[x] = over[x];
    }
}

// 題名とボタンを描く。key が前と同じなら描き直さない
template <class F> void letter(int key, F&& body) {
    if (state < 1) {
        body();
        return;
    }
    if (key == labelKey) return;
    labelKey = key;
    LGFX_Sprite* screen = g;
    g = label;
    g->fillScreen(TFT_MAGENTA);
    body();
    g = screen;
    for (int y = 0; y < 240; ++y) {
        const auto* p = static_cast<const uint16_t*>(label->getBuffer()) + y * 320;
        int from = 0, to = 320;
        while (from < 320 && p[from] == kClear) ++from;
        while (to > from && p[to - 1] == kClear) --to;
        labelSpan[y] = {int16_t(from), int16_t(to)};
    }
}

// 奥行きのある絵を使えないときの絵。letter() の前に呼ぶ
void drawFlat() {
    if (state > 0) return;
    drawPicture(hal::Picture::Mansion);
    drawFog(96, 100);
}

// letter() の後に呼ぶ
void draw() {
    if (state < 1) return;
    const uint32_t now = hal::now();
    lean(now);
    if (int32_t(now - nextAt) >= 0) strike(now);
    rumble(now);
    const float light = flash(now);
    light8 = int(light * 256);
    if (light8 > 5) hal::led(int(150 * light), int(180 * light), int(255 * light)), ledLit = true;
    else if (ledLit) hal::led(0, 0, 0), ledLit = false;
    fogAt(fog);
    if (light8) for (int x = 0; x < 320; ++x) side[x] = uint8_t(192 * expf(-(x - boltX) * (x - boltX) / 12100.0f));
    boltDx = int(lroundf(panX * config::kTitleShiftX * -kStill)), boltDy = int(lroundf(panY * config::kTitleShiftY * -kStill));
    bool sent = false;
    for (stripY = 0; stripY < 240; stripY += kStrip) {
        strip = strips[stripY / kStrip % 2];
        hal::both([] { drawRows(stripY, stripY + kStrip / 2); }, [] { drawRows(stripY + kStrip / 2, stripY + kStrip); });
        sent = hal::pushStrip(strip, stripY, kStrip);
        if (!sent) memcpy(row(stripY), strip, sizeof(strips[0]));
    }
    if (sent) {
        hal::pushEnd();
        holdFrame = true;  // もう画面へ送った
    }
}

}  // namespace mansion
#pragma GCC pop_options
