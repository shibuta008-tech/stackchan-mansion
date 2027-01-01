// 効果音を作る。出だしと終わりをなめらかにして、「プチッ」という雑音を防ぐ。
#pragma once
#include <math.h>
#include <stddef.h>
#include <stdint.h>

// sinf() は遅く、鳴らすたびに画面が止まるので、表から引く。phase は 2^32 で1周
inline float toneSine(uint32_t phase) {
    static float table[257];
    static bool ready = false;
    if (!ready) {
        for (int i = 0; i <= 256; ++i) table[i] = sinf(2 * float(M_PI) * i / 256);
        ready = true;
    }
    uint32_t i = phase >> 24;
    return table[i] + (table[i + 1] - table[i]) * ((phase & 0xFFFFFF) / 16777216.0f);
}

// out に書いた数を返す。lead は先頭に入れる無音の数（スピーカーが起き上がるのを待つため）
inline size_t renderTone(int16_t* out, size_t max, int hz, int ms, float rate, float level, size_t lead = 0) {
    size_t n = size_t(rate * ms / 1000);
    if (lead + n > max) n = max - lead;
    for (size_t i = 0; i < lead; ++i) out[i] = 0;
    size_t in = size_t(rate * 0.004f), rel = size_t(rate * 0.040f);
    if (in > n / 4) in = n / 4;
    if (rel > n * 2 / 3) rel = n * 2 / 3;
    uint32_t step = uint32_t(hz / rate * 4294967296.0f), p = 0;
    // 小さなスピーカーは低い音が苦手で割れやすいので、低い音は倍音に置き換えて聞かせる
    float a1 = hz < 250 ? 0.25f : 1.0f, a2 = hz < 250 ? 0.35f : 0.0f, a3 = hz < 250 ? 0.40f : 0.0f;
    for (size_t i = 0; i < n; ++i, p += step) {
        float e = 1;
        if (i < in) e = 0.5f - 0.5f * cosf(float(M_PI) * i / in);
        if (i + rel >= n) e = fminf(e, 0.5f - 0.5f * cosf(float(M_PI) * (n - 1 - i) / rel));
        float v = a1 * toneSine(p);
        if (a2 > 0) v += a2 * toneSine(p * 2) + a3 * toneSine(p * 3);
        out[lead + i] = int16_t(v * e * level * 32000);
    }
    return lead + n;
}
