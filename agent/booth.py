"""Intimate dialogue for East Island. All voices run locally on the same worker
as the actor. Only shipped script lines are allowed on disk. Live lines live in RAM.
"""
from __future__ import annotations
import hashlib
import sys, os, io, json, functools, re, wave
from pathlib import Path
import numpy as np
from speech import speak
from articulation import attach

ROOT=Path(__file__).resolve().parents[1]
LIB=ROOT/'agent/voices/archive'
MENU=ROOT/'Unreal/RainMuseum/SourceArt/Voices/dialogue.json'
sys.path.insert(0,str(ROOT/'reel'))
import players
sys.path.pop(0)

# The masks and sea wind are close to the microphone. Keep the diction private.
NOTES={
 'listen': 'A quiet, curious question under your breath. You are close enough for a friend to hear you. Soft natural delivery, unsure of the answer.',
 'dread': 'Tense, frightened whisper. Almost afraid to say it aloud. There is someone behind the door. Keep your voice low. American English.',
 'lost': 'Very quietly, confidential and unsteady. Searching for a memory. The disappointment sinks in on the last few words.',
 'remember': 'Hushed and thoughtful. Speak to an old friend right beside you. Almost smile at a childhood memory and then falter. A soft breath before the last thought.',
 'art': 'Confiding in a friend, remembering a small pleasure. A very soft smile in your voice. Thoughtful, low, conversational American English.',
 'start': 'Low whispered American English, suddenly taken aback and then deeply disappointed. Start on a short breath. The last words fall away in worry.',
 'afraid': 'A very hushed whisper, hesitant and alarmed, adult English voice kept down low. Afraid to let them hear you. Trying to hide your fear.',
 'assure': 'Speak softly and earnestly to one person, dropping to a whisper. Reassure an anxious friend, with a little tenderness at the end.',
 'insist': 'Close conversational American English. Firm but very quiet. A slight tremor of doubt, as if you are keeping a dangerous secret.',
 'worry': 'Speak in a low intimate voice with a little nervous breath. You are anxious and trying to keep it together. Soft conversational English.',
 'cable': 'Under your breath, worried, in a hurry. Speak quickly and quietly to the friend next to you, over the sound of the rain.',
 'hurry': 'An urgent, quiet command. Quick and tense, as if someone is coming towards you in the dark. Low and close.'
}
ACT={
 'art':(3,16,23,45), 'start':(52,), 'lost':(13,15,19,35,37), 'dread':(21,29,49),
 'remember':(5,17,25,27,51), 'afraid':(14,20,33,47), 'cable':(40,41,42),
 'hurry':(43,), 'worry':(1,7,11,28,31,32,36,38,48), 'assure':(9,18),
 'insist':(8,10,39)
}
EMOTION={n:k for k,ids in ACT.items() for n in ids}
SPECIAL={
 4:'Quiet American English, asking a stranger a genuine, almost embarrassed question. Speak softly in one breath. Something about her feels familiar.',
 5:'A mature woman in soft American English, confiding a childhood memory to someone very close. Small smile on the word boy. The last thought is more fragile, as if suddenly recognizing him. Speak gently and naturally, almost under your breath.',
 21:'Actually whisper the whole line, a soft shushing sound at the beginning, asking the man next to you to hold still. Holding your breath, afraid to be heard.',
 52:'A mature woman, in a soft, breathy American English voice. First call his name softly, surprised. Then a beat of silence, and disappointment. She was expecting someone else.'
}
MEM={
 'safe':'insist','familiar':'remember','past':'art','name':'lost','door':'worry','missing':'afraid',
 'together':'assure','time':'assure','report':'insist','floor':'worry','house':'art','player':'remember',
 'unknown':'lost','attire':'worry','fear':'afraid','storm':'dread','compass':'art','pacing':'dread',
 'reflection':'remember','gloves':'worry','rail':'afraid','greet':'assure','watch':'dread'}
import deposition as bank
MEM.update(bank.DELIVERY)
def identity(who,line):
    return hashlib.sha256((str(who)+'\n'+line.strip()).encode()).hexdigest()[:24]
