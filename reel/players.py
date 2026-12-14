"""Local line auditions. The speakers are synthetic, with per-line direction.
Offline only, no cloning, no user recordings and no API calls.
"""
from pathlib import Path
import argparse,sys,time,os
from dataclasses import dataclass
import numpy as np
import soundfile as sf
ROOT=Path(__file__).resolve().parents[1]
WEIGHTS=ROOT/'agent/voices/Qwen3-TTS-12Hz-1.7B-CustomVoice-8bit'
CACHE=ROOT/'tmp/perform'
os.environ.setdefault('HF_HUB_OFFLINE','1')
@dataclass(frozen=True)
class Cue:
    text:str
    direction:str
    voice:str
    seed:int
    temp:float=.83
    language:str='english'
session={
'a1':Cue("Have you seen Temperance?", "In a very low wary whisper, as if terrified of being overheard. Intimate and urgent. You are asking the woman right next to you. Let your breath escape on the name.",'aiden',61),
'a2':Cue("I... I thought he was with you.","With sudden shock and real worry. A breath catches in her throat. Very quiet, uncertain, almost a whisper. Hurt disbelief on the last word.",'serena',793),
'a3':Cue("He left last night... He never came back.","Speak in a low, hushed, trembling voice, with a terrible sense of dread. A guilty pause. Then trail off into a whisper.",'aiden',517),
'b1':Cue("Wait... have you seen Temperance?", "Short of breath, anxious. Speak softly and quickly, barely above a whisper. A confidential question to a friend, shaking just a little.",'ryan',64,.9),
'b2':Cue("What? I thought he was with you.","Whisper. Sound startled, under your breath. Then incredulous, trying to keep your frightened voice down. Gently stress you.",'vivian',27,.87),
'b3':Cue("He went out last night. He... he never came back.","Hushed and frightened. Voice drops and breaks with sudden grief on the second sentence. Natural pauses, not projected. The other person is very close.",'ryan',504,.89),
'c1':Cue("You haven't... seen Temperance, have you?", "A broken whisper, urgent but hesitant. Almost afraid to say his name. A quick intake of breath, close microphone.",'aiden',799,.91),
'c2':Cue("No... I thought he was with you.","Genuinely confused and frightened, soft close conversational English. Startled recognition. Stress the final you. Deliver as a whisper.",'serena',674,.865),
'c3':Cue("He went out last night. Never came back.","Grief and shock. Start quickly and softly. Swallow and hesitate. Whisper the final three words in a very low shaking voice.",'aiden',558,.9)}
session.update({
'd1':Cue("Have you seen... Temperance?", "A quiet tense question in a low voice, between two people in a dark hallway. Nervously emphasize his name, as if you expect bad news.",'ryan',252,.837),
'd2':Cue("I... I thought he was with you.","An adult woman whispering in English. Low register, unsteady breath. She starts to speak, then hesitates with shock. Very quiet, small, intimate and frightened.",'vivian',341,.86),
'd3':Cue("He went out last night... He never came back.", "Speak under your breath, scared. At first try hard to sound matter of fact, then the realization cuts you short. Leave a small pause and whisper the end with dread.",'ryan',727,.883),
'e1':Cue("Wait. Have you seen Temperance?", "Urgent whispered American English. Stop her for a second with a breathless, worried question. Speak quickly and quietly.",'ryan',111,.854),
'e2':Cue("What...? I thought he was with you.","Barely audible whisper. Mature woman's lower voice with breathy American English. Sound taken aback. A small intake of breath, and a slow, soft questioning end as if discovering a terrible mistake.",'vivian',18,.854),
'e3':Cue("He left last night... He hasn't come back.", "Start out on a strained breath, in a hushed, worried tone. Fear mounting, voice cracks softly on the last words. An intimate American English whisper.",'ryan',817,.85),
'f2':Cue("I thought... he was with you.","A low husky woman in her thirties. Intimate natural American English. Afraid to be heard, her breath catches in a whisper. Stress with YOU in growing disbelief.",'serena',88,.82),
'g2':Cue("But... I thought he was with you.","Very hushed whisper, hesitant and alarmed, adult English voice kept down low, let the last word drift up slightly in disbelief.",'vivian',109,.838),
'h2':Cue("I thought he was with you.","She realizes with a shock she may have made a dreadful mistake. Very quietly, whispering, as if in confidence, a deep breath and a catch before the last word. Native English.",'vivian',633,.90),
'w1':Cue("Wait... Listen.","In a low urgent whisper, hold your breath between the two words. Someone is coming.",'ryan',632,.83),
'w2':Cue("Tower?", "A very quiet, apprehensive whisper, scared and concerned. Call to a friend in the next room. Pronounce the single word in English as a question.",'vivian',232,.855),
'w3':Cue("Run!", "One desperate, explosive shouted command with genuine panic. Yell as loud and urgently as you can to save his life.",'vivian',338,.85)
})
session.update({
 's2':Cue("Tower...?", 'A mature woman, very quiet and terrified to speak. Almost a whisper, calling a man by name into the dark. Hushed American English with a trembling rise at the end.', 'vivian',633,.829),
 't2':Cue("Tower?", 'A very hushed whisper, hesitant and alarmed, adult English voice kept low. Sound worried, searching for someone.', 'vivian',109,.838),
 'u2':Cue("Tower!", 'A worried half whisper in the dark, with a sudden catch of breath before saying his name. Mature American English. Scared for him.', 'vivian',249,.88),
 'v2':Cue("Tower?", 'Say his name in a breathless whisper of horror, very softly as if calling for help.', 'vivian',945,.9),
 's3':Cue("RUN!", 'Scream this loud. She sees mortal danger, screams at a friend far away at the top of her voice. Panicked, breathless, terrified.', 'vivian',696,.853),
 't3':Cue("Run!!", "Yell as you're running for your life. Terrified adult woman. A desperate, frantic, high pitched scream. Stretch the vowel, really let it rip.",'vivian',592,.885),
 'u3':Cue("Run!", "Shouting over the loud clatter of crashing steel. Screaming at the top of your voice in raw terror. She's about to die.",'vivian',89,.90),
 'v3':Cue("RUN!!", 'Suddenly scream in English, absolutely frantic, in a full throated scream with a hoarse crack at the end. Terror-stricken.', 'vivian',231,.822)
})
session.update({
 'r1':Cue("In there!", "A strangled call to a man across the hall. Horrified, out of breath, pointing at the room. Short and urgent, stress there.",'vivian',106,.831),
 'r2':Cue("In there!", "A sudden short shout to your friend, with real terror and a crack in your voice. You're pointing towards the door. Be very quick.",'vivian',841,.89),
 'r3':Cue("In there!", "Out of breath, terrified. An urgent cry for help, to get your friend through that door quickly. Raise your voice.",'vivian',165,.886),
 'r4':Cue("That room!", "Shout a sudden warning in desperate horror, signalling one particular door. Yell the two words really fast.",'vivian',592,.885),
 'r5':Cue("Over there!", "Call out across a vast room to someone who is running. Breathless, startled and almost screaming in horror. Say it very fast.",'vivian',253,.912),
 'r6':Cue("There!", "Desperate English shout to someone far away. A single raw word, almost screaming to draw their attention over the wind.",'vivian',243,.85),
})
session.update({
 'm1':Cue("I looked twice. It was empty.", "He barely has the strength to speak. Very softly, in a disbelieving, low English whisper to himself. A small pause after 'twice'.", 'ryan',517,.871),
 'm2':Cue("I checked that room. Twice.", "As if haunted by what you saw. A low, quiet whisper with a small intake of breath, hushed and shaken, emphasise twice.",'ryan',616,.846),
 'm3':Cue("I checked twice. That room was empty.", "Quiet and winded, almost a whisper. Real panic beneath the words. A deep husky voice, anxious and pleading for belief.",'ryan',64,.88),
 'm4':Cue("It was empty. I checked twice.", "Very low, intimate whisper. Torn between fear and disbelief. Say the second sentence with a little more desperation, quickly and softly.", 'ryan',273,.837),
 'm5':Cue("Last night... that room was empty.", "A very hushed and sincere whisper, astonished and slightly out of breath. Keep it close to the mic, trying not to be heard.",'ryan',881,.837),
 'm6':Cue("I looked twice. There was no one there.", "Voice breaking with emotion, hardly speaking above a whisper. He is disbelieving. Speak both sentences quickly in a very soft, intimate husky voice.",'ryan',144,.883),
})
def load():
    import mlx.core as mx
    from mlx_audio.tts.utils import load_model
    mx.set_cache_limit(384<<20)
    return load_model(str(WEIGHTS))
