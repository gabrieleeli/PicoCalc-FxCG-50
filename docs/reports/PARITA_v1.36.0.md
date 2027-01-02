# Parità con la guida fx-CG50, versione 3.60 — v1.36.0

Fonte: *fx-CG50 Software User's Guide*, versione **3.60** in inglese (678 pagine, SHA-256
`c0746892…c70e5e`), letta solo come descrizione del comportamento: nessun testo, grafica o PDF nel
repository. La guida **3.00** in italiano era la fonte delle versioni fino alla v1.31.0; Statistics fu
scritta senza nessuna delle due.

Ogni riga: voce, pagina, stato nella v1.35.0, che cosa cambia nella v1.36.0. Le voci che erano già
presenti e uguali sono raccolte per gruppo. Test: `tests/parity_v1360_test.cpp` (stesso
identificativo), salvo dove è scritto un altro nome. Tutto solo sulla Pimoroni Pico Plus 2 W, salvo le
righe con «due schede» (errori veri del motore comune).

## Capitolo 2 — Run-Matrix

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C2-01 | r∠θ si calcola prima di × e ÷ (`2∠30×3∠45 = 6∠75`) | 2-3, 2-37 | diversa: errore | corretta, due schede |
| C2-02 | nei modi a+bi e r∠θ la radice di indice n di un negativo è quella principale | 2-36 | diversa: `³ˣ√(−8) = −2` | corretta, due schede |
| C2-03 | Complex Mode Real con `i` nell'espressione: conto complesso, risultato a+bi; `ln 2i + ln(−2)` resta Non-Real ERROR | 2-35 | mancante: Non-Real ERROR | aggiunta, due schede |
| C2-04 | `10 nPr 4`, `10 nCr 4` tra i due numeri | 2-3, 2-22 | mancante: solo `nCr(10,4)` | aggiunta, due schede |
| C2-05 | Input/Output Line: `2^3^2 = 64`; Math: 512 | 2-16 | diversa: 512 sempre | corretta in Run-Matrix, due schede |
| C2-06 | Σ e Π con l'ultimo termine prima del primo: errore | 2-34 | diversa: 0 (Π: 1) | corretta, due schede |
| C2-07 | 0^0: Math ERROR | α-15 | diversa: 1 | corretta, due schede |
| C2-08 | ˣ√y con un indice qualsiasi diverso da 0 | α-15 | diversa: solo interi da 2 a 99 | corretta, due schede |
| C2-10 | AC ferma d/dx, d²/dx², ∫, Σ, Solve, FMin, FMax | 2-27…2-35 | mancante: calcolatrice bloccata | aggiunta, due schede (R-03) |
| C2-11 | SolveN: «No Solution» senza soluzioni; «More solutions may exist.» con dieci | 2-28 | diversa: «Can't Solve!»; nessun avviso | corretta (il messaggio sulle due schede) |
| C2-12 | priorità: potenza, poi funzioni senza parentesi, poi moltiplicazione davanti a «(»: `ln3² = ln 9`, `sin 2(3) = sin(2)·3` | 2-3 | diversa: (ln 3)² a tasti in Math; sin 6 | corretta, due schede (R-51) |
| C2-13 | numero dopo una funzione senza parentesi: `log 1.23`, `sin 63`, `A log 2` | 2-3, 2-16 | diversa: errore con i decimali, `log 25` = log₂5 | corretta, due schede (R-49) |
| C2-14 | `A Int÷ 2`, `X Mat A`, `A sin 30`: un comando dopo una variabile | 2-3 | diversa: errore o altre variabili | corretta, due schede (R-50) |
| C2-09 | aritmetica, frazioni, √ e π, Fix, Sci, Norm, Eng, ENG, funzioni, random, Pol, Rec, GCD, LCM, MOD, logica, ▶Simp, SolveN, basi, Mat, Vct, conversioni | 2-1…2-66 | presente | esempi della guida in prova |

**Più larghi della calcolatrice** (restano): sin, cos e tan oltre 9×10⁹ gradi, dove la fx-CG50 dà
Math ERROR (α-14); Σ e ∫ annidate, che la guida vieta (2-29…2-35).

## Capitolo 6 — Statistics

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C6-01 | Q1Q3 Type OnData: il primo dato con frequenza cumulata ≥ 1/4 e ≥ 3/4 | 6-14 | diversa: a 1/4 esatto la media di due dati | corretta (`statistics_test`) |
| C6-02 | frequenze decimali, con la regola di Std per Q1, Med e Q3 | 6-13 | mancante: Argument ERROR | aggiunta (`statistics_test`) |
| C6-04 | Color Link per tipo: X&Y, OnlyX, OnlyY; On; X&Freq, OnlyX | 6-3, 6-4 | diversa: solo Scatter e xyLine, con altre voci | corretta |
| C6-05 | Graph Color Auto; «Link» con Color Link acceso | 6-5 | mancante | aggiunta |
| C6-06 | colori delle parti: Pie Area, Pie Border; Hist Area, Hist Border; Box, Whisker, Outlier Color, Box Inside; Area e Border di Data1–Data3; Normal e Lighter | 6-5…6-7 | mancante | aggiunta, anche in Spreadsheet |
| C6-07 | bordo Clear | 6-5 | mancante | aggiunta |
| C6-08 | Condition ERROR (Data3 senza Data2, Bar con un altro tipo), Dimension ERROR | 6-10 | mancante | aggiunta |
| C6-09 | Pie: al massimo 20 dati, fette A, B, C… | 6-8 | mancante | aggiunta |
| C6-10 | Y-CAL sul grafico di una regressione (SHIFT F5) | 6-26 | mancante | aggiunta |
| C6-11 | il grafico di SinReg porta Angle a Rad | 6-20 | mancante | aggiunta |
| C6-12 | grafico di un test: F1 statistica con il puntatore (due punti con due code), F2 p; valori in Z, T, C o F e in P | 6-34, 6-37, 6-40, 6-43 | mancante | aggiunta |
| C6-13 | GphColor nei test | 6-34 | mancante | aggiunta |
| C6-14 | ANOVA: Save Res con una lista per colonna, da List 1 a 22 | 6-43 | diversa: tutto in una lista | corretta |
| C6-15 | grafico d'interazione: TRACE, valori in A e M | 6-45 | mancante | aggiunta |
| C6-16 | C-Level tra 1 e 100 = percentuale | 6-48 | mancante: Argument ERROR | aggiunta |
| C6-17 | frequenza negativa: Out of Domain | 6-2 | diversa: Argument ERROR | corretta |
| C6-18 | ▶MAT nel test χ² a due vie | 6-42 | mancante | aggiunta |
| C6-19 | i colori nuovi si salvano: sezione `0x0101` v2 e `.pcsheet` v3 **solo se usati**, così le versioni vecchie leggono il resto | — | — | formato |
| C6-20 | StdDev_σ( e Variance_σ²( in Run-Matrix; nomi StdDev( e Variance( | 6-31 | mancante; nomi S-Dev( e Var( | aggiunta |
| C8-T | comandi TEST in Run-Matrix (OneSampleZTest … TwoWayANOVA): List Ans, Mat Ans, VARS | 6-32, 8-46…8-49 | mancante | aggiunta: OPTN › STAT › TEST, CATALOG |
| — | StatGraph, 20 tipi, SELECT, 1-VAR, 2-VAR, 12 regressioni, residui, COPY, x̂, ŷ, P( Q( R( t(, test, intervalli | 6-1…6-50 | presente | — |
| — | DIST | 6-50…6-65 | presente (v1.32.0) | — |

**Uguale ma scritto in altro modo**: con dati X e frequenze in lista, OnData segue la definizione e
l'esempio di 6-14; il riassunto di 1-38 dice «maggiore di 1/4», in contrasto con 6-14.

## Capitolo 1 — Uso di base

Letto da 1-5 a 1-41. Nessuna voce mancante: parentesi colorate, replay (Line), CLIP, CATALOG con
categorie, ricerca di otto lettere e ultimi sei comandi, menu MATH, INS come argomento, UNDO, DEL-LINE,
cronologia che si ricalcola dalla riga cambiata, OPTN, VARS (tutte le voci di STAT, GRAPH, DYNA, TABLE,
RECURSION, EQUATION, FINANCE, Str), SET UP, cattura dello schermo.

| Voce | Pagina | Stato |
|---|---|---|
| codice QR del comando in CATALOG | 1-14 | non applicabile: porta al sito di Casio |
| cronologia di 30 righe | 1-24 | più larga: 40 sul Raspberry Pi Pico 2 W, 200 sulla Pimoroni Pico Plus 2 W |
| M/M nel Setup | 1-35 | solo nell'esame NL, come nella guida |
| batteria scarica, RESTART | 1-40, 1-41 | dipende dalla PicoCalc, vedi HARDWARE.md |

## Capitolo 3 — List

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C3-01 | più valori insieme in una cella, tra parentesi graffe: `{6,7,8}` | 3-2 | mancante | aggiunta |
| C3-02 | FORMAT (SHIFT 5) sul colore di un dato o di tutta la lista | 3-6 | diversa: solo dal menu COLOR | aggiunta |
| C3-03 | `List n[0]` richiama il sottonome | 3-5, 3-14 | mancante: errore di indice | aggiunta |
| C3-04 | CSV › LOAD: LIST (dalla lista del cursore) o FILE (tutto il file di liste) | 3-19 | mancante: una sola forma | aggiunta |
| C3-05 | CSV troppo grande: «Invalid Data Size» | 3-20 | diversa: Memory ERROR | corretta |
| — | List Editor, SORT, List→Mat, Fill, Seq, Min, Max, Mean, Med, Aug, Sum, Prod, Cuml, %, ΔList, operazioni tra liste, file di liste, CSV SAVE·AS | 3-1…3-20 | presente | — |
| — | numeri complessi nelle celle delle liste 1–26 | 3-2 | **resta diversa**: si accettano solo in Run-Matrix (List Ans e matrici); le liste salvate sono di numeri reali in tutti i record e nei file, e nessuna modalità di Statistics li usa | dichiarata |

## Capitolo 4 — Equation

Letto tutto. SIMUL 2–6, POLY 2–6, SOLVER, forme esatte, Infinitely Many Solutions, No Solution,
radici ripetute e complesse, REPEAT, COPY: presenti. Nessuna voce mancante.

## Capitolo 5 — Graph, Table, Recursion, Dyna Graph, Conics

I due capitoli hanno due pagine di differenza tra 3.00 e 3.60. Ricontrollati: «Expression in use»,
«Too Many Functions», linee ausiliarie, «Not Found», X/Y-BASE, colori dei grafici delle liste,
modalità Dual, G-Solve, Sketch, Zoom, Recursion con WEB, Dyna con SPEED e Locus. Nessuna voce mancante;
le differenze già dichiarate sono in [GRAPH_PARITY.md](../GRAPH_PARITY.md).

## Capitolo 7 — Financial

Le formule di TVM, Compound, Cash Flow, Amortization, Conversion, Cost/Sell/Margin, Days, Depreciation
e Bonds sono state confrontate una per una con la 3.60: uguali. Nessuna modifica.

## Capitolo 8 — Program

La modalità interpreta C, C++, C# e Java invece del Basic Casio: scelta del proprietario (v1.21.0). Il
gestore dei file (NEW, EDIT, DELETE, DEL-ALL, SEARCH, RENAME, password) segue 8-1…8-11. I comandi
del capitolo che valgono anche in Run-Matrix ci sono, compresi quelli TEST (C8-T).

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C8-D1 | BinomialCD, PoissonCD, GeoCD, HypergeoCD con Lower e Upper | 8-44, 8-45 | mancante: solo Upper | aggiunta |
| C8-D2 | InvNormCD con la coda scritta −1, 1 o 0 | 8-42 | mancante: solo "L", "R", "C" | aggiunta, due schede |
| C8-D3 | InvNormCD con una lista di aree | 8-42 | mancante: errore | aggiunta |
| C8-D4 | i risultati delle distribuzioni in VARS › STAT › RESULT › DIST | 8-42…8-45 | mancante: solo da Statistics e Distribution | aggiunta |
| — | InvNormCD "C" con un'area: la calcolatrice lascia in Ans solo il primo estremo | 8-42 | più larga: List Ans con i due estremi | resta |

## Capitoli 9, 11, 12, 13, 15 — Spreadsheet, Memory, System, Data Communication, Picture Plot

Confrontate le parole dei capitoli nelle due guide: nessuna voce nuova rispetto alla 3.00, già analizzata
nelle versioni 1.29.0, 1.31.0, 1.17.0 e 1.24.0.

## Capitolo 10 — eActivity

Riletto da 10-1 a 10-23: le barre dei tasti, i tipi di riga, MARKER e CHAR, i memo, le immagini con
bordo, le 24 strisce, SHIFT ' e SHIFT , corrispondono. Nessuna voce mancante.

| Voce | Pagina | Stato |
|---|---|---|
| file fino a circa 29 000 byte | 10-23 | più larga: 256 KB (24 KB sul Raspberry Pi Pico 2 W) |
| immagini 384 × 216 e 384 × 192 | 10-14 | dipende dallo schermo: 320 punti di larghezza |
| strisce E-CON4 | 10-17 | non applicabile: E-CON4 richiede l'hardware Casio |

## Capitolo 14 — Geometry

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C14-01 | la prima lunghezza scritta (segmento, vettore, lato, circonferenza, arco) ridimensiona tutta la costruzione e la vista | 14-46 | diversa: si muoveva solo un vertice e la figura si schiacciava | corretta; non quando c'è un'equazione scritta (funzione, retta, circonferenza, conica), che non può cambiare |
| C14-02 | `**` davanti all'area di una figura con i lati che si tagliano | 14-45 | mancante: un numero senza avviso | aggiunta |
| C14-03 | Area Calc: si sceglie la figura con ◀ ▶, si scrive un calcolo con le aree, il risultato ha i nomi delle figure | 14-53, 14-54 | diversa: solo la somma delle figure già scelte | aggiunta; con le figure già scelte resta la somma |
| — | Draw, Draw Spec, Construct, Transform, misure, blocchi, Expression, Number Format, animazioni, tracce, tabella, Store Picture | 14-1…14-66 | presente (v1.19.0) | — |

Prima di questa versione il capitolo 14 era stato letto solo da un riassunto: ora la fonte è il PDF.

## Capitolo 16 — 3D Graph; capitolo 18 — Distribution

Già fatti con la 3.60 (v1.14.0 e v1.32.0).

## Capitolo 17 — Python

Riletto da 17-1 a 17-32 (la v1.22.0 aveva letto la 3.50): elenco dei file, editor, COMMAND, CATALOG con le
stesse categorie, SHELL con «SHELL Initialized», `input` con il testo troncato, casioplot, ricerca. Nessuna
voce mancante.

## Appendici

Tabella degli errori (α) e intervalli dei calcoli (α-13…α-16): letti per correggere C2-06…C2-08 e per
il punto 3 della revisione.

### Appendice β — Examination

La guida 3.00 aveva un esame solo; la 3.60 ne ha quattro. Che Geometry, Picture Plot e 3D Graph siano
applicazioni aggiuntive lo dice, oltre alla guida (3D Graph a β-1, Picture Plot a 1-4), l'elenco delle
applicazioni preinstallate di Casio Education UK; Distribution non ne fa parte e resta.

| # | Voce | Pagina | Stato |
|---|---|---|---|
| CB-01 | ingresso: tipo, conferma, messaggio con il tasto 2, avviso per i tipi diversi da IB, EXIT | β-2 | **aggiunta**: Link › EXAM › ENTER, F1 IB, F2 UK, F3 NL, F4 Texas (i tasti all'accensione li legge il controllore della tastiera, D10) |
| CB-02 | IB: vettori e applicazioni aggiuntive bloccati | β-1 | **diversa**: Geometry, Picture Plot e 3D Graph si aprivano |
| CB-02 | UK: bloccate solo le aggiuntive, tranne 3D Graph; vettori permessi | β-1 | **aggiunta** |
| CB-02 | NL: come IB; risultati con radici o π in decimali, Input/Output M/M | β-1, 1-35 | **aggiunta** |
| CB-02 | Texas: come IB; niente grafici di disequazioni, in Graph e in Run-Matrix | β-1 | **aggiunta** |
| CB-02 | cornice verde, magenta, gialla, ciano; icona diversa per tipo | β-3 | **aggiunta**: lettere IB, UK, NL, TX |
| CB-04 | in un esame si rientra solo nello stesso tipo | β-3 | **aggiunta** |
| CB-05 | senza tasti la luce scende al minimo dopo circa 30 secondi e non si spegne | β-1 | **diversa**: si spegneva |
| CB-06 | la finestra del tempo mostra anche la versione | β-3 | **aggiunta** |
| — | uscita con il PC, dopo 12 ore, da un'altra calcolatrice | β-4 | presente |
| — | Catalog QR Code bloccato | β-1 | non applicabile: la funzione non c'è |
