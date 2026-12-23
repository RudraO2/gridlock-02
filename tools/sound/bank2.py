import sys; exec(open("bench.py").read().split("o+=cut('struct MotorSpec")[0])
i=src.index('// ---- one-shots, rendered once ----'); j=src.index('struct MotorSpec {'); j=src.rindex('// ---- engines',0,j)
t=src[i:j]; 
v=src[src.index('enum Vox {'):src.index('struct Noises : Foley {')]; o+=t.replace(v,'')
names=[x.strip().split(',')[0].split('=')[0].strip() for x in src[src.index('  SX_POP,'):src.index('  SX_VOX,')].split('\n') if x.strip().startswith('SX_')]
o+=('struct B{ static constexpr float SR=44100; std::vector<Wave> bank[SX_N];\n'+src[src.index('  static float loudest('):src.index('  std::atomic<int> halves{0};')]+'};\n' if 'static float loudest(' in src else '')+'static void wav(const char*fn,const std::vector<float>&a){FILE*f=fopen(fn,"wb");fwrite(a.data(),4,a.size(),f);fclose(f);}\nint main(int c,char**v){const char*nm[]={'+','.join('"%s"'%n for n in names)+'};\n#pragma omp parallel for\nfor(int k=0;k<%d;k++){Noises f;f.nz=Hiss(777+k*131);f.r=Rng(31+k);B Q; Q.bank[k]=f.get(k); Q.blend(k); Q.soothe(k); auto&b=Q.bank[k];for(size_t i=0;i<b.size();i++)wav((std::string(v[1])+"/"+nm[k]+"_"+std::to_string(i)+".f32").c_str(),b[i]);}}'%len(names)
open(out,'w',encoding='utf8').write(o)
