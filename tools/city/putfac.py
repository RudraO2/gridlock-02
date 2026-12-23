import sys
f,t=sys.argv[1],sys.argv[2]
s=open(f,encoding="utf-8",newline="").read().replace("\r\n","\n"); n=open(t,encoding="utf-8",newline="").read().replace("\r\n","\n")
a=s.index("  bool lid=(id==29||id==28)&&abs(N.y)>.7"); b=s.index("    } else {                                       // curtain wall")
head='''  bool lid=(id==29||id==28)&&abs(N.y)>.7,fac=id==29&&!lid,cur=id==28&&!lid,brick=id==1,stone=id==14; float open=0.,pane=0.,sh=-1.,rus=0.; vec3 glass=vec3(0.);
  if(fac||cur){                                    // a whole wall of windows on one quad
    vec3 R3=normalize(cross(vec3(0,1,0),N)+vec3(1e-4,0,0)); vec3 d=vec3(dot(-V,R3),-V.y,max(dot(V,N),.05)),sl=vec3(dot(uSun,R3),uSun.y,-dot(uSun,N)); sh=dot(N,uSun)>0.?shadowAt(vP,Ng):0.; float day=uPal[16].w,bh; int st; emi=vec3(0.);
'''
s=s[:a]+head+n+s[b:]
open(f,"w",encoding="utf-8",newline="").write(s.replace("\n","\r\n"))
