import sys,subprocess,numpy as np,soundfile as sf
from math import gcd
from scipy.signal import sosfilt,fftconvolve,butter,resample_poly
SR=48000; D=sys.argv[1]; OUT=sys.argv[2]
NAMES=['C','C#','D','D#','E','F','F#','G','G#','A','A#','B']
ROOTS=list(range(21,109,3)); cache={}
def raw(root,v):
    if (root,v) not in cache:
        x,sr=sf.read(f'{D}/{NAMES[root%12]}{root//12-1}v{v}.flac',always_2d=True); assert sr==SR
        x=x[:SR*9]; e=np.abs(x).max(1); on=max(0,np.argmax(e>e.max()*.03)-60); x=x[on:].copy(); x[:40]*=np.linspace(0,1,40)[:,None]
        cache[root,v]=(x,np.sqrt((x[:SR//2]**2).mean()))
    return cache[root,v]
def bq(kind,f,db=0,q=.707):
    A=10**(db/40);w=2*np.pi*f/SR;c,s=np.cos(w),np.sin(w);a=s/(2*q);r=2*np.sqrt(A)*a
    if kind=='pk': b=[1+a*A,-2*c,1-a*A];d=[1+a/A,-2*c,1-a/A]
    if kind=='hs': b=[A*((A+1)+(A-1)*c+r),-2*A*((A-1)+(A+1)*c),A*((A+1)+(A-1)*c-r)];d=[(A+1)-(A-1)*c+r,2*((A-1)-(A+1)*c),(A+1)-(A-1)*c-r]
    if kind=='hp': b=[(1+c)/2,-(1+c),(1+c)/2];d=[1+a,-2*c,1-a]
    return np.array([*b,*d])/d[0]
def eq(x,*bands): return sosfilt(np.array([bq(*b) for b in bands]),x,axis=0)
def note(p,vel,held,mode,rel):
    root=min(ROOTS,key=lambda r:abs(r-p)); rate=2**((p-root)/12)
    v=(4 if vel<42 else 7 if vel<62 else 10 if vel<90 else 13) if mode=='nat' else (13 if vel<70 else 16)
    x,rms=raw(root,v); n=min(int((held+rel*5+.01)*SR),int((len(x)-4)/rate)); pos=np.arange(n)*rate; i=pos.astype(int); f=(pos-i)[:,None]
    a,b,c,d=x[np.maximum(i-1,0)],x[i],x[i+1],x[i+2]
    y=b+.5*f*(c-a+f*(2*a-5*b+4*c-d+f*(3*(b-c)+d-a)))          # cubic interpolation
    t=np.arange(n)/SR; ref=raw(root,10)[1]
    if mode=='nat': y=y*(ref/rms)*(.35+.65*(vel/127)**1.3)
    else:
        y=y*(ref/rms)*(.72+.28*vel/127)*np.exp(-t/1.5)[:,None]
        f0=440*2**((p-69)/12); r=14 if f0*15<17000 else 7 if f0*8<17000 else 3
        tine=np.sin(2*np.pi*f0*t+.9*np.exp(-t/.09)*np.sin(2*np.pi*f0*r*t))*np.exp(-t/.45)*np.minimum(1,t/.001)
        y=y+(tine*ref*.55*(.6+.4*vel/127))[:,None]             # small FM layer: the digital edge
    g=np.where(t<held,1,np.exp(-(t-held)/rel)) if rel>0 else np.clip((held-t)/.004+1,0,1)
    y=y*g[:,None]; k=min(200,n); y[-k:]*=np.linspace(1,0,k)[:,None]; return y
def verb(x,t60,wet,bright,pre=.018):
    rng=np.random.default_rng(5); n=int(t60*1.2*SR); t=np.arange(n)/SR; ir=np.zeros((n,2))
    for lo,hi,k in [(180,1200,1),(1200,4500,.8),(4500,12000,bright)]:
        ir+=sosfilt(butter(2,[lo,hi],'band',fs=SR,output='sos'),rng.standard_normal((n,2)),axis=0)*np.exp(-6.9*t/(t60*k))[:,None]*k
    ir*=(1-np.exp(-t/.012))[:,None]; ir/=np.sqrt((ir**2).sum(0)); w=np.stack([fftconvolve(x[:,c],ir[:,c]) for c in (0,1)],1)
    p=int(pre*SR); y=np.zeros((len(w)+p,2)); y[p:]=w*wet; y[:len(x)]+=x; return y
def comp(x,th,ratio,att,rel):
    B=32; e=np.abs(x).max(1); e=e[:len(e)//B*B].reshape(-1,B).max(1); g=np.zeros(len(e)); s=0
    for i,l in enumerate(20*np.log10(e+1e-9)):
        r=max(0,l-th)*(1-1/ratio); s+=(r-s)*(1-np.exp(-B/SR/(att if r>s else rel))); g[i]=s
    return x*10**(-np.interp(np.arange(len(x)),np.arange(len(g))*B,g)/20)[:,None]
def chorus(x,mix):
    n=np.arange(len(x)); o=x.copy()
    for c in (0,1):
        d=(.011+.0022*np.sin(2*np.pi*.7*n/SR+c*np.pi/2))*SR; o[:,c]=x[:,c]+mix*np.interp(n-d,n,x[:,c],left=0)
    return o/(1+mix*.5)
def air(x,amt):      # the recordings have almost nothing above 5 kHz: make soft new overtones from the 1.8-5 kHz range
    b=sosfilt(butter(2,[1800,5000],'band',fs=SR,output='sos'),x,axis=0); u=resample_poly(b/np.abs(b).max()*3,2,1,axis=0)
    h=resample_poly(np.tanh(u+.35)-np.tanh(.35),1,2,axis=0)[:len(x)]
    return x+sosfilt(butter(2,4500,'high',fs=SR,output='sos'),h,axis=0)*np.abs(b).max()*amt
def piano(ev,bpm,mode,rel,tail=2.5,wet=None,seed=1):
    rng=np.random.default_rng(seed); sp=60/bpm; end=max((e[0]+e[1])*sp for e in ev); x=np.zeros((int((end+tail)*SR),2))
    for i,(b,d,p,v,*r) in enumerate(ev):
        rr=r[0] if r else rel; h=rng.uniform(0,.007) if mode=='nat' else 0; v=np.clip(v+(rng.integers(-4,5) if mode=='nat' else 0),1,127)
        y=note(p,v,d*sp-h,mode,rr); s=int((b*sp+h)*SR); m=min(len(y),len(x)-s); x[s:s+m]+=y[:m]
    if mode=='nat':
        x=eq(x,('hp',45),('pk',260,-2.5,.8),('pk',2600,6.5,.6),('hs',4000,9)); x=air(x,.5); x=comp(x/np.abs(x).max(),-16,1.8,.02,.2)
        return verb(x,2.0,.22 if wet is None else wet,.55)
    x=eq(x,('hp',130),('pk',350,-5,.8),('pk',1900,4,.9),('pk',4200,5,.8),('hs',7500,8)); x/=np.abs(x).max()
    x=comp(x,-20,3.5,.006,.12); x=np.tanh(x*2.2/np.abs(x).max()*1.0); return verb(chorus(x,.35),1.1,.13 if wet is None else wet,.8,.01)
def backing(bars,bpm,start,roots,style):
    sp=60/bpm; x=np.zeros((int((bars*4*sp+2.5)*SR),2)); rng=np.random.default_rng(2)
    def add(b,y,g,pan=0):
        s=int(b*sp*SR); m=min(len(y),len(x)-s); x[s:s+m]+=y[:m,None]*g*np.array([1-pan,1+pan])
    t=np.arange(int(.3*SR))/SR; kick=np.tanh(2.5*np.sin(2*np.pi*(48*t+9*(1-np.exp(-t/.022))))*np.exp(-t/.11))
    nz=rng.standard_normal(len(t)); hp=sosfilt(butter(4,7500,'high',fs=SR,output='sos'),nz); cl=sosfilt(butter(2,[900,6000],'band',fs=SR,output='sos'),nz)
    for bar in range(start,bars):
        f=440*2**((roots[bar%len(roots)]-69)/12)
        for q in range(4):
            b=bar*4+q; add(b,kick,.8)
            if q%2: add(b,cl*np.exp(-t/.07),.42)
            add(b+.5,hp*np.exp(-t/.05),.3,.1); add(b+.25,hp*np.exp(-t/.015),.13,-.1); add(b+.75,hp*np.exp(-t/.015),.13,-.1)
            for o in ([.5] if style=='euro' else [.25,.5,.75]):
                tt=np.arange(int(.42*sp*SR if style=='euro' else .22*sp*SR))/SR; w=sum(np.sin(2*np.pi*f*h*tt)/h*np.exp(-tt*h*2) for h in range(1,12)); w*=np.minimum(1,(tt[-1]-tt)/.006)*np.minimum(1,tt/.002)
                add(b+o,np.tanh(w*1.3),.3)
    return x
def save(name,x):
    m=x.mean(1,keepdims=True); x=m+(x-m)*.72      # the two microphones are far apart: narrow them so mono speakers keep the piano
    x=x/np.abs(x).max()*.86; n=int(.6*SR); x[-n:]*=np.linspace(1,0,n)[:,None]**2; w=f'{OUT}/{name}.wav'; sf.write(w,x,SR,subtype='PCM_24')
    l=subprocess.run(['ffmpeg','-hide_banner','-i',w,'-af','ebur128','-f','null','-'],capture_output=True,text=True).stderr.split('Summary:')[1]
    lu=float(l.split('I:')[1].split()[0]); y=x*10**((-15-lu)/20); pk=np.abs(y).max()
    if pk>.85: k=.6; a=np.abs(y); y=np.where(a>k,np.sign(y)*(k+.27*np.tanh((a-k)/.27)),y)      # rounded peaks, same loudness for every clip
    sf.write(w,y,SR,subtype='PCM_24'); subprocess.run(['ffmpeg','-y','-loglevel','error','-i',w,'-b:a','256k',f'{OUT}/{name}.mp3'],check=True)
    m=y.mean(1); S=np.abs(np.fft.rfft(m))**2; f=np.fft.rfftfreq(len(m),1/SR); tot=S.sum()
    print(f'{name:28s} {len(y)/SR:5.1f}s LUFS {lu:.1f} prelimit pk {pk:.2f} pk {np.abs(y).max():.2f} >2k {100*S[f>2000].sum()/tot:.1f}% >5k {100*S[f>5000].sum()/tot:.2f}% <200 {100*S[f<200].sum()/tot:.0f}% corr {np.corrcoef(y.T)[0,1]:.2f}')
def ch(b,d,ps,v): return [(b,d,p,v-(4 if i else 0)) for i,p in enumerate(ps)]
# --- J-pop, D major, 138 bpm: IVmaj7 V iiim7 vi, IVmaj7 V Dadd9
def jpop():
    e=[]; L=[43,45,42,47,43,45,38,38]; C=[[62,66,71],[64,69,73],[64,69,73],[62,66,69],[62,66,71],[64,67,73],[62,66,69],[64,66,69]]
    M=[[(0,1.5,78),(1.5,.5,79),(2,1,81),(3,.5,78),(3.5,1,76)],[(.5,1,76),(1.5,.5,78),(2,1,79),(3,.5,76),(3.5,1,73)],[(.5,.5,73),(1,.5,76),(1.5,1,81),(2.5,.5,80),(3,.5,81),(3.5,1,78)],[(.5,1,78),(1.5,.5,76),(2,.5,74),(2.5,.5,76),(3,1,78)],
       [(0,.5,83),(.5,.5,81),(1,.5,78),(1.5,1,81),(2.5,.5,79),(3,.5,78),(3.5,1,79)],[(.5,.5,79),(1,.5,78),(1.5,.5,76),(2,1,81),(3,1,85)],[(0,2.5,86),(2.5,.5,81),(3,.5,78),(3.5,.5,81)],[(0,4,86)]]
    for i in range(8):
        b=i*4; e+=[(b,1.4,L[i],88),(b,1.4,L[i]-12 if L[i]>=42 else L[i],78),(b+1.5,.9,L[i]+7,70),(b+2.5,.4,L[i]+12,72),(b+3,.9,L[i]+7,70)]
        for s,d in ([(0,1.3),(1.5,.9),(2.5,.45),(3,.4),(3.5,.45)] if i<7 else [(0,3.8)]): e+=ch(b+s,d,C[i],66 if s else 78)
        e+=[(b+s,d*.97,p,102 if s in(0,1.5,3.5) else 92) for s,d,p in M[i]]
    return e
# --- eurodance, A minor, 140 bpm: Am F C G, octave riff on syncopated stabs
def euro():
    e=[]; C=[[57,60,64,69],[57,60,65,69],[55,60,64,67],[55,59,62,67]]; T=[[76,76,72,74,76,79],[77,77,72,74,76,72],[79,79,76,74,72,76],[74,74,71,74,79,74]]
    for i in range(8):
        for k,s in enumerate([0,.75,1.5,2,2.75,3.5]): e+=ch(i*4+s,.42,C[i%4],110 if k in(0,3) else 98)+[(i*4+s,.42,T[i%4][k],118),(i*4+s,.42,T[i%4][k]+12,100)]
    return e+ch(32,1.5,[45,57,60,64,69,81],118)
# --- hyperpop, F# minor area, 165 bpm: sparkling arpeggio with hard cuts
def hyper():
    e=[]; C=[[62,66,69,73],[64,68,71,76],[61,64,68,73],[66,69,73,76]]; P=[0,2,1,3,2,0,3,1,2,3,0,2,1,3,2,3]
    for i in range(8):
        c=C[i%4]; e+=ch(i*4,.7,c,112)+ch(i*4+1.5,.3,c,104)+ch(i*4+3,.2,c,110)
        for k,q in enumerate(P):
            if i%4==3 and k>11: e+=[(i*4+k*.25+j*.125,.07,c[(k+j)%4]+24,112) for j in (0,1)]
            else: e.append((i*4+k*.25,.17,c[q]+(24 if k%8>4 else 12),114 if k%4==0 else 94))
    return e+ch(32,.5,[62,66,69,73,85],118)
# --- bedroom pop, Eb, 82 bpm, soft and pedalled
def bedroom():
    e=[]; C=[(44,[60,63,67,70]),(43,[58,62,65,70]),(41,[56,60,63,67]),(46,[56,60,62,65]),(44,[60,63,67,70]),(43,[58,62,65,70]),(41,[56,60,63,67]),(39,[58,62,65,67])]
    M=[[(1.5,75),(2,79),(3,77)],[(1,74),(2.5,70)],[(1.5,72),(2,75),(3,79)],[(1,77),(3,74)],[(1.5,75),(2,82),(3,79)],[(1,77),(2.5,74)],[(1.5,72),(2.5,74),(3.25,75)],[(1,79)]]
    for i,(r,c) in enumerate(C):
        b=i*4; L=3.95 if i<7 else 6; e+=[(b,L,r-12 if r>40 else r,52),(b,L,r,46)]+[(b+.03*j,L-.1,p,44+3*j) for j,p in enumerate(c)]
        if i<7: e+=[(b+2.5,1.4,c[1],36),(b+2.75,1.2,c[2],38)]
        e+=[(b+s,L-s,p,72) for s,p in M[i]]
    return e
def release():
    e=[]; ph=[(0,.8,[57,60,64,69]),(1,.4,[60,64,72]),(1.5,.4,[62,65,74]),(2,1,[64,67,76])]
    for k,r in enumerate([0,.12,.45,1.1]): e+=[(k*6+s,d,p,84,r) for s,d,c in ph for p in c]
    return e
def mix(p,b,g=.75):
    n=max(len(p),len(b)); o=np.zeros((n,2)); o[:len(p)]+=p/np.abs(p).max()*.8; o[:len(b)]+=b/np.abs(b).max()*g; return o

def gate(x,ev,bpm):      # sampler stop: when no key is held, everything stops, reverb included (3 ms fade so it does not click)
    sp=60/bpm; h=np.zeros(len(x))
    for b,d,*_ in ev: h[int(b*sp*SR):int((b+d)*sp*SR)]=1
    n=int(.003*SR); return x*np.minimum(1,np.convolve(h,np.ones(n)/n)[:len(x)]+h)[:,None]
def gaps():
    e=[]; L=[43,45,42,47,43,45,38,38]; C=[[62,66,71],[64,69,73],[64,69,73],[62,66,69],[62,66,71],[64,67,73],[62,66,69],[64,66,69]]
    T=[[(0,.4,78),(.75,.4,79),(1.5,.9,81),(3.5,.3,78)],[(0,.4,76),(.75,.4,78),(1.5,.9,79)],[(0,.25,81),(.5,.25,81),(1.5,.4,85),(2.5,.9,83)],[(0,1.5,78),(3,.25,76),(3.5,.25,78)],
       [(0,.4,83),(.75,.4,81),(1.5,.9,78),(3.5,.3,81)],[(0,.4,79),(.75,.4,78),(1.5,.9,76)],[(0,.25,78),(.5,.25,81),(1,.25,86),(2,.25,85),(2.5,.25,81)],[(0,2,86)]]
    for i in range(8):
        for k,(s,d,p) in enumerate(T[i]):
            b=i*4+s; e+=[(b,d,p,104 if k%2==0 else 94)]+ch(b,d,C[i],76)+([(b,d,L[i],88),(b,d,L[i]-12 if L[i]>=42 else L[i],78)] if k in (0,2) else [])
    return e

def cosgate(x,ev,bpm,T):          # like gate(), but closes along a smooth S-curve that takes T seconds
    sp=60/bpm; t=np.arange(len(x))/SR; g=np.zeros(len(x))
    for b,d,*_ in ev:
        a,e=b*sp,(b+d)*sp; i,j=int(a*SR),min(len(x),int((e+T)*SR)+1); tt=t[i:j]
        g[i:j]=np.maximum(g[i:j],np.where(tt<e,1,.5+.5*np.cos(np.pi*np.clip((tt-e)/T,0,1))))
    return x*g[:,None]
def soft(ev,bpm,T,tail,wet=.22,close=False,room=0,noise=0):
    rng=np.random.default_rng(1); sp=60/bpm; end=max(b+d for b,d,*_ in ev)*sp; x=np.zeros((int((end+tail)*SR),2)); nz=np.zeros_like(x)
    lp=butter(2,500,'low',fs=SR,output='sos')
    for b,d,p,v in ev:
        h=rng.uniform(0,.007); v=np.clip(v+rng.integers(-4,5),1,127); held=d*sp-h; y=note(p,v,held+T,'nat',0)
        u=np.clip((np.arange(len(y))/SR-held)/T,0,1)[:,None]
        if close: k=np.minimum(1,u*2.2); y=y*(1-k)+sosfilt(lp,y,axis=0)*k      # felt damper: highs go first
        y=y*(.5+.5*np.cos(np.pi*u)); s=int((b*sp+h)*SR); m=min(len(y),len(x)-s); x[s:s+m]+=y[:m]
        if noise:
            r,_=sf.read(f'{D}/rel{p-20}.flac',always_2d=True); s=int((b+d)*sp*SR); m=min(len(r),len(x)-s); nz[s:s+m]+=r[:m]*noise
    x=eq(x,('hp',45),('pk',260,-2.5,.8),('pk',2600,6.5,.6),('hs',4000,9)); x=air(x,.5); x=comp(x/np.abs(x).max(),-16,1.8,.02,.2)+nz
    w=verb(x,2.0,wet,.55)[:len(x)]-x; o=x+cosgate(w,ev,bpm,max(T,.09))                    # long reverb closes with the keys
    if room: o=o+verb(x,.45,room,.6,.006)[:len(x)]-x                                        # short room is never cut
    return o
if __name__=='__main__':
    ev=gaps()
    save('A-soft-fade',soft(ev,138,.06,1.2)); save('B-soft-fade-short-room',soft(ev,138,.045,1.6,wet=.2,room=.2))
    save('C-felt-damper',soft(ev,138,.09,1.6,close=True,room=.1,noise=.022))
    for f in ('A-soft-fade','B-soft-fade-short-room','C-felt-damper'):
        y,_=sf.read(f'{OUT}/{f}.wav'); i=int(.4*60/138*SR); p=np.abs(y[i-1000:i]).max(); print(f,'dB vs level at key-up, every 20 ms:',[round(20*np.log10(np.abs(y[i+k:i+k+960]).max()/p+1e-5)) for k in range(0,6700,960)])
