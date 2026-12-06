# Analisi delle fonti — v1.27.0: Conic Graphs alla parità

Scritto **prima** del codice della v1.27.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Conic Graphs** dalla Base della v1.17.0
(ritoccata nella v1.25.0 sul modulo comune `fx::conicmath`) alla parità
completa con la fx-CG50, così la modalità passa ad **Available** (niente
triangolo ambra, campo `missing` vuoto).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.26.0
salvo i byte della versione, stessi simboli agli stessi indirizzi, schermate
degli script della v1.26.0 identiche, `architecture_test` verde con le 23
modalità. Ogni modifica ai file comuni è dietro `FXAI_BOARD_PICO_PLUS_2W` o
`FXAI_MODE_CONICGRAPHS` con il codice di prima nel ramo `#else`, oppure in
file compilati solo per la Plus. **Geometry non cambia**: le funzioni
esistenti di `fx::conicmath` restano bit per bit (solo aggiunte), i test di
Geometry della v1.26.0 restano verdi senza modifiche.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi, dei menu, dei messaggi e alle formule dei modelli, che sono
matematica); un test per voce; Available solo con la tabella completa;
nessun «TESTED ON HARDWARE» senza prova fisica; schermate nuove dalla
**354**; prove su hardware dalla **HW-463**.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `af59b99` (v1.26.0 `9f24db2` + caricamento e rimozione del PDF) | punto di partenza; build di riferimento delle due schede in `/home/user/ref126` (fase 0): Plus 3 985 560 B, Pico 2 W 1 957 784 B |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/CONIC_GRAPHS.md (Base), ANALISI_FONTI_v1.25.0 §8 (formule e tolleranze di `fx::conicmath`), ANALISI_FONTI/SVILUPPO v1.26.0 (modello Base → Available) | regole, struttura, numeri del cancello precedente |
| 3 | `include/conic.hpp`, `src/conic.cpp` (6 modelli RECT, `State` con A B H K R, G-Solve VERTEX/FOCUS/CENTER/RADIUS/ASYMPT/e), `src/apps/conic_app.cpp` (elenco, coefficienti, grafico con F1 TRACE e F5 G-SOLVE), sezione `0x0108` v1 (`FXAI_MODE_CODEC(conic…)`), `.pcconic` v1 (`PCCN`), strisce «Conics Graph»/«Conics Editor» (`src/eactivity.cpp`), voce del registro (`src/app_registry.cpp`) | la Base da portare alla parità |
| 4 | `include/conic_math.hpp`, `src/conic_math.cpp` (v1.25.0) | forma canonica, fuochi, vertici, direttrici, assi, asintoti, eccentricità, semilato retto, intersezioni con una retta, tangenti: il nucleo comune con Geometry |
| 5 | Graph alla parità (v1.22.1): `src/apps/graph_plot.cpp` (TRACE, ZOOM, SKETCH, G-SOLVE con ← → ed EXE, PAN, Modify con Step e COPY), `include/graph2d.hpp`, `include/graph_view.hpp`; Recursion e Dyna (v1.24.0, v1.26.0) come modelli di controller autonomi | riuso del comportamento e del disegno |
| 6 | **Guida dell'utilizzatore fx-CG50, software 3.00, italiano** (`fx-CG50_Soft_IT.pdf`, 623 pagine, A4, copertina «fx-CG50»), caricata dal proprietario e tolta dall'albero per il diritto d'autore (commit `af59b99`); letta dalla storia di git (`b527364`) nello spazio temporaneo, **mai ricommittata**. Testo con `pdftotext -layout`, schermate con `pdftoppm` | 5-48 (PDF 188), 5-49 (189), 5-59 (199), 5-60 (200), 5-61 (201), Modify 5-36…5-38 (176–178), Pan 5-9, eActivity (tabella delle strisce, «Conics Graph» senza dati → «Conics Editor»), 13-5 (voce CONICS del Memory Manager, «Dati di impostazione Conics»), 13-13 (CONICS nel trasferimento), α-4 (errori di Graph, Dyna, Table, Recursion, Conic Graphs) |
| 7 | **Foglio di lavoro di Casio Education UK** «Plotting circles and conics on the fx-CG50» (worksheet del video «Conic Graphs – Plot and Modify», 5 pagine, 34 schermate della calcolatrice), `education.casio.co.uk/app/uploads/2022/08/Conic-Graphs-Plot-and-Modify-Worksheet-fx-CG50-7.pdf` | **liste dei modelli POL e PARAM** e condizioni non mostrate dal manuale (§2); valori dei coefficienti condivisi tra i modelli; ordine dei coefficienti nelle schermate MODIFY |
| 8 | Manuale inglese **fx-9860GII v2.11** (`fx-9860GII_Soft_v211_EN.pdf`, casio.com), §5-27 e 5-36 | conferma della stessa modalità (CONICS) con le stesse schermate e gli stessi esempi del manuale della fx-CG50 |

Lettura dei tasti negli esempi del manuale: nell'estrazione del testo `m` =
MENU, `!` = SHIFT, `J` = EXIT, `w` = EXE, `K` = OPTN, `f`/`c` = cursore
su/giù (o le cifre secondo il contesto), `d`/`e` = cursore sinistro/destro,
`a` = 0, `b` = 1; le cifre degli esempi si decifrano dalle immagini (es.
5-60 «bwcwdw» = 1, 2, 3 → A = 1, K = 2, H = 3 per X = (Y−2)² + 3).

## 2. Liste dei modelli: fonti e certezza

Il manuale mostra la schermata «Select Equation» solo in parte (5-49: le
righe 6–8 della lista RECT) e, negli esempi, la posizione di quattro modelli:
X=AY²+BY+C (RECT, secondo: «1(RECT) c»), X=A(Y−K)²+H (RECT, primo: 5-60
«w» subito), (X−H)²+(Y−K)²=R² (RECT, quinto: 5-61 «cccc w»), R=2Acosθ (POL,
quinto: 5-49 «2(POL) cccc»), X=H+T;Y=K+AT² (PARAM, secondo: 5-38 «3(PARAM)
c»). Il foglio di lavoro (fonte 7) aggiunge le altre schermate.

Certezza: **C** = certa (il modello e la sua posizione si vedono in una
schermata o si deducono dai tasti di un esempio); **A** = alta (si vede il
modello ma la posizione è dedotta, o la posizione è certa e il modello è il
solo coerente con le icone e i vicini); **I** = **incerta**, ricostruita per
simmetria con i modelli vicini, **da confermare** (§10).

### 2.1 RECT (F1): nove modelli, tutti certi

