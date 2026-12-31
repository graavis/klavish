# Clean piano renders: real recordings -> pitch -> gentle EQ -> reverb. No compressor, no saturation, no limiter.
import sys,importlib.util,numpy as np,soundfile as sf
from scipy.signal import resample_poly
HERE,SAL,STW,OUT,WHAT=sys.argv[1:6]
sys.argv=['x',SAL,OUT]; sys.path.insert(0,HERE); import demo3 as d
SR=48000; NN=d.NAMES; cache={}
START,KNOCK,SPLIT=4.0,0.0,3500      # the Steinway files begin in the middle of the hammer hit: ease in over START ms, and hold a KNOCK dB sharp knock above SPLIT Hz down for the first 40 ms
from scipy.signal import butter,sosfiltfilt
from scipy.signal import stft,istft
CLAMP=2.0      # dB: during the hammer hit no frequency may be louder than it is once the string is ringing, plus this
def deknock(x,sr):
    # The knock is noise between the partials that comes before the tone. The partials are as loud later on, the knock is not, so later levels are a ceiling for the start.
    N=2048; H=128; pad=np.zeros((N,2)); y=np.vstack([pad,x]); o=np.zeros_like(y); t0=N/sr
    for c in (0,1):
        f,t,Z=stft(y[:,c],sr,nperseg=N,noverlap=N-H); M=np.abs(Z); t=t-t0; ref=(t>.09)&(t<.22); top=np.sqrt((M[:,ref]**2).mean(1))*10**(CLAMP/20)
        g=np.minimum(1,top[:,None]/(M+1e-12)); w=np.clip((.12-t)/.04,0,1)[None,:]; r=istft(Z*(g*w+1-w),sr,nperseg=N,noverlap=N-H)[1]; o[:,c]=r[:len(y)] if len(r)>=len(y) else np.pad(r,(0,len(y)-len(r)))
    return o[N:]
def load(path,trim):
    if path not in cache:
        x,sr=sf.read(path,always_2d=True); x=x[:sr*8]; e=np.abs(x).max(1); on=max(0,np.argmax(e>e.max()*trim)-int(.001*sr)); x=x[on:].copy()
        k=int(.0008*sr)
        if on: x[:k]*=np.linspace(0,1,k)[:,None]
        if path.startswith(STW) and CLAMP is not None: x=deknock(x,sr)
        if path.startswith(STW): k=int(START*sr/1e3); x[:k]*=(.5-.5*np.cos(np.pi*np.arange(k)/k))[:,None]; hi=sosfiltfilt(butter(2,SPLIT,'high',fs=sr,output='sos'),np.vstack([np.zeros((400,2)),x]),axis=0)[400:]; q=np.clip(np.arange(len(x))/sr/.04,0,1); x-=hi*((1-10**(-KNOCK/20))*(.5+.5*np.cos(np.pi*q)))[:,None]
        cache[path]=(resample_poly(x,2,1,axis=0),sr*2)          # 2x oversampled, so that repitching adds no artefacts
    return cache[path]
def sal(p,v):
    r=min(d.ROOTS,key=lambda r:abs(r-p)); L=int(np.clip(np.ceil(v/8),1,16)); return (*load(f'{SAL}/{NN[r%12]}{r//12-1}v{L}.flac',.002),r,(v/127)**.9)
SR_ROOTS=[m for m in range(22,105,2)]
def stw(p,v):
    r=min(SR_ROOTS,key=lambda r:abs(r-p)); L=2 if v<62 else 3 if v<100 else 4
    return (*load(f'{STW}/JHPiano_Sus_Close_{NN[r%12]}{r//12-1}_vl{L}_rr1.wav',.0005),r,10**((v/127-1)*24/20))
def note(src,p,v,held,T,rel):
    x,sr,r,g=src(p,v); rate=2**((p-r)/12)*sr/SR; n=min(int((held+(T if T else rel*6))*SR),int((len(x)-4)/rate)); pos=np.arange(n)*rate+1; i=pos.astype(int); f=(pos-i)[:,None]
    a,b,c,e=x[i-1],x[i],x[i+1],x[np.minimum(i+2,len(x)-1)]; y=b+.5*f*(c-a+f*(2*a-5*b+4*c-e+f*(3*(b-c)+e-a))); t=np.arange(n)/SR
    w=.5+.5*np.cos(np.pi*np.clip((t-held)/T,0,1)) if T else np.where(t<held,1,np.exp(-(t-held)/rel)); y=y*(g*w)[:,None]; k=min(240,n); y[-k:]*=np.linspace(1,0,k)[:,None]; return y
