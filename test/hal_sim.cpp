#include "hal_sim.h"

#include <math.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

#include <string>

#include "../src/hal.h"
#include "../src/song.h"

namespace sim {
World w;
static bool prevTouch, pressed;
static uint32_t micStart, micNext;
static uint32_t songEnd;
static uint8_t frame[hal::kCamW * hal::kCamH * 2];
static int history[4096];  // 20ms ごとの音量
void advance(uint32_t ms) {
    w.now += ms;
    history[w.now / 20 % 4096] = w.sound;
    if (w.now >= songEnd) w.song = false;
}
}  // namespace sim
using sim::w;

namespace hal {
bool begin() { return true; }
void update() {
    sim::pressed = w.touching && !sim::prevTouch;
    sim::prevTouch = w.touching;
    if (w.homing) {  // 45度/秒で正面へ
        float d = 140 - w.neck, one = 45 * 0.02f;
        w.neck += std::max(-one, std::min(one, d));
        w.homing = fabsf(d) > one;
    }
}
uint32_t now() { return w.now; }
void push(LGFX_Sprite&, int, int, int, int) {}
void push(LGFX_Sprite&) {}
void brightness(uint8_t) {}
Touch touch() {
    Touch t;
    t.down = w.touching;
    t.pressed = sim::pressed;
    t.x = w.x;
    t.y = w.y;
    return t;
}
uint8_t head() { return w.head | w.headWeak; }
void headLevels(int (&level)[3]) {
    for (int i = 0; i < 3; ++i) level[i] = w.head >> i & 1 ? 3 : w.headWeak >> i & 1;
}
bool pushStrip(const uint16_t*, int, int) { return false; }
void pushEnd() {}
void both(void (*here)(), void (*there)()) { here(), there(); }
bool ambientOk() { return true; }
uint16_t ambient() { return w.lux; }
Accel accel() {
    Accel a;
    auto shake = [] { return w.tremor * (rand() % 201 - 100) / 100.0f; };
    a.x = w.ax + shake();
    a.y = w.ay + shake();
    a.z = w.az + shake();
    return a;
}
Gyro gyro() {
    Gyro v;
    float rate = -w.turn + w.drift + (rand() % 100 - 50) / 100.0f;
    v.x = w.ax * rate;
    v.y = w.ay * rate;
    v.z = w.az * rate;
    return v;
}
float neck() { return w.neck; }
float neckAway() { return fabsf(w.neck - 140); }
void neckHome() {
    w.homing = true;
    if (w.touching || w.ay < 0.8f || w.turn) ++w.ruleViolations, log("!! motor while held");  // 手に持っているときに動かしてはいけない
}
void neckShake() {
    ++w.shakes;
    if (w.touching || w.ay < 0.8f || w.turn) ++w.ruleViolations, log("!! motor while held");
}
bool neckMoving() { return w.homing; }
void led(uint8_t r, uint8_t g, uint8_t b) {
    w.led = r || g || b;
    w.ledColor = r << 16 | g << 8 | b;
}
void tone(int, int) {
    ++w.tones;
    if (w.micOn) ++w.ruleViolations, log("!! tone while mic");
}
uint32_t songPlay() {
    w.song = true;
    if (w.micOn) ++w.ruleViolations;
    constexpr uint32_t ms = uint64_t(kSongSamples) * 1000 / kSongRate;
    sim::songEnd = w.now + ms;
    return ms;
}
void songStop() { w.song = false; }
void bang() {
    ++w.bangs;
    if (w.micOn) ++w.ruleViolations;
}
void meow() {
    ++w.meows;
    if (w.micOn) ++w.ruleViolations;
}
void chimePlay() {
    ++w.chimes;
    w.chimeAt = w.now;
    if (w.micOn) ++w.ruleViolations;
}
static int16_t streamed[kStreamLen];
constexpr uint32_t kStreamMs = kStreamLen * 1000 / kStreamRate;
int16_t* streamBuffer() { return w.micOn || (w.streamEnd > w.now && w.streamEnd - w.now > kStreamMs) ? nullptr : streamed; }
void streamPush() {
    if (w.micOn || w.song) ++w.ruleViolations;
    if (w.streamEnd && w.streamEnd < w.now) ++w.streamGaps;
    w.streamEnd = std::max(w.streamEnd, w.now) + kStreamMs;
    w.stream.insert(w.stream.end(), streamed, streamed + kStreamLen);
}
void streamStop() { w.streamEnd = 0; }
bool cameraBegin() {
    if (w.cameraBroken) return false;
    w.cameraOn = true;
    return true;
}
const uint8_t* cameraFrame() {
    if (!w.cameraOn) return nullptr;
    uint8_t* p = sim::frame;
    int hand = 160 + int(90 * sinf(w.now / 130.0f));
    for (int y = 0; y < kCamH; ++y)
        for (int x = 0; x < kCamW; ++x) {
            int v = 90 + y / 6;
            int dx = x - 160, dy = (y - 96) * 4 / 5;
            if (dx * dx + dy * dy < 46 * 46) v = 190;
            if (y > 150 && abs(dx) < 90 - (170 - y) / 2) v = 50;
            if (y > 70 && y < 86 && abs(abs(dx) - 18) < 5) v = 30;
            if (w.rise >= 0 && abs(x - 170) < 44 && y > 240 - int(w.rise * 210) && y < 340 - int(w.rise * 210)) v = 225;
            if (w.waving && abs(x - hand) < 34 && abs(y - 90) < 44) v = 225;
            if (w.body >= 0 && fabsf(x - 320 * (1 - w.body)) < 46 && y > 40) v = 215;  // 映像は左右が逆に写る
            if (w.darkSide & 2 && x < 160) v = 8;
            if (w.darkSide & 1 && x >= 160) v = 8;
            v = w.lensCovered || w.lux < 20 ? 2 : v + rand() % 6;
            int r = v, gr = v, b = v;
            if (w.show && v > 2 && y > 10 && y < 190 && abs(dx) < 90) {
                int s = w.show == 6 ? (dx < 0 ? 2 : 4) : w.show;
                r = s == 1 ? 215 : s == 2 ? 205 : s == 4 ? 70 : 190;
                gr = s == 1 ? 214 : s == 2 ? 60 : s == 4 ? 110 : 150;
                b = s == 1 ? 212 : s == 2 ? 70 : s == 4 ? 190 : 145;
            }
            uint16_t c = ((r & 0xF8) << 8) | ((gr & 0xFC) << 3) | (b >> 3);
            *p++ = c >> 8;
            *p++ = c & 0xFF;
        }
    return sim::frame;
}
bool cameraReady() { return w.cameraOn && w.now % 3 == 0; }
void cameraAutoColor(bool on) { w.autoColor = on; }
bool nearBegin() { return w.nearOn = true; }
int nearness() { return w.nearOn ? w.near + rand() % 5 : 0; }
void nearEnd() { w.nearOn = false; }
bool magnet(float& x, float& y, float& z) {
    x = w.mag[0];
    y = w.mag[1];
    z = w.mag[2];
    return true;
}
bool nfcBegin() { return w.nfcOn = true; }
Card nfcLook() { return w.nfcOn ? Card(w.card) : Card::None; }
void nfcEnd() { w.nfcOn = false; }
bool wifiBegin() { return w.wifiOn = !w.wifiBroken; }
const char* wifiCode() { return "WIFI:T:WPA;S:StackChan-1A2B;P:01234567;;"; }
const char* wifiUrl() { return "http://192.168.4.1/"; }
Link wifiLink() { return w.wifiOn ? Link(w.link) : Link::Waiting; }
void wifiEnd() { w.wifiOn = false; }
uint32_t remoteCount() { return w.remote; }
void cameraEnd() { w.cameraOn = false; }
bool micBegin() {
    if (w.streamEnd > w.now) ++w.ruleViolations;  // 曲を止めてから聞き始める
    w.micOn = true;
    sim::micStart = w.now;
    sim::micNext = 0;
    return true;
}
bool micPoll(MicChunk& out) {
    // 実機と同じく 200ms 分がまとめて届く
    if (!w.micOn || sim::micStart + (sim::micNext / 10 + 1) * 10 * kMicChunkMs > w.now) return false;
    out.index = sim::micNext++;
    out.rms = w.micBroken ? 0 : sim::history[(sim::micStart / 20 + out.index + 1) % 4096] + rand() % 20;
    return true;
}
void micEnd() {
    w.micOn = false;
}
static const uint8_t* wholeFile(const char* name, std::vector<uint8_t>& d, size_t& size) {
    if (d.empty()) {
        if (FILE* f = fopen(name, "rb")) {
            d.resize(1000000);
            d.resize(fread(d.data(), 1, d.size(), f));
            fclose(f);
        }
    }
    size = d.size();
    return d.data();
}
const uint8_t* openingVideo(size_t& size) {
    static std::vector<uint8_t> d;
    return wholeFile("assets/opening.bin", d, size);
}
const uint8_t* catVideo(size_t& size) {
    static std::vector<uint8_t> d;
    return wholeFile("assets/cat.bin", d, size);
}
const uint8_t* titleLayers(size_t& size) {
    static std::vector<uint8_t> d;
    return wholeFile("assets/title.bin", d, size);
}
const uint8_t* picture(Picture p, size_t& size) {
    ++w.pictures;
    static const char* const kNames[] = {"study", "desk", "shelf", "tape", "note", "tarot", "safe",
                                         "glasses", "book", "book_open", "toy", "key", "drawer", "drawer_open", "paper",
                                         "mansion", "phone", "phone_off", "road", "intercom", "door", "saya", "saya_sad", "saya_plea", "stackchan",
                                         "shadow", "villain", "villain_knife", "photo", "map", "hall", "device", "fog",
                                         "post", "post_inside", "post_dawn", "sky", "field", "whale", "whale_sleep", "iron_star",
                                         "city", "city_sleep", "hill", "water", "train", "roads", "boat",
                                         "station", "gate", "signal", "frogs", "crossing", "rail_map", "trolley", "station_clear",
                                         "sea", "pocha", "pocha_open", "shallow", "bridge", "steam", "steam_way", "harbor", "breakfast",
                                         "office", "form", "window", "town", "counter", "slip", "home", "ledger",
                                         "valley", "altar", "homes", "lattice", "tags", "assembly", "border", "valley_night",
                                         "entry", "corridor", "lock", "handle", "mist", "pale", "tall", "behind",
                                         "room", "beam", "chair", "wall", "lying", "hand", "exit", "left"};
    static std::vector<uint8_t> all[sizeof(kNames) / sizeof(*kNames)];
    auto& d = all[int(p)];
    if (d.empty()) {
        if (FILE* f = fopen((std::string("assets/img/") + kNames[int(p)] + ".jpg").c_str(), "rb")) {
            d.resize(100000);
            d.resize(fread(d.data(), 1, d.size(), f));
            fclose(f);
        }
    }
    size = d.size();
    return d.data();
}
void saveLanguage(int index) { w.language = index; }
void setVolume(uint8_t volume) { w.volume = volume; }
void saveVolume(int level) { w.level = level; }
int loadVolume() { return w.level; }
void saveExtra(uint64_t bits) { w.extra = bits; }
uint64_t loadExtra() { return w.extra; }
int loadLanguage() { return w.language; }
void save(const void* data, size_t size) {
    auto* p = static_cast<const uint8_t*>(data);
    w.saved.assign(p, p + size);
    ++w.saves;
}
bool load(void* data, size_t size) {
    if (w.saved.empty() || w.saved.size() != size) return false;
    memcpy(data, w.saved.data(), size);
    return true;
}
void log(const char* fmt, ...) {
    va_list args;
    va_start(args, fmt);
    printf("    [%6u] ", w.now);
    vprintf(fmt, args);
    printf("\n");
    va_end(args);
}
}  // namespace hal