| # | Modello | Coefficienti (ordine sullo schermo) | Condizioni mostrate | Fonte | Certezza |
|---|---|---|---|---|---|
| R1 | X=A(Y−K)²+H | A, K, H | (A≠0) | 5-60 (tasti), F7 p. 3 (lista, coefficienti A=1 K=−1 H=3, MODIFY) | C |
| R2 | X=AY²+BY+C | A, B, C | (A≠0) | 5-49 (tasti e grafico: x = 2y² + y − 1), F7 p. 3 (lista) | C (condizione: A) |
| R3 | Y=A(X−H)²+K | A, H, K | (A≠0) | F7 p. 3 (terza riga della lista) | C (ordine e condizione: A) |
| R4 | Y=AX²+BX+C | A, B, C | (A≠0) | F7 p. 1 (riga sopra la circonferenza) | C (condizione: A) |
| R5 | (X−H)²+(Y−K)²=R² | H, K, R | (R>0) | 5-61 (tasti), F7 p. 1 (lista e coefficienti H=3 K=−1 R=2.23606797 (R>0)) | C |
| R6 | AX²+AY²+BX+CY+D=0 | A, B, C, D | (A>0) sulla riga di A; ((B²+C²−4AD)>0) su una riga propria | 5-49 (schermata dei coefficienti), F7 p. 4 | C |
| R7 | (X−H)²/A²+(Y−K)²/B²=1 | A, B, H, K | (A>0), (B>0) | 5-49 (lista), F7 p. 3 (coefficienti A=1 B=2 H=2 K=1) | C |
| R8 | (X−H)²/A²−(Y−K)²/B²=1 | A, B, H, K | (A>0), (B>0) | 5-49 (lista), F7 p. 3 (coefficienti, MODIFY) | C |
| R9 | (Y−K)²/A²−(X−H)²/B²=1 | A, B, **K, H** | (A>0), (B>0) | F7 p. 4 (ultima riga della lista, senza freccia ↓; MODIFY con A=1 B=2 K=1 H=2 e i vertici in (2, 0) e (2, 2)) | C (condizioni: A) |

«C (condizione: A)»: il modello e la posizione sono certi, la condizione
mostrata accanto al coefficiente è dedotta (la stessa del modello gemello
con la condizione visibile). **Nota sulla v1.26.0**: il modello
«(Y−K)²/B²−(X−H)²/A²=1» della Base ha A e B scambiati rispetto alla
fx-CG50 (R9 ha A sotto (Y−K)²): la lettura dei dati della v1 scambia A e B,
così la curva resta la stessa (CG-84).

### 2.2 PARAM (F3): sei modelli («gli stessi grafici nello stesso ordine», F7 p. 4)

| # | Modello | Coefficienti | Condizioni | Fonte | Certezza |
|---|---|---|---|---|---|
| P1 | X=H+AT², Y=K+T | A, H, K | (A≠0) | posizione 1 = parabola R1 (F7: «stesso ordine»); 5-38: P2 è il secondo | **I** (forma e ordine dei coefficienti dedotti) |
| P2 | X=H+T, Y=K+AT² | A, H, K | (A≠0) | 5-38 (tasti «c», schermata dei coefficienti A=2 (A≠0) H=0 K=0, MODIFY) | C |
| P3 | X=H+RcosT, Y=K+RsinT | H, K, R | (R>0) | posizione 3 = circonferenza (F7: «stesso ordine»; nessuna schermata) | **I** (forma e ordine dei coefficienti dedotti) |
| P4 | X=H+AcosT, Y=K+BsinT | A, B, H, K | (A>0), (B>0) | F7 p. 4 (lista: prima riga visibile, con la freccia ↑) | C (coefficienti e condizioni: A) |
| P5 | X=H+A/cosT, Y=K+BtanT | A, B, H, K | (A>0), (B>0) | F7 p. 4 (lista, coefficienti A=1 (A>0) B=2 (B>0) H=0 K=0, MODIFY) | C |
| P6 | X=H+BtanT, Y=K+A/cosT | A, B, H, K | (A>0), (B>0) | F7 p. 4 (ultima riga della lista, senza freccia ↓) | C (coefficienti e condizioni: A) |

### 2.3 POL (F2): quindici modelli

| # | Modello | Tipo | Coefficienti | Condizioni | Fonte | Certezza |
|---|---|---|---|---|---|---|
| L1 | R=EP/(1−Ecosθ) | parabola (E=1) | P | (P≠0); E=1 fisso | F7 p. 5 (prima riga, icona della parabola aperta a destra; «la prima è la parabola con e = 1 e non si può cambiare») | C (presentazione di E: **I**, Q3) |
| L2 | R=EP/(1+Ecosθ) | parabola | P | (P≠0) | F7 p. 5 (seconda riga, aperta a sinistra) | C |
| L3 | R=EP/(1−Esinθ) | parabola | P | (P≠0) | F7 p. 5 (terza riga, aperta in alto, freccia ↓) | C |
| L4 | R=EP/(1+Esinθ) | parabola | P | (P≠0) | posizione 4: R=2Acosθ è il quinto (5-49) e le tre righe sopra sono L1–L3; per simmetria | **A** |
| L5 | R=2Acosθ | circonferenza | A | (A≠0) | 5-49 (tasti «cccc» ed esempio r = 4cosθ con A = 2) | C (condizione: **I**) |
| L6 | R=2Asinθ | circonferenza | A | (A≠0) | F7 p. 5 (riga sopra A²=…, freccia ↑) | C (condizione: **I**) |
| L7 | A²=B²+R²−2BRcos(θ−C) | circonferenza (centro in coordinate polari (B, C), raggio A) | A, B, C | (A>0) | F7 p. 5 | C (condizioni: **I**) |
| L8 | R=EP/(1−Ecosθ) | ellisse | E, P | (0<E<1), (P≠0) | F7 p. 5 (lista e coefficienti) | C |
| L9 | R=EP/(1+Ecosθ) | ellisse | E, P | (0<E<1), (P≠0) | per simmetria con L2 e L12–L15 (la schermata salta da L8 a L10) | **A** |
| L10 | R=EP/(1−Esinθ) | ellisse | E, P | (0<E<1), (P≠0) | F7 p. 5 (lista, icona dell'ellisse) | C |
| L11 | R=EP/(1+Esinθ) | ellisse | E, P | (0<E<1), (P≠0) | F7 p. 5 (lista, icona dell'ellisse) | C |
| L12 | R=EP/(1−Ecosθ) | iperbole | E, P | (E>1), (P≠0) | F7 p. 5 (lista con la freccia ↓, coefficienti) | C |
| L13 | R=EP/(1+Ecosθ) | iperbole | E, P | (E>1), (P≠0) | per simmetria con le parabole e le ellissi | **I** |
| L14 | R=EP/(1−Esinθ) | iperbole | E, P | (E>1), (P≠0) | idem | **I** |
| L15 | R=EP/(1+Esinθ) | iperbole | E, P | (E>1), (P≠0) | idem (dopo L12 c'è almeno un'altra riga: freccia ↓) | **I** |

### 2.4 Modelli da confermare (prima del codice)

- **P1** X=H+AT², Y=K+T e **P3** X=H+RcosT, Y=K+RsinT: forma e ordine dei
  coefficienti dedotti dall'ordine «come RECT» (le altre quattro righe di
  PARAM sono certe).
- **L13–L15** (iperboli con 1+Ecosθ, 1−Esinθ, 1+Esinθ): la lista mostra
  solo L12 e una freccia ↓; ricostruite come per le parabole e le ellissi.
- **L4** e **L9** (alta certezza per posizione e simmetria).
- Presentazione della **parabola polare** (E fisso a 1: riga «E=1» non
  modificabile oppure assente) e condizioni di **L5–L7** (non mostrate in
  nessuna fonte).

Totale: **30 modelli** (9 RECT, 15 POL, 6 PARAM). Lettere dei coefficienti:
A, B, C, D, E, H, K, P, R (nove).

## 3. Che cosa dice il manuale (riassunto con parole nostre)

**Uso (5-48, 5-49).** Si sceglie il tipo di funzione con F1 RECT
(cartesiane), F2 POL (polari) o F3 PARAM (parametriche); si sceglie il
modello nella lista con su/giù ed EXE; si danno i coefficienti (EXE passa
alla riga seguente) e si disegna con F6 DRAW. La schermata dei coefficienti
mostra in alto la formula e un'icona del tipo di curva, una riga per
coefficiente con la condizione a destra e, per R6, la condizione congiunta
su una riga propria. F1 MODIFY al posto di F6 DRAW apre la funzione Modify.
SHIFT 5 FORMAT, su una qualsiasi schermata della modalità, apre il dialogo
del colore del grafico. Dopo il disegno, EXIT EXIT torna alla lista (5-49,
passo 4: «JJ» e poi F2 POL).

**Modify (5-36…5-38).** Sulla schermata del grafico compaiono in basso a
sinistra i coefficienti con i valori e il valore Step; la riga modificabile
è in **magenta** (con il segno ▶). Su/giù sceglie il coefficiente o Step;
← → cambiano il valore di ±Step; si può anche scrivere il valore (o lo Step)
con i tasti numerici ed EXE. In alto la riga d'aiuto «usa ← → o scrivi»,
la formula a sinistra e «MODIFY» in basso a destra; nelle schermate il
grafico precedente resta tenue (giallo) dietro a quello nuovo. EXIT esce.
L'espressione deve avere **da 1 a 5 variabili**, altrimenti errore («Too
Many Variables» oltre cinque, α-4). Con Modify in corso, OPTN F1 COPY copia
l'espressione con i valori nella lista delle relazioni di Graph; una riga
già usata per il grafico dà «Expression in use» (5-39, α-4). Esempio 5-38:
P2 con A=2, H=0, K=0 → MODIFY → giù, H = −1 → giù, K = −1 → EXIT; Step = 0,5
nell'esempio di Graph, 1 nelle schermate del foglio di lavoro.

