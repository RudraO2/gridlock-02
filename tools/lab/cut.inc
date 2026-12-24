// What a part of the shaders costs: LAB_CUT=shadow,env leaves these parts out before the shaders are compiled. Compare the passes with and without.
namespace lab {
static void cutShaders() {
  const char *w = getenv("LAB_CUT");
  if (!w) return;
  static std::string common = GLSL_COMMON, scene = FS_SCENE, leaf = LEAF_GLSL;
  struct { const char *name, *from, *to; } K[] = {
      {"shadow", "float shadowAt(vec3 p,vec3 n){", "float shadowAt(vec3 p,vec3 n){ return 1.;"},
      {"shadow4", "if(c<.5&&uNight<.5)", "if(false)"},
      {"lamps", "if(p.y>uGridP.w) return;", "return;"},
      {"lamps6", "for(int k=0;k<16;k++)", "for(int k=0;k<6;k++)"},
      {"env", "vec3 envAt(vec3 d,float rough,vec3 p){", "vec3 envAt(vec3 d,float rough,vec3 p){ return skyEnv(d,rough);"},
      {"fog", "vec3 fogged(vec3 c,vec3 p){", "vec3 fogged(vec3 c,vec3 p){ return c;"},
      {"bump", "vec3 bump(vec3 n,float h,float k){", "vec3 bump(vec3 n,float h,float k){ return n;"},
      {"rooms", "vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){", "vec3 roomAt(vec3 p,vec3 d,vec3 room,float r,float lit,float office){ return vec3(.1);"},
      {"material", "\n#ifdef P_WALL\n  bool lid=", "\n oC=vec4(vC.rgb*(.3+.7*max(dot(normalize(vN.xyz),uSun),0.)),0.); return;\n#ifdef P_WALL\n  bool lid="},
      {"light", "  // ---- lighting\n", "  oC=vec4(alb*(.3+.7*max(dot(N,uSun),0.)),0.); return;\n"}};
  for (auto &k : K) {
    const std::string n = std::string(",") + w + ",", m = std::string(",") + k.name + ",";
    if (n.find(m) == std::string::npos) continue;
    bool done = false;
    for (std::string *s : {&common, &scene})
      if (const size_t i = s->find(k.from); i != std::string::npos) s->replace(i, strlen(k.from), k.to), done = true;
    if (!done) printf("cut: %s is not there\n", k.name);
  }
  GLSL_COMMON = common.c_str(), FS_SCENE = scene.c_str();
}
}  // namespace lab
