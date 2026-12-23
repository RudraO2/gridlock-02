import re,time,urllib.request,concurrent.futures as cf,os,sys
sys.stdout.reconfigure(encoding='utf8')
url={}
for l in open('cs.txt',encoding='utf8'):
    p=l.strip().split(' | ')
    if len(p)>4: url[p[1]]=(p[2],p[-1])
ids="71736 71737 71738 71739 71740 71741 76804 76805 76806 614627 850041 628044 178889 251661 251662 529225 237374 495795 383476 208695 778421 842579 842580 831891 556691 401558 479351 558848 405322 237375 592388 420356 545692 807438 332056 332057 332058 332059 329516 675475 151624 244238 805170 861043 534852 341280 627523 173007 200974 333320 505321 141240 585215 496171".split()
H={"User-Agent":"Mozilla/5.0"}
def get(u):
    for k in range(4):
        try: return urllib.request.urlopen(urllib.request.Request(u,headers=H),timeout=25).read()
        except Exception as e: time.sleep(2+3*k)
    return b''
def g(i):
    fn=f'cars/{i}.mp3'
    if not os.path.exists(fn): 
        b=get("https://cdn.freesound.org/previews/"+url[i][1].replace('-lq','-hq')); 
        if len(b)>2000: open(fn,'wb').write(b)
    uid=url[i][1].split('_')[1].split('-')[0]
    h=get(f"https://freesound.org/s/{i}/").decode('utf8','replace')
    lic=re.search(r'creativecommons\.org/(publicdomain/zero|licenses/[\w-]+)',h); au=re.search(r'/people/([^/"]+)/sounds/%s'%i,h)
    return f"{i} | {'ok' if os.path.exists(fn) else 'FAIL'} | {lic[1] if lic else '?'} | {au[1] if au else '?'} | {url[i][0][:60]}"
with cf.ThreadPoolExecutor(4) as ex:
    r=list(ex.map(g,ids))
open('cars/lic.txt','w',encoding='utf8').write('\n'.join(r)); print('\n'.join(r))
