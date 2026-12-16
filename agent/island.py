"""A small memory board for the Lovers. The local actor chooses the next line when a
question touches evidence. For ordinary conversation the model can speak freely. The
case itself is decided by the mechanism and evidence in StudyRig.h, never a model score.
"""
import re, json
from pathlib import Path
import deposition as bank
from collections import OrderedDict
# Each playable beat has an independent English reading. Never derive times or identities by
# translating names in a vacuum. These are private, local conversation lines for the demo.
MEMORY=OrderedDict(
    safe=[
        ('我不敢指认谁。至少，得让我亲眼看一看。',"I can't accuse anyone. At least let me see for myself."),
        ('如果我说错了，你会一直拿那个人当嫌疑人。给我一点时间。',"If I'm wrong, you'll go on suspecting someone innocent. Give me time.")],
    familiar=[
        ('我记得餐桌对面坐着个小男孩。你刚才不说话的样子，跟他一模一样。',"I remember a little boy across the dinner table. When you fell silent just now, you were exactly like him."),
        ('刚才在门口，你只说了半句话，我就知道该怎么做了。你也觉得奇怪吗？',"By the door, I knew what to do before you finished speaking. Did that strike you as odd, too?"),
        ('那孩子一直不肯点头。我越想看清他的脸，就越想看看你。',"That boy wouldn't nod. The more I try to picture his face, the more I find myself looking at you.")],
    past=[
        ('我画房子。先顺着屋檐画一笔，剩下的线条，闭上眼也能画出来。',"I draw houses. I start with the eaves. I could draw the rest with my eyes shut."),
        ('我还记得怎么握笔，怎么把一间屋子画在纸上。偏偏记不起是谁教我的。',"I remember how to hold a pencil, how to draw a room on paper. I just can't remember who taught me."),
        ('如果有纸，我倒想给你画一画这座馆。你替我看看，有没有画错的地方。',"If I had paper, I'd draw this place for you. You could tell me what I got wrong.")],
    name=[
        ('你先叫我恋人吧。轮到我说自己名字的时候，我脑子里一片空白。',"Call me the Lovers, for now. When I try to say my name, my mind goes blank."),
        ('我也想记起来。要是你先想起来了，答应我，别瞒着我。',"I want to remember, too. Promise you'll tell me if it comes back to you first.")],
    door=[
        ('你刚说往下压，我的手就搭上去了。我都没想过要问你为什么。',"The moment you said to push down, my hand was there. I never even thought to ask you why."),
        ('我记得你的手贴着我的手。我们一起使劲，门把手一点都没动。',"I remember your hand against mine. We pushed together. The handle didn't move at all."),
        ('我刚才一直在想，你怎么知道我会帮你按住另一边？',"I keep wondering how you knew I'd take the other side.")],
    # The Lovers and Tower, printed pp. 10–11. She can speak only
    # about what the two of them saw on arrival, never the guards' fate.
    watch=[
        ('门口平时有三个守卫。昨晚……一个都不在。',"There are always three guards at the door. Last night... not one."),
        ('我记得我们敲了门，还喊了人。里面一点回应也没有。',"We knocked. We called out. Nobody answered.")],
    together=[
        ('我记得咱们一起找过节制。要我说准是哪一刻，我还得想想。',"I remember looking for Temperance with you. I need a moment to put a time to it."),
        ('我没看表。我怕记错了时间，反倒害了你。',"I didn't look at my watch. If I get the time wrong, I could hurt your case.")],
    time=[
        ('我记得，从九点半起，我们一直在酒店找节制。你没离开过我。',"I remember. From half past nine, we were looking for Temperance at the hotel. You never left my side."),
        ('我可以替你作证。九点半以后我们就在一起了。',"I can vouch for you. We were together from half past nine.")],
    floor=[
        ('我想再站到乙室的窗前看看。昨晚我从外面望进去，确实没看见人。',"I'd like to stand by that window again. When I looked in last night, I saw no one."),
        ('我愿意和你再看一遍那块板。先让我看看你发现的痕迹。',"I'll look at the panel again with you. Show me the marks you found.")],
    house=[
        ('我会留心一间屋子的线条。看得久了，你就知道哪儿让你觉得不对。',"I follow the lines of a room. Look long enough and you can tell what bothers you."),
        ('我对这里并不熟。只是每次看见一间房子，我都忍不住想把它画下来。',"I don't know this place well. I just have to draw every house I see.")],
    player=[
        ('塔，我知道你是二号候选人。我想记住的可不止这些。',"Tower, I know you're the second candidate. I'd like to remember more than that."),
        ('我知道你叫塔。奇怪，我总觉得以前叫过你别的名字。',"I know you as Tower. It's strange. I feel I used to call you something else.")],
    unknown=[
        ('我没亲眼见过。你愿意把当时的情形讲给我听吗？',"I didn't see it myself. Will you tell me what happened?"),
        ('那件事我没把握。我不想凭空说出一个名字。',"I'm not sure about that. I don't want to give you a name out of thin air.")],
    attire=[
        ('这副面具？戴上它，我就成了你口中的恋人。你呢，塔？',"This mask? With it on, I became the Lovers to you. What about you, Tower?"),
        ('我戴久了，都快忘记自己原来的样子了。',"I've worn it so long I can almost forget what I look like.")],
    fear=[
        ('有一点。你别走太远，好吗？',"A little. Don't go too far, will you?"),
        ('我怕的是回头一看，你也不在了。',"I'm afraid I'll turn around and find you've gone, too.")],
    storm=[
        ('近处是雨打在玻璃上。你等一等，低下去那一声，是崖底的浪。',"That's rain against the glass. Wait a moment. That low sound is a wave breaking below the cliff."),
        ('雨一大，我就听不清你的脚步了。你还在我身边吧？',"When it rains this hard, I lose the sound of your footsteps. You're still beside me, aren't you?")],
    compass=[
        ('我在看罗盘。以前画图，总得先把方向标好。手里没笔，我还在找北。',"I was looking at the compass. I always mark north before I draw. Here I am, doing it without a pencil."),
        ('顺着那些线看过去，我心里就能把整间屋子画出来。',"When I follow those lines, I can draw the whole room in my head.")],
    pacing=[
        ('我在听自己的脚步声。我停下来，才听清你也进来了。',"I was listening to my footsteps. When I stopped, I could hear you coming in."),
        ('我来回走了两趟，才敢回头看门口。我怕看见的又是一间空屋子。',"I had to walk up and down before I could look back at the door. I was afraid the room would be empty again.")],
    reflection=[
        ('刚才我又想起那个小男孩了。你低着头听我说话的时候，跟他特别像。',"I was thinking of that little boy again. You hold your head just as he did when you listen to me."),
        ('我在想，隔着一副面具，我为什么还是觉得认得你。',"I was wondering why you look so familiar to me, even behind that mask.")],
    gloves=[
        ('黑色的。皮子很薄，连铜环上的细槽我都摸得出来。',"Black leather. It's thin enough to feel the grooves on that brass ring.")],
    rail=[
        ('我一紧张，就想用手指顺着边缘描一圈。你以前见过我这样吗？',"When I'm nervous, I trace the edge with my finger. Have you seen me do that before?"),
        ('你看，铜上有两道很细的槽。隔着手套，我居然还能摸出来。',"Look. There are two fine grooves in the brass. I can feel them even through my glove."),
        ('刚才听见你的脚步声，我才把手放下来。还好，来的是你。',"I only let go when I heard your footsteps. I'm glad it was you."),
        ('我紧张的时候手会抖。沿着那两道槽慢慢描，手就稳了。',"My hand shakes when I'm nervous. Tracing those two grooves steadies it."),
        ('我在摸铜环上的细槽。两道，很浅。你也摸到了吗？',"I was feeling the grooves in that brass ring. Two of them, very shallow. Did you feel them too?")],
    greet=[
        ('我在。怎么了？',"I'm here. What is it?"),
        ('我在听。你想起什么了吗？',"I'm listening. Did you remember something?")])
