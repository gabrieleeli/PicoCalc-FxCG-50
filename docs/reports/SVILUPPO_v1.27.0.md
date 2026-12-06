# Sviluppo della v1.27.0 — Conic Graphs alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Conic Graphs arriva alla parità con la
fx-CG50 (manuale 5-48/5-49, G-Solve 5-59…5-61, Modify 5-36…5-38, Pan 5-9) e
passa da Base ad **Available**: F1 RECT, F2 POL, F3 PARAM con i **30
modelli** delle tre liste, coefficienti con le condizioni, MODIFY con Step,
sagoma tenue e COPY verso Graph, SHIFT 5 FORMAT, SHIFT F1 TRACE, SHIFT F2
ZOOM, SHIFT F3 V-WIN, SHIFT F4 SKETCH, OPTN PAN, SET UP di Graph, SHIFT F5
G-SOLVE per tipo della curva (anche per POL e PARAM), strisce di eActivity,
voce CONICS di MEMORY, `.pcconic` e sezione `0x0108` versione 2.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.27.0.md](ANALISI_FONTI_v1.27.0.md) (30 modelli con fonte e
certezza, voci CG-01…CG-75, decisioni Q1–Q21, differenze D1–D9, risposte del
proprietario in §10). Guida: [CONIC_GRAPHS.md](../CONIC_GRAPHS.md). Il
**Raspberry Pi Pico 2 W resta congelato**: Conic Graphs non è nella sua
immagine, identica alla v1.26.0 salvo la versione (§8). Il modulo comune
**`fx::conicmath` non cambia** (nessuna riga di `src/conic_math.cpp` né di
`include/conic_math.hpp`): Geometry resta identica. **Nessuna prova su
hardware**: procedura [HARDWARE_TEST_v1.27.0.md](../HARDWARE_TEST_v1.27.0.md)
(HW-463…HW-484).

## 1. Fonti e Git

Fonte principale: la **Guida dell'utilizzatore fx-CG50 in italiano**
(software 3.00) caricata dal proprietario e tolta dall'albero per il diritto
d'autore (`af59b99`); letta dalla storia di git solo nello spazio temporaneo
della sessione, mai ricommittata. Le liste complete di POL e PARAM vengono dal
foglio di lavoro di Casio Education UK sulle Conic Graphs (schermate della
calcolatrice) e dal manuale della fx-9860GII v2.11; i cinque modelli non
visti in nessuna schermata (P1, P3, L4, L9, L13–L15) e la presentazione della
parabola polare sono stati **confermati dal proprietario** prima del codice.

Una sessione, un commit per fase, push a ogni fase sul branch
`claude/eloquent-meitner-ykb4h4`; nessuna PR e nessun tag senza la conferma
del proprietario.

| Passo | Commit |
|---|---|
| Base | `main` = `af59b99` (v1.26.0 `9f24db2` + caricamento e rimozione del PDF); build di riferimento della v1.26.0 delle due schede da `9f24db2` in un worktree separato |
| Fase 0 | `cbf79a3` allineamento di CONTINUE.md e ROADMAP |
| Fase 1 | `8da87f4` analisi delle fonti (CG-01…CG-75, Q1–Q21, D1–D8); `599145c` risposte del proprietario |
| Fase 2 | `6237948` nucleo `fx::conic` con i 30 modelli, `conic_test`, riferimento Python |
| Fase 3 | `71d0f8b` controller, integrazioni, `conic_flow_test`, Conic Available |
| Fase 4 | `638debd` cancello: `fuzz_conic`, correzione E1, schermate 354–375 |
| Fase 5 | questo commit: VERSION 1.27.0 e documentazione |

## 2. Che cosa cambia

