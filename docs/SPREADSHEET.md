# Spreadsheet — guida (v1.29.0, Available)

Solo **Pimoroni Pico Plus 2 W**. MENU › **4**. Parità con il capitolo 9 della
fx-CG50 «Foglio di calcolo» (e 1-37, 3-18…3-20, 10-17, 11-4, 14-64, α-6): voci
SS-01…SS-138 di
[reports/ANALISI_FONTI_v1.29.0.md](reports/ANALISI_FONTI_v1.29.0.md),
sviluppo in [reports/SVILUPPO_v1.29.0.md](reports/SVILUPPO_v1.29.0.md),
collaudo in [HARDWARE_TEST_v1.29.0.md](HARDWARE_TEST_v1.29.0.md). Il manuale è
usato solo come descrizione del comportamento: testi, disegni e codice sono del
progetto.

Un foglio ha 26 colonne (A–Z) e 999 righe; lo schermo ne mostra 5 × 12.

## 1. Celle

| Si scrive | Si ottiene |
|---|---|
| `7+3`, `sin 30`, `A1*2` | una **costante**: il valore si calcola subito e non cambia più |
| `"PRICE` | un **testo** (le virgolette non si mostrano) |
| `=A1*B2+5` | una **formula**, ricalcolata quando cambiano le celle citate |

- Digitare su una cella la sostituisce; **EXE** conferma e passa alla cella
  sotto (o a destra: SET UP › Move), **EXIT** lascia la cella com'era.
  **EDIT › CELL** (anche EXE sulla cella) modifica il contenuto con il cursore
  all'inizio; ↑ ↓ confermano e si spostano. Un errore lascia la casella aperta.
- `*` e `/` si digitano così e si vedono × e ÷; `=` è sulla tastiera.
- Una cella vuota citata vale **0**; una cella con un testo o un errore dà
  **ERROR**. Nella casella, a sinistra, il nome dell'errore.
- Durante l'immissione: **F1 GRAB** (sceglie una cella o, con SHIFT 8, un
  intervallo sulla griglia: SET lo inserisce), **F2 $**, **F3 :**, **F4 If**,
  **F5 CELL** (Min, Max, Mean, Med, Sum, Prod), **F6 RELATNL** (=, ≠, >, <, ≥,
  ≤). **OPTN** apre il CATALOG (una lettera salta alla voce), **VARS** le
  variabili e le liste.
- Comandi: `CellIf(A1>B1,A1,B1)`, `CellMin(A1:B5)`, `CellMax(`, `CellMean(`,
  `CellMedian(`, `CellSum(`, `CellProd(`; la parentesi finale si può omettere.
  Contano solo i numeri; una cella in ERROR dà ERROR.
- Riferimenti `A1`, `$A1`, `A$1`, `$A$1`; `?` indica una colonna o una riga
  uscita dal foglio. Niente numeri complessi. Al più 255 caratteri per cella.

## 2. Selezione

| Tasti | Selezione |
|---|---|
| **SHIFT 8** (CLIP), poi frecce | intervallo; EXIT annulla e lascia il cursore alla fine |
| ← dalla colonna A | la riga intera (↑ ↓ per cambiarla, SHIFT 8 per più righe) |
| ↑ dalla riga 1 | la colonna intera |
| ancora ← o ↑ | tutto il foglio |
| EDIT › **JUMP** | GO (`B12`, anche `A1:C5`), TOP↑, TOP←, BTM↓, BTM→ |

## 3. Barra F1–F6

