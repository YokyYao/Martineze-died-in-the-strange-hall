import io,wave,threading,functools
from pathlib import Path
import numpy as np
import onnxruntime
onnxruntime.disable_telemetry_events()
from kokoro_onnx import Kokoro
folder=Path(__file__).parent/'voices'
voices={'1':('bf_emma',.95),'3':('af_heart',1.055),'4':('bm_george',.92),'5':('am_michael',.98),'6':('af_bella',1.015)}
lock=threading.Lock()
@functools.lru_cache(maxsize=1)
def model():
    return Kokoro(str(folder/'kokoro-v1.0.onnx'),str(folder/'voices-v1.0.bin'))
@functools.lru_cache(maxsize=35)
def speak(who,line,expression=False):
    voice,speed=voices[who]
    if not line or len(line)>810:raise ValueError('台词长度')
    with lock:
        offer=model()
        timed=expression and getattr(offer,'has_timings',False)
        call=offer.create_timed if timed else offer.create
        signal,sr,*times=call(line,voice=voice,speed=speed,lang='en-gb' if voice[0]=='b' else 'en-us',sentence_pause=.205)
    signal=signal.astype(np.float32)
    peak=float(np.max(np.abs(signal)))
    if not np.isfinite(peak) or peak<.0001:raise ValueError('没有可用音频')
    signal=signal*(.83/peak)
    stream=io.BytesIO()
    with wave.open(stream,'wb') as wav:
        wav.setnchannels(1);wav.setsampwidth(2);wav.setframerate(sr)
        wav.writeframes((signal*32767).astype('<i2').tobytes())
    if timed and times:
        from articulation import muscles,attach
        return attach(stream.getvalue(),muscles(signal,times[0]))
    return stream.getvalue()
if __name__=='__main__':
    for k in voices:
        data=speak(k,'Tower, it has been such a long time. Do you still remember me?')
        print(voices[k],len(data),flush=True)
        assert len(data)>24000
