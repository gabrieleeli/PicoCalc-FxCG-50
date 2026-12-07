# Financial — guida (v1.28.0, Available)

Solo **Pimoroni Pico Plus 2 W**. MENU › **C**. Parità con il capitolo 7 della
fx-CG50 «Calcoli finanziari» (e 1-29, 1-32, 1-37, 8-48…8-50, 8-53, 8-65,
10-17, 11-4): voci FN-01…FN-105 di
[reports/ANALISI_FONTI_v1.28.0.md](reports/ANALISI_FONTI_v1.28.0.md),
sviluppo in [reports/SVILUPPO_v1.28.0.md](reports/SVILUPPO_v1.28.0.md),
collaudo in [HARDWARE_TEST_v1.28.0.md](HARDWARE_TEST_v1.28.0.md). Il manuale è
usato solo come descrizione del comportamento: testi, disegni e codice sono del
progetto; le formule sono riscritte e verificate con un riferimento Python
indipendente, numpy-financial e QuantLib.

> I risultati sono valori di riferimento: per un'operazione finanziaria reale
> vanno confrontati con quelli dell'istituto finanziario (come dice il manuale).

## 1. Menu e SET UP

- Due schermate: **Financial(1/2)** con F1 SIMPLE, F2 COMPND, F3 CASH,
  F4 AMORTZN, F5 CONVERT e **Financial(2/2)** con F1 COST, F2 DAYS,
  F3 DEPREC, F4 BOND; **F6 ▶** passa dall'una all'altra (sulla calcolatrice
  ▷: il font della PicoCalc non ha ▷). Anche ↑/↓ con EXE e le cifre.
  **OPTN** › FILE: OPEN e SAVE·AS dei `.pcfin` in `PICOCALC/FIN`
  (schermate 376–377).
- **SHIFT MENU (SET UP)**, da ogni schermata (378):

| Voce | Scelte (iniziale in grassetto) | Effetto |
|---|---|---|
| Payment | BEGIN / **END** | rate all'inizio o alla fine del periodo (Compound, Amortization, Cmpd_…, Amt_…) |
| Date Mode | **365** / 360 | anno di 365 o 360 giorni (Simple, Days, Bond, Smpl_…, Days_Prd, Bond_…) |
| Periods/YR. | **Annual** / Semi | cedole annuali o semestrali (Bond) |
| Graph Color | Black / **Blue** / Red / Magenta / Green / Cyan / Yellow | colore dei grafici (anche SHIFT 5 FORMAT) |
| Label | **Off** / On | scritte CASH e TIME sul grafico (la voce di Graph) |
| Background | **None** / PICT 1… | immagine dietro al grafico (la voce di Graph) |
| Fade I/O | **0%**…100% | luminosità dell'immagine (la voce di Graph) |

- Nella testata a destra gli indicatori della calcolatrice: «→End»/«→Bgn»
  (Compound, Amortization), «365»/«360» (Simple, Days), «Annu 365» (Bond).

## 2. Pagine

Ogni pagina: campi con EXE che passa al seguente (espressioni del motore
unico), F-tasti del calcolo, poi la **schermata del risultato** con **F1
REPEAT** (torna ai campi con il cursore dove era; anche EXIT) e i tasti della
pagina. **OPTN** sul risultato copia il valore in **Ans** (estensione della
Base, non nel manuale). Un errore lascia campi e variabili com'erano.

| Pagina | Campi | Calcoli | Risultato |
|---|---|---|---|
| Simple Interest | n (giorni), I%, PV | SI, SFV | REPEAT, GRAPH |
| Compound Interest | n, I%, PV, PMT, FV, P/Y, C/Y (variabili di VARS › FINANCE) | n, I%, PV, PMT, FV; F6 AMORTZN | REPEAT, AMORTZN, GRAPH |
| Cash Flow | I%, Csh = List n | NPV, IRR, PBP, NFV; F5 ▶LIST (editor della lista), F6 LIST (numero 1–26) | REPEAT, GRAPH |
| Amortization | PM1, PM2, n, I%, PV, PMT, FV, P/Y, C/Y | BAL, INT, PRN, ΣINT, ΣPRN; F6 COMPND | REPEAT, COMPND, GRAPH |
| Conversion | n, I% | ▶EFF, ▶APR | REPEAT |
| Cost/Sel/Margin | Cst, Sel, Mrg | COST, SELL, MARGIN (il valore va nel campo) | REPEAT |
| Days Calculation | d1, d2 («01M01D1997Y(WED)»), D | PRD, d1+D, d1−D | REPEAT |
| Depreciation | n, I%, PV, FV, j, Y−1 | SL, FP (FP › FP, I%), SYD, DB | REPEAT, TABLE (poi REPEAT, GRAPH) |
| Bond Calculation | d1, d2, RDV, CPN, PRC, YLD | PRC (PRC, INT, CST), YLD | REPEAT, MEMO, GRAPH |

