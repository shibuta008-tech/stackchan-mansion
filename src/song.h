// tools/make_song.py が assets/warabe.mp3 から作る。直接書き替えない。
#pragma once
#include <stdint.h>

constexpr uint32_t kSongRate = 22050;
constexpr uint32_t kSongSamples = 1146240;
constexpr float kSongGain = 7.10f;  // 小さく録れた音源を、ほかの音とそろえる