**G-Solve (5-59…5-61).** Dopo il disegno SHIFT F5 G-SOLVE mostra un menu
che dipende dal tipo della curva: parabola **FOCUS, VERTEX, LENGTH** (latus
rectum), **e**, **DIRECTX**, **SYMMETRY** (asse di simmetria), **X-ICEPT**,
**Y-ICEPT** (F1…F6 e la seconda pagina); circonferenza **CENTER, RADIUS,
X-ICEPT, Y-ICEPT**; ellisse **FOCUS, VERTEX, CENTER, e, X-ICEPT, Y-ICEPT**;
iperbole **FOCUS, VERTEX, CENTER, e, ASYMPT, X-ICEPT, Y-ICEPT**. Con due
fuochi (ellisse, iperbole) → calcola il secondo e ← torna al primo; vertici
dell'iperbole idem (due); vertici dell'ellisse: → il seguente, ← i
precedenti, quattro in tutto. Le schermate: il punto segnato con una croce
magenta, le linee tratteggiate verso gli assi, «[EXE]:Show coordinates» in
alto, il nome della voce («FOCUS», «CENTER») in basso a destra e «X=… Y=…»
in fondo; LENGTH scrive «L=1» (X=(Y−2)²+3, 5-60: fuoco (3,25; 2)).

**Pan (5-9).** Vale in Graph, **Conic Graphs**, Table e Recursion (non con
Dual Screen G+G o GtoT): OPTN F2 PAN mette un puntatore al centro; EXE
afferra, le frecce spostano lo schermo, EXE ridisegna e rilascia; EXIT esce.

**eActivity.** Strisce «Conics Graph» (dati della schermata del grafico) e
«Conics Editor» (dati della lista delle funzioni); una striscia Conics Graph
senza dati del grafico apre la schermata Conics Editor.

**MEMORY (13-5).** Voce **CONICS** «Dati di impostazione Conics», non
soggetta a sovrascrittura; trasferita anche dalla e verso i modelli
precedenti (13-13).

**Errori (α-4)** comuni a Graph, Dyna Graph, Table, Recursion, Conic
Graphs: **Range ERROR** (il ridisegno supera le impostazioni della
V-Window), **Too Many Variables** (Modify con più di cinque variabili),
**Expression in use** (COPY di Modify su una riga usata per il grafico).

## 4. Stato nella v1.26.0 (Base della v1.17.0)

| Che cosa | v1.26.0 |
|---|---|
| Tipi | solo **RECT**, senza F1/F2/F3 (lista diretta) |
| Modelli | **6** (R1, R3, R5, R7, R8 e la gemella di R9 con A e B scambiati); mancano R2, R4, R6, tutti i POL e i PARAM |
| Coefficienti | A, B, H, K, R in `State::coef`, come espressioni; condizioni controllate solo al DRAW con «Math ERROR»; nessuna condizione sullo schermo; ordine diverso dal manuale (R1: A, H, K) |
| Valori | per lettera, condivisi tra i modelli (come la calcolatrice); iniziali A=1, B=1, H=0, K=0, R=1 |
| MODIFY, FORMAT | **mancano** (un solo colore, Graph[0]) |
| Grafico | V-Window di Graph, assi senza griglia, formula in alto; **F1 TRACE**, **F5 G-SOLVE** (non su SHIFT); niente ZOOM, V-WIN, SKETCH, PAN, Setup |
| G-Solve | menu unico VERTEX, FOCUS, CENTER, RADIUS, ASYMPT, e (Math ERROR se non vale); **mancano** LENGTH, DIRECTX, SYMMETRY, X-ICEPT, Y-ICEPT, i menu per tipo, ← → tra i risultati, EXE |
| File | `.pcconic` v1 (modello + 5 `f64`), F5 FILE nella lista |
| Record | sezione `0x0108` v1 (stessa codifica) |
| Strisce | «Conics Graph» apre il grafico se i coefficienti sono validi, altrimenti l'elenco; «Conics Editor» l'elenco |
| MEMORY | nessuna voce CONICS |

## 5. Tabella di parità CG-01…CG-90

Stato: **F** fatto, **P** parziale, **M** manca nella v1.26.0. Test: nome del
caso; `conic_test` è il nucleo puro (fase 2, con il riferimento Python
`tests/conic_reference.py --check`), `conic_flow_test` il controller con i
tasti veri (fase 3). Un caso per voce.

