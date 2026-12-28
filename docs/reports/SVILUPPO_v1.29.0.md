# Sviluppo della v1.29.0 — Spreadsheet alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Spreadsheet arriva alla parità con il capitolo
9 della fx-CG50 «Foglio di calcolo» (con 1-37, 3-18…3-20, 10-17, 11-4, 14-64,
α-6) e passa da Base ad **Available**: costanti fissate all'immissione, testi
con le virgolette, formule con GRAB e i sette comandi Cell…, righe, colonne e
intervalli con CLIP, JUMP, SEQ, FILL, SORT, INSERT, DELETE e CLEAR, FORMAT,
formattazione condizionale, **GRAPH e CALC con le schermate di Statistics**,
STORE e RECALL, CSV, Auto Save sulla microSD, la striscia di eActivity, la voce
S-SHEET di MEMORY, STORE › S-SHT in Geometry, `.pcsheet` e sezione `0x0103`
versione 2.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.29.0.md](ANALISI_FONTI_v1.29.0.md) (esempi X1–X12, voci
SS-01…SS-138, decisioni Q1–Q30, regole dei riferimenti R1–R8, Auto Save A1–A8,
differenze D1–D9, voci da confermare V1–V11). Guida:
[SPREADSHEET.md](../SPREADSHEET.md). Il **Raspberry Pi Pico 2 W resta
congelato** (§8). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.29.0.md](../HARDWARE_TEST_v1.29.0.md) (HW-507…HW-528).

## 1. Fonti e Git

Fonte: la **Guida dell'utilizzatore fx-CG50 in italiano** (software 3.00), letta
dalla storia di git (`b527364`) solo nello spazio temporaneo della sessione, mai
ricommittata: capitolo 9 per intero (PDF 361–396, testo e schermate) e le pagine
citate sopra. I numeri del foglio hanno un riferimento indipendente,
`tests/spreadsheet_reference.py`, scritto dal manuale in Python puro.

