"""Verify a local arm64 game, independent of the editor or its asset registry.
python test/buildcheck.py '巨人馆·Unreal.app' tmp/ue/ship4proof
"""
import argparse
import hashlib
import plistlib
import re
import subprocess
from pathlib import Path
from PIL import Image

def bundle(app):
    subprocess.run(['codesign','--verify','--deep','--strict',str(app)],check=True)
    info=plistlib.loads((app/'Contents/Info.plist').read_bytes())
    assert info['CFBundleIdentifier']=='local.sevalin.rainmuseum'
    assert info['CFBundleDisplayName']=='巨人馆·Unreal'
    exe=info['CFBundleExecutable']
    assert exe=='RainMuseum-Mac-Shipping'
    arm=subprocess.check_output(['lipo','-archs',str(app/'Contents/MacOS'/exe)]).decode()
    assert arm.strip()=='arm64',arm
    scopes=plistlib.loads(subprocess.check_output(['codesign','--display','--xml','--entitlements','-',str(app)],stderr=subprocess.DEVNULL))
    assert scopes.get('com.apple.security.app-sandbox') and not scopes.get('com.apple.security.network.client')
    assert not scopes.get('com.apple.security.network.server')
    assert not scopes.get('com.apple.security.get-task-allow')
    versionFile=Path(__file__).resolve().parent.parent/'Unreal/RainMuseum/Config/DefaultGame.ini'
    version=re.search(r'^ProjectVersion=(.+)$',versionFile.read_text(),re.M)[1]
    assert info['CFBundleShortVersionString']==version,(info['CFBundleShortVersionString'],version)
    folder=app/'Contents/UE/RainMuseum/Content/Paks'
    for suffix in ('pak','utoc','ucas'):
        f=folder/('RainMuseum-Mac.'+suffix)
        assert f.is_file() and f.stat().st_size>512
    print('Standalone bundle ·',info['CFBundleDisplayName'],info['CFBundleShortVersionString'],arm.strip(),
          '· signature, offline sandbox and three containers checked.')

def proof(folder,live):
    groups={97:27,96:7,95:5,94:9,93:10,92:7,91:10,90:8,89:5,101:18,121:6,131:18,151:6}
    if live:groups.update({17:1,100:1})
    for k,frames in groups.items():
        f=folder/f'Check-{k}.txt'
        s=f.read_text()
        fields=s.split()
        info=dict(zip(fields[::2],fields[1::2]))
        assert int(info['view'])==k and int(info['frames'])==frames,f
        assert int(info['meshes'])==81 and int(info['nanite'])==59,s
        assert int(info['actor'])==int(info['carriage'])==1 and int(info['notebook'])==28,s
        assert int(info['sounds'])==101 and int(info['beds'])==3,s
        if k in (17,100):
            assert float(info['tower'])>.5,s
            if k==17:assert float(info['livevoice'])>.5,s
            print(s)
    seen=set()
    for number in list(range(1,89))+list(range(101,119))+list(range(121,127))+list(range(131,149))+list(range(151,157))+([100] if live else []):
        path=folder/f'UE_{number:02d}.png'
        assert path.stat().st_size>90000,path
        with Image.open(path) as pic:
            assert pic.size==(1920,1080),path
            rgb=pic.convert('RGB')
            digest=hashlib.sha256(rgb.tobytes()).digest()
            assert digest not in seen,path
            seen.add(digest)
            lo,hi=rgb.convert('L').getextrema()
            assert hi-lo>72,(number,lo,hi)
    print(len(seen),'distinct native captures at 1920x1080 · 81 tagged meshes, 59 Nanite, 101 sounds, three live beds.')

if __name__=='__main__':
    p=argparse.ArgumentParser()
    p.add_argument('app',type=Path)
    p.add_argument('proof',type=Path,nargs='?')
    p.add_argument('--offline',action='store_true')
    a=p.parse_args()
    bundle(a.app)
    if a.proof:proof(a.proof,not a.offline)
