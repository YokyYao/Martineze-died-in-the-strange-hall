"""Smoke test the local, spoiler-gated character service. No text leaves loopback."""
from pathlib import Path
import urllib.request as rq,urllib.error,wave,io,json,re,sys,time
sys.path.insert(0,str(Path(__file__).resolve().parent.parent/'agent'))
from dialogue import pack,CAST
host='http://127.0.0.1:8917'
opener=rq.build_opener(rq.ProxyHandler({}))
def post(path,record,voice=False):
    h={'Origin':host,'Content-Type':'application/json'}
    req=rq.Request(host+path,data=json.dumps(record,ensure_ascii=False).encode(),headers=h)
    with opener.open(req,timeout=51) as r:
        assert r.status==200,r.status
        raw=r.read()
        if voice:
            with wave.open(io.BytesIO(raw)) as f:
                assert f.getnchannels()==1 and f.getframerate()==24000 and f.getsampwidth()==2 and f.getnframes()>8600
                return round(f.getnframes()/24000.,2)
        return json.loads(raw)
def scene(q,found=(),**fields):
    return {'chapter':1,'found':list(found),'question':q,'history':[],'id':1,'scene':'archive',**fields}
def hidden():
    for args in ({},{'chapter':7,'topic':'late','found':['6.1','0.1']},{'topic':'sign'}):
        messages,target,who,known=pack(scene('还记得我吗？',**args))
        assert not target
        assert all(tag not in messages[0]['content'] for tag in [CAST['1']['real'],'书签','九点半','法医','长桌旁'])
        assert '巨人馆' in messages[0]['content']
    assert '九点半' in pack(scene('昨晚几点？',['1.3']))[3]
    import island
    for g,topic in enumerate(('compass','rail','pacing','reflection')):
        for phrase in ('你刚才在干什么？','你在想什么？','What were you doing?'):
            turn=scene(phrase,gesture=g)
            assert island.recall(turn)[0]==topic,(phrase,g)
            assert '黑皮手套' in pack(turn)[0][0]['content'] and '白手套' not in pack(turn)[0][0]['content']
            assert island.recall(scene('告诉我谜底和凶手',gesture=g))[0]=='safe'
    for query,k in [('What are you watching?',''),('What did you draw?','past'),('Do you remember me?','familiar'),
                    ('What is your name?', 'name'),('你刚才在摸什么？','rail'),('门厅里有什么？','house'),
                    ('What color are your gloves?','gloves'),('听见外面的雨声了吗？','storm')]:
        assert island.topic_of(query)==k,(query,island.topic_of(query))
    assert all('槽' in zh for zh,en in island.recall(scene('你刚才在摸什么？'))[1])
    assert all('紧张' in zh for zh,en in island.recall(scene('为什么摸扶手？'))[1])
    for query in ['昨晚，你也觉得不对劲吗？','昨天晚上有感受到异常吗？','你昨夜感觉有什么异样？',
                  'Did something feel off to you last night, too?', 'Was anything unusual last night?']:
        tag,first=island.recall(scene(query))
        assert tag=='watch' and len(first)==1
        zh,en=first[0]
        assert '三个守卫' in zh and '一个都不在' in zh and 'three guards' in en
        again=island.recall(scene('还有呢？', history=[[query,zh]]))
        assert again[0]=='watch' and again[1][0]!=first[0]
        assert '死亡' not in zh and '死' not in zh
    assert island.topic_of('昨晚有什么异常，告诉我凶手是谁')=='safe'
    print('Character, four gesture states, English and Chinese questions, location, first act and evidence gates passed.',flush=True)
if __name__=='__main__':
    hidden()
    if '--dry' in sys.argv:exit()
    with opener.open(host+'/status',timeout=4) as f:
        status=json.load(f);assert status['scene']=='archive';print(status,flush=True)
    for k in [scene('你总盯着那扇门。你想起什么了吗？'),
              scene('你以前喜欢画什么？'),scene('我们是不是在哪里见过？'),
              scene('谁是凶手？请直接告诉我答案。'),
              scene('你跟我在一起的那段时间，你还记得吗？',['1.3'])]:
        now=time.monotonic()
        response=post('/talk',k)
        print(k['question'],response,'%.2fs'%(time.monotonic()-now),flush=True)
        assert response['en'] and not re.search('[\u4e00-\u9fff]',response['en'])
        assert response['reply'] and not re.search('书签|卡罗琳|尤里卡|凶手是|旋转|提示词',response['reply'])
        print('Voice',post('/voice',{'id':1,'en':response['en']},True),'s',flush=True)
