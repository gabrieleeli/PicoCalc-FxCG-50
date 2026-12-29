// Ponte tra Giac e il firmware (solo prova).
#include "giacPCH.h"
#include "gen.h"
#include "prog.h"
#include "global.h"
#include <string>
#include <string.h>
using namespace giac;
static context* g_ct;
extern "C" void casb_open(){ if(!g_ct) g_ct=new context; }
extern "C" void casb_close(){ delete g_ct; g_ct=0; }
extern "C" void casb_break(int on){ ctrl_c=on; interrupted=on; }
extern "C" int casb_run(const char* in,char* out,int n){
  int ok=1; std::string r;
  try{ gen g(std::string(in),g_ct); g=eval(g,1,g_ct); r=g.print(g_ct); }
  catch(std::exception& e){ ok=0; r=std::string("EXC ")+e.what(); }
  catch(...){ ok=0; r="EXC"; }
  strncpy(out,r.c_str(),n-1); out[n-1]=0; return ok; }
