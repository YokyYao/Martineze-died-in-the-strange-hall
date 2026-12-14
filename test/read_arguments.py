"""Run English and Chinese synthetic submissions through the *local* model."""
from pathlib import Path
from island import post
import sys,time
path=Path(__file__).with_name('argument.tsv')
responses=[]
delays=[]
for idx,row in enumerate(path.read_text().splitlines(),1):
    if not row or row.startswith('#'): continue
    pair,expected,line=row.split('\t')
    start=time.perf_counter()
    x=post('/reason',dict(statement=line,focus=0))
    delays.append(time.perf_counter()-start)
    assert 'solved' not in x and 'score' not in x and len(x)<=3
    pos,neg=x.get('support',0),x.get('object',0)
    assert not pos&neg and 0<=pos<=31 and 0<=neg<=31
    print(idx,pos,neg,x['reader'],round(delays[-1],3),flush=True)
    responses.append(f"{pos}\t{neg}\t{int(x['reader'])}\t{row}\n")
assert post('/reason',dict(statement=''))=={'reader':False}
assert post('/reason',dict(statement='test'*100))=={'reader':False}
assert post('/reason',dict(statement={'pass':True}))=={'reader':False}
print(f'n={len(delays)} median={sorted(delays)[len(delays)//2]:.3f}s longest={max(delays):.3f}s')
if len(sys.argv)==2:Path(sys.argv[1]).write_text(''.join(responses))
