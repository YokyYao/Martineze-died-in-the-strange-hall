"""Qwen3-TTS takes for the channel crossing. All voices are stock CustomVoice
speakers, generated offline. Keep pairs in one breath even over subtitle cuts."""
from pathlib import Path
import hashlib,sys,os
import numpy as np
from scipy.io import wavfile
ROOT=Path(__file__).resolve().parents[1]
sys.path.insert(0,str(ROOT/'reel'))
from players import Cue,generate,load
from functools import lru_cache
os.environ.update(HF_HUB_OFFLINE='1',TRANSFORMERS_OFFLINE='1',TOKENIZERS_PARALLELISM='false')
text={
 0:('uncle_fu','I knew when those ships would sink. I even knew the hour. A book told me. Now one of you must take my place.',"A man in his sixties speaking privately, in a husky, steady, low voice, with a twinge of regret. Spoken English. Soft, real and intimate.",342),
 2:('ryan',"Nine invitations. Mine came with a ticket back to a place I'd hoped to forget.","A low and intimate confession to a friend. Young adult male. Natural, wistful American English, a quiet but quick and connected pace.",534),
 3:('ryan',"At the Octagon on Central Island, I nearly told the steward my real name.","An understated young man sharing a private memory with one person. Soft low voice, casual, in natural American English, fluid and quick.",534),
 4:('dylan',"You're Tower, right? Here, take this. If you need anything, just show them that bookmark.","You are by the door greeting one guest. Very natural English, good-natured but a little distracted, low, friendly, a quick reminder.",993),
 6:('ryan',"Nine people came ashore. Only three of us sailed east.","A quiet observation, a young man confiding in a friend. Natural American English. Low, reflective, conversational, no long pauses.",534),
 7:('vivian',"Tower? Does that look like a pier to you?","Soft spoken conversational English. A playful, slightly embarrassed question addressed privately to one friend. Keep the voice low and warm.",289),
 8:('ryan',"Mr. Tower. Nine guests, one heir. Keep your mask on. Leave your name ashore. Martinez.","An adult man reading a secret letter almost under his breath, for himself alone. Low, thoughtful, a quiet voice in natural American English, fluent. Don't project.",534),
 15:('ryan',"That line there? I was going to say a boat.","An adult man leaning in, very softly, teasing one person next to you, under your breath. Relaxed and intimate American English with a tiny smile on boat.",534),
 16:('vivian',"Oh, that's cruel. It was straight before that last wave. Lend me your bookmark next time. I could use a ruler.","A woman in her thirties. Speak very softly, confiding in one person. You are amused by his teasing, with a gentle quick smile as you answer, warm and low. Natural intimate American English.",289),
}
# start id, count, performance note, seed
class Room:
    warm="A young adult man. Speaking quietly, low and warm, at a natural quick pace. A matter-of-fact aside to someone next to you. Private conversational American English."
    cold="Spoken American English, adult man, low and tight with worry, a quick hushed aside to the person next to you. Keep your voice steady and the words connected."
    drawing="Soft young adult female voice speaking natural American English, very close and sincere. A fond smile that slowly fades as you remember. Unhurried but conversational."
    sea="An exhausted young man, dry, conversational and a little wistful, answering a friend standing beside you in ordinary English, a little more quietly than usual."
    helm="A middle aged man with a deep hoarse voice. Understated, a bit weary. Casual quiet native English, like speaking to the passenger beside you. Connected, short and natural. No emphasis."
def prepare(rows):
    for i,n,d,seed in (
        (10,2,Room.warm+' You are reading to yourself. Lower your voice at the end.',534),
        (12,2,Room.warm+' Thinking aloud to yourself, a private secret.',534),
        (14,1,Room.warm+' Tracing the route on a chart.',534),
        (19,2,Room.drawing,701),(21,1,Room.warm+' A private joke.',534),
        (22,2,Room.drawing+' Teasing a friend, slight quick smile.',701),
        (24,1,Room.warm+' Curious, gently calling for his attention.',534),
        (25,2,Room.sea+' Talk as if barely awake, gently amused and then serious.',113),
        (27,1,Room.warm+' A curious question.',534),
        (28,2,Room.sea+' A small nervous smile at the end.',113),
        (31,2,Room.sea+' Remembering your mother with a smile.',113),
        (34,1,Room.helm,375),
        (35,1,Room.warm+' Incredulous.',534),
        (36,1,Room.helm,375),
        (37,1,Room.warm+' Genuinely curious.',534),
        (38,1,Room.helm,375),
        (40,1,Room.warm+' Seeing something unusual.',534),
        (41,1,Room.drawing+' Pointing out a tiny, distant figure to your companion.',701),
        (42,1,Room.warm,534),(44,1,Room.warm+' A quiet warning. Answer a tired friend.',534),
        (45,2,Room.sea+' Already on your way out, leave with a wry smile.',113),
        (48,1,Room.drawing+' Your voice drops to a fearful low murmur, trying to keep calm.',701),
        (50,1,Room.cold+' Raise your voice to call through the locked door.',534),
        (52,1,Room.cold,534),(53,1,Room.cold,534),(55,1,Room.cold,534),
        (56,1,Room.drawing+' Very worried, a quiet, urgent question spoken in a single breath.',701),
        (57,1,Room.cold,534),(59,1,Room.cold,534),
        (60,2,Room.drawing+' Stunned and urgent. Speak in a quiet breathless voice, afraid to say more.',701),
        (62,2,Room.cold+' Utterly stunned. Speak softly, a grim observation in a low voice.',534)):
        line=' '.join(s[1] for s in rows[i:i+n])
        voice=rows[i][0]
        assert all(s[0]==voice for s in rows[i:i+n])
        text[i]=(voice,line,d,seed)
