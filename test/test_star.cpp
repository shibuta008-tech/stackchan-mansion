// 星の見分けをPCで確かめる。 test/run.sh から動く
#include <cstdio>
#include <fstream>
#include <functional>
#include <map>
#include <random>
#include <sstream>
#include <string>
#include "../src/star.h"
using star::Point;
using Line = std::vector<Point>;
static std::mt19937 rng(7);
static float u(float a, float b) { return std::uniform_real_distribution<float>(a, b)(rng); }
static float n(float s) { return std::normal_distribution<float>(0, s)(rng); }
static Point polar(float r, float deg) { return {r * std::sin(deg * float(M_PI) / 180), -r * std::cos(deg * float(M_PI) / 180)}; }

// 角の並びを、手で描いたような線にする。rough=0 はていねい、1 は雑
static Line draw(Line v, float rough, bool spin = true) {
    float size = u(40, 105), turn = (spin ? u(0, 360) : u(-15, 15)) * M_PI / 180, sx = u(1 - .25f * rough, 1 + .25f * rough);
    bool flip = u(0, 1) < .5f;
    for (auto& p : v) {
        p.x += n(.09f * rough), p.y += n(.09f * rough);
        if (flip) p.x = -p.x;
        p = {(p.x * std::cos(turn) - p.y * std::sin(turn)) * size * sx, (p.x * std::sin(turn) + p.y * std::cos(turn)) * size};
    }
    Line d;  // 細かく打ち、辺をたわませる
    for (size_t i = 0; i + 1 < v.size(); ++i) {
        float dx = v[i + 1].x - v[i].x, dy = v[i + 1].y - v[i].y, bow = n(.05f * rough);
        int m = std::max(2, int(std::hypot(dx, dy)));
        for (int k = 0; k < m; ++k) { float t = float(k) / m, b = 4 * t * (1 - t) * bow; d.push_back({v[i].x + dx * t - dy * b, v[i].y + dy * t + dx * b}); }
    }
    d.push_back(v.back());
    int blur = int(u(0, 12) * rough), step = int(u(3, 5 + 14 * rough));  // 角の丸まりと、読み取りの粗さ
    Line out;
    for (int i = 0; i < int(d.size()); i += step) {
        Point s{0, 0}; int c = 0;
        for (int k = std::max(0, i - blur); k <= std::min(int(d.size()) - 1, i + blur); ++k) s.x += d[k].x, s.y += d[k].y, ++c;
        out.push_back({std::round(160 + s.x / c + n(.7f)), std::round(120 + s.y / c + n(.7f))});
    }
    return out;
}
static Line ring(int count, float step, float r2 = 0) {
    Line v;
    for (int i = 0; i <= count; ++i) v.push_back(polar(r2 && i % 2 ? r2 : 1, i * step));
    return v;
}
static Line star5(float rough) {
    Line v = ring(5, 144);
    float over = u(-.18f, .15f) * rough;  // 描き終わりの足りない分と行き過ぎた分
    v[5] = {v[5].x + (v[5].x - v[4].x) * over, v[5].y + (v[5].y - v[4].y) * over};
    return v;
}
static Line curve(float t1, std::function<Point(float)> f) { Line v; for (int i = 0; i <= 60; ++i) v.push_back(f(t1 * i / 60)); return v; }

