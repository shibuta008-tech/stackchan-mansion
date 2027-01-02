// 仮想の StackChan で最初から最後まで遊ぶテスト。画面も PNG に保存する。
#include <math.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/wait.h>
#include <unistd.h>

#include <algorithm>
#include <functional>
#include <string>
#include <utility>

#include "../src/fonts.h"
#include <vector>

#include "../src/config.h"
#include "../src/extra.h"
#include "../src/game.h"
#include "../src/hal.h"
#include "../src/rooms.h"
#include "../src/story.h"
#include "../src/tonegen.h"
#include "hal_sim.h"

using game::Scene;
using sim::w;

static LGFX_Sprite canvas;
static std::string shotDir;
static int failures = 0;

#define CHECK(cond)                                              \
    do {                                                         \
        if (!(cond)) {                                           \
            printf("  FAIL %s:%d  %s (scene=%d)\n", __FILE__, __LINE__, #cond, int(game::scene())); \
            ++failures;                                          \
        }                                                        \
    } while (0)

static void tap(int x, int y);
static bool watchCat;  // 猫の出来事を自分で確かめる試験。ほかの試験では、起きたら最後まで送る
static void step(uint32_t ms) {
    static int busy, before;  // 絵を開いたコマが続いた数
    static bool passing;
    for (uint32_t t = 0; t < ms; t += 20) {
        sim::advance(20);
        hal::update();
        before = w.pictures;
        game::tick();
        busy = w.pictures > before ? busy + 1 : 0;
        // 実機で絵を開くと、その間は指に気づけない。同じ画面で開き続けていないか
        if (busy == 12) CHECK(!"絵を開き続けている");
        if (game::scene() == Scene::Cat && !watchCat && !passing) {
            passing = true;
            w.touching = false;
            for (int i = 0; i < 40 && game::scene() == Scene::Cat; ++i) step(1000), tap(160, 200);
            CHECK(game::scene() == Scene::Study);
            passing = false;
        }
    }
}
static void tap(int x, int y) {
    w.touching = true;
    w.x = x;
    w.y = y;
    step(60);
    w.touching = false;
    step(60);
}
static void drag(int from, int to, uint32_t hold = 300) {  // 指で動かし、止めてから離す
    w.touching = true;
    w.x = 150;
    w.y = from;
    step(20);
    for (int i = 1; i <= 10; ++i) {
        w.y = from + (to - from) * i / 10;
        step(20);
    }
    step(hold);
    w.touching = false;
    step(60);
}
static void choosePlace(int i) {  // 右上のボタンから。0=父の書斎 1=紗世の部屋 2=設定
    tap(256, 24);
    CHECK(game::choosingPlace());
    tap(232, 72 + i * 50);
    CHECK(!game::choosingPlace());
}
static void openHints() {  // 書斎の右上のボタンから
    choosePlace(2);
    CHECK(game::scene() == Scene::Settings);
    tap(80, 211);
    CHECK(game::scene() == Scene::Hint);
}
static void closeHints() {
    tap(40, 24);
    CHECK(game::scene() == Scene::Settings);
    tap(40, 24);
}
static void openSensor(ui::Part part) {  // 一覧の先頭から送って開く
    for (int i = 0; i < 5; ++i) drag(60, 230);
    int y = 73 + int(part) * 54;
    for (; y > 210; y -= 150) drag(220, 70);
    if (int(part) >= int(std::size(ui::kSensors)) - 3) y = 240 - 8 - 23 - (int(std::size(ui::kSensors)) - 1 - int(part)) * 54;  // 終わりで止まる
    tap(150, y);
}
static void shot(const char* name) {
    if (shotDir.empty()) return;
    size_t len = 0;
    void* png = canvas.createPng(&len, 0, 0, 320, 240);
    if (FILE* f = fopen((shotDir + "/" + name + ".png").c_str(), "wb")) {
        fwrite(png, 1, len, f);
        fclose(f);
    }
    free(png);
}
static void knock(int n) {
    for (int i = 0; i < n; ++i) {
        w.head = 2;
        step(120);
        w.head = 0;
        step(300);
    }
}
static bool atStudy() {
    Scene s = game::scene();
    return s == Scene::Study || s == Scene::Desk || s == Scene::Shelf;
}
static void readAll(Scene s) {
    for (int i = 0; i < 12 && game::scene() == s; ++i) {
        step(4000);
        tap(200, 200);
    }
}
static void setDials(const uint8_t* want) {
    // 上矢印だけで目的の絵まで回す。開始位置は game.cpp と同じ規則
    static uint8_t now[5];
    static bool fresh = true;
    if (want == nullptr) {
        fresh = true;
        return;
    }
    for (int i = 0; i < 5; ++i) {
        if (fresh) now[i] = (config::kAnswer[i] + 3 + i) % 10;
        while (now[i] != want[i]) {
            tap(36 + i * 62, 60);
            now[i] = (now[i] + 1) % 10;
        }
    }
    fresh = false;
}

static bool music() { return w.streamEnd > w.now; }  // 曲や呼び出し音が鳴っているか
static void toPhone() {
    CHECK(game::scene() == Scene::Office);
    for (int i = 0; i < 4; ++i) {
        CHECK(game::scene() == Scene::Office && (i == 0 || !music()));  // まだ鳴らない
        step(5000);
        if (!shotDir.empty()) shot(("02_office" + std::to_string(i)).c_str());
        tap(200, 200);
    }
    CHECK(game::scene() == Scene::Phone);
}
static void toIntercom() {
    CHECK(game::scene() == Scene::Title);
    step(700);
    shot("01_title");
    tap(200, 200);
    toPhone();
    tap(200, 216);  // 続けて触れても、選んだことにならない
    CHECK(game::scene() == Scene::Phone);
    step(3300);
    shot("02_phone");
    tap(80, 218);
    CHECK(game::scene() == Scene::Prologue && !music());
    step(4000);
    shot("02_prologue");
    tap(200, 200);
    step(4000);
    tap(200, 200);
    step(4000);
    shot("02_prologue_last");
    readAll(Scene::Prologue);
    CHECK(game::scene() == Scene::Gate);
    step(100);
    shot("03_gate");
    tap(20, 220);  // ボタンの外では鳴らない
    CHECK(game::scene() == Scene::Gate);
    tap(160, 158);
    CHECK(game::scene() == Scene::Calling);
    step(300);
    shot("03_calling");
    step(2300);
    CHECK(game::scene() == Scene::Intercom);
    step(1000);
    shot("04_who");
}

// 名乗って Answer まで進む。マイクが壊れているときは 30 秒後のボタンを使う
static void sayName() {
    step(2400);
    if (w.micBroken) {
        w.sound = 900;  // 声を出しても届かない
        step(14000);
        CHECK(game::scene() == Scene::Intercom);
        w.sound = 60;
        step(1500);
        shot("05_name_hint");
        step(13000);
        tap(160, 222);  // ボタンはまだ出ていないので反応しない
        CHECK(game::scene() == Scene::Intercom);
        step(2500);
        shot("05_name_wbutton");
        tap(160, 222);
    } else {
        step(5000);  // 黙っている間は待つ
        CHECK(game::scene() == Scene::Intercom);
        w.sound = 900;
        step(60);  // 一瞬の物音では進まない
        w.sound = 60;
        step(3000);
        CHECK(game::scene() == Scene::Intercom);
        w.sound = 900;
        step(700);
        shot("05_name");
        w.sound = 60;
        step(3000);
    }
    CHECK(game::scene() == Scene::Answer);
}

static void toStudy() {
    sayName();
    step(4000);
    shot((std::string("06_answer_") + (game::cameraWorks() ? "cam" : "x") + (game::micWorks() ? "mic" : "x")).c_str());
    readAll(Scene::Answer);
    CHECK(game::scene() == Scene::Request);
    step(3000);
    shot("07_request");
    tap(200, 200);
    step(3000);
    tap(200, 200);
    step(4500);
    shot("08_request_last");
    readAll(Scene::Request);
    CHECK(game::scene() == Scene::Memo);
    step(600);
    while (w.now / 400 % 2 == 0) step(20);  // 点滅する下三角が出ているとき
    step(40);
    shot("09_memo");
    tap(200, 200);
    CHECK(game::scene() == Scene::Plea);
    step(4000);
    shot("10_plea");
    readAll(Scene::Plea);
    CHECK(game::scene() == Scene::StudyIntro);
    readAll(Scene::StudyIntro);
    CHECK(atStudy());
    step(100);
    shot("30_study");
}

// 初めて操作するときの起動画面
static void boot() {
    CHECK(game::scene() == Scene::Boot);
    step(900);
    shot("12_boot_1");
    step(850);
    shot("12_boot_2");
    CHECK(game::scene() == Scene::Boot);
    step(300);
}
static void stroke() {
    CHECK(game::scene() == Scene::Stroke);
    w.head = 7;  // 手を置いただけ
    step(500);
    CHECK(game::scene() == Scene::Stroke);
    w.head = 0;
    step(2500);
    for (int m : {1, 3, 2, 6, 4, 0}) {
        w.head = m;
        step(100);
        if (m == 2) shot("15_stroke");
    }
    CHECK(game::scene() == Scene::Stroke);
    step(1600);
}
static void wave() {
    CHECK(game::scene() == Scene::Wave);
    step(3000);
    CHECK(game::scene() == Scene::Wave);  // 動かなければ反応しない
    shot("13_wave");
    w.waving = true;
    step(200);
    shot("13_wave_moving");
    step(800);
    CHECK(game::scene() == Scene::Wave);
    shot("13_wave_ok");
    step(1500);
    w.waving = false;
}
static void white() {
    CHECK(game::scene() == Scene::White && w.autoColor);
    w.show = 0;
    step(1500);
    shot("14_white");
    w.show = 8;             // 手のひらでは進まない
    step(3000);
    CHECK(game::scene() == Scene::White && w.autoColor);
    w.show = 1;
    step(200);
    CHECK(game::scene() == Scene::White);
    step(300);
    shot("14_white_ok");
    CHECK(!w.autoColor);    // 白に合わせて、色の補正を固定する
    step(1500);
    w.show = 0;
}
static void clap() {
    CHECK(game::scene() == Scene::Clap);
    step(2000);
    shot("14_clap");
    for (int i = 0; i < 2; ++i) {
        w.sound = 6000;
        step(60);
        w.sound = 60;
        step(400);
        CHECK(game::scene() == Scene::Clap);
        if (i == 0) shot("14_clap_one");
    }
    step(1600);
}

static void pose(float x, float y, float z) {
    w.ax = x;
    w.ay = y;
    w.az = z;
}
static void upright() { pose(0.02f, sinf(1.4f), cosf(1.4f)); }
// 書斎の品。どの画面のどこにあるかは src/rooms.h から探す
static const Scene kItemScene[] = {Scene::Tape, Scene::Toy, Scene::Note, Scene::Tarot, Scene::Drawer, Scene::Safe, Scene::Glasses, Scene::Book};
static void tapSpot(Scene in, Scene to) {
    for (auto& r : kRooms) {
        for (auto& s : r.spots) {
            if (r.scene == in && s.label && s.to == to) return tap(s.x + s.w / 2, s.y + s.h / 2);
        }
    }
    CHECK(false);
}
static Scene roomOf(Scene to) {
    for (auto& r : kRooms) {
        for (auto& s : r.spots) {
            if (s.label && s.to == to) return r.scene;
        }
    }
    return Scene::Study;
}
// 初めて選んだときの解説を閉じる。木箱と引き出しの解説は、その画面のボタンと一緒に出たままになる
static void readIntro() {
    Scene s = game::scene();
    if (!game::introducing() || s == Scene::Toy || s == Scene::Drawer) return;
    step(100);
    shot(("30_intro_" + std::to_string(int(s))).c_str());
    tap(200, 220);
    CHECK(!game::introducing() && game::scene() == s);
}
static void enterRoom(Scene r) {
    CHECK(atStudy());
    if (game::scene() == r) return;
    if (game::scene() != Scene::Study) tap(40, 24);
    CHECK(game::scene() == Scene::Study);
    if (r != Scene::Study) tapSpot(Scene::Study, r);
    CHECK(game::scene() == r);
    readIntro();
}
static void tapItem(int i) {
    enterRoom(roomOf(kItemScene[i]));
    tapSpot(game::scene(), kItemScene[i]);
    readIntro();
}
static void item(int i, Scene want) {
    tapItem(i);
    CHECK(game::scene() == want);
}
static void closeClue(int index, const char* name, bool byBack = false) {
    CHECK(game::scene() == Scene::Clue);
    CHECK(game::hasClue(index));
    step(200);
    tap(160, 120);  // 読む前に閉じない
    CHECK(game::scene() == Scene::Clue);
    if (index == 0) {  // 演出の途中
        step(300);
        shot("58_reveal_1face");
        step(1000);
        CHECK(w.led);
        shot("58_reveal_2gather");
        step(720);
        shot("58_reveal_3burst");
        step(200);
        shot("58_reveal_4grow");
    }
    step(4000);
    CHECK(!w.led);
    if (name) shot(name);
    upright();
    step(100);
    if (index == 1) {  // 寝言の後は、触れても「戻る」を押しても、絵が浮かぶ
        byBack ? tap(40, 24) : tap(160, 120);
        CHECK(game::scene() == Scene::Clue);
        step(1200);
        CHECK(w.led);
        tap(160, 120);  // 途中では閉じない
        CHECK(game::scene() == Scene::Clue);
        step(3500);
        CHECK(!w.led);
        shot("33_sleeptalk_eye");
    }
    tap(160, 120);
    CHECK(atStudy());
}

// 初めて操作するときだけ、インターホンの結果に応じた認証が入る
static void authenticate() {
    boot();
    if (game::cameraWorks()) wave();
    if (game::micWorks()) clap();
    if (!game::cameraWorks() && !game::micWorks()) stroke();
    if (game::cameraWorks()) white();
}

static void openWithLyrics(const char* name);
static bool eyesOpen();
static bool songPlayed;  // 歌を聴くと、手帳のページが3つになる
static void tape() {
    item(0, Scene::Tape);
    step(300);
    shot("31_tape");
    tap(272, 91);
    CHECK(w.song);
    tap(272, 91);  // 停止
    CHECK(!w.song);
    tap(272, 91);
    tap(40, 24);  // 部屋に戻ると止まる
    CHECK(!w.song && atStudy());
    item(0, Scene::Tape);
    tap(272, 91);
    step(1500);
    shot("31_tape_playing");
    step(7500);
    shot("31_tape_line2");
    openWithLyrics("53_notebook_lyrics2");  // 途中まで聴いたとき
    CHECK(!w.song);  // 手帳を開くと歌は止まる
    tap(272, 91);
    step(9000);
    songPlayed = true;
    step(36000);
    shot("31_tape_line6");
    CHECK(w.song);
    step(8000);
    shot("31_tape_end");  // 歌い終えると「再生」に戻る
    openWithLyrics("53_notebook_lyrics6");
    tap(200, 216);
    authenticate();
    CHECK(game::scene() == Scene::Operate);
    pose(0.97f, 0.1f, 0.1f);
    w.lux = 3;             // 横になって陰ができても、すぐには閉じない
    step(3400);
    CHECK(eyesOpen());     // 4秒までは開いている
    w.lux = 380;
    step(1500);
    shot("32_sleeping");
    CHECK(!eyesOpen());    // 閉じて、10秒まで寝息を立てる
    step(3500);
    CHECK(game::scene() == Scene::Operate);
    CHECK(game::scene() == Scene::Operate);
    pose(0.80f, 0.5f, 0.1f);  // 動かすと数え直し
    step(9800);
    CHECK(game::scene() == Scene::Operate);
    step(400);
    closeClue(1, "33_sleeptalk");
    // 反対向きに寝かせても、文字は読める向きになる
    tap(160, 220);
    CHECK(game::scene() == Scene::Operate);
    pose(-0.97f, 0.1f, 0.1f);
    step(10200);
    closeClue(1, "33_sleeptalk_left", true);
}

// 球の位置を見ながら、道順どおりに傾ける
static void solveMaze() {
    constexpr int W = 25, H = 15;  // 壁の線も1つと数える
    int from[W * H], goal = -1;
    std::fill(from, from + W * H, -1);
    std::vector<int> queue = {W + 1};
    from[W + 1] = W + 1;
    for (size_t i = 0; i < queue.size(); ++i) {
        int p = queue[i];
        if (game::mazeRow(p / W)[p % W] == 'G') goal = p;
        for (int d : {1, -1, W, -W}) {
            if (game::mazeRow((p + d) / W)[(p + d) % W] == '#' || from[p + d] >= 0) continue;
            from[p + d] = p;
            queue.push_back(p + d);
        }
    }
    CHECK(goal > 0);
    std::vector<int> path;
    for (int p = goal; p != W + 1; p = from[p]) path.insert(path.begin(), p);
    printf("    迷路の道のり %d マス\n", int(path.size()) / 2);
    float lx, ly;
    game::ball(lx, ly);
    int count = 0;
    for (int p : path) {
        for (int i = 0; i < 300 && game::scene() == Scene::Maze; ++i) {
            float x, y;
            game::ball(x, y);
            float dx = p % W / 2.0f - x, dy = p / W / 2.0f - y;
            if (fabsf(dx) < 0.12f && fabsf(dy) < 0.12f) break;
            auto lean = [](float d, float v) { return std::min(0.4f, std::max(-0.4f, d * 0.5f - v * 1.5f)); };
            float tx = lean(dx, x - lx), ty = lean(dy, y - ly);
            pose(-tx, sinf(ty), cosf(ty));
            lx = x;
            ly = y;
            step(20);
        }
        ++count;
        if (count == 40) shot("36_maze");
    }
}

// 指で線を描く。speed は1秒に進む点の数
static void trace(std::vector<std::pair<float, float>> v, float speed = 400, bool lift = true) {
    w.touching = true;
    for (size_t i = 0; i + 1 < v.size(); ++i) {
        float len = hypotf(v[i + 1].first - v[i].first, v[i + 1].second - v[i].second);
        int n = std::max(1, int(len / (speed * 0.02f)));
        for (int k = 0; k < n; ++k) {
            w.x = int(v[i].first + (v[i + 1].first - v[i].first) * k / n);
            w.y = int(v[i].second + (v[i + 1].second - v[i].second) * k / n);
            step(20);
        }
    }
    w.x = int(v.back().first);
    w.y = int(v.back().second);
    step(20);
    if (lift) {
        w.touching = false;
        step(20);
    }
}
static std::vector<std::pair<float, float>> polygon(int corners, int skip, float cx, float cy, float r, float turn = 0) {
    std::vector<std::pair<float, float>> v;
    for (int i = 0; i <= corners; ++i) {
        float a = turn + i * skip * 2 * float(M_PI) / corners;
        v.push_back({cx + r * sinf(a), cy - r * cosf(a)});
    }
    return v;
}
// 顔の画面から、星ではない形と星を描く
static void drawStar() {
    CHECK(game::scene() == Scene::Operate);
    for (int corners : {3, 4, 5, 24}) {  // 三角、四角、五角形、丸
        trace(polygon(corners, 1, 160, 120, 90));
        step(1200);
        CHECK(game::scene() == Scene::Operate);
    }
    tap(200, 120);  // 触れただけでは何も起きない
    step(600);
    CHECK(game::scene() == Scene::Operate);
    auto star = polygon(5, 2, 160, 122, 100);
    trace({star[0], star[1], star[2], star[3]});  // 描きかけ
    step(1200);
    CHECK(game::scene() == Scene::Operate);
    // 左上の「戻る」の上から描き始めても、線を引けば戻らない。途中で一瞬指が離れてもよい
    star = polygon(5, 2, 118, 112, 100, -0.82f);
    CHECK(star[0].first < 78 && star[0].second < 44);
    trace({star[0], star[1], star[2]});
    step(100);
    trace({star[2], star[3], star[4], star[5]});
    CHECK(game::scene() == Scene::Operate);
    shot("44_star_trail");
    step(500);
}

static void maze() {
    item(4, Scene::Drawer);
    step(100);
    shot("34_drawer_locked");
    tap(160, 214);  // 鍵がなければ開かない
    step(1500);
    CHECK(game::scene() == Scene::Drawer);
    tap(160, 218);
    CHECK(game::scene() == Scene::Drawer);
    tap(40, 24);
    item(1, Scene::Toy);
    step(100);
    shot("35_toy");
    tap(160, 216);
    CHECK(game::scene() == Scene::Maze);
    float bx, by;
    step(3000);  // 立てたまま始めると、球は下へ転がる
    game::ball(bx, by);
    CHECK(by > 0.6f);
    tap(40, 24);
    pose(0.02f, -0.02f, 1);  // 画面を上に向けていれば動かない
    item(1, Scene::Maze);    // 2回目は解説を通らない
    step(3000);
    tap(200, 150);  // 触れても水平は変わらない
    game::ball(bx, by);
    CHECK(bx == 0.5f && by == 0.5f && game::scene() == Scene::Maze);
    w.touching = true;  // 支える指が右上に触れ続けても、早送りにならない
    w.x = 310;
    w.y = 10;
    step(10000);
    CHECK(game::scene() == Scene::Maze);
    solveMaze();
    upright();
    CHECK(game::scene() == Scene::Key);
    step(5000);  // 指を置いたまま次の場面へ移っても同じ
    CHECK(game::scene() == Scene::Key);
    w.touching = false;
    step(60);
    step(600);
    shot("37_key");
    tap(160, 120);
    item(4, Scene::Drawer);
    step(100);
    shot("38_drawer_key");
    tap(160, 214);
    step(500);
    shot("39_drawer_opening");
    step(900);
    shot("40_drawer_open");
    CHECK(game::scene() == Scene::Drawer);
    tap(160, 214);
    CHECK(game::scene() == Scene::Letter);
    step(100);
    shot("41_letter");
    tap(40, 24);
    item(4, Scene::Letter);  // 一度開けたら、すぐに紙を読める
    tap(160, 220);
    drawStar();
    closeClue(2, "45_clue3");
    item(4, Scene::Letter);
    tap(160, 220);
    tap(40, 24);  // 描き終えた後も「戻る」が効く
    CHECK(game::scene() == Scene::Letter);
    tap(40, 24);
}

// 手を叩く（byHead なら頭に触れる）。when は、光り始めてからの時間に対して叩くかどうか
static void play(uint32_t ms, std::function<bool(int)> when, bool byHead = false) {
    // 休みの後に光ったときが、1周の始まり
    uint32_t ledOnAt = 0, lastOn = w.now;
    bool prev = w.led;
    for (uint32_t t = 0; t < ms && game::scene() == Scene::Operate; t += 20) {
        if (w.led && !prev) {
            if (w.now - lastOn > 1050) ledOnAt = w.now;
            lastOn = w.now;
        }
        prev = w.led;
        bool on = ledOnAt && when(int(w.now - ledOnAt));
        if (byHead) {
            w.head = on ? 2 : 0;
        } else {
            w.sound = on ? 1500 : 60;
        }
        step(20);
    }
    w.head = 0;
    w.sound = 60;
}
// 光に合わせて叩く。lag=遅れ、at=1周のうちの時刻
static std::function<bool(int)> onBeat(int lag, std::vector<int> at = {0, 900, 1200}, int length = 60) {
    return [=](int t) {
        for (int b : at) {
            if ((t - lag - b + 4 * config::kCycleMs) % config::kCycleMs < length) return true;
        }
        return false;
    };
}
// 本体を deg 度回す（右が正）
static void rotate(float deg, float speed = 120, uint32_t rest = 700) {
    w.turn = deg > 0 ? speed : -speed;
    step(uint32_t(fabsf(deg) / speed * 1000));
    w.turn = 0;
    step(rest);
}
static void safe() {
    item(5, Scene::Safe);
    step(100);
    shot("56_safe");
    tap(160, 220);
    CHECK(game::scene() == Scene::Operate);
    w.drift = 1.5f;
    step(20000);  // 置いておくだけでは回ったことにならない
    int before = w.tones;
    rotate(30);
    rotate(-30);
    CHECK(w.tones == before);
    rotate(90);
    CHECK(w.tones == before + 1);  // 90度で1回鳴る
    rotate(-180);
    rotate(180);
    CHECK(game::scene() == Scene::Operate);  // 左が1つ足りない
    rotate(-360);
    rotate(180);
    CHECK(game::scene() == Scene::Operate);  // 左が1つ多い
    rotate(90);    // 右を余分に回し、左右逆の正解にならないようにする
    rotate(75);    // 角度が不正確で、途中で止まっても成立する
    rotate(-100);
    rotate(-85, 60);
    rotate(-80);
    rotate(95);
    CHECK(game::scene() == Scene::Operate);  // 最後の右が1つ足りない
    shot("57_turning");
    rotate(85, 200, 100);
    closeClue(0, "58_clue1");
    CHECK(w.ruleViolations == 0);
    w.drift = 0;
}
static void beats() {
    item(2, Scene::Note);
    step(100);
    shot("46_note");
    tap(160, 220);
    CHECK(game::scene() == Scene::Operate);
    step(12000);
    CHECK(game::scene() == Scene::Operate);  // 黙っていれば何も起きない
    CHECK(w.ruleViolations == 0);
    play(12000, [](int) { return true; });  // 音が鳴り続けてもだめ
    CHECK(game::scene() == Scene::Operate);
    for (auto bad : std::vector<std::vector<int>>{
             {0}, {0, 900}, {900, 1200}, {0, 600, 900}, {0, 600, 1200}, {0, 300, 1200}, {0, 900, 1200, 1500},
             {0, 300, 600, 900, 1200}}) {
        play(9600, onBeat(100, bad));  // リズムが違うとだめ
        CHECK(game::scene() == Scene::Operate);
        step(5000);
    }
    for (int every : {300, 400, 500, 600, 700, 900, 1200}) {  // 光と関係なく、同じ間隔で叩き続けてもだめ
        play(12000, [every](int) { return w.now % every < 60; });
        CHECK(game::scene() == Scene::Operate);
        step(3000);
    }
    CHECK(game::scene() == Scene::Operate);
    step(5000);
    play(9000, onBeat(200, {0, 900, 1200}, w.micBroken ? 120 : 60), w.micBroken);  // 光を見てから叩く
    CHECK(!w.led);
    closeClue(3, "48_clue4");
}

static void tarot() {
    item(3, Scene::Tarot);
    step(100);
    shot("49_tarot");
    tap(160, 220);
    w.lux = 6000;  // 立てたまま照らしてもだめ
    step(3000);
    CHECK(game::scene() == Scene::Operate);
    w.lux = 380;
    tap(40, 24);  // 戻ると元の画面
    CHECK(game::scene() == Scene::Tarot);
    tap(160, 220);
    pose(0.05f, -0.97f, 0.1f);
    step(3000);  // 逆さにしただけでもだめ
    CHECK(game::scene() == Scene::Operate);
    w.lux = 800;
    step(300);
    shot("50_light");
    w.lux = 2000;  // 2000 ちょうどでは、まだ足りない
    step(2000);
    CHECK(game::scene() == Scene::Operate);
    w.lux = 2001;
    step(800);
    w.lux = 380;
    closeClue(4, "51_clue5");
}

// 手帳を開いて、両方のページを見て、元の画面に戻る
static void openWithLyrics(const char* name) {
    tap(38, 218);  // 歌を聴いた後は、歌詞のページから開く
    CHECK(game::scene() == Scene::Notebook);
    step(100);
    shot(name);
    tap(40, 24);
    CHECK(game::scene() == Scene::Tape);
}
static void notebook(int y, const char* name) {
    Scene from = game::scene();
    tap(38, y);
    CHECK(game::scene() == Scene::Notebook);
    tap(110, 24);
    step(100);
    shot(songPlayed ? "53_notebook_memo3" : "53_notebook_memo");
    tap(songPlayed ? 196 : 254, 24);
    step(100);
    shot(name);
    tap(40, 24);
    CHECK(game::scene() == from);
}

static void stroke2(std::vector<int> zones, uint32_t each = 80) {
    for (int z : zones) {
        w.head = z;
        step(each);
    }
    w.head = 0;
    step(500);
}
// カメラに赤と青を写して対応表を手に入れる
static void glasses() {
    item(7, Scene::Book);
    step(100);
    shot("65_book");
    tap(40, 24);
    item(6, Scene::Glasses);
    step(100);
    shot("65_glasses");
    tap(160, 220);
    CHECK(game::scene() == Scene::Operate && w.cameraOn);
    step(500);
    w.touching = true;      // 支える指が右上に触れ続けても、早送りにならない
    w.x = 310;
    w.y = 10;
    step(5000);
    w.touching = false;
    CHECK(game::scene() == Scene::Operate && !game::hasChart());
    for (int other : {1, 8, 2, 8}) {  // 白、手、赤だけ
        w.show = other;
        step(3000);
        CHECK(game::scene() == Scene::Operate);
    }
    w.show = 0;
    step(config::kColorWindowMs);     // 間が空いたら、赤からやり直し
    w.show = 4;
    step(3000);
    CHECK(game::scene() == Scene::Operate);
    w.show = 0;
    step(500);
    w.show = 2;
    step(1200);
    w.show = 0;
    CHECK(game::scene() == Scene::Chart && game::hasChart() && !w.cameraOn);
    step(3800);
    shot("66_chart_appearing");
    step(2000);
    shot("66_chart");
    tap(160, 120);
    CHECK(atStudy());
    ++w.remote;             // もうリモコンは効かず、カメラも使わない
    tap(160, 220);
    step(300);
    ++w.remote;
    w.show = 6;
    step(3000);
    w.show = 0;
    CHECK(game::scene() == Scene::Operate && !w.cameraOn);
    tap(40, 24);
}

// 暗くして頭を3回叩くと、ダイヤルが現れる
// 目が開いているか。まばたきと区別するため、少しの間見続ける
static bool eyesOpen() {
    int tallest = 0;
    for (int i = 0; i < 20; ++i) {
        step(20);
        int rows = 0;
        for (int y = 78; y < 112; ++y) {
            bool white = false;
            for (int x = 80; x <= 100; ++x) white |= canvas.readPixel(x, y) == TFT_WHITE;
            rows += white;
        }
        tallest = std::max(tallest, rows);
    }
    return tallest > 8;
}
static void openWindows() {
    tap(160, 220);
    if (game::scene() != Scene::Operate) authenticate();
    CHECK(game::scene() == Scene::Operate);
    knock(4);  // 明るいままでは開かない
    CHECK(game::scene() == Scene::Operate);
    CHECK(eyesOpen());
    w.lux = 3;
    step(1500);  // 暗くするだけでも開かない
    CHECK(game::scene() == Scene::Operate);
    CHECK(!eyesOpen());  // 暗いと目を閉じる
    shot("54_dark");
    w.lux = 380;
    step(1000);
    CHECK(eyesOpen());   // 明るくすると開く
    w.lux = 3;
    step(1500);
    knock(2);
    step(6000);  // 2回で時間切れ
    CHECK(game::scene() == Scene::Operate);
    w.head = 7;  // 手を置いただけでは数えない
    step(3000);
    w.head = 0;
    step(100);
    knock(2);
    CHECK(game::scene() == Scene::Operate);
    shot("54_knocking");
    knock(1);
    CHECK(game::scene() == Scene::Dials);
    w.lux = 380;
}

// ダイヤルの後。写真、正体、戦い、結び
static void toBattle(bool shots) {
    CHECK(game::scene() == Scene::Photo);
    tap(200, 200);  // 映り終える前は進まない
    step(700);
    if (shots) shot("70_photo_loading");
    step(4500);
    if (shots) shot("70_photo");
    tap(200, 200);
    step(4300);
    CHECK(game::scene() == Scene::Photo);
    if (shots) shot("71_map");
    tap(200, 200);
    CHECK(game::scene() == Scene::Truth);
    if (shots) {
        for (int i = 0; i < 6; ++i) {
            step(4000);
            shot(("72_truth_" + std::to_string(i + 1)).c_str());
            if (i < 5) tap(200, 200);
        }
    }
    readAll(Scene::Truth);
    CHECK(game::scene() == Scene::Battle);
}
static void message() {  // 文を読んで先へ
    step(2500);
    tap(200, 200);
    step(100);
}
static void choose(int i) {  // 0=こうげき 1=たのむ 2=にげる
    step(500);
    tap(160, 157 + i * 30);
    step(400);
}
static void battle(bool shots) {
    int before = failures;
    w.stream.clear();
    w.streamGaps = 0;
    step(300);
    if (shots) shot("73_battle_enter");
    step(2500);
    if (shots) shot("73_battle_appear");
    CHECK(music());
    message();
    step(300);
    tap(60, 40);  // 選ぶ欄の外に触れても、何も起きない
    step(1000);
    for (int i = 0; i < 2 && shots; ++i) {  // 点滅する矢印の、消えているときと出ているとき
        step(300);
        shot(i ? "74_battle_menu_2" : "74_battle_menu_1");
    }
    static const char* const kShots[] = {"75_battle_attack", "75_battle_spell", "75_battle_run"};
    static bool shown[3];
    for (int c : {1, 0, 2, 1, 1, 0, 2}) {  // 何度頼んでも逃げても、終わらない
        choose(c);
        CHECK(w.led == (c == 1));  // 頼むと、本体のランプが光る
        step(2200);
        if (shots && !shown[c]) shot(kShots[c]);
        shown[c] = true;
        message();
        CHECK(!w.led);
        step(1500);
        if (shots && c == 0) shot("76_battle_damage");
        message();
        CHECK(game::scene() == Scene::Battle && music());
    }
    if (shots) {
        step(1500);
        shot("76_battle_menu_last");
    }
    choose(0);  // 3回目のこうげき
    step(600);
    CHECK(!music() && w.streamGaps == 0);
    int peak = 0;
    for (int16_t v : w.stream) peak = std::max(peak, abs(v));
    CHECK(peak > 3000 && peak < 20000);  // 効果音と重なっても割れない大きさ
    if (shots) {
        shot("77_battle_win");
        if (FILE* f = shotDir.empty() ? nullptr : fopen((shotDir + "/battle.raw").c_str(), "wb")) {
            fwrite(w.stream.data(), 2, w.stream.size(), f);  // 24kHz、16ビット、モノラル
            fclose(f);
        }
    }
    step(3000);
    CHECK(game::scene() == Scene::Battle);
    tap(200, 200);
    CHECK(game::scene() == Scene::Ending);
    if (failures > before) printf("  （戦いの途中で失敗）\n");
}
static void epilogue() {
    toBattle(true);
    battle(true);
    for (int i = 0; i < 4; ++i) {
        step(4000);
        shot(("77_ending_" + std::to_string(i + 1)).c_str());
        if (i < 3) tap(200, 200);
    }
    readAll(Scene::Ending);
    CHECK(game::scene() == Scene::Finale);
    step(6000);
    shot("78_finale");
    tap(200, 200);
    CHECK(game::scene() == Scene::Finale);  // すぐには消えない
    step(2500);
    tap(200, 200);
    CHECK(game::scene() == Scene::Afterword);
    step(1000);
    shot("79_afterword");
    tap(160, 100);               // ボタンの外では戻らない
    step(20000);
    CHECK(game::scene() == Scene::Afterword && w.saved.empty());
    tap(160, 216);
    CHECK(game::scene() == Scene::Title);
}
static void finish() {
    for (int i = 0; i < 5; ++i) CHECK(!game::hasClue(i));
    tap(160, 24);  // ダイヤルはまだない
    CHECK(atStudy());
    notebook(222, "53_notebook_empty");
    tape();
    safe();
    maze();
    beats();
    tarot();
    notebook(222, "53_notebook_nochart");
    glasses();
    step(100);
    shot("52_study_done");
    notebook(222, "53_notebook_all");
    openWindows();
    tap(40, 24);
    step(100);
    shot("55_study_windows");
    item(3, Scene::Tarot);
    tap(40, 24);
    tap(40, 24);            // 「戻る」の二度押しでは、ダイヤルに入らない
    CHECK(atStudy());
    tap(160, 24);           // 一度開けば、書斎からも入れる
    CHECK(game::scene() == Scene::Dials);
    setDials(nullptr);
    step(100);
    shot("60_dials");
    tap(160, 214);  // 初期位置は不正解
    CHECK(game::scene() == Scene::Dials);
    step(2500);
    notebook(214, "53_notebook_all");  // 合わせている途中でも見返せる
    uint8_t reversed[5];
    for (int i = 0; i < 5; ++i) reversed[i] = config::kAnswer[4 - i];
    setDials(reversed);
    tap(160, 214);
    CHECK(game::scene() == Scene::Dials);
    step(2500);
    tap(160, 214);
    step(500);
    shot("61_wrong");
    step(2500);
    setDials(config::kAnswer);
    for (int i = 0; i < 4; ++i) {  // ダイヤルの間や数字、「決定」との間に触れても、回らない
        for (int y : {60, 105, 150}) tap(67 + i * 62, y);
        tap(36 + i * 62, 105);
        tap(36 + i * 62, 180);
    }
    tap(98, 150);   // 1つ下げて、戻す
    tap(98, 60);
    step(60);
    shot("62_solved");
    tap(160, 214);
    epilogue();
    CHECK(game::scene() == Scene::Title);
    CHECK(w.ruleViolations == 0);
}

// 効果音の出だしと終わりがなめらかで、音割れしないか
static void checkTones() {
    static int16_t x[12800];
    for (int hz : {70, 180, 500, 988, 1500}) {
        for (int ms : {15, 25, 120, 900}) {
            size_t n = renderTone(x, 12800, hz, ms, 16000, config::kToneLevel, 640);
            int peak = 0;
            for (size_t i = 0; i < n; ++i) peak = std::max(peak, abs(x[i]));
            CHECK(n <= 12800 && x[639] == 0 && abs(x[640]) < 50 && abs(x[n - 1]) < 50);
            CHECK(peak > 3000 && peak <= 32000 * config::kToneLevel);
        }
    }
}

// 会話が幅294px・3行に収まるか
// 行の数と1行の幅。英語と韓国語はゲームと同じ折り返しをした後で調べる
static void fits(const char* text, int width, int most) {
    int lines = 0;
    if (spaced()) {
        lines = game::wrappedLines(text, width);
    } else {
        for (std::string l = std::string(text) + "\n"; !l.empty(); l = l.substr(l.find('\n') + 1), ++lines) {
            if (canvas.textWidth(l.substr(0, l.find('\n')).c_str()) <= width) continue;
            printf("  FAIL はみ出し: %s\n", l.c_str());
            ++failures;
        }
    }
    if (most == 1 && canvas.textWidth(text) > width) lines = 99;
    if (lines <= most) return;
    printf("  FAIL はみ出し %d行 幅%d: %s\n", lines, int(canvas.textWidth(text)), text);
    ++failures;
}
static void checkFits(const char* s) {
    canvas.setFont(kFontM);
    fits(s, spaced() ? 294 : chinese() ? 294 + 24 : 294 + 12, 3);  // 日本語の行末の句読点は、少しはみ出してよい
}
static int countKanji(const char* s) { return int(strlen(s)) / 3; }
// どの文字も、使う書体に入っているか
static void hasGlyphs(const char* text, const lgfx::IFont* font) {
    lgfx::FontMetrics m;
    for (const char* s = text; *s;) {
        uint8_t u = *s;
        int n = u < 0x80 ? 1 : u < 0xE0 ? 2 : 3;
        uint16_t code = n == 1 ? u : n == 2 ? (u & 31) << 6 | (s[1] & 63) : (u & 15) << 12 | (s[1] & 63) << 6 | (s[2] & 63);
        font->getDefaultMetric(&m);
        if (u != '\n' && !font->updateFontMetric(&m, code)) {
            printf("  FAIL 書体にない文字 U+%04X: %s\n", code, text);
            ++failures;
        }
        s += n;
    }
}


// ---------------------------------------------------------------- 別の物語
enum { kTalk, kShelf, kTrial, kSolved, kChange, kCard, kChoice, kRecord };
static uint32_t unlocked = 1;  // 本編を終えた記録だけがある
static void openExtras() {
    w.extra |= unlocked;
    game::begin(&canvas);
    step(200);
    tap(60, 24);
    CHECK(game::scene() == Scene::Extras);
}
static void pickTale(int index) {
    for (int i = 0; i < index / 4; ++i) tap(284, 24);
    tap(160, 66 + index % 4 * 49);
}
static uint64_t clearedBit(int i) { return uint64_t(1) << (i < 3 ? 1 + i : i < 4 ? 10 : 48 + i); }
static std::string talkShots;  // 空でなければ、会話の画面も保存する
static int talkCount;
static void readTalk() {  // 会話を、次の仕掛けか棚まで読む
    for (int i = 0; i < 20 && game::scene() == Scene::Tale && game::talePart() == kTalk; ++i) {
        step(4000);
        if (!talkShots.empty()) shot((talkShots + char('0' + talkCount / 10) + char('0' + talkCount % 10)).c_str()), ++talkCount;
        tap(200, 200);
    }
}
static bool solvedNow() { return game::talePart() == kSolved || game::talePart() == kTalk; }
static void showHints() {  // 手がかりとヒントを読み、画面での操作に切り替えられるようになるまで
    tap(178, 24);
    step(100);
    for (int i = 0; i < 6 && game::clueOpen(); ++i) { step(4000); tap(200, 200); }
    for (int i = 0; i < 2; ++i) {
        tap(230, 24);
        step(4000);
        tap(200, 200);
    }
    step(400);
    CHECK(game::talePart() == kTrial);
}
static void slide(int fromX, int toX, int y, uint32_t ms, bool lift = true) {
    w.touching = true;
    w.y = y;
    for (uint32_t t = 0; t <= ms; t += 20) {
        w.x = fromX + (toX - fromX) * int(t) / int(ms);
        step(20);
    }
    if (lift) w.touching = false;
    step(20);
}
static void lean(float deg, uint32_t ms) {  // 左右に傾ける
    float from = asinf(w.ax), to = deg * float(M_PI) / 180;
    for (uint32_t t = 20; t <= ms; t += 20) {
        float a = from + (to - from) * t / ms;
        w.ax = sinf(a);
        w.ay = cosf(a);
        w.az = 0;
        step(20);
    }
}
static void approach(int to, uint32_t ms) {  // 手を近づける。近接センサーの値
    int from = w.near;
    for (uint32_t t = 20; t <= ms; t += 20) {
        w.near = from + (to - from) * int(t) / int(ms);
        step(20);
    }
}
static void bySensor(extra::Play p, const char* name) {
    using P = extra::Play;
    auto pic = [&](const char* part) { shot((std::string(name) + part).c_str()); };
    step(1000);
    pic("_a");
    CHECK(game::talePart() == kTrial);
    switch (p) {
        case P::Kite:
            w.sound = 900;
            step(1800);
            pic("_b");
            CHECK(!solvedNow());
            w.sound = 60;       // 息を継いでも、少ししか下がらない
            step(800);
            w.sound = 900;
            for (int i = 0; i < 300 && !solvedNow(); ++i) step(20);
            w.sound = 60;
            break;
        case P::Glow:
            approach(700, 100);  // 急に出すと隠れる
            step(200);
            pic("_hide");
            step(6000);
            CHECK(!solvedNow() || w.near > 1000);
            approach(6, 300);
            step(3000);
            CHECK(!solvedNow());
            approach(300, 2000);
            step(1500);
            pic("_b");
            for (int i = 0; i < 400 && !solvedNow(); ++i) step(20);
            w.near = 6;
            break;
        case P::Whale:
            for (int i = 0; i < 12; ++i) lean(i % 2 ? -30 : 30, 200);  // 速すぎると眠らない
            CHECK(!solvedNow());
            for (int i = 0; i < 9 && !solvedNow(); ++i) {
                lean(i % 2 ? -30 : 30, 1300);
                if (i == 3) pic("_b");
            }
            upright();
            step(100);
            break;
        case P::Star: {
            w.mag[0] += 200;    // 磁石
            step(2500);
            w.mag[0] -= 200;
            CHECK(solvedNow());
            break;
        }
        case P::Warm:
            w.head = 2;         // 1か所では温まらない
            step(9000);
            CHECK(!solvedNow());
            w.head = 7;
            step(3000);
            pic("_b");
            step(2500);
            w.head = 0;
            break;
        case P::Reply:
            step(3000);
            CHECK(game::talePart() == kTrial);
            w.sound = 900;
            step(900);
            pic("_b");
            w.sound = 60;
            step(2500);
            return;
        case P::Eclipse:
            w.lux = 60;
            step(1200);
            pic("_b");
            step(1200);
            CHECK(!solvedNow());  // 暗いだけでは終わらない
            pic("_c");
            w.lux = 380;
            step(700);
            pic("_d");
            step(1300);
            break;
        case P::Rain:
            w.sound = 900; step(100); w.sound = 60;
            step(1500);
            w.sound = 900; step(100); w.sound = 60;  // 早すぎる
            step(5000);
            CHECK(!solvedNow());
            w.sound = 900; step(100); w.sound = 60;
            step(8000);          // 星がそろった後は、いくら待ってもよい
            pic("_b");
            CHECK(!solvedNow());
            w.sound = 900; step(100); w.sound = 60;
            step(700);
            pic("_c");
            step(1600);
            break;
        case P::Train: {
            auto touch = [](int h) { w.head = h; step(200); w.head = 0; step(300); };
            touch(1); touch(2);  // 真ん中に触れた
            pic("_red");
            touch(4); touch(1);
            CHECK(!solvedNow());
            touch(7);            // 全体を覆っても数えない
            touch(1); touch(4);
            pic("_b");
            touch(1);
            step(700);
            pic("_c");
            touch(4);            // 解けた後に触れても変わらない
            step(1500);
            break;
        }
        case P::Road:
            w.neck = 140;
            rotate(90);
            step(2000);
            CHECK(!solvedNow());
            pic("_b");
            rotate(100);         // 少し行きすぎてもよい
            step(600);
            pic("_c");
            step(1500);
            break;
        case P::Boat:
            approach(1300, 800); // 近すぎる
            step(4000);
            pic("_close");
            CHECK(!solvedNow());
            approach(300, 500);
            step(1500);
            pic("_b");
            approach(6, 200);    // 離しても、進んだ分は残る
            step(1500);
            CHECK(!solvedNow());
            approach(300, 300);
            step(2300);
            w.near = 6;
            break;
        case P::Gate:
            CHECK(w.nfcOn && !solvedNow());
            w.card = 3;
            step(600);
            pic("_b");
            w.card = 0;
            step(1200);
            CHECK(!w.nfcOn);
            break;
        case P::Signal:
            w.show = 4; step(1500);       // 先に青を見せると、違うと分かる
            pic("_wrong");
            CHECK(!solvedNow());
            w.show = 8; step(600);        // 手のひらでは進まない
            CHECK(!solvedNow());
            w.show = 2; step(1500);
            pic("_b");
            w.show = 0; step(300);
            w.show = 4; step(2000);
            pic("_c");
            CHECK(!solvedNow());
            w.show = 1; step(1900);
            pic("_d");
            w.show = 0; step(800);
            CHECK(!w.cameraOn && w.ruleViolations == 0);
            break;
        case P::Frogs: {
            auto claps = [](std::vector<int> gaps) {
                for (int i = 0; i < 400 && !w.micOn; ++i) step(20);
                CHECK(w.micOn);
                step(800);
                for (int gap : gaps) { w.sound = 5000; step(60); w.sound = 60; step(gap - 60); }
            };
            step(200);
            pic("_b");
            claps({400, 400, 400});       // 間が同じだと、合わない
            step(1300);
            pic("_again");
            CHECK(!solvedNow());
            claps({480, 960, 480, 480, 480, 400});  // 6回でも、リズムが違えば合わない
            step(1300);
            CHECK(!solvedNow());
            claps({480, 960, 400});
            pic("_c");
            step(1300);
            pic("_d");
            step(1700);
            CHECK(!w.micOn && w.ruleViolations == 0);
            break;
        }
        case P::Crossing:
            ++w.remote;
            step(1500);
            pic("_b");
            step(1000);
            break;
        case P::Line: {
            auto trace = [](std::vector<std::pair<int, int>> to) {  // 指を離さずに、点から点へ
                w.touching = true;
                w.x = to[0].first; w.y = to[0].second;
                step(40);
                for (size_t k = 1; k < to.size(); ++k) {
                    for (int i = 1; i <= 40; ++i) {
                        w.x = to[k - 1].first + (to[k].first - to[k - 1].first) * i / 40;
                        w.y = to[k - 1].second + (to[k].second - to[k - 1].second) * i / 40;
                        step(20);
                    }
                }
            };
            const std::pair<int, int> gate = {244, 102}, signal = {76, 182}, frogs = {64, 102}, crossing = {236, 182};
            trace({gate, frogs});         // 順番が違う
            pic("_wrong");
            w.touching = false; step(2000);
            trace({gate, signal});        // 途中で離した
            pic("_b");
            w.touching = false; step(2000);
            CHECK(!solvedNow());
            trace({gate, signal, frogs, crossing});
            pic("_c");
            w.touching = false; step(1200);
            break;
        }
        case P::Sail:
            w.head = 1; step(2500);       // 片方だけ
            pic("_one");
            CHECK(!solvedNow());
            w.head = 7; step(2500);       // 手のひらで、ぜんぶ
            CHECK(!solvedNow());
            w.head = 5; step(900);
            pic("_b");
            CHECK(!solvedNow());
            w.head = 7; step(300);        // 途中で真ん中に触れると、初めから
            w.head = 5; step(1000);
            CHECK(!solvedNow());
            step(1500);
            w.head = 0;
            break;
        case P::Tide: {
            auto lift = [](float from, float to, uint32_t ms) {
                for (uint32_t t = 0; t <= ms; t += 20) { w.rise = from + (to - from) * t / ms; step(20); }
            };
            CHECK(w.cameraOn);
            w.waving = true; step(5000); w.waving = false;  // 左右に振っても満ちない
            CHECK(!solvedNow());
            step(1500);
            for (int i = 0; i < 4; ++i) { lift(0, 1, 900); lift(1, 0, 700); }  // 止めずに下ろす
            pic("_fall");
            step(2000);
            CHECK(!solvedNow());
            for (int i = 0; i < 3; ++i) {
                CHECK(!solvedNow());
                lift(0, 1, 1200);
                step(900);
                pic(i == 0 ? "_b" : i == 1 ? "_c" : "_d");
                if (i < 2) lift(1, 0, 900), step(300);
            }
            w.rise = -1;
            step(1500);
            CHECK(!w.cameraOn);
            break;
        }
        case P::Bow: {
            auto pitch = [](float deg, uint32_t ms) {  // 手前へ傾けるのが正
                float from = atan2f(-w.az, w.ay), to = deg * float(M_PI) / 180;
                for (uint32_t t = 20; t <= ms; t += 20) {
                    float a = from + (to - from) * t / ms;
                    w.ax = 0; w.ay = cosf(a); w.az = -sinf(a);
                    step(20);
                }
            };
            lean(30, 600); step(4000);    // 左右に傾けても通れない
            pic("_side");
            CHECK(!solvedNow());
            upright(); step(500);
            pitch(-45, 600); step(3500);  // 後ろへ傾けても通れない
            CHECK(!solvedNow());
            pitch(-10, 400);
            pitch(18, 600); step(1500);
            pic("_b");
            pitch(-10, 500); step(1000);  // 途中で戻しても、進んだ分は残る
            CHECK(!solvedNow());
            pitch(18, 600); step(1900);
            upright(); step(100);
            break;
        }
        case P::Hush:
            for (int i = 0; i < 20; ++i) { w.sound = 900; step(200); w.sound = 60; step(400); }  // 話している
            pic("_loud");
            CHECK(!solvedNow() && w.micOn);
            step(4000);
            pic("_b");
            CHECK(!solvedNow());
            step(4000);
            CHECK(!w.micOn);
            break;
        case P::Knock: {
            auto knock = [] { approach(700, 250); step(120); approach(6, 250); step(150); };
            knock();
            pic("_one");
            step(5000);                   // 1回だけでは開かない
            CHECK(!solvedNow());
            approach(700, 250); step(3000); approach(6, 250); step(4000);  // 近づけたまま
            CHECK(!solvedNow());
            knock(); knock(); knock();    // 待てずに3回
            pic("_shut");
            step(3800);
            CHECK(!solvedNow());
            knock(); knock();
            pic("_b");
            step(3600);
            pic("_c");
            step(1400);
            break;
        }
        case P::Level:
            step(3500);
            pic("_desk");                 // 机に置いたままでは進まない
            CHECK(!solvedNow());
            w.ay = 0.9f; step(100); upright(); w.tremor = 0.012f;
            lean(16, 300); step(3000);    // 持ち上げても、傾いていては進まない
            pic("_lean");
            CHECK(!solvedNow());
            upright(); step(2500);
            pic("_b");
            CHECK(!solvedNow());
            step(2600);
            w.tremor = 0;
            break;
        case P::Erase: {
            auto rub = [](int y, int x0, int x1) {
                for (int i = 0; i < 12; ++i) slide(i % 2 ? x1 : x0, i % 2 ? x0 : x1, y + (i % 3 - 1) * 8, 260, i == 11);
            };
            rub(160, 186, 240);           // 数字は、消しても戻る
            step(300);
            pic("_wrong");
            step(2000);
            CHECK(!solvedNow());
            for (int i = 0; i < 4; ++i) slide(186, 300, 66, 260);
            pic("_b");
            for (int i = 0; i < 6 && !solvedNow(); ++i) rub(66, 184, 300);
            step(1000);
            break;
        }
        case P::Lens:
            step(1500);
            w.waving = true; step(1500); w.waving = false;
            pic("_wave");
            CHECK(!solvedNow());
            w.lensCovered = true; step(1000);
            pic("_b");
            w.lensCovered = false; step(1500);
            CHECK(!solvedNow());
            w.lensCovered = true; step(2600);
            w.lensCovered = false;
            CHECK(!w.cameraOn);
            break;
        case P::Object: {
            auto voice = [] { step(2600); w.sound = 900; step(700); w.sound = 60; step(400); };
            step(7500);                   // 黙っていると、通ってしまう
            pic("_sobeit");
            CHECK(!solvedNow());
            step(2200);
            voice();
            pic("_b");
            step(1700);
            voice(); step(1700);
            pic("_last");
            voice();                      // 3つめは、反対すると初めから
            pic("_wrong");
            step(2400);
            CHECK(!solvedNow());
            voice(); step(1700); voice(); step(1700);
            step(7200); step(1700);
            CHECK(!w.micOn);
            break;
        }
        case P::Out:
            step(1000);
            w.near = 700; w.lux = 60; step(3500);  // 手で影を作っただけ
            pic("_hand");
            CHECK(!solvedNow());
            w.near = 6; w.lux = 400; step(1500);
            w.near = 900; w.lux = 120; slide(60, 61, 200, 1500, false);  // 灯りでない所に触れただけ。影を作る手とは言わない
            pic("_finger");
            w.touching = false; w.near = 6; w.lux = 400; step(1000);
            CHECK(!solvedNow());
            w.lux = 4; step(1800);
            pic("_b");
            w.lux = 400; step(2000);      // つけ直すと、窓も暗くなる
            CHECK(!solvedNow());
            w.lux = 4; step(3300);
            w.lux = 400;
            CHECK(!w.nearOn);
            break;
        case P::Seat:
            w.head = 1; step(900); pic("_front"); w.head = 0; step(200);
            w.head = 7; step(1200); w.head = 4; step(900); w.head = 0;
            CHECK(!solvedNow());
            step(900);
            w.head = 2; w.headWeak = 5; step(300);  // 指の端が、前と後ろにもかかっている
            w.head = 6; w.headWeak = 0; step(100);  // 後ろ寄りにずれた
            w.head = 0; step(60);                   // 少し浮いた
            pic("_b");
            CHECK(!solvedNow());
            w.head = 3; step(400); w.head = 0;
            pic("_c");
            step(1300);
            break;
        case P::Hide:
            step(1500);
            w.darkSide = 1; step(3500);   // 灯のある家を隠しても、だめ
            pic("_left");
            CHECK(!solvedNow());
            w.darkSide = 3; step(3000);   // 両方でも、だめ
            CHECK(!solvedNow());
            w.darkSide = 0; step(1000);
            w.darkSide = 2; step(1300);
            pic("_b");
            CHECK(!solvedNow());
            step(1700);
            w.darkSide = 0;
            CHECK(!w.cameraOn);
            break;
        case P::Eaves: {
            auto pitch = [](float deg, uint32_t ms) {
                float from = atan2f(-w.az, w.ay), to = deg * float(M_PI) / 180;
                for (uint32_t t = 20; t <= ms; t += 20) {
                    float a = from + (to - from) * t / ms;
                    w.ax = 0; w.ay = cosf(a); w.az = -sinf(a);
                    step(20);
                }
            };
            lean(30, 500); step(2500);    // 横に傾けても見えない
            pic("_side");
            CHECK(!solvedNow());
            upright(); step(300);
            pitch(25, 500); step(2000);   // 手前に傾けても見えない
            CHECK(!solvedNow());
            pitch(-25, 500); step(600);
            pic("_half");
            pitch(-45, 400); step(900);
            pic("_b");
            step(900);
            upright();
            break;
        }
        case P::Chorus: {
            auto make = [](int level, uint32_t ms) { w.sound = level; step(ms); };
            step(700);
            make(1500, 1500);             // 初めから大きな音では進まない
            pic("_loud");
            CHECK(!solvedNow());
            make(60, 800);
            make(200, 900); pic("_b"); make(60, 400);
            make(200, 1500);              // 同じ大きさのままでは進まない
            CHECK(!solvedNow());
            make(380, 900); pic("_c"); make(60, 600);
            make(700, 900);
            make(60, 600); pic("_d"); step(1500);
            CHECK(!w.micOn);
            break;
        }
        case P::Parting: {
            const int before = w.tones;
            approach(150, 600); step(600); approach(6, 300); step(1500);  // 十分に近づかないと、訪ねたことにならない
            CHECK(!solvedNow());
            approach(900, 900); step(1500);
            pic("_b");                    // 近づけたままでは、開いたまま
            CHECK(!solvedNow());
            approach(6, 900); step(900);
            CHECK(w.tones == before);     // 最後の仕掛けは、音を鳴らさない
            break;
        }
        case P::Shine:
            w.lux = 60; step(1000);
            step(5500);
            pic("_dark");
            CHECK(!solvedNow());
            w.lux = 1200; step(1000);
            pic("_b");
            w.lux = 60; step(1500);
            CHECK(!solvedNow());
            w.lux = 1200; step(2300);
            w.lux = 400;
            break;
        case P::Latch:
            w.head = 2; step(3500);       // 真ん中だけでは、しまらない
            pic("_mid");
            CHECK(!solvedNow());
            w.head = 1; step(1800);
            pic("_b");
            w.head = 0; step(900);        // 途中で離すと戻る
            pic("_loose");
            CHECK(!solvedNow());
            w.head = 7; step(3500);
            CHECK(!solvedNow());
            w.head = 1; step(3200);
            w.head = 0;
            break;
        case P::Push:
            step(5000);
            pic("_open");
            slide(160, 161, 150, 1500);
            pic("_slip");
            CHECK(!solvedNow());
            step(1500);
            slide(120, 200, 150, 2600, false);
            pic("_b");
            step(600);
            w.touching = false;
            break;
        case P::Freeze:
            step(3000);
            w.ay = 0.9f; step(60); upright(); step(100);  // 机が揺れた
            pic("_moved");
            CHECK(!solvedNow());
            step(3500);
            tap(160, 150);                // 触れた
            CHECK(!solvedNow());
            step(4500);
            pic("_b");
            CHECK(!solvedNow());
            step(2400);
            break;
        case P::Dodge:
            w.body = 0.5f; step(1500);
            step(5500);
            pic("_still");
            CHECK(!solvedNow());
            for (int i = 0; i < 40; ++i) { w.body = 0.5f + 0.01f * i; step(20); }
            step(700);
            pic("_b");
            step(600);
            CHECK(!solvedNow());
            step(1700);
            w.body = -1;
            CHECK(!w.cameraOn);
            break;
        case P::Carry:
            step(3000);
            CHECK(!solvedNow());
            w.tremor = 0.02f;
            w.lux = 900; step(1500);
            pic("_b");
            w.lux = 300; step(2500);
            CHECK(!solvedNow());
            w.lux = 1100; step(3300);
            w.lux = 400;
            w.tremor = 0;
            break;
        case P::Fade: {
            auto fade = [](int from, int to, uint32_t ms) {
                for (uint32_t t = 0; t < ms; t += 20) { w.sound = from + (to - from) * int(t) / int(ms); step(20); }
                w.sound = 60;
            };
            step(700);
            fade(900, 300, 1800); step(900);   // 短すぎる
            pic("_short");
            CHECK(!solvedNow());
            step(1500);
            for (int i = 0; i < 300; ++i) { w.sound = 300 + i * 4; step(20); }  // だんだん大きく
            w.sound = 60; step(1500);
            CHECK(!solvedNow());
            fade(900, 420, 3600);
            w.sound = 420; step(20);
            fade(420, 200, 2000);
            pic("_b");
            step(1700);
            CHECK(!w.micOn);
            break;
        }
        case P::Breath: {
            auto sway = [](float deep, uint32_t period, int times) {
                for (uint32_t t = 0; t < period * times; t += 20) {
                    float a = (-10 + deep / 2 * (1 - cosf(2 * float(M_PI) * t / period))) * float(M_PI) / 180;
                    w.ax = 0; w.ay = cosf(a); w.az = -sinf(a);
                    step(20);
                }
            };
            lean(25, 800); lean(-25, 800); upright(); step(500);
            sway(12, 800, 6);             // 速すぎる
            pic("_fast");
            CHECK(!solvedNow());
            sway(2, 3500, 3);             // 小さすぎる
            CHECK(!solvedNow());
            sway(12, 3500, 2);
            pic("_b");
            CHECK(!solvedNow());
            sway(12, 3500, 3);
            upright();
            step(700);
            break;
        }
        case P::Apart:
            step(300);
            approach(900, 600); step(1400);
            approach(6, 700); step(600);  // 速すぎる
            pic("_fast");
            CHECK(!solvedNow());
            step(600);
            approach(900, 600); step(1400);
            approach(300, 2200);
            pic("_b");
            approach(30, 3500); approach(6, 800);
            pic("_c");
            step(1000);
            CHECK(!w.nearOn);
            break;
        case P::Absent:
            w.body = 0.5f; step(3500);
            step(7000);                   // 前にいたままでは進まない
            pic("_still");
            CHECK(!solvedNow());
            for (int i = 0; i < 60; ++i) { w.body = 0.5f + 0.01f * i; step(20); }
            w.body = -1; step(3000);
            pic("_b");
            CHECK(!solvedNow());
            step(4600);
            CHECK(!w.cameraOn || solvedNow());
            break;
    }
    CHECK(solvedNow());
    step(1600);
}
static void byFinger(extra::Play p, const char* name) {
    using P = extra::Play;
    if (p == P::Reply) {  // 声を出さなくても、うなずけば終わる
        step(16000);
        shot((std::string(name) + "_nod").c_str());
        tap(160, 212);
        return;
    }
    showHints();
    shot((std::string(name) + "_offer").c_str());
    if (p == P::Erase || p == P::Push) {  // 初めから画面だけで解ける
        bySensor(p, name);
        return;
    }
    tap(160, p == P::Eclipse || p == P::Out ? 210 : p == P::Seat ? 164 : 60);
    step(1000);
    CHECK(!solvedNow());
    shot((std::string(name) + "_touch").c_str());
    switch (p) {
        case P::Kite:
        case P::Warm: slide(160, 161, 150, 6000); break;
        case P::Glow: slide(10, 100, 150, 2500, false); step(5000); w.touching = false; break;
        case P::Whale:
            w.touching = true; w.x = 160; w.y = 200;
            for (int i = 0; i < 8 && !solvedNow(); ++i) slide(i % 2 ? 300 : 20, i % 2 ? 20 : 300, 200, 1100, false);
            step(1500);
            w.touching = false;
            break;
        case P::Star: slide(100, 100 + int(config::kStarDeg / 1.2f), 150, 1000); step(2000); break;
        case P::Eclipse: slide(212, 213, 82, 2500); step(2200); break;
        case P::Rain: tap(160, 180); step(4500); tap(160, 180); step(1700); break;
        case P::Train: tap(40, 100); tap(280, 100); tap(40, 100); step(2000); break;
        case P::Road: slide(100, 250, 150, 1000); step(2000); break;
        case P::Boat: slide(10, 80, 180, 800, false); step(3600); w.touching = false; break;
        case P::Gate: slide(262, 263, 176, 1200); step(1500); break;
        case P::Signal:
            tap(190, 184); step(700);     // 白が先では違う
            tap(70, 184); step(700); tap(130, 184); step(700); tap(190, 184); step(1500);
            break;
        case P::Frogs: {
            step(2400);                   // お手本が終わるまで
            shot((std::string(name) + "_drum").c_str());
            auto drum = [](int gap) { w.touching = true; w.x = 274; w.y = 160; step(60); w.touching = false; step(gap - 60); };
            drum(480); drum(960); drum(480); drum(480); drum(960); drum(400);  // 2回ぶん続けて叩いてもよい
            step(2500);
            CHECK(!w.micOn);
            break;
        }
        case P::Crossing: for (int i = 0; i < 3; ++i) { tap(160, 168); step(300); } step(2400); break;
        case P::Sail: slide(154, 90, 88, 600); CHECK(!solvedNow()); slide(226, 290, 82, 600); step(900); break;
        case P::Tide:
            for (int i = 0; i < 3; ++i) {
                w.touching = true; w.x = 160;
                for (int y = 200; y >= 80; y -= 6) { w.y = y; step(20); }
                w.touching = false; step(600);
            }
            step(1200);
            break;
        case P::Bow: slide(160, 161, 200, 3300); step(600); break;
        case P::Hush: slide(160, 161, 184, 6000); step(2000); break;
        case P::Knock:
            tap(160, 150); tap(160, 150); tap(160, 150); step(3500);  // 3回では開かない
            CHECK(!solvedNow());
            tap(160, 150); step(300); tap(160, 150); step(4600);
            break;
        case P::Line: tap(244, 102); step(300); tap(76, 182); step(300); tap(64, 102); step(300); tap(236, 182); step(1200); break;
        case P::Level: slide(199, 160, 161, 400, false); w.y = 138; step(2800); w.touching = false; break;
        case P::Lens:
            for (int y = 60; y <= 236; y += 4) { w.touching = true; w.x = 160; w.y = y; step(20); }
            step(800); w.touching = false;
            break;
        case P::Object:
            step(1500); tap(160, 72); step(1800);
            tap(160, 72); step(1800);
            step(8600);
            break;
        case P::Out: slide(160, 161, 66, 2300); break;
        case P::Seat:
            slide(78, 79, 210, 900); CHECK(!solvedNow());
            slide(158, 159, 210, 900); step(1200);
            break;
        case P::Hide: slide(78, 240, 140, 900); step(2400); break;
        case P::Eaves: for (int y = 70; y <= 200; y += 3) { w.touching = true; w.x = 160; w.y = y; step(20); } step(1700); w.touching = false; break;
        case P::Chorus:
            tap(260, 192); step(800); CHECK(!solvedNow());  // 途中を飛ばせない
            slide(44, 280, 192, 2200, false); step(600); w.touching = false;
            step(1800);
            break;
        case P::Parting:
            for (int y = 212; y >= 148; y -= 4) { w.touching = true; w.x = 160; w.y = y; step(30); }
            step(400);
            CHECK(!solvedNow());
            for (int y = 148; y <= 216; y += 4) { w.y = y; step(30); }
            w.touching = false; step(900);
            break;
        case P::Shine: slide(284, 285, 74, 2300); break;
        case P::Latch: slide(160, 161, 196, 3300); break;
        case P::Freeze:
            tap(250, 192); step(2000);
            tap(100, 120); step(3000);    // 触れると、やり直し
            CHECK(!solvedNow());
            step(4500);
            break;
        case P::Dodge: slide(193, 290, 130, 700); step(2600); break;
        case P::Carry:
            for (int i = 0; i <= 40; ++i) { w.touching = true; w.x = 46 + i * 3; w.y = 140 + i * 3 / 2; step(20); }
            step(2400); w.touching = false;
            break;
        case P::Fade:
            for (int i = 0; i < 300 && !solvedNow(); ++i) { w.touching = true; w.x = 210; w.y = 76 + i / 2; step(20); }
            w.touching = false; step(1500);
            break;
        case P::Breath:
            w.touching = true; w.x = 160;
            for (uint32_t t = 0; t < 15000 && !solvedNow(); t += 20) { w.y = 160 - int(34 * cosf(2 * float(M_PI) * t / 3000)); step(20); }
            w.touching = false; step(1000);
            break;
        case P::Apart:
            slide(130, 300, 130, 700); step(900);  // 速すぎる
            CHECK(!solvedNow());
            slide(130, 300, 130, 5200); step(1000);
            break;
        case P::Absent: slide(160, 316, 150, 800); step(6500); break;
        default: break;
    }
    CHECK(solvedNow());
    step(1600);
}
static void playTale(int index, bool finger, std::vector<int> order = {0, 1, 2, 3}) {
    const extra::Tale& t = extra::kTales[index];
    const std::string head = std::string("x") + char('1' + index) + "0_";
    openExtras();
    talkShots = finger ? "" : std::string("x") + char('1' + index) + "t";
    talkCount = 0;
    if (!finger) shot("x0_extras");
    pickTale(index);
    CHECK(game::scene() == Scene::Tale && game::talePart() == kTalk);
    readTalk();
    for (int n = 0; n < t.count; ++n) {
        if (n < t.shelf) {
            CHECK(game::talePart() == kShelf);
            step(100);
            if (!finger) shot((head + "shelf" + char('0' + n)).c_str());
            if (n) {             // 届けた手紙は選べない
                tap(100, 91 + order[0] * 40);
                CHECK(game::talePart() == kShelf);
            }
            tap(100, 91 + order[n] * 40);
            readTalk();
        }
        int i = n < t.shelf ? order[n] : n;
        CHECK(game::talePart() == kTrial && game::taleTrial() == i);
        std::string name = std::string("x") + char('1' + index) + char('1' + i);
        if (finger) byFinger(t.trials[i].play, name.c_str());
        else bySensor(t.trials[i].play, name.c_str());
        readTalk();
    }
    if (index == 1) {
        CHECK(game::talePart() == kChange);
        step(3000);
        shot("x26_change");
        step(3000);
        readTalk();
    }
    if (index == 4) {  // 記録するか。電源を切っても覚えている
        CHECK(game::talePart() == kChoice);
        step(500);
        shot("x56_choice");
        CHECK(game::talePart() == kChoice);
        tap(finger ? 230 : 80, 196);
        readTalk();
    }
    if (index == 7) {
        CHECK(game::talePart() == kRecord);
        for (int i = 0; i < 40; ++i) { w.sound = finger ? 60 : 300 + int(260 * sinf(i / 4.0f)); step(200); }
        w.sound = 60;
        shot("x86_record");
        step(1200);
        CHECK(!w.micOn);
        readTalk();
    }
    talkShots.clear();
    CHECK(game::talePart() == kCard);
    const int quiet = w.tones;
    step(3500);
    shot((head + "end1").c_str());
    tap(160, 120);               // すぐには閉じない
    CHECK(game::talePart() == kCard);
    step(6000);
    CHECK(index < 4 || w.tones - quiet == (index == 6 ? 2 : 0));  // ノックのあとでは、コン、コンと2回だけ
    shot((head + "end2").c_str());
    tap(160, 120);
    CHECK(game::scene() == Scene::Extras && w.extra == (1 | clearedBit(index) | (index == 4 && !finger ? uint64_t(1) << 56 : 0)));  // 途中の記録は消えて、もう一度初めから遊べる
    CHECK(!w.micOn && !w.nearOn);
    CHECK(!w.led);
    CHECK(w.ruleViolations == 0);
}

static void run(const char* name, std::function<void()> body) {
    printf("== %s\n", name);
    w = sim::World{};
    songPlayed = false;
    game::begin(&canvas);
    int before = failures;
    body();
    printf("  %s\n", failures == before ? "ok" : "FAILED");
}

// 電源を切って入れ直す。保存した記録だけが残る
static void powerCycle() {
    sim::World fresh;
    fresh.saved = w.saved;
    fresh.now = w.now;  // 前の時刻が残っている変数と食い違わないようにする
    w = fresh;
    game::begin(&canvas);
    CHECK(game::scene() == Scene::Title);
    step(700);
}
static void continueGame() { tap(86, 216); }

// 別のプロセスで途中まで遊び、記録だけを受け取って、変数がすべて初期値の状態から続ける。
// 実機で電源を入れ直したときと同じになる
static void resumeInNewProcess() {
    printf("== 続きから: 電源を入れ直した状態\n");
    int fd[2];
    if (pipe(fd)) abort();
    fflush(stdout);
    pid_t child = fork();
    if (!child) {
        shotDir.clear();
        w = sim::World{};
        game::begin(&canvas);
        toIntercom();
        toStudy();
        openWindows();
        write(fd[1], w.saved.data(), w.saved.size());
        fflush(stdout);
        _exit(failures ? 1 : 0);
    }
    close(fd[1]);
    uint8_t buf[64];
    ssize_t n = read(fd[0], buf, sizeof(buf));
    int status = 1;
    waitpid(child, &status, 0);
    CHECK(status == 0 && n > 0);
    w = sim::World{};
    w.saved.assign(buf, buf + std::max<ssize_t>(n, 0));
    game::begin(&canvas);
    step(700);
    shot("01_title_continue");
    tap(160, 120);  // ボタンの外では始まらない
    CHECK(game::scene() == Scene::Title);
    continueGame();
    CHECK(atStudy());
    step(200);
    shot("20_study_continue");
    // 認証は白いものを写すだけ。ダイヤルは残っているので、すぐに合わせられる
    tap(160, 220);
    boot();
    white();
    CHECK(game::scene() == Scene::Operate && !w.autoColor);
    step(1500);
    CHECK(eyesOpen());
    w.lux = 3;
    step(1500);
    CHECK(!eyesOpen());  // 明るさの基準も使える
    knock(3);
    step(500);
    CHECK(game::scene() == Scene::Dials);
    CHECK(w.ruleViolations == 0);
}

int main(int argc, char** argv) {
    if (argc > 1) shotDir = argv[1];  // 空なら画面を保存しない
    if (argc > 2) {  // 英語、簡体字、繁体字、韓国語で通しで遊ぶ
        lang = !strcmp(argv[2], "en") ? Lang::En : !strcmp(argv[2], "zh") ? Lang::Zh : !strcmp(argv[2], "tw") ? Lang::Tw : Lang::Ko;
        sim::firstLanguage = int(lang);
    }
    canvas.setColorDepth(16);
    canvas.createSprite(320, 240);

    resumeInNewProcess();

    for (auto& p : story::kPrologue) checkFits(p.text), hasGlyphs(p.who, kFontS);
    canvas.setFont(kFontM);
    for (const char* l : {static_cast<const char*>(story::kCall.text), static_cast<const char*>(story::kMissed)}) hasGlyphs(l, kFontM);
    fits(story::kCall.text, 294, 2);  // 下のボタンに重ならない
    fits(story::kMissed, 300, 3);
    for (auto* p : {&story::kNoise, &story::kJustCat}) checkFits(p->text), hasGlyphs(p->text, kFontM), hasGlyphs(p->who, kFontS);
    for (auto& p : story::kErrands) checkFits(p.text), hasGlyphs(p.text, kFontM);
    for (auto& p : story::kOffice) checkFits(p.text), hasGlyphs(p.text, kFontM);
    for (auto& p : story::kPrologue) hasGlyphs(p.text, kFontM);
    for (const char* l : {static_cast<const char*>(story::kAnswerCall), static_cast<const char*>(story::kIgnoreCall)}) {
        canvas.setFont(kFontUiS);
        fits(l, 136, 1);
        hasGlyphs(l, kFontUi);
        hasGlyphs(l, kFontUiS);
    }
    for (auto& p : story::kRequest) checkFits(p.text);
    for (auto& p : story::kTruth) checkFits(p.text);
    for (auto& p : story::kEnding) checkFits(p.text);
    canvas.setFont(kFontBattle);
    for (const char* l : {story::kAppear, story::kAttack, story::kWon, story::kSpell, story::kRun, story::kDamage,
                          story::kEndure}) {
        fits(l, 288, 2);
        hasGlyphs(l, kFontBattle);
    }
    fits(story::kHero, 92, 1);
    for (const char* l : story::kCommands) fits(l, 250, 1);
    checkFits(story::kPlea.text);
    for (auto& p : story::kStudy) checkFits(p.text);
    for (auto& p : story::kSayoGreet) checkFits(p.text);
    canvas.setFont(kFontUiS);
    for (const char* t : {kRooms[0].title, story::kSayoRoom}) fits(t, 92, 1);  // 右上のボタン
    for (auto& t : story::kTopics) {
        canvas.setFont(kFontUiS);
        fits(t.label, 136, 1);
        for (int i = 0; i < t.count; ++i) {
            checkFits(t.answers[i].text);
            hasGlyphs(t.answers[i].text, kFontM);
        }
    }
    for (const char* t : {story::kToyIntro, story::kKeyFound, story::kDrawerLocked, story::kDrawerOpen, story::kDeskIntro,
                    story::kShelfIntro, story::kTapeIntro, story::kNoteIntro, story::kTarotIntro, story::kSafeIntro,
                    story::kGlassesIntro, story::kBookIntro}) checkFits(t);
    canvas.setFont(kFontM);
    for (auto& l : story::kSong) fits(l.text, 316, 1);
    canvas.setFont(kFontM);
    for (const char* l : story::kGlasses) fits(l, 300, 1);
    if (spaced()) for (const char* l : yoko(story::kMemoEn, story::kMemoKo)) fits(l, 250, 1);
    for (const char* l : story::kPhoto) fits(l, 312, 1);
    canvas.setFont(kFontUiS);
    for (auto& x : ui::kSensors) fits(x.text, 308, 3);
    for (auto& x : ui::kSensors) fits(x.name, 140, 1);
    fits(ui::kGuideHelp, 296, 5);
    for (const char* t : ui::kAnswer) fits(t, 118, 1);
    for (const char* t : ui::kAnswerSoon) fits(t, 118, 1);
    for (const char* t : {ui::kTabMemo, ui::kTabClues, ui::kTabSong, ui::kHintTabs[0], ui::kHintTabs[1], ui::kHintTabs[2]}) fits(t, 68, 1);
    for (const char* t : {ui::kBack, ui::kNext, ui::kHint, ui::kNotebook}) fits(t, 58, 1);
    for (auto* l : {ui::kJoin, ui::kOpen}) {
        fits(l[0], 144, 1);
        fits(l[1], 144, 1);
    }
    fits(story::kMenuOperate, 226, 1);
    canvas.setFont(kFontM);
    fits(story::kToyIntro, spaced() ? 294 : chinese() ? 318 : 306, 2);  // 3行目にはボタンがある
    fits(story::kDrawerOpen, 294, 1);
    canvas.setFont(kFontS);
    fits(story::kHanged, 100, 1);
    fits(story::kTapeLabel, 146, 1);
    for (auto& l : story::kSong) fits(l.text, 256, 1);  // 手帳の歌詞のページ
    canvas.setFont(kFontUi);
    fits(ui::kChart, 170, 1);
    canvas.setFont(kFontUi);
    for (const char* t : ui::kWarn) fits(t, 312, 1);
    for (const char* t : {ui::kWave, ui::kWaveOk, ui::kWhite, ui::kWhiteOk, ui::kClap, ui::kClapOk, ui::kStrokeOk}) fits(t, 310, 1);
    for (const char* t : {ui::kNoCamera, ui::kNoMic, ui::kNoSensor, ui::kNoCard}) fits(t, 196, 1);
    for (const char* t : {ui::kGuide}) fits(t, 164, 1);
    canvas.setFont(kFontS);
    for (const char* l : story::kBook) CHECK(strlen(l) <= 30);  // 1行10文字まで
    for (const char* l : story::kSafe) fits(l, 134, 1);
    if (spaced()) for (const char* l : yoko(story::kLetterEn, story::kLetterKo)) fits(l, 112, 1);
    if (spaced()) for (const char* l : yoko(story::kBookEn, story::kBookKo)) fits(l, 112, 6);
    for (auto& room : kRooms) for (auto& s : room.spots) if (s.label) fits(s.label, 130, 1);
    canvas.setFont(kFontM);
    for (const char* l : story::kNote) fits(l, 272, 1);
    for (auto* page : {&story::kPlea, &story::kStudy[0], &story::kStudy[1],
                       &story::kBothOk, &story::kCamOnly, &story::kMicOnly, &story::kNone}) hasGlyphs(page->text, kFontM);
    for (auto& page : story::kTruth) hasGlyphs(page.text, kFontM);
    for (auto& page : story::kEnding) hasGlyphs(page.text, kFontM);
    for (auto& page : story::kRequest) hasGlyphs(page.text, kFontM);
    for (auto& x : ui::kSensors) hasGlyphs(x.text, kFontUiS);
    hasGlyphs(ui::kGuideHelp, kFontUiS);
    hasGlyphs(story::kTitle, kFontL);
    if (bigText()) {
        // 取り出した書体に、文の字がすべて入っているか。足りなければ tools/make_font_han.py を実行し直す
        auto both = [](const char* t) {
            hasGlyphs(t, kFontS);
            hasGlyphs(t, kFontM);
        };
        if (chinese()) {
        for (const char* l : han(story::kMemoZh, story::kMemoTw)) { CHECK(countKanji(l) <= 7); both(l); }
        for (const char* l : han(story::kLetterZh, story::kLetterTw)) { CHECK(countKanji(l) <= 6); both(l); }
        for (const char* l : han(story::kBookZh, story::kBookTw)) { CHECK(countKanji(l) <= 10); both(l); }
        for (const char* l : han(ui::kIconZh, ui::kIconTw)) both(l);
        both(han("第个图案是……嗯唔", "第個圖案是……嗯唔"));
        } else {
        for (const char* l : story::kMemoKo) both(l);
        for (const char* l : story::kLetterKo) both(l);
        for (const char* l : story::kBookKo) both(l);
        for (const char* l : ui::kNthKo) both(l);
        for (const char* l : ui::kIconKo) both(l);
        both("번째는 그림음냐");
        }
        for (auto& l : story::kSong) both(l.text);
        for (const char* l : story::kNote) both(l);
        for (const char* l : story::kSafe) both(l);
        for (const char* l : story::kGlasses) both(l);
        for (const char* l : story::kPhoto) both(l);
        for (const char* l : ui::kWarn) both(l);
        for (const char* l : ui::kNumeral) both(l);
        for (auto& x : ui::kSensors) both(x.name);
        for (auto& room : kRooms) for (auto& x : room.spots) if (x.label) both(x.label);
        both(ui::kWarnTitle);
    }
    checkTones();
    for (auto* p : {&story::kBothOk, &story::kCamOnly, &story::kMicOnly, &story::kNone}) checkFits(p->text);

    run("カメラ○ マイク○", [] {
        toIntercom();
        toStudy();
        CHECK(game::cameraWorks() && game::micWorks());
        finish();
    });
    run("カメラ○ マイク×（拍手の代わりに頭に触れる）", [] {
        w.micBroken = true;
        toIntercom();
        toStudy();
        CHECK(game::cameraWorks() && !game::micWorks());
        finish();
    });
    run("レンズが塞がれている", [] {
        w.lensCovered = true;
        toIntercom();
        toStudy();
        CHECK(!game::cameraWorks() && game::micWorks());
    });
    run("カメラ× マイク×", [] {
        w.cameraBroken = w.micBroken = true;
        toIntercom();
        toStudy();
        CHECK(!game::cameraWorks() && !game::micWorks());
    });
    run("絵を集める前でも、頭を叩けばダイヤルは現れる", [] {
        toIntercom();
        toStudy();
        openWindows();
    });
    run("叩き方の違い: 先取り・遅れ・ずれ・響き", [] {
        struct { int lag; std::vector<int> at; int length; } styles[] = {
            {-120, {0, 900, 1200}, 40}, {0, {0, 900, 1200}, 20}, {380, {0, 900, 1200}, 60},
            {150, {0, 840, 1200}, 60}, {150, {0, 960, 1220}, 100}, {100, {0, 860, 1120}, 140}};
        for (auto& st : styles) {
            w = sim::World{};
            game::begin(&canvas);
            toIntercom();
            toStudy();
            tap(160, 220);
            authenticate();
            CHECK(game::scene() == Scene::Operate);
            step(6000);
            play(12000, onBeat(st.lag, st.at, st.length));
            CHECK(game::hasClue(3) && game::scene() == Scene::Clue);
            step(1500);
            tap(40, 24);  // 演出の途中でも戻れる
            CHECK(atStudy() && game::hasClue(3) && !w.led);
        }
    });
    run("金庫: 左右を逆に受け取った回し方（実機の試遊記録）", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        authenticate();
        step(2000);
        rotate(-90);
        rotate(270);
        rotate(-90);
        CHECK(!game::hasClue(0));
        rotate(-90);
        CHECK(game::hasClue(0));
    });
    run("赤と青: 同時に写してもよい。初めから両方が映っているだけでは進まない", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        authenticate();
        w.show = 6;
        step(6000);
        CHECK(game::scene() == Scene::Operate && !game::hasChart());
        w.show = 0;
        step(400);
        w.show = 6;
        step(1000);
        CHECK(game::scene() == Scene::Chart && game::hasChart());
        w.show = 0;
        tap(40, 24);  // 演出の途中でも戻れる
        CHECK(atStudy() && game::hasChart());
        CHECK(w.ruleViolations == 0);
        Scene items[] = {Scene::Tape, Scene::Toy, Scene::Note, Scene::Tarot, Scene::Drawer, Scene::Safe, Scene::Glasses, Scene::Book};
        for (int i : {6, 7}) {  // 役目を終えたので、選べない
            tapItem(i);
            CHECK(atStudy());
        }
        for (int i : {0, 2, 3, 5}) {
            item(i, items[i]);
            notebook(218, "53_notebook_chart");
            tap(40, 24);
            CHECK(atStudy());
        }
    });
    run("リモコン: 操作の画面で受けたときだけ効く。カメラが使えなくても解ける。解いたら赤と青は働かない", [] {
        w.cameraBroken = true;
        toIntercom();
        toStudy();
        ++w.remote;             // 書斎では効かない
        step(200);
        CHECK(atStudy());
        tap(160, 220);
        authenticate();
        step(500);
        CHECK(game::scene() == Scene::Operate);
        ++w.remote;
        step(100);
        CHECK(game::scene() == Scene::Chart && game::hasChart());
        w.cameraBroken = false;
        step(6000);
        tap(160, 120);
        tap(160, 220);
        step(2000);
        w.show = 6;
        step(3000);
        w.show = 0;
        CHECK(game::scene() == Scene::Operate && !w.cameraOn);
        CHECK(w.ruleViolations == 0);
    });
    run("カメラもマイクも使えないとき: 頭をなでて認証", [] {
        w.cameraBroken = w.micBroken = true;
        toIntercom();
        toStudy();
        openWindows();
    });
    run("認証で反応できない: 25秒ごとに次の方法へ切り替わる", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        boot();
        CHECK(game::scene() == Scene::Wave);
        step(config::kTrialTimeoutMs + 100);
        CHECK(game::scene() == Scene::Clap);
        step(config::kTrialTimeoutMs + 100);
        stroke();
        CHECK(game::scene() == Scene::White);
        step(config::kTrialTimeoutMs + 100);
        shot("14_white_fail");
        canvas.setFont(kFontUiS);
        for (const Tr* s : {&ui::kWhiteFail, &ui::kWhiteRisk, &ui::kRetry, &ui::kGoAhead}) hasGlyphs(*s, kFontUiS);
        CHECK(canvas.textWidth(ui::kWhiteFail) <= 312 && canvas.textWidth(ui::kWhiteRisk) <= 312);
        CHECK(canvas.textWidth(ui::kRetry) <= 124 && canvas.textWidth(ui::kGoAhead) <= 124);
        w.show = 1;                  // 選んでもらうまで、勝手には進まない
        step(30000);
        CHECK(game::scene() == Scene::White && w.autoColor);
        w.show = 0;
        tap(86, 216);                // もう一度
        step(1000);
        CHECK(game::scene() == Scene::White && w.autoColor);
        w.show = 8;
        step(config::kTrialTimeoutMs);
        w.show = 0;
        tap(86, 216);
        step(1000);
        white();                     // 今度は写せた
        CHECK(game::scene() == Scene::Operate && !w.autoColor);
        tap(40, 24);
        tap(160, 220);
        CHECK(game::scene() == Scene::Operate);  // 2回目からは認証しない
        CHECK(w.ruleViolations == 0);
    });
    run("白を写せなくても「このまま進む」で操作できる", [] {
        toIntercom();
        toStudy();
        bool failed = false;
        tap(160, 220);
        for (int i = 0; i < 400 && game::scene() != Scene::Operate; ++i) {
            if (game::scene() == Scene::Clap || game::scene() == Scene::Wave || game::scene() == Scene::Boot || game::scene() == Scene::Stroke) {
                if (game::scene() == Scene::Stroke) stroke();
                step(1000);
                continue;
            }
            CHECK(game::scene() == Scene::White);
            step(config::kTrialTimeoutMs + 100);
            CHECK(game::scene() == Scene::White && w.autoColor);
            tap(234, 216);
            failed = true;
        }
        CHECK(failed && game::scene() == Scene::Operate && !w.autoColor);
        CHECK(w.ruleViolations == 0);
    });
    run("星: 描き始めの角・向き・大きさ・速さが違ってもよい。紙の画面で初めて操作する", [] {
        struct { float r, turn, speed; bool back; } styles[] = {
            {95, 0, 300, false}, {60, 0.4f, 900, true}, {100, 2.0f, 1200, false}, {45, 3.5f, 200, true}};
        for (auto& st : styles) {
            w = sim::World{};
            game::begin(&canvas);
            toIntercom();
            toStudy();
            item(1, Scene::Toy);
            tap(160, 216);
            solveMaze();
            upright();
            step(600);
            tap(160, 120);
            item(4, Scene::Drawer);
            tap(160, 214);
            step(1500);
            tap(160, 214);
            CHECK(game::scene() == Scene::Letter);
            tap(160, 220);
            authenticate();
            CHECK(game::scene() == Scene::Operate);
            step(300);
            auto v = polygon(5, 2, 170, 125, st.r, st.turn);
            if (st.back) std::reverse(v.begin(), v.end());
            trace(v, st.speed);
            step(2000);
            CHECK(game::hasClue(2) && game::scene() == Scene::Clue);
            CHECK(w.ruleViolations == 0);
        }
    });
    run("星: 引き出しを開けなくても描ける", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        authenticate();
        step(300);
        trace(polygon(5, 2, 160, 122, 100));
        step(600);
        CHECK(game::hasClue(2) && game::scene() == Scene::Clue);
    });
    run("警告: 首を手で回したときだけ出る。その分は金庫の回し方に数えない", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        authenticate();
        step(2000);
        auto warned = [] {  // 虎テープの黄色があるか
            for (int x = 100; x < 140; ++x) if (canvas.readPixel(x, 16) != TFT_BLACK) return true;
            return false;
        };
        rotate(360);        // 体ごと回す。首は動かない
        CHECK(!warned());
        for (int i = 0; i < 30; ++i) {  // 持ち上げたときの、首のわずかな揺れ
            w.neck = 140 + 4 * sinf(i * 0.9f);
            step(60);
            CHECK(!warned());
        }
        w.neck = 140;
        step(3000);
        // 首だけを右へ90度回す。頭の中のジャイロも回る
        w.turn = 90;
        for (int i = 0; i < 50; ++i) {
            w.neck += 1.8f;
            step(20);
        }
        w.turn = 0;
        step(300);
        CHECK(warned() && !w.led && game::scene() == Scene::Operate);
        shot("56_warning");
        step(1500);
        tap(160, 120);      // 触れると閉じる
        step(300);
        CHECK(!warned() && game::scene() == Scene::Operate);
        w.turn = -90;       // 首を戻すと、また出る
        for (int i = 0; i < 50; ++i) {
            w.neck -= 1.8f;
            step(20);
        }
        w.turn = 0;
        step(300);
        CHECK(warned());
        step(5000);
        CHECK(warned());
        step(3000);         // 触れなくても、しばらくすると閉じる
        CHECK(!warned());
        CHECK(!game::hasClue(0));
        rotate(90);         // 警告の後は、普通に金庫を回せる
        rotate(-270);
        rotate(180);
        CHECK(game::hasClue(0));
        step(5000);
        tap(160, 120);
        tap(160, 220);
        w.neck = NAN;       // モーターの値が読めなくても遊べる
        step(3000);
        CHECK(!warned() && game::scene() == Scene::Operate);
        w.neck = 200;       // 画面に触れている間は、少し動いても出さない
        step(300);
        CHECK(!warned());
        w.touching = true;
        w.x = 200;
        w.y = 120;
        w.neck = 210;
        step(300);
        CHECK(!warned());
        w.neck = 220;
        step(300);
        CHECK(warned());
        w.touching = false;
        CHECK(w.ruleViolations == 0);
    });
    run("首: 回されたら、「戻る」の後で正面に戻す", [] {
        toIntercom();
        toStudy();
        tap(160, 220);
        authenticate();
        step(1500);
        auto twist = [](float deg) {
            for (int i = 0; i < 40; ++i) {
                w.neck += deg / 40;
                step(20);
            }
            step(1800);
            tap(160, 120);  // 警告を閉じる
            step(200);
        };
        twist(60);
        w.ay = 0.3f;        // 手に持って傾けたまま「戻る」
        w.az = 0.9f;
        tap(40, 24);
        CHECK(atStudy());
        step(2000);
        CHECK(!w.homing && fabsf(w.neck - 200) < 1);
        w.ay = 0.98f;       // 机に置く
        w.az = 0.17f;
        step(300);
        CHECK(!w.homing);   // 置いた直後はまだ動かない
        step(400);
        CHECK(w.homing);
        step(2000);
        CHECK(!w.homing && fabsf(w.neck - 140) < 1);

        tap(160, 220);      // 動いている間に操作を始めても、警告も、金庫の回し方の数え間違いも起きない
        step(1000);
        twist(-90);
        tap(40, 24);
        step(700);
        CHECK(w.homing);
        tap(160, 220);
        CHECK(game::scene() == Scene::Operate && w.homing);
        w.turn = 45;
        step(1500);
        w.turn = 0;
        step(1500);
        CHECK(!w.homing && fabsf(w.neck - 140) < 1);
        rotate(90);
        rotate(-270);
        rotate(180);
        CHECK(game::hasClue(0) && game::scene() == Scene::Clue);
        step(5000);
        w.neck = 165;       // 手がかりの画面の「戻る」でも戻す
        tap(40, 24);
        CHECK(atStudy());
        step(2500);
        CHECK(fabsf(w.neck - 140) < 1);

        w.neck = 143;       // わずかなずれでは動かさない
        tap(160, 220);
        step(500);
        tap(40, 24);
        step(1500);
        CHECK(!w.homing && w.neck == 143);
        w.neck = NAN;       // モーターが応えなくても遊べる
        tap(160, 220);
        step(500);
        tap(40, 24);
        step(1500);
        CHECK(!w.homing && atStudy());
        CHECK(w.ruleViolations == 0);
    });
    // ダイヤルまで早送りして、正しい数を合わせる
    auto openDials = [] {
        toIntercom();
        toStudy();
        openWindows();
        setDials(nullptr);
        setDials(config::kAnswer);
        tap(160, 214);
    };
    static auto open = openDials;
    run("戦い: 「こうげき」だけなら3回で倒せる。続けて触れても2回分にはならない", [] {
        open();
        toBattle(false);
        step(4000);
        message();
        for (int i = 0; i < 2; ++i) {
            step(500);
            tap(160, 157);
            tap(160, 157);
            step(3000);
            message();
            message();
            CHECK(game::scene() == Scene::Battle);
        }
        choose(0);
        step(4000);
        tap(200, 200);
        CHECK(game::scene() == Scene::Ending);
        CHECK(!w.micOn && w.ruleViolations == 0);
    });
    run("続きから: 手に入れたものが残る。はじめからを選んでも、書斎に入るまでは前の記録が残る", [] {
        toIntercom();
        CHECK(w.saved.empty());  // 書斎に入るまでは保存しない
        toStudy();
        CHECK(!w.saved.empty());
        auto fast = [] {
            w.touching = true;
            w.x = 310;
            w.y = 10;
            step(3200);
            w.touching = false;
            step(8200);
        };
        for (int i = 0; i < 40 && !game::hasClue(1); ++i) fast();  // 2つ目の絵まで
        CHECK(game::hasClue(0) && game::hasClue(1) && !game::hasClue(2));
        powerCycle();
        CHECK(!game::hasClue(0));
        continueGame();
        CHECK(atStudy());
        CHECK(game::hasClue(0) && game::hasClue(1) && !game::hasClue(2) && !game::hasChart());
        CHECK(game::cameraWorks() && game::micWorks());
        int saves = w.saves;
        step(5000);
        tap(40, 24);
        step(3000);
        CHECK(w.saves == saves);  // 変わらなければ書き込まない
        powerCycle();
        tap(234, 216);  // はじめから
        CHECK(game::scene() == Scene::Office);
        CHECK(!game::hasClue(0));
        powerCycle();
        continueGame();
        CHECK(game::hasClue(0) && game::hasClue(1));
        w.saved[0] = 99;  // 違う版の記録は使わない
        powerCycle();
        tap(86, 216);
        CHECK(game::scene() == Scene::Office);
    });
    run("続きから: 対応表があれば、認証は起動画面だけ。カメラが使えなかったときも同じ", [] {
        for (bool chart : {true, false}) {
            w = sim::World{};
            w.lensCovered = !chart;
            game::begin(&canvas);
            toIntercom();
            toStudy();
            tap(160, 220);
            authenticate();
            CHECK(game::scene() == Scene::Operate);
            if (chart) {
                ++w.remote;
                step(6000);
                CHECK(game::hasChart());
            }
            powerCycle();
            continueGame();
            step(200);
            tap(160, 220);
            boot();
            step(100);
            CHECK(game::scene() == Scene::Operate);
            CHECK(w.ruleViolations == 0);
        }
    });
    run("続きから: 暗い部屋で電源を入れても、明るさの基準は前の値を使う", [] {
        toIntercom();
        toStudy();
        sim::World dark;
        dark.saved = w.saved;
        dark.now = w.now;
        dark.lux = 3;
        w = dark;
        game::begin(&canvas);
        step(700);
        continueGame();
        w.lux = 380;
        tap(160, 220);
        authenticate();
        step(1500);
        CHECK(eyesOpen());
        w.lux = 40;
        step(1500);
        CHECK(!eyesOpen());
    });
    run("続きから: ダイヤルの後は、写真・戦い・結びから。「完」まで行くと記録は消える", [] {
        open();
        CHECK(game::scene() == Scene::Photo);
        powerCycle();
        continueGame();
        toBattle(false);
        step(5000);
        powerCycle();
        continueGame();
        CHECK(game::scene() == Scene::Battle);
        battle(false);
        CHECK(game::scene() == Scene::Ending);
        powerCycle();
        continueGame();
        CHECK(game::scene() == Scene::Ending);
        readAll(Scene::Ending);
        CHECK(game::scene() == Scene::Finale);
        CHECK(w.saved.empty());
        step(15500);                 // 触れなくても、案内に進む
        CHECK(game::scene() == Scene::Afterword && w.saved.empty() && (w.extra & 1));
        powerCycle();
        tap(86, 216);
        CHECK(game::scene() == Scene::Office);
        CHECK(w.ruleViolations == 0);
    });
    run("解説は、初めて選んだときだけ出る。続きから遊んでも、もう出ない", [] {
        toIntercom();
        toStudy();
        auto visit = [](bool first) {
            for (auto& r : kRooms) {
                if (game::scene() != Scene::Study) tap(40, 24);
                if (r.scene != Scene::Study) {
                    tapSpot(Scene::Study, r.scene);
                    CHECK(game::scene() == r.scene && game::introducing() == first);
                    if (first) tap(200, 220);  // ボタンの位置に触れても、解説が閉じるだけ
                    CHECK(game::scene() == r.scene && !game::introducing());
                }
                for (auto& s : r.spots) {
                    if (!s.label || s.to == Scene::Desk || s.to == Scene::Shelf) continue;
                    tapSpot(r.scene, s.to);
                    CHECK(game::scene() == (s.to == Scene::Toy && !first ? Scene::Maze : s.to));
                    CHECK(game::introducing() == first);
                    step(200);
                    if (s.to == Scene::Drawer && !first) shot("34_drawer_again");
                    tap(40, 24);  // 解説の途中でも戻れる
                    CHECK(game::scene() == r.scene && !game::introducing());
                }
            }
        };
        visit(true);
        visit(false);
        powerCycle();
        continueGame();
        visit(false);
        CHECK(w.ruleViolations == 0);
    });
    run("書斎の3画面: 品を調べて戻ると、元の画面に帰る", [] {
        toIntercom();
        toStudy();
        CHECK(game::scene() == Scene::Study);
        for (auto& r : kRooms) {
            enterRoom(r.scene);
            step(100);
            shot((std::string("20_room_") + std::to_string(int(&r - kRooms))).c_str());
            for (auto& s : r.spots) {
                if (!s.label || s.to == Scene::Desk || s.to == Scene::Shelf) continue;
                enterRoom(r.scene);
                tapSpot(r.scene, s.to);
                CHECK(game::scene() == s.to);
                step(600);
                tap(40, 24);
                CHECK(game::scene() == r.scene);
            }
        }
        // 本棚から操作の画面に入り、戻ると本棚に帰る
        enterRoom(Scene::Shelf);
        tap(160, 220);
        authenticate();
        CHECK(game::scene() == Scene::Operate);
        step(500);
        ++w.remote;
        step(6000);
        CHECK(game::scene() == Scene::Chart);
        tap(40, 24);
        CHECK(game::scene() == Scene::Shelf);
        step(100);
        shot("20_room_2_spent");
        enterRoom(Scene::Desk);
        step(100);
        shot("20_room_1_spent");
        tap(240, 160);  // 役目を終えた3Dメガネ
        CHECK(game::scene() == Scene::Desk);
        powerCycle();
        continueGame();
        CHECK(game::scene() == Scene::Study);  // 続きからは、部屋全体から
        CHECK(w.ruleViolations == 0);
    });
    run("ヒント1: センサーの説明書。実際の値で動く。閉じるとカメラもマイクもLEDも止まる", [] {
        toIntercom();
        toStudy();
        enterRoom(Scene::Desk);
        openHints();
        step(100);
        shot("21_hint1_list");
        auto name = [](int i) { return "22_hint1_" + std::to_string(i); };
        tap(80, 63);
        CHECK(game::scene() == Scene::Hint);
        for (int i = 0; i <= 40; ++i) {  // 枠の中をなぞる
            w.touching = true;
            w.x = 150 + i * 3;
            w.y = 100 + int(30 * sinf(i / 5.0f));
            step(20);
        }
        shot(name(0).c_str());
        w.touching = false;
        step(100);
        using ui::Part;
        for (int i = 1; i < int(std::size(ui::kSensors)); ++i) {
            const Part part = Part(i);
            tap(280, 24);  // 次へ
            step(300);
            CHECK(w.nearOn == (part == Part::Near) && w.nfcOn == (part == Part::Nfc));
            CHECK(w.cameraOn == (part == Part::Camera) && w.micOn == (part == Part::Mic));
            CHECK(w.wifiOn == (part == Part::Wifi));
            if (part == Part::Head) w.head = 2;
            if (part == Part::Near) w.near = 420;
            if (part == Part::Mic) {
                step(800);
                w.sound = 2400;
                step(100);
                w.sound = 60;
            }
            if (part == Part::Camera) {
                w.show = 6;
                w.waving = true;
            }
            if (part == Part::Tilt) {
                w.ax = 0.6f;
                w.ay = 0.7f;
            }
            if (part == Part::Turn) {
                step(1500);
                rotate(90);
            }
            if (part == Part::Magnet) {
                for (int k = 0; k <= 45; ++k) {  // 体ごと回すと、磁気の向きが回る
                    w.mag[0] = -176 + 30 * sinf(k * 0.12f);
                    w.mag[2] = 32 + 30 * (cosf(k * 0.12f) - 1);
                    step(20);
                }
            }
            if (part == Part::Remote) ++w.remote;
            if (part == Part::Nfc) {
                shot("22_hint1_nfc_none");
                int before = w.tones;
                w.card = 3;
                step(400);
                CHECK(w.tones == before + 1);  // 見つけたときに1回だけ鳴る
            }
            if (part == Part::Led) {
                tap(150, 120);
                CHECK(w.led);
            }
            if (part == Part::Speaker) {
                int before = w.tones;
                w.touching = true;
                w.x = 200;
                w.y = 130;
                step(200);
                CHECK(w.tones == before + 1);
            }
            if (part == Part::Wifi) {
                shot("22_hint1_wifi_wait");
                int before = w.tones;
                w.link = 1;
                step(200);
                CHECK(w.tones == before + 1);
                shot("22_hint1_wifi_joined");
                w.link = 2;
            }
            step(300);
            shot(name(i).c_str());
            w.link = 0;
            w.touching = false;
            step(40);
            w.head = 0;
            w.near = 6;
            w.show = w.card = 0;
            w.waving = false;
            upright();
        }
        tap(280, 24);      // 最後の次は最初
        CHECK(!w.led && !w.wifiOn);
        tap(40, 24);
        CHECK(game::scene() == Scene::Hint);
        auto open = openSensor;
        open(Part::Mic);
        step(500);
        CHECK(w.micOn);
        tap(40, 24);
        CHECK(game::scene() == Scene::Hint && !w.micOn);
        open(Part::Camera);
        step(500);
        CHECK(w.cameraOn);
        tap(40, 24);
        CHECK(!w.cameraOn);
        open(Part::Nfc);
        step(500);
        CHECK(w.nfcOn);
        tap(40, 24);
        CHECK(!w.nfcOn);
        drag(220, 90);  // 動かしただけでは開かない
        shot("21_hint1_scrolled");
        drag(90, 220, 0);   // 勢いよく離すと、しばらく流れる
        for (int i = 0; i < 4; ++i) drag(220, 70);
        shot("21_hint1_end");
        CHECK(!w.wifiOn && !w.nfcOn && !w.cameraOn && !w.micOn);
        open(Part::Wifi);
        CHECK(w.wifiOn);
        step(60000);  // つなぐのに手間取っても、切れない
        CHECK(w.wifiOn);
        tap(40, 24);  // 戻ると、電波を止める
        CHECK(!w.wifiOn && game::scene() == Scene::Hint);
        w.wifiBroken = true;
        open(Part::Wifi);
        shot("22_hint1_wifi_none");
        CHECK(!w.wifiOn);
        tap(40, 24);
        closeHints();
        CHECK(game::scene() == Scene::Desk);  // 元の画面に帰る
        CHECK(!game::hasChart());             // 説明書でリモコンや赤と青を試しても、謎は解けない
        CHECK(w.ruleViolations == 0);
    });
    run("ヒント1: カメラもマイクも使えないとき", [] {
        w.cameraBroken = true;
        toIntercom();
        toStudy();
        openHints();
        openSensor(ui::Part::Camera);
        step(300);
        shot("22_hint1_nocamera");
        tap(40, 24);
        closeHints();
        CHECK(atStudy() && w.ruleViolations == 0);
    });
    run("ヒント2: ガイドは初めはオフで、何も出ない。オンにすると、感じ取ったことを印で返す", [] {
        // 画面の下と左右に、この色の点がいくつあるか
        auto dots = [](int r, int gr, int b) {
            int n = 0;
            for (int y = 60; y < 240; ++y) {
                for (int x = 0; x < 320; ++x) {
                    auto c = canvas.readPixelRGB(x, y);
                    n += abs(c.R8() - r) < 10 && abs(c.G8() - gr) < 10 && abs(c.B8() - b) < 10;
                }
            }
            return n;
        };
        auto green = [dots] { return dots(74, 208, 130); };
        auto gray = [dots] { return dots(70, 74, 80); };
        auto gold = [dots] { return dots(214, 170, 92); };
        auto blank = [=] { return green() + gray() + gold() == 0; };
        auto toggle = [] {
            openHints();
            tap(196, 24);
            step(100);
            tap(260, 76);
            step(100);
        };
        toIntercom();
        toStudy();
        CHECK(!game::guiding());
        tap(160, 220);
        authenticate();
        step(500);
        w.sound = 1500;
        step(60);
        w.sound = 60;
        step(600);
        CHECK(blank());         // オフのときは、拍手しても何も出ない
        trace({{100, 60}, {220, 180}}, 400, false);
        CHECK(blank());         // 軌跡も見えない
        w.touching = false;
        step(600);
        tap(40, 24);
        openHints();
        tap(196, 24);
        step(100);
        shot("23_hint2_off");
        tap(260, 76);
        step(100);
        shot("23_hint2_on");
        CHECK(game::guiding());
        powerCycle();           // ヒントの画面で電源を切っても残る
        CHECK(!game::guiding());
        continueGame();
        CHECK(game::guiding());

        // 書斎から。何もしなければ何も出ない。軌跡は金色
        tap(160, 220);
        boot();
        white();
        step(600);
        CHECK(blank());
        trace({{100, 60}, {220, 180}, {90, 170}}, 400, false);
        CHECK(gold() > 300);
        shot("24_guide_star");
        w.touching = false;
        step(700);
        CHECK(blank());         // 星でなければ消える
        w.lux = 3;              // 暗くすると丸が3つ
        step(1500);
        CHECK(gray() > 600 && green() == 0);
        shot("24_guide_dark");
        knock(2);
        CHECK(gray() > 200 && green() > 400);
        shot("24_guide_knock");
        w.lux = 380;
        step(1200);
        tap(40, 24);

        // 黒い手帳。1つめと3つめだけ合わせる → 全部合わせる
        item(2, Scene::Note);
        tap(160, 220);
        step(4000);
        CHECK(blank());
        play(3600, onBeat(100, {0, 1200, 1700}));
        CHECK(game::scene() == Scene::Operate && green() > 100 && gray() > 100);
        shot("24_guide_clap");
        step(6000);
        CHECK(blank());         // 叩くのをやめると消える
        bool full = false;
        for (int i = 0; i < 40 && game::scene() == Scene::Operate; ++i) {
            play(240, onBeat(100, {0, 900, 1200}));
        }
        // play は区切ると光の始まりを見失うので、続けて叩く
        play(9000, [&](int t) {
            if (green() > 1200 && gray() == 0) {
                if (!full) shot("24_guide_clap_all");
                full = true;
            }
            return onBeat(100)(t);
        });
        CHECK(game::hasClue(3));
        CHECK(full);            // 解ける前に、すべて緑になったところが見える
        step(6000);
        tap(160, 120);

        // カセット。横にすると丸が10個。1秒ごとに緑になり、動かすとやり直し
        item(0, Scene::Tape);
        tap(160, 220);
        step(500);
        pose(0.98f, 0.05f, 0.1f);
        step(5300);
        CHECK(green() > 400 && gray() > 400);
        shot("24_guide_sleep");
        pose(0.8f, 0.05f, 0.6f);
        step(200);
        CHECK(green() == 0 && gray() > 800);
        upright();
        step(200);
        CHECK(blank());
        tap(40, 24);
        tap(40, 24);

        // タロット。逆さにするとベージュの丸が現れ、ライトが近づくと広がる
        item(3, Scene::Tarot);
        tap(160, 220);
        step(500);
        auto lit = [] {
            int n = 0;
            for (int x = 0; x < 320; ++x) n += canvas.readPixel(x, 120) != TFT_BLACK;
            return n;
        };
        CHECK(lit() == 0);
        pose(0.05f, -0.97f, 0.1f);
        step(1500);
        int small = lit();
        CHECK(small > 60 && small < 130);
        shot("24_guide_tarot");
        w.lux = 900;
        step(400);
        CHECK(lit() > small + 60);
        shot("24_guide_tarot_light");
        w.lux = 380;
        upright();
        step(400);
        CHECK(lit() == 0);
        tap(40, 24);
        tap(40, 24);

        // 3Dメガネ。赤だけ写すと、赤の輪だけが満ちる
        item(6, Scene::Glasses);
        tap(160, 220);
        step(1500);
        shot("24_guide_glasses");
        CHECK(dots(230, 50, 45) == 0);
        w.show = 2;
        step(1000);
        CHECK(dots(230, 50, 45) > 500 && dots(50, 110, 240) == 0);
        shot("24_guide_glasses_red");
        w.show = 0;
        step(200);
        tap(40, 24);
        tap(40, 24);

        item(7, Scene::Book);
        tap(160, 220);
        step(600);
        shot("24_guide_remote");
        tap(40, 24);
        tap(40, 24);

        // 古い金庫。90度回すごとに緑の点が1つ増える。順番が合っているかどうかは、印からはわからない
        item(5, Scene::Safe);
        tap(160, 220);
        step(1500);
        CHECK(blank());
        rotate(40);
        CHECK(blank());         // 90度に届くまでは増えない
        rotate(50);
        int one = green();
        CHECK(one > 100 && gray() == 0);
        shot("24_guide_turn_1");
        rotate(-180);
        CHECK(green() == one * 3);
        shot("24_guide_turn_3");
        rotate(90);             // 間違えても減らない
        CHECK(green() == one * 4 && gray() + gold() == 0);
        for (int i = 0; i < 6; ++i) rotate(i % 2 ? 90 : -90);
        CHECK(green() == one * 8);
        shot("24_guide_turn_8");
        rotate(-270);
        rotate(180);
        CHECK(game::hasClue(0));
        step(6000);
        tap(160, 120);

        // 品を調べてから操作したら、ほかの品の印は出ない
        item(3, Scene::Tarot);
        tap(160, 220);
        step(500);
        trace({{100, 60}, {220, 180}}, 400, false);
        CHECK(blank());
        w.touching = false;
        step(700);
        pose(0.98f, 0.05f, 0.1f);
        step(2000);
        CHECK(blank());
        upright();
        step(300);
        tap(40, 24);
        tap(40, 24);
        toggle();
        CHECK(!game::guiding());
        CHECK(w.ruleViolations == 0);
    });
    run("紗世の部屋: 右上のボタンから訪ねる。調べた品のことだけ尋ねられ、答えは順に変わる", [] {
        auto menu = [](const char* name) {
            tap(256, 24);
            CHECK(game::choosingPlace());
            step(100);
            shot(name);
        };
        toIntercom();
        toStudy();
        menu("27_places_study");
        tap(40, 120);  // 外に触れると閉じる。下の品は開かない
        CHECK(!game::choosingPlace() && game::scene() == Scene::Study);
        menu("27_places_study");
        tap(232, 72);  // いまいる所
        CHECK(!game::choosingPlace() && game::scene() == Scene::Study);
        enterRoom(Scene::Desk);
        choosePlace(0);  // 机の上からは、部屋全体に帰る
        CHECK(game::scene() == Scene::Study);
        enterRoom(Scene::Shelf);
        auto kept = w.saved;
        choosePlace(1);
        CHECK(game::scene() == Scene::Sayo && !game::asking());
        step(4000);
        shot("28_sayo_greet_0");
        tap(160, 200);
        CHECK(game::asking());
        step(400);
        shot("28_sayo_ask_memo");
        for (auto [x, y] : {std::pair{236, 180}, {84, 217}, {236, 217}}) tap(x, y);  // まだ調べていない品は出ない
        CHECK(game::asking());
        auto ask = [](int x, int y, const char* name) {
            step(400);
            tap(x, y);
            CHECK(!game::asking());
            step(5000);
            shot(name);
            tap(160, 200);
            CHECK(game::asking());
            tap(x, y);  // 二度押しでは選ばない
            CHECK(game::asking());
        };
        ask(84, 180, "28_sayo_memo_0");
        ask(84, 180, "28_sayo_memo_1");
        step(400);
        tap(84, 180);  // 話の途中で書斎に帰れる。元の画面に帰り、進み具合は変わらない
        tap(40, 24);
        CHECK(game::scene() == Scene::Shelf && w.saved == kept);
        for (Scene s : {Scene::Note, Scene::Tarot, Scene::Book}) {
            enterRoom(roomOf(s));
            tapSpot(game::scene(), s);
            readIntro();
            tap(40, 24);
        }
        choosePlace(1);
        step(4000);
        shot("28_sayo_greet_1");
        menu("27_places_sayo");  // 話の途中でも選べる
        tap(232, 172);
        CHECK(game::scene() == Scene::Settings);
        tap(40, 24);
        CHECK(game::scene() == Scene::Sayo && game::asking());  // 設定から戻ったら、続きから
        step(400);
        shot("28_sayo_ask_all");
        ask(236, 180, "28_sayo_note_0");
        ask(84, 217, "28_sayo_tarot_0");
        ask(84, 217, "28_sayo_tarot_1");
        ask(236, 217, "28_sayo_book_0");
        choosePlace(0);
        CHECK(game::scene() == Scene::Study);
        // 絵を手に入れると、迎える言葉が変わる
        auto skipOne = [] {  // 進行役の早送り
            w.touching = true;
            w.x = 300;
            w.y = 20;
            step(3200);
            w.touching = false;
            step(100);
        };
        skipOne();
        CHECK(game::scene() == Scene::Clue);
        skipOne();
        CHECK(atStudy() && !game::choosingPlace());
        choosePlace(1);
        step(4000);
        shot("28_sayo_greet_2");
        skipOne();
        CHECK(atStudy());
        for (int i = 0; i < 4; ++i) {
            skipOne();
            skipOne();
        }
        choosePlace(1);
        step(4000);
        shot("28_sayo_greet_3");
        tap(40, 24);
        CHECK(atStudy());
    });
    run("ヒント3: 解答動画のQRコード。歯車を押し続けると、進行役の早送りになる", [] {
        toIntercom();
        toStudy();
        openHints();
        tap(272, 24);
        step(100);
        CHECK(game::scene() == Scene::Hint);
        shot("25_hint3");
        CHECK(canvas.readPixel(14, 54) == TFT_WHITE);
        closeHints();
        CHECK(atStudy());
        w.touching = true;
        w.x = 300;
        w.y = 20;
        step(2800);
        CHECK(atStudy());   // 触れている間は開かない
        step(400);
        CHECK(game::scene() == Scene::Clue);
        w.touching = false;
    });
    run("起動時の動画: 終わると次の画面へ進む。触れると飛ばせる", [] {
        auto ink = [] {  // 黒い点の数
            int n = 0;
            for (int y = 0; y < 240; ++y)
                for (int x = 0; x < 320; ++x) n += canvas.readPixel(x, y) == 0;
            return n;
        };
        size_t size = 0;
        const uint8_t* data = hal::openingVideo(size);
        CHECK(size > 4);
        size_t at = 4;  // コマの長さをたどると、ちょうど終わりに着く
        for (int i = data[0] | data[1] << 8; i > 0 && at + 4 <= size; --i) {
            at += 4 + (data[at] | data[at + 1] << 8 | data[at + 2] << 16 | data[at + 3] << 24);
        }
        CHECK(at == size);
        auto tinted = [] {  // 白黒でない点の数
            int n = 0;
            for (int y = 0; y < 240; ++y)
                for (int x = 0; x < 320; ++x) {
                    int c = canvas.readPixel(x, y);
                    n += abs((c >> 11) - (c & 31)) > 1 || abs((c >> 11) - (c >> 6 & 31)) > 1;
                }
            return n;
        };
        auto outside = [] {  // 真ん中のマスからはみ出した点の数
            int n = 0;
            for (int y = 0; y < 240; ++y)
                for (int x = 0; x < 320; ++x) {
                    if (x < 107 || x >= 213 || y < 80 || y >= 160) n += canvas.readPixel(x, y) != 0xFFFF;
                }
            return n;
        };
        const int spoken = w.language;
        for (int first : {-1, spoken}) {  // 言語を選ぶ前と後
            w.language = first;
            const Scene next = first < 0 ? Scene::Language : Scene::Title;
            game::begin(&canvas);
            game::playOpening();
            const uint32_t from = w.now;
            const int chimes = w.chimes;
            CHECK(game::scene() == Scene::Opening);
            step(20);
            CHECK(canvas.readPixel(2, 2) == 0xFFFF && canvas.readPixel(317, 237) == 0xFFFF);
            int last = ink();
            for (int i = 0; i < 3; ++i) {  // 描き足されていく
                step(900);
                CHECK(ink() > last && !outside());
                last = ink();
                shot(("00_opening" + std::to_string(i + 1)).c_str());
            }
            step(2200);  // 描き終えてから2秒は、そのまま
            shot("00_opening4");
            CHECK(w.chimes == chimes + 1 && w.chimeAt - from > 2400 && w.chimeAt - from < 2900);
            CHECK(game::scene() == Scene::Opening && ink() >= last && !tinted() && !outside());
            step(800);
            CHECK(game::scene() == next);
            game::begin(&canvas);
            game::playOpening();
            step(500);
            tap(160, 120);
            CHECK(w.chimes == chimes + 1);  // 途中で飛ばしたら鳴らさない
            CHECK(game::scene() == next);  // 触れた指で、次の画面のボタンまで押さない
        }
        // 1コマに時間がかかっても、終わりの絵は同じになる
        game::begin(&canvas);
        game::playOpening();
        step(4900);
        const int whole = ink();
        game::begin(&canvas);
        game::playOpening();
        step(20);
        sim::advance(4800);
        hal::update();
        game::tick();
        CHECK(ink() == whole);
    });
    run("言語: 初めは選ぶ画面が出る。選んだ言語は残る。続きがあっても、タイトルから変えられる", [] {
        w.language = -1;
        game::begin(&canvas);
        step(500);
        shot("00_language");
        CHECK(game::scene() == Scene::Language);
        tap(160, 70);  // ボタンの外では決まらない
        CHECK(game::scene() == Scene::Language && w.language == -1);
        tap(160, 137);
        CHECK(game::scene() == Scene::Title && w.language == int(Lang::En) && english());
        const std::string dir = std::exchange(shotDir, "");  // ほかの画面を、もう一方の言語で上書きしない
        game::begin(&canvas);  // 入れ直しても聞かない
        CHECK(game::scene() == Scene::Title && english());
        toIntercom();
        toStudy();
        auto kept = w.saved;
        game::begin(&canvas);
        step(200);
        tap(292, 24);  // タイトルの歯車
        CHECK(game::scene() == Scene::Settings);
        step(100);
        shotDir = dir;
        shot("26_settings_title");
        shotDir.clear();
        tap(80, 211);   // ヒントとメニューに戻るボタンは、書斎に入るまで出ない
        CHECK(game::scene() == Scene::Settings);
        tap(226, 211);
        CHECK(game::scene() == Scene::Settings);
        tap(64, 68);
        CHECK(game::scene() == Scene::Settings && w.language == int(Lang::Ja) && !english());
        CHECK(w.saved == kept);
        tap(40, 24);
        CHECK(game::scene() == Scene::Title);
        continueGame();
        CHECK(atStudy());
        // 遊んでいる途中でも変えられる。元の画面に帰り、手に入れたものも残る
        enterRoom(Scene::Shelf);
        kept = w.saved;
        choosePlace(2);
        step(100);
        shotDir = dir;
        shot("26_settings");
        shotDir.clear();
        tap(256, 68);
        CHECK(korean() && w.language == int(Lang::Ko));
        tap(112, 112);
        CHECK(lang == Lang::Zh && w.language == int(Lang::Zh));
        tap(208, 112);
        CHECK(lang == Lang::Tw && w.language == int(Lang::Tw));
        tap(160, 68);
        CHECK(english() && w.language == int(Lang::En));
        tap(40, 24);
        CHECK(game::scene() == Scene::Shelf && w.saved == kept);
        // メニューに戻っても、続きから遊べる
        choosePlace(2);
        canvas.setFont(kFontUiS);
        for (Lang l : {Lang::Ja, Lang::En, Lang::Zh, Lang::Tw, Lang::Ko}) {
            lang = l;
            hasGlyphs(ui::kToTitle, kFontUiS);
            CHECK(canvas.textWidth(ui::kToTitle) <= 136);
        }
        lang = Lang::En;
        tap(226, 211);
        CHECK(game::scene() == Scene::Title && w.saved == kept && !w.led && !w.cameraOn && !w.micOn);
        continueGame();
        CHECK(atStudy() && w.saved == kept);
        shotDir = dir;
    });
    run("設定: 全体の音量を変えられる。電源を切っても残る", [] {
        const int top = int(std::size(config::kVolumes)) - 1;
        CHECK(w.volume == config::kVolumes[config::kVolumeDefault] && w.level == -1);
        canvas.setFont(kFontUiS);
        hasGlyphs(ui::kVolume, kFontUiS);
        CHECK(canvas.textWidth(ui::kVolume) <= 84);
        step(200);
        tap(292, 24);
        CHECK(game::scene() == Scene::Settings);
        for (int i = 0; i < 8; ++i) tap(278, 161);  // 大きく。端で止まる
        CHECK(w.volume == config::kVolumes[top]);
        for (int i = top; i > 0; --i) {
            CHECK(w.volume == config::kVolumes[i]);
            tap(138, 161);
        }
        tap(138, 161);
        CHECK(w.volume == 0);
        step(100);
        shot("26_settings_mute");
        tap(278, 161);
        tap(278, 161);
        CHECK(w.volume == config::kVolumes[2] && w.level == 2);
        w = sim::World{};  // 電源を入れ直す
        w.level = 2;
        game::begin(&canvas);
        CHECK(w.volume == config::kVolumes[2]);
    });
    run("別の物語: 本編を終えるまでは選べない。文は、どれも画面に収まり、書体に字がある", [] {
        step(200);
        tap(60, 24);
        CHECK(game::scene() == Scene::Office);
        auto pages = [](const Page* p, int n) {
            for (int i = 0; i < n; ++i) {
                checkFits(p[i].text);
                hasGlyphs(p[i].who, kFontS);
            }
        };
        for (const extra::Tale& t : extra::kTales) {
            pages(t.opening, t.openings);
            pages(t.ending, t.endings);
            hasGlyphs(t.title, kFontUiS);
            canvas.setFont(kFontS);
            std::string title = static_cast<const char*>(t.title);
            if (!spaced() && canvas.textWidth(title.c_str()) > 196) std::replace(title.begin(), title.end(), ' ', '\n');
            fits(title.c_str(), 196, 2);
            for (int i = 0; i < t.count; ++i) {
                pages(t.trials[i].before, t.trials[i].befores);
                pages(t.trials[i].after, t.trials[i].afters);
                for (const Tr& h : t.trials[i].hints) checkFits(h);
                canvas.setFont(kFontUiS);
                CHECK(canvas.textWidth(t.trials[i].name) <= 212);
            }
        }
        pages(extra::post::kWonder, 1);
        pages(extra::lights::kOpeningAgain, 4);
        pages(extra::lights::kNoted, 3);
        pages(extra::lights::kUnnoted, 3);
        pages(extra::loudness::kLast, 2);
        {
            using namespace extra;
            for (const auto& l : lights::kForm) {
                canvas.setFont(kFontS);
                hasGlyphs(l.label, kFontS);
                CHECK(canvas.textWidth(l.label) <= 142);
                canvas.setFont(kFontM);
                hasGlyphs(l.value, kFontM);
                CHECK(canvas.textWidth(l.value) <= 92);
            }
            canvas.setFont(kFontUiS);
            for (const Tr* m : {&lights::kOnDesk, &lights::kNeeded, &lights::kStillSeen, &lights::kItIsHand, &lights::kSoBeIt, &doorway::kTooDark,
                                &doorway::kLoose, &doorway::kPushed, &doorway::kMoved, &doorway::kWatched, &loudness::kRecording}) {
                hasGlyphs(*m, kFontUiS);
                CHECK(canvas.textWidth(*m) <= 300);
            }
            canvas.setFont(kFontS);
            for (int i = 4; i < kTaleCount; ++i) fits(kTales[i].title, 218, 1);
            canvas.setFont(kFontM);
            for (const Tr& m : lights::kMotions) {
                hasGlyphs(m, kFontM);
                fits(m, 270, 2);
            }
            for (const Tr* m : {&lights::kObjection, &lights::kIObject, &lights::kRecord, &lights::kNoRecord, &doorway::kRattle, &doorway::kKeepStill}) hasGlyphs(*m, kFontM);
            CHECK(canvas.textWidth(lights::kObjection) <= 200);
            hasGlyphs(village::kNameTag, kFontS);
        }
        {
            canvas.setFont(kFontUiS);
            int lines = 0;
            for (const Tr& s : story::kAfterword) {
                hasGlyphs(s, kFontUiS);
                fits(s, 296, 3);
                int n = 1;
                for (const char* c = s; *c; ++c) n += *c == '\n';
                lines += spaced() ? game::wrappedLines(s, 296) : n;
            }
            CHECK(lines <= 7);       // ボタンに重ならない
            hasGlyphs(story::kToMenu, kFontUiS);
            CHECK(canvas.textWidth(story::kToMenu) <= 212);
        }
        {
            using namespace extra::station;
            canvas.setFont(kFontUiS);
            for (const Tr* m : {&kDark, &kWatch, &kListening, &kAgain, &kWrongWay, &kOneByOne}) {
                hasGlyphs(*m, kFontUiS);
                CHECK(canvas.textWidth(*m) <= 210);
            }
            CHECK(canvas.textWidth(kOneByOne) <= 172);
            hasGlyphs(kBeep, kFontM);
        }
        canvas.setFont(kFontUiS);
        CHECK(canvas.textWidth(extra::kMenu) <= 96);
        CHECK(canvas.textWidth(extra::kMenuHelp) <= 176);
        CHECK(canvas.textWidth(extra::kByTouch) <= 172);
        CHECK(canvas.textWidth(extra::post::kNod) <= 132);
        CHECK(std::size(extra::kTouchHelp) == size_t(extra::Play::Absent) + 1);
        for (const Tr& h : extra::kTouchHelp) {
            hasGlyphs(h, kFontUiS);
            CHECK(canvas.textWidth(h) <= 300);
        }
        canvas.setFont(kFontM);
        for (const Tr& h : extra::post::kReport) CHECK(canvas.textWidth(h) <= 312);
        for (const Tr& h : extra::post::kHidden) CHECK(canvas.textWidth(h) <= 260);
    });
    run("別の物語（Claude 版）: センサーで最後まで", [] { playTale(0, false, {2, 0, 3, 1}); });
    run("別の物語（Claude 版）: 画面の操作だけで最後まで", [] { playTale(0, true); });
    run("別の物語（ChatGPT 版）: センサーで最後まで", [] { playTale(1, false); });
    run("別の物語（ChatGPT 版）: 画面の操作だけで最後まで", [] { playTale(1, true); });
    run("別の物語（Gemini 版）: センサーで最後まで", [] { playTale(2, false); });
    run("別の物語（Gemini 版）: 画面の操作だけで最後まで", [] { playTale(2, true); });
    run("別の物語（Muse 版）: センサーで最後まで", [] { playTale(3, false); });
    run("別の物語（Muse 版）: 画面の操作だけで最後まで", [] { playTale(3, true); });
    const char* kDark[] = {"消灯係", "十二戸", "ノックのあとで", "音量だけ、覚えている"};
    for (int i = 0; i < 4; ++i) {
        run((std::string("別の物語「") + kDark[i] + "」: センサーで最後まで").c_str(), [i] { playTale(4 + i, false); });
        run((std::string("別の物語「") + kDark[i] + "」: 画面の操作だけで最後まで").c_str(), [i] { playTale(4 + i, true); });
    }
    run("別の物語「消灯係」: 記録した人には、次に判定機が気づく。1枚目と2枚目の記録は混ざらない", [] {
        w.extra = 1 | uint64_t(1) << 52 | uint64_t(1) << 56 | 31ull << 42;  // ノックのあとで、は途中まで
        openExtras();
        tap(284, 24);
        step(100);
        shot("x0_extras2_done");
        tap(160, 66);
        CHECK(game::scene() == Scene::Tale);
        step(4000); tap(200, 200); step(4000); tap(200, 200); step(4000);
        shot("x57_again");
        readTalk();
        CHECK(game::talePart() == kTrial && (w.extra & 31ull << 42) == 31ull << 42);
        tap(40, 24);
        CHECK(game::scene() == Scene::Extras);
        step(100);
        shot("x0_extras2_back");      // 2枚目に帰る
        tap(160, 66 + 2 * 49);
        step(400);
        tap(86, 216);                 // 続きから。5つとも解いてあるので、結びへ
        CHECK(game::talePart() == kTalk);
        readTalk();
        CHECK(game::talePart() == kCard);
        tap(284, 24);
        CHECK(w.ruleViolations == 0);
    });
    run("別の物語「消灯係」: 部屋の灯りの代わりに、絵の灯りを初めから押して消せる。その後の消灯室は暗い", [] {
        w.extra = 1 | uint64_t(15) << 32;
        openExtras();
        pickTale(4);
        step(400);
        tap(86, 216);
        readTalk();
        CHECK(game::talePart() == kTrial && game::taleTrial() == 4);
        step(1000);
        w.near = 900; w.lux = 300;  // 指は近接センサーにも写る
        slide(160, 161, 66, 1200, false);
        shot("x55_lamp");
        w.touching = false; step(1800);
        CHECK(!solvedNow());
        slide(160, 161, 66, 2300);
        CHECK(solvedNow() && !w.nearOn && w.ruleViolations == 0);
    });
    run("別の物語の影のある4本: カメラが使えないとき、暗い部屋では、画面での操作をすすめる", [] {
        struct { int tale, solved; const char* name; } kCases[] = {{4, 3, "x53_nocamera"}, {5, 1, "x62_nocamera"}, {6, 15, "x75_nocamera"}, {7, 15, "x85_nocamera"}, {4, 15, "x55_dark"}};
        for (auto& c : kCases) {
            w = sim::World{};
            w.cameraBroken = true;
            w.lux = c.solved == 15 && c.tale == 4 ? 4 : 400;
            w.extra = 1 | uint64_t(c.solved) << (32 + (c.tale - 4) * 5);
            game::begin(&canvas);
            openExtras();
            pickTale(c.tale);
            step(400);
            tap(86, 216);
            readTalk();
            step(3200);
            CHECK(game::talePart() == kTrial);
            shot(c.name);
            const int y = c.tale == 4 && c.solved == 15 ? 210 : 60;
            tap(160, y);
            step(300);
            CHECK(!w.cameraOn && w.ruleViolations == 0);
        }
    });
    run("別の物語（Muse 版）: 途中でやめても続きから。ほかの物語の記録は変わらない", [] {
        w.extra = 1 | 2 | 4 | 8;
        openExtras();
        step(100);
        shot("x0_extras_done");
        tap(160, 66 + 3 * 49);
        readTalk();
        CHECK(game::talePart() == kTrial);
        w.head = 5; step(2600); w.head = 0;
        CHECK(solvedNow());
        game::begin(&canvas);            // 電源を入れ直す
        step(200);
        tap(60, 24);
        tap(160, 66 + 3 * 49);
        CHECK(game::scene() == Scene::Extras);
        step(400);
        tap(86, 216);
        readTalk();
        CHECK(game::talePart() == kTrial && game::taleTrial() == 1);
        CHECK((w.extra & 15) == 15 && !(w.extra & 1u << 10));
        CHECK(w.ruleViolations == 0);
    });
    run("別の物語（Gemini 版）: カメラが使えなければ、画面での操作をすすめる", [] {
        w.cameraBroken = true;
        openExtras();
        tap(160, 66 + 2 * 49);
        readTalk();
        w.card = 1;
        step(2000);
        w.card = 0;
        step(1600);
        readTalk();
        step(3000);
        CHECK(game::taleTrial() == 1 && game::talePart() == kTrial);
        shot("x32_nocamera");
        tap(160, 60);
        step(700);
        tap(70, 184); step(700); tap(130, 184); step(700); tap(190, 184); step(1500);
        CHECK(solvedNow());
    });
    run("別の物語: 途中でやめても続きから。本編の記録は変わらない。体を回しても鉄の星に届く", [] {
        toIntercom();
        toStudy();
        auto kept = w.saved;
        CHECK(!kept.empty());
        openExtras();
        tap(160, 76);
        readTalk();
        tap(100, 91 + 3 * 40);
        readTalk();
        rotate(60);
        CHECK(!solvedNow());
        w.neck = 170;                // 首だけがずれた
        rotate(config::kStarDeg - 60);
        step(1500);
        CHECK(game::talePart() == kSolved || game::talePart() == kTalk);
        CHECK(!w.homing);
        step(1500);
        readTalk();
        step(1500);
        CHECK(fabsf(w.neck - 140) < 3);  // 置いた後で、正面に戻る
        CHECK(game::talePart() == kShelf);
        game::begin(&canvas);            // 電源を入れ直す
        step(200);
        tap(60, 24);
        tap(160, 76);
        CHECK(game::scene() == Scene::Extras);  // 続きからか、初めからかを聞く
        step(400);
        shot("x0_extras_continue");
        tap(86, 216);
        CHECK(game::scene() == Scene::Tale && game::talePart() == kShelf);
        tap(100, 91);                    // 仕掛けの途中で戻ると、棚に帰る
        readTalk();
        CHECK(w.micOn || game::talePart() == kTrial);
        step(1000);
        CHECK(w.micOn);
        tap(40, 24);
        CHECK(game::talePart() == kShelf && !w.micOn);
        tap(40, 24);
        CHECK(game::scene() == Scene::Extras);
        tap(40, 24);
        CHECK(game::scene() == Scene::Title && w.saved == kept);
        continueGame();
        CHECK(atStudy() && w.saved == kept);
        CHECK(w.ruleViolations == 0);
    });
    run("題名の画面: 傾けると奥行きが見え、雷が落ちる", [] {
        // 上から y 行目の、左の木の幹（暗いところ）の右端を探す
        auto trunk = [](int y) {
            for (int x = 60; x > 0; --x) if ((canvas.readPixel(x, y) >> 5 & 63) < 8) return x;
            return 0;
        };
        auto lamp = [] {  // 洋館の、左下の明るい窓の左端
            for (int x = 80; x < 140; ++x) if (canvas.readPixel(x, 103) >> 11 > 20) return x;
            return 0;
        };
        step(600);
        shot("60_title_rest");
        const int trunk0 = trunk(70), lamp0 = lamp();
        CHECK(trunk0 > 10 && lamp0 > 90);
        auto odd = [] {  // 暗い青緑の絵に、鮮やかな赤や紫が混ざっていないか
            int n = 0;
            for (int y = 0; y < 240; ++y) for (int x = 0; x < 320; ++x) {
                const int c = canvas.readPixel(x, y), r = c >> 11, gr = c >> 6 & 31;
                n += r > gr + 12;
            }
            return n;
        };
        CHECK(odd() == 0);
        w.ax = -0.3f, w.ay = 0.95f;
        step(500);
        shot("61_title_left");
        CHECK(odd() == 0);
        CHECK(trunk(70) >= trunk0 + 5 && abs(lamp() - lamp0) <= 1);  // 手前の木だけが動く
        w.ax = 0.3f;
        step(600);
        shot("62_title_right");
        CHECK(trunk(70) <= trunk0 - 5 && abs(lamp() - lamp0) <= 1);
        step(14000);                                   // 傾けたままにすると、そこが正面になる
        for (int i = 0; i < 100 && w.led; ++i) step(20);  // 光っている間は、色で探せない
        step(400);
        for (int i = 0; i < 100 && w.led; ++i) step(20);
        CHECK(abs(trunk(70) - trunk0) <= 2);
        // 雷。2度光り、少し遅れて鳴り、終わると LED も消える
        w.ax = 0, w.ay = 1;
        int wait = 0;
        while (!w.led && wait < 20000) step(20), wait += 20;
        CHECK(w.led);
        step(20);
        shot("63_title_lightning");
        CHECK(odd() == 0);
        CHECK(!music());
        w.stream.clear();
        int flashes = 1;
        uint32_t last = w.ledColor & 255;
        bool falling = false;
        for (int i = 0; i < 90; ++i) {
            step(20);
            const uint32_t v = w.ledColor & 255;
            if (v < last) falling = true;
            else if (v > last && falling) ++flashes, falling = false;
            last = v;
        }
        CHECK(flashes == 2 && !w.led && music());
        step(4500);
        CHECK(w.streamGaps == 0);
        // 雷鳴に、高い音が残っていないか。2000Hz より上だけを取り出して比べる
        double all = 0, high = 0, low[3] = {};
        int peak = 0;
        for (int16_t v : w.stream) {
            double rest = v;
            for (double& l : low) l += (rest - l) * 0.41, rest -= l;
            all += double(v) * v;
            high += rest * rest;
            peak = std::max(peak, abs(v));
        }
        printf("  thunder len=%d rms=%d peak=%d high=%.4f\n", int(w.stream.size()), int(sqrt(all / w.stream.size())), peak, high / all);
        CHECK(peak > 6000 && peak < 32000 && high < all * 0.02);
        if (!shotDir.empty()) if (FILE* f = fopen((shotDir + "/thunder.raw").c_str(), "wb")) fwrite(w.stream.data(), 2, w.stream.size(), f), fclose(f);
        // 雷の途中で始めても、光と音を残さない
        wait = 0;
        while (!w.led && wait < 20000) step(20), wait += 20;
        CHECK(w.led);
        tap(200, 200);
        CHECK(game::scene() == Scene::Office && !w.led && !music());
        CHECK(w.ruleViolations == 0);
    });
    run("書斎の猫: 手がかり3つで書斎に戻ると一度だけ。手に持っている間は首を動かさない", [] {
        toIntercom();
        toStudy();
        step(3000);
        CHECK(!w.saved.empty());
        const auto base = w.saved;
        auto start = [&](int clues) {  // 手がかりの数だけ変えて、続きから始める
            w.saved = base;
            w.saved[2] = (1 << clues) - 1;
            game::begin(&canvas);
            continueGame();
        };
        start(2);
        CHECK(game::scene() == Scene::Study && !w.meows);
        for (bool held : {false, true}) {
            watchCat = true;
            w.shakes = w.bangs = w.meows = 0;
            if (held) w.ay = 0.3f, w.az = 0.95f;
            start(3);
            CHECK(game::scene() == Scene::Cat);
            step(900);
            CHECK(!w.shakes && !w.bangs);  // 少し間がある
            int wait = 900;
            while (!w.bangs && wait < 8000) step(20), wait += 20;
            printf("  bang at=%d shakes=%d\n", wait, w.shakes);
            CHECK(w.bangs == 1 && w.shakes == (held ? 0 : 1));
            step(300);
            shot(held ? "64_cat_bang_held" : "64_cat_bang");
            step(4000);
            shot("65_cat_noise");
            CHECK(w.meows == 0 && w.bangs == 1 && game::scene() == Scene::Cat);
            tap(200, 200);
            step(1000);
            CHECK(w.meows == 0);
            step(1100);
            shot("66_cat_meow");
            CHECK(w.meows == 1);
            step(3000);
            shot("67_cat_line");
            tap(200, 200);
            CHECK(game::scene() == Scene::Study && w.meows == 1);
            // もう起きない。電源を入れ直しても同じ
            step(500);
            game::begin(&canvas);
            continueGame();
            CHECK(game::scene() == Scene::Study);
            watchCat = false;
            w.ay = 0.98f, w.az = 0.17f;
        }
        CHECK(w.ruleViolations == 0);
    });
    run("始まりの仕事の話: 5つから1つ。続けて同じものは出ず、どれも出る", [] {
        int count[5] = {}, last = game::errand();
        for (int i = 0; i < 100; ++i) {
            step(700 + i * 137 % 1000);
            tap(200, 200);
            CHECK(game::scene() == Scene::Office);
            const int e = game::errand();
            CHECK(e >= 0 && e < 5 && e != last);
            last = e;
            ++count[e];
            step(5000);
            tap(200, 200);
            if (count[e] == 1) {
                step(5000);
                shot(("02_errand" + std::to_string(e)).c_str());
            }
            game::begin(&canvas);
        }
        for (int n : count) CHECK(n >= 8);
        printf("  errands %d %d %d %d %d\n", count[0], count[1], count[2], count[3], count[4]);
    });
    run("始まりの電話: 出なければ短い結びを見せて、題名の画面に戻る。続きの記録は消えない", [] {
        for (bool touch : {false, true}) {
            tap(200, 200);
            CHECK(game::scene() == Scene::Office);
            for (int i = 0; i < 3; ++i) step(5000), tap(200, 200);
            step(5000);
            w.stream.clear();
            w.streamGaps = 0;
            tap(200, 200);
            CHECK(game::scene() == Scene::Phone);
            step(7000);
            CHECK(music() && w.streamGaps == 0);
            // 1秒鳴って、2秒休む。選ぶまで、くり返し鳴る
            auto rms = [](float from, float to) {
                double sum = 0;
                for (int i = int(from * 24000); i < int(to * 24000); ++i) sum += double(w.stream[i]) * w.stream[i];
                return sqrt(sum / ((to - from) * 24000));
            };
            CHECK(w.stream.size() > 24000 * 5);
            CHECK(rms(0.1f, 1) > 1500 && rms(3.1f, 4) > 1500 && rms(2, 2.9f) < 30);
            int peak = 0;
            for (int16_t v : w.stream) peak = std::max(peak, abs(v));
            printf("  ring rms=%d peak=%d\n", int(rms(0.1f, 1)), peak);
            CHECK(peak < 32000);
            if (!shotDir.empty()) if (FILE* f = fopen((shotDir + "/ring.raw").c_str(), "wb")) fwrite(w.stream.data(), 2, w.stream.size(), f), fclose(f);
            tap(236, 218);
            CHECK(game::scene() == Scene::Missed && !music());
            step(3000);
            shot("02_missed");
            CHECK(game::scene() == Scene::Missed);
            if (touch) tap(160, 120);
            else step(5500);
            CHECK(game::scene() == Scene::Title);
            CHECK(!(w.extra & 1));  // 本編を終えたことにはならない
            step(1000);
        }
        toIntercom();  // 次は、ふつうに始められる
        toStudy();
        step(3000);
        auto saved = w.saved;
        CHECK(!saved.empty());
        w.now += 1000;
        game::begin(&canvas);
        step(700);
        tap(234, 216);  // はじめから
        toPhone();
        step(1000);
        tap(236, 218);
        step(9000);
        CHECK(game::scene() == Scene::Title && w.saved == saved);
        CHECK(w.ruleViolations == 0);
    });
    run("別の物語: 初めから暗い部屋では、画面での操作をすすめる", [] {
        openExtras();
        tap(160, 66 + 49);
        w.lux = 5;
        readTalk();
        step(1500);
        CHECK(game::talePart() == kTrial);
        shot("x21_dark");
        tap(160, 210);
        step(500);
        slide(212, 213, 82, 2500);
        step(2200);
        CHECK(solvedNow());
    });
    run("進行役の早送り", [] {
        for (int i = 0; i < 70 && game::scene() != Scene::Finale; ++i) {
            w.touching = true;
            w.x = 310;
            w.y = 10;
            step(3200);
            w.touching = false;
            step(8200);
        }
        CHECK(game::scene() == Scene::Finale);
        CHECK(w.extra == 1);         // 別の物語が選べるようになる
        CHECK(w.ruleViolations == 0);
    });

    printf("%s\n", failures ? "NG" : "ALL OK");
    return failures ? 1 : 0;
}
