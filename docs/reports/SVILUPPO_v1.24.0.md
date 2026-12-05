# Sviluppo della v1.24.0 — niente più migrazioni nella flash interna, Recursion alla parità

Solo **Pimoroni Pico Plus 2 W**. Due parti:

- **A.** il firmware non contiene più le **migrazioni dalla flash interna**
  (copia del LittleFS della v1.9.0–v1.22.1 sulla microSD, importazione del
  record della v1.8.0, schermata SYSTEM › FLASH) né i **soffitti** che ne
  derivavano: l'unico limite è il budget del 90 % della partizione
  (14 141 030 B). Chi salta la v1.23.0 vede un **avviso in sola lettura** a ogni
  avvio e non perde nulla, purché passi poi dalla v1.23.0;
- **B.** **Recursion** arriva alla parità con le sezioni 5-45…5-49 del
  manuale fx-CG50 (v3.60) e diventa **Available**: tutte le voci RC-01…RC-39
  dell'analisi.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.24.0.md](ANALISI_FONTI_v1.24.0.md) (inventario A1–A23,
fase 1, tabella di parità RC-01…RC-39, formati, convergenza, D1–D14). Il
**Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.23.0
salvo la versione e la data. **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.24.0.md](../HARDWARE_TEST_v1.24.0.md) (HW-392…HW-416).

## 1. Git

| Passo | Commit |
|---|---|
| Base | `main` = `1b280ee` (v1.23.0, merge della PR #7); riferimenti «della v1.23.0» costruiti da `1b280ee` in un worktree separato; gli script del simulatore della v1.22.1 da `0c84348` |
| Branch di lavoro | `ccr-5c1a4710-kf17x9` |
| Fase 0 | `b2aebf7` analisi delle fonti |
| Fase 1 | `9e4201a` controllo in sola lettura della flash delle versioni ≤ v1.22.1, avviso, `old_flash_test` |
| Fase 2 | `e079026` migrazioni tolte, servizio `OLDFLASH`, nessun soffitto, `fuzz_oldflash`, `storage_v124.txt` |
| Fase 3 | `899c779` Recursion alla parità, `recursion_test`, `recursion_flow_test`, riferimento Python, `fuzz_recursion`, schermate 297–317 |
| Fase 4 | `5739787` cancello: test dei due profili anche con ASan/UBSan e TSan, fuzzing, simulatore, build, relay; `BUILD_STATUS.md`, `TESTING.md` |
| Fase 5 | `VERSION` 1.24.0, schermata 295 rifatta (versione), documentazione e note di rilascio (il commit che contiene questo rapporto) |

## 2. Che cosa cambia

| Modulo | v1.23.0 | v1.24.0 (Plus) | Dove |
|---|---|---|---|
| Avvio | importa il record della v1.8.0 se manca quello nuovo; crea la migrazione del LittleFS | controllo **in sola lettura** del superblocco a 0x401000 e del record della v1.8.0 (solo se manca il record nuovo); avviso a tutto schermo in SYSTEM; con un workspace della v1.8.0 non importato il record non si scrive | `src/firmware.cpp`, `src/old_flash.cpp`, `include/old_flash.hpp` |
| SYSTEM | F3 FLASH; DIAG FLS rimandata finché 0xEFC000 è del LittleFS vecchio; riga INT della migrazione | niente F3 (come sul Pico 2 W); **FLS sempre**; riga INT del controllo («flash ≤ v1.22.1 (sola lettura): …») | `src/apps/system_app.cpp` |
| eActivity | `[FLASHOLD]` | invariato (vista della SD; `RootedFileSystem` in `src/rooted_fs.cpp`) | `src/apps/eactivity_app.cpp`, `src/rooted_fs.cpp` |
| Record | codec della sezione `0x0001` | sezione `0x0001` conservata e riscritta byte per byte; sezione `0x0107` (Recursion) **v2** (la v1 si legge) | `src/workspace_sections.cpp` |
| Recursion | Base (an+1/an+2 di an, Σan, G-PLT, WEB) | parità 5-45…5-49 (§3) | `src/recursion.cpp`, `include/recursion.hpp`, `src/apps/recursion_app.cpp`, `include/apps.hpp` |
| Run-Matrix | VARS › RECURSION: an+1, an, n e le variabili | FORMULA (9 termini e n), RANGE, Result; `"…"→bn+1` memorizza la formula | `src/apps/run_matrix_app.cpp`, `src/run_matrix.cpp`, `src/workspace.cpp` (`setRecursionTerm`, `rec_result`), `src/expression.cpp`, `src/calc_library.cpp` |
| File | `.pcrecur` v1 | **v2** (i v1 si aprono) | `src/typed_files.cpp`, `src/recursion.cpp` |
| Piattaforma | `legacyFileFlash()`, `legacySuperblockFlash()` scrivibili | un'unica finestra **in sola lettura** di 8 KiB (`oldFlashSuperblock()`) | `include/app.hpp`, `src/platform/*/board_*.cpp` |
| Build | soffitti 0x3E0000 e 0x401000 (bloccanti), servizio `FLASHMIG`, `lfs.c` con `LFS_READONLY` | **nessun soffitto** (righe informative), servizio `OLDFLASH`; LittleFS fuori dal firmware della Plus; la mappa non deve contenere `lfs_`, `LittleFsFileSystem`, `LegacyFs`, `2fx4fmig` | `cmake/fxai_board.cmake`, `cmake/check_firmware_size.cmake`, `cmake/fxai_sources.cmake`, `include/board_config.hpp` |
| Registro | Recursion Base | Recursion **Available** (servizi `StepTask`, `Graph2D`, `GraphCore`, `Hardware`; dati `Graph`, `Recursion`) | `src/app_registry.cpp` |

Tolti: `src/flash_migration.cpp`, `src/legacy_fs.cpp`,
`src/apps/flash_migration_view.cpp` e i loro test
(`flash_migration_test`, `flash_migration_v1221_test`,
`legacy_readonly_test`, `fuzz_migration`).

## 3. Recursion: copertura RC-01…RC-39

Tutte le **39** voci della tabella di parità (ANALISI §4) sono coperte; una
(RC-22, giudizio della ragnatela) è un'estensione dichiarata, una (RC-32,
G-Solve) è «non previsto» dal manuale e verificata come tale.

