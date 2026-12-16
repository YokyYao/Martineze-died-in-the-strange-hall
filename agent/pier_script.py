"""Current bilingual script. 66 is Tower speaking after the captain in audio clip 6.
Numbers are fixed by passage saves and the existing animation tracks.
"""
INTRO={
 0:('塔',[
  ("I never wanted to sail these waters again.", "我再也不想回这片海了。"),
  ("Then Martinez told the world his secret.", "直到马丁内斯向全世界公开了他的秘密。")]),
 1:('马丁内斯',[
  ("My Book of Wonders shows me the future.", "我从《惊奇之卷》里看见未来。"),
  ("I've invited nine of you. One will inherit it.", "我请来了九位。其中一位会继承它。")]),
 2:('塔',[("I'm with the Resistance.", "我是反抗军的人。")]),
 3:('塔',[
  ("If I knew a town would fall tomorrow,", "要是知道明天哪座城会沦陷，"),
  ("I could get people out today.", "今天我就能带人撤出来。")]),
 4:('管家',[("You're Tower, right? Here, take this.", "您是「塔」吧？这个给您。")]),
 5:('管家',[("If you need anything, just show them that bookmark.", "需要帮忙，就给岛上的管家看这枚书签。")]),
 6:('船长',[
  ("Four for South Island. Two for West.", "南岛四位，西岛两位。"),
  ("Tower, the Lovers, Temperance!", "塔、恋人、节制！"),
  ("East Island. You're with me.", "去东岛，跟我来。")]),
 66:('塔',[
  ("Martinez hid the book in the Hall of Wonders.", "马丁内斯把书藏在了惊奇馆。"),
  ("Where exactly? He'd left us a clue in Giant Hall.", "惊奇馆在哪儿？他在巨人馆留了条线索。")]),
 7:('恋人',[("Tower, be honest. Does this look like a pier?", "塔，说实话，能看出我画的是码头吗？")])
}
# This line was recorded but removed from the gallery edit.
# The player now sees the headline and hears the announcement directly.
CUT_LINES=((0,1),)
# No actor can claim to have seen who arrived on another island.
CABIN={
 10:("The man who knew tomorrow. Martinez again.", "「预知明天的人」……又是马丁内斯。"),
 11:("Wait. East Island archives sealed? That's where we're headed.", "等等，「东岛档案封存」？咱们正往那儿去呢。"),
 12:("A note in the lining. Find the other member of our group.", "衬里缝着张纸条。「找到另一名同志。」"),
 13:("So one of the others is with the Resistance. Which one?", "候选人里还有个反抗军的人。会是谁？"),
 14:("An hour to East Island. To change boats, we'd have to go back to Central.", "去东岛要一小时。想换船，得先回中心岛。"),
 15:("That line there? I thought it was a boat.", "你指这条线？我还以为是条船。"),
 16:("It was a pier till we hit that wave.", "刚才那道浪打来之前，还是座码头呢。"),
 17:("Lend me your bookmark. I need a ruler.", "借我用用你的书签。正好缺把尺。"),
 18:("That's the pier we left. Why draw it?", "是刚才那个码头吧？怎么想起画它了？"),
 19:("I thought I knew it by heart.", "我以为自己记得一清二楚。"),
 20:("Then I closed my eyes and couldn't remember which way it bent.", "可一闭上眼，就想不起它往哪边拐了。"),
 21:("I know that pier. Do I know you?", "码头我认得。咱俩……也见过吗？"),
 22:("You look familiar, too.", "我也觉得你眼熟。"),
 23:("I nearly told you my name just now.", "刚才差点就把真名告诉你了。"),
 24:("Looking for Giant Hall, Temperance?", "节制，在找巨人馆？"),
 25:("The cable car, actually. Somewhere along that cliff.", "我在找缆车。应该就在那段峭壁上。"),
 26:("I hear it's the only way up.", "听说上去就这一条路。"),
 27:("If the book were yours, what would you ask it?", "书要是归你，你想问它什么？"),
 28:("There's one date I'd look up. Then I'd shut the book.", "我只想查一个日子。看完就合上。"),
 29:("At least, that's what I tell myself.", "至少，我是这么劝自己的。"),
 30:("You all right? Seasick?", "不舒服？晕船了？"),
 31:("It's not the boat. I haven't slept in two nights.", "跟船没关系。我两晚没合眼了。"),
 32:("Must be quiet up there.", "那上头，总该清静点吧。"),
 33:("How long's the crossing, Captain?", "船长，这趟船要开多久？"),
 34:("An hour, pier to pier. You can set your watch by it.", "码头到码头，正好一小时。拿它对表都行。"),
 35:("Who'd build an archive halfway up a cliff?", "谁会把档案馆修在峭壁上？"),
 36:("Used to be a fort. They turned all eight halls into archives. Only the fourth's left.", "以前是座要塞。后来八座馆都存了档案，现在只剩第四馆了。"),
 37:("How do we get to the door from the cable car?", "下了缆车，怎么到门口？"),
 38:("Step straight out onto the iron walkway. It's bolted to the rock.", "出站就是铁廊。支架直接打进了岩壁里。"),
 39:("Four windows. The walkway runs right under them.", "四扇窗。铁廊正好从窗下经过。"),
 40:("Sixty metres above the sea. That's Giant Hall.", "离海面六十米。那就是巨人馆。"),
 41:("Three guards. Who are they expecting?", "三个守卫。他们在等谁？"),
 42:("The one by the lamp waved us through.", "灯下那位朝我们招了招手，示意我们进去。"),
 44:("The steward said we'd have to stay at the hotel. He kept the spare and gave Temperance our key card. Martinez's orders.", "管家告诉我们，得回酒店过夜。他留着备用卡，把我们的门卡交给了节制。马丁内斯的吩咐。"),
 45:("Swipe this side to lock it. And this side to get back in?", "刷正面上锁。再刷反面就能进门？"),
 47:("He missed breakfast. At nine thirty that night, the Lovers and I started looking for him. At eleven, the steward said he'd been out since the night before.", "早饭没见到他。那晚九点半，我和恋人开始在酒店找他。十一点，管家说他前一晚出去就没回来。"),
 48:("He's got our card. Tower, what if he's still up there?", "我们的门卡在他手里。塔，万一他还在馆里呢？"),
 49:("Wait. Where are the guards? There were three of them.", "等等。守卫呢？那天明明有三个人。"),
 51:("Let's try the windows. All four of them.", "咱们去看窗户。四扇都得查。"),
 52:("Just the light on the glass. No one at the desk.", "是玻璃上的反光。桌前没人。"),
 53:("That's the room he wanted. Where is he?", "他当时想住的就是这间。人呢？"),
 56:("That's all four. Where could he be?", "四扇都看过了。他能去哪儿？"),
 58:("I checked the floor. Even the ceiling. I couldn't see anyone.", "地面看过了，连天花板也看过了。我没看见人。"),
 60:("Tower, come here. Stand where you stood last night.", "塔，快来。站到昨晚那个位置。"),
 61:("Look. Can you see them?", "看。你看见他们了吗？"),
}
def line(i):
    return ' '.join(e for e,c in INTRO[i][1]) if i in INTRO else CABIN[i][0]
