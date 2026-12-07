# Analisi delle fonti — v1.28.0: Financial alla parità

Scritto **prima** del codice della v1.28.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Financial** dalla Base della v1.17.0 alla
parità completa con il capitolo 7 «Calcoli finanziari» della fx-CG50, così
la modalità passa ad **Available** (niente triangolo ambra, campo `missing`
vuoto).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.27.0
salvo i byte della versione, stessi simboli agli stessi indirizzi, schermate
degli script della v1.27.0 identiche, `architecture_test` verde con le 23
modalità. Ogni modifica ai file comuni (`calc_library.cpp`, `expression.cpp`,
`graph_commands.cpp`, `run_matrix_app.cpp`, `workspace.hpp`…) è dietro
`FXAI_MODE_FINANCIAL` con il codice di prima nel ramo `#else`, oppure in file
compilati solo per la Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi, dei menu e dei messaggi e alle formule, che sono matematica e sono
riscritte e verificate in modo indipendente); un test per voce; Available
solo con la tabella completa; nessun «TESTED ON HARDWARE» senza prova
fisica; schermate nuove dalla **376**; prove su hardware dalla **HW-485**.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `800b325` (v1.27.0, merge della PR #11) | punto di partenza; build di riferimento delle due schede in `/home/user/ref127` (fase 0): Plus 4 029 132 B, Pico 2 W 1 957 784 B |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/FINANCIAL.md (Base), ANALISI_FONTI/SVILUPPO v1.24.0…v1.27.0 (modello Base → Available) | regole, struttura, numeri del cancello precedente |
| 3 | `include/financial.hpp`, `src/financial.cpp` (stato, sezione `0x010B` v1 con `FXAI_MODE_CODEC(fin…)`, `.pcfin` v1 `PCFN`), `src/apps/financial_app.cpp` (menu di sei pagine, modulo, F6 →Ans, SET UP che alterna BGN/END), funzioni di OPTN › TVM in `src/calc_library.cpp` (`smplSI`…`daysPrd`, `cmpdSolve`, `amortizationAt`), nomi in `src/expression.cpp` e `calc_library.cpp`, menu OPTN › TVM e VARS › TVM in `src/apps/run_matrix_app.cpp`, libreria `fx` di Program (FX-08 in `src/program_fx.cpp`) | la Base da portare alla parità; un solo motore finanziario |
| 4 | **Guida dell'utilizzatore fx-CG50, software 3.00, italiano** (`fx-CG50_Soft_IT.pdf`, 623 pagine), tolta dall'albero dal proprietario per il diritto d'autore (commit `af59b99`), letta dalla storia di git (`b527364`) nello spazio temporaneo, **mai ricommittata**. Testo con `pdftotext -layout`, schermate con `pdftoppm` | **capitolo 7 per intero** (7-1…7-20 = PDF 274–293, formule comprese); 1-29 (OPTN › FINANCE, PDF 36), 1-32 (VARS › FINANCE, PDF 39), 1-37 (voci di SET UP Payment, Date Mode, Periods/YR., Graph Color, PDF 44); 8-48…8-50 (comandi e funzioni nei programmi, PDF 341–343); 8-53 (menu OPTN › FINANCE dei programmi, PDF 346); 8-56 (SET UP › DATE, PMT, PERIODS dei programmi, PDF 349); 8-65 (comandi nel CATALOG, PDF 358); 10-17 (striscia «Financial» di eActivity, PDF 413); 11-4 (voce FINANCE del Memory Manager, PDF 423); 13-6 (FINANCE.g3m nel trasferimento, PDF 446); α-1 e α-12 (tabella degli errori, PDF 549 e 564) |
| 5 | Manuale inglese **v3.60** (`fx-CG50_Soft_v360_EN.pdf`) | **non scaricabile** da questo ambiente (education.casio.co.uk risponde 403 ai client automatici, anche dal redirect di calculators.casio.co.uk): le voci dubbie che andavano controllate sul manuale inglese sono segnate **«(V)»** nella tabella e raccolte in §10; si controllano sulla calcolatrice nelle prove HW-485… |
| 6 | Riferimenti numerici indipendenti: **numpy-financial 1.1.0** (`npf.pv`, `fv`, `pmt`, `nper`, `rate`, `npv`, `irr`, `ipmt`, `ppmt`) e **QuantLib 1.44** (`FixedRateBond`, `BondFunctions.cleanPrice`/`yield` con `ActualActual(ISMA)` e `Thirty360(USA)`); calendario con `datetime` di Python | confronto del riferimento Python `tests/financial_reference.py` (formule scritte dal manuale) |

Lettura dei tasti negli esempi del manuale: nell'estrazione del testo `m` =
MENU, `!` = SHIFT, `J` = EXIT, `w` = EXE, `K` = OPTN, `h` = 7, `d` = 3, `a`
= 0, `f` = 5; le cifre si leggono anche dalle immagini dei tasti (7-20:
`Smpl_SI(730,5,300)` = −30, `Smpl_SFV(730,5,300)` = −330).

### 1.1 Esempi numerici del capitolo 7

| # | Pagina | Esempio (ingressi → risultato stampato) | Ingressi | Test |
|---|---|---|---|---|
| X1 | 7-20 | `Smpl_SI(730,5,300)` = **−30**, `Smpl_SFV(730,5,300)` = **−330** (Date Mode 365) | stampati | `financial_test` `manualSimpleFunctions` |
| X2 | 7-16, 7-17 | schermata di Depreciation n=5, I%=25, PV=12000, FV=0, j=1, Y−1=12 → **SYD=4000**; tabella j=1…4: SYD 4000, 3200, 2400, 1600; RDV 8000, 4800, 2400, 800 | stampati (schermata 7-16) | `financial_test` `manualDepreciationSyd` |
| X3 | 7-12 | Conversion: **EFF=12.550881** | non stampati; n=4, I%=12 è l'unica coppia «tonda» (1,03⁴ − 1) | `financial_test` `manualConversion` (ingressi ricostruiti, detto nel test) |
| X4 | 7-13 | Cost/Sel/Margin: **Cst=1700** | non stampati; Sel=2000, Mrg=15 dà 1700 | `financial_test` `manualCost` (ingressi ricostruiti) |
| X5 | 7-3 | Simple Interest: **SI=26.81506849** | non stampati; n=90, I%=7.25, PV=−1500 dà 26.8150684931… | `financial_test` `manualSimpleScreen` (ingressi ricostruiti) |
| X6 | 7-19, 7-20 | Bond MEMO: **PRD=1095, N=3, A=0, B=365, D=365** (Annual, 365); EXE: **CPD=01M01D2012Y(SUN)** | date ricostruite: d2 = 1/1/2012 (prima CPD), d1 = 1/1/2009 (PRD 1095, A=0) | `financial_test` `manualBondMemo` |
| X7 | 7-19 | Bond: **PRC=−101.5545715, INT=0, CST=−101.5545715** | RDV, CPN, YLD non stampati e **non ricostruibili** (per ogni cedola c'è un rendimento; nessuna coppia tonda con RDV=100) | si verifica solo INT = 0 e CST = PRC con le date di X6 (`manualBondMemo`) |
| X8 | 7-6, 7-8, 7-11 | I%=6.170664177, NPV=9610.156175, PRN=−525.2603348 | **non stampati e non ricostruibili** (troppi ingressi liberi) | nessuno; detto qui |
| X9 | 7-14 | Days: d1 = d2 = 01M01D1997Y(**WED**), D=1 (valori iniziali) | stampati | `financial_test` `manualDaysDefaults` (1/1/1997 è mercoledì) |

## 2. Che cosa dice il manuale (riassunto con parole nostre)

- **Menu** (7-1): due schermate numerate «Financial(1/2)» e «Financial(2/2)»;
  la prima F1 SIMPLE, F2 COMPND, F3 CASH, F4 AMORTZN, F5 CONVERT, F6 ▷; la
  seconda F1 COST, F2 DAYS, F3 DEPREC, F4 BOND, F6 ▷ (si torna alla prima).
- **SET UP** (7-2, 1-37): Payment BEGIN/**END**; Date Mode **365**/360;
  Periods/YR. **Annual**/Semi; Graph Color Black/**Blue**/Red/Magenta/Green/
  Cyan/Yellow (sottolineato = iniziale). Nelle schermate, la barra di stato
  mostra «→End» (Compound, Amortization), «365» (Simple, Days) e «Annu 365»
  (Bond).
- **Grafici** (7-2): F6 GRAPH dopo un calcolo; SHIFT F1 TRACE (◀ ▶); SHIFT 5
  FORMAT (colore, che diventa Graph Color); niente Zoom, Scroll, Sketch, né
  V-Window; Axes, Grid, Dual Screen disattivate; con Label On le scritte
  «CASH» (verticale) e «TIME» (orizzontale); Background e Fade I/O come in
  Graph.
- **Pagine**: inserimento → F-tasto del calcolo → schermata del risultato
  con F1 REPEAT (e, secondo la pagina, AMORTZN/COMPND, TABLE, MEMO, F6
  GRAPH); EXIT dal grafico torna all'inserimento. «Si verifica un errore se
  i parametri non sono configurati correttamente».
- **Simple Interest** (7-3/7-4): n giorni, I%, PV; SI' = n/365·PV·i (o /360),
  SI = −SI', SFV = −(PV + SI'); TRACE PV → SI → SFV.
- **Compound Interest** (7-4…7-6): n, I%, PV, PMT, FV, P/Y=12, C/Y=12; α, β,
  S (Payment), i da I% con P/Y e C/Y; I% con il metodo di Newton; F6
  AMORTZN.
- **Cash Flow** (7-7/7-8): I%, Csh=List n; NPV (n fino a 254), NFV = NPV·(1+i)ⁿ,
  IRR (NPV = 0), PBP con l'interpolazione tra NPVₙ ≤ 0 e NPVₙ₊₁ ≥ 0; F5
  ▶LIST (immette i dati nella lista), F6 LIST (sceglie la lista).
- **Amortization** (7-9…7-11): PM1, PM2, n, I%, PV, PMT, FV, P/Y, C/Y; INT,
  PRN, BAL con il segno di PMT; End: BAL₀ = PV; Begin: INT₁ = 0, PRN₁ = PMT;
  I%' con C/Y e P/Y; TRACE: INT e PRN per n = 1, 2, …; F6 COMPND.
- **Conversion** (7-12): n, I%; ▶EFF, ▶APR.
- **Cost/Sel/Margin** (7-13): Cst, Sel, Mrg; COST, SELL, MARGIN.
- **Days** (7-14/7-15): d1, d2 («01M01D1997Y(WED)»), D; finestra «Input a
  Date» con mese, giorno e anno; PRD, d1+D, d1−D; con 360 giorni d1±D
  danno errore; regole dei 360 giorni (fine febbraio, 30 e 31); intervallo
  1/1/1901–31/12/2099.
- **Depreciation** (7-15…7-17): n, I%, PV, FV, j, Y−1; SL, FP (FP e I%),
  SYD, DB; anno n+1 se Y−1 ≠ 12; TABLE e GRAPH.
- **Bond** (7-17…7-20): d1, d2, RDV, CPN, PRC, YLD; Periods/YR. e Date
  Mode; PRC (con INT e CST), YLD (Newton); MEMO (PRD, N, A, B, D; EXE: CPD
  dall'anno del rimborso all'anno dell'acquisto, solo con 365); intervallo
  1/1/1902–31/12/2097.
- **Funzioni** (7-20, 8-48…8-50, 8-53, 8-65): OPTN › FINANCE con SIMPLE,
  COMPND, CASH, AMORTZN, CONVERT, COST, DAYS, BOND; Smpl_SI/SFV, Cmpd_n/I%/
  PV/PMT/FV (P/Y, C/Y omessi = 12; argomenti e risultato nelle variabili),
  Cash_NPV/IRR/PBP/NFV, Amt_BAL/INT/PRN/ΣINT/ΣPRN, Cnvt_EFF/APR, Cost/Sell/
  Margin, Days_Prd, Bond_PRC (lista {PRC, INT, CST}) e Bond_YLD; comandi
  DateMode365/360, PmtBgn/PmtEnd, PeriodsAnnual/PeriodsSemi; **nessuna
  funzione di Depreciation**.
- **Variabili** (1-32): VARS › FINANCE n, I%, PV, PMT, FV, P/Y, C/Y.
- **Integrazioni**: striscia «Financial» (10-17, «dati della schermata di
  soluzione»); FINANCE nel Memory Manager (11-4); FINANCE.g3m (13-6).
- **Errori** (α-1, α-12): Ma ERROR (fuori intervallo, divisione per zero),
  Argument ERROR, Syntax ERROR; in α-12 l'errore matematico interno di un
  calcolo di Financial è elencato sotto «Invalid setting» (Q16).

## 3. Stato nella v1.27.0 (Base della v1.17.0)

Menu di **sei** pagine in un'unica lista (manca la seconda schermata con
Cost, Depreciation, Bond); SHIFT MENU alterna solo BGN/END; nessun grafico,
nessun TRACE, nessuna schermata del risultato (il risultato è una riga sotto
il modulo, F6 →Ans); Simple e Days solo con 365 giorni (Days nel campo
1902–2097, il manuale dice 1901–2099); Days solo PRD; Cash con la lista
scritta nel campo; Amortization senza n e FV; IRR e I% con il solo Newton;
`amortization` con l'interesse = −BAL·i (non con il segno di PMT); OPTN ›
TVM a un livello senza Bond; `Cmpd_…` con sei argomenti obbligatori e senza
le variabili; nessun comando di SET UP nei programmi; striscia «Financial»
che apre Compound; nessuna voce FINANCE in MEMORY.

## 4. Tabella di parità FN-01…FN-99

Stato nella v1.27.0: **F** fatto, **P** parziale, **M** manca. Test:
`financial_test` è il nucleo puro (fase 2, con il riferimento Python
`tests/financial_reference.py --check`), `financial_flow_test` il controller
con i tasti veri (fase 3). Un caso per voce. «(V)» = da controllare sul
manuale inglese e sulla calcolatrice (§10).

### 4.1 Menu, SET UP, barra di stato

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-01 | 7-1 | Schermata **Financial(1/2)**: righe «F1:Simple Interest»…«F5:Conversion», «F6:Next Page»; F-tasti SIMPLE, COMPND, CASH, AMORTZN, CONVERT, ▷ | P | `financial_flow_test` `menuPage1` |
| FN-02 | 7-1 | Schermata **Financial(2/2)**: «F1:Cost/Sel/Margin», «F2:Days Calculation», «F3:Depreciation», «F4:Bond Calculation», «F6:Next Page»; F-tasti COST, DAYS, DEPREC, BOND, ▷; ▷ torna alla prima | M | `financial_flow_test` `menuPage2` |
| FN-03 | 7-1 | Dal menu: F-tasti della pagina, anche ↑/↓ + EXE e le cifre 1–4/1–5 (Q1); EXIT esce dalla modalità; OPTN FILE (OPEN, SAVE·AS) resta | P | `financial_flow_test` `menuKeys` |
| FN-04 | 7-2, 1-37 | **SHIFT MENU SET UP** come lista di voci con il valore e i F-tasti delle scelte: **Payment** BEGIN/**END** | P (alterna e basta) | `financial_flow_test` `setupPayment` |
| FN-05 | 7-2 | **Date Mode** **365**/360 | M | `financial_flow_test` `setupDateMode` |
| FN-06 | 7-2 | **Periods/YR.** **Annual**/Semi | M | `financial_flow_test` `setupPeriods` |
| FN-07 | 7-2 | **Graph Color** Black/**Blue**/Red/Magenta/Green/Cyan/Yellow | M | `financial_flow_test` `setupGraphColor` |
| FN-08 | 7-2 | Voci di SET UP condivise del grafico: **Label** (CASH/TIME), **Background** (immagine `.pcpict`) con Fade I/O; Axes, Grid, Dual Screen non hanno effetto in Financial (Q6) | M | `financial_flow_test` `setupGraphItems` |
| FN-09 | 7-3, 7-5, 7-18 | Indicatori nella testata: «→End»/«→Bgn» su Compound e Amortization, «365»/«360» su Simple e Days, «Annu»/«Semi» + «365»/«360» su Bond (Q2) | M | `financial_flow_test` `headerIndicators` |
| FN-10 | 7-1 | Le impostazioni e i valori di ogni pagina restano nella sezione del record (uscendo e rientrando, spegnendo) | P | `financial_test` `sectionRoundTrip` |

### 4.2 Grafici (comuni)

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-11 | 7-2 | **F6 GRAPH** dalla schermata del risultato di Simple, Compound, Cash, Amortization, Depreciation, Bond; V-Window **automatica** (nessuna operazione di V-Window, Q5) | M | `financial_test` `graphWindowAuto`; `financial_flow_test` `graphFromResult` |
| FN-12 | 7-2 | Etichette «CASH» sull'asse verticale e «TIME» su quello orizzontale con Label On, nulla con Label Off | M | `financial_flow_test` `graphLabels` |
| FN-13 | 7-2 | **SHIFT F1 TRACE**: ▶ valore seguente, ◀ precedente (ciclico, Q7); il valore in fondo allo schermo; EXIT chiude TRACE | M | `financial_flow_test` `traceCycle` |
| FN-14 | 7-2 | **SHIFT 5 FORMAT**: dialogo del colore; la scelta diventa Graph Color del SET UP | M | `financial_flow_test` `formatColor` |
| FN-15 | 7-2 | Zoom, Scroll, Sketch, V-Window non disponibili: SHIFT F2/F3/F4, le frecce senza TRACE e OPTN non fanno nulla sul grafico | M | `financial_flow_test` `graphNoZoom` |
| FN-16 | 7-2 | Immagine di sfondo (Background del SET UP) dietro al grafico, con la luminosità Fade I/O | M | `financial_flow_test` `graphBackground` |
| FN-17 | 7-4 | **EXIT** dal grafico torna alla schermata d'inserimento dei parametri (non al risultato) | M | `financial_flow_test` `graphExitToInput` |

### 4.3 Simple Interest

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-18 | 7-3 | Schermata «Simple Interest» n, I%, PV (iniziali 0); **F1 SI, F2 SFV** | P | `financial_flow_test` `simpleScreen` |
| FN-19 | 7-3 | Formula con l'anno di **365** giorni: SI' = n/365·PV·I%/100, SI = −SI', SFV = −(PV + SI') | F | `financial_test` `simple365` |
| FN-20 | 7-3 | Formula con l'anno di **360** giorni | M | `financial_test` `simple360` |
| FN-21 | 7-3 | Schermata del risultato «SI=…»/«SFV=…» con **F1 REPEAT** e **F6 GRAPH**; REPEAT torna ai parametri con il cursore dove era | M | `financial_flow_test` `simpleResult` |
| FN-22 | 7-4 | Grafico (barre PV, SFV; SI segnato) e TRACE **PV → SI → SFV**, ◀ in senso inverso | M | `financial_test` `simpleGraph`; `financial_flow_test` `simpleTrace` |
| FN-23 | 7-3 | Parametri non validi (espressione non numerica, risultato non finito) → errore, niente risultato | P | `financial_flow_test` `simpleErrors` |

