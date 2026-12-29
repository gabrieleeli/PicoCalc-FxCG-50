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


extern "C" { extern long g_cur,g_peak,g_n,g_big; }
extern "C" __attribute__((noinline)) void mark_begin(const char*s,int idx){ asm volatile(""::"r"(s),"r"(idx)); }
extern "C" __attribute__((noinline)) void mark_end(const char*s,const char*r,long peak,long cur){printf("%s => %.90s {picco %ld ora %ld}\n",s,r,peak,cur);fflush(stdout); asm volatile(""::"r"(s),"r"(r),"r"(peak),"r"(cur)); }
static const char* t[]={
#include "cases.inc"
};
int main(){ { context ct; 
 mark_begin("avvio",0); { gen g(std::string("1+1"),&ct); g=eval(g,1,&ct);} mark_end("avvio","",g_peak,g_cur);
 for(auto s:t){ g_peak=g_cur; mark_begin(s,1); std::string r; try{ gen g(std::string(s),&ct); g=eval(g,1,&ct); r=g.print(&ct);}catch(std::exception&e){r=std::string("EXC ")+e.what();} mark_end(s,r.c_str(),g_peak,g_cur);} }
 mark_begin("fine",2); mark_end("fine","",g_peak,g_cur); return 0;}
