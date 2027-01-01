// 画面の書体。中国語と韓国語は、日本語の書体に無い字があるので別の書体にする（src/font_han.h は使う字だけを集めたもの）
#pragma once
#include <M5GFX.h>

#include "font_han.h"
#include "lang.h"

struct Face {
    const lgfx::IFont* ja;  // 英語も同じ
    const lgfx::IFont* zh;  // 簡体字
    const lgfx::IFont* tw;  // 繁体字
    const lgfx::IFont* ko;  // 韓国語
    operator const lgfx::IFont*() const { return korean() ? ko : chinese() ? han(zh, tw) : ja; }
};
constexpr Face kFontS = {&fonts::lgfxJapanMinchoP_16, &kFontZh16, &kFontTw16, &kFontKo16};
constexpr Face kFontM = {&fonts::lgfxJapanMinchoP_20, &kFontZh24, &kFontTw24, &kFontKo24};
constexpr Face kFontL = {&fonts::lgfxJapanMinchoP_32, &fonts::lgfxJapanMinchoP_32, &fonts::lgfxJapanMinchoP_32, &kFontKo24};  // 題字だけ。簡体字を選んでも、題字は繁体字にしてある
constexpr Face kFontUi = {&fonts::lgfxJapanGothicP_20, &kFontZh16, &kFontTw16, &kFontKo16};
constexpr Face kFontUiS = {&fonts::lgfxJapanGothicP_16, &kFontZh16, &kFontTw16, &kFontKo16};
constexpr Face kFontUiL = {&fonts::lgfxJapanGothicP_24, &kFontZh24, &kFontTw24, &kFontKo24};
constexpr Face kFontBattle = {&fonts::efontJA_16, &kFontZh16, &kFontTw16, &kFontKo16};