### 4.4 Compound Interest

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-24 | 7-5 | Schermata «Compound Interest» n, I%, PV, PMT, FV, P/Y, C/Y (iniziali 0 e P/Y=C/Y=12), le variabili di VARS › FINANCE; ↓ scorre fino a C/Y; **F1 n, F2 I%, F3 PV, F4 PMT, F5 FV, F6 AMORTZN** | P | `financial_flow_test` `compoundScreen` |
| FN-25 | 7-4 | PV, PMT, FV, n con **I% ≠ 0**: α = (1 + iS)(1 − β)/i, β = (1 + i)⁻ⁿ, S = 0 (End) / 1 (Begin) | F | `financial_test` `compoundSolveEnd`, `compoundSolveBegin` (numpy-financial) |
| FN-26 | 7-4 | Formule con **I% = 0** (PV = −(PMT·n + FV), PMT = −(PV + FV)/n, FV = −(PMT·n + PV), n = −(PV + FV)/PMT) | F | `financial_test` `compoundZeroRate` |
| FN-27 | 7-4 | Tasso per periodo: i = I%/100 con P/Y = C/Y = 1, altrimenti (1 + I%/(100·C/Y))^(C/Y / P/Y) − 1; I% dal tasso con la formula inversa (Q3: P/Y = C/Y ≠ 1) | P | `financial_test` `compoundPeriodRate` |
| FN-28 | 7-5 | **I%** con il metodo di Newton e la bisezione di ripiego (Q9); con l'esempio stampato non ricostruibile (X8) si verifica contro `npf.rate` | P | `financial_test` `compoundRate` |
| FN-29 | 7-6 | Schermata del risultato «I%=…» con **F1 REPEAT, F4 AMORTZN, F6 GRAPH**; il valore risolto entra nella variabile e nel campo (REPEAT lo mostra) | P | `financial_flow_test` `compoundResult` |
| FN-30 | 7-5 | **F6 AMORTZN** dall'inserimento e F4 dal risultato aprono Amortization con le stesse variabili | M | `financial_flow_test` `compoundToAmortization` |
| FN-31 | 7-6 | Grafico: barra PV al tempo 0, PMT a ogni periodo (al tempo k−1 con Begin, k con End), FV al tempo n; TRACE di periodo in periodo con il valore («PV=», «PMT=», «FV=») | M | `financial_test` `compoundGraph`; `financial_flow_test` `compoundTrace` |
| FN-32 | 7-5 | Casi senza soluzione: n con l'argomento del logaritmo ≤ 0, PMT = 0 con I% = 0, I% senza radice o senza convergenza, P/Y o C/Y ≤ 0, n ≤ 0 per I% → «Math ERROR»/«Argument ERROR» (Q16), campi invariati | P | `financial_test` `compoundNoSolution`; `financial_flow_test` `compoundErrorKeepsFields` |

