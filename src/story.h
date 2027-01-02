// 物語の文章。{日本語, 英語, 簡体字, 繁体字（台湾）, 韓国語} の順。\n で改行。会話は日本語なら1行14文字、中国語なら12文字、どれも3行まで。
// 英語と韓国語は、長い行を単語の間で自動で折り返す（test/run.sh がはみ出しを検査する）。
// 中国語と韓国語に新しい字を使ったら、tools/make_font_han.py を実行し直す。
#pragma once

#include "hal.h"
#include "lang.h"

using Pic = hal::Picture;

struct Page {
    Tr who;
    Tr text;
    Pic picture;
};

namespace story {

// その日の仕事。始めるたびに、どれか1つを kOffice の1ページ目の後に見せる。足すときは、ここに書くだけでよい
constexpr Page kErrands[] = {
    {{"", "", "", "", ""}, {"今日の仕事は、迷い猫を\n一匹、見つけただけ。\nお礼は、みかんが三つ。", "Today's only job was finding a lost cat. Your pay: three tangerines.", "今天只接到一件活儿：\n找回一只走失的猫。\n谢礼是三个橘子。", "今天只接到一件工作：\n找回一隻走失的貓。\n謝禮是三顆橘子。", "오늘 일은 길 잃은\n고양이 찾기 한 건.\n사례는 귤 세 개였다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"今日の仕事は、なくした\n鍵さがし。依頼人の\nポケットに入っていた。", "Today's only job was a missing key. It was in the client's own pocket.", "今天的工作是找钥匙。\n结果就在\n委托人自己的口袋里。", "今天的工作是找鑰匙。\n結果就在\n委託人自己的口袋裡。", "오늘 일은 열쇠 찾기.\n의뢰인의 주머니에\n들어 있었다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"今日の仕事は、夫の尾行。\n毎晩こっそり通う先は、\n料理教室だった。", "Today you tailed a husband who slips out every night. He takes cooking lessons.", "今天跟踪了一位丈夫。\n他每晚偷偷去的，\n是烹饪教室。", "今天跟蹤了一位丈夫。\n他每晚偷偷去的，\n是烹飪教室。", "오늘은 남편 미행.\n매일 밤 몰래 간 곳은\n요리 교실이었다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"今日の仕事は、消えた\nプリンの犯人さがし。\n犯人は、依頼人だった。", "Today's case: who ate the pudding? It was the client all along.", "今天调查布丁失踪案。\n偷吃的人，\n正是委托人自己。", "今天調查布丁失蹤案。\n偷吃的人，\n正是委託人自己。", "오늘은 푸딩 도난 사건.\n범인은 바로\n의뢰인이었다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"今日は、依頼がなかった。\n詰め将棋を一問、\n半日かけて解けなかった。", "No clients today. You spent hours on one chess problem and never solved it.", "今天没有人来委托。\n花了半天解一道残局，\n最后也没解开。", "今天沒有人來委託。\n花了半天解一道殘局，\n最後也沒解開。", "오늘은 의뢰가 없었다.\n체스 문제 하나를 한나절\n붙들고도 못 풀었다."}, Pic::Phone},
};
// 電話が鳴る前の、事務所の夜
constexpr Page kOffice[] = {
    {{"", "", "", "", ""}, {"あなたは探偵。\n街の片隅に、小さな\n事務所を構えている。", "You are a detective, with a small office in a quiet corner of town.", "你是一名侦探，\n在街角开着一间\n小小的事务所。", "你是一名偵探，\n在街角開著一間\n小小的事務所。", "당신은 탐정이다.\n거리 한구석에 작은\n사무소를 두고 있다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"時計は、もう十一時。\nこんな時間に、依頼人も\n来ないだろう。", "It is already eleven.\nNo client will come at this hour.", "已经十一点了。\n这么晚了，\n不会再有委托人来了。", "已經十一點了。\n這麼晚了，\n不會再有委託人來了。", "벌써 밤 열한 시.\n이 시간에 의뢰인이\n올 리도 없다."}, Pic::Phone},
    {{"", "", "", "", ""}, {"そろそろ帰ろうと、\n明かりに手を伸ばした。\nそのとき……", "You reach for the lamp, ready to go home.\nJust then...", "你伸手去关台灯，\n准备回家。\n就在这时……", "你伸手去關檯燈，\n準備回家。\n就在這時……", "집에 가려고 스탠드로\n손을 뻗었다.\n바로 그때……"}, Pic::Phone},
};
// 始まりの電話。下に「出る」「出ない」のボタンがあるので、2行まで
constexpr Page kCall = {{"", "", "", "", ""}, {"机の電話が、\n鳴りはじめた。", "The phone on your desk\nbegins to ring.", "桌上的电话\n响了起来。", "桌上的電話\n響了起來。", "책상 위의 전화가\n울리기 시작했다."}, Pic::Phone};
constexpr Tr kAnswerCall = {"電話に出る", "Answer", "接电话", "接電話", "전화를 받는다"};
constexpr Tr kIgnoreCall = {"出ない", "Ignore it", "不接", "不接", "받지 않는다"};
// 出なかったとき。3行まで。この後に「完」が出て、題名の画面に戻る
constexpr Tr kMissed = {"めんどくさい。\nあなたは電話を取らずに、\n家へ帰った。", "What a bother.\nYou let it ring\nand went home.", "真麻烦。\n你没有接电话，\n直接回家了。", "真麻煩。\n你沒有接電話，\n直接回家了。", "귀찮다.\n당신은 전화를 받지 않고\n집으로 돌아갔다."};

#define CALLER {"電話の声", "Voice on the phone", "电话里的声音", "電話裡的聲音", "전화 속 목소리"}
constexpr Page kPrologue[] = {
    {CALLER, {"夜分に申し訳ありません。\n探偵さまでしょうか。", "Forgive me for calling so late. Is this the detective?", "抱歉，深夜打扰您。\n请问是侦探吗？", "抱歉，深夜打擾您。\n請問是偵探嗎？", "밤늦게 죄송합니다.\n탐정님이신가요?"}, Pic::PhoneOff},
    {CALLER, {"丘の上の洋館を、\nご存じですか？", "Do you know the mansion\non the hill?", "您知道\n山丘上的洋馆吗？", "您知道\n山丘上的洋館嗎？", "언덕 위의 저택을\n알고 계신가요?"}, Pic::PhoneOff},
    {CALLER, {"父が亡くなりました。\n遺された謎を解きに、\n来ていただきたいのです。", "My father has died. Please come and solve the riddle he left behind.", "家父过世了。\n想请您来一趟，\n解开他留下的谜。", "家父過世了。\n想請您來一趟，\n解開他留下的謎。", "아버지가 돌아가셨습니다.\n남기신 수수께끼를 풀러\n와 주셨으면 합니다."}, Pic::PhoneOff},
    {{"", "", "", "", ""}, {"霧の深い夜、あなたは\n丘の上の洋館を訪ねた。", "One foggy night, you came\nto the mansion on the hill.", "雾气深重的夜里，你来到\n山丘上的洋馆。", "霧氣深重的夜裡，你來到\n山丘上的洋館。", "안개 짙은 밤, 당신은\n언덕 위의 저택을 찾았다."}, Pic::Road},
};
#undef CALLER

constexpr Page kBothOk = {{"娘", "Young woman", "年轻女子", "年輕女子", "젊은 여자"}, {"探偵さま、ですね。\nお待ちしておりました。\nどうぞ、お入りください。", "You must be the detective. I have been expecting you.\nPlease, do come in.", "您就是侦探吧。\n我一直在等您。\n请进。", "您就是偵探吧。\n我一直在等您。\n請進。", "탐정님이시군요.\n기다리고 있었습니다.\n어서 들어오세요."}, Pic::Door};
constexpr Page kCamOnly = {{"娘", "Young woman", "年轻女子", "年輕女子", "젊은 여자"}, {"お声が少し遠いようです。\nでも、お顔は見えました。\nどうぞ、お入りください。", "Your voice is a little faint, but I can see your face.\nPlease, do come in.", "您的声音有些远，\n不过我看见您的脸了。\n请进。", "您的聲音有點遠，\n不過我看見您的臉了。\n請進。", "목소리가 좀 멀게 들려요.\n그래도 얼굴은 보여요.\n어서 들어오세요."}, Pic::Door};
constexpr Page kMicOnly = {{"娘", "Young woman", "年轻女子", "年輕女子", "젊은 여자"}, {"探偵さま、ですね。\nお顔が暗くて見えませんが、\nどうぞ、お入りください。", "You must be the detective. It is too dark to see your face, but please, do come in.", "您就是侦探吧。\n太暗了，看不清您的脸，\n不过，请进。", "您就是偵探吧。\n太暗了，看不清您的臉，\n不過，請進。", "탐정님이시군요. 어두워서\n얼굴은 안 보이지만,\n어서 들어오세요."}, Pic::Door};
constexpr Page kNone = {{"娘", "Young woman", "年轻女子", "年輕女子", "젊은 여자"}, {"呼び鈴の調子が悪くて。\n探偵さまですよね？\nどうぞ、お入りください。", "The doorbell is acting up. You are the detective, aren't you?\nPlease, do come in.", "门铃有点不灵了。\n您就是侦探吧？\n请进。", "門鈴有點故障了。\n您就是偵探吧？\n請進。", "초인종이 말썽이네요.\n탐정님 맞으시죠?\n어서 들어오세요."}, Pic::Door};

constexpr Page kRequest[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"よく来てくださいました。\n娘の紗世と申します。", "Thank you for coming.\nI am Sayo, the daughter.", "谢谢您能来。\n我是他的女儿，纱世。", "謝謝您能來。\n我是他的女兒，紗世。", "와 주셔서 감사합니다.\n딸 사요라고 합니다."}, Pic::Saya},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"父の宗一郎は、書斎で\n息を引き取っていました。", "My father, Soichiro, was found in his study. He had already passed away.", "家父宗一郎，是在书房里\n停止呼吸的。", "家父宗一郎，是在書房裡\n停止呼吸的。", "아버지 소이치로는\n서재에서 숨을\n거두셨습니다."}, Pic::SayaSad},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"その手に握られていたのが、\n目の前にあるStackChanと、\n一枚のメモです。", "In his hands were the StackChan you see before you, and a single note.", "他手里握着的，就是\n您眼前的StackChan，\n和一张便条。", "他手裡握著的，就是\n您眼前的StackChan，\n和一張字條。", "그 손에 쥐고 계셨던 것이\n눈앞의 StackChan과\n쪽지 한 장입니다."}, Pic::StackChan},
};

