"""Check the tracked level, voice timings and ink data. No UE install or AI needed."""
import ast
import hashlib
import json
import math
import re
import struct
import wave
import zlib
from pathlib import Path

ROOT = Path(__file__).resolve().parents[1]
GAME = ROOT/'Unreal/RainMuseum'
ARCHIVE = GAME/'Content/Archive'
PAGES = ARCHIVE/'Recall'
SRC = GAME/'Source/RainMuseum'
PASSAGE_MUSIC = ('ChDeparture','ChAboard','ChHaul','ChRooms','ChAbsence',
                 'ChPatrol','ChDawn','ChSight','ChExamine','ChDeduce',
                 'ChParlor','ChInterview','ChFolio')
PASSAGE_FOLEY = ('CabinCrossing','CabinReturn','BreakOnStone','GlassFocus',
                 'GlassRelease','CardTurn','LockedSpindle','WindowSleeve','DistantSquall','Newsprint','VaultLatch','WharfBell')
ASSETS = [
    *['Sound/'+name+'.uasset' for name in PASSAGE_MUSIC+PASSAGE_FOLEY],
    'Materials/M_TidalRock.uasset','Actors/SK_OfferWatch.uasset','Actors/SK_OfferTemperance.uasset',
    *['Meshes/SM_'+name+'.uasset' for name in
      ('LegacyVolume','EmptyLectern','RideBerth','RideSill','OfferPass','NFInlay','NFCollection')],
    *[f'Meshes/SM_{name}.uasset' for name in ('EntryCase','GalleryCase','PierOutside','PierInside')],
    *[f'Meshes/SM_VP_{name}.uasset' for name in ('PacketShip','PacketRails','HeritageHull','Shipwright')],
    *[f'VesselPatina/T_VP_{name}.uasset' for name in ('Casing','Casing_Normal','Coating','Relief','Response')],
    *[f'Materials/VesselPatina/M_VP_{name}.uasset' for name in (
        'BlackLead','Body','Boiler','Bottle','Broadsides','Bronze','Bulwark','Clinker','Cream',
        'Deadlight','DeckInk','Fibre','Packing','Plank','Signal','Spar','Spindle','Survey','Throat','Verdigris')],
    *[f'Atelier/{name}.uasset' for name in (
        'M_AT_Dermis','M_AT_Flax','M_OfferChestnut','T_AT_Chestnut','T_AT_Cordovan','T_AT_Dermis',
        'T_AT_GloveARM','T_AT_GloveN','T_AT_SkinARM','T_AT_SkinN')],
    *[f'Meshes/SM_{name}.uasset' for name in ('EastCrag','Landfall','SwellField','BowwashCurl','BowwashSpray')],
    *[f'Materials/M_{name}.uasset' for name in ('Swell','BowwashCurl','BowwashSpray')],
    *[f'Materials/Landfall/M_LF_{name}.uasset' for name in ('Basement','Bedding','Cove','Pine','Rubble','Skerry','Slip')],
    'Swell/T_SwellShoals.uasset',
    'Meshes/SM_PacketOcular.uasset', 'Materials/M_Ocular.uasset', 'Fittings/T_KeelClear.uasset',
    'Actors/SK_PierCaller.uasset','Actors/SK_PierCaller_Skeleton.uasset','Materials/M_OfferCordovan.uasset',
    'Maps/EastIsland.umap', 'Actors/SK_Lover.uasset', 'Actors/SK_Grasp.uasset',
    *[f'Hydrography/T_HY_{sheet}_{mode}.uasset' for sheet in ('Soundings','Pier') for mode in ('C','N')],
    *[f'Letterpress/T_LP_Late_{mode}.uasset' for mode in ('C','N')],
    *[f'PacketLiner/T_LN_{group}_{mode}.uasset' for group in ('Bronze','Lacquer','Timber') for mode in ('Finish','Normal')],
    *[f'LanternGallery/M_LG_{surface}.uasset' for surface in ('Walnut','Brass','Spine','Calf','Runner','Amber')],
    'Sound/mech1.uasset', 'Meshes/SM_Maquette.uasset', 'Actors/SK_Finesse.uasset',
    'Meshes/SM_QuietCast.uasset','Meshes/SM_TravellerTower.uasset',
    *[f'Meshes/SM_Trace{i:02}Base.uasset' for i in range(12)],
    *[f'Meshes/SM_Trace{i:02}Moving.uasset' for i in (2,3,4,6,9,10,11)],
    *['Meshes/SM_'+name+'.uasset' for name in
      ('CasePost','Nora','BlueStub','ProofSection','ProofTablet','BlackPlate')],
    *[f'Workbench/ArchiveSheet_{i}.uasset' for i in range(6)],
    *['Actors/SK_'+name+'.uasset' for name in ('OfferHost','OfferPalm','OfferTower','RailGuest','HelmMaster')],
    *['Meshes/SM_'+name+'.uasset' for name in (
        'OfferMark','OfferSmoke','LinerSalon','FolioGoods','Dispatch','LinerHatch','PLWheel','OilskinSet',
        'LateGazette','HydroChart','PierList','LanternGallery',
        'CJGateL','CJGateR','CJSurround','CJSash','CRStudy1','CRStudy2','CRStudy3','CRStudy4')],
    *['Sound/'+name+'.uasset' for name in
      ('UnderDeck','ByRail','PortSteps','FobUp','FobDown','Escapement','PassToken','Graphite','Sleeve')]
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
    config = (GAME/'Config/DefaultGame.ini').read_text()
    assert config.count('Path="Archive/Recall"') == 1
    for asset_set in ('Atelier', 'VesselPatina', 'Swell'):
        assert f'DirectoriesToAlwaysCook=(Path="/Game/Archive/{asset_set}")' in config
    check_pier_call()
    print(f'{len(ASSETS)} key packages and {len(refs)} distinct spoken interview clips found.')

def check_pier_call():
    # Match PierCaller.inl. A row begins with the door angle followed by
    # one translation and a unit quaternion for every bone.
    take = (PAGES/'pier-call.keys').read_bytes()
    magic, bones, count, hz, begin, end = struct.unpack_from('<4sIIIff', take)
    assert (magic, bones, count, hz, begin, end) == (b'FERR', 26, 361, 60, -.5, 5.5)
    assert count == 1+round((end-begin)*hz)
    poses = list(struct.iter_unpack(f'<{1+7*bones}f', take[24:]))
    assert len(poses) == count
    for i, pose in enumerate(poses):
        assert all(map(math.isfinite, pose)), i
        for start in range(4, 7*bones+1, 7):
            assert abs(sum(x*x for x in pose[start:start+4])-1.) < .0001, (i, start)
    assert abs(poses[0][0]) < .01 and 74 < poses[-1][0] < 83
    assert max(abs(a[0]-b[0]) for a,b in zip(poses,poses[1:])) < 1.5
    # Reconstruct the grip centre from the glove, independently of the baker.
    # Permit a millimetre of error through the very last syllable of the call.
    aim = (-3.29580764, -.60251748, 8.95287801)
    def miss(row):
        a = math.radians(row[0])
        c, s = math.cos(a), math.sin(a)
        handle = (-64.4+8.866*c+95.9*s, 105.8+8.866*s-95.9*c, 110.1)
        start = 1+7*11
        wrist = row[start:start+3]
        x,y,z,w = row[start+3:start+7]
        def cross(v):
            i,j,k = v
            return y*k-z*j, z*i-x*k, x*j-y*i
        u = cross(aim)
        rotated = [d+2*(w*e+f) for d,e,f in zip(aim,u,cross(u))]
        return math.dist(handle,[a-b for a,b in zip(wrist,rotated)])
    held = [row for i,row in enumerate(poses) if 0 <= i/hz+begin <= 4.272]
    limit = max(map(miss, held))
    assert limit < .1 and miss(poses[-1])>40., limit
    right = [p[1+7*16+2] for p in held[round(2.45*hz):]]
    assert max(right)-right[0]>30. and max(right)-right[-1]>40.
    print(f'Pier call at {hz} Hz, {bones} bones, {count} poses. Hand on pull for {len(held)} samples.')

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

def check_crossing():
    source=(SRC/'PacketLines.inl').read_text()
    rows=re.findall(r'\{TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),TEXT\("([^"]+)"\),([\d.]+)f\}',source)
    assert len(rows)==64 and 'Group LoverOne={15,3}' in source
    audition=(4,5,7,15,16,17)
    assert [rows[n][0] for n in audition]==['管家','管家','恋人','塔','恋人','恋人']
    unique=set()
    for i,(actor,zh,en,duration) in enumerate(rows):
        source=PAGES/f'crossing{i:02d}.voice'
        with wave.open(str(source)) as f:
            assert f.getparams()[:3]==(1,2,24000)
            frames=f.getnframes()
            data=f.readframes(frames)
        assert len(data)==2*frames==source.stat().st_size-44
        assert abs(frames/24000-float(duration))<.000001
        unique.add(hashlib.sha256(data).digest())
        if actor in ('恋人','船长'):
            blend=source.with_suffix('.keys').read_bytes()
            assert len(blend)==4*(frames//400+2) and max(blend)>25 and blend[-8:]==bytes(8)
    assert len(unique)==len(rows)
    # Check that the translated beats can be read before automatic advance.
    split=(SRC/'PacketBeats.inl').read_text()
    entries=re.findall(r'\{(\d+),([\d.]+)f,([\d.]+)f,TEXT\("([^"]+)"\),TEXT\("([^"]+)"\)\}',split)
    last={}
    for ix,start,end,zh,en in entries:
        k=int(ix)
        assert last.get(k,0)<=float(start)<float(end)<=float(rows[k][3])+.31,(k,start,end)
        assert re.search('[A-Za-z]',en) and re.search('[\u4e00-\u9fff]',zh),(k,zh,en)
        last[k]=float(end)
    assert {0,1,2,3,6,7,39,42,44,45,47,50}<=set(last)
    # The captain and Tower share clip 06 for a continuous camera move.
    # Check who actually speaks, the exact captions and where the lips stop.
    script={node.targets[0].id:ast.literal_eval(node.value) for node in
            ast.parse((ROOT/'agent/pier_script.py').read_text()).body if isinstance(node,ast.Assign)}
    intro=script['INTRO']
    assert set(intro)==set(range(8))|{66} and intro[66][0]=='塔'
    for k in range(8):
        parts=[p for j,p in enumerate(intro[k][1]) if (k,j) not in script['CUT_LINES']]
        if k==6:parts+=intro[66][1]
        assert rows[k][:3]==(intro[k][0],''.join(zh for en,zh in parts),' '.join(en for en,zh in parts)),k
        assert [(en,zh) for ix,a,b,zh,en in entries if int(ix)==k]==parts,k
    assert set(script['CABIN']).isdisjoint(script['RETAINED'])
    rest=script['CABIN']|script['RETAINED']
    assert set(rest)==set(range(8,64))
    for k,(en,zh) in rest.items():assert rows[k][1:3]==(zh,en),k
    handoff=float(re.search(r'ReportAt=([0-9.]+)f',split)[1])
    dock=[(float(a),float(b)) for ix,a,b,zh,en in entries if int(ix)==6]
    assert dock[2][0]<handoff<dock[3][0]
    captain=(PAGES/'crossing06.keys').read_bytes()
    mouth_end=4*round(60*handoff)
    assert max(captain[:mouth_end])>24 and max(captain[mouth_end+4*15:])==0
    manifest=(SRC/'ChannelScore.inl').read_text()
    assert all(('TEXT("'+k+'")') in manifest for k in PASSAGE_MUSIC+PASSAGE_FOLEY)
    assert len(zlib.decompress((PAGES/'frontispiece.type').read_bytes()))==1536*1152*4
    for k in ('pocket','dial','hour','minute','seconds'):
        with (PAGES/('chrono-'+k+'.png')).open('rb') as f:assert f.read(8)==b'\x89PNG\r\n\x1a\n'
    print(f'{len(rows)} passage cues, speaker tags, timings, lip keys and pocket watch verified.')

def check_ink():
    for i in (35,36,37):
        shape=(PAGES/f'mouth{i:02}.keys').read_bytes()
        with wave.open(str(PAGES/f'folio{i:02}.voice')) as audio:
            assert len(shape)==4*(audio.getnframes()//400+2)
        assert max(shape)>35 and shape[-8:]==bytes(8)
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
    check_crossing()
    check_ink()
