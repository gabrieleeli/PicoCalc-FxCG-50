# Sviluppo della v1.28.0 — Financial alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Financial arriva alla parità con il capitolo
7 della fx-CG50 «Calcoli finanziari» (con 1-29, 1-32, 1-37, 8-48…8-50, 8-53,
8-65, 10-17, 11-4) e passa da Base ad **Available**: menu a due schermate,
SET UP (Payment, Date Mode, Periods/YR., Graph Color, più Label, Background e
Fade I/O di Graph), nove pagine — Simple Interest (365/360), Compound Interest,
Cash Flow con List n e ▶LIST, Amortization, Conversion, **Cost/Sel/Margin**,
Days Calculation con «Input a Date» e l'anno di 360 giorni, **Depreciation**
(SL, FP, SYD, DB con TABLE) e **Bond** (PRC, INT, CST, YLD, MEMO con le date
delle cedole, Annual/Semi) — con la schermata del risultato, **GRAPH** con
TRACE e FORMAT, le funzioni di **OPTN › FINANCE** e i comandi di SET UP in
Run-Matrix e Program, VARS › FINANCE, la striscia di eActivity, la voce FINANCE
di MEMORY, `.pcfin` e sezione `0x010B` versione 2.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.28.0.md](ANALISI_FONTI_v1.28.0.md) (esempi del manuale
X1–X9, voci FN-01…FN-105, decisioni Q1–Q21, differenze D1–D9, voci da
confermare V1–V5). Guida: [FINANCIAL.md](../FINANCIAL.md). Il **Raspberry Pi
Pico 2 W resta congelato**: Financial non è nella sua immagine, identica alla
v1.27.0 salvo la versione (§8). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.28.0.md](../HARDWARE_TEST_v1.28.0.md) (HW-485…HW-506).

## 1. Fonti e Git