// 手がかりを3つ見つけて書斎に戻ったとき。物音の後と、猫の動画の後（2つ目の絵は、動画の最後のコマを使う）
constexpr Page kNoise = {{"探偵", "Detective", "侦探", "偵探", "탐정"}, {"誰だ！\n誰かいるのか！？", "Who's there?!\nIs somebody in here?!", "谁？！\n有人在吗？！", "誰？！\n有人在嗎？！", "누구냐!\n거기 누구 있나?!"}, Pic::Study};
constexpr Page kJustCat = {{"探偵", "Detective", "侦探", "偵探", "탐정"}, {"なんだ、猫か。", "Oh. Just a cat.", "什么嘛，是猫啊。", "什麼嘛，是貓啊。", "뭐야, 고양이였군."}, Pic::Study};

// 縦書きで表示するメモ。右の行から順に並べる。1行9文字・5行まで。
// 意味: 部屋を暗くし、StackChan の頭（智恵の宿る処）を、戸を叩くように3回軽く叩く。
constexpr const char* kMemo[] = {
    "灯火ヲ悉ク滅シ",
    "闇ノ帳ヲ下ロスベシ",
    "然ル後",
    "智恵ノ宿ル処ヲ",
    "戸ノ如ク三タビ訪ヘ",
};
// 英語では横書き。1行ずつ中央にそろえる
constexpr const char* kMemoEn[] = {
    "Quench every lamp,",
    "let the veil of night fall.",
    "Then, where wisdom",
    "dwells, knock three times,",
    "as upon a door.",
};
constexpr const char* kMemoKo[] = {
    "등불을 모두 끄고",
    "어둠의 장막을 내려라",
    "그리한 뒤",
    "지혜가 깃든 곳을",
    "문처럼 세 번 치라",
};
// 中国語は縦書き。1行7文字・5行まで
constexpr const char* kMemoZh[] = {
    "悉灭灯火",
    "垂落夜幕",
    "而后",
    "于智慧所宿之处",
    "如叩门扉者三",
};
constexpr const char* kMemoTw[] = {
    "悉滅燈火",
    "垂落夜幕",
    "而後",
    "於智慧所宿之處",
    "如叩門扉者三",
};

// メモを読んだ後のセリフ
constexpr Page kPlea = {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"父は何かを伝えたかったはず。\n探偵さま、どうかこの謎を\n解いてください。", "He must have wanted to tell us something. Please, detective, solve this riddle.", "父亲一定想告诉我们什么。\n侦探，请您务必\n解开这个谜。", "父親一定想告訴我們什麼。\n偵探，請您務必\n解開這個謎。", "전하고 싶은 말이\n있으셨을 거예요. 부디 이\n수수께끼를 풀어 주세요."}, Pic::SayaPlea};

constexpr Tr kMenuOperate = {"スタックチャンを操作する", "Operate StackChan", "操作StackChan", "操作StackChan", "StackChan 조작하기"};

constexpr Tr kWho = {"どちら様でしょうか？", "Who is it, please?", "请问是哪位？", "請問是哪位？", "누구신가요?"};
constexpr Tr kName = {"お名前、伺えますか？", "May I have your name?", "可以告诉我您的名字吗？", "可以告訴我您的名字嗎？", "성함을 여쭤봐도 될까요?"};
constexpr Tr kNameHint = {"マイクに向かって名前を言ってください", "Say your name into the microphone", "请对着麦克风说出名字", "請對著麥克風說出名字", "마이크에 대고 이름을 말하세요"};
constexpr Tr kNameButton = {"名前を言う", "Say my name", "说出名字", "說出名字", "이름 말하기"};
constexpr Tr kPleaseWait = {"少々お待ちください", "One moment, please", "请稍等", "請稍候", "잠시만 기다려 주세요"};

// ---- 書斎 ----
constexpr Page kStudy[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"ここが父の書斎です。\n気になるものがあれば、\n調べてみてください。", "This is my father's study. If anything catches your eye, please take a closer look.", "这里是父亲的书房。\n若有在意的东西，\n请尽管查看。", "這裡是父親的書房。\n若有在意的東西，\n請儘管查看。", "아버지의 서재입니다.\n신경 쓰이는 것이 있으면\n살펴봐 주세요."}, Pic::Saya},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"私は自分の部屋におります。\nご用のときは、いつでも\nお声をかけてください。", "I shall be in my own room. Should you need anything, please come and see me.", "我会在自己的房间里。\n有事的话，\n请随时来找我。", "我會在自己的房間裡。\n有事的話，\n請隨時來找我。", "저는 제 방에 있을게요.\n필요하시면 언제든\n찾아와 주세요."}, Pic::Saya},
};

