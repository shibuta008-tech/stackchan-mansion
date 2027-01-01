// 日本語、英語、中国語（簡体字、繁体字）、韓国語の切り替え。文章は Tr にすべて書いておき、使うときに今の言語のものを取り出す
#pragma once
#include <stdint.h>

enum class Lang : uint8_t { Ja, En, Zh, Tw, Ko };  // Zh=簡体字 Tw=繁体字 Ko=韓国語。この番号を StackChan に保存する
constexpr int kLangs = 5;
inline Lang lang = Lang::Ja;
inline bool english() { return lang == Lang::En; }
inline bool chinese() { return lang == Lang::Zh || lang == Lang::Tw; }  // 字の大きさや並べ方は、簡体字も繁体字も同じ
inline bool korean() { return lang == Lang::Ko; }
inline bool spaced() { return english() || korean(); }     // 単語の間を空け、いつも横書きにする
inline bool bigText() { return chinese() || korean(); }    // 会話の文字が、日本語と英語より大きい

struct Tr {
    const char* text[kLangs];  // 並び順は Lang と同じ
    operator const char*() const { return text[int(lang)]; }
};
inline const char* tr(const char* ja, const char* en, const char* zh, const char* tw, const char* ko) { return Tr{{ja, en, zh, tw, ko}}; }

// 簡体字と繁体字で別の配列にした文から、今の言語のほうを選ぶ
template <class T>
const T& han(const T& zh, const T& tw) { return lang == Lang::Tw ? tw : zh; }
// 同じように、英語と韓国語から選ぶ
template <class T>
const T& yoko(const T& en, const T& ko) { return korean() ? ko : en; }
