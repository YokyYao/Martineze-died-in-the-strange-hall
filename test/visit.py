"""Check the unedited capture, depth of play and the resulting audio cues."""
from pathlib import Path
import re,sys,struct,hashlib,wave
src=Path(sys.argv[1])
log=Path(str(src)+'.log').read_text(errors='replace')
assert 'VISIT_FAILED' not in log and 'Fatal error:' not in log and 'Error:' not in log
crossing='VISIT_COMPLETE 546 · evidence 0 · model 0' in log
portrait=re.search(r'VISIT_DIALOGUE (?:4|6) (\d+)',log)
frames=int(portrait[1]) if portrait else 546 if crossing else 2040
assert 'VISIT_BED '+str(frames-1) in log
actions=re.findall(r'VISIT_EVENT (\d+) (-?\d+) (-?\d+) (\d+)',log)
greet=re.findall(r'VISIT_ARRIVAL (\d+) (Island_52) ([\d.]+) ([-\d.]+)',log)
if portrait or crossing:assert not greet
if portrait:
    assert not actions and f'VISIT_COMPLETE {frames} · evidence 0 · model 0' in log
    assert 'RAIN_LOCAL_RECORDED' not in log
    assert 675<=frames<=2520
    turns=3 if 'VISIT_DIALOGUE 6 ' in log else 2
    reads=re.findall(r'VISIT_LINE (\d+) (\d+) ([\d.]+)',log)
    assert [int(i) for _,i,_ in reads]==list(range(2*turns)),reads
    assert len(re.findall(r'RAIN_LOCAL_QUESTION bilingual',log))==turns
    assert len(re.findall(r'RAIN_LOCAL_REPLY bilingual',log))==turns
    if re.search(r'RAIN_CAST 16 joints (28|36) targets',log):
        timings=re.findall(r'RAIN_LIPS 60 Hz · (\d+) articulations',log)
        assert len(timings)==turns
        for n,(_,_,sec) in zip(timings,reads[1::2]):assert abs(int(n)-float(sec)*60-1.5)<.51
    if turns==3:
        assert re.findall(r'RAIN_DIALOGUE_SOURCE (memory|local|record)',log)==['memory','memory','local']
    stop=0
    for frame,index,sec in reads:
        with wave.open(str(src/f'speech{index}.wav'),'rb') as wav:
            assert wav.getnchannels()==1 and wav.getframerate()==24000 and wav.getsampwidth()==2
            assert abs(wav.getnframes()/24000.-float(sec))<.0001
        assert int(frame)/30>stop,(frame,stop)
        stop=int(frame)/30+float(sec)
    assert stop<frames/30.-1.5
    assert len(re.findall('VISIT_HEEL ',log))>=3
elif crossing:
    assert not actions,actions
    sounds=re.findall(r'RAIN_TRAVEL_VOICE (\d+) Island_(\d+) ([\d.]+)',log)
    assert [int(x[1]) for x in sounds]==[40,41,42,43]
    for (f,k,offset),seconds in zip(sounds,[.81,3.914,9.106,11.321]):
        assert abs(int(f)/30-seconds-float(offset))<.0012 and float(offset)<.034
else:
    assert 'VISIT_COMPLETE 2040 · evidence 23 · model 1' in log
    assert [int(ev[1]) for ev in actions]==[0,5,-1,6,-1,2,7,-1,9,-1]
    if re.search(r'RAIN_CAST 16 joints (25|28|36) targets',log):
        assert len(greet)==1 and 54<=int(greet[0][0])<=60,greet
    import json
    manifest=Path(__file__).resolve().parents[1]/'Unreal/RainMuseum/SourceArt/Voices/dialogue.json'
    take=json.loads(manifest.read_text())
    voices=re.findall(r'VISIT_SOUND (\d+) Island_0([45]) ',log)
    assert [x[1] for x in voices]==['4','5'] and voices[0][0]=='701',voices
    reply=int(voices[1][0])
    assert abs((reply-701)/30.-take[4]['seconds']-.163)<.034,voices
    assert reply+take[5]['seconds']*30<917,voices
seen={}
for i in range(frames):
    pic=src/f'{i:04d}.png'
    data=pic.read_bytes()
    assert data[:8]==b'\x89PNG\r\n\x1a\n' and struct.unpack_from('>II',data,16)==(1920,1080)
    assert data[-8:-4]==b'IEND' and len(data)>34000,pic
    stamp=hashlib.sha256(data).digest()
    assert stamp not in seen,(pic,seen.get(stamp))
    seen[stamp]=pic
if portrait:print('Verified',frames,'interview frames,',turns,'spoken questions with voiced responses, no missing or overlapping audio.')
elif crossing:print('Verified 546 unique 1920x1080 first-person frames, 4 voices, no change to investigation state.')
else:print('Verified 2040 unique 1920x1080 gameplay frames, all ten actions, one interview and sound automation.')