// ---- 紗世の部屋 ----
// 右上のボタンから、いつでも訪ねられる。手がかりについて尋ねると、ヒントになることを言う。
// この紗世は偽者なので、娘らしくないところを、気づくかどうかくらいに混ぜてある
constexpr Tr kSayoRoom = {"紗世の部屋", "Sayo's room", "纱世的房间", "紗世的房間", "사요의 방"};
constexpr Tr kSayoAsk = {"何について、お話ししましょう？", "What shall we talk about?", "想聊些什么呢？", "想聊些什麼呢？", "무엇이 궁금하세요?"};
// 迎えるときの言葉。初めて訪ねたとき、まだ絵がないとき、絵を手に入れたとき、絵がそろったかダイヤルが出たとき
constexpr Page kSayoGreet[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"久しぶりの部屋なもので、\nどうも落ち着かなくて……。\n何か、ご用でしょうか？", "I have not used this room in so long. I cannot settle... Did you need something?", "好久没待在这房间了，\n总有些静不下心……\n您有什么事吗？", "好久沒待在這房間了，\n總有些靜不下心……\n您有什麼事嗎？", "오랜만에 온 방이라\n마음이 안 놓이네요……\n무슨 일이신가요?"}, Pic::SayaSad},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"探偵さま。\n父の遺した謎は、\n解けそうでしょうか？", "Detective. My father's riddle... do you think you can solve it?", "侦探。\n家父留下的谜，\n能解开吗？", "偵探。\n家父留下的謎，\n能解開嗎？", "탐정님.\n아버지의 수수께끼는\n풀릴 것 같나요?"}, Pic::SayaPlea},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"少しずつ、近づいている\nのですね。……父は、何を\n隠していたのでしょう。", "So you are getting closer, little by little. What was my father hiding, I wonder...", "一点一点，接近了呢。\n……父亲他，\n究竟藏了什么呢？", "一點一點，接近了呢。\n……父親他，\n究竟藏了什麼呢？", "조금씩 다가가고 있군요.\n……아버지는 무엇을\n숨기셨던 걸까요."}, Pic::SayaSad},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"もうすぐ、なのですね。\n……ふふ。とても、\n楽しみにしております。", "It will not be long now, will it? ...Hm-hm. I am so looking forward to it.", "就快了呢。\n……呵呵，\n我非常期待。", "就快了呢。\n……呵呵，\n我非常期待。", "이제 곧이군요.\n……후훗. 정말\n기대하고 있을게요."}, Pic::Saya},
};
// 父のメモのほかは、書斎でその品を一度調べるまで選べない。尋ねるたびに、答えを順に言う
constexpr Page kSayoMemo[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"父のメモ、ですか……。\nよく分かりませんけれど、\n部屋を暗くするのでしょうか？", "My father's memo...? I do not quite follow it, but might one darken the room?", "父亲的便条吗……\n我也不太明白，\n是要把房间弄暗吗？", "父親的字條嗎……\n我也不太明白，\n是要把房間弄暗嗎？", "아버지의 쪽지요……?\n잘 모르겠지만, 방을\n어둡게 하는 걸까요?"}, Pic::SayaSad},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"「三タビ」とありますね。\n何かを、三度\n叩くのでしょうか？", "It says \"three times\", does it not? Is there something one should knock on?", "上面写着“三”呢。\n是要把什么东西，\n敲三下吗？", "上面寫著「三」呢。\n是要把什麼東西，\n敲三下嗎？", "「세 번」이라고 있네요.\n무언가를 세 번\n두드리는 걸까요?"}, Pic::SayaPlea},
};
constexpr Page kSayoNote[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"父が、こんな文章を……。\n何かに合わせて、手拍子を\nするのでしょうか？", "My father wrote such a thing...? Might one clap along, in time with something?", "父亲竟写过这种文章……\n是要跟着什么，\n一起拍手吗？", "父親竟寫過這種文章……\n是要跟著什麼，\n一起拍手嗎？", "아버지가 이런 글을……?\n무언가에 맞춰\n손뼉을 치는 걸까요?"}, Pic::SayaSad},
};
constexpr Page kSayoTarot[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"逆さま……。逆さまの男は、\n北欧神話のオーディンだと\nいう説もあるそうですよ。", "Upside down... Some say this upside-down man is Odin, from the old Norse myths.", "倒着……倒吊的男人，\n也有人说，他就是\n北欧神话里的奥丁。", "倒著……倒吊的男人，\n也有人說，他就是\n北歐神話裡的奧丁。", "거꾸로…… 거꾸로 된\n이 남자가 북유럽 신화의\n오딘이라는 설도 있대요."}, Pic::Saya},
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"太陽は、光を表すの\nでしょうか？　でも、なぜ\n逆さまなのでしょう……。", "Does the sun stand for light, I wonder? But then, why is he upside down...?", "太阳代表的是光吗？\n可是，为什么\n要倒过来呢……", "太陽代表的是光嗎？\n可是，為什麼\n要倒過來呢……", "태양은 빛을 뜻할까요?\n그런데 왜\n거꾸로일까요……"}, Pic::SayaSad},
};
constexpr Page kSayoBook[] = {
    {{"紗世", "Sayo", "纱世", "紗世", "사요"}, {"見えない光で、離れた物を？\nふふっ。まるでリモコン\nみたいですね。", "Moving distant things with a light no one can see? Hee hee! Just like a remote control.", "用看不见的光操纵远处？\n呵呵，简直就像\n遥控器一样呢。", "用看不見的光操縱遠處？\n呵呵，簡直就像\n遙控器一樣呢。", "보이지 않는 빛으로요?\n후훗. 꼭 리모컨\n같네요."}, Pic::Saya},
};
struct Topic {
    Tr label;
    const Page* answers;
    int count;
};
constexpr Topic kTopics[] = {
    {{"父のメモについて", "Father's memo", "关于父亲的便条", "關於父親的字條", "아버지의 쪽지"}, kSayoMemo, 2},
    {{"黒い手帳について", "Black notebook", "关于黑色手账", "關於黑色手帳", "검은 수첩"}, kSayoNote, 1},
    {{"タロットについて", "Tarot cards", "关于塔罗牌", "關於塔羅牌", "타로 카드"}, kSayoTarot, 2},
    {{"念力研究について", "Telekinesis", "关于念力研究", "關於念力研究", "염력 연구"}, kSayoBook, 1},
};

// カセットテープのわらべ歌。歌声は assets/warabe.mp3。
// 意味: StackChan を横に寝かせ、数を数えながら触らずに待つと（10秒）、寝言で絵を教える。
struct SongLine {
    Tr text;
    uint32_t at;  // 歌い始める時刻（ミリ秒）。assets/warabe.mp3 に合わせる
};
constexpr SongLine kSong[] = {
    {{"ねんねこ ねんねこ ちいさなぼうや", "Hush-a-bye, my little one", "睡吧 睡吧 小小的宝宝", "睡吧 睡吧 小小的寶寶", "자장자장 작은 아가야"}, 0},
    {{"おみみをかたっぽ まくらにあずけ", "Lay one ear upon the pillow", "一只耳朵 贴在枕头上", "一隻耳朵 貼在枕頭上", "한쪽 귀를 베개에 대고"}, 8500},
    {{"ひとつ ふたつ みっつ よっつ", "One and two, three and four", "一 二 三 四 慢慢地数", "一 二 三 四 慢慢地數", "하나 둘 셋 넷 천천히"}, 17200},
    {{"おててはおひざ しずかにおまち", "Hands in your lap, wait quietly", "小手放膝上 静静地等", "小手放膝上 靜靜地等", "손은 무릎에, 조용히 기다려"}, 25800},
    {{"おきてはいえぬ しるしのひみつ", "A secret sign, untold awake", "醒着不能说 图案的秘密", "醒著不能說 圖案的祕密", "깨면 말 못 할 표식의 비밀"}, 34500},
    {{"ゆめのすきまに ぽつり ぽつり", "Slips from dreams, bit by bit", "在梦的缝隙 轻轻吐露", "在夢的縫隙 輕輕吐露", "꿈 틈새로 한 마디 두 마디"}, 43100},
};
constexpr Tr kTapeLabel = {"1973年録音 童歌", "Lullaby, rec. 1973", "1973年录音 童谣", "1973年錄音 童謠", "1973년 녹음 동요"};
// 音源を作った ElevenMusic の無料プランで求められるクレジット。音源を替えないかぎり消さないこと
constexpr const char* kSongCredit = "Made with ElevenMusic";

