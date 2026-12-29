# Collaudo su PicoCalc fisica — v1.32.0 (Distribution alla parità)

Questa procedura verifica sul dispositivo la v1.32.0
([reports/SVILUPPO_v1.32.0.md](reports/SVILUPPO_v1.32.0.md)): sulla **Pimoroni
Pico Plus 2 W** Distribution è alla parità con il capitolo 18 della fx-CG50; il
**motore numerico delle distribuzioni è nuovo sulle due schede**, quindi una parte
delle prove riguarda anche il **Raspberry Pi Pico 2 W**. **Nessuna voce è stata
provata su hardware.** Riportare per ogni prova l'esito (OK / KO / non eseguita),
le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-582** delle versioni precedenti restano valide, salvo quelle su
Distribution della v1.18.0, sostituite da quelle qui sotto. Prove aggiuntive:
**HW-583…HW-606**. HW-600…HW-606 confrontano le scelte V1–V11 dell'analisi
([reports/ANALISI_FONTI_v1.32.0.md](reports/ANALISI_FONTI_v1.32.0.md) §9) con una
**fx-CG50 vera**, se disponibile.

## 0. Preparazione

1. UF2 della `v1.32.0` e della `v1.31.0` per le due schede, controllati con
   `sha256sum -c SHA256SUMS` o compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Copia di sicurezza della microSD sul PC.
3. Log USB dall'accensione (righe `[mem]`, `[fault]`).

## 1. Distribution (Pico Plus 2 W)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-583 | Aggiornare dalla v1.31.0 con dati in Distribution, Statistics e un documento eActivity; aprire MENU › O | otto distribuzioni; dietro F6 PD/CD le 24 funzioni con i valori di prima; nessun `[fault]` | foto, log |
| HW-584 | Binomial: F1, x 2, Numtrial 5, p 0.5, Execute; poi 4 EXE | P(X≤2)=0.5, poi P(X≤4)=0.9687 | foto |
| HW-585 | Normal: F1, 36, 2, 35, Execute; 37.5 EXE; ▶ 0.8 EXE | 0.6914; 0.8943; x = 36.683 | foto |
| HW-586 | Gli altri esempi: Poisson ≤X≤ 3, 5, 5; Geometric 1, 3, 0.5; Hypergeometric X= 1, 5, 10, 20; t 0, 1, 1; χ² 1, 3, 1; F 1, 3, 1, 2 | 0.4913; 0.875; 0.1354; 0.25; 0.234; 0.1972 | foto |
| HW-587 | Leggibilità sul pannello: icone di Tail nei tasti, retino, barre tratteggiate, formula in negativo | tutto distinguibile a luce normale e bassa | foto |
| HW-588 | **Tempi** del grafico: Normal; F con 2 000 000 e 2 000 000; χ² con df 1E15; Binomial 99999, 0.5; Hypergeometric 200, 50000, 99999 | da misurare (sul PC sotto 5 ms) | secondi |
| HW-589 | Scrivere veloce un numero nella finestra «Enter Value» | nessuna cifra persa; il grafico segue la scrittura | esito |
| HW-590 | F1 LIMIT, tenere premuto ▶ e poi ◀ per 5 secondi, sulla Normale e su Binomial 99999 | il limite scorre e accelera; p segue; al rilascio si ferma sul valore mostrato | video o esito |
| HW-591 | F5 TABLE, SET 0, 998, 1 su Poisson λ 500; scorrere mentre calcola; AC | si scorre subito; AC torna al grafico | tempo della tabella intera |
| HW-592 | STORE di tutte le colonne in List 1 e lettura in Statistics | quattro liste uguali alla tabella | foto |
| HW-593 | SHIFT 5 dalle tre schermate con ogni colore | testo leggibile anche con Yellow, Cyan, Green | foto |
| HW-594 | PICTURE: STORE, RECALL; sfondo con Fade 60 % e BGV-WIN; estrarre la microSD e riprovare | immagini giuste; senza scheda un messaggio, nessun blocco | foto, log |
| HW-595 | Striscia Distribution in un documento: creare, uscire, riaprire, spegnere, riaprire | si riapre sul grafico lasciato | esito |
| HW-596 | Statistics › DIST › Npd: GphColor Red, DRAW, SHIFT F5, F1, x = 1 | curva rossa, p = 0.2419707245, puntatore sulla curva | foto |
| HW-597 | Link: inviare la voce DIST a un'altra Plus con la v1.32.0 e una con la v1.31.0 | la prima la legge; la seconda la rifiuta con un messaggio e resta com'era | esito |
| HW-598 | Tornare alla v1.31.0, usare Distribution, ripassare alla v1.32.0 | nessun dato perso delle altre modalità; i valori della v1.32.0 tornano | esito |

## 2. Motore numerico sulle due schede

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-599 | **Anche sul Pico 2 W**, Run-Matrix: `ChiCD(0,1000000,1000000)`, `NormCD(8,1E99,1,0)`, `HypergeoPD(500000000,1E9,1E9,2E9)`, `InvTCD(1E-12,5)` | 0.5001880632; 6.220960574E-16; 3.568248231E-05; 393.9569596 | valori, tempi |

## 3. Confronto con una fx-CG50

| # | Prova | PicoCalc | Da riportare |
|---|---|---|---|
| HW-600 | (V1, V2) Ordine delle otto distribuzioni; valori iniziali di ognuna dopo un RESET | ordine degli esempi; Poisson λ 1, Geometric p 0.5, Hypergeometric 1, 1, 2 | foto |
| HW-601 | (V3) Errori: σ = −1, Lower > Upper, Numtrial 100000 | messaggi con il motivo | testi |
| HW-602 | (V4) P(X≥10) della normale standard; x = −1234.5678 | 7E-24; -1234 | foto |
| HW-603 | (V5, V6) Finestra di Normal 2, 35 (SHIFT F3) e SET UP dopo un RESET | 26.2…43.8; Grid Line, Axes Scale, Label On | foto |
| HW-604 | (V7, V10) Seconda pagina di OPTN; AC sul grafico | F1 PICTURE, F2 FadeI/O, F3 BGV-WIN; torna ai parametri | foto |
| HW-605 | (V8) Binomial 5, 0.5, p = 0.8 | x 3, mostrato 0.8125 | che cosa mostra la fx-CG50 |
| HW-606 | (V9, V11) Binomial X= con x 2.5; Ans dopo un calcolo di Distribution | 0; Ans = p | valori |