Branch `claude/inspiring-dirac-tenqdj`, base `main` = `8ea7717` (merge della PR
#12, v1.28.0):

| Fase | Commit | Contenuto |
|---|---|---|
| 0 | `f935934` | CONTINUE.md e ROADMAP allineati (PR #12 unita, tag `v1.28.0` non pubblicato); build di riferimento della v1.28.0 in `/home/user/ref128` |
| 1 | `1e0d8cc` | `ANALISI_FONTI_v1.29.0.md` |
| 2 | `5068473` | nucleo, motore, CSV a passi, `StatSource`, `spreadsheet_test`, riferimento Python |
| 3 | `3fda58e` | controller, integrazioni, registro Available, `spreadsheet_flow_test`, schermate 399–434 |
| 4 | `2a41a23`…`3210a68` | cancello: codifica compatta, attesa del ricalcolo (SS-138), errori E1–E5, `fuzz_sheetui` |
| 5 | (questo) | `VERSION` 1.29.0, documentazione |

## 2. Che cosa cambia

| Modulo | v1.28.0 | v1.29.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo `fx::sheet` | un sorgente: testi digitati, Kahn in un colpo, appunti | quattro sorgenti: celle con valore, errore, formato e condizione; ricalcolo a passi (visita in profondità con una pila, cicli con Tarjan, prima le celle visibili); PASTE, FILL, SEQ, SORT, INSERT, DELETE, CLEAR, FORMAT come lavori che si applicano tutti insieme; condizioni uguali conservate una volta; STORE, RECALL, CSV; codifica v2 | `src/spreadsheet.cpp`, `spreadsheet_edit.cpp`, `spreadsheet_format.cpp`, `spreadsheet_file.cpp` |
| Motore unico | riferimenti `A1`, `$A$1`, intervalli | comandi `CellIf`…`CellProd`, `=` e `≠` con ERROR, BLANK e un testo, riferimenti attaccati (`sinA1`), «?», `cellTokens()` (un solo lessico anche per spostare i riferimenti) | `src/expression.cpp`, `src/binding.cpp` |
| Statistics | dati dalle liste | `StatSource`: le stesse schermate con i dati di un'altra modalità; Color Link e colori per dato, TRACE su Pie e Bar | `src/apps/statistics_plus_app.cpp`, `stat_plot.cpp`, `include/apps.hpp` |
| Liste | un colore per lista | anche i colori dei singoli dati (sezione comune `0x0002`) | `src/workspace.cpp`, `src/workspace_sections.cpp` |
| Controller | un sorgente, menu della Base | barre del manuale, GRAB, CLIP, CONDIT, FORMAT, moduli, SET UP; `SpreadsheetApp::Probe` | `src/apps/spreadsheet_app.cpp`, `_forms.cpp`, `_view.cpp`, `_ui.hpp` |
| File | SAVE·AS a mano | Auto Save a passi (`files::AtomicWrite`, regole A1–A8), NEW con il nome, DELETE dalla lista, CSV (`csv::DecodeTask`) | `src/file_store.cpp`, `src/csv_io.cpp`, `src/apps/mode_shell.cpp` |
| Integrazioni | — | S-SHEET in MEMORY, STORE › S-SHT in Geometry (D8 della v1.19.0 risolta), striscia con dati propri | `src/apps/memory_app.cpp`, `src/apps/geometry_app.cpp` |
| Registro | Base | **Available**, `missing` vuoto | `src/app_registry.cpp` |

Ogni modifica a un file comune è dietro `FXAI_MODE_SPREADSHEET` con il codice
della v1.28.0 nel ramo `#else`.

## 3. Copertura SS-01…SS-138

| Voci | Che cosa | Test |
|---|---|---|
| SS-01…SS-16 | celle e immissione | `spreadsheet_test`, `spreadsheet_flow_test` |
| SS-17…SS-32 | griglia, casella, menu, GRAB, selezione, JUMP | `spreadsheet_flow_test` |
| SS-33…SS-55 | file, Auto Save, ricalcolo, CSV | `spreadsheet_flow_test`, `spreadsheet_test`, `lists_csv_test` |
| SS-56…SS-81 | PASTE, SEQ, FILL, SORT, DELETE, INSERT, CLEAR | `spreadsheet_test` (riferimento Python), `spreadsheet_flow_test` |
| SS-82…SS-88 | comandi Cell… | `spreadsheet_test` |
| SS-89…SS-107 | FORMAT e CONDIT (esempio B3:C4 di 9-25) | `spreadsheet_test`, `spreadsheet_flow_test` |
| SS-108…SS-126 | GRAPH, CALC, STORE, RECALL, SET UP | `spreadsheet_flow_test`, `spreadsheet_test` |
| SS-127…SS-134 | integrazioni, formati, registro, limiti | `spreadsheet_flow_test`, `spreadsheet_test`, `architecture_test`, `fuzz_*` |
| SS-135…SS-138 | voci scoperte durante lo sviluppo | `spreadsheet_flow_test`, `spreadsheet_test` |

**138/138** voci fatte; ogni caso citato nella colonna dei test dell'analisi è
una funzione dei sorgenti dei test (controllato con uno script). Gli esempi
X1–X12 del manuale danno i valori stampati.

## 4. Decisioni prese durante lo sviluppo

| # | Decisione |
|---|---|
| Q30 | il valore di una cella è quello con 12 cifre significative quando dista meno di 4 unità dell'ultimo bit (0,1 + 0,2 = 0,3; sin 30 = 0,5) |
| Q22 | i colori dei singoli dati in una sezione comune nuova `0x0002`: la `0x0101` di Statistics non cambia e i firmware vecchi la leggono |
| Q12 | codifica compatta (interi in 2 byte, errori in 1, niente valore se manca il posto): un foglio pieno di 25 974 celle sta ancora nel record da 512 KB |
| SS-138 | GRAPH, CALC, STORE, SEQ, CSV SAVE·AS e una costante che cita celle aspettano la fine del ricalcolo in corso |
| — | JUMP torna alla barra principale; RECALCS a mano conta come modifica del file (i valori ricalcolati si salvano) |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | nucleo (`fuzz_sheet`) | un testo, una formula o una condizione con un carattere di controllo o UTF-8 spezzato si accettava, ma il file salvato non si rileggeva | rifiutato all'immissione (Syntax ERROR) | `textOnlyQuoted`, fixture `fuzz_sheet_text_{1,2}.bin` |
| E2 | lessico (`fuzz_sheet`) | scrivendo `cell_b1` (un nome interno) si otteneva un riferimento, e COPY lo riscriveva come `C?` | i nomi interni non si possono scrivere; `_` fuori da un nome è Syntax ERROR | `gluedReferences`, fixture `fuzz_sheet_name_1.bin` |
| E3 | controller (rilettura) | durante un ricalcolo lungo GRAPH, CALC, STORE, SEQ, CSV e le costanti con riferimenti leggevano valori vecchi | si aspetta la fine del ricalcolo (SS-138) | `waitRecalc` |
| E4 | record (misura dei tempi) | un foglio pieno (25 974 celle) superava il limite del record: Memory ERROR dove la Base lo accettava | codifica compatta (Q12) | `sectionV2`, `largeSheet`, `editCancel` |
| E5 | `fuzz_sheetui` (harness) | il comando che scrive 400 celle da fuori non segnava il foglio «da salvare»: «FILE DIVERSO» | l'harness lo segna e non scrive durante un salvataggio | fixture `fuzz_sheetui_unsaved_1.bin` |

Corretti anche, prima del cancello: la barra restava nel sottomenu dopo un
Range ERROR di INSERT; i numeri di nove caratteri toccavano il bordo della
cella; l'avviso di Auto Save era più lungo dello schermo.

## 6. Tempi

Sul PC (profilo Plus, `-O2`), con passi di 200 unità:

| Lavoro | Tempo | Passo più lungo |
|---|---|---|
| ricalcolo di una catena A1:A999 | 2,0 ms | 0,4 ms |
| ricalcolo di 12 987 formule su 25 974 celle | 45 ms | 0,9 ms |
| 100 `CellSum` su 12 987 celle | 108 ms | 5,1 ms (0,4 ms per unità) |
| DELETE di due righe su 25 974 celle | 8,6 ms, più 2,2 ms per applicare | 0,7 ms |
| FORMAT di tutto il foglio | 4,3 ms, più 5,3 ms per applicare | 0,1 ms |
| CSV SAVE e LOAD di 997 × 26 | 5,8 e 7,4 ms | 1,9 ms |

Nel firmware ogni passo si ferma anche dopo 25 ms: la tastiera resta pronta. Sul
Cortex-M33 i tempi sono da misurare (HW-517, HW-527).

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **105/105**: `spreadsheet_test` 10 944 controlli, `spreadsheet_flow_test` 1 864, `architecture_test` 4 126, `spreadsheet_reference_py` |
| CTest Pico 2 W | **55/55** (`architecture_test` 2 731, 23 modalità) |
| ASan + UBSan, TSan | Plus 105/105, Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto |
| Riferimento Python | `tests/spreadsheet_reference.py --check`: Python puro, stesso risultato con 3.11, 3.12 e 3.13 |
| Fuzzing (≥ 300 s, senza artefatti) | `fuzz_sheet` 315 045 esecuzioni (321 s), `fuzz_sheetui` nuovo 13 856 (315 s), `fuzz_modes` 4 453 321 (304 s), `fuzz_ui` 11 321 (303 s), `fuzz_workspace` 1 723 935 (303 s), `fuzz_typedfile` 65 827 735 (307 s), `fuzz_eactivity` 2 123 (310 s) e 4 381 066 sui soli documenti (306 s), `fuzz_csv` 1 900 904 (306 s), `fuzz_geometry` 121 950 (302 s), `fuzz_expr` 347 621 (303 s), `fuzz_stats` 1 547 625 (310 s) |
| Simulatore Plus | **418 identiche** a `docs/screenshots`: 376 identiche alla v1.28.0, **36 nuove** (399–434), 6 rifatte per un cambiamento voluto: 105 e 351 MEMORY con S-SHEET; 128 menu senza il triangolo di Spreadsheet; 129 e 130 Spreadsheet alla parità, con `base_v117.txt` adattato; 295 la versione |
| Simulatore Pico 2 W | 417 schermate, simulatori compilati da `8ea7717` e da questo codice: 416 identiche, la 295 cambia solo nella cifra della versione |
| Ritorno alla v1.28.0 | un record della v1.29.0 letto e riscritto dal codice di `8ea7717` e riletto dalla v1.29.0: foglio, formati e colori dei dati uguali |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 239 720 B** (`__flash_binary_end` = `0x1040B168`), +158 440 B sulla v1.28.0 (4 081 280 B); UF2 8 480 256 B | **1 957 784 B**, come la v1.28.0; UF2 3 916 288 B |
| Budget del 90 % (14 141 030 B) | restano **9 901 310 B** | — |
| RAM statica | 318 112 B, +832 B | invariata (307 404 B) |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; i più grandi nuovi `loadSheet` **1 776 B**, `CellSource::load` **1 624 B**, `MemoryApp::draw` **1 592 B** (con la voce S-SHEET) | invariati |
| Confronto con la v1.28.0 | — | **4 byte** diversi, la cifra della versione nelle quattro stringhe; **6 119 simboli agli stessi indirizzi** |
| Warning del compilatore | nessuno | nessuno |

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 138/138 |
| Test su entrambi i profili, anche con ASan/UBSan e TSan | Plus 105/105, Pico 2 W 55/55 |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 399 | sì, con 6 rifatte per un cambiamento voluto |
| Plus sotto il 90 % della partizione | sì: 4 239 720 B su 14 141 030 B |
| Pico 2 W congelato (immagine, simboli, schermate, 23 modalità) | sì |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-507…HW-528 da fare) |

## 10. Non fatto

- Un foglio vicino al massimo (448 KB) insieme a liste e matrici piene può superare
  i 512 KB del record: il firmware avvisa, come nelle versioni precedenti, e il
  foglio resta nel suo file sulla scheda.
- Prove su hardware (HW-507…HW-528): nessuna; in particolare i confronti con una
  fx-CG50 delle voci V1–V11 e i tempi sul Cortex-M33 (HW-517, HW-527).
- Lo scambio di fogli con la fx-CG50 (`.g3m`): formati propri del progetto (D3).
- PR verso `main`, tag e release `v1.29.0` (e il tag `v1.28.0`): in attesa della
  conferma del proprietario.
