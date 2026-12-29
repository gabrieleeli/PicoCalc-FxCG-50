// Conta i byte vivi e il picco dello heap (--wrap di newlib).
#include <malloc.h>
#include <stddef.h>
extern "C" { void* __real__malloc_r(struct _reent*,size_t); void __real__free_r(struct _reent*,void*); void* __real__realloc_r(struct _reent*,void*,size_t);void* __real__calloc_r(struct _reent*,size_t,size_t);
static int dep; long g_cur,g_peak,g_n,g_big; static void add(void*p){ if(p){ long s=malloc_usable_size(p)+4; g_cur+=s; ++g_n; if(s>g_big)g_big=s; if(g_cur>g_peak)g_peak=g_cur;} }
void* __wrap__malloc_r(struct _reent*r,size_t n){void*p=__real__malloc_r(r,n);if(!dep)add(p);return p;}
void* __wrap__calloc_r(struct _reent*r,size_t n,size_t m){++dep;void*p=__real__calloc_r(r,n,m);--dep;add(p);return p;}
void __wrap__free_r(struct _reent*r,void*p){ if(p&&!dep) g_cur-=malloc_usable_size(p)+4; __real__free_r(r,p);}
void* __wrap__realloc_r(struct _reent*r,void*p,size_t n){ if(p) g_cur-=malloc_usable_size(p)+4; ++dep;void*q=__real__realloc_r(r,p,n);--dep; add(q); return q;}
}
