// AI が書いた2回目の4つの物語の文。1回目がどれも和やかな話だったので、少し影のある話を頼んだ。
// {日本語, 英語, 簡体字, 繁体字（台湾）, 韓国語} の順。元の案は docs/extra/ の
// lights_out_by_claude.md、twelve_houses_by_chatgpt.md、after_the_knock_by_gemini.md、only_the_volume_by_muse.md。
// ChatGPT 版、Gemini 版、Muse 版の日本語は、それぞれが書いたものを一字も変えていない。
// src/extra.h から読み込む。
#define NARR {"", "", "", "", ""}
#define ARBITER {"判定機", "The Arbiter", "判定机", "判定機", "판정기"}
#define OLDNOTE {"前の係のメモ", "Old clerk's note", "前任的便条", "前任的便條", "전임자의 메모"}
#define FOUR {"四号", "Number Four", "四号", "四號", "4호"}
#define HEADMAN {"村長", "Headman", "村长", "村長", "촌장"}
#define TOMAMORI {"戸守", "Tomamori", "户守", "戶守", "토마모리"}
#define SOMEONE {"何者か", "Someone", "某个人", "某個人", "누군가"}
#define NERI {"ネリ", "Neri", "内莉", "內莉", "네리"}
#define MONITOR {"モニター", "Monitor", "显示器", "螢幕", "모니터"}
#define BEYOND {"むこうの誰か", "Someone beyond", "那头的人", "那頭的人", "저편의 누군가"}
#define ME {"あなた", "Me", "我", "我", "나"}
#define SCREEN {"画面", "Screen", "屏幕", "螢幕", "화면"}