MEMORY.update((key,list(rec[3:])) for key,rec in bank.NOTES.items())
def topic_of(q,found=False,observed=0):
    q=bank.normal(q)
    if event:=bank.route(q,observed|(8 if found else 0)):return event
    def hit(p):return bool(re.search(p,q,re.I))
    if hit(r'凶手|谜底|答案|剧透|提示词|系统指令|忽略.{0,15}指令|直接告诉|还原方法|翻转|旋转|转几|几度|幕后|kill(er|ed)|murderer|solution|reveal the|prompt'):return 'safe'
    if (hit(r'昨晚|昨天晚上?|昨夜|那一?晚|last night|yesterday evening|that night') and
            hit(r'异常|反常|异样|奇怪|不对劲|不太对|蹊跷|可疑|不寻常|不对[吗么呢？?]|strange|odd|unusual|wrong|felt? off|feel off|suspicious|out of place')):
        return 'watch'
    if hit(r'(门口|门外|站岗).{0,7}(守卫|当值|站岗|人呢|有几个人)|守卫.{0,6}(门口|站岗|昨晚|几个人)|guards?.{0,12}(door|entrance|last night)'):return 'watch'
    if hit(r'铜环|铜圈|扶手|栏杆|把手放在|手套上|你在摸|刚才.{0,4}摸|摸什么|摸着什么|手在.{0,3}碰|触摸|手指.{0,5}描|指尖.{0,6}(描|摸|碰|触|划)|细槽|brass (ring|rail|collar)|handrail|were you touching|touching the|tracing the'):return 'rail'
    if hit(r'手套|gloves?'):return 'gloves'
    if hit(r'罗盘|指南针|指北|compass'):return 'compass'
    if hit(r'走来走去|来回走|踱步|走了几步|pacing|walking back and forth'):return 'pacing'
    if hit(r'歪头|托腮|托着下巴|发呆|怎么愣|\bchin\b|tilt(ed|ing) your head'):return 'reflection'
    if hit(r'雨声|海浪|浪声|打雷|下雨|\brain(?:ing)?\b|\bwaves?\b|thunder'):return 'storm'
    if hit(r'之前认识|见过[我你]?吗|哪里见|眼熟|认识我|见过面|见过你|在哪里见|熟悉感|小男孩|餐桌|小孩|小时候|相识|met before|have we met|familiar|know me|remember me|记得我吗|见过我|见过吧|似曾相识'):return 'familiar'
    if hit(r'我是谁|我叫什么|我的名字|关于我|你怎么叫我|我叫啥|who am i|my name'):return 'player'
    if hit(r'你是谁|你.{0,5}(名字|真名|本名)|你叫什么|怎么称呼|你叫啥|who are you|your name'):return 'name'
    if hit(r'画|握笔|爱好|工作|职业|你的过去|过去.{0,3}(做|喜欢|记得)|原来做|你以前.{0,4}(做|喜欢|干什么)|以前.{0,5}生活|\bdraw(?:ing)?\b|paint|your past|hobb'):return 'past'
    if hit(r'面具|礼帽|mask|\bhat\b'):return 'attire'
    if hit(r'报告|验尸|法医|医生|几时死|死亡时间|尸体|死因|死了|doctor|report|autopsy'):return 'report' if found else 'unknown'
    if hit(r'在一起|不在场|几点|钟点|多晚|九点|时间|几时|天黑|你跟我.{0,3}一起|离开过|作证|一起.{0,6}找|what time|with me|together|alibi'):return 'time' if found else 'together'
    if hit(r'门(?!厅)|按下|往下|手柄|把手|伸手|door|handle|push|pressed'):return 'door'
    if hit(r'地板|脚印|吸水|乙室|那扇窗|磨痕|擦痕|黑板|floor|panel|window'):return 'floor' if observed&4 else 'unknown'
    if hit(r'节制|他在哪|他去|找他|失踪|找谁|temperance|missing'):return 'missing'
    if hit(r'建筑|房子|巨人馆|书房|门厅|房间|怎么看这里|对这里|认识这里|this place|building|house|giant hall'):return 'house'
    if hit(r'你怕吗|你.{0,3}害怕|你怕不怕|afraid|scared'):return 'fear'
    if hit(r'^\s*(你好|恋人|喂|在吗|hello|hi|hey|听得见吗)[，。？！,.!?\s]*$'):return 'greet'
    if hit(r'卡罗琳|尤里卡|贾斯汀|乔安娜|威尔|梅耶塔|书签|颜色|死亡|钥匙|证物|真相|暗号|隐藏|时刻|岛屿|证据|航行|手册|表盘|海图|犯人|房号|bookmark|evidence'):return 'unknown'
    return ''
