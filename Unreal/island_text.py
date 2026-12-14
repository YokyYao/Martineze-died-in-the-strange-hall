"""Scripted exchanges for the native opening. Here and in the live service, 2 is Tower."""
lines=[
('你在看什么？','What are you looking at?'),
('门。你刚才伸手的时候，我也伸了手。','The door. When you reached for it, so did I.'),
('你好像很熟悉这座馆。','You seem to know this place.'),
('我喜欢画房子。有些线条，闭上眼也能画出来。',"I like drawing houses. Some lines I could draw with my eyes shut."),
('我们以前见过吗？','Have we met before?'),
('我记得一个小男孩，坐在餐桌对面。你刚才就像他。','I remember a boy across the dinner table. You looked just like him then.'),
('还记得昨晚的门吗？','Do you remember the door last night?'),
('你说往下压。我把手放在你旁边，一起使劲。','You said to push down. I put my hand next to yours, and we pushed together.'),
('你一直跟我在一起吗？','Were you with me the whole time?'),
('从九点半起，我们就在找节制。你没离开过我。','We started looking for Temperance at half past nine. You never left my side.'),
('你相信报告上的时间吗？','Do you trust the time on this report?'),
('我只知道，医生见到他的时候，我们已经回到八角馆了。','All I know is, we were back at the Octagon when the doctor saw him.'),
('再说一次，好吗？','Will you say that again?'),
('有件事，我一直想问你。','There is something I have wanted to ask you.'),
('我得亲眼看看才知道。你能陪我一起去吗？','I need to see for myself. Will you come with me?'),
('我连谁教我握笔都想不起来了。','I cannot even remember who taught me to hold a pencil.'),
('刚才我说画房子的事，你还记得吗？','Do you remember what I said about drawing houses?'),
('我以为只有我觉得眼熟。','I thought I was the only one who felt that way.'),
('我在听，塔。','I am listening, Tower.'),
('先让我想一想。','Give me a moment to think.'),
# When a subject has been raised, the next question can pick up the witness's last words.
('你也在怕？','Are you frightened, too?'),
('嘘。你听。我总觉得，还有人会从里面应一声。',"Shh. Listen. I keep expecting someone to answer from the other side."),
('这间屋子，你先画哪儿？','Where would you start in this room?'),
('窗。光从哪儿进来，纸上就得把哪儿留白。',"The window. Wherever the light comes in, I leave the paper bare."),
('那男孩哪儿像我？','What did you see in me?'),
('你刚才低着头，想说话，又忍住了。他也这样。',"You looked down. You were about to say something, but you held back. He used to do that."),
('后来你跟他说了什么？','What did you say to him?'),
('我说，我们等你。就算你最后一个举手，你那一票也算数。',"I said, we can wait. Even if your hand goes up last, your vote still counts."),
('那时候你在听什么？','What were you listening for?'),
('他的脚步。你不敲了以后，我还把耳朵贴在门上听了好一会儿。',"His footsteps. Long after you stopped knocking, I had my ear against that door."),
('从窗外能看得清吗？','Could you see through the window?'),
('我把手电贴着玻璃，从地上一直照到天花板。后来我又折回去看了一次。',"I held the torch to the glass. I checked from floor to ceiling. Then I went back for a second look."),
('为什么要折回去？','Why did you go back?'),
('还记得吗？节制说他想住那间房。我想，他也许躲在那儿。',"Remember how Temperance wanted to stay in that room? I thought he might be hiding there."),
('上船时你站在哪儿？','Where were you on the boat?'),
('本来在甲板上。太阳从帽檐底下照进来，晃得我睁不开眼，我只好躲进船舱。',"On deck, at first. Sunlight got under the brim of my hat. I could barely see, so I went below."),
('船舱里还有谁？','Who else was down there?'),
('你，还有节制。那时候我连你们的名字都不知道，只认得面具。',"You and Temperance. I didn't know your names then. I only knew your masks."),
('你觉得我看漏了什么？','What have I missed?'),
('我想把那晚的事从头讲一遍。你先听，讲错了就打断我。',"Let me go through that night again. Listen, and stop me if I get anything wrong."),
# On the cable approaching East Island. The four lines precede the knock on the locked door.
('你觉得节制在里面吗？','Do you think Temperance is in there?'),
('他说他想住在这儿。我还以为他在开玩笑。','He said he wanted to live here. I thought he was joking.'),
('门口的守卫呢？','Where are the guards?'),
('一个人都没有。把手电给我。',"There's no one there. Give me the torch."),
# The menu takes its first personal question from the last gesture the witness actually made.
('你在找什么？','What are you looking for?'),
('北。我画房子，总得先在纸角画一支指北的箭头。手里没笔，还改不了。',"North. When I draw a house, I mark north in the corner. I still do it, even without a pencil."),
('你刚才在摸什么？','What were you touching just now?'),
('铜环上有两道细槽。我一紧张，手指就忍不住顺着它们走。',"Two little grooves in the brass. When I get nervous, I trace them with my finger."),
('怎么来回走了这么久？','Why do you keep pacing?'),
('我听见另一双脚步了。停下来，才听出来是你。',"I heard a second pair of footsteps. When I stopped, I knew it was you."),
('刚才想起什么了？','Did something come back to you?'),
('你刚才低着头的样子，让我想起餐桌对面的那个男孩。',"The way you bowed your head reminded me of that boy across the dinner table."),
('塔？我还以为是节制。','Tower? I thought it was Temperance.')
]

def script():
    for i,(zh,en) in enumerate(lines):
        who='2' if (i<12 or 20<=i<52) and i%2==0 else '1'
        yield dict(zh=zh,en=en,speaker=who,tag=f'Island_{i:02d}')
