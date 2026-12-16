"""Record Tower reading his English field journal. One cue per translated thought.
The page and voice share line order, including the unsigned observations in the margin.
This is a local production step, never invoked by a player's conversation.
"""
import os
os.environ.update(HF_HUB_OFFLINE='1',TRANSFORMERS_OFFLINE='1',TOKENIZERS_PARALLELISM='false')
from pathlib import Path
import numpy as np
import io,json,hashlib,sys,wave
import booth
BOOK=[
[('Ever since we came ashore, I have had the strangest feeling I have met her before.','自从上岸，我总觉得自己以前见过她。'),
 ('She calls me Tower. I call her the Lovers.','她叫我「塔」，我叫她「恋人」。'),
 ('We saw four bodies at dawn, in a room we searched last night.','天亮时，我们在昨晚查过的房间看见了四具遗体。'),
 ('How did we miss them?','我们怎么会没看见？')],
[('Four metres high. The handles are exactly halfway up.','门高四米，把手恰好在一半的高度。'),
 ('I pressed down last night. She put her hand on the handle too.','昨晚我往下压，她也把手放在了门把手上。'),
 ('We tried both sides. Neither would budge.','两边都试了，纹丝不动。'),
 ('Who reached out first?','是谁先伸的手？')],
[('Eight dials, side by side. Only the fourth still turns.','八只表盘并排放着，只有第四只还在转。'),
 ('The butler said the fourth house is the only one left on East Island.','管家说，东岛只剩下第四馆。'),
 ('At six twenty he brought us back here.','六点二十，他带我们回到这里。'),
 ('Why just this one?','为什么偏偏是这一只？')],
[('Black absorbent panels. Wipe marks on all four edges.','黑色吸水板，四条边都留下了擦痕。'),
 ('A lamp set into the middle of the bookcase. The floor as black as the ceiling.','灯嵌在书柜正中。地板和天花板一样黑。'),
 ('I looked in last night. I could swear it was empty.','昨晚我往里看过。那时我敢发誓屋里是空的。'),
 ('What could I see from outside?','站在窗外，我究竟能看见什么？')],
[('The doctor left his first findings here in the study.','医生把初检记录留在了书房。'),
 ('He wrote, a fall from height. Between nine forty-five and eleven p.m.','他写的是高处坠落，晚上九点四十五到十一点之间。'),
 ('But this place only has one floor.','可这座馆明明只有一层。'),
 ('Where did he fall from?','他从哪儿坠下来的？')],
[("We change at Central Island. They assigned us to three boats before we sailed.",'换船得回中心岛。出发前，船长把我们分到了三条船上。'),
 ("South. The World, Wheel of Fortune, the Devil and Judgement.",'南岛，世界、命运之轮、恶魔、审判。'),
 ("West. The Hanged Man and the Fool.",'西岛，倒吊人和愚者。'),
 ("East. The Tower, the Lovers and Temperance.",'东岛，塔、恋人、节制。')],
[('At eleven twenty, the whole hall was upside down.','夜里十一点二十，整座馆已经上下颠倒。'),
 ('The handles were still halfway up the door.','把手仍在门的正中。'),
 ('We pressed down. We should have lifted them.','我们用力往下压。那时其实应该向上提。'),
 ('Did we ever try the lock?','我们真的试过锁吗？')],
[('The black panel was loose. It fell as the hall turned.','黑色吸水板并没有固定。馆体翻转时，它也随之落下。'),
 ('All four were fastened to it. They were now underneath.','四个人都被固定在板上，翻过去以后，便压在了板下。'),
 ('From the window, I saw only a dark floor.','从窗外望进去，我只见到一片漆黑的地面。'),
 ('What did I miss?','我漏看了什么？')],
[('After we left, the hall turned back.','我们离开后，馆体转了回来。'),
 ('The panel slid back with it. All four were in plain sight.','吸水板跟着滑回原处。那四个人重新显露出来。'),
 ('At six twenty, we looked through the very same window.','早晨六点二十，我们又看向同一扇窗。'),
 ('The view had changed.','窗内的景象却变了。')],
[('Saturday. I sharpened the blue pencil again.','星期六。我又削了一次那支蓝铅笔。'),
 ('It is too short for my hand now.','它短得叫我快握不住了。'),
 ('Nora drew a ship on my cuff. I let her finish the sails.','诺拉在我的袖口上画了艘船。我让她把帆也画完了。'),
 ('Keep the pencil for Nora.','把这支铅笔留给诺拉。')],
[('Preliminary findings. East Island.','初步检验。东岛。'),
 ('Second study. The man in the brass mask.','第二书房，戴黄铜面具的男子。'),
 ('A fall from a great height caused his death.','死者死于高处坠落。'),
 ('Time of death. On the second night, between nine forty-five and eleven p.m.','死亡时间，第二晚九点四十五至十一点。'),
 ('Doctor Chris.','署名，克里斯医生。')],
[("Boat assignments. From Central Island.",'中心岛出发，分船名单。'),
 ("South Island. The World, Wheel of Fortune, the Devil and Judgement.",'南岛，世界、命运之轮、恶魔、审判。'),
 ("West Island. The Hanged Man and the Fool.",'西岛，倒吊人和愚者。'),
 ("East Island. The Tower, the Lovers and Temperance.",'东岛，塔、恋人、节制。'),
 ("One hour per crossing. Change boats at Central. Harbour master.",'航程一小时，换船须回中心岛。署名，港务长。')],
[('A pencil stub. A name on the page.','一截铅笔。纸上还写着个名字。')],
[('Nothing else. Just the usual odds and ends.','没别的了。只剩些寻常的杂物。')]]
ROOT=Path(__file__).resolve().parents[1]
cache=ROOT/'tmp/ue/chapter/reading'
dest=ROOT/'Unreal/RainMuseum/Content/Archive/Recall'
source=ROOT/'Unreal/RainMuseum/Source/RainMuseum'
rate=24000
def cast(en,seed,style=0,actor='ryan'):
    note=('A private thought, read quietly under your breath in conversational English. '
          'A thoughtful detective revisiting his own memory. Intimate, a little worried. '
          'Soft natural American English. Do not project. One breath, no long dramatic pauses.')
    if style==1:note='Low intimate voice, reading a short note you found. American English, quiet and clear. Just speaking to yourself.'
    if style==2:note='In a low voice, American English. A man putting two things together and realising what he got wrong. Hushed and sincere.'
    if style==3:note='A private, haunted recollection. American English. Keep the voice low, rough with fatigue. Speak to a friend beside you, each sentence in one breath.'
    if style==4:note='Soft American English, confiding in your friend. Worried, hushed, a little breathless. Try not to wake the others.'
    if actor!='ryan':note+=' Female voice.'
    length=len(en.split())
    identity=hashlib.sha256((note+en+str(seed)).encode()).hexdigest()[:22]
    f=cache/(identity+'.wav')
    if f.exists():
        with wave.open(str(f)) as w:return np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f4')/32767
    for alt in range(6):
        cue=booth.players.Cue(en,note,actor,seed+alt*137,.804+.017*(alt%3))
        try:
            x=booth.perform(cue)
            sec=len(x)/rate
            if sec<max(.66,.162*length) or sec>min(12.7,1.67+.546*length):raise ValueError('pace')
            peak=float(np.max(abs(x)));rms=float(np.sqrt(np.mean(x*x)))
            if rms<.023 or peak<.25:raise ValueError('level')
            a=np.tanh(x*min(1.66,.105/rms)*1.16)*.87
            f.write_bytes(booth.pack(a));return a
        except (RuntimeError,ValueError) as e:print('retry',seed,alt,str(e),flush=True)
    raise ValueError(en)