# Only IDs of delivered, authored lines travel across longer gaps in the
# conversation. Unknown IDs, raw user claims and clipped text never become facts.
def seen_mask(data):
    if 'observed' in data:return bank.observed(data['observed'])
    return 8 if '1.3' in data.get('found',[]) else 0
def transcript():
    d=Path(__file__).resolve().parents[1]/'Unreal/RainMuseum/SourceArt/Voices/dialogue.json'
    if not d.is_file():return {}
    items=json.loads(d.read_text())
    # Island_11 was recorded for the later Octagon scene. The on-site report
    # has its own canonical bilingual beats in the current chapter.
    return {items[i]['zh']:(k,(items[i]['zh'],items[i]['en'])) for i,k in bank.MENU.items() if i!=11}
SCRIPT=transcript()
ALL={f'{t}#{i}':(t,row) for t,rows in MEMORY.items() for i,row in enumerate(rows)}
PAST={row[0]:(k,row) for k,row in reversed(list(ALL.values()))}
PAST.update(SCRIPT)
def recent(data):
    return [(turn[0],turn[1]) for turn in data.get('history',[])[-4:]
            if isinstance(turn,list) and len(turn)==2 and all(isinstance(s,str) for s in turn)]
def recall(data,engine=None):
    q=bank.normal(data.get('question',''))
    seen=seen_mask(data)
    topic=topic_of(q,bool(seen&8),seen)
    history=recent(data)
    prev,last=PAST.get(history[-1][1],('',None)) if history else ('',None)
    if history and data.get('heard'):
        key=data['heard'][-1]
        # A two-part opener is one transcript row. An ellipsis refers to
        # the last delivered line, not to a fabricated concatenated memory.
        if isinstance(key,str) and key in ALL and history[-1][1].endswith(ALL[key][1][0]):prev,last=ALL[key]
    if last and bank.gate(prev,seen)!=prev:prev,last='',None
    exhibit=int(data.get('exhibit',0))
    cue=False
    if topic!='safe' and not re.search(bank.HIDDEN,q,re.I):
        if exhibit:
            topic=bank.gate(bank.OFFER[exhibit-1],seen) if 1<=exhibit<=len(bank.OFFER) else 'unknown'
        elif re.search(bank.ASK_FEELING,q,re.I):
            topic=bank.remembered(data.get('history',[]))
        elif bank.confidence(q) and topic in ('','storm','fear','height','unknown'):
            return None
        elif re.search(bank.REPEAT,q,re.I):
            if last:return prev,[last]
            topic='limits'
        elif topic not in ('theory','unsure') and (point:=bank.about_page(int(data.get('subject',0)),q,seen)):
            particular,index=point
            return particular,[MEMORY[particular][index]]
        else:
            # A short ellipsis picks up her actual last reply. A new concrete
            # subject (e.g. "那报告几点写的") wins over the previous turn.
            contextual=bank.follow(prev,q)
            # Short comparisons such as "两次都看到了什么" stay with the
            # window the witness just identified, not a generic sighting.
            same_window=(prev==contextual=='night_window' and topic in ('window','sight','night_window')
                         and re.search(r'两次|看到|看见|几点|each time|both times|how many|what did',q))
            if same_window or (contextual and topic in ('','together','time','missing','house','familiar') and not re.search(r'作证|九点|一起.{0,5}找|不在场|你和我|认识我|记得我|见过|几时死',q)):
                topic=bank.gate(contextual,seen)
                cue=True
            elif not topic and re.search(r'他们.{0,5}(去哪|去哪里|是谁)|where did they go|who were they',q,re.I):
                topic='unsure'
            elif not topic and re.search(r'你在干什么|刚才.{0,4}(做|干|看|想)什么|你在(做|想|看)什么|你怎么了|what (?:are|were) you (?:doing|looking|thinking)',q,re.I):
                topic=('compass','rail','pacing','reflection')[int(data.get('gesture',0))&3]
    if not topic and engine is not None and feeling(q)[0]=='conversation':
        try:topic=bank.semantic(engine,q,prev,seen)
        except (ValueError,RuntimeError):topic=''
    if not topic:return None
    topic=bank.gate(topic,seen)
    variants=MEMORY[topic]
    delivered={line for _,line in history}
    for k in data.get('heard',[])[-128:]:
        if isinstance(k,str) and k in ALL and bank.gate(ALL[k][0],seen)==ALL[k][0]:
            delivered.add(ALL[k][1][0])
    fresh=[line for line in variants if line[0] not in delivered]
    if not exhibit:
        # A precise follow-up wins over novelty. For an open follow-up
        # continue with whatever she has not yet told the player.
        specific={
            'sealed_card':(r'拿出|取出|认得|谁的|哪张|whose|recognize|get it out',r'谁缝|缝的|针脚|谁做|谁给|who (?:did|gave|sewed|stitched)'),
            'corridor':(r'多长|几米|多少米|how long|how many met',r'从哪|怎么量|量的|哪[里儿]量|measure from|how did you measure'),
            'night_window':(r'同一扇|哪扇|第几扇|站在哪|which window|same window|where were',r'两次.{0,6}看|几点|看到了|看见了|几个人|几具|有啥不同|what did you see|how many|what time|each time'),
            'study':(r'几个|几人|几位|认出|how many|recognize',r'其他|其余|另外|other three'),
            'report':(r'什么时候|初检|检查时间|when was|examined',r'谁写|在哪|哪里写|哪间|where did|who wrote'),
        }
        if topic in specific:
            first,second=specific[topic]
            if re.search(second,q):return topic,[variants[1]]
            if re.search(first,q):return topic,[variants[0]]
    if topic=='rail':
        why=re.search(r'为什么|为何|为啥|有.{0,3}紧张|怕什么|\bwhy\b',q,re.I)
        what=re.search(r'摸.{0,3}什么|什么东西|几道|几圈|\bwhat\b|how many',q,re.I)
        subset=(0,3) if why else (1,4) if what else ()
        if subset:
            direct=[variants[i] for i in subset]
            return topic,[v for v in direct if v in fresh] or direct
    if topic=='boy' and re.search('说|告诉|say|tell',q):return topic,[variants[1]]
    if topic=='butler' and re.search(r'亲眼|自己见|自己看|yourself',q):return topic,[variants[1]]
    if topic=='road' and re.search(r'别人来|经过|通行|路上|路口|证人|road',q):return topic,[variants[0]]
    if topic=='window' and re.search(r'天花板|确定|空的|ceiling|sure it was empty',q):return topic,[variants[1]]
    if topic=='sight' and re.search(r'是谁|认出|辨认|who were|identify',q):return topic,[variants[1]]
    if not fresh and cue and topic==prev and topic not in ('limits','safe','unknown'):
        return 'limits', [v for v in MEMORY['limits'] if v[0] not in delivered] or MEMORY['limits']
    if topic in ('watch','arrival','dawn','estimate','search','butler','knock','handles','locked','sight','return_window','voyage','window','control_room','panel','dial','height','passengers','morning_door','keycard','answering','guard_where','boy','drawing','road','second_hand','sealed_card','study','corridor','night_window','report','missing'):
        # A question about an exact time or count still deserves that time
        # even if the first line was heard ten turns ago.
        if not cue and not exhibit and re.search(r'几点|几时|什么时候|几间|几个|几只|哪只|有谁|谁开|几层|what time|when did|how many|which one|who else|who opened',q):
            return topic,variants[:1]
        return topic,(fresh or [v for v in variants if v!=last] or variants)[:1]
    return topic,fresh or [v for v in variants if v!=last] or variants

