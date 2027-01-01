// 指で描いた一筆書きの星（五芒星）を見分ける。
// 整った形とのずれではなく、星のつくりを見る。
//   ・線を5本の辺に分けられる  ・角がすべて同じ向きに鋭く曲がる  ・辺どうしが星の順番どおりに交わる
// そのため、角が丸い、縦長、角の間隔がそろわない、といった崩れがあってもよい。
// 大きさ・傾き・描き始めの角・右回りか左回りかも問わない。
#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

namespace star {

struct Point {
    float x, y;
};

// 判定の基準。test/test_star.cpp で、実際に指で描いた線と、作った線をもとに決めた
constexpr float kMinSize = 50;    // 縦と横のどちらも、これより小さい落書きは見ない（画面の点の数）
constexpr float kMaxBend = 0.09f;   // 辺のたわみ（大きさに対する割合）。大きくすると判定が甘くなる
constexpr float kMaxGap = 0.55f;  // 描き始めと描き終わりの離れ具合（大きさに対する割合）
constexpr float kMinTurn = 95;    // 角で曲がる角度。きれいな星は144度
constexpr int kMinCross = 5;      // 星の順番どおりに交わる組の数。全部で5組

struct Result {
    bool ok = false;
    float size = 0, gap = 0, bend = 9, turn = 0;
    int cross = 0;
    Point corner[6] = {};  // 描き始め、4つの角、描き終わり
};

constexpr int kSamples = 64;

// 線を、両端を含む同じ間隔の点に置き直す
inline std::vector<Point> resample(const std::vector<Point>& in, int n) {
    std::vector<float> at(in.size(), 0);
    for (size_t i = 1; i < in.size(); ++i) at[i] = at[i - 1] + std::hypot(in[i].x - in[i - 1].x, in[i].y - in[i - 1].y);
    std::vector<Point> out(n);
    size_t k = 1;
    for (int i = 0; i < n; ++i) {
        float want = at.back() * i / (n - 1);
        while (k + 1 < in.size() && at[k] < want) ++k;
        float len = at[k] - at[k - 1], t = len > 0 ? std::min(1.0f, (want - at[k - 1]) / len) : 0;
        out[i] = {in[k - 1].x + (in[k].x - in[k - 1].x) * t, in[k - 1].y + (in[k].y - in[k - 1].y) * t};
    }
    return out;
}

// たわみの合計がいちばん小さくなるように、線を5本の辺に分ける。戻り値は、たわみの平均（二乗平均）
inline float split(const std::vector<Point>& p, int cut[6]) {
    constexpr int n = kSamples, kSides = 5, kShort = 4;
    static float cost[n][n], best[kSides + 1][n];
    static int8_t from[kSides + 1][n];
    for (int i = 0; i < n; ++i) {
        for (int j = i + kShort; j < n; ++j) {
            float dx = p[j].x - p[i].x, dy = p[j].y - p[i].y, len2 = std::max(dx * dx + dy * dy, 1.0f), sum = 0;
            for (int k = i + 1; k < j; ++k) {
                float ex = p[k].x - p[i].x, ey = p[k].y - p[i].y;
                float t = std::min(1.0f, std::max(0.0f, (ex * dx + ey * dy) / len2));
                ex -= dx * t, ey -= dy * t;
                sum += ex * ex + ey * ey;
            }
            cost[i][j] = sum;
        }
    }
    for (int s = 0; s <= kSides; ++s) std::fill(best[s], best[s] + n, 1e12f);
    best[0][0] = 0;
    for (int s = 1; s <= kSides; ++s) {
        for (int j = kShort; j < n; ++j) {
            for (int i = 0; i + kShort <= j; ++i) {
                float v = best[s - 1][i] + cost[i][j];
                if (v < best[s][j]) best[s][j] = v, from[s][j] = i;
            }
        }
    }
    cut[kSides] = n - 1;
    for (int s = kSides; s > 0; --s) cut[s - 1] = from[s][cut[s]];
    return std::sqrt(best[kSides][n - 1] / n);
}

inline bool cross(Point a, Point b, Point c, Point d) {
    auto side = [](Point o, Point p, Point q) { return (p.x - o.x) * (q.y - o.y) - (p.y - o.y) * (q.x - o.x); };
    return side(a, b, c) * side(a, b, d) < 0 && side(c, d, a) * side(c, d, b) < 0;
}

inline Result judge(const std::vector<Point>& stroke) {
    Result r;
    if (stroke.size() < 8) return r;
    float x0 = 1e9f, x1 = -1e9f, y0 = 1e9f, y1 = -1e9f;
    for (auto& p : stroke) {
        x0 = std::min(x0, p.x), x1 = std::max(x1, p.x);
        y0 = std::min(y0, p.y), y1 = std::max(y1, p.y);
    }
    r.size = std::min(x1 - x0, y1 - y0);
    if (r.size < kMinSize) return r;
    float big = std::max(x1 - x0, y1 - y0);
    r.gap = std::hypot(stroke.front().x - stroke.back().x, stroke.front().y - stroke.back().y) / big;

    auto p = resample(stroke, kSamples);
    int cut[6];
    r.bend = split(p, cut) / big;
    for (int i = 0; i < 6; ++i) r.corner[i] = p[cut[i]];
    auto* c = r.corner;

    // 4つの角のうち、いちばん浅い角の曲がり。向きがそろっていなければ 0
    int right = 0;
    r.turn = 180;
    for (int i = 1; i <= 4; ++i) {
        float ax = c[i].x - c[i - 1].x, ay = c[i].y - c[i - 1].y, bx = c[i + 1].x - c[i].x, by = c[i + 1].y - c[i].y;
        float a = std::atan2(ax * by - ay * bx, ax * bx + ay * by) * 180 / float(M_PI);
        right += a > 0;
        r.turn = std::min(r.turn, std::fabs(a));
    }
    if (right != 0 && right != 4) r.turn = 0;

    constexpr int kPairs[][2] = {{0, 2}, {0, 3}, {1, 3}, {1, 4}, {2, 4}};
    for (auto& k : kPairs) r.cross += cross(c[k[0]], c[k[0] + 1], c[k[1]], c[k[1] + 1]);
    r.ok = r.gap <= kMaxGap && r.bend <= kMaxBend && r.turn >= kMinTurn && r.cross >= kMinCross;
    return r;
}

}  // namespace star