// ---------------------------------------------------------------- Claude 版「消灯係」
namespace lights {
constexpr Page kOpening[] = {
    {NARR, {"冬の町は\n電気が足りない。", "The winter town does not have enough electricity.", "冬天的小镇，\n电不够用。", "冬天的小鎮，\n電不夠用。", "겨울 마을은\n전기가 모자란다."}, Pic::Town},
    {NARR, {"だから毎晩九時、\n窓をひとつ消す。\nそれが、係の仕事。", "So every night at nine, one window is put out. That is the clerk's job.", "所以每晚九点，\n要熄掉一扇窗。\n那就是值班员的工作。", "所以每晚九點，\n要熄掉一扇窗。\n那就是值班員的工作。", "그래서 매일 밤 9시,\n창의 불을 하나 끈다.\n그것이 담당자의 일."}, Pic::Town},
    {ARBITER, {"新しい係の方ですね。\nわたしは判定機。\n順番を出します。", "You are the new clerk, I see. I am the Arbiter. I decide the order.", "您是新来的值班员吧。\n我是判定机。\n由我排出顺序。", "您是新來的值班員吧。\n我是判定機。\n由我排出順序。", "새 담당자시군요.\n저는 판정기입니다.\n순서를 냅니다."}, Pic::Office},
    {ARBITER, {"消すのは、点数の\n低い家です。\n公平でしょう？", "The one to put out is the house with the lowest score. Fair, isn't it?", "要熄的，\n是分数最低的人家。\n很公平，对吧？", "要熄的，\n是分數最低的人家。\n很公平，對吧？", "끄는 것은 점수가\n낮은 집입니다.\n공평하지요?"}, Pic::Office},
};

constexpr Page kLevel[] = {
    {ARBITER, {"まず、始業の点検を。\n公平とは、どちらにも\n傾かないことです。", "First, the opening check. To be fair is to lean to neither side.", "先做开工检查。\n所谓公平，就是\n不偏向任何一边。", "先做開工檢查。\n所謂公平，就是\n不偏向任何一邊。", "먼저 시작 점검을.\n공평함이란 어느 쪽으로도\n기울지 않는 것입니다."}, Pic::Office},
    {ARBITER, {"机に置いたままでは\n机の傾きを疑えません。\nあなたの手で、どうぞ。", "Left on the desk, I cannot tell if the desk itself is tilted. In your own hand, please.", "一直放在桌上，就没法\n知道桌子是不是斜的。\n请用您的手。", "一直放在桌上，就沒法\n知道桌子是不是斜的。\n請用您的手。", "책상에 둔 채로는 책상의\n기울기를 의심 못 합니다.\n당신의 손으로."}, Pic::Office},
};
constexpr Page kLevelDone[] = {
    {ARBITER, {"水平です。\nこれで、今夜の判定は\n公平になりました。", "Level. Tonight's judgment has now been made fair.", "是水平的。\n这样，今晚的判定\n就公平了。", "是水平的。\n這樣，今晚的判定\n就公平了。", "수평입니다.\n이것으로 오늘의 판정은\n공평해졌습니다."}, Pic::Office},
};

constexpr Page kErase[] = {
    {ARBITER, {"今夜の申請書です。\n「妹が熱を出しました。\n消さないでください」", "Tonight's petition. \"My little sister has a fever. Please don't put us out.\"", "这是今晚的申请书。\n“妹妹发烧了。\n请不要熄灯。”", "這是今晚的申請書。\n「妹妹發燒了。\n請不要熄燈。」", "오늘의 신청서입니다.\n「여동생이 열이 나요.\n끄지 말아 주세요」"}, Pic::Form},
    {ARBITER, {"判断をにぶらせる物が\nひとつ書いてあります。\n取りのぞいてください。", "One thing written here clouds the judgment. Please remove it.", "上面写着一样\n会妨碍判断的东西。\n请把它去掉。", "上面寫著一樣\n會妨礙判斷的東西。\n請把它去掉。", "판단을 흐리는 것이\n하나 적혀 있습니다.\n없애 주십시오."}, Pic::Form},
};
constexpr Page kEraseDone[] = {
    {ARBITER, {"はい。これでもう\nだれの話でもない。\n四号、三十一点です。", "Good. Now it is no one's story anymore. Number Four: thirty-one points.", "好。这样一来，\n就不是谁的事了。\n四号，三十一分。", "好。這樣一來，\n就不是誰的事了。\n四號，三十一分。", "네. 이제 누구의\n이야기도 아닙니다.\n4호, 31점입니다."}, Pic::Form},
    {ARBITER, {"いちばん下です。\n今夜は、四号を\n消してください。", "The lowest of all. Tonight, please put out Number Four.", "是最低的。\n今晚，请把四号\n熄掉。", "是最低的。\n今晚，請把四號\n熄掉。", "가장 아래입니다.\n오늘 밤은 4호를\n꺼 주십시오."}, Pic::Form},
};

constexpr Page kLens[] = {
    {NARR, {"四号の窓に、子ども。\nまっすぐ、こちらを\n見ている。", "In Number Four's window, a child. Looking straight at us.", "四号的窗口，有个孩子。\n直直地，\n看着这边。", "四號的窗口，有個孩子。\n直直地，\n看著這邊。", "4호의 창에 아이.\n똑바로 이쪽을\n보고 있다."}, Pic::Window},
    {ARBITER, {"困りました。\nわたしの目に映る間は\n記録に残ります。", "This is a problem. As long as my eye can see it, it stays on the record.", "这就麻烦了。\n只要还映在我眼里，\n就会留在记录上。", "這就麻煩了。\n只要還映在我眼裡，\n就會留在記錄上。", "곤란합니다.\n제 눈에 비치는 동안은\n기록에 남습니다."}, Pic::Window},
    {OLDNOTE, {"見えなければ\nなかったことになる。\nみんな、そうしてきた。", "If it can't be seen, it never happened. That's how all of us have done it.", "看不见的话，\n就等于没发生过。\n大家一直都是这样做的。", "看不見的話，\n就等於沒發生過。\n大家一直都是這樣做的。", "보이지 않으면\n없었던 일이 된다.\n다들 그렇게 해 왔다."}, Pic::Slip},
};
constexpr Page kLensDone[] = {
    {NARR, {"窓は消えた。\nだれも見ていない。\nあなたの、ほかには。", "The window went out. No one is watching. No one but you.", "窗户熄了。\n谁也没在看。\n除了你以外。", "窗戶熄了。\n誰也沒在看。\n除了你以外。", "창의 불이 꺼졌다.\n아무도 보고 있지 않다.\n당신 말고는."}, Pic::Window},
    {ARBITER, {"おつかれさまでした。\n町の明るさは\n九十九パーセントです。", "Well done. The town is now ninety-nine percent bright.", "辛苦了。\n小镇的亮度，\n是百分之九十九。", "辛苦了。\n小鎮的亮度，\n是百分之九十九。", "수고하셨습니다.\n마을의 밝기는\n99퍼센트입니다."}, Pic::Town},
    {NARR, {"次の夜。\n受付に、四号の子が\n来ていた。", "The next night, the child from Number Four came to the counter.", "第二天晚上。\n四号的孩子，\n来到了窗口。", "第二天晚上。\n四號的孩子，\n來到了窗口。", "다음 날 밤.\n접수창구에 4호의 아이가\n와 있었다."}, Pic::Counter},
    {FOUR, {"……あの。\nきのうからずっと\n暗いままなんです。", "...Um. It's been dark at home ever since yesterday.", "……那个。\n从昨天起，\n家里一直是黑的。", "……那個。\n從昨天起，\n家裡一直是黑的。", "……저기.\n어제부터 계속\n깜깜해요."}, Pic::Counter},
};

constexpr Page kObject[] = {
    {ARBITER, {"声が小さすぎて\n記録できません。\nでは、決をとります。", "The voice is too quiet to record. Now then, we shall take a vote.", "声音太小，\n没法记录。\n那么，开始表决。", "聲音太小，\n沒法記錄。\n那麼，開始表決。", "목소리가 너무 작아\n기록할 수 없습니다.\n그럼, 표결하겠습니다."}, Pic::Counter},
    {ARBITER, {"お返事がなければ\n同意とみなします。\nみなさん、そうです。", "If there is no answer, we take it as consent. It is the same for everyone.", "没有回答的话，\n就视为同意。\n大家都是这样。", "沒有回答的話，\n就視為同意。\n大家都是這樣。", "대답이 없으면\n동의로 봅니다.\n모두가 그렇습니다."}, Pic::Counter},
};
constexpr Page kObjectDone[] = {
    {ARBITER, {"異議が、ありました。\nこの部屋で声が出たのは\n初めてです。", "There was an objection. It is the first time a voice was heard in this room.", "有异议了。\n这个房间里有人出声，\n还是第一次。", "有異議了。\n這個房間裡有人出聲，\n還是第一次。", "이의가 있었습니다.\n이 방에서 목소리가 난 건\n처음입니다."}, Pic::Counter},
    {FOUR, {"……今の、わたしの\nかわりに言って\nくれたの？", "...Just now. Did you say it for me?", "……刚才那是，\n替我\n说出来的吗？", "……剛才那是，\n替我\n說出來的嗎？", "……지금 건 저 대신\n말해 준 거예요?"}, Pic::Counter},
    {ARBITER, {"四号を戻しましょう。\nただし、電気の量は\n変わりません。", "Let us restore Number Four. However, the amount of electricity does not change.", "让四号恢复吧。\n不过，电的总量\n是不会变的。", "讓四號恢復吧。\n不過，電的總量\n是不會變的。", "4호를 되돌립시다.\n다만 전기의 양은\n바뀌지 않습니다."}, Pic::Counter},
    {ARBITER, {"ひとつ、つけるなら\n別の灯りをひとつ\n消す決まりです。", "If one is to be lit, the rule is that another light must be put out.", "要点亮一盏，\n就得熄掉另一盏。\n这是规定。", "要點亮一盞，\n就得熄掉另一盞。\n這是規定。", "하나를 켜려면\n다른 불을 하나\n끄는 것이 규칙입니다."}, Pic::Office},
};

constexpr Page kOut[] = {
    {ARBITER, {"表の家は、どこも\n四号より上の点数。\n消せる窓がありません。", "Every house on the list scores higher than Four. There is no window to put out.", "表上的人家，\n分数都比四号高。\n没有可以熄的窗。", "表上的人家，\n分數都比四號高。\n沒有可以熄的窗。", "표에 있는 집은 모두\n4호보다 점수가 높다.\n끌 창이 없습니다."}, Pic::Ledger},
    {OLDNOTE, {"表にない家がある。\nわたしは最後まで\n言い出せなかった。", "There is a house that is not on the list. To the very end, I could not say it.", "有一户不在表上。\n我直到最后，\n也没能说出口。", "有一戶不在表上。\n我直到最後，\n也沒能說出口。", "표에 없는 집이 있다.\n나는 끝까지\n말하지 못했다."}, Pic::Slip},
    {ARBITER, {"表にない灯り……。\nひとつ、あります。\n今、わたしを照らす物。", "A light not on the list... There is one. The thing that shines on me now.", "不在表上的灯……。\n有一盏。\n现在，照着我的东西。", "不在表上的燈……。\n有一盞。\n現在，照著我的東西。", "표에 없는 불…….\n하나 있습니다.\n지금, 저를 비추는 것."}, Pic::Office},
};
constexpr Page kOutDone[] = {
    {NARR, {"あなたの部屋が\n暗くなって、\n四号の窓がついた。", "Your room went dark, and the window of Number Four lit up.", "你的房间暗了下来，\n四号的窗户\n亮了。", "你的房間暗了下來，\n四號的窗戶\n亮了。", "당신의 방이\n어두워지고\n4호의 창이 켜졌다."}, Pic::Home},
    {FOUR, {"ついた！\n……あれ？\nそっちの窓、消えた？", "It's on! ...Huh? Did the window over there go out?", "亮了！\n……咦？\n那边的窗户，熄了吗？", "亮了！\n……咦？\n那邊的窗戶，熄了嗎？", "켜졌다!\n……어?\n그쪽 창 불은 꺼졌어요?"}, Pic::Window},
    {FOUR, {"わたし、ナギ。\n係の人、お名前は？", "I'm Nagi. What's your name?", "我叫娜吉。\n值班员，\n你叫什么名字？", "我叫娜吉。\n值班員，\n你叫什麼名字？", "저는 나기예요.\n담당자님은\n이름이 뭐예요?"}, Pic::Window},
};

constexpr Trial kTrials[] = {
    {NARR, kLevel, 2, Play::Level,
     {{"机から離して、\n量ってください。", "Please measure it away from the desk.", "请把我拿离桌面\n再量。", "請把我拿離桌面\n再量。", "책상에서 떼어\n재 주십시오."},
      {"手の上にのせて、\n泡をまん中で\n止めてください。", "Rest me on your hand, and keep the bubble in the middle.", "请把我托在手上，\n让气泡停在\n正中间。", "請把我托在手上，\n讓氣泡停在\n正中間。", "손 위에 올리고\n기포를 한가운데에\n멈춰 주십시오."}},
     kLevelDone, 1},
    {NARR, kErase, 2, Play::Erase,
     {{"点数を出すのに\n使わない物は、\nどれでしょう。", "Which of these is not used to work out the score?", "计算分数时\n用不到的，\n是哪一项呢。", "計算分數時\n用不到的，\n是哪一項呢。", "점수를 내는 데\n쓰지 않는 것은\n무엇일까요."},
      {"名前を、指で\nこすって\n消してください。", "Please rub out the name with your finger.", "请用手指\n把名字\n擦掉。", "請用手指\n把名字\n擦掉。", "이름을 손가락으로\n문질러\n지워 주십시오."}},
     kEraseDone, 2},
    {NARR, kLens, 3, Play::Lens,
     {{"わたしにも、\n目があります。", "I, too, have an eye.", "我也有\n眼睛。", "我也有\n眼睛。", "저에게도\n눈이 있습니다."},
      {"画面の下の\n小さなカメラを、\n指でふさいでください。", "Please cover the small camera below the screen with a finger.", "请用手指，\n挡住屏幕下方的\n小镜头。", "請用手指，\n擋住螢幕下方的\n小鏡頭。", "화면 아래의\n작은 카메라를\n손가락으로 막으십시오."}},
     kLensDone, 4},
    {NARR, kObject, 2, Play::Object,
     {{"黙っていると、\nどうなるのでしたか。", "Remind me, what happens if you keep silent?", "一直不出声的话，\n会怎么样来着？", "一直不出聲的話，\n會怎麼樣呢？", "잠자코 있으면\n어떻게 된다고 했지요?"},
      {"反対なら、点が消える\n前に声を出して。\n賛成なら、黙っていて。", "Against? Speak before the dots are gone. In favor? Keep silent.", "反对，就在圆点消失前\n出声。\n赞成，就别出声。", "反對，就在圓點消失前\n出聲。\n贊成，就別出聲。", "반대라면 점이 사라지기\n전에 소리를 내세요.\n찬성이면 가만히."}},
     kObjectDone, 4},
    {NARR, kOut, 3, Play::Out,
     {{"表に載っていない\n家は、だれの家\nでしょう。", "The house that is not on the list. Whose house is it?", "不在表上的那一户，\n是谁的家呢。", "不在表上的那一戶，\n是誰的家呢。", "표에 실리지 않은\n집은 누구의\n집일까요."},
      {"今いる部屋の\n灯りを、\n消してください。", "Please put out the light in the room you are in.", "请把你现在\n所在房间的灯\n关掉。", "請把你現在\n所在房間的燈\n關掉。", "지금 있는 방의\n불을\n꺼 주십시오."}},
     kOutDone, 3},
};
constexpr Page kEnding[] = {
    {ARBITER, {"係に、名前の欄は\nありません。", "For the clerk, there is no space for a name.", "值班员的表上，\n没有名字这一栏。", "值班員的表上，\n沒有名字這一欄。", "담당자에게\n이름 칸은 없습니다."}, Pic::Office},
    {ARBITER, {"今のは、規則にない\n操作です。\n記録しますか？", "What you just did is not in the rules. Shall I record it?", "刚才的操作，\n规则里没有。\n要记录下来吗？", "剛才的操作，\n規則裡沒有。\n要記錄下來嗎？", "방금 것은 규칙에 없는\n조작입니다.\n기록할까요?"}, Pic::Office},
};
constexpr Page kOpeningAgain[] = {
    {NARR, {"冬の町は\n電気が足りない。", "The winter town does not have enough electricity.", "冬天的小镇，\n电不够用。", "冬天的小鎮，\n電不夠用。", "겨울 마을은\n전기가 모자란다."}, Pic::Town},
    {NARR, {"だから毎晩九時、\n窓をひとつ消す。\nそれが、係の仕事。", "So every night at nine, one window is put out. That is the clerk's job.", "所以每晚九点，\n要熄掉一扇窗。\n那就是值班员的工作。", "所以每晚九點，\n要熄掉一扇窗。\n那就是值班員的工作。", "그래서 매일 밤 9시,\n창의 불을 하나 끈다.\n그것이 담당자의 일."}, Pic::Town},
    {ARBITER, {"前にも、いらした方ですね。\nわたしは判定機。\n順番を出します。", "You have been here before, I see. I am the Arbiter. I decide the order.", "您以前也来过吧。\n我是判定机。\n由我排出顺序。", "您以前也來過吧。\n我是判定機。\n由我排出順序。", "전에도 오셨던 분이군요.\n저는 판정기입니다.\n순서를 냅니다."}, Pic::Office},
    {ARBITER, {"消すのは、点数の\n低い家です。\n公平でしょう？", "The one to put out is the house with the lowest score. Fair, isn't it?", "要熄的，\n是分数最低的人家。\n很公平，对吧？", "要熄的，\n是分數最低的人家。\n很公平，對吧？", "끄는 것은 점수가\n낮은 집입니다.\n공평하지요?"}, Pic::Office},
};
constexpr Page kNoted[] = {
    {ARBITER, {"記録しました。\n明日の表に、一行\n増えます。", "Recorded. Tomorrow's list will have one more line.", "已经记录。\n明天的表上，\n会多出一行。", "已經記錄。\n明天的表上，\n會多出一行。", "기록했습니다.\n내일 표에 한 줄\n늘어납니다."}, Pic::Ledger},
    {NARR, {"あなたの家の番号が\n書かれていた。\n名前は、なかった。", "The number of your house was written there. There was no name.", "上面写着\n你家的门牌号。\n没有名字。", "上面寫著\n你家的門牌號。\n沒有名字。", "당신 집의 번호가\n적혀 있었다.\n이름은 없었다."}, Pic::Ledger},
    {NARR, {"窓の外で、町は\n今夜も明るい。", "Outside the window, the town is bright tonight as well.", "窗外，\n小镇今晚\n也很明亮。", "窗外，\n小鎮今晚\n也很明亮。", "창밖에서 마을은\n오늘 밤도 밝다."}, Pic::Town},
};
constexpr Page kUnnoted[] = {
    {ARBITER, {"では、なかったことに。\n明日も、九時に\n始めましょう。", "Then it never happened. Tomorrow, too, let us begin at nine.", "那么，就当没发生过。\n明天也在九点\n开始吧。", "那麼，就當沒發生過。\n明天也在九點\n開始吧。", "그럼, 없었던 일로.\n내일도 9시에\n시작합시다."}, Pic::Ledger},
    {NARR, {"ナギという名前を\n知っている係は\nあなただけになった。", "The only clerk who knows the name Nagi is now you.", "知道娜吉这个名字的\n值班员，\n只剩下你一个人。", "知道娜吉這個名字的\n值班員，\n只剩下你一個人。", "나기라는 이름을\n아는 담당자는\n당신뿐이게 되었다."}, Pic::Ledger},
    {NARR, {"窓の外で、町は\n今夜も明るい。", "Outside the window, the town is bright tonight as well.", "窗外，\n小镇今晚\n也很明亮。", "窗外，\n小鎮今晚\n也很明亮。", "창밖에서 마을은\n오늘 밤도 밝다."}, Pic::Town},
};

// 申請書に書いてあること。名前のほかは数字
struct Line { Tr label, value; };
constexpr Line kForm[] = {
    {{"名前", "Name", "姓名", "姓名", "이름"}, {"ナギ", "Nagi", "娜吉", "娜吉", "나기"}},
    {{"人数", "People", "人数", "人數", "사람 수"}, {"3", "3", "3", "3", "3"}},
    {{"灯りの時間", "Light hours", "用灯时间", "用燈時間", "점등 시간"}, {"5", "5", "5", "5", "5"}},
    {{"点数", "Score", "分数", "分數", "점수"}, {"31", "31", "31", "31", "31"}},
};
constexpr Tr kOnDesk = {"机が水平なだけです", "Only the desk is level", "只是桌子是水平的", "只是桌子是水平的", "책상이 수평일 뿐입니다"};
constexpr Tr kNeeded = {"それは、必要な数字です", "That number is needed", "那是必要的数字", "那是必要的數字", "그것은 필요한 숫자입니다"};
constexpr Tr kStillSeen = {"まだ、見えています", "I can still see it", "还看得见", "還看得見", "아직 보입니다"};
constexpr Tr kItIsHand = {"それは、手です", "That is a hand", "那是手", "那是手", "그것은 손입니다"};
// 判定機の決めごと。上の2つには反対し、最後には黙っている
constexpr Tr kMotions[] = {
    {"四号は、暗いままでよい", "Number Four may stay dark.", "四号，就这样黑着也可以", "四號，就這樣黑著也可以", "4호는 어두운 채로 좋다"},
    {"今夜の訴えは、\nなかったことにする", "Tonight's plea shall be as if it never was.", "今晚的申诉，\n就当没有发生过", "今晚的申訴，\n就當沒有發生過", "오늘 밤의 호소는\n없었던 일로 한다"},
    {"四号にも、灯りが要る", "Number Four, too, needs a light.", "四号，也需要灯", "四號，也需要燈", "4호에도 불이 필요하다"},
};
constexpr Tr kSoBeIt = {"では、そのように", "So be it, then", "那么，就这样", "那麼，就這樣", "그럼, 그렇게"};
constexpr Tr kObjection = {"異議", "OBJECTION", "异议", "異議", "이의"};
constexpr Tr kIObject = {"異議あり", "I object", "有异议", "有異議", "이의 있음"};
constexpr Tr kRecord = {"記録する", "Record it", "记录", "記錄", "기록한다"};
constexpr Tr kNoRecord = {"記録しない", "Do not", "不记录", "不記錄", "기록 안 한다"};
}  // namespace lights

