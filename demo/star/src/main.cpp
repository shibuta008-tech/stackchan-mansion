// StackChan の顔の画面に、指で一筆書きの星を描くと見分けるデモ。
// 見分ける部分は本編と同じ src/star.h を使う。
#include <M5Unified.h>
#include "../../../src/star.h"

using star::Point;

constexpr uint32_t kLiftMs = 400;    // 指を離してから判定するまで。この間に近くへ触れ直せば続きとみなす
constexpr float kRejoin = 45;        // 続きとみなす距離
constexpr size_t kMaxPoints = 1500;

static M5Canvas c;
static std::vector<Point> stroke;
static bool drawing;
static uint32_t liftedAt;
static int stars, others;

static void line(LovyanGFX& g, Point a, Point b, int r, uint32_t color) {
    g.drawWideLine(a.x, a.y, b.x, b.y, r, color);
}

static void face() {
    static uint32_t blinkAt = 2000;
    uint32_t now = millis();
    if (now > blinkAt + 130) blinkAt = now + 1800 + rand() % 2600;
    int breath = int(3 * sinf(now / 640.0f));
    c.fillScreen(TFT_BLACK);
    for (int x : {90, 230}) {
        if (now >= blinkAt) c.fillRect(x - 8, 94 + breath, 17, 3, TFT_WHITE);
        else c.fillCircle(x, 95 + breath, 8, TFT_WHITE);
    }
    c.fillRect(118, 150 + breath, 90, 4, TFT_WHITE);
    c.setFont(&fonts::lgfxJapanGothicP_16);
    c.setTextDatum(textdatum_t::bottom_center);
    c.setTextColor(c.color565(120, 120, 120));
    c.drawString(("星 " + String(stars) + "　　ちがう " + String(others)).c_str(), 160, 236);
}

static uint32_t gold(float k) { return c.color565(255 * k, 200 * k, 90 * k); }

static void drawStroke(int r, uint32_t color) {
    for (size_t i = 1; i < stroke.size(); ++i) line(c, stroke[i - 1], stroke[i], r, color);
}

// 星だったとき。描いた線が光り、星の中心から光が広がる
static void celebrate() {
    Point m{0, 0};
    for (auto& p : stroke) m.x += p.x / stroke.size(), m.y += p.y / stroke.size();
    uint32_t start = millis();
    int note = 0;
    constexpr int kNotes[] = {784, 988, 1319};
    for (uint32_t t = 0; t < 1900; t = millis() - start) {
        M5.update();
        if (note < 3 && t >= uint32_t(note * 140)) {
            M5.Speaker.tone(kNotes[note], note == 2 ? 260 : 110);
            ++note;
        }
        float grow = std::min(1.0f, t / 500.0f), fade = t < 1400 ? 1 : (1900 - t) / 500.0f;
        c.fillScreen(TFT_BLACK);
        for (int i = 0; i < 12; ++i) {
            float a = i * float(M_PI) / 6 + t / 2500.0f, far = 330 * grow;
            c.fillTriangle(m.x, m.y, m.x + far * cosf(a), m.y + far * sinf(a), m.x + far * cosf(a + .2f), m.y + far * sinf(a + .2f), gold(.25f * fade));
        }
        drawStroke(5, gold(fade));
        drawStroke(2, c.color565(255 * fade, 245 * fade, 210 * fade));
        c.pushSprite(&M5.Display, 0, 0);
    }
}

// 星ではなかったとき。線が静かに消える
static void vanish() {
    uint32_t start = millis();
    for (uint32_t t = 0; t < 450; t = millis() - start) {
        M5.update();
        face();
        drawStroke(3, gold(.6f * (1 - t / 450.0f)));
        c.pushSprite(&M5.Display, 0, 0);
    }
}

static void finish() {
    uint32_t t = micros();
    auto r = star::judge(stroke);
    t = micros() - t;
    bool tap = stroke.size() < 8 || r.size < 15;  // 触れただけ
    Serial.printf("STROKE %s n=%d size=%d gap=%.2f turn=%.0f cross=%d bend=%.3f took=%dus\n", r.ok ? "STAR" : tap ? "tap" : "other",
                  int(stroke.size()), int(r.size), r.gap, r.turn, r.cross, r.bend, int(t));
    if (!tap) {
        for (size_t i = 0; i < stroke.size(); ++i) Serial.printf("%s%d,%d%s", i % 16 ? " " : "PTS ", int(stroke[i].x), int(stroke[i].y), i % 16 == 15 || i + 1 == stroke.size() ? "\n" : "");
        if (r.ok) ++stars, celebrate();
        else ++others, vanish();
    }
    stroke.clear();
}

void setup() {
    M5.begin(M5.config());
    Serial.begin(115200);
    M5.Speaker.setVolume(70);
    M5.Display.setBrightness(255);
    c.setColorDepth(16);
    c.setPsram(true);
    bool ok = c.createSprite(320, 240);
    stroke.reserve(kMaxPoints);
    delay(300);
    Serial.printf("STAR demo ready sprite=%d touch=%d\n", ok, M5.Touch.isEnabled());
}

void loop() {
    M5.update();
    bool touched = M5.Touch.getCount() > 0 && M5.Touch.getDetail(0).isPressed();
    if (touched) {
        auto d = M5.Touch.getDetail(0);
        Point p{float(d.x), float(d.y)};
        if (!drawing && !stroke.empty() && std::hypot(p.x - stroke.back().x, p.y - stroke.back().y) > kRejoin) finish();
        else {
            // 描いている間は顔を描き直さず、線だけを足す。指の位置を細かく読むため
            if (stroke.empty()) stroke.push_back(p);
            else if (std::hypot(p.x - stroke.back().x, p.y - stroke.back().y) >= 2 && stroke.size() < kMaxPoints) {
                line(M5.Display, stroke.back(), p, 3, gold(.8f));
                stroke.push_back(p);
            }
            drawing = true;
        }
    } else if (drawing) {
        drawing = false;
        liftedAt = millis();
    } else if (!stroke.empty()) {
        if (millis() - liftedAt >= kLiftMs) finish();
    } else {
        face();
        c.pushSprite(&M5.Display, 0, 0);
    }
    delay(2);
}
