# Sviluppo della v1.32.0 — Distribution alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**: Distribution arriva alla parità con il capitolo 18
della fx-CG50 e passa da Base ad **Available**. **Sulle due schede**: motore numerico
nuovo delle distribuzioni, che corregge sette difetti (N1–N7), compreso il punto A2
aperto dalla v1.13.1.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.32.0.md](ANALISI_FONTI_v1.32.0.md) (81 voci DS, estensioni EX,
lacune ST di Statistics › DIST, difetti N, voci V1–V11, risposte D-1…D-7). Guida:
[DISTRIBUTION.md](../DISTRIBUTION.md). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.32.0.md](../HARDWARE_TEST_v1.32.0.md) (HW-583…HW-606).

## 1. Fonti e Git

Fonte: **fx-CG50 Software User's Guide 3.60** in inglese, scaricata da casio.com solo
nello spazio temporaneo della sessione, mai committata, letta solo come descrizione
del comportamento. La guida 3.00 in italiano usata per le versioni precedenti **non
ha** il capitolo 18.

Risposte del proprietario: accettate tutte le proposte tranne **D-4**: gli errori del
nucleo si correggono anche sul Pico 2 W.

Branch `claude/tender-planck-o9p9jt`, base `main` = `58a7eeb` (v1.31.0, PR #17):

| Fase | Commit | Contenuto |
|---|---|---|
| 0–1 | `da61b12` | allineamento, build di riferimento, analisi e domande |
| 2–3 | `d33b03d` | motore, nucleo, controller, Statistics › DIST, integrazioni, test, schermate |
| 4 | `d130004` e successivo | `fuzz_dist`, correzioni E1–E6, `VERSION` 1.32.0 |
| 5 | ultimo | documentazione e risultati del cancello |

## 2. Che cosa cambia

| Modulo | Che cosa fa | Dove |
|---|---|---|
| `fx::distmath` (due schede) | densità a punto di sella, code inferiore e superiore dirette, gamma e beta incomplete per ogni ordine di grandezza, quantili sulla coda più piccola | `src/dist_math.cpp` |
| `fx::stats`, `fx::calclib` (due schede) | stesse funzioni e stessi errori, calcoli da `distmath` | `src/statistics.cpp`, `src/calc_library.cpp`, `src/stat_engine.cpp` |
| `fx::dist` | L.List nelle C.D discrete, colonne z:Low e z:Up, controllo delle inverse discrete, testo troncato a sei caratteri, V-Window manuale e P-CAL nel grafico | `src/dist_core.cpp` |
| `fx::dmode` | Tail, domini, limiti di 18-11, p e inversa, finestra, barre e curva a passi, tabella dei valori, sezione `0x0117` v2 | `src/distribution.cpp` |
| Controller | tre sorgenti: tasti e calcoli, disegno, le 24 funzioni | `src/apps/distribution_{app,view,functions}.cpp` |
| `GraphPictures` | sfondo, PICTURE, Fade I/O e BGV-WIN per una modalità con il suo disegno | `src/apps/graph_pictures.cpp` |
| Statistics › DIST | GphColor, G-SOLVE › P-CAL, Stat Wind Manual, L.List, WARNING | `src/apps/statistics_plus_app.cpp` |
| Integrazioni | voce `DIST` di MEMORY, Link e `@MainMem`; striscia di eActivity; testi in due lingue; registro Available | `src/main_memory.cpp`, `src/eactivity.cpp`, `src/ui_language_table.inc`, `src/app_registry.cpp` |

## 3. Copertura

| Voci | Esito |
|---|---|
| DS-01…DS-81 | **81/81 fatte**; `architecture_test` controlla che ogni caso nominato nella tabella esista ed sia eseguito |
| Esempi X1–X14 della guida | tutti, con il testo mostrato e il valore pieno (`manualExamples`, `distribution_flow_test`, schermate 510–532) |
| EX-01…EX-07 | fatte, segnate come estensioni |
| ST-01…ST-07 | fatte (`statistics_flow_test`) |
| N1–N7 | corretti sulle due schede (`dist_math_test`) |

## 4. Precisione

Riferimenti di `tools/dist_reference.py`: mpmath a 50 cifre, con un controllo incrociato
di scipy; 77 casi, errore relativo ammesso 1E−11, anche per valori di 1E−300. Nella
messa a punto e sul codice finale, migliaia di casi casuali contro mpmath e Arb: errore relativo massimo
3E−13 (densità di F con due milioni di gradi).

| Caso | v1.31.0 | v1.32.0 |
|---|---|---|
| χ²: P(0≤X≤1E6), df 1E6 | 0.4216 | 0.5001880632 |
| Normale: P(X≥10) | 0 | 7.619853024E−24 |
| Poisson: P(X≥30), λ 5 | errore | 2.817517616E−14 |
| HypergeoPD(5E8, 1E9, 1E9, 2E9) (A2) | errore relativo 6E−6 | < 1E−12 |
| InvTCD(1E−12, 5) | errore relativo 7E−6 | < 1E−12 |

Per InvFCD(1E−12, 3, 10) scipy 1.18.1 sbaglia la sesta cifra (1018.2200 invece di
1018.2155): il riferimento è mpmath, confermato con Arb.

## 5. Decisioni prese durante lo sviluppo

| Decisione | Motivo |
|---|---|
| Tolleranza delle inverse discrete: una parte su 1E10 **relativa** a p (prima 1E−10 assoluta) | con un'area sotto 1E−10 il risultato era sempre 0; i risultati dei test della v1.13.1 non cambiano |
| Finestra calcolata sull'intero riquadro 320 × 282, con le prime 36 righe sotto la formula | sfondo, PICTURE e BGV-WIN restano validi anche in Graph |
| Il limite trascinato non annulla il calcolo in corso, lo accoda | tenendo premuto ▶ il disegno segue; per i valori scritti il calcolo superato si annulla |
| Assi e numeri ridisegnati sopra il retino | con x = 0 dentro l'area non si leggevano |
| Indicazione «[OPTN][F1]:Edit/View» senza «Value» | accanto alle icone di stato non ci sta |
| GraphApp non usa `GraphPictures` | è codice comune al Pico 2 W congelato: spostarlo ne cambierebbe l'immagine |

## 6. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| N1–N7 | nucleo comune (dalla v1.16.0 e precedenti) | vedi [analisi §3.1](ANALISI_FONTI_v1.32.0.md#31-precisione-del-nucleo-misurata) | `dist_math` | `dist_math_test` |
| ST-01…ST-07 | Statistics › DIST | differenze non documentate nella v1.18.0, scritta senza la guida 3.60 | fatte | `statistics_flow_test` |
| E1 | `chiPdf` (nuovo) | con df oltre circa 1E300 moltiplicava infinito per zero: NaN | il termine nullo esce subito | trovato da `fuzz_dist` (fixture `tests/fixtures/fuzz/fuzz_dist_chi_pdf_nan`); `robust` di `dist_math_test` |
| E2 | `saddleTerm` (nuovo) | NaN nella densità di F con gradi di libertà < 1E−8 e altri enormi (fuori dal dominio della modalità) | forma limite 1/(2πx) | `robust` esteso a `chiPdf` e `fPdf` |
| E3 | controller (nuovo) | un `dynamic_cast`: il firmware è `-fno-rtti` e non compilava (sul PC sì) | due `catch` separati | build del firmware |
| E4 | `architecture_test` (nuovo) | il caso `resetTable` di DS-77 si saltava in silenzio | ogni nome della tabella è controllato, il conteggio (96) è esatto | `architecture_test` |
| E5 | `decodeParts` (`workspace.cpp`) | ammetteva 23 modalità: i dati di una striscia Distribution (24ª modalità) si scrivevano nel documento ma non si rileggevano, e al ritorno i valori del menu principale tornavano iniziali | 24 modalità | trovato dalla prova di ritorno alla v1.31.0; `strip` di `distribution_flow_test` rifatto con i tasti veri di eActivity (documento salvato e riaperto), `eactivity_test` rilegge i dati di ogni tipo di striscia |
| E6 | `studentTails` (nuovo) | con df = 5E−324 (il più piccolo `double`) la coda era NaN: differenza di due infiniti | `lgamma(a + 1)` al posto di `lgamma(a) + log(a)` | `fuzz_dist` nel modo solo nucleo (fixture `fuzz_dist_t_df_denormal`), `robust` con df 5E−324 |

## 7. Che cosa non è verificato

- Nulla è stato provato su una PicoCalc: tempi, leggibilità, tasti tenuti premuti.
- Le voci **V1–V11** (ordine e valori iniziali delle altre distribuzioni, testi degli
  errori, regola della finestra, forma dei numeri molto piccoli…) non sono scritte nella
  guida e si confermano solo con una fx-CG50 (HW-600…HW-606).

## 8. Test, fuzzing, simulatore

| Prova | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest | **118/118** | **56/56** |
| ASan + UBSan | **118/118**, nessun rapporto | **56/56** |
| TSan | superato (`mem_pools_tsan`) | superato |
| Relay | 15/15 | — |

Test nuovi: `dist_math_test` (2 798 controlli, due schede), `distribution_test`
(4 877), `distribution_flow_test` (435); `statistics_flow_test` da 174 a 186.

**Fuzzing** (≥ 300 s ciascuno): `fuzz_dist` nuovo 4 028 esecuzioni con i tasti (337 s) e 2 804 226 sul solo nucleo (331 s), `fuzz_stats` 1 215 581 (335 s), `fuzz_modes` 3 030 960 (334 s), `fuzz_expr` 315 838 (315 s), `fuzz_ui` 15 096 (326 s), `fuzz_eactivity` 694 (321 s) e 3 799 781 sui soli documenti (330 s), `fuzz_workspace` 1 500 954 (331 s), `fuzz_mainmem` 42 730 (320 s), `fuzz_memsys` 4 154 (316 s). Tutti sul codice finale.

**Nessun crash sul codice finale, un caso lento.** `fuzz_eactivity` segnala un timeout
(oltre 20 s) sempre sullo stesso ingresso: circa 250 tasti in una striscia RUN, e lo
stack è nel disegno di Run-Matrix (`RunMatrixApp::draw`). Non è un blocco: senza limite
il caso finisce in 34 s con ASan, UBSan e copertura; da solo dura 0,5 s, quindi dipende
dallo stato lasciato dai casi precedenti. Il codice di Run-Matrix e del controller di eActivity è
identico alla v1.31.0: non è una regressione di questa versione, resta tra i problemi
noti per la v1.33.0.

**Simulatore**: 523 schermate della Plus: 486 identiche alla v1.31.0, 31 nuove (509–539,
guardate una per una), 6 rifatte: 115 (barra di scorrimento di STRIP, una voce in più),
169 (GphColor), 172 (menu senza il triangolo), 173 (titolo dell'elenco), 295 e 485
(versione).

**Ritorno alla v1.31.0** (con il codice di `58a7eeb` compilato per il PC): legge il
record, conserva la sezione `0x0117` v2 e la striscia Distribution, rifiuta la voce
`DIST` v2 senza cambiare nulla; la v1.32.0 ritrova tutto identico.

## 9. Firmware e memoria

| | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 650 516 B** (+78 436) | **1 965 784 B** (+8 000) |
| Margine al budget | 9 490 514 B (budget 14 141 030 B) | 98 600 B (budget 2 064 384 B) |
| RAM statica | +520 B | invariata |
| Frame di stack nuovo più grande | `dmode::decode` 984 B | `distmath::fQuantile` 240 B |
| Warning | **nessuno** del compilatore (compilazione da zero, 596 file) | nessuno (da zero, 363 file) |

**Raspberry Pi Pico 2 W**: confrontati i simboli con la build di `58a7eeb`. Sono diversi
solo `fx::distmath`, le funzioni delle distribuzioni di `fx::stats` e `fx::calclib` e
tre test statistici che le chiamano (`tTest1`, `zTest1`, `zInterval`): la sola
correzione approvata (D-4). Le 479 schermate degli script sono uguali a quelle della
v1.31.0, salvo la cifra della versione in due.

## 10. Cancello

| Voce | Esito |
|---|---|
| Tabella DS | 81/81 |
| Test sui due profili, anche con ASan/UBSan e TSan | fatto (118/118 e 56/56) |
| Fuzzing ≥ 300 s per harness nuovo o toccato | fatto; nessun crash, un caso lento noto (§8) |
| Simulatore | fatto; differenze volute e spiegate (§8) |
| Firmware senza warning e nei budget | fatto (§9) |
| Pico 2 W: solo la correzione approvata | fatto (§9) |
| Relay 15/15 | fatto |
| Prove su hardware | **nessuna**: spettano al proprietario |

## 11. Non fatto

- Prove su hardware (HW-583…HW-606): nessuna.
- Tag e release `v1.32.0`: li crea il proprietario dopo l'unione in `main`.
- Statistics fuori da DIST non è stata ricontrollata con la guida 3.60: le lacune ST
  trovate qui fanno pensare a una verifica dell'intero capitolo 6 nella v1.33.0.
