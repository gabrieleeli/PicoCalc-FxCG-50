# Analisi delle fonti — v1.22.0: Python alla parità del capitolo 17

Scritto **prima** del codice della v1.22.0 (fase 0). Obiettivo della versione:
portare la modalità **Python** della Pimoroni Pico Plus 2 W dallo stato
**Base** della v1.17.0 alla **parità con il capitolo 17** del manuale
fx-CG50, con gli **script sulla microSD** (`PICOCALC/CODE/PY`, lo stesso
archivio di Program), l'`import` dei file `.py` della cartella e delle
librerie (`PICOCALC/LIB/PY`) e i moduli della calcolatrice. **Python passa ad
Available** solo se la tabella del §3 è completa e il cancello è verde.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): manuale fx-CG50
solo come descrizione del comportamento (nessun testo, codice o grafica
copiati); **Raspberry Pi Pico 2 W congelato alla v1.16.0** (nessun byte nuovo
nella sua immagine salvo la stringa della versione: Python non vi esiste);
codice nuovo solo sulla **Pimoroni Pico Plus 2 W**; cancello completo; un test
per voce; un solo commit su `main` in fast-forward («PicoCalc FxCG-50 v1.22.0:
Python …»); HARDWARE_TEST da **HW-334**; nessun «TESTED ON HARDWARE» senza
prova fisica. Le scelte tecniche hanno una risposta scritta qui (§9) senza
chiedere conferme, come richiesto.

## 1. Fonti

| # | Fonte | Uso |
|---|---|---|
| 1 | *fx-CG50 Software User's Guide*, capitolo 17 «Python» (pagine 17-1…17-32). Il PDF della 3.60 non è scaricabile dall'ambiente (i siti di Casio rifiutano le richieste automatiche); letta la copia della **versione 3.50** su manualslib, pagine 560–591. Per Python la 3.60 internazionale non aggiunge moduli (§1.2) | comportamento della modalità (§3); riassunto con parole nostre, nessun testo copiato |
| 2 | Notizie sulla 3.60 (forum hpmuseum.org, community.casiocalc.org) | la 3.60 della **Graph 90+E** (Francia) ha i moduli **turtle** e **matplotl** incorporati; la fx-CG50 internazionale no (Casio li distribuisce come file `.py` da copiare). Il piano della v1.17.0 ([ROADMAP](../ROADMAP.md)) li prevede: qui sono incorporati (QP12, QP13) |
| 3 | Documentazione di **MicroPython v1.24.1** (licenza MIT; `docs/library/math.rst`, `random.rst`, `builtins.rst`) e sorgenti in `third_party/micropython` | moduli `math`, `random`, funzioni incorporate; la calcolatrice usa MicroPython **1.9.4** (17-1): §7 elenca le differenze |
| 4 | Documentazione di **CPython 3** per `turtle` (classe `TNavigator`: geometria) e per `matplotlib.pyplot` (forma delle chiamate) | semantica dei sottoinsiemi di turtle e matplotl (§4.5, §4.6); CPython 3.12 sul PC (`turtle.TNavigator` funziona senza schermo) fa da riferimento differenziale della geometria della tartaruga |
| 5 | Codice a `main` = `c055018` (v1.21.0) | punto di partenza (§1.1, §2) |

### 1.1 Punto di partenza verificato

| Controllo | Esito |
|---|---|
| `git fetch origin main` | `main` = `c055018` (v1.21.0); branch `claude/blissful-knuth-x1ei65` allineato con un merge senza riscritture (stesso albero di `main`) |
| Test della v1.21.0 | Plus 73/73 (23 120 controlli), Pico 2 W 54/54, ASan/UBSan/TSan, corpus 84/84 (cancello della v1.21.0) |
| Firmware della v1.21.0 | Plus **3 767 560 B** (89,8 %; budget 3 774 873 B: restano **7 313 B**); Pico 2 W **1 944 228 B** |
| Recupero della flash (§6) | i 15 controller d'interfaccia ancora a `-O2` (Run-Matrix, Graph, 3D Graph, Equation, editor delle matrici, Link, Financial, Picture Plot, Distribution, Dyna, Recursion, Spreadsheet, Conic, Symbols) e `geometry_file.cpp` a `-Os` solo sulla Plus: **3 637 520 B** (86,7 %), restano **137 353 B**; nessun warning; il Pico 2 W non cambia |
| MicroPython ampliato (§6) | livello EXTRA_FEATURES, complessi, `collections`, `random`, `import` dei file: **+19 920 B** (restano 117 433 B); il pacchetto `embed` rigenerato da MicroPython v1.24.1 è identico a quello della v1.17.0 salvo la configurazione e la data |