def run():
    cache.mkdir(parents=True,exist_ok=True)
    dest.mkdir(parents=True,exist_ok=True)
    meta=[];pages=[];lines=[]
    for k,book in enumerate(BOOK):
        cues=[];chunks=[];clock=0
        for i,(en,zh) in enumerate(book):
            actor=performer(k,i)
            a=cast(en,847+k*113+i*71,4 if actor=='vivian' else 3 if k>=35 else 2 if 6<=k<=8 else 1 if 9<=k<=13 else 0,actor)
            start=clock/rate
            gap=.36 if i<len(book)-1 else .67
            if k==35:gap=(.58,.61,.79,1.14,.73,.48,1.72,.74,.81,1.35)[i]
            if k==36:gap=(.68,.91,1.05,1.41)[i]
            hold=int(rate*gap)
            chunks.extend([a,np.zeros(hold,'f4')]);clock+=len(a)+hold
            cues.append(dict(en=en,zh=zh,start=round(start,5),end=round(clock/rate,5)))
            print(k,i,round(len(a)/rate,2),en,flush=True)
        x=np.concatenate(chunks);meta.append(cues)
        (dest/f'folio{k:02d}.voice').write_bytes(booth.pack(x))
        pages.append(f'    {{{len(lines)},{len(cues)},{len(x)/rate:.5f}f}},')
        for cue in cues:lines.append('    {%.5ff,%.5ff,TEXT(%s),TEXT(%s)},'%(cue['start'],cue['end'],json.dumps(cue['zh'],ensure_ascii=False),json.dumps(cue['en'],ensure_ascii=False)))
    (cache/'readings.json').write_text(json.dumps(meta,ensure_ascii=False,indent=1))
    (source/'DiaryText.inl').write_text('// Generated by agent/folio_voice.py. Times in seconds at 24 kHz.\nstatic const FReadingPart VoiceLines[]={\n'+'\n'.join(lines)+'\n};\nstatic const FReadingPage Pages[]={\n'+'\n'.join(pages)+'\n};\n')
    # Only the Lovers is seen speaking. Use her own rendered takes for lip
    # sync, with the same phoneme timing as the in-game conversations.
    from register import align
    for k in sorted(set(v[0] for v in GUEST)):
        with wave.open(str(dest/f'folio{k:02d}.voice')) as f:
            x=np.frombuffer(f.readframes(f.getnframes()),'<i2').astype('f4')/32767
        keys=np.zeros((int(len(x)/rate*60)+1,4),dtype='u1')
        for i,part in enumerate(meta[k]):
            if (k,i) not in GUEST:continue
            t=part['start'];n=round(t*60)
            samples=x[round(t*rate):round(part['end']*rate)]
            index=np.flatnonzero(abs(samples)>.001)
            path=align(samples[:index[-1]+1800],part['en'])
            limit=min(keys.shape[0]-n,len(path))
            keys[n:n+limit]=path[:limit]
        (dest/f'mouth{k:02d}.keys').write_bytes(keys.tobytes())
    print('Built',len(pages),'readings with',len(lines),'synchronized subtitles.')

