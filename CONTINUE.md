# CONTINUE — punto di ripresa del progetto PicoCalc FX-CG50 AI

Documento di checkpoint per riprendere lo sviluppo esattamente da qui.

> **v1.36.0 IN CORSO — revisione completa.** Branch `claude/stoic-meitner-cqdamx`. Stato in §2.0d;
> errori in `docs/reports/REVISIONE_v1.36.0.md`, confronto con la guida 3.60 in
> `docs/reports/PARITA_v1.36.0.md`.
>
> **v1.35.0 FATTA — «CAS completo», solo sulla Pimoroni Pico Plus 2 W.** Branch
> `claude/hopeful-noether-rvgjho`, **unita in `main` con la PR #21** (`4602f73`). Stato in §2.0c. **Manca la misura dei tempi sulla scheda** (HW-651).
>
> **v1.34.0 FATTA — modalità CAS, fase B (da Base ad Available), solo sulla Pimoroni Pico
> Plus 2 W.** Branch `claude/optimistic-thompson-f7kczy`, **unita in `main` con la PR #20**
> (`7418488`). Stato in §2.0b. **Manca la misura dei
> tempi sulla scheda** (HW-607, HW-626…HW-630).
>
> **v1.33.0 FATTA — modalità CAS, fase A (Base), solo sulla Pimoroni Pico Plus 2 W, con il
> motore Giac modificato.** Branch `claude/tender-albattani-7r2pmf`, **unita in `main` con la
> PR #19** (`b017130`); tag `v1.33.0` pubblicato. **Manca la misura dei
> tempi sulla scheda** (SYSTEM › DIAG › F3 CAS, HW-607).
>
> **v1.32.0 FATTA — Distribution alla parità (capitolo 18 della guida 3.60),
> Available, solo sulla Pimoroni Pico Plus 2 W; motore delle distribuzioni
> corretto sulle due schede.** Branch `claude/tender-planck-o9p9jt`, **PR #18**
> **unita** in `main` (`6629ac2`); tag `v1.32.0` pubblicato.
>
> **v1.31.0 FATTA — Memory, System e Link alla parità (capitoli 11–13),
> Available, solo sulla Pimoroni Pico Plus 2 W.** Branch
> `claude/dreamy-volta-qo3jgl`, **unita in `main` con la PR #17** (`58a7eeb`,
> 29 dicembre 2026); tag e release `v1.31.0` pubblicati (29 dicembre 2026).
>
> **v1.30.0 FATTA — Picture Plot alla parità (capitolo 15), Available, solo
> sulla Pimoroni Pico Plus 2 W.** Branch `claude/wizardly-johnson-yinzzg`,
> **unita in `main` con la PR #15** (`b4b5bdf`, 29 dicembre 2026); tag e
> release `v1.30.0` pubblicati (29 dicembre 2026).
>
> **v1.29.0 FATTA — Spreadsheet alla parità (capitolo 9), Available, solo
> sulla Pimoroni Pico Plus 2 W.** Branch `claude/inspiring-dirac-tenqdj`,
> **unita in `main` con la PR #13** (`0f980cf`) e con i documenti della
> **PR #14** (`990d88f`, 28 dicembre 2026); tag e release `v1.29.0`
> pubblicati (28 dicembre 2026).
>
> **v1.28.0 FATTA — Financial alla parità (capitolo 7), Available, solo
> sulla Pimoroni Pico Plus 2 W.** Branch `claude/bold-planck-gk3piw`,
> unita in `main` con la PR #12 (`8ea7717`); tag e release `v1.28.0`
> pubblicati (28 dicembre 2026).
>
> **v1.27.0 FATTA — Conic Graphs alla parità (5-48/5-49, 5-59…5-61, Modify
> 5-36…5-38), Available, solo sulla Pimoroni Pico Plus 2 W.** Branch
> `claude/eloquent-meitner-ykb4h4`, **unita in `main` con la PR #11**
> (`800b325`); tag e release `v1.27.0` pubblicati (6 dicembre 2026). Fonte: Guida dell'utilizzatore fx-CG50 in italiano
> (software 3.00), letta dalla storia di git (`b527364`) solo come
> descrizione del comportamento, mai di nuovo nell'albero.
>
> **v1.26.0 FATTA — Dyna Graph alla parità (5-42…5-44), Available.**
> Branch `claude/charming-lamport-o8enbn`, unita in `main` con la **PR #10**;
> tag e release `v1.26.0` pubblicati.

Ultimo rilascio chiuso: **v1.25.0 — geometria analitica completa del piano in
Geometry** (solo Pimoroni Pico Plus 2 W), unita in `main` con la PR #9
(`5f6a30a`), tag e release `v1.25.0` pubblicati il 6 dicembre 2026.
Rapporti: `docs/reports/ANALISI_FONTI_v1.25.0.md` (voci GA-01…GA-84, decisioni
D1–D15, tolleranze, formato `.pcgeo` v3), `docs/reports/SVILUPPO_v1.25.0.md`
(che cosa cambia, copertura GA 84/84, decisioni D16–D26, errori E1–E4 con i
test, tempo del disegno, firmware, cancello); guida `docs/GEOMETRY.md`;
collaudo `docs/HARDWARE_TEST_v1.25.0.md` (HW-417…HW-440).

Rilascio precedente: **v1.24.0 — Recursion alla parità e migrazioni della
flash interna tolte**, branch `ccr-5c1a4710-kf17x9`, unito in `main` con la
PR #8 (`215a08b`); il tag `v1.24.0` esiste (workflow
`.github/workflows/release.yml`, azione «publish»). Rapporti:
`docs/reports/ANALISI_FONTI_v1.24.0.md`, `docs/reports/SVILUPPO_v1.24.0.md`.
Versioni precedenti: `ANALISI_FONTI_v1.15.0…v1.23.0.md`,
`SVILUPPO_v1.15.0…v1.23.0.md`.

> **v1.25.0**: l'immagine del Pico 2 W è **identica alla v1.24.0** salvo la
> versione (4 byte, la cifra «4» → «5» nelle quattro stringhe della versione,
> con la build di riferimento dello stesso giorno; 1 957 784 B; stessi 6 119
> simboli negli stessi indirizzi; le 300 schermate degli script della v1.24.0
> identiche salvo la cifra della versione nella 295). **Plus**:
> 3 950 704 B (+173 544 B sulla v1.24.0); al budget del 90 % (14 141 030 B)
> restano **10 190 326 B**, nessun soffitto. Frame di stack massimo nuovo:
> `conicmath::recognize` 4 576 B (core 0: 32 KB con MSPLIM).

> **v1.24.0**: l'immagine del Pico 2 W è **identica alla v1.23.0** salvo la
> versione e la data (4 byte, le cifre della versione, con la build di riferimento dello stesso
> giorno; 1 957 784 B; stessi 6 119 simboli negli
> stessi indirizzi; le 273 schermate degli script della v1.22.1 identiche;
> con `VERSION` ancora 1.23.0 l'immagine era identica byte per byte). **Plus**:
> **nessun soffitto**, l'unico limite è il budget del 90 % della partizione
> (14 141 030 B); con la v1.24.0 (3 777 160 B) restano **10 363 870 B**.
> **Da ≤ v1.22.1 bisogna passare prima dalla v1.23.0; altrimenti i file della
> flash interna si perdono**: la v1.24.0 li riconosce solo in sola lettura e
> avvisa a ogni avvio, finché l'immagine resta sotto 0x3E0000 (4 063 232 B).
>
> **v1.23.0**: l'immagine del Pico 2 W è **identica alla v1.22.1** salvo la
> versione e la data (13 byte; 1 957 784 B; stessi 1 970 simboli negli stessi
> indirizzi; le 273 schermate degli script della v1.22.1 identiche). **Plus**:
> partizione del firmware fino a 0xEFC000 (budget 90 % = 14 141 030 B) ma,
> finché ci sono le migrazioni, l'immagine deve restare **< 0x3E0000
> (4 063 232 B, record della v1.8.0) e ≤ 0x401000 (LittleFS della v1.22.1)**:
> con la v1.23.0 (3 774 408 B) restavano **288 824 B**. La v1.24.0 ha tolto
> le migrazioni e i soffitti.
>
> **Pico 2 W congelato alla v1.16.0.** Nessuna funzione, schermata o crescita
> dell'immagine sul Raspberry Pi Pico 2 W, salvo correzioni di errori
> condivise. Nella v1.18.0 l'immagine del Pico 2 W è **identica** a quella
> della v1.17.0 salvo i 4 byte della stringa della versione (1 944 228 B); nella
> v1.19.0, nella v1.20.0, nella v1.21.0 e nella v1.22.0 è ancora di 1 944 228 B,
> uguale alla precedente salvo la versione e la data. Nella **v1.22.1** cresce
> di 13 556 B (1 957 784 B) **senza funzioni nuove**: il disegno di Graph e
> Table è passato nel modulo condiviso `src/apps/graph_view.cpp` (lo stesso
> codice per le due schede); le 245 schermate del simulatore del Pico 2 W sono
> identiche pixel per pixel a quelle della v1.22.0. **Plus: budget del 90 %
> (3 774 873 B)**; nella v1.22.1 l'immagine è di 3 758 596 B (89,6 %, restano
> 16 277 B) con in più `-Os` sul codice freddo (`FXAI_PLUS_COLD_SIZE_SOURCES`:
> editor naturale, cronologia di Run-Matrix, diagnostica, avvio, Link, file,
> HTTPS, widget, comandi grafici) e sul controller di Python (la riduzione
> della tela è nel nucleo `python_port.cpp`, a `-O2`); nella v1.22.0 era di 3 732 924 B (89,0 %) con `-Os` sul
> codice di Program fuori dal ciclo della macchina (`FXAI_PLUS_SIZE_SOURCES`),
> sui sorgenti del Pico 2 W e su tutti i controller d'interfaccia freddi
> (`FXAI_PLUS_UI_SIZE_SOURCES`: dalla v1.22.0 anche Run-Matrix, Graph, 3D
> Graph, Equation, editor delle matrici, Link, Financial, Picture Plot,
> Distribution, Dyna, Recursion, Spreadsheet, Conic, Symbols e i file di
> Geometry, −130 KB), con il printf della newlib (esatto) al posto di quello
> del Pico SDK. Riserve misurate (non ancora usate): motori di calcolo a `-Os`
> (`equation.cpp` −25,7 KB, `stat_engine.cpp` −24,1 KB, `statistics.cpp`
> −12,2 KB, `exact.cpp` −11,6 KB), da valutare con i tempi sul Cortex-M33.
> `architecture_test` fallisce se cambia l'insieme delle modalità aperte del
> Pico 2 W (23 modalità) o se una modalità Base vi compare. Le modalità nuove
> sono solo per la Pimoroni Pico Plus 2 W. Budget del Pico 2 W: immagine ≤ 2 064 384 B.

## 0. Piano (dalla v1.17.0; ordine aggiornato nella v1.18.0)

La v1.17.0 è la **base**: ogni modalità del registro si apre, fa il suo lavoro
principale, salva e rimette a posto lo stato ed esce senza perdite
(`apps_init_test`). Da qui **una modalità per versione arriva alla parità
completa** con la fx-CG50 e passa ad **Available** (stato riservato alla
parità completa); le modalità ancora incomplete sono **Base** (si aprono, con
il triangolo ambra sull'icona). Ogni versione ha il cancello completo (test su
entrambi i profili anche `--sanitize --tsan`, fuzzing ≥ 300 s per harness
nuovo o toccato, simulatore con gli screenshot vecchi identici, firmware delle
due schede senza warning e nei budget, relay 15/15, documentazione) e **un solo
commit su `main`** in fast-forward («PicoCalc FxCG-50 v<ver>: <contenuto>»).

