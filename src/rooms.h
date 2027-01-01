// 書斎の3つの画面（部屋全体・机の上・本棚）。絵を差し替えて物の位置が変わったら、ここの座標を合わせる。
// 絵は assets/img の JPEG（320x240）。tools/make_image.py で変換する。下の36ドットはボタンで隠れる
#pragma once
#include "game.h"
#include "hal.h"
#include "story.h"

struct Spot {
    game::Scene to;      // 触れたときに開く画面
    Tr label;
    int x, y, w, h;      // 触れると反応する範囲
    int labelX, labelY;  // 名札の中心
};
struct Room {
    game::Scene scene;
    Tr title;
    hal::Picture picture;
    Spot spots[4];       // 使わない分は label が空
};
constexpr Room kRooms[] = {
    {game::Scene::Study, {"父の書斎", "The study", "父亲的书房", "父親的書房", "서재"}, hal::Picture::Study, {
        {game::Scene::Shelf, {"本棚", "Bookcase", "书架", "書架", "책장"}, 0, 30, 94, 172, 46, 187},
        {game::Scene::Desk, {"机の上", "Desk", "书桌", "書桌", "책상"}, 96, 97, 132, 50, 150, 120},
        {game::Scene::Drawer, {"引き出し", "Drawer", "抽屉", "抽屜", "서랍"}, 96, 148, 132, 54, 161, 180},
        {game::Scene::Safe, {"古い金庫", "Old safe", "旧保险柜", "舊保險箱", "낡은 금고"}, 230, 104, 84, 98, 268, 187},
    }},
    {game::Scene::Desk, {"机の上", "Desk", "书桌", "書桌", "책상"}, hal::Picture::Desk, {
        {game::Scene::Tape, {"カセット", "Cassette", "磁带", "錄音帶", "카세트"}, 42, 42, 112, 72, 97, 107},
        {game::Scene::Note, {"黒い手帳", "Black notebook", "黑色手账", "黑色手帳", "검은 수첩"}, 180, 30, 98, 106, 229, 120},
        {game::Scene::Tarot, {"タロット", "Tarot", "塔罗牌", "塔羅牌", "타로"}, 32, 116, 130, 88, 97, 193},
        {game::Scene::Glasses, {"3Dメガネ", "3D glasses", "3D眼镜", "3D眼鏡", "3D 안경"}, 166, 138, 128, 66, 230, 148},
    }},
    {game::Scene::Shelf, {"本棚", "Bookcase", "书架", "書架", "책장"}, hal::Picture::Shelf, {
        {game::Scene::Book, story::kBookTitle, 146, 32, 80, 86, 186, 104},
        {game::Scene::Toy, {"木箱", "Wooden box", "木箱", "木箱", "나무 상자"}, 20, 122, 98, 82, 69, 131},
    }},
};
