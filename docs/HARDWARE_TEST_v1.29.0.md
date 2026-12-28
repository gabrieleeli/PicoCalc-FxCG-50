# Collaudo su PicoCalc fisica — v1.29.0 (Spreadsheet alla parità)

Questa procedura verifica sul dispositivo la v1.29.0
([reports/SVILUPPO_v1.29.0.md](reports/SVILUPPO_v1.29.0.md)): sulla **Pimoroni
Pico Plus 2 W** Spreadsheet è alla parità con il capitolo 9 della fx-CG50 ed è
**Available** ([SPREADSHEET.md](SPREADSHEET.md)). Il **Raspberry Pi Pico 2 W è
congelato**: la sua immagine è quella della v1.28.0 salvo la versione e la data.
**Nessuna voce è stata provata su hardware**: fino a quando i risultati non
arrivano dal dispositivo nessuna voce è dichiarata provata. Riportare per ogni
prova l'esito (OK / KO / non eseguita), le righe di log richieste e, dove
indicato, una foto o un tempo.

Le prove **HW-01…HW-506** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.28.0](HARDWARE_TEST_v1.28.0.md))
restano valide con il firmware 1.29.0, salvo quelle di Spreadsheet della v1.17.0
(la modalità Base è sostituita: valgono le prove qui sotto). Prove aggiuntive:
**HW-507…HW-528**, sulla Plus salvo dove indicato. HW-510…HW-516, HW-518 e
HW-520…HW-522 confrontano le scelte V1–V11 dell'analisi (§9) con una **fx-CG50
vera**, se disponibile.

## 0. Preparazione

1. UF2 della release `v1.29.0` (`picocalc_fxai_pico_plus_2w-v1.29.0.uf2`,
   `picocalc_fxai_pico2w-v1.29.0.uf2`) e della **v1.28.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Una Plus con la v1.28.0 e un foglio aperto (testi senza virgolette, numeri,
   formule) e, sulla microSD, un `PICOCALC/SHEET/*.pcsheet` salvato con la v1.28.0.
4. Un PC per leggere la microSD e una seconda microSD.

## 1. Avvio, migrazione, Pico 2 W

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-507 | Dalla v1.28.0 alla **v1.29.0**: Spreadsheet (icona senza triangolo), poi OPEN del `.pcsheet` della v1.28.0 | il foglio aperto c'è ancora: i testi restano testi (barra a sinistra), i numeri e le formule sono gli stessi; anche il file si apre | foto, log |
| HW-508 | **Raspberry Pi Pico 2 W** con la v1.29.0: SYSTEM › INFO, Statistics, eActivity | versione 1.29.0, tutto come nella v1.28.0, nessuna modalità nuova | foto |

## 2. Celle e ricalcolo

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-509 | Tabella PRICE/QUANTITY/TOTAL (9-11) con GRAB e COPY/PASTE della formula (399–402) | 525, 780, 1560; C4 = `=A4×B4` | foto |
| HW-510 | (V1) A1 = `"abc`, B1 = `=A1+1` su PicoCalc e fx-CG50 | PicoCalc ERROR; riportare la fx-CG50 | foto delle due |
| HW-511 | (V5) Auto Calc Off, A1 = 7, poi C1 = `=B1×2` su PicoCalc e fx-CG50 | PicoCalc: si calcola solo C1 | foto delle due |
| HW-512 | (V11) Tutto il foglio selezionato (← ← dalla colonna A): barra F1–F6 su PicoCalc e fx-CG50 | PicoCalc: EDIT, DELETE (= tutto), INSERT, CLEAR (405) | foto delle due |
| HW-513 | (V4) COPY di una cella colorata con una condizione su PicoCalc e fx-CG50 | PicoCalc: formato e condizione copiati | foto delle due |
| HW-514 | (V10) SORTASC di A1:A4 con A3 vuota su PicoCalc e fx-CG50 | PicoCalc: la cella vuota finisce in fondo | foto delle due |
| HW-515 | (V2) A1:A5 con numeri, B7 = `=CellSum(A1:A5)`, C7 = `=A3`: DELETE della riga 3, poi INSERT di due righe prima della 2, su PicoCalc e fx-CG50 | PicoCalc: B = `=CellSum(A1:A4)` poi `=CellSum(A1:A6)`, C = `=A?` | foto delle due |
| HW-516 | (V3) `=CellMean(A1:A4)` e `=CellSum(C1:C3)` con vuote e testi su PicoCalc e fx-CG50 | PicoCalc: contano solo i numeri; CellSum di niente = 0 | foto delle due |
| HW-517 | Ricalcolo grande: A1 = 1, A2 = `=A1+1` con FILL su A2:A999; cambiare A1; RECALCS e subito AC | la tastiera risponde durante il calcolo; dopo AC le prime celle hanno il valore nuovo, le altre il vecchio | tempo del ricalcolo intero (s) |