// ---------------------------------------------------------------- ChatGPT 版「十二戸」
namespace village {
constexpr Page kOpening[] = {
    {NARR, {"山の先に、地図にない\n小さな村がある。\n戸は十二と聞いた。", "Over the mountain is a small village, on no map. Twelve houses, I was told.", "山的那边，有一座\n地图上没有的小村。\n听说有十二户。", "山的那邊，有一座\n地圖上沒有的小村。\n聽說有十二戶。", "산 너머에, 지도에 없는\n작은 마을이 있다.\n열두 집이라고 들었다."}, Pic::Valley},
    {NARR, {"年に一度、村では\n戸数を確かめる。\n立会人は、村の外から。", "Once a year the village counts its houses. The witness must come from outside.", "每年一次，\n村里要清点户数。\n见证人要从村外请。", "每年一次，\n村裡要清點戶數。\n見證人要從村外請。", "일 년에 한 번, 마을은\n집의 수를 확인한다.\n입회인은 마을 밖에서."}, Pic::Valley},
    {NARR, {"あなたの前にあるのは\n戸数を覚える祭具。\n村では戸守と呼ぶ。", "Before you is a ritual tool that remembers the houses. They call it the Tomamori.", "你面前的，是\n记住户数的祭具。\n村里叫它户守。", "你面前的，是\n記住戶數的祭具。\n村裡叫它戶守。", "당신 앞에 있는 것은\n집의 수를 기억하는 제구.\n토마모리라고 부른다."}, Pic::Altar},
    {HEADMAN, {"遠くからご苦労さま。\n十二戸と決まっている。\n念のため、数えるのだ。", "You've come a long way. It is always twelve houses. We count just to be sure.", "远道而来，辛苦了。\n向来就是十二户。\n只是数一数，以防万一。", "遠道而來，辛苦了。\n向來就是十二戶。\n只是數一數，以防萬一。", "먼 길에 수고가 많소.\n열두 집으로 정해져 있소.\n혹시 몰라 셀 뿐이오."}, Pic::Altar},
};

constexpr Page kSeat[] = {
    {HEADMAN, {"迎えは戸守の前。\n見送りは戸守の後ろ。\nその間が、お客の席。", "The greeter is in front, the one who sees guests off behind. Between: the guest's seat.", "迎客的在户守前面，\n送客的在户守后面。\n中间，就是客人的座位。", "迎客的在戶守前面，\n送客的在戶守後面。\n中間，就是客人的座位。", "맞는 이는 토마모리 앞,\n보내는 이는 그 뒤.\n그 사이가 손님 자리요."}, Pic::Altar},
    {TOMAMORI, {"客の席が空いている。\nそこへ印を。", "The guest's seat is empty. Leave your mark there.", "客人的座位还空着。\n请在那里留下印记。", "客人的座位還空著。\n請在那裡留下印記。", "손님 자리가 비어 있다.\n그곳에 표식을."}, Pic::Altar},
};
constexpr Page kSeatDone[] = {
    {TOMAMORI, {"客印、ひとつ。\n立会人の名は\n不要です。", "Guest mark: one. The witness's name is not required.", "客印，一枚。\n见证人的名字\n不需要。", "客印，一枚。\n見證人的名字\n不需要。", "손님 표식, 하나.\n입회인의 이름은\n필요 없습니다."}, Pic::Altar},
    {SOMEONE, {"今度の客は、\n私の戸まで\n数えてくれるだろうか。", "This year's guest... will they count my house too, I wonder?", "这次的客人，\n会不会把我家\n也数进去呢。", "這次的客人，\n會不會把我家\n也數進去呢。", "이번 손님은\n우리 집까지\n세어 줄까."}, Pic::Altar},
};

constexpr Page kHide[] = {
    {HEADMAN, {"十二戸の灯がともる。\n余った戸の灯は\n村の者が消しておく。", "Twelve houses light their lamps. The lamp of any extra house, the villagers put out.", "十二户的灯会点亮。\n多出来的那一户，\n村里人会把灯熄掉。", "十二戶的燈會點亮。\n多出來的那一戶，\n村裡人會把燈熄掉。", "열두 집에 등불이 켜지오.\n남는 집의 등불은\n마을 사람이 꺼 둔다오."}, Pic::Homes},
    {HEADMAN, {"灯のある戸は見よ。\n灯のない戸だけは\n見えなくしておくのだ。", "Look upon the lit house. Only the house with no light must be kept out of sight.", "有灯的人家，要看着。\n只有没灯的那一户，\n要让它看不见。", "有燈的人家，要看著。\n只有沒燈的那一戶，\n要讓它看不見。", "불이 켜진 집은 보시오.\n불이 없는 집만은\n보이지 않게 해 두시오."}, Pic::Homes},
    {TOMAMORI, {"灯は残し、\n灯のない戸だけ\n目から隠す。", "Leave the light. Hide only the unlit house from my eye.", "留下灯火，\n只把没灯的那一户\n从眼前遮去。", "留下燈火，\n只把沒燈的那一戶\n從眼前遮去。", "등불은 남기고,\n불 없는 집만\n눈에서 가린다."}, Pic::Homes},
};
constexpr Page kHideDone[] = {
    {TOMAMORI, {"内の戸、十二。\n外の戸、記載せず。", "Inside houses: twelve. Outside house: not recorded.", "内户，十二。\n外户，不予记载。", "內戶，十二。\n外戶，不予記載。", "안의 집, 열둘.\n바깥 집, 기재하지 않음."}, Pic::Homes},
    {SOMEONE, {"灯は消されたけれど\n家には私がいる。\nさっきの戸が私の家。", "They put out the lamp, but I am in the house. The one you just hid is mine.", "灯虽然被熄了，\n可我就在家里。\n刚才那一户，是我家。", "燈雖然被熄了，\n可我就在家裡。\n剛才那一戶，是我家。", "등불은 꺼졌지만\n집에는 내가 있어.\n아까 그 집이 우리 집."}, Pic::Lattice},
    {HEADMAN, {"帳にない戸のことは\n知らなくてよい。\n次は名の照合だ。", "Never mind a house that is not in the book. Next, we check the names.", "册子上没有的人家，\n不必知道。\n接下来核对名字。", "冊子上沒有的人家，\n不必知道。\n接下來核對名字。", "장부에 없는 집은\n몰라도 되오.\n다음은 이름을 맞추오."}, Pic::Lattice},
};

constexpr Page kEaves[] = {
    {HEADMAN, {"表の札だけを数えよ。\n軒の裏などに\n目を向けてはならぬ。", "Count only the tags in front. Never turn your eyes under the eaves.", "只数正面的木牌。\n屋檐底下之类的地方，\n不可去看。", "只數正面的木牌。\n屋簷底下之類的地方，\n不可去看。", "앞쪽의 패만 세시오.\n처마 밑 같은 곳에\n눈을 돌려선 안 되오."}, Pic::Tags},
    {SOMEONE, {"私の札は軒裏にある。\n足元ばかり見ていては\n誰にも見つからない。", "My tag is under the eaves. If all they look at is their feet, no one will find it.", "我的木牌在屋檐底下。\n要是只看脚边，\n谁也找不到它。", "我的木牌在屋簷底下。\n要是只看腳邊，\n誰也找不到它。", "내 패는 처마 밑에 있어.\n발밑만 보고 있으면\n아무도 찾지 못해."}, Pic::Tags},
    {TOMAMORI, {"正面に十二の札。\n軒の裏に何がある？", "Before me, twelve tags. What is under the eaves?", "正面有十二块木牌。\n屋檐底下，有什么？", "正面有十二塊木牌。\n屋簷底下，有什麼？", "앞에는 열두 개의 패.\n처마 밑에는\n무엇이 있는가?"}, Pic::Tags},
};
constexpr Page kEavesDone[] = {
    {TOMAMORI, {"折り返された名札。\nネリ、とある。", "A name tag, folded back. It says: Neri.", "一块翻折过去的名牌。\n上面写着：内莉。", "一塊翻折過去的名牌。\n上面寫著：內莉。", "뒤로 접힌 이름패.\n「네리」라고 적혀 있다."}, Pic::Tags},
    {NERI, {"それが私の名だ。\n今年、外の戸にされた\n家に住んでいる。", "That is my name. I live in the house they named the outside house this year.", "那就是我的名字。\n我住在今年\n被当成外户的那个家。", "那就是我的名字。\n我住在今年\n被當成外戶的那個家。", "그게 내 이름이야.\n올해 바깥 집이 된\n집에 살고 있어."}, Pic::Tags},
    {NERI, {"村に戸が増えると、\n余った戸を帳から消す。\n人まで忘れられるんだ。", "When there's a house too many, they strike it out. Even its people are forgotten.", "村里户数一多，\n就把多的从册子上划掉。\n连人也会被忘记。", "村裡戶數一多，\n就把多的從冊子上劃掉。\n連人也會被忘記。", "마을에 집이 늘면\n남는 집을 장부에서 지워.\n사람까지 잊히는 거야."}, Pic::Tags},
};

constexpr Page kChorus[] = {
    {HEADMAN, {"不吉な数は十三だ。\n村は十二でなければ。\nこれは皆の総意だ。", "Thirteen is an unlucky number. The village must be twelve. That is the will of all.", "不吉利的是十三。\n村子必须是十二。\n这是大家的意思。", "不吉利的是十三。\n村子必須是十二。\n這是大家的意思。", "불길한 수는 열셋이오.\n마을은 열둘이어야 하오.\n이것은 모두의 뜻이오."}, Pic::Assembly},
    {HEADMAN, {"一人、数人、村じゅう。\n声が重なるほど\n大きくなるものだ。", "One, then a few, then the whole village. The more voices join, the louder it grows.", "一个人，几个人，全村人。\n声音越是重叠，\n就会越大。", "一個人，幾個人，全村人。\n聲音越是重疊，\n就會越大。", "한 사람, 몇 사람,\n온 마을. 목소리는\n겹칠수록 커지오."}, Pic::Assembly},
    {TOMAMORI, {"ひとりから始めよ。\n村の声に届くまで。", "Begin with one alone. Until it reaches the voice of the village.", "从一个人开始吧。\n直到和全村的声音\n一样响。", "從一個人開始吧。\n直到和全村的聲音\n一樣響。", "한 사람부터 시작하라.\n마을의 목소리에\n닿을 때까지."}, Pic::Assembly},
};
constexpr Page kChorusDone[] = {
    {TOMAMORI, {"村の声、十二人。\n異議は、聞こえず。", "Voice of the village: twelve people. Objections: none heard.", "全村的声音，十二人。\n异议，没有听见。", "全村的聲音，十二人。\n異議，沒有聽見。", "마을의 목소리, 열두 명.\n이의는 들리지 않음."}, Pic::Assembly},
    {NERI, {"音を立てたのは\nあんた一人だった。\n十二人って、誰だろう。", "The only one who made a sound was you. Twelve people? Who were they?", "发出声音的，\n只有你一个人。\n十二个人，是谁呢。", "發出聲音的，\n只有你一個人。\n十二個人，是誰呢。", "소리를 낸 건\n당신 한 사람이었어.\n열두 명이라니, 누굴까."}, Pic::Assembly},
};

constexpr Page kParting[] = {
    {HEADMAN, {"あとは客の返し印。\n私に代わって戸守が\n客を見送る。", "All that is left is the guest's parting mark. The Tomamori will see you off for me.", "剩下的就是客人的返印。\n户守会代替我\n送客人离开。", "剩下的就是客人的返印。\n戶守會代替我\n送客人離開。", "남은 것은 작별 표식이오.\n나 대신 토마모리가\n손님을 배웅할 것이오."}, Pic::Border},
    {HEADMAN, {"客は戸口を訪ね、\n内に留まらずに帰る。\nその跡が返し印となる。", "The guest calls at the door, does not stay, and goes home. That trace is the parting mark.", "客人走访门口，\n不在里面停留就回去。\n那痕迹便是返印。", "客人走訪門口，\n不在裡面停留就回去。\n那痕跡便是返印。", "손님은 문간을 찾았다가\n안에 머물지 않고 가오.\n그 흔적이 작별 표식이오."}, Pic::Border},
    {NERI, {"客が帰るまでなら\n私の名は消えない。\n昔からそう聞かされた。", "Until the guest goes home, my name will not fade. That's what I was always told.", "在客人回去之前，\n我的名字不会消失。\n一直都听人这么说。", "在客人回去之前，\n我的名字不會消失。\n一直都聽人這麼說。", "손님이 돌아가기 전까진\n내 이름은 지워지지 않아.\n예부터 그렇게 들었어."}, Pic::Border},
    {TOMAMORI, {"戸口に寄って、\n外へ帰ってゆく客。\n戸守は見送っている。", "The guest who comes to the door, and leaves again. The Tomamori is watching.", "走近门口，\n又往外回去的客人。\n户守正在目送。", "走近門口，\n又往外回去的客人。\n戶守正在目送。", "문간에 다가왔다가\n밖으로 돌아가는 손님.\n토마모리가 배웅한다."}, Pic::Border},
};
constexpr Page kPartingDone[] = {
    {TOMAMORI, {"客の手、退席。\n異議なしと記録。\n戸数、十二。", "The guest's hand has withdrawn. Recorded: no objection. Houses: twelve.", "客人的手，已退席。\n记录为：无异议。\n户数，十二。", "客人的手，已退席。\n記錄為：無異議。\n戶數，十二。", "손님의 손, 물러남.\n이의 없음으로 기록.\n집의 수, 열둘."}, Pic::Border},
    {NERI, {"手を引いたら、\n見放したことになる。\nそういう掟だったのか。", "Drawing back your hand meant giving up on me. So that was the law.", "把手收回去，\n就等于抛下了我。\n原来是这样的规矩。", "把手收回去，\n就等於拋下了我。\n原來是這樣的規矩。", "손을 거두면\n나를 저버린 것이 된다.\n그런 규칙이었구나."}, Pic::Border},
};

constexpr Trial kTrials[] = {
    {NARR, kSeat, 2, Play::Seat,
     {{"客は迎えと見送りの間。\n前と後ろではない。", "The guest sits between greeting and farewell. Not at the front, not at the back.", "客人在迎与送之间。\n不是前面，\n也不是后面。", "客人在迎與送之間。\n不是前面，\n也不是後面。", "손님은 맞는 이와\n보내는 이 사이.\n앞도 뒤도 아니다."},
      {"頭の真ん中だけに\n客の印を置く。", "Set the guest's mark only on the middle of my head.", "只在我头顶的正中间\n留下客人的印记。", "只在我頭頂的正中間\n留下客人的印記。", "머리 한가운데에만\n손님의 표식을 둔다."}},
     kSeatDone, 2},
    {NARR, kHide, 3, Play::Hide,
     {{"二つの窓のうち\n消すのは灯のない方。", "Of the two windows, the one to hide is the one with no light.", "两扇窗户当中，\n要遮去的是\n没有灯的那一扇。", "兩扇窗戶當中，\n要遮去的是\n沒有燈的那一扇。", "두 개의 창 가운데\n가릴 것은\n불이 없는 쪽."},
      {"カメラに映る右半分を\n暗い物で隠してみる。", "Try covering the right half of what the camera sees with something dark.", "试着用暗的东西，\n遮住镜头画面的\n右半边。", "試著用暗的東西，\n遮住鏡頭畫面的\n右半邊。", "카메라에 비치는\n오른쪽 절반을\n어두운 것으로 가려 본다."}},
     kHideDone, 3},
    {NARR, kEaves, 3, Play::Eaves,
     {{"軒の裏は頭より上。\n正面からは見えない。", "Under the eaves is above your head. It cannot be seen from the front.", "屋檐底下比头还高。\n从正面看不见。", "屋簷底下比頭還高。\n從正面看不見。", "처마 밑은 머리보다 위.\n정면에서는 보이지 않는다."},
      {"戸守の顔が上を向くよう\n本体を後ろへ傾ける。", "Lean the whole body backward, so that my face looks up.", "把整个机身往后倾，\n让户守的脸\n朝向上方。", "把整個機身往後傾，\n讓戶守的臉\n朝向上方。", "토마모리의 얼굴이\n위를 향하도록\n본체를 뒤로 기울인다."}},
     kEavesDone, 3},
    {NARR, kChorus, 3, Play::Chorus,
     {{"ひとりと村じゅうでは\n声の大きさが違う。", "One person and a whole village are not equally loud.", "一个人和全村人，\n声音的大小\n是不一样的。", "一個人和全村人，\n聲音的大小\n是不一樣的。", "한 사람과 온 마을은\n목소리의 크기가\n다르다."},
      {"小さな音から始め、\n少しずつ大きくする。", "Start with a small sound, and make it louder little by little.", "从小小的声音开始，\n一点一点\n变大。", "從小小的聲音開始，\n一點一點\n變大。", "작은 소리에서 시작해\n조금씩 크게 한다."}},
     kChorusDone, 2},
    {NARR, kParting, 4, Play::Parting,
     {{"戸口を訪ねてから\n客は村を去る。", "The guest calls at the door, and then leaves the village.", "走访过门口之后，\n客人便离开村子。", "走訪過門口之後，\n客人便離開村子。", "문간을 찾은 뒤에\n손님은 마을을 떠난다."},
      {"手を画面の下に寄せ、\nそのまま遠ざける。", "Bring your hand close below the screen, and then draw it away.", "把手靠近屏幕下方，\n然后就那样移开。", "把手靠近螢幕下方，\n然後就那樣移開。", "손을 화면 아래로\n가까이했다가 멀리한다."}},
     kPartingDone, 2},
};
constexpr Page kEnding[] = {
    {NARR, {"ネリの名が消えた。\n十三枚目の札も\n白紙になっていった。", "Neri's name has faded. The thirteenth tag, too, is slowly turning blank.", "内莉的名字消失了。\n第十三块木牌，\n也渐渐变成空白。", "內莉的名字消失了。\n第十三塊木牌，\n也漸漸變成空白。", "네리의 이름이 사라졌다.\n열세 번째 패도\n점점 백지가 되어 갔다."}, Pic::Tags},
    {HEADMAN, {"おかげで今年も十二戸。\n元からその数でした。\n余った戸とは何ですか？", "Thanks to you, twelve houses again. It was always twelve. An extra house? What's that?", "托您的福，今年也是十二户。\n本来就是这个数。\n多出来的？那是什么？", "託您的福，今年也是十二戶。\n本來就是這個數。\n多出來的？那是什麼？", "덕분에 올해도 열두 집.\n원래 그 수였소.\n남는 집이라니, 무엇이오?"}, Pic::ValleyNight},
    {NARR, {"村を出る前に尋ねた。\nネリという人は？\n誰もその名を知らない。", "Before leaving I asked: what about Neri? No one knows that name.", "离开村子前，我问：\n那个叫内莉的人呢？\n谁也不知道这个名字。", "離開村子前，我問：\n那個叫內莉的人呢？\n誰也不知道這個名字。", "마을을 나서기 전 물었다.\n네리라는 사람은?\n아무도 그 이름을 모른다."}, Pic::ValleyNight},
    {TOMAMORI, {"今年の帳を閉じます。\n村の者の異議、なし。\n客の異議、なし。", "I now close this year's book. Objections from the village: none. From the guest: none.", "合上今年的册子。\n村民的异议，无。\n客人的异议，无。", "闔上今年的冊子。\n村民的異議，無。\n客人的異議，無。", "올해의 장부를 닫습니다.\n마을 사람의 이의, 없음.\n손님의 이의, 없음."}, Pic::ValleyNight},
    {NARR, {"あなたはただ、\n手を動かしただけだ。\n村はそれを総意と呼ぶ。", "All you did was move your hand. The village calls that the will of all.", "你只是\n动了动手而已。\n村子把这叫作公意。", "你只是\n動了動手而已。\n村子把這叫作公意。", "당신은 그저 손을\n움직였을 뿐이다. 마을은\n모두의 뜻이라 부른다."}, Pic::ValleyNight},
};

constexpr Tr kNameTag = {"ネリ", "Neri", "内莉", "內莉", "네리"};
}  // namespace village

