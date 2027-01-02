// ハードウェアの窓口。実機は hal_stackchan.cpp、PC上のテストは test/hal_sim.cpp が実装する。
//
// 守ること:
//  - マイクとスピーカーは同時に使えない。micBegin()〜micEnd() の間、音は鳴らない。
#pragma once
#include <M5GFX.h>
#include <stdint.h>

namespace hal {

struct Touch {
    bool down = false;     // 触れている
    bool pressed = false;  // 今回の update で触れ始めた
    int x = 0, y = 0;
};

struct MicChunk {
    uint32_t index;  // micBegin() からの通し番号
    int rms;
};

// 重力の向き。x=画面の右、y=画面の上、z=画面の手前が上を向いているとき +1
struct Accel {
    float x = 0, y = 1, z = 0;
};

constexpr int kCamW = 320, kCamH = 240;
constexpr uint32_t kMicChunkMs = 20;

bool begin();
void update();
uint32_t now();
void both(void (*here)(), void (*there)());  // 2つの処理を、2つのコアで同時に行い、両方が終わるのを待つ
void push(LGFX_Sprite& canvas);
void push(LGFX_Sprite& canvas, int x, int y, int w, int h);  // この範囲だけを送る（速い）
// 画面の y 行目から h 行（横320点、上位バイトが先）を送り始める。送り終わる前に戻るので、rows は次に呼び終わるまで書き換えないこと。
// 全部渡したら pushEnd。false なら使えないので、画面全体を push で送ること
bool pushStrip(const uint16_t* rows, int y, int h);
void pushEnd();
void brightness(uint8_t value);

Touch touch();
uint8_t head();        // bit0=額側 bit1=中央 bit2=後ろ
void headLevels(int (&level)[3]);  // 触れている強さ。額側、中央、後ろの順に、0（触れていない）- 3
bool ambientOk();
uint16_t ambient();    // 明るさの生値

// 回る速さ（度/秒）。軸は Accel と同じで、軸の正の側から見て反時計回りが正
struct Gyro {
    float x = 0, y = 0, z = 0;
};

Accel accel();  // 呼ぶたびに新しい値を読む
Gyro gyro();    // 直前の accel() と同時に測った値

// 台座に対する首の左右の向き（度）。読めなければ NAN
float neck();
float neckAway();   // 首が正面から何度ずれているか（左右と上下の大きいほう）。読めなければ NAN
void neckHome();    // 首をゆっくり正面に戻し始める。着いたら自動で力を抜く
void neckShake();   // 首を左右に小さく震わせる（約0.6秒）。手で押さえられていたら、すぐ力を抜く
bool neckMoving();  // 正面に戻している途中か

void led(uint8_t r, uint8_t g, uint8_t b);  // 本体の12個すべて。0,0,0 で消灯

void tone(int hz, int ms);
uint32_t songPlay();  // カセットテープの歌（assets/warabe.mp3）を流し、長さ（ミリ秒）を返す
void songStop();

// 音を作りながら鳴らす（戦いの曲）。空きがあれば kStreamLen 個ぶんの置き場所が返るので、書いてから streamPush する
constexpr int kStreamRate = 24000;
constexpr size_t kStreamLen = 4800;  // 0.2秒。画面の描き替え（戦いでは約0.1秒）より長くしないと途切れる
int16_t* streamBuffer();             // 空きがないとき、マイクを使っているときは nullptr
void streamPush();
void streamStop();

bool cameraBegin();
const uint8_t* cameraFrame();  // RGB565(上位バイトが先) 320x240。無ければ nullptr。次の呼び出しまで有効
bool cameraReady();            // 新しい映像が届いているか（cameraFrame が待たずに済むか）
void cameraEnd();
// 色の自動補正。false にすると、そのときの補正値に固定する。白いものを写した状態で固定すると、
// 部屋の明かりに左右されずに色を見分けられる
void cameraAutoColor(bool on);

// 場面の絵（assets/img の JPEG）
enum class Picture {
    Study, Desk, Shelf,                                                                   // 書斎
    Tape, Note, Tarot, Safe, Glasses, Book, BookOpen, Toy, Key, Drawer, DrawerOpen, Paper,          // 品物
    Mansion, Phone, PhoneOff, Road, Intercom, Door, Saya, SayaSad, SayaPlea, StackChan,            // 館に着くまでと応接間
    Shadow, Villain, VillainKnife, Photo, Map, Hall, Device, Fog,                         // ダイヤルを合わせた後
    Post, PostInside, PostDawn, Sky, Field, Whale, WhaleSleep, IronStar,                  // 別の物語（Claude 版）
    City, CitySleep, Hill, Water, Train, Roads, Boat,                                    // 別の物語（ChatGPT 版）
    Station, Gate, Signal, Frogs, Crossing, RailMap, Trolley, StationClear,             // 別の物語（Gemini 版）
    Sea, Pocha, PochaOpen, Shallow, Bridge, Steam, SteamWay, Harbor, Breakfast,         // 別の物語（Muse 版）
    Office, Form, Window, Town, Counter, Slip, Home, Ledger,                              // 別の物語（Claude 版「消灯係」）
    Valley, Altar, Homes, Lattice, Tags, Assembly, Border, ValleyNight,                   // 別の物語（ChatGPT 版「十二戸」）
    Entry, Corridor, Lock, Handle, Mist, Pale, Tall, Behind,                              // 別の物語（Gemini 版「ノックのあとで」）
    Room, Beam, Chair, Wall, Lying, Hand, Exit, Left,                                     // 別の物語（Muse 版「音量だけ、覚えている」）
};
const uint8_t* picture(Picture p, size_t& size);
void bang();                                // 書斎の物音（assets/bang.wav）
void meow();                                // 猫の鳴き声（assets/meow.wav）
const uint8_t* catVideo(size_t& size);      // 猫の動画。形式は tools/make_cat.py
void chimePlay();                           // 起動音（assets/chime.wav）
const uint8_t* titleLayers(size_t& size);   // 題名の画面の、奥行きごとに分けた絵。形式は tools/make_title.mjs
const uint8_t* openingVideo(size_t& size);  // 起動時の動画。形式は tools/make_opening.py

// 説明書で使うセンサー。Begin と End で挟んだ間だけ動かす
bool nearBegin();
int nearness();     // 近接センサーの値。物が近いほど大きい（0-2047）
void nearEnd();
bool magnet(float& x, float& y, float& z);  // 磁気の強さ（μT）。測れなければ false
enum class Card { None, A, B, F };          // NFC のカードの種類
bool nfcBegin();
Card nfcLook();     // 頭の上のカードを探す。種類を1つずつ順番に調べる
void nfcEnd();

// StackChan 自身が Wi-Fi の電波を出し、つないだスマートフォンに「接続完了」のページを見せる。
// インターネットや家の Wi-Fi にはつながない。合い言葉は、始めるたびに変わる
bool wifiBegin();
const char* wifiCode();  // つなぐための QRコードの中身
const char* wifiUrl();   // ページの場所
enum class Link { Waiting, Joined, Opened };  // 待っている / つながった / ページを開いた
Link wifiLink();
void wifiEnd();

uint32_t remoteCount();  // 赤外線リモコンの信号を受けた回数（起動からの合計）

bool micBegin();
bool micPoll(MicChunk& out);  // 新しい区間があれば true
void micEnd();

// 進み具合の保存。電源を切っても残る。size が 0 なら消す
void save(const void* data, size_t size);
bool load(void* data, size_t size);  // 同じ大きさで保存したものがあれば読み込む

// 選んだ言語の保存（src/lang.h の Lang の番号）。進み具合を消しても残る
void saveLanguage(int index);
int loadLanguage();  // まだ選んでいなければ -1

// 全体の音量 0-255
void setVolume(uint8_t volume);
// 選んだ音量の目盛りの保存。進み具合を消しても残る
void saveVolume(int level);
int loadVolume();  // まだ変えていなければ -1

// 別の物語の記録（src/game.cpp の extraBits）。本編の進み具合を消しても残る
void saveExtra(uint64_t bits);
uint64_t loadExtra();  // なければ 0

void log(const char* fmt, ...);

}  // namespace hal
