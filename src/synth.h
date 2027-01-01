// 戦いの曲を、昔のゲーム機のような電子音で鳴らす。StackChan には MIDI 音源がないので、波形をここで作る。
// 楽譜は src/bgm_data.h（assets/battle.mid から作る）。機械に依存しないので、PC のテストでも同じ音になる。
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

#include <algorithm>
#include <iterator>

#include "bgm_data.h"

class Synth {
public:
    void start(int rate) {
        *this = Synth();
        rate_ = rate;
        playing_ = true;
    }
    bool playing() const { return playing_; }
    void speed(float times) { speed_ = times; }      // 1 = 楽譜どおりのテンポ
    void transpose(int semitones) { shift_ = semitones; }
    void volume(float v) {                           // 0-1。雑音が出ないよう、なめらかに変わる
        target_ = v;
        if (at_ == 0) gain_ = v;  // 鳴り始めは、最初の音からはっきり聞こえるように
    }

    // n は kBlock の倍数。音の強さや高さの変化は kBlock ごとに計算し、1個ずつの計算はできるだけ軽くする
    static constexpr int kBlock = 32;
    void render(int16_t* out, size_t n) {
        for (size_t i = 0; i < n; i += kBlock) block(out + i);
    }

private:
    struct Voice {
        float step = 0, phase = 0, env = 0, level = 0;
        float left = 0;     // 残りの長さ（楽譜の単位）
        float seconds = 0;  // 鳴り始めてからの時間
    };
    Voice v_[6];
    int rate_ = 24000, shift_ = 0;
    size_t next_ = 0;
    float at_ = 0, speed_ = 1, gain_ = 0, target_ = 1, low_ = 0, high_ = 0;
    uint32_t noise_ = 0x1234567;
    bool playing_ = false;

    // 楽譜を kBlock ぶん（約1.3ミリ秒）進める
    void advance() {
        float step = float(kBlock) / rate_ * bgm::kTicksPerSecond * speed_;
        for (Voice& v : v_) v.left -= step;
        for (; next_ < std::size(bgm::kNotes) && bgm::kNotes[next_].at <= at_; ++next_) {
            const bgm::Note& s = bgm::kNotes[next_];
            Voice& v = v_[s.voice];
            v.step = s.voice < 3 ? 440 * powf(2, (s.note + shift_ - 69) / 12.0f) / rate_ : 0;
            v.level = s.vel / 127.0f;
            v.left = s.len;
            v.seconds = 0;
            if (s.voice == 3) v.phase = 0;
        }
        at_ += step;
        if (at_ >= bgm::kLoopEnd) {
            at_ -= bgm::kLoopEnd - bgm::kLoopStart;
            next_ = std::lower_bound(std::begin(bgm::kNotes), std::end(bgm::kNotes), bgm::kLoopStart,
                                     [](const bgm::Note& n, uint16_t t) { return n.at < t; }) - bgm::kNotes;
        }
    }

    // 矩形波を mix に足す。角を丸めて、耳につく濁り（折り返し雑音）を減らす
    static void pulse(float* mix, Voice& v, float dt, float duty, float from, float to) {
        float phase = v.phase, inv = 1 / dt, a = from, da = (to - from) / kBlock, center = 2 * duty - 1;
        auto corner = [=](float t) {
            if (t < dt) { t *= inv; return t + t - t * t - 1; }
            if (t > 1 - dt) { t = (t - 1) * inv; return t * t + t + t + 1; }
            return 0.0f;
        };
        for (int i = 0; i < kBlock; ++i) {
            phase += dt;
            if (phase >= 1) phase -= 1;
            float back = phase < duty ? phase + 1 - duty : phase - duty;
            float y = (phase < duty ? 1.0f : -1.0f) - center + corner(phase) - corner(back);
            mix[i] += y * a;
            a += da;
        }
        v.phase = phase;
    }

    // 打楽器の、鳴り始めからの減り具合
    static float decay(const Voice& v, float length) {
        float e = 1 - v.seconds / length;
        return v.level > 0 && e > 0 ? e * e * v.level : 0;
    }

    void block(int16_t* out) {
        if (!playing_) {
            std::fill(out, out + kBlock, 0);
            return;
        }
        advance();
        constexpr float kDuty[] = {0.25f, 0.125f, 0.5f}, kLevel[] = {0.30f, 0.20f, 0.24f};
        constexpr float kLength[] = {0.16f, 0.13f, 0.035f}, kDrum[] = {0.40f, 0.34f, 0.14f};
        const float dt = float(kBlock) / rate_;
        float mix[kBlock] = {};
        for (int i = 0; i < 3; ++i) {
            Voice& v = v_[i];
            // 鳴り始めが強く、そのあと少し弱く保ち、離すとすぐ消える
            float want = v.left > 0 ? v.level * (0.62f + 0.38f * std::max(0.0f, 1 - v.seconds * 9)) : 0;
            float env = v.env + (want - v.env) * (want > v.env ? 0.48f : 0.17f);
            float step = v.step;
            if (i == 0 && v.seconds > 0.18f) step *= 1 + 0.005f * sinf((v.seconds - 0.18f) * 36);  // 長い音だけ揺らす
            v.seconds += dt;
            if (step > 0 && (env > 0.0005f || v.env > 0.0005f)) {
                pulse(mix, v, step, kDuty[i], v.env * kLevel[i], env * kLevel[i]);
            }
            v.env = env;
        }
        float a[3], da[3];  // バスドラム、スネア、ハイハット
        for (int k = 0; k < 3; ++k) {
            Voice& v = v_[3 + k];
            float want = decay(v, kLength[k]) * kDrum[k];
            a[k] = v.env;
            da[k] = (want - v.env) / kBlock;
            v.env = want;
        }
        if (a[0] > 0 || da[0] > 0) {
            Voice& v = v_[3];
            float step = (90 + 260 * expf(-v.seconds * 38)) / rate_, e = a[0];
            for (int i = 0; i < kBlock; ++i, e += da[0]) {
                v.phase += step;
                if (v.phase >= 1) v.phase -= 1;
                float x = v.phase * 2 - 1;                      // 正弦波に近い放物線
                mix[i] -= 4 * x * (1 - fabsf(x)) * e;
            }
        }
        if (a[1] > 0 || da[1] > 0 || a[2] > 0 || da[2] > 0) {
            for (int i = 0; i < kBlock; ++i) {
                noise_ ^= noise_ << 13;
                noise_ ^= noise_ >> 17;
                noise_ ^= noise_ << 5;
                float n = int32_t(noise_) * (1 / 2147483648.0f);
                high_ += (n - high_) * 0.45f;
                mix[i] += high_ * a[1] + (n - high_) * a[2];
                a[1] += da[1];
                a[2] += da[2];
            }
        }
        for (int k = 3; k < 6; ++k) v_[k].seconds += dt;
        float from = gain_ * gain_ * 32000;
        gain_ += std::max(-0.006f, std::min(0.006f, target_ - gain_));  // 0 から 1 まで約0.2秒
        float da2 = (gain_ * gain_ * 32000 - from) / kBlock;
        for (int i = 0; i < kBlock; ++i) {
            low_ += (mix[i] - low_) * 0.75f;  // 小さなスピーカーで耳に刺さらないよう、いちばん高いところを落とす
            float y = low_ * (from + da2 * i);
            out[i] = int16_t(y > 32000 ? 32000 : y < -32000 ? -32000 : y);
        }
    }
};