### 4.5 Cash Flow

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-33 | 7-8 | Schermata «Cash Flow» **I%** e **Csh=List n** (iniziale List 1); **F1 NPV, F2 IRR, F3 PBP, F4 NFV, F5 ▶LIST, F6 LIST** | P (lista scritta nel campo) | `financial_flow_test` `cashScreen` |
| FN-34 | 7-8 | **F6 LIST**: chiede il numero della lista (1–26) | M | `financial_flow_test` `cashListChoose` |
| FN-35 | 7-8 | **F5 ▶LIST**: editor della lista scelta (valori in colonna, cifre/EXE, DEL, INS, AC), EXIT torna al Cash Flow; i dati sono la List n condivisa con Run-Matrix e Statistics | M | `financial_flow_test` `cashListEditor` |
| FN-36 | 7-7 | **NPV** = Σ CFₖ/(1+i)ᵏ, k = 0…n, n fino a **254** (lista di 255 elementi al più, Q10) | F | `financial_test` `cashNpv` (numpy-financial) |
| FN-37 | 7-7 | **NFV** = NPV·(1+i)ⁿ | F | `financial_test` `cashNfv` |
| FN-38 | 7-7 | **IRR**: NPV = 0 con Newton e bisezione di ripiego (Q9); più radici: quella più vicina al 10 % (Q9) | P | `financial_test` `cashIrr` (numpy-financial) |
| FN-39 | 7-8 | **PBP**: 0 se CF₀ ≥ 0; altrimenti n − NPVₙ/(NPVₙ₊₁ − NPVₙ) con il più piccolo n per cui NPVₙ ≤ 0 e NPVₙ₊₁ ≥ 0; senza recupero «Math ERROR» | F | `financial_test` `cashPbp` |
| FN-40 | 7-8 | Risultato con **F1 REPEAT** e **F6 GRAPH**; grafico a barre dei CFₖ, TRACE «CF0=…», «CF1=…» | M | `financial_test` `cashGraph`; `financial_flow_test` `cashResultTrace` |
| FN-41 | 7-8 | Lista vuota, con un solo valore per IRR, o con più di 255 elementi → «Argument ERROR» | P | `financial_test` `cashErrors` |

