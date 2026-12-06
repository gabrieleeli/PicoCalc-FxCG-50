# Sviluppo della v1.25.0 — geometria analitica completa del piano in Geometry

Solo **Pimoroni Pico Plus 2 W**. L'app Geometry fa la geometria analitica del
piano di una scuola superiore: punti notevoli del triangolo, rette e
circonferenze da un dato numerico o da un'equazione scritta, tangenti, due
circonferenze, fasci, **coniche**, **luoghi**, 32 misure nuove nella casella e
la schermata **Formule** con l'indice. Ogni oggetto nuovo è legato ai
genitori, diventa «indefinito» quando non è calcolabile e vale con Undo/Redo,
Delete a cascata, FORMAT, etichette, Transform, animazioni, tabella e file.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.25.0.md](ANALISI_FONTI_v1.25.0.md) (voci GA-01…GA-84,
decisioni D1–D15, tolleranze, formato v3). Guida:
[GEOMETRY.md](../GEOMETRY.md). Il **Raspberry Pi Pico 2 W resta congelato**:
Geometry non è nella sua immagine, che è identica alla v1.24.0 salvo la
versione (§8). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.25.0.md](../HARDWARE_TEST_v1.25.0.md) (HW-417…HW-440).

## 1. Git

Due sessioni, per istruzione del proprietario: nella prima le fasi 1, 2, 4 e
5 per le parti 1–5, 8 e 9; nella seconda le fasi 3–7 per le parti 6 e 7 e il
rilascio.

