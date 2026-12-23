import sys,numpy as np,glob,os,wave
from ana import desc
for d in sys.argv[1:]:
    print('##',d)
    for sc in ('idle','cruise','drive','drift','skid'):
        for k in ('cab','compact','sport','muscle','truck'):
            w=wave.open(f'{d}/{k}_{sc}.wav'); a=np.frombuffer(w.readframes(w.getnframes()),np.int16)/32768.
            a=a[44100//2:] if sc not in('drift','skid') else a[44100*1:44100*5]
            e,pf,pt=desc(a); 
            # A-weighted level, i.e. what the ear calls loud
            f=np.fft.rfftfreq(len(a),1/44100.); A=(12194**2*f**4)/((f**2+20.6**2)*np.sqrt((f**2+107.7**2)*(f**2+737.9**2))*(f**2+12194**2)+1e-9)*1.26
            aw=np.fft.irfft(np.fft.rfft(a)*A); print(f'{sc:7}{k:8} peak {abs(a).max():.2f} rms {20*np.log10(a.std()+1e-9):.0f}dB ear {20*np.log10(aw.std()+1e-9):.0f}dBA bands',(e*100).round().astype(int).tolist(),f'tone {np.median(pf):.0f} sd{pf.std():.0f} +{np.median(pt):.0f}dB')
