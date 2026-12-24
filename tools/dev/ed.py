# ed.py patch.py [file]: exact replacements in gridlock.cpp (or in the file). patch.py defines R = [(old, new[, how often])]. Nothing is written unless every one of them is found; line ends stay
import os,runpy,sys
p=sys.argv[2] if len(sys.argv)>2 else os.path.join(os.path.dirname(os.path.abspath(__file__)),'..','..','gridlock.cpp')
s=open(p,encoding='utf-8',newline='').read(); cr='\r\n' in s; s=s.replace('\r\n','\n')
for t in runpy.run_path(sys.argv[1])['R']:
    a,b=t[0],t[1]; n=t[2] if len(t)>2 else 1
    if s.count(a)!=n: sys.exit(f'found {s.count(a)} times: {a[:120]}')
    s=s.replace(a,b)
open(p,'w',encoding='utf-8',newline='').write(s.replace('\n','\r\n') if cr else s); print('ok')
