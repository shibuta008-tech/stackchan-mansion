// StackChan (SKU:K151 / CoreS3) 用の実装。サーボを動かすのは neckHome と neckShake だけ。
#include <M5Unified.h>
#include <M5UnitUnified.h>
#include <M5UnitUnifiedNFC.h>
#include <Preferences.h>
#include <WiFi.h>
#include <esp_camera.h>
#include <esp_heap_caps.h>
#include <esp_http_server.h>
#include <math.h>
#include <mp3dec.h>
#include <stdarg.h>
#include <string.h>

#include "config.h"
#include "hal.h"
#include "page.h"
#include "song.h"
#include "tonegen.h"

// esp32-camera の内部関数。
extern "C" {
int SCCB_Deinit(void);  // 設定用の I2C だけを手放す
void cam_start(void);   // 映像の取り込みを再開する
void cam_stop(void);    // 映像の取り込みを一時停止する
// platformio.ini の board_build.embed_files で組み込んだ音源
extern const uint8_t kSongStart[] asm("_binary_assets_warabe_mp3_start");
extern const uint8_t kSongEnd[] asm("_binary_assets_warabe_mp3_end");
extern const uint8_t kOpeningStart[] asm("_binary_assets_opening_bin_start");
extern const uint8_t kOpeningEnd[] asm("_binary_assets_opening_bin_end");
extern const uint8_t kTitleStart[] asm("_binary_assets_title_bin_start");
extern const uint8_t kTitleEnd[] asm("_binary_assets_title_bin_end");
extern const uint8_t kCatStart[] asm("_binary_assets_cat_bin_start");
extern const uint8_t kCatEnd[] asm("_binary_assets_cat_bin_end");
extern const uint8_t kBangStart[] asm("_binary_assets_bang_wav_start");
extern const uint8_t kBangEnd[] asm("_binary_assets_bang_wav_end");
extern const uint8_t kMeowStart[] asm("_binary_assets_meow_wav_start");
extern const uint8_t kMeowEnd[] asm("_binary_assets_meow_wav_end");
extern const uint8_t kChimeStart[] asm("_binary_assets_chime_wav_start");
extern const uint8_t kChimeEnd[] asm("_binary_assets_chime_wav_end");
#define PICTURE(name) \
    extern const uint8_t name##Start[] asm("_binary_assets_img_" #name "_jpg_start"); \
    extern const uint8_t name##End[] asm("_binary_assets_img_" #name "_jpg_end");
PICTURE(study)
PICTURE(desk)
PICTURE(shelf)
PICTURE(tape)
PICTURE(note)
PICTURE(tarot)
PICTURE(safe)
PICTURE(glasses)
PICTURE(book)
PICTURE(book_open)
PICTURE(toy)
PICTURE(key)
PICTURE(drawer)
PICTURE(drawer_open)
PICTURE(paper)
PICTURE(mansion)
PICTURE(phone)
PICTURE(phone_off)
PICTURE(road)
PICTURE(intercom)
PICTURE(door)
PICTURE(saya)
PICTURE(saya_sad)
PICTURE(saya_plea)
PICTURE(stackchan)
PICTURE(shadow)
PICTURE(villain)
PICTURE(villain_knife)
PICTURE(photo)
PICTURE(map)
PICTURE(hall)
PICTURE(device)
PICTURE(fog)
PICTURE(post)
PICTURE(post_inside)
PICTURE(post_dawn)
PICTURE(sky)
PICTURE(field)
PICTURE(whale)
PICTURE(whale_sleep)
PICTURE(iron_star)
PICTURE(city)
PICTURE(city_sleep)
PICTURE(hill)
PICTURE(water)
PICTURE(train)
PICTURE(roads)
PICTURE(boat)
PICTURE(station)
PICTURE(gate)
PICTURE(signal)
PICTURE(frogs)
PICTURE(crossing)
PICTURE(rail_map)
PICTURE(trolley)
PICTURE(station_clear)
PICTURE(sea)
PICTURE(pocha)
PICTURE(pocha_open)
PICTURE(shallow)
PICTURE(bridge)
PICTURE(steam)
PICTURE(steam_way)
PICTURE(harbor)
PICTURE(breakfast)
PICTURE(office)
PICTURE(form)
PICTURE(window)
PICTURE(town)
PICTURE(counter)
PICTURE(slip)
PICTURE(home)
PICTURE(ledger)
PICTURE(valley)
PICTURE(altar)
PICTURE(homes)
PICTURE(lattice)
PICTURE(tags)
PICTURE(assembly)
PICTURE(border)
PICTURE(valley_night)
PICTURE(entry)
PICTURE(corridor)
PICTURE(lock)
PICTURE(handle)
PICTURE(mist)
PICTURE(pale)
PICTURE(tall)
PICTURE(behind)
PICTURE(room)
PICTURE(beam)
PICTURE(chair)
PICTURE(wall)
PICTURE(lying)
PICTURE(hand)
PICTURE(exit)
PICTURE(left)
}

