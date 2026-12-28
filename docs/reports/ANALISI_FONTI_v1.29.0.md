# Analisi delle fonti — v1.29.0: Spreadsheet alla parità

Scritto **prima** del codice della v1.29.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Spreadsheet** dalla Base della v1.17.0
alla parità completa con il capitolo 9 «Foglio di calcolo» della fx-CG50, così
la modalità passa ad **Available** (niente triangolo ambra, campo `missing`
vuoto).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.28.0
salvo i byte della versione e della data, stessi simboli agli stessi
indirizzi, schermate identiche, `architecture_test` verde con le 23 modalità.
Ogni modifica ai file comuni (`expression.cpp`, `csv_io.cpp`,
`file_store.cpp`, `typed_files.cpp`, `workspace_sections.cpp`,
`app_manager.cpp`, `memory_app.cpp`…) è dietro `FXAI_MODE_SPREADSHEET` con il
codice della v1.28.0 nel ramo `#else`, oppure in file compilati solo per la
Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi, dei menu e dei messaggi); un test per voce; Available solo con la
tabella completa; nessun «TESTED ON HARDWARE» senza prova fisica; schermate
nuove dalla **399**; prove su hardware dalla **HW-507**.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `8ea7717` (v1.28.0, merge della PR #12) | punto di partenza; build di riferimento delle due schede in `/home/user/ref128` (fase 0): Plus 4 081 280 B, Pico 2 W 1 957 784 B |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/SPREADSHEET.md (Base), docs/TESTING.md, ANALISI_FONTI e SVILUPPO v1.28.0 (metodo) | regole, struttura |
| 3 | `include/spreadsheet.hpp`, `src/spreadsheet.cpp` (foglio, Kahn, appunti, sezione `0x0103` v1, `.pcsheet` v1), `src/apps/spreadsheet_app.cpp`; `binding.*`, `expression.*` (`ParseOptions::cellReferences`), `stat_engine.*`, `stat_plot.cpp`, `statistics_plus_app.cpp`, `csv_io.*`, `mode_shell.*` (`TypedFileMenu`), `typed_files.*`, `step_task.*`, `geometry_app.cpp` (tabella di animazione) | la Base da portare alla parità e i moduli da riusare |
| 4 | **Guida dell'utilizzatore fx-CG50, software 3.00, italiano** (623 pagine), letta dalla storia di git (`b527364`) nello scratchpad della sessione, **mai ricommittata**; testo con `pdftotext -layout`, le 46 schermate del capitolo estratte con `pdfimages` e guardate una per una | **capitolo 9 per intero** (9-1…9-36 = PDF 361–396); 1-37 (voci di SET UP Auto Calc, Show Cell, Move, PDF 44); 2-48 (conversioni nei CSV, PDF 95); 3-5 (colore dei singoli dati di una lista), 3-18…3-20 (CSV, PDF 133–135); 6-1…6-11 (grafici e Color Link, PDF 202–212); 10-17 (striscia, PDF 413); 11-4 (S-SHEET nel Memory Manager, PDF 423); 14-64 (STORE › S-SHT, PDF 520); α-4…α-7 (errori, PDF 556–559); la tavolozza a otto colori (Black, Blue, Red, Magenta, Green, Cyan, Yellow, White) da 10-14 |
| 5 | Riferimento numerico indipendente: `tests/spreadsheet_reference.py`, Python puro (solo libreria standard), con un motore di foglio scritto dal manuale senza guardare il C++ | `--check` in CTest |

Lettura dei tasti negli esempi: nell'estrazione del testo `!` = SHIFT, `J` =
EXIT, `w` = EXE, `f`/`c`/`d`/`e` = ↑/↓/←/→ quando sono frecce, `!.` = SHIFT .
(=), `!i` = SHIFT 8 (CLIP), `!f` = SHIFT 5 (FORMAT), `a5` = ALPHA + (").

### 1.1 Esempi numerici del capitolo 9

| # | Pagina | Esempio | Test |
|---|---|---|---|
| X1 | 9-9 | `sin 30` (Deg) senza «=» → **0,5** fissato; `7+3` → **10** | `spreadsheet_test` `constants` |
| X2 | 9-9, 9-10 | SEQ: Expr X²+1, Var X, Start 2, End 10, Incre 2, 1st Cell B1 → B1:B5 = **5, 17, 37, 65, 101** | `spreadsheet_test` `sequence` |
| X3 | 9-11 | PRICE/QUANTITY/TOTAL: 35·15, 52·15, 78·20; `=A2×B2` in C2 copiata in C3, C4 → **525, 780, 1560**; C4 mostra `=A4×B4` | `spreadsheet_flow_test` `priceTable` |
| X4 | 9-12 | `=A1+5` in B1 copiata in C3 → **`=B3+5`** | `spreadsheet_test` `copyRelative` |
| X5 | 9-14 | A1=1, B1 `=A1+5`, C1 `=B1+5` (1, 6, 11); CUT di B1 e PASTE in B2 → B2 `=A1+5` = **6**, **C1 = 5** (B1 vuota vale 0 nella formula) | `spreadsheet_test` `cutKeepsReferences` |
| X6 | 9-15 | CUT di B1:C1 e PASTE in B2 → C2 **`=B2+5`** = 11 | `spreadsheet_test` `cutInnerReferences` |
| X7 | 9-16 | FILL di `=A1×2` in B1:B3 → `=A1×2`, `=A2×2`, `=A3×2`; `=$A$2×2` resta | `spreadsheet_test` `fillFormula` |
| X8 | 9-20 | A1:B5 = 1…10, C1 `=CellSum(A1:B5)` → **55** (anche con GRAB e CLIP) | `spreadsheet_test` `cellCommands`, `spreadsheet_flow_test` `grabClip` |
| X9 | 9-25, 9-26 | B3:C4 = 0, 100, −1, 110; Condition1 C<0 (Red, Yellow, Normal), Condition2 0≤C≤100 (Blue, Magenta, Lighter) → B3 e C3 blu su magenta chiaro, B4 rosso su giallo pieno, C4 senza formato | `spreadsheet_test` `conditionManual`, `spreadsheet_flow_test` `conditionManual` |
| X10 | 9-27 | A1:B5 = (0,5; −2,1) (1,2; 0,3) (2,4; 1,5) (4; 2) (5,2; 2,4), GRAPH1 → dispersione di 5 punti | `spreadsheet_flow_test` `graphScatter` |
| X11 | 9-29 | gli stessi dati, CALC › 2-VAR → x̄ **2,66**, Σx **13,3**, Σx² **50,49**, σx **1,7385051**, sx **1,94370779**, n **5** | `spreadsheet_flow_test` `calcTwoVar` |
| X12 | 9-32, 9-33 | A…E = 10, 38, 49, 80, 15 con i colori rosso, blu, verde, ciano, magenta; Pie, Color Link Category → **5,2083 %, 19,791 %, 25,52 %, 41,666 %, 7,8125 %**; in TRACE FORMAT Blue sulla fetta D → la cella A4 diventa blu | `spreadsheet_flow_test` `pieColorLink`, `pieRecolor` |

## 2. Che cosa dice il manuale (riassunto con parole nostre)

- **Schermata** (9-1, 9-6): nome del file in alto a sinistra della griglia
  quanto ci sta («SHE»), lettere A–Z, righe 1–999, cursore della cella,
  casella di modifica in basso (contenuto della cella, o l'intervallo
  selezionato, o il nome del file con tutto il foglio selezionato).
- **Celle** (9-1, 9-9…9-12): costante = valore fissato al momento
  dell'immissione, anche il risultato di un calcolo senza «=»; testo = inizia
  con le virgolette (che non si mostrano); formula = inizia con «=». Niente
  numeri complessi. Nelle schermate i testi hanno una barra verticale del
  colore del carattere a sinistra e sono tagliati alla larghezza della cella.
- **Menu** (9-2): FILE, EDIT, DELETE, INSERT, CLEAR, ▷, GRAPH, CALC, STORE,
  RECALL, CONDIT; con una riga o una colonna intera selezionata FILE sparisce
  e DELETE e INSERT agiscono subito (schermate 9-6). In immissione: GRAB, $,
  :, If, CELL, RELATNL.
- **File** (9-3…9-5): «SHEET» creato all'ingresso; NEW con un nome (se il file
  c'è già lo apre); OPEN con la lista, F1 DELETE con conferma (cancellare il
  file aperto riporta a «SHEET»); Auto Save a ogni modifica; SAVE·AS con la
  conferma di sostituzione; RECALCS; CSV LOAD, SAVE·AS, SET.
- **Ricalcolo** (9-5): Auto Calc al cambio e all'apertura; RECALCS sempre;
  AC interrompe subito, le celle già ricalcolate tengono il valore nuovo.
- **Selezione** (9-6, 9-7): ← dalla colonna A = riga intera, ↑ dalla riga 1 =
  colonna intera, ancora ←/↑ = tutto; JUMP GO, TOP↑, TOP←, BTM↓, BTM→;
  SHIFT 8 CLIP; EXIT annulla lasciando il cursore alla fine dell'intervallo.
- **EDIT** (9-8…9-17): CELL (modifica, EXIT ripristina); COPY/CUT mettono in
  attesa di PASTE al posto di CUT; PASTE si ripete fino a EXIT; COPY sposta i
  riferimenti relativi, fuori dal foglio «?» ed ERROR; CUT non tocca i
  riferimenti salvo quelli dentro il blocco e ricalcola sempre tutto; SEQ,
  FILL, SORTASC, SORTDES (solo costanti di una riga o di una colonna).
- **DELETE, INSERT, CLEAR** (9-17, 9-18): righe o colonne che contengono la
  selezione; ALL con conferma; INSERT con Range ERROR se dei dati escono dal
  foglio; CLEAR CONTENT, FORMAT (anche le condizioni), ALL.
- **Comandi** (9-19, 9-20): CellIf, CellMin, CellMax, CellMean, CellMedian,
  CellSum, CellProd, parentesi finale facoltativa.
- **FORMAT** (9-13): Char Color, Area Color (otto colori), Paint Style
  Normal/Lighter; OK con EXIT, annulla con AC; valori iniziali Black, White,
  Lighter (schermata).
- **CONDIT** (9-21…9-26): due condizioni per cella, Value Of Cell (□≤C≤△,
  C<□,△<C, C=□, C≠□, C>□, C<□, C≥□, C≤□; ERROR e BLANK con = e ≠) ed
  Expression (menu GRAB, TYPE, :, If, CELL, RELATNL; TYPE = $, ERROR, BLANK,
  And, Or; 255 byte; testo solo in `<cella>=<testo>` e simili); priorità alla
  prima e sul formato diretto; icona nella barra di stato.
- **GRAPH e CALC** (9-27…9-33): le funzioni di Statistics con intervalli di
  celle compilati dalle colonne selezionate; Color Link di Pie e Bar con
  Category, Data, Off; colore cambiato dal grafico nella cella.
- **STORE e RECALL** (9-34…9-36): VAR, LIST, FILE, MAT, VCT / LIST, FILE, MAT,
  VCT, con 0 al posto di vuote, testi ed ERROR (errore per VAR), colori del
  testo ereditati da LIST e FILE, Move per LIST.
- **SET UP** (1-37): Auto Calc On/Off, Show Cell Form/Val, Move Low/Right.
- **Errori** (α-6): Range ERROR, Circular ERROR.
- **Limiti** (9-1, 9-2): 30 KB per file (memoria della calcolatrice): non
  imitati (richiesta del proprietario).

## 3. Stato nella v1.28.0 (Base della v1.17.0)

Griglia A1:Z999 con cinque colonne e tredici righe; «=» formula con
riferimenti, intervalli e liste; ogni immissione che non ha solo cifre e segni
diventa **testo** (`sin 30`, `A1*2`); una cella vuota citata da una formula dà Math
ERROR; ricalcolo completo con Kahn (la costruzione del grafo **non è a
passi**), interrotto = «...» nelle celle non calcolate; CUT/COPY/PASTE/FILL
minimi (FILL dalla cella d'ancora), PASTE con un riferimento fuori dal foglio
rifiutato; F4 LIST colonna ↔ List; F5 CALC; F6 JUMP solo a una cella; SET UP
alterna Auto Calc; file `.pcsheet` v1 (solo i testi) con SAVE·AS a mano; NEW
senza nome. Mancano: SEQ, SORT, DELETE/INSERT di righe e colonne, CLEAR,
comandi Cell…, FORMAT, CONDIT, GRAPH, CALC, STORE/RECALL, CSV, Auto Save,
Show Cell, Move, GRAB, S-SHEET in MEMORY, S-SHT in Geometry.

## 4. Tabella di parità SS-01…SS-138

Stato nella v1.28.0: **F** fatto, **P** parziale, **M** manca. Test: **N** =
`spreadsheet_test` (nucleo puro, fase 2, con il riferimento Python), **I** =
`spreadsheet_flow_test` (controller con i tasti veri, fase 3). «(V)» = da
confermare su una fx-CG50 (§9).

### 4.1 Celle e immissione

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-01 | 9-1, 9-9 | **Costante**: un'immissione senza «=» e senza virgolette si calcola subito e resta fissa (`7+3` → 10, `sin 30` → 0,5) | P (solo numeri) | N `constants`; I `enterConstants` |
| SS-02 | 9-1 | Una costante può citare celle (`A1×2`): il valore è quello del momento, poi non cambia | M | N `constantWithCells`; I `enterConstants` |
| SS-03 | 9-1, 9-10 | **Testo** solo con le virgolette iniziali, che non si mostrano; tutto il resto senza «=» è una costante (`ABC` = A×B×C) | M (ogni non numero è testo) | N `textOnlyQuoted`; I `enterText` |
| SS-04 | 9-1, 9-10 | **Formula** con «=»: valore calcolato, contenuto conservato | F | N `formulas`; I `priceTable` |
| SS-05 | 9-1 | Niente numeri complessi: un risultato non reale è un errore (costante rifiutata, formula ERROR) | P | N `noComplex`; I `enterErrors` |
| SS-06 | 9-10 | Una formula può usare le funzioni del calcolatore (digitate, OPTN = CATALOG, VARS) e le variabili A–Z, le liste | P (solo digitate) | N `formulas`; I `catalogVars` |
| SS-07 | 9-14 | Una cella **vuota** citata da una formula o da una costante vale **0** (schermata: C1 = 5) | M | N `blankIsZero` |
| SS-08 | 9-12, 9-34 | Una formula che cita un testo o una cella in ERROR dà **ERROR** (V) | P | N `errorPropagation` |
| SS-09 | 9-8 | Digitare su una cella la **sovrascrive**: il testo appare a sinistra nella casella di modifica; EXE conferma | F | I `overwrite` |
| SS-10 | 9-8 | **EXIT** durante l'immissione ripristina il contenuto di prima | F | I `exitRestores` |
| SS-11 | 9-8 | **EDIT › CELL**: modifica del contenuto con il cursore di testo all'inizio, ← → lo spostano, EXE conferma, EXIT ripristina | P (EXE) | I `editCell` |
| SS-12 | 9-8, 1-37 | Dopo EXE il cursore va alla riga successiva (Move Low) o alla colonna successiva (Move Right) | P | I `moveAfterEntry` |
| SS-13 | 9-8 | Un errore nell'immissione (Syntax ERROR, Math ERROR in una costante) lascia la casella aperta con il testo e la cella com'era | P | I `enterErrors` |
| SS-14 | 9-11 | Riferimento digitato (`=A1+5`), anche attaccato a una funzione o a un altro riferimento (`=sinA1`, `=2A1`, `=A1B2`) | P (`sinA1` letto come sin(A)·1) | N `gluedReferences` |
| SS-15 | 9-12 | Riferimenti relativi e assoluti `A1`, `$A1`, `A$1`, `$A$1`; tasto **$** nel menu d'immissione | F / M | N `copyRelative`; I `entryMenu` |
| SS-16 | 9-1 | Al più 255 caratteri per cella; oltre, la digitazione si ferma | F | N `cellLimits` |

### 4.2 Griglia, casella di modifica, menu

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-17 | 9-1 | Nome del file nell'angolo della griglia, quanto ci sta, e nella barra di stato | M | I `fileNameShown` |
| SS-18 | 9-1, 9-6 | Casella di modifica: contenuto della cella (numeri e formule a destra), intervallo «A2:B3», nome del file con tutto selezionato | P | I `editBox` |
| SS-19 | 9-11, 9-32 | Testo allineato a sinistra con la barra del colore del carattere, tagliato alla cella; numeri a destra nel formato di Display | P | I `textBar` |
| SS-20 | 9-12, α-6 | Una cella con errore mostra **ERROR** | P («ERR», «Circ») | N `errorPropagation`; I `errorShown` |
| SS-21 | 9-2 | Menu a due pagine: FILE, EDIT, DELETE, INSERT, CLEAR, ▶ / GRAPH, CALC, STORE, RECALL, CONDIT, ▶ | M | I `mainMenu` |
| SS-22 | 9-6 | Con una riga o una colonna intera selezionata: niente FILE, DELETE e INSERT diretti | M | I `wholeRowMenu` |
| SS-23 | 9-2, 9-3 | Menu d'immissione GRAB, $, :, If, CELL (Min, Max, Mean, Med, Sum, Prod), RELATNL (=, ≠, >, <, ≥, ≤); EXIT esce dal sottomenu, poi annulla | M | I `entryMenu` |
| SS-24 | 9-11, 9-12 | **GRAB**: cursore sulle celle, SET inserisce il riferimento, GO, TOP↑, TOP←, BTM↓, BTM→ come JUMP; EXIT annulla GRAB | M | I `grab` |
| SS-25 | 9-20 | GRAB con **CLIP**: EXE (o SET) inserisce l'intervallo `A1:B5` | M | I `grabClip` |

### 4.3 Selezione e JUMP

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-26 | 9-6 | Frecce: una cella alla volta, con scorrimento della griglia | F | I `cursorKeys` |
| SS-27 | 9-6 | ← dalla colonna A: **riga intera** (A2:Z2) | M | I `wholeRow` |
| SS-28 | 9-6 | ↑ dalla riga 1: **colonna intera** (C1:C999) | M | I `wholeColumn` |
| SS-29 | 9-6 | ← con la colonna A selezionata o ↑ con la riga 1 selezionata: **tutto il foglio**, casella con il nome del file | M | I `wholeSheet` |
| SS-30 | 9-7 | **SHIFT 8 CLIP**: il cursore diventa un bordo spesso, le frecce estendono; EXIT annulla e lascia il cursore alla fine | P (EDIT › SELECT) | I `clip` |
| SS-31 | 9-7 | CLIP anche partendo da una riga o da una colonna intera (più righe o colonne) | M | I `clipRows` |
| SS-32 | 9-7 | **JUMP** GO (nome della cella), TOP↑ (riga 1), TOP← (colonna A), BTM↓ (ultima riga), BTM→ (colonna Z) | P (GO) | I `jump` |

### 4.4 File, Auto Save, CSV, ricalcolo

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-33 | 9-1 | All'ingresso c'è il foglio **«SHEET»** | M | I `defaultSheet` |
| SS-34 | 9-3 | **NEW**: nome di 1–8 caratteri, foglio vuoto | P (senza nome) | I `fileNew` |
| SS-35 | 9-3 | NEW con il nome di un file che c'è: lo **apre** senza crearne uno nuovo | M | I `fileNewExisting` |
| SS-36 | 9-3 | **OPEN**: lista dei file, ↑ ↓ ed EXE | F | I `fileOpen` |
| SS-37 | 9-4 | Dalla lista **F1 DELETE** con conferma F1 Yes / F6 No; EXIT torna al foglio | M | I `fileDelete` |
| SS-38 | 9-4 | Cancellare il file aperto riporta a «SHEET» vuoto | M | I `fileDeleteOpen` |
| SS-39 | 9-3 | **SAVE·AS**: nome nuovo; se esiste chiede; No torna al nome | F | I `fileSaveAs` |
| SS-40 | 9-3 | **Auto Save**: il file aperto si salva da solo (decisioni A1–A8) | M | I `autoSaveLeave`, `autoSaveIdle` |
| SS-41 | — | Auto Save con la SD **assente**, **piena**, **protetta** o **estratta**: nessuna perdita (il foglio è nel record), avviso, nuovo tentativo | M | I `autoSaveNoCard`, `autoSaveFull`, `autoSaveProtected` |
| SS-42 | — | Auto Save su una scheda dove c'è un file **diverso** con lo stesso nome: il foglio va in un nome libero, nessuna sovrascrittura | M | I `autoSaveConflict` |
| SS-43 | — | Nessuna scrittura se il foglio non è cambiato; nessun accesso alla SD aprendo la modalità | P | I `autoSaveNoWear`; `storage_split_test` |
| SS-44 | 9-5 | **RECALCS** ricalcola tutte le formule con qualsiasi Auto Calc | P (F5) | I `recalcManual` |
| SS-45 | 9-5 | **AC** ferma subito il ricalcolo; le celle già ricalcolate tengono il valore nuovo, le altre quello vecchio | P («...») | N `recalcInterrupted`; I `recalcAC` |
| SS-46 | 9-5 | Il ricalcolo non blocca la tastiera: a passi anche la ricerca delle dipendenze | P | N `recalcSteps`; I `recalcAC` |
| SS-47 | 9-5 | Auto Calc On: ricalcolo dopo ogni modifica e all'apertura di un file | F | I `autoCalcOnOff` |
| SS-48 | 9-5 | Auto Calc Off: si calcola solo la cella appena scritta; le altre con RECALCS (V) | P | N `autoCalcOff`; I `autoCalcOnOff` |
| SS-49 | α-6 | **Circular ERROR** con un ciclo (anche `=A1` in A1) | F | N `circular`; I `circular` |
| SS-50 | 9-4 | **CSV › LOAD**: il file sostituisce tutto il foglio; campi vuoti = celle vuote | M | N `csvLoad`; I `csvLoad` |
| SS-51 | 9-4 | Un testo o un dato non convertibile: errore con **riga e colonna**, foglio intatto | M | N `csvBadField`; I `csvErrors` |
| SS-52 | 9-4 | Più di 26 colonne o 999 righe: **Invalid Data Size**, foglio intatto | M | N `csvTooBig`; I `csvErrors` |
| SS-53 | 3-18 | Se la riga 1 ha virgolette si ignora | F (csv_io) | N `csvLoad` |
| SS-54 | 9-4 | **CSV › SAVE·AS**: i valori delle formule, ERROR come campo vuoto, senza ricalcolare | M | N `csvSave`; I `csvSave` |
| SS-55 | 9-5, 3-20 | **CSV › SET**: separatore e simbolo decimale (virgola + virgola non ammesso) | M | I `csvSet` |

### 4.5 EDIT: PASTE, SEQ, FILL, SORT

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-56 | 9-14 | Dopo CUT o COPY la prima voce di EDIT diventa **PASTE** finché non si preme EXIT | M | I `pasteReplacesCut` |
| SS-57 | 9-14 | COPY: PASTE **ripetibile** in più posizioni; angolo in alto a sinistra sul cursore | P | I `pasteRepeat` |
| SS-58 | 9-12 | COPY sposta i riferimenti relativi, non quelli con $ | F | N `copyRelative` |
| SS-59 | 9-12 | Riferimento che esce dal foglio: la parte che esce diventa **«?»** e la cella mostra **ERROR** | M (rifiutato) | N `copyOutside`; I `pasteOutside` |
| SS-60 | 9-14 | **CUT** sposta il contenuto senza cambiare i riferimenti | F | N `cutKeepsReferences` |
| SS-61 | 9-15 | …salvo quelli tra celle del blocco, relativi o assoluti | M | N `cutInnerReferences` |
| SS-62 | 9-15 | PASTE dopo CUT ricalcola **tutto** anche con Auto Calc Off | M | I `cutRecalculates` |
| SS-63 | 9-14 | Destinazione sovrapposta all'origine: vincono i dati incollati | F | N `pasteOverlap` |
| SS-64 | α-6 | Blocco che esce dal foglio: **Range ERROR**, foglio intatto | F | N `pasteRange`; I `pasteOutside` |
| SS-65 | 9-9 | **SEQ**: schermata Expr, Var, Start, End, Incre, 1st Cell (iniziale la cella del cursore) | M | I `sequence` |
| SS-66 | 9-9, 9-10 | Valori f(x) per x = Start, Start+Incre, … fino a End compreso; verso il basso o a destra (Move) | M | N `sequence`, `sequenceMove` |
| SS-67 | 9-10 | EXE sul campo passa al successivo; F6 EXE o EXE genera; le celle occupate si sostituiscono | M | I `sequence` |
| SS-68 | α-6 | Successione che esce dal foglio: Range ERROR; Incre 0 o dal lato sbagliato: Argument ERROR | M | N `sequenceErrors` |
| SS-69 | 9-16 | **FILL**: schermata Formula (già compilata con la prima cella) e Cell Range | P | I `fill` |
| SS-70 | 9-16 | FILL con le regole dei riferimenti di COPY; celle piene sostituite | F | N `fillFormula` |
| SS-71 | 9-17 | **SORTASC/SORTDES** di una sola riga o di una sola colonna | M | N `sortLine`; I `sort` |
| SS-72 | 9-17 | Testi o formule nell'intervallo, o più righe e colonne: **Syntax ERROR** | M | N `sortErrors`; I `sort` |

### 4.6 DELETE, INSERT, CLEAR

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-73 | 9-17 | Riga o colonna intera selezionata: **F3 DELETE** la cancella subito | M | I `deleteWhole` |
| SS-74 | 9-17 | **DELETE › ROW / COLUMN**: tutte le righe o le colonne che contengono la selezione; EXIT annulla | M | N `deleteRows`, `deleteColumns`; I `deleteMenu` |
| SS-75 | 9-17 | **DELETE › ALL** con conferma F1 Yes / F6 No | M | I `deleteAll` |
| SS-76 | 9-18 | **INSERT › ROW / COLUMN**: tante righe o colonne vuote quante ne copre la selezione, prima della prima | M | N `insertRows`, `insertColumns`; I `insertMenu` |
| SS-77 | 9-18, α-6 | Se celle con dati escono da A1:Z999: **Range ERROR**, foglio intatto | M | N `insertRange`; I `insertMenu` |
| SS-78 | — | Riferimenti e intervalli delle formule dopo DELETE e INSERT (regole R1–R8, §5.2) (V) | M | N `referencesInsert`, `referencesDelete`, `referencesRanges` |
| SS-79 | 9-18 | **CLEAR › CONTENT**: solo il contenuto; formato e condizioni restano | P (DEL) | N `clearKinds`; I `clearMenu` |
| SS-80 | 9-18, 9-25 | **CLEAR › FORMAT**: colori, stile e condizioni, senza conferma; il contenuto resta | M | N `clearKinds`; I `clearMenu` |
| SS-81 | 9-18 | **CLEAR › ALL**: contenuto e formato | M | N `clearKinds`; I `clearMenu` |

### 4.7 Comandi speciali

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-82 | 9-19 | **CellIf(**uguaglianza o disuguaglianza, espressione 1, espressione 2**[)]** | M | N `cellIf` |
| SS-83 | 9-19 | **CellMin(**, **CellMax(** di un intervallo | M | N `cellCommands` |
| SS-84 | 9-19, 9-20 | **CellMean(**, **CellMedian(** | M | N `cellCommands` |
| SS-85 | 9-20 | **CellSum(**, **CellProd(** | M | N `cellCommands` |
| SS-86 | 9-19, 9-20 | Parentesi finale facoltativa in tutti i comandi | M | N `cellClosing` |
| SS-87 | 9-19 | Celle vuote e testi nell'intervallo non contano, una cella in ERROR dà ERROR; nessun numero: CellSum 0, gli altri ERROR (V) | M | N `cellRangeContents` |
| SS-88 | 9-19 | I comandi si usano dentro formule, costanti e condizioni; fuori da Spreadsheet danno Syntax ERROR | M | N `cellCommandsScope` |

### 4.8 FORMAT

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-89 | 9-13 | **SHIFT 5**: finestra 1:Char Color, 2:Area Color, 3:Paint Style; colori 1…8, Paint Style 1:Normal 2:Lighter; EXIT = OK, AC = annulla | M | I `formatDialog` |
| SS-90 | 9-13 | Il formato vale per tutte le celle selezionate (anche righe, colonne, tutto) | M | N `formatBlock`; I `formatRange` |
| SS-91 | 9-13 | Aspetto: testo e barra nel Char Color, sfondo pieno (Normal) o chiaro (Lighter); iniziali Black, White, Lighter | M | I `formatDrawn` |
| SS-92 | 9-14 | COPY e CUT portano anche formato e condizioni (V) | M | N `pasteFormat` |

### 4.9 Formattazione condizionale

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-93 | 9-21 | **CONDIT**: schermata con intervallo, Condition1/2 (F1 COND1, F2 COND2), Type, Expre, valori, Format; iniziale «Cell < Value» senza formato | M | I `conditionScreen` |
| SS-94 | 9-22 | **Type**: F1 CELLVAL, F2 EXPRESS | M | I `conditionScreen` |
| SS-95 | 9-23 | Value Of Cell: □≤C≤△ e C<□,△<C con V1 e V2; C=□, C≠□, C>□, C<□, C≥□, C≤□ con Value | M | N `conditionValues` |
| SS-96 | 9-24 | V1, V2, Value: un'espressione, conservata come **valore** | M | I `conditionScreen` |
| SS-97 | 9-24 | **ERROR** e **BLANK** con C=□ e C≠□ | M | N `conditionErrorBlank`; I `conditionErrorBlank` |
| SS-98 | 9-24 | **Expression**: espressione senza «=» con i comandi Cell e i confronti; al più 255 byte | M | N `conditionExpression`; I `conditionExpression` |
| SS-99 | 9-25 | `<cella>=ERROR`, `≠ERROR`, `=BLANK`, `≠BLANK`, `=<testo>`, `≠<testo>` e le forme invertite; altrove Syntax ERROR | M | N `conditionTests` |
| SS-100 | 9-24, 9-25 | **And**, **Or** nell'espressione | M | N `conditionExpression` |
| SS-101 | 9-24 | Riferimenti **relativi** riferiti alla prima cella dell'intervallo e spostati per le altre; assoluti con $ | M | N `conditionRelative` |
| SS-102 | 9-24 | Menu GRAB, TYPE ($, ERROR, BLANK, And, Or), :, If, CELL, RELATNL | M | I `conditionExpression` |
| SS-103 | 9-23 | **Format**: F1 SETFORM (finestra di FORMAT), F2 NOFORM; campione «1234567890ABCXYZ» | M | I `conditionScreen` |
| SS-104 | 9-21 | Priorità: Condition1, poi Condition2; la condizione vince sul formato diretto | M | N `conditionPriority` |
| SS-105 | 9-23 | Icona nella barra di stato quando la cella del cursore ha una condizione | M | I `conditionIcon` |
| SS-106 | 9-25, 9-26 | Esempio B3:C4 del manuale riprodotto con i suoi tasti | M | N `conditionManual`; I `conditionManual` |
| SS-107 | 9-26 | La formattazione condizionale non blocca la tastiera: si valuta a passi solo per le celle visibili | M | N `conditionSteps`; I `conditionSteps` |

### 4.10 GRAPH e CALC

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-108 | 9-27, 9-31 | **GRAPH**: GRAPH1–3, SELECT, SET; grafico delle celle selezionate | M | I `graphScatter`, `graphSelect` |
| SS-109 | 9-28 | SET compilato dalle colonne selezionate: 1 → X; 2 → X, Y; 3 → X, Y, Frequency (Category e Data per Pie e Bar) | M | N `statRanges`; I `graphSet` |
| SS-110 | 9-28, 9-29 | XCellRange, YCellRange, Frequency modificabili (CELL, 1, :) | M | I `graphSet` |
| SS-111 | 9-31 | Tutti i tipi di grafico di Statistics, con le voci del loro SET, V-Window automatica o manuale, CALC e DRAW dal grafico | M | I `graphTypes` |
| SS-112 | 9-33 | **TRACE** (SHIFT F1) sul grafico | M | I `graphTrace` |
| SS-113 | 9-32, 6-3, 6-4 | **Color Link** con i colori delle celle: Pie e Bar Category/Data/Off, Scatter e xyLine X&Y/OnlyX/OnlyY/Off, NPPlot On/Off, Hist e Broken X&Freq/OnlyX/Off | M | N `colorLink`; I `pieColorLink`, `colorLinkTypes` |
| SS-114 | 9-33 | In TRACE **SHIFT 5** cambia il colore dell'elemento e della sua cella | M | I `pieRecolor` |
| SS-115 | 9-29, 9-31 | **CALC**: 1-VAR, 2-VAR, REG (12 regressioni) sulle celle | M | I `calcTwoVar`, `calcOneVar`, `calcRegression` |
| SS-116 | 9-30 | CALC › **SET**: 1Var XCell, 1Var Freq, 2Var XCell, 2Var YCell, 2Var Freq compilati dalle colonne | M | N `statRanges`; I `calcSet` |
| SS-117 | — | Statistics (StatGraph, SET, risultati di VARS › STAT) e le liste dell'utente non cambiano | M | I `statisticsUntouched` |

### 4.11 STORE e RECALL

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-118 | 9-34, 9-35 | **STORE › VAR**: una cella in A–Z, r, θ; vuota, testo o ERROR = errore | M | I `storeVar` |
| SS-119 | 9-34, 9-35 | **STORE › LIST** (1–26) da una riga o da una colonna; vuote, testi, ERROR = 0; colori del testo ereditati | P (COL→L) | N `storeValues`; I `storeList` |
| SS-120 | 9-34 | **STORE › FILE** (1–6): la prima colonna in List 1, la seconda in List 2… del file | M | I `storeFile` |
| SS-121 | 9-34 | **STORE › MAT** (A–Z) e **STORE › VCT** (riga o colonna) | M | I `storeMatVct` |
| SS-122 | 9-35, 9-36 | **RECALL › LIST** dalla prima cella, in basso o a destra (Move), con i colori; area e stile ai valori iniziali | P (L→COL) | N `recallValues`; I `recallList` |
| SS-123 | 9-35, 9-36 | **RECALL › FILE, MAT, VCT** dall'angolo in alto a sinistra | M | I `recallFileMatVct` |
| SS-124 | 9-36, α-6 | Dati che escono da A1:Z999: Range ERROR, foglio intatto | P | N `recallValues`; I `recallList` |

### 4.12 SET UP

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-125 | 1-37 | SHIFT MENU: **Auto Calc** On/Off, **Show Cell** Form/Val, **Move** Low/Right, e le voci condivise dei grafici (Stat Wind, Resid List, Q1Q3 Type, Angle, Display) | P (alterna Auto Calc) | I `setup` |
| SS-126 | 1-37 | Show Cell **Form**: le celle con formula mostrano la formula, le altre non cambiano | M | I `showCell` |

### 4.13 Integrazioni e formati

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-127 | 10-17 | Striscia **SpreadSheet** di eActivity con i propri dati (celle, formati, condizioni, grafici, impostazioni); niente Auto Save sul file del menu principale | P | I `strip` |
| SS-128 | 11-4 | Voce **S-SHEET** in MEMORY (stato e celle del foglio nel record, DELETE con conferma); i file in FILES | M | I `memoryItem` |
| SS-129 | 14-64 | Geometry: **STORE › S-SHT** nella tabella di animazione, con il nome del file (era la differenza D8 della v1.19.0) | M | I `geometryStore` |
| SS-130 | — | `.pcsheet` **v2** e sezione **0x0103 v2**: celle, valori, formati, condizioni, grafici, impostazioni | M | N `fileV2`, `sectionV2` |
| SS-131 | — | La v1 si legge senza perdite: i testi senza virgolette restano testo, i numeri numeri, le formule formule | — | N `fileV1`, `sectionV1` |
| SS-132 | — | Dati danneggiati rifiutati senza toccare il foglio aperto | F | N `fileCorrupt`; I `fileCorrupt`; `fuzz_sheet` |
| SS-133 | — | Registro: `missing` vuoto, icona senza triangolo; Pico 2 W invariato | M | `architecture_test`; I `available` |
| SS-134 | 9-1 | Memory ERROR oltre i limiti della scheda (§5.5), foglio intatto | F | N `cellLimits` |

### 4.14 Voci scoperte durante lo sviluppo (fasi 2–4)

| Voce | Pag. | Comportamento atteso | v1.28.0 | Test |
|---|---|---|---|---|
| SS-135 | — | Una modifica lunga (FORMAT, FILL, PASTE, INSERT… su tutto il foglio) gira a passi con la percentuale; **AC** la annulla e il foglio resta com'era (Q11) | M | N `recalcSteps`; I `editCancel` |
| SS-136 | — | Un foglio più grande del record resta sulla scheda: nel record il nome, all'ingresso si rilegge; senza scheda non si può modificare né perdere (Q12) | M | N `sectionV2`; I `largeSheet` |
| SS-137 | 3-5, 9-34 | I colori dei singoli dati di una lista restano nel record (sezione `0x0002`) e si vedono nell'editor di Statistics (Q22) | M | N `storeColors`; I `storeList` |
| SS-138 | 9-5 | GRAPH, CALC, STORE, SEQ, CSV SAVE·AS e una costante che cita celle, chiesti durante un ricalcolo, aspettano che finisca (con la percentuale) e leggono i valori nuovi; AC ferma il ricalcolo e l'azione | M | I `waitRecalc` |

La copertura si conta su **138** voci: 134 della fase 1 e 4 aggiunte.

## 5. Decisioni tecniche (risposte scritte)

### 5.1 Celle

**Q1 — Contenuto.** Una cella ha un tipo (vuota, numero, testo, formula), un
valore, un codice d'errore, un formato (tre attributi) e un indice di
condizioni. Un **numero** si conserva come `double` intero, non come testo:
la casella di modifica lo mostra con 15 cifre significative e se il testo non
cambia il valore resta quello pieno.

**Q2 — Costanti.** Si valutano con il parser unico in modo reale, con i
riferimenti di cella ammessi. Le relazioni danno 1 o 0 come in Run-Matrix.

**Q30 — Decimale.** La calcolatrice conta in decimale con 15 cifre, il motore
in `double`: 0,1 + 0,2 darebbe 0,30000000000000004 e `sin 30` 0,49999999999999994,
e i confronti con = sarebbero falsi. Il valore di una cella è quello con 12
cifre significative quando dista meno di quattro unità dell'ultimo bit.

**Q3 — Testo.** Le virgolette iniziali si conservano nel contenuto e non si
mostrano; un'eventuale virgoletta finale si mostra (fa parte del testo).

**Q4 — Celle citate.** Vuota = 0 (X5). Testo ed ERROR danno ERROR alla
formula, con lo stesso codice della cella citata: chi dipende da un ciclo ha
Circular ERROR come nella Base.

**Q5 — Errori.** La griglia mostra sempre «ERROR»; la casella di modifica
mostra la formula e, a sinistra, il nome dell'errore in piccolo (aiuto in
più, non nel manuale). Un ciclo nuovo creato da una modifica apre anche la
finestra «Circular ERROR».

**Q6 — Riferimenti attaccati.** In un testo con le celle una lettera seguita
da un numero 1–999 è sempre un riferimento, anche dopo un nome di funzione o
prima di un'altra lettera (`sinA1`, `A1B2`), come sulla calcolatrice dove i
tasti si leggono uno a uno. Un numero di riga oltre 999 è Syntax ERROR.

**Q7 — Immissione.** OPTN apre il CATALOG e VARS le variabili. ↑ e ↓ durante l'immissione confermano e si spostano,
EXE su una cella ferma la apre in modifica, DEL la svuota: estensioni della
Base che il manuale non contraddice. Un'immissione cancellata del tutto
svuota il contenuto.

### 5.2 Riferimenti dopo INSERT e DELETE (il manuale non li descrive)

Le regole dei fogli di calcolo comuni, uguali per riferimenti relativi e
assoluti, applicate a formule, espressioni condizionali e intervalli di
GRAPH/CALC. Per le righe (per le colonne è lo stesso):

| # | Operazione | Regola |
|---|---|---|
| R1 | INSERT di n righe prima della r | un riferimento a una riga ≥ r scende di n |
| R2 | INSERT | intervallo: gli estremi seguono R1 (un intervallo che contiene r si allarga) |
| R3 | INSERT | l'estremo di un intervallo che supererebbe 999 si ferma a 999 (`A1:A999` resta tale); un riferimento singolo che uscirebbe diventa «?» |
| R4 | DELETE delle righe r…r+n−1 | un riferimento a una riga oltre r+n−1 sale di n |
| R5 | DELETE | un riferimento a una riga cancellata diventa «?» (`A?`) e la cella mostra ERROR |
| R6 | DELETE | intervallo: se una parte resta, si restringe alla parte rimasta |
| R7 | DELETE | intervallo cancellato tutto: entrambi gli estremi «?» |
| R8 | entrambe | il ricalcolo segue Auto Calc; le celle spostate portano formato e condizioni; le righe nuove sono vuote e senza formato |

CUT e PASTE non cambiano le formule fuori dal blocco (X5: C1 cita ancora B1).
Dentro il blocco, un intervallo si sposta solo se tutti e due gli estremi
sono nel blocco tagliato.

### 5.3 Ricalcolo e lavori a passi

**Q8 — Ordine.** Visita in profondità con una pila esplicita: prima le celle
visibili, poi le altre; ogni formula valuta prima quelle che cita. Un ciclo è
una cella «aperta» incontrata di nuovo: tutte quelle della pila da lì in su
hanno Circular ERROR. Nessun grafo in memoria (con gli intervalli grandi
crescerebbe con il quadrato delle celle): la Base costruiva il grafo tutto
insieme, bloccando la tastiera.

**Q9 — Auto Calc Off.** Si calcolano solo le celle appena scritte (immissione,
PASTE di una copia, FILL), con i valori attuali delle altre. PASTE dopo CUT
ricalcola tutto (9-15).

**Q10 — AC.** Le celle non ancora raggiunte tengono il valore vecchio; quelle
mai calcolate restano senza valore e si calcolano al ricalcolo dopo.

**Q11 — Lavori.** SEQ, SORT, CSV LOAD e SAVE·AS, FILL, PASTE, INSERT e DELETE
sono `step::Task` che preparano il risultato a parte e lo applicano in un
colpo solo alla fine: AC li annulla lasciando il foglio com'era.

### 5.4 Auto Save (decisione del proprietario: file sulla SD, stato nel record)

Il foglio aperto è sempre nel record del workspace (sezione `0x0103`), che si
salva da solo nella flash interna come il resto dello stato. Il `.pcsheet` è
la copia sulla scheda.

| # | Regola |
|---|---|
| A1 | Il file si scrive **solo se il foglio è cambiato** dopo l'ultima scrittura (cella, formato, condizione, impostazioni del grafico; il ricalcolo automatico, il cursore e lo scorrimento non contano, RECALCS sì) |
| A2 | Quando: uscendo dalla modalità, prima di NEW e OPEN, e dopo **30 s** senza tasti con modifiche in sospeso, al più **una volta al minuto** |
| A3 | Come: `writeAtomic` (file temporaneo riletto e verificato): resta sempre il file vecchio o il nuovo. L'Auto Save a riposo scrive a passi, la tastiera risponde |
| A4 | SD assente, piena, protetta o estratta: il foglio resta «da salvare» nel record, un avviso breve, «!» accanto al nome; nuovo tentativo alla regola A2 seguente (a riposo ogni minuto). Nessun dato si perde: anche spegnendo il foglio è nel record |
| A5 | NEW e OPEN con una scrittura che non riesce chiedono conferma («… non è salvato: continuare?») prima di sostituire il foglio |
| A6 | Il record tiene il CRC dei dati dell'ultima scrittura. Se sulla scheda c'è un file con lo stesso nome ma con un CRC diverso (altra scheda, file cambiato dal PC, «SHEET» di prima), Auto Save **non lo sovrascrive**: salva nel primo nome libero («SHEET2»…) e lo dice |
| A7 | Aprendo la modalità non si tocca la SD (regola della v1.23.0): «SHEET» esiste nel record e il file nasce alla prima scrittura |
| A8 | Nelle strisce di eActivity il foglio è nel documento: niente Auto Save, niente NEW, e SAVE·AS esporta una copia |

Usura: con un foglio medio (4 KB) e una sessione di un'ora di modifiche
continue si fanno al più 60 scritture di pochi KB, molto sotto la resistenza
di una scheda comune.

### 5.5 Limiti

**Q12.** 26 000 celle con la PSRAM (tutto A1:Z999 anche solo formattato),
3 000 solo in SRAM. Le celle codificate possono crescere fino a **448 KB** (48
KB senza PSRAM), dentro lo slot da 512 KB del record: un foglio pieno di 25 974
celle con formule di 12 caratteri ci sta, come con la v1. I valori delle formule
vanno nel record solo se restano in quel limite, altrimenti si ricalcolano
all'ingresso; nel file ci sono sempre. Oltre: Memory ERROR, foglio intatto. Un
file già più grande si apre lo stesso: il record tiene allora solo il nome e il
CRC del file, e il foglio si rilegge dalla scheda.

**Q13.** Le condizioni uguali si conservano una volta sola: l'espressione è
scritta con i riferimenti relativi alla cella, quindi una colonna intera con
la stessa condizione usa una sola voce.

### 5.6 CONDIT

**Q14 — Celle senza numero.** In Value Of Cell i confronti con un numero sono
veri solo se la cella mostra un numero (una cella vuota non soddisfa 0≤C, un
testo non soddisfa C≠5); ERROR e BLANK guardano lo stato della cella (V).

**Q15 — Condizione incompleta o senza formato.** Senza V1, V2 o Value, con
un'espressione vuota o in errore, o senza Format, la condizione non si applica
e si passa alla successiva.

**Q16 — Expression.** Il risultato è vero se diverso da zero. ERROR, BLANK e
i testi valgono solo in un confronto = o ≠ con una singola cella; gli stessi
confronti si possono usare anche in CellIf (estensione).

### 5.7 GRAPH e CALC

**Q17 — Un solo Statistics.** Spreadsheet apre le schermate di
`StatisticsApp` con i dati forniti dal foglio (`StatSource`): stesse
schermate, stesso `stat_engine`, stesso `stat_plot`. Lo stato (StatGraph1–3,
SET, risultati) è quello del foglio, salvato con lui; VARS › STAT e le liste
non cambiano. Fanno eccezione i comandi con cui l'utente scrive di proposito:
% Sto Mem, Resid List, COPY in Yn.

**Q18 — Celle non numeriche nei dati.** Una riga dell'intervallo in cui una
delle celle usate è vuota, testo o ERROR si salta (tutta la riga, per non
disaccoppiare x e y) (V). Così si può selezionare una colonna intera con la
sua intestazione. Intervalli con un numero diverso di celle: Dimension ERROR.

**Q19 — Compilazione.** Gli intervalli si compilano quando la selezione è
nuova: quelli modificati a mano in SET restano finché non si seleziona altro.
La frequenza torna a 1 se la selezione ha meno di tre colonne. Per Pie e Bar:
una colonna → Data; due → Category e Data1; tre o quattro → anche Data2 e
Data3.

**Q20 — Category.** Il testo della cella è l'etichetta della fetta o del
gruppo; se è vuota si usa la lettera (Pie) o il numero (Bar) della riga (V).

**Q21 — Color Link.** Con i colori diversi per X e Y (o X e Freq) il punto e
le linee sono neri, come dice 6-3. Le aree collegate si disegnano chiare
(«Lighter») con il bordo del colore pieno. Pie Area, Pie Border, Hist Area e
simili non sono voci del SET di Statistics di questo progetto (v1.18.0): non
lo sono neanche qui (D9).

### 5.8 STORE e RECALL

**Q22 — Colori delle liste.** La fx-CG50 dà un colore a ogni dato di una
lista (3-5); Statistics del progetto ha un colore per lista. La v1.29.0
aggiunge i **colori per elemento** (sezione comune nuova `0x0002`, scritta solo
se ci sono; la `0x0101` non cambia e i firmware vecchi la leggono ancora): li
scrive STORE, li mostra l'editor delle liste, li legge RECALL. Una lista
senza colori per elemento si comporta come prima. White, che la tavolozza di
Statistics non ha, diventa Black.

**Q23 — STORE › FILE.** Si sostituiscono List 1…k (k = colonne
dell'intervallo); le altre liste del file restano (V).

**Q24 — RECALL.** I valori diventano costanti; Char Color dalla lista (Black
da matrici e vettori), Area Color e Paint Style iniziali; le condizioni della
cella restano. Un vettore riga va in una riga, un vettore colonna in una
colonna. Elementi complessi: Non-Real ERROR.

### 5.9 Altro

**Q25 — Testi nel CSV.** 9-4 dice che cosa succede agli ERROR e alle formule,
non ai testi: si scrivono tra virgolette. Una prima riga di intestazioni si
rilegge quindi senza errori (3-18: la riga 1 con virgolette si ignora).

**Q26 — SORT.** Si spostano solo i valori, i formati restano nelle celle; le
celle vuote finiscono in fondo (V).

**Q27 — COL→L e L→COL** della Base sono sostituiti da STORE › LIST e RECALL ›
LIST; F5 CALC da FILE › RECALCS; EDIT › SELECT da CLIP.

**Q28 — GO** di JUMP e GRAB accetta anche un intervallo (`A1:C5`), che
seleziona: estensione. Dopo un salto torna la barra principale (o EDIT con
PASTE, se si sta incollando).

**Q29 — File.** Il nome del file segue la regola dei `.pcsheet` (A–Z, a–z,
0–9, _, −). La cartella dei CSV è quella del progetto (`PICOCALC/CSV`), senza
la scelta della cartella (D5).

## 6. Differenze inevitabili dalla fx-CG50

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320: 5 colonne e 12 righe visibili invece di 4 × 5; casella di modifica su una riga | pannello della PicoCalc |
| D2 | Tasti della PicoCalc; × e ÷ si digitano `*` e `/` (mostrati × e ÷ a riposo); lettere dalla tastiera | tastiera |
| D3 | File `.pcsheet` sulla microSD e stato nel record, non `.g3m` nella memoria principale; nessun limite di 30 KB; Auto Save con le regole A1–A8 | archivio e formati del progetto |
| D4 | ▶ al posto di ▷ nella barra F1–F6 | il font della PicoCalc non ha ▷ |
| D5 | CSV in una sola cartella (`PICOCALC/CSV`), come Statistics e l'editor MAT/VCT | archivio del progetto |
| D6 | Messaggi in italiano dopo il nome Casio («Range ERROR: …»); per un dato non convertibile «Format ERROR» con riga e colonna | convenzione del progetto |
| D7 | Disegni dei grafici, icona della condizione e barra dei testi propri | nessuna grafica di Casio |
| D8 | Il dialogo dei colori ha gli stessi numeri 1–8, con tonalità leggibili sul pannello | pannello |
| D9 | SET dei grafici con le voci di Statistics del progetto: senza Pie Area/Border, Hist Area/Border, Box/Whisker, D1…D3 Area/Border e senza Graph Color Auto | scelta della v1.18.0 (un colore per grafico); con Color Link attivo la calcolatrice le blocca comunque su «Link» |

## 7. Formati

`.pcsheet` **v2** (`PCSH`, versione 2) e sezione **0x0103 v2** condividono la
codifica del foglio (interi little endian; `str` = `u16` lunghezza + byte):

| Parte | Contenuto |
|---|---|
| intestazione | `u8` versione 2 |
| condizioni | `u16` numero; per ognuna due volte: `u8` operatore e segni (Expression, V1, V2, formato presenti), `u8` tipo di Value (nessuno, numero, ERROR, BLANK), `f64` Value, V1, V2, `str` espressione con i riferimenti relativi alla cella, `u16` formato |
| celle | `u32` numero; per ognuna, in ordine crescente di chiave: `u16` chiave (riga × 32 + colonna), `u8` tipo e segni (formato, condizione, mai calcolata, valore corto, errore), `u16` formato e `u16` condizione se presenti, `str` (testo e formula), poi il valore: `i16` se è un intero fino a ±32 767, altrimenti `f64`; al suo posto `u8` se la formula è in errore |
| grafici | StatGraph1–3 (tipo, segno, colore, Color Link, …) con i loro intervalli e gli intervalli di CALC |

La sezione aggiunge: cursore, prima riga e colonna visibili, nome del file,
CRC e stato «da salvare», Auto Calc, Show Cell, Move, il modo «solo nome»
(Q12).

**Lettura della v1**: un numero (stessa regola della v1.17.0) resta un
numero; un testo senza virgolette riceve le virgolette iniziali e si vede
uguale; una formula resta com'è e si ricalcola. Un testo v1 di 255 caratteri
arriva a 256 byte con le virgolette: si accetta.

## 8. Lavoro, stime, piano

- **Nucleo** in quattro sorgenti: `src/spreadsheet.cpp` (celle, costanti,
  ricalcolo), `src/spreadsheet_edit.cpp` (appunti, SEQ, FILL, SORT, INSERT,
  DELETE, CLEAR, riferimenti), `src/spreadsheet_format.cpp` (formati e
  condizioni), `src/spreadsheet_file.cpp` (v1, v2, CSV, STORE/RECALL,
  intervalli di GRAPH/CALC).
- **Motore**: in `expression.cpp` i comandi Cell…, i confronti con ERROR,
  BLANK e testo, i riferimenti attaccati e «?», e `cellTokens()` (posizioni
  dei riferimenti dal lexer unico: la Base aveva un secondo riconoscitore).
- **Tolleranze**: i valori del foglio coincidono con il riferimento Python
  entro 1E−12 relativo; esempi stampati entro mezza unità dell'ultima cifra.
- **Byte** (Plus): +70…110 KB su 4 081 280 B, molto sotto il 90 %
  (14 141 030 B).

| Fase | Contenuto |
|---|---|
| 2 | nucleo, motore, `spreadsheet_test`, `tests/spreadsheet_reference.py --check` in CTest |
| 3 | controller, `StatSource`, STORE/RECALL, Auto Save, CSV, MEMORY, eActivity, Geometry, registro Available, `spreadsheet_flow_test` |
| 4 | cancello: due profili con i sanitizer, fuzzing ≥ 300 s, simulatore dalla 399 (`tests/sim/spreadsheet_v129.txt`), firmware, tempi, relay |
| 5 | VERSION 1.29.0 e documentazione |

## 9. Voci da confermare su una fx-CG50 (V)

| # | Voce | Scelta | Prova |
|---|---|---|---|
| V1 | SS-08: formula che cita un testo | ERROR | HW-510 |
| V2 | SS-78: riferimenti dopo INSERT e DELETE (R1–R8) | come i fogli di calcolo comuni | HW-515 |
| V3 | SS-87: vuote, testi ed ERROR negli intervalli dei comandi Cell | ignorate, ignorati, ERROR; CellSum di niente = 0 | HW-516 |
| V4 | SS-92: COPY e CUT portano il formato e le condizioni | sì | HW-513 |
| V5 | SS-48: con Auto Calc Off la formula appena scritta si calcola | sì, solo lei | HW-511 |
| V6 | Q14: celle vuote e testi in Value Of Cell | non soddisfano i confronti con un numero | HW-518 |
| V7 | Q18: celle non numeriche nei dati di GRAPH e CALC | la riga si salta | HW-520 |
| V8 | Q20: testo di Category come etichetta | sì (nell'esempio 9-33 testo e lettera coincidono) | HW-521 |
| V9 | Q23: STORE › FILE lascia le altre liste del file | sì | HW-522 |
| V10 | Q26: SORT con celle vuote | in fondo | HW-514 |
| V11 | menu con tutto il foglio selezionato (la schermata 9-6 non ne mostra) | come per una riga intera, con DELETE = tutto | HW-512 |