// 黒い手帳。意味: LED が光るのに合わせて手を叩く。
constexpr Tr kNote[] = {
    {"闇に脈打つ《刻光》が", "When the PULSELIGHT", "当暗中脉动的《刻光》", "當暗中脈動的《刻光》", "어둠에 뛰는 《섬광》이"},
    {"目醒めし刹那、両の掌で", "wakes in the dark, let thy", "觉醒之刹那，以双掌", "覺醒之剎那，以雙掌", "눈뜨는 찰나, 두 손으로"},
    {"《雷鳴》を打ち鳴らせ！", "palms strike THUNDER!", "奏响《雷鸣》吧！", "奏響《雷鳴》吧！", "《뇌명》을 울려라!"},
    {"光が眠らば、沈黙せよ。", "When it sleeps, be silent.", "光若沉眠，便归于沉默。", "光若沉眠，便歸於沉默。", "빛이 잠들면 침묵하라."},
};

// 古い金庫の銘板。意味: StackChan をダイヤルの代わりに持ち上げ、台座ごと右へ90度、左へ270度、右へ180度回す。
// 首だけを回すとモーターを傷めるので、持ち上げて回すように書いてある。
constexpr Tr kSafe[] = {
    {"ツマミ失ハレタリ", "The dial is lost:", "旋钮已失", "旋鈕已失", "손잡이 없도다"},
    {"機械ヲ以テ代ヘヨ", "use the machine.", "当以机械代之", "當以機械代之", "기계로 대신하라"},
    {"", "", "", "", ""},
    {"右回リ　壱", "Right turn  I", "右转　壹", "右轉　壹", "시계 방향  I"},
    {"左回リ　参", "Left turn  III", "左转　叁", "左轉　參", "반시계 방향  III"},
    {"右回リ　弐", "Right turn  II", "右转　贰", "右轉　貳", "시계 방향  II"},
    {"", "", "", "", ""},
    {"持チ上ゲテ回セ", "Lift it to turn.", "须提起而转之", "須提起而轉之", "들어 올려 돌려라"},
    {"首ハ捻ルベカラズ", "Twist no neck.", "切勿扭其颈", "切勿扭其頸", "목은 비틀지 마라"},
};

// 紙の3Dメガネに添えられた文。意味: 操作の画面で、StackChan のカメラに赤いものと青いものを写す。
constexpr Tr kGlasses[] = {
    {"紅キ物ト　蒼キ物ヲ", "A thing of red, a thing of blue:", "红色之物　蓝色之物", "紅色之物　藍色之物", "붉은 것과 푸른 것을"},
    {"ソノ瞳ニ　映スベシ", "let that eye behold the two.", "当映于　彼之瞳中", "當映於　彼之瞳中", "그 눈동자에 비추어라"},
};

// 学術書「念力研究」。開いた本の右のページに2行、左に2行、縦書きで表示する。1行10文字・4行まで。
// 意味: 赤外線リモコンを StackChan に向けて押す。3Dメガネがうまくいかないときの、もう一つの解き方。
constexpr Tr kBookTitle = {"念力研究", "Telekinesis", "念力研究", "念力研究", "염력 연구"};
constexpr const char* kBook[] = {
    "人の目には映らぬ光",
    "遠く離れた物を操る力",
    "汝の住まう世界より",
    "我にその光を授けよ",
};
// 英語では横書き。左のページ、右のページの順
constexpr const char* kBookEn[] = {
    "A light\nno human eye\ncan see,\na power to\nmove things\nfrom afar.",
    "From the\nworld where\nthou dwellest,\nbestow that\nlight on me.",
};
constexpr const char* kBookKo[] = {
    "사람 눈에는\n보이지 않는\n빛이여,\n먼 것을\n움직이는 힘.",
    "그대가 사는\n세상으로부터\n내게 그 빛을\n내려 다오.",
};
constexpr const char* kBookZh[] = {
    "人眼所不能见之光",
    "操纵远方之物的力量",
    "自汝所居之世界",
    "将那道光赐予我",
};
constexpr const char* kBookTw[] = {
    "人眼所不能見之光",
    "操縱遠方之物的力量",
    "自汝所居之世界",
    "將那道光賜予我",
};

constexpr Tr kHanged = {"吊るされた男", "Hanged Man", "倒吊人", "吊人", "매달린 남자"};
constexpr Tr kSun = {"太陽", "Sun", "太阳", "太陽", "태양"};

// 品や場所を初めて選んだときだけ出る解説。謎の答えにつながることは書かない
constexpr Tr kDeskIntro = {"父が使っていた机だ。\nいろいろな品が置いてある。", "Her father's desk.\nAll sorts of things lie here.", "这是她父亲用过的书桌。\n上面放着各种东西。", "這是她父親用過的書桌。\n上面放著各種東西。", "아버지가 쓰던 책상이다.\n여러 물건이 놓여 있다."};
constexpr Tr kShelfIntro = {"古い本がぎっしり並ぶ本棚だ。\n木箱がひとつ置かれている。", "A bookcase packed with old books, and one wooden box.", "塞满旧书的书架。\n上面放着一个木箱。", "塞滿舊書的書架。\n上面放著一個木箱。", "낡은 책이 가득한 책장.\n나무 상자가 하나 있다."};
constexpr Tr kTapeIntro = {"古いカセットテープだ。\n幸いにも書斎にBOOMBOXが\nあるので、再生できる。", "An old cassette tape. Luckily, there is a boombox in the study to play it on.", "一盘旧磁带。\n幸好书房里有台BOOMBOX，\n可以播放。", "一捲舊錄音帶。\n幸好書房裡有台BOOMBOX，\n可以播放。", "오래된 카세트테이프다.\n마침 서재에 BOOMBOX가\n있어서 재생할 수 있다."};
constexpr Tr kNoteIntro = {"黒い革の手帳だ。\n開くと、走り書きがあった。", "A black leather notebook.\nInside is a hurried scrawl.", "一本黑色皮面的手账。\n里面是潦草的字迹。", "一本黑色皮面的手帳。\n裡面是潦草的字跡。", "검은 가죽 수첩이다.\n휘갈겨 쓴 글이 있다."};
constexpr Tr kTarotIntro = {"二枚のタロットカードだ。\n並べて置かれている。", "Two tarot cards,\nlaid side by side.", "两张塔罗牌，\n并排摆放着。", "兩張塔羅牌，\n並排擺放著。", "타로 카드 두 장이다.\n나란히 놓여 있다."};
constexpr Tr kSafeIntro = {"古い金庫だ。\n扉の横に紙が貼ってある。", "An old safe. A sheet of paper is posted beside it.", "一个旧保险柜。\n柜门旁贴着一张纸。", "一個舊保險箱。\n箱門旁貼著一張紙。", "낡은 금고다.\n옆에 종이가 붙어 있다."};
constexpr Tr kGlassesIntro = {"紙でできた3Dメガネだ。\n短い文が添えられている。", "Paper 3D glasses,\nwith a short verse attached.", "一副纸做的3D眼镜。\n附着一段短文。", "一副紙做的3D眼鏡。\n附著一段短文。", "종이로 만든 3D 안경이다.\n짧은 글이 붙어 있다."};
constexpr Tr kBookIntro = {"『念力研究』という学術書だ。\nしおりが挟んである。", "A scholarly book titled \"Telekinesis\". A bookmark has been left in it.", "名为《念力研究》的学术书。\n里面夹着一张书签。", "名為《念力研究》的學術書。\n裡面夾著一張書籤。", "학술서 《염력 연구》다.\n책갈피가 끼워져 있다."};
constexpr Tr kToyIntro = {"木箱の迷路だ。\n中で何かがカタカタ鳴っている。", "A wooden maze box.\nSomething rattles inside.", "一个木箱迷宫。\n里面有东西在咔嗒作响。", "一個木箱迷宮。\n裡面有東西在喀噠作響。", "나무 상자 미로다.\n속에서 뭔가 달그락댄다."};
constexpr Tr kKeyFound = {"木箱の底が開き、\n小さな鍵が落ちてきた。", "The bottom of the box opened, and a small key fell out.", "木箱的底部打开，\n掉出了一把小钥匙。", "木箱的底部打開，\n掉出了一把小鑰匙。", "상자 바닥이 열리더니\n작은 열쇠가 떨어졌다."};
constexpr Tr kDrawerLocked = {"机の引き出しだ。\n小さな鍵がかかっている。", "The desk drawer.\nIt has a small lock on it.", "书桌的抽屉。\n上着一把小锁。", "書桌的抽屜。\n上著一把小鎖。", "책상 서랍이다.\n작은 자물쇠가 걸려 있다."};
constexpr Tr kDrawerKey = {"鍵を使う", "Use the key", "使用钥匙", "使用鑰匙", "열쇠 사용"};
constexpr Tr kDrawerOpen = {"一枚の紙が入っている。", "There is a sheet of paper.", "里面有一张纸。", "裡面有一張紙。", "종이 한 장이 들어 있다."};
constexpr Tr kDrawerTake = {"手に取る", "Take it", "拿起来", "拿起來", "집어 들기"};

