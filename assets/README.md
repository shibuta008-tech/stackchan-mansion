# warabe.mp3

**Made with [ElevenMusic](https://elevenmusic.io/)**

ElevenMusic の無料プランで生成した AI 音楽を編集したものです。このリポジトリの MIT ライセンスの対象外です。

- 商用で使うときは、「Made with ElevenMusic」を見やすい場所に表示してください
- Spotify や Apple Music などの音楽配信サービスには登録しないでください

根拠：[ElevenMusic 利用規約](https://elevenmusic.io/terms-of-use) 第1条(b)（2026年12月31日に確認）

# opening.bin

電源を入れたときに流す3秒の動画（スプレー文字の「Stack」）です。**Google の生成 AI で作られた動画**（元のファイルに Google の C2PA 署名あり）を、`tools/make_opening.py` で白黒16段階に変換し、画面の真ん中に収まる大きさに縮めました。元の動画の音は入れていません。

# title.bin

題名の画面の絵です。`img/mansion.jpg` と同じ原画（AI 生成）を、`tools/make_title.mjs` で空、洋館、門、手前の木の4枚に分けたものです。条件は `img` の絵と同じです。雷鳴はプログラムが計算で作っています。

# cat.bin、meow.wav

書斎に現れる猫の動画と鳴き声です。**Google Flow（絵は Nano Banana 3、動画と音は Omni 1.2 Flash）で生成した AI の動画**を、`tools/make_cat.py` で縮めました。条件は `img` の絵と同じです。

# bang.wav

猫が現れる前の物音です。制作者が自分で録音した音を、`tools/make_cat.py` で、本体のスピーカーで聞こえるように整えました。このリポジトリの MIT ライセンスの対象外です。

# chime.wav

起動音です。`tools/make_chime.py` が計算で作った音で、プログラムと同じ MIT ライセンスです。

# img/

ここにある JPEG 97枚（場面、人物、品物の絵）は、**Google Flow（Nano Banana 3。探偵の後ろ姿・手・写真・机の上の StackChan の5枚と、「別の物語」のうち15枚は Nano Banana 2.1）で生成した AI 画像**を 320×240 に縮めたものです（2026年12月31日〜2027年1月2日に作成）。
人が描いた絵として紹介しないでください。

絵を足すときに画風をそろえるための、共通の指示文：

> Hand-painted 2D mystery adventure game background, bold dark ink outlines, simplified large shapes, clean cel shading, limited palette of dark walnut brown, deep navy, muted teal and warm amber, low detail density, clearly readable when shrunk to 320x240 pixels. The bottom 15 percent is plain and dark. No people, no writing of any kind.

人物が出る絵では「No people」を外し、人物だけを実写風、背景を絵にするよう頼んでいます（photorealistic live-action person composited in front of the illustrated background）。
**写真のように見えますが、実在の人ではありません。** 次の見た目を書き添えました。

- 紗世を名乗る女：黒く長いまっすぐな髪、深紅の立ち襟の服、黒いショール。1枚目を参照画像にして、表情違いを作る
- 写真の紗世：明るい茶色の短い髪、白い服に青いカーディガン。昼の庭

## 「別の物語」の64枚

8つの物語の違いが絵でも分かるよう、画風を分けています。

- 星くず郵便局の夜勤（`post` `post_inside` `post_dawn` `sky` `field` `whale` `whale_sleep` `iron_star`）：絵本のような、不透明水彩（gouache）の手塗り風
- ０時を配達します（`city` `city_sleep` `hill` `water` `train` `roads` `boat`）：レトロな未来の絵本。丸い形と平らな色（retro-futuristic picture book illustration, clean flat rounded geometric shapes）
- あまやどり駅の さいごのきっぷ（`station` `gate` `signal` `frogs` `crossing` `rail_map` `trolley` `station_clear`。Nano Banana 3）：紙とフェルトと木で作った、小さな模型の写真風（handmade miniature diorama photographed for a stop-motion film, made of cut paper, felt and painted balsa wood）
- きみは天気、ぼくは船（`sea` `pocha` `pocha_open` `shallow` `bridge` `steam` `steam_way` `harbor` `breakfast`。Nano Banana 3）：クレヨンと色鉛筆の絵本（children's picture book illustration in wax crayon and soft colored pencil on rough textured paper）
- 消灯係（`office` `form` `window` `town` `counter` `slip` `home` `ledger`。Nano Banana 3）：黒に灯りの黄色を一色だけ足した木版画（bold woodcut print illustration, pure black ink on off-white paper with exactly one extra color, a warm lamp yellow）
- 十二戸（`valley` `altar` `homes` `lattice` `tags` `assembly` `border` `valley_night`。Nano Banana 3）：くすんだ緑と土の色の、不透明水彩の民話の絵（somber folk-mystery illustration, painterly gouache with matte texture）
- ノックのあとで（`entry` `corridor` `lock` `handle` `mist` `pale` `tall` `behind`。Nano Banana 3）：紺と黒の、ざらついた版画ふう
- 音量だけ、覚えている（`room` `beam` `chair` `wall` `lying` `hand` `exit` `left`。Nano Banana 3）：灰青色と生成りの、平たい切り絵の影絵（flat cut-paper silhouette illustration, palette of blue-grey and warm ecru only）

`whale_sleep` と `city_sleep` は、それぞれ `whale` と `city` を参照画像にして、目や明かりだけを変えたものです。`pocha_open` は `pocha`、`steam_way` は `steam` を、同じようにして変えました。

`draft/` は、最初に使っていた仮の絵（SVG）です。