| Modulo | v1.26.0 | v1.27.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo | 6 modelli RECT, cinque coefficienti, G-Solve VERTEX/FOCUS/CENTER/RADIUS/ASYMPT/e | `fx::conic` riscritto: 30 modelli (RECT 9, POL 15, PARAM 6) con formule, lettere e condizioni; nove valori per lettera condivisi; forma canonica e quadrica allineata agli assi; rami del disegno; valori del TRACE (R, θ, T); G-Solve per tipo (FOCUS, VERTEX, LENGTH, e, DIRECTX, SYMMETRY, X-ICEPT, Y-ICEPT, CENTER, RADIUS, ASYMPT); passi di Modify; forma di Graph per COPY; codifica v1/v2 | `include/conic.hpp`, `src/conic.cpp` |
| Controller | modulo Base | lista con formule a due livelli e icone, coefficienti con le condizioni, Modify, grafico con SHIFT F1–F5, OPTN PAN, SHIFT 5 FORMAT, SET UP, V-Window, ZOOM FACTOR; `ConicGraphsApp::Probe` per i test | `src/apps/conic_app.cpp`, `include/apps.hpp` |
| Integrazioni | — | strisce «Conics Graph» (senza dati: l'Editor) e «Conics Editor» (`stripentry::ConicsGraph/ConicsEditor`), voce CONICS in MEMORY, `.pcconic` versione 2 | `include/app.hpp`, `src/apps/eactivity_app.cpp`, `src/apps/memory_app.cpp`, `src/typed_files.cpp` |
| Registro | Conic Base | Conic **Available**: servizi GraphCore e Files, dati Functions e Graph (COPY, Setup, sfondo) | `src/app_registry.cpp` |
| Record | sezione `0x0108` v1 | **v2** (la v1 si legge; R9 della Base con A e B scambiati) | `src/workspace_sections.cpp`, [STORAGE.md](../STORAGE.md) |

Ogni modifica a un file comune è dietro `FXAI_MODE_CONICGRAPHS` con il codice
della v1.26.0 nel ramo `#else`; le costanti nuove di `stripentry` non entrano
nell'immagine del Pico 2 W.

## 3. Copertura CG-01…CG-75

| Voci | Che cosa | Test |
|---|---|---|
| CG-01…CG-23 | tipi, lista con le icone, i 30 modelli | `conic_test` (riferimento Python), `conic_flow_test` |
| CG-24…CG-29 | coefficienti, condizioni, valori condivisi, DRAW, EXIT | `conic_test`, `conic_flow_test` |
| CG-30…CG-39 | Modify: avvio, schermo, scelta, ← → con la sagoma, valori, Step, Too Many Variables, condizioni, EXIT, COPY con Expression in use | `conic_test`, `conic_flow_test` |
| CG-40…CG-51 | disegno, Range ERROR, FORMAT, TRACE, tasti senza SHIFT, ZOOM, V-WIN, SKETCH, PAN, scorrimento, SET UP, EXIT | `conic_test`, `conic_flow_test` |
| CG-52…CG-66 | G-Solve: menu per tipo, FOCUS, VERTEX, CENTER, RADIUS, LENGTH, e, DIRECTX, SYMMETRY, ASYMPT, X-ICEPT, Y-ICEPT, POL e PARAM, schermo del risultato, valori contro il riferimento | `conic_test`, `conic_flow_test` |
| CG-67…CG-75 | strisce, MEMORY, `.pcconic` v2, sezione v2 e ritorno alla v1.26.0, registro, Pico 2 W, Geometry invariata, errori | `conic_test`, `conic_flow_test`, `base_flow_test`, `apps_init_test`, `architecture_test`, `conic_math_test`, `geometry_conic_*_test`, `fuzz_conic`, `fuzz_modes`, `fuzz_workspace` |

**75/75** voci fatte, ognuna con il suo caso nominato nella tabella
dell'analisi (controllato: ogni nome della colonna dei test esiste nei
sorgenti dei test).

## 4. Decisioni prese durante lo sviluppo

Dopo Q1–Q21 dell'analisi (§6).

| # | Decisione |
|---|---|
| Q22 | Nessuna funzione aggiunta a `fx::conicmath`: latus rectum = 2 × `semiLatusRectum`, intercette sulla quadrica allineata agli assi nel nucleo di Conic Graphs (Q21 aggiornata) |
| Q23 | Formule della lista e dei coefficienti con un disegnatore proprio a due livelli (testo nostro, `{num|den}`): il parser comune linearizza le frazioni e toglie le parentesi di `A(Y−K)²` |
| Q24 | Il flag «disegnato» (striscia Conics Graph) è anche nella sezione v2, così una striscia sa se c'è un grafico |
| Q25 | Colore iniziale Blue (indice 0 dei colori di Graph) |
| Q26 | Un valore scritto non finito si rifiuta con «Math ERROR» (le codifiche accettano solo valori finiti) |
| D9 | OPTN del grafico con la sola voce PAN (aggiunta all'analisi, §7) |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | nucleo, rami del disegno (sviluppo) | con coefficienti estremi accettati dalle condizioni (A = 1E300 in una parabola, A e B minuscoli in un'iperbole) l'intervallo del parametro era infinito e il passo non valido: il disegno non sarebbe finito | intervallo limitato (1E150 per le parabole, 710 per le iperbole), i punti oltre il `double` non si disegnano | `conic_test` `branchesExtremeValues`, fixture `tests/fixtures/fuzz/fuzz_conic_branch_{1,2,3}.bin`, `fuzz_conic` |
| E2 | `fuzz_conic` (harness) | valori non finiti nelle lettere non usate dal modello: uno stato che il firmware non può avere (le codifiche li rifiutano) | l'harness genera solo valori finiti; il controller rifiuta un valore scritto non finito (Q26) | `fuzz_conic` |

