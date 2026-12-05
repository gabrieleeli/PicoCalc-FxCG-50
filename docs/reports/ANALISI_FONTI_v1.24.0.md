# Analisi delle fonti — v1.24.0: niente più migrazioni nella flash interna e Recursion alla parità

Scritto **prima** del codice della v1.24.0 (fase 0). Obiettivo della
versione, **solo sulla Pimoroni Pico Plus 2 W**, in due parti:

- **A.** togliere dal firmware le migrazioni dalla flash interna (copia del
  LittleFS della v1.9.0…v1.22.1 sulla microSD, import del record della
  v1.8.0) e i **soffitti** che ne derivano, così l'immagine può crescere fino
  al budget del 90 % della partizione (**14 141 030 B**) invece di fermarsi a
  0x3E0000;
- **B.** portare **Recursion** alla parità completa con le sezioni
  **5-45…5-49** del manuale fx-CG50 (v3.60): la modalità diventa
  **Available** (niente più triangolo ambra).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.23.0
salvo versione e data, simboli agli stessi indirizzi, 273 schermate identiche,
`architecture_test` verde con le 23 modalità. Ogni modifica ai file comuni è
dietro `FXAI_BOARD_PICO_PLUS_2W` (con il codice di prima nel ramo `#else`) o
in file compilati solo per la Plus.

Dyna Graph, prevista come prossima, diventa la **v1.25.0** (tabelle di
CONTINUE.md e ROADMAP.md aggiornate nella fase 5).

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; un test per voce; schermate nuove da
**296**; prove su hardware da **HW-392**; nessuna voce dichiarata provata su
hardware senza prova fisica; cancello completo (due profili, ASan/UBSan, TSan,
fuzzing ≥ 300 s per harness nuovo o toccato, simulatore, firmware delle due
schede, relay). Le scelte tecniche hanno una risposta scritta qui (§9).

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `1b280ee` (v1.23.0, merge della PR #7) | punto di partenza; build di riferimento delle due schede in un worktree separato (Plus 3 774 408 B, Pico 2 W 1 957 784 B, come BUILD_STATUS v1.23.0) |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/RECURSION.md, docs/STORAGE.md, docs/BUILD_STATUS.md, ANALISI_FONTI e SVILUPPO v1.23.0 | regole, mappa della flash v1.23.0 e v1.9.0–v1.22.1, numeri del cancello precedente |
| 3 | `cmake/fxai_board.cmake`, `cmake/check_firmware_size.cmake`, `cmake/fxai_sources.cmake`, `include/board_config.hpp` | `FXAI_IMAGE_CEILINGS`, `FXAI_LEGACY_*`, servizio `FLASHMIG`, LittleFS con `LFS_READONLY` |
| 4 | `src/recursion.cpp`, `include/recursion.hpp`, `src/apps/recursion_app.cpp`, test di Recursion (`base_modes_test`, `base_flow_test`, `workspace_v117_test`, `apps_init_test`, `architecture_test`, `fuzz_modes`), `tests/sim/base_v117.txt` (schermate 133–135) | la Base della v1.17.0 da portare alla parità |
| 5 | Manuale fx-CG50 v3.60 (PDF ufficiale, letto come **descrizione del comportamento**: nessun testo, codice o grafica copiati oltre ai nomi dei comandi e dei messaggi) | §5-45…5-49 (Recursion), 1-37 (ΣDisplay), 1-15/1-16 (VARS › RECURSION), 5-9 (pan), 5-37 (Dual Screen), 8-20/8-21 (DispR-Tbl, DrawR-Con/Plt, DrawRΣ-Con/Plt, DrawWeb, PlotPhase), 8-32/8-34 (stili, colori, comandi di Recursion nei programmi), α-3/α-4 (errori: Range ERROR con Start ≥ End) |
| 6 | Mappa del linker della build di riferimento (`tools/map_sizes.py`) | byte del codice delle migrazioni (§2.3) |

## 2. Parte A — inventario di ciò che esiste solo per le migrazioni

### 2.1 Che cosa fa oggi la v1.23.0 all'avvio (Plus)

1. Se il record nuovo (0xEFF000) manca, **importa il record della v1.8.0** a
   0x3E0000 (128 KiB, A/B) e mostra «Dati della v1.8.0 importati»
   (`Firmware::boot`, `board::legacyStorageFlash()`).
2. Monta in **sola lettura** il LittleFS della v1.9.0…v1.22.1 a 0x401000
   (2 812 blocchi da 4 KiB fino a 0xEFCFFF) con `src/legacy_fs.cpp`
   (`lfs.c` compilato con `LFS_READONLY`); se trova file e la microSD è
   inserita, li copia (`src/flash_migration.cpp`) e alla fine **cancella i due
   blocchi del superblocco** (0x401000–0x402FFF) e scrive nel record la
   sezione `0x0001` «Archivio» (`ArchiveState`: `migrated`, conteggi,
   `snapshot`, `listCrc`).
3. SYSTEM ha **F3 FLASH** (`src/apps/flash_migration_view.cpp`) e DIAG fa la
   prova FLS sul settore 0xEFC000 (ultimo blocco del LittleFS vecchio) **solo
   a migrazione finita** («FLS prova rimandata…»).
4. eActivity mostra alla radice le voci **`[FLASHOLD]`…`[FLASHOL9]`**: la
   copia completa della flash fatta dai conflitti, aperta come radice
   (`RootedFileSystem`, documenti con le loro immagini).
5. CMake blocca l'immagine sotto due **soffitti**: 0x3E0000 (record della
   v1.8.0) e 0x401000 (LittleFS); `board_config.hpp` li verifica con
   `static_assert`.

