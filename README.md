# PicoCalc FX-CG50 AI — firmware indipendente per PicoCalc + Pimoroni Pico Plus 2 W

Firmware indipendente in C++20 per la ClockworkPi **PicoCalc**, ispirato
alle funzioni e all'interfaccia della calcolatrice grafica Casio fx-CG50, con
chat AI (Claude e ChatGPT) tramite Wi-Fi. Scheda principale: **Pimoroni Pico
Plus 2 W** (RP2350B, 8 MB di PSRAM, 16 MB di flash); profilo alternativo:
**Raspberry Pi Pico 2 W** (RP2350A, 4 MB di flash, senza PSRAM).
Le modalità sono scritte da zero; il **CAS usa il motore Giac** modificato e Python
usa MicroPython ([Licenze](#licenze)).

> **Non è un emulatore.** Non contiene firmware, ROM, codice o grafica Casio:
> ogni modalità è reimplementata in modo indipendente. La documentazione Casio è
> usata solo come riferimento di comportamento.

![Menu principale](docs/screenshots/01_main_menu.png) ![Run-Matrix](docs/screenshots/12_run_matrix_exact.png) ![Matrici](docs/screenshots/46_run_matrix_matrices.png) ![Comandi grafici](docs/screenshots/61_graph_commands.png) ![CATALOG](docs/screenshots/79_catalog.png) ![Base-N](docs/screenshots/60_base_n.png) ![Equation](docs/screenshots/70_equation_poly_complex.png) ![Graph](docs/screenshots/22_graph_multi.png) ![3D Graph](docs/screenshots/90_graph3d_sphere.png) ![3D Graph: INTSECT](docs/screenshots/93_graph3d_intsect.png) ![3D Graph: CROSS](docs/screenshots/97_graph3d_cross.png) ![eActivity](docs/screenshots/112_eact_calc_lines.png) ![eActivity: striscia](docs/screenshots/118_eact_doc_strip.png) ![Modalità Base](docs/screenshots/128_main_menu_base.png) ![Spreadsheet](docs/screenshots/129_spreadsheet_formulas.png) ![Python](docs/screenshots/146_python_shell.png) ![Python: turtle](docs/screenshots/253_python_turtle.png) ![Python: matplotl](docs/screenshots/254_python_matplotl.png) ![Geometry: costruzioni](docs/screenshots/185_geometry_construct_result.png) ![Geometry: omotetia](docs/screenshots/196_geometry_dilation_2.png) ![Conversion](docs/screenshots/256_conversion_menu.png) ![Conversion: fotone](docs/screenshots/261_conversion_photon.png) ![CONST](docs/screenshots/265_const_groups.png) ![Symbols: costanti](docs/screenshots/269_symbols_atomic_scroll.png) ![Graph: G+G](docs/screenshots/274_graph_gg_list.png) ![Graph to Table](docs/screenshots/277_graph_gtot_table.png) ![Table: T+G](docs/screenshots/282_table_tg.png) ![Recursion: tabella con Σ](docs/screenshots/302_recursion_table_sigma.png) ![Recursion: fase](docs/screenshots/305_recursion_phase.png) ![Recursion: ragnatela](docs/screenshots/307_recursion_web_verdict.png) ![Recursion: T+G](docs/screenshots/308_recursion_dual_screen.png) ![Conic Graphs: POL](docs/screenshots/355_conic_pol.png) ![Conic Graphs: MODIFY](docs/screenshots/362_conic_modify.png) ![Conic Graphs: FOCUS](docs/screenshots/365_conic_focus.png) ![Financial: Bond](docs/screenshots/396_financial_bond_prc.png) ![Financial: Depreciation](docs/screenshots/395_financial_depr_graph.png) ![Flash ≤ v1.22.1: avviso](docs/screenshots/296_storage_old_flash_notice.png) ![eActivity: FLASHOLD](docs/screenshots/293_storage_eact_flashold_doc.png)

## Stato (v1.36.0)

Sulla **Pimoroni Pico Plus 2 W** ci sono 20 delle 21 modalità della fx-CG50, tutte alla parità con la
guida 3.60 salvo le differenze inevitabili, scritte in un posto solo (manca E-CON4, che vuole un
accessorio); in più ci sono CAS, Conversion, AI Chat e Symbols. Il **Raspberry Pi Pico 2 W** è congelato
alle funzioni della v1.16.0 e riceve solo le correzioni di errori.

La **v1.36.0** è una revisione completa: nessuna modalità nuova, errori trovati confrontando ogni
modalità con riferimenti esterni e voci completate con la guida 3.60.

- parità modalità per modalità e differenze: [docs/reports/RECAP_v1.36.0.md](docs/reports/RECAP_v1.36.0.md)
- errori trovati e corretti: [docs/reports/REVISIONE_v1.36.0.md](docs/reports/REVISIONE_v1.36.0.md)

> **Nessuna prova su hardware.** Il firmware è compilato e verificato sul PC; sulla PicoCalc non è mai
> stato provato. Le prime prove da fare, scritte per chi non programma:
> [docs/COLLAUDO_ESSENZIALE.md](docs/COLLAUDO_ESSENZIALE.md).

Numeri di test e dimensioni: [docs/BUILD_STATUS.md](docs/BUILD_STATUS.md) · stato per funzione:
[docs/FEATURE_MATRIX.md](docs/FEATURE_MATRIX.md) · ripresa del lavoro: [CONTINUE.md](CONTINUE.md).

### Versioni

| Versione | Che cosa ha portato |
|---|---|
| [1.36.0](docs/releases/v1.36.0.md) | revisione completa: errori corretti in tutte le modalità, voci mancanti della guida 3.60, quattro tipi di Examination |
| [1.35.0](docs/releases/v1.35.0.md) | CAS completo: equazioni differenziali, algebra lineare, più variabili, serie, trasformate |
| [1.34.0](docs/releases/v1.34.0.md) | CAS: studio di funzione, passaggi, collegamenti con le altre modalità |
| [1.33.0](docs/releases/v1.33.0.md) | CAS: calcolo simbolico con Giac modificato |
| [1.32.0](docs/releases/v1.32.0.md) | Distribution (capitolo 18); motore delle distribuzioni corretto sulle due schede |
| [1.31.0](docs/releases/v1.31.0.md) | Memory, System e Link (capitoli 11–13): due PicoCalc con un cavo, disco USB, Examination |
| [1.30.0](docs/releases/v1.30.0.md) | Picture Plot (capitolo 15) |
| [1.29.0](docs/releases/v1.29.0.md) | Spreadsheet (capitolo 9) |
| [1.28.0](docs/releases/v1.28.0.md) | Financial (capitolo 7) |
| [1.27.0](docs/releases/v1.27.0.md) | Conic Graphs (5-48, 5-59…5-61) |
| [1.26.0](docs/releases/v1.26.0.md) | Dyna Graph (5-42…5-44) |
| [1.25.0](docs/releases/v1.25.0.md) | geometria analitica in Geometry |
| [1.24.0](docs/releases/v1.24.0.md) | Recursion (5-45…5-49); migrazioni della flash interna tolte |
| [1.23.0](docs/releases/v1.23.0.md) | file dell'utente tutti sulla microSD (**passaggio obbligato** da una versione ≤ 1.22.1) |
| [1.22.1](docs/releases/v1.22.1.md) | Graph e Table (capitolo 5), convertitore completo, catalogo delle costanti |
| [1.22.0](docs/releases/v1.22.0.md) | Python (capitolo 17) |
| [1.21.0](docs/releases/v1.21.0.md) | Java in Program (capitolo 8 completo) |
| [1.20.0](docs/releases/v1.20.0.md) | Program sulla microSD: C, C++, C#, librerie |
| [1.19.0](docs/releases/v1.19.0.md) | Geometry (capitolo 14) |
| [1.18.0](docs/releases/v1.18.0.md) | Statistics (capitolo 6) |
| [1.17.0](docs/releases/v1.17.0.md) | prima forma di tutte le modalità |
| [1.16.0](docs/releases/v1.16.0.md) | eActivity (capitolo 10); da qui il Raspberry Pi Pico 2 W è congelato |
| [1.15.0](docs/releases/v1.15.0.md) | fondamenta comuni: file, record a sezioni, lavori a passi |
| [1.14.0](docs/releases/v1.14.0.md) | 3D Graph (capitolo 16) |
| [1.13.1](docs/releases/v1.13.1.md) | prima revisione completa: 18 errori |
| [1.13.0](docs/releases/v1.13.0.md) | Run-Matrix (capitoli 1–3) |
| [1.12.0](docs/releases/v1.12.0.md) | Equation (capitolo 4) |
| [1.11.0](docs/releases/v1.11.0.md) | List 1–26, CSV, Base-N, comandi grafici |
| [1.10.0](docs/releases/v1.10.0.md) | matrici, vettori e liste |

La cronologia voce per voce è nel [CHANGELOG](docs/CHANGELOG.md).

### Cosa cambia con il Pimoroni Pico Plus 2 W

| | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| Memoria per i dati pesanti | PSRAM 8 MB (pool TLSF separato; la SRAM resta per stack, framebuffer e codice critico) | heap SRAM ≈ 190 KB |
| Liste statistiche (List 1–26) / cronologia Run-Matrix | 999 elementi per lista (come la fx-CG50), 20 000 in tutte le liste / 200 righe | 255 per lista, 1 530 in tutto / 40 |
| Matrici e vettori (Mat/Vct A–Z, Ans) | lato fino a 999, 10 000 elementi per matrice, 20 000 in tutto | lato fino a 40, 400 elementi per matrice, 1 200 in tutto |
| Punti delle curve GRAPH | 400 000 per schermata (40 000 per grafico), layer statici in cache durante TRACE | 24 000 (6000 per grafico) |
| Immagini PICT, poligoni pieni | 1 MB, 4096 vertici | 96 KB, 256 vertici |
| 3D Graph | 50 punti per lato (come la fx-CG50), z-buffer, immagine della scena per TRACE | 25 punti per lato, algoritmo del pittore |
| Flash | firmware fino a 0xEFC000 (≈ 15 MB, budget 90 %, **nessun soffitto** dalla v1.24.0), file dell'utente **tutti sulla microSD** (v1.23.0), workspace 2 × 512 KB; i file della flash interna delle versioni ≤ v1.22.1 si copiano sulla microSD solo con la v1.23.0 | firmware 2 MB, LittleFS ≈ 1,9 MB, workspace 2 × 64 KB |

Se la PSRAM non supera il self-test all'avvio il firmware parte comunque, con i
limiti RAM del Pico 2 W, e lo segnala. Un UF2 della Plus copiato su un Pico 2 W
viene riconosciuto (capacità reale della flash) e non scrive oltre il chip.

## Modalità disponibili

| Tasto | Modalità | Contenuto |
|---|---|---|
| 1 | **Run-Matrix** | input **Math** (2D: frazioni, frazioni miste, radici, potenze, ∫, d/dx, Σ, Π, \|x\|, logₐb, periodo, matrici; **SHIFT+INS** per l'argomento di un modello) o **Line** (**INS** sovrascrittura, frazioni **⌟**, risultati scorrevoli); **risultati esatti** (frazioni, √, π) con S⇔D che non altera il valore, Frac Result d/c ↔ ab/c, sviluppo periodico, **▶Simp** e Simplify; **matrici, vettori e liste** (`[[1,2][3,4]]`, `{1,2}`, Mat/Vct/**List 1–26**, Det, Trn, inversa, Ref/Rref, DotP, CrossP, Sum, Mean, Seq…) con l'**editor MAT/VCT** (SHIFT 3: celle esatte e complesse, CSV) e le schermate **MatAns/ListAns**; cronologia modificabile sul posto con ricalcolo; Ans/PreAns e A–Z che conservano la forma esatta, `→A~F`; relazioni e logica, Int÷/Rmdr; VARS (A–Z, V-WIN, TABLE); **simboli ingegneristici** e display Eng; **Base-N intera** (Dec/Hex/Bin/Oct, And/Or/Xor/Xnor/Not/Neg), DMS, complessi, Pol/Rec; **comandi grafici** (Plot, F-Line, Circle, Text, Graph Y=…) disegnati da GRAPH; **CLIP** (SHIFT 8/9), copia/incolla, undo/redo; **parentesi colorate**; **cursore sulla causa degli errori** — vedi [docs/RUN_MATRIX.md](docs/RUN_MATRIX.md) |
| 3 | **eActivity** | documenti `.pceact` (cartelle, NEW, SEARCH, MEMO); righe di **testo** con espressioni Math, colori, marcatori e memo; righe di **calcolo** come Run-Matrix con ricalcolo fino alla riga di stop (AC = Break); immagini PICT/CAPT; **strisce** di Run-Matrix, Graph, Table, Statistics, Equation, 3D Graph e Notes con dati propri e barra azzurra; memorie Mat/Vct/List per documento; 24 KB per documento sul Pico 2 W, 256 KB sulla Plus — [docs/EACTIVITY.md](docs/EACTIVITY.md) |
| 2 | **Statistics** | **v1.18.0, Pimoroni Pico Plus 2 W: parità con il capitolo 6** — editor a tre pagine (SRT-A/D su più liste, DEL, DEL-ALL, INS, ADD, JUMP, colori, formule nella testa, List File, CSV), StatGraph1–3 con 20 tipi, CALC con 12 regressioni e residui, TEST, INTR, DIST con le 24 funzioni, SET UP, VARS › STAT — [docs/STATISTICS.md](docs/STATISTICS.md). Raspberry Pi Pico 2 W (v1.16.0): **List 1–26** con i sottonomi (riga SUB) e i file **CSV** (OPTN), fino a 999 elementi per lista sulla Pico Plus 2 W (255 sul Pico 2 W), SET XList/YList, 1-Var/2-Var, 9 regressioni (ax+b, Med-Med, X², X³, X⁴, Log, Exp, ab^x, Power) con grafico e copia in GRAPH, scatter/xyLine/istogramma/box plot, distribuzioni (normale, binomiale, Poisson, t, χ², F), test Z/t e intervalli |
| 5 | **Graph** | Y1–Y20: Y=, r=, parametriche, X=, 8 tipi di disequazioni (Union/Intsect), intervalli, sovrapposizioni [A=…], grafici da lista, funzioni composte; TRACE, ZOOM (13 funzioni), V-Window con memorie, SKETCH, G-SOLVE (ROOT, MAX, MIN, Y-ICEPT, INTSECT, Y-CAL, X-CAL, ∫dx anche tra radici/intersezioni), Modify, memorie grafiche, PICT e sfondo, progetti `.pcgraph` sulla microSD (sul Pico 2 W anche nella flash interna); **v1.22.1, Pimoroni Pico Plus 2 W: parità del capitolo 5** — Dual Screen **G+G** e **Graph to Table**, FORMAT durante lo SKETCH, suffissi ° ʳ ᵍ negli editor, coordinate accanto al puntatore, immagini a due livelli e cartelle, cursore del Fade I/O, `Graph Y=sin` — vedi [docs/GRAPH_PARITY.md](docs/GRAPH_PARITY.md) |
| 7 | **Table** | tabelle di Y=, r= e parametriche da Start/End/Step o da una lista (fino a 999 righe), derivate, EDIT e ROW DELETE/INSERT/ADD, LISTMEM, GPH-CON/GPH-PLT; **v1.22.1, Pimoroni Pico Plus 2 W: parità del capitolo 5** — Dual Screen **T+G**, STYLE e OPTN › FORMAT, OPTN › ANGLE, TRACE sulle righe della tabella — vedi [docs/TABLE.md](docs/TABLE.md) |
| J | **3D Graph** | parità con la fx-CG50 (v1.14.0, [docs/GRAPH3D.md](docs/GRAPH3D.md)): fino a 3 grafici fra modelli Line, Plane, Sphere, Cylinder, Cone e Z=, Param, Rot X/Y; FORMAT, 3D-GMEM, V-Window con θ/φ e 3D-VMEM, SET UP, rotazione e ROTATE, ZOOM e viste, TRACE, SKETCH, G-Solve CROSS/INTSECT/RELATION, PICTURE; z-buffer con la PSRAM, pittore senza
| A | **Equation** | SIML 2–6 incognite e POLY grado 2–6 con coefficienti esatti e complessi, soluzioni esatte, ×k, Infinitely Many Solutions con la formula, Complex Mode; SOLVER su qualsiasi variabile (Lower/Upper, Lft/Rgt); VARS › SimRes/PlyRes; disequazioni (estensione) — [docs/EQUATION.md](docs/EQUATION.md) |
| F | **Memory** | uso della memoria, cancellazione selettiva (anche di 3D Graph, 3D G-Mem, 3D V-Win, matrici e vettori), salvataggio |
| G | **System** | Input/Output (Math/Line), angolo, formato display, modo complesso, frazioni, retroilluminazione, archivio dei file (solo sul Pico 2 W: microSD o flash interna; Plus: sempre la microSD; v1.24.0: avviso in sola lettura se la flash di una versione ≤ v1.22.1 ha ancora file da copiare con la v1.23.0), Wi-Fi, relay AI; INFO (SRAM, PSRAM) e DIAG (memoria, PSRAM, allocatore su 2 core, flash, LCD, microSD, flash interna, GRAPH) |
| K | **Conversion** | **v1.22.1, Pimoroni Pico Plus 2 W: convertitore completo** — 77 grandezze raggruppate e 771 unità (le 106 della fx-CG50 in comune con OPTN › CONVERT di Run-Matrix), prefissi SI e IEC, conversioni non lineari (dB, pH, AWG, L/100 km) e derivate (fotone, E=mc², kT, moli), 19 formati (basi, IEEE-754, romani, Unicode, date, coordinate, colori…), taglie e valute con i tassi dell'utente; ricerca, SWAP, ALL, PREFIX, COPY, preferiti e recenti; valore come espressione, risultato esatto quando possibile e in Ans — [docs/CONVERSION.md](docs/CONVERSION.md). Pico 2 W: conversioni metriche (10 grandezze) |
| M | **AI Chat** | conversazione con Claude o ChatGPT tramite relay HTTPS |
| N | **Symbols** | guida di simboli e funzioni; v1.22.1, Pimoroni Pico Plus 2 W: 7 pagine **COSTANTI** (73 costanti CODATA 2022, SI 2019, IAU con valore, unità, incertezza e nome del parser) — [docs/PHYSICAL_CONSTANTS.md](docs/PHYSICAL_CONSTANTS.md), [docs/SYMBOL_CHEATSHEET.md](docs/SYMBOL_CHEATSHEET.md) |

### Modalità arrivate dalla v1.17.0 (solo Pimoroni Pico Plus 2 W)

Dalla v1.32.0 sono tutte alla **parità** con la fx-CG50 (voce per voce: [docs/FEATURE_MATRIX.md](docs/FEATURE_MATRIX.md)).
Ognuna salva il suo stato nel record e i suoi file nella microSD o nella flash
interna (MEMORY › STRGMEM); le operazioni lunghe si interrompono con AC.

| Tasto | Modalità | Contenuto |
|---|---|---|
| 4 | **Spreadsheet** | **parità con il capitolo 9 (v1.29.0)**: costanti, testi e formule, GRAB, comandi CellIf…CellProd, SEQ, FILL, SORT, INSERT/DELETE/CLEAR, FORMAT e CONDIT, GRAPH e CALC, STORE e RECALL, CSV, Auto Save, `.pcsheet` — [docs/SPREADSHEET.md](docs/SPREADSHEET.md) |
| 6 | **Dyna Graph** | **parità con le sezioni 5-42…5-44 (v1.26.0)**: funzioni di Graph con un coefficiente che varia da Start a End, BUILT-IN, Stop&Go, Locus, Y=Draw Speed, Dynamic Graph Memory, DrawDyna — [docs/DYNA_GRAPH.md](docs/DYNA_GRAPH.md) |
| 8 | **Recursion** | **parità con le sezioni 5-45…5-49 (v1.24.0)**: an = f(n), an+1 e an+2 per an, bn, cn, SET con a0/a1 e anStr…cnStr, tabella a passi con Σ, GPH-CON/GPH-PLT, PHASE, WEB con il giudizio, TRACE, ZOOM, SKETCH, Dual Screen T+G, VARS › RECURSION, `.pcrecur` — [docs/RECURSION.md](docs/RECURSION.md) |
| 9 | **Conic Graphs** | **parità con 5-48/5-49 e 5-59…5-61 (v1.27.0)**: 30 modelli RECT, POL e PARAM con le condizioni, MODIFY con Step e COPY, FORMAT, TRACE, ZOOM, SKETCH, PAN, G-SOLVE per tipo, `.pcconic` — [docs/CONIC_GRAPHS.md](docs/CONIC_GRAPHS.md) |
| B | **Program** | programmi C, C++, C# (v1.20.0) e Java (v1.21.0) come sorgenti sulla microSD: gestore dei file con i modelli, editor per il codice, RUN, DEBUG con CALLS, libreria `fx`, librerie installabili (LIB) — [docs/PROGRAM.md](docs/PROGRAM.md), [docs/LIBRARIES.md](docs/LIBRARIES.md) |
| C | **Financial** | **parità con il capitolo 7 (v1.28.0)**: SIMPLE, COMPND, CASH, AMORTZN, CONVERT, COST, DAYS (365/360), DEPREC, BOND con GRAPH e TRACE, OPTN › FINANCE in Run-Matrix e Program, `.pcfin` — [docs/FINANCIAL.md](docs/FINANCIAL.md) |
| E | **Link** | **parità con il capitolo 13 (v1.31.0)**: due PicoCalc con un cavo USB-C – USB-C, disco USB con `@MainMem`, schermo dal vivo e file dal PC con `tools/picocalc_link.py`, CAPTURE, Examination — [docs/LINK.md](docs/LINK.md) |
| O | **Distribution** | **parità con il capitolo 18 (v1.32.0)**: Binomial, Normal, Poisson, Geometric, Hypergeometric, Student-t, χ², F con quattro Tail, grafico con la formula modificabile, calcolo inverso, colori, sfondo, PICTURE; LIMIT, tabella dei valori, striscia e le 24 funzioni con Data List — [docs/DISTRIBUTION.md](docs/DISTRIBUTION.md) |
| P | **CAS** | **Available (v1.34.0, completata nella v1.35.0)**: calcolo simbolico con Giac modificato, con ogni risultato ricontrollato: algebra, analisi, equazioni e disequazioni anche con un parametro, sistemi, matrici, vettori, equazioni differenziali, più variabili, serie, trasformate, complessi; **STUDY** con il grafico, **STEPS** con i passaggi, CATALOG; collegamenti con Graph, Equation, Table, Run-Matrix, Conic Graphs, Geometry, eActivity, Python, Program; `.pccas` — [docs/CAS.md](docs/CAS.md) |
| H | **Geometry** | **parità con il capitolo 14 (v1.19.0)**: Draw e Draw Spec, Construct e Transform legati ai genitori, casella di misura con blocchi, animazioni con traccia e tabella; **geometria analitica del piano (v1.25.0)**: punti notevoli, rette e circonferenze da equazione, tangenti, fasci, coniche, luoghi, Formule — [docs/GEOMETRY.md](docs/GEOMETRY.md) |
| I | **Picture Plot** | **parità con il capitolo 15 (v1.30.0)**: punti su immagini e flipbook, PLAY, Plot List con il tempo T, AXTRANS, regressioni, Y=f(x) e MODIFY, funzioni di Graph sopra l'immagine, Fade I/O, file compagno `.pcplot`, `tools/pict_tool.py` — [docs/PICTURE_PLOT.md](docs/PICTURE_PLOT.md) |
| L | **Python** | MicroPython v1.24.1 alla parità del capitolo 17 (v1.22.0): script `.py` sulla microSD, editor con i menu del manuale, CATALOG, SHELL con la storia, `casioplot`, `turtle`, `matplotl`, `random`, `import` dalle librerie — [docs/PYTHON.md](docs/PYTHON.md) |

**E-CON4** richiede un data logger esterno: la sua icona è grigia con un segno
rosso e apre una schermata che spiega perché. Sul **Raspberry Pi Pico 2 W**
(congelato alla v1.16.0) queste modalità mostrano «Non disponibile sul
Raspberry Pi Pico 2 W: richiede la Pimoroni Pico Plus 2 W».
Il progetto di ogni modalità (responsabilità, servizi condivisi, modello dati,
dipendenze, test) è in [docs/APPLICATIONS_ARCHITECTURE.md](docs/APPLICATIONS_ARCHITECTURE.md);
la separazione tra le applicazioni è verificata da `tests/architecture_test.cpp`.

## Tastiera PicoCalc → fx-CG50

| PicoCalc | Funzione | PicoCalc | Funzione |
|---|---|---|---|
| F1–F5 | tasti funzione F1–F5 | Shift+F1 (F6) | F6 |
| Shift+F2 (F7) | SHIFT (one-shot) | Shift+F3 (F8) | OPTN |
| Shift+F4 (F9) | VARS | Shift+F5 (F10) | SET UP |
| Enter | EXE | Esc | EXIT (tenuto premuto: menu) |
| Tab | MENU | Backspace / Del | DEL / cancella a destra |
| Shift+Esc (Break) | AC | Shift+Enter (Insert) | → (memorizza) |
| SHIFT poi Backspace | INS (sovrascrittura in Line, argomento in Math) | | |
| Ctrl+C / X / V / Z / Y | copia / taglia / incolla / annulla / ripeti | frecce | navigazione |
| SHIFT 3 | editor MAT/VCT (Run-Matrix) | SHIFT 8 / SHIFT 9 | CLIP (selezione) / PASTE |

Nel menu principale i tasti `1`–`9` e `A`–`P` aprono direttamente la modalità.

## Installazione rapida

1. Scarica l'UF2 della tua scheda (dalla release o compilandolo, vedi sotto):
   `picocalc_fxai_pico_plus_2w.uf2` per il Pimoroni Pico Plus 2 W,
   `picocalc_fxai_pico2w.uf2` per il Raspberry Pi Pico 2 W. **Gli UF2 non sono
   intercambiabili**: un'immagine Plus su un Pico 2 W lo segnala all'avvio e non
   salva nulla finché non si installa quella giusta.
2. Tieni premuto **BOOT/BOOTSEL** sul modulo e collegalo via USB: appare l'unità `RP2350`.
3. Copia l'UF2 sull'unità: il modulo si riavvia nel firmware. I dati salvati
   (variabili, liste, grafici) restano dopo l'aggiornamento; quelli di una
   v1.8.0 vengono importati.

Guida completa (relay AI incluso): [docs/INSTALLATION.md](docs/INSTALLATION.md).

## Compilazione

```bash
export PICO_SDK_PATH=/percorso/pico-sdk   # SDK >= 2.1, testato con 2.2.0
scripts/build.sh                          # Pico Plus 2 W -> build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2
scripts/build.sh --board pico2w           # Pico 2 W      -> build/pico2w/picocalc_fxai_pico2w.uf2
tests/run_host_tests.sh                   # test host di entrambi i profili (--sanitize: ASan/UBSan, --tsan)
scripts/make_release.sh                   # pacchetto: sorgenti, i due UF2 con la versione, SHA256SUMS
```

Opzioni (`scripts/build.sh --help`, oppure `-D` a CMake): `FXAI_BOARD`
(`PICO_PLUS_2W` predefinito, `PICO2W`), `FXAI_OPT_LEVEL` (`O2` predefinito),
`FXAI_FRAMEBUFFER_IN_PSRAM` (solo Plus), `FXAI_ENABLE_BT`, `FXAI_ENABLE_LTO`
(sperimentale), `FXAI_DISPLAY_CALIBRATION_SCREEN` (schermata di prova colori
all'avvio), `FXAI_LCD_RGB565` (LCD a 16 bit invece dei 18 bit ufficiali),
`FXAI_RELAY_CA_FILE` (certificato CA del relay AI). Dettagli in
[docs/PICO_PLUS_2W.md](docs/PICO_PLUS_2W.md#8-build).

Toolchain usata e verificata: Pico SDK 2.2.0 (con i sottomoduli tinyusb,
cyw43-driver, lwip, mbedtls), `gcc-arm-none-eabi` 13.2 di Ubuntu 24.04, CMake
≥ 3.16 e Ninja; comandi completi di installazione in
[docs/INSTALLATION.md](docs/INSTALLATION.md). Lo stesso procedimento è
automatizzato in `.github/workflows/release.yml` (GitHub Actions): a ogni
push esegue i test e compila i due UF2; l'avvio manuale con *publish*
crea il tag della versione e la GitHub Release con i firmware compilati.

## AI (Claude e ChatGPT)

Il Pico non contiene chiavi API: si collega via Wi-Fi + TLS a un **relay** (`relay/`)
che custodisce le chiavi Anthropic/OpenAI, autentica ogni calcolatrice con un token
dedicato e applica limiti. Vedi [docs/AI_INTEGRATION.md](docs/AI_INTEGRATION.md).
Senza rete tutte le funzioni matematiche restano disponibili.

## Documentazione

Indice completo, con le guide di ogni modalità: [docs/README.md](docs/README.md). Per cominciare:
[INSTALLATION](docs/INSTALLATION.md) · [COLLAUDO_ESSENZIALE](docs/COLLAUDO_ESSENZIALE.md) ·
[RUN_MATRIX](docs/RUN_MATRIX.md) · [CAS](docs/CAS.md) · [AI_INTEGRATION](docs/AI_INTEGRATION.md) ·
[ARCHITECTURE](docs/ARCHITECTURE.md) · [TESTING](docs/TESTING.md) · [ROADMAP](docs/ROADMAP.md) ·
[CHANGELOG](docs/CHANGELOG.md).

## Licenze

Codice del progetto: GPL-3.0 (vedi `LICENSE`). Font: GNU Unifont (GPL-2.0-or-later)
e Spleen (BSD-2-Clause). Linker script derivato dal Pico SDK (BSD-3-Clause).
Configurazioni lwIP/mbedTLS derivate da pico-examples (BSD-3-Clause).
FatFs R0.16 di ChaN (licenza FatFs, tipo BSD a una clausola) in `third_party/fatfs`.
LittleFS v2.11.3 (BSD-3-Clause) in `third_party/littlefs`.
MicroPython v1.24.1 (MIT, porta `embed`) in `third_party/micropython`, solo nel firmware della Pimoroni Pico Plus 2 W.
**Giac** 2.1.0 di Bernard Parisse e altri (GPL-3.0-or-later) in `third_party/giac`, **modificato** (modifiche in
`third_party/giac/README.md` e `fxai.patch`), e LibTomMath 1.3.0 (Unlicense) in `third_party/libtommath`: motore del CAS, solo nel
firmware della Pimoroni Pico Plus 2 W.
Casio e fx-CG50 sono marchi dei rispettivi proprietari; il progetto non è affiliato a Casio.
