# Punto di ripresa — PicoCalc FxCG-50

Serve a chi riprende lo sviluppo: dov'è il progetto, le decisioni da non rimettere in discussione, i
problemi aperti e i comandi. La storia versione per versione (branch, fasi, riferimenti al codice) è in
[docs/archive/CONTINUE_v1.35.0.md](docs/archive/CONTINUE_v1.35.0.md); che cosa ha portato ogni versione
è nel [README](README.md#versioni) e nel [CHANGELOG](docs/CHANGELOG.md).

## 1. Stato

**v1.36.0 — revisione completa**, branch `claude/stoic-meitner-cqdamx`, base `main` = `4602f73`
(v1.35.0, PR #21 unita). La [PR #22](https://github.com/gabrieleeli/PicoCalc-FxCG-50/pull/22) verso `main` la unisce il proprietario; il tag lo mette lui
(`.github/workflows/release.yml`, azione «publish»).

I punti 1–6 della revisione sono fatti e il cancello è superato: numeri in
[BUILD_STATUS](docs/BUILD_STATUS.md).

| Documento | A che serve |
|---|---|
| [REVISIONE_v1.36.0](docs/reports/REVISIONE_v1.36.0.md) | una riga per errore, problemi noti, che cosa è stato controllato e che cosa no |
| [PARITA_v1.36.0](docs/reports/PARITA_v1.36.0.md) | confronto con la guida 3.60 capitolo per capitolo |
| [RECAP_v1.36.0](docs/reports/RECAP_v1.36.0.md) | parità modalità per modalità, differenze inevitabili |
| [SVILUPPO_v1.36.0](docs/reports/SVILUPPO_v1.36.0.md) | cancello, dimensioni, memoria |
| [COLLAUDO_ESSENZIALE](docs/COLLAUDO_ESSENZIALE.md) | le prime 20 prove sulla PicoCalc |

**Numerazione**: errori della revisione da **R-52**, collaudo da **HW-696**, schermate da **640**.

**Prossima cosa da fare**: il collaudo sulla PicoCalc. Non c'è nessuna prova fisica, di nessuna versione.
Ogni KO va riprodotto con un test e corretto; solo ciò che si prova davvero passa a TESTED ON HARDWARE,
con data, modulo e revisione della scheda.

## 2. Regole fisse

- **Raspberry Pi Pico 2 W congelato alla v1.16.0**: solo correzioni di errori veri del codice comune,
  immagine ≤ 2 064 384 B. `architecture_test` fallisce se cambia l'insieme delle sue modalità.
- **Pimoroni Pico Plus 2 W**: immagine sotto il 90 % della partizione (14 141 030 B); controllo bloccante.
- Guida fx-CG50 3.60 solo come descrizione del comportamento: niente testi, grafica, PDF o formati di Casio.
- Prima la voce o l'errore scritto e un test che fallisce, poi il codice. Un risultato atteso cambia solo
  con la fonte.
- Una modalità è Available solo con la tabella di parità completa.
- File, documenti e record vecchi si aprono sempre. Una sezione cambia versione solo se usa davvero i dati
  nuovi, così un firmware più vecchio legge il resto.
- Testi di Memory, System e Link con `tr()`; il file `src/ui_language_table.inc` resta ordinato.
- Un sorgente nuovo va in `cmake/fxai_sources.cmake`, un header nuovo anche in `src/app_registry.cpp`.
- `VERSION` si legge quando CMake configura: dopo averla cambiata, rifare `cmake`.
- Una prova di calcolo parte dai **tasti** (`NaturalEditor`, `app_rig`), non dal testo interno già con le
  parentesi: R-49, R-50 e R-51 sono rimasti nascosti per trenta versioni per questo.
- Un compilatore solo non basta: l'ordine degli argomenti di una chiamata cambia tra GCC e clang. Niente
  `std::move(x)` e `x` nella stessa chiamata; prima di un rilascio le prove anche con clang (§6).
- Cancello di ogni versione: test sulle due schede, `--sanitize --tsan`, fuzzing 300 s per harness,
  `tests/test_modes_off.sh`, simulatore, firmware delle due schede senza avvisi, relay.

## 3. Decisioni prese

- **Spreadsheet (v1.29.0, Plus, Available)**: nucleo `fx::sheet` in quattro
  sorgenti (`src/spreadsheet.cpp`, `_edit`, `_format`, `_file`), controller in
  tre (`src/apps/spreadsheet_app.cpp`, `_forms`, `_view`, stato in
  `spreadsheet_ui.hpp`). Un solo lessico (`cellTokens()` di `expression.cpp`)
  anche per spostare i riferimenti; regole R1–R8 per INSERT e DELETE. GRAPH e
  CALC sono le schermate di `StatisticsApp` con i dati di uno **`StatSource`**
  (26 posti): lo stesso aggancio serve a ogni modalità che voglia i grafici di
  Statistics. Ogni lavoro è uno `step::Task` che si applica tutto insieme;
  `afterRecalc` fa aspettare il ricalcolo a chi legge i valori.
  **Auto Save** (A1–A8): il foglio è sempre nel record; il `.pcsheet` si scrive
  solo se è cambiato, uscendo, prima di NEW e OPEN e dopo 30 s di riposo, al più
  una volta al minuto, a passi con `files::AtomicWrite`; mai sopra un file con
  un CRC diverso (nome libero). Sezione `0x0103` e `.pcsheet` v2 (v1 letta),
  sezione comune nuova **`0x0002`** (colori dei singoli dati delle liste); la
  `0x0101` di Statistics non cambia.
- **File e stato (v1.23.0, Plus)**: ogni file dell'utente sulla **microSD**
  (`userFiles()` = `platform.files()`, `Platform::internalFiles()` nullo,
  `flash_fs.cpp` fuori dal firmware; nella v1.23.0 `lfs.c` con `LFS_READONLY`,
  dalla v1.24.0 LittleFS fuori dal firmware della Plus);
  lo **stato di lavoro solo nel record** (0 operazioni sulla SD:
  `storage_split_test`, `architecture_test`). SYSTEM senza «Archivio file»,
  F3 FLASH (fino alla v1.23.0). Migrazione del LittleFS della v1.22.1 (solo nella v1.23.0: `src/legacy_fs.cpp`,
  `src/flash_migration.cpp`, `src/apps/flash_migration_view.cpp`): sola
  lettura, confronto e verifica **byte per byte** (mai per CRC: E5),
  conflitti con la copia completa in `PICOCALC/FLASHOLD` (nessun file
  rinominato), sezione **`0x0001`** «Archivio», invalidazione del superblocco
  solo dopo il record; eActivity apre la copia con `[FLASHOLD]`
  (`Context::setFileRoot`). Il settore diagnostico nuovo (0xEFC000) è l'ultimo
  blocco del LittleFS vecchio: FLS rimandata finché non è libero.
- **Flash vecchia (v1.24.0, Plus)**: migrazioni **tolte** (`legacy_fs.cpp`,
  `flash_migration.cpp`, `flash_migration_view.cpp`, servizio `FLASHMIG`,
  codec della sezione `0x0001`, importazione della v1.8.0); LittleFS fuori dal
  firmware della Plus (la mappa non deve contenere `lfs_`,
  `LittleFsFileSystem`, `LegacyFs`, `2fx4fmig`); servizio **`OLDFLASH`**
  (`src/old_flash.cpp`): legge in sola lettura il superblocco a 0x401000 (8
  KiB) e il record della v1.8.0 a 0x3E0000 (se manca il record nuovo), avviso a
  tutto schermo in SYSTEM a ogni avvio, riga INT di DIAG; con un workspace
  della v1.8.0 non importato il record non si salva; sezione `0x0001`
  conservata byte per byte; DIAG FLS sempre; `[FLASHOLD]` di eActivity resta
  (`src/rooted_fs.cpp`). Nessun soffitto: budget del 90 % unico limite.
- **Recursion (v1.24.0, Plus, Available)**: nucleo `src/recursion.cpp`
  (tipi An1 = 0, An2 = 1, An = 2; tre successioni; `Table` a passi; WEB con
  `WebFunction`, `webVertex` e il giudizio `Judge`: 1 000 passi, 20 passi
  uguali entro 1E−10, cicli 2–16 sugli ultimi 64; `rec::Terms` per i nomi
  `rec_*`), controller `src/apps/recursion_app.cpp` (V-Window, stili e colori
  di Graph, `graph2d`, `graph_view`; Dual Screen T+G in alto e in basso);
  sezione **`0x0107` v2** (v1 letta), `.pcrecur` **v2** (v1 letti); an+1 di an
  resta in `modeVars.recFormula`; `Workspace::setRecursionTerm` e
  `rec_result` per VARS › RECURSION; riferimento Python indipendente
  `tests/recursion_reference.py` (`--check` in CTest).
- **Integrazione dei branch (v1.22.1)**: mai il merge delle versioni vecchie;
  solo le funzioni nuove, adattate al codice di oggi, dietro opzioni
  `fxai_feature` **solo Plus** (`UNITS`, `PHYSCONST`, `GRAPHPARITY` →
  `FXAI_SERVICE_*` e `features::kUnits`, `kPhysConst`, `kGraphParity`); sul
  Pico 2 W il codice della v1.16.0 resta nei rami `#else` e la mappa del
  linker controlla che i simboli nuovi non ci siano. `architecture_test`
  valuta gli `#if` di scheda e di servizio (`activeCode`).
- **CONVERSION (Plus, v1.22.1)**: una sola tabella delle unità
  (`src/units.cpp`, 77 categorie, 771 unità, fattori esatti con le fonti) per
  la modalità K, OPTN › CONVERT e `[da]▶[a]` di Run-Matrix; formati in
  `src/unit_formats.cpp`; controller `src/apps/conversion_plus_app.cpp`
  (quello della v1.16.0 resta in `conversion_app.cpp`); preferenze (tassi,
  preferiti, recenti, dpi, massa molare) nella **sezione `0x0113`** v1,
  `Workspace::conversion`; `docs/CONVERSION.md` è generato da
  `conversion_v114_test` (`FXAI_UPDATE_DOCS=1`).
- **Costanti (Plus, v1.22.1)**: un solo catalogo (`src/physical_constants.cpp`,
  73 costanti CODATA 2022, SI 2019, IAU in 7 gruppi) per parser, glifi,
  OPTN › CONST, Symbols e unità (`physconst::value`); i nomi del parser della
  v1.13 restano; il fattore di `[u]` del menu CONVERT resta quello della
  fx-CG50.
- **Graph e Table (Plus, v1.22.1)**: disegno nel modulo condiviso
  `src/apps/graph_view.cpp` (anche sul Pico 2 W, stesso comportamento);
  Dual Screen, GtoT e T+G in `src/apps/graph_dual.cpp` (solo Plus);
  `GraphApp::isLayout`, `kParity`; sezioni **`0x0104`** (Graph) e **`0x0106`**
  (Table) v1, parte Dual delle strisce; `.pcpict` **v2** a due livelli sulla
  Plus (`pict::FormatVersion`), cartelle sotto `PICOCALC/PICT`; il Pico 2 W
  resta a 255 elementi per lista e al `.pcpict` v1.
- **Program (v1.20.0, Java dalla v1.21.0)**: sottoinsiemi interpretati di
  C11, C++17, C# 10 e Java 17 come **file sorgente standard** in
  `PICOCALC/CODE/<LING>` sulla microSD (progetti = cartelle); i `.pcprog`
  della v1.17.0 si migrano. Nucleo nuovo (`src/program_*.cpp`): AST →
  istruzioni di una macchina a pila iterativa, heap con GC, coroutine da
  48 KB, debug; riferimento dei risultati **gcc, g++ e .NET** (Mono per il
  corpus, salvo dove diverge da .NET), C# con la cultura invariante; Java
  confrontato con **javac/java 21** (corpus con il codice d'uscita, tabelle
  del JDK in `tests/program_java_ref` da `tools/java_ref_tables.py`); generici
  di Java istanziati per argomento con la **classe cancellata** (`erased`) per
  i campi `static`, `<clinit>`, `instanceof` e cast.
  `tests/program_corpus` (+ `tools/program_corpus_ref.py`) va esteso con ogni
  linguaggio nuovo. Librerie in `PICOCALC/LIB/<LING>/<nome>` con
  `library.json` e indice (`libraries/`, `tools/libraries.py`).
- **Python**: MicroPython vero (porta `embed` v1.24.1, MIT) in
  `third_party/micropython`, solo Plus; coroutine con pila propria (ucontext
  sul PC, cambio di contesto Cortex-M33 con MSPLIM sul dispositivo), heap
  separato 512 KB PSRAM / 48 KB SRAM, AC → KeyboardInterrupt. **v1.22.0**:
  livello EXTRA_FEATURES, script in `PICOCALC/CODE/PY` (archivio di Program),
  `import` con il fornitore `py::SdFiles` (cartella dello script,
  `LIB/PY/<nome>`, moduli in Python nella flash; nomi con le maiuscole come
  CPython), sorgenti UTF-8 controllati (anche `eval`/`exec`/`compile` di
  `pcevex.c`), turtle e matplotl scritti in Python (`src/python_modules`,
  `tools/python_modules.py`), casioplot su una tela di 384 × 192 ridotta di
  5/6; riferimento dei risultati **CPython 3.13** (corpus
  `tests/python_corpus`, tartaruga contro `turtle.TNavigator` con
  `tools/python_ref.py`); il pacchetto `micropython_embed` resta quello
  generato (si rigenera con il README di `third_party/micropython`).
- **Motore delle distribuzioni (v1.32.0, due schede)**: `fx::distmath`
  (`src/dist_math.cpp`) è l'unico posto dove si calcolano densità, code e quantili;
  `stats`, `calclib`, `statx` e `dist` lo chiamano. Coda superiore sempre diretta,
  mai 1 − cdf. Riferimenti: `tools/dist_reference.py` (mpmath, 1E−11 relativo).
- **Distribution (v1.32.0, Plus, Available)**: nucleo `src/distribution.cpp`
  (`fx::dmode`: `Set` per distribuzione, `PictureTask`, `TableTask`), controller
  `src/apps/distribution_{app,view,functions}.cpp`, stato in `distribution_ui.hpp`;
  p mostrato sempre ricalcolato dai valori (D-7); `Keep::Commit` cambia i valori e
  Ans, `Keep::Preview` no. Le 24 funzioni restano su `dist_core`, dietro F6. Sezione
  **`0x0117` v2** (v1 letta), voce **`DIST`** in MEMORY, striscia 24 (estensione).
  `GraphPictures` (`src/apps/graph_pictures.cpp`): sfondo, PICTURE, Fade I/O e
  BGV-WIN per una modalità con il suo disegno; GraphApp ha ancora il suo, comune al
  Pico 2 W.
- **Statistics (Plus)**: sezione `0x0101` (StatGraph, SET, SET UP, colori e
  formule delle liste, risultati di VARS › STAT); DefG = ripristino dello
  StatGraph; quartili OnData; Sin in radianti; ANOVA a due vie bilanciata;
  valori verificati con `tools/stat_reference.py` (scipy, numpy, statsmodels).
  parità di Statistics (risposta Q1 della v1.17.0).
- **Record v12 solo sulla Plus** (firma e CRC per sezione, sezione danneggiata
  isolata); il Pico 2 W scrive ancora la v11. Limite noto: un firmware ≤ v1.16.0
  non legge un record v12 (`docs/STORAGE.md`).
- Link: protocollo proprio a trame con CRC-32 su USB CDC
  (`Platform::serialPort`), pacchetti `.pclink`, `tools/picocalc_link.py`.
- Espressioni Math nelle righe di testo di eActivity: testo lineare tra
  U+F8F0 e U+F8F1 (U+E000–E002 sono simboli statistici del font).
- Pico 2 W: `-Os` per eActivity e per i sorgenti fuori dai percorsi di calcolo
  e disegno (`FXAI_PICO2W_SIZE_SOURCES`); la Plus resta a `-O2`.
- **Geometry (Plus, v1.19.0)**: nucleo puro in cinque file (`src/geometry.cpp`
  grafo e ricalcolo, `geometry_build.cpp`, `geometry_measure.cpp` misure e
  risolutore, `geometry_anim.cpp`, `geometry_file.cpp`) con l'interno in
  `src/geometry_internal.hpp`; controller `src/apps/geometry_app.cpp` e
  `geometry_view.cpp` con lo stato in `src/apps/geometry_ui.hpp`. Oggetti con id
  crescenti = ordine topologico; costruzioni e immagini sono **definizioni**
  (restano legate); i blocchi sono equazioni risolte con Gauss-Newton a norma
  minima (`SolveTask`, step::Task con AC); Clr Constraint toglie blocchi e
  vincoli di Draw Spec, non le costruzioni (D5). Casella di misura con OPTN
  (richiesta) e con EXIT a riposo (fx-CG50); il menu Option della fx-CG50 è
  nelle schede Option e Properties di F2. Undo a un livello che si alterna.
  Sezione `0x0110` e `.pcgeo` **versione 2** (la 1 della v1.17.0 si migra).
  Limiti: 1 000 oggetti con la PSRAM, 250 senza.
- **CAS (v1.33.0–v1.35.0, Plus)**: Giac modificato, un solo oggetto con simboli locali e memoria propria
  (`cmake/fxai_giac.cmake`, `src/cas_memory.cpp`); `src/cas_port.cpp` è l'unico file che lo include e
  scambia solo testo. Ogni risultato è ricontrollato (`cas_verify`); ciò che non si controlla si rifiuta con
  un messaggio. Un'eccezione può uscire da ogni allocazione di Giac. In gradi e gradianti primitive, limiti
  e sviluppi passano dai radianti. Un comando nuovo va in `kCommands` (`src/cas_convert.cpp`), nel dispaccio
  e in `more[]` di `src/cas.cpp`, in `src/cas_help.cpp`, nei menu di `src/apps/cas_app.cpp` e in
  `src/python_modules/cas.py`. Una modalità chiama `ctx.openCas(testo, calcola)`; il CAS si apre finito il
  tasto. Il blocco di Examination è in `cas::EvalTask::run`.
- **Record di un'altra versione (v1.36.0, due schede)**: se il record è integro ma questa versione non lo sa
  leggere, i salvataggi si sospendono con un avviso; SYSTEM › RESET li fa riprendere. I dati nuovi non si
  sovrascrivono mai da soli.
- **Examination (v1.36.0, Plus)**: quattro tipi (IB, UK, NL, Texas) con i blocchi della guida 3.60,
  appendice β; il tipo sta nella sezione `0x0005`, che c'è solo per i tipi diversi da IB.
- **Memoria esaurita (v1.36.0)**: un'eccezione nata durante un tasto si ferma in `AppManager::key`, che
  mostra Memory ERROR; una modalità che non riesce ad aprirsi torna al menu. Una funzione che alloca non è
  `noexcept`. Prova: `oom_keys_test`.
- **Pila (v1.36.0)**: ogni funzione che scende nei dati ha un limite, in livelli o in byte rimasti:
  `Parser::Nest` per le espressioni (450 B per livello), `cas::guardStack()` nel CAS, `ast::stackLow()` e
  `Vm::guardStack()` in Program. I programmi si **compilano** su una pila di 768 KB nella PSRAM (48 KB senza)
  e si eseguono su una di 48 KB. Dopo una modifica: `tools/recursion_check.py` (tutte le ricorsioni del
  firmware) e `tools/cas_probe/stack_probe.sh` (il CAS su ARM con qemu).

## 4. Proposte non fatte

Stanno in [docs/ROADMAP.md](docs/ROADMAP.md): GraphApp su `GraphPictures`, traduzione completa in inglese e
le altre migliorie. Le decide il proprietario.

## 5. Problemi noti

Tabella completa con il motivo: REVISIONE, «Problemi già noti».

- **Solo su hardware**: tutto ciò che riguarda tempi, leggibilità, colori, tastiera I2C (ritardo di 16 ms),
  PSRAM, microSD reale, USB, Wi-Fi, TLS, batteria, coroutine di Python e del CAS sul Cortex-M33; scritture
  della flash che mascherano gli interrupt (circa 45 ms per settore); `f_getfree` lento su FAT32 senza FSInfo.
- **Da confrontare con una fx-CG50 vera**: risultati sotto 1E−99; `³√(−8)` nei modi complessi; `sin(30)²`, qui (sin 30)²; le voci
  «V» delle analisi delle versioni 1.28.0–1.32.0.
- **Accettati**: certificati TLS senza controllo della data (nessun orologio); record del Pico 2 W superato
  da molte chat lunghe (avviso, dati di prima intatti); Sin e Logistic possono trovare un altro minimo;
  Spreadsheet non si può spegnere da solo nella build (altre modalità ne usano i dati).

## 6. Comandi per riprendere

```bash
# Toolchain (Ubuntu 24.04)
sudo apt-get install -y gcc-arm-none-eabi libnewlib-arm-none-eabi libstdc++-arm-none-eabi-newlib cmake ninja-build
git clone --depth 1 --branch 2.2.0 https://github.com/raspberrypi/pico-sdk.git /opt/sdk/pico-sdk
git -C /opt/sdk/pico-sdk submodule update --init --depth 1 lib/tinyusb lib/cyw43-driver lib/lwip lib/mbedtls
export PICO_SDK_PATH=/opt/sdk/pico-sdk
```

```bash
# Test host: entrambi i profili (build/host-pico_plus_2w, build/host-pico2w)
tests/run_host_tests.sh
tests/run_host_tests.sh --sanitize --tsan        # ASan/UBSan + ThreadSanitizer
tests/run_host_tests.sh --board PICO2W           # un solo profilo
tests/test_modes_off.sh                          # la build host con una modalità spenta per volta
```

```bash
# Firmware UF2 (una cartella per scheda) e pacchetto di release (dist/)
scripts/build.sh --board pico_plus_2w
scripts/build.sh --board pico2w
scripts/make_release.sh
```

```bash
# Simulatore: tutti gli script con il confronto pixel per pixel (v1.15.0)
python3 tools/sim_compare.py build/host-pico_plus_2w/picocalc_sim /tmp/shots
python3 tools/sim_compare.py --compress /tmp/shots/NNN_nome.png docs/screenshots/NNN_nome.png   # screenshot nuovi
# Un solo script (il simulatore scrive PNG non compressi: comprimerli prima di copiarli in docs/screenshots)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/run_matrix.txt
python3 tools/program_corpus_ref.py          # v1.20.0: rigenera le uscite del corpus con gcc, g++ e mcs/mono
```

```bash
# Riferimenti numerici di Statistics e Distribution (v1.18.0): scipy, numpy, statsmodels
pip install scipy numpy statsmodels pandas
python3 tools/stat_reference.py --check      # fixture identica ai riferimenti rigenerati
pip install mpmath && python3 tools/dist_reference.py --check   # v1.32.0: motore delle distribuzioni
```

```bash
# Link con il PC (v1.17.0): prove di andata e ritorno e uso con la PicoCalc
python3 tools/test_picocalc_link.py build/host-pico_plus_2w/link_peer
python3 tools/picocalc_link.py receive --port /dev/ttyACM0 -o ws.pclink
python3 tools/picocalc_link.py send --port /dev/ttyACM0 HI.py CONTI.pcsheet
python3 tools/picocalc_link.py list ws.pclink
```

```bash
# MicroPython (v1.17.0): rigenerare third_party/micropython/micropython_embed
# dopo ogni modifica di mpconfigport.h o dei moduli (genhdr dipende dalla configurazione)
git clone --depth 1 --branch v1.24.1 https://github.com/micropython/micropython.git /tmp/micropython
make -C third_party/micropython MICROPYTHON_TOP=/tmp/micropython
```

```bash
# Fuzzing: clang con libFuzzer (Ubuntu: apt-get install libclang-rt-18-dev), ASan + UBSan
CC=clang CXX=clang++ cmake -S tools/fuzz -B build/fuzz -G Ninja -DFXAI_TEST_BOARD=PICO_PLUS_2W
cmake --build build/fuzz
tools/fuzz/run_fuzz.sh build/fuzz 300       # secondi per harness; crash in build/fuzz/artifacts
FUZZ_ONLY="fuzz_workspace fuzz_program" tools/fuzz/run_fuzz.sh build/fuzz 300   # solo gli harness nuovi o toccati
```

```bash
# Le prove compilate con clang (v1.36.0): un altro ordine di valutazione degli argomenti
CC=clang CXX=clang++ cmake -S tests -B build/host-clang -G Ninja -DCMAKE_BUILD_TYPE=Release -DFXAI_TEST_BOARD=PICO_PLUS_2W -DCMAKE_CXX_FLAGS=-O1
sed -i 's/-Werror//g' build/host-clang/build.ninja && cmake --build build/host-clang
ctest --test-dir build/host-clang -j4
```

Con clang falliscono quattro prove, e va bene così: `fixes_v1360_test` misura la pila di GCC, `mem_new_smoke` vuole
una `new` che clang elimina, `cas_test` e `cas_b_test` hanno `2*cos(x)*sin(x)` al posto di `2*sin(x)*cos(x)` (l'ordine lo
sceglie Giac). Qualunque altra va guardata.

```bash
# microSD: immagine reale nel simulatore, strumento e controllo con fsck
sudo apt-get install -y dosfstools mtools exfatprogs
truncate -s 64M sd.img && mkfs.fat -F 32 sd.img
PICOCALC_SD_IMAGE=sd.img build/host-pico_plus_2w/picocalc_sim /tmp/shots -
build/host-pico_plus_2w/sd_image_tool sd.img ls PICOCALC/GRAPH
fsck.fat -n sd.img
```

```bash
# Relay AI: test
cd relay && python3 -m venv .venv && .venv/bin/pip install -r requirements.txt && .venv/bin/python -m unittest discover -s tests
```

```bash
# Dimensioni per modulo dalla mappa del linker (v1.15.0)
python3 tools/map_sizes.py build/pico2w/picocalc_fxai_pico2w.elf.map --group
# Stack sul target: il firmware è compilato con -fstack-usage (file .su)
find build/pico_plus_2w/CMakeFiles/picocalc_fxai.dir/src -name '*.su' | xargs cat | sort -t$'\t' -k2 -n -r | head
```

```bash
# CAS: riferimenti di SymPy (1.13.3) e mpmath, comandi da stdin, sorgenti di Giac, pila su ARM
python3 tools/cas_reference.py --check
build/host-pico_plus_2w/cas_test -
third_party/giac/update.sh /tmp/giac --check
tools/cas_probe/stack_probe.sh
```