// 引き出しに入っていた紙。五芒星の絵の横に、縦書きで表示する。1行8文字・4行まで。
// 意味: 操作の画面に映る StackChan の顔の上に、指で、この星を一筆書きする。
constexpr const char* kLetter[] = {
    "指ヲ筆トシ",
    "離サズ一息ニ",
    "此ノ星ヲ",
    "機械ノ顔ニ描ケ",
};
// 英語では横書き
constexpr const char* kLetterEn[] = {
    "Let thy finger",
    "be the quill.",
    "In one breath,",
    "never lifting,",
    "draw this star",
    "on the face of",
    "the machine.",
};
constexpr const char* kLetterKo[] = {
    "손가락을",
    "붓으로 삼아",
    "단숨에",
    "떼지 말고",
    "이 별을",
    "기계의 얼굴에",
    "그려라.",
};
// 中国語は縦書き。1行6文字・3行まで
constexpr const char* kLetterZh[] = {
    "以指为笔",
    "一笔而成",
    "绘星于机械颜",
};
constexpr const char* kLetterTw[] = {
    "以指為筆",
    "一筆而成",
    "繪星於機械顏",
};

// ---- ダイヤルを合わせた後 ----
// StackChan の画面に、本物の紗世の写真とともに映る。在り処の地図には地名を出さない
constexpr Tr kPhoto[] = {{"わが娘　紗世", "My daughter, Sayo", "吾女　纱世", "吾女　紗世", "나의 딸, 사요"}, {"遺産の在り処を　ここに示す", "Here is where my legacy lies.", "遗产所在　示于此处", "遺產所在　示於此處", "유산의 위치를 여기 남긴다"}};
constexpr Tr kMapTitle = {"遺産の在り処", "Where the legacy lies", "遗产所在之处", "遺產所在之處", "유산이 있는 곳"};

constexpr Page kTruth[] = {
    {{"", "", "", "", ""}, {"写真の娘は、あなたを\n館に招き入れた女とは\nまるで別人だった。", "The girl in the photo looked nothing like the woman who had let you into the mansion.", "照片上的女孩，\n和迎你进门的女人\n完全不是同一个人。", "照片上的女孩，\n和迎你進門的女人\n完全不是同一個人。", "사진 속의 딸은 당신을\n맞이한 여자와는 전혀\n다른 사람이었다."}, Pic::Shadow},
    {{"紗世？", "Sayo?", "纱世？", "紗世？", "사요?"}, {"……あら。\n見てしまったのね。", "...Oh, my.\nSo you have seen it.", "……哎呀。\n被你看到了呢。", "……哎呀。\n被你看到了呢。", "......어머.\n보고 말았네."}, Pic::Villain},
    {{"偽の紗世", "False Sayo", "假纱世", "假紗世", "가짜 사요"}, {"宗一郎とは、長いこと\n一緒に稼いだ仲だったわ。\n人には言えない仕事でね。", "Soichiro and I made money together for years, in work one doesn't speak of.", "我和宗一郎，很多年来\n一直是一起赚钱的搭档。\n干的是见不得人的活。", "我和宗一郎，很多年來\n一直是一起賺錢的搭檔。\n做的是見不得人的事。", "소이치로와는 오랫동안\n함께 돈을 벌었지. 남에게\n말 못 할 일로."}, Pic::Villain},
    {{"偽の紗世", "False Sayo", "假纱世", "假紗世", "가짜 사요"}, {"でもあの人、金の取り分で\n揉めはじめたの。だから、\n消えてもらったわ。", "But then he began to quarrel over his share of the gold.\nSo I got rid of him.", "可他后来为了分金子，\n跟我起了争执。所以，\n我就让他消失了。", "可他後來為了分金子，\n跟我起了爭執。所以，\n我就讓他消失了。", "그런데 금을 나누다가\n다투기 시작했어. 그래서\n사라지게 했지."}, Pic::Villain},
    {{"偽の紗世", "False Sayo", "假纱世", "假紗世", "가짜 사요"}, {"本物の紗世も、一緒にね。\n金の在り処だけが、\n分からなかったのよ。", "The real Sayo, too. The one thing I never found was where the gold was.", "真正的纱世，也一起。\n只有金子藏在哪里，\n我一直不知道。", "真正的紗世，也一起。\n只有金子藏在哪裡，\n我一直不知道。", "진짜 사요도 함께 말이야.\n금이 어디 있는지만\n알 수가 없었지."}, Pic::VillainKnife},
    {{"偽の紗世", "False Sayo", "假纱世", "假紗世", "가짜 사요"}, {"ご苦労さま、探偵さん。\n在り処がわかれば、\nもうお前に用はないわ。", "Well done, detective. Now that I know, you are of no more use to me.", "辛苦你了，侦探。\n既然知道了地方，\n你就没有用处了。", "辛苦你了，偵探。\n既然知道了地方，\n你就沒有用處了。", "수고했어, 탐정 양반.\n장소를 알았으니 이제\n너한테 볼일은 없어."}, Pic::VillainKnife},
};

// 戦い。1行18文字・2行まで
constexpr Tr kHero = {"たんてい", "DETECTIVE", "侦探", "偵探", "탐정"};
constexpr Tr kCommands[] = {{"こうげき", "FIGHT", "攻击", "攻擊", "공격"}, {"スタックチャンに　たのむ", "ASK STACKCHAN", "拜托StackChan", "拜託StackChan", "StackChan에게 부탁"}, {"にげる", "RUN", "逃跑", "逃跑", "도망"}};
constexpr Tr kAppear = {"にせの　サヨが　あらわれた！", "False SAYO appeared!", "假纱世出现了！", "假紗世出現了！", "가짜 사요가 나타났다!"};
constexpr Tr kAttack = {"たんていの　こうげき！\nサヨに　ダメージを　あたえた！", "DETECTIVE attacks!\nSAYO takes damage!", "侦探发动攻击！\n对纱世造成了伤害！", "偵探發動攻擊！\n對紗世造成了傷害！", "탐정의 공격!\n사요에게 피해를 입혔다!"};
constexpr Tr kWon = {"かいしんの　いちげき！\nにせの　サヨを　たおした！", "A critical hit!\nFalse SAYO was defeated!", "会心一击！\n打倒了假纱世！", "會心一擊！\n打倒了假紗世！", "회심의 일격!\n가짜 사요를 쓰러뜨렸다!"};  // 3回目の「こうげき」
constexpr Tr kSpell = {"スタックチャンは即死魔法をとなえた。\nサヨはしななかった。", "STACKCHAN cast a death spell.\nSAYO did not die.", "StackChan咏唱了即死魔法。\n纱世没有死。", "StackChan詠唱了即死魔法。\n紗世沒有死。", "StackChan은 즉사 마법을 외웠다.\n사요는 죽지 않았다."};
constexpr Tr kRun = {"たんていは　にげだした！\nしかし　とびらが　あかない！", "DETECTIVE tried to run!\nBut the door will not open!", "侦探想要逃跑！\n可是门打不开！", "偵探想要逃跑！\n可是門打不開！", "탐정은 도망치려 했다!\n하지만 문이 열리지 않는다!"};
constexpr Tr kDamage = {"サヨの　こうげき！\nたんていは　９の　ダメージ！", "SAYO attacks!\nDETECTIVE takes 9 damage!", "纱世发动攻击！\n侦探受到了9点伤害！", "紗世發動攻擊！\n偵探受到了9點傷害！", "사요의 공격!\n탐정은 9의 피해를 입었다!"};
constexpr Tr kEndure = {"サヨの　こうげき！\nたんていは　ふみとどまった！", "SAYO attacks!\nDETECTIVE hangs on!", "纱世发动攻击！\n侦探撑住了！", "紗世發動攻擊！\n偵探撐住了！", "사요의 공격!\n탐정은 버텨 냈다!"};