### 4.6 Amortization

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-42 | 7-10 | Schermata «Amortization» **PM1, PM2, n, I%, PV, PMT, FV, P/Y, C/Y** (n…C/Y = le variabili TVM); **F1 BAL, F2 INT, F3 PRN, F4 ΣINT, F5 ΣPRN, F6 COMPND** | P (senza n e FV, senza COMPND) | `financial_flow_test` `amortScreen` |
| FN-43 | 7-9 | **End**: BAL₀ = PV; INTₖ = \|BALₖ₋₁·i\| × segno di PMT; PRNₖ = PMT + BALₖ₋₁·i; BALₖ = BALₖ₋₁ + PRNₖ | P (INT = −BAL·i) | `financial_test` `amortEnd` (numpy-financial `ipmt`/`ppmt`) |
| FN-44 | 7-10 | **Begin**: INT₁ = 0, PRN₁ = PMT, poi come End | F | `financial_test` `amortBegin` |
| FN-45 | 7-9 | **BAL** dopo PM2, **INT** e **PRN** della rata PM1, **ΣINT** e **ΣPRN** da PM1 a PM2 | F | `financial_test` `amortSums` |
| FN-46 | 7-10 | I%' = ((1 + I%/(100·C/Y))^(C/Y / P/Y) − 1)·100 quando P/Y ≠ C/Y | F | `financial_test` `amortRateConversion` |
| FN-47 | 7-11 | Risultato con **F1 REPEAT, F4 COMPND, F6 GRAPH**; F6 COMPND dall'inserimento | M | `financial_flow_test` `amortResult` |
| FN-48 | 7-11 | Grafico: BALₖ per k = 0…n unito a punti; **TRACE** dalla prima pressione «n=1 INT=… PRN=…», ▶ n = 2, 3… | M | `financial_test` `amortGraph`; `financial_flow_test` `amortTrace` |
| FN-49 | 7-10 | 1 ≤ PM1 ≤ PM2 interi (al più 9999, Q11), altrimenti «Argument ERROR» | F | `financial_test` `amortErrors` |

### 4.7 Conversion

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-50 | 7-12 | Schermata «Conversion» n, I%; **F1 ▶EFF, F2 ▶APR** | F | `financial_flow_test` `conversionScreen` |
| FN-51 | 7-12 | EFF = ((1 + APR/(100n))ⁿ − 1)·100, APR = ((1 + EFF/100)^(1/n) − 1)·n·100; esempio X3 | F | `financial_test` `conversionFormulas`, `manualConversion` |
| FN-52 | 7-12 | Risultato «EFF=…»/«APR=…» con il solo **F1 REPEAT**; n ≤ 0 → «Argument ERROR» | P | `financial_flow_test` `conversionResult` |

### 4.8 Cost/Sel/Margin

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-53 | 7-13 | Schermata «Cost/Sel/Margin» **Cst, Sel, Mrg** (iniziali 0); **F1 COST, F2 SELL, F3 MARGIN** | M | `financial_flow_test` `costScreen` |
| FN-54 | 7-13 | CST = SEL(1 − MRG/100), SEL = CST/(1 − MRG/100), MRG = (1 − CST/SEL)·100; esempio X4 | P (solo funzioni) | `financial_test` `costFormulas`, `manualCost` |
| FN-55 | 7-13 | Risultato «Cst=…», «Sel=…», «Mrg=…» con **F1 REPEAT**; MRG = 100 per SELL e SEL = 0 per MARGIN → «Math ERROR» (Q16) | M | `financial_flow_test` `costResultErrors` |

