# Test

Come si prova il firmware senza la PicoCalc, che cosa controlla ogni suite e i comandi. I numeri
dell'ultima verifica completa sono in [BUILD_STATUS.md](BUILD_STATUS.md); la storia delle prove versione per
versione e i dettagli di ogni suite in [archive/TESTING_v1.35.0.md](archive/TESTING_v1.35.0.md).

## Che cosa si prova e dove

Quattro livelli diversi, da non confondere:

| Livello | Che cosa dice | Che cosa **non** dice |
|---|---|---|
| **Test sul PC** | lo stesso sorgente del firmware, compilato per il PC con i profili delle due schede, dà i risultati attesi | tempi, pila, periferiche vere |
| **Simulatore** | le schermate sono quelle attese, pixel per pixel, con i tasti veri | colori e leggibilità sul pannello |
| **Build del firmware** | si compila senza avvisi, entra nella flash e nella RAM; la pila si misura sul codice ARM | che funzioni |
| **Prova sulla PicoCalc** | tutto il resto | — |

**Nessuna funzione è mai stata provata sulla PicoCalc.** Si comincia da
[COLLAUDO_ESSENZIALE.md](COLLAUDO_ESSENZIALE.md). Una voce passa a *TESTED ON HARDWARE* in
[FEATURE_MATRIX.md](FEATURE_MATRIX.md) solo con data, modulo, revisione della scheda e risultato.

| Prova | Strumento |
|---|---|
| Logica, modalità dai tasti, file, record | CTest, 136 prove per la Plus e 58 per il Raspberry Pi Pico 2 W |
| Riferimenti esterni | SymPy, mpmath, SciPy, statsmodels, gcc, g++, .NET e Mono, javac 21, CPython, più riferimenti scritti a parte in Python |
| Memoria e comportamenti indefiniti | ASan e UBSan bloccanti (`--sanitize`) |
| Codice che dipende dal compilatore | `clang-tidy` (`bugprone-use-after-move`) e tutte le prove compilate anche con clang (v1.36.0) |
| Corse tra i due core | ThreadSanitizer sull'allocatore (`--tsan`) |
| Dati malevoli | libFuzzer con ASan e UBSan, 38 programmi in `tools/fuzz` |
| Memoria esaurita | `oom_test`, `oom_keys_test`: si fa fallire ogni allocazione, una per volta |
| Pila | `-fstack-usage` a ogni build; `tools/recursion_check.py` (nessuna ricorsione senza limite); `tools/cas_probe/stack_probe.sh` (pila del CAS su ARM) |
| microSD | scheda SD simulata a livello di protocollo; immagini vere con `fsck` e mtools |
| Flash e PSRAM | modelli con cancellazioni, interruzioni e guasti |
| Una modalità spenta per volta | `tests/test_modes_off.sh` |
| Relay | `unittest` con gli SDK ufficiali e API simulate, TLS vero in locale |
| Integrazione continua | `.github/workflows/release.yml` a ogni push |

## Comandi

```bash
tests/run_host_tests.sh                     # le due schede: build/host-pico_plus_2w, build/host-pico2w
tests/run_host_tests.sh --sanitize --tsan   # con ASan e UBSan, e ThreadSanitizer
tests/run_host_tests.sh --board PICO2W      # una sola scheda
ctest --test-dir build/host-pico_plus_2w --output-on-failure -R graph3d   # una sola suite
tests/test_modes_off.sh                     # build con una modalità spenta per volta
```

```bash
# Riferimenti: i file dei valori attesi sono quelli che gli script rigenerano
pip install scipy numpy statsmodels pandas mpmath sympy==1.13.3
python3 tools/stat_reference.py --check
python3 tools/dist_reference.py --check
python3 tools/cas_reference.py --check
```

```bash
# Fuzzing: secondi per programma; i casi che falliscono restano in build/fuzz/artifacts
CC=clang CXX=clang++ cmake -S tools/fuzz -B build/fuzz -G Ninja -DFXAI_TEST_BOARD=PICO_PLUS_2W
cmake --build build/fuzz
tools/fuzz/run_fuzz.sh build/fuzz 300
```