cache=ROOT/'tmp/studio/continuous'
@lru_cache(maxsize=1)
def get_model():return load()
def path(i,version):
    tag=hashlib.sha256(repr((text[i],version)).encode()).hexdigest()[:10]
    return cache/f'{i:02d}-{version}-{tag}.wav'
def take(i,version):
    dst=path(i,version)
    cache.mkdir(parents=True,exist_ok=True)
    if not dst.exists():
        import mlx.core as mx
        who,words,note,seed=text[i]
        try:
            a=generate(get_model(),Cue(words,note,who,seed+version*206,(.795,.752 if i not in (0,2,3,4,6,7,8,15,16) else .75,.835)[version]),limit=212)
            assert len(a)>7000 and len(a)<16.84*24000 and np.isfinite(a).all()
            wavfile.write(dst,24000,(np.clip(a*32768,-32768,32767)).astype('<i2'))
        finally:mx.clear_cache()
    rate,raw=wavfile.read(dst)
    assert rate==24000
    return raw.astype(float)/32768
def rows_from_script(script,cast):
    return [(cast[s[0]][1],s.split('|')[1]) for s in script.strip().splitlines() if '|' in s]
if __name__=='__main__':
    from packet_voice import cast,script
    prepare(rows_from_script(script,cast))
    for i in sorted(text):
        for v in [int(t) for t in sys.argv[1:]]:
            raw=take(i,v)
            print(i,v,round(len(raw)/24000,2),path(i,v).name,flush=True)
# One direction per dramatic beat. Pairs retain one breath and one voice.
# Values are (variant, approximate split time). Move each boundary to the
# quietest point around the separation and keep original incoming consonants.
SELECT={
    0:(0,3.84),2:(0,None),3:(0,None),4:(0,3.00),6:(1,None),7:(0,None),
    8:(0,4.22),10:(0,3.04),12:(2,4.30),14:(0,None),15:(0,None),16:(2,4.34),
    19:(2,4.99),21:(0,None),22:(2,5.26),24:(0,None),25:(0,5.10),27:(2,None),
    28:(0,4.28),31:(0,4.37),34:(0,None),35:(0,None),36:(0,None),37:(2,None),
    38:(2,None),40:(2,None),41:(0,None),42:(0,None),44:(2,None),45:(0,4.66),
    48:(2,None),52:(0,None),53:(0,None),55:(2,None),56:(0,None),57:(2,None),
    59:(2,None),60:(0,3.43),62:(0,4.62),
}
def assembled(script,cast):
    rows=rows_from_script(script,cast);prepare(rows)
    takes={}
    for start,(v,cut) in SELECT.items():
        raw=take(start,v)
        phrase=rows[start][1]+(' '+rows[start+1][1] if cut else '')
        assert text[start][0]==rows[start][0] and text[start][1]==phrase,(start,phrase,text[start])
        if cut:
            assert rows[start+1][0]==rows[start][0]
            n=int(cut*24000)
            def rms(pos):return np.std(raw[pos-1210:pos+1210])/max(.0001,np.max(np.abs(raw)))
            pos=min(range(n-4580,n+4581,120),key=lambda p:rms(p)+abs(p-n)*.00000004)
            if rms(pos)>.022:raise ValueError('Unclear cue boundary at '+str(start))
            segments=[raw[:pos],raw[pos:]]
        else:segments=[raw]
        for i,x in enumerate(segments):
            x=x.copy();x-=np.mean(x);x*=.831/np.max(abs(x))
            activity=np.flatnonzero(np.abs(x)>.008)
            x=x[max(0,activity[0]-1350):activity[-1]+2130]
            x=np.pad(x,(0,626))
            takes[start+i]=x
    return takes
