# Clean piano renders: real recordings -> pitch -> gentle EQ -> reverb. No compressor, no saturation, no limiter.
import sys,importlib.util,numpy as np,soundfile as sf
from scipy.signal import resample_poly
HERE,SAL,STW,OUT,WHAT=sys.argv[1:6]
sys.argv=['x',SAL,OUT]; sys.path.insert(0,HERE); import demo3 as d
SR=48000; NN=d.NAMES; cache={}
def load(path,trim):
    if path not in cache:
        x,sr=sf.read(path,always_2d=True); x=x[:sr*8]; e=np.abs(x).max(1); on=max(0,np.argmax(e>e.max()*trim)-int(.001*sr)); x=x[on:].copy()
        k=int(.0008*sr)
        if on: x[:k]*=np.linspace(0,1,k)[:,None]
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
if WHAT=='sound':
    x=play(sal,d.jpop(),138,keyup=0); write('sound-1-yamaha-untouched',x)
    x=play(sal,d.jpop(),138); write('sound-2-yamaha-clean',d.verb(tone(x),1.8,.14,.55))
    x=play(stw,d.jpop(),138); write('sound-3-steinway-clean',d.verb(tone(x),1.8,.14,.55))
elif WHAT=='stop':
    write('stop-B1-tighter',stop(.028,.13,.3)); write('stop-B2-same-as-B',stop(.045,.2,.45,.16,.09))
    write('stop-B3-softer',stop(.085,.22,.6,.14,.16)); write('stop-B4-more-room',stop(.045,.34,.8))
dyn=[20*np.log10(np.sqrt((note(sal,64,v,.5,0,.1)[:14400]**2).mean())) for v in (20,60,100,120)]; print('level by velocity 20/60/100/120',np.round(dyn,1))
