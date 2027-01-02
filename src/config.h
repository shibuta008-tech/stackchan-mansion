// ゲームの調整はこのファイルだけで行えます。
// 注意: 答えが書いてあります。公開する場合は README の「ネタバレ」を参照してください。
#pragma once
#include <stdint.h>

namespace config {

// ---- 謎の答え ------------------------------------------------------------
// 数字は対応表の番号(0-9)。仕掛けを1つ解くごとに、その番号の絵が1つ手に入る。
// 対応表で絵を数字に置き換え、五つのダイヤルを合わせる。
// 1=古い金庫 2=寝言 3=星を描く 4=拍手 5=タロット
constexpr uint8_t kAnswer[5] = {7, 2, 5, 8, 0};

// ---- ダイヤルが現れる条件（暗くして頭を叩く）--------------------------------
constexpr int kKnockCount = 3;             // 頭を叩く回数
constexpr uint32_t kKnockWindowMs = 5000;  // この時間内に叩き終える
constexpr float kDarkRatio = 0.20f;        // 明るいときの何割以下で「暗い」とみなすか
constexpr uint16_t kDarkFloor = 6;         // これ以下の生値は無条件で「暗い」
constexpr uint32_t kDarkHoldMs = 800;      // 暗さが続く必要のある時間

constexpr int kBattleHits = 3;               // 偽の紗世との戦い。「こうげき」を何回選ぶと倒せるか

// ---- 解答動画（ヒント3）---------------------------------------------------
// 動画を替えるときは URL を書き替える。QRコードは自動で作られる。kAnswerReady を false にすると「準備中」と出る
constexpr const char* kAnswerUrl = "https://youtu.be/ikwDjkgHDbs";
constexpr bool kAnswerReady = true;

// ---- カメラとマイクの判定（実機で要調整。値はシリアルに出力される）---------------
constexpr int kVoiceMinRms = 120;       // 声とみなす最低音量（静かな部屋の実測は最大74）
constexpr float kVoiceOverNoise = 2.5f; // 周囲の雑音の何倍で声とみなすか
constexpr int kVoiceChunks = 8;         // 直近2秒に声とみなす区間(20ms)がいくつあれば名乗ったとするか
constexpr uint32_t kNameHintMs = 15000;   // 声がないとき、注意書きを出すまで
constexpr uint32_t kNameButtonMs = 30000; // 声がないとき、「名前を言う」ボタンを出すまで
constexpr int kClapMinRms = 500;        // 手拍子とみなす最低音量
constexpr float kClapOverNoise = 6.0f;
constexpr int kCameraMinMean = 12;      // 映像の平均の明るさ(0-255)
constexpr int kCameraMinDev = 5;        // 映像の明暗のばらつき。レンズが塞がれていると小さい
constexpr int kMotionCellDiff = 12;     // 映像を16x12に分けたマスが「動いた」とみなす明るさの変化
constexpr int kMotionCells = 8;         // 同時に何マス動いたら「動きあり」とするか
constexpr int kWhiteGoal = 12;          // 白いものが続けて何回見えたら検知完了とするか
constexpr int kMotionGoal = 15;         // 「動きあり」を何回ためたら検知完了とするか

// ---- 書斎の仕掛け ----------------------------------------------------------
// 古い金庫。本体を回す向きと回数。正=右回り（上から見て時計回り） 負=左回り。1つ=90度
// 左右をすべて逆に回しても成立する（「右へ回す」は、見る人によって逆の向きに受け取られるため）
// 変えるときは story.h の kSafe も合わせる
constexpr int kSafeTurns[] = {1, -3, 2};
constexpr float kSafeSnapDeg = 65;         // 90度のうち、ここまで回したら「1つ」と数える

// 横に寝かせて触らずにいるとき。倒してからの時間
constexpr uint32_t kSleepCloseMs = 4000;   // 目を閉じ始めるまで。わらべ歌の「ひとつ…よっつ」を数えるくらい
constexpr uint32_t kSleepClosingMs = 1500; // 目を閉じるのにかける時間
constexpr uint32_t kSleepMs = 10000;       // 寝言をいい始めるまで
constexpr float kTiltOver = 0.75f;         // 横向き・逆さとみなす傾き（1.0 で真横・真逆さ）
constexpr float kStillG = 0.15f;           // これより大きく揺れたら「放置」をやり直す
constexpr int kTarotLight = 2000;          // タロット。逆さのまま、明るさの生値がこれを超えたら「ライトが当たった」とみなす
constexpr uint32_t kLightHoldMs = 600;
// 3Dメガネ。カメラに赤と青を写す。赤と青とみなす基準は color.h
constexpr float kColorShare = 8;           // 映像の何%を占めたら「写した」とみなすか
constexpr int kColorLooks = 3;             // 続けて何回そう見えたら認めるか（1回は約0.15秒）
constexpr uint32_t kColorWindowMs = 10000; // 赤と青を順番に写すときの、間隔の上限
// 念力研究。赤外線リモコンを StackChan に向けて押す
constexpr int kRemoteMarks = 7;            // 点滅が何回続いたらリモコンの信号とみなすか

// 拍手のリズム。4拍子の1小節を、LED が光り続ける。
//   付点四分音符　八分音符　八分音符　付点四分休符
constexpr int kEighthMs = 300;             // 八分音符の長さ。短くするとテンポが上がる（300 = 四分音符が毎分100）
struct Beat {
    int at, on;  // 1周の始まりから光るまで / 光っている時間（ミリ秒）
};
constexpr Beat kBeats[] = {
    {0, kEighthMs * 5 / 2}, {kEighthMs * 3, kEighthMs * 3 / 5}, {kEighthMs * 4, kEighthMs * 3 / 5}};
constexpr int kCycleMs = kEighthMs * 8;    // 1周の長さ
constexpr int kRhythmMinRms = 300;         // このリズムで拍手とみなす最低音量
constexpr int kRhythmSlackMs = 110;        // 1打ごとのずれをどこまで許すか

// 首を手で回したときの警告
constexpr float kNeckDeg = 6;              // 首がこれだけ左右に回ったら警告を出す（度）
constexpr float kNeckTouchDeg = 15;        // 画面に触れている間は、指で押されて動くことがあるのでゆるめる
constexpr uint32_t kNeckStillMs = 1000;    // 首がこの時間止まっていたら、その向きを新しい基準にする
constexpr uint32_t kWarnMinMs = 1500;      // 警告を閉じられるようになるまで
constexpr uint32_t kWarnMs = 7000;         // 首が止まってから、自動で閉じるまで

// 首が回されていたら、操作画面から「戻る」ときに正面へ戻す
constexpr int kNeckFrontYaw = 460;         // 正面の位置（左右）。1で約0.3度。公式の校正値が本体にあれば、そちらを使う
constexpr int kNeckFrontPitch = 620;       // 正面の位置（上下）
constexpr float kHomeDeg = 5;              // 警告を出していなくても、これだけずれていたら戻す（度）
constexpr float kHomeSpeed = 45;           // 戻す速さ（度/秒）
constexpr uint32_t kHomeWaitMs = 500;      // 手を離して机に置かれてから、動き出すまで

// 顔に指で描く星。星とみなす基準は star.h
constexpr uint32_t kStarLiftMs = 400;      // 指を離してから判定するまで。この間に近くへ触れ直せば続きとみなす
constexpr int kStarRejoin = 45;            // 続きとみなす距離（画面の点の数）

// StackChan の顔の画面の明るさ 0-255。最大にしても照度センサーの値は変わらない（実機で確認）
// 題名の画面。傾けると、洋館の手前と奥がずれる
constexpr float kTitleShiftX = 20;           // いちばん手前と空が、左右にずれる量（点）
constexpr float kTitleShiftY = 13;           // 同じく上下
constexpr float kTitleTurnDeg = 14;          // 左右に何度向けたら、いっぱいにずれるか
constexpr float kTitleLean = 0.25f;          // どれだけ傾けたら、いっぱいにずれるか（0.25 で約15度）
constexpr float kTitleRestS = 4;             // 傾けたまま止めたとき、正面とみなし直すまでの早さ（秒）
constexpr uint32_t kThunderMinMs = 6000, kThunderMaxMs = 15000;  // 雷の間隔
constexpr uint8_t kFaceBrightness = 255;
constexpr uint32_t kBootMs = 2000;           // 初めて操作するときの起動画面の長さ
constexpr uint32_t kTrialTimeoutMs = 25000;  // 検知できないとき次の方法に切り替えるまで
// 全体の音量 0-255。設定画面の5つの目盛りで、先頭は消音。183 を超えると、大きな音が割れる
constexpr uint8_t kVolumes[] = {0, 60, 85, 110, 140, 180};
constexpr int kVolumeDefault = 4;            // 初めの目盛り
constexpr float kToneLevel = 0.5f;           // 効果音の大きさ 0-1（歌には影響しない）
constexpr uint32_t kMeowAtMs = 1720;         // 猫の動画の何ミリ秒で鳴くか
constexpr float kRingLevel = 0.5f;           // 始まりの電話の呼び出し音の大きさ 0-1。0 で鳴らさない
constexpr float kThunderLevel = 0.5f;        // 題名の画面の雷鳴の大きさ 0-1。0 で鳴らさない
// 雷鳴に使う音の高さ（ヘルツ）。本体のスピーカーは 300 より下がほとんど鳴らず、1500 より上が混ざると「サー」と聞こえる
constexpr float kThunderLowHz = 300, kThunderHighHz = 850;
constexpr float kBgmLevel = 0.68f;           // 戦いの曲の大きさ 0-1。0 で鳴らさない

// ---- 別の物語（AI が書いた8つの物語）--------------------------------------
constexpr bool kExtrasOpen = false;          // true にすると、本編を終えていなくても選べる
constexpr int kBreathMinRms = 250;           // 息や小さな音とみなす最低音量
constexpr float kBreathOverNoise = 3.0f;     // 周囲の雑音の何倍で、そうみなすか
// 近接センサー。近さは 0（遠い）- 1（触れている）
constexpr float kNearFelt = 0.18f;           // 手があるとみなす
constexpr float kNearTouch = 0.9f;           // 触れたとみなす
constexpr float kGlowSudden = 0.5f;          // 0.25秒でこれだけ近づいたら「急に」とみなす
constexpr float kBoatClose = 0.62f;          // これより近いと、水路がふさがる
constexpr float kSwayDeg = 16;               // くじら。左右にこれだけ傾けたら「ひとゆれ」（度）
constexpr uint32_t kSwayFastMs = 700;        // これより早く反対へ傾けたら、速すぎる
constexpr int kSways = 6;                    // 眠るまでに、ゆれる回数
constexpr float kMagnetPull = 60;            // 磁石とみなす、磁気の変化（μT）
constexpr float kStarDeg = 130;              // 鉄の星のある向き。始めたときの正面から右へ何度か
constexpr float kShadeRatio = 0.4f;          // 明るいときの何割以下で、影とみなすか
constexpr float kLightAgain = 0.75f;         // 明るいときの何割まで戻ったら、朝とみなすか
constexpr int kEclipseMinLux = 12;           // これより暗い部屋では、画面での操作をすすめる
constexpr float kPaleBlue = 14;              // 信号機。青とみなす鮮やかさの下限（自動補正のまま調べるので、ゆるめる）
constexpr int kSignalDark = 22;              // 映像の平均の明るさがこれより低いと、画面での操作をすすめる
// 朝の食卓の海。カメラの映像は、上から下へ 0-11 行のマスに分けて調べる
constexpr int kTideCells = 5;                // 何マス動いたら、手とみなすか
constexpr float kTideLow = 7, kTideHigh = 4; // この行より下から、この行より上まで動いたら「上げた」とみなす
constexpr uint32_t kTideFastMs = 200;        // これより早く上げたら、速すぎる
constexpr uint32_t kTideHoldMs = 600;        // 上げた手を、止めておく時間
constexpr float kBowDeg = 18, kBowMaxDeg = 55; // おじぎとみなす、手前への傾き（机に置いたときから何度か）
constexpr int kHushRms = 150;                // 静かではないとみなす最低音量
constexpr int kSpoonHz = 1319;               // スプーンの音の高さ
constexpr float kKnockNear = 0.35f;          // 触れないノック。これより近づけて離すと1回
constexpr uint32_t kKnockLongMs = 1500;      // これより長く近づけたままなら、数えない
constexpr uint32_t kKnockWaitMs = 3000;      // 2回の後に待つ時間
constexpr uint32_t kReplyButtonMs = 15000;   // 返事の声がないとき、「うなずく」ボタンを出すまで
// 影のある4つの物語の仕掛け（src/dark_play.h）
constexpr bool kCameraMirror = true;         // カメラの映像は、遊ぶ人から見て左右が逆に写るので、裏返して調べる
constexpr float kLevelDeg = 5;               // 消灯係。手の上で、これだけ傾いていなければ水平とみなす（度）
constexpr float kLiftG = 0.05f;              // これだけ揺れたら、机から持ち上げたとみなす
constexpr float kDeskG = 0.006f;             // これより揺れないままなら、机に置いてあるとみなす
constexpr float kLensDark = 0.35f;           // カメラの映像の明るさが、ふさぐ前の何割以下になったら、ふさいだとみなすか
constexpr int kObjectRms = 150;              // 異議ありの声とみなす最低音量
constexpr float kRoomDark = 0.25f;           // 部屋の明るさが、初めの何割以下になったら、灯りを消したとみなすか
constexpr float kSideDark = 0.5f;            // 十二戸。映像の右半分と左半分の明るさの比が、ふだんの何割以下になったら、隠したとみなすか
constexpr float kEavesDeg = 22, kEavesMaxDeg = 65;  // 見上げたとみなす、後ろへの傾き（度）
constexpr int kChorusRms = 100;              // 最初の小さな音とみなす最低音量
constexpr int kChorusLoud = 900;             // 最初からこれより大きい音は、数えない
constexpr float kChorusStep = 1.5f;          // 前の段階の何倍の音で、次の段階に進むか
constexpr float kShineTimes = 2.0f;          // ノックのあとで。暗いときの何倍で、照らしたとみなすか
constexpr int kShineAdd = 60;                // かつ、これ以上明るくなること
constexpr float kFreezeG = 0.03f;            // これより揺れたら、動いたとみなす
constexpr float kDodgeCells = 4;             // 映像（横16マス）の中で、動きの中心が横へ何マス移ったら、よけたとみなすか
constexpr float kCarryTimes = 1.7f;          // 音量だけ。始めた所の何倍で、明るい場所とみなすか
constexpr int kFadeRms = 150;                // 声が続いているとみなす最低音量
constexpr float kFadeTo = 0.6f;              // 初めの何割まで小さくなったら、遠ざかったとみなすか
constexpr float kBreathDeg = 5;              // 息の揺れ。これだけ傾いて戻ったら、ひと揺れ（度）
constexpr uint32_t kApartMs = 3500;          // 手を離すのに、少なくともかける時間

}  // namespace config