def generate(model,request,limit=112):
    import mlx.core as mx
    mx.random.seed(request.seed)
    samples=[]
    for packet in model.generate_custom_voice(text=request.text,speaker=request.voice,language=request.language,
              instruct=request.direction,temperature=request.temp,top_p=.97,top_k=48,repetition_penalty=1.052,
              max_tokens=limit,verbose=False):
        rate=packet.sample_rate
        samples.append(np.asarray(packet.audio,dtype=np.float32).ravel())
    assert rate==24000
    return np.concatenate(samples)
def audition(lines,folder):
    import mlx.core as mx
    voice=load()
    print('loaded',voice.get_supported_speakers(),flush=True)
    folder.mkdir(exist_ok=True,parents=True)
    for stem,cue in lines.items():
        dest=folder/(stem+'.wav')
        if dest.exists():continue
        start=time.perf_counter()
        samples=generate(voice,cue)
        assert np.isfinite(samples).all() and np.max(abs(samples))>.005
        sf.write(dest,samples,24000,subtype='PCM_16')
        print(stem,round(len(samples)/24000.,3),'s,',round(time.perf_counter()-start,3),'wall sec,',round(float(mx.get_peak_memory())/2**30,3),'GiB',flush=True)
        mx.clear_cache()
if __name__=='__main__':
    ap=argparse.ArgumentParser()
    ap.add_argument('--takes',nargs='*')
    ap.add_argument('--dir',default='rush')
    op=ap.parse_args()
    audition({i:session[i] for i in (op.takes or list(session))},CACHE/op.dir)

