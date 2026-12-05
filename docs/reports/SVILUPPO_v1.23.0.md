# Sviluppo della v1.23.0 — tutti i file dell'utente sulla microSD, partizione del firmware allargata

Solo **Pimoroni Pico Plus 2 W**. Ogni file che l'utente salva, apre, importa o
esporta va sulla **microSD**; la flash interna tiene solo il **record del
workspace** (lo stato di lavoro, invariato); la **partizione del firmware**
arriva al settore diagnostico, spostato subito prima di BTstack (0xEFC000); i
file che la v1.9.0–v1.22.1 aveva nel **LittleFS** della flash interna si
**copiano sulla microSD** senza mai formattare quell'area. Analisi scritta
prima del codice: [ANALISI_FONTI_v1.23.0.md](ANALISI_FONTI_v1.23.0.md)
(inventario, che cosa va dove, riferimenti tra file, progetto, D1–D23). Il
**Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.22.1
salvo la versione e la data. **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.23.0.md](../HARDWARE_TEST_v1.23.0.md) (HW-372…HW-391).

## 1. Git

| Passo | Commit |
|---|---|
| Base | `main` = `0c84348` (v1.22.1, merge della PR #6); il tag `v1.22.1` non esiste nel repository: i confronti e i generatori «della v1.22.1» usano `0c84348` (worktree separato) |
| Branch di lavoro | `claude/zen-albattani-zmbih1` |
| Fase 0 | `f95edda` analisi delle fonti |
| Fasi 1–2 | `8b01a7e` microSD per i file, mappa nuova, LittleFS in sola lettura, migrazione, schermata FLASH, eActivity `[FLASHOLD]`, `flash_migration_test` |
| Fase 3 | `68e9b44` E1, E5, test della fixture reale, lettore `LFS_READONLY`, `storage_split_test`, `fuzz_migration`, simulatore |
| Fasi 4–5 | `ff50e5e` `VERSION` 1.23.0, schermate 284–295, documentazione; `5834166` E10 (trovato da `fuzz_migration`); `a2766dc`, `cec7385` e il commit finale: misure del firmware, sanitizer, tempi, fuzzing, cancello |

## 2. Che cosa cambia, modalità per modalità

| Modalità / modulo | v1.22.1 | v1.23.0 (Plus) | Dove |
|---|---|---|---|
| Tutte (Graph, Run-Matrix CAPTURE, editor delle matrici, Statistics CSV, 3D Graph, eActivity, Geometry, Picture Plot, Spreadsheet, Dyna, Recursion, Conic, Financial, Link, Memory) | `userFiles()` = SD o LittleFS secondo SYSTEM | `userFiles()` = microSD | `src/apps/widgets.cpp` |
| Program, Python | SD; la migrazione dei `.pcprog` e di `PICOCALC/PY` leggeva anche LittleFS | solo SD (i file della flash arrivano con la migrazione nello stesso percorso); **E1**: il testo non si perde uscendo con la SD estratta | `src/apps/program_app.cpp`, `python_app.cpp` |
| eActivity | SD o LittleFS | SD; voce `[FLASHOLD]` per la cartella dei conflitti (radice dei file della sessione, anche per le strisce); salvataggio automatico al ritorno della SD | `src/apps/eactivity_app.cpp`, `src/app_manager.cpp` (`Context::setFileRoot`) |
| SYSTEM | «Archivio file», DIAG `SD` e `INT` (scrittura nella flash) | niente «Archivio file»; **F3 FLASH**; DIAG `INT` in sola lettura, `FLS` rimandata finché il settore diagnostico è del LittleFS vecchio; INFO «File: microSD» | `src/apps/system_app.cpp`, `src/apps/flash_migration_view.cpp`, `src/system_info.cpp` |
| Record | byte dell'archivio 0/1 | letto e controllato come prima, poi `MicroSd`; sezione nuova `0x0001` | `src/workspace.cpp`, `src/workspace_sections.cpp` |
| Piattaforma | `internalFiles()` → `LittleFsFileSystem` | `internalFiles()` = `nullptr`; `legacyFileFlash()` (sola lettura) e `legacySuperblockFlash()` (due settori) | `include/app.hpp`, `include/board_platform.hpp`, `include/board_port.hpp`, `src/platform/pico/board_pico.cpp`, `src/platform/host/board_host.cpp` |
| Messaggi | «scheda microSD assente», «spazio esaurito (microSD o flash interna)» | «microSD assente: inserire la microSD», «microSD piena: liberare spazio», «errore … (scheda estratta o protetta in scrittura?)» | `src/file_store.cpp` |
| Firmware | — | migrazione creata all'avvio, avviso senza SD, avvio automatico nel menu principale (card detect ogni 2 s) | `src/firmware.cpp` |
| Build | partizione 4 MiB, LittleFS completo | partizione 0xEFC000, budget 90 %, soffitti, `LFS_READONLY`, `flash_fs.cpp` escluso, simboli vietati | `cmake/fxai_board.cmake`, `cmake/fxai_sources.cmake`, `cmake/check_firmware_size.cmake`, `CMakeLists.txt`, `include/board_config.hpp` |

## 3. Decisioni

Le decisioni D1–D17 sono nell'analisi (§8), D18–D23 nell'aggiornamento
(§11). In sintesi:

| # | Decisione |
|---|---|
| D1 | SYSTEM › «Archivio file» **sparisce** sulla Plus; F3 FLASH per la migrazione |
| D2 | byte dell'archivio letto e controllato come prima, poi `MicroSd`, scritto 0 |
| D3 | nessun percorso dei file dell'utente verso LittleFS: `internalFiles()` nullo, `flash_fs.cpp` fuori dal firmware, `lfs.c` con `LFS_READONLY` |
| D4 | montaggio con la geometria del dispositivo (2 812 blocchi) |
| D5 | la copia parte all'avvio e quando la SD compare nel menu principale, mai dentro un'altra modalità |
| D6 | conflitti: la SD vince; copia completa della flash in `FLASHOLD` (o `FLASHOL1`…`9`); nessun file rinominato |
| D7 | file illeggibili: si conclude solo con conferma |
| D8 | i vecchi file si leggono in sola lettura nella schermata FLASH, non dalle modalità |
| D9 | riferimenti del record a file in conflitto: nome del file aperto tolto, percorsi dell'overlay e dello sfondo di Graph nella copia |
| D10 | `[FLASHOLD]` in eActivity con la radice dei file della sessione |
| D11 | messaggi della SD nella Plus in `files::statusMessage` |
| D12 | file aperto e SD estratta: in memoria, salvato al ritorno della scheda (E1) |
| D13–D14 | importazione della v1.8.0 e migrazione del LittleFS restano finché l'immagine sta sotto 0x3E0000 e 0x401000 (controllo di build) |
| D15 | sezione `0x0001` «Archivio» v1 |
| D16 | generatore della fixture contro `0c84348` |
| D17 | tempi misurati sull'host contro la v1.22.1 |
| D18 | FLS di DIAG rimandata finché il settore diagnostico (0xEFC000) è l'ultimo blocco del LittleFS vecchio |
| D19 | confronto e verifica byte per byte (E5) |
| D20 | EXIT dalla schermata FLASH disarma l'avvio automatico solo con la SD inserita |
| D21 | fixture con SHA-256 |
| D22 | simulatore: `flashcopy`, `flashdir`, `reboot`, `slow` |
| D23 | un file non prende mai il posto di una cartella (E10): sulla Plus `writeAtomic` lo rifiuta; la migrazione tratta una cartella della SD con il nome di un file come un conflitto e si ferma (senza toccarla) davanti a una cartella con il nome del `.tmp` |

## 4. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | `ProgramApp::leave`, `PythonApp::leave` | uscendo dall'editor con modifiche e la SD estratta il salvataggio falliva dentro `catch (...) {}` e il testo si perdeva in silenzio | l'editor resta in memoria (l'esecuzione si libera), si riapre al ritorno e si salva da solo quando la scheda torna (`pendingSave`, ogni secondo nel `tick`); si scarta solo con il No | `storage_split_test` §3 |
| E2 | budget della Plus | con la partizione nuova il 90 % (14 MB) non garantisce più che l'immagine resti sotto il record della v1.8.0 e il LittleFS vecchio | soffitti nel controllo di build (`FXAI_CEILINGS`) | build, `board_profile_test` |
| E3 | `LittleFsFileSystem::ensureMounted` | formatta se il montaggio fallisce | non compilato nel firmware della Plus; lettore `LegacyFs` che non formatta, `LFS_READONLY` | mappa del linker (`lfs_format` vietato), `flash_migration_test` §8, `legacy_readonly_test` |
| E4 | `files::statusMessage(Full)` | «spazio esaurito (microSD o flash interna)» anche dove la flash interna non c'è più | testi della Plus | `storage_split_test` §2 |
| E5 | confronto dei file nella migrazione | i file che finiscono con il loro CRC-32 (`.pcpict`, …) hanno tutti il CRC 0x2144DF1C: due immagini diverse della stessa lunghezza risultavano «uguali» e il conflitto spariva (il file della flash non veniva copiato); con un seme il CRC dipende solo dalla lunghezza (il CRC è affine), quindi anche la verifica della copia e l'elenco atteso della fixture avevano lo stesso difetto | «uguale» e verifica della copia **byte per byte** (secondo lettore sulla flash); fixture con SHA-256 | `flash_migration_test` §3 (le due immagini hanno lo stesso CRC e sono diverse) e §12 (una SD che rilegge un `.tmp` diverso con lo stesso CRC fa fallire la verifica) |
| E6 | settore diagnostico | il settore nuovo (0xEFC000) è l'ultimo blocco del LittleFS della v1.22.1: la prova FLS di DIAG l'avrebbe cancellato prima della copia | FLS rimandata finché l'area non è libera (D18) | `system_diag_test` (flash vecchia intatta dopo DIAG) |
| E7 | `oom_test` dopo la fase 1 | il modello da 11 MB della flash vecchia sull'host veniva allocato all'avvio e `std::bad_alloc` usciva da `Firmware::boot` | modello creato solo quando un test scrive la flash vecchia (prima l'area legge 0xFF); creazione della migrazione protetta da `try` | `oom_test` |
| E8 | `run_matrix_v111_test`, script `run_matrix_v111.txt` | la navigazione di SYSTEM contava i campi: senza «Archivio file» arrivava al campo sbagliato | test con il numero di campi per scheda; script indipendente dalla scheda (6 volte su, il modulo è circolare): schermata 60 identica | `run_matrix_v111_test`, simulatore |
| E9 | `architecture_test` | un `#elif` di `system_app.cpp` teneva visibile `internalFiles()` per l'analisi dei rami (gli `#elif` contano come entrambi i rami) | due `#if` separati | `architecture_test` |
| E10 | `files::writeAtomic` (dalla v1.13.1), trovato da `fuzz_migration` (7 casi in 300 s) | salvare un file nel percorso di una **cartella** con lo stesso nome spostava la cartella, con tutto il contenuto, in `<nome>.bak` (rinomina della «versione vecchia»), poi il `.bak` non vuoto restava; una cartella vuota chiamata `<file>.bak` veniva cancellata. Sulla Plus ora succede davvero: la SD la scrive anche il PC (una cartella `SINE.pcgraph` creata a mano). La migrazione toglieva anche un `.tmp` che sulla SD era una cartella | sulla Plus `writeAtomic` rifiuta il percorso di una cartella («nome gia' usato») e `recover()` considera solo i **file** `.tmp`/`.bak`; la migrazione non tocca mai una cartella: una cartella al posto di un file è un conflitto (copia in `FLASHOLD`), una cartella al posto del `.tmp` ferma la copia con il messaggio «sulla microSD c'e' la cartella …: spostarla o rinominarla sul PC». Il Pico 2 W (congelato) resta come la v1.22.1: i suoi file sono nel LittleFS interno, dove il PC non arriva | `flash_migration_test` §13 (anche la cartella `B.bak` che la v1.22.1 poteva lasciare nella flash si copia com'è); i 7 ingressi in `tests/fixtures/fuzz/fuzz_migration_same_name_*.bin` (nel corpus di `run_fuzz.sh`); l'harness genera solo alberi possibili |

## 5. Migrazione: verifiche

| Caso (ANALISI §7.1) | Test |
|---|---|
| copia completa, cartelle vuote, `EACT` a tre livelli, rapporto, superblocco cancellato solo dopo il record, flash altrimenti intatta | `flash_migration_test` §1, `flash_migration_v1221_test` |
| ripetuta: niente doppioni | §2, `fuzz_migration` (seconda migrazione senza cambiamenti) |
| conflitti, copia completa in `FLASHOLD`, `FLASHOL1`, cartella che sulla SD è un file, file che sulla SD è una cartella, cartella con il nome del `.tmp` (E10) | §3, §4, §13 |
| corrente tolta a ogni operazione della SD (fino a 400) e dopo n byte (75 tagli) | §5 |
| record non salvato, superblocco non cancellato | §6 |
| SD assente, piena (prima e a metà), protetta, estratta a metà; immagine da 1 MB | §7 |
| LittleFS mai formattato, vuoto, superblocco rovinato (nessuna formattazione, conferma), blocco di dati rovinato | §8 |
| salvataggi interrotti `.tmp`/`.bak` della v1.22.1 | §9, fixture reale |
| riferimenti del record, sezione `0x0001`, sezione non valida isolata | §10 |
| dal firmware: senza SD avviso e modalità che dicono di inserirla; SD inserita nel menu principale → copia automatica; eActivity `[FLASHOLD]` apre il documento con l'immagine della flash, la cartella principale con quella della SD | §11, schermate 284–295 |
| verifica byte per byte (E5) | §12 |
| flash **reale** della v1.22.1 (fixture dal generatore compilato contro `0c84348`): copia identica (SHA-256), Graph, PICT a due livelli, CSV, eActivity, foglio, Geometry e Picture Plot con lo sfondo, Dyna/Recursion/Conic/Financial, `.pcprog` si riaprono; primo avvio della v1.23.0 con il record della v1.22.1 («Archivio file» = Flash interna) | `flash_migration_v1221_test` |
| lettore compilato con `LFS_READONLY` come nel firmware sulla stessa fixture, senza scritture | `legacy_readonly_test` |
| ritorno alla v1.22.1: il LittleFS invalidato non si monta (la v1.22.1 formatterebbe un archivio vuoto); file salvati di nuovo dalla v1.22.1 si copiano | §1 |

## 6. Prestazioni

Lo stato di lavoro non tocca mai la SD: `storage_split_test` conta **0
operazioni** sulla scheda (nemmeno `status()`) per l'autosalvataggio con la
cronologia piena, il salvataggio del record, la cronologia di Run-Matrix (205
calcoli e lo scorrimento) e l'apertura e il primo disegno di ogni modalità che
non mostra un elenco di file (eActivity, Program e Python leggono l'elenco
della SD come nella v1.22.1). `architecture_test` lo controlla anche sul
codice: `storage.cpp`, `workspace*.cpp`, `Firmware::saveNow()` e
`Firmware::step()` non usano un file system.

Tempi sull'host (`tools/storage_bench.cpp`, compilato contro la v1.22.1 e la
v1.23.0, stesso workspace: 200 righe di cronologia, 6 liste da 900, Mat A
20×20, 10 funzioni; record di 73 811 B in entrambe; tre esecuzioni alternate
v1.22.1/v1.23.0 sullo stesso PC, ciascuna con la mediana delle sue ripetizioni):

| Misura | v1.22.1 (`0c84348`) | v1.23.0 | Differenza |
|---|---|---|---|
| Autosalvataggio (serializzazione e slot A/B, mediana di 60) | 1,748 / 1,524 / 1,520 ms → **1,524 ms** | 1,688 / 1,450 / 1,642 ms → **1,642 ms** | nel rumore (le singole esecuzioni si sovrappongono: 1,45–1,75 ms) |
| Apertura e primo disegno di 20 modalità, poi MENU (mediana di 15 giri) | 13,70 / 13,95 / 13,52 ms → **13,70 ms** | 13,39 / 12,89 / 13,29 ms → **13,29 ms** | −3 % |
| Run-Matrix: 50 calcoli con la cronologia piena e 80 scorrimenti (mediana di 5) | 363,0 / 372,8 / 351,1 ms → **363,0 ms** | 350,4 / 353,9 / 356,5 ms → **353,9 ms** | −3 % |

Nessuna differenza misurabile: lo stato di lavoro segue lo stesso codice
della v1.22.1 (stesso record, stessi byte) e non tocca la SD. I tempi sono
del PC, non del Cortex-M33: contano i rapporti; le esecuzioni sono state
fatte mentre un fuzzer occupava un altro core, alternando le due versioni.

Sul dispositivo i tempi si misurano con HW-388.

## 7. Test, fuzzing, simulatore

| Verifica | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **86/86**: 82 suite C++ con **50 525** controlli (nuove: `flash_migration_test` 9 896, `flash_migration_v1221_test` 99, `legacy_readonly_test` 23, `storage_split_test` 130), `mem_pools_smoke`, `python_modules_test`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | **55/55**: 54 suite con **16 998** controlli, `mem_pools_smoke`; contro le suite della v1.22.1 compilate con il profilo del Pico 2 W cambiano solo `architecture_test` (2 606 → 2 680, le regole nuove) e `board_profile_test` (74 → 75), le altre 52 hanno gli stessi conteggi |
| Suite cambiate | `architecture_test` 3 667, `board_profile_test`, `system_diag_test`, `internal_fs_test`, `lists_csv_test`, `matrix_test`, `run_matrix_v111_test`, `workspace_v115_test`, `program_flow_test`, `python_flow_test`, `oom_test` | `architecture_test` 2 680, `board_profile_test` 75; `internal_fs_test` con i rami del Pico 2 W (stesse attese) |
| ASan + UBSan (bloccante), TSan | **86/86** e TSan superato sul codice finale | **55/55**, TSan superato |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | sul codice finale (dopo E10): **`fuzz_migration`** 26 471 esecuzioni (314 s), `fuzz_ui` 16 735 (321 s), `fuzz_eactivity` 559 (305 s) e con i soli documenti 6 382 743 (301 s), `fuzz_python` 1 244 871 (306 s), `fuzz_codestore` 241 261 (310 s), `fuzz_dual` 18 672 (313 s); prima di E10, che non li tocca (non usano `writeAtomic` né la migrazione): `fuzz_workspace` 1 859 095 (304 s), `fuzz_typedfile` 87 028 441 (304 s), `fuzz_modes` 2 714 289 (305 s). **Nessun crash, timeout o artefatto**; il primo giro di `fuzz_migration` (29 600 esecuzioni) aveva trovato E10 (§4, E10) | — |
| Simulatore (`tools/sim_compare.py`) | **285 identici** sul codice finale: i 273 precedenti invariati (la 60 dopo lo script reso indipendente dalla scheda, E8), 12 nuovi (284–295, `tests/sim/storage_v123.txt`) | **273 identici** alla v1.22.1: gli script della v1.22.1 eseguiti con i simulatori del Pico 2 W compilati dai due codici |
| Relay AI | 15/15 | — |

## 8. Firmware e memoria

Build Release `--clean`, Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1, nessun
warning del compilatore.

| | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **3 774 408 B** (`__flash_binary_end` = `0x103997C8`), +15 812 B sulla v1.22.1 (lettore, migrazione, schermata, voce `[FLASHOLD]`, E1, E10); 24 % della partizione nuova da 15 712 256 B, budget 14 141 030 B; sotto i soffitti: 288 824 B al record della v1.8.0 (0x3E0000), 423 992 B al LittleFS della v1.22.1 (0x401000) | **1 957 784 B**, come la v1.22.1: **13 byte diversi**, le 8 cifre della versione in quattro stringhe («1.22.1» → «1.23.0») e 5 caratteri della data di compilazione («Nov 29» → «Dec  5»); con `VERSION` 1.22.1 l'immagine era identica byte per byte (stesso SHA-256) |
| Mappa del linker | 5 simboli vietati (`lfs_format`, `lfs_file_write`, `lfs_remove`, `lfs_mkdir`, `LittleFsFileSystem`), nessuno nell'immagine | 231 oggetti e simboli esclusi (anche `2fx4fmig`), nessuno nell'immagine; **1 970 simboli con gli stessi indirizzi della v1.22.1** (e i 6 119 di `arm-none-eabi-nm`) |
| RAM statica | `__end__` = `0x2004CD5C` (+136 B: `Context` e `Firmware` della Plus); heap SRAM 176 804 B | invariata (`0x2004A8CC`) |
| Frame di stack | massimo invariato `libs::FolderSource::poll` 2 080 B; `SystemApp::enter` 1 888 B | invariati |
| UF2 | 7 549 440 B, SHA-256 `4af83ab309147fb88778b67467224563c143c463b39334a57a4110e375f52a54` | 3 916 288 B, SHA-256 `8c4ee7db9f3f81ecaa58f0ad7c77cf08cddb90d4ee8e7a15d207b44eab5b3965` |

## 9. Cancello

| Controllo | Esito |
|---|---|
| Base | `main` fermo a `0c84348` (v1.22.1) |
| Analisi prima del codice | `f95edda` (ANALISI_FONTI_v1.23.0, D1–D17; D18–D23 aggiunte durante lo sviluppo, §11) |
| `tests/run_host_tests.sh` (due profili) | 86/86 e 55/55 |
| `--sanitize --tsan` | Plus 86/86 e TSan, Pico 2 W 55/55 e TSan, sul codice finale |
| `architecture_test` | nessun percorso dei file dell'utente verso LittleFS sulla Plus, record e autosalvataggio senza file system (3 667 controlli) |
| Migrazione | tutti i casi della richiesta coperti (§5): corrente tolta a ogni passo, SD assente/piena/protetta/estratta, conflitti con la copia completa, immagine da 1 MB, LittleFS vuoto o corrotto mai formattato, `.pceact` in conflitto con la sua immagine, `EACT` a tre livelli, flash **reale** della v1.22.1 |
| Fuzzing ≥ 300 s | 7 harness (8 giri) sul codice finale da 301 a 321 s, nessun crash, timeout o artefatto; E10 trovato e corretto |
| Simulatore | Plus 285/285 identici (12 nuovi); Pico 2 W 273/273 identici alla v1.22.1 |
| Prestazioni | stato di lavoro: 0 operazioni sulla SD; tempi uguali alla v1.22.1 (§6) |
| Relay | 15/15 |
| Firmware | due schede `--clean`, nessun warning; Plus 3 774 408 B (24 % della partizione nuova, sotto i due soffitti delle migrazioni); Pico 2 W 1 957 784 B, 13 byte diversi dalla v1.22.1 (versione e data), stessa mappa dei simboli |
| Hardware | **nessuna prova**: HW-372…HW-391 in [HARDWARE_TEST_v1.23.0.md](../HARDWARE_TEST_v1.23.0.md) |
| Documentazione | ANALISI_FONTI e SVILUPPO v1.23.0, STORAGE, PICO_PLUS_2W, HARDWARE, FILE_FORMATS, PCGRAPH_FORMAT, EACTIVITY, GEOMETRY, GRAPH_PARITY, INSTALLATION, PROGRAM, PYTHON, RUN_MATRIX, APPLICATIONS_ARCHITECTURE, ARCHITECTURE, FEATURE_MATRIX, ROADMAP, BUILD_STATUS, CHANGELOG, TESTING, HARDWARE_TEST_v1.23.0, releases/v1.23.0, docs/README, README, CONTINUE, VERSION |