### 5.1 Tipo di funzione e lista dei modelli

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-01 | 5-48 p.2 | All'ingresso la lista «Select Equation» del tipo in uso (iniziale RECT); **F1 RECT, F2 POL, F3 PARAM** cambiano la lista; il tipo e la riga scelta restano (sezione) | P | `conic::Kind`, `modelsOf(kind)` | `conic_flow_test` `typeKeys` |
| CG-02 | 5-49 | Ogni riga: formula (frazioni su due livelli come nelle schermate) e **icona** del tipo di curva disegnata da noi; frecce ↑/↓ di scorrimento; la riga scelta evidenziata; su/giù, EXE apre i coefficienti | P | lista propria con le icone (D6) | `conic_flow_test` `listRowsIcons` |
| CG-03 | 5-60 | R1 X=A(Y−K)²+H: coefficienti A, K, H; (A≠0); parabola aperta a destra (A>0) o a sinistra | P | §8 | `conic_test` `modelR1` |
| CG-04 | 5-49 | R2 X=AY²+BY+C: A, B, C; (A≠0); esempio x = 2y² + y − 1 | M | §8 | `conic_test` `modelR2` |
| CG-05 | F7 | R3 Y=A(X−H)²+K: A, H, K; (A≠0) | F | §8 | `conic_test` `modelR3` |
| CG-06 | F7 | R4 Y=AX²+BX+C: A, B, C; (A≠0) | M | §8 | `conic_test` `modelR4` |
| CG-07 | 5-61 | R5 (X−H)²+(Y−K)²=R²: H, K, R; (R>0); esempio (X+2)²+(Y+1)²=2² | F | §8 | `conic_test` `modelR5` |
| CG-08 | 5-49 | R6 AX²+AY²+BX+CY+D=0: A, B, C, D; (A>0) e ((B²+C²−4AD)>0) | M | §8 | `conic_test` `modelR6` |
| CG-09 | 5-49 | R7 ellisse: A, B, H, K; (A>0), (B>0); anche con A < B (asse maggiore verticale) e A = B (circonferenza) | F | §8 | `conic_test` `modelR7` |
| CG-10 | 5-49 | R8 iperbole orizzontale: A, B, H, K; (A>0), (B>0) | F | §8 | `conic_test` `modelR8` |
| CG-11 | F7 | R9 (Y−K)²/A²−(X−H)²/B²=1: A, B, K, H; (A>0), (B>0) | P (A e B scambiati) | §8 | `conic_test` `modelR9` |
| CG-12 | F7 | P1 X=H+AT², Y=K+T (da confermare, §2.4) | M | §8 | `conic_test` `modelP1` |
| CG-13 | 5-38 | P2 X=H+T, Y=K+AT²: A, H, K; (A≠0) | M | §8 | `conic_test` `modelP2` |
| CG-14 | F7 | P3 X=H+RcosT, Y=K+RsinT (da confermare) | M | §8 | `conic_test` `modelP3` |
| CG-15 | F7 | P4 X=H+AcosT, Y=K+BsinT | M | §8 | `conic_test` `modelP4` |
| CG-16 | F7 | P5 X=H+A/cosT, Y=K+BtanT | M | §8 | `conic_test` `modelP5` |
| CG-17 | F7 | P6 X=H+BtanT, Y=K+A/cosT | M | §8 | `conic_test` `modelP6` |
| CG-18 | F7 | L1–L4 parabole R=EP/(1∓Ecosθ), R=EP/(1∓Esinθ) con E=1 (L4 da confermare) | M | §8 | `conic_test` `modelPolarParabolas` |
| CG-19 | 5-49 | L5 R=2Acosθ (esempio r = 4cosθ: circonferenza di centro (2, 0) e raggio 2) | M | §8 | `conic_test` `modelL5` |
| CG-20 | F7 | L6 R=2Asinθ | M | §8 | `conic_test` `modelL6` |
| CG-21 | F7 | L7 A²=B²+R²−2BRcos(θ−C): centro (B cos C, B sin C), raggio A; C nell'unità di Angle del Setup | M | §8 | `conic_test` `modelL7` |
| CG-22 | F7 | L8–L11 ellissi R=EP/(1∓E…) con (0<E<1), (P≠0) (L9 da confermare) | M | §8 | `conic_test` `modelPolarEllipses` |
| CG-23 | F7 | L12–L15 iperboli con (E>1), (P≠0) (L13–L15 da confermare) | M | §8 | `conic_test` `modelPolarHyperbolas` |

### 5.2 Schermata dei coefficienti

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-24 | 5-49 | In alto formula e icona; una riga per coefficiente nell'ordine di §2 con la **condizione a destra** (tutte visibili); per R6 la condizione congiunta su una riga propria; la riga scelta evidenziata | P | `conditionText(model, letter)`, `jointCondition(model)` | `conic_flow_test` `coefScreenConditions` |
| CG-25 | 5-49 p.4 | Valori come espressioni del motore unico (anche `√5`, `2π`, variabili A–Z della memoria); EXE conferma e scende alla riga seguente; il valore si mostra calcolato («R=2.23606797») | F | invariato | `conic_flow_test` `coefExpressions` |
| CG-26 | F7 p.3 | Valori **per lettera, condivisi** tra tutti i modelli e i tre tipi («A, H e K usano i valori di prima»); non sono le variabili A–Z della memoria (Q2) | P (cinque lettere) | `State::value[9]` | `conic_test` `valuesSharedByLetter`; `conic_flow_test` `valuesKeptAcrossModels` |
| CG-27 | 5-49 (Q4) | Una condizione violata **non** impedisce di scrivere il valore; F6 DRAW (e F1 MODIFY) la controllano: «Math ERROR» con la condizione violata, nessun disegno | P | `conic::check` | `conic_test` `conditionsEveryModel`; `conic_flow_test` `drawRefusedOnCondition` |
| CG-28 | 5-49 | **F6 DRAW** disegna il modello con i coefficienti | F | | `conic_flow_test` `drawFromCoef` |
| CG-29 | 5-49 p.4 | **EXIT** dal grafico torna ai coefficienti, EXIT dai coefficienti alla lista (stesso tipo, stessa riga) | F | | `conic_flow_test` `exitChain` |

