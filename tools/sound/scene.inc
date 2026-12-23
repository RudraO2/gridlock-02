static void wav(const char*fn,const std::vector<float>&a){FILE*f=fopen(fn,"wb");uint32_t n=a.size()*2,h[11]={0x46464952,n+36,0x45564157,0x20746d66,16,0x10001,44100,88200,0x100002,0x61746164,n};fwrite(h,4,11,f);for(float v:a){short s=(short)(clampf(v,-1,1)*32767);fwrite(&s,2,1,f);}fclose(f);}
int main(int c,char**v){ std::string dir=v[1];
#ifdef NEWSND
 tyreTakes.load(); if(!tyreTakes.ready) puts("NO TAKES");
#endif
 struct K{const char*n;int k;float gain,vmax;}; const K ks[]={{"cab",VK_CAB,.85f,47},{"compact",VK_COMPACT,.85f,44},{"sport",VK_SPORT,.5f,78},{"muscle",VK_MUSCLE,.6f,71},{"truck",VK_TRUCK,.85f,33}};
 static const float G[6]={.15f,.28f,.44f,.63f,.82f,1.05f};
 for(auto&K:ks) for(int sc=0;sc<5;sc++){ static const char*sn[]={"idle","drive","drift","cruise","skid"}; Ride r; auto&m=MOTOR[K.k]; std::vector<float> o; float sp=0; int g=0; int cues=0;
  int frames=sc==1?720:360; for(int f=0;f<frames;f++){ float t=f/60.f; RideIn q; q.key=7; q.kind=K.k; q.own=true; q.engine=sc!=4; q.gain=K.gain; float slip=0;
   if(sc==0){q.rpm=m.idle;q.load=0;}
   if(sc==1){ bool on=t<9; q.load=on?1:0; float acc=on?9.f*(1-sp/K.vmax):-2.5f; sp=std::max(0.f,sp+acc/60); float rr=m.red*sp/(K.vmax*G[g]); if(on&&g<5&&rr>m.red*.92f)g++; if(!on&&g>0&&rr<m.red*.35f)g--; q.rpm=clampf(m.red*sp/(K.vmax*G[g]),m.idle,m.red);}
   if(sc==2||sc==4){ sp=16; q.load=.8f; q.rpm=m.red*.68f; slip=t<.5f?0:t<5?.55f+.4f*sinf(t*2.1f)*sinf(t*.7f+1):0; }
   if(sc==3){ sp=14; q.load=.25f; q.rpm=m.idle+(m.red-m.idle)*.28f; }
   q.speed=sp; 
#ifdef NEWSND
   q.slip=sat(slip); q.gear=g; float w[32];
#else
   { static float sk=0,at=0; if(f==0)sk=at=0; sk=std::max(0.f,sk-3/60.f); at-=1/60.f; if(slip>.3f&&at<=0){sk=std::max(sk,sat((.2f+.35f*slip)*1.7f));at=.24f;} q.slip=std::max(sk,smooth(.3f,1,slip)); }
#endif
   r.in=q; for(int i=0;i<736;i+=32){ float x[32]; int n=32; bool ok=
#ifdef NEWSND
     r.run_(x,w,n,[&](const Ride::Cue&){cues++;});
#else
     r.run_(x,n,[&](const Ride::Cue&){cues++;});
#endif
     for(int j=0;j<n;j++) o.push_back(ok?x[j]*r.gain*1.0f:0); } }
  wav((dir+"/"+K.n+"_"+sn[sc]+".wav").c_str(),o); } }
