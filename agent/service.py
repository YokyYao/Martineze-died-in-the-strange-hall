"""Same-origin loopback only. The models, raw scripts and player notes are not served."""
from http.server import BaseHTTPRequestHandler,ThreadingHTTPServer
from urllib.parse import urlsplit,unquote
from pathlib import Path
import json,sys,shutil,webbrowser
from dialogue import Engine
from speech import speak, voices
ROOT=Path(__file__).resolve().parents[1]
ARCHIVE='--island' in sys.argv
PORT=8917 if ARCHIVE else 8916 if '--test' in sys.argv else 8915
if ARCHIVE:
    voices['2']=('bm_fable',.944)
    import tower,booth,dm
HOST='127.0.0.1:'+str(PORT)
ORIGIN='http://'+HOST
routes={'/':ROOT/'src/live.html','/开始游戏.html':ROOT/'src/live.html','/museum.glb':ROOT/'scene/museum.glb'}
for v in (() if ARCHIVE else json.loads((ROOT/'src/catalog.json').read_text()).values()):
    file=(ROOT/v['path']).resolve()
    if ROOT in file.parents and file.suffix.lower()=='.jpg':routes['/'+v['path']]=file
class Game(BaseHTTPRequestHandler):
    def log_message(self,fmt,*a):pass
    def hdr(self,ct,n):
        self.send_response(200);self.send_header('Content-Type',ct)
        self.send_header('Content-Length',str(n));self.send_header('Cache-Control','no-store')
        self.send_header('X-Frame-Options','DENY');self.send_header('Cross-Origin-Resource-Policy','same-origin')
        self.send_header('X-Content-Type-Options','nosniff');self.end_headers()
    def reply(self,data):
        buf=json.dumps(data,ensure_ascii=False).encode();self.hdr('application/json; charset=utf-8',len(buf));self.wfile.write(buf)
    def do_GET(self):
        if self.headers.get('Host')!=HOST:return self.send_error(403)
        path=unquote(urlsplit(self.path).path)
        if path=='/status':
            status='warmup' if not engine.ready.done() else 'ready' if not engine.ready.exception() else 'unavailable'
            return self.reply(dict(model='Qwen3-4B',status=status,scene='archive' if ARCHIVE else 'octagon',inquiry=1 if ARCHIVE else 0))
        if ARCHIVE:return self.send_error(404)
        p=routes.get(path)
        if not p or not p.is_file():return self.send_error(404)
        self.hdr({'.jpg':'image/jpeg','.glb':'model/gltf-binary','.html':'text/html; charset=utf-8'}[p.suffix],p.stat().st_size)
        try:
            with p.open('rb') as src:shutil.copyfileobj(src,self.wfile)
        except (ConnectionResetError,BrokenPipeError):pass
    def do_POST(self):
        if (self.path not in ('/talk','/voice') and not (ARCHIVE and self.path in ('/question','/reason','/desk'))) or self.headers.get('Host')!=HOST or self.headers.get('Origin')!=ORIGIN or self.headers.get_content_type()!='application/json':return self.send_error(403)
        try:
            n=int(self.headers.get('Content-Length',0))
            if not 0<n<24000:return self.send_error(413)
            data=json.loads(self.rfile.read(n))
            if not isinstance(data,dict):return self.send_error(400)
            if ARCHIVE:
                if self.path=='/desk':
                    dm.prepare(engine)
                    return self.reply(dict(preparing=True))
                if self.path=='/reason':return self.reply(dm.read(engine,data))
                if self.path=='/question':
                    if int(data.get('id',0))!=2:return self.send_error(403)
                    line=data.get('question','')
                    if not isinstance(line,str) or len(line)>188:return self.send_error(400)
                    return self.reply(tower.reading(engine,line))
                if int(data.get('id',0))!=1:return self.send_error(403)
                if self.path=='/talk':
                    # Newer builds send only the observed bit mask. A legacy
                    # caller may omit it, but a conflicting 'found' never wins.
                    import deposition
                    observed=(deposition.observed(data['observed']) if 'observed' in data
                              else 8 if '1.3' in data.get('found',[]) else 0)
                    if not all(isinstance(data.get(k,[]),list) for k in ('heard','history')):return self.send_error(400)
                    data={'id':1,'chapter':1,'scene':'archive','question':str(data['question'])[:188],
                          'found':['1.3'] if observed&8 else [],'observed':observed,
                          'history':data.get('history',[])[-deposition.HISTORY_LIMIT:],'gesture':int(data.get('gesture',0))&3,
                          'heard':data.get('heard',[])[-128:],'exhibit':int(data.get('exhibit',0)),
                          'subject':int(data.get('subject',0))}
            if self.path=='/voice':
                wav=(booth.utterance(engine,'1',str(data['en']),int(data.get('pose',-1))) if ARCHIVE
                     else speak(str(int(data['id'])),str(data['en'])))
                self.hdr('audio/wav',len(wav))
                try:self.wfile.write(wav)
                except (BrokenPipeError,ConnectionResetError):pass
                return
            result=engine.run(data)
        except (BrokenPipeError,ConnectionResetError):return
        except Exception as exc:
            print('对话暂不可用',type(exc).__name__,flush=True)
            result=dict(error='这次没有听清，请再试一次。')
        try:self.reply(result)
        except (ConnectionResetError,BrokenPipeError):pass
if __name__=='__main__':
    httpd=ThreadingHTTPServer(('127.0.0.1',PORT),Game)
    print(('巨人馆 · 本机对话  ' if ARCHIVE else '惊奇馆 · 本地对话版  ')+ORIGIN+'/   按 Control+C 关闭。',flush=True)
    engine=Engine()
    if ARCHIVE:
        def warm():
            try:
                engine.ready.result()
                engine.run(dict(id=1,scene='archive',chapter=1,history=[],found=[],question='我们见过吗？'))
                # Voice and text share one serial MLX worker. Prewarm the reference
                # voice only here, after the language model has released the GPU.
                speak('1','I am listening, Tower.')
                # Prime only the static DM instructions. Pre-recorded exchanges
                # require neither the 1.7B voice weights nor a resident second model.
                engine.worker.submit(dm.understand,engine,'我想说明我的理由。',0).result()
                print('东岛 · 恋人和主持人已就绪。',flush=True)
            except Exception as e:print('预热稍后重试',type(e).__name__,flush=True)
        import threading
        threading.Thread(target=warm,daemon=True).start()
    if '--open' in sys.argv:webbrowser.open(ORIGIN+'/')
    try:httpd.serve_forever()
    except KeyboardInterrupt:pass
    finally:httpd.server_close()
