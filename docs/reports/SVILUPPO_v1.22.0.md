# Sviluppo della v1.22.0 — Python alla parità del capitolo 17

Obiettivo della versione: portare la modalità **Python** della Pimoroni Pico
Plus 2 W dallo stato Base della v1.17.0 alla **parità con il capitolo 17** del
manuale fx-CG50, con gli script sulla microSD (`PICOCALC/CODE/PY`, l'archivio
di Program), l'`import` dei file della cartella e delle librerie
(`PICOCALC/LIB/PY`) e i moduli della calcolatrice (math, random, casioplot,
turtle, matplotl), così che Python diventi **Available**. Analisi, tabella
voce per voce (PY-01…PY-82) e decisioni scritte prima del codice:
[ANALISI_FONTI_v1.22.0.md](ANALISI_FONTI_v1.22.0.md). Guida:
[PYTHON.md](../PYTHON.md). Il **Raspberry Pi Pico 2 W resta congelato** alla
v1.16.0. **Nessuna prova su hardware**:
[HARDWARE_TEST_v1.22.0.md](../HARDWARE_TEST_v1.22.0.md) (HW-334…HW-353).

## 1. Git

| Voce | Valore |
|---|---|
| Partenza | `main` = `c055018` (v1.21.0); `git fetch origin main` all'inizio e prima della pubblicazione |
| Branch di lavoro | `claude/blissful-knuth-x1ei65` (commit intermedi: analisi e budget, nucleo e controller, `python_flow_test`, librerie e fornitore dei file, correzioni dal fuzzing, documentazione) |
| Pubblicazione | un solo commit su `main` in fast-forward, «PicoCalc FxCG-50 v1.22.0: Python …» |

## 2. Decisioni