| Menu | Voci |
|---|---|
| **FILE** | NEW, OPEN (F1 DELETE nell'elenco), SAVE·AS, RECALCS, CSV (LOAD, SAVE·AS, SET) |
| **EDIT** | CUT, COPY, CELL, JUMP, SEQ ▶ FILL, SORTASC, SORTDES |
| **DELETE** | ROW, COLUMN, ALL; con righe o colonne intere selezionate agisce subito |
| **INSERT** | ROW, COLUMN: tante quante ne copre la selezione |
| **CLEAR** | CONTENT, FORMAT (anche le condizioni), ALL |
| ▶ **GRAPH** | GRAPH1–3, SELECT, SET |
| **CALC** | 1-VAR, 2-VAR, REG, SET |
| **STORE** | VAR, LIST, FILE, MAT, VCT |
| **RECALL** | LIST, FILE, MAT, VCT |
| **CONDIT** | formattazione condizionale |

- **COPY / CUT**: PASTE prende il posto di CUT; con COPY si ripete, EXIT
  finisce. COPY sposta i riferimenti relativi; CUT li lascia com'erano, salvo
  quelli tra celle del blocco, e ricalcola tutto il foglio.
- **SEQ**: Expr, Var, Start, End, Incre, 1st Cell; F6 EXE. Con X²+1 da 2 a 10
  passo 2 → 5, 17, 37, 65, 101. **FILL**: la stessa formula in un intervallo.
  Nei moduli F6 o EXE esegue, → modifica il testo che c'è già.
- **SORT**: una riga o una colonna di sole costanti, altrimenti Syntax ERROR.
- **INSERT / DELETE** aggiornano formule, condizioni e intervalli dei grafici:
  un intervallo si allarga o si restringe, un riferimento a una cella
  cancellata diventa `?` (ERROR). Se dei dati uscirebbero da A1:Z999: Range
  ERROR e niente cambia.
- Le modifiche lunghe mostrano la percentuale: **AC** le annulla del tutto.

## 4. Ricalcolo

Con **Auto Calc On** (SET UP) il foglio si ricalcola a ogni modifica e
all'apertura; con **Off** si calcola solo la formula appena scritta e il resto
con **FILE › RECALCS**. Il ricalcolo gira a passi: si può continuare a
lavorare; **AC** lo ferma e le celle già ricalcolate tengono il valore nuovo.
Una formula che cita sé stessa, anche attraverso altre: **Circular ERROR**.

## 5. Formati e condizioni

- **SHIFT 5**: 1 Char Color, 2 Area Color (1 Black, 2 Blue, 3 Red, 4 Magenta, 5
  Green, 6 Cyan, 7 Yellow, 8 White), 3 Paint Style (Normal pieno, Lighter
  chiaro); **EXIT** = OK, **AC** = annulla. Vale per tutte le celle selezionate.
- **CONDIT**: due condizioni per cella, la prima vince sulla seconda ed
  entrambe sul formato diretto.
  - *Value Of Cell*: V1≤C≤V2, C<V1 o V2<C, =, ≠, >, <, ≥, ≤; il valore è un
    calcolo fissato alla conferma; con = e ≠ anche ERROR e BLANK.
  - *Expression*: per esempio `A1>B1 And A1<100`, `C2=BLANK`, `A1="ok"`,
    `CellSum(A1:B5)>50`; F2 TYPE dà $, ERROR, BLANK, And, Or. I riferimenti
    relativi partono dalla prima cella selezionata e seguono le altre.
  - *Format*: F1 SETFORM, F2 NOFORM. **EXIT** applica alla selezione.
  - Con il cursore su una cella con condizioni, un'icona nella barra di stato.

## 6. Grafici e statistiche

Selezionare le celle, poi GRAPH o CALC: sono le schermate di
[Statistics](STATISTICS.md) (tutti i tipi di grafico, CALC, DRAW, V-WIN) con gli
intervalli di celle al posto delle liste.

- Una colonna → X; due → X e Y; tre → X, Y e Frequency. Per Pie e Bar la prima
  colonna è Category (le etichette) e le altre i dati. In SET ogni intervallo si
  cambia con F1 CELL (F1 `:` mentre si scrive).
- Le righe con una cella vuota, un testo o un errore si saltano: si può
  selezionare anche l'intestazione.
- **SHIFT F1 TRACE** (nella torta ↑ ↓ tra le fette). **Color Link** usa i
  colori delle celle; in TRACE **SHIFT 5** cambia il colore dell'elemento e
  della sua cella.
- Le liste, gli StatGraph e i risultati di Statistics non cambiano; scrivono
  fuori dal foglio solo % Sto Mem, Resid List e COPY (Yn).

## 7. STORE e RECALL

- **STORE**: VAR da una cella con un numero; LIST da una riga o da una colonna;
  FILE (1–6): la prima colonna in List 1, la seconda in List 2…; MAT; VCT. Celle
  vuote, testi ed errori diventano 0. LIST e FILE portano con sé il colore di
  ogni dato, che Statistics mostra nell'editor.
- **RECALL** dalla cella «1st Cell»: LIST in basso o a destra (Move), FILE, MAT,
  VCT. Le celle ricevono costanti; colore del testo dalle liste, area e stile
  iniziali. Oltre A1:Z999: Range ERROR.

## 8. File e Auto Save

I fogli sono file `.pcsheet` in `PICOCALC/SHEET`; all'inizio c'è **SHEET**.
**NEW** con il nome di un file che c'è già lo apre.

- Il foglio aperto è sempre anche nella memoria interna: spegnendo non si perde
  niente, con o senza scheda.
- Il file si scrive da solo, **solo se il foglio è cambiato**: uscendo dalla
  modalità, prima di NEW e OPEN, e dopo 30 secondi senza tasti (al più una volta
  al minuto).
- Senza scheda, con la scheda piena, protetta o estratta: un avviso, **«!»**
  accanto al nome, e un nuovo tentativo più tardi. NEW e OPEN chiedono conferma
  prima di sostituire un foglio non salvato.
- Se sulla scheda c'è un file diverso con lo stesso nome, il foglio va in un
  nome libero (SHEET2…): il file non si sovrascrive.
- **CSV** (`PICOCALC/CSV`): LOAD sostituisce tutto il foglio; un dato non
  numerico dà l'errore con riga e colonna, più di 26 colonne o 999 righe
  «Invalid Data Size»; la prima riga con virgolette si ignora. SAVE·AS scrive i
  valori mostrati, gli errori come campi vuoti, i testi tra virgolette. SET:
  separatore e simbolo decimale.

I fogli delle versioni precedenti si aprono; i testi scritti senza virgolette
restano testo. Il file nuovo (versione 2) non si apre con le versioni ≤ 1.28.0.

## 9. SET UP (SHIFT MENU)

Auto Calc **On**/Off, Show Cell **Val**/Form (le formule al posto dei valori),
Move **Low**/Right (EXE, SEQ, RECALL › LIST), e le voci condivise: Stat Wind,
Resid List, Q1Q3 Type, Angle, Display.

## 10. Altrove

- **eActivity**: la striscia *SpreadSheet* ha un foglio suo dentro il documento
  (niente NEW né Auto Save; SAVE·AS ne esporta una copia).
- **MEMORY**: voce S-SHEET (il foglio aperto e le impostazioni); i file in FILES.
- **Geometry**: Display Table › STORE › S-SHT salva la tabella di animazione in
  un foglio nuovo.

## 11. Limiti e differenze

26 000 celle (3 000 senza PSRAM) e 448 KB di dati per foglio; un file già più
grande si apre e resta sulla scheda. La memoria interna tiene in tutto 512 KB
(foglio, liste, matrici, grafici…): se non bastano un avviso lo dice, e il foglio
si salva comunque nel suo `.pcsheet`. Le differenze dalla fx-CG50 (schermo 5 × 12,
tasti, file sulla microSD, ▶, CSV in una cartella) e le voci ancora da
confermare su una calcolatrice vera sono in
[ANALISI_FONTI §6 e §9](reports/ANALISI_FONTI_v1.29.0.md#6-differenze-inevitabili-dalla-fx-cg50).
Formato dei file: [FILE_FORMATS.md](FILE_FORMATS.md).
