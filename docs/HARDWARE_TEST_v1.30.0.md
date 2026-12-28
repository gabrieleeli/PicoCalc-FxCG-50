# Collaudo su PicoCalc fisica — v1.30.0 (Picture Plot alla parità)

Questa procedura verifica sul dispositivo la v1.30.0
([reports/SVILUPPO_v1.30.0.md](reports/SVILUPPO_v1.30.0.md)): sulla **Pimoroni
Pico Plus 2 W** Picture Plot è alla parità con il capitolo 15 della fx-CG50 ed è
**Available** ([PICTURE_PLOT.md](PICTURE_PLOT.md)). Il **Raspberry Pi Pico 2 W è
congelato**: la sua immagine è quella della v1.29.0 salvo la versione e la data.
**Nessuna voce è stata provata su hardware**: fino a quando i risultati non
arrivano dal dispositivo nessuna voce è dichiarata provata. Riportare per ogni
prova l'esito (OK / KO / non eseguita), le righe di log richieste e, dove
indicato, una foto o un tempo.

Le prove **HW-01…HW-528** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.29.0](HARDWARE_TEST_v1.29.0.md))
restano valide con il firmware 1.30.0, salvo quelle di Picture Plot della
v1.17.0 (la modalità Base è sostituita: valgono le prove qui sotto). Prove
aggiuntive: **HW-529…HW-550**, sulla Plus salvo dove indicato. HW-531, HW-532,
HW-535, HW-537…HW-539 e HW-541 confrontano le scelte V1–V8 dell'analisi
([reports/ANALISI_FONTI_v1.30.0.md](reports/ANALISI_FONTI_v1.30.0.md) §9) con una
**fx-CG50 vera**, se disponibile.

## 0. Preparazione

1. UF2 della release `v1.30.0` (`picocalc_fxai_pico_plus_2w-v1.30.0.uf2`,
   `picocalc_fxai_pico2w-v1.30.0.uf2`) e della **v1.29.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Sul PC: `python3 tools/pict_tool.py demo IMMAGINI` (FONTANA, GRIGLIA, PALLA)
   e due fotografie convertite con `topict`, più una sequenza di 30 foto con
   `tobook`; tutto copiato in `PICOCALC/PICT` della microSD.
4. Una Plus con la **v1.29.0**, un punto messo in Picture Plot (modalità Base) e
   un `PICOCALC/PPLOT/*.pcplot` salvato con la v1.29.0.

## 1. Avvio, file, aggiornamento

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-529 | Aggiornare dalla v1.29.0 con lo stato della Base; aprire Picture Plot | l'immagine della Base con i suoi punti e la finestra; nessun `[fault]` | foto, log |
| HW-530 | Primo ingresso dopo MEMORY › PICTPLOT: lista dei file, cartelle PICT, CAPT, PPLOT, DETAIL e anteprima di una foto e di un flipbook | lista, dettagli, anteprima leggibili | foto |
| HW-531 | (V1) EXIT sulla schermata Picture Plot, su PicoCalc e fx-CG50 | PicoCalc: nessun effetto | foto delle due |
| HW-532 | (V2) Coordinate del puntatore nel modo Plot con Coord On e Off, su PicoCalc e fx-CG50 | PicoCalc: X e Y in basso con Coord On | foto delle due |
| HW-533 | FILE › SAVE e SAVE·AS in una sottocartella; leggere la scheda sul PC | `.pcpict` identico byte per byte, `.pcplot` accanto; la copia si apre anche con la v1.29.0 e su un Pico 2 W (senza punti) | `sha256sum`, foto |
| HW-534 | Aprire il `.pcplot` della v1.29.0 dalla cartella PPLOT | sfondo, punti, finestra e regressione della Base | foto |

## 2. Plot, fotogrammi, EDIT

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-535 | (V7) PLAY Auto di un flipbook di 30 fotogrammi, su PicoCalc e fx-CG50 | tre giri; PicoCalc 300 ms per fotogramma; nessun salto | tempo dei tre giri |
| HW-536 | Plot su una foto: frecce tenute premute, SHIFT, tasti 1–9, 50 punti, UNDO due volte; flipbook: un punto per fotogramma fino al 30° | puntatore fluido; «Too many plots» al 31° punto del flipbook | foto, tempo di un ridisegno |
| HW-537 | (V3) RECALL in Plot List di una lista più lunga e di una più corta dei punti, su PicoCalc e fx-CG50 | PicoCalc: righe aggiunte con 0 o tolte | foto delle due |
| HW-538 | (V8) AXTRANS con Axtrans Wind Manual, su PicoCalc e fx-CG50 | PicoCalc: asse verticale adattato ai punti, SHIFT F3 lo cambia | foto delle due |
| HW-539 | (V4) AXTRANS senza punti, su PicoCalc e fx-CG50 | PicoCalc: Argument ERROR | foto delle due |
| HW-540 | EDIT su un flipbook: il fotogramma cambia con il punto scelto, il punto lampeggia | lampeggio leggibile (250 ms) | foto |

## 3. Analisi

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-541 | (V5, V6) REG X² e DRAW, poi un punto spostato con EDIT; VARS › STAT in Run-Matrix prima e dopo, su PicoCalc e fx-CG50 | PicoCalc: la regressione si toglie dopo EDIT; x̂ e ŷ di Statistics non cambiano | foto delle due |
| HW-542 | REG Sin e Logistic con 30 punti, AC durante il calcolo | risultati, AC interrompe | tempi |
| HW-543 | TRACE: regressione, una Y= e i punti con ↑/↓; SHIFT 5 FORMAT su un punto | il colore del punto anche in Plot List | foto |
| HW-544 | G-SOLVE ROOT e ∫dx sulla regressione disegnata; SKETCH Tangent con Sketch Color | risultati come in Graph | foto |
| HW-545 | DefG: solo «Y» in F3, nessun MODIFY; MODIFY dalla schermata su Y=AX²+B | Step, valori, COPY | foto |
| HW-546 | AXTRANS T-Y e T-X con le tre disposizioni, Cutout, P-LINK, REG a destra | separazione e lampeggio leggibili | foto, tempo di un ridisegno |

## 4. Schermo, microSD, altre modalità

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-547 | Fade I/O 0 %, 50 %, 100 % su una foto; leggibilità di punti e grafici sul pannello | 100 % tutto bianco, punti nitidi | foto |
| HW-548 | Le tre forme dei punti con i sette colori, sopra una foto chiara e una scura | forme distinguibili | foto |
| HW-549 | SAVE·AS di un flipbook da 4 MB; estrarre la microSD durante il salvataggio; AC durante il salvataggio | «Salvataggio...» con la tastiera che risponde; mai un file a metà sul PC | log, elenco dei file |
| HW-550 | Sfondo di Graph con un'immagine salvata da Picture Plot; striscia «Picture Plot» di eActivity; MEMORY › PICTPLOT; ritorno alla **v1.29.0** e poi di nuovo v1.30.0 | lo sfondo si vede senza punti; la striscia ha il suo stato; la v1.29.0 isola la sezione `0x0111` v2 (Picture Plot vuota) e il resto è intatto; la v1.30.0 la ritrova | foto, log |
