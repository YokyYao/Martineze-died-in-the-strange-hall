"""Kokoro times in seconds -> tracks for the shared facial blend shapes.
The witness has four independent speech muscles plus blink and two acting shapes.
A frame is 4 unsigned bytes (jaw, lip funnel, spread, seal) at 60 Hz.
"""
from __future__ import annotations
import numpy as np
import struct
FPS=60
palette=[
    ('bmp', (.0,.0,.09,.92)),
    ('fv', (.103,.041,.367,.38)),
    ('θð',(.157,.045,.289,.11)),
    ('tdnsz',(.119,.0,.51,.049)),
    ('ɹr',(.189,.537,.044,.064)),
    ('ʃʒʧʤʈ',(.181,.632,.063,.056)),
    ('kgɡŋ',(.23,.09,.21,.041)),
    ('lhɫ',(.29,.031,.26,.05)),
    ('ijɪᵻɨ',(.236,.038,.85,.006)),
    ('eɛɜəɐɚ',(.39,.082,.377,.0)),
    ('æɑaɒʌɂ',(.689,.067,.221,.0)),
    ('ɔo',(.466,.642,.051,.0)),
    ('uwʊ',(.241,.912,.0,.031)),
    ('ɥ',(.27,.61,.137,.012)),
    ('A',(.358,.091,.56,.0)),
    ('I',(.52,.098,.453,.0)),
    ('O',(.381,.821,.024,.0)),
    ('Q',(.592,.64,.074,.0)),
    ('W',(.349,.794,.036,.0))]
shapes={x:np.array(row) for symbols,row in palette for x in symbols}
def coordinates(phones):
    # Merge the predicted stress and length marks with their actual phone.
    lead=None
    places=[]
    for p in phones:
        symbol,a,b=p.phoneme,float(p.start),float(p.end)
        if symbol in ('ˈ','ˌ','ː','ˑ','ʰ','ʲ','ʷ','̩'):
            if symbol in ('ˈ','ˌ'):lead=a if lead is None else lead
            elif places:places[-1][2]=b
            continue
        if lead is not None:
            a=lead;lead=None
        if b-a<.001:continue
        places.append([symbol,a,b])
    return places
def muscles(wave,phones,shift=0.,pause=None,stress=1.):
    y=np.asarray(wave,dtype=float)
    if not phones:return np.empty((0,4),dtype='u1')
    n=len(y)//400+2
    time=np.arange(n)/FPS
    # A 34ms anticipatory motion corresponds to the jaw beginning to move
    # slightly before the phonation. Rounding anticipates the vowel a little longer.
    t=time+shift+.034
    if pause:
        start,length=pause
        t-=np.clip(time-start,0,length)
    values=np.zeros((n,4))
    for symbol,a,b in coordinates(phones):
        value=shapes.get(symbol)
        if value is None:continue
        where=(t>=a)&(t<b)
        values[where]=value
        if symbol in 'pbm':
            seal=(t>=a-.023)&(t<b-.001)
            values[seal,:3]*=np.array([0.,.29,.49])
            values[seal,3]=.95
    # Distinct attack/release times keep the lips from following each waveform pulse.
    def smooth(v,width):
        a=np.arange(-7,8)/FPS
        kernel=np.exp(-.5*(a/width)**2)
        return np.convolve(np.pad(v,7),kernel/kernel.sum(),mode='valid')
    for j,sd in enumerate((.032,.041,.036,.019)):
        values[:,j]=smooth(values[:,j],sd)
    values[:-1,1]=values[1:,1]*.64+values[:-1,1]*.36
    a=np.pad(y,(327,n*400+683-len(y)))[:n*400].reshape(-1,400)
    rms=np.sqrt((a*a).mean(1))
    reference=np.quantile(rms,.946)+1e-7
    power=np.sqrt(np.clip(smooth(rms,.028)/reference,0.,1.))
    motor=values[:,0]
    motor*=.488+power*.571
    motor+=.071*power
    motor*=1-np.minimum(1.,1.39*values[:,3])**1.46
    motor*=stress
    gate=np.clip(smooth((rms>reference*.022).astype(float),.058)*2.73,0.,1.)
    values[:,:]*=gate[:,None]
    if pause:
        start,length=pause
        values*=np.clip(1-(np.minimum(time-start,start+length-time)+.011)/.077,0,1)[:,None]
    return np.rint(np.clip(values,0,1)*255).astype('u1')
def attach(wav,track):
    if not track.size:return wav
    assert track.shape[1]==4 and len(track)<8000
    packed=track.tobytes()
    block=b'VSME'+struct.pack('<I',len(packed))+packed
    return wav[:4]+struct.pack('<I',len(wav)-8+len(block))+wav[8:]+block