### 4.9 Days Calculation

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-56 | 7-14 | Schermata «Days Calculation» **d1, d2** come «01M01D1997Y(WED)» (giorno della settimana in inglese a tre lettere) e **D** (iniziali 1/1/1997 e D = 1, esempio X9); **F1 PRD, F2 d1+D, F3 d1−D** | P (sei campi numerici) | `financial_test` `manualDaysDefaults`; `financial_flow_test` `daysScreen` |
| FN-57 | 7-14 | Su d1 o d2 una cifra apre la finestra **«Input a Date»**: «...Month M[1~12]», poi «...Day», poi «...Year», EXE dopo ognuno; EXIT annulla; data impossibile → «Argument ERROR» | M | `financial_flow_test` `daysInputDate` |
| FN-58 | 7-14 | **PRD** = d2 − d1 in giorni con l'anno di 365 (calendario gregoriano, anche negativo) | F | `financial_test` `days365` (datetime) |
| FN-59 | 7-14 | **d1+D**, **d1−D**: la data risultante «01M31D1997Y(FRI)» | M | `financial_test` `daysAddSub`; `financial_flow_test` `daysAddResult` |
| FN-60 | 7-15 | **PRD con 360 giorni**: (y2−y1)·360 + (m2−m1)·30 + (D2−D1) con le quattro regole: d1 e d2 ultimo di febbraio → D2 = 30; d1 ultimo di febbraio → D1 = 30; D2 = 31 e D1 ≥ 30 → D2 = 30; D1 = 31 → D1 = 30 | M | `financial_test` `days360Rules` (Thirty360 USA di QuantLib) |
| FN-61 | 7-14 | Con 360 giorni **d1+D e d1−D danno errore** («Argument ERROR», Q16) | M | `financial_test` `days360AddRefused`; `financial_flow_test` `days360Error` |
| FN-62 | 7-14 | Intervallo **1/1/1901–31/12/2099** per d1, d2 e il risultato di d1±D | P (1902–2097) | `financial_test` `daysRange` |
| FN-63 | 7-14 | Risultato «PRD=…»/«d1+D=…» con il solo **F1 REPEAT** | M | `financial_flow_test` `daysResult` |

### 4.10 Depreciation

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-64 | 7-16 | Schermata «Depreciation» **n, I%, PV, FV, j, Y−1** (iniziali come X2: 5, 25, 12000, 0, 1, 12); **F1 SL, F2 FP, F3 SYD, F4 DB** | M | `financial_flow_test` `deprScreen` |
| FN-65 | 7-15 | **SL**: SL₁ = (PV−FV)/n·(Y−1)/12, SLⱼ = (PV−FV)/n, SLₙ₊₁ = (PV−FV)/n·(12−(Y−1))/12 se Y−1 ≠ 12 | M | `financial_test` `deprSl` |
| FN-66 | 7-15 | **FP**: FP₁ = PV·I%/100·(Y−1)/12, FPⱼ = (RDVⱼ₋₁ + FV)·I%/100, FPₙ₊₁ = RDVₙ, RDV₁ = PV − FV − FP₁, RDVⱼ = RDVⱼ₋₁ − FPⱼ, RDVₙ₊₁ = 0 | M | `financial_test` `deprFp` |
| FN-67 | 7-17 | **F2 FP** apre il sottomenu **FP** (quota dell'anno j) e **I%** (rapporto di deprezzamento: I% = (1 − (FV/PV)^(1/n))·100, Q12 (V)) | M | `financial_test` `deprFpRate`; `financial_flow_test` `deprFpSubmenu` |
| FN-68 | 7-16 | **SYD**: Z, n', Z', SYD₁, SYDⱼ, SYDₙ₊₁ come scritti nel manuale (Q13 (V)); esempio X2 | M | `financial_test` `deprSyd`, `manualDepreciationSyd` |
| FN-69 | 7-16 | **DB**: DB₁ = PV·I%/(100n)·(Y−1)/12, DBⱼ = (RDVⱼ₋₁ + FV)·I%/(100n), DBₙ₊₁ = RDVₙ, RDVₙ₊₁ = 0 | M | `financial_test` `deprDb` |
| FN-70 | 7-15 | Anno **n+1** solo con Y−1 ≠ 12; j da 1 a n (o n+1) | M | `financial_test` `deprExtraYear` |
| FN-71 | 7-17 | Risultato «SL=…»/«FP=…»/«SYD=…»/«DB=…» dell'anno j con **F1 REPEAT, F6 TABLE** (dalla tabella **F6 GRAPH**, Q14) | M | `financial_flow_test` `deprResult` |
| FN-72 | 7-17 | **TABLE**: colonne j, quota (titolo del metodo, rossa) e RDV (blu), riga di j evidenziata, scorrimento su/giù, il valore della cella in basso a destra | M | `financial_flow_test` `deprTable` |
| FN-73 | 7-17 | **GRAPH**: barre RDVⱼ nel colore del grafico e quadratini rossi alla quota di ogni anno; TRACE «j=… SYD=… RDV=…» | M | `financial_test` `deprGraph`; `financial_flow_test` `deprTrace` |
| FN-74 | 7-16 | Errori: n intero ≥ 1, Y−1 intero 1…12, j intero da 1 a n (n+1 con Y−1 ≠ 12), PV ≠ 0 per I% di FP → «Argument ERROR» | M | `financial_test` `deprErrors` |

### 4.11 Bond Calculation

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-75 | 7-18 | Schermata «Bond Calculation» **d1, d2** (date come Days), **RDV, CPN, PRC, YLD**; **F1 PRC, F2 YLD** | M | `financial_flow_test` `bondScreen` |
| FN-76 | 7-17 | Date delle cedole all'indietro da d2 di 12/M mesi (Annual M = 1, Semi M = 2), regola di fine mese (Q15); cedola precedente ≤ d1 < cedola seguente | M | `financial_test` `bondCouponDates` (QuantLib `Schedule` all'indietro) |
| FN-77 | 7-18 | **365**: D = giorni reali del periodo della cedola, A = d1 − cedola precedente, B = D − A, N = cedole da d1 (escluso) a d2 (compreso) | M | `financial_test` `bondDays365` |
| FN-78 | 7-15, 7-18 | **360**: A con le regole dei 360 giorni di FN-60, D = 360/M, B = D − A | M | `financial_test` `bondDays360` |
| FN-79 | 7-18 | **PRC** con un periodo della cedola o meno fino al rimborso (N = 1): −(RDV + CPN/M)/(1 + B/D·YLD/(100M)) + A/D·CPN/M | M | `financial_test` `bondPriceShort` |
| FN-80 | 7-18 | **PRC** con più periodi: −RDV/(1+YLD/(100M))^(N−1+B/D) − Σₖ CPN/M/(1+YLD/(100M))^(k−1+B/D) + A/D·CPN/M | M | `financial_test` `bondPriceLong` (QuantLib, prezzo secco) |
| FN-81 | 7-18 | **INT** = −A/D·CPN/M, **CST** = PRC + INT; il risultato di F1 mostra «PRC=», «INT=», «CST=» | M | `financial_test` `bondAccrued`; `financial_flow_test` `bondPrcResult` |
| FN-82 | 7-18 | **YLD** con Newton e bisezione di ripiego (Q9), dato PRC (negativo come il prezzo pagato) | M | `financial_test` `bondYield` (QuantLib `yield`) |
| FN-83 | 7-19 | Risultato con **F1 REPEAT, F5 MEMO, F6 GRAPH** (MEMO e GRAPH dopo PRC e dopo YLD) | M | `financial_flow_test` `bondResultKeys` |
| FN-84 | 7-19 | **MEMO**: PRD, N, A, B, D (esempio X6) | M | `financial_test` `manualBondMemo`; `financial_flow_test` `bondMemo` |
| FN-85 | 7-20 | Su MEMO **EXE** mostra «CPD=01M01D2012Y(SUN)», le date delle cedole dall'anno del rimborso all'anno dell'acquisto, una per pressione, poi di nuovo MEMO; **solo con 365** (con 360 EXE non fa nulla) | M | `financial_flow_test` `bondMemoCpd` |
| FN-86 | 7-19 | Grafico: barra PRC (CST) al tempo 0, cedole CPN/M alle date delle cedole (quadratini), RDV + CPN/M al rimborso; TRACE di flusso in flusso | M | `financial_test` `bondGraph`; `financial_flow_test` `bondTrace` |
| FN-87 | 7-19 | Intervallo **1/1/1902–31/12/2097**, d1 < d2, RDV ≥ 0, CPN ≥ 0 → altrimenti «Argument ERROR»; YLD senza soluzione → «Math ERROR» | M | `financial_test` `bondErrors` |

