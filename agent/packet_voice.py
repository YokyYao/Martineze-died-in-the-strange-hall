"""Historical all-local reading session for the crossing, before the current opening.
For the live story see pier_script.py and the cooked timing table PacketLines.inl.
The game and the package script read the baked files and do not run this exporter.
"""
from pathlib import Path
import hashlib,json,os,wave
os.environ.update(HF_HUB_OFFLINE='1',TRANSFORMERS_OFFLINE='1',TOKENIZERS_PARALLELISM='false')
import numpy as np
import booth
from voice_keys import voice_frames
root=Path(__file__).resolve().parents[1]
cache=root/'tmp/studio/source'
dest=root/'Unreal/RainMuseum/Content/Archive/Recall'
cast={
'M':('马丁内斯','uncle_fu','A man in his sixties speaking privately, in a husky, steady, low voice, with a twinge of regret. Spoken English. Soft, real and intimate.'),
'B':('管家','dylan','You are by the door greeting one guest. Very natural English, good-natured but a little distracted, low, friendly, a quick reminder.'),
'T':('塔','ryan','Understated spoken English. Young adult man, low and warm with a slightly husky edge. Speaking naturally and directly to one friend within arm’s reach.'),
'L':('恋人','vivian','Natural spoken English. A young adult artist sharing a private joke, warm and conversational. Speaking directly to one person nearby.'),
'P':('节制','aiden','A tired young man, rubbing his eyes. Start matter-of-factly, then a dry little joke to the friend next to you. Relaxed, natural and fluid, at a normal speaking pace.'),
'C':('船长','eric','English. A weathered older ferry captain, giving a casual, slightly gruff reply over his shoulder without looking away from the water. Speak fluidly, low and unhurried.')}
script="""
Arrival
M|I knew when those ships would sink. I even knew the hour.|那些船会在哪天沉没，我事先就知道。甚至，连几点都知道。
M|A book told me. Now one of you must take my place.|是一本书告诉我的。现在，你们中得有一个人接替我。
T|Nine invitations. Mine came with a ticket back to a place I'd hoped to forget.|九封请柬。我的信里夹着张船票，要送我回到那个一直想忘掉的地方。
T|At the Octagon on Central Island, I nearly told the steward my real name.|在中心岛的八角馆前，我差点把真名告诉了管家。
B|You're Tower, right? Here, take this.|你是「塔」吧？喏，接着。
B|If you need anything, just show them that bookmark.|到了岛上，有什么需要，亮一下这枚书签就行。
T|Nine people came ashore. Only three of us sailed east.|上岛时我们有九个人。坐上东行客船的，只有三个。
L|Tower? Does that look like a pier to you?|塔，你看，画得像码头吗？
Letter
T|Mr. Tower. Nine guests, one heir.|塔先生。九位来客，一位继承人。
T|Keep your mask on. Leave your name ashore. Martinez.|请戴好面具。把名字留在岸上。马丁内斯。
Press
T|They used to print his predictions on the front page.|他的预言，过去总是登在头版。
T|And down here, barely a line. They've sealed the East Island archives.|东岛档案馆被封了。居然只在最底下提了这么一行。
Luggage
T|Someone's sewn a note into the lining. It's from home.|有人在内衬里缝了张字条。是家里捎来的。
T|One of the others is on my side. If only I knew which one.|这些人里有个是自己人。要是知道是谁就好了。
Chart
T|An hour to each island. You have to come back to the centre to change boats.|从中心岛到每座岛都要一小时。去别的岛，还得先回中心岛换船。
LoverOne
T|That line there? I was going to say a boat.|你指这条线？我还想说是条船呢。
L|Oh, that's cruel. It was straight before that last wave.|你可真坏。刚才那道浪打过来之前，它还是直的呢。
L|Lend me your bookmark next time. I could use a ruler.|下次把你的书签借我吧。正缺把直尺呢。
LoverTwo
T|There's something about the way you draw boats. Have we met?|你画船的样子让我想起一个人。我们见过吗？
L|I used to draw them for a little boy who lived by the sea.|我小时候常给一个住在海边的男孩画船。
L|He always asked for one more sail. Funny, I'd forgotten that.|他总要我再添一面帆。真奇怪，我都快忘了。
LoverThree
T|Did you try showing the steward your bookmark?|你试过把书签给管家看吗？
L|I did. I asked him for a pencil, and he brought me two.|试过啊。我要了一支铅笔，他却给我拿了两支。
L|He said the first one would roll overboard. He nearly got that right.|他说头一支会滚到海里去。差点就让他说中了。
TempOne
T|Temperance? What are you looking at out there?|节制，你在看什么呢？
P|I was counting windows. Four. Reckon they'd let me sleep in there?|我在数窗户。四扇。你说，他们肯让我在那儿睡一觉吗？
P|Two nights now, and I haven't slept a wink.|整整两晚，我都没合过眼。
TempTwo
T|Say you got the book. What would you look up first?|假如书归你了，你头一件想查什么？
P|One date. Then I'd shut it before I saw anything else.|一个日子。看完就把书合上，别的什么都不看。
P|You might have to make me put it down.|到时候，可能还得你帮我把书拿走。
TempThree
T|You've had your hand on that pocket since we left.|从离岸起，你就一直按着那个口袋。
P|My bookmark. Mum used to sew my pockets shut before a voyage.|书签在里头。以前每次出海，母亲都会把我的口袋缝起来。
P|Said it stopped the good luck slipping out.|她说，这样好运就不会溜走。
CaptainOne
T|How long till we reach East Island, Captain?|船长，还要多久到东岛？
C|An hour, pier to pier. Watch for the cable car. You'll see that first.|码头到码头，一小时。留心看缆车。先露出来的是它。
CaptainTwo
T|Who puts a library halfway up a cliff?|谁会在半山崖上修座藏书室？
C|Used to be a fort. Eight halls along that cliff. Only the fourth is left.|以前是座要塞。沿崖建了八座馆。如今只剩第四座。
CaptainThree
T|How does anyone get outside those windows?|人能走到那些窗户外面吗？
C|See the iron walkway? Starts at the cable station. Bolted right into the rock.|瞧见那条铁廊了吗？从缆车站一直伸过去，支架就锚在岩壁上。
Scope
T|Four windows, one door. That walkway runs past all of them.|四扇窗，一道门。那条窄廊从窗前一直通到门口。
Landing
T|The last of the Giant Halls. Sixty metres above the water.|最后一座巨人馆。悬在海面上方六十米。
L|There. On the left. He's already picked out a room.|瞧，左边。节制已经选好房间了。
T|The steward let us in for a look around.|管家开了门，带我们进去参观。
Stay
P|This one. Would they let me stay the night here?|就这间。他们能让我在这儿住一晚吗？
T|No running water. No power. The steward says we have to sleep at the hotel.|没水，没电。管家说我们只能回酒店住。
P|Then I'll keep the key. Front to lock it. Back to open it.|那我来保管门卡。正面上锁，反面开锁。
P|Wake me for breakfast, will you?|明早叫我起来吃饭，好吗？
Missing
T|By the second evening, nobody had seen Temperance since the night before.|到了第二天晚上，才知道从昨夜起就没人见过节制。
L|He took the only card. What if he's still up there?|他带走了唯一的门卡。万一他还在馆里呢？
T|The three guards were gone too.|平日站岗的三个守卫也都不见了。
Locked
T|Neither handle will go down. Temperance? Can you hear me?|两个把手都压不动。节制？你听得见吗？
L|Let's check the windows. I'll take your left.|去窗边一起看。我站你左边。
PaneOne
T|A lamp in the bookcase. Nobody by the desk.|书架里嵌着灯。桌边没人。
PaneTwo
T|Second window. This should be his. Where is he?|第二扇。应该就是他那间。人呢？
PaneThree
T|That scratch on the frame. I remember it.|窗框上这道划痕，我记得。
PaneFour
T|Nothing. Not even a shadow by the shelves.|什么也没有。书架边连个影子都没有。
Return
L|We checked all four. Where could he be?|四扇都看过了。他能去哪儿？
T|Wait. Let me go back to the one just left of the door.|等等。我想回大门左边第一扇，再看一次。
Empty
T|I checked the floor. The ceiling too. The room was empty.|地板，连同天花板，我都照过。屋里没人。
Dawn
T|At dawn, the steward came back with a spare card.|第三天清晨，管家带来了备用门卡。
L|Tower. Come back to where you stood last night.|塔。快回到你昨晚站的地方。
Four
L|Look. Can you see them now?|看。你现在看见了吗？
T|Four bodies. I couldn't tell who they were through the glass.|四具遗体。隔着玻璃，我认不出他们。
T|The steward swiped his card. This time the handles moved.|管家刷了门卡。这次，把手能压下去了。
"""
# Keep the casting separate from the delivery. A named speaker owns one
# identity across every cue, including the steward at the Octagon.
DIRECTIONS={
 1:'A short, tired admission, then a small, grave change of tone on "one of you".',
 2:'Like remembering the letter to yourself. A pause after invitations, then one flowing sentence. Regret at the end.',
 3:'Remembering an awkward moment. Underplay the first half, let a hint of an embarrassed smile into your voice on "nearly".',
 5:'A little quieter, leaning in as the guest takes the bookmark. Speak in one breath, in passing.',
 6:'Private observation to yourself, soft and troubled. Stress three, not east.',
 7:'The boat just rocked and the drawing went wrong. A quick, playful question to catch his eye, genuinely wondering. Friendly and close.',
 8:'Reading an odd note to yourself, curious. Let Mr Tower come out with a hint of disbelief.',
 9:'Quietly reading to yourself. Emphasize name, then the signature separately, thoughtfully.',
 10:'You can barely believe it, an aside to yourself.',
 11:'Catching sight of a tiny footnote. A soft surprise turning to unease.',
 12:'Just discovered a note. Low, cautious, then a little relief and surprise.',
 13:'Private thought, unsettled, hesitating briefly before the last few words.',
 14:'Under your breath, reading a chart to yourself as the detail dawns on you.',
 15:'Good-natured teasing. A genuine question, then the start of a smile as you say boat. Easy conversational speed.',
 16:'Almost laughing, pretending to be hurt. Answer quickly with a bright playful little protest, light stress on straight.',
 17:'Smile and tease him, as if you have just had an idea. Quick, confidential.',
 18:'Your smile fading as you begin to recognise her. Ask very gently and sincerely.',
 19:'Fond, unexpectedly shy, smiling at a memory, lower your voice slightly.',
 20:'A fond smile that fades, quietly startled at the memory on the last words.',
 21:'Curious. Testing the promise and looking down at her pencils.',
 22:'A soft affirmative and a smile at the absurdity of it. Stress two.',
 23:'Slight laugh in the voice, falling to an amused aside. Brisk.',
 24:'Addressing someone distracted by the view. Call his name gently then ask with real interest.',
 26:'Tired confession to someone standing next to you. Very close and weary, voice trails down at wink.',
 27:'Casual question, half serious, a wry hint of curiosity.',
 28:'Drop the joke. A moment of real sadness, in a very low voice. One short certain answer, then a hurried explanation.',
 29:'A rueful half-smile, asking your friend for a small favour.',
 30:'Noticing a tiny detail. Worried, close and gentle.',
 31:'One quick reassurance then a very personal recollection. Smile gently, like an old memory.',
 32:'A tender, private memory of your mother, a little sad, one quiet breath.',
 33:'A courteous quick question. Looking past the captain as you ask.',
 34:'Practical and used to this question. A slight lift when giving the tip.',
 35:'Amused disbelief, looking at a very strange building.',
 36:'Local knowledge you grew up with. Very familiar, personal, clipped at the end.',
 37:'Mild disbelief, asking the captain who is next to you.',
 38:'Pointing out a real landmark. Speak naturally, with a little pride at the end.',
 39:'Speak quietly to yourself. Something suddenly adds up as you look through the glass.'}