### 5.3 MODIFY

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-30 | 5-36, 5-49 | **F1 MODIFY** dalla schermata dei coefficienti: controlla le condizioni e disegna, poi la modalità Modify | M | | `conic_flow_test` `modifyStarts` |
| CG-31 | 5-36, 5-38 | Schermo: riga d'aiuto in alto («← → o scrivi un valore»), formula in alto a sinistra, coefficienti con i valori e **Step** in basso a sinistra, la riga scelta in **magenta** con ▶, «MODIFY» in basso a destra | M | `drawModify` | `conic_flow_test` `modifyLayout` |
| CG-32 | 5-37 p.6–7 | Su/giù scelgono il coefficiente o Step (ciclico: Step è l'ultima riga) | M | | `conic_flow_test` `modifySelect` |
| CG-33 | 5-37 p.8 | ← → cambiano il coefficiente scelto di −/+Step e ridisegnano; il grafico di prima resta **tenue** dietro al nuovo fino alla modifica seguente | M | `Modify::stepValue` (nucleo), sagoma tenue | `conic_test` `modifyStep`; `conic_flow_test` `modifyArrowsGhost` |
| CG-34 | 5-37 p.8 | Scrittura diretta: una cifra (o −, ., `(`) apre l'immissione del valore del coefficiente scelto o di Step; EXE conferma | M | | `conic_flow_test` `modifyTypedValue` |
| CG-35 | 5-37 p.6 | **Step**: valore iniziale 1 (Q14), deve essere > 0 e finito («Math ERROR»); resta nella sezione | M | | `conic_test` `modifyStepRules`; `conic_flow_test` `modifyStepTyped` |
| CG-36 | 5-36, α-4 | Da 1 a **5** variabili: con più di cinque **«Too Many Variables»**, con nessuna «Requires one variable expression.» (controllo del nucleo, valido per ogni espressione; i modelli delle coniche hanno da 1 a 4 coefficienti) | M | `conic::modifyCheck(n)` | `conic_test` `tooManyVariables` |
| CG-37 | (Q5) | Un passo che violerebbe la condizione (es. A da 1 a 0 in R1) non si applica: «Math ERROR» con la condizione, valore invariato | M | | `conic_test` `modifyRefusesCondition`; `conic_flow_test` `modifyConditionMessage` |
| CG-38 | 5-37 p.9 | **EXIT** esce da Modify alla schermata dei coefficienti con i **valori nuovi** | M | | `conic_flow_test` `modifyExitKeeps` |
| CG-39 | 5-39, α-4 | OPTN **F1 COPY**: scelta della riga di Graph (Y1–Y20), EXE copia la conica con i valori nella forma di Graph (Q14); riga selezionata e definita: **«Expression in use»**, nessuna copia | M | `conic::graphForm` | `conic_test` `graphForms`; `conic_flow_test` `modifyCopyExpressionInUse` |

### 5.4 Schermata del grafico

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-40 | 5-49 | Disegno su tutta la finestra della **V-Window di Graph** (condivisa), con la cornice di Graph (griglia, assi, etichette del Setup), nel colore di FORMAT; ogni ramo separato (iperbole), punti fuori dominio interrotti; disegno a passi, tastiera sempre pronta | P | `conic::sample` + `graph2d::Plotter` | `conic_test` `samplingBranches` (riferimento Python); `conic_flow_test` `drawFrameColor` |
| CG-41 | 5-49, α-4 | V-Window non valida al ridisegno: **«Range ERROR»** | M | `validateView` | `conic_flow_test` `rangeError` |
| CG-42 | 5-49 | **SHIFT 5 FORMAT** su lista, coefficienti e grafico: dialogo del colore (i sette colori di Graph); il colore resta nella sezione e vale per il disegno | M | | `conic_flow_test` `formatColor` |
| CG-43 | 5-11 (Graph) | **SHIFT F1 TRACE**: cursore sulla curva al centro del parametro; ← → di un passo (CTRL ×10); su/giù cambia ramo (iperbole); in basso «X=… Y=…» (RECT, PARAM con anche T=…, POL con R=… θ=…) se Coord è On; uscendo dalla finestra la finestra non scorre (Q8); EXIT esce | P | | `conic_flow_test` `traceShiftF1` |
| CG-44 | (tasti) | I tasti **F1…F6 senza SHIFT** sulla schermata del grafico non aprono nulla (TRACE e G-SOLVE solo su SHIFT, come nel manuale); con SHIFT si vedono le etichette TRACE ZOOM V-WIN SKETCH G-SOLV | P (F1, F5 diretti) | | `conic_flow_test` `plainFkeysIgnored` |
| CG-45 | 5-15 (Graph) | **SHIFT F2 ZOOM**: BOX, FACTOR, IN, OUT, AUTO, ORIGINAL, SQUARE, ROUND, INTEGER, PREVIOUS, TRIG, STANDRD, INITIAL come Graph (AUTO, Q9); + e − ingrandiscono e riducono al centro con FACTOR | M | `graph2d::zoom*` | `conic_flow_test` `zoomMenu` |
| CG-46 | 5-6 | **SHIFT F3 V-WIN**: la V-Window di Graph (Xmin…Yscale, F1 INITIAL, F2 TRIG, F3 STANDRD) | M | | `conic_flow_test` `vwindowShared` |
| CG-47 | 5-49 (Sketch) | **SHIFT F4 SKETCH**: Cls, Tangent, Norm, PLOT, LINE, Circle, Vertical, Horz, PEN, Text sul grafico (Tangent e Norm alla conica nel punto del cursore, Q10); Cls li cancella; non salvati | M | | `conic_flow_test` `sketchItems` |
| CG-48 | 5-9 | **OPTN F2 PAN**: puntatore al centro, EXE afferra, frecce spostano la finestra, EXE ridisegna, EXIT esce (Conic Graphs non ha Dual Screen: sempre disponibile) | M | | `conic_flow_test` `panMovesWindow` |
| CG-49 | 5-9 | Frecce senza TRACE né puntatore: scorrimento di 1/8 della finestra (come Graph) | M | | `conic_flow_test` `arrowsScroll` |
| CG-50 | 1-37 | **SHIFT MENU SET UP**: le voci di Graph condivise (Draw Type, Angle, Coord, Grid, Axes, Label, Background, Sketch Line) | M | | `conic_flow_test` `setupShared` |
| CG-51 | 5-49 | **EXIT/AC** dal grafico ai coefficienti (dopo aver chiuso TRACE, risultati, puntatori) | F | | `conic_flow_test` `exitChain` |

### 5.5 G-SOLVE

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-52 | 5-60 | **SHIFT F5 G-SOLVE**: menu del **tipo della curva** (dal nucleo, per ogni modello RECT, POL, PARAM): parabola FOCUS/VERTEX/LENGTH/e/DIRECTX/SYMMETRY/X-ICEPT/Y-ICEPT; circonferenza CENTER/RADIUS/X-ICEPT/Y-ICEPT; ellisse FOCUS/VERTEX/CENTER/e/X-ICEPT/Y-ICEPT; iperbole FOCUS/VERTEX/CENTER/e/ASYMPT/X-ICEPT/Y-ICEPT; R7 con A = B è un'ellisse (Q11) | P (menu unico) | `conic::solveMenu(type)` | `conic_test` `solveMenus`; `conic_flow_test` `solveMenuPerType` |
| CG-53 | 5-60 | **FOCUS**: parabola uno; ellisse e iperbole due, → il secondo, ← il primo (ordine Q11) | P | | `conic_test` `solveFocus`; `conic_flow_test` `solveArrowsFoci` |
| CG-54 | 5-61 | **VERTEX**: parabola uno; iperbole due (← →); ellisse **quattro**, → il seguente, ← il precedente | P | | `conic_test` `solveVertex`; `conic_flow_test` `solveArrowsVertices` |
| CG-55 | 5-61 | **CENTER** (circonferenza, ellisse, iperbole): «X=-2 Y=-1» per (X+2)²+(Y+1)²=2² | F | | `conic_test` `solveCenter` |
| CG-56 | 5-59 | **RADIUS** (circonferenza): «R=…» | F | | `conic_test` `solveRadius` |
| CG-57 | 5-60 | **LENGTH** (parabola): lunghezza del latus rectum «L=…» (L=1 per X=(Y−2)²+3) | M | `2·semiLatusRectum` | `conic_test` `solveLength` |
| CG-58 | 5-59 | **e** (parabola, ellisse, iperbole): «e=…» | F | | `conic_test` `solveEccentricity` |
| CG-59 | 5-59 | **DIRECTX** (parabola): la direttrice disegnata e scritta «X=…» o «Y=…» | M | `conicmath::directrices` | `conic_test` `solveDirectrix` |
| CG-60 | 5-59 | **SYMMETRY** (parabola): l'asse di simmetria disegnato e scritto «Y=…» o «X=…» | M | asse della canonica | `conic_test` `solveSymmetry` |
| CG-61 | 5-59 | **ASYMPT** (iperbole): i due asintoti disegnati, «Y=…X+…» del primo, → il secondo, ← il primo | P | | `conic_test` `solveAsymptotes`; `conic_flow_test` `solveArrowsAsymptotes` |
| CG-62 | 5-59 | **X-ICEPT**: le intersezioni con l'asse x in ordine di x, ← → tra loro; nessuna: «Not Found» | M | `intersectLine` | `conic_test` `solveXIntercepts` (riferimento Python) |
| CG-63 | 5-59 | **Y-ICEPT**: le intersezioni con l'asse y in ordine di y, ← →; nessuna: «Not Found» | M | | `conic_test` `solveYIntercepts` |
| CG-64 | (utente) | G-Solve anche sui modelli **POL e PARAM**: il nucleo li porta alla forma canonica (tipo, centro o vertice, semiassi, asse) e le voci si calcolano come per RECT; confronto con `conicmath::canonical` della quadrica equivalente | M | `conic::canonicalOf(model)` | `conic_test` `solvePolarParam` (riferimento Python) |
| CG-65 | 5-60, 5-61 | Schermo del risultato: croce magenta sul punto, linee tratteggiate verso gli assi, in alto «[EXE]:Show coordinates», il nome della voce in basso a destra, «X=… Y=…» (o L=, e=, R=, la retta) in fondo; EXE lascia le coordinate scritte accanto al punto (come Graph); un punto fuori dalla finestra si scrive ma non si segna (Q11) | P | | `conic_flow_test` `solveResultScreen` |
| CG-66 | (Q11) | Valori esatti entro 1e−12 relativo rispetto al riferimento Python per tutti i 30 modelli e tutte le voci | M | | `conic_test` `solveAllAgainstReference` |

### 5.6 Integrazioni, file, record, errori

| Voce | Pag. | Comportamento atteso | v1.26.0 | Piano | Test |
|---|---|---|---|---|---|
| CG-67 | 10 | Striscia **«Conics Graph»**: apre il grafico con lo stato della striscia; **senza dati del grafico** (mai disegnato o coefficienti non validi) apre «Conics Editor» | P | `State::drawn` | `conic_flow_test` `stripGraphWithoutData` |
| CG-68 | 10 | Striscia **«Conics Editor»**: apre la lista con il tipo e il modello della striscia | F | | `conic_flow_test` `stripEditor` |
| CG-69 | 13-5 | MEMORY: voce **«CONICS»** (impostazioni di Conic Graphs: tipo, modello, valori, Step, colore) sempre in elenco con lo stato («valori iniziali» o il tipo in uso), cancellabile (ritorno ai valori iniziali) | M | voce Plus in `memory_app.cpp` | `conic_flow_test` `memoryConicsItem` |
| CG-70 | 13-13 (Q17) | `.pcconic` **v2** (tipo, modello, nove valori, Step, colore); i **v1** si aprono (R9 con A e B scambiati); i più nuovi rifiutati; OPTN FILE OPEN/SAVE·AS nella lista; Link li porta come file tipizzati | P | `encodeFile`/`decodeFile` | `conic_test` `fileV1V2`; `typed_files_test`; `fuzz_conic` |
| CG-71 | (Q18) | Sezione **`0x0108` v2** (la v1 si legge); tornando alla v1.26.0 la v2 resta conservata e isolata (Conic riparte dai valori iniziali), ritornando alla v1.27.0 si rilegge intatta | P | codec con versione | `conic_test` `sectionV1V2`; `workspace_v117_test` (record v1.26.0 ↔ v1.27.0); `fuzz_modes`, `fuzz_workspace` |
| CG-72 | — | Registro: Conic Graphs **Available**, `missing` vuoto, descrizione nuova; servizi e dati (Graph per COPY, Strings no) | P | `app_registry.cpp` | `apps_init_test`, `base_modes_test`, `architecture_test` |
| CG-73 | — | Pico 2 W: nessuna modifica (immagine identica salvo la versione, voce Planned della v1.16.0) | F | rami `#else` | `architecture_test`; confronto della mappa e dell'UF2 (fase 4) |
| CG-74 | — | Geometry: uscita invariata (funzioni esistenti di `fx::conicmath` bit per bit; solo aggiunte) | F | | `conic_math_test`, `geometry_conic_*_test` invariati |
| CG-75 | α-4 | Elenco degli errori della modalità: Range ERROR (CG-41), Too Many Variables (CG-36), Expression in use (CG-39), Math ERROR delle condizioni (CG-27, CG-37), Not Found (CG-62/63), Data ERROR dei file e delle sezioni (CG-70/71); ogni messaggio con un test | P | | `conic_flow_test` `errorsCatalogue` |

Le voci CG-76…CG-90 sono **riservate** alle voci che la fase 2 o la fase 3
dovessero scoprire (come E1 della v1.26.0); la copertura si conta su quelle
effettivamente scritte (75 alla fine della fase 1).

## 6. Decisioni tecniche (risposte scritte)

**Q1 — Liste dei modelli.** Le trenta righe di §2 nell'ordine indicato,
con le formule come testo nostro (frazioni a due livelli disegnate dal
motore matematico) e icone disegnate da noi. I modelli incerti (§2.4) si
scrivono **solo dopo la conferma** del proprietario.

**Q2 — Valori dei coefficienti.** Un banco proprio di Conic Graphs con nove
valori (A, B, C, D, E, H, K, P, R), condiviso da tutti i modelli dei tre
tipi (foglio di lavoro: «A, H e K usano i valori di prima»); non tocca le
variabili A–Z della memoria (che si possono però usare nelle espressioni).
Valori iniziali **0** (come la schermata di R6 nel manuale: A=0, B=0, C=0,
D=0); i valori della sezione v1 si conservano (A, B, H, K, R).

**Q3 — Parabola polare.** L1–L4 hanno E = 1 fisso: la riga «E=1» si mostra
ma non si sceglie né si modifica (il cursore la salta), P si modifica con
(P≠0). Modify su L1–L4 ha una sola variabile, P. *(Presentazione da
confermare: in alternativa la riga E non si mostra.)*

**Q4 — Condizioni.** Quelle di §2, mostrate a destra delle righe;
controllate al DRAW e al MODIFY in quest'ordine: la prima violata dà «Math
ERROR: (A≠0)» (testo della condizione). Valori non finiti: «Math ERROR».
Per L5–L7 (non mostrate in nessuna fonte): L5, L6 (A≠0) (A < 0 dà la
circonferenza riflessa, valida), L7 (A>0) (B e C qualsiasi).

**Q5 — Condizioni in Modify.** Un passo con ← → che violerebbe la
condizione non si applica (valore invariato, «Math ERROR» breve); un valore
scritto che la viola idem.

**Q6 — Parametro delle curve POL e PARAM.** Il nucleo sceglie il
parametro (non i Tθmin/Tθmax/Tθptch della V-Window): curve chiuse su un
giro intero (0…2π), parabole e iperboli sull'intervallo che copre la
finestra (come oggi le iperboli RECT, con `asinh`), evitando gli angoli
singolari (1 − E cos θ = 0, cos T = 0) che spezzano i rami. L'unità di
Angle del Setup vale per C di L7 e per θ e T mostrati da TRACE; il calcolo
interno è in radianti.

**Q7 — Campionamento.** Ogni ramo in 400 passi del parametro (come la
v1.17.0), con Draw Type del Setup (Connect/Plot); salti di oltre quattro
altezze della finestra interrotti (come Graph); parabole RECT con il
parametro = x (o y) colonna per colonna.

**Q8 — TRACE.** Come il TRACE di Graph per il tipo corrispondente: RECT
X=, Y= (le parabole R3/R4 colonna per colonna); POL R=, θ= (come r= di
Graph); PARAM T=, X=, Y=. Il cursore resta nel dominio della curva e la
finestra **non** scorre (una conica chiusa non ha un «fuori» a destra);
su/giù cambia ramo nelle iperboli. Coord Off: nessun testo.

**Q9 — ZOOM.** Le voci di Graph; **AUTO** tiene X e porta Ymin/Ymax
all'estensione della curva tra Xmin e Xmax con un margine del 5 % (Graph
fa lo stesso con le funzioni); ORIGINAL e PREVIOUS come Graph.