### 2.2 Inventario e decisione per ogni elemento

| # | Elemento | Dove | Decisione | Motivo |
|---|---|---|---|---|
| A1 | Lettore LittleFS in sola lettura | `src/legacy_fs.cpp`, `include/legacy_fs.hpp` | **togliere** | serve solo alla copia |
| A2 | Migrazione dei file | `src/flash_migration.cpp`, `include/flash_migration.hpp` | **togliere**; `RootedFileSystem`/`makeRooted` (A9) **spostati** in `src/rooted_fs.cpp` | la copia la fa la v1.23.0 |
| A3 | Schermata SYSTEM › F3 FLASH | `src/apps/flash_migration_view.cpp`, `system_app.cpp` | **togliere** (F3 vuoto come sul Pico 2 W) | non c'è più nulla da copiare |
| A4 | LittleFS nel firmware della Plus | `lfs.c`, `lfs_util.c` con `LFS_READONLY` (`fxai_sources.cmake`) | **togliere** dal firmware della Plus; restano nel firmware del Pico 2 W (il suo archivio) e nelle build host (i test e il simulatore scrivono le flash della v1.22.1 con `flash_fs.cpp`) | nessun `lfs_*` nella mappa (controllo nuovo, A15) |
| A5 | Import del record della v1.8.0 | `Firmware::boot`, `board::legacyStorageFlash()` | **togliere sulla Plus** (ramo `#else` invariato per il Pico 2 W); sostituito dal controllo in sola lettura della fase 1 | lettura di 0x3E0000 impossibile quando l'immagine ci arriva |
| A6 | Servizio `FLASHMIG` | `fxai_sources.cmake`, `features.hpp`, `app_registry.cpp`, `architecture_test` | **togliere**; nuovo servizio **`OLDFLASH`** (solo Plus, simbolo `2fx8oldflash`) con il controllo della fase 1 e la vista `[FLASHOLD]` | 23 modalità invariate; il Pico 2 W esclude anche `OLDFLASH` |
| A7 | DIAG FLS «rimandata» | `system_app.cpp` | **togliere la condizione**: FLS scrive sempre 0xEFC000 | regola fissa della richiesta |
| A8 | Riga `INT` di DIAG (`fmig::diagLines`) | `system_app.cpp` | **sostituire** con la riga del controllo della fase 1 (sola lettura: nessun dato / dati non copiati / controllo non attivo) | resta un'indicazione utile senza codice di copia |
| A9 | Voci eActivity `[FLASHOLD]` | `eactivity_app.cpp`, `app_manager.cpp` (`setFileRoot`, `rootedFiles`), `widgets.cpp` (`userFiles`) | **semplificare**: restano (dipendono solo da `PICOCALC/FLASHOL?/EACT` sulla SD, non dallo stato della migrazione); `RootedFileSystem` in `src/rooted_fs.cpp` | regola fissa: i file già copiati, `FLASHOLD` compresa, restano apribili con le loro immagini; schermate 291–294 identiche |
| A10 | Sezione `0x0001` «Archivio» del record | `workspace_sections.cpp`, `ArchiveState` in `workspace.hpp` | **togliere il codec**: la sezione diventa una sezione sconosciuta **conservata e riscritta byte per byte** (meccanismo del record v12); il controllo della fase 1 ne legge solo i primi campi (D6) | ritorno alla v1.23.0 con la sezione intatta |
| A11 | Riferimenti aggiustati dopo i conflitti (`adjustReferences`) | `flash_migration.cpp` | **togliere** | fatto una volta dalla v1.23.0 |
| A12 | `Context::migration`, `Context::saveRecord`, `Firmware::pollMigration`, `migration_` | `app.hpp`, `firmware.hpp/.cpp` | **togliere** (solo Plus) | |
| A13 | `Platform::legacyFileFlash()`, `legacySuperblockFlash()` (superblocco **scrivibile**), modello host scrivibile | `app.hpp`, `board_*.hpp/.cpp` | **sostituire** con un'unica finestra **in sola lettura** di 8 KiB a 0x401000 (`oldFlashSuperblock()`); nessuna regione scrivibile fuori da record, diag e BTstack | il firmware non scrive più nell'area vecchia |
| A14 | `FXAI_IMAGE_CEILINGS`, `FXAI_LEGACY_FS_SIZE`, `FXAI_LEGACY_V180_RECORD_OFFSET`, controllo dei soffitti | `fxai_board.cmake`, `check_firmware_size.cmake`, `CMakeLists.txt` | **togliere** i soffitti delle due schede; il ciclo generico di `check_firmware_size.cmake` resta con l'elenco vuoto; una riga **informativa** (non bloccante) dice fin dove il controllo della fase 1 è attivo | budget 90 % unico limite |
| A15 | Mappa del linker | `check_firmware_size.cmake` | **aggiungere**: nella Plus nessun `lfs_*`, `LittleFsFileSystem`, `LegacyFs`, `2fx4fmig`, `flash_migration`, `legacy_fs` | richiesta della fase 2 |
| A16 | `static_assert` e costanti `kLegacyFsSize`, `kLegacyRecordCeiling` | `board_config.hpp` | **togliere** (Plus); restano `kLegacyFsOffset` (0x401000), `kLegacyFsSuperblockBytes` (8 KiB), `kLegacyRecordOffset/Size` (0x3E0000, 128 KiB) per il controllo in sola lettura | |
| A17 | Test `flash_migration_test`, `flash_migration_v1221_test`, `legacy_readonly_test` | `tests/` | **togliere** | provano codice tolto |
| A18 | `storage_split_test` | `tests/` | **tenere** (non è migrazione: SD contro record) e spostarlo nell'elenco della Plus | |
| A19 | `board_profile_test` (geometria del LittleFS, soffitti, import v1.8.0 della Plus) | `tests/` | **aggiornare**: niente soffitti, finestra di 8 KiB in sola lettura, import della v1.8.0 provato solo sul Pico 2 W | |
| A20 | `system_diag_test` (FLS rimandata) | `tests/` | **aggiornare**: FLS sempre, riga `INT` nuova | |
| A21 | `fuzz_migration` | `tools/fuzz/` | **togliere**; nuovo `fuzz_oldflash` (superblocco e record vecchi arbitrari, mai scritti) | |
| A22 | Comandi del simulatore `flashcopy`, `flashdir`, `slow` | `simulator.cpp` | **tenere** (solo host): `flashcopy`/`flashdir` scrivono la flash simulata della v1.22.1 per la schermata dell'avviso | |
| A23 | Script `tests/sim/storage_v123.txt` (284–295) | `tests/sim/` | **sostituire** con `storage_v124.txt`: tolte 284–287 e 289–290 (migrazione); **identiche** 288 (modalità senza SD) e 291–294 (`[FLASHOLD]`, la SD preparata con `sdcopy`); **295** rigenerata (contiene il numero di versione) | §7 |

