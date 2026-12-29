#include <tommath.h>
const char* gettext(const char*s){return s;}
extern "C" int millis(){static int m;return ++m;}
extern "C" int alloc_mp_div(mp_int*a,mp_int*b,mp_int*q,mp_int*r,mp_int*,mp_int*,mp_int*,mp_int*,mp_int*){return mp_div(a,b,q,r);}
