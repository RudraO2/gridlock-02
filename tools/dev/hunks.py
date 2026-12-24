# hunks.py <regex> [-v regex] [-f file]: stages only those hunks of gridlock.cpp (or of the file) whose changed lines match. Built from the old file line by line, so nothing can slip to another place
import re,subprocess,sys
run=lambda *a,**k:subprocess.run(a,capture_output=True,check=True,**k).stdout
F=sys.argv[sys.argv.index('-f')+1] if '-f' in sys.argv else 'gridlock.cpp'
old=run('git','show',':'+F).decode('utf-8').split('\n')
d=run('git','diff','-U0',F).decode('utf-8'); hs=re.split(r'(?m)^(?=@@ )',d)[1:]
skip=sys.argv[sys.argv.index('-v')+1] if '-v' in sys.argv else None
out=[];at=0;n=0
for h in hs:
    ls=h.split('\n'); m=re.match(r'@@ -(\d+)(?:,(\d+))? \+(\d+)(?:,(\d+))? @@',ls[0]); a=int(m[1]); c=int(m[2]) if m[2] is not None else 1
    body=[l for l in ls[1:] if l and l[0] in '+-']; minus=[l[1:] for l in body if l[0]=='-']; plus=[l[1:] for l in body if l[0]=='+']
    i=a-1 if c else a
    if not any(re.search(sys.argv[1],l) for l in body) or (skip and any(re.search(skip,l) for l in body)): continue
    assert old[i:i+c]==minus,(ls[0],old[i:i+c][:1],minus[:1])
    out+=old[at:i]+plus; at=i+c; n+=1
out+=old[at:]
blob=run('git','hash-object','-w','--stdin',input='\n'.join(out).encode('utf-8')).decode().strip()
run('git','update-index','--cacheinfo','100644,'+blob+','+F); print(n,'of',len(hs),'hunks staged')
