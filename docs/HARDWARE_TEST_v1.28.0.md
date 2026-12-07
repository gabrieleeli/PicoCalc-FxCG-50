# Collaudo su PicoCalc fisica — v1.28.0 (Financial alla parità)

Questa procedura verifica sul dispositivo la v1.28.0
([reports/SVILUPPO_v1.28.0.md](reports/SVILUPPO_v1.28.0.md)): sulla **Pimoroni
Pico Plus 2 W** Financial è alla parità con il capitolo 7 della fx-CG50 ed è
**Available** ([FINANCIAL.md](FINANCIAL.md)). Il **Raspberry Pi Pico 2 W è
congelato**: la sua immagine è quella della v1.27.0 salvo la versione.
**Nessuna voce è stata provata su hardware**: fino a quando i risultati non
arrivano dal dispositivo nessuna voce è dichiarata provata. Riportare per ogni
prova l'esito (OK / KO / non eseguita), le righe di log richieste e, dove
indicato, una foto o un tempo.

Le prove **HW-01…HW-484** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.27.0](HARDWARE_TEST_v1.27.0.md))
restano valide con il firmware 1.28.0, salvo quelle di Financial della v1.17.0
(il modulo Base è sostituito: valgono le prove qui sotto). Prove aggiuntive:
**HW-485…HW-506**, sulla Plus salvo dove indicato. Le prove HW-496, HW-497,
HW-499, HW-503 e HW-489 confrontano le scelte V1–V5 dell'analisi con una
**fx-CG50 vera** (se disponibile): il manuale inglese non si è potuto
consultare.

## 0. Preparazione

1. UF2 della release `v1.28.0` (`picocalc_fxai_pico_plus_2w-v1.28.0.uf2`,
   `picocalc_fxai_pico2w-v1.28.0.uf2`) e della **v1.27.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Una Plus con la v1.27.0 in cui Financial (Base) ha Payment BGN e i flussi
   {-1000, 300, 400, 500} e, sulla microSD, un file `PICOCALC/FIN/*.pcfin`
   salvato con la v1.27.0 (versione 1); List 1 vuota.
4. Un Raspberry Pi Pico 2 W con la v1.27.0. Se possibile una fx-CG50.

## 1. Aggiornamento

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-485 | Plus: aggiornamento **v1.27.0 → v1.28.0**; MENU › C | nessun avviso; nel menu principale Financial senza il triangolo di «Base» (schermata 128); toast «Flussi della v1.17.0 in List 1» e List 1 = {-1000, 300, 400, 500}; SET UP con Payment BEGIN; SYSTEM › INFO «1.28.0» | foto, log |
| HW-486 | **Pico 2 W**: aggiornamento v1.27.0 → v1.28.0 | identico alla v1.27.0 (le stesse 23 modalità, Financial non presente, OPTN › TVM di Run-Matrix invariato); INFO 1.28.0 | foto |

## 2. Menu, SET UP, grafici

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-487 | Menu Financial(1/2), F6, Financial(2/2) (376, 377); SHIFT MENU (378) con ← → su ogni voce | due schermate con le righe e i F-tasti; SET UP con Payment, Date Mode, Periods/YR., Graph Color, Label, Background, Fade I/O; le scelte restano dopo un riavvio | foto |
| HW-488 | Simple Interest n=90, I%=7.25, PV=−1500: F1 SI (380), F6 GRAPH, SHIFT F1 TRACE e ▶ ◀ (381); SHIFT 5 FORMAT Red; Label On; Background PICT 1 con Fade 50 % | «SI=26.81506849»; TRACE PV → SI → SFV a giro; barre rosse; CASH e TIME; l'immagine schiarita dietro alle barre | foto |
| HW-489 | (V5) Le stesse prove di HW-488 e di Compound (HW-491) su una fx-CG50 | testi e ordine del TRACE come sulla calcolatrice (riportare le differenze) | foto delle due |
| HW-490 | Tempi: grafico di Compound con n = 360 e TRACE tenuto premuto; Depreciation con n = 99 e TABLE | disegno sotto 100 ms; TRACE fluido; tabella immediata | tempi |