Fonte: la **Guida dell'utilizzatore fx-CG50 in italiano** (software 3.00),
letta dalla storia di git (`b527364`) solo nello spazio temporaneo della
sessione, mai ricommittata: capitolo 7 per intero (PDF 274–293, testo e
schermate), 8-48…8-50, 8-53, 8-56, 8-65, 1-29, 1-32, 1-37, 10-17, 11-4, 13-6,
α-1 e α-12. Il **manuale inglese v3.60 non si è potuto scaricare** (il sito di
Casio Education risponde 403 ai client automatici): le cinque voci che andavano
controllate lì (I% di FP, SYDₙ₊₁, regola di fine mese delle cedole, messaggio
degli errori interni, testi del TRACE) seguono il manuale italiano e una scelta
scritta (V1–V5 dell'analisi) e hanno una prova sulla calcolatrice
(HW-489, HW-496, HW-497, HW-499, HW-503). Riferimenti numerici indipendenti:
**numpy-financial 1.1.0** e **QuantLib 1.44** (installati con pip nella
sessione).

Branch `claude/bold-planck-gk3piw`, base `main` = `800b325` (merge della PR
#11, v1.27.0). Un commit per fase:

| Fase | Commit | Contenuto |
|---|---|---|
| 0 | `79b1932` | CONTINUE.md e ROADMAP allineati (v1.27.0 unita, tag non pubblicato); build di riferimento della v1.27.0 in `/home/user/ref127` |
| 1 | `a4b3876` | `ANALISI_FONTI_v1.28.0.md` |
| 2 | `4d5aa6b` | nucleo `fx::fin`, `calc_library` sopra il nucleo, `financial_test`, `tests/financial_reference.py` |
| 3 | `779d2b4` | controller, integrazioni, registro Available, `financial_flow_test` |
| 4 | `232835f` | cancello: E1–E3, `fuzz_financial`, simulatore 376–398, schermate rifatte |
| 5 | (questo) | `VERSION` 1.28.0, schermata 295, documentazione |

## 2. Che cosa cambia

| Modulo | v1.27.0 | v1.28.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo | stato di sei pagine sopra le funzioni di `calc_library` | `fx::fin` riscritto: calendario (1/1/1901–31/12/2099, giorno della settimana, testo «01M01D1997Y(WED)», 360 giorni con le quattro regole, d1±D), SET UP, Simple 365/360, TVM con BGN/END e I% con Newton e bisezione di ripiego, NPV/NFV/IRR/PBP, ammortamento con il segno di PMT e I%', Conversion, Cost/Sell/Margin, Depreciation SL/FP/SYD/DB con la tabella e I% di FP, Bond (cedole all'indietro con la regola di fine mese, N, A, B, D 365/360, PRC, INT, CST, YLD), `compute` (risultato di ogni F-tasto), `graph` (segni, TRACE, V-Window automatica), sezione e file v1 → v2 | `include/financial.hpp`, `src/financial.cpp` |
| Motore unico | — | sulla Plus le funzioni finanziarie di `calc_library` chiamano il nucleo (ramo `#else`: quelle della v1.16.0) | `src/calc_library.cpp` |
| Run-Matrix | OPTN › TVM a un livello, VARS › TVM, `Cmpd_…` con sei argomenti | OPTN › **FINANCE** a due livelli (con BOND), VARS › **FINANCE**, `Cmpd_…` con P/Y e C/Y facoltativi che salvano argomenti e risultato nelle variabili, Smpl_/Days_Prd con Date Mode, Amt_/Cmpd_ con Payment, **Bond_PRC** (lista {PRC, INT, CST}) e **Bond_YLD**, comandi **DateMode365/360, PmtBgn/PmtEnd, PeriodsAnnual/PeriodsSemi** (anche nel CATALOG), `MaxCallArguments` 9 | `src/expression.cpp`, `include/expression.hpp` (`ServiceResolver::financeSetup/storeTvm`), `src/workspace.cpp`, `src/graph_commands.cpp`, `src/apps/run_matrix_app.cpp` |
| Program | FX-08 (TVM, NPV…) | in più `cost`, `sell`, `margin`, `bondPrc`, `bondYld` nei quattro linguaggi (`Host::financeSetup`), i comandi con `command`, le funzioni del manuale con `calc` | `src/program_fx.cpp`, `include/program.hpp` |
| Controller | modulo Base (sei pagine, risultato sotto il modulo) | menu a due schermate, SET UP, nove pagine con il risultato, TABLE, MEMO con le date delle cedole, GRAPH con TRACE e FORMAT, editor della lista, «Input a Date», OPTN →Ans; `FinancialApp::Probe` | `src/apps/financial_app.cpp`, `include/apps.hpp` |
| Integrazioni | striscia «Financial» che apre Compound | la striscia riapre il risultato dell'ultimo calcolo; voce FINANCE in MEMORY; `.pcfin` versione 2 | `src/apps/memory_app.cpp`, `src/typed_files.cpp` |
| Registro | Financial Base | Financial **Available** (GraphCore, Files; dati Lists, Graph, Strings, Financial) | `src/app_registry.cpp` |
| Record | sezione `0x010B` v1 | **v2** (la v1 si legge; i suoi flussi vanno in List 1 se è vuota) | `src/workspace_sections.cpp`, [STORAGE.md](../STORAGE.md) |

Ogni modifica a un file comune è dietro `FXAI_MODE_FINANCIAL` con il codice
della v1.27.0 nel ramo `#else`.

## 3. Copertura FN-01…FN-105

| Voci | Che cosa | Test |
|---|---|---|
| FN-01…FN-10 | menu, SET UP, indicatori, sezione | `financial_flow_test`, `financial_test` |
| FN-11…FN-17 | grafici: GRAPH, etichette, TRACE, FORMAT, niente Zoom/V-Window, sfondo, EXIT | `financial_test`, `financial_flow_test` |
| FN-18…FN-32 | Simple e Compound (formule, I% = 0, tasso per periodo, I%, risultato, AMORTZN, grafico, casi senza soluzione) | `financial_test` (numpy-financial), `financial_flow_test` |
| FN-33…FN-49 | Cash Flow e Amortization | `financial_test` (numpy-financial), `financial_flow_test` |
| FN-50…FN-63 | Conversion, Cost/Sel/Margin, Days (365, 360 con QuantLib `Thirty360(USA)`, d1±D, campo) | `financial_test`, `financial_flow_test` |
| FN-64…FN-74 | Depreciation (SL, FP con I%, SYD, DB, anno n+1, TABLE, GRAPH, errori) | `financial_test`, `financial_flow_test` |
| FN-75…FN-87 | Bond (cedole, 365/360, PRC breve e lungo con QuantLib, INT/CST, YLD, MEMO, CPD, grafico, errori) | `financial_test`, `financial_flow_test` |
| FN-88…FN-98 | OPTN › FINANCE, funzioni con Date Mode/Payment/Periods, Cmpd_ nelle variabili, Bond_, comandi, CATALOG, VARS, libreria fx | `financial_test`, `financial_flow_test` |
| FN-99…FN-105 | striscia, MEMORY, `.pcfin` e sezione v2, errori, registro, Pico 2 W | `financial_flow_test`, `financial_test`, `base_flow_test`, `workspace_v117_test`, `architecture_test`, `fuzz_*` |

**105/105** voci fatte; le 124 citazioni di casi nella colonna dei test
dell'analisi corrispondono tutte a una funzione dei sorgenti dei test
(controllato con uno script). Esempi stampati nel manuale: X1, X2, X6, X9
con gli ingressi del manuale, X3, X4, X5 con gli ingressi ricostruiti (detto
nei test); X7 e X8 non ricostruibili (analisi §1.1).

## 4. Decisioni prese durante lo sviluppo

Dopo Q1–Q21 dell'analisi (§5).

| # | Decisione |
|---|---|
| Q22 | F6 del menu mostra **▶** (il font della PicoCalc non ha ▷, come nelle altre barre di più pagine): D10 |
| Q23 | Un campo non toccato **tiene il valore pieno**: il campo mostra 10 cifre e rileggerlo perdeva precisione (YLD dopo PRC tornava 2.456148577 invece di 2.456148579) |
| Q24 | Label, Background e Fade I/O sono quelli di Graph (Q6): Label iniziale **Off** come in Graph; le schermate del manuale con CASH/TIME hanno Label On |
| Q25 | I valori calcolati di Cost/Sel/Margin, FP › I% e Bond (PRC dopo F1, YLD dopo F2) vanno nel campo, come quelli di Compound |
| Q26 | La tolleranza dei metodi iterativi è relativa ai **termini dell'equazione nel punto trovato** (|PV| + |α·PMT| + |β·FV|; Σ|CFₖ|(1+i)⁻ᵏ; rimborso e cedole scontati), non alla somma dei dati (E3) |
| Q27 | IRR richiede flussi di segno diverso (E1) |
| D10 | ▶ al posto di ▷ (Q22) |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | nucleo, IRR e I% (`fuzz_financial`) | la tolleranza aveva un minimo fisso di 1E−309: con flussi denormali (1E−321) o di un solo segno ogni tasso era «radice» | niente minimo; IRR solo con flussi di segno diverso; termini tutti nulli = nessuna radice | `financial_test` `cashIrrDegenerate`, fixture `tests/fixtures/fuzz/fuzz_financial_irr_{1,2}.bin` |
| E2 | nucleo, grafico (`fuzz_financial`) | Amortization con n grande e tasso alto: saldi oltre il `double`, segni e V-Window infiniti | i valori del grafico oltre 1E100 danno «Math ERROR» | `financial_test` `amortGraphOverflow`, fixture `fuzz_financial_graph_{1,2}.bin` |
| E3 | nucleo, I%, IRR, YLD (`fuzz_financial`) | la tolleranza era relativa alla somma dei dati: con FV enorme o PV = PMT = 0 si accettava un tasso lontano dalla radice | tolleranza relativa ai termini nel punto (Q26) | `financial_test` `compoundRateTolerance`, fixture `fuzz_financial_tol_{1,2}.bin` |
| E4 | `fuzz_financial` (harness) | valori NaN negli stati (NaN ≠ NaN) e controlli dei residui sulla scala dei dati vicino a −100 % per periodo, dove le equazioni sono mal condizionate | l'harness genera solo valori finiti e controlla i residui sui termini (come il nucleo dopo E3); con la base del tasso sotto 0,01 la conversione I% ↔ i non si controlla | fixture `fuzz_financial_nan_1.bin`, `fuzz_financial_rate_{1,2}.bin` |
| E6 | `tests/financial_reference.py` (CI della PR #12) | il file `.inc` generato dipendeva dall'ambiente: l'IRR usava `numpy.roots` solo se numpy era installato (qui sì, nella CI no) e `sum()` dei float dà risultati diversi dalla 3.12 (somma compensata), quindi `financial_reference_py` falliva nella CI | IRR sempre per bisezione in Python puro (numpy solo nei confronti, con un controllo in più contro la radice del polinomio) e somme da sinistra a destra; il `.inc` è lo stesso con Python 3.11, 3.12 e 3.13, con e senza numpy | CTest `financial_reference_py`, `financial_test` |
| E5 | test (sviluppo) | attese sbagliate nei test scritti a mano (I% di FP, date delle cedole con d1 prima della cedola di febbraio) | corrette le attese dopo il controllo con il riferimento | `financial_test`, `financial_flow_test` |

## 6. Tempi

Sul PC (profilo Plus, `RelWithDebInfo`) `financial_test` (67 casi, con
centinaia di risoluzioni iterative) gira in 0,1 s e `financial_flow_test` (60
casi con i tasti veri e i ridisegni) in circa 2 s. Newton converge in pochi
passi; la bisezione di ripiego valuta al più ~600 volte la funzione (griglia di
401 punti e 200 dimezzamenti): sotto 1 ms anche con 390 cedole. Sul Cortex-M33
i tempi sono da misurare (HW-490).

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **102/102** (84 suite `*_test` con 92 281 controlli: `financial_test` 67 casi e 358 controlli, `financial_flow_test` 60 casi e 254 controlli, `architecture_test` 3 965), `financial_reference_py` |
| CTest Pico 2 W | **55/55** (`architecture_test` 2 697: un controllo in meno perché l'`#include "financial.hpp"` di `workspace.hpp`, inattivo sul Pico 2 W, ora è riconosciuto come tale con il flag `FXAI_MODE_FINANCIAL`; gli altri 2 697 controlli sono gli stessi della v1.27.0) |
| ASan + UBSan, TSan | Plus 102/102, Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto nel log (sul codice finale, dopo E1–E3) |
| Riferimento Python | `tests/financial_reference.py --check` (CTest `financial_reference_py`): 79 casi (TVM, flussi, ammortamento, Simple, giorni, d1+D, Depreciation, I% di FP, Bond, Conversion, Cost) in `tests/financial_reference_cases.inc`; confronti riusciti con **numpy-financial** (fv, pv, pmt, nper, rate, npv, irr, ipmt/ppmt) e **QuantLib** (Thirty360 USA, `Schedule` all'indietro con fine mese, prezzo secco e rendimento di 4 titoli con ActualActual ISMA e Thirty360) |
| Fuzzing (≥ 300 s, senza artefatti) | **`fuzz_financial`** nuovo (sezione e file, date, calcoli con ingressi estremi, metodi iterativi): primi giri E1–E4 (§5), poi 1 783 390 esecuzioni in 328 s; `fuzz_modes` 444 984 (333 s), `fuzz_ui` 16 372 (334 s), `fuzz_workspace` 1 970 816 (328 s), `fuzz_typedfile` 105 943 214 (330 s), `fuzz_eactivity` 1 600 (317 s), tutti sul codice finale |
| Simulatore Plus | **382 identiche** a `docs/screenshots`: 352 identiche alla v1.27.0, **23 nuove** (376–398, `tests/sim/financial_v128.txt`), 7 rifatte per un cambiamento voluto (105 e 351 MEMORY con FINANCE; 128 e 172 menu senza il triangolo di Financial; 139–140 Financial alla parità con `base_v117.txt` adattato; 295 la versione 1.28.0); PNG compressi senza perdita |
| Simulatore Pico 2 W | le 381 schermate di tutti gli script, simulatori compilati da `800b325` e da questo codice: **tutte identiche** con `VERSION` 1.27.0; con 1.28.0 la 295 cambia solo nella cifra della versione (riquadro di 10 × 16 pixel) |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 081 280 B** (`__flash_binary_end` = `0x103E4680`), +52 148 B sulla v1.27.0 (4 029 132 B); UF2 8 163 328 B, SHA-256 `121eff91…` | **1 957 784 B**, come la v1.27.0; UF2 3 916 288 B, SHA-256 `388ac8d4…` |
| Budget del 90 % (14 141 030 B) | restano **10 059 750 B** | — (partizione di 2 MB, invariata) |
| Righe informative | oltre 0x3E0000: il controllo in sola lettura del record della v1.8.0 **non è più attivo** (non un errore, annunciato dalla v1.24.0: da ≤ v1.22.1 si passa prima dalla v1.23.0); il controllo del superblocco LittleFS della v1.22.1 resta attivo per altri 117 120 B | — |
| RAM statica | 317 280 B, +120 B (lo stato di Financial nel Workspace) | invariata (307 404 B) |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; i più grandi nuovi `fillPage` 920 B, `FinancialApp::key` 888 B, `fin::decode` 600 B | invariati |
| Moduli | `financial.cpp.o` 49 405 B, `expression.cpp.o` +4 149 B, `program_fx.cpp.o` +2 646 B, `run_matrix_app.cpp.o` +1 230 B | — |
| Confronto con la v1.27.0 | — | con `VERSION` 1.27.0 **identico byte per byte** (SHA-256 dell'UF2 `b99a1a79…`, lo stesso della build di riferimento); con 1.28.0 **5 byte** diversi: la cifra «7» → «8» nelle quattro stringhe della versione e un byte della data di compilazione (la build di riferimento è del giorno prima: «Dec 6» → «Dec 7»); **6 119 simboli agli stessi indirizzi** |
| Warning del compilatore | nessuno | nessuno |

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 105/105 |
| Test su entrambi i profili | Plus 102/102, Pico 2 W 55/55 |
| Con i sanitizer (ASan/UBSan e TSan) | Plus 102/102, Pico 2 W 55/55, nessun rapporto |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 376 | sì, con 7 rifatte per un cambiamento voluto |
| Plus sotto il 90 % della partizione | sì: 4 081 280 B su 14 141 030 B |
| Pico 2 W congelato (immagine, schermate, `architecture_test` verde con le 23 modalità) | sì |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-485…HW-506 da fare) |

## 10. Non fatto

- Prove su hardware (HW-485…HW-506): nessuna; in particolare i confronti con
  una fx-CG50 delle voci V1–V5 (HW-489, HW-496, HW-497, HW-499, HW-503) e i
  tempi sul Cortex-M33 (HW-490).
- Manuale inglese v3.60: non consultato (non scaricabile da questo ambiente).
- Esempi del manuale con gli ingressi non stampati (X7 PRC=−101.5545715 con
  RDV/CPN/YLD ignoti, X8 I%=6.170664177, NPV=9610.156175, PRN=−525.2603348):
  non verificabili.
- Lo scambio con la fx-CG50 (`FINANCE.g3m`): formati propri del progetto (D3).
- PR verso `main`, tag e release `v1.28.0`: in attesa della conferma del
  proprietario.