| Voci | Che cosa | Test |
|---|---|---|
| RC-01…RC-06 | TYPE (an, an+1, an+2), tre successioni, formule separate per tipo, n.an·· per tipo (an+2 su due pagine), Syntax ERROR per i termini non ammessi | `recursion_test` (formule), `recursion_flow_test` (formulas), riferimento Python |
| RC-07, RC-08 | SEL+S (SELECT, STYLE, COLOR), DELETE con conferma | `recursion_flow_test` (selectStyle) |
| RC-09…RC-11 | SET: Start < End ≤ 999 (Range ERROR), origine a0/a1, termini iniziali per tipo, anStr…cnStr | `recursion_test` (validate), `recursion_flow_test` (set) |
| RC-12…RC-16 | ΣDisplay nel SET UP, tabella a passi con le colonne Σ, AC = Break con le righe fatte, cursore e valore della cella, FORMULA, DEL | `recursion_test` (20 casi del riferimento, 1 242 righe), `recursion_flow_test` (tableGraph, breakSigmaDual) |
| RC-17…RC-19 | PHASE con due e tre successioni e con le somme | `recursion_flow_test` |
| RC-20…RC-23 | WEB-GPH solo per an+1 = f(an), linee a passi con EXE, ↑↓, giudizio (estensione), stile solo con Draw Type Connect | `recursion_test` (12 ragnatele del riferimento: convergenza, divergenza, cicli di periodo 2 e 4, indeterminato), `recursion_flow_test` (web) |
| RC-24…RC-31 | GPH-CON e GPH-PLT con stili e colori (an / Σan), EXIT e G⇔T, V-WIN, TRACE, ZOOM (BOX, FACTOR, IN, OUT, AUTO, ORIG, + −), SKETCH, pan, Dual Screen T+G | `recursion_flow_test` |
| RC-32 | G-Solve non previsto: F5 nel grafico non fa nulla | `recursion_flow_test` |
| RC-33…RC-35 | VARS › RECURSION › FORMULA, RANGE, Result (Memory ERROR senza tabella) | `recursion_test` (vars) |
| RC-36, RC-37 | errori con il termine n, oltre 1E100, Memory ERROR; limiti | `recursion_test`, `fuzz_recursion` |
| RC-38 | `.pcrecur` v2, v1 letti, più nuovi rifiutati | `recursion_test` (file v1 e v2), `fuzz_recursion`, `fuzz_typedfile` |
| RC-39 | sezione `0x0107` v2, migrazione v1 → v2, ritorno alla v1.23.0 (sezione conservata) | `recursion_test` (record, con il codec della v1.23.0 emulato), `fuzz_modes`, `fuzz_workspace` |

