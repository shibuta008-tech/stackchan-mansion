// ヒント1の Wi-Fi で、スマートフォンのブラウザに見せるページ。外のファイルは読み込まない
#pragma once
#include "lang.h"

#define PAGE(code, title, text) R"HTML(<!DOCTYPE html>
<html lang=")HTML" code R"HTML(">
<head>
<meta charset="utf-8">
<meta name="viewport" content="width=device-width, initial-scale=1">
<title>)HTML" title R"HTML(</title>
<style>
body { margin: 0; min-height: 100vh; display: flex; flex-direction: column; align-items: center;
       justify-content: center; gap: 28px; background: #101216; color: #eee8da; font-family: sans-serif;
       text-align: center; padding: 24px; box-sizing: border-box; }
h1 { margin: 0; font-size: 32px; color: #4ad082; }
p { margin: 0; font-size: 17px; line-height: 1.8; }
.body { width: 200px; height: 160px; border-radius: 22px; background: #d6d8dc; padding: 14px; box-sizing: border-box; }
.face { width: 100%; height: 100%; border-radius: 12px; background: #000; position: relative; }
.face i { position: absolute; background: #fff; }
.eye { width: 12px; height: 12px; border-radius: 50%; top: 44px; }
.left { left: 42px; }
.right { right: 42px; }
.mouth { width: 50px; height: 4px; left: 61px; top: 82px; }
</style>
</head>
<body>
<div class="body"><div class="face"><i class="eye left"></i><i class="eye right"></i><i class="mouth"></i></div></div>
<h1>)HTML" title R"HTML(</h1>
<p>)HTML" text R"HTML(</p>
</body>
</html>
)HTML"

constexpr Tr kConnectedPage = {
    PAGE("ja", "接続完了", "スタックチャンとつながりました。<br>本体の「戻る」を押すと、接続が切れます。"),
    PAGE("en", "Connected", "You are connected to StackChan.<br>Press Back on StackChan to disconnect."),
    PAGE("zh-CN", "连接完成", "已与StackChan连接。<br>按下机身屏幕上的“返回”，即可断开连接。"),
    PAGE("zh-TW", "連線完成", "已與StackChan連線。<br>按下機身螢幕上的「返回」，即可中斷連線。"),
    PAGE("ko", "연결 완료", "StackChan과 연결되었습니다.<br>기기 화면의 “뒤로”를 누르면 연결이 끊어집니다."),
};
#undef PAGE
