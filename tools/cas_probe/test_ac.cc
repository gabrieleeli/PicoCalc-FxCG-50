#include "giacPCH.h"
#include "gen.h"
#include "prog.h"
#include "global.h"
#include <malloc.h>
#undef printf
#include <stdio.h>
#include <string>
using namespace giac;
extern "C" void initialise_monitor_handles(void);



#include <stdexcept>
extern "C" { extern long g_cur,g_peak,g_n,g_big; }
static long polls,armed=-1; static long after;
bool on_key_pressed(){ ++polls; if(armed>=0&&polls>=armed){ ++after; throw std::runtime_error("AC"); } return false; }
static const char* t[]={
#include "cases.inc"
};
static std::string calc(const char*s,context*ct,bool&brk){ std::string r; brk=false; try{ gen g(std::string(s),ct); g=eval(g,1,ct); r=g.print(ct);}catch(std::exception&e){ brk=true; r=e.what(); } return r; }
int main(){ context ct; bool b; calc("1+1",&ct,b); int tot=0,brk=0,bad=0,swallow=0; long base=g_cur,mx=0;
 static const int K[]={1,2,3,5,10,20,40,80,150,300,600,1100,2000,4000};
 for(auto s:t) for(int k:K){ polls=0; after=0; armed=k; std::string r=calc(s,&ct,b); bool hit=after>0; armed=-1; if(!hit) break; ++tot; if(b)++brk; else ++swallow; if(!b) printf("inghiottita: %s k=%d -> %.60s\n",s,k,r.c_str());
   ctrl_c=interrupted=kbd_interrupted=false; bool b2; std::string q=calc("factor(x^2-1)",&ct,b2); if(q!="(x-1)*(x+1)"){++bad; printf("DOPO SBAGLIATO: %s k=%d %.60s\n",s,k,q.c_str());} if(g_cur>mx)mx=g_cur; }
 printf("interruzioni %d, uscite con eccezione %d, inghiottite %d, calcolo dopo sbagliato %d, memoria prima %ld ora %ld max %ld\n",tot,brk,swallow,bad,base,g_cur,mx);
 int diff=0; for(auto s:t){ std::string r=calc(s,&ct,b); if(b)++diff; } printf("tutti i casi rifatti dopo le interruzioni: eccezioni %d, primo %s, memoria %ld\n",diff,calc(t[0],&ct,b).c_str(),g_cur); return 0;}
