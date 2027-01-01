// 実機で撮った色（colors.txt）で、白・赤・青の見分けを確かめる
#include <cstdio>
#include <fstream>
#include <sstream>
#include <string>

#include "../src/color.h"

int main(int, char** argv) {
    std::ifstream f(argv[1]);
    std::string line, mode, name;
    int n = 0, bad = 0;
    while (std::getline(f, line)) {
        if (line.empty() || line[0] == '#') continue;
        std::istringstream in(line);
        color::Rgb c;
        in >> mode >> name >> c.r >> c.g >> c.b;
        color::Hsv v = color::toHsv(c);
        bool ok = mode == "fix" ? color::isRed(v) == (name == "red") && color::isBlue(v) == (name == "blue")
                                : color::isWhite(v) == (name == "white");
        ++n;
        if (ok) continue;
        ++bad;
        printf("  FAIL %s %s h=%.0f s=%.0f v=%.0f\n", mode.c_str(), name.c_str(), v.h, v.s, v.v);
    }
    printf("実際の色 %d / %d 正解\n%s\n", n - bad, n, bad || n < 50 ? "NG" : "ALL OK");
    return bad || n < 50;
}