- **Compound**: il valore risolto va nella variabile e nel campo; I% con il
  metodo di Newton e la bisezione di ripiego (§4).
- **Cash Flow**: i flussi sono la List n condivisa con Run-Matrix e Statistics
  (CF₀ in testa, al più 255 valori: n fino a 254).
- **Amortization**: INT con il segno di PMT (7-9); con BEGIN la prima rata ha
  INT = 0 e PRN = PMT; con P/Y ≠ C/Y il tasso I%' di 7-10. n e FV servono al
  grafico.
- **Days**: su d1 o d2 una cifra (o EXE) apre «Input a Date»: mese, giorno,
  anno con EXE dopo ognuno (391); intervallo 1/1/1901–31/12/2099; con Date
  Mode 360 PRD segue le regole dei 360 giorni e d1±D danno «Argument ERROR».
- **Depreciation**: righe j = 1…n, più la n+1 con Y−1 ≠ 12; **FP › I%**
  calcola il rapporto che porta PV a FV in n anni e lo mette nel campo; TABLE
  con j, la quota (rossa) e RDV (blu) (394).
- **Bond**: cedole all'indietro dal rimborso d2 di 12 o 6 mesi (regola di fine
  mese), N, A, B, D con 365 (giorni reali) o 360; PRC è il prezzo secco per
  100 (negativo: si paga), INT il rateo (negativo), CST il prezzo con il rateo;
  YLD dal PRC; il valore calcolato va nel campo. **MEMO**: PRD, N, A, B, D; con
  365 **EXE** mostra le date delle cedole «CPD=01M01D2012Y(SUN)» dal rimborso
  all'indietro, poi di nuovo MEMO (397). Intervallo 1/1/1902–31/12/2097.

## 3. Grafici

**F6 GRAPH** dal risultato (Simple, Compound, Cash, Amortization, Bond) o
dalla TABLE (Depreciation). V-Window automatica (asse orizzontale sempre
visibile), niente Zoom, Scroll, Sketch, V-Window, Axes, Grid, Dual Screen.
**SHIFT F1 TRACE**: ▶ voce seguente, ◀ precedente (cicliche), i valori in
basso; EXIT chiude TRACE, un altro EXIT torna ai campi. **SHIFT 5 FORMAT**:
colore (= Graph Color).

| Pagina | Disegno | TRACE |
|---|---|---|
| Simple | barre PV (tempo 0) e SFV (tempo 1), quadratino a SI | PV → SI → SFV |
| Compound | un flusso per periodo (PV, PMT, FV) | n e i flussi di quel tempo |
| Cash | barre CFₖ | n e CF |
| Amortization | saldi BALₖ uniti a punti | n = 1, 2…: INT e PRN |
| Depreciation | barre RDVⱼ e quadratini rossi delle quote | j, quota, RDV |
| Bond | CST alla data d'acquisto, cedole (quadratini), RDV + cedola al rimborso | data e flussi |

## 4. Metodi iterativi e tolleranze

I% (Compound), IRR (Cash) e YLD (Bond): Newton dal 1 % per periodo (IRR 10 %,
YLD = CPN), poi, se esce dal dominio o non converge, bisezione su una griglia
fitta vicino a 0 con l'intervallo più vicino alla partenza; il risultato vale
se il residuo è ≤ 1E−9 della scala dei dati, altrimenti «Math ERROR: … non
trovato». Con più radici (IRR) si sceglie quella più vicina al 10 %.