### 1.2 Il capitolo 17 in breve (versione 3.50)

- **Elenco dei file** (17-1, 17-4, 17-26): i file `.py` della memoria in
  ordine alfabetico con i byte a destra; barra RUN, OPEN, NEW, SHELL,
  DELETE (con conferma), SEARCH (per nome); senza file solo NEW e SHELL.
- **Nome di un file nuovo** (17-2): fino a 8 caratteri A–Z a–z 0–9, senza
  distinzione tra maiuscole e minuscole; F5 A⇔a; l'immissione parte in
  minuscolo. Un nome che comincia con una cifra o che è una parola riservata
  di Python non si esegue.
- **Editor** (17-4, 17-5, 17-24, 17-25): nella barra di stato il nome, il
  numero delle righe e la riga del cursore; pagina 1 FILE (SAVE, SAVE·AS),
  RUN (chiede di salvare), SYMBOL, CHAR, A⇔a; pagina 2 COMMAND (if, if·else,
  if·elif, for, for·range, while: blocchi con il corpo rientrato), OPERAT
  (= != > < % | ^ & ~), JUMP (TOP, BOTTOM, LINE), SEARCH («Not Found»;
  SEARCH di nuovo per l'occorrenza seguente). Rientro automatico di due
  spazi dopo i due punti, lo stesso rientro sulle altre righe; copia e
  incolla con CLIP e PASTE. Fino a 300 righe di 255 caratteri (oltre:
  «Invalid Data Size», il file si esegue lo stesso).
- **CATALOG** (17-9…17-11): categorie All, Built-in, math, random,
  casioplot, Symbol; ricerca scrivendo le prime lettere (fino a 8); INPUT o
  EXE inserisce; blocchi solo dal catalogo (for:range(,), for:range(,,),
  if·and:else, if·or:else, def:return).
- **Moduli** (17-12, 17-13, 17-18…17-23): `import modulo`,
  `from modulo import *`, `from modulo import a, b`; incorporati math,
  random e casioplot; un file `.py` della stessa cartella si importa come
  modulo (17-31, 17-32).
- **casioplot**: `show_screen()`, `clear_screen()`, `set_pixel(x, y[,
  colore])`, `get_pixel(x, y)`, `draw_string(x, y, s[, colore[,
  dimensione]])` con «large», «medium» (predefinita) e «small»; x 0–383,
  y 0–191; colori come lista o tupla (R, G, B) di interi 0–255; fuori dallo
  schermo non si disegna e non c'è errore.
- **SHELL** (17-14…17-17): `>>>`, RUN o EXE eseguono la riga; F2 A⇔a,
  F3 CHAR; riga fino a 255 caratteri, risultato fino a 509, **storia di 200
  righe**; ↑ ↓ evidenziano una riga della storia, EXE la copia nella riga di
  comando, ← → scorrono le righe lunghe; EXIT torna all'elenco (o prima
  all'editor). La SHELL **si inizializza** quando la si lascia per un'altra
  schermata di Python («SHELL Initialized» quando torna) e prima di ogni
  RUN; la storia resta finché si resta nella modalità.
- **Disegno** (17-23): `show_screen()` mostra la schermata del disegno (in
  un ciclo ogni passo, fuori dal ciclo il risultato), che si aggiorna alla
  fine dello script; EXIT, AC o SHIFT+EXIT tornano alla SHELL; si torna alla
  SHELL anche con `input()`, con un errore o con un tasto durante lo
  script; `clear_screen()` e l'inizializzazione della SHELL cancellano.
- **Errori** (17-25): messaggio in rosso nella SHELL; ↑ per evidenziare la
  riga del messaggio, ← → per leggerlo; EXIT torna alla schermata da cui si
  è eseguito lo script.
- **File** (17-27, 17-28): testo ASCII, a capo CR+LF, rientro di due spazi;
  aprendo un file creato fuori le tabulazioni diventano due spazi.

## 2. Cosa c'è oggi (v1.21.0, Base)

| Parte | Stato |
|---|---|
| Interprete | MicroPython v1.24.1 (porta `embed`) in una coroutine con la pila propria, lavoro a passi, AC = KeyboardInterrupt, heap separato (512 KB in PSRAM), `input()` della PicoCalc, livello CORE_FEATURES: niente f-string, testo per byte, niente complessi, niente `random`, niente `import` dei file |
| Moduli | `math`, `sys`, `gc`, `casioplot` minimo: lo schermo del disegno è quello della PicoCalc (320 di larghezza, quindi x 320–383 si perdono), «medium» e «large» uguali, nessun controllo dei colori |
| Elenco | `PICOCALC/PY` (file tipizzati della v1.15.0): F1 RUN, F2 OPEN, F3 NEW, **F4 DEL, F5 SHELL** (ordine diverso dal manuale), niente SEARCH, niente cartelle, niente byte; nomi 1–8 caratteri senza i controlli del manuale |
| Editor | `TextEditor` con F1 RUN, F2 SAVE; la tabulazione inserisce quattro spazi; niente FILE, SYMBOL, CHAR, A⇔a, COMMAND, OPERAT, JUMP, SEARCH, rientro automatico, CATALOG |
| SHELL | `>>>` e `...` per i blocchi, ↑ ↓ richiamano le ultime 20 righe digitate (conservate nel record), le variabili restano finché si resta nella modalità; niente storia di 200 righe con l'evidenziazione, niente «SHELL Initialized» |
| Archivio | dalla v1.20.0 Program migra gli script di `PICOCALC/PY` in `CODE/PY` (anche togliendo gli originali): la modalità Python della v1.20.0 e della v1.21.0 continua a leggere `PICOCALC/PY` (difetto latente, corretto qui con QP3) |
| Record | sezione `0x0114` versione 1: ultimo script, ultime 20 righe della SHELL |

## 3. Tabella di parità del capitolo 17

Legenda: ✔ presente e provato; ◐ parziale; **nuovo** = da fare nella
v1.22.0. Test: **PT** = `python_test` (nucleo: sessione, moduli, import,
disegno; suite nuova), **PF** = `python_flow_test` (dai tasti del firmware
simulato; suite nuova), **CS** = `code_store_test`, **BM** =
`base_modes_test`, **LB** = `libraries_test`; ogni voce ha un caso con l'id
nel nome.

### 3.1 Elenco dei file (17-1, 17-4, 17-26)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-01 | Elenco dei `.py` di `CODE/PY` (e delle sottocartelle) in ordine alfabetico, cartelle prima, **byte a destra** | **nuovo** (oggi `PICOCALC/PY`) | PF PY-01 |
| PY-02 | F1 RUN, F2 OPEN; EXE = OPEN (QP4); una cartella si apre con EXE, EXIT risale | ◐ | PF PY-02 |
| PY-03 | F3 NEW: nome di 1–8 caratteri A–Z a–z 0–9, F5 A⇔a, immissione in minuscolo; rifiutati i nomi che cominciano con una cifra, le parole riservate e i doppioni (senza distinzione di maiuscole) | ◐ | PF PY-03, CS |
| PY-04 | F4 SHELL | ◐ (era F5) | PF PY-04 |
| PY-05 | F5 DELETE con conferma Sì/No | ◐ (era F4) | PF PY-05 |
| PY-06 | F6 SEARCH per nome (le prime lettere) | **nuovo** | PF PY-06 |
| PY-07 | Senza file: solo NEW e SHELL nella barra | **nuovo** | PF PY-07 |
| PY-08 | Senza microSD: «Inserire la scheda SD»; SD piena o protetta: i messaggi di Program | **nuovo** | PF PY-08 |
| PY-09 | Migrazione degli script di `PICOCALC/PY` (flash e SD) proposta una volta | **nuovo** (QP3) | PF PY-09, CS |

### 3.2 Editor (17-4…17-8, 17-24, 17-25, 17-28)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-10 | Barra di stato: nome, righe totali, riga del cursore; evidenziazione della sintassi di Python | ◐ | PF PY-10 |
| PY-11 | F1 FILE › SAVE, SAVE·AS (stesse regole dei nomi di PY-03) | **nuovo** | PF PY-11 |
| PY-12 | F2 RUN: con modifiche chiede «Salvare ed eseguire?» (Sì salva ed esegue, No resta nell'editor); la SHELL si inizializza ed esegue lo script | ◐ | PF PY-12 |
| PY-13 | F3 SYMBOL: i simboli di Python in una griglia | **nuovo** | PF PY-13 |
| PY-14 | F4 CHAR: la griglia dei caratteri (anche accentati, inseriti in UTF-8, QP16) | **nuovo** | PF PY-14 |
| PY-15 | F5 A⇔a: le lettere si scrivono maiuscole e minuscole invertite | **nuovo** | PF PY-15 |
| PY-16 | Pagina 2 F1 COMMAND: if, if·else, if·elif, for, for·range, while con il corpo rientrato e il cursore nel punto da completare | **nuovo** | PF PY-16 |
| PY-17 | F2 OPERAT: = != > < % \| ^ & ~ (e ==, <=, >=, //, **, QP17) | **nuovo** | PF PY-17 |
| PY-18 | F3 JUMP › TOP, BOTTOM, LINE | **nuovo** | PF PY-18 |
| PY-19 | F4 SEARCH: testo, «Not Found», SEARCH di nuovo per la seguente | **nuovo** | PF PY-19 |
| PY-20 | Rientro automatico: dopo «:» EXE rientra di due spazi in più, altrimenti lo stesso rientro; SHIFT+EXE a capo senza rientro (QP18) | **nuovo** | PF PY-20 |
| PY-21 | CLIP (copia e taglia) e PASTE | ◐ (`TextEditor`) | PF PY-21 |
| PY-22 | Aprendo un file: tabulazioni → due spazi, CR+LF → LF; salvando: CR+LF (formato della calcolatrice) | **nuovo** | PF PY-22, PT |
| PY-23 | File oltre i limiti dell'editor (QP5: 256 KB) «Invalid Data Size»; si eseguono lo stesso | **nuovo** | PF PY-23 |

### 3.3 Catalogo e tasti (17-6, 17-9…17-11)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-30 | CATALOG (SHIFT+4, anche OPTN): categorie All, Built-in, math, random, casioplot, turtle, matplotl, Symbol con F6 CAT | **nuovo** | PF PY-30 |
| PY-31 | Ricerca scrivendo le prime lettere (fino a 8); F1 INPUT o EXE inserisce; i blocchi del catalogo (for:range(,), for:range(,,), if·and:else, if·or:else, def:return) | **nuovo** | PF PY-31 |
| PY-32 | I tasti delle funzioni della Casio (SIN, LOG, √…) non ci sono sulla PicoCalc: si scrive il nome o si usa il catalogo (QP19) | — | — |

### 3.4 SHELL (17-14…17-17)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-40 | `>>>`, F1 RUN o EXE eseguono; F2 A⇔a, F3 CHAR | ◐ | PF PY-40 |
| PY-41 | Riga di comando fino a 255 caratteri; righe del risultato fino a 509 (oltre vanno a capo); **storia di 200 righe** | ◐ | PF PY-41, PT |
| PY-42 | ↑ ↓ evidenziano una riga della storia, EXE la copia nella riga di comando, ← → scorrono le righe lunghe | **nuovo** | PF PY-42 |
| PY-43 | EXIT: all'elenco, o prima all'editor se la SHELL è partita da lì | ◐ | PF PY-43 |
| PY-44 | Inizializzazione: lasciando la SHELL per un'altra schermata e prima di RUN; «SHELL Initialized» quando la SHELL torna (non la prima volta); la storia resta nella modalità e si perde uscendo | **nuovo** | PF PY-44, PT |
| PY-45 | `input()`: il messaggio nella riga del risultato, la risposta dalla riga di comando | ✔ | PT, PF |
| PY-46 | AC ferma lo script: `KeyboardInterrupt` | ✔ | PT, PF |
| PY-47 | Blocchi su più righe nella SHELL con «...» (in più del manuale, QP7) | ✔ | PT |

### 3.5 casioplot e schermata del disegno (17-18…17-23)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-50 | Area del disegno **384 × 192** (x 0–383, y 0–191) mostrata intera sullo schermo della PicoCalc (QP8) | **nuovo** | PT PY-50, PF |
| PY-51 | `set_pixel(x, y[, colore])` (nero predefinito; fuori: niente), `get_pixel(x, y)` → (R, G, B) o `None` fuori | ◐ | PT PY-51 |
| PY-52 | `draw_string(x, y, s[, colore[, dimensione]])`: «small», «medium» (predefinita), «large» tre dimensioni diverse; x o y fuori: niente | ◐ | PT PY-52 |
| PY-53 | Colori: lista o tupla di tre interi 0–255; altrimenti `TypeError`/`ValueError` (QP8) | **nuovo** | PT PY-53 |
| PY-54 | `show_screen()` mostra il disegno (ogni chiamata nei cicli), alla fine dello script si mostra il disegno se c'è; `clear_screen()` | ✔ / ◐ | PF PY-54 |
| PY-55 | EXIT, AC, SHIFT+EXIT tornano alla SHELL; con `input()`, con un errore o con un tasto durante lo script si passa alla SHELL | ◐ | PF PY-55 |
| PY-56 | L'inizializzazione della SHELL e `clear_screen()` cancellano il disegno | **nuovo** | PF PY-56 |

### 3.6 Moduli e import (17-12, 17-13, 17-30…17-32)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-60 | Funzioni incorporate (§4.1) | ◐ | PT PY-60 |
| PY-61 | `math` completo (§4.2) | ◐ | PT PY-61 |
| PY-62 | `random` (§4.3) con il seme dall'orologio e `seed(n)` ripetibile | **nuovo** | PT PY-62 |
| PY-63 | `import m`, `from m import *` (senza i nomi con «_»), `from m import a, b`; errore chiaro senza l'import (`NameError`) | ◐ | PT PY-63 |
| PY-64 | `import` di un file `.py` della **stessa cartella** dello script (dalla SHELL: la cartella dell'elenco o del file aperto) | **nuovo** | PT PY-64, PF |
| PY-65 | `import` dalle librerie installate in `PICOCALC/LIB/PY` (QP11) | **nuovo** | PT PY-65, LB |
| PY-66 | **turtle** (§4.5) | **nuovo** | PT PY-66 (contro `turtle.TNavigator` di CPython), PF |
| PY-67 | **matplotl** (§4.6) | **nuovo** | PT PY-67, PF |
| PY-68 | Numeri complessi (`1j`, il tasto *i* della calcolatrice nella tabella di 17-6) | **nuovo** | PT PY-68 |

### 3.7 Errori e debug (17-25)

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-70 | Errore: il traceback nella SHELL **in rosso**, con file e riga | ◐ (senza colore) | PF PY-70 |
| PY-71 | ↑ evidenzia la riga del messaggio, ← → lo scorrono, EXIT torna alla schermata di partenza; se lo script è aperto nell'editor il cursore va sulla riga dell'errore (in più del manuale, QP20) | **nuovo** | PF PY-71 |

### 3.8 Record, Pico 2 W, stato

| Id | Voce | Stato | Test |
|---|---|---|---|
| PY-80 | Sezione `0x0114` **versione 2**: cartella, ultimo script, migrazione già proposta; la versione 1 si legge (la storia si scarta: il manuale la cancella uscendo) | **nuovo** | BM PY-80, `fuzz_modes` |
| PY-81 | Pico 2 W: niente Python, immagine identica salvo la versione | ✔ | `architecture_test` |
| PY-82 | Python **Available** nel registro | **nuovo** | `architecture_test` |

## 4. Moduli e funzioni

### 4.1 Funzioni incorporate (categoria Built-in)

Quelle di MicroPython v1.24.1 al livello EXTRA_FEATURES: `abs all any bin
bool callable chr complex dict dir divmod enumerate eval exec filter float
format frozenset getattr globals hasattr hash hex id input int isinstance
issubclass iter len list locals map max min next object oct ord pow print
property range repr reversed round set setattr slice sorted str sum super
tuple type zip`, le eccezioni standard, le parole chiave e i blocchi del
§3.3. Niente `open()` (nessun file dagli script, come sulla calcolatrice).
Testo **unicode** (`len("à") == 1`), f-string, `str.format`.

### 4.2 math

`e pi tau inf nan`, `sqrt pow exp expm1 log (con la base) log2 log10 log1p
cos sin tan acos asin atan atan2 cosh sinh tanh acosh asinh atanh ceil floor
trunc fabs fmod frexp ldexp modf copysign isfinite isinf isnan isclose
degrees radians erf erfc gamma lgamma factorial`.

### 4.3 random

`random() uniform(a, b) randint(a, b) randrange(stop) randrange(start,
stop[, step]) choice(seq) getrandbits(n) seed([n])` (il generatore di
MicroPython: sequenze diverse da CPython e dalla calcolatrice, DP4).

### 4.4 casioplot

Come §1.2, con le scelte di QP8: tela virtuale 384 × 192 a 16 bit (i colori
che lo schermo non ha si arrotondano come sulla calcolatrice), mostrata
ridotta di 5/6 (320 × 160) senza perdere le linee sottili.

### 4.5 turtle (sottoinsieme di quello di CPython)

Origine al centro della tela, x verso destra, y verso l'alto, un'unità = un
punto, angoli in gradi, direzione 0 = est, `left` antiorario:
`forward fd backward bk back right rt left lt goto setpos setposition setx
sety setheading seth home circle(raggio[, ampiezza[, passi]]) dot([dim[,
colore]]) position pos xcor ycor heading distance towards penup pu up
pendown pd down isdown pensize width pencolor color colormode speed
showturtle st hideturtle ht isvisible clear reset write(testo[, move[,
align]]) shape done`. Colori per nome (black, white, red, green, blue,
yellow, cyan, magenta, orange, purple, brown, grey/gray, pink), `#rrggbb`
o tuple con `colormode` 1.0 o 255. La tartaruga si disegna sopra la tela
(non entra in `get_pixel`); con `speed` diverso da 0 lo schermo si aggiorna
dopo ogni movimento, con `speed(0)` alla fine.

### 4.6 matplotl (sottoinsieme di matplotlib.pyplot)

`plot([x,] y[, fmt][, color=])`, `scatter(x, y[, color=])`, `bar(x,
altezza[, width])`, `hist(dati[, bins])`, `boxplot(dati)`, `text(x, y, s)`,
`arrow(x, y, dx, dy)`, `axis([xmin, xmax, ymin, ymax])`, `axis("off")`,
`axis("on")`, `axis("auto")`, `grid([on])`, `title(s)`, `xlabel(s)`,
`ylabel(s)`, `clf()`, `show()`. Formati con le lettere dei colori (b g r c
m y k w) e dei segni (`-` linea, `o` cerchio, `.` punto, `+`, `x`, `*`,
`s`). Assi automatici con un margine del 5 % e le tacche «belle» (1, 2,
5 × 10ⁿ), etichette nella dimensione «small».

## 5. Progetto

| Parte | Scelta |
|---|---|
| Archivio | `code::Store` della v1.20.0 per `CODE/PY` (elenco con i byte, lettura, scrittura atomica, cancellazione, cartelle, messaggi della SD); regole dei nomi di Python in `code_store` (`pythonName`) |
| Controller | `src/apps/python_app.cpp` riscritto: schermate Elenco, Nome, Editor, Catalogo, Griglia (SYMBOL, CHAR, OPERAT), Sottomenu (FILE, JUMP, COMMAND), Ricerca, SHELL, Disegno; a `-Os` (un tasto alla volta) |
| Sessione | `py::Session` con un **fornitore di file** (`py::Files`): `sys.path` = cartella dello script, cartelle delle librerie di `LIB/PY`, `/builtin` (turtle e matplotl, sorgenti Python nella flash); `mp_import_stat` e `mp_lexer_new_from_file` nella colla C chiamano il fornitore; nome del file negli errori; riga dell'errore letta dal traceback |
| casioplot | tela virtuale 384 × 192 nel controller (PSRAM), tre dimensioni del testo (Spleen 6×12, Unifont 8×16, Unifont ingrandito 1,5 volte); un livello sopra la tela per la tartaruga (`casioplot._turtle`, privato) |
| turtle, matplotl | scritti in **Python** (`src/python_modules/*.py`, nella flash come testo, compilati all'`import` nell'heap di MicroPython): meno flash del C e provabili contro CPython |
| Record | `0x0114` v2 (QP23) |

## 6. Budget della flash

| Voce | Byte |
|---|---:|
| v1.21.0 | 3 767 560 |
| Controller d'interfaccia a `-Os` sulla Plus (§1.1) | −130 040 |
| MicroPython EXTRA_FEATURES, complessi, collections, random, import (misurato) | +19 920 |
| Controller di Python riscritto (stima, `-Os`) | +25 000 |
| turtle e matplotl in Python (testo) | +18 000 |
| Fornitore dei file, tela 384 × 192, catalogo (stima) | +12 000 |
| **Stima della v1.22.0** | **≈ 3 712 000** (88,5 %; budget 3 774 873) |

## 7. Differenze inevitabili (previste)

| # | Differenza | Motivo |
|---|---|---|
| DP1 | MicroPython **1.24.1** invece di 1.9.4: in più f-string, testo unicode, metodi speciali, `collections`; qualche messaggio d'errore ha un altro testo | la versione della porta della v1.17.0; gli script della calcolatrice girano |
| DP2 | Nessun limite di 300 righe × 255 caratteri nell'editor: il limite è 256 KB (QP5) | la microSD e l'editor della v1.20.0 non hanno il limite della memoria della calcolatrice |
| DP3 | Il disegno 384 × 192 si vede ridotto (320 × 160) sullo schermo da 320 punti di larghezza | lo schermo della PicoCalc è più stretto; `get_pixel` dà i valori esatti della tela |
| DP4 | `random` con il generatore di MicroPython: sequenze diverse dalla calcolatrice e da CPython anche con lo stesso seme | gli algoritmi non sono documentati dal manuale |
| DP5 | turtle e matplotl seguono le regole di CPython e matplotlib (coordinate, direzioni, assi automatici); il disegno non è identico a quello dei file di Casio | i file di Casio non sono documentati punto per punto |
| DP6 | Nomi lunghi dei file creati sul PC: si vedono interi (la calcolatrice li accorcia solo nella schermata della memoria) | il file system FAT della SD |
| DP7 | Il messaggio di `input()` non si tronca a 16 caratteri | lo schermo ha più spazio |

## 8. Prove differenziali previste

- **Geometria della tartaruga** contro `turtle.TNavigator` di CPython 3
  (posizione e direzione dopo sequenze di comandi, anche casuali):
  `tools/python_ref.py` scrive `tests/python_ref/turtle_ref.inc`.
- **Corpus** `tests/python_corpus/*.py` con l'uscita di CPython 3 dove
  MicroPython e CPython coincidono (aritmetica intera grande, stringhe,
  liste, dizionari in ordine d'inserimento, classi, generatori, eccezioni
  catturate, f-string, `math`), confrontato byte per byte da `python_test`.

## 9. Domande aperte e risposte scelte

| # | Domanda | Risposta |
|---|---|---|
| QP1 | Quale versione del manuale? | La 3.50 letta (la 3.60 internazionale ha lo stesso capitolo per Python); i moduli turtle e matplotl della 3.60 della Graph 90+E sono inclusi perché il piano della v1.17.0 li prevede |
| QP2 | MicroPython 1.24.1 o un'altra versione? | 1.24.1 (già nel firmware), livello EXTRA_FEATURES con complessi, `collections`, `random`, `import` dei file; senza `time`, `io`, `os`, `struct`, `uctypes`, `help` (non nel manuale) |
| QP3 | Dove stanno gli script? | `PICOCALC/CODE/PY` sulla microSD con le sottocartelle, come i programmi; alla prima apertura, se in `PICOCALC/PY` (flash o SD) ci sono script non migrati, si propone la migrazione (una volta, Sì/No) |
| QP4 | EXE nell'elenco? | OPEN (l'editor), RUN con F1 |
| QP5 | Limiti dell'editor? | 256 KB per file (l'editor intero di Program); oltre «Invalid Data Size», RUN funziona se il file sta nell'heap |
| QP6 | Formato dei file? | ASCII o UTF-8; salvando CR+LF come la calcolatrice; aprendo tabulazioni → due spazi e CR+LF → LF |
| QP7 | Blocchi nella SHELL? | si accettano con «...» come in MicroPython (la calcolatrice inserisce solo la prima riga) |
| QP8 | casioplot sullo schermo di 320 punti? | tela virtuale 384 × 192 esatta per `set_pixel`/`get_pixel`, mostrata ridotta di 5/6 con la priorità all'inchiostro (un punto non bianco vince sui bianchi); colori non validi: `TypeError` (non una sequenza di tre) o `ValueError` (fuori da 0–255); `get_pixel` fuori: `None` |
| QP9 | Quando si vede il disegno? | `show_screen()` lo mostra subito; alla fine di uno script che ha disegnato; EXIT, AC, SHIFT+EXIT tornano alla SHELL; un tasto durante lo script, `input()` o un errore tornano alla SHELL |
| QP10 | Tasto per fermare? | AC (come la fx-CG50: AC/ON) |
| QP11 | Dove cerca `import`? | 1) la cartella dello script (dalla SHELL: quella dell'elenco o del file aperto), 2) le librerie installate in `LIB/PY/<nome>` in ordine alfabetico, 3) i moduli incorporati scritti in Python (turtle, matplotl); math, random, casioplot, sys, gc, collections sono nel firmware |
| QP12 | turtle: quale semantica? | quella di CPython (§4.5); la tartaruga come freccia sopra la tela |
| QP13 | matplotl: quale semantica? | quella di matplotlib.pyplot per le chiamate del §4.6; `show()` mostra il grafico |
| QP14 | Catalogo? | le categorie del manuale più turtle e matplotl; ricerca per prefisso |
| QP15 | SYMBOL? | griglia dei simboli ASCII di Python: `( ) [ ] { } : ; , . # ' " \ _ @ $ ? !` e gli operatori |
| QP16 | CHAR e caratteri non ASCII? | la griglia di Program (52 simboli, anche lettere accentate) inserita in UTF-8: va nelle stringhe e nei commenti; casioplot disegna i caratteri dei font della PicoCalc |
| QP17 | OPERAT? | quelli del manuale più `==`, `<=`, `>=`, `//`, `**`, `+=` |
| QP18 | A capo senza rientro? | SHIFT+EXE |
| QP19 | Tasti SIN, LOG…? | la PicoCalc non li ha: si scrive il nome (`sin(`) o si usa il catalogo |
| QP20 | Debug? | come il manuale; in più, se lo script dell'errore è aperto nell'editor, EXIT porta il cursore sulla riga dell'errore |
| QP21 | NEW: un modello? | no: un file vuoto come la calcolatrice |
| QP22 | Librerie Python? | due nell'indice (`libraries/py`): `frazioni` (classe `Frazione`) e `statistica` (media, mediana, varianza, regressione lineare); si installano da Program › LIB |
| QP23 | Record? | `0x0114` v2: versione, cartella (≤ 255), ultimo script (≤ 255), migrazione proposta (u8); la v1 si legge (nome nella cartella principale, storia scartata); la v1.21.0 isola la v2 («Data ERROR» di Python) |
| QP24 | Disegno di turtle e matplotl lento in Python puro? | le linee con un nativo privato di casioplot (`_line`, Bresenham in C): i moduli restano in Python |

## 10. Piano dei test, del fuzzing e del simulatore

| Suite | Contenuto |
|---|---|
| `python_test` (nuova, solo Plus) | PY-22, PY-41, PY-44…PY-47, PY-50…PY-53, PY-60…PY-68 sulla sessione con un fornitore di file in memoria; turtle contro la tabella di CPython; corpus contro CPython |
| `python_flow_test` (nuova, solo Plus) | una voce un caso dai tasti: PY-01…PY-23, PY-30, PY-31, PY-40…PY-44, PY-54…PY-56, PY-70, PY-71 |
| `base_modes_test`, `base_flow_test`, `apps_init_test` | sezione `0x0114` v2 (PY-80), il nuovo elenco e la SHELL |
| `code_store_test` | nomi di Python, migrazione di `PICOCALC/PY` |
| `libraries_test` | le due librerie Python installate e importate |
| `architecture_test` | Python Available, Pico 2 W congelato |
| `fuzz_python` | script con `import` (cartella, librerie, turtle, matplotl), casioplot, random, complessi |
| `fuzz_ui`, `fuzz_modes`, `fuzz_codestore` | toccati: tasti nella modalità Python, sezione v2, nomi |
| Simulatore | `tests/sim/python_v122.txt`: elenco, NEW, editor con COMMAND, catalogo, SHELL con la storia, errore in rosso, casioplot, turtle, matplotl (schermate dalla 245) |

## 11. Prove su hardware previste (HW-334…)

Aggiornamento dalla v1.21.0 (sezione `0x0114` v1 → v2, migrazione di
`PICOCALC/PY`), tempi dell'`import` di turtle e matplotl e del disegno sul
Cortex-M33, lettura della tela ridotta sul pannello, AC durante un disegno
lungo, script grandi (200 KB), librerie Python via Wi-Fi, ritorno alla
v1.21.0 (sezione isolata), Pico 2 W invariato.
