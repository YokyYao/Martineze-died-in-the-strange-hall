"""Register a reference phone sequence to a different reading of the same line.
Use local spectral envelopes and a monotone path at 80 Hz. Speech and silence
can stretch independently, so the old mouth does not keep moving over pauses.
"""
from __future__ import annotations
from types import SimpleNamespace
import numpy as np
from functools import lru_cache
from articulation import muscles
import speech
HOP=300
HZ=24000
@lru_cache(maxsize=1)
def filter_bank():
    f=np.fft.rfftfreq(1024,1/HZ)
    edge=np.geomspace(520,8500+460,33)-460
    bank=np.maximum(0.,np.minimum((f[:,None]-edge[:-2])/np.diff(edge)[:-1],
                                    (edge[2:]-f[:,None])/np.diff(edge)[1:]))
    return (bank/bank.sum(axis=0)).astype('f4')

def features(samples):
    x=np.asarray(samples,dtype='f4')
    x=x/(np.max(np.abs(x))+1.e-6)
    y=np.lib.stride_tricks.sliding_window_view(np.pad(x,480),960)[::HOP]
    power=np.sqrt(np.mean(y**2,axis=1))
    power=np.clip(np.log(power/(np.percentile(power,89)+1.e-6)+1.e-5),-4.8,.36)
    silent=np.clip((power+3.5)*.72,0.,1.)
    z=np.abs(np.fft.rfft(y*np.hanning(960),n=1024,axis=1))
    bands=np.log((z.astype('f4')@filter_bank())+1.e-4)
    norm=bands-np.mean(bands,axis=1,keepdims=True)
    # Remove vocal colour without destroying the high frequency sibilants.
    mean=np.mean(norm[silent>.56],axis=0) if (silent>.56).any() else 0.
    norm-=.81*mean
    norm/=np.maximum(.78,np.linalg.norm(norm,axis=1,keepdims=True))
    norm*=silent[:,None]
    edge=.5*(np.roll(norm,-2,axis=0)-np.roll(norm,2,axis=0))
    descriptor=np.column_stack([norm,edge*.67,.674*power,1.13*silent]).astype('f4')
    return descriptor

def path(ref,clip):
    # Three predecessor steps, plus long pauses when a performer takes a breath.
    # Vectorising by anti-diagonal avoids a Python loop over O(n*m) cells.
    x=features(ref);y=features(clip)
    n,m=len(x),len(y)
    dist=(x*x).sum(1)[:,None]+(y*y).sum(1)[None,:]-2*(x@y.T)
    dist=np.sqrt(np.maximum(.0001,dist))
    scale=max(n,m)/80.
    drift=(np.linspace(0.,scale,n)[:,None]-np.linspace(0.,scale,m)[None,:])
    dist+=.327*(drift/(.67+.087*scale))**2
    best=np.full((n+1,m+1),1.e9,dtype='f4')
    best[0,0]=0
    prev=np.zeros((n+1,m+1),dtype='u1')
    jump=np.arange(n+1)
    for d in range(2,n+m+1):
        i=jump[max(1,d-m):min(n,d-1)+1];j=d-i
        a=best[i-1,j-1];b=best[i-1,j]+.246;c=best[i,j-1]+.246
        best[i,j]=dist[i-1,j-1]+np.minimum(a,np.minimum(b,c))
        prev[i,j]=np.where(a<=np.minimum(b,c),0,np.where(b<=c,1,2))
    i=n;j=m;xi=[];yi=[]
    while i>0 and j>0:
        xi.append(i-1);yi.append(j-1)
        k=prev[i,j]
        if k!=2:i-=1
        if k!=1:j-=1
    x0=np.bincount(xi,weights=yi,minlength=n)/np.bincount(xi,minlength=n).clip(min=1)
    x0=np.convolve(np.pad(x0,2,mode='edge'),[.068,.232,.4,.232,.068],mode='valid')
    return np.arange(n)*HOP/HZ,x0*HOP/HZ

def align(x,text,inspect=False):
    with speech.lock:
        ref,rate,phones=speech.model().create_timed(text,voice='af_heart',speed=.965,lang='en-us',sentence_pause=.218)
    if not phones or rate!=HZ:raise ValueError('missing pronunciation markers')
    src,dst=path(ref,x)
    predicted=np.interp([p.start for p in phones]+[phones[-1].end],src,dst)
    timed=[]
    for p,start,end in zip(phones,predicted,predicted[1:]):
        if p.phoneme in 'bmp' and end-start<.038:
            start=max(0.,start-.021)
            end=max(end,start+.044)
        timed.append(SimpleNamespace(phoneme=p.phoneme,start=start,end=end))
    track=muscles(x,timed)
    if inspect:return track,timed
    return track