## 5. Funzioni in Run-Matrix e in Program

- **OPTN › FINANCE** (due livelli): SIMPLE (SI, SFV), COMPND (n, I%, PV, PMT,
  FV), CASH (NPV, IRR, PBP, NFV), AMORTZN (BAL, INT, PRN, ΣINT, ΣPRN), CONVERT
  (EFF, APR), COST (Cost, Sell, Margin), DAYS (PRD), BOND (PRC, YLD); tutte
  anche nel CATALOG. **VARS › FINANCE**: n, I%, PV, PMT, FV, P/Y, C/Y.
- `Smpl_SI(n,I%,PV)`, `Smpl_SFV(…)` e `Days_Prd(MM1,DD1,YYYY1,MM2,DD2,YYYY2)`
  seguono Date Mode; `Cmpd_n(I%,PV,PMT,FV[,P/Y,C/Y])`, `Cmpd_I%(n,PV,PMT,FV…)`,
  `Cmpd_PV(n,I%,PMT,FV…)`, `Cmpd_PMT(n,I%,PV,FV…)`, `Cmpd_FV(n,I%,PV,PMT…)`
  (P/Y e C/Y omessi = 12) seguono Payment e **salvano argomenti e risultato
  nelle variabili**; `Amt_…(PM1,PM2,I%,PV,PMT,P/Y,C/Y)` seguono Payment;
  `Cash_…(I%,Csh)`, `Cnvt_…(n,I%)`, `Cost(Sell,Margin)`, `Sell(Cost,Margin)`,
  `Margin(Cost,Sell)`; `Bond_PRC(MM1,DD1,YYYY1,MM2,DD2,YYYY2,RDV,CPN,YLD)` =
  lista {PRC, INT, CST} e `Bond_YLD(…,PRC)` seguono Date Mode e Periods/YR.
- Comandi **DateMode365**, **DateMode360**, **PmtBgn**, **PmtEnd**,
  **PeriodsAnnual**, **PeriodsSemi**: dalla riga di Run-Matrix, dal CATALOG e
  nei programmi con `fx_command("PmtBgn")` (C), `fx::command` (C++),
  `Fx.Command` (C#), `Fx.command` (Java).
- Libreria **fx** di Program (oltre alle funzioni FX-08 della v1.20.0, che non
  cambiano): `fx_cost`, `fx_sell`, `fx_margin`, `fx_bond_prc`, `fx_bond_yld`
  (C), `fx::cost`… `fx::bondPrc`, `fx::bondYld` (C++), `Fx.Cost`…
  `Fx.BondPrc`, `Fx.BondYld` (C#), `Fx.cost`… `Fx.bondPrc`, `Fx.bondYld`
  (Java); bond con Date Mode e Periods/YR. del SET UP; e ogni funzione del
  manuale con `calc("Bond_YLD(…)")`.
- Sul Raspberry Pi Pico 2 W le funzioni restano quelle della v1.16.0.

## 6. File, record, integrazioni

- `.pcfin` **v2** (SET UP, tutte le pagine, l'ultimo calcolo, le variabili
  TVM); i v1 della v1.17.0 si aprono e i loro flussi vanno in List 1 se è
  vuota.
- Sezione del record **`0x010B` v2** (la v1 si legge); tornando alla v1.27.0
  la v2 resta conservata e isolata.
- Striscia **«Financial»** di eActivity: riapre la schermata del risultato
  dell'ultimo calcolo (o i campi).
- **MEMORY**: voce «FINANCE» (cancella SET UP e pagine; le variabili TVM sono
  di VARS e restano).

## 7. Differenze dalla fx-CG50

Schermo e tasti della PicoCalc; testata al posto della barra di stato; ▶ al
posto di ▷; Program in C/C++/C#/Java al posto del Casio BASIC; messaggi in
italiano dopo il nome Casio, errori interni come «Math ERROR»; OPTN →Ans;
FINANCE nel record e nel `.pcfin`, non in `FINANCE.g3m`. Voci da confermare
sulla calcolatrice (manuale inglese non disponibile): I% di FP, SYDₙ₊₁, regola
di fine mese delle cedole, testo del TRACE di Compound, Cash e Bond (V1–V5
dell'analisi, prove HW).
