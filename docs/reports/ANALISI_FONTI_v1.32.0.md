# Analisi delle fonti — v1.32.0: Distribution alla parità

Scritto **prima** del codice della v1.32.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Distribution** da Base ad **Available**, con
ogni voce del capitolo 18 della fx-CG50 fatta o documentata come differenza
inevitabile.

Il **Raspberry Pi Pico 2 W resta congelato** nelle funzioni; per la risposta alla
domanda **D-4** riceve la correzione dei difetti N1–N7 del nucleo numerico, e la
sua immagine cambia solo per questo (e per la versione e la data).

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti, commenti
e messaggi in italiano; il manuale solo come descrizione del comportamento
(nessun testo, codice o grafica di Casio oltre ai nomi dei comandi, dei campi e
dei messaggi); PDF mai nel repository; un test per voce; Available solo con la
tabella completa; nessun «TESTED ON HARDWARE» senza prova fisica; schermate nuove
dalla **509**; prove su hardware dalla **HW-583**.

Le domande per il proprietario sono nella [§10](#10-domande-per-il-proprietario).

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `58a7eeb` (v1.31.0, merge della PR #17) | punto di partenza; build di riferimento delle due schede nel worktree `/home/user/ref131` |
| 2 | **fx-CG50 Software User's Guide, versione 3.60, inglese** (`fx-CG50_Soft_v360_EN.pdf`, 678 pagine, scaricato da casio.com il 29 dicembre 2026 solo nello scratchpad, SHA-256 `c07468926de63740803575dd19a05396879f72066c8fc73bbe2c8f66c8c70e5e`), testo e pagine guardate come immagini | **capitolo 18 per intero** (18-1…18-11 = PDF 592–602) e i rimandi: 1-4 (icona), 1-35…1-38 (Setup), 5-10…5-12 (sfondo, BGV-WIN, Fade I/O), 5-18/5-19 (Grid, Axes, Label), 5-20…5-22 (PICTURE), 6-50…6-65 (DIST di Statistics), 6-66/6-67 (termini), 6-71/6-72 (formule), 10-16/10-17 (strisce), 11-3 (memoria principale), α-1…α-13 (messaggi), β-1 (Examination) |
| 3 | Guida 3.00 in italiano (storia di git, `b527364`) | **non ha il capitolo 18**: finisce al 16 (3D Graph). Distribution è nella calcolatrice dalle versioni successive; CONTINUE.md rimandava a questo PDF e si corregge |
| 4 | [ANALISI_FONTI_v1.18.0.md](ANALISI_FONTI_v1.18.0.md), [ERRORI_v1.13.1.md](ERRORI_v1.13.1.md) (A2) | nucleo di oggi; la v1.18.0 fu scritta **senza** poter leggere la guida 3.60 |
| 5 | scipy 1.18.1, mpmath (60 cifre), fuori dal firmware | riferimenti numerici indipendenti |

### 1.1 La lista «manca» di DISTRIBUTION.md contro il manuale

| Voce della lista | Che cosa dice il manuale | Esito |
|---|---|---|
| schermo diviso grafico/parametri dal vivo | la schermata del grafico ha **in alto la formula e i parametri, sotto il grafico**; i valori della formula si cambiano da una finestra e il grafico si aggiorna **dopo EXE** | parità per la schermata; l'aggiornamento **mentre si digita** e la modifica dei parametri dal grafico sono **estensioni** (EX-02, EX-03) |
| spostamento dei limiti con il cursore | **non c'è**: ◀ ▶ spostano l'evidenziazione tra i valori della formula | **estensione** (EX-04) |
| tabella dei valori | **non c'è** in nessuna pagina del capitolo | **estensione** (EX-05) |
| strisce di eActivity | **non c'è**: la tabella delle strisce (10-17) non ha Distribution | **estensione** (EX-06) |

Il manuale ha invece molte cose che la lista non diceva: otto distribuzioni con
quattro **Tail**, calcolo **inverso** scrivendo la probabilità sul grafico, barre
per le distribuzioni discrete, DETAIL, EDIT/VIEW, G⇔T, V-WIN in sola lettura,
colore per distribuzione, sfondo, Fade I/O, BGV-WIN, PICTURE, Grid/Axes/Label e
una lista di limiti.

Il capitolo 18 **non ha**: Data List/Variable, Save Res, ListAns, le densità
delle continue (P.D) e le 24 funzioni separate. Quelle cose sono di **Statistics ›
DIST** (capitolo 6). Oggi la modalità Distribution del progetto mostra proprio
quelle 24 funzioni: la scelta è la domanda **D-1**.

### 1.2 Esempi verificabili

La colonna «mostrato» è il testo sulla schermata del manuale; «valore» è quello
ricalcolato con scipy 1.18.1.

| # | Pagina | Parametri | Mostrato | Valore |
|---|---|---|---|---|
| X1 | 18-1, 18-2 | Binomial, X≤, x 2, Numtrial 5, p 0.5 | 0.5 | 0.5 |
| X2 | 18-3 | X1 con x → 4 | 0.9687 | 0.96875 |
| X3 | 18-1, 18-6 | Binomial, X≤, x 5, Numtrial 12, p 0.5 | 0.3872 | 0.38720703125 |
| X4 | 18-7 | come X3 con Tail X=; VIEW | 0.1933; 0.193359375 | 0.193359375 |
| X5 | 18-7 | Normal, X≤, x 36, σ 2, μ 35 | 0.6914 | 0.6914624613 |
| X6 | 18-7 | X5 con x → 37.5 | 0.8943 | 0.8943502263 |
| X7 | 18-8 | X6 con p → 0.8 (inversa) | 36.683 | 36.68324247 |
| X8 | 18-9 | Poisson, ≤X≤, 3, 5, λ 5 | 0.4913 | 0.4913086353 |
| X9 | 18-9 | Geometric, ≤X≤, 1, 3, p 0.5 | 0.875 | 0.875 |
| X10 | 18-9 | Hypergeometric, X=, x 1, n 5, M 10, N 20 | 0.1354 | 0.1354489164 |
| X11 | 18-9 | Student-t, ≤X≤, 0, 1, df 1 | 0.25 | 0.25 |
| X12 | 18-10 | χ², ≤X≤, 1, 3, df 1 | 0.234 | 0.2340459912 |
| X13 | 18-10 | F, ≤X≤, 1, 3, n:df 1, d:df 2 | 0.1972 | 0.1972464005 |
| X14 | 18-8 | colore Red per Binomial: titolo, icona, evidenziazione, barre | — | — |

X2, X4 e X7 mostrano che nella formula il valore è **troncato** a sei caratteri,
non arrotondato (0.96875 → 0.9687; 0.193359 → 0.1933).

## 2. Che cosa dice il manuale (riassunto con parole nostre)

Tre schermate: **scelta** della distribuzione (elenco con un'icona del grafico),
**parametri** (Tail, x oppure Lower e Upper, parametri della distribuzione,
Execute) e **grafico**. Tail si sceglie con F1–F4. EXE su un valore scritto lo
registra e scende; EXE senza scrivere calcola, da qualunque riga. Il grafico ha
la formula, per esempio P(X≤2)=0.5, con un valore evidenziato: scrivendo un
numero si apre una finestra; un x nuovo ricalcola p, un p nuovo ricalcola x
(inversa) quando Tail lo permette. OPTN dà EDIT o VIEW, il cambio di Tail,
PICTURE, Fade I/O e BGV-WIN. I valori restano memorizzati per ogni distribuzione.

## 3. Stato nella v1.31.0

| Parte | C'è | Manca per il capitolo 18 |
|---|---|---|
| `dist_core` | 24 funzioni con Data List a passi, modello del grafico delle continue | Tail X≤, ≤X≤, X≥, X=; code alte precise; inverse per Tail; grafico delle discrete; limiti di 18-11 |
| `distribution_app` | elenco delle 24 funzioni, modulo, CALC, DRAW | tutte e tre le schermate del capitolo |
| sezione `0x0117` v1 | parametri per funzione | stato per distribuzione, colori, SET UP |
| MEMORY, Link, `@MainMem` | voce `DISTRIB`, sovrascrittura «Sì» | il manuale (11-3) la chiama **`DIST`**, sovrascrittura **«No»** |

### 3.1 Precisione del nucleo, misurata

Programma di misura contro mpmath e scipy, codice della v1.31.0. **I difetti non
sono solo A2**; sono nelle funzioni comuni di `statistics.cpp` e
`calc_library.cpp`, quindi valgono anche per Statistics, Run-Matrix e Program, su
**entrambe le schede**.

| # | Difetto | Esempio | v1.31.0 | Giusto |
|---|---|---|---|---|
| **N1** | χ² cumulata con df grandi: la serie si ferma a 1 000 termini | P(0≤X≤df), df = 100 000 | 0.5005906 | 0.5005947 |
| | | df = 1 000 000 | **0.4216** | 0.5002 |
| | | df = 10 000 000 | **0.1728** | 0.5001 |
| **N2** | code alte calcolate come 1 − cdf: cifre perse, poi zero | Normal P(X≥8) | 6.661E−16 | 6.221E−16 |
| | | Normal P(X≥10) | 0 | 7.620E−24 |
| | | χ² P(X≥100), df 5 | 0 | 5.285E−20 |
| | | Geometric P(X≥100), p 0.5 | 0 | 1.578E−30 |
| **N3** | Poisson con Upper = 9.99E99 dà un errore con un testo sbagliato («lambda>0») | P(X≥30), λ 5 | errore | 2.818E−14 |
| **N4** (= A2) | HypergeoPD con argomenti grandi: differenza di `lgamma` | n = M = 1E9, N = 2E9 | errore relativo 6E−6 | — |
| | anche BinomialPD | n = 1E9, p 0.5 | errore relativo 1.7E−6 | — |
| **N5** | t con df enormi | df = 1E10 | errore relativo 5E−7 | — |
| **N6** | F con 2 000 000 e 2 000 000 gradi (limite di 18-11) | P(X≤1) | 0.49999962 | 0.5 |
| **N7** | inverse con aree minuscole | InvF, area 1E−12 | errore relativo 1E−5 | — |

N1 parte da circa df = 50 000 (errore 3E−10) e cresce in fretta. Per gli
argomenti normali di un esercizio il nucleo è giusto a 11–14 cifre.

## 4. Tabella di parità

Colonna «v1.31.0»: **C** c'è, **P** parziale, **M** manca. Test: **N** nucleo
(`distribution_test`), **I** interfaccia (`distribution_flow_test`), **A**
`architecture_test`, **MM** `memory_manager_test`/`memory_flow_test`. **(V)** = da
confermare su una fx-CG50 (§9).

### 4.1 Ingresso e scelta della distribuzione

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-01 | 18-1, 1-4 | Dal menu principale si apre «Select Distribution» | P | I `selectScreen` |
| DS-02 | 18-1 | Otto distribuzioni nell'ordine Binomial, Normal, Poisson, Geometric, Hypergeometric, Student-t, χ², F (le prime tre viste sulla schermata, le altre (V1)) | M | N `families`; I `selectScreen` |
| DS-03 | 18-1 | Un'icona per riga con le barre (discrete) o la curva (continue), disegni nostri | M | I `selectIcons` |
| DS-04 | 18-2 | ↑ ↓ ed EXE aprono la schermata dei parametri | P | I `selectOpen` |
| DS-05 | 18-3 | EXIT dai parametri torna alla scelta, con la distribuzione evidenziata | C | I `exitChain` |

### 4.2 Schermata dei parametri

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-06 | 18-2 | Titolo = nome della distribuzione; righe Tail, valori, parametri, Execute | M | I `inputRows` |
| DS-07 | 18-2, 18-5 | Con Tail evidenziato: F1 X≤, F2 ≤X≤, F3 X≥, F4 X=, con icone nostre | M | I `tailKeys` |
| DS-08 | 18-4, 18-5 | X= solo per le discrete: nelle continue F4 è vuoto | M | N `tailAllowed`; I `tailKeys` |
| DS-09 | 18-4 | X≤, X≥, X= chiedono **x**; ≤X≤ chiede **Lower** e **Upper** | M | N `fieldsPerTail`; I `inputRows` |
| DS-10 | 18-3 | Binomial: Numtrial, p (0≤p≤1) | P | N `domains` |
| DS-11 | 18-3 | Poisson: λ (λ>0), con il nome **λ** (oggi μ) | P | N `domains` |
| DS-12 | 18-3 | Geometric: p (0<p≤1) | P | N `domains` |
| DS-13 | 18-3 | Hypergeometric: n, M, N (interi, 0≤n≤N, 0≤M≤N) | P | N `domains` |
| DS-14 | 18-4 | Normal: σ (σ>0), μ | P | N `domains` |
| DS-15 | 18-4 | Student-t: df (df>0, anche non intero) | P | N `domains` |
| DS-16 | 18-4 | χ²: df intero positivo | P | N `domains` |
| DS-17 | 18-4 | F: n:df e d:df interi positivi | P | N `domains` |
| DS-18 | 18-2 | Una cifra apre la modifica del valore evidenziato (anche un'espressione); EXE registra | C | I `inputEdit` |
| DS-19 | 18-7 | Dopo EXE l'evidenziazione scende alla riga dopo, dall'ultimo valore a Execute | M | I `exeMovesDown` |
| DS-20 | 18-2, 18-5 | Su Execute F1 **EXE** calcola e disegna | P | I `execute` |
| DS-21 | 18-2 | EXE senza un valore in modifica calcola da **qualunque riga** | M | I `exeAnywhere` |
| DS-22 | 18-2, 18-5 | F6 **DETAIL**: significato dei parametri mostrati, secondo Tail e distribuzione; EXIT chiude | M | N `detailsLines`; I `detail` |
| DS-23 | 18-4 | Valori conservati **per ogni distribuzione** (p di Binomial e di Geometric separati; x, Lower, Upper separati) | P | N `retainedDefaults`; I `retained` |
| DS-24 | 18-2 | Valori iniziali di Binomial: X≤, x 0, Numtrial 1, p 0; le altre distribuzioni (V2) | M | N `retainedDefaults` |
| DS-25 | α-12, α-13 | Valore fuori dominio: messaggio e nessun cambio di schermata, valori intatti (V3) | P | N `domains`; I `invalidStays` |

### 4.3 Calcolo

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-26 | 18-10 | Discrete X≤: Σ da 0 a x (Geometric da 1) | P | N `discreteTails` |
| DS-27 | 18-10 | Discrete ≤X≤: Σ da Lower a Upper | C | N `discreteTails` |
| DS-28 | 18-10 | Discrete X≥: Σ da x a ∞, **senza** 1 − cdf | M | N `discreteTails` |
| DS-29 | 18-4, 6-72 | Discrete X=: P(X = x) | C | N `discreteTails` |
| DS-30 | 18-11 | Continue X≤, ≤X≤, X≥ | P | N `continuousTails` |
| DS-31 | 18-11 | ∞ = 9.99E99: un limite con valore assoluto da 9.99E99 in su vale infinito | P | N `infinity` |
| DS-32 | 18-11, 6-71 | Inversa di t, χ², F per X≤ e X≥ | P | N `inverseAll` |
| DS-33 | 18-6, 6-53 | Inversa della Normale per X≤, X≥ e ≤X≤ (intervallo simmetrico rispetto a μ) | C | N `inverseAll` |
| DS-34 | 18-10 | Inversa delle discrete X≤: il più piccolo x intero con Σ ≥ p | C | N `inverseDiscrete` |
| DS-35 | 18-10 | Inversa delle discrete X≥: il più grande x intero con Σ da x a ∞ ≥ p | M | N `inverseDiscrete` |
| DS-36 | 18-11 | Il risultato delle inverse discrete è un intero; precisione ridotta con p di 10 o più cifre | C | N `inverseDiscrete` |
| DS-37 | 18-6 | Il ricalcolo vale per ogni distribuzione e per ogni Tail | M | N `recalcAll` |

### 4.4 Schermata del grafico

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-38 | 18-1, 18-3 | Barra di stato con l'indicazione «[OPTN][F1]:Edit/View» (senza «Value»: non ci sta accanto alle icone) | M | I `graphHint` |
| DS-39 | 18-6 | Formula nelle quattro forme: P(X≤x)=p, P(Lower≤X≤Upper)=p, P(X≥x)=p, P(X=x)=p | M | I `formula` |
| DS-40 | 18-9, 18-10 | Sotto la formula i parametri della distribuzione (λ=5, n:df=1 d:df=2…) | M | I `formula` |
| DS-41 | X2, X4, X7 | Valori della formula in campi di sei caratteri, allineati a destra, **troncati** (D-6; forma esponenziale (V4)) | M | N `fieldTexts` |
| DS-42 | 18-2, 18-9 | Discrete: **barre**; dentro l'intervallo piene e nel colore, fuori tratteggiate e nere | M | N `barModel`; I `bars` |
| DS-43 | 18-7 | Con X= una sola barra piena | M | N `barModel`; I `bars` |
| DS-44 | 18-7, 18-9 | Continue: curva nel colore e area retinata dell'intervallo | P | N `curveModel`; I `area` |
| DS-45 | 18-10 | χ² e F: curva da x = 0, tratto sull'asse per x < 0, taglio in alto se la densità va all'infinito | P | N `curveModel` |
| DS-46 | 18-1…18-10 | Finestra automatica dai parametri, con numeri sugli assi, etichette e griglia (regola nostra (V5)) | P | N `autoWindows` |
| DS-47 | 18-2 | Entrando nel grafico è evidenziato x (o Lower) | M | I `highlight` |
| DS-48 | 18-8 | ◀ ▶ spostano l'evidenziazione tra x (o Lower, Upper) e p, in cerchio | M | I `highlight` |
| DS-49 | 18-3 | Una cifra apre la finestra «Enter Value» con quella cifra già scritta | M | I `enterValue` |
| DS-50 | 18-3 | EXE nella finestra ricalcola e aggiorna formula e grafico; EXIT annulla | M | I `enterValue` |
| DS-51 | 18-3, 18-5 | OPTN F1 **EDIT**: stessa finestra con il valore attuale per intero | M | I `optnEdit` |
| DS-52 | 18-8 | p modificato: calcolo inverso di x (o di Lower e Upper per Normal) | M | I `inverseOnGraph` |
| DS-53 | 18-7 | Inversa non permessa (X= ; ≤X≤ salvo Normal): su p OPTN F1 è **VIEW** e le cifre non aprono la modifica | M | N `inverseAll`; I `optnView` |
| DS-54 | 18-7 | VIEW mostra il valore intero in una finestra | M | I `optnView` |
| DS-55 | 18-8 | OPTN F2–F5 cambiano Tail dal grafico e ricalcolano (F5 solo per le discrete) | M | I `tailOnGraph` |
| DS-56 | 18-3 | EXIT torna ai parametri, con i valori cambiati sul grafico | P | I `exitChain` |
| DS-57 | 18-3 | SHIFT F6 **G⇔T** alterna grafico e parametri dopo il primo disegno | M | I `gToT` |
| DS-58 | 18-3 | SHIFT F3 **V-WIN** mostra la finestra del grafico, in **sola lettura** | M | I `vWindow` |
| DS-59 | 18-6 | Lower > Upper: errore, valori di prima (V3) | P | I `invalidStays` |

### 4.5 Limiti, colore, SET UP, immagini

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-60 | 18-11 | Nessun grafico: Binomial con Numtrial ≥ 100 000 | M | N `graphLimits`; I `graphLimitsUi` |
| DS-61 | 18-11 | … Binomial con 0 < p ≤ 0.00001 o 0.99999 ≤ p < 1 | M | N `graphLimits` |
| DS-62 | 18-11 | … Normal con σ ≥ 1E10, o μ ≥ 1E10 o ≤ −1E10 | M | N `graphLimits` |
| DS-63 | 18-11 | … Poisson con λ ≥ 1 000 | M | N `graphLimits` |
| DS-64 | 18-11 | … Geometric con p ≤ 0.00001 o 0.99999 ≤ p < 1 | M | N `graphLimits` |
| DS-65 | 18-11 | … Hypergeometric con n ≥ 201, o M o N ≥ 100 000 | M | N `graphLimits` |
| DS-66 | 18-11 | … χ² con df ≥ 1E16 | M | N `graphLimits` |
| DS-67 | 18-11 | … F con n:df o d:df ≥ 2 000 001 | M | N `graphLimits` |
| DS-68 | 18-8 | SHIFT 5 **FORMAT** da tutte e tre le schermate: colore della distribuzione, frecce ed EXE o cifra 1–7; White (8) mostrato e non attivo | M | I `format` |
| DS-69 | 18-8 | Il colore vale per titolo, riga evidenziata, icona e grafico; uno per distribuzione | M | N `colors`; I `format` |
| DS-70 | 18-6, 5-10 | SET UP **Background**: None, PICT n, OPEN; con la domanda sulla V-Window come in Graph | M | I `background` |
| DS-71 | 18-6, 5-18 | SET UP **Grid** (On, Off, Line), **Axes** (On, Off, Scale), **Label** (On, Off); iniziali Line, Scale, On come in tutte le schermate del capitolo (V6) | M | I `setup` |
| DS-72 | 1-35…1-38 | SET UP con le voci comuni Angle e Display | M | I `setup` |
| DS-73 | 18-5, 5-20 | OPTN ▷ **PICTURE**: STORE (1–20, SAVE·AS) e RECALL (1–20, OPEN) in `.pcpict` | M | I `picture` |
| DS-74 | 18-5, 5-12 | OPTN ▷ **Fade I/O**: ◀ ▶ a passi del 5 % o valore scritto | M | I `fade` |
| DS-75 | 18-5, 5-11 | OPTN ▷ **BGV-WIN**: SAVE e SAVE·AS con la domanda, attivi solo con uno sfondo | M | I `bgvWin` |

### 4.6 Integrazioni

| Voce | Pag. | Comportamento atteso | v1.31.0 | Test |
|---|---|---|---|---|
| DS-76 | 11-3 | MEMORY: voce **`DIST`**, sovrascrittura **No**, dopo `CONICS`; i `.pcmem` e `@MainMem` con `DISTRIB` si leggono ancora | P | MM `itemDist`, `oldDistrib` |
| DS-77 | 13-12, 12-5 | Link e disco USB con la stessa voce; RESET MAIN la azzera | P | MM; `system_manager_test` `resetTable` |
| DS-78 | β-1 | Examination: Distribution **permessa**; PICTURE, sfondo e BGV-WIN usano la memoria di archiviazione, quindi bloccati durante l'esame | P | I `examination` |
| DS-79 | 1-39 | SHIFT 7 CAPTURE da ogni schermata | C | I `capture` |
| DS-80 | — | Stato conservato tra le sessioni; sezione `0x0117` v2 con la v1 letta senza perdite | P | N `sectionV1`; I `persist` |
| DS-81 | — | Interfaccia sempre reattiva: calcoli lunghi in `step::Task`, AC interrompe, un calcolo superato si annulla | P | I `acStops`, `supersede` |

**81 voci**: 8 già complete, 27 parziali, 46 mancanti (§4.8).

### 4.7 Lacune trovate in Statistics › DIST (capitolo 6)

La v1.18.0 dichiarò Statistics alla parità senza poter leggere la guida 3.60.
Leggendo 6-50…6-65 per i rimandi del capitolo 18 sono emerse queste differenze
**non documentate** (domanda **D-3**):

| Voce | Pag. | Comportamento della fx-CG50 | v1.31.0 |
|---|---|---|---|
| ST-01 | 6-51 | Campo **GphColor** nel modulo (Data: Variable): colore del grafico | manca |
| ST-02 | 6-52 | Grafico delle P.D: SHIFT F5 G-SOLVE › **P-CAL**: chiede x, mostra x e p con il puntatore, li mette in X e P | manca |
| ST-03 | 6-52 | Grafico con la V-Window attuale quando Stat Wind è Manual | manca (sempre automatica) |
| ST-04 | 6-59 | C.D discrete con Data List: **L.List** e U.List, oppure L.List = **0** | solo Lower 0 |
| ST-05 | 6-60 | Inverse discrete: secondo calcolo con l'area diminuita di un'unità sull'ultima cifra; se x cambia, avviso **WARNING!** con i due valori | manca |
| ST-06 | 6-53 | Normal C.D con Data List: colonne p, z:Low e z:Up | solo p |
| ST-07 | 6-60 | Poisson: parametro chiamato λ | μ |

### 4.8 Conteggio

| Stato | Voci |
|---|---|
| C — già completa | 8 |
| P — parziale | 27 |
| M — manca | 46 |
| **Totale** | **81** |

## 5. Estensioni (non previste dal capitolo 18)

Richieste dal proprietario o già presenti; ognuna segnata come estensione nella
guida e nelle note di rilascio. Non contano per la parità.

| Voce | Che cosa | Come (proposta) |
|---|---|---|
| EX-01 | Le **24 funzioni** P.D, C.D e inverse con Data Variable/List, Tail, Save Res, Ans e ListAns | restano, spostate dietro **F6 «PD/CD»** della schermata di scelta; niente di ciò che c'è oggi si perde |
| EX-02 | Grafico **dal vivo**: mentre si scrive nella finestra, formula e grafico mostrano l'anteprima del valore; EXIT rimette quello di prima, EXE lo conferma | `step::Task` che riparte a ogni tasto |
| EX-03 | Parametri (σ, μ, Numtrial…) modificabili **dal grafico** | ↓ passa alla riga dei parametri, ↑ torna alla formula; ◀ ▶ come nella formula |
| EX-04 | **Limiti con il cursore** | F1 **LIMIT** sul grafico: ◀ ▶ spostano il limite evidenziato (1 per le discrete, un pixel per le continue; tenendo premuto accelera), ↑ ↓ cambiano limite, EXE conferma, EXIT annulla; p segue sempre |
| EX-05 | **Tabella dei valori** | F5 **TABLE** sul grafico: x, P(X=x) o densità, P(X≤x), P(X≥x); scorrimento, cella intera in basso, STORE della colonna o di tutte in List n (fino a 999 righe) |
| EX-06 | Striscia **Distribution** in eActivity | tipo nuovo in coda (24); lo stato è della striscia; apertura, modifica, ritorno e salvataggio come le altre. La v1.31.0 conserva la striscia senza aprirla |
| EX-07 | p (o x dopo un'inversa) in **Ans** | come oggi |

## 6. Decisioni tecniche

- **Q1 — Un solo motore.** Nuovo nucleo numerico `src/dist_math.cpp`: densità con
  la forma a punto di sella di Loader (corregge N4), gamma e beta incomplete con
  serie, frazione continua e sviluppo asintotico uniforme per i parametri grandi
  (N1, N5, N6), code inferiore e superiore calcolate direttamente (N2, N3),
  inverse che cercano sulla coda più piccola (N7). Le cumulate discrete passano da
  beta e gamma incomplete (nessuna somma lunga); l'ipergeometrica somma con il
  rapporto tra termini vicini partendo dal lato più corto.
- **Q2 — Chi lo usa.** Sulla Plus `calc_library` chiama questo motore: Distribution,
  Statistics, Run-Matrix, Spreadsheet e Program danno lo stesso numero (D-2).
- **Q3 — Pico 2 W.** Risposta a D-4: il motore è **lo stesso sulle due schede**
  (`dist_math.cpp` nel nucleo comune), chiamato da `statistics.cpp` e
  `calc_library.cpp`; niente rami `#if`, nessuna funzione nuova sul Pico 2 W.
- **Q4 — Modalità.** Nucleo puro `fx::dmode` (stato, campi, formula, modello del
  grafico, tabella) e controller diviso in tre sorgenti; `graph_view` per griglia,
  assi e curva.
- **Q5 — Immagini.** Sfondo, PICTURE, Fade I/O e BGV-WIN usano le funzioni di
  Graph (`graph_files.cpp`) in un componente della Plus, `GraphPictures`. Durante lo
  sviluppo si è visto che GraphApp non può usarlo ora: il suo codice è comune al Pico
  2 W congelato e la sua immagine cambierebbe (domanda per la v1.33.0).
  Sfondo e Fade sono quelli di Graph (18-6 «come nella modalità Graph»); Grid, Axes
  e Label sono propri di Distribution, perché i valori iniziali sono diversi.
- **Q6 — Finestra.** Automatica, propria della modalità: non tocca la V-Window di
  Graph. La V-Window di uno sfondo si applica solo con la conferma.
- **Q7 — Calcoli.** Ogni ricalcolo è un `step::Task` con un numero di richiesta: una
  modifica nuova annulla quello in corso; il risultato di una richiesta vecchia non
  si scrive mai.
- **Q8 — Coerenza.** Un solo punto cambia lo stato e scrive insieme limiti, Tail,
  parametri e p; un errore lascia tutto com'era.

## 7. Formati

- **Sezione `0x0117` v2**: per ogni distribuzione Tail, x, Lower, Upper, parametri,
  colore; distribuzione scelta, Grid/Axes/Label, schermata della striscia; in coda lo
  stato delle 24 funzioni com'è nella v1. p non si salva: si ricalcola dai valori.
- **v1 letta**: le 24 funzioni restano identiche; i parametri della C.D cambiati
  dall'utente diventano Lower, Upper e parametri della distribuzione con Tail ≤X≤,
  la x viene dalla P.D.
- **Ritorno alla v1.31.0**: una sezione con versione più nuova si conserva senza
  leggerla (come `0x0111` nella v1.30.0); prova con il codice vero di `58a7eeb`.
- **eActivity**: solo il tipo di striscia nuovo; versione del documento invariata.
- Nessun tipo di file nuovo.

## 8. Differenze motivate dalla fx-CG50

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320 invece di 384 × 216: le otto distribuzioni si vedono tutte insieme, il grafico ha un altro rapporto e un'altra finestra | schermo |
| D2 | Icone di Tail e delle distribuzioni disegnate da noi | diritti |
| D3 | Tasti della PicoCalc (F6 = SHIFT F1; FORMAT = SHIFT 5) | tastiera |
| D4 | Immagini `.pcpict` sulla microSD invece di `g3p` | formato proprio |
| D5 | Calcoli in `double` (circa 15 cifre) invece dell'aritmetica decimale | processore |
| D6 | Nomi e messaggi propri del progetto dove il manuale non li riporta | V3 |
| D7 | Le estensioni EX-01…EX-07 | richiesta del proprietario |

## 9. Voci da confermare su una fx-CG50 (V)

| # | Che cosa il manuale non dice | Scelta |
|---|---|---|
| V1 | ordine delle distribuzioni dopo le prime tre | quello degli esempi di 18-9 e 18-10 |
| V2 | valori iniziali, salvo Binomial | x, Lower, Upper 0; Poisson λ 1; Geometric p 0.5; Hypergeometric n 1, M 1, N 2; Normal σ 1, μ 0; df 1 |
| V3 | testo degli errori per dominio, limiti di 18-11 e Lower > Upper | messaggi del progetto con il motivo |
| V4 | forma dei valori molto grandi, molto piccoli o negativi nei sei caratteri | esponenziale abbreviata come nelle celle di Table |
| V5 | regola della finestra automatica | propria, vicina a quella delle schermate (Normal μ ± 4.4σ) |
| V6 | valori iniziali di Grid, Axes, Label | Line, Scale, On, visti in tutte le schermate |
| V7 | tasti della seconda pagina di OPTN | F1 PICTURE, F2 Fade I/O, F3 BGV-WIN |
| V8 | p mostrato dopo un'inversa **discreta** (0.8 scritto o la probabilità vera di x) | domanda D-7 |
| V9 | x non intero nelle discrete | come Statistics di oggi: X= vale 0, le cumulate usano la parte intera |
| V10 | AC sulla schermata del grafico | torna ai parametri come EXIT |
| V11 | se Distribution cambia Ans | sì (EX-07) |

Scelte prese durante la realizzazione, dove la guida tace: WARNING! delle inverse
discrete solo con Data Variable; con Data List il controllo non si mostra; tasti sul
grafico F1 LIMIT, F5 TABLE, F6 G⇔T; SHIFT F4 (Cls) toglie l'immagine richiamata.
Motivi delle altre in [SVILUPPO_v1.32.0.md](SVILUPPO_v1.32.0.md) §5.

## 10. Domande per il proprietario

Una sola richiesta, prima della fase 2. **Risposte del proprietario (29 dicembre
2026)**: approvate tutte le proposte tranne **D-4**: gli errori del nucleo si
correggono **anche sul Raspberry Pi Pico 2 W**. L'immagine del Pico 2 W cambia
quindi solo per questa correzione approvata (nessuna funzione, schermata o modalità
nuova).

| # | Domanda | Proposta |
|---|---|---|
| **D-1** | Il manuale non prevede le 24 funzioni con List e Save Res, l'aggiornamento mentre si digita, i limiti con il cursore, la tabella e le strisce. Si fanno come estensioni? | **Sì, tutte** (EX-01…EX-07), segnate come estensioni. La prima schermata è quella del manuale; le 24 funzioni dietro F6 |
| **D-2** | Il motore numerico nuovo vale per tutta la Plus (Statistics, Run-Matrix, Spreadsheet, Program)? | **Sì**: un solo calcolo, e N1–N7 corretti ovunque |
| **D-3** | Le sette lacune ST-01…ST-07 di Statistics › DIST entrano in questa versione? | **Sì**: usano lo stesso nucleo e lo stesso grafico; altrimenti vanno scritte come differenze e fatte nella v1.33.0 |
| **D-4** | Pico 2 W: ha gli stessi errori N1–N7. Si corregge o resta congelato? | **Resta congelato**, con gli errori scritti tra i problemi noti. Alternativa: correggere solo N1 e N4 (l'immagine cambia; ci sono 106 600 B fino al budget) |
| **D-5** | Oltre i limiti di 18-11 la calcolatrice non apre il grafico, ma il motore nuovo saprebbe calcolare. Si blocca? | **Sì, come la calcolatrice**, con un messaggio che dice il limite; le 24 funzioni di F6 calcolano anche oltre |
| **D-6** | Nella formula i valori sono troncati a sei caratteri (0.96875 → 0.9687). Si fa uguale? | **Sì**, con il valore intero in EDIT/VIEW come sulla calcolatrice |
| **D-7** | Dopo un'inversa discreta (Binomial, Numtrial 5, p 0.5: scrivendo 0.8 viene x = 3) si mostra il p scritto o quello vero di x? | **Quello vero** (0.8125), così formula e grafico restano coerenti |