### 2.3 Byte del codice delle migrazioni (build di riferimento v1.23.0, Plus)

| Oggetto | Flash (B) |
|---|---:|
| `src/flash_migration.cpp.o` | 21 300 |
| `src/apps/flash_migration_view.cpp.o` | 8 058 |
| `third_party/littlefs/lfs.c.o` (`LFS_READONLY`) | 5 238 |
| `src/legacy_fs.cpp.o` | 2 328 |
| **Totale dei file tolti interi** | **36 924** |

A questi si aggiungono i pezzi in `firmware.cpp`, `system_app.cpp`,
`eactivity_app.cpp` (solo la parte di migrazione: `[FLASHOLD]` resta),
`workspace_sections.cpp` (codec `0x0001`) e lo spostamento di
`RootedFileSystem` (resta). La misura esatta è la differenza dell'immagine
dopo la fase 2 (SVILUPPO_v1.24.0 §8).

## 3. Fase 1 — protezione per chi salta la v1.23.0

Chi passa da una versione ≤ v1.22.1 direttamente alla v1.24.0 non deve
perdere i file della flash interna: la v1.24.0 non li sa più copiare, ma li
**riconosce in sola lettura** e lo dice.

| Voce | Progetto |
|---|---|
| Che cosa legge | (1) i due blocchi del superblocco del LittleFS vecchio (8 KiB a 0x401000); (2) il record della v1.8.0 a 0x3E0000 (128 KiB, A/B) solo se il record nuovo manca; (3) la sezione `0x0001` del record, se c'è (D6) |
| Esito | **nessun dato**: superblocco tutto 0xFF (mai formattato, o chiuso dalla migrazione della v1.23.0) e nessun record vecchio da importare; **dati non copiati**: superblocco con dati (con o senza la firma `littlefs` all'offset 8 di uno dei due blocchi) o record della v1.8.0 valido senza record nuovo; **controllo non attivo**: l'immagine copre la regione (o il chip è più piccolo) |
| Avviso | schermata intera (servizio di SYSTEM, come la vecchia FLASH): «Ci sono file della flash interna di una versione ≤ 1.22.1 non ancora copiati: installa la v1.23.0, avviala con la microSD e poi torna alla v1.24.0» (per il record della v1.8.0: «C'è un workspace della v1.8.0 non ancora importato: installa la v1.23.0, avviala e poi torna alla v1.24.0»); EXIT porta al menu principale; si ripete a ogni avvio finché la condizione resta |
| Scritture | **nessuna**: le regioni sono `FlashRegion` in sola lettura (scrittura e cancellazione rifiutate); sull'host le stesse finestre rifiutano `erase`/`program` e i test confrontano la flash byte per byte |
| Limite | il controllo funziona **solo finché l'immagine resta sotto 0x3E0000** (record v1.8.0) e 0x401000 (superblocco): `FlashRegion` disattiva una regione coperta dall'immagine. Scritto in CONTINUE.md, STORAGE.md, BUILD_STATUS.md e nelle note di rilascio; `check_firmware_size.cmake` lo dice in una riga informativa |
| Rischio residuo | DIAG FLS scrive 0xEFC000, che per una flash ≤ v1.22.1 è l'ultimo blocco del LittleFS: l'avviso all'avvio arriva prima, e la riga `INT` di DIAG lo ripete |

Test sull'host (suite nuova `old_flash_test`, Plus): flash della v1.22.1 non
migrata (scritta con `LittleFsFileSystem` come nella v1.23.0) → avviso e flash
identica byte per byte; flash migrata dalla v1.23.0 (superblocco cancellato,
sezione `0x0001` con `migrated`) → nessun avviso; flash vuota → nessun avviso;
superblocco con dati non LittleFS → avviso; record della v1.8.0 senza record
nuovo → avviso, con record nuovo → nessun avviso; regioni disattivate
(immagine sopra) → nessun avviso e «controllo non attivo» in DIAG; DIAG FLS
non tocca il superblocco.

## 4. Parte B — Recursion: manuale 5-45…5-49 contro la Base della v1.23.0

La Base (v1.17.0, docs/RECURSION.md) ha: tipi an+1 = f(n, an) e an+2 = f(n,
an, an+1) **per la sola an**; F2 EDIT; SET con Start, End (0…999), a0, a1 e
Σan; TABLE a passi (AC = Break) con Σan; G-PLT; WEB solo per an+1; errori
«Math ERROR … (n=5)» e oltre 1E100; FILE (OPEN, SAVE·AS) `.pcrecur` v1.

Legenda «Base»: **sì** = già com'è nel manuale, **parz.** = c'è in parte,
**no** = manca. Ogni voce ha almeno un test (colonna «Test»; `rt` =
`recursion_test`, `rf` = `recursion_flow_test`, `ref` = confronto con il
riferimento Python, `ws` = test del record, `rm` = `run_matrix_test`).

| ID | Voce (manuale) | Base | v1.24.0 | Test |
|---|---|---|---|---|
| RC-01 | TYPE (F3): F1 an, F2 an+1, F3 an+2; un tipo per tutte e tre le successioni (5-45) | parz. (F1 TYPE, due tipi) | menu TYPE a tre voci su F3 | rf |
| RC-02 | an = f(n): termine generale composto di n (5-45) | no | sì; la formula può usare solo n (Syntax ERROR altrimenti) | rt, ref |
| RC-03 | an+1 = f(n, an, bn, cn): due termini, successioni accoppiate (5-45, menu n.an··) | parz. (solo n, an) | sì per an+1, bn+1, cn+1 | rt, ref |
| RC-04 | an+2 = f(n, an, an+1, bn, bn+1, cn, cn+1): tre termini (5-45) | parz. (solo an) | sì per an+2, bn+2, cn+2 | rt, ref |
| RC-05 | Fino a tre formule an, bn, cn in un elenco (5-45: «up to three») con cursore e EXE per scrivere | no | elenco di tre righe per tipo (le formule di ogni tipo restano separate) | rf |
| RC-06 | Menu di inserimento F4 n.an·· con le sole voci del tipo (an: n; an+1: n an bn cn; an+2: n an an+1 bn bn+1 cn cn+1 su due pagine) | parz. (F2 EDIT: n an an+1) | sì, F4 | rf |
| RC-07 | SEL+S (F1): selezione di ogni successione per tabella e grafici; stile della linea e colore (5-46, 5-15) | no | F1 SEL+S: EXE seleziona, F1 SELECT, stili Normal/Thick/Broken/Dot/Thin e 7 colori di Graph | rf |
| RC-08 | DELETE (F2) della formula con conferma | no | sì | rf |
| RC-09 | SET: Start ed End interi; Range ERROR se Start ≥ End (α-4) | parz. (Start = End accettato) | Range ERROR con Start ≥ End; 0 ≤ Start, End ≤ 999 (limite del progetto, come la Base) | rt |
| RC-10 | SET: origine F1 a0 / F2 a1 (n parte da 0 o da 1) e termini iniziali a0 b0 c0 (a1 a2…) per tipo (5-46, 5-47, 5-49) | parz. (a0, a1 solo per an) | sì: an+1 → a0 b0 c0 o a1 b1 c1; an+2 → a0 a1 b0 b1 c0 c1 o a1 a2 b1 b2 c1 c2; Start ≥ origine (Range ERROR) | rt, ref |
| RC-11 | SET: anStr bnStr cnStr, punto di partenza del WEB (5-49) | no | sì | rf |
| RC-12 | ΣDisplay On/Off nel SET UP (1-37) e colonne Σan Σbn Σcn (5-46) | parz. (Σan nel SET) | SHIFT MENU (SET UP) con ΣDisplay; colonne Σ per ogni successione selezionata | rt, rf |
| RC-13 | TABLE (F6): tabella con n e le successioni selezionate, calcolata a passi, AC = Break | parz. (solo an) | colonne n, an, bn, cn (+ Σ); a passi; AC = Break con le righe fatte | rt, rf |
| RC-14 | Tabella: cursore sulle celle, scorrimento, valore della cella in basso | parz. (righe) | cursore riga/colonna, valore intero in basso | rf |
| RC-15 | TABLE F1 FORMULA: ritorno alle formule (5-46) | no | sì | rf |
| RC-16 | TABLE F2 DEL: cancella la tabella (conferma) | no | sì; senza tabella VARS › Result dà errore (RC-30) | rf |
| RC-17 | TABLE F3 PHASE con due successioni: la prima in ordine alfabetico su X, il colore della prima (5-47, 5-48) | no | sì | rf, ref |
| RC-18 | PHASE con tre successioni: F1 a•b, F2 b•c, F3 a•c (5-48) | no | sì | rf |
| RC-19 | PHASE con ΣDisplay On: F1 an / F6 Σan; con tre successioni F4 Σa•b, F5 Σb•c, F6 Σa•c (5-48, 5-49) | no | sì | rf |
| RC-20 | TABLE F4 WEB-GPH: y = f(x) con an+1 = y, an = x, e la retta y = x (5-49) | parz. (solo an) | per ogni successione selezionata di tipo an+1 = f(an); altrimenti errore | rt, rf |
| RC-21 | WEB passo a passo: EXE mostra il puntatore in anStr, ogni EXE una linea della ragnatela; ↑↓ scelgono la successione (5-49) | no (tutto subito) | sì | rf |
| RC-22 | WEB: convergenza o divergenza (5-49) | no | **estensione** (§6): dopo i passi la riga in basso dice «converge a L», «diverge», «ciclo di periodo p» o «indeterminato»; lo stesso giudizio del riferimento Python | rt, ref |
| RC-23 | WEB: stile della linea di y = f(x) valido solo con Draw Type Connect (5-49) | no | sì (Draw Type di Graph, condiviso) | rf |
| RC-24 | TABLE F5 GPH-CON, F6 GPH-PLT: n su X, an (bn, cn) su Y, con stile e colore di ogni successione (5-46) | parz. (G-PLT, un colore) | sì; con ΣDisplay On il menu an / Σan (comandi DrawRΣ-Con/Plt, 8-21) | rf |
| RC-25 | Grafico ↔ tabella: EXIT torna alla tabella, SHIFT F6 G⇔T (5-47) | parz. (EXIT) | sì | rf |
| RC-26 | V-Window (SHIFT F3) prima di disegnare (5-46, 5-47): la V-Window condivisa di Graph | parz. (usata, non modificabile in Recursion) | SHIFT F3 V-WIN dalle formule, dalla tabella e dal grafico | rf |
| RC-27 | TRACE dopo il grafico (5-47): ←→ sui punti n, ↑↓ cambia successione, coordinate in basso | no | sì (anche sulla fase: X e Y della coppia) | rf |
| RC-28 | ZOOM dopo il grafico (5-47): fattori, IN/OUT, + e − sul centro (5-9) | no | SHIFT F2 ZOOM: BOX, FACTOR, IN, OUT, AUTO, ORIG (funzioni comuni di `graph2d`) e i tasti + − | rf |
| RC-29 | SKETCH dopo il grafico (5-47) | no | SHIFT F4 SKETCH: Cls, Plot, Line, Vert, Hztl (sovrapposti, ridisegnati dopo lo zoom, mai salvati) | rf |
| RC-30 | Pan (5-9) | no | i tasti freccia senza TRACE spostano la V-Window | rf |
| RC-31 | Dual Screen del SET UP applicato a Recursion (5-37) | no | T+G: grafico a sinistra e tabella a destra (layout comune di Graph) | rf |
| RC-32 | G-Solve | — | **non previsto** dal manuale per Recursion (5-47: solo Trace, Zoom, Sketch): SHIFT F5 non fa nulla; il test lo verifica | rf |
| RC-33 | VARS › RECURSION › FORMULA: an an+1 an+2 bn bn+1 bn+2 cn cn+1 cn+2 (1-15) | parz. (an+1, an, n) | sì; `"…"→bn+1` ecc. memorizza la formula del tipo | rm |
| RC-34 | VARS › RECURSION › RANGE: Start End a0…c2 anStart bnStart cnStart (1-15) | parz. (elenco piatto) | sottomenu RANGE con le stesse voci | rm |
| RC-35 | VARS › RECURSION › Result: la tabella come matrice in MatAns; errore senza tabella (1-15) | no | sì (Memory ERROR senza tabella) | rm |
| RC-36 | Errori: Math ERROR con il termine n; oltre 1E100; Syntax ERROR nella formula; Memory ERROR | parz. | sì: «Math ERROR: … (n=N)», «Range ERROR», «Memory ERROR» (memoria e PHASE senza dati, come PlotPhase 8-21) | rt |
| RC-37 | Limiti: n intero da 0 a 999, tre successioni, formule ≤ lunghezza delle memorie di funzione | parz. | sì (documentati) | rt |
| RC-38 | File `.pcrecur`: salva tipo, origine, tre formule per tipo, selezioni, stili, Start/End, termini iniziali, anStr…; legge i file v1 della v1.17.0 | parz. (v1) | `.pcrecur` **v2**; i v1 si aprono; un file più nuovo dà NotSupported | rt |
| RC-39 | Record del workspace: sezione `0x0107` v2 con migrazione v1 → v2 e ritorno alla v1.23.0 (sezione più nuova conservata) | parz. (v1) | sì | ws |

Totale: **39 voci**.

## 5. Formati

### 5.1 Stato di Recursion nel record (sezione `0x0107`, solo Plus)

Le variabili condivise col Pico 2 W restano dove sono (`ModeVariables`,
record v9 in su: `recFormula` = an+1, `recStart`, `recEnd`, `recInitial[9]` =
a0 a1 a2 b0 b1 b2 c0 c1 c2, `recNStart[3]` = anStart bnStart cnStart): il
layout comune non cambia. La sezione `0x0107` passa dalla **versione 1** (tipo,
an+2, Σ) alla **versione 2**: tipo (0 an+1, 1 an+2 come la v1, 2 an), origine
(a0/a1), le formule di ogni tipo tranne an+1 (an, bn, cn; bn+1, cn+1; an+2,
bn+2, cn+2), selezioni, stile e colore per tipo e successione, ΣDisplay,
tabella presente. Lettura: v1 → campi della v1 + valori iniziali del resto;
v2 → tutto; versione più nuova → sezione conservata (meccanismo del record
v12). Ritorno alla v1.23.0: la v1.23.0 non conosce la v2, la **conserva** e la
riscrive identica; tornando alla v1.24.0 tutto è com'era (la formula an+1, nei
campi comuni, la vede anche la v1.23.0).

### 5.2 File `.pcrecur`

Intestazione comune dei file tipizzati (magic `PCRC`, versione, flag,
lunghezza, CRC). La riga della tabella dei tipi (comune) passa a
`formatVersion` 2 **solo sulla Plus** (`#if`). Contenuto v2: lo stato v2
(§5.1) + an+1 + Start, End, i nove termini iniziali e i tre punti di
partenza. `decodeFile` legge v1 (stato v1 + an+1, Start, End, a0, a1) e v2; la
v1.23.0 risponde NotSupported a un file v2 (versione più nuova), come previsto
dai file tipizzati.

## 6. Convergenza del WEB (estensione)

Il manuale dice che dalla ragnatela «si può determinare» se converge o
diverge; la calcolatrice lo lascia all'occhio. La v1.24.0 lo scrive anche:
iterazione x(k+1) = f(x(k)) da anStr per **1 000 passi** al massimo (a passi,
AC = Break), con regole fisse e documentate:

- **diverge** se |x| > 1E100 o il valore non è un numero;
- **converge a L** se |x(k+1) − x(k)| ≤ 1E−10·max(1, |x(k)|) per 20 passi
  consecutivi;
- **ciclo di periodo p** (2 ≤ p ≤ 16) se negli ultimi 64 passi
  |x(k) − x(k−p)| ≤ 1E−9·max(1, |x(k)|) e non c'è periodo minore;
- altrimenti **indeterminato** (per esempio il caos di −3x² + 3x… con altri
  parametri).

Lo stesso algoritmo è scritto in Python in `tests/recursion_reference.py`
(indipendente dal codice C++: non usa il parser né il valutatore), che produce
i valori attesi di **almeno 20 casi** (convergenza, divergenza, cicli,
Fibonacci, accoppiate, an = f(n), an+2 con origine 1, Σ, errori) in
`tests/recursion_reference_cases.inc`; `--check` verifica che il file sia
aggiornato ed è un test di CTest.

## 7. Schermate (da 296) e simulatore

| Schermate | Esito |
|---|---|
| 284–287, 289–290 | tolte (migrazione) |
| 288, 291–294 | identiche (`storage_v124.txt`: SD preparata con `sdcopy`, `[FLASHOLD]` che resta) |
| 295 | rigenerata: SYSTEM › INFO con «1.24.0» |
| 133–135 (Recursion della Base) | **cambiano** (Recursion alla parità): sostituite |
| menu principale con il triangolo ambra su Recursion | **cambiano**: elencate in SVILUPPO_v1.24.0 |
| 296 | avviso della fase 1 |
| 297… | Recursion: TYPE, tre formule, n.an··, SEL+S e stili, SET con a1, tabella a tre colonne con Σ, PHASE (menu e grafico), WEB a passi con il giudizio, GPH-CON con stili, TRACE, ZOOM, SKETCH, V-WIN, Dual Screen T+G, errori, VARS › RECURSION |
| tutte le altre | identiche pixel per pixel |

Pico 2 W: gli script eseguiti con i simulatori del Pico 2 W compilati dalla
v1.23.0 e dalla v1.24.0 danno **273 schermate identiche**.

## 8. Piano dei test

| Suite | Che cosa |
|---|---|
| `old_flash_test` (nuova, Plus) | fase 1 (§3) |
| `recursion_test` (nuova, Plus) | core: tipi, origine, accoppiamenti, Σ, errori e limiti, WEB e giudizio, fase, `.pcrecur` v1/v2, sezione v1/v2, confronto con `recursion_reference_cases.inc` |
| `recursion_flow_test` (nuova, Plus) | controller: tutte le voci RC-01…RC-32 dai tasti, AC = Break, schermi |
| `recursion_reference_py` (CTest) | `python3 tests/recursion_reference.py --check` |
| `base_modes_test`, `base_flow_test`, `workspace_v117_test`, `apps_init_test` | aggiornati: Recursion Available, nuovo menu |
| `run_matrix_test` | VARS › RECURSION (RC-33…RC-35) |
| `board_profile_test`, `system_diag_test`, `architecture_test` | fase 2 (A16–A20) |
| `fuzz_recursion` (nuovo), `fuzz_oldflash` (nuovo) | formule, SET, `.pcrecur`, sezione; superblocco e record vecchi |
| `fuzz_modes`, `fuzz_ui`, `fuzz_workspace`, `fuzz_eactivity`, `fuzz_typedfile` | toccati: ≥ 300 s ciascuno |
| `-fstack-usage` | nessun frame grande nel codice nuovo (soglia: il massimo attuale, 2 080 B) |

## 9. Decisioni

| # | Decisione |
|---|---|
| D1 | Le migrazioni si tolgono dal **firmware della Plus**; le build host della Plus tengono `flash_fs.cpp` e LittleFS completi solo per scrivere le flash della v1.22.1 nei test e nel simulatore |
| D2 | Il controllo della fase 1 avvisa per **ogni superblocco non cancellato**, anche se la sezione `0x0001` dice «migrato»: una cancellazione fallita della v1.23.0 o un ritorno a una versione ≤ v1.22.1 con file nuovi non si distinguono senza leggere il LittleFS; il falso avviso è innocuo (la v1.23.0 finisce il lavoro), il silenzio no |
| D3 | Il record della v1.8.0 avvisa solo se il record nuovo **manca** (come l'import della v1.23.0) |
| D4 | L'avviso è una schermata intera di SYSTEM (non un messaggio d'errore): testo completo, EXIT per continuare, ripetuta a ogni avvio |
| D5 | `[FLASHOLD]` resta (A9): è una vista della SD, non una migrazione |
| D6 | La sezione `0x0001` non si decodifica più come stato: il controllo ne legge solo `migrated` e i conteggi per la riga di DIAG |
| D7 | Nessun soffitto attivo: unico limite il budget del 90 %; una riga informativa dice quanti byte mancano a 0x3E0000 (fine del controllo della fase 1) |
| D8 | Recursion usa la **V-Window condivisa** di Graph (come la calcolatrice), stili e colori di Graph, `graph2d` (layout, assi, TRACE, ZOOM), `graph_view` (`penFor`, `lineColor`) |
| D9 | Le formule di ogni tipo restano separate (cambiare tipo non le cancella); an+1 resta in `modeVars.recFormula` (condivisa con VARS e i programmi) |
| D10 | Range ERROR con Start ≥ End come α-4 (la Base accettava Start = End: cambio voluto, test aggiornato) |
| D11 | WEB solo per formule an+1 = f(an) della stessa successione (senza n né altre successioni): altrimenti «Math ERROR: WEB richiede an+1=f(an)» |
| D12 | Il giudizio di convergenza è un'estensione dichiarata (§6), con lo stesso algoritmo nel riferimento Python |
| D13 | Tabella fino a 1 000 righe (n da 0 a 999) per tre successioni con Σ: 1 000 × 7 double = 56 KB nel pool (PSRAM sulla Plus), nessun array grande sullo stack |
| D14 | VARS › RECURSION della Plus segue il manuale (FORMULA, RANGE, Result) dietro `#if`; il Pico 2 W tiene il suo elenco |

## 10. Prove su hardware previste (HW-392…)

Aggiornamento v1.23.0 → v1.24.0 senza perdite (record, file della SD,
`[FLASHOLD]`); avviso con una flash della v1.22.1 non migrata (e flash
intatta: si torna alla v1.23.0 e la migrazione la trova); nessun avviso dopo
la migrazione della v1.23.0; DIAG FLS sempre; tutte le funzioni di Recursion
(RC-01…RC-39) sul dispositivo; tempi della tabella da 1 000 righe e del WEB.
Nessuna voce è dichiarata provata finché non lo è.
