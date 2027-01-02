#pragma once
#include <M5GFX.h>
#include <stdint.h>

#include <vector>

// テストの台本から操作する仮想のハードウェア
namespace sim {
inline int firstLanguage = 0;   // 本体に保存してある言語。-1 はまだ選んでいない
struct World {
    int language = firstLanguage;
    int level = -1;             // 保存した音量の目盛り
    int volume = -1;            // 全体の音量 0-255
    uint32_t now = 1000;
    bool touching = false;
    int x = 0, y = 0;
    uint8_t headWeak = 0;       // 指の端がかかって、弱く反応している所
    uint8_t head = 0;
    int lux = 400;
    bool cameraBroken = false;  // 初期化に失敗する
    bool lensCovered = false;   // 真っ暗な映像になる
    bool waving = false;
    float rise = -1;            // カメラの前で、下から上げている手の高さ 0-1。-1 はなし
    int darkSide = 0;           // 暗い物で隠した側。遊ぶ人から見て 1=左 2=右 3=両方
    float body = -1;            // カメラの前の人の位置。遊ぶ人から見て 0=左の端 1=右の端。-1 はいない
    float tremor = 0;           // 手で持っているときの揺れ（G）
    int pictures = 0;           // 絵の JPEG を開いた回数
    int show = 0;               // カメラに見せているもの。0=なし 1=白い紙 2=赤 4=青 6=赤と青 8=手のひら
    int near = 6;               // 近接センサーの値
    float mag[3] = {-176, -4, 32};  // 磁気（実機の測定値）
    int card = 0;               // 頭の上のカード。hal::Card の番号
    bool nearOn = false, nfcOn = false, wifiOn = false, wifiBroken = false;
    int link = 0;               // Wi-Fi のつながり。hal::Link の番号
    uint32_t remote = 0;        // リモコンの信号を受けた回数
    bool autoColor = true;      // カメラの色の自動補正
    bool micBroken = false;
    int sound = 60;             // 現在の音量(rms)
    float ax = 0.02f, ay = 0.98f, az = 0.17f;  // 机に置いた実機の測定値
    float turn = 0;             // 机の上で回す速さ（度/秒）。右回りが正
    float drift = 0;            // ジャイロの癖
    float neck = 140;           // 台座に対する首の向き（度）。正面は140
    bool homing = false;        // モーターで正面に戻している途中
    std::vector<uint8_t> saved; // 電源を切っても残る記録
    uint64_t extra = 0;         // 別の物語の記録
    int shakes = 0, bangs = 0, meows = 0;  // 首を震わせた回数、物音と猫の鳴き声を出した回数
    int saves = 0;              // 書き込んだ回数
    // 記録
    bool led = false;
    uint32_t ledColor = 0;
    int tones = 0;
    uint32_t chimeAt = 0;  // 起動音を鳴らした時刻
    int chimes = 0;
    std::vector<int16_t> stream; // 戦いの曲として鳴らした音
    uint32_t streamEnd = 0;      // 渡された音が鳴り終わる時刻
    int streamGaps = 0;          // 曲の途中で音が足りなくなった回数
    bool song = false;          // カセットの歌が流れている
    int ruleViolations = 0;     // マイク使用中に音を鳴らすなど、実機で動かない使い方の回数
    bool cameraOn = false, micOn = false;
};
extern World w;
void advance(uint32_t ms);
}  // namespace sim