int main(int argc, char** argv) {
    constexpr int kTry = 5000;
    int bad = 0;
    auto rate = [&](const char* name, std::function<Line()> make, float lo, float hi) {
        int ok = 0; std::vector<float> e; std::map<int, int> c;
        for (int i = 0; i < kTry; ++i) { auto r = star::judge(make()); ok += r.ok; e.push_back(r.bend); ++c[r.cross]; }
        std::sort(e.begin(), e.end());
        int cm = 0; for (auto& x : c) if (x.second > c[cm]) cm = x.first;
        float p = 100.0f * ok / kTry; bool pass = p >= lo && p <= hi; bad += !pass;
        std::printf("%s %-28s 星と判定 %6.2f%%  たわみ 1%%=%.3f 50%%=%.3f 99%%=%.3f 交差=%d\n", pass ? "  " : "NG", name, p, e[kTry / 100], e[kTry / 2], e[kTry * 99 / 100], cm);
    };
    puts("-- 星");
    rate("star careful", [] { return draw(star5(.3f), .3f); }, 99, 100);
    rate("star normal", [] { return draw(star5(.6f), .6f); }, 97, 100);
    rate("star rough", [] { return draw(star5(1), 1); }, 80, 100);
    if (argc > 1) {  // 実際に描いた線（strokes.txt）
        std::ifstream f(argv[1]);
        std::string text, word;
        int id = 0, right = 0, total = 0;
        while (std::getline(f, text)) {
            if (text.empty() || text[0] == '#') continue;
            std::istringstream in(text);
            in >> word;
            bool want = word == "star";
            Line v;
            float x, y; char comma;
            while (in >> x >> comma >> y) v.push_back({x, y});
            auto r = star::judge(v);
            ++total, right += r.ok == want;
            std::printf("%s 実際の線%2d %s 離れ=%.2f たわみ=%.3f 曲がり=%3.0f 交差=%d\n", r.ok == want ? "  " : "NG", ++id, word.c_str(), r.gap, r.bend, r.turn, r.cross);
        }
        std::printf("実際の線 %d / %d 正解\n", right, total);
        bad += right != total;
    }
    puts("-- 星ではない");
    auto no = [&](const char* name, std::function<Line()> v, float most = 1) { rate(name, [v] { return draw(v(), u(.2f, 1)); }, 0, most); };
    no("circle", [] { return ring(40, 9); });
    no("two circles", [] { return ring(80, 9); });
    no("triangle", [] { return ring(3, 120); });
    no("triangle x2", [] { return ring(6, 120); });
    no("square", [] { return ring(4, 90); });
    no("pentagon", [] { return ring(5, 72); });
    no("pentagon x2", [] { return ring(10, 72); });
    no("outline star", [] { return ring(10, 36, .4f); });
    no("7-point star (2)", [] { return ring(7, 720 / 7.f); });
    no("7-point star (3)", [] { return ring(7, 1080 / 7.f); });
    no("4 of 5 sides", [] { return ring(4, 144); });
    no("3 of 5 sides", [] { return ring(3, 144); });
    no("6 of 5 sides", [] { return ring(6, 144); }, 100);  // 1辺多くなぞった星。どちらでもよい
    no("figure 8", [] { return curve(6.28f, [](float t) { return Point{std::sin(2 * t) * .6f, std::cos(t)}; }); });
    no("spiral", [] { return curve(18.8f, [](float t) { return Point{std::sin(t) * t / 19, std::cos(t) * t / 19}; }); });
    no("clover", [] { return curve(6.28f, [](float t) { float r = std::cos(2 * t); return Point{r * std::sin(t), r * std::cos(t)}; }); });
    no("zigzag", [] { Line v; for (int i = 0; i < 7; ++i) v.push_back({i / 3.f - 1, i % 2 ? .8f : -.8f}); return v; });
    no("bow tie", [] { return Line{{-1, -1}, {1, 1}, {1, -1}, {-1, 1}, {-1, -1}}; });
    no("house", [] { return Line{{-1, 1}, {1, 1}, {-1, -.3f}, {1, -.3f}, {0, -1.2f}, {-1, -.3f}, {-1, 1}, {1, -.3f}, {1, 1}}; });
    no("random 5 points", [] { Line v; for (int i = 0; i < 5; ++i) v.push_back({u(-1, 1), u(-1, 1)}); v.push_back(v[0]); return v; }, 100);
    no("random 8 points", [] { Line v; for (int i = 0; i < 8; ++i) v.push_back({u(-1, 1), u(-1, 1)}); return v; }, 2);  // 偶然、星の形になることがある
    no("random 12 points", [] { Line v; for (int i = 0; i < 12; ++i) v.push_back({u(-1, 1), u(-1, 1)}); return v; });
    puts(bad ? "NG" : "ALL OK");
    return bad != 0;
}
