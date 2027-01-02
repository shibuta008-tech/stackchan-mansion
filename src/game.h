#pragma once
#include <M5GFX.h>

namespace game {

enum class Scene {
    Title, Prologue, Gate, Calling, Intercom, Answer, Request, Memo, Plea,
    // 書斎。木箱の迷路（Maze）で鍵（Key）を得て、引き出し（Drawer）を開けると紙（Letter）がある
    // 書斎は、部屋全体（Study）、机の上（Desk）、本棚（Shelf）の3画面
    StudyIntro, Study, Desk, Shelf, Tape, Note, Tarot, Safe, Glasses, Book, Toy, Maze, Key, Drawer, Letter, Operate, Clue, Chart,
    // ダイヤルの後。写真と在り処（Photo）、正体（Truth）、戦い（Battle）、結び（Ending、Finale）
    Dials, Photo, Truth, Battle, Ending, Finale,
    // メモのボタンで開く手帳。閉じると元の画面に戻る
    Notebook,
    // 認証。初めて StackChan を操作するときに一度だけ通る
    Wave, Clap, White, Stroke,
    // 認証の直前に一度だけ映す起動画面
    Boot,
    // 「完」の後に一度映す、別の物語の案内
    Afterword,
    // 設定（Settings）の中のボタンで開くヒント。閉じると設定に戻る
    Hint,
    // 日本語か英語かを選ぶ。初めて電源を入れたときだけ、タイトルの前に出る
    Language,
    // タイトルの歯車か、書斎の右上のボタンから開く。言語の切り替えと、書斎から開いたときはヒントのボタンがある
    Settings,
    // 本編を終えると遊べる、AI が書いた物語。選ぶ画面（Extras）と、物語の中（Tale。進み方は extra_play.h）
    Extras, Tale,
    // 電源を入れたときに流す短い動画
    Opening,
    // 紗世の部屋。右上のボタンから訪ね、手がかりについて尋ねる
    Sayo,
    // 電話が鳴る前の、事務所の夜
    Office,
    // 始まりの電話。出ると Prologue へ、出ないと短い結び（Missed）を見せてタイトルに戻る
    Phone, Missed,
    // 手がかりを3つ見つけて書斎に戻ると一度だけ起きる、猫の出来事（cat_play.h）
    Cat
};

void begin(LGFX_Sprite* canvas);
void playOpening();  // begin の後に呼ぶと、タイトルの前に動画を流す
void tick();  // 毎ループ呼ぶ

// テスト用
Scene scene();
int errand();         // 始まりの場面で見せている、その日の仕事
bool cameraWorks();
bool micWorks();
bool hasClue(int index);
bool hasChart();
bool guiding();      // 操作中のガイドを出す設定か
bool choosingPlace();  // 右上のボタンで、行き先を選んでいるところか
bool asking();         // 紗世の部屋で、尋ねることを選んでいるところか
bool introducing();  // 初めて選んだ品の解説を出しているか
void ball(float& x, float& y);      // 迷路の球の位置（マス単位）
const char* mazeRow(int row);  // 奇数の行と列がマス、偶数が壁の線

bool clueOpen();      // 手がかりかヒントを読んでいるところ
int talePart();       // 物語のどこにいるか。0=会話 1=棚 2=仕掛け 3=解けたところ 4=時計が変わるところ 5=題名
int taleTrial();      // いまの仕掛けの番号

int wrappedLines(const char* text, int width);  // 今の文字の大きさで折り返したときの行数

}  // namespace game
