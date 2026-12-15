"""Check speech, memory and reasoning over the game's isolated stdio protocol.

Run from the repository with agent/.venv/bin/python test/chapter_actor.py.
An optional bundled test harness may be supplied instead. The signed helper
inside a shipping game must be launched by the game itself under App Sandbox.
"""
import subprocess,json,sys,time,base64,os,io,wave,select
from pathlib import Path
root=Path(sys.argv[1]).resolve() if len(sys.argv)>1 else Path(__file__).resolve().parents[1]
if root.suffix=='.app':root=root/'Contents/Resources/EastActor'
env={k:os.environ[k] for k in ('HOME','TMPDIR','USER') if k in os.environ}
env.update(PATH='/usr/bin:/bin',LANG='en_US.UTF-8')
probe=root.parent.parent/'MacOS/ActorTester'
if probe.is_file():
    args=[probe]
elif (root/'agent/.venv/bin/python').is_file():
    args=[root/'agent/.venv/bin/python','-I','-S','-B','-u',root/'agent/actor_worker.py']
else:
    raise SystemExit('请先运行 bash 安装本地对话.command。独立版请通过游戏的 -RainVerify -RainInputTest 测试。')
app=subprocess.Popen(args,
                     cwd=root,env=env,stdin=subprocess.PIPE,stdout=subprocess.PIPE)
def recv(ticket):
    assert select.select([app.stdout],[],[],95)[0], 'timeout'
    line=app.stdout.readline()
    assert line and line.startswith(('%d '%ticket).encode()),line[:50]
    payload=base64.b64decode(line.rstrip(b'\n').split(b' ',1)[1])
    assert payload, 'negative reply'
    if payload.startswith(b'RIFF'):
        with wave.open(io.BytesIO(payload)) as f:
            assert f.getnchannels()==1 and f.getframerate()==24000 and f.getnframes()>24000
        return len(payload)
    return json.loads(payload)
def request(seq,path,**body):
    start=time.monotonic()
    app.stdin.write((json.dumps(dict(seq=seq,path='/'+path,data=body))+'\n').encode())
    app.stdin.flush()
    answer=recv(seq)
    print(seq,path,round(time.monotonic()-start,2),list(answer.keys()) if isinstance(answer,dict) else answer,flush=True)
    return answer
try:
    print(recv(0),flush=True)
    denial=request(1,'talk',id=1,question='验尸报告上写着什么？',observed=0,found=['1.3'])
    assert '十一点' not in denial['reply'] and '九点四十五' not in denial['reply']
    read=request(2,'question',id=2,question='昨晚你觉得哪里不对劲？')
    assert read.get('wav') and len(read['wav'])>10000
    talk=request(3,'talk',id=1,question='我一直记得你手上的味道。你还记得我吗？',observed=1)
    assert talk.get('reply') and talk.get('en')
    voice=request(4,'voice',id=1,pose=51,en='Wait a little, Tower. I need a moment to remember that night.')
    assert voice>24000
    assert request(5,'desk')['preparing']
    dm=request(6,'reason',statement='整座馆倒悬着，机关让门柄朝上才灵，人被黑垫掩在底下。',focus=0)
    print('DM',dm,flush=True)
    assert dm['reader'] and dm['support']&7
    question='昨晚和今早我们站在同一扇窗外吗？'
    missing=request(7,'talk',id=1,question=question,observed=0,exhibit=8)
    assert missing.get('link')!=8
    window=request(8,'talk',id=1,question=question,observed=128,exhibit=8)
    assert window.get('link')==8,window
    again=request(9,'talk',id=1,question='你说那两次分别看到了什么？',observed=128,
                  heard=[window['token']],history=[[question,window['reply']]])
    assert again.get('link')==8 and again.get('token')!=window['token'],again
    print('PASS · isolated actor, locked testimony, speech, review, last window and follow-up',flush=True)
finally:
    app.stdin.close()
    try:app.wait(timeout=9)
    except subprocess.TimeoutExpired:
        app.terminate();app.wait(timeout=8)
