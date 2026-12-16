// Timed from the voice files in Content/Archive/Recall.
namespace Voyage {
struct Line {const TCHAR *Name,*Zh,*En;float Duration;};
struct Group {int First,Count;};
static const Line Lines[]={
    {TEXT("塔"),TEXT("我再也不想回这片海了。"),TEXT("I never wanted to sail these waters again."),7.584000f},
    {TEXT("马丁内斯"),TEXT("我从《惊奇之卷》里看见未来。我请来了九位。其中一位会继承它。"),TEXT("My Book of Wonders shows me the future. I've invited nine of you. One will inherit it."),8.050667f},
    {TEXT("塔"),TEXT("我是反抗军的人。"),TEXT("I'm with the Resistance."),1.784000f},
    {TEXT("塔"),TEXT("要是知道明天哪座城会沦陷，今天我就能带人撤出来。"),TEXT("If I knew a town would fall tomorrow, I could get people out today."),8.050667f},
    {TEXT("管家"),TEXT("您是「塔」吧？这个给您。"),TEXT("You're Tower, right? Here, take this."),2.717333f},
    {TEXT("管家"),TEXT("需要帮忙，就给岛上的管家看这枚书签。"),TEXT("If you need anything, just show them that bookmark."),12.584000f},
    {TEXT("船长"),TEXT("南岛四位，西岛两位。塔、恋人、节制！去东岛，跟我来。马丁内斯把书藏在了惊奇馆。惊奇馆在哪儿？他在巨人馆留了条线索。"),TEXT("Four for South Island. Two for West. Tower, the Lovers, Temperance! East Island. You're with me. Martinez hid the book in the Hall of Wonders. Where exactly? He'd left us a clue in Giant Hall."),17.217333f},
    {TEXT("恋人"),TEXT("塔，说实话，能看出我画的是码头吗？"),TEXT("Tower, be honest. Does this look like a pier?"),4.084000f},
    {TEXT("塔"),TEXT("塔先生。九位来客，一位继承人。"),TEXT("Mr. Tower. Nine guests, one heir."),3.810750f},
    {TEXT("塔"),TEXT("请戴好面具。把名字留在岸上。马丁内斯。"),TEXT("Keep your mask on. Leave your name ashore. Martinez."),4.177750f},
    {TEXT("塔"),TEXT("「预知明天的人」……又是马丁内斯。"),TEXT("The man who knew tomorrow. Martinez again."),2.949833f},
    {TEXT("塔"),TEXT("等等，「东岛档案封存」？咱们正往那儿去呢。"),TEXT("Wait. East Island archives sealed? That's where we're headed."),4.708833f},
    {TEXT("塔"),TEXT("衬里缝着张纸条。「找到另一名同志。」"),TEXT("A note in the lining. Find the other member of our group."),4.435000f},
    {TEXT("塔"),TEXT("候选人里还有个反抗军的人。会是谁？"),TEXT("So one of the others is with the Resistance. Which one?"),3.635000f},
    {TEXT("塔"),TEXT("去东岛要一小时。想换船，得先回中心岛。"),TEXT("An hour to East Island. To change boats, we'd have to go back to Central."),4.143167f},
    {TEXT("塔"),TEXT("你指这条线？我还以为是条船。"),TEXT("That line there? I thought it was a boat."),3.025000f},
    {TEXT("恋人"),TEXT("刚才那道浪打来之前，还是座码头呢。"),TEXT("It was a pier till we hit that wave."),2.295542f},
    {TEXT("恋人"),TEXT("借我用用你的书签。正好缺把尺。"),TEXT("Lend me your bookmark. I need a ruler."),2.465000f},
    {TEXT("塔"),TEXT("是刚才那个码头吧？怎么想起画它了？"),TEXT("That's the pier we left. Why draw it?"),2.333167f},
    {TEXT("恋人"),TEXT("我以为自己记得一清二楚。"),TEXT("I thought I knew it by heart."),1.575000f},
    {TEXT("恋人"),TEXT("可一闭上眼，就想不起它往哪边拐了。"),TEXT("Then I closed my eyes and couldn't remember which way it bent."),3.565000f},
    {TEXT("塔"),TEXT("码头我认得。咱俩……也见过吗？"),TEXT("I know that pier. Do I know you?"),4.329833f},
    {TEXT("恋人"),TEXT("我也觉得你眼熟。"),TEXT("You look familiar, too."),1.665000f},
    {TEXT("恋人"),TEXT("刚才差点就把真名告诉你了。"),TEXT("I nearly told you my name just now."),2.416917f},
    {TEXT("塔"),TEXT("节制，在找巨人馆？"),TEXT("Looking for Giant Hall, Temperance?"),2.423167f},
    {TEXT("节制"),TEXT("我在找缆车。应该就在那段峭壁上。"),TEXT("The cable car, actually. Somewhere along that cliff."),3.093167f},
    {TEXT("节制"),TEXT("听说上去就这一条路。"),TEXT("I hear it's the only way up."),1.665000f},
    {TEXT("塔"),TEXT("书要是归你，你想问它什么？"),TEXT("If the book were yours, what would you ask it?"),3.109833f},
    {TEXT("节制"),TEXT("我只想查一个日子。看完就合上。"),TEXT("There's one date I'd look up. Then I'd shut the book."),2.729833f},
    {TEXT("节制"),TEXT("至少，我是这么劝自己的。"),TEXT("At least, that's what I tell myself."),2.249833f},
    {TEXT("塔"),TEXT("不舒服？晕船了？"),TEXT("You all right? Seasick?"),1.685000f},
    {TEXT("节制"),TEXT("跟船没关系。我两晚没合眼了。"),TEXT("It's not the boat. I haven't slept in two nights."),3.019833f},
    {TEXT("节制"),TEXT("那上头，总该清静点吧。"),TEXT("Must be quiet up there."),3.029833f},
    {TEXT("塔"),TEXT("船长，这趟船要开多久？"),TEXT("How long's the crossing, Captain?"),1.769833f},
    {TEXT("船长"),TEXT("码头到码头，正好一小时。拿它对表都行。"),TEXT("An hour, pier to pier. You can set your watch by it."),3.578542f},
    {TEXT("塔"),TEXT("谁会把档案馆修在峭壁上？"),TEXT("Who'd build an archive halfway up a cliff?"),2.453167f},
    {TEXT("船长"),TEXT("以前是座要塞。后来八座馆都存了档案，现在只剩第四馆了。"),TEXT("Used to be a fort. They turned all eight halls into archives. Only the fourth's left."),5.825000f},
    {TEXT("塔"),TEXT("下了缆车，怎么到门口？"),TEXT("How do we get to the door from the cable car?"),2.409833f},
    {TEXT("船长"),TEXT("出站就是铁廊。支架直接打进了岩壁里。"),TEXT("Step straight out onto the iron walkway. It's bolted to the rock."),4.553000f},
    {TEXT("塔"),TEXT("四扇窗。铁廊正好从窗下经过。"),TEXT("Four windows. The walkway runs right under them."),3.950000f},
    {TEXT("塔"),TEXT("离海面六十米。那就是巨人馆。"),TEXT("Sixty metres above the sea. That's Giant Hall."),4.085000f},
    {TEXT("恋人"),TEXT("三个守卫。他们在等谁？"),TEXT("Three guards. Who are they expecting?"),2.992000f},
    {TEXT("塔"),TEXT("灯下那位朝我们招了招手，示意我们进去。"),TEXT("The one by the lamp waved us through."),3.091000f},
    {TEXT("节制"),TEXT("就这间。他们能让我在这儿住一晚吗？"),TEXT("This is the one. Think they'd let me stay here tonight?"),3.695750f},
    {TEXT("塔"),TEXT("管家告诉我们，得回酒店过夜。他留着备用卡，把我们的门卡交给了节制。马丁内斯的吩咐。"),TEXT("The steward said we'd have to stay at the hotel. He kept the spare and gave Temperance our key card. Martinez's orders."),9.127333f},
    {TEXT("节制"),TEXT("刷正面上锁。再刷反面就能进门？"),TEXT("Swipe this side to lock it. And this side to get back in?"),4.171833f},
    {TEXT("节制"),TEXT("明早记得叫我吃饭，好吗？"),TEXT("Wake me for breakfast, will you?"),2.105750f},
    {TEXT("塔"),TEXT("早饭没见到他。那晚九点半，我和恋人开始在酒店找他。十一点，管家说他前一晚出去就没回来。"),TEXT("He missed breakfast. At nine thirty that night, the Lovers and I started looking for him. At eleven, the steward said he'd been out since the night before."),10.764167f},
    {TEXT("恋人"),TEXT("我们的门卡在他手里。塔，万一他还在馆里呢？"),TEXT("He's got our card. Tower, what if he's still up there?"),3.277208f},
    {TEXT("塔"),TEXT("等等。守卫呢？那天明明有三个人。"),TEXT("Wait. Where are the guards? There were three of them."),4.244000f},
    {TEXT("塔"),TEXT("两个把手都压不动。节制？喂！听得见吗？"),TEXT("Neither handle moves. Temperance? Hey! Can you hear me?"),5.113500f},
    {TEXT("恋人"),TEXT("咱们去看窗户。四扇都得查。"),TEXT("Let's try the windows. All four of them."),2.859000f},
    {TEXT("塔"),TEXT("是玻璃上的反光。桌前没人。"),TEXT("Just the light on the glass. No one at the desk."),4.473167f},
    {TEXT("塔"),TEXT("他当时想住的就是这间。人呢？"),TEXT("That's the room he wanted. Where is he?"),3.549833f},
    {TEXT("塔"),TEXT("这道划痕……我见过。"),TEXT("That scratch... I've seen it before."),4.658750f},
    {TEXT("塔"),TEXT("没有。书架边连个影子都没有。"),TEXT("Nothing. Not even a shadow by the shelves."),4.271750f},
    {TEXT("恋人"),TEXT("四扇都看过了。他能去哪儿？"),TEXT("That's all four. Where could he be?"),2.145000f},
    {TEXT("塔"),TEXT("等一下。门左边那扇窗，我想再看一眼。"),TEXT("Hang on. The one just left of the door. I want another look."),4.517750f},
    {TEXT("塔"),TEXT("地面看过了，连天花板也看过了。我没看见人。"),TEXT("I checked the floor. Even the ceiling. I couldn't see anyone."),4.759833f},
    {TEXT("塔"),TEXT("天亮后管家带着备用门卡，和我们又来了一趟。"),TEXT("At dawn, the steward let us try again. He'd brought a spare."),4.867750f},
    {TEXT("恋人"),TEXT("塔，快来。站到昨晚那个位置。"),TEXT("Tower, come here. Stand where you stood last night."),3.920708f},
    {TEXT("恋人"),TEXT("看。你看见他们了吗？"),TEXT("Look. Can you see them?"),2.849000f},
    {TEXT("塔"),TEXT("天啊……四具遗体。隔着玻璃，我看不清他们的脸。"),TEXT("Oh God... Four bodies. I couldn't make out their faces."),6.581000f},
    {TEXT("塔"),TEXT("管家把卡翻到反面刷了一下。这一次……把手压下去了。"),TEXT("He turned the card over. This time... the handle went down."),5.980000f},
};
static constexpr Group Arrival={0,8};
static constexpr Group Letter={8,2};
static constexpr Group Press={10,2};
static constexpr Group Luggage={12,2};
static constexpr Group Chart={14,1};
static constexpr Group LoverOne={15,3};
static constexpr Group LoverTwo={18,3};
static constexpr Group LoverThree={21,3};
static constexpr Group TempOne={24,3};
static constexpr Group TempTwo={27,3};
static constexpr Group TempThree={30,3};
static constexpr Group CaptainOne={33,2};
static constexpr Group CaptainTwo={35,2};
static constexpr Group CaptainThree={37,2};
static constexpr Group Scope={39,1};
static constexpr Group Landing={40,3};
static constexpr Group Stay={43,4};
static constexpr Group Missing={47,3};
static constexpr Group Locked={50,2};
static constexpr Group PaneOne={52,1};
static constexpr Group PaneTwo={53,1};
static constexpr Group PaneThree={54,1};
static constexpr Group PaneFour={55,1};
static constexpr Group Return={56,2};
static constexpr Group Empty={58,1};
static constexpr Group Dawn={59,2};
static constexpr Group Four={61,3};
}
