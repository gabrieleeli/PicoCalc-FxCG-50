# Sviluppo della v1.22.1 — integrazione dei branch mai uniti

La v1.22.1 porta in `main` le funzioni sviluppate su tre branch che non erano
mai entrati: **CONVERSION completo**, il **catalogo delle costanti** e **Graph
e Table alla parità del capitolo 5**. Inventario dei 30 branch remoti e
regole: [ANALISI_FONTI_v1.22.1.md](ANALISI_FONTI_v1.22.1.md). Le versioni
vecchie **non** sono state unite: dai branch sono state prese solo le
funzioni nuove, adattate al codice della v1.22.0 (record v12 a sezioni, file
tipizzati, guscio comune, profili di scheda, `-Os` dei controller). Tutte le
funzioni nuove sono **solo sulla Pimoroni Pico Plus 2 W**; il **Raspberry Pi
Pico 2 W resta congelato** alla v1.16.0. **Nessuna prova su hardware**:
procedura [HARDWARE_TEST_v1.22.1.md](../HARDWARE_TEST_v1.22.1.md)
(HW-354…HW-371).

## 1. Git

| Passo | Commit |
|---|---|
| Base | `main` = `00c8de6` (v1.22.0 con le note di rilascio, PR #4); tag `v1.22.0` e release con i due UF2, i sorgenti e `SHA256SUMS` creati dal workflow (fase 0) |
| Branch di lavoro | `claude/picocalc-v1-22-1-integration-vfpept` |
| Blocco a | `fc7e046` CONVERSION, `f0d7c23` budget dopo il blocco a |
| Blocco b | `bb622d7` costanti fisiche |
| Blocco c | `3a849c5` Graph e Table, `8de4711` budget dopo il blocco c |
| Versione | `e68e5e6` `VERSION` = 1.22.1 e documentazione, poi note di rilascio, BUILD_STATUS e numeri del cancello; PR verso `main` |

## 2. Branch → cosa è stato integrato → dove

### 2.1 `claude/blissful-albattani-1dx6nb` (CONVERSION, base v1.13.1)

| Parte del branch | Integrato | Dove (v1.22.1) |
|---|---|---|
| `units.cpp/hpp`: 77 categorie, 771 unità, prefissi SI e IEC, unità lineari, affini, inverse e a funzione, fattori esatti con le fonti | sì, tabella identica; costanti fisiche dal catalogo del blocco b (I6) | `src/units.cpp`, `include/units.hpp`; servizio `FXAI_SERVICE_UNITS` (solo Plus) |
| `unit_formats.cpp/hpp`: 19 conversioni di formato (basi, IEEE-754, romani, Unicode, date, coordinate, colori, taglie…) | sì | `src/unit_formats.cpp`, `include/unit_formats.hpp` |
| `conversion_app.cpp` riscritto (categorie raggruppate, ricerca, SWAP, ALL, PREFIX, COPY, preferiti, recenti, valute, risultato esatto e in Ans) | sì, come controller separato | `src/apps/conversion_plus_app.cpp`; `src/apps/conversion_app.cpp` tiene la v1.16.0 per il Pico 2 W; `include/apps.hpp`, `src/app_registry.cpp` |
| CONVERT di Run-Matrix e `valore[da]▶[a]` sulla tabella unica (le 106 unità della fx-CG50 identiche bit per bit) | sì | `src/calc_library.cpp`, `include/calc_library.hpp`, `src/expression.cpp`, `src/point_a.cpp` con `#if FXAI_SERVICE_UNITS` |
| preferenze nella coda del record **v10** | adattato: **sezione `0x0113`** v1 del record v12 (I4) | `include/workspace.hpp` (`ConversionState`, `Workspace::conversion`), `src/workspace_sections.cpp`, `src/workspace.cpp` (RESET) |
| glifi ø ħ ‰ ⇄ | sì, uniti con quelli del blocco b (I7) | `src/font_data.cpp`, `tools/gen_fonts.py` (`PLUS_ONLY`, `--from-cpp`) |
| `conversion_v114_test` (5 636 controlli) e la fixture `workspace_v1_13_1.inc` | sì, con la sezione `0x0113` al posto del record v10 | `tests/conversion_v114_test.cpp`, `tests/fixtures/workspace_v1_13_1.inc`; `apps_flow_test`, `architecture_test`, `workspace_v115_test` aggiornati |
| `fuzz_conversion` e il corpus | sì | `tools/fuzz/fuzz_conversion.cpp`, `tools/fuzz/run_fuzz.sh` (`conv`) |
| `tests/sim/conversion.txt`, screenshot 88–96 | sì, rinumerati (I10) | `tests/sim/conversion.txt`, `docs/screenshots/256…264` (identici pixel per pixel agli originali, 259 poi rigenerato nel blocco b) |
| `docs/CONVERSION.md` (generato dal test), sezione CONVERT di `RUN_MATRIX.md` | sì | `docs/CONVERSION.md` (`FXAI_UPDATE_DOCS=1`), `docs/RUN_MATRIX.md` |

### 2.2 `claude/physical-constants-codata-rtl5rv` (costanti, base v1.13.1)

| Parte del branch | Integrato | Dove (v1.22.1) |
|---|---|---|
| `physical_constants.cpp/hpp`: 73 costanti CODATA 2022, SI 2019, IAU 2012/2015 in 7 gruppi, nomi, alias, glifi, nomi italiani, incertezze | sì; in più `physconst::value` con i numeri usati dalle unità (I6) | `src/physical_constants.cpp`, `include/physical_constants.hpp`; servizio `FXAI_SERVICE_PHYSCONST` (solo Plus) |
| parser (`isConstantName`, `isNonConstantName`, valutazione), `formatNatural`, `displayName`, editor (un solo token per `g0`, `physa0`…) | sì | `src/expression.cpp`, `include/expression.hpp`, `src/calc_library.cpp`, `src/natural_editor.cpp`, `include/natural_editor.hpp`, `src/memory.cpp`, `src/point_a.cpp` |
| OPTN › CONST a due livelli (gruppo → costante) | sì | `src/apps/run_matrix_app.cpp` |
| 7 pagine COSTANTI di Symbols (23 pagine con lo scorrimento) | sì | `src/apps/symbols_app.cpp`, `include/cheatsheet.hpp` |
| glifi ħ ₕ ₖ ₘ ₙ ₚ ⊕ ☉ | sì, senza il doppione di ħ (I7) | `src/font_data.cpp`, `tools/gen_fonts.py` |
| `physical_constants_test` (9 688 controlli), `cheatsheet_smoke`, `font_smoke` | sì, per scheda | `tests/` |
| `docs/PHYSICAL_CONSTANTS.md`, `SYMBOL_CHEATSHEET.md`, sezione di `MATH_ENGINE.md` | sì | `docs/` |
| nessuno screenshot | nuovi | `tests/sim/constants_v1221.txt`, screenshot **265–270** |

### 2.3 `claude/graph-table-parity-v118-1is1v6` (Graph e Table, base v1.17.0)

| Parte del branch | Integrato | Dove (v1.22.1) |
|---|---|---|
| disegno spostato da `graph_plot.cpp` e `table_app.cpp` in `graph_view.cpp` (riquadri, cornice, curve, tabella) | sì, **condiviso dalle due schede** (I8) | `src/apps/graph_view.cpp`, `include/graph_view.hpp` |
| Dual Screen G+G (V-Window del sotto-schermo, COPY, S/E), Graph to Table (EXE, CHANGE, R•DEL, LISTMEM), T+G | sì, solo Plus | `src/apps/graph_dual.cpp` (servizio `FXAI_SERVICE_GRAPHPARITY`), `src/apps/graph_app.cpp`, `graph_plot.cpp`, `table_app.cpp`, `include/apps.hpp` (`isLayout`, `kParity`), `include/graph_model.hpp`, `src/graph_model.cpp` (`GraphDual`) |
| FORMAT durante lo SKETCH, suffissi ° ʳ ᵍ negli editor, coordinate accanto al puntatore, tasto della variabile nel TRACE, AC torna alla lista, `Graph Y=sin`, cursore del Fade I/O | sì, solo Plus | `graph_app.cpp`, `graph_plot.cpp`, `src/graph_engine.cpp`, `src/graph_commands.cpp` |
| immagini `.pcpict` v2 a due livelli, cartelle sotto `PICOCALC/PICT` | sì, solo Plus (il Pico 2 W scrive la v1) | `include/pict.hpp` (`FormatVersion`), `src/pict.cpp`, `src/apps/graph_files.cpp` |
| correzioni E1–E6 (Tangent/Norm, colore del primo grafico, FORMAT degli incollati, TRACE di GPH-CON, EXE nella lista, STYLE/FORMAT di Table) | sì, solo Plus (sul Pico 2 W il comportamento della v1.16.0) | stessi file |
| sezioni `0x0104`/`0x0106`, parte Dual delle strisce, chiavi `dual`/`subview`/`side`/`tabledual` del `.pcgraph` | sì, solo Plus | `src/workspace_sections.cpp`, `src/workspace.cpp`, `include/workspace.hpp`, `src/graph_file.cpp` |
| `graph_v118_test` (514), `table_v118_test` (42), `workspace_v118_test` (35), `graph_app_test`, `table_test` | sì, i nuovi solo sulla Plus, i vecchi con le attese per scheda | `tests/` |
| `fuzz_dual` | sì | `tools/fuzz/fuzz_dual.cpp`, `run_fuzz.sh` (`dual`) |
| `tests/sim/graph_v118.txt`, screenshot 148–160 | sì, rinumerati | `tests/sim/graph_v118.txt`, screenshot **271–283** (identici pixel per pixel agli originali) |
| tabelle di parità (114 voci del capitolo 5 e del Setup) | sì | `docs/GRAPH_PARITY.md`, `docs/TABLE.md`, `docs/PCGRAPH_FORMAT.md` |

### 2.4 Comuni ai tre blocchi

| Parte | Dove |
|---|---|
| tre servizi solo Plus con i simboli che non devono esserci sul Pico 2 W (`2fx5units`, `2fx7unitfmt`, `2fx9physconst`, `8GraphApp9storeGtoT`, `8GraphApp12tableKeyGtoT`) | `cmake/fxai_sources.cmake`, `include/features.hpp` (`kUnits`, `kPhysConst`, `kGraphParity`), `cmake/check_firmware_size.cmake` |
| `architecture_test` che valuta gli `#if` di scheda e di servizio | `tests/architecture_test.cpp` (`activeCode`) |
| record reali della v1.22.0 (Plus e Pico 2 W) e ritorno alla v1.22.0 vera | `tests/workspace_v1221_test.cpp` (entrambe le schede), `tests/fixtures/workspace_v1_22_0_plus.inc`, `workspace_v1_22_0_pico2w.inc`, `workspace_v1_22_1_back.inc` e i generatori `gen_workspace_v1_22_0.cpp.txt`, `gen_workspace_v1_22_1_back.cpp.txt` (compilati contro il tag `v1.22.0`) |
| budget della Plus | `FXAI_PLUS_COLD_SIZE_SOURCES` in `cmake/fxai_sources.cmake` e `CMakeLists.txt`; `py::drawReduced` in `src/python_port.cpp` |

## 3. Che cosa non è stato portato e perché

| Branch | Parte | Motivo |
|---|---|---|
| 27 branch | tutto | già in `main`: albero finale identico al commit di versione o antenato di `main` ([ANALISI_FONTI §2](ANALISI_FONTI_v1.22.1.md#2-tabella-dei-branch)) |
| `ccr-c8487682-nxk78e` | bozza di `ANALISI_FONTI_v1.10.0.md` | superata dalla versione finale già in `main`; nessuna funzione |
| `claude/lucid-archimedes-mfu1m2` | `docs/prompts/PROMPT_CONVERSIONI_COSTANTI.md` (aggiunto e tolto) | nessuna funzione e diff netto vuoto; usato come lista di controllo (ANALISI_FONTI §5) |
| tre branch integrati | `VERSION`, `CHANGELOG`, `README`, `BUILD_STATUS`, `CONTINUE`, `ROADMAP`, `docs/releases/v1.18.0.md`, `ANALISI_FONTI_v1.18.0.md`, `SVILUPPO_v1.14.0.md`, `SVILUPPO_v1.18.0.md`, voci di `HARDWARE_TEST_v1.14.0/v1.18.0` | i numeri di versione v1.14.0 e v1.18.0 sono già di `main` (3D Graph, Statistics): il contenuto è riscritto nei documenti della v1.22.1 (questo rapporto, `HARDWARE_TEST_v1.22.1.md` HW-354…HW-371, le guide) |
| `blissful-albattani` | record **v10** con le preferenze in coda, e le attese `blob[4] == 10` in `equation_v112_test`, `lists_csv_test`, `matrix_test`, `run_matrix_v112_test`, `table_test` | il numero 10 è del 3D Graph della v1.14.0 di `main`; le preferenze vanno nella sezione `0x0113` (I4), quindi la versione del record non cambia |
| `blissful-albattani` | `FXAI_SIZE_OPTIMIZED_SOURCES` (`-Os` per il Pico 2 W) | `main` ha già `FXAI_PICO2W_SIZE_SOURCES` e sulla Plus `FXAI_PLUS_UI_SIZE_SOURCES`; i file nuovi sono in quest'ultimo |
| `graph-table-parity-v118` | `kListMaxLength = 999` anche sul Pico 2 W (D4 del branch) | Pico 2 W congelato: resta 255 |
| `graph-table-parity-v118` | `tests/fixtures/pico2w_frozen_v1_17_0.txt`, `tools/freeze_manifest.py` | servivano a controllare l'eccezione al congelamento che il branch faceva; qui il Pico 2 W si controlla con le 245 schermate del simulatore (identiche alla v1.22.0), con i test del profilo e con la mappa del linker |
| `graph-table-parity-v118` | margine del Pico 2 W a 81 920 B in `cmake/fxai_board.cmake` | budget del Pico 2 W invariato (2 064 384 B) |
| `graph-table-parity-v118` | sezioni `0x0104`/`0x0106` e Dual Screen sul Pico 2 W | Pico 2 W congelato: solo Plus |

## 4. Decisioni

| # | Decisione |
|---|---|
| I1 | Nessun merge delle versioni vecchie: ogni file dei branch confrontato con `main`, funzioni portate a mano sul codice di oggi, nessun marcatore di conflitto (`git grep '^<<<<<<<\|^>>>>>>>'` vuoto) |
| I2 | Tre servizi `fxai_feature` solo Plus (`UNITS`, `PHYSCONST`, `GRAPHPARITY`) con l'elenco dei simboli che la mappa del linker del Pico 2 W non deve contenere; sul Pico 2 W il codice della v1.16.0 nei rami `#else` (come Statistics nella v1.18.0) |
| I3 | Controller nuovo di CONVERSION in un file proprio (`conversion_plus_app.cpp`) come `statistics_plus_app.cpp`: nessun `#if` dentro le funzioni del controller |
| I4 | Preferenze di CONVERSION (16 tassi, dpi, massa molare, 8 recenti, 16 preferiti) nella sezione `0x0113` v1, scritta solo se diversa dai valori iniziali; RESET la cancella |
| I5 | Una sola tabella delle unità per CONVERSION, OPTN › CONVERT e `[da]▶[a]`; le unità non fx-CG50 solo prima di `▶[` (un'espressione vecchia non cambia significato) |
| I6 | Un solo numero per costante: le unità atomiche, di Planck, G e GM leggono `physconst::value` (CODATA 2022, il branch delle unità aveva CODATA 2018); `[u]` di CONVERT resta il fattore della fx-CG50 (Run-Matrix identico alla v1.13.1); `docs/CONVERSION.md` rigenerato con la fonte 10 |
| I7 | Glifi dei due branch uniti senza doppioni (ħ di a), identico nella faccia media) dentro `#if FXAI_BOARD_PICO_PLUS_2W`; `tools/gen_fonts.py` emette i blocchi solo Plus e rigenera da `font_data.cpp` (`--from-cpp`); l'oggetto del Pico 2 W è identico byte per byte |
| I8 | `graph_view.cpp` condiviso dalle due schede invece di tenere sul Pico 2 W una copia del vecchio disegno: niente codice duplicato. Costo: +13 556 B nell'immagine del Pico 2 W, senza funzioni nuove e con il comportamento identico (§6) |
| I9 | Sul Pico 2 W `GraphApp::isLayout()` e `layout()` sono costanti (schermo pieno) e `kParity` è falso: il compilatore toglie i rami del Dual Screen (−2 748 B rispetto alla prima misura) |
| I10 | Screenshot dei branch rinumerati dopo il 255 (256–264, 271–283), identici pixel per pixel agli originali; 265–270 nuovi |
| I11 | Budget della Plus invariato (90 %): `-Os` sul codice freddo misurato oggetto per oggetto (`FXAI_PLUS_COLD_SIZE_SOURCES`) e sul controller di Python, con il ciclo caldo della riduzione della tela spostato nel nucleo (`py::drawReduced`, `-O2`); nessuna funzione tolta |
| I12 | Compatibilità provata con il **codice vero** della v1.22.0: fixture scritte da un generatore compilato contro il tag `v1.22.0`, e un record della v1.22.1 letto e riscritto dalla v1.22.0 (le sezioni `0x0104`, `0x0106`, `0x0113` sconosciute restano tra le `preservedSections`), poi riletto dalla v1.22.1 senza perdite |

## 5. Errori trovati durante l'integrazione

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| F1 | controllo della mappa del Pico 2 W | il simbolo di esclusione `5units` trovava `_ZN2fx4help5unitsE`, già presente nel Pico 2 W | nomi qualificati `2fx5units`, `2fx7unitfmt` | build del Pico 2 W |
| F2 | `architecture_test` | contava gli `#include` dei rami `#if` non attivi (Pico 2 W) come dipendenze | `activeCode()` valuta gli `#if` di scheda e di servizio | `architecture_test` sui due profili |
| F3 | `architecture_test` | sezione `Conversion` dichiarata senza il membro del workspace | `{"conversion", Settings}` in `kMembers` (solo Plus) | `architecture_test` |
| F4 | `workspace_v115_test` | conteggio dei codec di sezione fisso | conteggio con `kUnits` e `kGraphParity` | `workspace_v115_test` |
| F5 | `conversion_v114_test` | `docs/CONVERSION.md` diverso dal generato dopo il catalogo delle costanti (raggio di Bohr e unità atomiche CODATA 2022, fonte 10) | documento rigenerato con `FXAI_UPDATE_DOCS=1` (solo le righe previste) | `conversion_v114_test` |
| F6 | link del Pico 2 W | riferimenti indefiniti alle funzioni di `graph_dual.cpp` | `#if` nei punti di chiamata e due funzioni vuote per il Pico 2 W (`zoomTarget`, `dualOnly`) | build e test del Pico 2 W |
| F7 | `workspace_sections.cpp` | una sostituzione si era fermata al primo `#endif` e aveva tolto la coda congelata della tabella del Pico 2 W | coda ripristinata da `HEAD` | `workspace_v1221_test` (Pico 2 W), `workspace_v117_test` |
| F8 | controllo della mappa del Pico 2 W | il simbolo di esclusione `8GraphApp8dualOnly` esiste sul Pico 2 W (funzione vuota di F6) | simboli che esistono solo sulla Plus (`storeGtoT`, `tableKeyGtoT`) | build del Pico 2 W |
| F9 | firmware Plus dopo il blocco a | 3 827 420 B, 52 547 B oltre il budget | I11: `FXAI_PLUS_COLD_SIZE_SOURCES` (−80 156 B) | `check_firmware_size` |
| F10 | firmware Plus dopo il blocco c | 3 785 356 B, 10 483 B oltre il budget | I11: controller di Python e comandi grafici a `-Os`, `py::drawReduced` (−26 760 B); schermate di Python identiche | `check_firmware_size`, screenshot 245–255 |
| F11 | firmware Pico 2 W dopo il blocco c | +16 304 B per i rami del Dual Screen non raggiungibili | I9 (+13 556 B finali, solo il disegno condiviso) | 245 schermate del Pico 2 W identiche |
| F12 | `workspace_v1221_test` sul Pico 2 W | mancava `board::init` (rig delle app), una funzione non usata dava un warning | `app_rig.hpp`, funzione solo Plus | test del Pico 2 W |

## 6. Test, fuzzing, simulatore

| Verifica | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **82/82**: 77 suite C++ con **39 799** controlli (nuove: `conversion_v114_test` 5 636, `physical_constants_test` 9 688, `graph_v118_test` 514, `table_v118_test` 42, `workspace_v118_test` 35, `workspace_v1221_test` 25), `python_modules_test`, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | **55/55**: 53 suite con **16 882** controlli (nuova: `workspace_v1221_test` 5; `architecture_test` 2 606), `mem_pools_smoke`, `sd_interop_test`; le suite di Graph e Table con le attese della v1.22.0 |
| Suite cambiate | `architecture_test` 3 130, `apps_flow_test` 94, `graph_app_test` 303, `table_test` 172, `font_smoke` 2 567, `cheatsheet_smoke` 695, `workspace_v115_test` 114, `apps_init_test` 3 033 | `architecture_test` 2 606, `cheatsheet_smoke` 365, `font_smoke` 2 567 |
| ASan + UBSan (bloccante), TSan | **82/82** e TSan superato sul codice finale | **55/55**, TSan superato |
| Fuzzing (≥ 300 s per harness nuovo o toccato, codice finale) | sul codice finale: `fuzz_conversion` **105 512** esecuzioni (303 s), `fuzz_dual` **15 081** (320 s), `fuzz_workspace` **1 394 930** (306 s), `fuzz_expr` **321 687** (310 s), `fuzz_modes` **1 909 014** (306 s), `fuzz_ui` **12 201** (311 s), `fuzz_pcgraph` **2 552 746** (304 s), `fuzz_eactivity` **5 046** (303 s) e con i soli documenti **3 967 546** (303 s): **nessun crash, nessun timeout, nessun artefatto** | — |
| Simulatore (`tools/sim_compare.py`) | **273 identici** al confronto finale: 245 precedenti invariati (nessuno rigenerato), 28 nuovi (256–264 `tests/sim/conversion.txt`, 265–270 `constants_v1221.txt`, 271–283 `graph_v118.txt`; 259 rigenerato nel blocco b per il raggio di Bohr CODATA 2022) | **245 identici** alla v1.22.0: gli script della v1.22.0 eseguiti con il simulatore del Pico 2 W compilato dal codice della v1.22.0 e da quello della v1.22.1 (`VERSION` 1.22.1) |
| Relay AI | 15/15 | — |

Compatibilità del record (`workspace_v1221_test`, I12):

- il record **reale** della v1.22.0 (Plus e Pico 2 W) si legge con la v1.22.1
  e, senza modifiche, si riscrive uguale salvo la firma della versione;
- un record della v1.22.1 con Dual Screen G+G, T+G, tassi, preferiti e recenti
  letto e salvato dalla **v1.22.0 vera** conserva le sezioni `0x0104`,
  `0x0106` e `0x0113`; riletto dalla v1.22.1 non perde nulla;
- sul Pico 2 W il record resta v11 come nella v1.22.0.

## 7. Firmware e memoria

Misure dopo ogni blocco (build Release `--clean`, Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1, nessun warning in nessuna build):

| Passo | Plus (B) | Δ sulla v1.22.0 | Pico 2 W (B) | Note |
|---|---:|---:|---:|---|
| v1.22.0 | 3 732 924 | — | 1 944 228 | riferimento |
| blocco a | 3 827 420 | +94 496 | 1 944 228 | 52 547 B oltre il budget |
| budget dopo a | 3 747 264 | +14 340 | 1 944 228 | codice freddo a `-Os` (−80 156 B) |
| blocco b | 3 756 392 | +23 468 | 1 944 228 | catalogo delle costanti +9 128 B |
| blocco c | 3 785 356 | +52 432 | 1 960 532 | 10 483 B oltre il budget; Pico 2 W +16 304 B |
| budget dopo c | 3 758 596 | +25 672 | 1 957 784 | Python e comandi grafici a `-Os`; Pico 2 W senza i rami del Dual Screen |
| **v1.22.1** | **3 758 596** | +25 672 | **1 957 784** | `VERSION` = 1.22.1, build `--clean`; stessa dimensione della misura precedente (Pico 2 W: 4 byte diversi, la cifra della versione) |

Budget della Plus: 3 774 873 B (90 % di 4 MB) **non alzato**; restano
**16 277 B**. Pico 2 W: budget 2 064 384 B, restano 106 600 B.

Pico 2 W: i blocchi a e b lasciano l'immagine **identica byte per byte** alla
v1.22.0 (stesso `.bin`). Il blocco c la fa crescere di 13 556 B perché il
disegno di Graph e Table è ora nel modulo condiviso `graph_view.cpp` (I8):
nessuna funzione nuova (simboli di `graph_dual.cpp`, `units`, `unitfmt`,
`physconst` assenti dalla mappa), 55/55 test con le attese della v1.22.0 e le
245 schermate del simulatore identiche pixel per pixel a quelle della v1.22.0.
L'immagine finale, confrontata con quella dopo il blocco c (`VERSION` 1.22.0), ha **4 byte diversi**: la cifra della versione in quattro punti («1.22.0» → «1.22.1»). Sulla Plus la dimensione è la stessa e i byte diversi vengono solo dalla stringa `"1.22.1 (pico_plus_2w)"` spostata di 4 byte in `.rodata` (i puntatori che la seguono cambiano di 4); i sorgenti tra le due build sono identici.

RAM statica: Plus 315 092 B fino a `__end__` = `0x2004CCD4` (+264 B: preferenze di CONVERSION e stato del Dual Screen), heap SRAM 176 940 B; Pico 2 W 305 356 B (`0x2004A8CC`, +120 B, tutti in `main::firmware`: membri di `GraphApp` usati dal disegno condiviso), heap SRAM 186 164 B. Pila: frame massimi invariati (Plus `libs::FolderSource::poll` 2 080 B, Pico 2 W `SystemApp::enter` 1 968 B); `GraphApp::openProject` 1 856 B su entrambe le schede (+120 B sul Pico 2 W, come `newProject`, per la copia dello stato di Graph); CONVERSION al massimo `unitfmt::convert` 600 B. Nessun warning del compilatore.

Dettagli e hash degli UF2: [BUILD_STATUS.md](../BUILD_STATUS.md).

## 8. Cancello

| Controllo | Esito |
|---|---|
| Base | `main` fermo a `00c8de6` (v1.22.0) |
| `tests/run_host_tests.sh` (due profili) | 82/82 e 55/55 |
| `--sanitize --tsan` | Plus 82/82 e TSan, Pico 2 W 55/55 e TSan, sul codice finale |
| `architecture_test`, `apps_init_test` | superati sui due profili (3 130 e 3 033 controlli sulla Plus; congelamento del Pico 2 W: 23 modalità) |
| Fuzzing ≥ 300 s per harness nuovo o toccato | 8 harness (9 giri) da 303 a 320 s sul codice finale, nessun crash, timeout o artefatto (§6) |
| Simulatore | Plus 273/273 identici (245 precedenti invariati, 28 nuovi); Pico 2 W 245/245 identici alla v1.22.0 |
| Relay | 15/15 |
| Firmware | due schede `--clean`, nessun warning; Plus 3 758 596 B = 89,6 % (< 90 %, restano 16 277 B, budget non alzato); Pico 2 W 1 957 784 B (+13 556 B documentati in §7) |
| Documentazione | ANALISI_FONTI e SVILUPPO v1.22.1, CONVERSION, PHYSICAL_CONSTANTS, SYMBOL_CHEATSHEET, GRAPH_PARITY, TABLE, PCGRAPH_FORMAT, RUN_MATRIX, MATH_ENGINE, STORAGE, FILE_FORMATS, APPLICATIONS_ARCHITECTURE, HARDWARE_TEST_v1.22.1, FEATURE_MATRIX, ROADMAP, BUILD_STATUS, CHANGELOG, TESTING, README, docs/README, releases/v1.22.1, CONTINUE, VERSION |
