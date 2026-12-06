# Sviluppo della v1.26.0 — Dyna Graph alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Dyna Graph arriva alla parità con le sezioni
5-42…5-44 del manuale fx-CG50 v3.60 e passa da Base ad **Available**: lista
delle relazioni condivisa con Graph con la selezione propria, BUILT-IN, VAR
con SEL/SET/SPEED, disegno a passi con la cache dei grafici (Cont, Stop,
Stop&Go, AC con il menu della velocità), Locus, Y=Draw Speed, sfondo con Fade
I/O, Dynamic Graph Memory, comandi di Run-Matrix e dei programmi, striscia di
eActivity, `.pcdyna` e sezione `0x0105` versione 2.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.26.0.md](ANALISI_FONTI_v1.26.0.md) (voci DG-01…DG-40,
decisioni Q1–Q14, differenze D1–D7). Guida: [DYNA_GRAPH.md](../DYNA_GRAPH.md).
Il **Raspberry Pi Pico 2 W resta congelato**: Dyna Graph non è nella sua
immagine, che è identica alla v1.25.0 salvo la versione (§8). **Nessuna prova
su hardware**: procedura [HARDWARE_TEST_v1.26.0.md](../HARDWARE_TEST_v1.26.0.md)
(HW-441…HW-462).

## 1. Git

Una sessione, un commit per fase, push a ogni fase sul branch
`claude/charming-lamport-o8enbn`; nessuna PR e nessun tag senza la conferma
del proprietario.

| Passo | Commit |
|---|---|
| Base | `main` = `5f6a30a` (v1.25.0, merge della PR #9); build di riferimento della v1.25.0 delle due schede da `5f6a30a` in un worktree separato |
| Fase 0 | `62bcbe8` allineamento di CONTINUE.md e ROADMAP |
| Fase 1 | `6574a78` analisi delle fonti (DG-01…DG-40, Q1–Q14, D1–D6) |
| Fase 2 | `24019d7` nucleo puro `fx::dyna`, `dyna_test`, riferimento Python |
| Fase 3 | `5c2b755` controller, integrazioni, `dyna_flow_test`, Dyna Available |
| Fase 4 | `e2de80d` cancello: `fuzz_dyna`, comandi nel CATALOG, tempo del fotogramma, schermate 340–353 |
| Fase 5 | questo commit: VERSION 1.26.0 e documentazione |

## 2. Che cosa cambia

| Modulo | v1.25.0 | v1.26.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo | funzione propria, un coefficiente, animazione per fotogrammi | `fx::dyna` puro: BUILT-IN, coefficienti, `frameValues` (Argument/Range ERROR), `Sequence` Cont/Stop/Stop&Go, `FrameTask` a passi con Y=Draw Speed, `FrameCache` con Locus e limite di punti, Dynamic Graph Memory (`capture`, `apply`, `validate`), codec della sezione v1/v2 e del `.pcdyna` v1/v2 | `include/dyna.hpp`, `src/dyna.cpp` |
| Controller | modulo unico (Base) | lista, VAR, SET, SET UP, V-Window, FORMAT, disegno; `DynaGraphApp::Probe` per i test | `src/apps/dyna_app.cpp`, `include/apps.hpp` |
| Comandi | DrawDyna disegnava con i comandi grafici | D SelOn/D SelOff/D Var/Y=Type/r=Type/ParamType/LocusOn/LocusOff/Y=DrawSpeedNorm/High; DrawDyna controlla e apre Dyna; `graphcmd::opensGraph`; voci nel CATALOG | `src/graph_commands.cpp`, `src/calc_library.cpp`, `src/apps/run_matrix_app.cpp`, `src/apps/program_app.cpp` |
| Integrazioni | — | striscia «Dynamic Graph» con la parte Graph, DYNA MEM in MEMORY, `.pcdyna` versione 2, BUILT-IN di Graph corretto (E1) | `src/eactivity.cpp`, `src/apps/memory_app.cpp`, `src/typed_files.cpp`, `src/apps/graph_app.cpp` |
| Registro | Dyna Base | Dyna **Available**: servizi GraphCore e Files, dati Functions/Lists/Graph, collegamenti Run-Matrix ⇄ Dyna e Program → Dyna | `src/app_registry.cpp` |
| Record | sezione `0x0105` v1 | **v2** (la v1 si legge, la funzione propria si adotta) | `src/workspace_sections.cpp`, [STORAGE.md](../STORAGE.md) |

Ogni modifica a un file comune è dietro `FXAI_MODE_DYNAGRAPH` (o
`FXAI_BOARD_PICO_PLUS_2W` per E1) con il codice della v1.25.0 nel ramo
`#else`.

## 3. Copertura DG-01…DG-40

| Voci | Che cosa | Test |
|---|---|---|
| DG-01…DG-08 | lista condivisa con Graph, SELECT, DELETE, TYPE, scrittura, FORMAT, BUILT-IN, RECALL | `dyna_test`, `dyna_flow_test` |
| DG-09…DG-15 | VAR, SEL, «No Variable», SET, limiti dell'intervallo, SPEED, tempi | `dyna_test` (con il riferimento Python), `dyna_flow_test` |
| DG-16…DG-27 | DYNA a passi, errori della selezione, Cont, Stop, Stop&Go, AC, EXIT, testi, colori e stili, r= e Param, coefficiente legato, punti non definiti | `dyna_test`, `dyna_flow_test` |
| DG-28…DG-32 | SET UP, Locus, Y=Draw Speed High, V-Window, sfondo e Fade I/O | `dyna_test`, `dyna_flow_test` |
| DG-33…DG-35 | STORE, contenuto della Dynamic Graph Memory, VARS › DYNA | `dyna_test`, `dyna_flow_test` |
| DG-36…DG-40 | comandi (anche nel CATALOG), striscia di eActivity, DYNA MEM, `.pcdyna` v2, sezione v2 | `dyna_test`, `dyna_flow_test`, `base_flow_test`, `workspace_v117_test`, `fuzz_dyna`, `fuzz_modes`, `fuzz_workspace` |

**40/40** voci fatte, ognuna con il suo caso nominato nella tabella
dell'analisi (controllato: ogni nome della colonna dei test esiste nei
sorgenti dei test).

