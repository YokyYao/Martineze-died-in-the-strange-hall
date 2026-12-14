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
 ('First, where did Temperance go last night?','先弄清一件事。节制昨晚去了哪儿？'),
 ('Find Temperance.','找到节制。')],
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
[('We were back at the Octagon by the time the doctor examined the body.','医生检查遗体时，我们已经回到了八角馆。'),
 ('He wrote, a fall from height. Between nine forty-five and eleven p.m.','他写的是高处坠落，晚上九点四十五到十一点之间。'),
 ('But this place only has one floor.','可这座馆明明只有一层。'),
 ('Where did he fall from?','他从哪儿坠下来的？')],
[('I checked the tickets again. We change at Central Island.','我又核对了一遍船票。我们在中心岛换船。'),
 ('The World and the Wheel of Fortune took the south boat. The Hanged Man went west.','世界和命运之轮坐船去了南岛，倒吊人去了西岛。'),
 ('Three of us kept our tickets. The Lovers, the Fool and me.','有三人保留了船票。恋人、愚者，还有我。'),
 ('Who else was on that boat?','那趟船上还有谁？')],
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
[('Post mortem. Thomas brought the body in.','验尸记录。托马斯送来了遗体。'),
 ('I examined it once we had all reached Octagon Hall.','等所有人抵达八角馆后，我才进行了检查。'),
 ('A fall from a great height caused his death.','死者死于高处坠落。'),
 ('Time of death. On the second night, between nine forty-five and eleven p.m.','死亡时间，第二晚九点四十五至十一点。'),
 ('Doctor Chris.','署名，克里斯医生。')],
[("Ship's log. Port of Sevalin. Change at Central Island.",'航行记录。塞瓦林港，中心岛换乘。'),
 ('South Island. Wheel of Fortune. The World.','南岛。命运之轮，世界。'),
 ('West Island. The Hanged Man.','西岛。倒吊人。'),
 ('No tickets shown. The Tower, the Lovers and the Fool.','未出示船票的有塔、恋人和愚者。'),
 ('Harbour master.','署名，港务长。')],
[('A pencil stub. A name on the page.','一截铅笔。纸上还写着个名字。')],
[('Nothing else. Just the usual odds and ends.','没别的了。只剩些寻常的杂物。')]]
ROOT=Path(__file__).resolve().parents[1]
cache=ROOT/'tmp/ue/chapter/reading'
dest=ROOT/'Unreal/RainMuseum/Content/Archive/Recall'
source=ROOT/'Unreal/RainMuseum/Source/RainMuseum'
rate=24000
def cast(en,seed,style=0):
    note=('A private thought, read quietly under your breath in conversational English. '
          'A thoughtful detective revisiting his own memory. Intimate, a little worried. '
          'Soft natural American English. Do not project. One breath, no long dramatic pauses.')
    if style==1:note='Low intimate voice, reading a short note you found. American English, quiet and clear. Just speaking to yourself.'
    if style==2:note='In a low voice, American English. A man putting two things together and realising what he got wrong. Hushed and sincere.'
    length=len(en.split())
    identity=hashlib.sha256((note+en+str(seed)).encode()).hexdigest()[:22]
    f=cache/(identity+'.wav')
    if f.exists():
        with wave.open(str(f)) as w:return np.frombuffer(w.readframes(w.getnframes()),'<i2').astype('f4')/32767
    for alt in range(6):
        cue=booth.players.Cue(en,note,'ryan',seed+alt*137,.804+.017*(alt%3))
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
            a=cast(en,847+k*113+i*71,2 if 6<=k<=8 else 1 if k>=9 else 0)
            start=clock/rate
            hold=int(rate*(.36 if i<len(book)-1 else .67))
            chunks.extend([a,np.zeros(hold,'f4')]);clock+=len(a)+hold
            cues.append(dict(en=en,zh=zh,start=round(start,5),end=round(clock/rate,5)))
            print(k,i,round(len(a)/rate,2),en,flush=True)
        x=np.concatenate(chunks);meta.append(cues)
        (dest/f'folio{k:02d}.voice').write_bytes(booth.pack(x))
        pages.append(f'    {{{len(lines)},{len(cues)},{len(x)/rate:.5f}f}},')
        for cue in cues:lines.append('    {%.5ff,%.5ff,TEXT(%s)},'%(cue['start'],cue['end'],json.dumps(cue['zh'],ensure_ascii=False)))
    (cache/'readings.json').write_text(json.dumps(meta,ensure_ascii=False,indent=1))
    (source/'DiaryText.inl').write_text('// Generated by agent/folio_voice.py. Times in seconds at 24 kHz.\nstatic const FReadingPart VoiceLines[]={\n'+'\n'.join(lines)+'\n};\nstatic const FReadingPage Pages[]={\n'+'\n'.join(pages)+'\n};\n')
    print('Built',len(pages),'readings with',len(lines),'synchronized subtitles.')
if __name__=='__main__':run()
