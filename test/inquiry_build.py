"""Check real native screenshots and recorded exchanges, never raw player input."""
import sys,hashlib
from pathlib import Path
from PIL import Image,ImageStat
from buildcheck import bundle
root=Path(__file__).resolve().parents[1]
def audit(folder):
    for first,count in [(157,12),(169,6)]:
        entry=(folder/f'Check-{first}.txt').read_text().split()
        info=dict(zip(entry[::2],entry[1::2]))
        for k,expected in dict(view=first,frames=count,notebook=10,actor=1,carriage=1,beds=3,meshes=81,nanite=59,sounds=101).items():
            assert int(info[k])==expected,info
        if first==157:
            assert abs(float(info['tower'])-3.614)<.025,info
            assert abs(float(info['livevoice'])-6.254)<.025,info
    seen=set()
    for i in range(157,175):
        path=folder/f'UE_{i}.png'
        with Image.open(path) as im:
            assert im.size==(1920,1080)
            im=im.convert('RGB')
            key=hashlib.sha256(im.tobytes()).hexdigest()
            assert key not in seen
            seen.add(key)
            s=ImageStat.Stat(im.convert('L'))
            assert 8<s.mean[0]<180 and s.stddev[0]>10,(i,s.mean,s.stddev)
    print('18 distinct native 1080p captures, actor, table, pages, speech and scene audio verified')
if __name__=='__main__':
    bundle(root/'巨人馆·Unreal.app')
    audit(Path(sys.argv[1]) if len(sys.argv)>1 else root/'tmp/ue/inquiry/shipping')
