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
extern "C" int alloc_mp_div(mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*, mp_int*);
typedef unsigned char BYTE;
struct SHA256_CTX { BYTE data[64]; unsigned datalen; unsigned long long bitlen; unsigned state[8]; };
bool on_key_pressed();
[[noreturn]] void fxai_cas_too_big();   /* numero oltre il limite: Memory ERROR, mai undef o infinito */
[[noreturn]] void fxai_cas_bad_access(); /* indice fuori da un vettore: il calcolo si ferma */
namespace giac { extern const char* giac_aide_location; }
int read_nand(...);
#endif