## 4. Decisioni prese durante lo sviluppo

Dopo Q1–Q14 dell'analisi (§5).

| # | Decisione |
|---|---|
| Q15 | Testi BUILT-IN con lo spazio (`A sin(Bx+C)`): il parser legge `Asin` come arcoseno (E1) |
| Q16 | Scrivere una funzione, sceglierla da BUILT-IN o richiamarla con RECALL la seleziona **da sola** per Dyna (come l'esempio del manuale) |
| Q17 | All'ingresso della VAR, se la Dynamic Var non è un coefficiente della funzione, diventa il primo coefficiente (in ordine alfabetico) |
| Q18 | AC scarta il grafico in calcolo (Break): alla ripresa si ricalcola; i grafici già in cache restano |
| Q19 | STORE non conserva il valore della Dynamic Var (lo dà l'intervallo), conserva gli altri coefficienti |
| Q20 | I comandi di Dyna sono nel CATALOG (SHIFT 4) con lo spazio finale dove serve un argomento: l'editor matematico della PicoCalc non inserisce spazi battuti e `DVarB` non è un comando |
| Q21 | In un programma DrawDyna apre Dyna come DrawGraph apre Graph (azione grafica del programma); EXIT torna al programma |
| D7 | Lettere R, T, X, Y, E, I non coefficienti (aggiunta all'analisi, §6) |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | Graph › TOOL › BUILT-IN (anche nella v1.25.0) | `Asin(Bx+C)`, `Acos(Bx+C)`, `Atan(Bx+C)` si leggevano come arcoseno, arcocoseno, arcotangente | testi `A sin(Bx+C)`… sulla Plus (`FXAI_BOARD_PICO_PLUS_2W`); il Pico 2 W congelato resta com'era | `dyna_flow_test` `graphBuiltinE1`, `dyna_test` `builtinTexts` |
| E2 | STORE nel menu della velocità (sviluppo) | rispondendo «No» il disegno restava in pausa: ModeShell non chiama la conferma con «No» | ripresa dopo ogni modale chiuso nel disegno in pausa | `dyna_flow_test` `storeConfirm` |
| E3 | `fuzz_dyna` (harness) | 3 «crash»: un letterale esadecimale oltre 64 bit nell'argomento di D SelOff (`0X1E991E99…`) fa lanciare al tokenizzatore comune `std::overflow_error`, che l'harness non contava tra gli errori della calcolatrice; nel firmware arriva al riquadro «ERROR» e lo stato non cambia | l'harness accetta anche `std::overflow_error` e `std::invalid_argument` e controlla sempre il «tutto o niente»; fixture `tests/fixtures/fuzz/fuzz_dyna_hex_overflow_{1,2,3}.bin` | `dyna_test` `commands`, `fuzz_dyna` |

## 6. Tempo del fotogramma

Misurato sul PC dal caso `frameTime` di `dyna_flow_test` (profilo Plus,
`RelWithDebInfo`); sul Cortex-M33 i tempi sono da misurare (HW-456, HW-457).

| Misura | Tempo |
|---|---|
| calcolo di un grafico Y= `A sin(Bx+C)` (Normal) | 0,151 ms |
| lo stesso con Y=Draw Speed High | 0,113 ms |
| calcolo di un grafico r= `Aθ` (Tθ 0…2π, 100 passi) | 0,019 ms |
| calcolo di un grafico Param `A cos(T)`, `sin(BT)` | 0,076 ms |
| disegno con un grafico | 0,034 ms |
| disegno con **Locus di 100 grafici** (il massimo) | 1,452 ms |

Il disegno non alloca: i grafici sono in cache (punti a 16 bit), il calcolo è
a passi con un budget di 20 ms per tick e la tastiera resta pronta.

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **96/96**: 90 suite C++ con **42 497** controlli (`dyna_test` 23 casi e 366 controlli, `dyna_flow_test` 30 casi e 117 controlli, `architecture_test` 3 950), `mem_pools_smoke`, `python_modules_test`, `link_tool_test`, `libraries_index_test`, `recursion_reference_py`, `dyna_reference_py` |
| CTest Pico 2 W | **55/55**: gli stessi controlli della v1.25.0 salvo `architecture_test` 2 699 (−1: Dyna non è più tra le Base attese) e `mem_pools_smoke` (casuale) |
| ASan + UBSan, TSan | Plus 96/96, Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto nel log |
| Riferimento Python | `tests/dyna_reference.py --check` (CTest `dyna_reference_py`): valori del coefficiente e errori dell'intervallo, ordine Cont e Stop, valori delle sette funzioni BUILT-IN, campionamento di Y=Draw Speed Norm e High, scritti in `tests/dyna_reference_cases.inc` |
| Fuzzing (≥ 300 s, senza artefatti) | **`fuzz_dyna`** 209 550 esecuzioni (316 s) dopo E3 (primo giro 220 358 in 310 s, 3 casi dell'harness, ora fixture); `fuzz_modes` 2 044 705 (305 s); `fuzz_workspace` 2 015 005 (302 s); `fuzz_typedfile` 78 576 787 (306 s); `fuzz_ui` 20 916 (313 s); `fuzz_eactivity` 1 933 (294 s, con la build in parallelo) e 553 (310 s), con i soli documenti 8 667 106 (302 s) |
| Simulatore Plus | **337 identiche** a `docs/screenshots`: 318 identiche alla v1.25.0, **14 nuove** (340–353, `tests/sim/dyna_v126.txt`), 5 rifatte per un cambiamento voluto (105 DYNA MEM; 128 Dyna senza il triangolo di Base; 131–132 Dyna alla parità, `base_v117.txt` adattato; 295 la versione 1.26.0); PNG compressi senza perdita (`tools/sim_compare.py --compress`) |
| Simulatore Pico 2 W | 322 schermate degli script della v1.25.0, simulatori compilati da `5f6a30a` e da questo codice: 321 identiche, la 295 diversa solo nella cifra della versione (con `VERSION` 1.25.0 tutte identiche) |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **3 985 560 B**, +34 856 B sulla v1.25.0 (3 950 704 B) | **1 957 784 B**, come la v1.25.0 |
| Budget del 90 % (14 141 030 B) | restano **10 155 470 B** | — (partizione di 2 MB, invariata) |
| Riga informativa 0x3E0000 | il controllo in sola lettura del record della v1.8.0 resta attivo per altri **77 672 B** (0x401000: 212 840 B) | — |
| RAM statica | +200 B (l'oggetto `firmware` contiene il Workspace con la Dynamic Graph Memory); heap SRAM 176 456 B | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; il più grande nuovo `DynaGraphApp::key` 1 352 B | invariati |
| Confronto con la v1.25.0 | — | con `VERSION` 1.25.0 identico byte per byte (SHA-256 dell'UF2 `b5868b6d…`); con 1.26.0 **4 byte** diversi (la cifra «5» → «6» nelle quattro stringhe della versione), **6 119 simboli agli stessi indirizzi**, 235 oggetti esclusi e nessuno nell'immagine |
| Warning del compilatore | nessuno | nessuno |

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 40/40 |
| Test su entrambi i profili, anche con i sanitizer | Plus 96/96, Pico 2 W 55/55, ASan/UBSan e TSan |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 340 | sì, con 5 rifatte per un cambiamento voluto |
| Plus nel budget del 90 % | sì: 3 985 560 B su 14 141 030 B |
| Pico 2 W congelato (immagine, simboli, schermate, `architecture_test` con le 23 modalità) | sì |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-441…HW-462 da fare) |

## 10. Non fatto

- Prove su hardware (HW-441…HW-462): nessuna. In particolare la fluidità
  dell'animazione e del Locus con 100 grafici sul Cortex-M33 (HW-456, HW-457).
- PR #10 verso `main`, tag e release `v1.26.0` con `release.yml`: fatti su richiesta del proprietario (6 dicembre 2026).
