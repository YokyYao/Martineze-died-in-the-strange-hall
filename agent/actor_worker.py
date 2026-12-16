"""Local, single-process actor. Protocol is private to the game, with no HTTP listener.

Commands arrive as UTF-8 objects, one per line. The response is an integer ticket,
a space, base64 payload (UTF-8 JSON or a WAV), and LF. Ticket zero marks readiness.
An empty payload marks failure. Dialogue and reasoning are never written to disk.
"""
import sys, os, json, base64
from pathlib import Path

def dispatch(engine, path, data):
    import dm, tower, booth, deposition
    if not isinstance(data,dict):
        raise ValueError('expected an object')
    if path=='/desk':
        dm.prepare(engine)
        return dict(preparing=True)
    if path=='/reason':
        return dm.read(engine,data)
    if path=='/question' and data.get('id')==2:
        line=data.get('question','')
        if not isinstance(line,str) or not 1<=len(line)<=188:
            raise ValueError('bad question')
        return tower.reading(engine,line)
    if data.get('id')!=1:
        raise ValueError('unknown witness')
    if path=='/voice':
        return booth.utterance(engine,'1',str(data['en']),int(data.get('pose',-1)))
    if path!='/talk' or not all(isinstance(data.get(k,[]),list) for k in ('heard','history')):
        raise ValueError('bad operation')
    observed=deposition.observed(data.get('observed',0))
    return engine.run(dict(id=1,chapter=1,scene='archive',question=str(data['question'])[:188],
        found=['1.3'] if observed&8 else [],observed=observed,history=data.get('history',[])[-deposition.HISTORY_LIMIT:],
        gesture=int(data.get('gesture',0))&3,heard=data.get('heard',[])[-128:],
        exhibit=int(data.get('exhibit',0)),subject=int(data.get('subject',0))))

def embedded_phonemes():
    """One serial, British English phonemizer, loaded from the signed bundle.
    The default backend copies a dylib to a writable temporary directory per
    phonemizer. An App Sandbox cannot load executable code from such a copy.
    Only the short link to the speech *data* can live in the container.
    """
    import ctypes,tempfile,functools,atexit
    import espeakng_loader
    import phonemizer.backend.espeak.wrapper as wrapper
    from phonemizer.backend.espeak.api import EspeakAPI
    class ReadOnlyLibrary(EspeakAPI):
        def __init__(self):
            self._library_path=Path(espeakng_loader.get_library_path()).resolve(strict=True)
            self._library=ctypes.CDLL(str(self._library_path))
            self.data=tempfile.TemporaryDirectory(prefix='ph-')
            path=self._data_path_argument(espeakng_loader.get_data_path(),self._version(),self.data.name)
            if self._library.espeak_Initialize(2,0,path,0)<=0:
                raise RuntimeError('phoneme dictionary')
            atexit.register(self._library.espeak_Terminate)
    single=functools.lru_cache(maxsize=1)(ReadOnlyLibrary)
    wrapper.EspeakAPI=lambda library,data_path:single()

def metal_ready():
    """Check a handful of events before importing MLX. Some devices can
    create a command queue but cannot allocate any synchronization events.
    """
    import ctypes as ct
    import ctypes.util
    if sys.platform!='darwin' or '--cpu' in sys.argv:return False
    try:
        metal=ct.CDLL('/System/Library/Frameworks/Metal.framework/Metal')
        metal.MTLCreateSystemDefaultDevice.restype=ct.c_void_p
        device=metal.MTLCreateSystemDefaultDevice()
        if not device:return False
        objc=ct.CDLL('/usr/lib/libobjc.A.dylib')
        pick=objc.sel_registerName
        pick.restype=ct.c_void_p
        pick.argtypes=[ct.c_char_p]
        msg=ct.CFUNCTYPE(ct.c_void_p,ct.c_void_p,ct.c_void_p)(('objc_msgSend',objc))
        free=ct.CFUNCTYPE(None,ct.c_void_p,ct.c_void_p)(('objc_msgSend',objc))
        events=[]
        try:
            for _ in range(12):
                event=msg(device,pick(b'newSharedEvent'))
                if not event:return False
                events.append(event)
            return True
        finally:
            for item in events:free(item,pick(b'release'))
            free(device,pick(b'release'))
    except (OSError,AttributeError):
        return False

def main():
    # Only this descriptor carries protocol traffic. Keep model diagnostics separate.
    output=os.fdopen(os.dup(1),'wb')
    os.dup2(2,1)
    def send(seq,value):
        if not isinstance(value,bytes):
            value=json.dumps(value,ensure_ascii=False,separators=(',',':')).encode()
        output.write(str(seq).encode('ascii')+b' '+base64.b64encode(value)+b'\n')
        output.flush()

    root=Path(__file__).resolve().parent
    site=Path(sys.executable).parent.parent/'lib/python3.11/site-packages'
    sys.path[:0]=[str(root),str(site)]
    # The compatibility binaries are optional and isolated from the wheel.
    fallback=compat=False
    if '--compat' in sys.argv or not metal_ready():
        for kind in ('compat','cpu'):
            if kind=='compat' and '--cpu' in sys.argv:continue
            extension=root/'runtime'/kind
            if (extension/'mlx/lib/libmlx.dylib').is_file():
                sys.path.insert(0,str(extension))
                fallback=kind=='cpu'
                compat=kind=='compat'
                break
    if fallback:os.environ['RAIN_CPU']='1'
    os.environ.update(HF_HUB_OFFLINE='1',TRANSFORMERS_OFFLINE='1',HF_HUB_DISABLE_TELEMETRY='1',
                      TOKENIZERS_PARALLELISM='false',RAIN_ARCHIVE_ONLY='1',JOBLIB_MULTIPROCESSING='0',OMP_NUM_THREADS='2',
                      OPENBLAS_NUM_THREADS='1',VECLIB_MAXIMUM_THREADS='2')
    # The archive is entirely local. Even optional telemetry libraries cannot open a socket.
    def network_guard(event,args):
        if event in ('socket.connect','socket.bind','socket.getaddrinfo','socket.sendto'):
            raise PermissionError('offline actor')
    sys.addaudithook(network_guard)
    from dialogue import Engine
    import speech,booth,dm,tower,island
    embedded_phonemes()
    speech.voices['2']=('bm_fable',.944)
    actor=Engine()
    actor.ready.result()
    send(0,dict(ready=True,scene='archive',protocol=1,cpu=fallback,compat=compat))
    for command in sys.stdin.buffer:
        seq=-1
        try:
            if len(command)>65536:
                raise ValueError('overlong request')
            item=json.loads(command)
            seq=int(item['seq'])
            if seq<=0:raise ValueError('invalid sequence')
            reply=dispatch(actor,item['path'],item['data'])
        except Exception as error:
            print('RAIN_ACTOR_FAILED',type(error).__name__,file=sys.stderr,flush=True)
            reply=b''
        send(seq,reply)
    actor.worker.shutdown(wait=True,cancel_futures=True)
if __name__=='__main__':
    try:main()
    except BrokenPipeError:pass
