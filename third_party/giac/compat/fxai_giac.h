#pragma once
/* Incluso per primo in ogni sorgente di Giac (-include): le dichiarazioni che la porta
 * Numworks prende dal sistema della calcolatrice. Le definizioni sono in src/cas_port.cpp. */
#include <time.h>
#include <alloca.h>
#include <stdio.h>
#include <stddef.h>
#include <tommath.h>
#define FXAI_CAS 1
#ifdef __cplusplus
/* malloc, exit... in C++ sono dichiarate noexcept: il compilatore toglie i punti di uscita e
 * un'eccezione (AC, memoria finita) che le attraversa finisce in std::terminate. Giac chiama
 * quindi per nome le nostre versioni (src/cas_memory.cpp), che possono lanciare. */
#include <cstdlib>
#include <cassert>
extern "C" {
void* fxcas_malloc(size_t);
void* fxcas_calloc(size_t, size_t);
void* fxcas_realloc(void*, size_t);
[[noreturn]] void fxcas_exit(int);
[[noreturn]] void fxcas_abort();
}
namespace std { using ::fxcas_malloc; using ::fxcas_calloc; using ::fxcas_realloc; using ::fxcas_exit; using ::fxcas_abort; }
#define malloc(n) fxcas_malloc(n)
#define calloc(n, size) fxcas_calloc(n, size)
#define realloc(p, n) fxcas_realloc(p, n)
#define exit(code) fxcas_exit(code)
#define abort() fxcas_abort()
#undef assert
#define assert(c) ((c) ? (void) 0 : fxcas_abort())
extern "C" int alloc_mp_div(mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*);
typedef unsigned char BYTE;
struct SHA256_CTX { BYTE data[64]; unsigned datalen; unsigned long long bitlen; unsigned state[8]; };
bool on_key_pressed();
[[noreturn]] void fxai_cas_too_big();   /* numero oltre il limite: Memory ERROR, mai undef o infinito */
[[noreturn]] void fxai_cas_bad_access(); /* indice fuori da un vettore: il calcolo si ferma */
namespace giac { extern const char* giac_aide_location; }
int read_nand(...);
#endif
