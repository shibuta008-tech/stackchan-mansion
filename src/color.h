#pragma once
#include <stdint.h>

#include <algorithm>
#include <cmath>

// カメラの映像から、白い紙と、赤・青のものを見分ける。
// 部屋の明かりで色が変わらないよう、白いものを写したときの補正値に固定してから、赤と青を調べる。
// 基準は、実機で赤・青・橙・桃・紫・茶・手などを撮った値から決めた（test/colors.txt）。
namespace color {

constexpr int kW = 320, kH = 240, kCell = 20;  // 映像を 20x20 のマスに分け、マスごとの平均で調べる

struct Hsv {
    float h, s, v;  // 色相 0-360、鮮やかさ 0-100、明るさ 0-255
};
struct Rgb {
    float r = 0, g = 0, b = 0;
};

inline Hsv toHsv(Rgb c) {
    float hi = std::max({c.r, c.g, c.b}), d = hi - std::min({c.r, c.g, c.b});
    if (hi <= 0 || d <= 0) return {0, 0, hi};
    float h = hi == c.r ? (c.g - c.b) / d : hi == c.g ? 2 + (c.b - c.r) / d : 4 + (c.r - c.g) / d;
    return {h < 0 ? h * 60 + 360 : h * 60, d / hi * 100, hi};
}

inline bool isRed(Hsv c) { return c.v >= 80 && c.s >= 44 && (c.h >= 342 || c.h <= 8); }
inline bool isBlue(Hsv c, float minS = 22) { return c.v >= 80 && c.s >= minS && c.h >= 195 && c.h <= 250; }
// 色の自動補正が働いているときの基準。手は s=14 以上、白い紙は s=4 以下・v=197 以上だった
inline bool isWhite(Hsv c) { return c.v >= 180 && c.s <= 6; }

// RGB565（上位バイトが先）の映像の、1マスの平均
inline Rgb cell(const uint8_t* f, int gx, int gy) {
    Rgb m;
    for (int j = 2; j < kCell; j += 5) {
        for (int i = 2; i < kCell; i += 5) {
            const uint8_t* p = f + ((gy * kCell + j) * kW + gx * kCell + i) * 2;
            int v = p[0] << 8 | p[1];
            m.r += (v >> 11) * 255 / 31;
            m.g += (v >> 5 & 63) * 255 / 63;
            m.b += (v & 31) * 255 / 31;
        }
    }
    return {m.r / 16, m.g / 16, m.b / 16};
}

struct View {
    float red, blue;  // 映像のうち、その色が占める割合（0-100）
};
// 色の自動補正が働いたままなら、青が薄く写ることがあるので、minBlue を下げる
inline View look(const uint8_t* f, float minBlue = 22) {
    int red = 0, blue = 0;
    for (int y = 0; y < kH / kCell; ++y) {
        for (int x = 0; x < kW / kCell; ++x) {
            Hsv c = toHsv(cell(f, x, y));
            red += isRed(c);
            blue += isBlue(c, minBlue);
        }
    }
    constexpr float kPercent = 100.0f * kCell * kCell / (kW * kH);
    return {red * kPercent, blue * kPercent};
}

// 白いものを写す枠（マス単位）
constexpr int kWhiteX = 5, kWhiteY = 2, kWhiteW = 6, kWhiteH = 5;
// 枠の中の平均。even には、枠のうち白っぽいマスの割合（0-1）が入る
inline Hsv whiteBox(const uint8_t* f, float& even) {
    Rgb sum;
    int n = 0;
    for (int y = 0; y < kWhiteH; ++y) {
        for (int x = 0; x < kWhiteW; ++x) {
            Rgb c = cell(f, kWhiteX + x, kWhiteY + y);
            sum = {sum.r + c.r, sum.g + c.g, sum.b + c.b};
            Hsv v = toHsv(c);
            n += v.s <= 12 && v.v >= 150;
        }
    }
    constexpr float kAll = kWhiteW * kWhiteH;
    even = n / kAll;
    return toHsv({sum.r / kAll, sum.g / kAll, sum.b / kAll});
}

}  // namespace color