## 3. Pagine

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-491 | Compound: n=10, PV=−100, PMT=0, FV=200, P/Y=C/Y=1, F2 I% (382); REPEAT; F4 AMORTZN; F6 GRAPH (383) | «I%=7.177346254» anche nel campo e in VARS › FINANCE › I%; Amortization con le stesse variabili; barre a 0 e a 10 | foto |
| HW-492 | Compound BEGIN: n=360, I%=6, PV=100000, FV=0, P/Y=C/Y=12, F4 PMT | «PMT=−596.5676867» (con END −599.5505252) | foto |
| HW-493 | Cash Flow: F6 LIST 6, F5 ▶LIST con −1000, 300, 400, 500 (384), I%=8, NPV (385), IRR, PBP, NFV, GRAPH con TRACE (386) | NPV=17.62942641; IRR=8.896339469; PBP e NFV del riferimento; TRACE «n=k  CF=…» | foto |
| HW-494 | Amortization PM1=1, PM2=12, n=12, I%=6, PV=10000, PMT=−860.6642971: INT, ΣINT (387), GRAPH e TRACE (388) | INT=−50; ΣINT=−327.9715648; TRACE dalla rata 1 | foto |
| HW-495 | Conversion n=4, I%=12: ▶EFF (389), ▶APR; Cost/Sel/Margin Sel=2000, Mrg=15: COST (390), Mrg=100 e SELL | EFF=12.550881; Cst=1700; «Math ERROR» con Mrg=100 | foto |
| HW-496 | (V1) Depreciation n=5, PV=12000, FV=1000, F2 FP › I% su PicoCalc e fx-CG50 | I%=39.16356581 (riportare il valore della fx-CG50) | foto delle due |
| HW-497 | (V2) Depreciation SYD con n=5, PV=12000, FV=0, Y−1=6, j=6 su PicoCalc e fx-CG50 | il valore SYD₆ della PicoCalc segue la formula del manuale alla lettera; riportare quello della fx-CG50 | foto delle due |
| HW-498 | Depreciation con i valori iniziali: SYD (393), TABLE (394), GRAPH (395), TRACE | SYD=4000; tabella 4000/3200/2400/1600/800 e RDV 8000/4800/2400/800/0; barre blu e quadratini rossi | foto |
| HW-499 | (V3) Bond Semi con d2 = 31/8/2034 e d1 = 10/2/2024: MEMO su PicoCalc e fx-CG50 | PicoCalc: N=22, A e B intorno al 29/2/2024 (regola di fine mese); riportare quelli della fx-CG50 | foto delle due |
| HW-500 | Days: «Input a Date» (391) 8, 15, 2026; D=100; d1+D (392); PRD; SET UP 360 e d1−D | «d1+D=11M23D2026Y(MON)»; con 360 «Argument ERROR» | foto |
| HW-501 | Bond Annual 365: d1=1/1/2009, d2=1/1/2012, RDV=100, CPN=3, YLD=2.456148579: PRC (396), MEMO (397) con EXE, GRAPH (398) | PRC=−101.5545715, INT=0, CST=−101.5545715; PRD=1095, N=3, A=0, B=365, D=365; EXE: CPD=01M01D2012Y(SUN) e le altre due; con 360 EXE non fa nulla | foto |

## 4. Run-Matrix, Program, errori

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-502 | Run-Matrix: OPTN › FINANCE › SIMPLE › SI: `Smpl_SI(730,5,300)` e `Smpl_SFV(730,5,300)` (7-20); `Cmpd_FV(12,5,-1000,0)` e VARS › FINANCE; `PeriodsSemi`, `Bond_PRC(3,15,2026,9,15,2031,100,4.5,5)`; CATALOG › Bond_YLD( | −30 e −330; FV nelle variabili (n=12, P/Y=12); lista {PRC, INT, CST}; i comandi non aprono il grafico | foto |
| HW-503 | (V4) IRR di {100, 50, 60} e `Cash_IRR({100,50,60})` su PicoCalc e fx-CG50 | PicoCalc «Math ERROR: IRR non trovato»; riportare il messaggio della fx-CG50 | foto delle due |
| HW-504 | Program C: `fx_command("PmtBgn"); printf("%g", fx_cost(2000,15));` e un programma Java con `Fx.bondYld(…)` | 1700; YLD del riferimento; Payment BEGIN nel SET UP | foto |

## 5. File, record, eActivity, MEMORY

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-505 | OPTN › FILE › SAVE·AS `MUTUO`; riavvio; OPEN `MUTUO`; OPEN del `.pcfin` della v1.27.0 | `PICOCALC/FIN/MUTUO.pcfin` (v2) rimette SET UP, pagine e variabili TVM; il file v1 si apre | foto, byte del file |
| HW-506 | Ritorno alla **v1.27.0** con la sezione `0x010B` v2 nel workspace, poi di nuovo v1.28.0; eActivity: striscia **Financial** dopo un calcolo di Depreciation; MEMORY › FINANCE › DELETE | la v1.27.0 si avvia (Financial ai valori iniziali, il resto intatto) e rifiuta `MUTUO.pcfin` (versione più recente) senza bloccarsi; tornando alla v1.28.0 Financial ha di nuovo i suoi dati; la striscia riapre «SYD=4000»; MEMORY riporta Financial ai valori iniziali | foto, log |