namespace {

constexpr uint32_t kI2cFreq = 100000;
constexpr uint8_t kLtr553 = 0x23;  // 照度センサー
constexpr uint8_t kSi12t = 0x68;   // 頭の3ゾーンタッチ
constexpr uint8_t kPy32 = 0x6F;    // LED とサーボの電源をまとめる拡張チップ

constexpr uint32_t kMicRate = 16000;
constexpr size_t kChunkLen = kMicRate * hal::kMicChunkMs / 1000;
// 録音の予約は2件までなので、1件を200msにして描画の遅れで音が途切れないようにする
constexpr uint32_t kBlockChunks = 10;
// 音量を測る間だけ使う使い回しの領域（0.8秒分）。声は残さない
constexpr uint32_t kRingChunks = 40;

constexpr uint32_t kToneRate = 16000;
constexpr size_t kToneMax = kToneRate * 8 / 10;
constexpr int kToneChannels = 4;  // 効果音は 0-3、歌は 4 番で鳴らす
constexpr int kSongChannel = 4;
constexpr int kChimeChannel = 5;

bool g_cameraReady = false;
bool g_cameraOn = false;
bool g_micOn = false;
bool g_ambientOk = false;
bool g_headOk = false;
bool g_ledOk = false;
camera_fb_t* g_frame = nullptr;
int16_t* g_rec = nullptr;
int16_t* g_tone = nullptr;
uint32_t g_speakerAt = 0;  // スピーカーを使い始めた時刻
uint32_t g_queued = 0;    // 予約した件数（200ms単位）
uint32_t g_consumed = 0;  // 読み出した区間（20ms単位）

// NFC（ST25R3916）。頭の上のアンテナで、カードがあるかどうかと種類だけを調べる。番号や中身は読まない
m5::unit::UnitUnified g_units;
m5::unit::UnitNFC g_nfc;
m5::nfc::NFCLayerA g_nfcA{g_nfc};
m5::nfc::NFCLayerB g_nfcB{g_nfc};
m5::nfc::NFCLayerF g_nfcF{g_nfc};
bool g_nfcOk = false;
int g_nfcKind = 0;    // 次に調べる種類
int g_nfcMiss = 0;    // 続けて見つからなかった回数
uint32_t g_nfcAt = 0; // 今の種類に合わせて電波を出し始めた時刻（0=まだ）
hal::Card g_card = hal::Card::None;

httpd_handle_t g_server = nullptr;
bool g_wifiOn = false;
volatile bool g_pageOpened = false;
char g_wifiCode[64];

esp_err_t sendPage(httpd_req_t* req) {
    g_pageOpened = true;
    httpd_resp_set_type(req, "text/html; charset=utf-8");
    httpd_resp_set_hdr(req, "Cache-Control", "no-store");
    return httpd_resp_send(req, kConnectedPage, HTTPD_RESP_USE_STRLEN);
}

bool ambientInit() {
    auto& i2c = M5.In_I2C;
    // 利得8倍 + 測定開始。積分100ms / 測定間隔100ms
    return i2c.writeRegister8(kLtr553, 0x85, 0x01, kI2cFreq) &&
           i2c.writeRegister8(kLtr553, 0x80, (0x03 << 2) | 0x01, kI2cFreq);
}

// レジスタの設定値は M5Stack の StackChan-BSP (MIT License,
// Copyright (c) 2026 M5Stack Technology CO LTD) の Si12T ドライバに合わせた。
bool headInit() {
    static constexpr uint8_t table[][2] = {
        {0x0A, 0x00}, {0x0B, 0x00}, {0x0C, 0x00}, {0x0D, 0x00}, {0x0E, 0x00}, {0x0F, 0x00},
        {0x09, 0x0F}, {0x09, 0x07}, {0x08, 0x22},
        {0x02, 0x33}, {0x03, 0x33}, {0x04, 0x33}, {0x05, 0x33}, {0x06, 0x33},
    };
    for (auto& r : table) {
        if (!M5.In_I2C.writeRegister8(kSi12t, r[0], r[1], kI2cFreq)) return false;
    }
    return true;
}

// 手順は StackChan-BSP（同上）の io_expander_init に合わせた。
// LED はサーボと同じ電源なので、電源を入れるとサーボの向きも読めるようになる。
bool ledInit() {
    auto& i2c = M5.In_I2C;
    uint32_t start = millis();
    uint8_t version = 0;
    while (!i2c.readRegister(kPy32, 0x02, &version, 1, kI2cFreq) || version == 0 || version == 0xFF) {
        if (millis() - start > 1200) return false;  // 電源投入直後は応答が遅い
        delay(50);
    }
    bool ok = i2c.bitOn(kPy32, 0x03, 1 << 0, kI2cFreq) &&   // 端子0（電源）を出力にして入れる
              i2c.bitOn(kPy32, 0x09, 1 << 0, kI2cFreq) &&
              i2c.bitOn(kPy32, 0x05, 1 << 0, kI2cFreq);
    delay(100);
    constexpr uint8_t kPin13 = 1 << 5;                      // 端子13（LED）
    return ok && i2c.bitOn(kPy32, 0x04, kPin13, kI2cFreq) &&
           i2c.bitOff(kPy32, 0x0C, kPin13, kI2cFreq) &&
           i2c.bitOn(kPy32, 0x0A, kPin13, kI2cFreq) &&
           i2c.bitOff(kPy32, 0x14, kPin13, kI2cFreq) &&
           i2c.writeRegister8(kPy32, 0x24, 12, kI2cFreq);
}

// 首のモーター。配線と通信の形、正面の決め方は StackChan-BSP（同上）に合わせた。1目盛りは 0.3125 度
struct Servo {
    uint8_t id;
    int home;         // 正面の位置。公式の校正値が本体に残っていれば、begin で置き換える
    const char* key;  // 校正値の名前
};
Servo g_yaw = {1, config::kNeckFrontYaw, "zero_pos_1"}, g_pitch = {2, config::kNeckFrontPitch, "zero_pos_2"};
constexpr float kDegPerStep = 0.3125f;
constexpr uint8_t kServoRead = 2, kServoWrite = 3;
constexpr uint8_t kServoTorque = 40, kServoGoal = 42, kServoPosition = 56;
uint32_t g_homeEnd = 0;  // 正面へ戻し終える時刻（0=動かしていない）

// 指令を送って返事を待つ。返事の中身（want バイト）が正しく届けば true
bool servoAsk(uint8_t id, uint8_t inst, uint8_t addr, const uint8_t* data, int len, uint8_t* reply, int want) {
    while (Serial1.available()) Serial1.read();
    uint8_t q[16] = {0xFF, 0xFF, id, uint8_t(len + 3), inst, addr};
    memcpy(q + 6, data, len);
    uint8_t sum = 0;
    for (int i = 2; i < 6 + len; ++i) sum += q[i];
    q[6 + len] = ~sum;
    Serial1.write(q, 7 + len);
    uint8_t r[12];  // FF FF ID 長さ 状態 中身 検査
    int got = 0;
    uint32_t start = micros();
    while (got < 6 + want && micros() - start < 4000) {
        if (!Serial1.available()) continue;
        r[got] = Serial1.read();
        got = got < 2 && r[got] != 0xFF ? 0 : got + 1;
    }
    if (got < 6 + want || r[2] != id) return false;
    sum = 0;
    for (int i = 2; i < 5 + want; ++i) sum += r[i];
    if (uint8_t(~sum) != r[5 + want]) return false;
    memcpy(reply, r + 5, want);
    return true;
}
// 今の位置。読めなければ -1
int servoPosition(const Servo& s) {
    uint8_t size = 2, r[2];
    return servoAsk(s.id, kServoRead, kServoPosition, &size, 1, r, 2) ? r[0] << 8 | r[1] : -1;
}
void servoMove(const Servo& s, int position, int ms) {
    uint8_t d[] = {uint8_t(position >> 8), uint8_t(position), uint8_t(ms >> 8), uint8_t(ms), 0, 0}, none;
    servoAsk(s.id, kServoWrite, kServoGoal, d, sizeof(d), &none, 0);
}
void servoRelease(const Servo& s) {
    uint8_t off = 0, none;
    servoAsk(s.id, kServoWrite, kServoTorque, &off, 1, &none, 0);
}
void servoBegin() {
    Serial1.begin(1000000, SERIAL_8N1, 7, 6);
    Preferences saved;
    if (!saved.begin("servo", true)) return;  // 校正値がなければ、起動時に NOT_FOUND と記録されるが問題ない
    for (Servo* s : {&g_yaw, &g_pitch}) {
        int v = saved.getInt(s->key, -1);
        if (v >= 0 && v <= 1000) s->home = v;
    }
    saved.end();
}

// 赤外線の受信。端子の番号は StackChan-BSP（同上）の例に合わせた。信号の中身は調べず、
// リモコンらしい長さの点滅が続いたら1回と数えるので、メーカーを問わない
constexpr int kRemotePin = 10;
volatile uint32_t g_remote = 0;
void IRAM_ATTR onRemote() {
    static uint32_t last = 0;
    static int marks = 0;
    uint32_t now = micros(), width = now - last;
    last = now;
    if (width < 150 || width > 20000) {
        marks = 0;
    } else if (gpio_get_level(gpio_num_t(kRemotePin))) {  // 光っていた区間が終わった
        if (++marks == config::kRemoteMarks) g_remote = g_remote + 1;
    }
}

camera_config_t cameraConfig() {
    camera_config_t c = {};
    c.pin_pwdn = -1;
    c.pin_reset = -1;
    c.pin_xclk = -1;
    c.pin_sccb_sda = 12;
    c.pin_sccb_scl = 11;
    c.pin_d7 = 47;
    c.pin_d6 = 48;
    c.pin_d5 = 16;
    c.pin_d4 = 15;
    c.pin_d3 = 42;
    c.pin_d2 = 41;
    c.pin_d1 = 40;
    c.pin_d0 = 39;
    c.pin_vsync = 46;
    c.pin_href = 38;
    c.pin_pclk = 45;
    c.xclk_freq_hz = 20000000;
    c.ledc_timer = LEDC_TIMER_0;
    c.ledc_channel = LEDC_CHANNEL_0;
    c.pixel_format = PIXFORMAT_RGB565;
    c.frame_size = FRAMESIZE_QVGA;
    c.fb_count = 2;
    c.fb_location = CAMERA_FB_IN_PSRAM;
    c.grab_mode = CAMERA_GRAB_LATEST;
    c.sccb_i2c_port = -1;
    return c;
}

void releaseFrame() {
    if (g_frame) esp_camera_fb_return(g_frame);
    g_frame = nullptr;
}

void queueMic() {
    while (M5.Mic.isRecording() < 2) {
        int16_t* dst = g_rec + (g_queued * kBlockChunks % kRingChunks) * kChunkLen;
        if (!M5.Mic.record(dst, kChunkLen * kBlockChunks, kMicRate)) break;
        ++g_queued;
    }
}

// 歌の mp3 を、最初に鳴らすときに1回だけ、裏で音に直しておく（約2.3MB）。2回目からは g_song をそのまま鳴らす
int16_t* g_song = nullptr;
volatile uint32_t g_songReady = 0;  // ここまで音に直した
void decodeSong(void*) {
    static int16_t frame[MAX_NGRAN * MAX_NCHAN * MAX_NSAMP];
    uint32_t start = millis();
    int bad = 0, left = kSongEnd - kSongStart;
    auto* p = const_cast<uint8_t*>(kSongStart);
    HMP3Decoder decoder = MP3InitDecoder();
    for (int count = 0; decoder && left > 0 && g_songReady < kSongSamples; ++count) {
        int skip = MP3FindSyncWord(p, left);
        if (skip < 0) break;
        p += skip;
        left -= skip;
        const uint8_t* from = p;
        if (MP3Decode(decoder, &p, &left, frame, 0) != ERR_MP3_NONE) {
            ++bad;
            if (p == from) ++p, --left;
            continue;
        }
        MP3FrameInfo info;
        MP3GetLastFrameInfo(decoder, &info);
        uint32_t at = g_songReady, n = std::min<uint32_t>(info.outputSamps, kSongSamples - at);
        for (uint32_t i = 0; i < n; ++i) {
            g_song[at + i] = int16_t(std::clamp(frame[i] * kSongGain, -32767.0f, 32767.0f));
        }
        g_songReady = at + n;
        if (count % 32 == 31) vTaskDelay(1);  // ほかの処理に譲る
    }
    if (decoder) MP3FreeDecoder(decoder);
    hal::log("song samples=%u/%u bad=%d ms=%u", unsigned(g_songReady), unsigned(kSongSamples), bad, unsigned(millis() - start));
    vTaskDelete(nullptr);
}

}  // namespace

