"""Prepare only the *authored* new archive questions and testimony. Offline, no live I/O."""
import os,sys,time
os.environ.update(HF_HUB_OFFLINE='1', TRANSFORMERS_OFFLINE='1', TOKENIZERS_PARALLELISM='false')
import booth, deposition
from register import align

def records():
    allowed={('1',en) for row in deposition.NOTES.values() for zh,en in row[3:]}
    allowed.update(('2',en) for zh,en in deposition.ASK+deposition.FOLLOW)
    for label,who,en,mood,i in booth.entries():
        if (who,en) in allowed:
            yield label,who,en,mood,i,booth.LIB/(booth.identity(who,en)+'.wav')

def run():
    booth.LIB.mkdir(parents=True,exist_ok=True)
    left=[r for r in records() if not r[-1].is_file()]
    print(len(left),'new readings',flush=True)
    failed=[]
    for n,(key,who,en,mood,i,path) in enumerate(left):
        if '--list' in sys.argv:
            print(key,en)
            continue
        started=time.perf_counter()
        for alt in (0,2,4,6):
            try:
                x=booth.perform(booth.details(who,en,mood,i,alt))
                sec=len(x)/24000.
                words=len(en.split())
                if sec<max(.61,words*.162) or sec>min(16,2.2+words*.672):
                    raise ValueError('speech rate')
                curve=align(x,en) if who=='1' else None
                buf=booth.pack(x,curve)
                if who=='1' and b'VSME' not in buf:raise ValueError('timing')
                temp=path.with_suffix('.wav.stage')
                temp.write_bytes(buf)
                if not path.exists():temp.replace(path)
                print(n+1,key,round(sec,2),'seconds',round(time.perf_counter()-started,1),'wall',path.name,flush=True)
                break
            except (ValueError,RuntimeError) as err:
                print(key,alt,'retake',str(err)[:80],flush=True)
        else:failed.append(key)
    if failed:raise SystemExit(str(failed))

if __name__=='__main__':run()