## 3. Formati, grafici, STORE

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-518 | (V6) L'esempio B3:C4 di 9-25 (418–420), poi una cella vuota con la condizione 0≤C≤100, su PicoCalc e fx-CG50 | B3 e C3 blu su magenta chiaro, B4 rosso su giallo, C4 senza formato; la cella vuota senza formato sulla PicoCalc | foto delle due |
| HW-519 | SHIFT 5 con tutti gli otto colori di carattere e di area, Normal e Lighter | colori distinguibili e testo leggibile sul pannello | foto |
| HW-520 | (V7) Selezionare A1:B6 con l'intestazione in riga 1 e GRAPH1 su PicoCalc e fx-CG50 | PicoCalc: l'intestazione si salta | foto delle due |
| HW-521 | (V8) La torta di 9-32 con etichette di più lettere (427–430), TRACE e SHIFT 5 Blue, su PicoCalc e fx-CG50 | 5.2083 %, 19.791 %, 25.52 %, 41.666 %, 7.8125 %; la cella A4 diventa blu; etichetta = testo della cella | foto delle due |
| HW-522 | (V9) STORE › FILE di due colonne in un List File con dati in List 3 su PicoCalc e fx-CG50 | PicoCalc: List 3 resta; i colori delle celle si vedono in Statistics | foto delle due |

## 4. File, microSD, altre modalità

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-523 | Scrivere un foglio, aspettare 35 s senza tasti, togliere l'alimentazione, leggere la scheda sul PC | `PICOCALC/SHEET/SHEET.pcsheet` c'è; alla riaccensione il foglio è lo stesso | byte del file |
| HW-524 | Modificare il foglio, **estrarre la microSD**, uscire, spegnere, riaccendere senza scheda, reinserirla e uscire di nuovo | avviso «non salvato: SD assente», «!» accanto al nome; il foglio non si perde; con la scheda si salva | foto, log |
| HW-525 | Protezione in scrittura (linguetta) e scheda piena, poi una modifica | avviso, il file di prima intero sul PC | foto |
| HW-526 | Con il foglio SHEET aperto passare alla seconda microSD, che ha un altro `SHEET.pcsheet`, e modificare | il foglio va in `SHEET2.pcsheet`; quello della seconda scheda non cambia | elenco dei file |
| HW-527 | CSV LOAD di un file da PC di 999 × 26 e SAVE·AS; un file con un testo a metà | la percentuale avanza, AC interrompe; «Format ERROR» con riga e colonna | tempi |
| HW-528 | eActivity: striscia SpreadSheet; Geometry › STORE › S-SHT; MEMORY › S-SHEET; ritorno alla **v1.28.0** e poi di nuovo v1.29.0 | la striscia ha un foglio suo; la tabella si apre in Spreadsheet; la v1.28.0 si avvia con Spreadsheet vuota e il resto intatto, e la v1.29.0 ritrova il foglio | foto, log |
