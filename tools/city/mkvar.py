# mkvar.py <base name> <new name> <old text file or inline pairs>: a variant of the shader texts for a measurement
import sys
S="work/citywork/"
b,n=sys.argv[1],sys.argv[2]; s=open(S+f"v_{b}.cpp",encoding="utf-8",newline="").read().replace("\r\n","\n")
p=sys.stdin.buffer.read().decode("utf-8").replace("\r\n","\n").split("\n@@\n")
for x in p:
    if not x.strip(): continue
    o,w=x.strip("\n").split("\n=>\n") if "\n=>\n" in x else (x.strip("\n").split("\n=>")[0],"")
    c=s.count(o); assert c==1,(c,o[:100]); s=s.replace(o,w)
open(S+f"v_{n}.cpp","w",encoding="utf-8",newline="").write(s.replace("\n","\r\n")); print(n,"ok")
