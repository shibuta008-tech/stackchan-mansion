// 始まりの電話。呼び出し音を作りながら鳴らし、出るか出ないかを選ばせる。game.cpp だけが取り込む
#pragma once

namespace phone {

constexpr Rect kAnswerButton = {12, 203, 144, 30}, kIgnoreButton = {164, 203, 144, 30};
constexpr uint32_t kGuardMs = 800;     // 会話を続けて触れても、選んだことにしない
constexpr uint32_t kMissedMs = 8000;   // 出なかったときの結びを見せる長さ
constexpr int kRingOn = hal::kStreamRate, kRingAll = hal::kStreamRate * 3;  // 1秒鳴って、2秒休む

// 黒電話のベル。高さの違う2つの鐘を、1秒に32回、かわるがわる叩く
struct Mode { float hz, size, lastS; };  // 鐘の響きの1つ。高さ、大きさ、消えるまでの早さ
constexpr Mode kModes[2][3] = {{{1180, 1, 0.16f}, {2510, 0.42f, 0.09f}, {4050, 0.14f, 0.04f}},
                               {{1420, 1, 0.16f}, {2980, 0.42f, 0.09f}, {4730, 0.14f, 0.04f}}};
struct Echo { float turn, decay, y1, y2, hit; } echo[2][3];
int at;  // 呼び出し音の、いまの位置

void begin() {
    at = 0;
    for (int b = 0; b < 2; ++b) for (int i = 0; i < 3; ++i) {
        const Mode& m = kModes[b][i];
        const float w = 2 * float(M_PI) * m.hz / hal::kStreamRate, r = expf(-1 / (m.lastS * hal::kStreamRate));
        echo[b][i] = {2 * r * cosf(w), r * r, 0, 0, m.size * sinf(w)};
    }
}

int errand = -1;  // いま見せている、その日の仕事
// 始めた瞬間の時刻で決める。続けて同じものは出さない
void pickErrand() {
    constexpr int n = std::size(story::kErrands);
    const uint32_t r = hal::now() * 2654435761u >> 16;
    errand = errand < 0 ? r % n : (errand + 1 + r % (n - 1)) % n;
}
void tickOffice() {
    Page pages[std::size(story::kOffice) + 1];
    pages[0] = story::kOffice[0];
    pages[1] = story::kErrands[errand];
    std::copy(story::kOffice + 1, std::end(story::kOffice), pages + 2);
    if (dialog(pages, std::size(pages))) go(Scene::Phone);
}

bool ringing() { return elapsed() % 3000 < 1150; }

void ring() {
    while (int16_t* out = hal::streamBuffer()) {
        for (size_t i = 0; i < hal::kStreamLen; ++i) {
            const int n = at % kRingAll;
            const int bell = n < kRingOn && n % 750 == 0 ? n / 750 % 2 : -1;
            float v = 0;
            for (int b = 0; b < 2; ++b) for (auto& e : echo[b]) {
                const float y = e.turn * e.y1 - e.decay * e.y2 + (b == bell ? e.hit : 0);
                e.y2 = e.y1, e.y1 = y;
                v += y;
            }
            ++at;
            v *= config::kRingLevel * 9000;
            out[i] = int16_t(26000 * v / (26000 + fabsf(v)));
        }
        hal::streamPush();
    }
}

void tick() {
    ring();
    drawDialog(story::kCall, false);
    if (ringing()) {  // 受話器の両わきに、鳴っているしるし。音を消していても分かるように
        const int out = elapsed() / 90 % 2 * 2;
        for (int side : {-1, 1}) for (int i = 0; i < 3; ++i) {
            const float a = (i - 1) * 0.5f - 0.15f, x = 122 + side * 62, y = 48;
            const float c = cosf(a) * side, s = sinf(a);
            g->drawWideLine(x + c * (4 + out), y + s * (4 + out), x + c * (13 + out), y + s * (13 + out), 1, kGold);
        }
    }
    drawButton(kAnswerButton, story::kAnswerCall);
    drawBack(kIgnoreButton, story::kIgnoreCall, kFontUiS);
    if (elapsed() < kGuardMs) return;
    if (pressed(kAnswerButton)) go(Scene::Prologue);
    else if (pressed(kIgnoreButton)) go(Scene::Missed);
}

// 出なかったときの結び。しばらくすると、ひとりでに題名の画面へ戻る
void tickMissed() {
    drawPicture(hal::Picture::Phone);
    shade(0, 240);
    shade(0, 240);
    g->setTextColor(kText);
    g->setFont(kFontM);
    int y = 58;
    for (const char* s = story::kMissed; s; y += lineHeight()) {
        const char* end = strchr(s, '\n');
        centered(end ? std::string(s, end).c_str() : s, y);
        s = end ? end + 1 : nullptr;
    }
    if (elapsed() > 2000) {
        g->setFont(kFontL);
        centered(story::kFin, 152);
    }
    if (elapsed() > kMissedMs || (elapsed() > kGuardMs && hal::touch().pressed)) go(Scene::Title);
}

}  // namespace phone
