"""Check the tracked level, voice timings and ink data. No UE install or AI needed."""
import ast
import hashlib
import json
import re
import wave
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT/'Unreal/RainMuseum'
ARCHIVE = GAME/'Content/Archive'
PAGES = ARCHIVE/'Recall'
SRC = GAME/'Source/RainMuseum'
ASSETS = [
    'Maps/EastIsland.umap', 'Actors/SK_Lover.uasset', 'Actors/SK_Grasp.uasset',
    'Sound/mech1.uasset', 'Meshes/SM_Maquette.uasset', 'Actors/SK_Finesse.uasset',
    'Meshes/SM_QuietCast.uasset','Meshes/SM_TravellerTower.uasset',
    *[f'Meshes/SM_Trace{i:02}Base.uasset' for i in range(12)],
    *[f'Meshes/SM_Trace{i:02}Moving.uasset' for i in (2,3,4,6,9,10,11)],
    *['Meshes/SM_'+name+'.uasset' for name in
      ('CasePost','Nora','BlueStub','ProofSection','ProofTablet','BlackPlate')],
    *[f'Workbench/ArchiveSheet_{i}.uasset' for i in range(6)]
]

def validate_assets():
    for name in ASSETS:
        asset = ARCHIVE/name
        with asset.open('rb') as f:
            assert asset.stat().st_size > 1024 and f.read(4)==b'\xc1\x83\x2a\x9e', name
    refs = set(re.findall(r'TEXT\("([0-9a-f]{24})"\)', (SRC/'RecallBank.inl').read_text()))
    assert len(refs) >= 176
    for key in refs:
        assert (PAGES/(key+'.voice')).stat().st_size > 24000, key
    assert (GAME/'Config/DefaultGame.ini').read_text().count('Path="Archive/Recall"') == 1
    print(f'{len(ASSETS)} key packages and {len(refs)} distinct spoken interview clips found.')

def check_narration():
    # Read the script as data. This test must not load MLX, launch an audio
    # device, call an external model, or regenerate any performance.
    script = ast.parse((ROOT/'agent/folio_voice.py').read_text())
    book = next(ast.literal_eval(n.value) for n in script.body if isinstance(n,ast.Assign)
                and getattr(n.targets[0],'id','')=='BOOK')
    adds = [ast.literal_eval(n.value) for n in script.body if isinstance(n,ast.AugAssign)
            and getattr(n.target,'id','')=='BOOK']
    props=re.findall(r'\{[-.\df, ]+,"([^"]+)",\s*"([^"]+)",\s*"([^"]+)"\}',(SRC/'TraceList.h').read_text())
    assert len(props)==12 and len(adds)==2
    book+=adds[0]+[[(en,zh)] for title,zh,en in props]+adds[1]
    cues = (SRC/'DiaryText.inl').read_text()
    lines = re.findall(r'\{([\d.]+)f,([\d.]+)f,TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)\}',cues)
    leaves = re.findall(r'\{(\d+),(\d+),([\d.]+)f\}',cues)
    assert len(book)==len(leaves)==39
    clips=set()
    offset=0
    total=0.
    for i,(begin,n,duration) in enumerate(leaves):
        path=PAGES/f'folio{i:02}.voice'
        assert int(begin)==offset and int(n)==len(book[i]), path
        with wave.open(str(path)) as reader:
            assert reader.getparams()[:3]==(1,2,24000), path
            size=reader.getnframes()
            samples=reader.readframes(size)
        assert len(samples)==size*2==path.stat().st_size-44, path
        clips.add(hashlib.sha256(samples).digest())
        assert abs(size-float(duration)*24000)<1, path
        last=0.
        for en,zh in book[i]:
            start,end,translation,original=lines[offset]
            assert en==original
            assert re.search('[A-Za-z]',en) and re.search('[\u4e00-\u9fff]',zh), (i,offset)
            assert (translation==zh and abs(last-float(start))<.00002 and
                    float(end)>last+.32), (i,offset)
            raw=samples[2*round(last*24000):2*round(float(end)*24000)]
            assert len(set(raw[1::2]))>8, (path,offset)
            last=float(end)
            offset+=1
        assert last==float(duration),path
        total+=last
    assert offset==len(lines) and len(clips)==len(leaves)
    print(f'{len(leaves)} English recordings, {offset} Chinese subtitle cues, {total:.2f}s verified.')

def check_ink():
    for i in (35,36,37):
        shape=(PAGES/f'mouth{i:02}.keys').read_bytes()
        assert len(shape)%4==0 and max(shape)>35
    assert len(zlib.decompress((PAGES/'inscriptions.type').read_bytes()))==1280*1472*4
    for name in ['stock']+[f'ink{i:02}' for i in (0,4,*range(6,28)) if i not in (14,21)]:
        raw=zlib.decompress((PAGES/(name+'.leaf')).read_bytes())
        assert len(raw)==2160*1440*4,name
        if name in ('ink06','ink07','ink08'):
            marks=set(raw[3::4])
            # Each line has a 63-step time slot. White margins consume no ink.
            assert 0 in marks and max(marks)<=253, name
            for part in range(4):
                first=1+63*part
                assert len(marks.intersection(range(first,first+63)))>=15, (name,part)
        elif name=='stock':
            assert set(raw[3::4])=={255}
        else:
            assert set(raw[3::4])=={0,1}
    print('Journal stock, ink, lips and titles verified.')

if __name__=='__main__':
    validate_assets()
    check_narration()
    check_ink()
