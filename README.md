# 洋館の遺言 ― StackChan で遊ぶ洋館の謎解き

![題名、言語の選択、館の門、書斎などの画面](docs/img/overview.jpg)

**English**: *The Mansion's Will*, a story-driven escape game for M5Stack StackChan (SKU:K151), is fully playable in English. **[Install it from your browser](https://shibuta008-tech.github.io/stackchan-mansion/?lang=en)** (Chrome or Edge on a computer). Choose the language on first boot. Printable props: `props/props_en.pdf`. The lullaby is sung in Japanese, with English lyrics on the screen.

**简体中文**：《洋馆的遗言》是在 M5Stack StackChan（SKU:K151）上游玩的解谜故事，全程支持简体中文。**[用浏览器安装](https://shibuta008-tech.github.io/stackchan-mansion/?lang=zh)**（电脑上的 Chrome 或 Edge）。首次开机时选择语言。可打印的小道具：`props/props_zh.pdf`。童谣以日语演唱，屏幕上显示中文歌词。

**繁體中文**：《洋館的遺言》是在 M5Stack StackChan（SKU:K151）上遊玩的解謎故事，全程支援繁體中文。**[用瀏覽器安裝](https://shibuta008-tech.github.io/stackchan-mansion/?lang=tw)**（電腦上的 Chrome 或 Edge）。首次開機時選擇語言。可列印的小道具：`props/props_tw.pdf`。童謠以日語演唱，螢幕上顯示中文歌詞。

**한국어**: 《저택의 유언》은 M5Stack StackChan(SKU:K151)으로 즐기는 이야기형 수수께끼 게임이며, 처음부터 끝까지 한국어로 즐길 수 있습니다. **[브라우저에서 설치하기](https://shibuta008-tech.github.io/stackchan-mansion/?lang=ko)**(컴퓨터의 Chrome 또는 Edge). 처음 전원을 켤 때 언어를 고르세요. 인쇄용 소품: `props/props_ko.pdf`. 동요는 일본어로 부르며, 화면에 한국어 가사가 나옵니다.

M5Stack の [StackChan](https://docs.m5stack.com/en/StackChan)（SKU:K151）を使った、物語仕立ての謎解きです。
探偵のあなたは、父を亡くした娘の依頼で洋館を訪れます。父が最期に握っていたのは、StackChanと一枚のメモでした。
回す、横にする、逆さにする、拍手を聞かせる、顔に指で描くなど、実物の StackChan を操作して謎を解きます。

> **ネタバレ注意**：`docs/`、`props/`、`src/config.h`、`src/story.h`、`src/extra.h` には答えや仕掛けが書いてあります。
> 遊ぶ人には見せず、進行役の人だけが読んでください。

**状態**：ビルドと、PC上の仮想StackChanでの通しテストは確認済み。実機（K151）でも、すべての仕掛けを解けることと、最後の「完」まで進めることを確認しました。クリア後の「別の物語」も、8本すべて、実機で最後まで遊べることを確認しました。英語、中国語、韓国語の文は AI（Claude）が訳したもので、母語の人の確認は受けていません。直すとよい所があれば教えてください。

有志が作ったもので、M5Stack 公式の作品ではありません。

## 必要なもの

- StackChan（SKU:K151）と、データも送れる USB-C ケーブル
- StackChan に入れるときだけ、パソコンと Chrome か Edge（スマートフォンでは入れられません）
- なくても遊べる小道具：`props/props.pdf` の印刷（A4・6枚、拡大縮小なし）とはさみ。英語なら `props/props_en.pdf`、中国語なら `props/props_zh.pdf`（簡体字）か `props/props_tw.pdf`（繁体字）、韓国語なら `props/props_ko.pdf`
- 白い紙、赤いもの、青いもの。テレビなどの赤外線リモコンもあるとよい（赤と青がうまく写らないときに使う）

家の Wi-Fi、アカウント、APIキー、追加の電子部品は不要です。

## StackChan に入れる

開発ツールやコマンドは使いません。1分ほどで終わります。

1. StackChan とパソコンを、USB-C ケーブルでつなぐ
2. パソコンの Chrome か Edge で、**[インストール用のページ](https://shibuta008-tech.github.io/stackchan-mansion/)** を開く
3. 「StackChan に入れる」を押し、出てきた窓で「USB JTAG」などと書かれた行を選んで「接続」を押す
4. 終わると StackChan が自動で始まるので、画面で言語を選ぶ

新しい版にするときも、同じ手順です。続きの記録は残ります。うまくいかないときは、そのページの「困ったとき」を見てください。

StackChan に初めから入っているソフト（標準ファームウェア）は、このゲームに置き換わります。[M5Burner](https://docs.m5stack.com/en/StackChan) でいつでも元に戻せます。

改造して自分でビルドする場合は、[開発者向け](#開発者向け)を見てください。

## 準備

1. 小道具を印刷し、点線で切る
2. 操作覚書などを部屋に置く。最後の2ページ（星の紙と対応表）は途中で手に入るものなので、進行役が持っておく（詳しくは [docs/scenario.md](docs/scenario.md)）
3. 紙のメモを StackChan のそばに置き、電源を入れる
4. 遊ぶ人に「頭は指先で軽く触れるだけ」「首は手で回さない」「傾けるときは胴体を両手で持つ」と伝える。首が回されていると、「戻る」を押して机に置いたあと、首が自動で正面に戻る

## 言語

初めて電源を入れると、日本語、英語、中国語（簡体字、繁体字）、韓国語のどれで遊ぶかを選びます。選んだ言語は StackChan に保存され、次からは聞きません。タイトルの歯車か、書斎の右上の「父の書斎」→「設定」で、いつでも選び直せます。続きの記録は、言語を変えても残ります。
わらべ歌の歌声は、どの言語でも日本語です。歌詞は、選んだ言語で表示されます。

## 音量

タイトルの歯車か、書斎の右上の「父の書斎」→「設定」で、全体の音量を5段階で変えられます。歌、効果音、戦いの曲のすべてに効き、電源を切っても残ります。
いちばん下げると音が消えます。音が手がかりになる仕掛けもあるので、遊ぶときは少し上げておいてください。

## 続きから遊ぶ

書斎に入った後の進み具合は StackChan の中に自動で保存され、電源を切っても残ります。次に電源を入れると、タイトルで「続きから」と「はじめから」を選べます。
書斎の右上の「父の書斎」→「設定」→「メニューに戻る」で、途中でもタイトルに戻れます。
最後まで進むと記録は消えます。

## ヒント

困ったときは、まず紗世に尋ねてみてください。書斎の右上の「父の書斎」を押して「紗世の部屋」を選ぶと、父のメモと、書斎で一度調べた黒い手帳・タロット・念力研究について、思い当たることを話してくれます。

もっとはっきりしたヒントは、同じボタンの「設定」→「ヒント」で、いつでも開けます。次の3つがあります。

| | 内容 |
|---|---|
| ヒント1 | StackChan のセンサーの説明書。タッチ画面、頭のタッチ、照度、近接、マイク、カメラ、傾き、回転、地磁気、赤外線、NFC、LED、スピーカー、Wi-Fi を、その場で試せる。一覧は指で上下に動かす |
| ヒント2 | 操作中のガイドの切り替え（初めはオフ）。オンにすると、「スタックチャンを操作する」の画面で、感じ取った動きや音が印になって出る。文字の説明は出ない |
| ヒント3 | [解答動画](https://youtu.be/ikwDjkgHDbs)（ネタバレ注意）の QR コード |

動画を替えるときは、`src/config.h` の `kAnswerUrl` を新しい動画の URL にしてください。QR コードは自動で作り直されます。

## 別の物語（クリア後の追加シナリオ）

「洋館の遺言」を最後まで進めると、追加コンテンツの案内が出て、タイトルの左上で「別の物語」を選べるようになります。人が考えたシナリオと見比べるために、4つの AI が2本ずつ書いた、8本の短い物語です。右上の「1/2」で、残りの4本に切り替わります。どれも洋館とはつながりがなく、印刷する小道具もいりません。

1枚目は、和やかな話です。

| | 星くず郵便局の夜勤 | ０時を配達します | あまやどり駅の さいごのきっぷ | きみは天気、ぼくは船 |
|---|---|---|---|---|
| 書いた AI | Claude | ChatGPT | Gemini | Muse（Meta AI） |
| 話 | 銀河のはずれの郵便局で、届かない手紙を夜明けまでに届ける | 予定が一秒も空いていない町に、空っぽの０時を届ける | 雨の日だけ現れる無人駅で、眠っている最終列車を呼ぶ | 朝の食卓の海で、臆病な紙の船の船長を、天気係として助ける |
| 仕掛け | 5つと、最後の返事 | 5つ | 5つ | 5つ |
| 使うもの | マイク、近接、傾き、回転、地磁気、画面 | 照度、マイク、頭のタッチ、回転、近接、画面 | NFC、カメラ、マイク、赤外線、画面 | 頭のタッチ、カメラ、傾き、マイク、近接 |

2枚目は、影のある話です。めでたしでは終わりません。「ノックのあとで」はこわい話なので、苦手な人や小さな子は避けてください（血の描写や、急に大きな音で驚かせる場面はありません）。

| | 消灯係 | 十二戸 | ノックのあとで | 音量だけ、覚えている |
|---|---|---|---|---|
| ジャンル | 社会派 | 因習村 | ホラー | 切ない話 |
| 書いた AI | Claude | ChatGPT | Gemini | Muse（Meta AI） |
| 話 | 電気の足りない町で、毎晩ひとつ、点数の低い家の灯りを消す | 地図にない村で、家の数を確かめる儀式に立ち会う | 深夜2時、鳴っていないのに点いた玄関のモニターを見る | 出ていった人の部屋で、言葉のない記録をたどる |
| 仕掛け | 5つと、最後の問い | 5つ | 5つ | 5つと、最後の記録 |
| 使うもの | 傾き、画面、カメラ、マイク、照度 | 頭のタッチ、カメラ、傾き、マイク、近接 | 照度、頭のタッチ、画面、傾き、カメラ | 照度、マイク、傾き、近接、カメラ |

- 筋、セリフ、仕掛けの案は、それぞれの AI が別々に考えました。そのあと、Claude と ChatGPT は互いの案を読んで意見を出し合い、Gemini と Muse は Claude の意見を受けて直しています。元の案と直した所は [星くず郵便局の夜勤](docs/extra/post_office_by_claude.md)、[０時を配達します](docs/extra/midnight_by_chatgpt.md)、[あまやどり駅の さいごのきっぷ](docs/extra/rain_station_by_gemini.md)、[きみは天気、ぼくは船](docs/extra/table_sea_by_muse.md)、[消灯係](docs/extra/lights_out_by_claude.md)、[十二戸](docs/extra/twelve_houses_by_chatgpt.md)、[ノックのあとで](docs/extra/after_the_knock_by_gemini.md)、[音量だけ、覚えている](docs/extra/only_the_volume_by_muse.md)、AI に渡した条件は [1回目](docs/extra/brief.md) と [2回目](docs/extra/brief_dark.md) にあります（**ネタバレあり**）
- 「あまやどり駅」では、交通系 IC カード、赤・青・白のもの、テレビなどのリモコンを使います。なければ、どれも画面の操作で代えられます。カードの番号や残高は使いません
- プログラムと、英語・中国語・韓国語への翻訳は、どれも Claude が担当しました
- 操作中は、封筒の印で手紙やセリフを読み返せ、電球の印でヒントを2つまで読めます。2つとも読むと「画面で操作する」が出て、センサーを使わずに画面だけで解けます
- 途中でやめても、仕掛けを1つ解くごとに保存した所から続けられます。洋館の「続きから」の記録には影響しません
- 洋館を終えていなくても選べるようにするには、`src/config.h` の `kExtrasOpen` を `true` にします

## 変更するには

| 変えたいもの | ファイル |
|---|---|
| ダイヤルの後の写真の文、正体、戦い、結びの文章 | `src/story.h` |
| 言語ごとの文 | `src/story.h`。`{日本語, 英語, 簡体字, 繁体字, 韓国語}` の順に並べて書く。メモ、念力研究、引き出しの紙は、言語ごとに別の配列（英語は名前の最後に `En`、簡体字は `Zh`、繁体字は `Tw`、韓国語は `Ko`）。短い表示の一部は `src/game.cpp` の `tr(日本語, 英語, 簡体字, 繁体字, 韓国語)` |
| 中国語と韓国語の書体 | `src/font_han.h`。使う字だけが入っているので、中国語か韓国語の文（`src/story.h`、`src/extra.h` など）を変えたら `python3 tools/make_font_han.py M5GFXのフォルダ` で作り直す。足りない字があると、下のテストが知らせる |
| 別の物語の文（5つの言語） | `src/extra.h`、2枚目の4本は `src/extra_dark.h` |
| 別の物語の仕掛け | `src/extra_play.h`、2枚目の4本は `src/dark_play.h`。感度は `src/config.h` の「別の物語」 |
| センサーの説明書 | `src/story.h` の `kSensors` |
| Wi-Fi でスマートフォンに見せるページ | `src/page.h` |
| 操作中のガイドの印 | `src/game.cpp` の `drawGuide` |
| 解答動画の URL | `src/config.h` の `kAnswerUrl` `kAnswerReady` |
| 戦いの敵の絵 | `src/sprite.h` |
| 戦いで「こうげき」を何回選ぶと倒せるか | `src/config.h` の `kBattleHits` |
| 叩く回数、暗さ、音量などの感度 | `src/config.h` |
| セリフ、人物名、わらべ歌、引き出しの紙、3Dメガネ、念力研究、品を初めて選んだときの解説 | `src/story.h`（人物名は `tools/make_props.py` にもある） |
| 答え、LED の光り方 | `src/config.h` |
| 場面・人物・品物の絵 | `assets/img/`（下の「絵を替える」を参照） |
| 書斎の品の位置と名札 | `src/rooms.h` |
| 迷路の形 | `src/game.cpp` の `kMaze` |
| 星とみなす基準 | `src/star.h` |
| 白・赤・青とみなす基準 | `src/color.h` |
| 首の正面の位置（戻ったときに少し横を向く場合） | `src/config.h` の `kNeckFrontYaw` `kNeckFrontPitch` |
| カセットテープの音源 | `assets/warabe.mp3`（下の「音源を替える」を参照） |
| 起動時の動画 | `assets/opening.bin`（`python3 tools/make_opening.py 動画.mp4` で作る。白地に黒で描く数秒の動画向き。絵は画面の真ん中に小さく出る。音は入らない） |
| 書斎の猫 | 手がかりが3つになって書斎に戻ると、一度だけ起きる（`src/cat_play.h`）。絵、鳴き声、物音は `python3 tools/make_cat.py 動画.mp4 物音.m4a` で作る。首の震えは `src/hal_stackchan.cpp` の `kShake`（左右に約3度） |
| 始まりの仕事の話 | `src/story.h` の `kErrands`。始めるたびに1つ選ばれる。書き足せば、そのまま増える |
| 始まりの電話 | 呼び出し音は `src/phone_play.h` が計算で作る。大きさは `src/config.h` の `kRingLevel` |
| 題名の画面の奥行きと雷 | 絵は `assets/title.bin`（`node tools/make_title.mjs 原画.jpg` で作る。切り分ける線は今の絵に合わせてある）。ずれる量、傾きの効き方、雷の間隔と音の大きさは `src/config.h` の `kTitle…` `kThunder…` |
| 起動音 | `assets/chime.wav`（`python3 tools/make_chime.py` で作る。鳴らす時刻は `src/game.cpp` の `kChimeAt`） |
| 戦いの曲 | `assets/battle.mid`（下の「戦いの曲を替える」を参照）。大きさは `src/config.h` の `kBgmLevel` |
| 音量の5段階と、初めの音量 | `src/config.h` の `kVolumes` `kVolumeDefault` |
| 絵柄 | `tools/icons.py` |

`tools/`、わらべ歌、手帳、金庫の銘板、引き出しの紙の文章を変えたら次を実行し、`props/props.html`、`props_en.html`、`props_zh.html`、`props_tw.html`、`props_ko.html` をブラウザで開いて PDF に印刷し直します。

```bash
python3 tools/icons.py
```

```bash
python3 tools/make_props.py
```

### 絵を替える

[ffmpeg](https://ffmpeg.org/) を入れてから次を実行すると、手持ちの絵を StackChan の画面用（320×240 の JPEG）に変換します。

```bash
python3 tools/make_image.py 絵のファイル study
```

最後の名前は、次のどれかです。変換したあと、書き込み直します。

| 場面 | 名前 | 位置が変わったときに合わせるところ |
|---|---|---|
| 部屋 | `study`（全体） `desk`（机の上） `shelf`（本棚） | `src/rooms.h` |
| 品物 | `tape` `note` `tarot` `safe` `glasses` `book`（閉じた本） `book_open`（開いた本） `toy`（木箱） `key` `drawer` `drawer_open` | `src/game.cpp` の `tickTape` など、それぞれの画面 |
| 館に着くまで | `mansion`（題名） `phone`（始まりの事務所と電話） `phone_off`（受話器を取った後） `road`（丘の道） `intercom` `door`（扉を開ける娘） `stackchan`（机の上の StackChan とメモ） | 呼び鈴のボタンは `src/game.cpp` の `kBellX` `kBellY` |
| 紗世を名乗る女 | `saya` `saya_sad` `saya_plea` `shadow`（後ろ姿） `villain` `villain_knife` | なし |
| ダイヤルの後 | `photo`（本物の紗世） `map` `hall`（静まった部屋） `device`（手の中の StackChan） `fog`（霧の道） | 地図の道と印は `src/game.cpp` の `drawMap` |
| 星くず郵便局の夜勤 | `post` `post_inside` `post_dawn` `sky`（凧の空） `field`（草原） `whale` `whale_sleep`（目を閉じたくじら。同じ構図にする） `iron_star` | `src/extra_play.h` |
| ０時を配達します | `city` `city_sleep`（明かりの消えた町。同じ構図にする） `hill`（丸い窓） `water` `train` `roads`（丸い地図） `boat` | `src/extra_play.h` の `kClockX` `kSunX` `kWater` `kSeatX` `kMapX` など |
| あまやどり駅の さいごのきっぷ | `station` `gate`（改札） `signal`（3つのランプは消えている） `frogs` `crossing`（踏切。明かりは消えている） `rail_map`（何も書いていない地図） `trolley` `station_clear`（雨上がり） | `src/extra_play.h` の `kGateLampX` `kLampX` `kPuddleX` `kAlarmX` `kMarkAt` `kMarkArt` |
| きみは天気、ぼくは船 | `sea` `pocha`（帆を閉じたポチャ） `pocha_open`（帆を開いたポチャ。同じ構図にする） `shallow`（浅瀬。`pocha_open` と同じ構図にする） `bridge` `steam` `steam_way`（湯気が晴れた絵。同じ構図にする） `harbor`（閉まった戸） `breakfast` | `src/extra_play.h` の `kSailEnd` `kBoatX` `kDoorL` など |
| 紙 | `paper`（父のメモ、手帳、引き出しの紙で共用） | `src/game.cpp` の `drawPaper` |

部屋の絵は、下から約36ドットがボタンで隠れます。会話の場面では、下から104ドットが文章の欄になります。どのページにどの絵を出すかは `src/story.h` で決めています。文字は絵に入れず、名札として上から重ねています。
いまの絵は Google Flow（Nano Banana 3 と 2.1）で生成したものです。差し替えて公開するときは、配ってよい絵だけを入れ、下の「ライセンス」と `assets/README.md` の表記も合わせて直してください。
`assets/img/draft/` の SVG は、最初に使っていた手描きの仮の絵です。

### 音源を替える

[ffmpeg](https://ffmpeg.org/) を入れてから次を実行すると、手持ちの音源から `assets/warabe.mp3` と `src/song.h`（長さと音量）を作ります（1分以内が目安）。
48kbps 以下のモノラルの mp3 は音を変えずに使い、ほかは 32kbps のモノラルに変換します。小さく録れた音源は、再生するときに音量をそろえます。

```bash
python3 tools/make_song.py 歌の音源.mp3
```

そのあと、歌詞が切り替わる時刻（`src/story.h` の `kSong`、ミリ秒）を音源に合わせて書き込み直します。
公開するときは、配ってよい音源だけを入れ、`src/story.h` の `kSongCredit`、`assets/README.md`、下の「ライセンス」の表記も音源に合わせて直してください。

### 戦いの曲を替える

`assets/battle.mid` を作曲ソフトで書き替えてから、次を実行して書き込み直します。

```bash
python3 tools/make_bgm.py
```

- 使うのは、チャンネル 1（メロディ）、2（ハモり）、3（ベース）、10（ドラム）だけです。1つのチャンネルで同時に鳴るのは1音です
- マーカー `loopStart` と `loopEnd` の間を繰り返します
- 音色は `src/synth.h` で作っています。パソコンで聴く音とは変わります

## 実機での調整

`pio device monitor` で、判定に使った値が見られます。

| 表示 | 調整する値 |
|---|---|
| `camera ok=… mean=… dev=…` | `kCameraMinMean` `kCameraMinDev` |
| `clap rms=… noise=…` | `kClapMinRms` |
| `motion cells=… progress=…` | `kMotionCellDiff` `kMotionCells` `kMotionGoal` |
| `voice rms=… noise=…` | `kVoiceMinRms` `kVoiceOverNoise` `kVoiceChunks` |
| `bright=…` `knock … light=…` | `kDarkRatio` |
| `beat 2/3 claps=… rms=…` | `kRhythmMinRms` `kRhythmSlackMs` `kBeats` |
| `turn R yaw=…` | `kSafeSnapDeg` |
| `white s=… v=…` | `src/color.h` の `isWhite`、`kWhiteGoal` |
| `color red=…% blue=…%` | `src/color.h` の `isRed` `isBlue`、`kColorShare` `kColorLooks` |
| `signal sees …`（あまやどり駅の信号機。0=赤、1=青、2=白） | `kColorShare` `kColorLooks` `kPaleBlue` |
| `frogs … …`（あまやどり駅の拍手。間の長さ、ミリ秒） | `kRhythmMinRms` `kClapOverNoise`、`src/extra_play.h` の `frogBeatOk` |
| `remote` | `kRemoteMarks` |
| `light=… base=…` | `kTarotLight` |
| `neck warning moved=…` `neck moved=…`（0.1度単位） | `kNeckDeg` `kNeckTouchDeg` |
| `neck home done=左右,上下` | `kNeckFrontYaw` `kNeckFrontPitch` |
| `star no size=… bend=…` | `src/star.h` の `kMinSize` `kMaxBend` など |
| `glow hides v=…` | `kNearFelt` `kNearTouch` `kGlowSudden` |
| `sway … after …`（ミリ秒） | `kSwayDeg` `kSwayFastMs` |
| `eclipse lux=…/…` | `kShadeRatio` `kLightAgain` `kEclipseMinLux` |
| `seat … of …` | 頭の3か所に触れた長さ。`src/extra_play.h` |

センサーが反応しないときは、画面の右上を3秒押し続けると次の場面へ進めます（迷路と顔の画面では効かないので、書斎に戻ってから）。

## プライバシー

マイクは音量だけを調べ、声の内容は扱いません（「別の物語」で息や返事、だんだん小さくなる声を聞くときも同じです。「音量だけ、覚えている」の最後に残すのも、8秒間の音の大きさだけで、電源を切ると消えます）。カメラの映像は、表示と、動きや色の検知にだけ使います。赤外線は、信号が届いたかどうかだけを調べ、中身は扱いません。NFC は、カードがあるかどうかと種類（タイプA・タイプB・FeliCa）だけを表示し、番号や残高などの中身は使いません。どれも保存・送信しません。保存するのは、選んだ言語、音量、ゲームの進み具合（「別の物語」と、「消灯係」の最後の答えを含む）、部屋の明るさ、カメラとマイクが使えたかどうかだけで、StackChan の外には出ません。

ヒント1の「Wi-Fi」を開いている間だけ、StackChan 自身が Wi-Fi の電波を出します。1つ目の QRコードでスマートフォンをつなぎ、2つ目の QRコードで「接続完了」のページを開きます。インターネットや家の Wi-Fi にはつながりません。合い言葉は開くたびに変わり、「戻る」か「次へ」を押すと電波を止めます。スマートフォンに「インターネットに接続されていません」と出たら、そのまま接続を続けてください。それでもページが開かないときは、モバイルデータ通信を一時的に切ってください。

## 開発者向け

### ビルドして書き込む

[PlatformIO](https://platformio.org/) を入れ、`platformio.ini` のあるフォルダで次を実行します。初回は、必要なライブラリのダウンロードに時間がかかります。書き込みに失敗するときは、底面の RST ボタンを3秒押してダウンロードモードにしてください。

```bash
pio run -t upload
```

### インストール用のページ

ページの元は `web/` にあります。ビルドしたあと、次を実行すると、配る一式が `site` フォルダにできます。これを `gh-pages` ブランチに置くと公開されます。

```bash
python3 tools/make_installer.py site
```

`test/install_test.mjs` で、ページと同じ処理を使って、つないだ StackChan に書き込む試験ができます。

### テスト

ゲーム（`src/game.cpp`）はハードウェア（`src/hal.h`）と分離してあり、PC でも動きます。
`test/run.sh` が、カメラとマイクの有無4通りと早送りを自動で遊び、すべての仕掛けを解きます（SDL2 が必要）。同じテストを、日本語、英語、簡体字、繁体字、韓国語で1回ずつ通します。

```bash
M5GFX_DIR=/path/to/M5GFX test/run.sh
```

`demo/star/` は、画面に指で描いた星を見分ける部分だけを試すデモです。そのフォルダで `pio run -t upload` を実行すると動きます（本編は上書きされます）。
`test/strokes.txt` と `test/colors.txt` は、実機で指で描いた線と、カメラで測った色の記録です。

## ライセンス

プログラムは、AI（Claude）を使って作りました。

プログラムと文章、図は [MIT](LICENSE)。
**カセットテープの歌（`assets/warabe.mp3`）は MIT の対象外**です。
書斎の物音（`assets/bang.wav`）も、制作者が自分で録音した音で、MIT の対象外です。

### mp3 の再生

歌の再生には、Arduino-ESP32 に入っている Helix MP3 デコーダー（[esp-libhelix-mp3](https://github.com/chmorgan/esp-libhelix-mp3)、RealNetworks の RPSL/RCSL）を使います。このリポジトリには入っていませんが、ビルドしたファームウェアには組み込まれます。ファームウェアの形で配るときは、その使用条件も確かめてください。

### 中国語と韓国語の書体

`src/font_han.h` は、M5GFX に入っている [/efont/](http://openlab.ring.gr.jp/efont/) の書体の一部です。MIT ではなく、ファイルの先頭に書いた使用条件（BSD 形式）に従います。著作権表示を消さずに配布してください。

### 絵（AI 生成）

`assets/img/` の JPEG 97枚は、**Google Flow（Nano Banana 3 と 2.1）で生成した AI 画像**を、画面用に縮めたものです。人が描いた絵や、実在の人の写真として紹介しないでください。登場人物は写真のように見えますが、すべて AI が作った架空の人物です。
再配布するときも、AI で生成した絵だと分かるようにしてください（[Google 利用規約](https://policies.google.com/terms?hl=ja&gl=JP)、2026年12月31日に確認）。

### 別の物語の文章（AI 生成）

「星くず郵便局の夜勤」は Claude、「０時を配達します」は ChatGPT、「あまやどり駅の さいごのきっぷ」は Gemini、「きみは天気、ぼくは船」は Meta AI の Muse が書いた文章です。2枚目の「消灯係」は Claude、「十二戸」は ChatGPT、「ノックのあとで」は Gemini、「音量だけ、覚えている」は Muse が書きました。人が書いたものとして紹介しないでください。

### 歌

**Made with [ElevenMusic](https://elevenmusic.io/)**

歌詞は本作のために書いたもので、曲と歌声は ElevenMusic の無料プランで生成した AI 音楽を編集したものです。
使う人は、次の条件を守ってください（[ElevenMusic 利用規約](https://elevenmusic.io/terms-of-use) 第1条(b)、2026年12月31日に確認）。

- 商用で使うときは、「Made with ElevenMusic」を見やすい場所に表示する
- Spotify や Apple Music などの音楽配信サービスには登録しない

### 戦いの曲

`assets/battle.mid` は、AI（Claude）がこの作品のために作った曲です。プログラムと同じ [MIT](LICENSE) で使えます。

### プログラム

使用ライブラリは [M5Unified](https://github.com/m5stack/M5Unified) 、[M5GFX](https://github.com/m5stack/M5GFX)、
NFC 用の [M5Unit-NFC](https://github.com/m5stack/M5Unit-NFC) と、それが使う M5UnitUnified・M5Utility・M5HAL（いずれも MIT。
同梱フォントなどの個別の条件は M5GFX を参照）。頭タッチと LED の初期設定値は
[StackChan-BSP](https://github.com/m5stack/StackChan-BSP)（MIT）を参考にしました。
