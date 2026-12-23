import sys,subprocess,numpy as np,glob,os
def load(p,sr=44100):
    return np.frombuffer(subprocess.run(['ffmpeg','-v','error','-i',p,'-ac','1','-ar',str(sr),'-f','f32le','-'],capture_output=True).stdout,np.float32).copy()
def desc(a,sr=44100,N=4096):
    if len(a)<N: a=np.pad(a,(0,N-len(a)))
    w=np.hanning(N); P=np.array([abs(np.fft.rfft(a[i:i+N]*w))**2 for i in range(0,len(a)-N+1,N//2)]); f=np.fft.rfftfreq(N,1/sr); m=P.mean(0)+1e-15
    b=[(20,150),(150,500),(500,1000),(1000,2000),(2000,4000),(4000,8000),(8000,16000)]; e=np.array([m[(f>=x)&(f<y)].sum() for x,y in b]); e/=e.sum()
    k=(f>300)&(f<6000); # tonality: strongest partial over the local median, per frame
    pk=[(f[k][q[k].argmax()], 10*np.log10(q[k].max()/(np.median(q[k])+1e-15))) for q in P if q.sum()>.05*P.sum(1).max()]
    pf=np.array([x for x,_ in pk]); pt=np.array([y for _,y in pk])
    return e,pf,pt
if __name__=='__main__':
    for i in sys.argv[1:]:
        a=load(f'cars/{i}.mp3'); r=np.array([np.sqrt((a[j:j+22050]**2).mean()) for j in range(0,len(a),22050)]); e,pf,pt=desc(a)
        print(i,f'{len(a)/44100:.1f}s pk{abs(a).max():.2f} bands%',(e*100).round().astype(int).tolist(),f'tone {np.median(pf):.0f}Hz sd{pf.std():.0f} +{np.median(pt):.0f}dB','| level/0.5s',(r*100).round().astype(int).tolist()[:44])
