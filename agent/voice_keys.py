"""Audio analysis for four blendshape channels at 60 fps. No model runtime required."""
import numpy as np

def voice_frames(x):
    """Estimate movement from the mono 24 kHz take.
    First formant energy opens the jaw, the second affects rounding and spread.
    The jaw leads the sound slightly, and returns to rest through a breath."""
    from scipy.ndimage import gaussian_filter1d
    n=len(x)//400+2
    hop=np.arange(n)[:,None]*400+640
    a=np.pad(x,(640,2304))[hop+np.arange(960)[None,:]-480]
    spec=np.abs(np.fft.rfft(a*np.hanning(960),n=1024))
    hz=np.fft.rfftfreq(1024,1/24000)
    def level(lo,hi):return np.sqrt(np.sum(spec[:,(hz>=lo)&(hz<=hi)]**2,axis=1)+1.e-9)
    low,openv,back,front,hiss=[level(*s) for s in [(90,340),(340,940),(900,1540),(1600,3400),(3800,9600)]]
    power=low+openv+back+front+hiss*.51
    env=np.sqrt(np.clip(power/(np.percentile(power,90)+.0001),0,1.))
    roundness=back/(back+front+.0001)
    vowel=openv/(openv+low+.0001)
    clear=1.-np.minimum(.93,hiss/(power+.001)*.76)
    shapes=np.stack([(.11+.612*vowel)*env*clear,
        .53*env*(roundness**2.35)*clear,
        (.119+.5*(1.-roundness))*env,
        .62*env*np.maximum(0,low-.9*(openv+front+back))/(power+.0001)],axis=1)
    shapes=gaussian_filter1d(shapes,1.7,axis=0)
    shapes[-2:]=0
    return (np.clip(shapes,0,1)*255.).round().astype('u1')