def details(who,text,stage=None,n=-1,alt=0):
    key=identity(who,text)
    mood=stage or ('listen' if str(who)=='2' else 'worry')
    note=SPECIAL.get(n,NOTES[mood])
    base=int(key[:6],16)%1021
    voice='ryan' if str(who)=='2' else 'vivian'
    if alt in (1,4,6):note=NOTES['listen' if str(who)=='2' else 'assure']+' Speak in an intimate, low voice.'
    if alt in (2,5,7):note=NOTES['cable' if str(who)=='2' else 'afraid']
    if alt==8:note=NOTES['hurry']
    if alt==9:note=NOTES['cable']
    if alt==10:note='A quick, natural conversation. Low, quiet voice. Short pauses between thoughts. Keep it flowing and slightly breathless with real urgency. Intimate American English.'
    if alt==11:note='A gentle, intimate whisper, a quick rushed confession to a friend standing next to you. Brief, personal, anxious.'
    return players.Cue(text,note,voice,base+alt*197,(.842,.819,.863)[alt%3])

@functools.lru_cache(maxsize=1)
def model():return players.load()

def perform(cue):
    # 12.5 audio tokens per second. Leave space for a genuine hesitation.
    import mlx.core as mx
    limit=min(224,44+10*len(cue.text.split()))
    try:
        a=players.generate(model(),cue,limit=limit)
        if len(a)/24000.>=(limit-1)*.08 or len(a)<6000 or not np.isfinite(a).all():
            raise ValueError('incomplete line')
        a=a.copy();a-=a.mean()
        if np.max(abs(a))<.016:raise ValueError('empty take')
        a*=.831/np.max(abs(a))
        ix=np.flatnonzero(abs(a)>.009)
        a=a[max(0,ix[0]-1659):ix[-1]+2572]
        a=np.pad(a,(0,626))
        a[:168]*=np.linspace(0.,1.,168);a[-862:]*=np.linspace(1.,0.,862)
        if np.mean(a*a)<.00018:raise ValueError('very quiet take')
        return a
    finally:mx.clear_cache()

def pack(signal,curve=None):
    buf=io.BytesIO()
    with wave.open(buf,'wb') as wav:
        wav.setnchannels(1);wav.setsampwidth(2);wav.setframerate(24000)
        wav.writeframes((np.clip(signal,-1,1)*32767).round().astype('<i2').tobytes())
    data=buf.getvalue()
    return attach(data,curve) if curve is not None else data

def entries():
    import island,tower
    sys.path.insert(0,str(ROOT/'Unreal'))
    from island_text import script
    sys.path.pop(0)
    found=set()
    records=list(script())
    for i,r in enumerate(records):
        who,line=str(r['speaker']),r['en']
        yield f'm{i:02}',who,line,EMOTION.get(i),i
        found.add(identity(who,line))
    for topic,pairs in island.MEMORY.items():
        for i,(zh,en) in enumerate(pairs):
            key=identity('1',en)
            if key in found:continue
            found.add(key)
            yield f'{topic}{i}','1',en,MEM[topic],-1
    for (zh,en) in tower.phrases().values():
        key=identity('2',en)
        if key in found:continue
        found.add(key)
        yield f'ask{len(found):03}','2',en,'listen',-1

@functools.lru_cache(maxsize=48)
def spoken(who,line,pose=-1):
    disk=LIB/(identity(who,line)+'.wav')
    if disk.is_file():
        clip=disk.read_bytes()
        if clip[:4]==b'RIFF' and (who=='2' or b'VSME' in clip):
            return clip
    # On a CPU worker favor short, synchronous replies. The acted archive
    # above stays available, including the hand-aligned mouth curves.
    if os.environ.get('RAIN_CPU')=='1':
        return speak(who,line,expression=who=='1')
    if len(line)>233 or len(line.split())>33:raise ValueError('use long-form reader')
    accent={51:'remember',52:'art',53:'assure',55:'lost',21:'afraid',7:'worry',39:'insist'}.get(pose,EMOTION.get(pose))
    samples=perform(details(who,line,accent))
    if who=='2':return pack(samples)
    from register import align
    return pack(samples,align(samples,line))
def utterance(engine,who,line,pose=-1):
    if who not in ('1','2') or not line.strip() or len(line)>810:raise ValueError('台词长度')
    if engine.lock.acquire(blocking=False):
        task=None
        try:
            task=engine.worker.submit(spoken,who,line.strip(),pose)
            return task.result(timeout=19)
        except Exception as e:
            if task:task.cancel()
            print('这句切换到备用朗读',type(e).__name__,flush=True)
        finally:engine.lock.release()
    return speak(who,line,expression=who=='1')