# Unchanged recordings kept for the playable visit.
RETAINED={
 8:('Mr. Tower. Nine guests, one heir.', '塔先生。九位来客，一位继承人。'),
 9:('Keep your mask on. Leave your name ashore. Martinez.', '请戴好面具。把名字留在岸上。马丁内斯。'),
 43:("This is the one. Think they'd let me stay here tonight?", '就这间。他们能让我在这儿住一晚吗？'),
 46:('Wake me for breakfast, will you?', '明早记得叫我吃饭，好吗？'),
 50:('Neither handle moves. Temperance? Hey! Can you hear me?', '两个把手都压不动。节制？喂！听得见吗？'),
 54:("That scratch... I've seen it before.", '这道划痕……我见过。'),
 55:('Nothing. Not even a shadow by the shelves.', '没有。书架边连个影子都没有。'),
 57:('Hang on. The one just left of the door. I want another look.', '等一下。门左边那扇窗，我想再看一眼。'),
 59:("At dawn, the steward let us try again. He'd brought a spare.", '天亮后管家带着备用门卡，和我们又来了一趟。'),
 62:("Oh God... Four bodies. I couldn't make out their faces.", '天啊……四具遗体。隔着玻璃，我看不清他们的脸。'),
 63:('He turned the card over. This time... the handle went down.', '管家把卡翻到反面刷了一下。这一次……把手压下去了。')
}