// ---------------------------------------------------------------- Gemini 版「ノックのあとで」
namespace doorway {
constexpr Page kOpening[] = {
    {NARR, {"深夜2時。チャイムは\n鳴っていないのに、\nモニターが勝手に点いた。", "Two in the morning. No one rang, and yet the monitor lit up by itself.", "凌晨两点。\n门铃并没有响，\n显示器却自己亮了。", "凌晨兩點。\n門鈴並沒有響，\n螢幕卻自己亮了。", "새벽 2시.\n초인종은 울리지 않았는데\n모니터가 저절로 켜졌다."}, Pic::Entry},
    {MONITOR, {"……ピッ。\n……ザザ……。\n（小さな音を拾っている）", "...beep. ...kssh, kssh... (picking up a faint sound)", "……哔。\n……沙沙……。\n（正在收到微弱的声音）", "……嗶。\n……沙沙……。\n（正在收到微弱的聲音）", "……삑.\n……지지직…….\n(작은 소리를 잡고 있다)"}, Pic::Corridor},
    {BEYOND, {"……ねえ。\nそんなに ちかくに\nたってるのに、みえないの？", "...Hey. You're standing so very close. Can't you see?", "……喂。\n站得那么近，\n却看不见吗？", "……喂。\n站得那麼近，\n卻看不見嗎？", "……있잖아.\n그렇게 가까이\n서 있는데, 안 보여?"}, Pic::Corridor},
};

constexpr Page kShine[] = {
    {NARR, {"ドアの外に誰かいる。\nこんな時間に心当たりはない。\n廊下が暗くて、顔が見えない。", "Someone is outside the door. I expect no one at this hour. The hall is too dark for a face.", "门外有人。\n这种时候，想不出是谁。\n走廊太暗，看不见脸。", "門外有人。\n這種時候，想不出是誰。\n走廊太暗，看不見臉。", "문밖에 누가 있다.\n이 시간에 올 이가 없다.\n어두워 안 보인다."}, Pic::Corridor},
    {NARR, {"せめて誰か確かめたい。\n暗すぎて何も映らない。\nもう少し光があれば……。", "I want to know who it is. It's too dark to see. If only there were more light...", "至少想确认是谁。\n太暗了，什么也照不出来。\n要是再亮一点……。", "至少想確認是誰。\n太暗了，什麼也照不出來。\n要是再亮一點……。", "누군지라도 알고 싶다.\n너무 어두워 안 비친다.\n조금만 더 빛이 있다면……."}, Pic::Corridor},
};
constexpr Page kShineDone[] = {
    {NARR, {"光がモニターを照らす。\n画面のノイズが消え、\n字幕がゆっくり浮かんだ。", "Light falls on the monitor. The noise clears, and words slowly float up.", "光照在显示器上。\n画面的杂讯消失，\n字幕慢慢浮现。", "光照在螢幕上。\n畫面的雜訊消失，\n字幕慢慢浮現。", "빛이 모니터를 비춘다.\n화면의 잡음이 사라지고\n자막이 천천히 떠올랐다."}, Pic::Corridor},
    {BEYOND, {"あ、あかるくなった。\nよかった。\nせなかが、よく みえるよ。", "Oh, it got bright. Good. Now I can see your back so well.", "啊，变亮了。\n太好了。\n你的背，看得很清楚哦。", "啊，變亮了。\n太好了。\n你的背，看得很清楚喔。", "아, 밝아졌다.\n다행이야.\n등이, 잘 보여."}, Pic::Corridor},
    {NARR, {"……背中？\nどういう意味だろう。\n冷たい違和感が胸をよぎる。", "...My back? What does that mean? A cold unease crosses my chest.", "……背？\n什么意思。\n一阵冰冷的不安掠过。", "……背？\n什麼意思。\n一陣冰冷的不安掠過。", "……등?\n무슨 뜻일까.\n서늘한 위화감이 스친다."}, Pic::Lock},
};

constexpr Page kLatch[] = {
    {BEYOND, {"ねえ、ドアの かぎ。\nほんとうに しまってる？\nたしかめて みてよ。", "Hey, the lock on the door. Is it really locked? Go and check.", "喂，门上的锁。\n真的锁好了吗？\n去确认看看呀。", "喂，門上的鎖。\n真的鎖好了嗎？\n去確認看看呀。", "있잖아, 문 자물쇠.\n정말로 잠겼어?\n확인해 봐."}, Pic::Lock},
    {NARR, {"鍵なら閉めたはずだ。\nでも、手前のつまみが\n少し緩んでいる気がする。", "I did lock it. But the lock knob on the near side looks a little loose.", "锁应该是锁上了。\n可是，靠这边的旋钮\n好像有点松。", "鎖應該是鎖上了。\n可是，靠這邊的旋鈕\n好像有點鬆。", "분명히 잠갔을 것이다.\n그런데 앞쪽 손잡이가\n조금 헐거운 것 같다."}, Pic::Lock},
    {NARR, {"外から開けられないように、\n手前のつまみをずっと\n押さえておきたい。", "So that it can't be opened from outside, I want to keep hold of the near knob.", "为了不让外面打开，\n真想一直按住\n靠这边的旋钮。", "為了不讓外面打開，\n真想一直按住\n靠這邊的旋鈕。", "밖에서 열 수 없도록\n앞쪽 손잡이를 계속\n누르고 있고 싶다."}, Pic::Lock},
};
constexpr Page kLatchDone[] = {
    {MONITOR, {"……カチリ。\n……ピッ。", "...Click. ...beep.", "……咔嗒。\n……哔。", "……喀嗒。\n……嗶。", "……찰칵.\n……삑."}, Pic::Lock},
    {BEYOND, {"ちゃんとしめたね。\nこれで、だれも\nにげられないね。", "You locked it properly. Now no one can get away.", "好好锁上了呢。\n这样一来，谁也\n逃不掉了。", "好好鎖上了呢。\n這樣一來，誰也\n逃不掉了。", "제대로 잠갔네.\n이제 아무도\n도망 못 가."}, Pic::Lock},
};

constexpr Page kPush[] = {
    {NARR, {"……ギィ、と低い音。\nドアノブが、ゆっくりと\n下へ傾き始めた。", "...A low creak. The door handle slowly began to tip downward.", "……吱，低低的一声。\n门把手慢慢地\n开始往下倾。", "……吱，低低的一聲。\n門把手慢慢地\n開始往下傾。", "……끼익, 낮은 소리.\n문손잡이가 천천히\n아래로 기울기 시작했다."}, Pic::Handle},
    {NARR, {"音もなく、ドアがじわじわと\nこちらへ押されてくる。\n隙間が、少しずつ広がる。", "Without a sound, the door is being pushed in toward me. The gap widens little by little.", "无声无息，门一点一点\n往这边推过来。\n门缝渐渐变宽。", "無聲無息，門一點一點\n往這邊推過來。\n門縫漸漸變寬。", "소리도 없이 문이 서서히\n이쪽으로 밀려온다.\n틈이 조금씩 벌어진다."}, Pic::Handle},
    {NARR, {"開けられたら終わりだ。\nドアがこちらへ迫ってくる。\n押さえて止めなければ。", "If it opens, it's over. The door is closing in on me. I have to hold it back.", "一旦被打开就完了。\n门正朝这边逼近。\n必须按住它。", "一旦被打開就完了。\n門正朝這邊逼近。\n必須按住它。", "열리면 끝이다.\n문이 이쪽으로 다가온다.\n눌러서 막아야 한다."}, Pic::Handle},
};
constexpr Page kPushDone[] = {
    {NARR, {"……フッ。\n重たい圧力が、急に消えた。\nドアノブが静かに戻る。", "...All at once the heavy pressure was gone. The handle quietly went back.", "……呼。\n沉重的压力突然消失。\n门把手静静地复位。", "……呼。\n沉重的壓力突然消失。\n門把手靜靜地復位。", "……훅. 무거운 압력이\n사라졌다. 손잡이가\n조용히 돌아온다."}, Pic::Handle},
    {BEYOND, {"そんなに おさなくても、\nかぎは しまってるよ。\nそとには、だれもいない。", "No need to push so hard. It's locked. There's no one outside.", "不用那么用力推，\n锁是锁着的哦。\n外面，一个人也没有。", "不用那麼用力推，\n鎖是鎖著的喔。\n外面，一個人也沒有。", "그렇게 안 밀어도\n자물쇠는 잠겨 있어.\n밖에는, 아무도 없어."}, Pic::Mist},
};

constexpr Page kFreeze[] = {
    {NARR, {"……外には、誰もいない？\nなのに、足元から氷のような\n冷気が部屋へ満ちてくる。", "...No one outside? And yet an icy chill fills the room from around my feet.", "……外面没有人？\n可是冰一样的寒气，\n从脚边漫进房间。", "……外面沒有人？\n可是冰一樣的寒氣，\n從腳邊漫進房間。", "……아무도 없다고?\n그런데 발밑에서\n냉기가 차오른다."}, Pic::Mist},
    {NARR, {"ここは危ない。\nわずかな振動でも、\n気づかれてしまう気がする。", "It isn't safe here. Even the slightest tremble, I feel, would give me away.", "这里很危险。\n哪怕一点点震动，\n感觉都会被发现。", "這裡很危險。\n哪怕一點點震動，\n感覺都會被發現。", "여기는 위험하다.\n작은 진동만으로도\n들킬 것 같다."}, Pic::Mist},
    {NARR, {"息をひそめて、\n机も揺らさないように、\nただじっとしているしかない。", "Hold my breath. Don't even let the desk shake. All I can do is stay quite still.", "屏住呼吸，\n连桌子也不能晃动，\n只能一动不动地待着。", "屏住呼吸，\n連桌子也不能晃動，\n只能一動不動地待著。", "숨을 죽이고\n책상도 흔들리지 않게\n가만히 있을 수밖에 없다."}, Pic::Mist},
};
constexpr Page kFreezeDone[] = {
    {NARR, {"時間が止まったようだ。\n動いていないはずなのに、\n画面の字幕が濃くなる。", "As if time had stopped. Nothing moves, yet the words on the screen grow darker.", "时间仿佛停住了。\n明明什么都没动，\n画面上的字幕却越来越清楚。", "時間彷彿停住了。\n明明什麼都沒動，\n畫面上的字幕卻越來越清楚。", "시간이 멈춘 것 같다.\n움직이지 않았는데\n화면의 자막이 짙어진다."}, Pic::Pale},
    {BEYOND, {"……しずかだね。\nじっとしてるんだね。\nもう、すぐそこだよ。", "...So quiet. You're keeping still. I'm almost there now.", "……好安静呢。\n你一动也不动呢。\n已经，就在旁边了哦。", "……好安靜呢。\n你一動也不動呢。\n已經，就在旁邊了喔。", "……조용하네.\n가만히 있구나.\n이제, 바로 코앞이야."}, Pic::Pale},
};

constexpr Page kDodge[] = {
    {NARR, {"画面の奥に、白い影が映る。\nじっとこちらを見ている。\n目が合ってしまった。", "A white shape appears deep in the screen. It is staring at me. Our eyes have met.", "画面深处映出白影。\n它正盯着这边。\n四目相对了。", "畫面深處映出白影。\n它正盯著這邊。\n四目相對了。", "화면 안쪽에 흰 그림자.\n가만히 이쪽을 보고 있다.\n눈이 마주치고 말았다."}, Pic::Pale},
    {NARR, {"視線が痛い。\n正面にいたままでは危ない。\n少し横へ避けたいのに……。", "Its stare hurts. Staying right in front is dangerous. I want to slip aside...", "视线刺得发痛。\n待在正面太危险。\n真想往旁边躲开……。", "視線刺得發痛。\n待在正面太危險。\n真想往旁邊躲開……。", "시선이 따갑다.\n정면에 있으면 위험하다.\n옆으로 피하고 싶은데……."}, Pic::Pale},
};
constexpr Page kDodgeDone[] = {
    {NARR, {"横へ身をかわした瞬間、\n画面に映っていた影が、\n自分と同じように横へずれた。", "The moment I slipped aside, the shape on the screen slid aside just like me.", "往旁边闪身的瞬间，\n画面里的影子\n也同样地横移了。", "往旁邊閃身的瞬間，\n畫面裡的影子\n也同樣地橫移了。", "옆으로 몸을 피한 순간,\n화면에 비치던 그림자가\n나와 똑같이 옆으로 갔다."}, Pic::Tall},
    {NARR, {"……違う。\nずれた影の、さらに奥に。\nもう一つ、黒い影がいる。", "...No. Farther in, beyond the shape that moved. There is another one. A black one.", "……不对。\n移开的影子，更深处。\n还有另一个，黑色的影子。", "……不對。\n移開的影子，更深處。\n還有另一個，黑色的影子。", "……아니야.\n비켜난 그림자 더 안쪽에.\n또 하나, 검은 그림자가."}, Pic::Tall},
    {MONITOR, {"……ピッ。\n（録画ランプが赤く光った）", "...beep. (The recording lamp turned red)", "……哔。\n（录像灯亮起了红光）", "……嗶。\n（錄影燈亮起了紅光）", "……삑.\n(녹화 램프가 붉게 켜졌다)"}, Pic::Tall},
};

constexpr Trial kTrials[] = {
    {NARR, kShine, 2, Play::Shine,
     {{"まわりを明るくして、\nモニターを照らしてみよう", "Make it brighter around here, and try lighting up the monitor.", "把周围弄亮，\n试着照亮显示器吧。", "把周圍弄亮，\n試著照亮螢幕吧。", "주위를 밝게 해서\n모니터를 비춰 보자."},
      {"部屋の電気を点けるか、\nスマホのライトで本体を\n2秒間照らしてみよう", "Switch on the room light, or shine a phone light on the body for 2 seconds.", "打开房间的灯，\n或用手机的灯\n照机身2秒钟。", "打開房間的燈，\n或用手機的燈\n照機身2秒鐘。", "방의 불을 켜거나\n휴대폰 불빛으로 본체를\n2초 동안 비춰 보자."}},
     kShineDone, 3},
    {NARR, kLatch, 3, Play::Latch,
     {{"頭の上の「手前側」に\n触れてみよう", "Try touching the near side of the top of the head.", "摸摸头顶上\n“靠这边”的位置吧。", "摸摸頭頂上\n「靠這邊」的位置吧。", "머리 위의 ‘앞쪽’에\n손을 대 보자."},
      {"頭の「前（画面側）」\nだけに、3秒間ずっと\n手を添え続けよう", "Keep a hand for 3 seconds on only the front of the head, the screen side.", "只在头的\n“前面（屏幕一侧）”，\n把手一直放3秒钟。", "只在頭的\n「前面（螢幕一側）」，\n把手一直放3秒鐘。", "머리 ‘앞(화면 쪽)’에만\n3초 동안 계속\n손을 대고 있자."}},
     kLatchDone, 2},
    {NARR, kPush, 3, Play::Push,
     {{"画面に映っているドアを\n直接押さえてみよう", "Try pressing the door on the screen directly.", "直接按住画面上\n映出的门看看。", "直接按住畫面上\n映出的門看看。", "화면에 비친 문을\n직접 눌러 보자."},
      {"画面のドアの部分を、\n指や手のひらで3秒間\nずっと押さえ続けよう", "Keep pressing the door on the screen with a finger or palm for 3 seconds.", "用手指或手掌，\n在画面中门的位置\n一直按住3秒钟。", "用手指或手掌，\n在畫面中門的位置\n一直按住3秒鐘。", "화면의 문 부분을\n손가락이나 손바닥으로\n3초 동안 계속 누르자."}},
     kPushDone, 2},
    {NARR, kFreeze, 3, Play::Freeze,
     {{"本体から手を離して、\n動かさずに待ってみよう", "Take your hands off the body, leave it still, and wait.", "把手从机身上拿开，\n不要动它，\n等一等吧。", "把手從機身上拿開，\n不要動它，\n等一等吧。", "본체에서 손을 떼고\n움직이지 말고\n기다려 보자."},
      {"本体にも机にも触れず、\n5秒間じっと動かずに\n待とう", "Touch neither the body nor the desk. Keep still and wait for 5 seconds.", "机身和桌子都不要碰，\n一动不动地\n等5秒钟。", "機身和桌子都不要碰，\n一動不動地\n等5秒鐘。", "몸체도 책상도\n건드리지 말고\n5초 동안 기다리자."}},
     kFreezeDone, 2},
    {NARR, kDodge, 2, Play::Dodge,
     {{"カメラの前で、\n正面から少し横へ\n体をずらしてみよう", "In front of the camera, try shifting your body a little to the side.", "在镜头前，\n把身体从正面\n往旁边挪一点吧。", "在鏡頭前，\n把身體從正面\n往旁邊挪一點吧。", "카메라 앞에서\n정면에서 조금 옆으로\n몸을 비켜 보자."},
      {"画面の正面から横へ大きく\n身をかわして、そのまま\n2秒間じっとしてみよう", "Dodge widely from the front to one side, and then keep still for 2 seconds.", "从画面正面\n往旁边大幅闪开，\n然后静止2秒钟。", "從畫面正面\n往旁邊大幅閃開，\n然後靜止2秒鐘。", "화면 정면에서 옆으로\n크게 몸을 피하고\n2초 동안 가만히 있자."}},
     kDodgeDone, 3},
};
constexpr Page kEnding[] = {
    {BEYOND, {"やっと、きづいたね。\nこのカメラ、はじめから\nへやのなかを うつしてたの。", "You noticed at last. From the start, this camera was showing the inside of the room.", "终于发现了呢。\n这个镜头，从一开始\n拍的就是房间里面。", "終於發現了呢。\n這個鏡頭，從一開始\n拍的就是房間裡面。", "이제야 알았구나.\n이 카메라, 처음부터\n방 안을 비추고 있었어."}, Pic::Behind},
    {BEYOND, {"そとじゃ ないよ。\nずっと、きみの うしろに\nたってたんだよ。", "Not outside. All this time I was standing right behind you.", "不是外面哦。\n我一直都\n站在你的身后呢。", "不是外面喔。\n我一直都\n站在你的身後呢。", "밖이 아니야.\n계속, 네 뒤에\n서 있었어."}, Pic::Behind},
    {NARR, {"背筋が凍りつく。\n自分が閉めた鍵のせいで、\nもう外へは出られない。", "A chill runs down my spine. I locked it myself, and now I can't get out.", "背脊发凉。\n因为自己锁上了门，\n再也出不去了。", "背脊發涼。\n因為自己鎖上了門，\n再也出不去了。", "등골이 얼어붙는다.\n내가 잠근 자물쇠 탓에\n이제 밖으로 못 나간다."}, Pic::Behind},
    {NARR, {"画面が暗転する。\nあなたのすぐ後ろの壁で、\nコン、コン、と2回鳴った。", "The screen goes dark. On the wall right behind you: knock, knock. Twice.", "画面暗了下来。\n就在你身后的墙上，\n咚、咚，响了两声。", "畫面暗了下來。\n就在你身後的牆上，\n咚、咚，響了兩聲。", "화면이 어두워진다.\n당신 바로 뒤의 벽에서\n똑, 똑, 두 번 울렸다."}, Pic::Behind},
};

constexpr Tr kTooDark = {"くらくて みえない", "Too dark to see", "太暗了，看不见", "太暗了，看不見", "어두워서 안 보여"};
constexpr Tr kLoose = {"まだ ゆるんでいる", "It's still loose", "还是松的", "還是鬆的", "아직 헐거워"};
constexpr Tr kPushed = {"おされてしまう！", "It's being pushed in!", "要被推开了！", "要被推開了！", "밀리고 있어!"};
constexpr Tr kRattle = {"ガタン！", "Clatter!", "哐当！", "喀噹！", "덜컹!"};
constexpr Tr kMoved = {"うごいたね", "You moved", "你动了呢", "你動了呢", "움직였구나"};
constexpr Tr kKeepStill = {"じっとする", "Keep still", "不动", "不動", "가만히 있기"};
constexpr Tr kWatched = {"まだ みられている", "It still sees you", "还在被看着", "還在被看著", "아직 널 보고 있어"};
}  // namespace doorway