constexpr Page kEnding[] = {
    {{"", "", "", "", ""}, {"女は、もう動かない。\n館に静けさが戻った。", "The woman moves no more.\nSilence has returned to the mansion.", "女人已经不再动弹。\n洋馆恢复了寂静。", "女人已經不再動彈。\n洋館恢復了寂靜。", "여자는 이제 움직이지\n않는다. 저택에 정적이\n돌아왔다."}, Pic::Hall},
    {{"", "", "", "", ""}, {"警察に言うわけにも\nいかない。話せば、\n金のことも知れてしまう。", "You cannot go to the police. If you talk, they will learn about the gold as well.", "也不能报警。\n一旦说出来，金子的事\n也会被人知道。", "也不能報警。\n一旦說出來，金子的事\n也會被人知道。", "경찰에 말할 수도 없다.\n말하면 금에 대해서도\n알려지고 만다."}, Pic::Hall},
    {{"", "", "", "", ""}, {"手元のStackChanには、\n遺産の在り処が\nまだ光っている。", "On the StackChan in your hands, the hiding place of the legacy is still glowing.", "手中的StackChan上，\n遗产的所在之处\n仍在发光。", "手中的StackChan上，\n遺產的所在之處\n仍在發光。", "손안의 StackChan에는\n유산이 있는 곳이\n아직 빛나고 있다."}, Pic::Device},
    {{"", "", "", "", ""}, {"あなたは一人、\n霧の中へ歩き出した。", "Alone, you walked away into the fog.", "你独自一人，\n走进了雾中。", "你獨自一人，\n走進了霧中。", "당신은 홀로\n안개 속으로 걸어갔다."}, Pic::Fog},
};
constexpr Tr kTitle = {"洋館の遺言", "The Mansion's Will", "洋馆的遗言", "洋館的遺言", "저택의 유언"};
constexpr Tr kFin = {"完", "The End", "完", "完", "끝"};

// 「完」の後の案内。クリア後に遊べる「別の物語」を紹介する
constexpr Tr kAfterword[] = {
    {"「洋館の遺言」の物語と仕掛けは、\n人間が考えました。", "A human created the story and puzzles of \"The Mansion's Will\".", "《洋馆的遗言》的故事和机关\n是由人类构思的。", "《洋館的遺言》的故事和機關\n是由人類構思的。", "「저택의 유언」의 이야기와 장치는 사람이 생각했습니다."},
    {"追加コンテンツとして、物語と仕掛けを\nAI が考えた話を8つ用意しました。", "As extra content, there are eight more tales. AI created their stories and puzzles.", "作为追加内容，还准备了八个\n由AI构思故事和机关的作品。", "作為追加內容，還準備了八個\n由AI構思故事和機關的作品。", "추가 콘텐츠로, AI가 이야기와 장치를 생각한 작품 여덟 편을 준비했습니다."},
    {"よかったら、メインメニューの\n「別の物語」から遊んでください。", "If you like, try them from \"More tales\" on the main menu.", "有兴趣的话，请从主菜单的\n“其他故事”进去玩玩看。", "有興趣的話，請從主選單的\n「其他故事」進去玩玩看。", "괜찮으시다면 메인 메뉴의 「다른 이야기」에서 즐겨 주세요."},
};
constexpr Tr kToMenu = {"メインメニューに戻る", "Back to main menu", "返回主菜单", "返回主選單", "메인 메뉴로 돌아가기"};

}  // namespace story

