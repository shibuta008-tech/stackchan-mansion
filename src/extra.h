// 「洋館の遺言」を最後まで進めると遊べる、AI が書いた3つの物語の文。
// {日本語, 英語, 簡体字, 繁体字（台湾）, 韓国語} の順。長さの決まりは story.h と同じ。
// Claude 版の元の案は docs/extra/post_office_by_claude.md、ChatGPT 版は docs/extra/midnight_by_chatgpt.md、
// Gemini 版は docs/extra/rain_station_by_gemini.md。ChatGPT 版と Gemini 版の日本語は、それぞれが書いたものを一字も変えていない。
#pragma once

#include "story.h"

namespace extra {

// 仕掛けの種類。動きは src/extra_play.h
enum class Play { Kite, Glow, Whale, Star, Warm, Reply, Eclipse, Rain, Train, Road, Boat,
                  Gate, Signal, Frogs, Crossing, Line };

struct Trial {
    Tr name;             // 棚に並ぶ宛名（Claude 版だけ）
    const Page* before;  // 手がかり。操作の画面から読み直せる
    int befores;
    Play play;
    Tr hints[2];
    const Page* after;
    int afters;
};

struct Tale {
    Tr title;
    const char* author;
    Tr guide;            // 案内役の名前。ヒントを話す
    Pic cover;
    const Page* opening;
    int openings;
    const Trial* trials;
    int count;           // 仕掛けの数。Claude 版は、最後の返事も1つと数える
    int shelf;           // 初めのいくつを、棚から好きな順に選べるか。0 なら順番どおり
    const Page* ending;
    int endings;
};

// ---------------------------------------------------------------- Claude 版
namespace post {
#define NARR {"", "", "", "", ""}
#define GOGO {"五号", "Number Five", "五号", "五號", "5호"}
#define LETTER {"手紙", "Letter", "信", "信", "편지"}

constexpr Page kOpening[] = {
    {NARR, {"銀河のはずれに、\n小さな郵便局がある。\n窓の外は、いつも夜だ。", "At the edge of the galaxy\nstands a tiny post office.\nIt is always night outside.", "在银河的尽头，\n有一间小小的邮局。\n窗外永远是黑夜。", "在銀河的盡頭，\n有一間小小的郵局。\n窗外永遠是黑夜。", "은하의 끝자락에\n작은 우체국이 있다.\n창밖은 언제나 밤이다."}, Pic::Post},
    {NARR, {"あなたは今夜だけの局員。\n机には、前の局長の\n書き置きがあった。", "You are the clerk, for tonight only. On the desk lies a note from the old postmaster.", "你是只值今晚的局员。\n桌上放着\n前任局长的留言。", "你是只值今晚的局員。\n桌上放著\n前任局長的留言。", "당신은 오늘 밤만의 직원.\n책상에는 전 국장의\n메모가 있었다."}, Pic::PostInside},
    {{"局長", "Postmaster", "局长", "局長", "국장"}, {"届かない手紙が五通ある。\n夜明けまでに、頼む。\n宛名は五号が読む。", "Five letters lie undelivered.\nSee to them by dawn.\nNumber Five reads the names.", "有五封信送不出去。\n天亮之前，拜托了。\n收信人由五号来念。", "有五封信送不出去。\n天亮之前，拜託了。\n收信人由五號來念。", "못 전한 편지가 다섯 통.\n동트기 전까지 부탁하네.\n이름은 5호가 읽는다."}, Pic::PostInside},
    {GOGO, {"五号です。\n仕分けの係です。\n手は、ありません。", "I am Number Five.\nI sort the mail.\nI have no hands.", "我是五号。\n负责分拣。\n我没有手。", "我是五號。\n負責分揀。\n我沒有手。", "5호입니다.\n분류 담당입니다.\n손은 없습니다."}, Pic::PostInside},
    {GOGO, {"なので今夜は、\nあなたの手を\n貸してください。", "So for tonight,\nplease lend me\nyours.", "所以今晚，\n请把您的手\n借给我。", "所以今晚，\n請把您的手\n借給我。", "그러니 오늘 밤은\n당신의 손을\n빌려주세요."}, Pic::PostInside},
};

constexpr Page kKite[] = {
    {GOGO, {"宛名を読みます。\n「かたちのない ひとへ」\n……だれでしょう。", "The name says: To the one with no shape. I wonder who that is.", "我来念收信人。\n“致没有形状的人”\n……会是谁呢。", "我來念收信人。\n「致沒有形狀的人」\n……會是誰呢。", "이름을 읽겠습니다.\n「모양이 없는 분께」\n......누구일까요."}, Pic::PostInside},
    {LETTER, {"落ちた凧より。\n怒っていません。", "From a fallen kite.\nI am not angry.", "落下的风筝敬上。\n我没有生气。", "落下的風箏敬上。\n我沒有生氣。", "떨어진 연으로부터.\n화나지 않았어요."}, Pic::Sky},
    {LETTER, {"風がやんでから、\nずっと地面にいます。\nまた、背中を押して。", "Since the wind stopped, I have been on the ground. Please push my back once more.", "自从风停了以后，\n我一直待在地上。\n请再推推我的背。", "自從風停了以後，\n我一直待在地上。\n請再推推我的背。", "바람이 그친 뒤로 계속\n땅에 있어요. 다시 한번\n등을 밀어 주세요."}, Pic::Sky},
};
constexpr Page kKiteDone[] = {
    {NARR, {"凧は、もう一度\n空のまんなかに\nのぼっていった。", "Once more, the kite climbed to the very middle of the sky.", "风筝又一次\n升到了\n天空的正中央。", "風箏又一次\n升到了\n天空的正中央。", "연은 다시 한번\n하늘 한가운데로\n올라갔다."}, Pic::Sky},
};

constexpr Page kGlow[] = {
    {GOGO, {"宛名を読みます。\n「さわると\n　消える ひとへ」", "The name says: To the one who vanishes when touched.", "我来念收信人。\n“致一碰\n就会消失的人”", "我來念收信人。\n「致一碰\n就會消失的人」", "이름을 읽겠습니다.\n「만지면\n사라지는 분께」"}, Pic::PostInside},
    {LETTER, {"急がないで。\nそばで、止まって。\nふれずに、待って。", "Do not hurry.\nCome close, then stop.\nDo not touch. Wait.", "不要着急。\n在旁边停下来。\n不要碰，等一等。", "不要著急。\n在旁邊停下來。\n不要碰，等一等。", "서두르지 마세요.\n곁에서 멈춰 주세요.\n만지지 말고 기다려요."}, Pic::Field},
};
constexpr Page kGlowDone[] = {
    {NARR, {"光は、あなたの手の\nすぐそばで、\nしばらく休んでいた。", "The light rested for a while, right beside your hand.", "那团光\n在你的手边\n歇了好一会儿。", "那團光\n在你的手邊\n歇了好一會兒。", "빛은 당신의 손\n바로 곁에서\n한동안 쉬고 있었다."}, Pic::Field},
};

constexpr Page kWhale[] = {
    {GOGO, {"宛名を読みます。\n「眠れない くじらへ」\n大きいお客さまです。", "The name says: To the whale who cannot sleep. A large customer.", "我来念收信人。\n“致睡不着的鲸鱼”\n是位很大的客人。", "我來念收信人。\n「致睡不著的鯨魚」\n是位很大的客人。", "이름을 읽겠습니다.\n「잠 못 드는 고래에게」\n몸집이 큰 손님입니다."}, Pic::PostInside},
    {LETTER, {"ひと息に、ひとゆれ。\n右の岸から、\n左の岸まで。", "One sway for each breath,\nfrom the right shore\nto the left.", "一次呼吸，一次摇晃。\n从右岸\n到左岸。", "一次呼吸，一次搖晃。\n從右岸\n到左岸。", "숨 한 번에 한 번 흔들.\n오른쪽 기슭에서\n왼쪽 기슭까지."}, Pic::Whale},
};
constexpr Page kWhaleDone[] = {
    {NARR, {"くじらの寝息で、\n星がひとつずつ、\nゆれている。", "With each breath of the sleeping whale, the stars sway one by one.", "随着鲸鱼的鼾声，\n星星一颗一颗地\n摇晃着。", "隨著鯨魚的鼾聲，\n星星一顆一顆地\n搖晃著。", "고래의 숨소리에\n별들이 하나씩\n흔들리고 있다."}, Pic::WhaleSleep},
};

constexpr Page kStar[] = {
    {GOGO, {"宛名を読みます。\n「北の 鉄の星へ」\n羅針盤を出します。", "The name says: To the iron star of the north. I will bring out the compass.", "我来念收信人。\n“致北方的铁之星”\n我拿出罗盘。", "我來念收信人。\n「致北方的鐵之星」\n我拿出羅盤。", "이름을 읽겠습니다.\n「북쪽의 철의 별에게」\n나침반을 꺼내겠습니다."}, Pic::PostInside},
    {LETTER, {"磁石の針は、\nいつもわたしのほうを\n向いています。", "The needle of a compass\nis always turned\ntoward me.", "磁石的指针\n总是朝着\n我的方向。", "磁石的指針\n總是朝著\n我的方向。", "자석의 바늘은\n언제나 제 쪽을\n향하고 있어요."}, Pic::IronStar},
    {LETTER, {"わたしは無口です。\n引きあうものにだけ、\n返事をします。", "I am a star of few words.\nI answer only to those\nthat are drawn to me.", "我不爱说话。\n只有互相吸引的东西，\n我才会回应。", "我不愛說話。\n只有互相吸引的東西，\n我才會回應。", "저는 말이 없습니다.\n서로 끌리는 것에게만\n대답을 합니다."}, Pic::IronStar},
};
constexpr Page kStarDone[] = {
    {NARR, {"遠くで、鉄の星が\nいちどだけ、\nちいさく鳴った。", "Far away, the iron star rang softly, only once.", "远处，铁之星\n轻轻地\n响了一声。", "遠處，鐵之星\n輕輕地\n響了一聲。", "멀리서 철의 별이\n딱 한 번\n작게 울렸다."}, Pic::IronStar},
};

constexpr Page kWarm[] = {
    {GOGO, {"四通、届きました。\n……あと一通。\n宛名が、ありません。", "Four letters delivered.\n...One more is left.\nIt has no name on it.", "四封信送到了。\n……还剩一封。\n没有写收信人。", "四封信送到了。\n……還剩一封。\n沒有寫收信人。", "네 통, 전했습니다.\n......이제 한 통.\n받는 이가 없습니다."}, Pic::PostInside},
    {GOGO, {"紙が、冷たい。\n字はまだ、\n眠っている。", "The paper is cold.\nThe words are\nstill asleep.", "纸是凉的。\n字还\n睡着。", "紙是涼的。\n字還\n睡著。", "종이가 차갑습니다.\n글자는 아직\n자고 있습니다."}, Pic::PostInside},
};
constexpr Page kWarmDone[] = {
    {LETTER, {"千年、運びました。\nでも、いちども\nもらったことがない。", "I have carried them for a thousand years. But never once have I received one.", "我送了一千年的信，\n却一次也\n没有收到过。", "我送了一千年的信，\n卻一次也\n沒有收到過。", "천 년을 날랐습니다.\n하지만 한 번도\n받아 본 적이 없습니다."}, Pic::PostInside},
    {GOGO, {"……すみません。\n差出人は、\nぼくです。", "...I am sorry.\nThe sender\nis me.", "……对不起。\n寄信的人，\n是我。", "……對不起。\n寄信的人，\n是我。", "......죄송합니다.\n보낸 이는\n저입니다."}, Pic::PostInside},
    {GOGO, {"ひとことだけ、\n返事をください。\n声で、いいです。", "Please, send me a reply.\nJust one word.\nYour voice will do.", "请给我\n一句回信吧。\n用声音就好。", "請給我\n一句回信吧。\n用聲音就好。", "한마디만\n답장을 주세요.\n목소리면 됩니다."}, Pic::PostInside},
};
// 白い紙に浮かぶ字
constexpr Tr kHidden[] = {
    {"だれかへ。", "To someone.", "致某个人。", "致某個人。", "누군가에게."},
    {"ぼくは、手紙を", "I am a machine", "我是", "我是", "저는 편지를"},
    {"運ぶ機械です。", "that carries letters.", "送信的机器。", "送信的機器。", "나르는 기계입니다."},
};
// 二通届けたところで、五号がぽつりと言う
constexpr Page kWonder[] = {
    {GOGO, {"受け取るって、\nどんな気持ち\nなんでしょう。", "I wonder what it feels like\nto receive one.", "收到信，\n是什么样的\n心情呢。", "收到信，\n是什麼樣的\n心情呢。", "받는다는 건\n어떤 기분일까요."}, Pic::PostInside},
};

constexpr Page kEnding[] = {
    {GOGO, {"……受け取りました。\nなんて書いてあるかは、\nひみつにします。", "...I have received it.\nWhat it says\nwill be my secret.", "……我收到了。\n里面写了什么，\n就让我保密吧。", "……我收到了。\n裡面寫了什麼，\n就讓我保密吧。", "......잘 받았습니다.\n뭐라고 쓰여 있는지는\n비밀로 하겠습니다."}, Pic::PostInside},
    {NARR, {"五号の胸に、\n消印がひとつ、\nぽんと押された。", "With a soft thump, a single postmark was stamped on Number Five's chest.", "五号的胸口，\n“啪”地盖上了\n一枚邮戳。", "五號的胸口，\n「啪」地蓋上了\n一枚郵戳。", "5호의 가슴에\n소인이 하나\n콩 하고 찍혔다."}, Pic::PostInside},
    {NARR, {"窓の外が、\nはじめて青くなる。\n夜勤は、おしまい。", "For the first time, the sky outside turns blue. The night shift is over.", "窗外\n第一次泛起了蓝色。\n夜班结束了。", "窗外\n第一次泛起了藍色。\n夜班結束了。", "창밖이 처음으로\n푸르게 물든다.\n야간 근무는 끝."}, Pic::PostDawn},
};
constexpr Tr kReport[] = {
    {"本日の配達、五通。", "Delivered today: five.", "今日投递：五封。", "今日投遞：五封。", "오늘의 배달, 다섯 통."},
    {"届かなかった手紙、なし。", "Undelivered: none.", "未送达的信：无。", "未送達的信：無。", "못 전한 편지, 없음."},
};
constexpr Tr kReplyNow = {"（ひとこと、声をかける）", "(Say a word aloud)", "（对它说一句话）", "（對它說一句話）", "(한마디 말을 건넨다)"};
constexpr Tr kNod = {"うなずく", "Nod", "点点头", "點點頭", "고개를 끄덕인다"};
constexpr Tr kNext = {"どの手紙を届けますか", "Which letter shall we deliver?", "要送哪一封信？", "要送哪一封信？", "어느 편지를 전할까요?"};

constexpr Trial kTrials[] = {
    {{"かたちのない ひとへ", "The one with no shape", "致没有形状的人", "致沒有形狀的人", "모양이 없는 분께"}, kKite, 3, Play::Kite,
     {{"凧の背中を押すのは、\nいつも同じひとです。\n目には見えません。", "The one who pushes a kite is always the same. You cannot see it.", "推着风筝后背的，\n总是同一个人。\n眼睛看不见它。", "推著風箏後背的，\n總是同一個人。\n眼睛看不見它。", "연의 등을 미는 건\n언제나 같은 분입니다.\n눈에는 보이지 않아요."},
      {"ぼくの耳に、風を\nください。長く、\nゆっくり、です。", "Please give my ears some wind. Long and slow, from your mouth.", "请给我的耳朵\n一点风。\n要长长地、慢慢地。", "請給我的耳朵\n一點風。\n要長長地、慢慢地。", "제 귀에 바람을 주세요.\n길게, 천천히\n불어 주세요."}},
     kKiteDone, 1},
    {{"さわると消える ひとへ", "The one who vanishes", "致一碰就消失的人", "致一碰就消失的人", "만지면 사라지는 분께"}, kGlow, 2, Play::Glow,
     {{"いきなり手を出すと、\nにげてしまいます。", "If you reach out suddenly, it will run away.", "突然伸手的话，\n它会逃走的。", "突然伸手的話，\n它會逃走的。", "갑자기 손을 내밀면\n달아나 버립니다."},
      {"ぼくの顔の下に、手を\nゆっくり近づけて、\nそのまま待つのです。", "Bring your hand slowly to just below my face, and wait there.", "把手慢慢靠近\n我的脸的下方，\n然后就那样等着。", "把手慢慢靠近\n我的臉的下方，\n然後就那樣等著。", "제 얼굴 아래로 손을\n천천히 가져와서\n그대로 기다려 주세요."}},
     kGlowDone, 1},
    {{"眠れない くじらへ", "The sleepless whale", "致睡不着的鲸鱼", "致睡不著的鯨魚", "잠 못 드는 고래에게"}, kWhale, 2, Play::Whale,
     {{"赤ちゃんを寝かせる\nときと、同じです。", "It is the same as putting a baby to sleep.", "和哄婴儿睡觉\n是一样的。", "和哄嬰兒睡覺\n是一樣的。", "아기를 재울 때와\n똑같습니다."},
      {"ぼくを足ごと抱えて、\n右へ、左へ。ゆっくり\nかたむけてください。", "Hold me, feet and all, and tilt me slowly, right and then left.", "请连底座抱起我，\n向右，再向左，\n慢慢地倾斜。", "請連底座抱起我，\n向右，再向左，\n慢慢地傾斜。", "저를 받침대째 안고\n오른쪽, 왼쪽으로 천천히\n기울여 주세요."}},
     kWhaleDone, 1},
    {{"北の 鉄の星へ", "The iron star", "致北方的铁之星", "致北方的鐵之星", "북쪽의 철의 별에게"}, kStar, 3, Play::Star,
     {{"針の先が、わたしたちの\n正面に来れば、\n目が合います。", "When the needle points straight ahead of us, our eyes will meet.", "当针尖指向\n我们的正前方，\n就能四目相对。", "當針尖指向\n我們的正前方，\n就能四目相對。", "바늘 끝이 우리 정면에\n오면 눈이 마주칩니다."},
      {"ぼくを足ごと持って、\n向きを変えてください。\n磁石を寄せても届きます。", "Lift me, feet and all, and turn me around. Bringing a magnet close works too.", "请连底座抱起我，\n转动方向。\n把磁铁靠近我也行。", "請連底座抱起我，\n轉動方向。\n把磁鐵靠近我也行。", "저를 받침대째 들고\n방향을 바꿔 주세요.\n자석을 대도 됩니다."}},
     kStarDone, 1},
    {{"", "", "", "", ""}, kWarm, 2, Play::Warm,
     {{"寒いときは、\nどうしてもらうと\nうれしいですか。", "When you are cold,\nwhat do you wish\nsomeone would do?", "觉得冷的时候，\n别人怎样做\n会让您高兴呢？", "覺得冷的時候，\n別人怎樣做\n會讓您高興呢？", "추울 때는\n어떻게 해 주면\n기쁜가요?"},
      {"ぼくの頭を、\n手のひらでぜんぶ、\nつつんでください。", "Please cover the whole top of my head with your palm.", "请用手掌\n把我的头顶\n整个包住。", "請用手掌\n把我的頭頂\n整個包住。", "제 머리를\n손바닥으로 전부\n감싸 주세요."}},
     kWarmDone, 3},
    {{"", "", "", "", ""}, nullptr, 0, Play::Reply, {{"", "", "", "", ""}, {"", "", "", "", ""}}, nullptr, 0},
};
#undef GOGO
#undef LETTER
}  // namespace post

// ---------------------------------------------------------------- ChatGPT 版
namespace midnight {
#define CLOCK {"市時計", "City Clock", "城市时钟", "城市時鐘", "도시 시계"}
#define YOHA {"ヨハ", "Yoha", "约哈", "約哈", "요하"}

constexpr Page kOpening[] = {
    {CLOCK, {"本日も、予定表は\n一秒の余りもなく\n完成しました。", "Today's schedule, too, has been completed without a single second to spare.", "今天的日程表\n也一秒不剩地\n排好了。", "今天的行程表\n也一秒不剩地\n排好了。", "오늘도 일정표는\n1초의 빈틈도 없이\n완성되었습니다."}, Pic::City},
    {YOHA, {"なのに町の時計は\nずっと23時59分。\n明日が来ないんだ。", "And yet the city clock is stuck at 23:59.\nTomorrow never comes.", "可是城里的时钟\n一直停在23点59分。\n明天不来了。", "可是城裡的時鐘\n一直停在23點59分。\n明天不來了。", "그런데 도시의 시계는\n계속 23시 59분.\n내일이 오지 않아."}, Pic::City},
    {YOHA, {"まだ空っぽの０時を\n故障と決めつけて\n閉じちゃったんだ。", "It decided that midnight, still empty, was a fault, and shut it out.", "它把还空着的零点\n认定成故障，\n关掉了。", "它把還空著的零點\n認定成故障，\n關掉了。", "아직 텅 빈 0시를\n고장이라고 단정하고\n닫아 버렸어."}, Pic::City},
    {CLOCK, {"空白は故障です。\n例外を認めるには\n五つの証明が必要。", "Blank space is a fault.\nTo allow an exception,\nfive proofs are required.", "空白就是故障。\n要承认例外，\n需要五个证明。", "空白就是故障。\n要承認例外，\n需要五個證明。", "공백은 고장입니다.\n예외를 인정하려면\n다섯 증명이 필요합니다."}, Pic::City},
    {YOHA, {"ぼくは余白配達係。\n空っぽにも仕事が\nあるって見せよう。", "I deliver blank space.\nLet's show that emptiness has a job to do, too.", "我是留白配送员。\n让它看看，\n空白也有自己的工作。", "我是留白配送員。\n讓它看看，\n空白也有自己的工作。", "나는 여백 배달 담당.\n빈 것에도 할 일이\n있다는 걸 보여 주자."}, Pic::City},
};

constexpr Page kEclipse[] = {
    {YOHA, {"この町では星まで\n明るい昼に隠れて\n欠席にされちゃう。", "In this city, even the stars, hidden by bright day, get marked absent.", "在这座城里，\n连星星也被白天遮住，\n被算作缺席。", "在這座城裡，\n連星星也被白天遮住，\n被算作缺席。", "이 도시에선 별마저\n밝은 낮에 가려져\n결석 처리가 돼."}, Pic::Hill},
    {YOHA, {"星の出番は夜。\nでも朝が来たって\n星はなくならない。", "Stars take the stage at night. But when morning comes, they are not gone.", "星星在夜里登场。\n可是早晨来了，\n星星也不会消失。", "星星在夜裡登場。\n可是早晨來了，\n星星也不會消失。", "별이 나설 때는 밤.\n하지만 아침이 와도\n별은 사라지지 않아."}, Pic::Hill},
};
constexpr Page kEclipseDone[] = {
    {YOHA, {"暗がりは、星の席。\n光が戻っても\n証明は残ってる。", "Darkness is where stars sit. Even when light returns, the proof remains.", "黑暗是星星的座位。\n就算光回来了，\n证明也还在。", "黑暗是星星的座位。\n就算光回來了，\n證明也還在。", "어둠은 별의 자리.\n빛이 돌아와도\n증명은 남아 있어."}, Pic::Hill},
};
constexpr Page kRain[] = {
    {YOHA, {"町の音楽がずっと\n鳴りっぱなしで\n雨の音も聞こえない。", "The city's music never stops playing. You can't even hear the rain.", "城里的音乐\n一直响个不停，\n连雨声都听不见。", "城裡的音樂\n一直響個不停，\n連雨聲都聽不見。", "도시의 음악이 계속\n울려 대서 빗소리도\n들리지 않아."}, Pic::Water},
    {YOHA, {"雨が一粒、\n星が三つ、雨が一粒。\n星には音がない。", "One raindrop, three stars, one raindrop.\nStars make no sound.", "一滴雨，\n三颗星，一滴雨。\n星星没有声音。", "一滴雨，\n三顆星，一滴雨。\n星星沒有聲音。", "비 한 방울, 별 세 개,\n비 한 방울.\n별에는 소리가 없어."}, Pic::Water},
};
constexpr Page kRainDone[] = {
    {YOHA, {"音と音のすき間にも\nちゃんと時間が\n流れているんだね。", "Between one sound and the next, time is flowing, too.", "声音与声音的\n缝隙里，时间也在\n好好地流动呢。", "聲音與聲音的\n縫隙裡，時間也在\n好好地流動呢。", "소리와 소리 사이에도\n시간은 제대로\n흐르고 있구나."}, Pic::Water},
};
constexpr Page kTrain[] = {
    {YOHA, {"夜行列車の三つの席。\n真ん中の席だけは\nまだ見ぬ誰かのため。", "Three seats on the night train. The middle one is for someone we haven't met.", "夜行列车的三个座位。\n只有中间的座位\n留给还没见过的人。", "夜行列車的三個座位。\n只有中間的座位\n留給還沒見過的人。", "밤 기차의 세 자리.\n가운데는 아직\n못 만난 누군가의 것."}, Pic::Train},
    {YOHA, {"車掌は先頭から\n最後尾まで行って\n先頭へ帰るんだ。", "The conductor goes from the front to the very back, and returns to the front.", "列车员从车头出发，\n走到最后面，\n再回到车头。", "列車長從車頭出發，\n走到最後面，\n再回到車頭。", "차장은 맨 앞에서\n맨 뒤까지 갔다가\n맨 앞으로 돌아와."}, Pic::Train},
};
constexpr Page kTrainDone[] = {
    {YOHA, {"空席は忘れ物じゃない。\nこれから出会う人の\n居場所なんだ。", "An empty seat isn't something forgotten. It's a place for someone yet to come.", "空座位不是被遗忘的。\n它是留给将来\n相遇的人的地方。", "空座位不是被遺忘的。\n它是留給將來\n相遇的人的地方。", "빈자리는 잊힌 게 아니야.\n앞으로 만날 사람이\n있을 곳이야."}, Pic::Train},
};
constexpr Page kRoad[] = {
    {YOHA, {"朝と昼と夕方には\n道があるけれど\n夜の道だけがない。", "Morning, noon and evening all have roads. Only night has none.", "早晨、中午和傍晚\n都有路，\n只有夜晚没有路。", "早晨、中午和傍晚\n都有路，\n只有夜晚沒有路。", "아침과 낮과 저녁에는\n길이 있는데\n밤의 길만 없어."}, Pic::Roads},
    {YOHA, {"朝と夕の間には\n昼を通らない道も\nあるはずなんだ。", "Between morning and evening, there must be a road that skips noon.", "早晨和傍晚之间，\n应该也有一条\n不经过中午的路。", "早晨和傍晚之間，\n應該也有一條\n不經過中午的路。", "아침과 저녁 사이에는\n낮을 지나지 않는 길도\n있을 거야."}, Pic::Roads},
};
constexpr Page kRoadDone[] = {
    {YOHA, {"描かれていなくても\n道がないとは\n限らないんだね。", "Just because it isn't drawn doesn't mean there is no road.", "没有画出来，\n也不代表\n没有路呢。", "沒有畫出來，\n也不代表\n沒有路呢。", "그려져 있지 않다고\n길이 없는 건\n아니구나."}, Pic::Roads},
};
constexpr Page kBoat[] = {
    {YOHA, {"明日を乗せた舟だ。\n最後の水路まで\nやって来たみたい。", "It's the boat carrying tomorrow. It has come as far as the last canal.", "是载着明天的小船。\n好像已经来到\n最后一条水路了。", "是載著明天的小船。\n好像已經來到\n最後一條水路了。", "내일을 실은 배야.\n마지막 물길까지\n온 모양이야."}, Pic::Boat},
    {YOHA, {"遠い岸へは届かない。\n近すぎる岸は浅い。\n風の通る水路を。", "A far shore is out of reach. A near shore is too shallow. Leave a way for the wind.", "太远的岸到不了。\n太近的岸水太浅。\n要一条通风的水路。", "太遠的岸到不了。\n太近的岸水太淺。\n要一條通風的水路。", "먼 기슭엔 닿지 못해.\n너무 가까우면 얕아.\n바람이 지날 물길을."}, Pic::Boat},
};
constexpr Page kBoatDone[] = {
    {YOHA, {"触れなくても\n届くものがあるんだ。\n明日が着いたよ。", "Some things arrive without a touch.\nTomorrow is here.", "有些东西，\n不用碰也能送到。\n明天到了。", "有些東西，\n不用碰也能送到。\n明天到了。", "만지지 않아도\n닿는 것이 있어.\n내일이 도착했어."}, Pic::Boat},
};
constexpr Page kEnding[] = {
    {CLOCK, {"五つの証明を確認。\n暗さ、静けさ、空席、\n夜道、手のすき間。", "Five proofs confirmed: darkness, silence, a seat, a night road, a gap for a hand.", "确认五个证明。\n黑暗、安静、空座位、\n夜路、手的空隙。", "確認五個證明。\n黑暗、安靜、空座位、\n夜路、手的空隙。", "다섯 증명을 확인.\n어둠, 고요, 빈자리,\n밤길, 손의 틈."}, Pic::City},
    {CLOCK, {"訂正します。\n空白は故障では\nありませんでした。", "I stand corrected.\nBlank space was not\na fault.", "特此更正。\n空白\n并不是故障。", "特此更正。\n空白\n並不是故障。", "정정합니다.\n공백은 고장이\n아니었습니다."}, Pic::City},
    {YOHA, {"わあ、０時だ。\n明日の予定表が\n真っ白になったよ。", "Wow, it's midnight.\nTomorrow's schedule\nis completely blank.", "哇，零点了。\n明天的日程表\n变成一片空白了。", "哇，零點了。\n明天的行程表\n變成一片空白了。", "와, 0시다.\n내일의 일정표가\n새하얘졌어."}, Pic::CitySleep},
    {YOHA, {"明日は何をしよう。\nうーん、まあいいか。\n明日になってから。", "What shall we do tomorrow? Hmm, never mind.\nLet's see tomorrow.", "明天做什么好呢。\n嗯，算了。\n等到了明天再说。", "明天做什麼好呢。\n嗯，算了。\n等到了明天再說。", "내일은 뭘 할까.\n음, 뭐 어때.\n내일이 되면 생각하자."}, Pic::CitySleep},
    {CLOCK, {"明日を受理しました。\n未定のまま、\nお届けします。", "Tomorrow is accepted.\nIt will be delivered\nundecided.", "明天已受理。\n将以未定的状态\n为您送达。", "明天已受理。\n將以未定的狀態\n為您送達。", "내일을 접수했습니다.\n정해지지 않은 채로\n배달하겠습니다."}, Pic::CitySleep},
};
constexpr int kMidnightPage = 2;  // この結びのページの前に、時計が０時に変わる

constexpr Trial kTrials[] = {
    {NARR, kEclipse, 2, Play::Eclipse,
     {{"太陽も星も\n同じ空にいるのに\nふしぎだね。", "The sun and the stars share the same sky.\nIsn't that strange?", "太阳和星星\n明明在同一片天空，\n真奇妙啊。", "太陽和星星\n明明在同一片天空，\n真奇妙啊。", "해도 별도\n같은 하늘에 있는데\n신기하지."},
      {"ぼくの小さな空にも\n日食は作れるよ。\nそのあとは朝だね。", "You can make an eclipse in my little sky, too.\nAfter that, it's morning.", "在我的小小天空里\n也能制造日食哦。\n之后就是早晨了。", "在我的小小天空裡\n也能製造日食哦。\n之後就是早晨了。", "나의 작은 하늘에도\n일식은 만들 수 있어.\n그다음은 아침이지."}},
     kEclipseDone, 1},
    {NARR, kRain, 2, Play::Rain,
     {{"雨粒が落ちると\n小さな音がする。\n星は静かに光る。", "A falling raindrop makes a small sound. Stars shine in silence.", "雨滴落下时，\n会发出小小的声音。\n星星静静地发光。", "雨滴落下時，\n會發出小小的聲音。\n星星靜靜地發光。", "빗방울이 떨어지면\n작은 소리가 나.\n별은 조용히 빛나."},
      {"二つの雨粒の間を\n三つの静かな星が\n渡り切るんだよ。", "Between two raindrops, three quiet stars make it all the way across.", "在两滴雨之间，\n三颗安静的星星\n会全部走过去哦。", "在兩滴雨之間，\n三顆安靜的星星\n會全部走過去哦。", "두 빗방울 사이를\n고요한 별 세 개가\n다 건너가는 거야."}},
     kRainDone, 1},
    {NARR, kTrain, 2, Play::Train,
     {{"ぼくの頭にも\nこの列車と同じ数の\n座席があるよ。", "My head has seats, too, as many as this train.", "我的头上\n也有和这列车\n一样多的座位哦。", "我的頭上\n也有和這列車\n一樣多的座位哦。", "내 머리에도\n이 기차와 같은 수의\n자리가 있어."},
      {"顔側が先頭車。\n背中側が最後尾。\n空席には寄らない。", "The face side is the front.\nThe back side is the rear.\nSkip the empty seat.", "脸的一侧是车头。\n背的一侧是车尾。\n不要靠近空座位。", "臉的一側是車頭。\n背的一側是車尾。\n不要靠近空座位。", "얼굴 쪽이 맨 앞.\n등 쪽이 맨 뒤.\n빈자리엔 들르지 않아."}},
     kTrainDone, 1},
    {NARR, kRoad, 2, Play::Road,
     {{"朝から夕方へ行く\nもう一つの道には\n昼がないよ。", "There is another road from morning to evening. It has no noon.", "从早晨去傍晚的\n另一条路上，\n没有中午哦。", "從早晨去傍晚的\n另一條路上，\n沒有中午哦。", "아침에서 저녁으로 가는\n또 하나의 길에는\n낮이 없어."},
      {"首だけの旅じゃない。\n町に立つぼくごと\n向きを変えるんだ。", "It's not a trip for my neck alone. Turn all of me, right where I stand.", "不是只有脖子的旅行。\n要把站在城里的我\n整个转个方向。", "不是只有脖子的旅行。\n要把站在城裡的我\n整個轉個方向。", "목만의 여행이 아니야.\n도시에 선 나를 통째로\n돌리는 거야."}},
     kRoadDone, 1},
    {NARR, kBoat, 2, Play::Boat,
     {{"水路がなくなると\n舟は通れないし\n広すぎても困るよ。", "If the canal closes, the boat can't pass. Too wide is a problem, too.", "水路没有了，\n船就过不去。\n太宽了也不行。", "水路沒有了，\n船就過不去。\n太寬了也不行。", "물길이 사라지면\n배는 지나갈 수 없고\n너무 넓어도 곤란해."},
      {"ぼくのすぐ前に\n気配があるくらい。\n風の通るすき間だ。", "Just close enough for me to sense you. Leave a gap for the wind.", "就在我面前，\n能感到气息的程度。\n留条通风的缝隙。", "就在我面前，\n能感到氣息的程度。\n留條通風的縫隙。", "내 바로 앞에\n기척이 느껴질 만큼.\n바람이 지날 틈이야."}},
     kBoatDone, 1},
};
#undef CLOCK
#undef YOHA
}  // namespace midnight
#undef NARR

// ---------------------------------------------------------------- Gemini 版
namespace station {
#define KATAN {"カタン", "Kattan", "卡坦", "卡坦", "카탄"}

constexpr Page kOpening[] = {
    {KATAN, {"おや、いらっしゃいませ！\nずいぶん急いでいたのですね。\nここは「あまやどり駅」です。", "Oh, welcome, welcome!\nYou were in quite a hurry.\nThis is Rainrest Station.", "哎呀，欢迎光临！\n您跑得好急呀。\n这里是“避雨站”。", "哎呀，歡迎光臨！\n您跑得好急呀。\n這裡是「避雨站」。", "어서 오세요! 무척 서두르셨네요. 여기는 「비긋기역」입니다."}, Pic::Station},
    {KATAN, {"ぼくは、見習い駅員のカタン。\n……あれ、いま足もとに\nなにか落としませんでしたか？", "I'm Kattan, a trainee here.\n...Hm? Didn't something just fall at your feet?", "我是见习站员卡坦。\n……咦，刚才您脚边\n是不是掉了什么？", "我是見習站員卡坦。\n……咦，剛才您腳邊\n是不是掉了什麼？", "저는 견습 역무원 카탄.\n......어라, 방금 발밑에\n뭔가 떨어뜨리셨나요?"}, Pic::Station},
    {KATAN, {"気のせいかな。まあ、まずは\n雨がやむまで、ゆっくり\n休んでいってくださいね。", "Maybe I imagined it. Anyway, please rest here until the rain stops.", "是我看错了吧。总之，\n请先在这里好好休息，\n等雨停下来。", "是我看錯了吧。總之，\n請先在這裡好好休息，\n等雨停下來。", "제 착각일까요. 우선은\n비가 그칠 때까지\n푹 쉬다 가세요."}, Pic::Station},
    {KATAN, {"……おっと、大変です！\n町へ帰る「さいごの列車」が\nまだ眠ったままみたいです。", "...Oh no, trouble! The last train back to town is still fast asleep.", "……哎呀，不好了！\n开回城里的“末班车”\n好像还在睡觉。", "……哎呀，不好了！\n開回城裡的「末班車」\n好像還在睡覺。", "......앗, 큰일이에요!\n마을로 가는 「막차」가\n아직 자고 있나 봐요."}, Pic::Station},
    {KATAN, {"この駅は古くて、ぜんぶ\n合図を出さないと列車が\n来てくれないんです。行こう！", "This station is old. No train comes until every signal is given. Let's go!", "这个车站很老，\n信号不全部发出，\n列车就不来。走吧！", "這個車站很老，\n信號不全部發出，\n列車就不來。走吧！", "이 역은 낡아서 신호를\n모두 보내야 열차가\n와 준답니다. 가요!"}, Pic::Station},
};

constexpr Page kGate[] = {
    {KATAN, {"まずは、この古い改札です。\nきっぷを通すところが、\nぐっすり眠っていますね。", "First, this old ticket gate. The part that takes tickets is sound asleep.", "先看这个旧检票口。\n放车票的地方\n睡得正香呢。", "先看這個舊剪票口。\n放車票的地方\n睡得正香呢。", "먼저 이 낡은 개찰구예요.\n표를 넣는 곳이\n깊이 잠들어 있네요."}, Pic::Gate},
    {KATAN, {"おでかけのときの「パス」を\nぼくの、ぼうしの上で\nピッと見せてくれますか？", "The \"pass\" you take on outings... would you show it with a beep, on top of my cap?", "出门时用的“通行证”，\n能在我的帽子上面\n“嘀”地亮一下吗？", "出門時用的「通行證」，\n能在我的帽子上面\n「嗶」地亮一下嗎？", "외출할 때 쓰는 「패스」를 제 모자 위에 삑 대 주실래요?"}, Pic::Gate},
};
constexpr Page kGateDone[] = {
    {KATAN, {"ピッ！と鳴りましたね！\n改札のロックが外れました。\nこれでホームに入れますよ。", "Beep! Did you hear it?\nThe gate is open. On to the platform we go.", "“嘀”地响了呢！\n检票口的锁打开了。\n可以进站台了。", "「嗶」地響了呢！\n剪票口的鎖打開了。\n可以進月台了。", "삑 하고 울렸어요!\n개찰구가 열렸습니다.\n이제 승강장으로 가요."}, Pic::Gate},
    {KATAN, {"つぎは、ホームのはしにある\n信号機を見に行きましょう。\n色が消えているみたい……。", "Next, let's see the signal at the end of the platform. Its colors seem to be gone...", "接着去看看\n站台尽头的信号灯。\n颜色好像消失了……", "接著去看看\n月台盡頭的信號燈。\n顏色好像消失了……", "다음은 승강장 끝의\n신호기를 보러 가요.\n색이 사라진 것 같아요..."}, Pic::Gate},
};

constexpr Page kSignal[] = {
    {KATAN, {"信号機が真っ暗ですね。\nぼくの「おでこの目」に、\n色を思い出させてください！", "The signal is all dark. Please help the \"eye on my forehead\" remember its colors!", "信号灯一片漆黑。\n请让我“额头的眼睛”\n想起颜色来！", "信號燈一片漆黑。\n請讓我「額頭的眼睛」\n想起顏色來！", "신호기가 깜깜하네요.\n제 「이마의 눈」이\n색을 떠올리게 해 주세요!"}, Pic::Signal},
    {KATAN, {"りんご、はれた空、くも。\nこのじゅんばんの色を、\nぼくの目の前に見せてね。", "An apple, a clear sky, a cloud. Show my eye those colors, in that order.", "苹果、晴空、云朵。\n请按这个顺序，\n把颜色给我的眼睛看。", "蘋果、晴空、雲朵。\n請按這個順序，\n把顏色給我的眼睛看。", "사과, 맑은 하늘, 구름.\n이 순서대로 그 색을\n제 눈앞에 보여 주세요."}, Pic::Signal},
};
constexpr Page kSignalDone[] = {
    {KATAN, {"赤、青、白！ぜんぶそろった！\n信号機がピカピカ光って、\n列車を呼ぶ準備ができました。", "Red, blue, white! All here!\nThe signal shines again, ready to call the train.", "红、蓝、白！齐了！\n信号灯闪闪发亮，\n可以呼叫列车了。", "紅、藍、白！齊了！\n信號燈閃閃發亮，\n可以呼叫列車了。", "빨강, 파랑, 하양! 신호기가 반짝반짝, 열차를 부를 준비 끝."}, Pic::Signal},
    {KATAN, {"おや、屋根の雨だれが\nなんだか楽しそうなリズムを\n刻みはじめましたよ。", "Oh? The raindrops from the roof have begun to tap out a cheerful rhythm.", "哎呀，屋檐的雨滴\n好像打起了\n快乐的节奏呢。", "哎呀，屋簷的雨滴\n好像打起了\n快樂的節奏呢。", "어라, 지붕의 낙숫물이\n왠지 즐거운 리듬을\n치기 시작했어요."}, Pic::Signal},
};

constexpr Page kFrogs[] = {
    {KATAN, {"ホームのカエルたちが、\n発車のベルのかわりに\nリズムを教えてくれています。", "The frogs on the platform are teaching us a rhythm, in place of the departure bell.", "站台上的青蛙们\n代替发车铃，\n在教我们节奏。", "月台上的青蛙們\n代替發車鈴，\n在教我們節奏。", "승강장의 개구리들이\n출발 벨을 대신해\n리듬을 가르쳐 주네요."}, Pic::Frogs},
    {KATAN, {"光るしずくをよく見て……\nぼくが耳をすませたら、\n同じリズムで手をたたいてね！", "Watch the shining drops... When I start to listen, clap the same rhythm!", "仔细看发光的水滴……\n等我竖起耳朵，\n就拍出同样的节奏！", "仔細看發光的水滴……\n等我豎起耳朵，\n就拍出同樣的節奏！", "빛나는 물방울을 잘 보고, 제가 귀 기울이면 같은 리듬으로 손뼉을!"}, Pic::Frogs},
};
constexpr Page kFrogsDone[] = {
    {KATAN, {"バッチリです！カエルたちも\nうれしそうに跳ねていますよ。\n発車の合図、とどきました！", "Perfect! Even the frogs are hopping for joy. The signal to depart got through!", "太棒了！青蛙们\n也高兴得跳起来。\n发车信号送到了！", "太棒了！青蛙們\n也高興得跳起來。\n發車信號送到了！", "완벽해요! 개구리들도\n기뻐서 폴짝폴짝.\n출발 신호가 닿았어요!"}, Pic::Frogs},
    {KATAN, {"でも、霧のむこうにある\nとおい踏切の明かりが、\nまだ消えたままなんです。", "But beyond the fog, the lamp at the far crossing is still out.", "可是，雾的那一边，\n远处道口的灯\n还没有亮。", "可是，霧的那一邊，\n遠處平交道的燈\n還沒有亮。", "하지만 안개 너머\n먼 건널목의 불빛이\n아직 꺼진 그대로예요."}, Pic::Frogs},
};

constexpr Page kCrossing[] = {
    {KATAN, {"あの遠い踏切まで歩くと、\nびしょぬれになっちゃいます。\nはなれた所から点けたいな。", "If we walk to that far crossing, we'll get soaked. I wish we could light it from here.", "走到那么远的道口，\n会淋成落汤鸡的。\n真想从远处点亮它。", "走到那麼遠的平交道，\n會淋成落湯雞的。\n真想從遠處點亮它。", "저 먼 건널목까지 걸으면\n흠뻑 젖고 말 거예요.\n멀리서 켜고 싶은데."}, Pic::Crossing},
    {KATAN, {"テレビや風を遠くから呼ぶ、\nおうちの「まほうのつえ」で\nぼくに合図を送ってみて！", "Your \"magic wand\" at home calls shows and breezes from afar. Signal me with it!", "从远处召唤节目和风的\n家里那根“魔法棒”，\n用它给我发个信号！", "從遠處召喚節目和風的\n家裡那根「魔法棒」，\n用它給我發個信號！", "멀리서 TV나 바람을 부르는 「요술봉」으로 제게 신호를 보내 주세요!"}, Pic::Crossing},
};
constexpr Page kCrossingDone[] = {
    {KATAN, {"わあ、点きましたね！\n見えない光が、霧をぬけて\n踏切までとどいたみたいです。", "Wow, it's lit! The unseen light went through the fog and reached the crossing.", "哇，亮了！\n看不见的光穿过雾，\n到达了道口。", "哇，亮了！\n看不見的光穿過霧，\n到達了平交道。", "와, 켜졌어요!\n보이지 않는 빛이 안개를\n지나 건널목에 닿았네요."}, Pic::Crossing},
    {KATAN, {"いよいよ、さいごの仕上げ。\n線路の地図を見てみたら、\n道が消えてしまっていました。", "Now for the finishing touch. I looked at the railway map, and the way had vanished.", "终于到最后一步了。\n我看了看线路图，\n路竟然消失了。", "終於到最後一步了。\n我看了看路線圖，\n路竟然消失了。", "드디어 마지막 마무리.\n선로 지도를 봤더니\n길이 사라져 버렸어요."}, Pic::Crossing},
};

constexpr Page kLine[] = {
    {KATAN, {"あまやどり駅と町のあいだの\n線路が、雨で消えちゃった！\nこれでは列車が走れません。", "The rain washed away the line between here and town! No train can run like this.", "避雨站和城里之间的\n铁路，被雨冲没了！\n这样列车没法开。", "避雨站和城裡之間的\n鐵路，被雨沖沒了！\n這樣列車沒法開。", "비긋기역과 마을 사이\n선로가 비에 지워졌어요!\n이러면 열차가 못 달려요."}, Pic::RailMap},
    {KATAN, {"きょう出会ったじゅんばんに\n地図のしるしをたどって、\nひとつの線路をつないでね！", "Follow the marks in the order we met them today, and join them into one line!", "按今天遇见的顺序，\n沿着地图上的记号，\n连成一条铁路吧！", "按今天遇見的順序，\n沿著地圖上的記號，\n連成一條鐵路吧！", "오늘 만난 순서대로\n지도의 표시를 따라가\n하나의 선로로 이어요!"}, Pic::RailMap},
};
constexpr Page kLineDone[] = {
    {KATAN, {"やったあ！線路がつながった！\n聞いてください、遠くから\n列車の音が聞こえてきますよ！", "Hooray! The line is joined!\nListen, far away...\nYou can hear the train!", "太好了！铁路连上了！\n您听，从远处\n传来了列车的声音！", "太好了！鐵路連上了！\n您聽，從遠處\n傳來了列車的聲音！", "야호! 선로가 이어졌어요!\n들어 보세요, 멀리서\n열차 소리가 들려와요!"}, Pic::RailMap},
    {KATAN, {"雨も、いつのまにか\n小降りになってきましたね。\nほら、ホームを見てください！", "And the rain has become a drizzle before we knew it.\nLook, on the platform!", "雨也在不知不觉间\n变小了呢。\n您看，站台上！", "雨也在不知不覺間\n變小了呢。\n您看，月台上！", "비도 어느새\n잦아들었네요.\n자, 승강장을 보세요!"}, Pic::RailMap},
};

constexpr Trial kTrials[] = {
    {{"", "", "", "", ""}, kGate, 2, Play::Gate,
     {{"電車やバスに乗るとき、\n改札にタッチするカードが\nおうちにありませんか？", "Do you have a card at home that you tap on the gate when you ride a train or bus?", "坐电车或公交时，\n在检票口刷的卡，\n您家里有吗？", "搭電車或公車時，\n在剪票口刷的卡，\n您家裡有嗎？", "전철이나 버스를 탈 때\n개찰구에 대는 카드,\n집에 없으신가요?"},
      {"交通系ICカードを、\nぼくの頭の上にそっと\nかざしてみてくださいね。", "Please hold a transit card gently over the top of my head.", "请把交通卡\n轻轻地放到\n我的头顶上方。", "請把交通卡\n輕輕地放到\n我的頭頂上方。", "교통카드를\n제 머리 위에 살짝\n대어 보세요."}},
     kGateDone, 2},
    {{"", "", "", "", ""}, kSignal, 2, Play::Signal,
     {{"りんごは赤、空は青、雲は白。\nおうちにある、その色のものを\n探してみてくださいね。", "Apples are red, the sky is blue, clouds are white. Look for things in those colors.", "苹果红，天空蓝，云白。\n请在家里找找\n这些颜色的东西。", "蘋果紅，天空藍，雲白。\n請在家裡找找\n這些顏色的東西。", "사과는 빨강, 하늘은 파랑, 구름은 하양. 그 색의 물건을 찾아봐요."},
      {"明るい部屋で、赤・青・白の\nじゅんばんに、画面の上の\nカメラに見せてくださいね。", "In a bright room, show red, blue, then white to the camera above the screen.", "在明亮的房间里，\n按红、蓝、白的顺序，\n给屏幕上方的相机看。", "在明亮的房間裡，\n按紅、藍、白的順序，\n給螢幕上方的相機看。", "밝은 방에서 빨강, 파랑,\n하양 순서로 화면 위의\n카메라에 보여 주세요."}},
     kSignalDone, 2},
    {{"", "", "", "", ""}, kFrogs, 2, Play::Frogs,
     {{"画面のしずくが光るリズムを\n覚えて、「ききとり中」に\n同じように手をたたこう！", "Learn the rhythm of the shining drops. While I am listening, clap the same way!", "记住水滴发光的节奏，\n在“正在听”的时候，\n照样拍手吧！", "記住水滴發光的節奏，\n在「正在聽」的時候，\n照樣拍手吧！", "물방울이 빛나는 리듬을\n외워서 「듣는 중」일 때\n똑같이 손뼉을 쳐요!"},
      {"「パン・パン・うん・パン」の\nリズムで、ぼくの近くで\nハッキリ拍手してみてね。", "\"Clap, clap, rest, clap.\"\nClap it clearly, close to me.", "“啪、啪、停、啪”，\n请在我旁边\n清楚地拍出来。", "「啪、啪、停、啪」，\n請在我旁邊\n清楚地拍出來。", "「짝, 짝, 쉬고, 짝」\n이 리듬으로 제 가까이서\n또렷하게 쳐 보세요."}},
     kFrogsDone, 2},
    {{"", "", "", "", ""}, kCrossing, 2, Play::Crossing,
     {{"テレビやエアコンを遠くから\nうごかす道具、おうちに\nありませんか？", "Do you have a tool at home that works the TV or air conditioner from afar?", "从远处操作电视\n或空调的工具，\n您家里有吗？", "從遠處操作電視\n或冷氣的工具，\n您家裡有嗎？", "TV나 에어컨을 멀리서\n움직이는 도구,\n집에 없으신가요?"},
      {"テレビなどのリモコンを、\nぼくのほうに向けて、どれか\nボタンを押してみてね。", "Point a TV remote or the like at me, and press any button.", "请把电视等的遥控器\n对着我，\n按下任意一个键。", "請把電視等的遙控器\n對著我，\n按下任意一個鍵。", "TV 같은 것의 리모컨을\n저에게 향하고 아무\n버튼이나 눌러 보세요."}},
     kCrossingDone, 2},
    {{"", "", "", "", ""}, kLine, 2, Play::Line,
     {{"改札、信号機、カエル、踏切。\nきょう出会ったじゅんばんに\nしるしをたどってみよう！", "The gate, the signal, the frogs, the crossing. Follow the marks in the order we met them!", "检票口、信号灯、青蛙、\n道口。请按今天\n遇见的顺序走走看！", "剪票口、信號燈、青蛙、\n平交道。請按今天\n遇見的順序走走看！", "개찰구, 신호기, 개구리,\n건널목. 오늘 만난\n순서대로 따라가 봐요!"},
      {"改札→信号機→カエル→踏切の\nじゅんばんに、画面を指で\n一筆でなぞってつないでね。", "Gate, signal, frogs, crossing.\nTrace them in that order with one unbroken stroke.", "检票口→信号灯→青蛙→\n道口，请按这个顺序，\n用手指一笔连起来。", "剪票口→信號燈→青蛙→\n平交道，請按這個順序，\n用手指一筆連起來。", "개찰구→신호기→개구리→\n건널목 순서로 손가락을\n떼지 말고 이어 주세요."}},
     kLineDone, 2},
};
constexpr Page kEnding[] = {
    {KATAN, {"やってきたのは、雨あがりに\n走る「にじいろトロッコ」！\nこれで町まで帰れますよ。", "Here it comes: the Rainbow Trolley, which runs after the rain. It will take you home.", "开来的是雨后\n才出发的“彩虹小车”！\n您可以坐它回城了。", "開來的是雨後\n才出發的「彩虹小車」！\n您可以坐它回城了。", "비 갠 뒤에 달리는 「무지개 트롤리」예요! 마을까지 타고 가세요."}, Pic::Trolley},
    {KATAN, {"あ、出発のまえにひとつだけ。\nさっき足もとに落ちていた\n「わすれもの」、見つけたよ！", "Oh, one thing before you go.\nI found what you dropped at your feet!", "啊，出发前还有件事。\n刚才掉在您脚边的\n“失物”，我找到了！", "啊，出發前還有件事。\n剛才掉在您腳邊的\n「失物」，我找到了！", "아, 떠나기 전에 하나만.\n아까 발밑에 떨어진\n「분실물」을 찾았어요!"}, Pic::Trolley},
    {KATAN, {"ほら、さっきまで急いでいて\n落としてしまったんです。\n「ひとやすみする時間」を！", "You were in such a hurry that you let it fall. Your \"time to take a rest\"!", "您刚才那么着急，\n把它弄丢了。就是\n“歇一歇的时间”！", "您剛才那麼著急，\n把它弄丟了。就是\n「歇一歇的時間」！", "서두르다가 떨어뜨리신 거예요. 「잠깐 쉬어 가는 시간」을!"}, Pic::Trolley},
    {KATAN, {"その時間を、ぼくから渡す\n「さいごのきっぷ」にします。\nたいせつに持って帰ってね！", "I'll make that time your\n\"last ticket\", from me to you. Take good care of it!", "我把这段时间做成\n“最后一张车票”送您。\n请好好带回去！", "我把這段時間做成\n「最後一張車票」送您。\n請好好帶回去！", "그 시간을 제가 「마지막 차표」로 드릴게요. 소중히 가져가 주세요!"}, Pic::StationClear},
    {KATAN, {"いっしょに遊んでくれて、\nほんとうにありがとう。\nぼく、とても楽しかったです！", "Thank you so much for playing with me.\nI had a wonderful time!", "谢谢您陪我一起玩，\n真的非常感谢。\n我玩得很开心！", "謝謝您陪我一起玩，\n真的非常感謝。\n我玩得很開心！", "함께 놀아 주셔서\n정말 고마워요.\n저, 무척 즐거웠어요!"}, Pic::StationClear},
    {KATAN, {"また雨に降られたときは、\nいつでも寄ってくださいね。\nいってらっしゃい！", "When the rain catches you again, drop by any time.\nHave a good trip!", "下次再遇上下雨，\n随时都欢迎您来。\n一路顺风！", "下次再遇上下雨，\n隨時都歡迎您來。\n一路順風！", "또 비를 만나시면\n언제든지 들러 주세요.\n안녕히 다녀오세요!"}, Pic::StationClear},
};

// 仕掛けの途中の、短い表示
constexpr Tr kBeep = {"ピッ！", "Beep!", "嘀！", "嗶！", "삑!"};
constexpr Tr kDark = {"ちょっと暗いかな…？", "A little too dark...?", "有点暗吧……？", "有點暗吧……？", "조금 어두운가...?"};
constexpr Tr kWatch = {"よく見てね", "Watch closely", "仔细看哦", "仔細看哦", "잘 보세요"};
constexpr Tr kListening = {"ききとり中…", "Listening...", "正在听……", "正在聽……", "듣는 중..."};
constexpr Tr kAgain = {"もう一回やってみよう！", "Let's try once more!", "再来一次吧！", "再來一次吧！", "한 번 더 해 봐요!"};
constexpr Tr kWrongWay = {"あれれ、ちがう道みたい", "Oops, that's another way", "哎呀，好像走错路了", "哎呀，好像走錯路了", "어라, 다른 길인가 봐요"};
constexpr Tr kOneByOne = {"1つずつ触れる", "Touch one by one", "一个一个地点", "一個一個地點", "하나씩 누르기"};
}  // namespace station

template <class T, size_t N>
constexpr int count(const T (&)[N]) { return int(N); }

constexpr Tale kTales[] = {
    {{"星くず郵便局の夜勤", "Night Shift at the Stardust Post Office", "星尘邮局的夜班", "星塵郵局的夜班", "별먼지 우체국의 야간 근무"}, "Claude",
     {"五号", "Number Five", "五号", "五號", "5호"}, Pic::Post, post::kOpening, count(post::kOpening), post::kTrials, count(post::kTrials), 4,
     post::kEnding, count(post::kEnding)},
    {{"０時を配達します", "Delivering Midnight", "配送零点", "配送零點", "0시를 배달합니다"}, "ChatGPT",
     {"ヨハ", "Yoha", "约哈", "約哈", "요하"}, Pic::City, midnight::kOpening, count(midnight::kOpening), midnight::kTrials, count(midnight::kTrials), 0,
     midnight::kEnding, count(midnight::kEnding)},
    {{"あまやどり駅の さいごのきっぷ", "The Last Ticket at Rainrest Station", "避雨站的最后一张车票", "避雨站的最後一張車票", "비긋기역의 마지막 차표"}, "Gemini",
     KATAN, Pic::Station, station::kOpening, count(station::kOpening), station::kTrials, count(station::kTrials), 0,
     station::kEnding, count(station::kEnding)},
};
#undef KATAN
constexpr int kTaleCount = count(kTales);

constexpr Tr kMenu = {"別の物語", "More tales", "其他故事", "其他故事", "다른 이야기"};
constexpr Tr kMenuHelp = {"AI が書いた3つの物語", "Three tales written by AI", "AI写的三个故事", "AI寫的三個故事", "AI가 쓴 세 이야기"};
constexpr Tr kCleared = {"読了", "Finished", "已读完", "已讀完", "완료"};
constexpr Tr kByTouch = {"画面で操作する", "Use the screen", "用屏幕操作", "用螢幕操作", "화면으로 조작"};
// 画面で操作するときの説明。並び順は Play と同じ
constexpr Tr kTouchHelp[] = {
    {"画面を押さえて、風を送る", "Hold the screen to send wind", "按住屏幕，送出风", "按住螢幕，送出風", "화면을 눌러 바람 보내기"},
    {"指をゆっくり、光のそばへ", "Bring a finger slowly near it", "手指慢慢靠近光", "手指慢慢靠近光", "손가락을 천천히 빛 곁으로"},
    {"指を右へ左へ、ゆっくり動かす", "Slide slowly right and left", "手指慢慢左右移动", "手指慢慢左右移動", "손가락을 천천히 좌우로"},
    {"指を横に動かして、向きを変える", "Slide sideways to turn", "手指横向滑动来转向", "手指橫向滑動來轉向", "옆으로 밀어 방향 바꾸기"},
    {"紙に指を置いて、温める", "Rest a finger on the paper", "把手指放在纸上温暖它", "把手指放在紙上溫暖它", "종이에 손가락을 대어 데우기"},
    {"", "", "", "", ""},
    {"太陽を指で隠す", "Hide the sun with a finger", "用手指遮住太阳", "用手指遮住太陽", "손가락으로 해를 가리기"},
    {"水面に触れて、音を鳴らす", "Touch the water to make a sound", "触碰水面，发出声音", "觸碰水面，發出聲音", "수면을 만져 소리 내기"},
    {"車両に触れる", "Touch the cars", "触碰车厢", "觸碰車廂", "차량을 만지기"},
    {"指を横に動かして、向きを変える", "Slide sideways to turn", "手指横向滑动来转向", "手指橫向滑動來轉向", "옆으로 밀어 방향 바꾸기"},
    {"岸を指で押して、幅を変える", "Push the shore with a finger", "用手指推岸，改变宽度", "用手指推岸，改變寬度", "기슭을 밀어 폭 바꾸기"},
    {"きっぷの印を、長く押す", "Press and hold the ticket", "长按车票", "長按車票", "차표를 길게 누르기"},
    {"色に、順番に触れる", "Touch the colors in order", "按顺序触碰颜色", "按順序觸碰顏色", "색을 순서대로 누르기"},
    {"たいこを、同じリズムでたたく", "Tap the drum in the same rhythm", "用同样的节奏敲鼓", "用同樣的節奏敲鼓", "같은 리듬으로 북 치기"},
    {"電球に、3回触れる", "Touch the bulb three times", "触碰灯泡三次", "觸碰燈泡三次", "전구를 세 번 누르기"},
    {"しるしに、1つずつ触れる", "Touch the marks one by one", "一个一个地触碰记号", "一個一個地觸碰記號", "표시를 하나씩 누르기"},
};
}  // namespace extra