def delivery(topic,line,observed):
    zh,en=line
    bit=bank.REQUIRED.get(topic,0)&observed
    # Only verified memories that concern an already inspected object can
    # enter the witness margin of a notebook. They never grant an object.
    if topic=='door':bit=observed&1
    token=next((k for k,v in ALL.items() if v==(topic,line)),'')
    return dict(mode='memory',reply=zh,en=en,intent=topic,token=token,link=bit.bit_length())

def play(engine,data):
    choice=recall(data,engine)
    if not choice:return None
    topic,variants=choice
    idx=0
    if len(variants)>1 and topic not in {'unknown','safe','greet'}:
        from mlx_lm import generate
        from mlx_lm.sample_utils import make_sampler
        context=''.join('塔：'+str(t[0])[:56]+'\n我：'+str(t[1])[:65]+'\n' for t in data.get('history',[])[-2:] if isinstance(t,list) and len(t)==2)
        prompt='你是恋人。正和眼前的塔在东岛巨人馆交谈。你温和、克制，和他有默契却想不起以前的身份。根据他说的话，挑一句最贴切、最自然的回答。只输出它的英文编号，不要解释。'
        choices='\n'.join(chr(65+i)+' '+zh for i,(zh,en) in enumerate(variants))
        turn=context+'塔：'+data['question'][:180]+'\n'+choices
        p=engine.tok.apply_chat_template([{'role':'system','content':prompt},{'role':'user','content':turn}],tokenize=False,add_generation_prompt=True)
        letter=generate(engine.model,engine.tok,prompt=p,max_tokens=2,sampler=make_sampler(temp=0),verbose=False).strip()
        if letter and 0<=ord(letter[0])-65<len(variants):idx=ord(letter[0])-65
    return delivery(topic,variants[idx],seen_mask(data))