| Passo | Commit |
|---|---|
| Base | `main` = `215a08b` (v1.24.0, merge della PR #8); riferimenti «della v1.24.0» costruiti da `215a08b` in un worktree separato |
| Branch di lavoro | prima sessione `ccr-ba5034d0-580kpo`; seconda sessione `claude/happy-cray-ux0q5d` (contiene la prima) |
| Fase 1 | `d8943cc` analisi delle fonti (GA-01…GA-84, anche le voci rimandate) |
| Fase 2 | `043b3fc` nucleo puro `fx::geo::ana` e `geometry_analytic_test` |
| Fase 4 (parti 1–5) | `dbe90b7` costruzioni analitiche legate (`Def` 32–51), Draw › Analytic, Construct › Triangle e Analytic, animazione di k, `.pcgeo` v3 |
| Fase 5 (parti 1–5, 8, 9) | `c123142` misure `MType` 19–40, scheda Formule e indice; `59c812c` CONTINUE.md |
| Fase 3 (parti 6–7) | `3cf3e22` modulo comune delle coniche `fx::conicmath` (Conic Graphs e Geometry), `conic_math_test` |
| Fase 4 (parti 6–7) | `11b0fe5` coniche e luoghi legati (`Def` 52–64, `Kind` Conic e Locus), Draw › Conic, Construct › Conic |
| Fase 5 (parti 6–7) | `c9b77a5` misure delle coniche e dei luoghi (`MType` 41–50), Formule |
| Fase 6 | `2c22a21` cancello: test, sanitizer, fuzzing, schermate 318–339, firmware, tempi; correzioni E1–E4 |
| Fase 7 | `VERSION` 1.25.0, schermata 295 rifatta (versione), documentazione e note di rilascio (il commit che contiene questo rapporto) |

## 2. Che cosa cambia

| Modulo | v1.24.0 | v1.25.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo analitico | — | punti, rette implicite, triangoli, circonferenze, tangenti, fasci, razionali e analizzatore delle equazioni con il motore unico, senza `State` | `include/geometry_analytic.hpp`, `src/geometry_analytic.cpp` |
| Coniche | matematica dentro Conic Graphs | modulo comune `fx::conicmath` (forma generale e canonica, elementi, costruzioni, 5 punti, tangenti, intersezioni, similitudini, riconoscimento delle curve campionate), senza allocazioni; Conic Graphs lo usa con l'uscita invariata | `include/conic_math.hpp`, `src/conic_math.cpp`, `src/conic.cpp` |
| Grafo di Geometry | 32 definizioni | `Def` 32–64 legate (punti notevoli, piede, rapporto k, tangenti, Eulero, nove punti, asse radicale, tangenti comuni, rette e circonferenze da equazione, fasci, coniche, elementi, luoghi); `Kind` Conic e Locus | `src/geometry.cpp`, `src/geometry_build.cpp`, `src/geometry_conic.cpp` |
| Casella | misure fino a `MType` 18 | `MType` 19–50 (§3), PASTE dei testi che si aggiornano, LOCK solo dove ha senso | `src/geometry_measure.cpp` |
| Risolutore dei blocchi | Jacobiana per differenze in avanti | **differenze centrali** (E4) | `SolveTask::step` |
| Formule | — | F6 FORMULA (dati sostituiti, risultato esatto), indice in sette pagine (Key Help › F6 FORMUL) | `src/geometry_formula.cpp`, `src/apps/geometry_view.cpp` |
| Interfaccia | due schede in Draw e Construct | quattro schede (Draw: … Analytic, Conic; Construct: … Triangle, Analytic, Conic) con la finestra dei titoli (E2); riga del puntatore per i punti scelti con EXE | `src/apps/geometry_app.cpp` |
| File | `.pcgeo` e sezione `0x0110` v2 | **v3** solo se serve (si scrive la versione minima); v1 e v2 lette come prima | `src/geometry_file.cpp`, [FILE_FORMATS.md](../FILE_FORMATS.md) |
| Build | — | servizio `CONICMATH` e sorgenti nuovi solo nella voce Geometry della Plus; `geometry_formula.cpp` a `-Os` | `cmake/fxai_sources.cmake` |

## 3. Copertura GA-01…GA-84

| Voci | Che cosa | Test |
|---|---|---|
| GA-01…GA-15 | punti notevoli, piede, rapporto k, Eulero, nove punti, Construct › Triangle e Analytic (simmetrici: Transform, come prima) | `geometry_analytic_test`, `geometry_v125_flow_test` |
| GA-16…GA-22 | Draw › Analytic, analizzatore delle equazioni con il motore unico, errori senza creare nulla | `geometry_analytic_test`, `geometry_v125_flow_test`, `fuzz_geometry` |
| GA-23, GA-24 | tangenti da un punto a una circonferenza e a una conica | `geometry_analytic_test`, `conic_math_test`, `geometry_conic_test`, `geometry_conic_flow_test` |
| GA-25…GA-29 | due circonferenze: posizione, distanza dei centri, asse radicale, intersezioni, tangenti comuni | `geometry_analytic_test`, `geometry_v125_flow_test` |
| GA-30…GA-37 | fasci di rette e di circonferenze, k scritto, bloccato, animato; membro, centro, membro per un punto | `geometry_analytic_test`, `geometry_v125_flow_test` |
| GA-38…GA-68 | misure nuove nella casella (punti e rette, triangolo, circonferenza, punto/retta e conica), PASTE, `@n`, TABLE, LOCK | `geometry_analytic_test`, `geometry_conic_measure_test`, `geometry_conic_flow_test`, `geometry_test` |
| GA-69…GA-71 | Formule con i risultati esatti, indice | `geometry_analytic_test`, `geometry_conic_measure_test`, `geometry_v125_flow_test` |
| GA-72…GA-80 | coniche (Draw, modulo comune, misure, elementi, tangenti e intersezioni, punto legato, Transform), luoghi e riconoscimento | `conic_math_test`, `geometry_conic_test`, `geometry_conic_measure_test`, `geometry_conic_flow_test`, `base_modes_test` (Conic Graphs invariato) |
| GA-81…GA-84 | legami, ricalcolo incrementale uguale al completo, indefinito e ritorno, Undo/Redo, Delete, FORMAT, Transform, animazioni, tabella, `.pcgeo` v3, limiti 1 000 / 250 | `geometry_analytic_test`, `geometry_conic_test`, `fuzz_geometry` |

**84/84** voci fatte. Le voci «esiste» dell'analisi (GA-11, GA-12, GA-28,
GA-42, GA-44, GA-56, GA-58) hanno un test che le verifica con le costruzioni
nuove.

## 4. Decisioni prese durante lo sviluppo

Dopo D1–D15 dell'analisi (§11).