**Q10 — SKETCH.** Come Graph meno **Inverse** (una conica non è una
funzione invertibile in generale: D7). Tangent e Norm usano
`conicmath::tangentAt` nel punto del cursore di TRACE (scelto con ← →, EXE
disegna). Gli schizzi non si salvano (come in Graph e Recursion).

**Q11 — G-SOLVE.** Valori analitici dalla forma canonica (`conicmath`), non
ricerche numeriche. Ordini: fuochi e vertici sull'asse focale nel verso
delle x crescenti (y crescenti se l'asse è verticale); vertici dell'ellisse:
i due dell'asse maggiore e poi i due del minore, ciascuna coppia nel verso
crescente; asintoti per pendenza decrescente; intercette per coordinata
crescente, una tangenza conta una volta. Il tipo della curva viene dal
modello (ellisse R7/P4 con A = B, e L8–L11, restano ellissi: menu
dell'ellisse con fuochi coincidenti nel centro). La finestra non si sposta;
un risultato fuori dalla finestra si scrive ma la croce non si disegna.
Sei cifre significative come Graph (`Norm` del Setup di Run-Matrix).

**Q12 — Intercette.** Tutte quelle reali, anche fuori dalla finestra.
Nessuna: «Not Found» (come ROOT di Graph).

**Q13 — FORMAT.** Un solo colore per il grafico della modalità (i sette
colori di Graph, iniziale blu), nella sezione e nel file; lo stile della
linea resta quello normale (il manuale parla solo del colore).

**Q14 — Modify.** Step iniziale 1 (foglio di lavoro), > 0, nella sezione.
Sagoma tenue: il grafico prima dell'ultima modifica nel giallo chiaro delle
schermate. COPY verso la lista di Graph, nella forma più vicina che Graph
sa disegnare: R1/R2 come X= di Graph, R3/R4 come Y=, L1–L6 e L8–L15 come
r=, P1–P6 come Param (Xt, Yt), R5–R9 come Param con le parametrizzazioni
di P3–P6 (R6 con il suo centro e raggio), L7 come Param X = B cos C + A cos
T, Y = B sin C + A sin T. I valori dei coefficienti si scrivono nel testo
(«compresi i valori dei coefficienti attualmente assegnati», 5-39).

**Q15 — eActivity.** La parte della modalità porta la sezione v2 (con il
flag `drawn`, «grafico disegnato», anche nel record); la striscia
«Conics Graph» apre il grafico solo se `drawn` e le condizioni valgono,
altrimenti «Conics Editor» (manuale).

**Q16 — MEMORY.** Voce «CONICS» come «DYNA MEM»: dimensione della sezione;
DEL con conferma riporta Conic ai valori iniziali (i `.pcconic` sulla SD non
si toccano).

**Q17 — `.pcconic` v2.** Contenitore `PCCN` versione 2; corpo = la
codifica della sezione v2 senza i dati di sessione. v1 letta (modello
0–5 della v1.17.0 → R1, R3, R5, R7, R8, R9; per R9 A e B scambiati);
versione più nuova rifiutata dal contenitore («Data ERROR»).

**Q18 — Sezione `0x0108` v2.** `u8` 2, `u8` tipo (0 RECT, 1 POL, 2
PARAM), `u8` modello nel tipo, `u8` riga evidenziata della lista per ogni
tipo (3 × `u8`), nove `f64` (A B C D E H K P R, finiti), `f64` Step (> 0),
`u8` colore (0–6), `u8` disegnato (0/1). v1 letta come in Q17. Tornando alla v1.26.0 la sezione
v2 è «più nuova»: il record la conserva byte per byte e Conic riparte dai
valori iniziali (nessuna perdita: rientrando nella v1.27.0 si rilegge).

**Q19 — Tasti.** Lista: F1 RECT, F2 POL, F3 PARAM, EXE, OPTN FILE (OPEN,
SAVE·AS: prima era F5). Coefficienti: F1 MODIFY, F6 DRAW. Grafico: SHIFT F1
TRACE, SHIFT F2 ZOOM, SHIFT F3 V-WIN, SHIFT F4 SKETCH, SHIFT F5 G-SOLVE,
OPTN con la sola voce PAN (D9), SHIFT 5 FORMAT, SHIFT MENU SET UP, +/−
zoom, frecce scorrimento. Modify: su/giù, ← →, cifre, OPTN F1 COPY, EXIT.

**Q20 — V-Window e Setup.** Condivisi con Graph (`ws.view`,
`ws.graph.settings`): come la calcolatrice, dove la V-Window e il Setup dei
grafici sono comuni alle modalità grafiche.

**Q21 — Nucleo.** `fx::conic` (riscritto) sopra `fx::conicmath`: per ogni
modello la forma canonica con le formule esatte di §8 (`canonicalOf`) e la
quadrica allineata agli assi (`quadricOf`); i test confrontano
`canonicalOf` con `conicmath::canonical(quadricOf)` e tutti gli elementi con
il riferimento Python indipendente (`tests/conic_reference.py`: quadrica per
espansione diretta di ogni equazione, elementi completando i quadrati).
**Nessuna funzione di `fx::conicmath` cambia e nessuna si aggiunge**: il
latus rectum è 2 × `semiLatusRectum`, le intercette si calcolano sulla
quadrica allineata agli assi (equazioni di secondo grado) nel nucleo di
Conic Graphs. Geometry resta identica per costruzione.

## 7. Differenze inevitabili

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320: grafico 320 × 282 (come Graph), lista con tre righe a due livelli per pagina | pannello della PicoCalc |
| D2 | Tasti della PicoCalc (F1–F6, SHIFT, OPTN, EXIT, EXE, frecce; mappa di `docs/KEYS.md`); CTRL+← → per dieci passi di TRACE | tastiera |
| D3 | CONICS nella sezione `0x0108` del record e nel `.pcconic`, non in `CONICS.g3m`; nessuno scambio con i modelli Casio | formati propri del progetto |
| D4 | Icone dei modelli disegnate da noi (curva stilizzata), non quelle della calcolatrice | nessuna grafica di Casio |
| D5 | Il parametro di POL e PARAM lo sceglie il nucleo (Q6): Tθ della V-Window non serve | la curva intera, sempre |
| D6 | Il modello «(Y−K)²/B²−(X−H)²/A²=1» della v1.17.0 diventa R9 della fx-CG50 con A e B scambiati alla lettura | allineamento al manuale senza perdere i dati |
| D7 | SKETCH senza Inverse | la conica non è il grafico di una funzione |
| D8 | Messaggi in italiano dopo il nome Casio («Math ERROR: (A≠0)», «Not Found») | convenzione del progetto |
| D9 | OPTN del grafico con la sola voce PAN (PICTURE, cioè la cattura dello schermo in un'immagine, resta in Graph) | le immagini dello schermo sono di Graph (`.pcpict`) |

## 8. Formule (nucleo, fase 2)

Tutti i modelli hanno assi paralleli agli assi cartesiani; `canonicalOf` dà
`conicmath::Canonical` (tipo, centro/vertice, φ, a, b, p):

- **Parabole RECT.** R1: vertice (H, K), φ = 0 se A > 0 altrimenti π, p =
  1/(2|A|) (fuoco H + 1/(4A), direttrice X = H − 1/(4A), latus rectum
  1/|A|). R2: vertice (C − B²/(4A), −B/(2A)). R3: vertice (H, K), φ = ±π/2.
  R4: vertice (−B/(2A), C − B²/(4A)).
- **Circonferenze.** R5 centro (H, K), raggio R. R6 centro (−B/(2A),
  −C/(2A)), raggio √(B² + C² − 4AD)/(2A). L5 centro (A, 0), raggio |A|; L6
  (0, A), |A|; L7 centro (B cos C, B sin C), raggio A. P3 centro (H, K),
  raggio R.
- **Ellissi e iperboli RECT/PARAM.** R7/P4 centro (H, K), semiassi A
  (orizzontale) e B; R8/P5 iperbole orizzontale a = A, b = B; R9/P6
  iperbole verticale a = A (lungo y), b = B.
- **Coniche polari** R = EP/(1 − E cos θ) con il fuoco nell'origine e la
  direttrice x = −P: quadrica (1 − E²)x² + y² − 2E²P x − E²P² = 0. Per 1 +
  E cos θ si scambia x con −x, per 1 − E sin θ x con y, per 1 + E sin θ x
  con −y. E = 1: parabola con vertice (−P/2, 0) (per 1 − E cos θ), p = |P|.
  0 < E < 1: centro (E²P/(1 − E²), 0), a = |P|E/(1 − E²), b = |P|E/√(1 −
  E²). E > 1: centro (E²P/(1 − E²), 0), a = |P|E/(E² − 1), b =
  |P|E/√(E² − 1).
- **Parabole PARAM.** P1 X = H + AT², Y = K + T è R1 con lo stesso A, H, K;
  P2 è R3.
- **Elementi**: dalle funzioni esistenti di `conicmath` (fuochi, vertici,
  direttrici, assi, asintoti, eccentricità, semilato retto); latus rectum =
  2 × semilato retto (parabola 2p); intercette = `intersectLine` con gli assi.

## 9. Tolleranze, stime, piano

- **Tolleranze**: valori di G-Solve uguali al riferimento Python entro
  1e−12·max(1, |v|); `canonicalOf` contro `conicmath::canonical(quadricOf)`
  entro 1e−9·scala (la tolleranza `EpsDisc` della v1.25.0); campioni dei
  rami entro 1e−12.
- **Byte** (Plus): nucleo ~12 KB, controller ~35–45 KB a `-Os`
  (`FXAI_PLUS_UI_SIZE_SOURCES`): **+50…70 KB** su 3 985 560 B. Resta molto
  sotto il budget del 90 % (14 141 030 B); la riga informativa 0x3E0000
  (oggi 77 672 B liberi) **potrebbe essere superata**: non è un soffitto
  (il controllo in sola lettura del record della v1.8.0 per chi salta la
  v1.23.0 smette di funzionare, come già annunciato dalla v1.24.0); il
  numero vero si scrive nella fase 4.
- **Tempi**: 400 valutazioni per ramo in C++ puro (nessun parser durante il
  disegno), < 1 ms sul PC, qualche ms sul Cortex-M33 (HW-463…).
- **Stack**: nessuna ricorsione nuova; il frame più grande resta
  `conicmath::recognize` (4 576 B).

| Fase | Contenuto |
|---|---|
| 2 | nucleo `fx::conic` riscritto (30 modelli, condizioni, canonica, G-Solve per tipo, intercette, Modify, forme di Graph per COPY, sezione e file v1 → v2), `conic_test` (una voce un caso), `tests/conic_reference.py --check` in CTest |
| 3 | controller `conic_app.cpp` riscritto (lista, coefficienti, Modify, grafico con TRACE/ZOOM/V-WIN/SKETCH/G-SOLVE/PAN/FORMAT/SET UP), strisce, MEMORY, file, registro Available; `conic_flow_test`; test esistenti aggiornati |
| 4 | cancello: due profili con i sanitizer, `fuzz_conic` nuovo e `fuzz_modes`, `fuzz_workspace`, `fuzz_typedfile`, `fuzz_ui`, `fuzz_eactivity` ≥ 300 s; simulatore (dalla 354, `tests/sim/conic_v127.txt`); firmware; relay |
| 5 | VERSION 1.27.0, `docs/CONIC_GRAPHS.md`, HARDWARE_TEST (HW-463…), SVILUPPO, note, CHANGELOG, BUILD_STATUS, FEATURE_MATRIX, ROADMAP, README |

## 10. Domande al proprietario e risposte (6 dicembre 2026, prima della fase 2)

| # | Domanda | Risposta |
|---|---|---|
| 1 | Modelli ricostruiti **P1** X=H+AT², Y=K+T (A, H, K; A≠0) e **P3** X=H+RcosT, Y=K+RsinT (H, K, R; R>0) | **confermati** |
| 2 | Lista POL: **L4** (parabola 1+Esinθ), **L9** (ellisse 1+Ecosθ), **L13–L15** (iperboli 1+Ecosθ, 1−Esinθ, 1+Esinθ), ordine 1−cos, 1+cos, 1−sin, 1+sin in ogni gruppo | **confermati** |
| 3 | Parabola polare L1–L4: riga «E=1» visibile ma fissa (Q3) | **confermata**: la riga E=1 si vede, il cursore la salta, si modifica solo P |
| 4 | Condizioni di L5, L6 (A≠0) e L7 (A>0, B e C qualsiasi, C nell'unità di Angle) | **confermate** |

Con queste risposte i 30 modelli di §2 sono tutti da realizzare; le voci
«I» e «A» valgono come confermate dal proprietario.