Le domande della fase 0 hanno le risposte in
[ANALISI_FONTI §9](ANALISI_FONTI_v1.22.0.md#9-domande-aperte-e-risposte-scelte) (QP1–QP24). Durante lo sviluppo
si sono aggiunte:

| # | Decisione | Motivo |
|---|---|---|
| S1 | Riferimento di Python: **CPython 3.13**. Tre livelli di prova: un caso per voce del capitolo 17 dai tasti (`python_flow_test`), il nucleo con un fornitore di file in memoria (`python_test`: console, errori, import, casioplot, moduli, seme di `random`) e due prove differenziali: la **geometria della tartaruga** contro `turtle.TNavigator` di CPython su 30 sequenze (`tools/python_ref.py` → `tests/python_ref/turtle_ref.inc`) e il **corpus** `tests/python_corpus` (6 programmi: basi, funzioni, classi, ingresso, testo, matematica) con l'uscita di CPython byte per byte | come per C, C++, C# e Java, il confronto con l'implementazione di riferimento trova i difetti che un caso scritto a mano non vede |
| S2 | turtle e matplotl scritti in **Python** (`src/python_modules/*.py`), nella flash come testo (`src/python_modules.cpp`, generato da `tools/python_modules.py`, controllato da `python_modules_test`) e compilati all'`import` nell'heap di MicroPython; `import matplotlib.pyplot as plt` funziona (pacchetto `matplotlib` con `pyplot` = `from matplotl import *`) | meno flash del C, provabili contro CPython, e gli script scritti per matplotlib sul PC girano |
| S3 | Le primitive di disegno in C sono **private** di casioplot: `_line` (Bresenham con lo spessore, segmenti lunghissimi accorciati alla tela), `_rect`, `_turtle` (la freccia sopra la tela, fuori da `get_pixel`), `_text_size`; `from casioplot import *` non le porta (QP24) | il disegno in Python puro era lento; i nomi con «_» restano fuori dal catalogo e da `dir()` usato dagli studenti |
| S4 | Tre dimensioni del testo vere: small Spleen 6×12, medium Unifont 8×16, large Unifont ingrandito 1,5 volte (12×24) | nella v1.17.0 medium e large erano uguali |
| S5 | La SHELL si inizializza con un lavoro **Restart** dentro la coroutine (`mp_deinit` + `mp_init` sulla stessa pila e lo stesso heap): niente allocazioni nuove a ogni RUN; «SHELL Initialized» quando la SHELL torna (non la prima volta) | 17-17: interprete nuovo a ogni RUN e uscendo dalla SHELL |
| S6 | Errori: il traceback di MicroPython con il nome del file (`__file__` = il nome dello script, i moduli importati con il loro); le **cornici** (file, riga) lette dal traceback servono a portare l'editor sulla riga (QP20); le righe scritte durante la stampa dell'errore sono **marcate** e la SHELL le colora di rosso; il colore di una riga lo decide il suo primo carattere | PY-70, PY-71; una riga vuota dopo l'errore non deve colorare la riga seguente (F13) |
| S7 | Conferme (DELETE, «Salvare ed eseguire?», «Salvare le modifiche?», migrazione): il controller legge Sì e No da sé | `ModeShell::modalKey` chiama la funzione solo per Sì e `mode_shell.cpp` è condiviso con il Pico 2 W congelato |
| S8 | Nomi doppi controllati sull'**elenco** della cartella, senza distinguere le maiuscole; se l'elenco non si legge, niente file nuovo (errore della SD) | la SD di prova in RAM distingue i casi diversamente da FAT; mai sopra un file (F17) |
| S9 | Dopo un errore o AC si resta nella SHELL (il disegno si mostra alla fine solo se lo script è finito bene o con `sys.exit`) | 17-25: il messaggio d'errore si legge nella SHELL |
| S10 | Il CATALOG ricorda l'ultima categoria scelta finché si resta nella modalità; il catalogo ha anche `try:except` | come il catalogo di Run-Matrix; il blocco serve agli esercizi con `input()` |
| S11 | **QP25** — `import` distingue le maiuscole come CPython anche su FAT: il fornitore dei file (`py::SdFiles`, `src/python_files.cpp`, lo stesso nella modalità e nei test) confronta i nomi delle cartelle lette (una volta per esecuzione) con quelli chiesti | uno script `Frazioni.py` che importa la libreria `frazioni` importava se stesso (FAT trova anche `Frazioni.py`): trovato da `libraries_test` (F10) |
| S12 | **QP26** — il sorgente deve essere **UTF-8 valido** come in CPython (controllo stretto: niente forme lunghe, surrogati, valori oltre U+10FFFF): script, righe della SHELL e moduli importati; `exec`, `eval` e `compile` sono quelli del nucleo di MicroPython con lo stesso controllo (`usermod/picocalc/pcevex.c`, derivato da `py/builtinevex.c` con la licenza MIT; i tre del nucleo spenti in `mpconfigport.h`), quindi anche con `bytes` e come `builtins.exec`. Un errore: `SyntaxError: Non-UTF-8 code starting with '\xe0' on line 2` con il file e la riga | un letterale con byte non validi (per esempio un file scritto sul PC in Latin-1) creava una `str` non valida e MicroPython, indicizzandola, leggeva fino a 3 byte oltre la sua fine (F14); il pacchetto `micropython_embed` resta quello generato, senza modifiche |
| S13 | `random`: `extmod/modrandom.c` di MicroPython copiato senza modifiche (la porta embed copia solo `py/`), seme dall'orologio della sessione (`MICROPY_PY_RANDOM_SEED_INIT_FUNC`), `seed(n)` ripetibile | DP4 |
| S14 | Sezione `0x0114` **v2** (cartella, ultimo script, migrazione proposta); la v1 si legge (lo script nella cartella principale, la storia di 20 righe scartata perché il manuale la cancella uscendo) | QP23 |
| S15 | Librerie Python d'esempio: `frazioni` (classe `Frazione` con le operazioni, i confronti anche con i reali, il numero misto, la lettura da testo) e `statistica` (media, mediana, moda, varianza, deviazione, quartili, regressione lineare, riassunto), `minFirmware` 1.22.0, con gli esempi `docs/examples/program/py` (uscite di CPython); `tools/libraries.py` salta `__pycache__` e `*.pyc` | QP22; una prova con CPython aveva lasciato i `.pyc` nella cartella della libreria e il manifest li elencava |
| S16 | `python_app.cpp` resta a `-O2` (l'analisi lo metteva a `-Os`) | contiene la riduzione della tela (5/6 con la priorità all'inchiostro) eseguita a ogni `show_screen()`: un percorso caldo; l'immagine sta nel budget (§8) |
| S17 | L'archivio (`code_store`) non dà mai per libero un nome che non ha potuto controllare: NEW, progetto nuovo, cartella, COPY, MOVE, RENAME e la migrazione restituiscono l'errore della SD invece di scrivere; MOVE non ripiega su «copia e cancella» se la rinomina dice che la destinazione esiste | rafforzamento trovato analizzando un falso allarme di `fuzz_codestore` (F16, F17): su una SD vera un errore di lettura isolato seguito da una scrittura riuscita avrebbe potuto sovrascrivere un file |

## 3. Scostamenti dall'analisi

| Voce dell'analisi | Implementato | Motivo |
|---|---|---|
| §4.1 `format()` tra le funzioni incorporate | non c'è (DP12) | MicroPython 1.24.1 non ha `format()`; `str.format` e le f-string sì |
| §4.2 `math.log1p` | non c'è (DP12) | assente in MicroPython 1.24.1 |
| §4.5 turtle | in più `begin_fill`, `end_fill`, `fillcolor`, `filling`, `mainloop`, la classe `Turtle` | gli esempi di turtle sul PC li usano |
| §4.6 matplotl | in più `xlim`, `ylim`, `cla`, `import matplotlib.pyplot` | come sopra |
| §5 controller a `-Os` | `-O2` (S16) | |
| §6 stima ≈ 3 712 000 B | DA-MISURARE | Python pesa poco più del previsto (fornitore dei file, `pcevex.c`) |
| QP25, QP26 | nuove (S11, S12) | trovate dai test e dal fuzzing |

## 4. Cosa c'è nel codice

| Parte | File | Note |
|---|---|---|
| Sessione | `src/python_port.cpp`, `include/python_port.hpp` | coroutine, lavoro a passi, Restart, console di 200 righe e 509 colonne con le righe d'errore, cornici, `sys.path`, tela di casioplot (linee, rettangoli, testo, tartaruga), sezione `0x0114` v2 |
| Import | `src/python_files.cpp`, `include/python_files.hpp` | `py::SdFiles`: cartella dello script, `LIB/PY/<nome>`, nomi con le maiuscole, elenchi letti una volta per esecuzione |
| Moduli in Python | `src/python_modules/turtle.py`, `matplotl.py`; `src/python_modules.cpp` (generato) | `tools/python_modules.py generate\|check` |
| Colla in C | `third_party/micropython/usermod/picocalc/pyglue.c`, `modcasioplot.c`, `pcevex.c`, `modrandom.c` (di MicroPython, non modificato) | import dei file, cornici, UTF-8, `eval`/`exec`/`compile` |
| Configurazione | `third_party/micropython/mpconfigport.h` | EXTRA_FEATURES, complessi, `collections`, `random`, import dei file, `eval`/`exec`/`compile` della PicoCalc |
| Modalità | `src/apps/python_app.cpp` | elenco, nomi, editor con le due pagine, griglie, CATALOG, SHELL, disegno, migrazione |
| Archivio | `src/code_store.cpp` | `pythonName`, migrazione solo di `PICOCALC/PY`, S17 |
| Librerie | `libraries/py/{frazioni,statistica}` (14 librerie nell'indice) | |
| Strumenti | `tools/python_modules.py`, `tools/python_ref.py`, `tools/fuzz/fuzz_python.cpp` (import dalla SD), `tests/sim/python_v122.txt` | |

## 5. Differenze inevitabili

Come previsto ([ANALISI_FONTI §7](ANALISI_FONTI_v1.22.0.md#7-differenze-inevitabili-previste)),
DP1–DP7. In più, misurate contro CPython 3.13:

| # | Differenza | Perché |
|---|---|---|
| DP8 | Sezioni con il passo di stringhe e tuple (`s[::-1]`): `NotImplementedError` (con le liste funzionano; `''.join(reversed(s))` per le stringhe) | MicroPython 1.24.1 |
| DP9 | Metodi delle stringhe che mancano: `capitalize casefold expandtabs format_map isalnum isascii isdecimal isidentifier isnumeric isprintable istitle ljust maketrans removeprefix removesuffix rjust swapcase title translate zfill`; `upper`/`lower` cambiano solo le lettere ASCII (`'à'.upper()` = `'à'`) | MicroPython 1.24.1 (le liste, i dizionari e gli insiemi hanno tutti i metodi) |
| DP10 | L'ordine dei dizionari non è quello d'inserimento oltre poche chiavi (e gli insiemi hanno un altro ordine) | tabella hash di MicroPython; il corpus usa dizionari piccoli o ordina le chiavi |
| DP11 | I reali si stampano con al più 16 cifre significative (`0.1 + 0.2` → `0.3`, CPython `0.30000000000000004`); `sum()` dei reali senza la compensazione di CPython 3.12 (`sum([0.1] * 10)` → `0.9999999999999998`) | formattazione e `sum` di MicroPython |
| DP12 | `format()`, `math.log1p`, `collections.Counter` e `defaultdict` non ci sono | MicroPython 1.24.1 |
| DP13 | `isinstance(True, int)` è `False`; le sottoclassi di `tuple` non hanno `__new__` (`turtle.Vec2D` è una classe semplice con le stesse operazioni) | MicroPython 1.24.1 |
| DP14 | Testi di alcuni errori diversi (`unsupported types for __add__: 'int', 'str'` invece di `unsupported operand type(s) for +`) | parte di DP1 |

## 6. Errori trovati durante lo sviluppo

| # | Trovato da | Errore | Correzione | Prova |
|---|---|---|---|---|
| F1 | build | `SSIZE_MAX` non definito con la newlib; `mp_module_uctypes` senza definizione con EXTRA_FEATURES | `MP_SSIZE_MAX` = `INTPTR_MAX`; `uctypes` spento | build delle due architetture |
| F2 | build | QSTR dei nativi nuovi di casioplot non dichiarate | pacchetto embed rigenerato (README di `third_party/micropython`) | `python_test` |
| F3 | `python_test` (turtle contro CPython) | `Vec2D` come sottoclasse di `tuple`: `tuple.__new__` non esiste in MicroPython | classe semplice con `+ - *`, `abs`, `rotate`, indice e `repr` come CPython | `turtle_ref.inc` |
| F4 | `python_test` | `from casioplot import *` non porta `_text_size` (i nomi con «_» restano fuori, come in CPython) | turtle e matplotl usano `casioplot._text_size` | PY-52, PY-66 |
| F5 | `python_test` | l'heap di 48 KB dei test (niente PSRAM simulata) non bastava per compilare matplotl | i test simulano la PSRAM della Plus (512 KB) | PY-67 |
| F6 | `python_flow_test` | No nelle conferme non faceva niente (S7); il disegno compariva dopo AC (S9) | S7, S9 | PY-05, PY-12, PY-46 |
| F7 | `python_flow_test` | doppioni non riconosciuti senza le maiuscole sulla SD di prova | S8 | PY-03 |
| F8 | `libraries_test` | `Frazione(1, 8) == 0.125` sollevava `TypeError` (confronto con un reale) | confronto per valore con i reali, `False` con i non numeri | `libraries_test`, esempio `Frazioni.py` |
| F9 | `libraries_test` | il manifest di una libreria elencava `__pycache__/*.pyc` lasciato da una prova con CPython | S15 | `libraries_index_test` |
| F10 | `libraries_test` (esempio `Frazioni.py`) | lo script importava se stesso invece della libreria `frazioni` | S11 (QP25) | PY-64/65 in `python_flow_test`, `libraries_test` |
| F11 | `architecture_test` | `python_files.hpp` non dichiarato tra gli header della modalità | registro aggiornato | `architecture_test` |
| F12 | screenshot 146 | lo script del simulatore della v1.17.0 apriva la SHELL con F5 (ora DELETE, come nel manuale) | `tests/sim/base_v117.txt` usa F4 | screenshot 146, 147 |
| F13 | screenshot 255 | «SHELL Initialized» in rosso dopo un errore (la riga vuota dopo il traceback ereditava il colore) | S6 | `python_test` (errori) |
| F14 | `fuzz_python` | un letterale di stringa con UTF-8 non valido: `memcpy` con le aree sovrapposte in `qstr_from_strn`, lettura oltre la fine della stringa in `str_subscr` (MicroPython) | S12 (QP26) | `python_test` (sorgenti UTF-8, 14 controlli), `tests/fixtures/fuzz/fuzz_python_*` |
| F15 | `fuzz_python` (sviluppo) | `compile()` della PicoCalc eseguiva il codice: il ramo «solo compilazione» di `mp_parse_compile_execute` esiste solo con `MICROPY_PY_BUILTINS_COMPILE` | `pcevex.c` compila con `mp_parse` e `mp_compile` | `python_test` (`compile`, `eval`, `exec`) |
| F16 | `fuzz_codestore` | falso allarme del fuzzer: dopo RENAME o MOVE di una cartella i percorsi vecchi dei file restavano tra quelli «salvati» e un NEW successivo nello stesso percorso sembrava un file rovinato | il fuzzer dimentica i percorsi sotto la cartella spostata | `tests/fixtures/fuzz/fuzz_codestore_renamed_folder` |
| F17 | analisi di F16 | un errore di lettura della SD faceva sembrare libero un nome (NEW, progetto, COPY, MOVE, migrazione) e si poteva scrivere sopra un file; MOVE ripiegava su «copia e cancella» anche se la destinazione esisteva; NEW di Python ignorava un elenco non letto | S17, S8 | `code_store_test` (`testNoOverwriteOnReadError`, file system che sbaglia `stat`) |

## 7. Test, fuzzing, simulatore

DA-MISURARE

## 8. Firmware e memoria

DA-MISURARE

## 9. Cancello

DA-MISURARE