| Versione | Contenuto | Stato |
|---|---|---|
| v1.15.0 | fondamenta comuni F1–F9 | **fatta** |
| v1.16.0 | eActivity su entrambe le schede; Pico 2 W congelato | **fatta** |
| v1.17.0 | base di tutte le modalità: stato Base, `apps_init_test`, record v12, dieci modalità Base sulla Plus | **fatta** |
| v1.18.0 | **Statistics alla parità completa (cap. 6)**, solo Plus; **Distribution** (cap. 18) come modalità Base | **fatta** |
| v1.19.0 | **Geometry alla parità completa (cap. 14)**, solo Plus | **fatta** |
| v1.20.0 | **Program** sulla microSD: C, C++, C#, gestore dei file, editor, DEBUG, libreria `fx`, gestore delle librerie; Program resta Base | **fatta** |
| v1.21.0 | **Java in Program**; tabella del capitolo 8 completa per i quattro linguaggi → Program Available | **fatta** |
| v1.22.0 | **Python (cap. 17)** con gli script sulla microSD (`CODE/PY`), `import` dalla cartella e da `LIB/PY`, turtle e matplotl → Python Available | **fatta** |
| v1.22.1 | integrazione dei branch mai uniti: **Graph e Table alla parità (cap. 5)** con Dual Screen G+G, Graph to Table, T+G, FORMAT nello SKETCH; **CONVERSION completo**; **catalogo delle costanti** | **fatta** (PR #6 unita) |
| v1.23.0 | **tutti i file dell'utente sulla microSD**, flash interna solo per il record; partizione del firmware fino a 0xEFC000; copia dei file del LittleFS della v1.22.1 sulla SD | **fatta** (PR #7 unita) |
| v1.24.0 | **Recursion** (5-45…5-49) alla parità → **Available**; **migrazioni della flash interna tolte** (nessun soffitto; avviso in sola lettura per chi salta la v1.23.0) | **fatta** (PR #8 unita) |
| v1.25.0 | **geometria analitica completa del piano in Geometry** (scelta del proprietario al posto di Dyna Graph): punti notevoli, rette e circonferenze da equazione, tangenti, fasci, coniche, luoghi, Formule | **fatta** (PR #9 unita, `5f6a30a`, tag `v1.25.0`) |
| v1.26.0 | **Dyna Graph** (5-42…5-44): BUILT-IN, Locus, Dynamic Graph Memory → Available | **fatta** (PR #10 unita, `9f24db2`, tag `v1.26.0`) |
| v1.27.0 | **Conic Graphs** (5-48/5-49, 5-59…5-61, Modify 5-36…5-38) sul modulo comune `fx::conicmath`: RECT, POL, PARAM, MODIFY, FORMAT, G-SOLVE per tipo → Available | **fatta** (PR #11 unita, `800b325`, tag `v1.27.0`) |
| v1.28.0 | **Financial** (cap. 7): nove pagine, SET UP (Payment, Date Mode, Periods/YR., Graph Color), GRAPH e TRACE, Cost/Sell/Margin, Depreciation, Bond, anno di 360 giorni, funzioni di Run-Matrix e Program → Available | **fatta** (PR #12 unita, `8ea7717`, tag `v1.28.0`) |
| v1.29.0 | **Spreadsheet** (cap. 9): celle, GRAB, CLIP, SEQ, FILL, SORT, INSERT, DELETE, CellIf…CellProd, FORMAT, CONDIT, GRAPH e CALC, STORE e RECALL, CSV, Auto Save → Available | **fatta** (PR #13 unita, `0f980cf`, documenti con la PR #14 `990d88f`; tag `v1.29.0`) |
| v1.30.0 | **Picture Plot** (cap. 15) alla parità → Available | **fatta** (PR #15 unita, `b4b5bdf`, tag `v1.30.0`) |
| v1.31.0 | **Memory, System e Link** (cap. 11–13) alla parità → Available | **fatta** (PR #17 unita, `58a7eeb`, tag `v1.31.0`) |
| v1.32.0 | **Distribution** (cap. 18 della guida 3.60) alla parità → Available | **fatta** (PR #18 unita, `6629ac2`; tag `v1.32.0` pubblicato) |
| v1.33.0 | **CAS**, fase A: calcolo simbolico con Giac → **Base** | **fatta** (PR #19 unita, `b017130`; tag `v1.33.0` pubblicato); tempi sulla scheda da misurare |
| v1.34.0 | **CAS**, fase B: STUDY, STEPS, matrici, equazioni differenziali, sistemi non lineari, complessi, CATALOG, eActivity, Python, collegamenti con le altre modalità → Available | **fatta** (PR #20 unita, `7418488`); tempi sulla scheda da misurare |
| v1.35.0 | **CAS completo**: correzioni, passaggi, parte universitaria | **fatta** (§2.0c), PR #21 da unire; tempi sulla scheda da misurare |
| v1.36.0 | chiusura: revisione completa e recap | proposta in `docs/ROADMAP.md`, da confermare |

Regole fisse: manuale fx-CG50 v3.60 solo come descrizione del comportamento
(niente codice, grafica o testi copiati da Casio); `ANALISI_FONTI_v<ver>.md`
con la tabella di parità **prima** del codice; un test per voce; una modalità è
Available solo con la tabella completa; nessun «TESTED ON HARDWARE» senza prova
fisica; HARDWARE_TEST con numerazione continua (ultima usata: **HW-625**).
Plus: immagine < 90 % della partizione (fino a 0xEFC000; controllo bloccante);
dalla v1.24.0 nessun soffitto (le righe informative di
`check_firmware_size.cmake` dicono fin dove arriva il controllo in sola
lettura della flash vecchia). Schermate nuove dalla **571**; prove su hardware dalla **HW-626**.

### Decisioni prese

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

## 1. Stato attuale

**v1.32.0** (sopra la v1.31.0, branch `claude/tender-planck-o9p9jt`): sulla
**Pimoroni Pico Plus 2 W** Distribution è alla parità con il capitolo 18 della guida
3.60 ed è **Available** (DS 81/81): otto distribuzioni con Tail, DETAIL, grafico con
la formula modificabile, calcolo inverso, colori, SET UP, sfondo, PICTURE, Fade I/O,
BGV-WIN; estensioni EX-01…EX-07 (24 funzioni dietro F6, anteprima, LIMIT, TABLE,
striscia); Statistics › DIST con le sette voci ST. **Sulle due schede** il motore
`dist_math` corregge N1–N7. Plus 4 650 516 B (+78 436), Pico 2 W 1 965 784 B
(+8 000: solo la correzione approvata).
Rapporti: `docs/reports/ANALISI_FONTI_v1.32.0.md`,
`docs/reports/SVILUPPO_v1.32.0.md`; guida `docs/DISTRIBUTION.md`; collaudo
`docs/HARDWARE_TEST_v1.32.0.md` (HW-583…HW-606, nessuna prova fisica).

**v1.30.0** (sopra la v1.29.0, branch `claude/wizardly-johnson-yinzzg`): sulla
**Pimoroni Pico Plus 2 W** Picture Plot è alla parità con il capitolo 15 della
fx-CG50 ed è **Available**: lista delle immagini e dei flipbook `.pcbook` (fino
a 30 fotogrammi) con DETAIL e MAKE, Plot con i salti 1–9, UNDO che rimette,
fino a 999 punti o uno per fotogramma, PLAY, EDIT, colori e forme, Plot List
con il tempo T, STORE e RECALL, AXTRANS T-Y/T-X con Cutout e P-LINK, REG con le
schermate di Statistics, DefG e MODIFY, TRACE, ZOOM, V-WIN, SKETCH, G-SOLVE,
PAN e PICTURE di Graph sopra l'immagine (`GraphHost`), Fade I/O, SET UP, file
compagno `.pcplot` v2 e sezione `0x0111` v2 (le v1 lette), PICTPLOT in MEMORY;
`tools/pict_tool.py` per le fotografie del PC. Copertura PP 112/112; Plus
4 305 960 B (+66 240), Pico 2 W 1 957 784 B identico alla v1.29.0 salvo gli 8
byte della versione. Rapporti: `docs/reports/ANALISI_FONTI_v1.30.0.md`,
`docs/reports/SVILUPPO_v1.30.0.md`.

**v1.29.0** (sopra la v1.28.0, branch `claude/inspiring-dirac-tenqdj`): sulla
**Pimoroni Pico Plus 2 W** Spreadsheet è alla parità con il capitolo 9 della
fx-CG50 ed è **Available**: costanti, testi e formule con GRAB, comandi
CellIf…CellProd, CLIP, righe, colonne e foglio interi, JUMP, CUT, COPY, PASTE,
SEQ, FILL, SORT, INSERT, DELETE, CLEAR, FORMAT, CONDIT, GRAPH e CALC con le
schermate di Statistics e Color Link, STORE e RECALL, CSV, Auto Save, SET UP,
striscia, S-SHEET in MEMORY, STORE › S-SHT in Geometry (D8 della v1.19.0
risolta), `.pcsheet` e sezione `0x0103` v2. Copertura SS 138/138; Plus 4 239 720 B (+158 440), Pico 2 W 1 957 784 B identico alla v1.28.0 salvo i 4 byte della versione.
Rapporti: `docs/reports/ANALISI_FONTI_v1.29.0.md`,
`docs/reports/SVILUPPO_v1.29.0.md`; guida `docs/SPREADSHEET.md`; collaudo
`docs/HARDWARE_TEST_v1.29.0.md` (HW-507…HW-528, nessuna prova fisica); le voci
V1–V11 si confermano con una fx-CG50.

**v1.28.0** (sopra la v1.27.0, branch `claude/bold-planck-gk3piw`): sulla
**Pimoroni Pico Plus 2 W** Financial è alla parità con il capitolo 7 della
fx-CG50 ed è **Available**: menu a due schermate, SET UP (Payment, Date Mode
365/360, Periods/YR., Graph Color; Label/Background/Fade di Graph), Simple,
Compound (I% con Newton e bisezione di ripiego), Cash Flow su List n con
▶LIST, Amortization, Conversion, Cost/Sel/Margin, Days con «Input a Date» e
360 giorni, Depreciation SL/FP/SYD/DB con TABLE, Bond PRC/INT/CST/YLD con MEMO
e le date delle cedole, GRAPH con TRACE e FORMAT; OPTN › FINANCE e VARS ›
FINANCE, Bond_PRC/Bond_YLD, comandi DateMode/Pmt/Periods in Run-Matrix e
Program (libreria `fx`); striscia, FINANCE in MEMORY, `.pcfin` e sezione
`0x010B` v2. Un solo motore (`fx::fin`, anche sotto `calc_library`).
Correzioni E1–E3 (tolleranze dei metodi iterativi, grafico oltre il
`double`). Copertura FN 105/105; Plus 4 081 280 B (+52 148), Pico 2 W
1 957 784 B identico alla v1.27.0 salvo 5 byte (4 della versione, 1 della data
di compilazione). Rapporti: `docs/reports/ANALISI_FONTI_v1.28.0.md`,
`docs/reports/SVILUPPO_v1.28.0.md`; guida `docs/FINANCIAL.md`; collaudo
`docs/HARDWARE_TEST_v1.28.0.md` (HW-485…HW-506, nessuna prova fisica). Il
manuale inglese v3.60 non era scaricabile: le voci V1–V5 si confermano con
una fx-CG50 (HW-489, 496, 497, 499, 503).

**v1.27.0** (sopra la v1.26.0, branch `claude/eloquent-meitner-ykb4h4`): sulla
**Pimoroni Pico Plus 2 W** Conic Graphs è alla parità con la fx-CG50 ed è
**Available**: F1 RECT, F2 POL, F3 PARAM con i **30 modelli** (9 + 15 + 6,
fonti e certezza in ANALISI_FONTI §2, modelli ricostruiti confermati dal
proprietario), coefficienti con le condizioni, MODIFY con Step, sagoma tenue
e COPY verso Graph, SHIFT 5 FORMAT, SHIFT F1 TRACE, SHIFT F2 ZOOM, SHIFT F3
V-WIN, SHIFT F4 SKETCH, OPTN PAN, SET UP di Graph, SHIFT F5 G-SOLVE per tipo
anche per POL e PARAM, strisce Conics Graph/Editor, CONICS in MEMORY,
`.pcconic` e sezione `0x0108` v2. `fx::conicmath` non toccato (Geometry
identica). Correzione E1 (rami con valori estremi). Copertura CG 75/75; Plus
4 029 132 B (+43 572), Pico 2 W 1 957 784 B identico alla v1.26.0 salvo i 4
byte della versione. Rapporti: `docs/reports/ANALISI_FONTI_v1.27.0.md`,
`docs/reports/SVILUPPO_v1.27.0.md`; guida `docs/CONIC_GRAPHS.md`; collaudo
`docs/HARDWARE_TEST_v1.27.0.md` (HW-463…HW-484, nessuna prova fisica).

**v1.26.0** (sopra la v1.25.0, branch `claude/charming-lamport-o8enbn`): sulla
**Pimoroni Pico Plus 2 W** Dyna Graph è alla parità con le sezioni 5-42…5-44
ed è **Available**: lista Y1–Y20 condivisa con Graph con la selezione
propria, BUILT-IN, VAR (SEL, SET, SPEED con Stop&Go), disegno a passi con la
cache dei grafici (Cont, Stop, AC con il menu della velocità e STORE),
Locus, Y=Draw Speed, sfondo con Fade I/O, Dynamic Graph Memory e DYNA MEM,
comandi D SelOn/D SelOff/D Var/Y=Type/r=Type/ParamType/LocusOn/LocusOff/
Y=DrawSpeedNorm/High/DrawDyna (anche nel CATALOG), striscia di eActivity;
`.pcdyna` e sezione `0x0105` v2. Correzione E1 (BUILT-IN di Graph, solo
Plus). Copertura DG 40/40; Plus 3 985 560 B (+34 856), Pico 2 W 1 957 784 B
identico alla v1.25.0 salvo i 4 byte della versione. Rapporti:
`docs/reports/ANALISI_FONTI_v1.26.0.md`, `docs/reports/SVILUPPO_v1.26.0.md`;
guida `docs/DYNA_GRAPH.md`; collaudo `docs/HARDWARE_TEST_v1.26.0.md`
(HW-441…HW-462, nessuna prova fisica).

**v1.25.0** (sopra la v1.24.0): sulla **Pimoroni Pico Plus 2 W** Geometry fa
la **geometria analitica completa del piano**: Draw › Analytic (punto da
coordinate, rette e circonferenze da equazione con il motore unico, retta per
un punto con pendenza, circonferenza per tre punti), Construct › Triangle
(punti notevoli, altezze, mediane, retta di Eulero) e Analytic (nove punti,
piede, rapporto k, tangenti da un punto, asse radicale, tangenti comuni,
fasci con k animabile), **coniche** (Draw › Conic, elementi legati in
Construct › Conic, tangenti, intersezioni con rette e circonferenze, punto
legato, Transform) e **luoghi** riconosciuti; 32 misure nuove nella casella;
schermata **Formule** con i risultati esatti e l'indice. Modulo comune delle
coniche `fx::conicmath` (anche Conic Graphs). `.pcgeo` e sezione `0x0110` v3.
Risolutore dei blocchi con la Jacobiana per differenze centrali. Numeri in
`docs/reports/SVILUPPO_v1.25.0.md` e `docs/BUILD_STATUS.md`. **Nessuna prova su
hardware**: `docs/HARDWARE_TEST_v1.25.0.md` (HW-417…HW-440).

**v1.23.0** (sopra la v1.22.1): sulla **Pimoroni Pico Plus 2 W** **tutti i
file dell'utente sono sulla microSD** e la flash interna tiene solo il record
del workspace (lo stato di lavoro, che non tocca mai la scheda); la partizione
del firmware arriva a 0xEFC000; al primo avvio i file della flash interna
(LittleFS della v1.9.0–v1.22.1) si copiano sulla microSD senza mai formattare
quell'area, con le interruzioni, la SD assente/piena/protetta/estratta e i
conflitti gestiti senza perdite (`PICOCALC/FLASHOLD`, `[FLASHOLD]` in
eActivity). Corretti E1 (testo dell'editor di Program e Python perso uscendo
con la SD estratta) ed E5 (confronto per CRC dei file che finiscono con il
loro CRC). Numeri in `docs/reports/SVILUPPO_v1.23.0.md` e
`docs/BUILD_STATUS.md`. **Nessuna prova su hardware**:
`docs/HARDWARE_TEST_v1.23.0.md` (HW-372…HW-391).

**v1.22.1** (sopra la v1.22.0): porta in `main` i tre branch con funzioni mai
unite (inventario di 30 branch in `docs/reports/ANALISI_FONTI_v1.22.1.md`),
tutte **solo sulla Pimoroni Pico Plus 2 W**: **CONVERSION completo** (da
`claude/blissful-albattani-1dx6nb`: 77 grandezze, 771 unità, prefissi SI e
IEC, 19 formati, taglie, valute con i tassi dell'utente, preferiti e recenti;
OPTN › CONVERT sulla stessa tabella), il **catalogo delle costanti** (da
`claude/physical-constants-codata-rtl5rv`: CONST a due livelli, 7 pagine
COSTANTI di Symbols, glifi), **Graph e Table alla parità del capitolo 5** (da
`claude/graph-table-parity-v118-1is1v6`: Dual Screen G+G, Graph to Table, T+G,
FORMAT nello SKETCH, suffissi ° ʳ ᵍ, immagini a due livelli e cartelle,
E1–E6). Modalità con la parità: Run-Matrix, EQUATION, 3D Graph, eActivity,
Statistics, Geometry, Program, Python, Graph e Table (queste sei solo sulla
Plus). Numeri in `docs/reports/SVILUPPO_v1.22.1.md` e `docs/BUILD_STATUS.md`.
**Nessuna prova su hardware**: `docs/HARDWARE_TEST_v1.22.1.md` (HW-354…HW-371).

**v1.22.0** (sopra la v1.21.0): sulla **Pimoroni Pico Plus 2 W** Python arriva
alla **parità del capitolo 17** e diventa **Available**: elenco di
`PICOCALC/CODE/PY` con cartelle e byte (RUN, OPEN, NEW con i nomi del
manuale, SHELL, DELETE, SEARCH), editor con FILE, SYMBOL, CHAR, A⇔a, COMMAND,
OPERAT, JUMP, SEARCH e il rientro di due spazi, CATALOG, SHELL con la storia
di 200 righe e gli errori in rosso, casioplot su 384 × 192, turtle,
matplotl, `import` dalla cartella e da `LIB/PY` (librerie `frazioni` e
`statistica`), sezione `0x0114` v2, migrazione di `PICOCALC/PY`. Modalità con
la parità: Run-Matrix, EQUATION, 3D Graph, eActivity, Statistics (Plus),
Geometry (Plus), Program (Plus), Python (Plus). Numeri in
`docs/reports/SVILUPPO_v1.22.0.md` e `docs/BUILD_STATUS.md`. **Nessuna prova su
hardware**: `docs/HARDWARE_TEST_v1.22.0.md` (HW-334…HW-353).

**v1.21.0** (sopra la v1.20.0): sulla **Pimoroni Pico Plus 2 W** Program
aggiunge **Java** (`.java` in `CODE/JAVA`, pacchetti = cartelle, librerie
`LIB/JAVA` con `frazioni`, `polinomi`, `statistica`), completa il capitolo 8
nei quattro linguaggi (modelli e password a NEW, RECENT, file senza nome,
numeri di riga, MATCH, sostituzione una per volta, MENU, CHAR, CALLS, SD in
sola lettura; sezione `0x010A` v3) e diventa **Available**; sulla Plus il
printf è quello della newlib (reali esatti). Modalità con la parità:
Run-Matrix, EQUATION, 3D Graph, eActivity, Statistics (Plus), Geometry
(Plus), Program (Plus). Numeri in `docs/reports/SVILUPPO_v1.21.0.md` e
`docs/BUILD_STATUS.md`. **Nessuna prova su hardware**:
`docs/HARDWARE_TEST_v1.21.0.md` (HW-314…HW-333).

**v1.20.0** (sopra la v1.19.0): sulla **Pimoroni Pico Plus 2 W** Program usa
la microSD: programmi C, C++ e C# come sorgenti standard, gestore dei file
(NEW file/progetto/cartella, RENAME, COPY, MOVE, DEL, DEL-ALL, SEARCH, SORT,
password), editor con evidenziazione, rientro, parentesi, trova/sostituisci,
undo/redo, file fino a 4 MB a blocchi, RUN con input e Ctrl+D, DEBUG con punti
d'interruzione e variabili, libreria `fx` (calcolo, liste, matrici, grafica,
statistiche, distribuzioni, finanza), gestore delle librerie (LIB: indice
HTTPS, SHA-256, dipendenze semver, installazione atomica con giornale);
guide `docs/PROGRAM.md`, `docs/LIBRARIES.md`, esempi `docs/examples/program`.
Program resta **Base**. Modalità con la parità: Run-Matrix, EQUATION, 3D
Graph, eActivity, Statistics (Plus), Geometry (Plus). Numeri in
`docs/reports/SVILUPPO_v1.20.0.md` e `docs/BUILD_STATUS.md`. **Nessuna prova su
hardware**: `docs/HARDWARE_TEST_v1.20.0.md` (HW-296…HW-313).

## 2. Prossima sessione

### 2.0d Stato del branch `claude/stoic-meitner-cqdamx` (v1.36.0 in corso) — revisione completa

Base `main` = `4602f73` (v1.35.0). Build di riferimento nel worktree `/home/user/ref135`
(`git worktree add … 4602f73`, poi `tests/run_host_tests.sh` e il firmware): serve per far fallire un test
nuovo sulla v1.35.0 prima di correggere. Ordine del lavoro e regole: richiesta del proprietario
(punti 1–6, verifica finale, consegna con PR verso `main`, **senza unirla e senza tag**).

| Punto | Che cosa | Stato |
|---|---|---|
| 0 | letture, build di riferimento, numeri di partenza | fatto (REVISIONE, «Punto di partenza») |
| 1 | problemi noti (§5) | fatto, tabella in REVISIONE; `tests/test_modes_off.sh` per i build con una modalità spenta |
| 2 | guida 3.60 capitolo per capitolo | fatto: PARITA, tutti i capitoli |
| 3 | caccia agli errori, modalità per modalità | in corso: calcoli di Run-Matrix, Equation, Statistics, Distribution, Financial, Conversion, G-Solve di Graph, Program, Python, Spreadsheet, Recursion, Conic (R-08…R-34); testi e finestre; i quattro esami della guida 3.60. Restano memoria esaurita, file rovinati, rilettura del codice |
| 4 | CAS: almeno 200 esercizi nuovi, pila | da fare |
| 5 | sicurezza | da fare |
| 6 | documenti, recap, `docs/COLLAUDO_ESSENZIALE.md` | da fare |
| fine | cancello completo, VERSION, rapporti, PR | da fare |

Test nuovi: `tests/fixes_v1360_test.cpp` (errori, due schede) e `tests/parity_v1360_test.cpp` (voci della
guida, Plus). Numerazione: errori da R-35, collaudo da HW-676, schermate da 634.

### 2.0c Stato del branch `claude/hopeful-noether-rvgjho` (v1.35.0 fatta, unita con la PR #21) — «CAS completo»

Obiettivo: 14 punti della richiesta del proprietario, voci CA-67…CA-96 in
`docs/reports/ANALISI_FONTI_v1.35.0.md` (scritta prima del codice). Base `main` = `7418488`
(v1.34.0, PR #20 unita). Build di riferimento della v1.34.0 nel worktree `/home/user/ref134`
(Plus 9 788 304 B, Pico 2 W 1 965 784 B, come BUILD_STATUS). La revisione finale passa alla v1.36.0.

| Punto | Che cosa | Stato |
|---|---|---|
| 1 | nomi sconosciuti (CA-67): `symbolicWord` in `src/expression.cpp`, `SymbolicNames::alias/similar`; `cas_c_test` | fatto |
| 3 | sistemi di disequazioni e misti (CA-69): `Machine::mixedSystem` in `src/cas_more.cpp`; `cas_c_test` | fatto |
| 2 | studio con valore assoluto, segno e tratti (CA-68): `Study::open` divide in tratti esatti (`Piece`, `cuts`, `smooth`); `needs()` tiene le condizioni nel loro tratto; `flatRegion` con estremi esatti; 19 studi nuovi in `cas_study_cases.inc` | fatto |
| 4 | disequazioni con parametro (CA-70): `src/cas_param.cpp` (`Parameter`: valori critici, casi, unione; `parametricInequality`, `parametricLinear`); i casi sono voci di `details` con titolo «Se …»; `cas_c_test` | fatto |
| 5 | studio con un parametro (CA-71): `src/cas_study_param.cpp` (`Discussion`); voci «k>0: Massimo»; senza la variabile la chiede; corretto `solve(√(x-k)=0,x)` che diceva «Nessuna soluzione reale»; 18 studi in `cas_study_test` | fatto |
| 6 | studio di funzioni miste (CA-72): `src/cas_waves.cpp` (`Machine::wave` f=Q·R, limiti, zeri «k≠0»); `Study::mixed`: e^(ax)·Q esatto, altrimenti segno esatto e resto numerico in [-nT,nT] scritto; `tools/cas_reference.py` con 61 casi nuovi per la parte 1 (484 in tutto) | fatto |
| 7 | passaggi (CA-73…CA-76): `src/cas_steps_matrix.cpp`, `src/cas_steps_more.cpp`; per `dsolve` i passaggi sono `Machine::trail`, scritti dal metodo stesso; giudici a parte in `tests/cas_steps_judge2.hpp`; 106 esercizi nuovi | fatto |
| 8 | `dsolve` (CA-77, CA-78): `src/cas_ode.cpp` (omogenee, Bernoulli, esatte, Eulero, variazione delle costanti, sistemi 2×2); `cas_ode_test`: 78 equazioni con i passaggi, 19 sistemi | fatto |
| 9 | matrici (CA-79, CA-80, CA-81): `src/cas_linear.cpp`, passaggi in `src/cas_steps_linear.cpp`; sistemi lineari con un parametro discussi per casi; corretto `solve((x-1)^3=0)` che aggiungeva 1.0000005; `cas_linear_test` | fatto |
| 10 | vettori (CA-82): `dot cross norm angle proj`, scritti `{1,2,3}` o `[[1,2,3]]`; `cas_linear_test` | fatto |
| 11 | più variabili (CA-83…CA-87): `src/cas_multi.cpp`; i passaggi stanno in `Machine::trail` (`told`, `toldLast`); `limit2` risponde solo con due cammini diversi o una maggiorazione in polari; `cas_multi_test` | fatto |
| 12 | sistemi polinomiali con 3 o più equazioni (CA-88): `src/cas_polysystem.cpp` (sostituzione, fattori, base di Groebner, Newton per le mancanti); corretto un «Infinite soluzioni» falso di `system(x^2*y=1,x*y^2=1)` | fatto |
| 13 | serie (CA-89…CA-91): `converge`, `radius`, `sum` con una lettera, `fourier`: `src/cas_series.cpp`; `cas_series_test` | fatto |
| 14 | trasformate (CA-92…CA-94): `laplace`, `ilaplace`, `lapsolve`, `ftransf`: `src/cas_transform.cpp`, tabella nostra (Giac dà laplace(√t)=0), `Machine::segments` per i tratti; `dsolve` con un secondo membro a tratti e condizioni in 0 passa da qui; `cas_transform_test` | fatto |
| CA-95, CA-96 | passaggi dei comandi nuovi; menu MULTI e SERIES, CATALOG, Python, Program, DIAG N1…N15; foglio della v1.34.0 uguale (`tests/fixtures/cas_v1_34_0.inc`) | fatto |
| cancello | rapporto `docs/reports/SVILUPPO_v1.35.0.md` §7; collaudo `docs/HARDWARE_TEST_v1.35.0.md` (HW-651…HW-675) | fatto |

**Che cosa resta**: la prova sulla scheda (nessuna fatta), l'unione della PR e il tag. Poi la
v1.36.0 (§2.0fin).

Da sapere per chi riprende:

- Un comando nuovo si aggiunge in `kCommands` (`src/cas_convert.cpp`, `attached`), nel dispaccio e in
  `more[]` di `src/cas.cpp`, in `src/cas_help.cpp`, nei menu di `src/apps/cas_app.cpp` e in
  `src/python_modules/cas.py` (poi `tools/python_modules.py`). `cas_b_test` e `cas_flow_b_test` lo
  pretendono.
- `Machine::attempt` ha un tetto (`OptionalPolls`): serve ai passaggi facoltativi di Giac che non
  finiscono. `Machine::ask` non lo ha.
- Un file nuovo va in `cmake/fxai_sources.cmake`, un header nuovo anche in `src/app_registry.cpp`.
- La pila su ARM si prova con le suite compilate per ARM Linux (§7 del rapporto): sul PC i numeri
  sono altri.

### 2.0b Stato del branch `claude/optimistic-thompson-f7kczy` (v1.34.0 fatta) — CAS, fase B

Obiettivo: CA-12 generale, CA-51…CA-60 e i collegamenti CA-61…CA-66
(`docs/reports/ANALISI_FONTI_v1.34.0.md`, scritta prima del codice) → **Available** solo con la
tabella completa. Base `main` = `b017130`; build di riferimento della v1.33.0 nel worktree
`/home/user/ref133`. Se il tempo non basta si rimanda per primo CA-66.

| Punto | Che cosa | Stato |
|---|---|---|
| 0 | analisi delle fonti e tabella delle voci | fatto |
| 1 | **STUDY** (CA-54): `src/cas_study.cpp`, `src/apps/cas_detail.cpp`; `cas_study_test` (58 studi con le voci attese e un controllo indipendente), `cas_flow_b_test`; schermate 571–579 | fatto |
| 2 | **STEPS** (CA-53): `src/cas_steps*.cpp` (scomposizioni, derivate, integrali, limiti, equazioni, disequazioni, sistemi lineari); `cas_steps_test`: 269 esercizi con passaggi, di cui 62 scomposizioni, con un controllo scritto a parte; schermate 580–586 | fatto |
| 3 | CA-12, 51, 52, 55, 56, 57: `src/cas_matrix.cpp`, `src/cas_more.cpp`; `cas_b_test`; schermate 587–589 | fatto |
| 4 | CA-58 (striscia `StripKind::Cas` = 25, fino a 56 modalità in `decodeParts`, fixture `eactivity_v1_33_0.inc` generata con i sorgenti della v1.33.0), CA-59 (`import cas`: `modcas.c`, `src/python_modules/cas.py`), CA-60 (CATALOG con un esempio calcolato per comando: `src/cas_help.cpp`); schermate 590, 591, 602, 603 | fatto |
| 5 | CA-61…CA-65 (`src/cas_link.cpp`, `Context::openCas`/`returnTo`, OPTN di Graph, Equation, Conic Graphs; Edit di Geometry; quarta pagina dei tasti F del CAS) e CA-66 (`fx_cas`, `fx::cas`, `Fx.Cas`, `Fx.cas` in Program); prova di Examination per ogni strada in `cas_flow_b_test`; schermate 592–601 | fatto |
| 6 | chiusura: `fuzz_cas` esteso e 18 harness toccati, cancello completo, documenti, PR | fatta: numeri in `docs/reports/SVILUPPO_v1.34.0.md` §7–§8 |

Come funziona STUDY e STEPS: le righe stanno in `cas::Result::details` (testo canonico) e il
grafico in `Result::plot`; la sezione `0x0118` e i `.pccas` passano alla **versione 2 solo se una
riga ha voci o un grafico** (`cas::needsVersion2`), altrimenti si scrive ancora la 1. Il grafico
ha una V-Window sua. `picocalc_sim` ha il comando `run N` (passi del ciclo) per i calcoli lunghi.

Collegamenti: una modalità chiama `ctx.openCas(testo, calcola)`; il CAS si apre **finito il
tasto** (`AppManager::key` → `openPendingCas`), perché `leave()` libera la schermata di chi
chiama. EXIT dal foglio usa `returnTo`. Un testo della calcolatrice entra solo da
`cas::importFunction`, che confronta i valori. Il blocco di Examination è in `cas::EvalTask::run`.

```bash
build/host-pico_plus_2w/cas_steps_test -              # comandi da stdin, con passaggi e studi per esteso
tools/fuzz/run_fuzz.sh build/fuzz 300                 # FUZZ_ONLY="fuzz_cas"; primo byte da 200: casi nuovi
```

Utili dopo:

- `VERSION` si legge quando CMake configura: dopo averla cambiata rifare `cmake build/…`.
- `__int128` non c'è sull'ARM: il PC non se ne accorge, lo dice solo la build del firmware.
- Le build con ASan e i test occupano oltre 25 GB: `strip -g` sugli eseguibili già provati.
- Da fare se si vuole: passaggi per i sistemi non lineari, `dsolve` omogenee e di Bernoulli,
  studi di funzioni miste come `sin(x)/x` senza metodo numerico.

### 2.0 Stato del branch `claude/tender-albattani-7r2pmf` (v1.33.0 fatta, unita con la PR #19) — modalità CAS, fase A

Obiettivo: la modalità **CAS** (calcolo simbolico con **Giac modificato**), fase A →
stato **Base**, solo sulla Pimoroni Pico Plus 2 W; voci CA-01…CA-50 ed esempi X1…X30 di
`docs/reports/PROGETTO_CAS.md` (proposte D-1…D-5 approvate). La «chiusura» passa alla
**v1.35.0**; la fase B del CAS è la v1.34.0. Base `main` = `6629ac2` (merge della PR #18).

Build di riferimento della v1.32.0 nel worktree `/home/user/ref132`: identiche a
BUILD_STATUS anche negli SHA-256 (Plus 4 650 516 B, Pico 2 W 1 965 784 B).

> **Manca la misura sulla scheda.** I tempi del progetto (§2.1) sono solo stimati.
> SYSTEM › DIAG › **F3 CAS** esegue X1…X30 e mostra i millisecondi, la pila e la memoria
> (anche sulla seriale, righe `[DIAG]`): li misura il proprietario. Finché non ci sono,
> nessun documento può dire quanto è veloce il CAS.

| Fase | Che cosa | Stato |
|---|---|---|
| A0 | build di riferimento, `docs/reports/ANALISI_FONTI_v1.33.0.md`, licenze | fatta |
| A1 | Giac e libtommath in `third_party` (con `update.sh` e `fxai.patch`), `cas_port`, DIAG › CAS; firmware collegato: **8 851 648 B**, budget 14 141 030 B, senza RTTI né avvisi | fatta |
| A2 | memoria con il tetto (1 MB) in un'arena, coroutine, AC, motore creato e distrutto: `cas_port_test` | fatta |
| A3 | conversione (`cas_convert`), comandi, correzioni (`cas_solve`, `cas_calculus`): `cas_test`, un caso per voce CA-01…CA-45 e X1…X30 | fatta |
| A4 | controllo automatico (`cas_verify`), riferimento `tools/cas_reference.py` (SymPy, mpmath): 423 esercizi, 423 giusti | fatta |
| A5 | interfaccia (`src/apps/cas_app.cpp`, `cas_view.cpp`), record `0x0118`, `.pccas`, voce CAS di MEMORY, Examination: `cas_flow_test`, un caso per voce CA-44…CA-50; schermate 540–570; guida `docs/CAS.md` | fatta |
| A6 | `fuzz_cas` (errori G1…G8 di Giac ed E1…E7 nostri, tutti con un test), cancello completo, documenti, PR | fatta: numeri in `docs/reports/SVILUPPO_v1.33.0.md` §7–§8 |

Come funziona (dettagli in `docs/reports/ANALISI_FONTI_v1.33.0.md` §3): Giac è **un solo
oggetto** con simboli locali e memoria propria (`cmake/fxai_giac.cmake`,
`src/cas_memory.cpp`); chiudere la modalità butta l'arena e rimette le variabili globali.
`src/cas_port.cpp` è l'unico file che include Giac e scambia solo testo.

```bash
third_party/giac/update.sh /tmp/giac --check          # sorgenti = originali + fxai.patch
build/host-pico_plus_2w/cas_port_test -               # comandi di Giac da stdin
tools/cas_probe/run_arm.sh                            # l'oggetto del firmware con qemu-arm (Cortex-M33)
build/host-pico_plus_2w/cas_test -                    # espressioni del CAS da stdin (#deg, #grad, #complex...)
build/host-pico_plus_2w/cas_port_test stress 300 7    # arresti a un'allocazione qualsiasi (numero, seme)
```

Utili dopo:

- **Dopo l'unione**, prima cosa: i tempi di HW-607. Se X1…X30 sono lenti: SRAM rapida più
  grande (`FastDefault` in `src/cas_memory.cpp`), Giac a `-O2` (il margine è 4,9 MB), meno
  punti di prova in `cas_verify`.
- Un'eccezione può uscire da **ogni** allocazione di Giac: niente stato a metà, e mai
  chiamare la `malloc` di sistema da quel lato (`compat/fxai_giac.h`).
- Cicli di Giac senza domanda di arresto: circa 200 `while (1)`; AC arriva dove il ciclo
  alloca. Se `fuzz_cas` segna un *timeout* è quasi sempre un ciclo senza fine, non lentezza.
- In gradi e gradianti non fidarsi di Giac: primitive, limiti e sviluppi passano dai radianti
  (`angles` in `src/cas_calculus.cpp`).
- Modificare Giac: `src/`, segno `FXAI`, `update.sh --patch`, tabella del README, poi `--check`.
- Con un orologio fermo (test, simulatore) i lavori a passi cedono solo per unità: per
  questo `CasApp` dà anche `unitsPerStep`.

### 2.0fin Chiusura (v1.36.0, proposta, da confermare)

Obiettivo proposto: revisione completa e recap, nessuna modalità nuova.

| # | Che cosa | Perché |
|---|---|---|
| 1 | Rileggere con la **guida 3.60 in inglese** (comando qui sotto) i capitoli analizzati con la 3.00 in italiano, a partire dal **capitolo 6** | in Statistics › DIST, dichiarata completa nella v1.18.0, mancavano sette voci (ST-01…ST-07) |
| 2 | Ordinare i **problemi noti** (§5): chiusi, solo su hardware, accettati | l'elenco parte dalla v1.13.1 |
| 3 | Recap del progetto (modello: `docs/reports/RECAP_v1.14.0.md`) con la parità modalità per modalità e le differenze inevitabili in un solo posto | documento di chiusura |
| 4 | Ripulire i documenti: questo file (§1, §2.1–§2.4, §3), ROADMAP, elenchi lunghi di README e TESTING | le parti storiche superano quelle attuali |
| 5 | Domande per il proprietario: GraphApp su `GraphPictures` (cambierebbe l'immagine del Pico 2 W); traduzione completa in inglese; ordine del collaudo fisico | decisioni sue |

Base: `main` dopo l'unione della PR; schermate e prove: numeri in §1. Prima cosa: build di riferimento della v1.32.0 in un worktree separato
(dimensioni e SHA-256 in `docs/BUILD_STATUS.md`).

### 2.0pre Stato del branch `claude/tender-planck-o9p9jt` (v1.32.0 fatta, unita con la PR #18) — Distribution (capitolo 18)

Obiettivo: **Distribution alla parità** con il capitolo 18 → Available, solo sulla
Pimoroni Pico Plus 2 W. Base `main` = `58a7eeb` (merge della PR #17). Risposte del
proprietario: tutte le proposte D-1…D-7 accettate, tranne **D-4**: gli errori del
nucleo si correggono **anche sul Pico 2 W**.

**Fonte**: il capitolo 18 **non è** nella guida 3.00 in italiano della storia di
git (`b527364`, finisce al capitolo 16). Serve la **guida 3.60 in inglese**,
scaricata solo nello scratchpad e mai committata:

```bash
curl -fsSL -o cg360.pdf https://www.casio.com/content/dam/casio/global/support/manuals/calculators/pdf/004-en/f/fx-CG50_Soft_v360_EN.pdf
sha256sum cg360.pdf    # c07468926de63740803575dd19a05396879f72066c8fc73bbe2c8f66c8c70e5e
pdftotext -layout -f 592 -l 602 cg360.pdf ch18.txt   # 18-1…18-11; i segni ≤ si vedono solo nelle immagini
```

Stato controllato nella fase 0 (29 dicembre 2026): PR #17 unita (`58a7eeb`), CI
di `main` verde (push e avvio manuale), tag e release `v1.31.0` **pubblicati**.
Aperta la PR #16 (solo documenti, PicoCalc Studio).

Build di riferimento della v1.31.0 nel worktree `/home/user/ref131` (`58a7eeb`,
Pico SDK 2.2.0), senza warning del compilatore, **identiche** a BUILD_STATUS
anche negli SHA-256 (stesso giorno):

| Scheda | Immagine | SHA-256 dell'UF2 |
|---|---|---|
| Pimoroni Pico Plus 2 W | **4 572 080 B** (`__flash_binary_end` = `0x1045C3B0`; margine al 90 %: 9 568 950 B) | `2898842b6ec7a77a941a15cb2a20997835045a55273895db9719bb851264e81e` |
| Raspberry Pi Pico 2 W | **1 957 784 B** (`0x101DDF98`, 6 119 simboli) | `86f07edc11a6fd0f7852700481dd6d687e3a18dcad95e0a8b98abe1a786887d4` |

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md, ROADMAP, build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.32.0.md`: DS-01…DS-81, X1–X14, EX-01…EX-07, ST-01…ST-07, N1–N7, V1–V11, risposte D-1…D-7 | fatta |
| 2–3 | motore `dist_math`, nucleo `dmode`, controller, `GraphPictures`, Statistics › DIST, MEMORY, eActivity; `dist_math_test`, `distribution_test`, `distribution_flow_test`; schermate 509–539 | fatta |
| 4 | cancello: Plus 118/118, Pico 2 W 56/56, anche ASan/UBSan e TSan; fuzzing ≥ 300 s; simulatore 523 schermate (31 nuove, 6 rifatte); ritorno alla v1.31.0 provato; firmware senza warning (Plus 4 650 516 B, Pico 2 W 1 965 784 B); relay 15/15 (numeri in `docs/BUILD_STATUS.md`) | fatta |
| 5 | chiusura: `VERSION` 1.32.0, documenti, PR verso `main` | fatta |

Note dalla v1.32.0 utili dopo:
- `decodeParts` (`src/workspace.cpp`) ammette 24 modalità, una per bit di un `u32`:
  una 25ª modalità con striscia richiede un tipo più grande.
- Un test di striscia deve passare da eActivity (documento salvato e riaperto):
  `beginStrip`/`endStrip` da soli non rileggono i dati. I test di Conic, Dyna e
  Financial usano ancora quella forma.
- Il firmware è senza RTTI: niente `dynamic_cast` (sul PC compila).
- Dopo un cambio di `VERSION` le build host vanno riconfigurate (`cmake -S tests …`),
  altrimenti test e schermate hanno ancora la versione vecchia.
- Fuzzing di Distribution: anche `FXAI_FUZZ_DIST_CORE=1`.

Note dalla v1.31.0 utili dopo:
- Un dato nuovo del workspace va aggiunto a `mainmem::kinds()`
  (`src/main_memory.cpp`): da lì arrivano MEMORY, Link e `@MainMem`.
- Un segreto nuovo va tolto in `mainmem::publicRecord` e tenuto in `loadRecord`.
- Una modalità nuova in Examination nasce bloccata: si ammette in
  `exam::allowed()`.
- Un testo nuovo di Memory, System, Link o delle finestre comuni passa da `tr()`
  e va in `src/ui_language_table.inc`: `translationsComplete` fallisce se manca.
- Il codice nuovo sta dietro `FXAI_SERVICE_MEMSYS`; nel ramo `#else` anche
  l'ordine delle funzioni deve restare quello di prima, o cambia l'immagine del
  Pico 2 W.
- `architecture_test` legge la tabella di parità dell'analisi e controlla che
  ogni caso nominato esista nei test.
- Una modifica a `ui_kit.hpp`, `app.hpp` o `VERSION` ricompila tutto (circa 300
  file per profilo).

Note dalla v1.30.0 utili dopo:
- `GraphHost` (`include/apps.hpp`) ospita la GraphApp vera in un'altra
  modalità: fotogramma, punti, regressione extra, SKETCH propri; si azzera con
  `host()` a ogni apertura di un'immagine.
- `StatSource::drawFit` passa DRAW di una regressione all'ospite;
  `kStatRegMenu` è la barra delle regressioni di Statistics.
- La sezione `0x0111` va con la versione 2 nell'intestazione del record:
  una sezione con la versione più recente la v1.29.0 la conserva senza
  leggerla. Prova di ritorno: programma in
  `/tmp/claude-0/.../scratchpad/compat/compat.cpp` (non nel repository),
  compilato contro la libreria host della versione di riferimento.
- Per i fuzzer serve `libclang-rt-18-dev` (runtime di libFuzzer).

### 2.0a Stato del branch `claude/dreamy-volta-qo3jgl` (v1.31.0 fatta, unita con la PR #17)

Obiettivo: **Memory, System e Link alla parità completa** con i capitoli
11–13 della fx-CG50, solo sulla Pimoroni Pico Plus 2 W: Link da Base ad
Available, Memory e System con la tabella di parità completa. Pico 2 W
congelato (immagine identica alla v1.30.0 salvo i byte della versione e della
data, `architecture_test` con le 23 modalità). Base `main` = `b4b5bdf` (merge
della PR #15). Schermate nuove dalla **467**, prove su hardware dalla
**HW-551**.

Stato controllato nella fase 0 (29 dicembre 2026): PR #15 unita in `main`
(`b4b5bdf`), CI di `main` verde su quel commit (push e avvio manuale); tag e
release `v1.29.0` (28 dicembre, su `990d88f`) e `v1.30.0` (29 dicembre, su
`b4b5bdf`) **pubblicati**. Aperta la PR #16 (solo documenti: progetto di
PicoCalc Studio), con la decisione D5 (Link v2 nella v1.31.0) ancora da
prendere: è tra le domande della fase 1.

Build di riferimento della v1.30.0 (fase 0) nel worktree separato
`/home/user/ref130` (`b4b5bdf`, Pico SDK 2.2.0), senza warning del
compilatore:

| Scheda | Immagine | SHA-256 dell'UF2 |
|---|---|---|
| Pimoroni Pico Plus 2 W | **4 305 960 B** (`__flash_binary_end` = `0x1041B428`; margine al 90 %: 9 835 070 B) | `73427a6c6025b04a06ec6e86457659c9a59e8ebe3b1fce68556444f8b7146844` |
| Raspberry Pi Pico 2 W | **1 957 784 B** (`0x101DDF98`, 6 119 simboli) | `0736b6536651bd4d4f52e094e94db1befb2d72d82f7fc512cea01050bc61102b` |

Le dimensioni sono quelle di BUILD_STATUS della v1.30.0; gli SHA-256 cambiano
perché l'immagine contiene la data di compilazione.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero (PR #15 unita, tag `v1.29.0` e `v1.30.0` pubblicati), build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.31.0.md`: tabella MEM-01…MEM-77, SYS-01…SYS-35, LNK-01…LNK-68, esempi X1–X10, decisioni Q1–Q23, differenze D1–D13, formati, voci da confermare V1–V10, domande D-1…D-9 con le risposte del proprietario (disco USB, Link v2, **Examination da fare**, due PicoCalc con un **cavo USB-C – USB-C** tra i moduli, italiano e inglese, riposo dopo 10 minuti, segreti mai fuori, tutti i livelli, RESET dei file con due conferme) | fatta |
| 2 | nucleo: `main_memory`, `storage_browser`, `power_policy`, `system_state`, `system_manager`, `exam_mode`, `link_session`, `usb_disk`, `ui_language`; `memory_manager_test`, `system_manager_test`, `link_v2_test`, un caso per ogni voce; `tools/picocalc_link.py` v2; E0-1…E0-3 corretti | fatta |
| 3 | controller `memory_plus_app`, `system_plus_app`, `link_app`, `memory_browser`, `plus_services`; `usb_pico.cpp` (seriale, disco, host); `memory_flow_test`, `system_flow_test`, `link_flow_test`; schermate 467–508 | fatta |
| 4 | cancello: Plus 115/115, Pico 2 W 55/55, anche ASan/UBSan e TSan; fuzzing ≥ 300 s senza artefatti (`fuzz_mainmem` e `fuzz_memsys` nuovi); simulatore Plus 492 identiche (42 nuove, 10 rifatte), Pico 2 W 448 su 449 (la 295 per la versione); ritorno alla v1.30.0 provato; firmware senza warning: Plus **4 572 080 B**, Pico 2 W 4 byte diversi (la versione), 6 119 simboli uguali; relay 15/15 | fatta |
| 5 | chiusura: `VERSION` 1.31.0, `MEMORY.md`, `SYSTEM.md`, `LINK.md`, HARDWARE_TEST (HW-551…HW-582), SVILUPPO, note di rilascio, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE, TESTING, README; PR verso `main` | fatta |

### 2.0quater Stato del branch `claude/wizardly-johnson-yinzzg` (v1.30.0 fatta, unita con la PR #15)

Obiettivo: **Picture Plot alla parità completa** con il capitolo 15 della
fx-CG50 → Available, solo sulla Pimoroni Pico Plus 2 W; Pico 2 W congelato
(immagine identica alla v1.29.0 salvo i byte della versione e della data,
simboli controllati con `arm-none-eabi-nm`, `architecture_test` con le 23
modalità). Base `main` = `990d88f` (v1.29.0: PR #13 `0f980cf` e documenti
della PR #14). Fonte: Guida dell'utilizzatore fx-CG50 in italiano (software
3.00), capitolo 15 (PDF 521–538) e i rimandi (1-38, 5-5…5-12, 5-20…5-22,
5-36…5-38, 5-50…5-54, 6-16/6-17/6-24, 10-17, 11-3…11-6, 13-5, α-11), letta
con `git show b527364:fx-CG50_Soft_IT.pdf` solo nello scratchpad, **mai
ricommittata**. Schermate nuove dalla **435**, prove su hardware dalla
**HW-529**.

Stato controllato nella fase 0 (28 dicembre 2026): PR #13 e #14 unite in
`main`; CI di `main` verde sul merge della PR #13 (run 52322628697), quella
sul merge della PR #14 (documenti) poi verde; tag e release `v1.29.0` **non
ancora pubblicati** (ultima release `v1.28.0`).

Build di riferimento della v1.29.0 (fase 0) nel worktree separato
`/home/user/ref129` (`990d88f`, Pico SDK 2.2.0 come in `release.yml`), senza
warning del compilatore:

| Scheda | Immagine | SHA-256 dell'UF2 |
|---|---|---|
| Pimoroni Pico Plus 2 W | **4 239 720 B** (`__flash_binary_end` = `0x1040B168`; margine al 90 %: 9 901 310 B) | `d8773af1842f716b1b1366890dfdde6f63745814e2636d6164cca31771dfbf16` |
| Raspberry Pi Pico 2 W | **1 957 784 B** (`0x101DDF98`, 6 119 simboli) | `6033dd862c6504a06f8d784f3426ecc91288b5985726045a67591d7ebd693a72` |

Le dimensioni sono quelle di BUILD_STATUS della v1.29.0; gli SHA-256 cambiano
perché l'immagine contiene la data di compilazione.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero (PR #13 e #14 unite, tag `v1.29.0` non pubblicato), build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.30.0.md`: tabella PP-01…PP-112, esempi X1–X10, decisioni Q1–Q25, differenze D1–D9, formati, voci da confermare V1–V8, domande D-1…D-4 con le risposte del proprietario (file compagno, `.pcbook` con MAKE, `pict_tool.py`, 999 punti) | fatta |
| 2 | nucleo `src/picture_plot.cpp` e `src/picture_plot_file.cpp` (punti, UNDO, salti, tempo T, AXTRANS, Fade, PLAY, sezione `0x0111` v2 con la v1, compagno `.pcplot` v2 con la v1, flipbook `.pcbook` v1, MAKE), `picture_plot_test` (895 controlli + le immagini dello strumento), `tests/picture_plot_reference.py --check`, `tools/pict_tool.py` (`--self-test` in CTest) e le immagini di prova generate in `tests/sim/picture_plot_v130`; Plus 108/108 | fatta |
| 3 | `GraphHost` in GraphApp (fotogramma con il Fade, punti nello strato dei grafici, regressione «Regression» tracciabile, TRACE sui punti con SHIFT 5 FORMAT, SKETCH propri, DefG solo Y=), `StatSource::drawFit` e `kStatRegMenu`, controller in tre sorgenti (`src/apps/picture_plot_{app,list,axtrans}.cpp`, stato in `picture_plot_ui.hpp`), MEMORY PICTPLOT, registro **Available**; `picture_plot_flow_test` (1 545 controlli, un caso per voce), `tests/sim/picture_plot_v130.txt` (435–466); rifatte per un cambiamento voluto 105, 351, 432 (MEMORY con PICTPLOT), 145 (Picture Plot alla parità, `base_v117.txt` adattato), 172 (menu senza il triangolo); Plus 109/109, Pico 2 W 55/55 | fatta |
| 4 | cancello: Plus 109/109, Pico 2 W 55/55, anche ASan/UBSan e TSan (nessun rapporto); fuzzing ≥ 300 s senza artefatti sul codice finale: `fuzz_pictplot` nuovo 1 508 e 1 769 esecuzioni (308 s, 317 s), `fuzz_modes` 4 360 693 (306 s; il giro prima aveva trovato E1), `fuzz_workspace` 1 192 193 (304 s), `fuzz_eactivity` 1 329 (309 s) e 3 752 232 sui soli documenti (303 s), `fuzz_ui` 10 974 (307 s), `fuzz_dual` 14 192 (318 s), `fuzz_stats` 1 493 783 (308 s), `fuzz_sheetui` 10 839 (306 s), `fuzz_typedfile` 74 818 147 (305 s); simulatore Plus 450 schermate identiche (32 nuove 435–466; 6 rifatte: 105, 351, 432 MEMORY con PICTPLOT; 145 Picture Plot alla parità; 172 menu senza il triangolo; 295 la versione); Pico 2 W 416 su 417 identiche, la 295 solo nelle cifre; ritorno alla v1.29.0 provato; firmware senza warning: Plus **4 305 960 B**, RAM statica +256 B; Pico 2 W 8 byte diversi (la versione), 6 119 simboli agli stessi indirizzi; relay 15/15 | fatta |
| 5 | chiusura: `VERSION` 1.30.0, `docs/PICTURE_PLOT.md` riscritta, `docs/HARDWARE_TEST_v1.30.0.md` (HW-529…HW-550), `docs/reports/SVILUPPO_v1.30.0.md`, `docs/releases/v1.30.0.md`, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE, TESTING, README, docs/README; PR verso `main` | fatta |

### 2.0a Stato del branch `claude/inspiring-dirac-tenqdj` (v1.29.0 fatta, unita con la PR #13)

Obiettivo: **Spreadsheet alla parità completa** con la fx-CG50 (capitolo 9
«Foglio di calcolo») → Available, solo sulla Pimoroni Pico Plus 2 W; Pico 2 W
congelato (immagine identica alla v1.28.0 salvo i byte della versione e della
data, `architecture_test` con le 23 modalità). Base `main` = `8ea7717` (merge
della PR #12). Fonte: Guida dell'utilizzatore fx-CG50 in italiano (software
3.00), capitolo 9 (PDF 361–396), 1-37 (PDF 44), 3-18…3-20 (PDF 133–135),
capitolo 6 (grafici e calcoli), 10-17 (PDF 413), 11-4 (PDF 423), 14-64 (PDF
520), α-6 (PDF 558); letta dalla storia di git (`b527364`) solo nello
scratchpad come descrizione del comportamento, **mai ricommittata**.

Build di riferimento della v1.28.0 (fase 0) nel worktree separato
`/home/user/ref128` (`8ea7717`), senza warning del compilatore:

| Scheda | Immagine | SHA-256 dell'UF2 |
|---|---|---|
| Pimoroni Pico Plus 2 W | **4 081 280 B** (margine al 90 %: 10 059 750 B) | `0b378b71788d025f0711f3503eb66c3b58cae5cc6d722a788f0b8cb92490da74` |
| Raspberry Pi Pico 2 W | **1 957 784 B** | `0df1c0c68c5bd909a8f7ab3d21c2078e1ee6514bdd18721e16eb59b5e329de3e` |

Le dimensioni sono quelle di BUILD_STATUS della v1.28.0; gli SHA-256 cambiano
rispetto a BUILD_STATUS perché l'immagine contiene la data di compilazione.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero (PR #12 unita, tag `v1.28.0` non pubblicato), build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.29.0.md`: tabella SS-01…SS-134 (138 con quelle scoperte dopo), esempi X1–X12, decisioni Q1–Q30, regole dei riferimenti R1–R8, Auto Save A1–A8, differenze D1–D9, voci da confermare V1–V11 | fatta |
| 2 | nucleo `fx::sheet` in quattro sorgenti (`src/spreadsheet*.cpp`), comandi Cell… e confronti con ERROR/BLANK/testo nel motore unico, `csv::DecodeTask`, dati di altre modalità in `StatisticsApp` (`StatSource`), colori dei singoli dati delle liste (sezione `0x0002`); `spreadsheet_test` e `tests/spreadsheet_reference.py --check` | fatta |
| 3 | controller in tre sorgenti (`src/apps/spreadsheet_{app,forms,view}.cpp`), Auto Save a passi (`files::AtomicWrite`), GRAPH e CALC con le schermate di Statistics, STORE/RECALL, CSV, MEMORY S-SHEET, Geometry STORE › S-SHT, registro Available; `spreadsheet_flow_test` (un caso per voce), `tests/sim/spreadsheet_v129.txt` (399–434) | fatta |
| 4 | cancello: Plus 105/105, Pico 2 W 55/55, anche ASan/UBSan e TSan (nessun rapporto); fuzzing ≥ 300 s senza artefatti sul codice finale: `fuzz_sheet` 315 045 esecuzioni (321 s), `fuzz_sheetui` nuovo 13 856 (315 s), `fuzz_modes` 4 453 321 (304 s), `fuzz_ui` 11 321 (303 s), `fuzz_workspace` 1 723 935 (303 s), `fuzz_typedfile` 65 827 735 (307 s), `fuzz_eactivity` 2 123 (310 s) e 4 381 066 sui soli documenti (306 s), `fuzz_csv` 1 900 904 (306 s), `fuzz_geometry` 121 950 (302 s), `fuzz_expr` 347 621 (303 s), `fuzz_stats` 1 547 625 (310 s) (errori E1–E5 in SVILUPPO §5); simulatore Plus 418 schermate identiche (36 nuove 399–434; 6 rifatte: 105 e 351 MEMORY con S-SHEET; 128 menu senza il triangolo di Spreadsheet; 129 e 130 Spreadsheet alla parità, con `base_v117.txt` adattato; 295 la versione); Pico 2 W 416 su 417 identiche, la 295 solo nella cifra; firmware senza warning: Plus **4 239 720 B**, RAM statica +832 B; Pico 2 W 4 byte diversi (la versione), 6 119 simboli agli stessi indirizzi; relay 15/15 | fatta |
| 5 | chiusura: `VERSION` 1.29.0, `docs/SPREADSHEET.md` riscritta, `docs/HARDWARE_TEST_v1.29.0.md` (HW-507…HW-528), `docs/reports/SVILUPPO_v1.29.0.md`, `docs/releases/v1.29.0.md`, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE, EACTIVITY, GEOMETRY, STATISTICS, TESTING, README, docs/README | fatta |

### 2.0ter Stato del branch `claude/bold-planck-gk3piw` (v1.28.0 fatta, unita con la PR #12)

Obiettivo: **Financial alla parità completa** con la fx-CG50 (capitolo 7
«Calcoli finanziari») → Available, solo sulla Pimoroni Pico Plus 2 W; Pico 2 W
congelato (immagine identica alla v1.27.0 salvo i byte della versione,
`architecture_test` invariato). Base `main` = `800b325` (merge della PR #11,
v1.27.0). Fonte: Guida dell'utilizzatore fx-CG50 in italiano (software
3.00), capitolo 7 (PDF 274–293), 8-48…8-50 (PDF 341–343), 1-29/1-32 (OPTN e
VARS › FINANCE), Setup 1-3x, MEMORY 13-x, errori α-x; letta dalla storia di
git (`b527364`) solo come descrizione del comportamento, **mai ricommittata**.
Il manuale inglese v3.60 non è scaricabile da questo ambiente (casio.co.uk
risponde 403 ai client automatici): le voci dubbie sono segnate in
ANALISI_FONTI_v1.28.0.

Build di riferimento della v1.27.0 (fase 0) nel worktree separato
`/home/user/ref127` (`800b325`): Plus **4 029 132 B** (come BUILD_STATUS della
v1.27.0; 34 100 B alla riga informativa 0x3E0000, non un soffitto), Pico 2 W
**1 957 784 B** (SHA-256 dell'UF2 `b99a1a79…`), entrambe senza warning del
compilatore.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero (v1.27.0 unita con la PR #11, tag non pubblicato), build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.28.0.md`: tabella FN-01…FN-105, esempi del manuale X1–X9, decisioni Q1–Q21, differenze D1–D9, tolleranze, voci da confermare V1–V5 (manuale inglese non scaricabile) | fatta |
| 2 | nucleo puro `fx::fin` (calendario 365/360, Simple, Compound con Newton e bisezione di ripiego, Cash, Amortization con il segno di PMT, Conversion, Cost, Days, Depreciation SL/FP/SYD/DB, Bond con le cedole all'indietro e la regola di fine mese, grafici e TRACE, sezione `0x010B` e `.pcfin` v2 con la v1 letta), `calc_library` sopra il nucleo (solo Plus), `financial_test` (56 casi, 313 controlli), `tests/financial_reference.py --check` (confronto con numpy-financial e QuantLib) | fatta: Plus 101/101, Pico 2 W 55/55; `financial_app.cpp` solo adattato al nucleo (stessa Base), la fase 3 lo riscrive |
| 3 | controller `src/apps/financial_app.cpp` riscritto (menu a due schermate, SET UP con Payment/Date Mode/Periods/YR./Graph Color e Label/Background/Fade di Graph, nove pagine, risultato con REPEAT/AMORTZN/COMPND/TABLE/MEMO/GRAPH, OPTN →Ans, «Input a Date», LIST e ▶LIST, FP › FP/I%, GRAPH con TRACE e FORMAT; un campo non toccato tiene il valore pieno), `FinancialApp::Probe`; integrazioni dietro `FXAI_MODE_FINANCIAL`: `ServiceResolver::financeSetup/storeTvm`, Smpl_/Cmpd_ (P/Y e C/Y facoltativi, variabili TVM)/Amt_/Days_Prd/Bond_PRC/Bond_YLD con il SET UP in `expression.cpp` (`MaxCallArguments` 9), comandi DateMode365/360, PmtBgn/PmtEnd, PeriodsAnnual/PeriodsSemi in `graph_commands.cpp`, OPTN › FINANCE a due livelli e VARS › FINANCE in Run-Matrix, CATALOG, libreria `fx` (cost, sell, margin, bondPrc, bondYld nei quattro linguaggi, `Host::financeSetup`), voce FINANCE di MEMORY; registro **Available**; `financial_flow_test` (61 casi, 254 controlli), `financial_test` 64 casi (347 controlli) | fatta: Plus 102/102, Pico 2 W 55/55 |
| 4 | cancello (con `VERSION` ancora 1.27.0) | fatta: Plus 102/102, Pico 2 W 55/55, anche ASan/UBSan e TSan (nessun rapporto); fuzzing ≥ 300 s senza artefatti sul codice finale: `fuzz_financial` nuovo (i primi giri hanno trovato **E1** tolleranza con un minimo fisso e IRR con flussi di un solo segno, **E2** grafico di Amortization oltre il `double`, **E3** tolleranza relativa alla somma dei dati invece che ai termini; E4 dell'harness: NaN e residui mal condizionati; fixture `tests/fixtures/fuzz/fuzz_financial_*.bin`, test `cashIrrDegenerate`, `amortGraphOverflow`, `compoundRateTolerance`; poi 1 783 390 esecuzioni in 328 s), `fuzz_modes` 444 984 (333 s), `fuzz_ui` 16 372 (334 s), `fuzz_workspace` 1 970 816 (328 s), `fuzz_typedfile` 105 943 214 (330 s), `fuzz_eactivity` 1 600 (317 s); simulatore Plus 382 schermate identiche (23 nuove 376–398 in `tests/sim/financial_v128.txt`; rifatte per un cambiamento voluto 105 e 351 MEMORY con FINANCE, 128 e 172 menu senza il triangolo di Financial, 139–140 con `base_v117.txt` adattato); Pico 2 W: le 381 schermate degli script identiche tra il simulatore di `800b325` e questo; firmware senza warning: Plus **4 081 280 B** (+52 148 sulla v1.27.0; 10 059 750 B al budget del 90 %; oltre la riga informativa 0x3E0000: il controllo in sola lettura del record della v1.8.0 non è più attivo, come annunciato), RAM statica +120 B, frame di stack massimo invariato, i più grandi nuovi `fillPage` 920 B e `FinancialApp::key` 888 B; Pico 2 W **identico byte per byte** alla build di riferimento della v1.27.0 (SHA-256 dell'UF2 `b99a1a79…`); `architecture_test` sul Pico 2 W 2 697 controlli (uno in meno: l'`#include "financial.hpp"` di `workspace.hpp` è riconosciuto inattivo con il flag nuovo, gli altri identici); relay 15/15 |
| 5 | chiusura: `VERSION` 1.28.0, `docs/FINANCIAL.md`, `docs/HARDWARE_TEST_v1.28.0.md` (HW-485…HW-506), `docs/reports/SVILUPPO_v1.28.0.md`, `docs/releases/v1.28.0.md`, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE (sezione `0x010B` v2), README, docs/README | fatta: Pico 2 W ricompilato con 5 byte diversi dalla v1.27.0 (la cifra «7» → «8» e un byte della data di compilazione: la build di riferimento è del giorno prima), 6 119 simboli agli stessi indirizzi, 380 delle 381 schermate identiche (la 295 solo nella cifra); Plus 4 081 280 B, la 295 rifatta, 382 schermate identiche; test 102/102 e 55/55 |

### 2.0bis Stato del branch `claude/eloquent-meitner-ykb4h4` (v1.27.0 fatta, unita con la PR #11)

Obiettivo: **Conic Graphs alla parità completa** con la fx-CG50 → Available,
solo sulla Pimoroni Pico Plus 2 W (Pico 2 W congelato: immagine identica
salvo la versione), sul modulo comune `fx::conicmath` senza cambiare
l'uscita di Geometry. Base `main` = `af59b99` (= v1.26.0 `9f24db2` più il
caricamento e la rimozione del PDF del manuale, nessun file del progetto
cambiato). Fonte: **Guida dell'utilizzatore fx-CG50, software 3.00, in
italiano** (`fx-CG50_Soft_IT.pdf`, 623 pagine), tolta dall'albero dal
proprietario per il diritto d'autore e letta dalla storia di git
(`git show b527364:fx-CG50_Soft_IT.pdf`) solo come descrizione del
comportamento, **mai ricommittata**: 5-48/5-49 (PDF 188–189), 5-59…5-61
(PDF 199–201), Modify 5-36…5-38 (PDF 176–178), Pan 5-9, eActivity 10-x,
MEMORY 13-5, Link 13-13, errori α-4. Le liste dei modelli POL e PARAM si
completano con le schermate del foglio di lavoro di Casio Education UK
(«Plotting circles and conics on the fx-CG50») e con il manuale inglese della
fx-9860GII v2.11 (stessa modalità CONICS): fonti e certezza di ogni modello
in `docs/reports/ANALISI_FONTI_v1.27.0.md` §2.

Build di riferimento della v1.26.0 (fase 0) nel worktree separato
`/home/user/ref126` (`9f24db2`), per i confronti finali: Plus **3 985 560 B**
(come BUILD_STATUS della v1.26.0; restano 77 672 B alla riga informativa
0x3E0000 e 212 840 B a quella 0x401000, non soffitti), Pico 2 W
**1 957 784 B** (SHA-256 dell'UF2 `219e9445…`), entrambe senza warning del
compilatore.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero, build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.27.0.md`: 30 modelli (9 RECT, 15 POL, 6 PARAM) con fonte e certezza, tabella CG-01…CG-75, decisioni Q1–Q21, differenze D1–D8 | fatta; modelli incerti **confermati** dal proprietario (§10: P1, P3, L4, L9, L13–L15, riga E=1 fissa, condizioni di L5–L7) |
| 2 | nucleo puro (`fx::conic` sopra `fx::conicmath`, nessuna funzione di `conicmath` cambiata), `conic_test` (47 casi, 52 568 controlli), `tests/conic_reference.py --check` (50 casi, 35 condizioni) | fatta: Plus 98/98; `conic_app.cpp` solo adattato al nucleo (stessa Base), la fase 3 lo riscrive |
| 3 | controller `src/apps/conic_app.cpp` riscritto (lista con formule a due livelli e icone, coefficienti con le condizioni, MODIFY con Step, sagoma tenue e COPY, SHIFT F1–F5, OPTN PAN, SHIFT 5 FORMAT, SET UP), `ConicGraphsApp::Probe`, strisce (`stripentry::ConicsGraph/ConicsEditor`), voce CONICS di MEMORY, `.pcconic` v2, registro **Available**; `conic_flow_test` (38 casi, 204 controlli) | fatta: Plus 99/99, Pico 2 W 55/55 |
| 4 | cancello (con `VERSION` ancora 1.26.0) | fatta: Plus 99/99, Pico 2 W 55/55, anche ASan/UBSan e TSan (nessun rapporto; Plus ripetuta dopo E1); fuzzing senza artefatti: `fuzz_conic` nuovo (il primo giro ha trovato **E1**: con A = 1E300 i rami avevano un intervallo infinito; fixture `tests/fixtures/fuzz/fuzz_conic_branch_{1,2,3}.bin`, test `branchesExtremeValues`; rifatto 5 820 923 esecuzioni in 330 s), `fuzz_modes` 1 345 297 (329 s), `fuzz_ui` 19 080 (328 s), `fuzz_workspace` 2 235 236 (328 s), `fuzz_typedfile` 144 784 199 (330 s), `fuzz_eactivity` 4 755 (324 s); simulatore Plus 359 schermate identiche (22 nuove 354–375 in `tests/sim/conic_v127.txt`; rifatte per un cambiamento voluto 128 e 172 menu senza il triangolo di Conic, 136–138 Conic con `base_v117.txt` adattato, 105 e 351 MEMORY con CONICS); Pico 2 W: le 358 schermate degli script identiche tra il simulatore di `9f24db2` e questo; firmware senza warning: Plus **4 029 132 B** (+43 572 sulla v1.26.0; 10 111 898 B al budget del 90 %; 34 100 B alla riga informativa 0x3E0000), RAM statica +48 B, frame di stack massimo invariato (`conicmath::recognize` 4 576 B), il più grande nuovo `ConicGraphsApp::key` 1 296 B; Pico 2 W **identico byte per byte** alla build di riferimento della v1.26.0; ridisegno completo sul PC 0,06 ms; relay 15/15 |
| 5 | chiusura: `VERSION` 1.27.0, `docs/CONIC_GRAPHS.md`, `docs/HARDWARE_TEST_v1.27.0.md` (HW-463…HW-484), `docs/reports/SVILUPPO_v1.27.0.md`, `docs/releases/v1.27.0.md`, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE (sezione `0x0108` v2), README | fatta: Pico 2 W ricompilato con 4 byte diversi dalla v1.26.0 (la cifra «6» → «7»), 6 119 simboli agli stessi indirizzi, 357 delle 358 schermate identiche (la 295 solo nella cifra); Plus 4 029 132 B, la 295 rifatta, 359 schermate identiche; test 99/99 e 55/55 |

### 2.1 Stato del branch `claude/charming-lamport-o8enbn` (v1.26.0 fatta)

Base `main` = `5f6a30a` (v1.25.0, merge della PR #9). Build di riferimento
della v1.25.0 delle due schede in un worktree separato (fase 0), per i
confronti finali: Plus **3 950 704 B**, Pico 2 W **1 957 784 B** (come
BUILD_STATUS della v1.25.0). Fonte del manuale: PDF ufficiale v3.60
(`fx-CG50_Soft_v360_EN.pdf` da casio.com), §5-42…5-45 alle pp. 183–186.

| Fase | Che cosa | Stato |
|---|---|---|
| 0 | allineamento: CONTINUE.md e ROADMAP con lo stato vero, build di riferimento | fatta |
| 1 | `docs/reports/ANALISI_FONTI_v1.26.0.md`: tabella DG-01…DG-40, decisioni Q1–Q14, differenze D1–D6 | fatta |
| 2 | nucleo puro `fx::dyna`, `dyna_test`, `tests/dyna_reference.py` | fatta |
| 3 | controller e integrazioni, `dyna_flow_test`, Dyna → Available | fatta |
| 4 | cancello | fatta |
| 5 | chiusura: VERSION 1.26.0, documentazione | fatta |

Fase 2 (nucleo): `include/dyna.hpp` e `src/dyna.cpp` riscritti (BUILT-IN,
`frameValues`, `Sequence` Cont/Stop/Stop&Go, `FrameTask` con Y=Draw Speed
High, `FrameCache` e Locus, Dynamic Graph Memory `capture`/`apply`/`validate`,
sezione 0x0105 v2 con la v1 letta, `.pcdyna` v2 con la v1 letta);
`tests/dyna_test.cpp` (22 voci, 307 controlli) e `tests/dyna_reference.py
--check` in CTest; test Plus 95/95, Pico 2 W 55/55. Il controller
`src/apps/dyna_app.cpp` e' solo adattato al nucleo (stesso modulo della
v1.17.0, stato Base): la fase 3 lo riscrive. Trovato in fase 2 (errore **E1**,
da correggere in fase 3 solo sulla Plus): i testi BUILT-IN di Graph
`"Asin(Bx+C)"`… si leggono come arcoseno (`asin`), servono `"A sin(Bx+C)"`….
Le lettere R, T, X, Y (ed e, i) non sono coefficienti (il parser non
distingue maiuscole e minuscole): differenza da aggiungere in D7.

Fase 3 (controller e integrazioni): `src/apps/dyna_app.cpp` riscritto (un
solo file, come Recursion: lista Y1–Y20 condivisa, SELECT/DELETE/TYPE/VAR/
BUILT-IN/RECALL, OPTN FORMAT/OPEN/SAVE·AS, VAR con SEL/SET/SPEED/DYNA, SET UP,
V-Window con INITIAL/TRIG/STANDRD, disegno a passi con cache, Locus, Stop,
Stop&Go, AC = Break con il menu della velocità e STORE, Fade I/O con OPTN,
sfondo di Graph); `DynaGraphApp::Probe` in `include/apps.hpp`. Integrazioni,
tutte dietro `FXAI_MODE_DYNAGRAPH` con il codice di prima nel ramo `#else`:
comandi D SelOn/D SelOff/D Var/Y=Type/r=Type/ParamType/LocusOn/LocusOff/
Y=DrawSpeedNorm/Y=DrawSpeedHigh/DrawDyna e `graphcmd::opensGraph`
(`src/graph_commands.cpp`), Run-Matrix e Program aprono Dyna dopo DrawDyna,
striscia «Dynamic Graph» con la parte Graph (`src/eactivity.cpp`), voce
«DYNA MEM» in MEMORY, `.pcdyna` versione 2 (`src/typed_files.cpp`), errore
E1 corretto in `src/apps/graph_app.cpp` (`FXAI_BOARD_PICO_PLUS_2W`). Registro:
Dyna **Available** (`missing` vuoto), servizi GraphCore e Files, dati
Functions/Lists/Graph, collegamenti Run-Matrix ⇄ Dyna e Program → Dyna.
Test: `dyna_test` 23 voci (334 controlli, con `commands`), `dyna_flow_test`
29 casi (113 controlli, E1 compreso); `base_flow_test`, `graph_cmd_v112_test`,
`base_modes_test`, `apps_init_test`, `workspace_v117_test`, `architecture_test`
(flag `FXAI_MODE_DYNAGRAPH` in `buildFlag`) aggiornati. Plus 96/96, Pico 2 W
55/55. Le schermate 131–132 di `tests/sim/base_v117.txt` (Dyna Base) vanno
viste nel cancello (fase 4): la modalità è cambiata.

Fase 4 (cancello, con `VERSION` ancora 1.25.0): test Plus 96/96 (90 suite
C++ con 42 497 controlli: `dyna_test` 366, `dyna_flow_test` 117,
`architecture_test` 3 950) e Pico 2 W 55/55 (gli stessi conteggi della
v1.25.0 salvo `architecture_test` 2 699 e `mem_pools_smoke`), anche con
ASan/UBSan (nessun rapporto) e TSan. Fuzzing ≥ 300 s senza artefatti: `fuzz_dyna` nuovo
(il primo giro ha trovato **E3**, un errore dell'harness: un letterale
esadecimale oltre 64 bit fa lanciare al tokenizzatore `std::overflow_error`;
fixture `tests/fixtures/fuzz/fuzz_dyna_hex_overflow_{1,2,3}.bin`; rifatto
209 550 esecuzioni in 316 s), `fuzz_modes` 2 044 705 (305 s),
`fuzz_workspace` 2 015 005 (302 s), `fuzz_typedfile` 78 576 787 (306 s),
`fuzz_ui` 20 916 (313 s), `fuzz_eactivity` 1 933 (294 s, con la build in parallelo) e 553 (310 s) e con i soli documenti
8 667 106 (302 s). Comandi di Dyna anche nel CATALOG (`src/calc_library.cpp`,
dietro `FXAI_MODE_DYNAGRAPH`, test `catalogCommands`): l'editor matematico
non inserisce spazi battuti. Simulatore: 337 schermate identiche a
`docs/screenshots` (14 nuove 340–353 in `tests/sim/dyna_v126.txt`; rifatte
per un cambiamento voluto 105 DYNA MEM, 128 menu senza il triangolo di Dyna,
131–132 Dyna con `base_v117.txt` adattato); Pico 2 W: le 322 schermate degli
script della v1.25.0 identiche tra il simulatore di `5f6a30a` e questo.
Firmware senza warning del compilatore: Plus **3 985 560 B** (+34 856 sulla
v1.25.0; restano 10 155 470 B nel budget del 90 %; sotto 0x3E0000 per altri
77 672 B), RAM statica +200 B (`firmware`: lo stato di Dyna con la Dynamic
Graph Memory nel Workspace), frame di stack massimo invariato
(`conicmath::recognize` 4 576 B), il più grande nuovo `DynaGraphApp::key`
1 352 B; Pico 2 W **identico byte per byte** alla build di riferimento della
v1.25.0 (SHA-256 dell'UF2 `b5868b6d…`, 6 119 simboli agli stessi
indirizzi). Tempo del fotogramma sul PC (`dyna_flow_test` `frameTime`):
calcolo di un grafico Y= 0,151 ms (High 0,113), r= 0,019, Param 0,076;
disegno con un grafico 0,034 ms, con Locus di 100 grafici 1,452 ms. Relay
15/15.

Fase 5 (chiusura): `VERSION` 1.26.0; Pico 2 W ricompilato: 4 byte diversi
dalla v1.25.0 (la cifra «5» → «6» nelle quattro stringhe della versione),
6 119 simboli agli stessi indirizzi, 322 schermate degli script della v1.25.0
identiche salvo la cifra della versione nella 295; Plus 3 985 560 B, la 295
rifatta (versione 1.26.0), 337 schermate identiche; test 96/96 e 55/55.
Documenti: `docs/DYNA_GRAPH.md`, `docs/HARDWARE_TEST_v1.26.0.md`,
`docs/reports/SVILUPPO_v1.26.0.md`, `docs/releases/v1.26.0.md`, CHANGELOG,
BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE (sezione
`0x0105` v2), README.

La v1.25.0 (branch `claude/happy-cray-ux0q5d`, fasi 1–7) è unita in `main`
con la PR #9. Cancello della v1.25.0: test Plus 93/93 e Pico 2 W 55/55, anche
con ASan/UBSan e TSan; libFuzzer ≥ 300 s su `fuzz_geometry`, `fuzz_modes`,
`fuzz_workspace`, `fuzz_typedfile`, `fuzz_ui` senza artefatti; schermate
nuove 318–339.

### 2.2 Da fare, in quest'ordine

1. Fatto: tag e release `v1.25.0`; PR #10 unita in `main`, tag e release
   `v1.26.0` (note in `docs/releases/v1.26.0.md`) con `release.yml`.
2. **v1.27.0 — Conic Graphs**: fatta (§2.0bis), unita in `main` con la PR
   #11 (`800b325`); tag e release `v1.27.0` pubblicati.
3. **v1.28.0 — Financial**: fatta (§2.0ter), unita in `main` con la PR
   #12 (`8ea7717`); tag e release `v1.28.0` pubblicati.
4. **v1.29.0 — Spreadsheet** (cap. 9): fatta (§2.0a), unita in `main` con la
   **PR #13** (`0f980cf`), tag e release `v1.29.0` pubblicati.
5. **v1.30.0 — Picture Plot** (cap. 15): fatta (§2.0quater), unita con la PR #15
   (`b4b5bdf`), tag e release `v1.30.0` pubblicati; **v1.31.0** (§2.0a) unita con la
   PR #17; **v1.32.0** (§2.0) con la PR da unire. Poi la **v1.33.0** (§2.0).
6. **Collaudo fisico** appena c'è la PicoCalc: HW-583…HW-606 (v1.32.0, HW-599 su
   tutte e due le schede), HW-551…HW-582 (v1.31.0), HW-529…HW-550 (v1.30.0, con
   i confronti V1–V8 sulla fx-CG50 e i tempi dei flipbook), HW-507…HW-528 (v1.29.0, con i
   confronti V1–V11 sulla fx-CG50), HW-485…HW-506 (v1.28.0, con
   i confronti V1–V5 su una fx-CG50), HW-417…HW-440 (v1.25.0),
   HW-441…HW-462 (v1.26.0) e HW-463…HW-484 (v1.27.0: leggibilità delle
   formule a due livelli e delle icone, HW-465; tempo del disegno, HW-469), in particolare la fluidità dell'animazione e del
   Locus con 100 grafici sul Cortex-M33 (HW-456, HW-457), i tempi del
   ridisegno con 20 coniche e 10 luoghi (HW-440) e la schermata Formule
   (HW-431).

### 2.2bis Riferimenti rapidi del codice della v1.28.0 (Financial)

- Nucleo: `include/financial.hpp`, `src/financial.cpp` (calendario `Date`,
  `dayNumber` dal 1/1/1901, `days360`, `addDays`; `Settings`; `simple`;
  `solve` e `findRoot` con Newton, bisezione e scala dei termini; `npv`,
  `irr`, `pbp`; `amortRows`; `depreciationTable`, `fpRate`; `bondDays`,
  `couponDates`, `bondPrice`, `bondYield`; `compute` per ogni `Calc`;
  `graph` con `Mark`/`TraceItem`; codifica v1/v2 e `.pcfin`).
- Motore unico: `src/calc_library.cpp` (`#if FXAI_MODE_FINANCIAL`),
  `src/expression.cpp` (`financeFunction`, `bond_prc` in `libraryCall`,
  `ServiceResolver::financeSetup/storeTvm`), `src/graph_commands.cpp`
  (`financeCommand`), `src/apps/run_matrix_app.cpp` (OPTN › FINANCE, VARS ›
  FINANCE), `src/program_fx.cpp` (`fxBond`, `Host::financeSetup`).
- Controller: `src/apps/financial_app.cpp` (schermate Menu, Input, Result,
  Graph, Table, Memo, Setup, List; `applyPage` con `shown` per il valore
  pieno), `FinancialApp::Probe` in `include/apps.hpp`.
- Test: `tests/financial_test.cpp`, `tests/financial_flow_test.cpp`,
  `tests/financial_reference.py` (`--check`, numpy-financial e QuantLib),
  `tools/fuzz/fuzz_financial.cpp`; simulatore `tests/sim/financial_v128.txt`
  (376–398).

### 2.3 Riferimenti rapidi del codice della v1.27.0 (Conic Graphs)

- Nucleo: `include/conic.hpp`, `src/conic.cpp` (`Model` R1…R9, L1…L15,
  P1…P6; `letters`, `condition`, `check`, `canonicalOf`, `quadricOf`,
  `branches`/`point` con `SamplesPerBranch` 400, `traceValues`, `solveMenu`,
  `solve`, `modifyStep`/`modifySet`, `graphCopy`, codifica v1/v2); sopra
  `fx::conicmath` invariato.
- Controller: `src/apps/conic_app.cpp` (`kMarkup` delle formule a due
  livelli, `drawIcon`, `Mode` View/Trace/Pointer/Results/Modify/Pan),
  `ConicGraphsApp::Probe` in `include/apps.hpp`.
- Test: `tests/conic_test.cpp`, `tests/conic_flow_test.cpp`,
  `tests/conic_reference.py` (`--check`), `tools/fuzz/fuzz_conic.cpp`;
  simulatore `tests/sim/conic_v127.txt` (354–375).

### 2.4 Riferimenti rapidi del codice della v1.25.0

- Nucleo analitico: `include/geometry_analytic.hpp` (tolleranze `EpsYes` 1e-9,
  `EpsDegenerate` 1e-12, `MaxDenominator` 10000, `MaxEquation` 128).
- Coniche: `include/conic_math.hpp`, `src/conic_math.cpp` (`Canonical`,
  `Quadric`, `Fit`; `EpsFit` 1e-6, `MaxFitPoints` 256); in Geometry
  `src/geometry_conic.cpp` (`conicOf`, punto legato, luoghi con 241
  campioni e cache).
- Grafo: `evalAnalytic` in `src/geometry.cpp`; costruzioni in
  `src/geometry_build.cpp` (`construct`, `addLineEquation`,
  `addConicEquation`, `addConic`…); file in `src/geometry_file.cpp`
  (`requiredVersion`).
- Misure: `analytic()` e `available()` in `src/geometry_measure.cpp`; testi e
  operandi condivisi in `src/geometry_internal.hpp` (`linearText`,
  `quadricText`, `conicCanonicalText`, `shownConic`, `EpsAxis` 1e-6,
  `EpsShow` 1e-7, `LocusTol` 1e-9); risolutore `SolveTask` (Jacobiana per
  differenze centrali); tipi in `include/geometry.hpp`.
- Formule: `src/geometry_formula.cpp` (`formulaOf`, `formulaIndex`); disegno
  in `src/apps/geometry_view.cpp` (`drawFormula`, `drawHelp`); finestra delle
  schede nei titoli dei menu in `GeometryApp::showMenu`.
- Simulatore: `tests/sim/geometry_v125.txt` (schermate 318–339).

## 3. Cosa è stato fatto nelle ultime sessioni (v1.15.0, v1.16.0, v1.17.0)

| Area | Contenuto |
|---|---|
| Git (v1.22.1) | partenza da `main` = `00c8de6` (v1.22.0 con le note della PR #4; release `v1.22.0` pubblicata dal workflow); commit per blocco su `claude/picocalc-v1-22-1-integration-vfpept`; PR verso `main` |
| v1.22.1 | `ANALISI_FONTI_v1.22.1.md` (30 branch); blocco a: `units.cpp`, `unit_formats.cpp`, `conversion_plus_app.cpp`, sezione `0x0113`, CONVERT sulla tabella unica, `conversion_v114_test`, `fuzz_conversion`, screenshot 256–264; blocco b: `physical_constants.cpp`, CONST, Symbols, glifi in `tools/gen_fonts.py` (`PLUS_ONLY`), `physical_constants_test`, screenshot 265–270; blocco c: `graph_view.cpp`, `graph_dual.cpp`, sezioni `0x0104`/`0x0106`, `.pcpict` v2, `graph_v118_test`, `table_v118_test`, `workspace_v118_test`, `fuzz_dual`, screenshot 271–283; `workspace_v1221_test` con i record reali della v1.22.0 (fixture generate dal tag) e il ritorno alla v1.22.0; budget: `FXAI_PLUS_COLD_SIZE_SOURCES` e controller di Python a `-Os` |
| Git (v1.22.0) | partenza da `main` = `c055018` (v1.21.0); commit intermedi su `claude/blissful-knuth-x1ei65`; un solo commit su `main` in fast-forward |
| v1.22.0 | `ANALISI_FONTI_v1.22.0.md` (PY-01…PY-82, QP1–QP24); controller d'interfaccia della Plus a `-Os` (−130 KB); MicroPython EXTRA_FEATURES con `random`, complessi, import dei file; `python_port.cpp` (Restart, console, cornici, tela), `python_files.cpp` (`py::SdFiles`), `src/python_modules` (turtle, matplotl), `pcevex.c`; `python_app.cpp` riscritto; `libraries/py` (2 librerie); test `python_test`, `python_flow_test`, `python_modules_test` (nuove), `libraries_test`, `code_store_test`; fuzzer `fuzz_python` (import dalla SD), `fuzz_codestore`; screenshot 245–255 (146, 147, 172 rigenerati); errori F1–F17 |
| Git (v1.21.0) | partenza da `main` = `807e4dc` (v1.20.0); commit intermedi su `claude/blissful-knuth-x1ei65`; un solo commit su `main` in fast-forward |
| v1.21.0 | `ANALISI_FONTI_v1.21.0.md` (LJ, libreria `java.*`, QJ1–QJ30); front-end Java (`program_parse_java.cpp`, `program_compile_java.cpp`), librerie `program_lib_java.cpp`, `program_lib_java_util.cpp`, `program_regex.cpp`, `program_fdlibm.cpp`; capitolo 8 in `program_app.cpp` e `code_store.cpp` (28 modelli); `libraries/java` (3 librerie); test `program_java_ref_test` (nuova), corpus Java (33 programmi = javac/java 21), `program_flow_test`, `code_store_test`; fuzzer `fuzz_java`; simulatore `sd off\|on\|ro`; screenshot 224–244 (6 rigenerati); errori F1–F24 |
| Git (v1.20.0) | partenza da `main` = `bcd28af` (v1.19.0); commit intermedi su `claude/blissful-knuth-x1ei65`; un solo commit su `main` in fast-forward |
| v1.20.0 | `ANALISI_FONTI_v1.20.0.md` (tabelle PM/PW/RN/ED/DB/SD/MG/FX, LK/LC/LP/LS, progetto del nucleo e delle librerie, Q1–Q30); nucleo dell'interprete nuovo; `code_store`, `lib_manager`, `lib_fetch` (HTTPS solo Plus), `program_app.cpp`; `libraries/` con 9 librerie; test `program_lang_test`, `program_corpus_test` (51 programmi = gcc/g++/Mono), `code_store_test`, `lib_manager_test`, `libraries_test` (anche gli esempi), `program_flow_test`, `https_lib_test`; fuzzer `fuzz_c`, `fuzz_cpp`, `fuzz_cs`, `fuzz_libjson`, `fuzz_http`, `fuzz_codestore`; screenshot 203–223; errori F1–F21 |
| Git (v1.19.0) | partenza da `main` = `a7c861b` (v1.18.0); commit intermedi su `ccr-6804dfc4-cwp8zw`; un solo commit su `main` in fast-forward |
| v1.19.0 | `ANALISI_FONTI_v1.19.0.md` (tabella del cap. 14, Q1–Q18, tolleranze); nucleo puro `src/geometry*.cpp` (grafo, ricalcolo incrementale, intersezioni, costruzioni, trasformazioni, misure, `SolveTask`, `AnimationTask`, `.pcgeo` v2 e migrazione v1 con la fixture `tests/fixtures/geometry_v1_17_0.inc`); controller `geometry_app.cpp`/`geometry_view.cpp`; test `geometry_test` (una voce un caso, proprietà G01–G14), `geometry_flow_test` (tasti veri); `fuzz_geometry` (formato e sequenze di comandi; un errore trovato e corretto); screenshot 175–202 (144 e 172 rigenerati) |
| Git (v1.18.0) | partenza da `main` = `aa2923c` (v1.17.0); commit intermedi su `claude/eager-wozniak-bg3tqx`; un solo commit su `main` in fast-forward |
| v1.18.0 | `ANALISI_FONTI_v1.18.0.md` (tabella del cap. 6, Q1–Q16); nucleo `stat_engine` e `dist_core` contro scipy/numpy/statsmodels (`tools/stat_reference.py`, `tests/fixtures/stat_reference.inc`); controller `statistics_plus_app.cpp`, `stat_plot.cpp`; Distribution (`distribution.cpp`, `distribution_app.cpp`); VARS › STAT e x̂/ŷ in Run-Matrix; test `statistics_test` esteso, `statistics_flow_test` (una voce un caso), casi di Distribution in `apps_init_test`, `base_modes_test`, `base_flow_test`; `fuzz_stats` (tre errori trovati e corretti); screenshot 148–174 |
| Git (v1.17.0) | partenza da `main` = `eb2338a` (v1.16.0); commit intermedi su `claude/eager-lamport-9fht7w`; un solo commit su `main` in fast-forward; tag e release dal workflow |
| v1.17.0 fase 0 | `ANALISI_FONTI_v1.17.0.md`; risposte: Distribution nella v1.18.0, Program C/C++/C#, MicroPython vero, record v12 solo Plus |
| v1.17.0 fase 1 | `tests/apps_init_test.cpp` (casi C1–C7, controlli K1–K6, due profili, `mem_new` per le perdite); errore trovato e corretto: Conversion non segnava Ans da salvare |
| v1.17.0 fase 2 | `AppStatus::Base`, segno nel launcher; record v12 (`src/workspace.cpp`, `src/workspace_sections.cpp`); nuclei `src/{spreadsheet,dyna,recursion,conic,financial,program_mode,link_protocol,geometry,picture_plot,python_port}.cpp` e controller `src/apps/*_app.cpp`; `mode_codec.hpp`; `TypedFileMenu`; MicroPython in `third_party/micropython`; `tools/picocalc_link.py`; test `base_modes_test`, `base_flow_test`, `workspace_v117_test`, `link_tool_test`; fuzzer `fuzz_sheet`, `fuzz_link`, `fuzz_modes`, `fuzz_python`; screenshot 128–147 |
| v1.16.0 | eActivity: `include/eactivity.hpp`, `src/eactivity.cpp`, `src/apps/eactivity_app.cpp`; parti del workspace e sezione `0x0102`; sessione da striscia; `eactivity_test` (E01–E56), `fuzz_eactivity`, screenshot 108–127; `-Os` sul Pico 2 W; congelamento in `architecture_test` |
| v1.15.0 | F1–F9; test `workspace_v115_test`, `typed_files_test`, `mode_shell_test`, `text_editor_test`, `step_task_test`, `graph2d_test`, `binding_test`, `program_core_test`; fuzzing `fuzz_typedfile`, `fuzz_texteditor`, `fuzz_program`; screenshot 105–107 |

## 4. Collaudo fisico

Resta prioritario appena la PicoCalc è disponibile: HW-01…HW-440 (log USB
dall'accensione, righe `[psram]`, `[flash]`, `[mem]`, `[DIAG]`, `[fault]`,
foto). Per la v1.17.0 in particolare: la coroutine di Python sul Cortex-M33
(cambio di contesto, MSPLIM, KeyboardInterrupt, RecursionError senza
`[fault]`), Link sulla USB CDC con `tools/picocalc_link.py`, l'aggiornamento
del record v11 → v12 e il ritorno alla v1.16.0. Ogni KO va riprodotto con un
test e corretto; solo le voci provate passano a TESTED ON HARDWARE (data,
modulo, revisione della scheda).

## 5. Problemi noti / da verificare

- v1.32.0: tempi del grafico e della tabella di Distribution sul Cortex-M33
  (HW-588, HW-591), lettura dei colori chiari sul pannello (HW-593), voci V1–V11
  da confermare con una fx-CG50 (HW-600…HW-606). I difetti N1–N7 del nucleo
  (χ² con molti gradi di libertà, code minuscole, PoissonCD con Upper infinito, A2)
  sono **corretti sulle due schede**.
- v1.32.0, codice delle versioni precedenti: `fuzz_eactivity` ha un caso lento (250
  tasti in una striscia RUN, 34 s con i sanitizer; stack in `RunMatrixApp::draw`,
  che a ogni tasto ricostruisce le espressioni della cronologia). Finisce sempre; da
  misurare senza sanitizer e, se serve, da rendere più leggero nella v1.33.0.
- v1.22.1: tempi del ridisegno del Dual Screen (due riquadri), di GtoT con
  999 righe, della conversione ALL con 771 unità e del disegno di casioplot
  con il controller di Python a `-Os` sul Cortex-M33 (HW-363, HW-370);
  leggibilità dei glifi nuovi (ħ ₕ ₖ ₘ ₙ ₚ ⊕ ☉ ø ‰ ⇄) sul pannello (HW-362);
  aggiornamento dalla v1.22.0 e ritorno con le sezioni `0x0104`, `0x0106`,
  `0x0113` (HW-354, HW-371; provato sul PC con il codice vero della v1.22.0);
  le immagini `.pcpict` v2 e le cartelle di `PICOCALC/PICT` non si aprono con
  la v1.22.0; margine della Plus di 16 277 B;
- v1.22.0: tempi di MicroPython, dell'`import` di turtle e matplotl e della
  riduzione della tela sul Cortex-M33 (HW-344…HW-349), aggiornamento della
  sezione `0x0114` v1 → v2 e ritorno alla v1.21.0 (HW-334, HW-353), librerie
  Python via Wi-Fi (HW-348); limiti di MicroPython rispetto a CPython
  (DP8–DP14);
- v1.21.0: reali esatti con il printf della newlib sul dispositivo (HW-316),
  tempi di Java sul Cortex-M33 (HW-321), SD con l'interruttore di protezione
  (HW-326), ritorno alla v1.20.0 che isola la sezione `0x010A` v3 (HW-333);
  margine della flash della Plus quasi esaurito (§2);
- v1.20.0: installazione delle librerie con il Wi-Fi reale e le interruzioni,
  SD tolta durante il salvataggio di un file grande, tempi dell'interprete e
  dell'editor con un file di 3 MB (HW-301…HW-306);
- v1.19.0: tempi del risolutore dei blocchi e del ridisegno con 1 000 oggetti
  sul Cortex-M33 (HW-284, HW-293); fluidità delle animazioni, che vanno a un
  fotogramma per ciclo del firmware senza cadenza a tempo (HW-291); leggibilità
  dei tratti Thin/Dot e delle aree Lighter sul pannello (HW-287); il ritorno
  alla v1.18.0 isola la sezione `0x0110` v2 (salvare prima la costruzione in un
  file, `docs/STORAGE.md`).

- v1.18.0: tempi di SinReg/LogisticReg e dell'ANOVA con 999 dati sul Cortex-M33
  (sul PC pochi decimi di secondo; HW-259, HW-263); colori dei marcatori e
  delle aree sul pannello reale; Sin e Logistic con un metodo iterativo proprio
  (su dati mal condizionati la calcolatrice può dare un altro minimo locale);
  la striscia «Stat Graph» di eActivity porta le liste e non gli StatGraph.

- v1.17.0: la pila della coroutine di Python (24 KB, margine 4 KB) e il cambio
  di contesto Cortex-M33 sono provati solo sul PC (ucontext con ASan);
  Link solo con `tests/link_peer` sul PC (nessuna USB CDC reale);
  un firmware ≤ v1.16.0 non legge il record v12 della Plus.
- Problemi aperti della revisione v1.13.1 (A1–A6 di `docs/reports/ERRORI_v1.13.1.md`):
  record illeggibile dopo il ritorno a un firmware precedente, (A2, HypergeoPD con
  argomenti grandi, è risolto nella v1.32.0), risultati sotto 1E−99 in Run-Matrix
  da verificare su una fx-CG50, screenshot storici 01–05 e 09–11 non
  rigenerabili, nessun collaudo su hardware, SOLVER di EQUATION con SolveN/FMin/FMax
  nell'equazione (Time Out solo dopo un calcolo lungo).
- Nessuna verifica su PicoCalc: display, tastiera, flash, PSRAM (timing:
  valori SparkFun per l'APS6404L), microSD (SPI0 a 12,5 MHz, card detect GP22),
  Wi-Fi, TLS; tempi di GRAPH, TABLE e 3D sul Cortex-M33 (li misura SYSTEM →
  DIAG).
- Le scritture flash mascherano gli IRQ per un settore (≈ 45 ms tipici) o per
  1 KB di programmazione.
- microSD: accesso a settore singolo (niente CMD18/CMD25); il firmware non
  formatta schede; `f_getfree` su FAT32 con FSInfo non valido può essere lento.
- Sul Pico 2 W il record del workspace (59,75 KB) può ancora essere superato da
  molte conversazioni AI lunghe: l'autosalvataggio lo segnala ("Memoria flash
  piena"); sulla Plus il record è di 512 KB.
- Senza RTC, mbedTLS non verifica le date dei certificati e FatFs usa la data
  fissa 1/1/2026 (LittleFS non registra date).
- Ritardo di 16 ms della tastiera I2C ripreso dal driver ufficiale, da ottimizzare.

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
# Simulatore (profilo Plus, pool PSRAM simulato): Run-Matrix, MAT/VCT e novità 1.10.0 e 1.11.0, EQUATION 1.12.0, GRAPH/TABLE, 3D
# (il simulatore scrive PNG non compressi: comprimerli senza perdita prima di copiarli in docs/screenshots)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/run_matrix.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/run_matrix_v110.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/run_matrix_v111.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/run_matrix_v112.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/equation.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/graph.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/graph3d.txt
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/graph3d_v114.txt   # 3D Graph v1.14.0 (88-104)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/foundations_v115.txt # MEMORY › FILES (105-107)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/eactivity.txt        # eActivity v1.16.0 (108-127)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/base_v117.txt        # modalità Base v1.17.0 (128-147)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/statistics_v118.txt  # Statistics e Distribution v1.18.0 (148-174)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/geometry_v119.txt    # Geometry v1.19.0 (175-202)
build/host-pico_plus_2w/picocalc_sim /tmp/shots tests/sim/program_v120.txt     # Program v1.20.0 (203-223; sdcopy del repository delle librerie)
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
# Fuzzing leggero (v1.13.1): clang con libFuzzer (Ubuntu: apt-get install libclang-rt-18-dev), ASan + UBSan
CC=clang CXX=clang++ cmake -S tools/fuzz -B build/fuzz -G Ninja -DFXAI_TEST_BOARD=PICO_PLUS_2W
cmake --build build/fuzz
tools/fuzz/run_fuzz.sh build/fuzz 300       # secondi per harness (18 harness dalla v1.19.0); crash in build/fuzz/artifacts
FUZZ_ONLY="fuzz_workspace fuzz_program" tools/fuzz/run_fuzz.sh build/fuzz 300   # solo gli harness nuovi o toccati
```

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
