# recordings -> sounds/sounds.pak (same layout as the voices, 44.1 kHz)
import sys,struct,numpy as np
from ana import load
SR=44100; OUT=sys.argv[1]
K="SQUEAL SCRUB GRAVEL LIGHT MID WRECK DOOR START GLASS THUD BRAKE".split()
def filt(a,lo,hi,soft=.35):
    F=np.fft.rfft(a); f=np.fft.rfftfreq(len(a),1/SR)+1e-6; g=1/np.sqrt(1+(lo/f)**8)/np.sqrt(1+(f/hi)**6); return np.fft.irfft(F*g,len(a)).astype(np.float32)
def loop(i,s,e,lo,hi,rms=.16):
    x=.35; a=filt(load(f'cars/{i}.mp3'),lo,hi)[int(s*SR):int((e+x)*SR)]
    w=int(.30*SR); p=np.sqrt(np.convolve(a**2,np.hanning(w)/np.hanning(w).sum(),'same'))+1e-4; a=a/p*rms       # even loudness all the way
    n=int(x*SR); L=len(a)-n; t=np.linspace(0,np.pi/2,n); b=a[:L].copy(); b[:n]=a[:n]*np.sin(t)+a[L:]*np.cos(t); return np.tanh(b*1.2)/1.2
def shot(i,s=0,e=99,hi=15000,lo=28,fade=.15):
    a=filt(load(f'cars/{i}.mp3'),lo,hi); a=a[int(s*SR):int(e*SR)]; k=np.nonzero(abs(a)>.06*abs(a).max())[0]; a=a[max(0,k[0]-60):]
    q=np.nonzero(abs(a)>.004*abs(a).max())[0]; a=a[:q[-1]+1].copy(); n=min(int(fade*SR),len(a)//2); a[-n:]*=np.linspace(1,0,n)**1.5; return a/abs(a).max()*.95
def lay(*p):
    n=max(int(t*SR)+len(a) for a,t,g in p); o=np.zeros(n,np.float32)
    for a,t,g in p: o[int(t*SR):int(t*SR)+len(a)]+=a*g
    return np.tanh(o*1.1)/np.tanh(abs(o).max()*1.1)*.95
def rate(a,r): x=np.arange(0,len(a)-1,r); return np.interp(x,np.arange(len(a)),a).astype(np.float32)
big,glas,clean,long=shot(237375,0,2.2),shot(592388,0,2.4),shot(420356,0,1.2),shot(332059,0,1.6)
cr1,cr2=shot(675475,0,2.4,9000),shot(675475,3.2,5.6,9000)
clips=[('SQUEAL',loop(178889,.7,6.2,330,5200)),('SQUEAL',loop(71739,5.0,14.0,330,5200)),('SCRUB',loop(628044,1.0,16.5,560,6500)),('GRAVEL',loop(251662,1.0,8.0,90,8000)),
 ('LIGHT',shot(807438)),('LIGHT',shot(545692)),('LIGHT',shot(332056,hi=9000)),('LIGHT',shot(329516,0,1.2)),
 ('MID',clean),('MID',glas),('MID',long),('MID',lay((shot(545692),0,1),(cr2,.05,.45))),
 ('WRECK',lay((big,0,1),(cr1,.08,.5))),('WRECK',lay((glas,0,.9),(rate(shot(545692),.72),0,1),(cr2,.12,.5))),
 ('DOOR',shot(208695)),('DOOR',shot(778421)),('DOOR',shot(842579)),('DOOR',shot(842580)),
 ('START',shot(405322,0,1.9,fade=.7)),('START',shot(479351,.4,2.6,fade=.7)),
 ('GLASS',shot(244238)),('GLASS',shot(805170,hi=10000)),('GLASS',shot(861043,hi=11000)),
 ('THUD',shot(151624,hi=5000)),('THUD',rate(shot(545692,hi=2500),.8)),
 ('BRAKE',shot(173007,hi=8000))]
o=b''
for k,a in clips:
    m=np.sign(a)*np.log1p(255*np.minimum(abs(a),1))/np.log(256); q=np.clip(np.round(m*127),-127,127).astype(np.int8).tobytes(); o+=struct.pack('<IBBHI',1<<K.index(k),0,0,0,len(q))+q; print(k,f'{len(a)/SR:.2f}s',end='; ')
open(OUT,'wb').write(b'GWV1'+struct.pack('<II',len(clips),SR)+o); print(len(o)//1024,'KB')