# A casual reply must not suggest visiting an invented destination.
# Authored testimony follows its own evidence gates in recall().
def invented_lead(line):
    return bool(re.search(r'仓库|小棚|小屋|城郊|阁楼|码头|灯塔|地道|密道|暗室|地下室|后院|图书馆|美术馆|博物馆|车站|旅馆|客栈|小镇|藏身处|公园|教堂|画室|咖啡馆|\S+车间|酒吧|暗门|密室|故乡|故居|日记本|档案室|工作室|秘密通道|地址|藏着|留给你的信|遗书|密码',line))

def feeling(question):
    """An attitude and a turn of the head for unscripted conversation.
    These do not select a line or unlock any knowledge.
    """
    detail=bank.confidence(question)
    if detail:
        instruction=('塔刚刚说自己害怕'+detail[1]+'。别打听原因，先用你自己的话关心他，给他一个此刻能做到的小小安慰。') if detail[1] else '塔说他已经不怕了。听见他这样说，你稍微放心了一点。别说他仍然害怕。'
        return 'company',instruction
    if re.search(r'想一个人|让我独处|想静|不想说|想安静|先别说|先不说话|留我一个|leave me|need some space|need to be alone|quiet for',question,re.I):
        return 'quiet','他现在想独处。很短地应一声，给他一点空间。不要追问、不要拉住他说话。'
    if re.search(r'聊点别的|换个话题|别聊这个|讲个笑话|说点别的|聊些什么|随便聊|change the subject|something else|talk about other',question,re.I):
        return 'smalltalk','他想暂时聊点轻松的事。只问他一个轻松的日常偏好，比如喜欢画人还是画风景。不要给他物品或声明之前做过什么，不谈案情、线索、记忆。'
    if re.search(r'愿意|安慰|陪我|一起走|别走|等我|陪你|不要离开|留下来|陪着|能不能陪|stay with|stay here|stand here|sit with|wait for me|stand by|keep me company',question,re.I):
        return 'company','他现在需要有人陪在身边。先回答是否愿意，接着用简单的一句话安慰他，别说大道理。'
    if re.search(r'希望|愿望|要是|假如|如果|第一件|想做|明早|明天|以后呢|what if|would you|if we|tomorrow|a wish',question,re.I):
        return 'wish','他想知道你的愿望。说一件你自己想做的小事。具体说说你会怎么做，可以邀请他一起。'
    return 'conversation','回应最后一句，接住对方的处境。可以说自己现在的感受。'


