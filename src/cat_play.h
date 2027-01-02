// 手がかりを3つ見つけて書斎に戻ると、一度だけ起きる出来事。物音、首の震え、猫の動画。game.cpp だけが取り込む
#pragma once

namespace cat {

constexpr int kClues = 3;              // 手がかりがいくつになったら起きるか
constexpr uint32_t kShakeMs = 700;     // 画面の絵も揺らす長さ
constexpr int kStillFrom = 22, kStillRows = 136;  // 最後のコマのうち、文章の上に見せるところ（行）

bool due() { return !(seen & kCatSeen) && std::count(solved, solved + 5, true) >= kClues; }

uint32_t stillAt, bangAt;  // 机に置かれて静かになった時刻、物音の時刻
int shown;                 // 動画を何コマ見せたか
bool meowed;

// 動画。1枚を画面へ送っている間に、もう片方の CPU で次の1枚を開いておく
LGFX_Sprite* reel[2];
int want;           // 次に開くコマ
const uint8_t* film;
int frames, fps;
void openFrame() {
    const int k = want;  // 1から数える。奇数と偶数で、置き場所を分ける
    const uint8_t* p = film + 4;
    uint32_t len = 0;
    for (int i = 0; i < k; ++i) {
        p += len;
        memcpy(&len, p, 4);
        p += 4;
    }
    reel[k & 1]->drawJpg(p, len, 0, 0);
}
bool makeReel() {
    size_t size = 0;
    film = hal::catVideo(size);
    if (size < 4) return false;
    frames = film[0] | film[1] << 8, fps = film[2] | film[3] << 8;
    for (auto*& r : reel) {
        if (r) continue;
        r = new LGFX_Sprite;
        r->setColorDepth(16);
        r->setPsram(true);
        if (!r->createSprite(320, 240)) return false;
    }
    return true;
}

void begin() {
    stillAt = hal::now();
    shown = 0;
    meowed = false;
}

void tick() {
    const uint32_t now = hal::now();
    if (page == 0) {  // 少し間を置き、手を離して机に置かれるのを待つ
        drawPicture(hal::Picture::Study);
        const hal::Accel a = hal::accel();
        const hal::Gyro v = hal::gyro();
        if (hal::touch().down || a.y < 0.8f || std::max({fabsf(v.x), fabsf(v.y), fabsf(v.z)}) > 12) stillAt = now;
        const bool ready = now - stillAt > 700 && !homeCheck && !hal::neckMoving();
        if (elapsed() < 1300 || (!ready && elapsed() < 5000)) return;
        if (ready) hal::neckShake();  // 手に持っているときは、音と画面だけ
        hal::log("bang shake=%d", ready);
        bangAt = now;
        page = 1;
        hal::bang();
        return;
    }
    if (page == 1) {
        if (now - bangAt < kShakeMs + 400) {
            drawPicture(hal::Picture::Study);
            if (now - bangAt < kShakeMs && now / 50 % 2) drawPicture(hal::Picture::Study, 235, 5);
            pageAt = now;
            return;
        }
        drawDialog(story::kNoise);
        if (!read(story::kNoise)) return;
        page = 2;
        bangAt = now;
        return;
    }
    if (page == 2) {
        if (!shown) {
            if (!makeReel()) {
                page = 3;
                pageAt = now;
                return;
            }
            want = 1;
            openFrame();
            bangAt = hal::now();
        }
        const uint32_t t = hal::now() - bangAt;
        if (!meowed && t >= config::kMeowAtMs) {
            meowed = true;
            hal::meow();
        }
        holdFrame = true;  // 画面へは、ここで送る
        if (shown < frames) {
            if (t < uint32_t(shown) * 1000 / fps) return;
            shown = want;
            if (shown < frames) {
                // 遅れたら、間のコマを飛ばす。片方ずつ使うので、飛ばす数は2の倍数
                while (want + 1 < frames - 1 && t + 1000 / fps > uint32_t(want + 2) * 1000 / fps) want += 2;
                ++want;
                hal::both([] { hal::push(*reel[shown & 1]); }, openFrame);
            } else {
                hal::push(*reel[shown & 1]);
            }
            return;
        }
        if (t < frames * 1000u / fps + 300) return;
        page = 3;
        pageAt = now;
        return;
    }
    if (reel[frames & 1] && shown == frames) memcpy(row(0), static_cast<const uint8_t*>(reel[frames & 1]->getBuffer()) + kStillFrom * kRowBytes, kStillRows * kRowBytes);
    else drawPicture(hal::Picture::Study);
    drawWords(story::kJustCat);
    if (!read(story::kJustCat)) return;
    seen |= kCatSeen;
    for (auto*& r : reel) delete r, r = nullptr;  // 一度しか使わないので、場所を空ける
    go(Scene::Study);
}

}  // namespace cat