# Field book pages 10..27 use recordings 14..31. Slots 18 and 25
# are the single spoken observations, before they become full entries.
BOOK += [
[("Temperance. I'd know that mask anywhere.",'节制。这副面具我不会认错。'),
 ("His key card is right here in his pocket.",'他的门卡就在衣袋里。'),
 ("The pocket's been sewn shut.",'袋口给人缝死了。')],
[("The brass scale runs east to west.",'黄铜尺的刻度从东指向西。'),
 ("Twenty-five metres, end to end.",'长廊两端相距二十五米。'),
 ("I walked it twice, just to be sure.",'为了确认，我来回走了一遍。')],
[("I know the nick on that third window.",'我认得第三扇窗上的刻痕。'),
 ("We looked through the second window at eleven twenty.",'昨晚十一点二十，我们从第二扇窗向里看。'),
 ("At six twenty we stood at that very same window.",'今早六点二十，我们就站在同一扇窗前。'),
 ("This time, four bodies.",'这次，里面多了四具遗体。')]]
# Read the authored dialogue directly. An object and its journal entry
# cannot accidentally identify different places.
import re
props=re.findall(r'\{[-.\df, ]+,"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\}',(source/'TraceList.h').read_text())
assert len(props)==12,props
BOOK.extend([[(en,zh)] for title,zh,en in props])
BOOK += [
[("Those dark glasses. He was the one on duty by the door.",'这副深色眼镜……是守在门边的那个人。'),
 ("What's holding him down runs right up to the edge of the black panel.",'固定他身体的胶带一直延伸到黑板的边缘。')],
[("There's a roll of tape by his shoulder.",'他肩边有一卷胶带。'),
 ("The same width as the strips across his coat.",'宽度和他外衣上的胶带一样。')],
[("I saw that uniform by the doors when we arrived.",'第一次进馆时，我在门边见过这身制服。'),
 ("Four people, one on each edge of the panel.",'四个人，沿着板的四条边，一边一个。')],
[("Four metres high.",'门足有四米高。'),("The handles are right in the middle.",'把手刚好在正中。'),
 ("We both pressed down last night. Neither handle moved.",'昨夜我和恋人都往下压过，两边都没动。')],
[("Eight dials.",'八只表盘。'),("Only the fourth one turns.",'偏偏只有第四只会转。'),
 ("Only the fourth hall is left on East Island.",'东岛也只剩下第四馆了。')],
[("This black panel can move.",'这块黑色吸水板能挪动。'),("Scuffs on all four edges.",'四条边上都有擦痕。'),
 ("Why couldn't I see any of them through the window last night?",'昨晚从窗外看进来，为什么一个人都没瞧见？')],
# 35, a short playable-engine prologue. The camera cuts on the actual takes.
[("Martinez invited us to the islands to compete for a book.",'马丁内斯邀请我们登岛，争夺一本《惊奇之卷》。'),
 ("We gave up our names at the dock. They called me Tower.",'在码头，我们隐去了真名。我是「塔」。'),
 ("Three of us were sent east. The Lovers, Temperance, and me.",'我和「恋人」、「节制」三人被分到了东岛。'),
 ("Temperance had our card. He left the hotel two nights ago and never came back.",'节制保管着我们的门卡。前晚他离开酒店后，就再也没回来。'),
 ("At eleven twenty, we tried both handles. Nothing.",'夜里十一点二十。我们试过两边的把手，门纹丝不动。'),
 ("We checked all four windows. I went back to the second one.",'四扇窗都查过。我还折回了第二扇。'),
 ("I swept my torch across the room. I couldn't see anyone.",'我拿手电照了一圈，没看见人。'),
 ("At dawn the butler brought his spare card.",'天亮后，管家带着备用门卡来了。'),
 ("Tower, look. Right where we stood.",'塔，快看。就是咱们站过的地方。'),
 ("Four bodies. Where were they last night?",'四具遗体。昨晚，他们在哪儿？')],
# 36, an exchange that closes the mechanism question and leaves motive open.
[("You went back to that window. You were so sure.",'你那晚还折回了窗边。你那么肯定。'),
 ("I stood in the same spot. I was wrong to think it was the same room.",'我没站错。我错在以为，窗后一直是同一间书房。'),
 ("Then whoever did this counted on us looking in.",'所以，那个人算准了我们会往里看。'),
 ("We know how the hall moved. Who set it in motion?",'现在我们知道馆是怎么动的了。可是谁启动了它？')],
[("Tower. The room on the left. I'll stay here.",'塔，去看看左手那间书房。我在这儿等你。')],
[("Temperance chose this room. I remember him asking to stay.",'节制当初就选了这间。他还说想住下来。')]]
assert len(BOOK)==39
GUEST={(35,8),(36,0),(36,2),(37,0)}
def performer(index,line):
    return 'vivian' if (index,line) in GUEST else 'ryan'
if __name__=='__main__':run()