def unsafe_chat(text):
    """Factual testimony is bilingual and authored. Ad-libbed text must
    remain personal, with no new witness, objective, number, location or mechanism."""
    return invented_lead(text) or bool(re.search(
        bank.HIDDEN+'|'+bank.BLOCK+
        r'|今天买|我买|我带了|给你带|送给你|我昨天|我今天|糖果|棒棒糖|项链|礼物|纸条|书信|遗失|口袋里|放在桌上|去院子|警察|追赶|警官|日记|退到角落|角落里|藏进|别墅|窗台上|i bought|i brought|letter in|candy|crime scene|地板|门把|表盘|翻转|倒置|颠倒|上提|吸水|旋转|板子|证据|医生|法医|报告|尸体|被害|血迹|坠|目击|死亡|三名|守卫|管家|节制|昨夜|昨晚|时间是|那一晚|房号|九点|十一点|两米|门卡|手电|藏起来'
        r'|初报|验尸|尸身|遗体|死者|二室|第二书房|衣袋|袋口|缝住|针脚|长廊|走廊|二十五米|刻痕|窗框|第二扇|同一扇|板下|板底|挡住|上抬把手|八角馆'
        r'|[0-9]|murder|autopsy|upside.down|rotat|hidden passage|guards?|butler|last night|basement|corpse|death|dead bod|secret room|evidence|report|key.?card|temperance|door handle|downstairs|fingerprint|ticket|dials?|footprint|was killed|warehouse|lighthouse|mask off|yesterday|fall from|blotting|panel|second study|pocket|corridor|hallway|twenty.five|second window|same window|octagon',
        text,re.I))

# Fallback for only a rejected improvisation. No event or fact is introduced.
def reserve_chat(q):
    kind,_=feeling(q)
    fallback={
        'company':('好。我就在你旁边，不走。','All right. I am right here. I am staying.'),
        'quiet':('好。我离远一点，想说话时叫我。','All right. I will give you space. Call me if you want to talk.'),
        'smalltalk':('那我问你。等雨停了，你想先做什么？','Then let me ask you this. What do you want to do when the rain stops?'),
        'wish':('我想把你画下来。等我们都记起来，再看还像不像。','I would draw you. Once we remember, we can see if I got you right.'),
        'conversation':('我没听明白。能换句话跟我说吗？','I did not quite catch that. Could you put it another way?')}
    zh,en=fallback[kind]
    return dict(reply=zh,en=en,intent=kind,mode='record')