```bash
# Dopo una build del firmware: ricorsioni senza limite, pila del CAS su ARM (qemu)
python3 tools/recursion_check.py build/pico_plus_2w
tools/cas_probe/stack_probe.sh
```

```bash
# Relay
cd relay && python3 -m venv .venv && .venv/bin/pip install -r requirements.txt && .venv/bin/python -m unittest discover -s tests -v
```

I test usano macro proprie (`tests/test_util.hpp`: `CHECK`, `CHECK_NEAR`, `CHECK_THROWS_AS`…) che restano attive
con `NDEBUG` e riportano ogni errore, non solo il primo.

## Suite

Le colonne danno i controlli eseguiti; ✓ è una prova senza conteggio, — vuol dire che su quella scheda non
c'è (la modalità non esiste sul Raspberry Pi Pico 2 W).

| Suite | Plus | Pico 2 W | Che cosa controlla |
|---|---|---|---|
| **Programma intero e architettura** | | | |
| `ai_test` | 138 | 138 | JSON, richiesta HTTP, parser della risposta (chunked, errori), app AI Chat con trasporto simulato |
| `app_test` | 62 | 62 | AppManager, tasti globali, errori, barra di stato, TileDiff, rendering delle schermate |
| `apps_flow_test` | 94 | 62 | percorsi completi: Statistics → Graph, Graph ↔ Table, Equation (schermate della v1.12.0), System, Memory |
| `apps_init_test` | 3 242 | 1 604 | ogni modalità aperta del registro (Available e Base) nei casi C1 avvio a freddo, C2 dopo SYSTEM › RESET |
| `architecture_test` | 5 570 | 3 124 | registro, sorgenti e firmware d'accordo; ogni modalità usa solo i dati dichiarati; modalità del Pico 2 W ferme |
| `base_flow_test` | 122 | — | le dieci modalità dai tasti della PicoCalc con il firmware completo (`app_rig`): sequenze tipiche |
| `base_modes_test` | 644 | — | nuclei delle dieci modalità Base: riferimenti e formule del foglio, ricalcolo (Kahn, Circular ERROR, AC) |
| `board_profile_test` | 79 | 75 | profilo della scheda e mappa della flash (partizioni, ultimo settore E10, posizione della v1.8.0) |
| `cheatsheet_smoke` | 695 | 365 | contenuti e navigazione di Symbols |
| `fixes_v1131_test` | 142 | 142 | un gruppo per ogni errore di ERRORI_v1.13.1.md, che fallisce con i sorgenti della v1.13.0 |
| `fixes_v1360_test` | 209 | 178 | un gruppo per errore di REVISIONE_v1.36.0: ognuno fallisce con i sorgenti della v1.35.0 |
| `mode_shell_test` | 53 | 53 | pila di schermate, barra F1–F6 (sottomenu, EXIT, pagine ▷, SHIFT), lista, conferma (anche con errore nell'azione) |
| `oom_keys_test` | 32 | 17 | la memoria finisce a ogni allocazione di un tasto: nessun blocco e nessun dato a metà |
| `oom_test` | 27 | 27 | "Memory ERROR" con `operator new` instradato nei pool e SRAM limitata (condizioni del Pico 2 W): Run-Matrix |
| `parity_v1360_test` | 231 | — | voci trovate rileggendo la guida 3.60, con l'identificativo di PARITA_v1.36.0 |
| `step_task_test` | 19 | 19 | budget di unità, budget di tempo con orologio simulato (anche il giro a 32 bit), budget combinati |
| **Calcolo ed editor** | | | |
| `binding_test` | 32 | — | nomi legati e resolver padre, celle A1…Z999 con `$`, intervalli come liste (Sum, Mean), cella vuota, A0 = A×0 |
| `calc_v111_test` | 133 | 133 | simboli ingegneristici (valori, priorità, errori, forma esatta decimale, riscrittura), display Eng con i simboli |
| `calc_v112_test` | 207 | 207 | CALC con i valori del manuale |
| `conversion_v114_test` | 5 636 | — | tabella unica delle unità (77 categorie, 771 unità, simboli unici, fattori esatti, prefissi SI e IEC) |
| `editor_test` | 180 | 180 | modelli 2D (anche frazione mista, periodo, radice con indice), navigazione, undo/redo, copia/incolla, layout e cursore |
| `editor_v110_test` | 164 | 164 | modelli MAT/VCT (inserimento, navigazione a griglia, importazione, disegno), Math/Line |
| `editor_v112_test` | 520 | 488 | corpus di 68 testi canonici (testo → albero → testo e stesso disegno, Math e Line) |
| `equation_v112_test` | 244 | 244 | EQUATION, un gruppo per punto della richiesta: coefficienti |
| `exact_test` | 152 | 152 | razionali (overflow, confronto esatto), radicali, π, letterali decimali e periodici, sviluppo periodico |
| `expression_test` | 155 | 155 | priorità Casio, funzioni, complessi, formati e arrotondamento come la calcolatrice, limiti di lunghezza/annidamento |
| `lists_csv_test` | 960 | 969 | List 1–26 nei calcoli (anche `List12`, `→List 20[1]`), sottonomi (limiti, caratteri, record) |
| `math_engine_test` | 110 | 111 | matrici, vettori, basi, sessagesimale, frazioni, calcolo numerico; capacità della cronologia di sessione per scheda |
| `matrix_test` | 1 165 | 1 162 | parsing di matrici, vettori, liste, riferimenti e indici; posizioni dei token e dei nodi; matrici |
| `physical_constants_test` | 9 688 | — | 73 costanti contro le righe NIST CODATA 2022 (incertezze), esatte del SI 2019 e derivate esatte, IAU |
| `run_matrix_test` | 182 | 182 | esempi frazione ⇔ decimale, frazioni miste, periodo, input decimale, irrazionali mai convertiti |
| `run_matrix_v111_test` | 106 | 106 | INS (sovrascrittura in Line, anche di `⌟`; nessuna in Math), SHIFT+INS |
| `run_matrix_v112_test` | 152 | 152 | `:` e `◢` (posizione degli errori, ricalcolo), stringhe e Str, function memory (X, argomento, ricorsione), r e θ |
| `solvers_test` | 60 | 60 | polinomi (Aberth), disequazioni, solver numerico |
| `text_editor_test` | 72 | 72 | editing, UTF-8, righe incollate, `\r\n`, colonna voluta, PageUp/Down, ricerca circolare, salto alla riga |
| `vpam_ast_smoke` | 13 | 13 | albero condiviso editor/parser |
| **Statistica e distribuzioni** | | | |
| `dist_math_test` | 2 798 | 2 798 | motore delle distribuzioni contro 77 riferimenti di mpmath (errore relativo 1E−11, code fino a 1E−300, df fino a 1E15) |
| `distribution_flow_test` | 435 | — | un caso per voce «I» con i tasti della PicoCalc sul firmware completo, gli stessi tasti degli esempi della guida |
| `distribution_test` | 4 877 | — | nucleo di Distribution: un caso per voce «N» della tabella DS, esempi X1–X13 della guida, domini, limiti di 18-11 |
| `statistics_flow_test` | 186 | — | un caso per voce della tabella di parità del capitolo 6 |
| `statistics_test` | 963 | 63 | regressioni, test, intervalli e grafici contro scipy, numpy e statsmodels |
| **Grafici** | | | |
| `animation_smoke` | 6 | 6 | primitiva di animazione |
| `conic_flow_test` | 204 | — | Conic Graphs dai tasti |
| `conic_math_test` | 178 | — | modulo comune `fx::conicmath`: forma generale e canonica (anche ruotata e degenere), elementi |
| `conic_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `conic_test` |
| `conic_test` | 52 572 | — | nucleo di Conic Graphs: 30 modelli, G-Solve contro un riferimento in Python |
| `dyna_flow_test` | 117 | — | Dyna Graph dai tasti |
| `dyna_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `dyna_test` |
| `dyna_test` | 366 | — | nucleo di Dyna Graph |
| `font_smoke` | 2 567 | 2 567 | copertura dei glifi usati, UTF-8, misure; v1.22.1: ø ħ ‰ ⇄ ₕ ₖ ₘ ₙ ₚ ⊕ ☉ presenti sulla Plus e assenti sul Pico 2 W |
| `graph2d_test` | 26 | — | disposizioni Full/G+G/GtoT/T+G, sorgenti (funzione, buchi, parametrica, punti), campionamento a passi, asintoti |
| `graph3d_test` | 88 | 88 | motore 3D |
| `graph3d_v114_test` | 537 | 541 | un gruppo per voce della tabella di parità del 3D Graph: V-Window |
| `graph_app_test` | 303 | 303 | GRAPH dalla tastiera: lista e editor, tipi e CONVERT, disegno incrementale e TRACE, ZOOM, V-Window e memorie, Setup |
| `graph_cmd_v112_test` | 54 | 56 | le otto disequazioni, G∫dx, prefissi di stile (anche da soli), StoPict/RclPict/BG-Pict/RclCapt, G-SelOn/Off, DrawGraph |
| `graph_engine_test` | 351 | 351 | viewport e clipping, testi delle funzioni (intervallo, sovrapposizione), compilazione della lista |
| `graph_file_test` | 345 | 345 | `.pcgraph` (round trip, CRC, versioni, ogni campo non valido), `PCGMEM`, `.pcpict` e BMP |
| `graph_solve_test` | 57 | 57 | Brent, radici (anche di tangenza), poli scartati, estremi, intersezioni, Y/X-CAL |
| `graph_v118_test` | 514 | — | un gruppo per voce chiusa della parità di Graph (GRAPH_PARITY.md): Dual Screen G+G |
| `graph_verify_test` | 182 | 182 | precisione al pixel di punti e segmenti (18 casi Y=, X=, r=, Param), discontinuità e domini, G-Solve |
| `graphics_memory_test` | 23 | 23 | poligoni pieni oltre i 32 vertici, copie di layer e invalidate, regioni sporche per scheda, budget PICT |
| `graphics_smoke` | 57 | 57 | primitive, clipping, blending, conversione RGB666 |
| `pict_tool_py` | ✓ | — | conversione delle fotografie |
| `picture_plot_flow_test` | 1 578 | — | Picture Plot dai tasti con il firmware completo (`app_rig`), un caso per voce: lista dei file |
| `picture_plot_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `picture_plot_test` |
| `picture_plot_test` | 910 | — | nucleo puro `fx::pplot`: tempo T (X1, X2, limiti), salti 1–9, pixel ↔ coordinate (come `graph::Viewport`) |
| `recursion_flow_test` | 106 | — | Recursion dai tasti con il firmware completo (`app_rig`): lista, TYPE e menu n.an·· (E3, E5), SEL+S e DELETE |
| `recursion_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `recursion_test` |
| `recursion_test` | 143 | — | nucleo di Recursion: formule dei tre tipi e termini ammessi, nomi `rec_` dopo una cifra (E4), SET (Range ERROR, a0/a1) |
| `table_test` | 172 | 171 | TABLE: righe (intervalli positivi, negativi, misti, limiti), celle di 6 caratteri, valori contro formule chiuse |
| `table_v118_test` | 42 | — | T+G, STYLE e FORMAT (E6), ANGLE, AC dopo GPH-CON, TRACE sulle righe (E4), PAN, LISTMEM a 999 |
| **Geometry** | | | |
| `geometry_analytic_test` | 396 | — | nucleo puro `fx::geo::ana` e Geometry analitica: punti notevoli, piede, rapporto k, Eulero, nove punti |
| `geometry_conic_flow_test` | 50 | — | Draw › Conic e Construct › Conic dai tasti, casella con F2/F3/F4/F6, Undo/Redo (E3) |
| `geometry_conic_measure_test` | 96 | — | misure delle coniche e dei luoghi (`MType` 41–50, equazioni, centro, area), punto/retta/circonferenza e conica |
| `geometry_conic_test` | 99 | — | coniche e luoghi nel grafo: legami, ricalcolo incrementale = completo, indefinito e ritorno, file, Undo, Delete |
| `geometry_flow_test` | 214 | — | un caso per voce con i tasti della PicoCalc sul firmware completo: menu e schede, puntatore |
| `geometry_test` | 264 | — | nucleo puro di Geometry: un caso per voce della tabella del capitolo 14 |
| `geometry_v125_flow_test` | 78 | — | Draw › Analytic, Construct › Triangle e Analytic, fasci, casella e Formule dai tasti sul firmware simulato |
| **Foglio, Financial, eActivity** | | | |
| `eactivity_test` | 316 | 302 | una prova per ogni voce E01–E56 della tabella di parità: nucleo |
| `financial_flow_test` | 254 | — | Financial dai tasti, una voce del capitolo 7 per caso |
| `financial_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `financial_test` |
| `financial_test` | 358 | — | nucleo di Financial contro un riferimento in Python |
| `spreadsheet_flow_test` | 1 865 | — | Spreadsheet dai tasti con il firmware completo (`app_rig`), un caso per voce: immissione, GRAB, CLIP, JUMP, menu, file |
| `spreadsheet_reference_py` | ✓ | — | il riferimento rigenera i valori attesi di `spreadsheet_test` |
| `spreadsheet_test` | 10 944 | — | nucleo puro `fx::sheet`: costanti, testi, formule ed errori, riferimenti attaccati, comandi Cell… |
| **CAS** | | | |
| `cas_b_test` | 338 | — | CA-12, 51, 52, 55, 56, 57; CATALOG: ogni comando ha una voce e ogni esempio dà il risultato scritto |
| `cas_c_test` | 90 | — | CA-67, 69, 70: nomi sconosciuti (messaggio e posizione), sistemi di disequazioni |
| `cas_flow_b_test` | 798 | — | MULTI, SERIES, foglio della v1.34.0 (`tests/fixtures/cas_v1_34_0.inc`); dai tasti: studio e grafico, passaggi |
| `cas_flow_test` | 246 | — | un caso per voce CA-44…CA-50 con i tasti veri: AC, memoria finita, ricalcolo, scorrimento, record, `.pccas`, MEMORY |
| `cas_linear_test` | 151 | — | CA-79…CA-82: M·v=λv, M·P=P·D, ranghi, sistemi con parametro, vettori |
| `cas_multi_test` | 142 | — | CA-83…CA-88: differenze per le derivate, valori vicini per massimi, minimi e selle, valori lungo il vincolo |
| `cas_ode_test` | 100 | — | CA-74, 77, 78: la soluzione, anche implicita, derivata e messa nell'equazione; condizioni iniziali; passaggi |
| `cas_port_test` | 2 397 | — | porta di Giac: 49 comandi, 352 interruzioni con AC, 1 468 arresti a un'allocazione qualsiasi (`stress N` ne fa di più) |
| `cas_reference_py` | ✓ | — | il file degli esercizi è quello che lo script rigenera (serve SymPy 1.13.3, altrimenti saltato) |
| `cas_reference_test` | 857 | — | esercizi di `tools/cas_reference.py` controllati per valore con SymPy e mpmath |
| `cas_series_test` | 86 | — | CA-89…CA-91: somme parziali, termini fuori dal raggio, coefficienti di Fourier con Simpson |
| `cas_steps_test` | 384 | — | CA-73, 75, 76 con `cas_steps_judge2.hpp`; CA-53: 271 esercizi |
| `cas_study_test` | 121 | — | CA-54, v1.35.0 CA-68, 71, 72: 59 studi con le voci attese; ogni studio passa anche `cas_study_audit.hpp` |
| `cas_test` | 377 | — | un caso per voce CA-01…CA-45 e X1…X30: testo esatto del risultato e delle note, gradi e gradianti, errori |
| `cas_transform_test` | 102 | — | CA-92…CA-94: integrali della definizione, Runge-Kutta per le equazioni con i salti |
| **Program, Python e librerie** | | | |
| `code_store_test` | 438 | — | archivio `PICOCALC/CODE`: cartelle, nomi, NEW dai modelli, RENAME/COPY/MOVE/DEL/DEL-ALL, SEARCH |
| `https_lib_test` | ✓ | — | server HTTPS di prova e client del firmware: impronta, taglio, indirizzi |
| `lib_manager_test` | 903 | — | manifest e indice (campi, limiti, percorsi), semver e intervalli (anche `^0.x`), piani con dipendenze, conflitti |
| `libraries_index_test` | ✓ | — | indice di `libraries/` aggiornato |
| `libraries_test` | 76 | — | librerie ed esempi di `docs/examples/program` con le uscite attese |
| `program_core_test` | 47 | — | C |
| `program_corpus_test` | 89 | — | programmi C, C++, C# e Java con la stessa uscita di gcc, g++, .NET o Mono e javac |
| `program_flow_test` | 339 | — | Program dai tasti della PicoCalc: migrazione, gestore dei file, editor |
| `program_java_ref_test` | 13 | — | tabelle del JDK 21 in `tests/program_java_ref` (da `tools/java_ref_tables.py`): `Double.toString`/ |
| `program_lang_test` | 279 | — | un caso per costrutto delle tabelle LK/LC/LP/LS (C, C++, C#) con le uscite di gcc, g++ e .NET, libreria `fx` (FX) |
| `python_flow_test` | 94 | — | Python dai tasti della PicoCalc, una voce del capitolo 17 per caso: migrazione di `PICOCALC/PY`, elenco, nomi, NEW |
| `python_modules_test` | ✓ | — | i moduli Python nella flash sono quelli dei sorgenti |
| `python_test` | 64 | — | nucleo di Python con un fornitore di file in memoria: console di 200 righe e 509 colonne |
| **Memoria, file, sistema** | | | |
| `internal_fs_test` | 194 | 197 | LittleFS su flash NOR simulata: contratto `files::FileSystem` come FatFs, partizione piena |
| `limits_smoke` | 35 | 35 | limiti persistenti, RAM e strutturali per scheda; profilo scelto dai pool presenti; budget per i dati pesanti |
| `link_flow_test` | 314 | — | Link ed Examination dai tasti: due PicoCalc e un disco USB simulati |
| `link_tool_test` | ✓ | — | `tools/picocalc_link.py` contro lo stesso protocollo del firmware |
| `link_v2_test` | 1 071 | — | Link v2 su porte in memoria: voci, file, ripresa, interruzioni, percorsi, schermo; blocchi del disco, `@MainMem` |
| `mem_new_smoke` | 13 | 13 | instradamento di `operator new` (soglia 512 byte, politiche, allineamenti) |
| `mem_pools_smoke` | 333 387 | 333 416 | TLSF (base, allineamento, stress, esaurimento e frammentazione), `PlacementScope` |
| `memory_flow_test` | 247 | — | Memory dai tasti, una voce del capitolo 11 per caso |
| `memory_manager_test` | 3 959 | — | nucleo di Memory, un caso per voce: ogni voce scritta, riletta e cancellata senza toccare le altre, `.pcmem` |
| `old_flash_test` | 77 | — | controllo in sola lettura della flash delle versioni ≤ v1.22.1: flash **reale** della v1.22 |
| `psram_selftest_smoke` | 10 | 10 | self-test della PSRAM con modelli di guasto (bus dati, pattern, percorso con cache) |
| `sd_fatfs_test` | 302 | 302 | protocollo SD su schede simulate SDHC/SDv2/SDv1, FatFs, nomi lunghi, salvataggio atomico, estrazione e reinserimento |
| `sd_interop_test` | ✓ | ✓ | FAT16/FAT32/exFAT scritti dal codice del firmware, verificati con fsck.fat/fsck.exfat/mtools e viceversa |
| `storage_split_test` | 129 | — | 0 operazioni sulla SD per autosalvataggio, salvataggio del record, cronologia di Run-Matrix e apertura delle modalità |
| `storage_test` | 1 022 | 1 020 | serializzazione del workspace (formato v5 con lo stato di GRAPH, TABLE e 3D Graph; lettura dei formati precedenti) |
| `system_diag_test` | 78 | 12 | SYSTEM → DIAG completa (MEM, PSR, ALC, FLS, LCD, SD, INT, GPH) con la memoria della scheda; Plus con PSRAM fallita |
| `system_flow_test` | 161 | — | System dai tasti, una voce del capitolo 12 per caso |
| `system_manager_test` | 2 066 | — | risparmio energetico, RESET (tabella di 12-5, mai fuori da `PICOCALC`), nome utente, versioni, traduzioni complete |
| `typed_files_test` | 446 | 430 | tabella dei tipi per scheda, regole dei nomi (manuale 10-5) |
| `workspace_v115_test` | 114 | 114 | record v11: le 8 fixture v1.6.0…v1.14.0 lette e riscritte identiche in v11, coda TLV vuota |
| `workspace_v117_test` | 40 | — | record v12: firma, CRC per sezione, migrazione dal record v11 della v1.16.0 (`tests/fixtures/workspace_v1_16_0.inc`) |
| `workspace_v118_test` | 35 | — | sezioni `0x0104`/`0x0106`, parte Dual delle strisce, chiavi del `.pcgraph` |
| `workspace_v1221_test` | 27 | 5 | record **reali** della v1.22.0 (fixture generate dai sorgenti del tag `v1.22.0`) |

## Simulatore

```bash
build/host-pico_plus_2w/picocalc_sim <cartella-output> <script|->
python3 tools/sim_compare.py build/host-pico_plus_2w/picocalc_sim /tmp/shots     # tutti gli script, confronto pixel per pixel
python3 tools/sim_compare.py --compress /tmp/shots/NNN_nome.png docs/screenshots/NNN_nome.png
```

Comandi degli script (`tests/sim/*.txt`): `type <testo>`, `key <NOME>` (EXE, EXIT, MENU, DEL, AC, STO, F1–F10,
SHIFT, OPTN, VARS, SETUP, frecce, HOME, END, PGUP, PGDN), `hold <NOME>`, `ctrl <lettera>`, `wait <ms>`, `run <passi>`
per i calcoli lunghi, `sdcopy <file> <percorso>`, `shot <nome>` (PNG 640×640).

Con il profilo della Plus il simulatore crea la PSRAM da 8 MB. La microSD è in RAM (16 MB) oppure, con
`PICOCALC_SD_IMAGE=<immagine>`, un'immagine FAT o exFAT vera. Le schermate di `docs/screenshots` sono
compresse senza perdita: quelle nuove si comprimono con `--compress`.

```bash
truncate -s 64M sd.img && mkfs.fat -F 32 sd.img
PICOCALC_SD_IMAGE=sd.img build/host-pico_plus_2w/picocalc_sim /tmp/shots -
build/host-pico_plus_2w/sd_image_tool sd.img ls PICOCALC/GRAPH
fsck.fat -n sd.img
```

## Firmware senza hardware

- `picotool info -a build/<scheda>/picocalc_fxai_<scheda>.uf2`: nome, versione, scheda, SDK.
- Dimensione dell'immagine nella partizione, controllata a ogni build: oltre il limite la build fallisce.
- Pila principale 32 KB con MSPLIM; Python 24 KB, CAS e Program 48 KB; la compilazione dei programmi 768 KB
  nella PSRAM. Limiti e misure in [MATH_ENGINE.md](MATH_ENGINE.md#limiti-protezione-dello-stack-da-32-kb-dellrp2350).
