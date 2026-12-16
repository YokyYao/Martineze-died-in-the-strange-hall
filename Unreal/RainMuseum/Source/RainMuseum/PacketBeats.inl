// Performance timings from agent/pier_alternate.py.
namespace Voyage::Beats {
struct FPart {int Id;float From,Until;const TCHAR *Zh,*En;};
static constexpr float Camera[]={0.6966337f,0.8303121f};
// Shoulder at the door, then follow him down the landing before the ship is under way.
static constexpr float RosterEnd=2.604000f, ReportAt=7.814000f;
static constexpr float TurnAt=5.205f;
static constexpr FPart Lines[]={
    {0,1.25700f,3.63400f,TEXT("我再也不想回这片海了。"),TEXT("I never wanted to sail these waters again.")},
    {1,0.09400f,2.67600f,TEXT("我从《惊奇之卷》里看见未来。"),TEXT("My Book of Wonders shows me the future.")},
    {1,2.84900f,6.53600f,TEXT("我请来了九位。其中一位会继承它。"),TEXT("I've invited nine of you. One will inherit it.")},
    {2,0.14300f,1.87000f,TEXT("我是反抗军的人。"),TEXT("I'm with the Resistance.")},
    {3,0.06200f,2.19500f,TEXT("要是知道明天哪座城会沦陷，"),TEXT("If I knew a town would fall tomorrow,")},
    {3,2.19500f,4.23500f,TEXT("今天我就能带人撤出来。"),TEXT("I could get people out today.")},
    {4,0.00000f,2.79600f,TEXT("您是「塔」吧？这个给您。"),TEXT("You're Tower, right? Here, take this.")},
    {5,0.00000f,2.87600f,TEXT("需要帮忙，就给岛上的管家看这枚书签。"),TEXT("If you need anything, just show them that bookmark.")},
    {6,0.53300f,2.85700f,TEXT("南岛四位，西岛两位。"),TEXT("Four for South Island. Two for West.")},
    {6,2.86700f,5.05900f,TEXT("塔、恋人、节制！"),TEXT("Tower, the Lovers, Temperance!")},
    {6,5.06900f,6.87600f,TEXT("去东岛，跟我来。"),TEXT("East Island. You're with me.")},
    {6,8.90800f,11.55500f,TEXT("马丁内斯把书藏在了惊奇馆。"),TEXT("Martinez hid the book in the Hall of Wonders.")},
    {6,11.68600f,15.67600f,TEXT("惊奇馆在哪儿？他在巨人馆留了条线索。"),TEXT("Where exactly? He'd left us a clue in Giant Hall.")},
    {7,0.19500f,3.79600f,TEXT("塔，说实话，能看出我画的是码头吗？"),TEXT("Tower, be honest. Does this look like a pier?")},
    {39,0.55700f,1.67617f,TEXT("四扇窗。"),TEXT("Four windows.")},
    {39,1.67617f,4.04300f,TEXT("铁廊正好从窗下经过。"),TEXT("The walkway runs right under them.")},
    {40,0.26600f,2.40317f,TEXT("离海面六十米。"),TEXT("Sixty metres above the sea.")},
    {40,2.40317f,4.09800f,TEXT("那就是巨人馆。"),TEXT("That's Giant Hall.")},
    {41,0.19500f,2.89100f,TEXT("三个守卫。他们在等谁？"),TEXT("Three guards. Who are they expecting?")},
    {42,0.16600f,2.37200f,TEXT("灯下那位朝我们招了招手，示意我们进去。"),TEXT("The one by the lamp waved us through.")},
    {44,0.37000f,3.63917f,TEXT("管家告诉我们，得回酒店过夜。"),TEXT("The steward said we'd have to stay at the hotel.")},
    {44,3.63917f,7.16633f,TEXT("他留着备用卡，把我们的门卡交给了节制。"),TEXT("He kept the spare and gave Temperance our key card.")},
    {44,7.16633f,9.09233f,TEXT("马丁内斯的吩咐。"),TEXT("Martinez's orders.")},
    {45,0.15700f,2.03300f,TEXT("刷正面上锁。"),TEXT("Swipe this side to lock it.")},
    {45,2.15900f,4.15883f,TEXT("再刷反面就能进门？"),TEXT("And this side to get back in?")},
    {47,0.37500f,2.27417f,TEXT("早饭没见到他。"),TEXT("He missed breakfast.")},
    {47,2.27417f,6.58133f,TEXT("那晚九点半，我和恋人开始在酒店找他。"),TEXT("At nine thirty that night, the Lovers and I started looking for him.")},
    {47,6.58133f,10.85917f,TEXT("十一点，管家说他前一晚出去就没回来。"),TEXT("At eleven, the steward said he'd been out since the night before.")},
    {48,0.01900f,1.27950f,TEXT("我们的门卡在他手里。"),TEXT("He's got our card.")},
    {48,1.27950f,3.37221f,TEXT("塔，万一他还在馆里呢？"),TEXT("Tower, what if he's still up there?")},
    {50,0.47500f,2.58875f,TEXT("两个把手都压不动。"),TEXT("Neither handle moves.")},
    {50,2.58875f,5.27350f,TEXT("节制？喂！听得见吗？"),TEXT("Temperance? Hey! Can you hear me?")},
    {62,0.25000f,4.04000f,TEXT("天啊……四具遗体。"),TEXT("Oh God... Four bodies.")},
    {62,4.04000f,6.60100f,TEXT("隔着玻璃，我看不清他们的脸。"),TEXT("I couldn't make out their faces.")},
    {63,0.20900f,2.43400f,TEXT("管家把卡翻到反面刷了一下。"),TEXT("He turned the card over.")},
    {63,2.43400f,6.00000f,TEXT("这一次……把手压下去了。"),TEXT("This time... the handle went down.")},
};
}
