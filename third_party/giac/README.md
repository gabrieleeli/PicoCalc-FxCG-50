# Giac per la modalità CAS (v1.33.0, solo Pimoroni Pico Plus 2 W)

[Giac](https://www-fourier.univ-grenoble-alpes.fr/~parisse/giac.html) è il sistema di
calcolo simbolico di **Bernard Parisse** e altri (`AUTHORS`). Licenza: **GPL 3 o
successiva** (`LICENSE`), come il progetto.

| | |
|---|---|
| Versione | 2.1.0, dal pacchetto sorgente di Debian `giac_2.1.0.1+dfsg2.orig.tar.xz` |
| SHA-256 | `3fd4f06a75e386dc13690b3f43dcdbaf0df35b7060d7a7b8952ea0c2efdf6c0a` |
| `src/` | i 108 file elencati in `FILES`, modificati come in `fxai.patch`, più `input_parser.cc/.h`, `input_lexer.cc` e `lexer.h` generati con bison 3.8.2 e flex 2.6.4 |
| `compat/` | configurazione e intestazioni **nostre** al posto di quelle della Numworks |
| Compilazione | `cmake/fxai_giac.cmake`: opzioni della porta Numworks (KhiCAS), `-Os`, senza RTTI, `-w` |

Il resto del firmware non vede Giac: l'unico sorgente che lo include è
`src/cas_port.cpp`; `src/cas_memory.cpp` gli dà la memoria.

## Modifiche

Ogni modifica è segnata `FXAI` nel sorgente ed è in `fxai.patch`.

| File | Modifica | Perché |
|---|---|---|
| `gen.cc` | un intero oltre `MPZ_MAXLOG2`, un fattoriale, una combinazione o una disposizione troppo grandi chiamano `fxai_cas_too_big()` | Giac dava `undef` o `+oo`: un risultato sbagliato |
| `gen.cc` | lo stesso stampando un intero troppo lungo; la lunghezza si controlla dai bit, prima di contare le cifre | dava il testo `Integer_too_large…`; contare le cifre di `2^300000` è una conversione lunga che AC non ferma |
| `input_lexer.ll` | il testo da leggere è una `std::string` e non un vettore di 4 096 caratteri sulla pila | oltre il limite calcolava un'altra espressione |
| `global.cc` | la tabella dei nomi si legge allo stesso modo a 32 e a 64 bit | sul PC le funzioni erano puntatori nulli |
| `usual.cc` | `rad2deg_e` e `rad2grad_e` puntavano alla funzione `_prod` invece che a `__prod`; `grad2rad_e` usava 180 invece di 200 (la tabella non `alias` dello stesso file ha 200) | derivare arcsin, arccos, arctan in gradi mandava in crash; derivate in gradianti sbagliate |
| `usual.cc` (`sto`), `sym2poly.cc` (`normal`) | senza contesto nessuna ipotesi e nessuna memorizzazione | scriveva il valore nella variabile stessa, che per le lettere è una costante: crash (sulla scheda, una scrittura in flash) |
| `vector.h` | un indice fuori da un `imvector` chiama `fxai_cas_bad_access()` | leggeva memoria a caso: ora il calcolo si ferma con un messaggio |
| `vector.h` | `_realloc` alloca prima di cambiare `_taille` | un'eccezione da `new` (AC, memoria finita) lasciava il vettore a metà: crash |
| `first.h`, `index.h`, `monomial.h` | niente `<cassert>` | `assert` è in `compat/fxai_giac.h` e ferma il calcolo invece del programma |
| `intg.cc` | `integrate_id_rem` controlla che `propf` non sia vuoto | `int(sqrt(sin(10/x)),x)`: `back()` di un vettore vuoto |
| `poly.h` | `Tsqff_char0` ha un numero massimo di giri | con un coefficiente indefinito (`factor(1/((x+1)-(x+1))…)`) non finiva e AC non lo fermava |
| `global.cc`, `input_lexer.ll` | due conversioni da puntatore a intero scritte per esteso, in funzioni che il CAS non chiama | clang a 64 bit (il fuzzer) non le accettava; sulla scheda il codice è lo stesso |
| `vecteur.cc` | `multmatvecteur` non prova i campi finiti | usa `dynamic_cast`, il firmware è senza RTTI |
| `help.cc` | niente testi di aiuto né file di aiuto | 826 KB inutili qui |
| `kdisplay.h` | `printf(...)` vuota | non c'è una console |
| `input_parser.yy` | `%lex-param` | bison recente non usa più `YYLEX_PARAM` |

`compat/fxai_giac.h` (nostro, incluso per primo) dà a Giac `malloc`, `calloc`, `realloc`,
`exit`, `abort` e `assert` dichiarate come funzioni che **possono lanciare**: quelle di
sistema sono `noexcept`, e un'eccezione che le attraversa chiuderebbe il firmware.
`src/cas_port.cpp` abbassa anche tre limiti di Giac pensati per un computer: 86 000 bit per un
intero (`MPZ_MAXLOG2`, `powlog2float`) e 4 000 cifre stampate (`MAX_PRINTABLE_ZINT`).

LibTomMath riceve le stesse con le sue macro `MP_MALLOC`…, senza modifiche ai sorgenti.

File tolti perché qui vuoti o dannosi: `first.cc` (ridefinisce `operator new` globale),
`cocoa.cc`, `pari.cc`, `quater.cc`, `mathml.cc`, `kdisplay.cc`, `kadd.cc`,
`static_help.h`. Le funzioni che mancano hanno una definizione vuota in `src/cas_port.cpp`.

## Aggiornare

```bash
third_party/giac/update.sh /tmp/giac            # rifa' src/ e ../libtommath dagli originali
third_party/giac/update.sh /tmp/giac --check    # controlla che coincidano, senza scrivere
third_party/giac/update.sh /tmp/giac --patch    # dopo una modifica in src/: rifa' fxai.patch
```

Per una versione nuova: cambiare nome e SHA-256 in `update.sh`, riprovare la patch,
aggiornare `FILES`, poi eseguire `cas_port_test`, gli altri test `cas_*` e
`tools/cas_probe/run_arm.sh`.
