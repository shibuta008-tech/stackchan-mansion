#pragma once
// 戦いの場面に出る「にせのサヨ」のドット絵。1文字が1ドット。
//   H 髪  S 肌  E 目  R 口  D 服  d 服の影  K 刃  G 柄  . 透明
constexpr int kEnemyW = 24, kEnemyH = 26;
constexpr const char* kEnemy[kEnemyH] = {
    "........HHHHHHHH........",
    "......HHHHHHHHHHHH......",
    ".....HHHHHHHHHHHHHH.....",
    ".....HHHSSSSSSSSHHH.....",
    "....HHHSSSSSSSSSSHHH....",
    "....HHSEESSSSSSEESHH....",
    "....HHSSEESSSSEESSHH...K",
    "....HHSSSSSSSSSSSSHH..KK",
    "....HHHSSSSRRSSSSHHH..KK",
    "....HHHHSSRRRRSSHHHH..KK",
    "....HHHHHSSSSSSHHHHH..KK",
    "....HHHHHHSSSSHHHHHH..KK",
    "....HHHDDDDSSDDDDHHH..KK",
    "...HHHDDDDDDDDDDDDHHH.KK",
    "...HHDDDDDDDDDDDDDDHHGGG",
    "...HHDDdDDDDDDDDdDDSSSSG",
    "...HHDDdDDDDDDDDdDDSSSG.",
    "...HHDDddDDDDDDddDDDSS..",
    "....HDD.dDDDDDDd.DD.....",
    "....HSS.dDDDDDDd........",
    "....SSS.DDDDDDDD........",
    ".......DDDDDDDDDD.......",
    "......DDDdDDDDdDDD......",
    ".....DDDDdDDDDdDDDD.....",
    ".....DDDdDDDDDDdDDD.....",
    "....DDDDdDDDDDDdDDDD....",
};