Il piano dell'analisi metteva VARS › RECURSION in `run_matrix_test`: è in
`recursion_test`, che si compila solo con Recursion (Plus).

## 4. Decisioni prese durante lo sviluppo

| # | Decisione |
|---|---|
| D15 | Dual Screen T+G con il grafico **in alto** e la tabella **in basso**: è lo schermo diviso comune di Graph e Table della PicoCalc (`graphview::Pane::Main`, `graphgeo::SubTop`); l'analisi (RC-31) diceva per errore «a sinistra e a destra» |
| D16 | Il «=» evidenziato nel colore della successione segna la selezione, come in Graph (bianco su colore) |
| D17 | WEB: due linee per termine, al massimo 2·(End − Start); il giudizio parte dopo l'ultima linea, a passi (`step::Runner` 200 iterazioni per passo, AC lo interrompe) |
| D18 | ZOOM AUTO del WEB usa i valori della successione e anStr su **entrambi** gli assi (y = x resta la diagonale) |
| D19 | VARS › RECURSION › FORMULA: `"…"→an+1` scrive `modeVars.recFormula` (condivisa con la v1.23.0, i programmi e DrawR), gli altri termini lo stato della sezione v2 |
| D20 | Con un workspace della v1.8.0 non importato la v1.24.0 non scrive il record (salvataggi sospesi, come con la memoria piena), così la v1.23.0 può ancora importarlo |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | fase 2, avvio con un workspace della v1.8.0 non importato | la v1.23.0 importa il record della v1.8.0 **solo se il record nuovo manca**: il primo autosalvataggio della v1.24.0 avrebbe reso impossibile l'importazione | record non scritto finché il workspace della v1.8.0 c'è (D20); l'avviso lo dice | `old_flash_test`, `board_profile_test` |
| E2 | schermata 296 (avviso) | il font piccolo non ha il glifo «≤» (usciva «???») e il titolo nella barra era troncato | il testo con «≤» nel font medio (che ha il glifo), le righe in piccolo senza «≤», titolo «SYSTEM / AVVISO» | simulatore (296) |
| E3 | `recursion_app.cpp` (barre dei tipi) | i menu della lista erano nell'ordine an, an+1, an+2, ma l'indice è `rec::typeIndex` (An1 = 0, An2 = 1, An = 2): con an+1 compariva il menu di inserimento di an | barre nell'ordine dell'indice, con un commento | `recursion_flow_test` (formulas) |
| E4 | `recursion.cpp` (scansione dei nomi) | una cifra prima di `rec_` («0.5rec_an») veniva presa come parte del nome: `webCheck`, `usedSequences` e i controlli delle formule non vedevano il termine | scansione da `rec_` fino alla fine del nome, senza guardare il carattere prima | `recursion_test` (0.5rec_an, 2rec_bn…) |
| E5 | `RecursionApp::key` | dopo un Syntax ERROR nella formula restava la barra di inserimento al posto di quella della lista | la barra della lista si rimette anche quando l'errore esce dal modale (`try`/`catch`) | `recursion_flow_test` (formulas) |
| E6 | grafico di Recursion | il puntatore di ZOOM BOX o SKETCH restava attivo dopo un'altra azione dei menu | ogni azione toglie il puntatore | `recursion_flow_test` (tableGraph) |
| E7 | ZOOM AUTO del WEB | usava solo i valori della successione sull'asse y: la ragnatela usciva dalla finestra | stessi limiti sui due assi (D18) | simulatore (306–307) |
| E8 | lista delle formule | il riquadro colorato del «=» era a una posizione fissa (10 px per carattere): con «an=» copriva il segno, con «an+1=» stava dopo | larghezze misurate con il font, «=» bianco sul colore come in Graph | simulatore (297, 313, 315) |
| E9 | `fuzz_recursion` (harness) | confrontava la tabella a passi con quella in un colpo solo anche con Ran# nella formula: falso «tabella diversa» | il confronto salta le formule con i numeri casuali | `tests/fixtures/fuzz/fuzz_recursion_random` (nel corpus di `run_fuzz.sh`) |
| E10 | `architecture_test` sul Pico 2 W | leggeva `ws.setRecursionTerm` dentro `#if FXAI_MODE_RECURSION` di `run_matrix.cpp` (file comune) come un accesso del Pico 2 W | `FXAI_MODE_RECURSION` nella tabella delle opzioni della build: il ramo spento non conta | `architecture_test` (due profili) |