### 4.12 Funzioni in Run-Matrix e in Program, variabili

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-88 | 7-20, 1-29, 8-53 | Run-Matrix **OPTN › FINANCE** a due livelli: SIMPLE (SI, SFV), COMPND (n, I%, PV, PMT, FV), CASH (NPV, IRR, PBP, NFV), AMORTZN (BAL, INT, PRN, ΣINT, ΣPRN), CONVERT (EFF, APR), COST (Cost, Sell, Margin), DAYS (PRD), BOND (PRC, YLD) | P (TVM a un livello, senza BOND) | `financial_flow_test` `optnFinance` |
| FN-89 | 7-20, 8-48 | **Smpl_SI**, **Smpl_SFV** con Date Mode (X1) | P (solo 365) | `financial_test` `manualSimpleFunctions`, `functionsDateMode` |
| FN-90 | 8-49 | **Cmpd_n/I%/PV/PMT/FV** con P/Y e C/Y facoltativi (= 12), Payment del SET UP, argomenti e risultato salvati nelle variabili n, I%, PV, PMT, FV, P/Y, C/Y; le altre funzioni non toccano le variabili | P | `financial_test` `functionsCompoundStore` |
| FN-91 | 8-49 | **Cash_NPV/IRR/PBP/NFV**(I%, Csh) con Csh lista (`{…}` o `List n`) | F | `financial_test` `functionsCash` |
| FN-92 | 8-49, 8-50 | **Amt_BAL/INT/PRN/ΣINT/ΣPRN**(PM1, PM2, I%, PV, PMT, P/Y, C/Y) con Payment | P (sempre End) | `financial_test` `functionsAmortization` |
| FN-93 | 8-50 | **Cnvt_EFF/APR**, **Cost/Sell/Margin**, **Days_Prd** (con Date Mode) | P | `financial_test` `functionsOthers` |
| FN-94 | 8-50 | **Bond_PRC**(MM1, DD1, YYYY1, MM2, DD2, YYYY2, RDV, CPN, YLD) = lista {PRC, INT, CST}; **Bond_YLD**(…, PRC); con Date Mode e Periods/YR. | M | `financial_test` `functionsBond` |
| FN-95 | 8-48, 8-56 | Comandi **DateMode365**, **DateMode360**, **PmtBgn**, **PmtEnd**, **PeriodsAnnual**, **PeriodsSemi** in Run-Matrix (riga di comando) e nei programmi (comando grafico/`fx.command`): cambiano il SET UP di Financial, non aprono il grafico | M | `financial_test` `setupCommands`; `financial_flow_test` `setupCommandsKeys` |
| FN-96 | 8-65 | **CATALOG**: tutte le funzioni e i comandi di FN-88…FN-95 (Bond_PRC(, Bond_YLD(, DateMode365…, PeriodsSemi) | P | `financial_flow_test` `catalogFinance` |
| FN-97 | 1-32 | **VARS › FINANCE**: n, I%, PV, PMT, FV, P/Y, C/Y (prima «TVM») | P (nome TVM) | `financial_flow_test` `varsFinance` |
| FN-98 | 8-48 | Program (libreria `fx`, Q17): `cost`, `sell`, `margin`, `bondPrc`, `bondYld`, `dateMode`, `pmtBegin`, `periodsSemi` (nei quattro linguaggi con la grafia di ognuno) e `calc("Bond_PRC(…)")` | M | `financial_flow_test` `fxFinanceV128` |

### 4.13 Integrazioni, file, record, errori

| Voce | Pag. | Comportamento atteso | v1.27.0 | Test |
|---|---|---|---|---|
| FN-99 | 10-17 | Striscia **«Financial»** di eActivity: porta i dati della modalità (sezione) e riapre **la schermata del risultato** dell'ultimo calcolo (pagina e calcolo nella sezione), o l'inserimento se non c'è un risultato | P (apre Compound) | `financial_flow_test` `stripReopensResult` |
| FN-100 | 11-4 | **MEMORY**: voce **«FINANCE»** («Dati in modalità Financial»), sempre in elenco con lo stato, cancellabile (valori iniziali e SET UP iniziale; le variabili TVM restano, sono di VARS) | M | `financial_flow_test` `memoryFinanceItem` |
| FN-101 | 13-6 (Q18) | **`.pcfin` v2** (tutte le pagine, il SET UP, la pagina e il calcolo; con le variabili TVM); i **v1** si aprono (la lista dei flussi va in List 1 se vuota, Q19); i più nuovi rifiutati | P | `financial_test` `fileV1V2`; `base_flow_test` (OPTN FILE SAVE·AS); `fuzz_financial` |
| FN-102 | (Q18) | Sezione del record **`0x010B` v2** (la v1 si legge); tornando alla v1.27.0 la v2 resta conservata e isolata (Financial riparte dai valori iniziali), ritornando alla v1.28.0 si rilegge intatta | P | `financial_test` `sectionV1V2`; `workspace_v117_test`; `fuzz_modes`, `fuzz_workspace` |
| FN-103 | α-1, α-12 | Catalogo degli errori della modalità: «Math ERROR» (FN-32, FN-39, FN-55, FN-87), «Argument ERROR» (FN-41, FN-49, FN-57, FN-61, FN-62, FN-74, FN-87), «Syntax ERROR» di un campo, «Data ERROR» dei file e delle sezioni (FN-101/102): dopo l'errore il modulo resta com'era | P | `financial_flow_test` `errorsCatalogue` |
| FN-104 | — | Registro: Financial **Available**, `missing` vuoto, descrizione nuova; servizi (GraphCore per il disegno, Files) e dati (Lists, Pictures) | P | `apps_init_test`, `base_modes_test`, `architecture_test` |
| FN-105 | — | Pico 2 W: nessuna modifica (immagine identica salvo la versione; le funzioni di OPTN › TVM della v1.16.0 restano quelle) | F | `architecture_test`; confronto dell'UF2 (fase 4) |

Le voci FN-106…FN-120 sono **riservate** alle voci che la fase 2 o la
fase 3 dovessero scoprire; la copertura si conta su quelle effettivamente
scritte (**105** alla fine della fase 1).

Voci della richiesta **tolte** perché il manuale non le prevede:
- **Depr_…** (funzioni di Depreciation in Run-Matrix e Program): 8-48…8-50,
  8-53 e 8-65 non le hanno (la Depreciation c'è solo nella modalità).
- Variante a termine «n» di **Bond** (Term/Date): la schermata di 7-18 ha
  solo d1 e d2; il SET UP non ha una voce Term (7-2, 1-37).
- **STORE** dei risultati: nessuna schermata del capitolo 7 ha STORE; il
  valore di Compound va nella variabile (FN-29, FN-90).
- **→Ans**: non c'è nel manuale; resta come estensione della Base su **OPTN**
  nella schermata del risultato (D9).
- **Time Out**: il manuale lo lega a Solve; i metodi iterativi di Financial
  danno «Math ERROR» (Q16).

## 5. Decisioni tecniche (risposte scritte)

**Q1 — Menu.** Due schermate come nel manuale, con le righe «F1:…» e i
F-tasti; in più (come la Base) ↑/↓ con EXE e le cifre scelgono una riga.
Lo stato tiene la pagina del menu.

**Q2 — Barra di stato.** La PicoCalc ha la barra di stato del firmware;
gli indicatori «→End», «365», «Annu» della calcolatrice vanno nella testata
della pagina a destra (stessi testi).

**Q3 — Tasso per periodo.** Si usa sempre la formula generale
((1 + I%/(100·C/Y))^(C/Y/P/Y) − 1); con P/Y = C/Y si riduce esattamente a
I%/(100·C/Y), che è ciò che fa la Base (il manuale scrive «P/Y = C/Y = 1»
per il primo caso, la formula generale lo comprende).

**Q4 — Schermata del risultato.** Una pagina propria (titolo della pagina,
righe «nome=valore» nel formato di Display del SET UP), con i F-tasti del
manuale; REPEAT ed EXIT tornano all'inserimento con il cursore dove era.

**Q5 — V-Window automatica.** Asse dei tempi da −0,5 a T + 0,5 (T = ultimo
tempo con un flusso), asse delle somme da min(0, valori) a max(0, valori)
con il 12 % di margine sopra e sotto (asse orizzontale sempre visibile);
nessuna griglia, nessun numero sugli assi; non tocca la V-Window di Graph.

**Q6 — SET UP del grafico.** Label, Background (con Fade I/O) sono le voci
di Graph (`ws.graph.settings`), condivise come in Conic Graphs; Axes, Grid,
Dual Screen non si mostrano nel SET UP di Financial e non hanno effetto.

**Q7 — TRACE.** Un cursore (croce) sul valore corrente; ◀ ▶ ciclici sui
valori della pagina; in fondo «nome=valore» (Simple: PV, SI, SFV; Compound
e Cash: un flusso per periodo; Amortization: «n=k» con INT e PRN e il
cursore su BALₖ; Depreciation: «j=…» con quota e RDV; Bond: un flusso per
data). La prima pressione di TRACE mostra il primo valore (Amortization:
n = 1, 7-11).

**Q8 — Grafici.** Barre verticali nel colore di Graph Color; Depreciation
con le barre RDV nel colore e i quadratini rossi delle quote (come la
schermata di 7-17); Bond con i quadratini rossi alle cedole; Amortization
con i punti BALₖ uniti (come la schermata di 7-11). Al più 400 tempi
disegnati (oltre si campiona ogni k-esimo, il TRACE li legge tutti).

**Q9 — Metodi iterativi.** I% (Compound), IRR (Cash), YLD (Bond):
1. Newton con la derivata analitica, partenza I% 10 %… (Compound dal tasso
   che rende PMT·n = −(PV + FV) / n se possibile, IRR 10 %, YLD = CPN),
   al più 100 passi, arresto con |Δi| < 1E−14·max(1, |i|);
2. se Newton esce dal dominio (i ≤ −1) o non converge, **bisezione di
   ripiego**: griglia di 200 punti del tasso per periodo in (−0,99; 10]
   (YLD in (−99M; 1000] %), si sceglie l'intervallo con il cambio di segno
   più vicino a 0,1 e lo si dimezza fino a 1E−15;
3. il risultato vale se |f| ≤ 1E−9·(|PV| + |PMT|·n + |FV| + 1) (Cash:
   Σ|CFₖ|; Bond: RDV + CPN); altrimenti «Math ERROR: … non trovato».

**Q10 — Liste dei flussi.** Csh è una List n (1–26) del workspace; il
manuale dice n fino a 254, cioè 255 elementi: più lunga → «Argument ERROR».

**Q11 — PM1, PM2.** Interi 1 ≤ PM1 ≤ PM2 ≤ 9999 (limite della Base); n e FV
della schermata servono al grafico (n = numero delle rate) e non entrano
nelle formule (7-9).

**Q12 — I% di FP (V).** Il manuale dà solo il nome («Calcolare il rapporto
di deprezzamento»): si usa il tasso che porta PV a FV in n anni,
I% = (1 − (FV/PV)^(1/n))·100 (FV/PV ≥ 0, PV ≠ 0); con quel tasso FP dà
RDVₙ = 0. Il risultato va anche nel campo I% (come Compound).

**Q13 — SYDₙ₊₁ (V).** La formula del manuale moltiplica per
(12 − (Y−1))/12 anche se n' − (n+1) + 2 contiene già la frazione dell'anno:
con Y−1 ≠ 12 la somma delle quote non arriva a PV − FV (es. n = 5, Y−1 = 6:
manca 0,25/12,5 del residuo). Si segue il manuale **alla lettera** (la
calcolatrice lo stampa); la prova HW-497 lo confronta con una fx-CG50.

**Q14 — TABLE e GRAPH di Depreciation.** Il risultato ha REPEAT e TABLE;
la tabella ha REPEAT e GRAPH (le tre schermate di 7-17).

**Q15 — Date delle cedole.** All'indietro dalla data di rimborso di 12/M
mesi; il giorno resta quello di d2 e si riduce all'ultimo giorno del mese
quando non esiste; se d2 è l'ultimo giorno del suo mese, tutte le cedole
sono a fine mese (regola di fine mese, come `Schedule` di QuantLib con
`endOfMonth`).

**Q16 — Messaggi.** «Math ERROR: …» per i calcoli impossibili (divisione per
zero, logaritmo di un numero ≤ 0, nessuna radice, risultato non finito o
≥ 1E100); «Argument ERROR: …» per gli ingressi fuori dal campo (date,
PM1/PM2, j, Y−1, liste, d1±D con 360 giorni, P/Y ≤ 0). Il manuale (α-12)
mette l'errore interno di Financial anche sotto «Invalid setting»: si usa
«Math ERROR» come le stesse funzioni in Run-Matrix (D7).

**Q17 — Program.** Il Program del progetto è C/C++/C#/Java (v1.20.0–v1.21.0),
non il Casio BASIC: le funzioni del manuale si usano con `fx.calc("…")`
(stesso valutatore di Run-Matrix) e i comandi di SET UP con il comando
grafico (`fx_command`/`graphics`); in più la libreria `fx` riceve le
funzioni nuove con i nomi di ogni linguaggio. Le funzioni FX-08 esistenti
non cambiano (P/Y e C/Y = 1 quando mancano, pagamento a fine periodo).

**Q18 — Formati.** Sezione del record e `.pcfin` passano alla **v2**: i v1
si leggono, i più nuovi si rifiutano («Data ERROR»).

**Q19 — Flussi della v1.** La v1 teneva i flussi dentro la sezione; la v2
usa una List n. Alla lettura di una v1 i flussi restano in `pendingCash` e,
alla prima apertura di Financial, vanno in List 1 se List 1 è vuota
(altrimenti restano dove sono e il toast lo dice); poi `pendingCash` si
svuota.

**Q20 — Run-Matrix sul Pico 2 W.** Tutte le modifiche alle funzioni comuni
(OPTN, VARS, CATALOG, P/Y e C/Y facoltativi, Date Mode, Bond_…) sono dietro
`FXAI_MODE_FINANCIAL`: sul Pico 2 W restano le funzioni della v1.16.0.

**Q21 — Valori delle date.** d1, d2 si tengono come (anno, mese, giorno)
interi; la lettura con «Input a Date» controlla mese 1–12, giorno 1–31,
anno 1901–2099; il giorno impossibile (es. 31/4) si rifiuta al calcolo con
«Argument ERROR».

## 6. Differenze inevitabili

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320: grafico 320 × 282 (come Graph), testata con gli indicatori al posto della barra di stato della calcolatrice | pannello della PicoCalc |
| D2 | Tasti della PicoCalc (F1–F6, SHIFT, OPTN, EXIT, EXE, frecce; `docs/KEYS.md`) | tastiera |
| D3 | FINANCE nella sezione del record e nel `.pcfin`, non in `FINANCE.g3m` | formati propri del progetto |
| D4 | Testi del menu e delle schermate scritti da noi con i nomi Casio delle voci; disegni dei grafici nostri | nessuna grafica di Casio |
| D5 | Program in C/C++/C#/Java con la libreria `fx` al posto del Casio BASIC (Q17) | linguaggi del progetto |
| D6 | Nomi dei giorni in inglese a tre lettere (SUN…SAT) come la calcolatrice | fedeltà alla schermata |
| D7 | Messaggi in italiano dopo il nome Casio («Math ERROR: IRR non trovato»); errori interni come «Math ERROR» e non «Invalid setting» (Q16) | convenzione del progetto |
| D8 | Formati dei numeri del SET UP di Run-Matrix (Display Norm1/Fix/Sci) | impostazione unica del progetto |
| D9 | **OPTN →Ans** nella schermata del risultato (estensione della Base della v1.17.0, non nel manuale) | compatibilità con la Base |
| D10 | F6 del menu con **▶** al posto di ▷ (aggiunta in fase 3, SVILUPPO Q22) | il font della PicoCalc non ha ▷, come le altre barre di più pagine |

## 7. Formule (nucleo, fase 2)

Il nucleo `fx::fin` è l'unico motore: la modalità, Run-Matrix (via
`calc_library`, che sulla Plus chiama il nucleo) e Program usano le stesse
funzioni.

- **Calendario**: numero del giorno gregoriano (giorni dal 1/1/1901), giorno
  della settimana ((numero + 1) mod 7 = 0 domenica, dal 1/1/1901 martedì);
  `days360(d1, d2)` con le quattro regole di FN-60; somma di giorni solo con
  365.
- **Simple**: SI' = n/Y·PV·I%/100, Y = 365 o 360.
- **Compound**: §4.4; I% con Q9; n con il logaritmo (log1p per i piccoli).
- **Cash**: NPV, NFV, IRR (Q9), PBP (FN-39) con la stessa NPVₙ cumulata.
- **Amortization**: ricorrenza FN-43/FN-44 con i = I%'/100 (FN-46).
- **Depreciation**: SL, FP, SYD, DB alla lettera (FN-65…FN-69), tabella
  j = 1…n (+1) con quota e RDV.
- **Bond**: date delle cedole (Q15), N, A, B, D (365/360), PRC, INT, CST
  (FN-79…FN-81), YLD (Q9).
- **Grafici**: `fin::graph(page, …)` → serie di barre/punti (tempo, valore,
  tipo) e finestra (Q5); il controller disegna e legge il TRACE dalla serie.

## 8. Tolleranze, stime, piano

- **Tolleranze**: formule chiuse uguali al riferimento Python entro
  1E−12·max(1, |v|); I%, IRR, YLD entro 1E−9 relativo (residuo Q9) e contro
  numpy-financial/QuantLib entro 1E−8 relativo; giorni esatti (interi);
  esempi stampati del manuale entro mezza unità dell'ultima cifra stampata.
- **Byte** (Plus): nucleo ~15 KB, controller ~35–45 KB a `-Os`: **+50…70 KB**
  su 4 029 132 B, molto sotto il budget del 90 % (14 141 030 B); la riga
  informativa 0x3E0000 (34 100 B liberi) **sarà superata**: non è un
  soffitto (il controllo in sola lettura del record della v1.8.0 per chi
  salta la v1.23.0 smette di funzionare, come annunciato dalla v1.24.0); il
  numero vero si scrive nella fase 4.
- **Tempi**: Newton/bisezione al più ~300 valutazioni di funzioni chiuse
  (< 1 ms sul PC); tabella di Depreciation al più 100 anni (n ≤ 99, Q11 della
  tabella); grafico al più 400 barre.
- **Stack**: nessuna ricorsione nuova.

| Fase | Contenuto |
|---|---|
| 2 | nucleo `fx::fin` riscritto (calendario 365/360, Simple, Compound, Cash, Amortization, Conversion, Cost, Days, Depreciation, Bond, grafici, sezione e file v1 → v2), `calc_library` sulla Plus sopra il nucleo, `financial_test` (una voce un caso), `tests/financial_reference.py --check` in CTest |
| 3 | controller `financial_app.cpp` riscritto (menu a due schermate, SET UP, nove pagine con risultato, TABLE, MEMO, GRAPH, TRACE, FORMAT, editor della lista), OPTN › FINANCE, VARS › FINANCE, CATALOG, comandi, libreria `fx`, striscia, MEMORY, file, registro Available; `financial_flow_test`; test esistenti aggiornati |
| 4 | cancello: due profili con i sanitizer, `fuzz_financial` nuovo e `fuzz_modes`, `fuzz_workspace`, `fuzz_typedfile`, `fuzz_ui`, `fuzz_eactivity` ≥ 300 s; simulatore (dalla 376, `tests/sim/financial_v128.txt`); firmware; relay |
| 5 | VERSION 1.28.0, `docs/FINANCIAL.md`, HARDWARE_TEST (HW-485…), SVILUPPO, note, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, FILE_FORMATS, STORAGE, README |

## 9. Limiti della tabella di Depreciation

n intero 1…99 (Q11): la tabella ha al più 100 righe; il manuale non dà il
limite, la calcolatrice ha lo stesso campo di j.

## 10. Voci da controllare sul manuale inglese e sulla calcolatrice (V)

Il manuale inglese v3.60 non si è potuto scaricare (§1, fonte 5). Le voci
seguenti seguono il manuale italiano e una scelta scritta; vanno confermate
con il manuale inglese appena disponibile e con una fx-CG50 (prove HW):

| # | Voce | Scelta | Prova |
|---|---|---|---|
| V1 | Q12 I% di FP | (1 − (FV/PV)^(1/n))·100 | HW-496 |
| V2 | Q13 SYDₙ₊₁ con il fattore (12 − (Y−1))/12 | alla lettera | HW-497 |
| V3 | Q15 regola di fine mese delle cedole | come QuantLib `endOfMonth` | HW-499 |
| V4 | Q16 messaggio degli errori interni (Ma ERROR o Invalid setting) | Math ERROR | HW-503 |
| V5 | Q7 testi e ordine del TRACE di Compound, Cash, Bond | un flusso per tempo | HW-489 |
