# Analisi delle fonti — v1.23.0: tutti i file dell'utente sulla microSD e partizione del firmware allargata

Scritto **prima** del codice della v1.23.0 (fase 0). Obiettivo della
versione, **solo sulla Pimoroni Pico Plus 2 W**:

1. ogni file che l'utente salva, apre, importa o esporta va sulla **microSD**
   (`userFiles()` restituisce solo la scheda; nessun percorso porta più a
   LittleFS);
2. il **record del workspace** (0xEFF000, 1 MiB, A/B con CRC) resta l'unico
   posto dello **stato di lavoro**, che non tocca mai la SD;
3. la partizione del firmware cresce da 4 MiB fino al settore diagnostico,
   spostato subito prima di BTstack (0xEFC000); BTstack, record e ultimo
   settore non si muovono;
4. i file della flash interna (LittleFS della v1.9.0…v1.22.1 a 0x401000) si
   **copiano sulla microSD** senza mai formattare quell'area, con le
   interruzioni di corrente, la SD assente, piena o protetta e i conflitti
   gestiti senza perdite.

Il **Raspberry Pi Pico 2 W resta congelato**: la sua immagine deve essere
identica alla v1.22.1 salvo la versione (confronto byte per byte con la build
della v1.22.1, 245 schermate del simulatore identiche, mappa del linker
invariata). Tutto il codice nuovo è dietro `FXAI_BOARD_PICO_PLUS_2W` o in file
compilati solo per la Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; cancello completo (due profili, ASan/UBSan,
TSan, fuzzing ≥ 300 s per harness nuovo o toccato, simulatore, firmware delle
due schede, relay); un test per voce; HARDWARE_TEST con numerazione continua
(da **HW-372**); nessun «TESTED ON HARDWARE» senza prova fisica. Le scelte
tecniche hanno una risposta scritta qui (§8) senza chiedere conferme.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `0c84348` (v1.22.1, merge della PR #6) | punto di partenza; il tag `v1.22.1` **non esiste** nel repository (CONTINUE: «da creare dopo il merge»): i generatori «della v1.22.1» sono compilati contro `0c84348` (worktree separato, §7.3) |
| 2 | LittleFS v2.11.3 (`third_party/littlefs`, BSD-3-Clause): `lfs.h`, `lfs.c`, `SPEC.md` | superblocco nella coppia di metadati dei blocchi 0 e 1, `block_count` nel superblocco, opzione `LFS_READONLY` (80 punti in `lfs.c`, 15 in `lfs.h`: niente `lfs_format`, `lfs_file_write`, `lfs_remove`…) |
| 3 | FatFs R0.16 (`third_party/fatfs`), `src/fatfs_store.cpp` | `status()` con la scheda già montata legge solo il card detect e lo stato del dispositivo (nessun accesso alla SD): usabile per sapere se la scheda c'è |
| 4 | `docs/STORAGE.md`, `docs/PICO_PLUS_2W.md`, `docs/FILE_FORMATS.md`, `docs/PCGRAPH_FORMAT.md`, `docs/EACTIVITY.md` | mappa della flash, record, formati dei file e riferimenti tra file |
| 5 | pico-sdk 2.2.0 (`/opt/sdk/pico-sdk`), erratum RP2350-E10 (PR #2412) | ultimo settore mai scritto; aggiornamento via UF2 che scrive solo i blocchi dell'immagine |

### 1.1 Punto di partenza verificato

| Controllo | Esito |
|---|---|
| `main` | `0c84348` (v1.22.1); branch di lavoro `claude/zen-albattani-zmbih1` allo stesso commit, albero pulito |
| Firmware della v1.22.1 (build `--clean` di riferimento in un worktree separato, Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1) | Plus **3 758 596 B** (89,6 % di 4 MiB, budget 3 774 873 B), SRAM statica 316 628 B; Pico 2 W **1 957 784 B**, SRAM statica 307 404 B; nessun warning del compilatore (solo l'avviso di CMake su `picotool`); conservati per il confronto byte per byte |
| Uso di LittleFS oggi | `board::internalFileSystem()` (host e Pico) → `Platform::internalFiles()` → `userFiles()` quando SYSTEM › «Archivio file» = Flash interna; in più la migrazione dei `.pcprog` di Program e degli script di `PICOCALC/PY` (`program_app.cpp:1239`, `python_app.cpp:655`) e la prova `INT` di DIAG |
| `ensureMounted()` di `src/flash_fs.cpp` | se `lfs_mount` fallisce **formatta** la partizione: con la mappa nuova cancellerebbe i file della flash; la v1.23.0 non deve mai eseguire questo codice sulla Plus (§5.2) |

## 2. Inventario: ogni punto che apre, salva, elenca o cancella file

Ricerca su `src/` di `files::FileSystem`, `userFiles`, `LittleFsFileSystem`,
`flash_fs`, `internalFiles`, `internalFileSystem`, `platform.files()`,
`fileStore`, `TypedStore`, `TypedFileMenu`, `readAll`, `writeAtomic`,
`recover`, `csv::`. «userFiles» = l'archivio scelto in SYSTEM nella v1.22.1
(SD o LittleFS); «SD» = sempre la scheda.

| Modalità / modulo | Dove | Operazioni sui file | v1.22.1 | v1.23.0 (Plus) |
|---|---|---|---|---|
| **Graph** | `src/apps/graph_files.cpp` (`GraphApp::fileSystem`, progetti, file manager), `graph_plot.cpp:1778–1802` (Store/Recall Pict, BG‑V, `.bmp`, cartelle di PICT), `graph_app.cpp:97,110,847` (overlay richiamato all'ingresso, Store Pict dallo SKETCH, nome già usato) | NEW, OPEN, SAVE, SAVE·AS, RENAME, DELETE di `.pcgraph` in `GRAPH`; `.pcpict` in `PICT` (anche nelle cartelle) e `CAPT`; sfondo e overlay | userFiles | SD (via `userFiles`) |
| **Table** | — (LISTMEM scrive nelle liste del record) | nessuna | — | invariato |
| **Run-Matrix** | `src/apps/run_matrix_app.cpp:519` (CAPTURE), `src/graph_commands.cpp:215,318,327` (StoPict/RclPict dei comandi grafici: solo percorsi, la lettura è di Graph) | `.pcpict` in `CAPT` e `PICT` | userFiles | SD |
| **Editor delle matrici** | `src/apps/matrix_editor.cpp:195–225` | CSV in `PICOCALC/CSV` (`csv::list/save/load`) | userFiles | SD |
| **Statistics** | Pico 2 W `src/apps/statistics_app.cpp:312–349`; Plus `statistics_plus_app.cpp:980–1005` | CSV delle liste | userFiles | SD |
| **3D Graph** | `src/apps/graph3d_plot.cpp:262–269, 445, 640, 655–665` | Store Pict (`PICT`), CAPTURE (`CAPT`) | userFiles | SD |
| **eActivity** | `src/apps/eactivity_app.cpp:349–420` (cartella, elenco con `recover`, lettura e scrittura), `:1323, :1346` (immagini e loro elenco), `:1477, :1637` (recupero, DELETE) | `.pceact` in `PICOCALC/EACT` fino a tre livelli di cartelle; righe immagine da `PICT` e `CAPT` | userFiles | SD; in più la vista della cartella dei conflitti (§6.4) |
| **Geometry** | `src/apps/geometry_app.cpp:280–310, 530, 661, 1043–1046` | `.pcgeo` con `TypedFileMenu`; sfondo da `PICT`; Store/Recall Pict | userFiles | SD |
| **Picture Plot** | `src/apps/picture_plot_app.cpp:32, 55–59, 117, 168–176` | `.pcplot` con `TypedFileMenu`; sfondo ed elenco delle immagini da `PICT` e `CAPT` | userFiles | SD |
| **Spreadsheet, Dyna Graph, Recursion, Conic Graphs, Financial** | `TypedFileMenu` (`src/apps/mode_shell.cpp:258–330`: `storeOf` → `userFiles`) da `spreadsheet_app.cpp:35`, `dyna_app.cpp:34`, `recursion_app.cpp:35`, `conic_app.cpp:35`, `financial_app.cpp:49` | `.pcsheet`, `.pcdyna`, `.pcrecur`, `.pcconic`, `.pcfin` (magie `PCSH`, `PCDY`, `PCRC`, `PCCN`, `PCFN`) | userFiles | SD |
| **Link** | `src/apps/link_app.cpp:55–241` | invio dei file di ogni tipo (`TypedStore::list`), ricezione dei pacchetti `.pclink` in `LINK`, estrazione dei file ai loro percorsi (`writeAtomic`); il workspace passa come record | userFiles | SD |
| **Memory** | `src/apps/memory_app.cpp:29–63` | elenco dei file per tipo, DELETE | userFiles | SD |
| **Program** | `src/apps/program_app.cpp:511` (`sd()`), `:1239–1260` (migrazione), `src/code_store.cpp`, `program_lib.cpp`, `lib_manager.cpp` | sorgenti in `PICOCALC/CODE/<LING>`, librerie `LIB`, `LIBDATA`; migrazione dei `.pcprog` di `PICOCALC/PROG` dalla **flash interna** e dalla SD | SD, migrazione anche da LittleFS | SD; la migrazione legge `PICOCALC/PROG` solo dalla SD, dove la copia della v1.23.0 ha portato i file della flash |
| **Python** | `src/apps/python_app.cpp:399` (`sd()`), `:655–665` (migrazione), `src/python_files.cpp` | script in `PICOCALC/CODE/PY`, `import` da `LIB/PY`; migrazione di `PICOCALC/PY` dalla **flash interna** e dalla SD | SD, migrazione anche da LittleFS | SD (come Program) |
| **SYSTEM** | `src/apps/system_app.cpp:63, 92` («Archivio file»), `:159–160` (DIAG `SD` e `INT`) | scelta dell'archivio; prove di scrittura in `PICOCALC/DIAG` sulle due memorie | — | voce tolta; DIAG `INT` diventa la lettura del LittleFS vecchio in sola lettura (§5.4) |
| **Comuni** | `src/apps/widgets.cpp:18` (`userFiles`), `src/csv_io.cpp`, `src/typed_files.cpp` (`TypedStore`), `src/file_store.cpp` (`readAll`, `writeAtomic`, `recover`, `statusMessage`), `src/diagnostics.cpp:37` | | | `userFiles` = SD; messaggi della SD assente/piena/protetta (§6.5) |
| **Piattaforma** | `include/app.hpp:37` (`Platform::internalFiles`), `include/board_platform.hpp:33`, `include/board_port.hpp:58`, `src/platform/pico/board_pico.cpp:374, 413`, `src/platform/host/board_host.cpp:28, 77` | LittleFS sulla partizione | | `internalFiles()` = `nullptr` sulla Plus; `internalFileSystem()` solo sul Pico 2 W; la Plus ha il LittleFS vecchio solo per la migrazione (§5) |
| **Simulatore e strumenti** | `src/platform/host/simulator.cpp` (`sdcopy`, `sd off\|on\|ro`), `tools/sd_image_tool.cpp` | scheda in RAM o immagine FAT | | in più `flashcopy` per mettere file nel LittleFS vecchio simulato (schermate della migrazione) |
| **Test** | `tests/internal_fs_test.cpp`, `typed_files_test.cpp`, `lists_csv_test.cpp`, `statistics_flow_test.cpp:182`, `system_diag_test.cpp:59, 99`, `board_profile_test.cpp:124`, `matrix_test.cpp:370`, `python_flow_test.cpp:66`, `program_flow_test.cpp:89` | provano LittleFS come archivio dell'utente | | sulla Plus provano la SD e la migrazione; sul Pico 2 W restano come sono |

Nessun altro punto: `src/storage.cpp`, `src/workspace.cpp`,
`src/workspace_sections.cpp` e `Firmware::saveNow()` non includono
`file_store.hpp` né chiamano un `FileSystem` (lo stato di lavoro non tocca la
SD già nella v1.22.1; `architecture_test` lo renderà un controllo, §7).

## 3. Record del workspace: che cosa resta dove

Tutto ciò che sta oggi nel record **resta nel record** (nessuna sezione,
nessun campo e nessun limite cambiano, salvo la sezione nuova `0x0001`).

| Contenuto del record (`Workspace`, `src/workspace.cpp`, `workspace_sections.cpp`) | Dove nella v1.23.0 |
|---|---|
| `Settings`: Input/Output, angolo, Display, complessi, forme esatte, Frac Result, luci, Wi-Fi, relay, AI, Mode Base-N, Simplify, formato CSV, liste di Statistics, List File, Sub Name, ultima regressione | record (il byte dell'archivio si legge e si riscrive `MicroSd`, §8 D2) |
| `memory`: A–Z, r, θ, Ans con le forme esatte | record |
| `history`: cronologia di Run-Matrix (200 righe sulla Plus) con risultati, viste, ENG, ◢ | record |
| `matrices`: Mat/Vct A–Z, **MatAns**, VctAns, **ListAns** | record |
| `lists`, `listNames`, `listFiles`: List 1–26 dei sei List File con i sottonomi | record |
| `functions`, `view`, `graph` (Setup, 6 V-Window, 20 G-Mem, SKETCH, grafici dei comandi, Dual Screen `0x0104`), `table` (`0x0106`) | record (il **nome** del progetto aperto e il **percorso** dell'overlay sono riferimenti a file della SD, §4) |
| `equation`: SIML, POLY, Solver, disequazioni, SimRes/PlyRes | record |
| `graph3d`: funzioni, V-Window, Setup, 3D G-Mem, 3D V-Win | record |
| `functionMemories`, `strings`, `modeVars` (Dyna, Recursion, TVM, an+1) | record |
| `chat`: conversazioni AI | record |
| `eactivity` (`0x0102`): cartella dell'elenco, ultimo documento, memorie del menu principale e parti salvate durante una striscia | record; il **documento** aperto è in RAM e il suo file sulla SD |
| sezioni delle modalità: Spreadsheet `0x0103`, Dyna `0x0105`, Recursion `0x0107`, Conic `0x0108`, Program `0x010A`, Financial `0x010B`, Link `0x010D`, Geometry `0x0110`, Picture Plot `0x0111`, Python `0x0114`, Statistics `0x0101`, Distribution `0x0117`, Conversion `0x0113` | record (i nomi dei file aperti sono riferimenti, §4) |
| `preservedSections` (sezioni di firmware più nuovi) | record, riscritte intatte |
| **nuovo**: sezione `0x0001` «Archivio» v1: migrazione della flash finita (conteggi, cartella dei conflitti) | record (§5.3) |

Casi che non rientrano chiaramente in una riga (decisioni in §8):

| Elemento | Scelta | Motivo |
|---|---|---|
| Testo aperto nell'editor di Program o Python, documento aperto di eActivity | RAM (come oggi), il file sulla SD | è un file dell'utente in modifica, non stato del record; il record ha i limiti di 511 KB e gli editor arrivano a 4 MB |
| Indice delle librerie `PICOCALC/LIB/.cache/index.json`, giornale `LIB/.tmp`, password `CODE/.passwords` | SD (come dalla v1.20.0) | appartengono ai file che descrivono; si leggono solo aprendo LIB o un file protetto, mai nell'autosalvataggio |
| Statistiche e ultimo pacchetto di Link (`0x010D`) | record | stato della modalità; i pacchetti `.pclink` sono file sulla SD |
| Cartella di prova di DIAG (`PICOCALC/DIAG`) | SD, temporanea | prova della scheda; DIAG non scrive più nella flash interna (§5.4) |
| Settore diagnostico (0xEFC000) | flash | non contiene dati dell'utente (prova flash/PSRAM) |
| Stato della migrazione | record (`0x0001`) | deve sopravvivere senza SD e senza il LittleFS vecchio |

## 4. Formati che contengono il nome di un altro file

| Formato | Riferimento | Come si risolve | La migrazione lo tiene valido? |
|---|---|---|---|
| `.pceact` (righe immagine, `eactivity.cpp`, `eactivity_app.cpp:1320–1350`) | nome `NOME.pcpict` (8 caratteri, `validName`) | cercato in `PICOCALC/PICT`, poi in `PICOCALC/CAPT` | sì: ogni file resta nello **stesso percorso** e con lo **stesso nome**; nella cartella dei conflitti la struttura è la stessa e eActivity la apre come radice (§6.4) |
| strisce dei `.pceact` (parti del workspace, `encodeParts`) | parte Graph: `settings.background` (memoria PICT n → `PICT/PICTnn.pcpict`) e `settings.backgroundFile` (percorso assoluto `PICOCALC/PICT/…`); parti `0x40 + AppId`: Geometry (`background` in `PICT`, nome del `.pcgeo`), Picture Plot (`background` in `PICT`/`CAPT`, nome del `.pcplot`), Spreadsheet (nome del `.pcsheet`) | dalla modalità della striscia, con `userFiles` | sì, come sopra; per un documento aperto dalla cartella dei conflitti `userFiles` vede quella cartella come `PICOCALC` anche nelle strisce, quindi anche i percorsi assoluti si risolvono nella copia (§6.4) |
| `.pcgraph` (`graph_file.cpp:188–196`) | `background=` (memoria PICT), `bgfile=` (percorso assoluto), `overlay=` (percorso assoluto in `CAPT`/`PICT`) | Graph con `userFiles` | sì (stesso percorso); nella copia dei conflitti tramite la radice di eActivity per le strisce; aprendo il progetto da Graph valgono i file della cartella principale |
| `.pcplot` (Picture Plot, magia `PCPP`, `picture_plot.cpp:32, 56`) | `background` (nome in `PICT`/`CAPT`), `file` | come sopra | sì |
| `.pcgeo` (`geometry_file.cpp:56, 246`) | `background` (nome in `PICT`), `file` | come sopra | sì |
| `.pcsheet`, `.pcdyna`, `.pcrecur`, `.pcconic`, `.pcfin` | nessuno (il nome del file solo nella sezione del record) | — | — |
| `.pclink` | percorsi `PICOCALC/…` dei file contenuti | scritti alla ricezione | sì (non dipendono dall'archivio) |
| `.pcprog`, `.py`, `.c`, `.cpp`, `.cs`, `.java`, librerie | `import`/inclusioni per nome nella cartella e in `LIB` | SD | non toccati (erano già sulla SD; i `.pcprog` di `PROG` copiati dalla flash si migrano come prima) |
| record | Graph `project` (nome in `GRAPH`), `overlay`, `backgroundFile`; eActivity `folder`, `lastFile`; `sheet.file`, `geometry.file`, `pictplot.file`, `pictplot.background`, `geometry.background`; Program `lastFile`/recenti e Python `lastScript` (SD) | dalla modalità | sì per i file senza conflitto; per un file **in conflitto** il nome del **file aperto** si toglie (il SAVE chiede il nome e non scrive sopra il file della SD) e i **percorsi** assoluti dell'overlay e dello sfondo si spostano nella copia (§8 D9) |

Regola che ne discende: **nessun file si rinomina mai**. Un file della flash
va nello stesso percorso sulla SD; se lì c'è già un file diverso, quello della
SD resta e la **copia completa** della flash (tutti i file, non solo quelli in
conflitto) va in `PICOCALC/FLASHOLD/` con la stessa struttura: così ogni
documento della copia ritrova le immagini e gli sfondi che aveva nella flash,
anche quelli che non erano in conflitto (un `.pceact` senza conflitto che usa
un'immagine in conflitto vede nella cartella principale l'immagine della SD e
nella copia la sua).

## 5. Flash della Plus: mappa nuova e LittleFS vecchio

### 5.1 Mappa

| Area | v1.9.0…v1.22.1 | v1.23.0 |
|---|---|---|
| Firmware | 0x000000–0x3FFFFF (4 MiB) | **0x000000–0xEFBFFF (15 712 256 B ≈ 14,98 MiB)** |
| Settore diagnostico | 0x400000 | **0xEFC000** (subito prima di BTstack) |
| LittleFS | 0x401000–0xEFCFFF (11 517 952 B, 2 812 blocchi) | **nessuno**: l'area è nella partizione del firmware; il LittleFS vecchio vi resta finché l'immagine non lo raggiunge e si legge solo per la migrazione |
| BTstack | 0xEFD000 (8 KB) | invariato |
| Record del workspace | 0xEFF000–0xFFEFFF | invariato |
| Ultimo settore | 0xFFF000 mai scritto | invariato |

Budget al 90 % della partizione nuova: margine 1 571 226 B (10 %
arrotondato per eccesso come prima: 419 431 B su 4 MiB), budget
**14 141 030 B**. In più due **soffitti** dell'immagine, controllati a ogni
build finché le migrazioni ci sono:

| Soffitto | Valore | Perché |
|---|---|---|
| record della v1.8.0 (`kLegacyRecordOffset`) | immagine **< 0x3E0000** (4 063 232 B) | il record della v1.8.0 è a 4 MiB − 128 KB: un'immagine che lo raggiunge lo sovrascrive durante l'aggiornamento via UF2 e la sua regione si disattiva (`FlashRegion` sopra `__flash_binary_end`) |
| LittleFS vecchio | immagine **≤ 0x401000** (4 198 400 B) | il LittleFS vecchio comincia a 0x401000 |

Con il budget del 90 % di 4 MiB il primo soffitto era sempre rispettato;
con la partizione nuova non più (il budget arriva a 14 MB): senza il controllo
una versione futura più grande perderebbe in silenzio l'importazione della
v1.8.0 (errore trovato nell'analisi, §8 D13).

### 5.2 LittleFS in sola lettura

- Nel firmware della Plus `lfs.c` si compila con **`LFS_READONLY`**:
  `lfs_format`, `lfs_file_write`, `lfs_remove`, `lfs_rename`, `lfs_mkdir`
  non esistono nell'immagine (controllo della mappa del linker: simboli
  esclusi sulla Plus). `src/flash_fs.cpp` (`LittleFsFileSystem`, quello che
  formatta) non si compila nel firmware della Plus.
- Lettore nuovo `src/legacy_fs.cpp` (solo Plus): monta con la **vecchia
  geometria** (blocchi da 4 KB, `block_count` 2 812, pagine da 256 byte, cache
  512 byte, `read_size` 16), su una regione della flash **di sola lettura**
  (0x401000, 11 517 952 B); `prog`/`erase` del dispositivo a blocchi non
  esistono con `LFS_READONLY` e sull'host (dove `lfs.c` resta completo per i
  test) rispondono `LFS_ERR_IO`.
- L'unica scrittura nell'area: l'**invalidazione del superblocco**
  (cancellazione dei blocchi 0 e 1, la coppia di metadati della radice) con
  una regione a parte di **due settori** (0x401000–0x402FFF), usata solo dopo
  che il record dice «migrazione finita».
- La regione è attiva solo se sta sopra la fine dell'immagine e dentro il chip
  (UF2 della Plus copiato su un Pico 2 W da 4 MB: 0x401000 è oltre il chip,
  niente lettura né cancellazione).

### 5.3 Sezione `0x0001` «Archivio» (record v12, versione 1)

Scritta solo quando una migrazione è finita. Campi: `u8` esito (1 = finita),
`u32` file copiati, `u32` file uguali saltati, `u32` conflitti, `u32` file
illeggibili lasciati su conferma, `u32` cartelle, `u16` + testo della cartella
dei conflitti (`""` se nessuna, al più 8 caratteri `validName`), `u32` CRC
dell'elenco migrato (percorsi, dimensioni, CRC dei contenuti). Una versione
vecchia (≤ v1.22.1) non la conosce e la **conserva** (`preservedSections`);
il Pico 2 W non la scrive.

### 5.4 DIAG

- Gruppo MEM (`sysinfo::formatMemory`): la riga «LittleFS … workspace …»
  diventa sulla Plus «partizione firmware 14,98 MB, settore diag 0xEFC000,
  workspace 1 MB (A/B)» e una riga «flash v1.22.1: LittleFS … (migrazione …)».
- Prova `INT`: sulla Plus non scrive più nella flash; monta il LittleFS
  vecchio **in sola lettura** e dice se c'è, quanti file contiene e lo stato
  della migrazione (in sospeso / finita / area libera). La prova `SD` resta.

### 5.5 Migrazione del workspace della v1.8.0

`board::legacyStorageFlash()` legge 0x3E0000–0x3FFFFF solo se lì non c'è
l'immagine; con la mappa nuova la regione è ancora dentro la partizione del
firmware e sopra l'immagine (3,76 MB < 3,875 MB): resta corretta. Smetterà di
essere possibile quando l'immagine raggiungerà **0x3E0000 (4 063 232 B)**: il
controllo di build del §5.1 obbliga quella versione a togliere l'importazione
della v1.8.0 (e a scriverlo nelle note di rilascio: chi è ancora alla v1.8.0
passa prima da una versione ≤ v1.23.0).

## 6. Progetto della migrazione

### 6.1 Stati

| Stato (`fmig::State`) | Quando | Che cosa vede l'utente |
|---|---|---|
| `Absent` | blocchi 0 e 1 del LittleFS vecchio cancellati (mai formattato, o già invalidato) | niente |
| `Pending` | il LittleFS vecchio si monta (superblocco valido) | all'avvio con la SD: schermata della copia; senza SD: avviso «File della flash interna da copiare: inserire la microSD (i file restano intatti nella flash)» |
| `Unreadable` | i blocchi 0/1 non sono cancellati ma il montaggio fallisce | avviso e schermata con «flash interna illeggibile»; nessuna formattazione; si chiude solo con conferma |
| `Running` | copia in corso (StepTask) | barra di avanzamento, file corrente, AC interrompe |
| `Done` | sezione `0x0001` scritta e superblocco invalidato | riepilogo, rapporto sulla SD |

Un superblocco **valido** dopo una migrazione finita (ritorno alla v1.22.1 che
ha formattato e scritto file nuovi, §6.6) riporta a `Pending`: i file nuovi si
copiano come gli altri.

### 6.2 Algoritmo (`src/flash_migration.cpp`, solo Plus)

1. **Piano**: visita del LittleFS vecchio (cartelle comprese, anche vuote; i
   tre livelli di `EACT` e oltre); per ogni file un salvataggio interrotto
   della v1.22.1 si risolve **in sola lettura** con le regole di
   `recoverFile`: `X.tmp` con `X` presente si ignora; `X.tmp` con `X.bak` e
   senza `X` vale come `X`; `X.tmp` da solo (salvataggio nuovo non finito) si
   ignora; `X.bak` senza `X` vale come `X`; i `.tmp`/`.bak` non si copiano mai.
2. **Confronto** con la SD per ogni file: assente → da copiare; presente con
   lo stesso contenuto (dimensione e CRC-32 letti a blocchi) → saltato;
   presente e diverso → **conflitto** (la SD non si tocca).
3. **Copia** a blocchi (StepTask, al più ~16 KB per passo): `percorso.tmp`
   scritto, chiuso, riletto con il CRC, poi rinominato nel percorso (la stessa
   sequenza di `writeAtomic`; il file finale non esiste, quindi niente `.bak`).
   Un `.tmp` rimasto da un'interruzione si toglie prima (`recover`).
4. **Conflitti**: se ce n'è almeno uno, **tutti** i file della flash vanno
   anche in `PICOCALC/FLASHOLD/<percorso senza PICOCALC/>` (file fuori da
   `PICOCALC`: `FLASHOLD/ROOT/…`); se `FLASHOLD` contiene già un file diverso
   dallo stesso percorso della flash si usa `FLASHOL1`…`FLASHOL9` (nomi da 8
   caratteri che passano `files::validName`). La scelta è stabile tra un
   riavvio e l'altro (i file già copiati sono uguali).
5. **Verifica finale**: ogni file della flash ha sulla SD una copia uguale
   (nel percorso o nella cartella dei conflitti); le cartelle esistono.
6. **Rapporto** `PICOCALC/FLASHMIG.txt` (scrittura atomica): copiati,
   saltati, conflitti con la cartella, illeggibili.
7. **Record**: sezione `0x0001` e i riferimenti del §4 corretti, salvataggio
   del record **subito** (non aspetta l'autosalvataggio).
8. **Invalidazione** del superblocco (blocchi 0 e 1).

Interruzioni: prima del passo 7 un riavvio ricomincia dal piano (i file già
copiati sono uguali e si saltano, un `.tmp` incompleto si toglie); tra 7 e 8 il
superblocco è ancora valido: il piano trova tutto uguale e la migrazione
finisce subito. Nessun doppione e nessuna perdita in ogni punto (test §7).

### 6.3 Senza SD, SD piena, protetta, estratta

| Caso | Comportamento |
|---|---|
| SD assente all'avvio | stato `Pending`, avviso; il firmware controlla la presenza (card detect, nessuna lettura) ogni 2 s solo nel menu principale; quando la scheda c'è la copia riparte |
| SD piena (prima o durante) | la copia si ferma («microSD piena: liberare N KB»), nessun file parziale (il `.tmp` si toglie), riprende con F1 o al riavvio |
| SD protetta in scrittura | scrittura di prova rifiutata → «microSD protetta in scrittura»; i file restano nella flash |
| SD estratta a metà | l'operazione fallisce, il `.tmp` resta sulla scheda e si toglie alla ripresa; stato `Pending` |
| AC | «Break»: stato `Pending`, ripresa con F1 o al riavvio |

### 6.4 Cartella dei conflitti in eActivity

Sulla Plus l'elenco di eActivity, alla radice di `PICOCALC/EACT`, mostra una
voce **`[FLASHOLD]`** (una per ogni cartella dei conflitti che contiene
`EACT`). Entrando, eActivity imposta una **radice dei file** della sessione
(`Context::setFileRoot`): finché eActivity o una sua striscia sono la modalità
attiva, `userFiles()` restituisce la SD vista con `PICOCALC/FLASHOLD` al posto
di `PICOCALC` (`files::RootedFileSystem`), quindi documento, righe immagine e
sfondi delle strisce si risolvono nella copia senza toccare il codice delle
altre modalità. EXIT dalla radice della copia o la chiusura del documento
tolgono la radice; in qualunque altra modalità `userFiles()` è la SD normale.

### 6.5 Messaggi dei file senza SD (Plus)

`files::statusMessage` sulla Plus: `NoCard` → «microSD assente: inserire la
microSD»; `Full` → «microSD piena: liberare spazio»; `IoError` → «errore di
lettura/scrittura della microSD (scheda estratta o protetta?)». Le modalità
già scrivono «Storage ERROR: …» con questi testi; le modalità restano usabili
con lo stato del record. Il Pico 2 W tiene i testi della v1.22.1.

### 6.6 Ritorno alla v1.22.1 dopo la migrazione

La v1.22.1 legge il record (la sezione `0x0001` sconosciuta si conserva; il
byte dell'archivio vale microSD, quindi i file si cercano sulla SD, dove ci
sono tutti). Alla prima operazione sulla flash interna (archivio = Flash
interna o DIAG `INT`) trova il superblocco invalidato e **formatta** un
LittleFS vuoto: nella flash non c'era più nulla da perdere. Se poi si salvano
file nuovi nella flash e si torna alla v1.23.0, il superblocco è di nuovo
valido e quei file si copiano sulla SD come la prima volta.

## 7. Piano dei test

### 7.1 Suite nuove

| Suite | Cosa prova |
|---|---|
| `flash_migration_test` (Plus) | modello NOR (`RamFlash`) con un LittleFS scritto dal codice di LittleFS; interruzione di corrente **a ogni operazione** della SD e alla scrittura del record; SD assente, piena (prima e a metà), protetta, estratta a metà; nomi in conflitto (stesso contenuto saltato, contenuto diverso → copia completa in `FLASHOLD`, `FLASHOL1` se `FLASHOLD` è occupata); immagine da 1 MB; LittleFS vuoto; mai formattato; corrotto (superblocco rovinato: nessuna formattazione, stato `Unreadable`; un file con un blocco rovinato: gli altri si copiano, quello si segnala); `.tmp`/`.bak` della v1.22.1; cartelle vuote e `EACT` a tre livelli; un `.pceact` con un'immagine in conflitto che nella cartella a parte apre ancora la sua immagine (e una striscia Graph con lo sfondo); riferimenti del record; ritorno alla v1.22.1 e nuova migrazione; i blocchi del LittleFS vecchio non cambiano mai prima del record |
| `flash_migration_v1221_test` (Plus) | fixture `tests/fixtures/littlefs_v1_22_1_plus.inc`: un LittleFS **reale** scritto dalla v1.22.1 (generatore `gen_littlefs_v1_22_1.cpp.txt` compilato contro `0c84348`), con il record della v1.22.1 (archivio = Flash interna): tutti i file sulla SD, identici byte per byte, le modalità li aprono; lo stesso LittleFS letto da un lettore compilato con `LFS_READONLY` |
| `storage_split_test` (Plus) | la SD avvolta in un contatore: autosalvataggio, apertura di ogni modalità, cronologia di Run-Matrix e disegno = **0 operazioni** sulla SD; ogni modalità che salva file: salvataggio e riapertura dalla SD, messaggio senza SD, SD piena e protetta; un file aperto con la SD estratta (eActivity, Program, Python) resta in memoria e si salva quando la SD torna, si scarta solo con conferma; tempi dell'autosalvataggio e dell'apertura delle modalità confrontati con la v1.22.1 |

### 7.2 Suite cambiate

`architecture_test` (nessun percorso dei file dell'utente verso LittleFS
sulla Plus: solo `legacy_fs.cpp` e `flash_migration.cpp` includono `lfs.h`,
nessuna modalità usa `internalFiles`; `storage.cpp`, `workspace*.cpp` e
`firmware.cpp` non usano la SD nel salvataggio del record),
`board_profile_test` (mappa nuova, soffitti, regioni della migrazione, UF2
sbagliato), `system_diag_test` (SYSTEM senza «Archivio file», DIAG `INT` in
sola lettura), `internal_fs_test`, `typed_files_test`, `lists_csv_test`,
`statistics_flow_test`, `matrix_test`, `python_flow_test`,
`program_flow_test` (sulla Plus la SD, sul Pico 2 W come prima),
`workspace_v1221_test` (record della v1.22.1 con archivio = Flash interna:
letto, byte riscritto microSD).

### 7.3 Fuzzing, simulatore, firmware

- `fuzz_migration` (nuovo): alberi LittleFS casuali (nomi, cartelle vuote e
  profonde, file da 0 a 300 KB, `.tmp`/`.bak`), file già sulla SD uguali o
  diversi, guasti casuali della SD (assente, piena, protetta, estratta,
  corrente tolta dopo n byte) e riavvii; invarianti: nessun file della SD
  sovrascritto con un contenuto diverso, i blocchi del LittleFS vecchio
  identici prima della fine, alla fine ogni file leggibile della flash ha una
  copia uguale sulla SD, nessun `.tmp` rimasto, la migrazione ripetuta non
  cambia nulla.
- Toccati: `fuzz_workspace` (sezione `0x0001`), `fuzz_eactivity` (radice dei
  file), `fuzz_typedfile`.
- Simulatore: schermate dopo la **283**: messaggio senza SD, avviso della
  migrazione in sospeso, avanzamento, fine con e senza conflitti, SYSTEM senza
  la voce dell'archivio, eActivity nella cartella dei conflitti con
  l'immagine.
- Firmware: build `--clean` delle due schede con `check_firmware_size`
  (budget nuovo, due soffitti, simboli esclusi `lfs_format`,
  `lfs_file_write`, `LittleFsFileSystem` sulla Plus); Pico 2 W confrontato
  byte per byte con la build di riferimento della v1.22.1.

## 8. Decisioni

| # | Domanda | Decisione | Motivo |
|---|---|---|---|
| D1 | SYSTEM › «Archivio file» sulla Plus: sparisce o mostra solo «microSD»? | **sparisce**; INFO dice «File dell'utente: microSD» e il tasto **F3 FLASH** apre la schermata della migrazione (stato, file della flash in sola lettura, ripresa) | una scelta con un solo valore non è una scelta; serve invece un posto per lo stato della flash vecchia |
| D2 | byte dell'archivio nel record | si legge e si controlla come prima (0/1, altrimenti record rifiutato come nella v1.22.1), sulla Plus vale sempre `MicroSd` dopo la lettura e si scrive 0 | compatibilità con i record della v1.22.1; nessun effetto sul comportamento |
| D3 | come escludere LittleFS dai percorsi dell'utente | `userFiles()` = `platform.files()`; `Platform::internalFiles()` = `nullptr`; `board::internalFileSystem()` solo sul Pico 2 W; `flash_fs.cpp` fuori dal firmware della Plus; `lfs.c` con `LFS_READONLY` nel firmware della Plus | il codice che formatta non è nell'immagine: nessun errore può cancellare la flash vecchia |
| D4 | geometria del montaggio | quella della v1.22.1 sul dispositivo (11 517 952 B, 2 812 blocchi); sull'host le immagini dei test hanno la stessa geometria (il simulatore della v1.22.1 usava 2 MB: un'immagine del simulatore vecchio non è un caso reale) | «vecchio indirizzo, vecchia geometria» |
| D5 | quando parte la copia | all'avvio e quando la SD compare **mentre si è nel menu principale**; sempre con SYSTEM › F3; mai dentro un'altra modalità | la copia prende la tastiera per qualche secondo: non deve interrompere un lavoro in corso |
| D6 | conflitti | la SD vince nel percorso; **copia completa** della flash in `FLASHOLD` (o `FLASHOL1`…`FLASHOL9`); nessun file rinominato | i riferimenti per nome restano validi in entrambe le copie (§4) |
| D7 | file illeggibili (LittleFS corrotto) | si copiano i leggibili; gli altri si elencano nella schermata e nel rapporto; la migrazione finisce solo con **conferma** («Concludi: N file illeggibili restano nella flash e si perdono quando la si libera»); senza conferma resta in sospeso | nessuna perdita silenziosa |
| D8 | «i vecchi file restano leggibili in sola lettura» | la schermata FLASH elenca i file della flash (percorso e byte) leggendoli in sola lettura; le modalità **non** li aprono dalla flash | una lettura di riserva nelle modalità farebbe aprire un file che non si può salvare nello stesso posto e terrebbe due archivi nello stesso percorso, cioè proprio quello che la v1.23.0 toglie; il requisito «nessun percorso porta a LittleFS» vale per le modalità |
| D9 | riferimenti del record a file in conflitto | il **nome del file aperto** (progetto di Graph, foglio, costruzione, Picture Plot, ultimo documento di eActivity) si toglie; i **percorsi** dell'overlay e dello sfondo di Graph passano nella cartella dei conflitti; i nomi senza percorso (sfondo di Geometry e Picture Plot, memoria PICT n) restano e mostrano l'immagine della SD | un SAVE dopo la migrazione non deve scrivere sopra il file della SD che la migrazione ha lasciato intatto |
| D10 | aprire la cartella dei conflitti | solo da eActivity (voce `[FLASHOLD]`), con la radice dei file della sessione (§6.4); le altre modalità vedono la cartella principale | è l'unico formato con riferimenti tra cartelle e una navigazione per cartelle; le altre modalità ritrovano quei file copiandoli sul PC |
| D11 | messaggi senza SD | testi della Plus in `files::statusMessage` (§6.5); il Pico 2 W tiene quelli della v1.22.1 | un solo punto, tutte le modalità |
| D12 | file aperto quando la SD viene estratta | eActivity tiene il documento (già nella v1.22.1) e, dopo un salvataggio fallito per la SD, lo salva da solo quando la scheda torna; Program e Python non buttano più il testo all'uscita (errore E1, §9): restano in memoria, si salvano quando la scheda torna o si scartano solo con conferma | requisito 4 dell'obiettivo |
| D13 | v1.8.0 | il suo record si importa ancora (immagine < 0x3E0000); controllo di build per il soffitto | §5.5 |
| D14 | LittleFS nel codice | tenuto solo per la migrazione finché l'immagine resta ≤ 0x401000; `FXAI_LEGACY_FLASH_MIGRATION` accende i due soffitti nel controllo di build | se l'immagine cresce oltre, la build fallisce finché qualcuno non toglie la migrazione e lo scrive nelle note |
| D15 | sezione dello stato | `0x0001` (prima sezione comune), versione 1, solo Plus | una sezione nuova è conservata dalle versioni vecchie |
| D16 | generatore della fixture | compilato contro `0c84348` (= v1.22.1) perché il tag non esiste | come `workspace_v1221_test`, che usava il tag `v1.22.0` |
| D17 | tempi | misure sull'host (simulatore) della v1.22.1 e della v1.23.0 con lo stesso workspace; voce di collaudo per la scheda | §7.1 |

## 9. Errori trovati nell'analisi

| # | Dove | Errore | Correzione prevista | Test |
|---|---|---|---|---|
| E1 | `ProgramApp::leave`, `PythonApp::leave` | uscendo dall'editor (MENU) con modifiche, il salvataggio fallito per la SD estratta era ignorato (`catch (...) {}`) e il testo si perdeva in silenzio | il testo resta in memoria e si riapre al ritorno; si salva quando la SD torna o si scarta con conferma | `storage_split_test` |
| E2 | budget della Plus con la partizione nuova | il 90 % di 15 MB non garantisce più che l'immagine resti sotto il record della v1.8.0 e il LittleFS vecchio | soffitti nel controllo di build (§5.1) | build e `board_profile_test` |
| E3 | `ensureMounted` di `flash_fs.cpp` | formatta se il montaggio fallisce | non compilato nel firmware della Plus; lettore in sola lettura con `LFS_READONLY` | mappa del linker, `flash_migration_test` (LittleFS corrotto) |
| E4 | `statusMessage(Full)` | «spazio esaurito (microSD o flash interna)» anche dove la flash interna non c'è più | testo della Plus (§6.5) | `storage_split_test` |

## 10. Prove su hardware previste (HW-372…)

Aggiornamento da v1.22.1 con file interni (anche eActivity con immagini e
cartelle), alimentazione tolta durante la copia, SD assente al primo avvio,
SD piena e protetta, SD estratta durante il salvataggio di un file, tempi
dell'autosalvataggio e dell'apertura delle modalità, DIAG (MEM, SD, INT),
ritorno alla v1.22.1: `docs/HARDWARE_TEST_v1.23.0.md`.

## 11. Aggiornamenti durante lo sviluppo

Questa analisi è stata scritta prima del codice (commit `f95edda`). Durante
lo sviluppo sono cambiate o si sono aggiunte queste scelte (dettagli ed
errori con i loro test in [SVILUPPO_v1.23.0.md](SVILUPPO_v1.23.0.md)):

| # | Che cosa | Perché |
|---|---|---|
| D18 | il settore diagnostico nuovo (0xEFC000) è l'**ultimo blocco** del LittleFS della v1.22.1 (0x401000–0xEFCFFF): DIAG non lo scrive (FLS «rimandata») finché la migrazione non ha liberato l'area | la prova FLS avrebbe potuto cancellare un blocco di file non ancora copiato |
| D19 | §6.2 passi 2 e 3: «uguale» e la verifica della copia sono **byte per byte**, non per CRC-32 | errore E5: i file che finiscono con il loro CRC-32 hanno tutti il CRC 0x2144DF1C, e con un seme il CRC dipende solo dalla lunghezza |
| D20 | EXIT dalla schermata FLASH disarma l'avvio automatico solo se la microSD c'era; senza scheda resta armato | chi chiude l'avviso senza SD si aspetta che la copia parta quando la inserisce |
| D21 | elenco atteso della fixture della v1.22.1 con **SHA-256** | stesso motivo di D19 |
| D22 | simulatore: `flashcopy`, `flashdir`, `reboot`, `slow` | schermate della migrazione (284–295) dal firmware vero |
| D23 | §6.2: un file non prende mai il posto di una **cartella** con lo stesso nome: sulla Plus `writeAtomic` lo rifiuta («nome gia' usato»); nella copia una cartella della SD con il nome di un file della flash è un conflitto (copia completa in `FLASHOLD`), una cartella con il nome del `.tmp` ferma la copia con un messaggio, senza toccarla | errore E10 (trovato da `fuzz_migration`): `writeAtomic` spostava la cartella in `<nome>.bak`; sulla SD le cartelle le crea anche il PC |
