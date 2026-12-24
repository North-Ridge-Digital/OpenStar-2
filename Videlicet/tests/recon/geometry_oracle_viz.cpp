// Stands in for viz.exe so that the original SDK geometry plugins (*.evp import ev* from "viz.exe") load into this
// process and record their evNewGeom/evNewMesh/evVertex/... stream (docs/GEOMETRY_ORACLE.md). 32-bit MSVC only:
//   cl /EHsc /O2 geometry_oracle_viz.cpp /Fe:viz.exe      (the executable must be named viz.exe)
// usage: viz.exe <plugin dir> <cases> <out>; every case is run at LOD 0..5.
#include <windows.h>
#include <cstdio>
#include <cstdint>
#include <cstring>
#include <map>
#include <string>
#include <vector>
#include <fstream>
#include <sstream>
#define EXPORT extern "C" __declspec(dllexport)
static FILE* out=nullptr;
struct Param {std::string name;char type;uint32_t def;};
static std::vector<Param>* reg=nullptr;
static uint32_t bits(float f){uint32_t u;memcpy(&u,&f,4);return u;}
static void add(const char* n,char t,uint32_t d){if(reg) reg->push_back({n,t,d});}
EXPORT void evRegisterPlugin(const char*){}
EXPORT void evRegisterPluginFolder(const char*){}
EXPORT void evRegisterPluginType(int){}
EXPORT void evRegisterTotalSize(int s){if(reg) reg->push_back({"<total>",'S',uint32_t(s)});}
EXPORT void evRegisterUseLOD(bool){}
EXPORT void evRegisterInfoText(const char*,const char*){}
EXPORT void evRegisterParameterFloat(const char* n,const char*,float d,float,float){add(n,'f',bits(d));}
EXPORT void evRegisterParameterInt(const char* n,const char*,int d,int,int){add(n,'i',uint32_t(d));}
EXPORT void evRegisterParameterBool(const char* n,const char*,bool d){add(n,'b',d?1u:0u);}
EXPORT void evRegisterParameterColor(const char* n,const char*,unsigned long d){add(n,'c',uint32_t(d));}
EXPORT void evRegisterParameterRadio(const char* n,const char*,int d,const char**){add(n,'r',uint32_t(d));}
EXPORT bool evNewGeom(const char* n,int type,bool normals,bool tex,bool colors){fprintf(out,"G %d %d %d %d\n",type,normals,tex,colors);return true;}
EXPORT bool evEndGeom(){fprintf(out,"E\n");return true;}
EXPORT bool evNewMesh(int type){fprintf(out,"M %d\n",type);return true;}
EXPORT bool evNewOutline(){fprintf(out,"O\n");return true;}
static int vertices=0;
EXPORT int evVertex(float x,float y,float z){fprintf(out,"V %08x %08x %08x\n",bits(x),bits(y),bits(z));return vertices++;}
EXPORT void evNormal(float x,float y,float z){fprintf(out,"N %08x %08x %08x\n",bits(x),bits(y),bits(z));}
EXPORT void evTexCoord(float u,float v){fprintf(out,"T %08x %08x\n",bits(u),bits(v));}
EXPORT void evColor(unsigned long c){fprintf(out,"C %08lx\n",c);}
typedef void (*Init)();
typedef void (*NewGeom)(void*,int);
struct Plugin {HMODULE m;NewGeom geom;std::vector<Param> params;};
int main(int argc,char** argv){
  if(argc<4) return 2;
  std::map<std::string,Plugin> plugins;
  std::ifstream cases(argv[2]);
  out=fopen(argv[3],"w");
  std::string line;
  while(std::getline(cases,line)){
    if(line.empty()) continue;
    std::istringstream in(line);std::string name;in>>name;
    auto it=plugins.find(name);
    if(it==plugins.end()){
      Plugin p;std::string path=std::string(argv[1])+"\\"+name+".evp";
      p.m=LoadLibraryA(path.c_str());
      if(!p.m){fprintf(stderr,"cannot load %s (%lu)\n",path.c_str(),GetLastError());return 1;}
      reg=&p.params;((Init)GetProcAddress(p.m,"PLUGIN_INIT"))();reg=nullptr;
      p.geom=(NewGeom)GetProcAddress(p.m,"PLUGIN_NEW_GEOM");
      it=plugins.emplace(name,p).first;
      fprintf(out,"P %s",name.c_str());for(auto& q:p.params) fprintf(out," %s:%c:%08x",q.name.c_str(),q.type,q.def);fprintf(out,"\n");
    }
    std::vector<uint32_t> data;
    for(auto& q:it->second.params) if(q.type!='S') data.push_back(q.def);
    std::string tok;
    while(in>>tok){
      bool color=tok[0]=='#';if(color) tok=tok.substr(1);
      auto eq=tok.find('=');std::string k=tok.substr(0,eq),v=tok.substr(eq+1);
      size_t slot=0;bool found=false;
      for(auto& q:it->second.params){if(q.type=='S') continue;if(q.name==k){found=true;break;}++slot;}
      if(!found){fprintf(out,"! unknown parameter %s\n",k.c_str());continue;}
      char t=0;size_t s2=0;for(auto& q:it->second.params){if(q.type=='S') continue;if(s2==slot){t=q.type;break;}++s2;}
      if(color) data[slot]=uint32_t(strtoul(v.c_str(),nullptr,16));
      else if(t=='f'){float f=float(atof(v.c_str()));data[slot]=bits(f);}
      else data[slot]=uint32_t(int(atof(v.c_str())));
    }
    data.resize(data.size()+64,0);
    for(int lod=0;lod<6;++lod){
      fprintf(out,"CASE %s\nLOD %d\n",line.c_str(),lod);
      vertices=0;
      std::vector<uint32_t> copy=data;
      it->second.geom(copy.data(),lod);
      fprintf(out,"END\n");
    }
  }
  fclose(out);return 0;}