## 6. Flash interna: verifiche

| Caso | Test |
|---|---|
| flash reale della v1.22.1 non migrata (scritta con `LittleFsFileSystem`) → avviso, flash identica byte per byte dopo avvio, DIAG e salvataggi | `old_flash_test` |
| flash migrata dalla v1.23.0 (superblocco cancellato, sezione `0x0001`) → nessun avviso; la sezione resta byte per byte | `old_flash_test` (§6) |
| flash vuota; superblocco con dati non LittleFS; record della v1.8.0 con e senza record nuovo; regioni coperte dall'immagine → «controllo non attivo» | `old_flash_test`, `board_profile_test` |
| DIAG FLS sempre, superblocco vecchio non toccato | `system_diag_test` |
| nessun simbolo delle migrazioni né di LittleFS nella mappa della Plus | controllo della build (`check_firmware_size.cmake`), `architecture_test` |
| superblocco e record vecchi arbitrari, mai scritti | `fuzz_oldflash` |

## 7. Test, fuzzing, simulatore

| Prova | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest | **87/87**: 82 suite C++, **40 984** controlli (senza `mem_pools_smoke`); nuove `old_flash_test` (77), `recursion_test` (143), `recursion_flow_test` (106), `recursion_reference_py`; `architecture_test` 3 822 | **55/55**: 54 suite, **16 990** controlli; `architecture_test` 2 672, verde con le **23 modalità** |
| ASan + UBSan bloccante | **87/87** | **55/55** |
| ThreadSanitizer | superato | superato |
| Fuzzing, ≥ 300 s per harness nuovo o toccato, sul codice finale | `fuzz_recursion` 160 390 esecuzioni (311 s), `fuzz_oldflash` 337 297 (302 s), `fuzz_modes` 919 157 (306 s), `fuzz_workspace` 1 453 688 (304 s), `fuzz_typedfile` 86 902 952 (305 s), `fuzz_expr` 548 796 (309 s), `fuzz_ui` 16 233 (321 s), `fuzz_eactivity` 3 809 (312 s), `fuzz_eactivity_docs` 4 470 536 (303 s): **0 crash, 0 timeout, 0 artefatti** (il primo giro di `fuzz_recursion` aveva trovato E9) | — |
| Simulatore | **301 identiche** a `docs/screenshots` con `VERSION` 1.24.0: 274 identiche alla v1.23.0, 22 nuove (296 l'avviso, 297–317 Recursion), 5 rifatte per un cambiamento voluto (128 e 133–135: Recursion alla parità; 295: «Dati salvati» del record senza la sezione della copia e la versione 1.24.0); tolte 284–287, 289 e 290 | **273/273** schermate degli script della v1.22.1 identiche alla v1.23.0 (simulatori compilati da `1b280ee` e da questo codice) |
| Relay AI | 15/15 | — |

Gli harness eseguiti sono quelli nuovi (`fuzz_recursion`, `fuzz_oldflash`) e
quelli i cui sorgenti o il cui codice sotto prova sono cambiati: `fuzz_modes`
(sezione `0x0107` v2 a giro completo), `fuzz_workspace` e
`fuzz_typedfile` (record e `.pcrecur` v2), `fuzz_expr` (nomi `rec_*` e la
collezione `rec_result` nel valutatore), `fuzz_ui`, `fuzz_eactivity` e `fuzz_eactivity_docs` (registro, SYSTEM
senza F3, avvio, `[FLASHOLD]` spostato in `rooted_fs.cpp`).

## 8. Firmware e memoria

Build pulite (`scripts/build.sh --clean`, `VERSION` 1.24.0), nessun warning del
compilatore; dettagli in [BUILD_STATUS.md](../BUILD_STATUS.md).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **3 777 160 B** (v1.23.0: 3 774 408 B, **+2 752 B**: −LittleFS, lettore, migrazione e schermata FLASH; +Recursion completa e controllo `OLDFLASH`) | 1 957 784 B, come la v1.23.0 |
| Budget del 90 % (14 141 030 B) | restano **10 363 870 B**; **nessun soffitto** | — |
| Righe informative (non bloccanti) | controllo del record della v1.8.0 attivo per altri 286 072 B, del superblocco del LittleFS per altri 421 240 B | — |
| Mappa del linker | 10 voci vietate (LittleFS, `LegacyFs`, `2fx4fmig`, oggetti della migrazione), nessuna nell'immagine | 230 voci escluse, nessuna nell'immagine; 6 119 simboli agli stessi indirizzi della v1.23.0 |
| Differenze dalla v1.23.0 | — | 4 byte: «1.23.0» → «1.24.0» in quattro stringhe (data uguale, stesso giorno); con `VERSION` 1.23.0 SHA-256 identico |
| RAM statica / heap SRAM | `__end__` 0x2004CDF0 (+148 B) / 176 656 B | invariati (0x2004A8CC / 186 164 B) |
| Stack | massimo invariato 2 080 B (`FolderSource::poll`); Recursion al massimo 968 B (`RecursionApp::key`) | invariato |

## 9. Cancello

| Voce del cancello | Esito |
|---|---|
| `tests/run_host_tests.sh` sui due profili | Plus 87/87, Pico 2 W 55/55 |
| … con `--sanitize` (ASan + UBSan bloccante) | Plus 87/87, Pico 2 W 55/55, nessun rapporto dei sanitizer |
| … con `--tsan` | superato sui due profili |
| `architecture_test` sul Pico 2 W con le 23 modalità | verde (2 672 controlli; E10) |
| Fuzzing ≥ 300 s per ogni harness nuovo o toccato | 9 giri da 302–321 s, 0 artefatti (§7) |
| `tools/sim_compare.py`: schermate vecchie identiche, nuove dalla 296/297 | 301 identiche: 274 come la v1.23.0, 22 nuove (296–317), 5 rifatte per un cambiamento voluto (128, 133–135, 295) |
| Pico 2 W: 273 schermate identiche alla v1.23.0 | 273/273 |
| Build pulite delle due schede senza warning | nessun warning del compilatore |
| Plus nel budget del 90 % | 3 777 160 B ≤ 14 141 030 B: restano **10 363 870 B**; nessun soffitto |
| Pico 2 W identico alla v1.23.0 salvo versione e data | 4 byte («1.23.0» → «1.24.0» in quattro stringhe); 6 119 simboli agli stessi indirizzi; con `VERSION` 1.23.0 lo stesso SHA-256 |
| Relay AI | 15/15 |
| RC-01…RC-39 | **39/39** coperte (§3) |
| Prove su hardware | **nessuna**: HW-392…HW-416 da eseguire |