| # | Decisione |
|---|---|
| D16 | La **potenza** di un punto resta della sola circonferenza; per una conica la casella dà Incidenza (con segno) e Posizione |
| D17 | **Interno** di una conica = la regione che contiene un fuoco (per l'iperbole quella dei rami); la formula mostra f(P) e f(F) con lo stesso segno |
| D18 | **Luogo**: 241 campioni del punto dipendente con il motore sull'intervallo del suo percorso, valutando solo la catena tra i due; cache immutabile condivisa dalle istantanee di Undo; niente luoghi di luoghi; campioni e curva riconosciuta non si salvano (si ricalcolano) |
| D19 | **Intersezione di due coniche** non disponibile («Argument ERROR»): servirebbe una quartica generale senza un caso scolastico che la chieda |
| D20 | Scrivere un valore di una conica da equazione muove i coefficienti con il passo più piccolo: scrivere b cambia anche a se a non è bloccato (GEOMETRY.md lo dice: bloccare a prima) |
| D21 | Titoli dei menu con quattro schede: si mostra la finestra di schede più larga che entra nei 216 px del titolo, con «…» dal lato di quelle nascoste e ◀▶ sempre (E2) |
| D22 | `geometry_formula.cpp` nell'elenco `-Os` dei controller freddi: i testi si costruiscono a ogni F6, mai nel disegno |
| D23 | Selezione col puntatore: i luoghi dopo le altre curve (un luogo passa spesso sopra la curva da cui nasce) |
| D24 | Animazione di un punto su una conica: t in [0, 1] = un giro (ellisse e iperbole con i due rami); parabola con t0 = −3 e t1 = 3 |
| D25 | Risolutore dei blocchi con la Jacobiana per **differenze centrali** (h = 1e−6·max(1, \|x\|)): il doppio delle valutazioni per iterazione, in cambio di derivate con errore ~1e−12 invece di ~1e−7 (E4) |
| D26 | Tolleranze dichiarate dei **testi** delle coniche: un asse entro 1e−6 rad da un asse cartesiano è parallelo (φ esatto, B = 0 nell'equazione generale, anche nelle Formule); coefficienti, spostamenti e termini sotto 1e−7 relativi valgono zero; i calcoli usano i valori veri |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | Formule del luogo | il residuo massimo (di solito ~1E−16) usciva «0»: `formatNumber` mostra come intero ogni valore entro 1E−09 da un intero | residuo in notazione scientifica (`%.1E`) | `geometry_conic_measure_test` (residuo), simulatore (339) |
| E2 | titoli dei menu di Draw e Construct con quattro schede | il titolo superava i 216 px del popup: «[Coni» troncato, ◀▶ invisibili | finestra delle schede con «…» (D21) | simulatore (180–182, 318–322) |
| E3 | `geometry_conic_flow_test` | ASan: heap-use-after-free, un puntatore a un oggetto tenuto attraverso Undo/Redo (che sostituiscono lo stato) | il test tiene l'`Id` e cerca di nuovo l'oggetto | `geometry_conic_flow_test` con `--sanitize` |
| E4 | risolutore dei blocchi | dopo una scrittura su una conica (b con a bloccato, p di una parabola, e di un'iperbole) le differenze in avanti lasciavano rumore ~1e−8 nei dati che non devono cambiare: nella casella «φ=0.00°», «-0.00xy», «Assi: y=0.00x-0.00; y=-2381252.57x-0.09», «y=1.73x-0» | Jacobiana per differenze centrali (D25), tolleranze dei testi (D26), nessun termine «-0» | `geometry_conic_measure_test` (3 controlli in Norm) |

Errori della documentazione trovati verificando gli esempi di GEOMETRY.md con
il codice (prima della pubblicazione): il centro della circonferenza per tre
punti dell'esempio, i fuochi di una circonferenza (il centro), il nome della
quarta pagina dell'indice, l'intervallo delle prove di Geometry della v1.19.0.

## 6. Tempo del disegno

Misurato sul PC dal gruppo `frameTime` di `geometry_conic_flow_test` (vista
completa, profilo Plus, `-O2`); sul Cortex-M33 i tempi sono da misurare
(HW-440).

| Scena | Tempo per fotogramma |
|---|---|
| vuota | 0,035 ms |
| 20 circonferenze | 0,42 ms |
| 20 coniche (le equazioni del test, anche ruotate e con i due rami) | 0,87 ms |
| 20 coniche + 10 luoghi del punto medio | 1,09 ms |
| ricalcolo dei 10 luoghi per un passo di trascinamento | 0,20 ms |

Il disegno delle coniche e dei luoghi non alloca (curva campionata nella
finestra visibile, luoghi dai campioni in cache).

## 7. Test, fuzzing, simulatore

| Prova | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest | **93/93**: 88 suite C++, **41 987** controlli (senza `mem_pools_smoke`); nuove `geometry_analytic_test` (396), `conic_math_test` (178), `geometry_conic_test` (99), `geometry_conic_measure_test` (96), `geometry_conic_flow_test` (50), `geometry_v125_flow_test` (78); `architecture_test` 3 928 | **55/55**: 54 suite, **17 018** controlli; `architecture_test` 2 700, verde con le **23 modalità** |
| ASan + UBSan bloccante | **93/93** | **55/55** |
| ThreadSanitizer | superato | superato |
| Fuzzing, ≥ 300 s per harness toccato | `fuzz_geometry` (parser `.pcgeo` v3, analizzatore delle equazioni, costruzioni, coniche, luoghi, scritture e blocchi) 111 098 esecuzioni (321 s) e, sul risolutore corretto, 93 258 (323 s); `fuzz_modes` 1 857 263 (305 s), `fuzz_workspace` 1 651 156 (303 s), `fuzz_typedfile` 92 194 611 (305 s), `fuzz_ui` 17 695 (316 s): **0 crash, 0 timeout, 0 artefatti** | — |
| Simulatore | **323 identiche a `docs/screenshots`: 294 identiche alla v1.24.0, 22 nuove (318–339, `geometry_v125.txt`), 7 rifatte per un cambiamento voluto (144, 180–182, 186 e 190: schede, F6 FORMULA, FORMUL; 295: la versione 1.25.0)** | 300 schermate degli script della v1.24.0 (simulatori compilati da `215a08b` e da questo codice): 299 identiche, la 295 diversa solo nella cifra della versione (con `VERSION` 1.24.0 identiche tutte e 300) |

Il fuzzer `fuzz_geometry` ha due semi nuovi (file e sezione v3 con coniche e
luoghi); gli altri harness toccano Geometry attraverso il record
(`fuzz_modes`, `fuzz_workspace`), i file tipizzati e l'interfaccia.

## 8. Firmware e memoria

Build pulite (`scripts/build.sh --clean`, `VERSION` 1.25.0), nessun warning del
compilatore; dettagli in [BUILD_STATUS.md](../BUILD_STATUS.md).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **3 950 704 B** (v1.24.0: 3 777 160 B, **+173 544 B**: nucleo analitico, coniche e luoghi in Geometry, Formule, modulo `fx::conicmath`) | 1 957 784 B, come la v1.24.0 |
| Budget del 90 % (14 141 030 B) | restano **10 190 326 B**; nessun soffitto | — |
| Righe informative (non bloccanti) | controllo del record della v1.8.0 attivo per altri 112 528 B, del superblocco del LittleFS per altri 247 696 B | — |
| Mappa del linker | le 10 voci vietate della v1.24.0, nessuna nell'immagine | 235 voci escluse (230 + `conic_math.cpp`, `CONICMATH`, `geometry_analytic.cpp`, `geometry_formula.cpp`, `geometry_conic.cpp`), nessuna nell'immagine; 6 119 simboli agli stessi indirizzi della v1.24.0 |
| Differenze dalla v1.24.0 | — | 4 byte: «1.24.0» → «1.25.0» in quattro stringhe (data uguale, stesso giorno); con `VERSION` 1.24.0 SHA-256 identico |
| RAM statica / heap SRAM | `__end__` 0x2004CDF0 (invariata) / 176 656 B | invariati (0x2004A8CC / 186 164 B) |
| Stack | massimo nuovo `conicmath::recognize` 4 576 B (256 punti sullo stack invece di un'allocazione nel ricalcolo dei luoghi), poi `triangleFormula` 2 504 B e `formulaOf` 2 160 B; core 0 con 32 KB e MSPLIM (HW-430, HW-440: nessun `[fault]`) | invariato |

## 9. Cancello

| Voce del cancello | Esito |
|---|---|
| `tests/run_host_tests.sh` sui due profili | Plus 93/93, Pico 2 W 55/55 |
| … con `--sanitize` (ASan + UBSan bloccante) | Plus 93/93, Pico 2 W 55/55, nessun rapporto dei sanitizer |
| … con `--tsan` | superato sui due profili |
| `architecture_test` sul Pico 2 W con le 23 modalità | verde (2 700 controlli) |
| Fuzzing ≥ 300 s del parser `.pcgeo` e dell'analizzatore (`fuzz_geometry`) e degli harness toccati | 6 giri da 303–323 s, 0 artefatti (§7) |
| `tools/sim_compare.py`: schermate vecchie identiche, nuove dalla 318 | 323 identiche: 294 come la v1.24.0, 22 nuove (318–339), 7 rifatte per un cambiamento voluto (144, 180–182, 186, 190, 295) |
| Pico 2 W: schermate identiche alla v1.24.0 | 299/300, la 295 diversa solo nella versione (300/300 con `VERSION` 1.24.0) |
| Build pulite delle due schede senza warning | nessun warning del compilatore |
| Plus nel budget del 90 % | 3 950 704 B ≤ 14 141 030 B: restano **10 190 326 B**; nessun soffitto |
| Pico 2 W identico alla v1.24.0 salvo versione e data | 4 byte («1.24.0» → «1.25.0» in quattro stringhe; data uguale, stesso giorno della build di riferimento); 6 119 simboli agli stessi indirizzi; con `VERSION` 1.24.0 lo stesso SHA-256 |
| Tempo del disegno misurato | §6 (sul PC; sul dispositivo HW-440) |
| GA-01…GA-84 | **84/84** coperte (§3) |
| Prove su hardware | **nessuna**: HW-417…HW-440 da eseguire |

## 10. Non fatto

- **Prove su hardware**: nessuna; i tempi del disegno sul Cortex-M33 e la
  leggibilità di √, ², ·, − sul pannello sono da misurare (HW-431, HW-440).
- Intersezione di due coniche, luoghi di luoghi, potenza rispetto a una
  conica (D16, D18, D19).
- Dyna Graph (5-42) e Conic Graphs alla parità slittano di una versione
  (CONTINUE.md).