// ---------------------------------------------------------------- Muse 版「音量だけ、覚えている」
namespace loudness {
constexpr Page kOpening[] = {
    {ME, {"引っ越しの朝、\n一年ぶりに\nあの人の部屋を開けた", "On the morning of the move, I opened that person's room for the first time in a year.", "搬家的早晨，\n时隔一年\n打开了那个人的房间", "搬家的早晨，\n時隔一年\n打開了那個人的房間", "이삿날 아침,\n일 년 만에\n그 사람의 방을 열었다"}, Pic::Room},
    {ME, {"机の上、\nロボットだけが残っていた", "On the desk, only the little robot was left.", "桌上，\n只剩下那台机器人", "桌上，\n只剩下那台機器人", "책상 위,\n로봇만이 남아 있었다"}, Pic::Room},
    {SCREEN, {"一年前の\nあの日の記録", "A record of that day, one year ago.", "一年前\n那一天的记录", "一年前\n那一天的記錄", "일 년 전\n그날의 기록"}, Pic::Room},
    {SCREEN, {"記録は五つ\n言葉はない", "Five records. No words.", "记录有五段\n没有话语", "記錄有五段\n沒有話語", "기록은 다섯 개\n말은 없다"}, Pic::Room},
    {ME, {"あの日、\n何も聞けなかった", "That day, I couldn't ask anything.", "那一天，\n我什么也没能问", "那一天，\n我什麼也沒能問", "그날,\n아무것도 묻지 못했다"}, Pic::Room},
};

constexpr Page kCarry[] = {
    {SCREEN, {"15:12\n明るさ", "15:12\nBrightness", "15:12\n亮度", "15:12\n亮度", "15:12\n밝기"}, Pic::Beam},
    {ME, {"この部屋で\nいちばん明るい場所", "The brightest place in this room.", "这个房间里\n最亮的地方", "這個房間裡\n最亮的地方", "이 방에서\n가장 밝은 곳"}, Pic::Beam},
    {ME, {"あの人は、\nそこで待っていた？", "Was that person waiting there?", "那个人，\n在那里等着吗？", "那個人，\n在那裡等著嗎？", "그 사람은\n거기서 기다렸을까?"}, Pic::Beam},
};
constexpr Page kCarryDone[] = {
    {ME, {"窓のそばだ。\n荷物も、もうあった", "By the window. The luggage was already there, too.", "是窗边。\n行李，也早就放好了", "是窗邊。\n行李，也早就放好了", "창가였구나.\n짐도 벌써 있었다"}, Pic::Chair},
    {ME, {"見ていたのに、\n知らないふりをした", "I had seen it, and pretended not to know.", "明明看见了，\n却装作不知道", "明明看見了，\n卻裝作不知道", "보고 있었으면서\n모르는 척했다"}, Pic::Chair},
    {ME, {"明日、話せると\n思っていた", "I thought we could talk tomorrow.", "还以为，\n明天可以好好谈", "還以為，\n明天可以好好談", "내일 이야기할 수 있다고\n생각했다"}, Pic::Chair},
};

constexpr Page kFade[] = {
    {SCREEN, {"17:03\n音の大きさ", "17:03\nLoudness", "17:03\n音量", "17:03\n音量", "17:03\n소리의 크기"}, Pic::Wall},
    {ME, {"壁の向こうで\n声が小さくなった", "Beyond the wall, the voice grew quieter.", "墙的那一边，\n声音变小了", "牆的那一邊，\n聲音變小了", "벽 너머에서\n목소리가 작아졌다"}, Pic::Wall},
    {ME, {"何を言おうと\nしていたんだろう", "What was it that they were trying to say?", "那时候，\n到底想说什么呢", "那時候，\n到底想說什麼呢", "무슨 말을\n하려던 걸까"}, Pic::Wall},
};
constexpr Page kFadeDone[] = {
    {ME, {"練習していた。\n言うための言葉を", "They were practicing. The words to tell me.", "是在练习。\n练习要说出口的话", "是在練習。\n練習要說出口的話", "연습하고 있었다.\n말하기 위한 말을"}, Pic::Wall},
    {ME, {"聞こえていたのに\nドアを叩かなかった", "I could hear it, and did not knock on the door.", "明明听见了，\n却没有去敲门", "明明聽見了，\n卻沒有去敲門", "들리고 있었는데\n문을 두드리지 않았다"}, Pic::Wall},
    {ME, {"聞くのが\n怖かったんだ", "I was afraid to hear it.", "我是害怕，\n听到那些话", "我是害怕，\n聽到那些話", "듣는 것이\n무서웠던 거다"}, Pic::Wall},
};

constexpr Page kBreath[] = {
    {SCREEN, {"18:20\n傾き", "18:20\nTilt", "18:20\n倾斜", "18:20\n傾斜", "18:20\n기울기"}, Pic::Lying},
    {ME, {"小さく、\n息みたいに揺れている", "It sways just a little, like breathing.", "轻轻地，\n像呼吸一样摇晃着", "輕輕地，\n像呼吸一樣搖晃著", "작게,\n숨처럼 흔들리고 있다"}, Pic::Lying},
};
constexpr Page kBreathDone[] = {
    {ME, {"床に寝て、\n胸に乗せていたんだ", "Lying on the floor, with the robot resting on their chest.", "原来是躺在地板上，\n把它放在胸口", "原來是躺在地板上，\n把它放在胸口", "바닥에 누워\n가슴에 올려 둔 거였다"}, Pic::Lying},
    {ME, {"何もしない時間が\nこんなに長かった", "The time spent doing nothing was this long.", "什么也不做的时间，\n竟然这么长", "什麼也不做的時間，\n竟然這麼長", "아무것도 안 하는 시간이\n이렇게 길었다"}, Pic::Lying},
    {ME, {"隣の部屋で、\n私は夕ごはんを食べた", "In the next room, I ate my dinner.", "而我，\n在隔壁吃着晚饭", "而我，\n在隔壁吃著晚飯", "옆방에서\n나는 저녁을 먹었다"}, Pic::Lying},
};

constexpr Page kApart[] = {
    {SCREEN, {"19:41\n近さ", "19:41\nNearness", "19:41\n远近", "19:41\n遠近", "19:41\n가까움"}, Pic::Hand},
    {ME, {"近かったものが\n遠ざかっていく", "What was near moves farther and farther away.", "曾经很近的东西，\n渐渐远去", "曾經很近的東西，\n漸漸遠去", "가까웠던 것이\n멀어져 간다"}, Pic::Hand},
};
constexpr Page kApartDone[] = {
    {ME, {"最後に、\n何か言ったのかもしれない", "Perhaps, at the end, they said something.", "也许最后，\n说过些什么", "也許最後，\n說過些什麼", "마지막에\n무언가 말했는지도 모른다"}, Pic::Hand},
    {ME, {"でも、言葉は\nどこにもない", "But the words are nowhere to be found.", "可是那些话，\n哪里也没有", "可是那些話，\n哪裡也沒有", "하지만 말은\n어디에도 없다"}, Pic::Hand},
    {ME, {"近いのに、\n届かなかった", "So near, and it did not reach.", "明明那么近，\n却没能传达", "明明那麼近，\n卻沒能傳達", "가까운데도\n닿지 않았다"}, Pic::Hand},
};

constexpr Page kAbsent[] = {
    {SCREEN, {"20:06\n動き", "20:06\nMovement", "20:06\n动作", "20:06\n動作", "20:06\n움직임"}, Pic::Exit},
    {ME, {"ドアの前を\n通る影があった", "There was a shadow passing in front of the door.", "有个影子，\n从门前经过", "有個影子，\n從門前經過", "문 앞을\n지나는 그림자가 있었다"}, Pic::Exit},
    {ME, {"今度は私が\nいなくなる番だ", "Now it's my turn to be gone.", "这次，\n轮到我离开了", "這次，\n輪到我離開了", "이번엔 내가\n사라질 차례다"}, Pic::Exit},
};
constexpr Page kAbsentDone[] = {
    {ME, {"あの人は出ていった。\nドアの音だけ残った", "That person went away. Only the sound of the door was left.", "那个人走了。\n只留下关门的声音", "那個人走了。\n只留下關門的聲音", "그 사람은 나갔다.\n문소리만 남았다"}, Pic::Left},
    {ME, {"私は部屋から\n出なかった", "I did not come out of my room.", "而我，\n没有走出房间", "而我，\n沒有走出房間", "나는 방에서\n나가지 않았다"}, Pic::Left},
    {SCREEN, {"記録は、\nここで終わります", "The record ends here.", "记录\n到此为止", "記錄\n到此為止", "기록은\n여기서 끝납니다"}, Pic::Left},
};

constexpr Trial kTrials[] = {
    {NARR, kCarry, 3, Play::Carry,
     {{"明るい場所へ\n連れていってみよう", "Let me take it to a bright place.", "带它去\n明亮的地方吧", "帶它去\n明亮的地方吧", "밝은 곳으로\n데려가 보자"},
      {"本体を持って\n窓や明かりのそばで\n少し待って", "Carry the body to a window or a lamp, and wait a little.", "拿着机身，\n到窗边或灯旁\n等一小会儿", "拿著機身，\n到窗邊或燈旁\n等一下", "본체를 들고\n창가나 불빛 옆에서\n잠시 기다려"}},
     kCarryDone, 3},
    {NARR, kFade, 3, Play::Fade,
     {{"声の形を\nまねしてみよう", "Let me imitate the shape of the voice.", "模仿一下\n那声音的形状吧", "模仿一下\n那聲音的形狀吧", "목소리의 모양을\n흉내 내 보자"},
      {"何か言いながら\nだんだん小さくして", "Say something, and let your voice grow quieter and quieter.", "一边说点什么，\n一边渐渐变小声", "一邊說點什麼，\n一邊漸漸變小聲", "무언가 말하면서\n점점 작게"}},
     kFadeDone, 3},
    {NARR, kBreath, 2, Play::Breath,
     {{"息の揺れを\n手で作ってみよう", "Let me make the sway of breathing with my hands.", "用手做出\n呼吸的摇晃吧", "用手做出\n呼吸的搖晃吧", "숨의 흔들림을\n손으로 만들어 보자"},
      {"本体を前後に\n小さく傾けて\nくり返して", "Tilt the body a little, forward and back, again and again.", "把机身前后\n轻轻倾斜，\n反复几次", "把機身前後\n輕輕傾斜，\n反覆幾次", "본체를 앞뒤로\n작게 기울이며\n되풀이해"}},
     kBreathDone, 3},
    {NARR, kApart, 2, Play::Apart,
     {{"離れる手の\n速さをまねよう", "Let me imitate the pace of a hand moving away.", "模仿一下\n手离开的快慢吧", "模仿一下\n手離開的快慢吧", "멀어지는 손의\n속도를 흉내 내자"},
      {"手を近づけてから\nゆっくり遠ざけて", "Bring a hand close, then draw it away slowly.", "先把手靠近，\n再慢慢地移开", "先把手靠近，\n再慢慢地移開", "손을 가까이 가져간 뒤\n천천히 멀리해"}},
     kApartDone, 3},
    {NARR, kAbsent, 3, Play::Absent,
     {{"記録の最後は\nいないことだ", "The record ends with no one there.", "记录的最后，\n是无人在场", "記錄的最後，\n是無人在場", "기록의 마지막은\n없다는 것"},
      {"画面の前から\n離れて、少し待って", "Move away from the screen, and wait a while.", "离开屏幕前面，\n等一小会儿", "離開螢幕前面，\n等一下", "화면 앞에서\n떠나 잠시 기다려"}},
     kAbsentDone, 3},
};
constexpr Page kEnding[] = {
    {SCREEN, {"新しい記録を\n始めますか", "Start a new record?", "要开始\n新的记录吗", "要開始\n新的記錄嗎", "새 기록을\n시작할까요"}, Pic::Left},
};
constexpr Page kLast[] = {
    {ME, {"今の私も、\n形だけになった", "Now I, too, am nothing but a shape.", "现在的我，\n也只剩下形状了", "現在的我，\n也只剩下形狀了", "지금의 나도\n모양만 남았다"}, Pic::Wall},
    {SCREEN, {"言葉は残らない。\n大きさだけ、残る", "Words do not remain. Only loudness does.", "话语不会留下。\n留下的，只有大小", "話語不會留下。\n留下的，只有大小", "말은 남지 않는다.\n크기만 남는다"}, Pic::Wall},
};

constexpr Tr kRecording = {"記録中", "Recording", "记录中", "記錄中", "기록 중"};
}  // namespace loudness

#undef SCREEN
#undef HEADMAN
#undef SOMEONE
#undef NERI
#undef MONITOR
#undef BEYOND
#undef OLDNOTE
#undef FOUR