def play(src,ev,bpm,T=0,rel=.13,tail=2.5,keyup=.012):
    rng=np.random.default_rng(3); sp=60/bpm; end=max(b+q for b,q,*_ in ev)*sp; x=np.zeros((int((end+tail)*SR),2)); top={}
    for b,q,p,v in ev: top[b]=max(top.get(b,0),p)
    for b,q,p,v in ev:
        h=rng.uniform(0,.009); v=int(np.clip(v+rng.integers(-7,8)-(0 if p==top[b] else 8),1,127)); y=note(src,p,v,q*sp-h,T,rel); s=int((b*sp+h)*SR); m=min(len(y),len(x)-s); x[s:s+m]+=y[:m]
        if keyup:
            r,_=sf.read(f'{SAL}/rel{p-20}.flac',always_2d=True); s=int((b+q)*sp*SR); m=min(len(r),len(x)-s); x[s:s+m]+=r[:m]*keyup
    return x
def tone(x): return d.eq(x,('hp',28),('pk',280,-1.5,.7),('hs',5000,3.5))
def write(name,x,peak=.89):
    k=int(.5*SR); x=x*peak/np.abs(x).max(); x[-k:]*=np.linspace(1,0,k)[:,None]**2; sf.write(f'{OUT}/{name}.wav',x,SR,subtype='PCM_24')
    m=x.mean(1); i=int(12*60/138*SR); a=lambda s,n:np.sqrt((x[s:s+n]**2).mean()); S=np.abs(np.fft.rfft(m))**2; f=np.fft.rfftfreq(len(m),1/SR)
    print(f'{name:34s} {len(x)/SR:.1f}s peak {np.abs(x).max():.2f} crest {20*np.log10(np.abs(x).max()/np.sqrt((x**2).mean())):.1f} dB above5k {10*np.log10(S[f>5000].sum()/S.sum()):.1f} dB',end='')
    i=int(.4*60/138*SR); p=np.abs(x[i-1000:i]).max(); print('  after stop, each 25 ms:',[round(20*np.log10(np.abs(x[i+k:i+k+1200]).max()/p+1e-5)) for k in range(0,6000,1200)] if 'stop' in name else '')
def stop(T,room,t60,hall=.0,ht=.12):
    ev=d.gaps(); x=tone(play(sal,ev,138,T=T,tail=1.8,keyup=.006)); o=x+d.verb(x,t60,room,.6,.006)[:len(x)]-x
    if hall: o=o+d.cosgate(d.verb(x,2.0,hall,.55)[:len(x)]-x,ev,138,ht)
    return o

def dry(src,ev,T=0,tail=1.2,rel=.13): return tone(play(src,ev,138,T=T,rel=rel,tail=tail,keyup=0))

def pop(p,v):       # always the loud, bright recordings; soft playing gets quieter but not dull
    r=min(d.ROOTS,key=lambda r:abs(r-p)); L=int(np.clip(12+round(v/127*4),12,16)); return (*load(f'{SAL}/{NN[r%12]}{r//12-1}v{L}.flac',.002),r,(v/127)**.8)
def euro(ev,bpm=140,T=.028,bell=0,uni=0,tail=.8):
    def voices(src):
        rng=np.random.default_rng(4); sp=60/bpm; x=np.zeros((int((max(b+q for b,q,*_ in ev)*sp+tail)*SR),2))
        for b,q,p,v in ev:
            v=int(np.clip(v+rng.integers(-3,4),1,127)); held=q*sp; y=note(src,p,v,held,T,.1); t=np.arange(len(y))/SR; y=y*np.exp(-t/1.6)[:,None]
            if bell:
                f=440*2**((p-69)/12); r=14 if f*15<15000 else 7 if f*8<15000 else 3; w=.5+.5*np.cos(np.pi*np.clip((t-held)/T,0,1))
                y+=(np.sin(2*np.pi*f*t+.8*np.exp(-t/.08)*np.sin(2*np.pi*f*r*t))*np.exp(-t/.5)*np.minimum(1,t/.0015)*w*bell*(v/127))[:,None]
            s=int(b*sp*SR); m=min(len(y),len(x)-s); x[s:s+m]+=y[:m]
        return x
    if uni:         # two copies a few cents apart, one left and one right, as on the layered rave pianos
        out=voices(pop)
        for c,ce in ((0,-7),(1,7)): out[:,c]+=uni*voices(lambda p,v,ce=ce:(lambda a:(a[0],a[1]*2**(ce/1200),a[2],a[3]))(pop(p,v)))[:,c]
        x=out
    else: x=voices(pop)
    return d.eq(x,('hp',110),('pk',330,-4,.8),('pk',2400,4,.8),('hs',5000,8))
if __name__=='__main__':
    e=d.euro()
    if WHAT=='a': write('1-europop-bright',euro(e)); write('0-yamaha-dry-regular',dry(sal,d.jpop()))
    if WHAT=='b': write('2-europop-digital-bell',euro(e,bell=.05))
    if WHAT=='c': write('3-europop-wide-rave',euro(e,uni=.7))
    if WHAT=='d':
        x=euro(e,bell=.03,uni=.4); b=d.backing(8,140,2,[33,29,36,31],'euro'); n=min(len(x),len(b)); write('4-europop-all-with-beat',x[:n]/np.abs(x).max()*.9+b[:n]/np.abs(b).max()*.6)