# Recorded and reviewed takes. The defaults are stable for each individual text.
PICKS={0:(342,.79),4:(993,.828),25:(113,.815)}
def finish(x,who,n):
    from scipy.signal import butter,sosfilt
    x=x.astype('f8')
    # Remove flat generated pauses without cutting breaths or final consonants.
    t=int(len(x)//240)
    rms=np.sqrt(np.mean(x[:t*240].reshape(-1,240)**2,axis=1))
    quiet=rms<max(.00054,np.percentile(rms,94)*.012)
    spans=np.diff(np.r_[0,quiet,0].astype(int))
    for lo,hi in reversed(list(zip(np.where(spans==1)[0],np.where(spans==-1)[0]))):
        keep=(40 if n<4 else 27) if n<47 else 39
        if hi-lo<=keep+5:continue
        a=(lo+keep//2)*240;b=a+(hi-lo-keep)*240
        k=148;fade=np.linspace(0.,1.,k)
        x=np.r_[x[:a],x[a:a+k]*(1-fade)+x[b:b+k]*fade,x[b+k:]]
    x=sosfilt(butter(2,72 if who=='L' else 56,'highpass',fs=24000,output='sos'),x)
    # Subtle low mid and gentle top roll-off, no stereo doubler, comb filter or
    # convolution on speech. Keep the centre image still when the camera cuts.
    x+=.08*sosfilt(butter(1,(135,374),'bandpass',fs=24000,output='sos'),x)
    x-=.155*sosfilt(butter(1,4770,'highpass',fs=24000,output='sos'),x)
    x=sosfilt(butter(2,10100,'lowpass',fs=24000,output='sos'),x)
    e=np.sqrt(np.mean(x[:len(x)//600*600].reshape(-1,600)**2,axis=1))
    active=e[e>np.percentile(e,96)*.10]
    target={'M':.117,'T':.119,'B':.114,'L':.104,'C':.124,'P':.122}[who]
    x*=min(2.4,target/np.sqrt(np.mean(active**2)))
    x=.92*np.tanh(x/.92)
    x[:240]*=np.linspace(0.,1.,240);x[-768:]*=np.linspace(1.,0.,768)
    return x

def direction(n,who,key):
    label,voice,base=cast[who]
    mood=DIRECTIONS.get(n,'')
    if n>=40:
        if key in ('Missing','Dawn','Return','Empty','Four','Locked','PaneOne','PaneTwo','PaneThree','PaneFour'):
            mood='Speak very quietly, unsteady and worried. Address the person beside you, afraid you may be overheard. Quick, low, tight with fear.'
            if n in (50,60,61):mood='In sudden fear, a quick, breathless urgent call, eyes fixed on the window. Personal, not an announcement.'
            if n in (58,62):mood='Stunned, as if the air has gone out of you. Barely able to say what you see. Through gritted teeth.'
        elif key=='Stay':mood='Sleepy, pleading with the person next to you, a quick, intimate, ordinary request.' if who=='P' else 'Answer gently, a soft apologetic warning.'
        else:mood='A personal observation, casual and surprised, eyes on the building.'
    if n in PICKS and n in (0,4,25):mood=''
    return (base+' '+mood).strip()

def build(publish=False):
    cache.mkdir(parents=True,exist_ok=True)
    work=root/'tmp/studio/packet'
    work.mkdir(parents=True,exist_ok=True)
    import packet_takes
    selected=packet_takes.assembled(script,cast)
    groups={};rows=[];audit=[];files=[]
    assert len({v[1] for v in cast.values()})==len(cast)
    for s in script.strip().splitlines():
        if '|' not in s:
            key=s.strip();groups[key]=[len(rows),0];continue
        who,en,zh=s.split('|')
        n=len(rows);label,voice,_=cast[who]
        note=direction(n,who,key)
        seed,temp=PICKS.get(n,(int(hashlib.sha256((voice+en).encode()).hexdigest()[:5],16),.818))
        digest=hashlib.sha256(repr((en,voice,note,seed,temp)).encode()).hexdigest()[:24]
        file=cache/(digest+'.wav')
        if n not in selected and not file.exists():
            for i in range(7):
                try:
                    raw=booth.perform(booth.players.Cue(en,note,voice,seed+i*151,temp+.009*(i%3)))
                    secs=len(raw)/24000
                    if not max(.45,.143*len(en.split()))<secs<min(15.,1.62+.575*len(en.split())):raise ValueError('pacing')
                    file.write_bytes(booth.pack(raw));break
                except (ValueError,RuntimeError) as e:print('RETRY',n,en,e,flush=True)
            else:raise RuntimeError(en)
        if n in selected:x=selected[n]
        else:
            with wave.open(str(file)) as f:
                assert f.getframerate()==24000 and f.getnchannels()==1
                x=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype('f4')/32768
        y=finish(x,who,n)
        assert np.isfinite(y).all() and max(abs(y))<.96
        clip=work/f'crossing{n:02d}.voice';clip.write_bytes(booth.pack(y));files.append(clip)
        if who in ('L','C'):
            k=clip.with_suffix('.keys');k.write_bytes(voice_frames(y).tobytes());files.append(k)
        t=len(y)/24000
        print(n,key,voice,round(t,2),round(len(en.split())/t,1),en,flush=True)
        audit.append(dict(id=n,group=key,actor=label,voice=voice,seconds=round(t,4),en=en,zh=zh,sha256=hashlib.sha256(clip.read_bytes()).hexdigest()))
        rows.append('    {TEXT("%s"),TEXT("%s"),TEXT("%s"),%.6ff},'%(label,zh,en,t))
        groups[key][1]+=1
    assert groups['Arrival']==[0,8] and groups['Landing']==[40,3] and groups['Four']==[61,3] and len(rows)==64
    assert [i['actor'] for i in audit[:8]]==['马丁内斯']*2+['塔']*2+['管家']*2+['塔','恋人']
    assert len({take['sha256'] for take in audit})==len(rows)
    (work/'cast.json').write_text(json.dumps(audit,ensure_ascii=False,indent=2))
    h=work/'PacketLines.inl'
    h.write_text('// Generated locally by agent/packet_voice.py\nnamespace Voyage {\nstruct Line {const TCHAR *Name,*Zh,*En;float Duration;};\nstruct Group {int First,Count;};\nstatic const Line Lines[]={\n'+'\n'.join(rows)+'\n};\n'+'\n'.join('static constexpr Group %s={%d,%d};'%(name,*pair) for name,pair in groups.items())+'\n}\n')
    if publish:
        import shutil
        for voice in files:
            shutil.copyfile(voice,dest/voice.name)
        shutil.copyfile(h,root/'Unreal/RainMuseum/Source/RainMuseum'/h.name)
        print('Installed',len(rows),'cues with',len(files)-len(rows),'mouth tracks.')
if __name__=='__main__':
    import sys
    build('--install' in sys.argv)