## 6. Tempo del disegno

Misurato sul PC dal caso `drawTime` di `conic_flow_test` (profilo Plus,
`RelWithDebInfo`): ridisegno completo dell'iperbole (due rami da 400 passi)
con la cornice di Graph **0,06 ms** (0,5 ms con ASan). Il disegno è a passi
(400 valutazioni per tick) in C++ puro, senza il parser; sul Cortex-M33 i
tempi sono da misurare (HW-469).

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **99/99** (le 82 suite `*_test` contano 91 678 controlli: `conic_test` 48 casi e 52 572 controlli, `conic_flow_test` 38 casi e 204 controlli, `architecture_test` 3 957), `conic_reference_py` |
| CTest Pico 2 W | **55/55** (`architecture_test` 2 698) |
| ASan + UBSan, TSan | Plus 99/99 (ripetuta dopo E1), Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto nel log |
| Riferimento Python | `tests/conic_reference.py --check` (CTest `conic_reference_py`): quadrica di ogni modello per espansione diretta, elementi completando i quadrati, intercette, 50 casi e 35 condizioni in `tests/conic_reference_cases.inc` |
| Fuzzing (≥ 300 s, senza artefatti) | **`fuzz_conic`** 5 820 923 esecuzioni (330 s) dopo E1/E2 (primo giro: 1 243 casi, tre classi, §5); `fuzz_modes` 1 345 297 (329 s) e `fuzz_ui` 19 080 (328 s) sul codice corretto; `fuzz_workspace` 2 235 236 (328 s); `fuzz_typedfile` 144 784 199 (330 s); `fuzz_eactivity` 4 755 (324 s) |
| Simulatore Plus | **359 identiche** a `docs/screenshots`: 329 identiche alla v1.26.0, **22 nuove** (354–375, `tests/sim/conic_v127.txt`), 8 rifatte per un cambiamento voluto (105 e 351 MEMORY con CONICS; 128 e 172 menu senza il triangolo di Conic; 136–138 Conic alla parità, `base_v117.txt` adattato ai tasti nuovi; 295 la versione 1.27.0); PNG compressi senza perdita |
| Simulatore Pico 2 W | 358 schermate di tutti gli script, simulatori compilati da `9f24db2` e da questo codice: 357 identiche, la 295 diversa solo nella cifra della versione (con `VERSION` 1.26.0 tutte identiche) |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 029 132 B**, +43 572 B sulla v1.26.0 (3 985 560 B) | **1 957 784 B**, come la v1.26.0 |
| Budget del 90 % (14 141 030 B) | restano **10 111 898 B** | — (partizione di 2 MB, invariata) |
| Riga informativa 0x3E0000 | il controllo in sola lettura del record della v1.8.0 resta attivo per altri **34 100 B** (0x401000: 169 268 B) | — |
| RAM statica | +48 B (lo stato di Conic Graphs nel Workspace) | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; il più grande nuovo `ConicGraphsApp::key` 1 296 B | invariati |
| Confronto con la v1.26.0 | — | con `VERSION` 1.26.0 identico byte per byte; con 1.27.0 **4 byte** diversi (la cifra «6» → «7» nelle quattro stringhe della versione), **6 119 simboli agli stessi indirizzi** |
| Warning del compilatore | nessuno | nessuno |

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 75/75 |
| Test su entrambi i profili, anche con i sanitizer | Plus 99/99, Pico 2 W 55/55, ASan/UBSan e TSan |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 354 | sì, con 8 rifatte per un cambiamento voluto |
| Plus sotto il 90 % della partizione | sì: 4 029 132 B su 14 141 030 B |
| Pico 2 W congelato (immagine, simboli, schermate, `architecture_test` con le 23 modalità) | sì |
| Geometry invariata (`fx::conicmath` non toccato) | sì |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-463…HW-484 da fare) |

## 10. Non fatto

- Prove su hardware (HW-463…HW-484): nessuna. In particolare la leggibilità
  delle formule a due livelli e delle icone sul pannello (HW-465) e il tempo
  del disegno sul Cortex-M33 (HW-469).
- PR #11 verso `main` (unita in `800b325`), tag e release `v1.27.0` con
  `release.yml`: pubblicati sul commit `800b325` su richiesta del proprietario (6 dicembre 2026).