// StackChan の画面に出す案内。機械の表示なので、人格のある話し方はしない。
namespace ui {
constexpr Tr kBack = {"戻る", "Back", "返回", "返回", "뒤로"};
constexpr Tr kContinue = {"続きから", "Continue", "继续", "繼續", "이어하기"};
constexpr Tr kNewGame = {"はじめから", "New game", "重新开始", "重新開始", "처음부터"};
// 初めて操作するときに流れる起動画面。答えと間違われないよう、意味ありげな数字は入れない
constexpr const char* kBoot[] = {
    "StackChan boot loader",
    "",
    "[ OK ] memory check",
    "[ OK ] mount /system",
    "[ OK ] mount /data",
    "[ OK ] start power manager",
    "[ OK ] load display driver",
    "[ OK ] load audio driver",
    "[ OK ] load camera driver",
    "[ OK ] load servo driver",
    "[ OK ] load led driver",
    "[ OK ] scan i2c bus",
    "[ OK ] calibrate sensors",
    "[ OK ] load fonts",
    "[ OK ] load face data",
    "",
    "starting self test",
};
// 首を手で回したときの警告
constexpr Tr kWarnTitle = {"首を回さないでください", "Do not twist the neck", "请勿扭转头部", "請勿扭轉頭部", "목을 돌리지 마세요"};
constexpr Tr kWarn[] = {
    {"モーターの故障につながります。", "It can break the motor.", "这样会损坏马达。", "這樣會損壞馬達。", "모터가 고장 날 수 있습니다."},
    {"向きを変えるときは、足ごと", "To turn it, lift the whole", "想改变朝向时，请连同底座", "想改變朝向時，請連同底座", "방향을 바꿀 때는 받침대째"},
    {"体を持ち上げて回してください。", "body, base and all.", "把整个机身抱起来转动。", "把整個機身抱起來轉動。", "몸 전체를 들어서 돌리세요."},
    {"体ごと回すと認識します。", "That is how turns are sensed.", "整体转动才能被识别。", "整體轉動才能被辨識。", "통째로 돌려야 인식합니다."},
};
constexpr Tr kWave = {"カメラの前で手を振ってください", "Wave in front of the camera", "请在摄像头前挥挥手", "請在鏡頭前揮揮手", "카메라 앞에서 손을 흔드세요"};
constexpr Tr kWaveOk = {"動きを検知しました", "Motion detected", "检测到动作", "偵測到動作", "움직임을 감지했습니다"};
constexpr Tr kClap = {"手を2回たたいてください", "Clap your hands twice", "请拍两下手", "請拍兩下手", "손뼉을 두 번 치세요"};
constexpr Tr kClapOk = {"音を検知しました", "Sound detected", "检测到声音", "偵測到聲音", "소리를 감지했습니다"};
constexpr Tr kWhite = {"白いものを写してください", "Show it something white", "请把白色的东西对准摄像头", "請把白色的東西對準鏡頭", "하얀 것을 카메라에 비추세요"};
constexpr Tr kWhiteOk = {"白を検知しました", "White detected", "检测到白色", "偵測到白色", "흰색을 감지했습니다"};
constexpr Tr kWhiteFail = {"白を確認できませんでした", "White was not detected", "未能检测到白色", "未能偵測到白色", "흰색을 확인하지 못했습니다"};
constexpr Tr kWhiteRisk = {"色を見分けにくくなることがあります", "Colors may be harder to tell apart", "之后可能较难分辨颜色", "之後可能較難分辨顏色", "색을 구별하기 어려울 수 있습니다"};
constexpr Tr kRetry = {"もう一度", "Try again", "再试一次", "再試一次", "다시 시도"};
constexpr Tr kGoAhead = {"このまま進む", "Go on anyway", "就这样继续", "就這樣繼續", "그대로 진행"};
constexpr Tr kStroke = {"頭を前から後ろへ\nなでてください", "Stroke the head\nfrom front to back", "请从前往后\n抚摸头部", "請從前往後\n撫摸頭部", "머리를 앞에서 뒤로\n쓰다듬어 주세요"};
constexpr Tr kStrokeOk = {"タッチを検知しました", "Touch detected", "检测到触摸", "偵測到觸摸", "터치를 감지했습니다"};
constexpr Tr kNotebook = {"メモ", "Notes", "笔记", "筆記", "노트"};
constexpr Tr kSettings = {"設定", "Settings", "设置", "設定", "설정"};
constexpr Tr kLanguage = {"言語 / Language", "言語 / Language", "语言 / Language", "語言 / Language", "언어 / Language"};
constexpr Tr kVolume = {"音量", "Volume", "音量", "音量", "음량"};
constexpr Tr kToTitle = {"メニューに戻る", "Main menu", "返回主菜单", "返回主選單", "메뉴로 돌아가기"};
constexpr Tr kHint = {"ヒント", "Hints", "提示", "提示", "힌트"};
constexpr Tr kHintTabs[] = {{"ヒント1", "Hint 1", "提示1", "提示1", "힌트1"}, {"ヒント2", "Hint 2", "提示2", "提示2", "힌트2"}, {"ヒント3", "Hint 3", "提示3", "提示3", "힌트3"}};

// ---- ヒント1。センサーの説明書。文は1行19文字・3行まで ----
constexpr Tr kNext = {"次へ", "Next", "下一个", "下一個", "다음"};
enum class Part { Screen, Head, Light, Near, Mic, Camera, Tilt, Turn, Magnet, Remote, Nfc, Led, Speaker, Wifi };
struct Sensor {
    Tr name;
    Tr text;
    int x, y, r;  // 図の中で印を付ける所。中に入っていて見えないものは、図の真ん中
};
constexpr Sensor kSensors[] = {  // 並び順は Part と同じ
    {{"タッチ画面", "Touch screen", "触摸屏", "觸控螢幕", "터치 화면"}, {"指で触れた場所がわかります。\n右の枠の中をなぞってください。", "Knows where you touch.\nTrace inside the frame on the right.", "能知道手指触碰的位置。\n请在右边的框里滑动手指。", "能知道手指觸碰的位置。\n請在右邊的框裡滑動手指。", "손가락이 닿은 위치를 압니다.\n오른쪽 틀 안을 문질러 보세요."}, 48, 35, 24},
    {{"頭のタッチ", "Head touch", "头部触摸", "頭部觸控", "머리 터치"}, {"頭の上の3か所で、触れたことを\n感じ取ります。\n指先で軽く触れてください。", "Feels touch at three spots on top of the head. Touch lightly with a fingertip.", "头顶有3处可以感应触摸。\n请用指尖轻轻触碰。", "頭頂有3處可以感應觸摸。\n請用指尖輕輕觸碰。", "머리 위 3곳에서 접촉을 느낍니다.\n손끝으로 가볍게 만져 보세요."}, 32, 0, 11},
    {{"照度センサー", "Light sensor", "光线传感器", "亮度感測器", "조도 센서"}, {"まわりの明るさを測ります。\n画面の下を手で覆ったり、\nライトを当てたりしてください。", "Measures the light around it. Cover the area below the screen, or shine a light there.", "测量周围的亮度。\n请用手遮住屏幕下方，\n或用灯光照一照。", "測量周圍的亮度。\n請用手遮住螢幕下方，\n或用燈光照一照。", "주변의 밝기를 잽니다.\n화면 아래를 손으로 가리거나\n빛을 비춰 보세요."}, 61, 68, 7},
    {{"近接センサー", "Proximity sensor", "接近传感器", "近接感測器", "근접 센서"}, {"赤外線のはね返りで、近さを測ります。\n画面の下に、手を近づけたり\n離したりしてください。", "Measures closeness with infrared. Move your hand toward and away from the area below the screen.", "利用红外线的反射测量远近。\n请把手靠近屏幕下方，\n再慢慢移开。", "利用紅外線的反射測量遠近。\n請把手靠近螢幕下方，\n再慢慢移開。", "적외선 반사로 거리를 잽니다.\n화면 아래에서 손을\n가까이했다 멀리해 보세요."}, 61, 68, 7},
    {{"マイク", "Microphone", "麦克风", "麥克風", "마이크"}, {"音の大きさを測ります。\n声を出したり、手を叩いたり\nしてください。", "Measures how loud sounds are.\nSpeak, or clap your hands.", "测量声音的大小。\n请说说话，或拍拍手。", "測量聲音的大小。\n請說說話，或拍拍手。", "소리의 크기를 잽니다.\n말을 하거나 손뼉을 쳐 보세요."}, 71, 68, 7},
    {{"カメラ", "Camera", "摄像头", "相機", "카메라"}, {"画面の下のレンズに写ったものの、\n動きや色を見分けます。", "Detects motion and color through the lens below the screen.", "通过屏幕下方的镜头，\n识别动作和颜色。", "透過螢幕下方的鏡頭，\n辨識動作和顏色。", "화면 아래 렌즈에 비친 것의\n움직임과 색을 구분합니다."}, 48, 68, 8},
    {{"傾きセンサー", "Tilt sensor", "倾斜传感器", "傾斜感測器", "기울기 센서"}, {"地面のある方向がわかります。\n胴体を両手で持って傾けると、\nおもりが下を指します。", "Knows which way is down. Tilt the body with both hands, and the weight will point down.", "能知道地面在哪个方向。\n用双手拿着机身倾斜，\n重锤就会指向下方。", "能知道地面在哪個方向。\n用雙手拿著機身傾斜，\n重錘就會指向下方。", "땅이 있는 방향을 압니다.\n몸통을 두 손으로 기울이면\n추가 아래를 가리킵니다."}, 48, 40, 16},
    {{"回転センサー", "Rotation sensor", "旋转传感器", "旋轉感測器", "회전 센서"}, {"向きが何度変わったかを測ります。\n台座ごと持ち上げて回してください。\n首は手で回さないでください。", "Measures how far it has turned. Lift it, base and all, and turn it. Do not twist the neck by hand.", "测量朝向转了多少度。\n请连同底座一起抱起来转动。\n请勿用手扭转头部。", "測量朝向轉了多少度。\n請連同底座一起抱起來轉動。\n請勿用手扭轉頭部。", "몇 도 돌았는지 잽니다.\n받침대째 들어서 돌리세요.\n목은 손으로 돌리지 마세요."}, 48, 40, 16},
    {{"地磁気センサー", "Magnetic sensor", "磁场传感器", "磁場感測器", "지자기 센서"}, {"まわりの磁気を測ります。\n磁石を近づけたり、台座ごと\n持ち上げて回したりしてください。", "Measures the magnetism around it. Bring a magnet close, or lift it, base and all, and turn it.", "测量周围的磁场。\n请把磁铁靠近，\n或连同底座抱起来转动。", "測量周圍的磁場。\n請把磁鐵靠近，\n或連同底座抱起來轉動。", "주변의 자기를 잽니다.\n자석을 가까이 대거나\n받침대째 들어서 돌려 보세요."}, 48, 40, 16},
    {{"赤外線センサー", "Infrared sensor", "红外线传感器", "紅外線感測器", "적외선 센서"}, {"リモコンの見えない光を受け取ります。\nテレビなどのリモコンを頭に向けて、\nボタンを押してください。", "Receives the invisible light of remotes. Point a TV remote at the head and press a button.", "接收遥控器发出的不可见光。\n请把电视等的遥控器对准头部，\n按下按钮。", "接收遙控器發出的不可見光。\n請把電視等的遙控器對準頭部，\n按下按鈕。", "리모컨의 보이지 않는 빛을 받습니다.\nTV 리모컨 등을 머리로 향하고\n버튼을 누르세요."}, 62, 0, 8},
    {{"NFC", "NFC", "NFC", "NFC", "NFC"}, {"NFCのカードを見つけます。\n交通系ICカードなどを、\n頭の上に近づけてください。", "Finds NFC cards. Hold a transit card or the like close to the top of the head.", "寻找NFC卡片。\n请把交通卡等\n靠近头顶。", "尋找NFC卡片。\n請把交通卡等\n靠近頭頂。", "NFC 카드를 찾습니다.\n교통카드 등을 머리 위에\n가까이 대 보세요."}, 48, 0, 14},
    {{"LEDライト", "LED lights", "LED灯", "LED燈", "LED 조명"}, {"12個のライトが、好きな色に光ります。\n右の色に触れてください。", "Twelve lights glow in any color.\nTouch a color on the right.", "12颗灯能发出各种颜色的光。\n请触碰右边的颜色。", "12顆燈能發出各種顏色的光。\n請觸碰右邊的顏色。", "12개의 빛이 여러 색으로 빛납니다.\n오른쪽 색을 눌러 보세요."}, 48, 40, 44},
    {{"スピーカー", "Speaker", "扬声器", "喇叭", "스피커"}, {"音を鳴らします。\n右の鍵盤に触れてください。", "Plays sounds.\nTouch the keys on the right.", "发出声音。\n请触碰右边的琴键。", "發出聲音。\n請觸碰右邊的琴鍵。", "소리를 냅니다.\n오른쪽 건반을 눌러 보세요."}, 48, 40, 16},
    {{"Wi-Fi", "Wi-Fi", "Wi-Fi", "Wi-Fi", "Wi-Fi"}, {"", "", "", "", ""}, 48, 40, 44},  // 図の代わりに QRコードを2つ出す
};
constexpr Tr kNoCamera = {"カメラが使えません", "No camera", "摄像头不可用", "相機無法使用", "카메라를 쓸 수 없음"};
constexpr Tr kNoMic = {"マイクが使えません", "No microphone", "麦克风不可用", "麥克風無法使用", "마이크를 쓸 수 없음"};
constexpr Tr kNoSensor = {"使えません", "Not available", "不可用", "無法使用", "사용할 수 없음"};
constexpr Tr kJoin[] = {{"1. Wi-Fiにつなぐ", "1. Join the Wi-Fi", "1. 连接Wi-Fi", "1. 連接Wi-Fi", "1. Wi-Fi 연결"}, {"つながりました", "Connected", "已连接", "已連線", "연결됨"}};
constexpr Tr kOpen[] = {{"2. ページを開く", "2. Open the page", "2. 打开网页", "2. 開啟網頁", "2. 페이지 열기"}, {"開きました", "Opened", "已打开", "已開啟", "열림"}};
constexpr Tr kNoCard = {"探しています", "Searching...", "正在寻找", "正在尋找", "찾는 중"};
constexpr Tr kCards[] = {{"", "", "", "", ""}, {"タイプA", "Type A", "A型", "A型", "A타입"}, {"タイプB", "Type B", "B型", "B型", "B타입"}, {"FeliCa", "FeliCa", "FeliCa", "FeliCa", "FeliCa"}};  // 並び順は hal::Card と同じ

// ---- ヒント2。操作中のガイド ----
constexpr Tr kGuide = {"操作中のガイド", "On-screen guide", "操作引导", "操作引導", "조작 가이드"};
constexpr Tr kOn = {"オン", "On", "开", "開", "켬"};
constexpr Tr kOff = {"オフ", "Off", "关", "關", "끔"};
constexpr Tr kGuideHelp = {
    "オンにすると、スタックチャンが\n動きや音を感じ取ったときに、\n画面に印が出ます。\n"
    "品を調べてから操作すると、\nその品に合った印になります。",
    "When on, marks appear on the screen as StackChan senses motion or sound.\nExamine an item before operating StackChan, and the marks will match that item.",
    "打开后，当StackChan感应到\n动作或声音时，\n屏幕上会出现标记。\n先查看物品再操作，\n标记就会与该物品对应。",
    "開啟後，當StackChan感應到\n動作或聲音時，\n螢幕上會出現標記。\n先查看物品再操作，\n標記就會與該物品對應。",
    "켜면 StackChan이 움직임이나\n소리를 느꼈을 때 화면에\n표시가 나타납니다.\n물건을 살펴본 뒤 조작하면\n그 물건에 맞는 표시가 됩니다."};

// ---- ヒント3。解答動画 ----
constexpr Tr kAnswer[] = {{"解答動画", "Solution", "解答视频", "解答影片", "정답 영상"}, {"スマホで読むと", "Scan this to", "用手机扫描，", "用手機掃描，", "휴대폰으로"}, {"YouTube が", "open YouTube", "即可打开", "即可開啟", "찍으면"}, {"開きます。", "on a phone.", "YouTube。", "YouTube。", "YouTube 열림"}};
constexpr Tr kAnswerSoon[] = {{"動画は準備中。", "Coming soon.", "视频准备中。", "影片準備中。", "영상 준비 중."}, {"これは仮の", "This code is a", "这是临时的", "這是暫用的", "지금은 임시"}, {"コードです。", "placeholder.", "二维码。", "QR Code。", "코드입니다."}};
constexpr Tr kTabMemo = {"父のメモ", "Memo", "便条", "字條", "쪽지"};
constexpr Tr kTabClues = {"手がかり", "Clues", "线索", "線索", "단서"};
constexpr Tr kTabSong = {"歌詞", "Lyrics", "歌词", "歌詞", "가사"};
constexpr Tr kNotHeard = {"………", ".........", "………", "………", "........."};  // まだ聴いていない行
constexpr Tr kChart = {"絵と数の対応表", "Number chart", "图案与数字对照表", "圖案與數字對照表", "그림과 숫자 대조표"};
constexpr Tr kNoChart = {"まだ見つかっていない", "Not found yet", "尚未找到", "尚未找到", "아직 찾지 못함"};
constexpr Tr kPlay = {"再生", "Play", "播放", "播放", "재생"};
constexpr Tr kStop = {"停止", "Stop", "停止", "停止", "정지"};
constexpr Tr kStart = {"傾けて遊ぶ", "Tilt to play", "倾斜着玩", "傾斜著玩", "기울여서 놀기"};
constexpr const char* kNthEn[] = {"first", "second", "third", "fourth", "fifth"};
constexpr const char* kNthKo[] = {"첫", "두", "세", "네", "다섯"};
// 絵の英語名。日本語名は src/icons_data.h。並び順も同じ
constexpr const char* kIconEn[] = {"a moon", "a key", "an eye", "a star", "a house", "a book", "a bell", "a candle", "an hourglass", "a crown"};
constexpr const char* kIconZh[] = {"月亮", "钥匙", "眼睛", "星星", "房子", "书", "铃铛", "蜡烛", "沙漏", "王冠"};
constexpr const char* kIconTw[] = {"月亮", "鑰匙", "眼睛", "星星", "房子", "書", "鈴鐺", "蠟燭", "沙漏", "王冠"};
constexpr const char* kIconKo[] = {"달", "열쇠", "눈", "별", "집", "책", "종", "촛불", "모래시계", "왕관"};
constexpr Tr kNumeral[] = {{"一", "I", "一", "一", "I"}, {"二", "II", "二", "二", "II"}, {"三", "III", "三", "三", "III"}, {"四", "IV", "四", "四", "IV"}, {"五", "V", "五", "五", "V"}};
constexpr Tr kWrong = {"数字が違います", "Wrong numbers", "数字不对", "數字不對", "숫자가 틀렸습니다"};
constexpr Tr kWrongHint = {"手がかりをもう一度確認してください", "Check your clues once more", "请再确认一遍线索", "請再確認一次線索", "단서를 다시 확인해 보세요"};
}  // namespace ui