namespace hal {

bool begin() {
    auto cfg = M5.config();
    M5.begin(cfg);
    Serial.begin(115200);
    g_rec = static_cast<int16_t*>(
        heap_caps_calloc(kRingChunks * kChunkLen, sizeof(int16_t), MALLOC_CAP_SPIRAM));
    g_tone = static_cast<int16_t*>(
        heap_caps_malloc(kToneChannels * kToneMax * sizeof(int16_t), MALLOC_CAP_SPIRAM));
    g_song = static_cast<int16_t*>(heap_caps_calloc(kSongSamples, sizeof(int16_t), MALLOC_CAP_SPIRAM));
    g_ambientOk = ambientInit();
    g_headOk = headInit();
    g_ledOk = ledInit();
    servoBegin();
    pinMode(kRemotePin, INPUT_PULLUP);
    attachInterrupt(kRemotePin, onRemote, CHANGE);
    delay(100);
    led(0, 0, 0);
    log("ambient=%d head=%d rec=%d led=%d imu=%d neck=%d/%d,%d/%d", g_ambientOk, g_headOk, g_rec != nullptr, g_ledOk,
        M5.Imu.isEnabled(), servoPosition(g_yaw), g_yaw.home, servoPosition(g_pitch), g_pitch.home);
    return g_ambientOk && g_headOk && g_rec;
}

// 首を震わせる。そのときの向きを中心に、左右へ約3度。手で押さえられて動かないか、大きく回されたら、すぐ力を抜く
constexpr int8_t kShake[] = {10, -10, 10, -10, 7, -7, 4, 0};  // 中心からの目盛り
int g_shakeStep = -1, g_shakeBase, g_shakeSwing;
uint32_t g_shakeNext;
void shakeTick() {
    if (g_shakeStep < 0 || int32_t(millis() - g_shakeNext) < 0) return;
    const int at = servoPosition(g_yaw), off = at < 0 ? 999 : abs(at - g_shakeBase);
    if (off < 999) g_shakeSwing = std::max(g_shakeSwing, off);
    const bool held = off > 26 || (g_shakeStep >= 4 && g_shakeSwing < 2);
    if (held || g_shakeStep >= int(sizeof(kShake))) {
        servoRelease(g_yaw);
        log("neck shake end=%d base=%d swing=%d held=%d", at, g_shakeBase, g_shakeSwing, held);
        g_shakeStep = -1;
        return;
    }
    servoMove(g_yaw, g_shakeBase + kShake[g_shakeStep], 60);
    g_shakeNext = millis() + (++g_shakeStep == sizeof(kShake) ? 250 : 80);
}

void update() {
    M5.update();
    shakeTick();
    if (g_homeEnd && int32_t(millis() - g_homeEnd) >= 0) {
        // 着いたら力を抜く。手で押さえられて着けなくても、押し続けない
        servoRelease(g_yaw);
        servoRelease(g_pitch);
        g_homeEnd = 0;
        log("neck home done=%d,%d", servoPosition(g_yaw), servoPosition(g_pitch));
    }
}

uint32_t now() { return millis(); }

static TaskHandle_t g_helper = nullptr, g_asker = nullptr;
static void (*volatile g_job)() = nullptr;
void both(void (*here)(), void (*there)()) {
    if (!g_helper) {
        xTaskCreatePinnedToCore([](void*) {
            while (true) {
                ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
                g_job();
                xTaskNotifyGive(g_asker);
            }
        }, "both", 6144, nullptr, 1, &g_helper, 1 - xPortGetCoreID());
    }
    if (!g_helper) {
        here();
        there();
        return;
    }
    g_asker = xTaskGetCurrentTaskHandle();
    g_job = there;
    xTaskNotifyGive(g_helper);
    here();
    ulTaskNotifyTake(pdTRUE, portMAX_DELAY);
}
void push(LGFX_Sprite& canvas) { canvas.pushSprite(&M5.Display, 0, 0); }
void push(LGFX_Sprite& canvas, int x, int y, int w, int h) {
    M5.Display.setClipRect(x, y, w, h);
    canvas.pushSprite(&M5.Display, 0, 0);
    M5.Display.clearClipRect();
}
bool pushStrip(const uint16_t* rows, int y, int h) {
    if (!y) M5.Display.startWrite();
    M5.Display.pushImageDMA(0, y, 320, h, reinterpret_cast<const lgfx::swap565_t*>(rows));
    return true;
}
void pushEnd() { M5.Display.endWrite(); }
void brightness(uint8_t value) { M5.Display.setBrightness(value); }

Touch touch() {
    Touch t;
    if (M5.Touch.getCount() == 0) return t;
    auto d = M5.Touch.getDetail(0);
    t.down = d.isPressed();
    t.pressed = d.wasPressed();
    t.x = d.x;
    t.y = d.y;
    return t;
}

void headLevels(int (&level)[3]) {
    uint8_t raw = 0;
    if (!g_headOk || !M5.In_I2C.readRegister(kSi12t, 0x10, &raw, 1, kI2cFreq)) raw = 0;
    for (int i = 0; i < 3; ++i) level[i] = raw >> (4 - 2 * i) & 3;  // 2bit ずつ 3ch。ch0 が後ろ、ch2 が額側
}
uint8_t head() {
    int level[3];
    headLevels(level);
    return (level[0] ? 1 : 0) | (level[1] ? 2 : 0) | (level[2] ? 4 : 0);
}

bool ambientOk() { return g_ambientOk; }

uint16_t ambient() {
    static uint16_t last = 0;
    uint8_t b[4];  // ch1(赤外), ch0(可視+赤外) の順に読む必要がある
    if (g_ambientOk && M5.In_I2C.readRegister(kLtr553, 0x88, b, 4, kI2cFreq)) {
        last = b[2] | (b[3] << 8);
    }
    return last;
}

Accel accel() {
    static Accel a;
    float x, y, z;
    if (M5.Imu.update() && M5.Imu.getAccel(&x, &y, &z)) {
        a.x = x;
        a.y = y;
        a.z = z;
    }
    return a;
}

float neck() {
    static int failures = 0;
    if (failures > 20) return NAN;  // 応答がなければ、待ち時間を増やさないように諦める
    int v = servoPosition(g_yaw);
    failures = v < 0 ? failures + 1 : 0;
    return v < 0 ? NAN : v * kDegPerStep;
}
float neckAway() {
    int yaw = servoPosition(g_yaw), pitch = servoPosition(g_pitch);
    if (yaw < 0 || pitch < 0) return NAN;
    return kDegPerStep * std::max(abs(yaw - g_yaw.home), abs(pitch - g_pitch.home));
}
void neckHome() {
    float deg = neckAway();
    if (isnan(deg)) return;
    int ms = std::max(700, int(deg / config::kHomeSpeed * 1000));
    log("neck home from=%d,%d to=%d,%d ms=%d", servoPosition(g_yaw), servoPosition(g_pitch), g_yaw.home, g_pitch.home, ms);
    servoMove(g_yaw, g_yaw.home, ms);
    servoMove(g_pitch, g_pitch.home, ms);
    g_homeEnd = millis() + ms + 400;
}
void neckShake() {
    const int at = servoPosition(g_yaw);
    if (at < 0 || abs(at - g_yaw.home) > 200 || g_homeEnd) return;  // 読めないときと、大きく横を向いているときは動かさない
    g_shakeBase = at;
    g_shakeSwing = 0;
    g_shakeNext = millis();
    g_shakeStep = 0;
}
bool neckMoving() { return g_homeEnd != 0 || g_shakeStep >= 0; }

Gyro gyro() {
    Gyro v;
    M5.Imu.getGyro(&v.x, &v.y, &v.z);
    return v;
}

void led(uint8_t r, uint8_t g, uint8_t b) {
    if (!g_ledOk) return;
    uint16_t c = ((r & 0xF8) << 8) | ((g & 0xFC) << 3) | (b >> 3);
    uint8_t data[24];
    for (int i = 0; i < 12; ++i) {
        data[i * 2] = c & 0xFF;
        data[i * 2 + 1] = c >> 8;
    }
    M5.In_I2C.writeRegister(kPy32, 0x30, data, sizeof(data), kI2cFreq);
    M5.In_I2C.bitOn(kPy32, 0x24, 1 << 6, kI2cFreq);  // 反映
}

void tone(int hz, int ms) {
    static int next = 0;
    if (g_micOn || !g_tone) return;
    // 鳴り終わっていない音を途中で切ると雑音になるので、空いている番号で鳴らす
    for (int i = 0; i < kToneChannels && M5.Speaker.isPlaying(next); ++i) next = (next + 1) % kToneChannels;
    if (M5.Speaker.isPlaying(next)) return;
    int16_t* buf = g_tone + next * kToneMax;
    size_t lead = millis() - g_speakerAt < 60 ? kToneRate / 25 : 0;
    size_t n = renderTone(buf, kToneMax, hz, ms, kToneRate, config::kToneLevel, lead);
    M5.Speaker.playRaw(buf, n, kToneRate, false, 1, next);
    next = (next + 1) % kToneChannels;
}

uint32_t songPlay() {
    if (g_micOn || !g_song) return 0;
    static bool started = false;
    if (!started) started = xTaskCreatePinnedToCore(decodeSong, "song", 8192, nullptr, 1, nullptr, 0) == pdPASS;
    // 鳴らす位置に追いつかれないよう、少し先まで音に直ってから鳴らし始める
    for (int i = 0; i < 50 && g_songReady < kSongRate / 2; ++i) delay(10);
    M5.Speaker.playRaw(g_song, kSongSamples, kSongRate, false, 1, kSongChannel, true);
    return uint64_t(kSongSamples) * 1000 / kSongRate;
}

void songStop() { M5.Speaker.stop(kSongChannel); }

void bang() {
    if (!g_micOn) M5.Speaker.playWav(kBangStart, kBangEnd - kBangStart, 1, kChimeChannel, true);
}
void meow() {
    if (!g_micOn) M5.Speaker.playWav(kMeowStart, kMeowEnd - kMeowStart, 1, kChimeChannel, true);
}
const uint8_t* catVideo(size_t& size) {
    size = kCatEnd - kCatStart;
    return kCatStart;
}

void chimePlay() {
    if (!g_micOn) M5.Speaker.playWav(kChimeStart, kChimeEnd - kChimeStart, 1, kChimeChannel, true);
}

// 鳴っているもの、次に鳴るもの、書いている途中のものの3つを順に使う。番号は歌と共用（同時には鳴らさない）
static int16_t* g_stream = nullptr;
static int g_streamNext = 0;
static bool g_streaming = false;
int16_t* streamBuffer() {
    if (g_micOn || M5.Speaker.isPlaying(kSongChannel) >= 2) return nullptr;
    if (!g_stream) {
        g_stream = static_cast<int16_t*>(heap_caps_malloc(3 * kStreamLen * sizeof(int16_t), MALLOC_CAP_SPIRAM));
    }
    return g_stream ? g_stream + g_streamNext * kStreamLen : nullptr;
}
void streamPush() {
    if (g_streaming && !M5.Speaker.isPlaying(kSongChannel)) log("stream late");  // 音が途切れた
    g_streaming = true;
    M5.Speaker.playRaw(g_stream + g_streamNext * kStreamLen, kStreamLen, kStreamRate, false, 1, kSongChannel);
    g_streamNext = (g_streamNext + 1) % 3;
}
void streamStop() {
    if (g_streaming) M5.Speaker.stop(kSongChannel);
    g_streaming = false;
}

// esp_camera_deinit() の後に起動し直すと空の映像しか届かなくなる（実機で確認）。そのため
// 起動は最初の1回だけにし、以後は一時停止と再開で切り替える。設定が済めば I2C は不要なので
// M5Unified に返す。
bool cameraBegin() {
    if (!g_cameraReady) {
        M5.In_I2C.release();
        auto c = cameraConfig();
        esp_err_t err = esp_camera_init(&c);
        if (err == ESP_OK) SCCB_Deinit();
        M5.In_I2C.begin();
        if (err != ESP_OK) {
            log("camera init failed: 0x%x", err);
            return false;
        }
        g_cameraReady = true;
    } else if (!g_cameraOn) {
        esp_camera_return_all();  // 停止前の古い映像を捨てる
        cam_start();
    }
    g_cameraOn = true;
    return true;
}

const uint8_t* cameraFrame() {
    if (!g_cameraOn) return nullptr;
    releaseFrame();
    g_frame = esp_camera_fb_get();
    if (!g_frame) {  // 応答がない。毎回数秒待たされるのを避けるため、ここで諦める
        log("camera timeout");
        cameraEnd();
        return nullptr;
    }
    if (g_frame->len < size_t(kCamW * kCamH * 2)) return nullptr;
    return g_frame->buf;
}

bool cameraReady() { return g_cameraOn && esp_camera_available_frames(); }

void cameraAutoColor(bool on) {
    // カメラのドライバの設定関数は、I2C を M5Unified に返した後は使えないので、直接書き込む
    constexpr uint8_t kCamera = 0x21, kSwitch = 0x22, kAwb = 1 << 1;
    if (on) M5.In_I2C.bitOn(kCamera, kSwitch, kAwb, kI2cFreq);
    else M5.In_I2C.bitOff(kCamera, kSwitch, kAwb, kI2cFreq);
    uint8_t gain[3] = {};
    for (int i = 0; i < 3; ++i) M5.In_I2C.readRegister(kCamera, 0x5a + i, &gain[i], 1, kI2cFreq);
    log("color auto=%d gain=%02x,%02x,%02x", on, gain[0], gain[1], gain[2]);
}

uint32_t remoteCount() { return g_remote; }

bool wifiBegin() {
    char name[24], word[12];
    snprintf(name, sizeof(name), "StackChan-%04X", unsigned(ESP.getEfuseMac() >> 32 & 0xFFFF));
    snprintf(word, sizeof(word), "%08u", unsigned(esp_random() % 100000000));
    snprintf(g_wifiCode, sizeof(g_wifiCode), "WIFI:T:WPA;S:%s;P:%s;;", name, word);
    g_pageOpened = false;
    WiFi.persistent(false);  // 本体に記録を残さない
    g_wifiOn = WiFi.mode(WIFI_AP) && WiFi.softAP(name, word, 1, false, 2);
    httpd_config_t c = HTTPD_DEFAULT_CONFIG();
    c.lru_purge_enable = true;
    if (g_wifiOn && httpd_start(&g_server, &c) == ESP_OK) {
        httpd_uri_t top = {};
        top.uri = "/";
        top.method = HTTP_GET;
        top.handler = sendPage;
        httpd_register_uri_handler(g_server, &top);
    } else {
        wifiEnd();
    }
    log("wifi=%d heap=%u", g_wifiOn, unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
    return g_wifiOn;
}
const char* wifiCode() { return g_wifiCode; }
const char* wifiUrl() { return "http://192.168.4.1/"; }
Link wifiLink() {
    if (!g_wifiOn || WiFi.softAPgetStationNum() == 0) {
        g_pageOpened = false;
        return Link::Waiting;
    }
    return g_pageOpened ? Link::Opened : Link::Joined;
}
void wifiEnd() {
    if (g_server) httpd_stop(g_server);
    g_server = nullptr;
    if (!g_wifiOn) return;
    g_wifiOn = false;
    WiFi.softAPdisconnect(true);
    WiFi.mode(WIFI_OFF);
    log("wifi off heap=%u", unsigned(heap_caps_get_free_size(MALLOC_CAP_INTERNAL)));
}


bool nearBegin() {
    auto& i2c = M5.In_I2C;
    // 赤外線を8回ずつ光らせて、50ms ごとに測る
    return g_ambientOk && i2c.writeRegister8(kLtr553, 0x82, 0x7F, kI2cFreq) &&
           i2c.writeRegister8(kLtr553, 0x83, 0x08, kI2cFreq) && i2c.writeRegister8(kLtr553, 0x84, 0x00, kI2cFreq) &&
           i2c.writeRegister8(kLtr553, 0x81, 0x03, kI2cFreq);
}
int nearness() {
    static int last = 0;
    uint8_t b[2];
    if (M5.In_I2C.readRegister(kLtr553, 0x8D, b, 2, kI2cFreq)) last = b[0] | (b[1] & 0x07) << 8;
    return last;
}
void nearEnd() {
    if (g_ambientOk) M5.In_I2C.writeRegister8(kLtr553, 0x81, 0x00, kI2cFreq);
}

bool magnet(float& x, float& y, float& z) {
    M5.Imu.getMag(&x, &y, &z);
    x /= 10;  // M5Unified の値は μT の10倍
    y /= 10;
    z /= 10;
    return x != 0 || y != 0 || z != 0;
}

bool nfcBegin() {
    static bool tried = false;
    if (!tried) {
        tried = true;
        g_nfcOk = g_units.add(g_nfc, M5.In_I2C) && g_units.begin();
        log("nfc=%d", g_nfcOk);
    }
    g_nfcKind = g_nfcMiss = 0;
    g_nfcAt = 0;
    g_card = Card::None;
    return g_nfcOk;
}
Card nfcLook() {
    using m5::nfc::NFC;
    if (!g_nfcOk) return Card::None;
    constexpr NFC kModes[] = {NFC::A, NFC::F, NFC::B};
    constexpr Card kCards[] = {Card::A, Card::F, Card::B};
    constexpr int kKinds = 3;
    if (!g_nfcAt) {
        // 電波を出したまま種類を切り替えると失敗するので、一度止める
        g_nfc.disableField();
        if (!g_nfc.configureNFCMode(kModes[g_nfcKind])) log("nfc mode %d failed", g_nfcKind);
        g_nfcAt = millis();
        return g_card;
    }
    if (millis() - g_nfcAt < 25) return g_card;  // カードは電波から電気をもらって動くので、少し待つ
    bool found = false;
    uint16_t atqa = 0, len = 16;
    uint8_t atqb[16];
    m5::nfc::f::PICC picc;
    if (g_nfcKind == 0) found = g_nfcA.wakeup(atqa);
    if (g_nfcKind == 1) found = g_nfcF.detect(picc, 20);
    if (g_nfcKind == 2) found = g_nfcB.wakeup(atqb, len);
    if (found) {
        if (g_card != kCards[g_nfcKind]) log("nfc card %d", int(kCards[g_nfcKind]));
        g_card = kCards[g_nfcKind];
        g_nfcMiss = 0;
        return g_card;  // 置かれている間は、同じ種類を調べ続ける
    }
    if (g_card != Card::None && ++g_nfcMiss < 3) return g_card;
    g_card = Card::None;
    g_nfcMiss = 0;
    g_nfcKind = (g_nfcKind + 1) % kKinds;
    g_nfcAt = 0;
    return g_card;
}
void nfcEnd() {
    if (g_nfcOk) g_nfc.disableField();
}


void cameraEnd() {
    if (!g_cameraOn) return;
    releaseFrame();
    cam_stop();
    g_cameraOn = false;
}

bool micBegin() {
    if (!g_rec) return false;
    M5.Speaker.end();
    g_queued = g_consumed = 0;
    g_micOn = M5.Mic.begin();
    if (!g_micOn) {
        M5.Speaker.begin();
        return false;
    }
    queueMic();
    return true;
}

bool micPoll(MicChunk& out) {
    if (!g_micOn) return false;
    uint32_t done = (g_queued - M5.Mic.isRecording()) * kBlockChunks;
    queueMic();
    if (g_consumed >= done) return false;
    const int16_t* p = g_rec + (g_consumed % kRingChunks) * kChunkLen;
    int64_t sum = 0, sq = 0;
    for (size_t i = 0; i < kChunkLen; ++i) {
        sum += p[i];
        sq += int32_t(p[i]) * p[i];
    }
    float mean = float(sum) / kChunkLen;
    out.index = g_consumed++;
    out.rms = int(sqrtf(fmaxf(0.0f, float(sq) / kChunkLen - mean * mean)));
    return true;
}

void micEnd() {
    if (!g_micOn) return;
    M5.Mic.end();
    g_micOn = false;
    M5.Speaker.begin();
    g_speakerAt = millis();
}

const uint8_t* titleLayers(size_t& size) {
    size = kTitleEnd - kTitleStart;
    return kTitleStart;
}

const uint8_t* openingVideo(size_t& size) {
    size = kOpeningEnd - kOpeningStart;
    return kOpeningStart;
}

const uint8_t* picture(Picture p, size_t& size) {
    // Picture と同じ順
#define ONE(name) {name##Start, name##End}
    static const uint8_t* const kAll[][2] = {
        ONE(study), ONE(desk), ONE(shelf), ONE(tape), ONE(note), ONE(tarot), ONE(safe),
        ONE(glasses), ONE(book), ONE(book_open), ONE(toy), ONE(key), ONE(drawer), ONE(drawer_open), ONE(paper),
        ONE(mansion), ONE(phone), ONE(phone_off), ONE(road), ONE(intercom), ONE(door), ONE(saya), ONE(saya_sad), ONE(saya_plea), ONE(stackchan),
        ONE(shadow), ONE(villain), ONE(villain_knife), ONE(photo), ONE(map), ONE(hall), ONE(device), ONE(fog),
        ONE(post), ONE(post_inside), ONE(post_dawn), ONE(sky), ONE(field), ONE(whale), ONE(whale_sleep), ONE(iron_star),
        ONE(city), ONE(city_sleep), ONE(hill), ONE(water), ONE(train), ONE(roads), ONE(boat),
        ONE(station), ONE(gate), ONE(signal), ONE(frogs), ONE(crossing), ONE(rail_map), ONE(trolley), ONE(station_clear),
        ONE(sea), ONE(pocha), ONE(pocha_open), ONE(shallow), ONE(bridge), ONE(steam), ONE(steam_way), ONE(harbor), ONE(breakfast),
        ONE(office), ONE(form), ONE(window), ONE(town), ONE(counter), ONE(slip), ONE(home), ONE(ledger),
        ONE(valley), ONE(altar), ONE(homes), ONE(lattice), ONE(tags), ONE(assembly), ONE(border), ONE(valley_night),
        ONE(entry), ONE(corridor), ONE(lock), ONE(handle), ONE(mist), ONE(pale), ONE(tall), ONE(behind),
        ONE(room), ONE(beam), ONE(chair), ONE(wall), ONE(lying), ONE(hand), ONE(exit), ONE(left),
    };
#undef ONE
    auto& one = kAll[int(p)];
    size = one[1] - one[0];
    return one[0];
}

constexpr const char* kSaveSpace = "mansion";
void save(const void* data, size_t size) {
    Preferences p;
    bool ok = p.begin(kSaveSpace, false);
    if (ok && size) ok = p.putBytes("progress", data, size) == size;
    if (ok && !size) p.remove("progress");
    p.end();
    log("save size=%d ok=%d", int(size), ok);
}
bool load(void* data, size_t size) {
    Preferences p;
    if (!p.begin(kSaveSpace, true)) return false;  // 一度も保存していなければ NOT_FOUND と記録される
    bool ok = p.getBytesLength("progress") == size && p.getBytes("progress", data, size) == size;
    p.end();
    return ok;
}

void saveLanguage(int index) {
    Preferences p;
    bool ok = p.begin(kSaveSpace, false) && p.putUChar("lang", index) == 1;
    p.end();
    log("language %d ok=%d", index, ok);
}
void setVolume(uint8_t volume) { M5.Speaker.setVolume(volume); }
void saveVolume(int level) {
    Preferences p;
    bool ok = p.begin(kSaveSpace, false) && p.putUChar("volume", level) == 1;
    p.end();
    log("volume %d ok=%d", level, ok);
}
int loadVolume() {
    Preferences p;
    if (!p.begin(kSaveSpace, true)) return -1;
    int level = p.isKey("volume") ? p.getUChar("volume") : -1;
    p.end();
    return level;
}
void saveExtra(uint64_t bits) {  // 下の半分は、物語が4つだったころと同じ場所に入れる
    Preferences p;
    bool ok = p.begin(kSaveSpace, false) && p.putUInt("extra", uint32_t(bits)) == 4 && p.putUInt("extra2", uint32_t(bits >> 32)) == 4;
    p.end();
    log("extra %x %x ok=%d", unsigned(bits >> 32), unsigned(bits), ok);
}
uint64_t loadExtra() {
    Preferences p;
    if (!p.begin(kSaveSpace, true)) return 0;
    uint64_t bits = p.isKey("extra") ? p.getUInt("extra") : 0;
    if (p.isKey("extra2")) bits |= uint64_t(p.getUInt("extra2")) << 32;
    p.end();
    return bits;
}
int loadLanguage() {
    Preferences p;
    if (!p.begin(kSaveSpace, true)) return -1;
    int index = p.isKey("lang") ? p.getUChar("lang") : -1;
    p.end();
    return index;
}

void log(const char* fmt, ...) {
    char buf[160];
    va_list args;
    va_start(args, fmt);
    vsnprintf(buf, sizeof(buf), fmt, args);
    va_end(args);
    Serial.printf("[%6lu] %s\n", (unsigned long)millis(), buf);
}

}  // namespace hal
