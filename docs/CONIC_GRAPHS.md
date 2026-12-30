# Conic Graphs — guida (v1.27.0, Available)

Solo **Pimoroni Pico Plus 2 W**. MENU › **9**. Parità con la fx-CG50 (manuale
5-48/5-49, G-Solve 5-59…5-61, Modify 5-36…5-38, Pan 5-9): voci CG-01…CG-75 di
[reports/ANALISI_FONTI_v1.27.0.md](reports/ANALISI_FONTI_v1.27.0.md),
sviluppo in [reports/SVILUPPO_v1.27.0.md](reports/SVILUPPO_v1.27.0.md),
collaudo in [HARDWARE_TEST_v1.27.0.md](HARDWARE_TEST_v1.27.0.md). Il manuale è
usato solo come descrizione del comportamento: testi, icone e codice sono del
progetto.

## 1. Tipi e modelli (F1 RECT, F2 POL, F3 PARAM)

All'ingresso la lista «Select Equation» del tipo in uso; **F1 RECT**, **F2
POL**, **F3 PARAM** cambiano lista, su/giù scelgono (ogni lista ricorda la sua
riga), **EXE** apre i coefficienti. Ogni riga ha la formula su due livelli e
un'icona della curva (schermate 354–356).

| Tipo | # | Modello | Coefficienti (ordine) | Condizioni |
|---|---|---|---|---|
| RECT | 1 | X=A(Y−K)²+H | A, K, H | A≠0 |
| | 2 | X=AY²+BY+C | A, B, C | A≠0 |
| | 3 | Y=A(X−H)²+K | A, H, K | A≠0 |
| | 4 | Y=AX²+BX+C | A, B, C | A≠0 |
| | 5 | (X−H)²+(Y−K)²=R² | H, K, R | R>0 |
| | 6 | AX²+AY²+BX+CY+D=0 | A, B, C, D | A>0; (B²+C²−4AD)>0 |
| | 7 | (X−H)²/A²+(Y−K)²/B²=1 | A, B, H, K | A>0, B>0 |
| | 8 | (X−H)²/A²−(Y−K)²/B²=1 | A, B, H, K | A>0, B>0 |
| | 9 | (Y−K)²/A²−(X−H)²/B²=1 | A, B, K, H | A>0, B>0 |
| POL | 1–4 | R=EP/(1−Ecosθ), (1+Ecosθ), (1−Esinθ), (1+Esinθ): parabole | E=1 fisso, P | P≠0 |
| | 5 | R=2Acosθ | A | A≠0 |
| | 6 | R=2Asinθ | A | A≠0 |
| | 7 | A²=B²+R²−2BRcos(θ−C) | A, B, C | A>0 (C nell'unità di Angle) |
| | 8–11 | le quattro forme R=EP/(1∓E…): ellissi | E, P | 0<E<1, P≠0 |
| | 12–15 | le quattro forme: iperboli | E, P | E>1, P≠0 |
| PARAM | 1 | X=H+AT², Y=K+T | A, H, K | A≠0 |
| | 2 | X=H+T, Y=K+AT² | A, H, K | A≠0 |
| | 3 | X=H+RcosT, Y=K+RsinT | H, K, R | R>0 |
| | 4 | X=H+AcosT, Y=K+BsinT | A, B, H, K | A>0, B>0 |
| | 5 | X=H+A/cosT, Y=K+BtanT | A, B, H, K | A>0, B>0 |
| | 6 | X=H+BtanT, Y=K+A/cosT | A, B, H, K | A>0, B>0 |

Fonti e certezza di ogni modello (manuale, foglio di lavoro di Casio
Education, conferma del proprietario per P1, P3, L4, L9, L13–L15): §2 e §10
dell'analisi. Le polari hanno il fuoco nell'origine e la direttrice x = −P
(1−Ecosθ; le altre forme sono riflesse o ruotate di 90°).

## 2. Coefficienti

- In alto la formula e l'icona, poi una riga per coefficiente con la
  **condizione a destra**; R6 ha la condizione congiunta su una riga propria
  (357); nelle parabole polari la riga **E=1** si vede ma non si sceglie
  (358).
- Un valore è un'espressione del motore unico (variabili A–Z della memoria,
  funzioni, costanti); EXE conferma e passa alla riga seguente.
- I valori sono **per lettera e condivisi** da tutti i modelli dei tre tipi
  (come sulla calcolatrice: passando da un'ellisse a un'iperbole A, B, H, K
  restano); non sono le variabili A–Z. Valori iniziali 0.
- **F6 DRAW** disegna; **F1 MODIFY** disegna e apre Modify. Una condizione
  violata dà «Math ERROR: (A≠0)» (la condizione) e non disegna.
- **EXIT** torna alla lista.

## 3. Modify (F1)

- In basso a sinistra i coefficienti modificabili e **Step**; la riga scelta
  è in magenta con ▶; in alto la riga d'aiuto «←/→ o un valore», in basso a
  destra «MODIFY» (362).
- Su/giù scelgono la riga (Step è l'ultima); **← →** cambiano il valore di
  −/+Step e ridisegnano, con il grafico di prima **tenue** (giallo) dietro;
  una cifra (o −, ., `(`) apre l'immissione del valore o dello Step; EXE.
- Step iniziale 1, sempre > 0 («Math ERROR: Step > 0»). Un passo che
  violerebbe la condizione non si applica («Math ERROR: (A≠0)»).
- Da 1 a 5 variabili: oltre cinque «Too Many Variables» (i modelli ne hanno
  da 1 a 4).
- **OPTN › COPY** (363): la conica con i valori va in una riga della lista di
  Graph (R1/R2 come X=, R3/R4 come Y=, le polari come r=, le altre come
  Param); una riga selezionata e definita dà «Expression in use».
- **EXIT**: ai coefficienti con i valori nuovi.

## 4. Grafico

Sulla **V-Window di Graph** (condivisa), con la cornice, la griglia, gli assi
e lo sfondo del Setup di Graph, nel colore di FORMAT; la formula in alto con
Graph Func On. Le funzioni stanno su **SHIFT** come nel manuale; F1…F6 senza
SHIFT non fanno nulla.

| Tasti | Funzione |
|---|---|
| SHIFT F1 TRACE | cursore sulla curva (← → un passo, CTRL ×10; su/giù l'altro ramo dell'iperbole); in basso X=, Y= (RECT), R=, θ= (POL, 361), T=, X=, Y= (PARAM); θ e T nell'unità di Angle |
| SHIFT F2 ZOOM | BOX, FACTOR, IN, OUT, AUTO (Y sulla curva tra Xmin e Xmax, 5 % di margine), ORIGINAL, SQUARE, ROUND, INTEGER, PREVIOUS, TRIG, STANDRD, INITIAL (369); + e − |
| SHIFT F3 V-WIN | la V-Window di Graph con INITIAL, TRIG, STANDRD |
| SHIFT F4 SKETCH | Cls, Tangent e Norm (alla conica nel punto di TRACE, EXE), PLOT, LINE, Circle, Vertical, Horz, PEN, Text (370); non salvati |
| SHIFT F5 G-SOLVE | §5 |
| OPTN › PAN | puntatore al centro; EXE afferra, le frecce spostano la finestra, EXE ridisegna e rilascia; EXIT (371) |
| SHIFT 5 FORMAT | colore del grafico (sette colori di Graph), anche dalla lista e dai coefficienti (372) |
| SHIFT MENU SET UP | Draw Type, Angle, Coord, Grid, Axes, Label, Graph Func, Background, Sketch Line, Plot/LineCol: le voci di Graph (374) |
| frecce | scorrimento di 1/8 della finestra |
| EXIT / AC | chiude TRACE, puntatori, risultati; poi ai coefficienti |

«Range ERROR» se la V-Window non è valida al ridisegno.

## 5. G-SOLVE (SHIFT F5)

Il menu dipende dal **tipo della curva**, anche per i modelli POL e PARAM
(il nucleo li porta alla forma canonica):

| Curva | Voci |
|---|---|
| parabola | FOCUS, VERTEX, LENGTH (latus rectum), e, DIRECTX, SYMMETRY, X-ICEPT, Y-ICEPT |
| circonferenza | CENTER, RADIUS, X-ICEPT, Y-ICEPT |
| ellisse | FOCUS (2), VERTEX (4), CENTER, e, X-ICEPT, Y-ICEPT |
| iperbole | FOCUS (2), VERTEX (2), CENTER, e, ASYMPT (2), X-ICEPT, Y-ICEPT |

- Con più risultati **→** il seguente, **←** il precedente (fuochi e vertici
  nel verso delle x crescenti, delle y se l'asse è verticale; vertici
  dell'ellisse: asse maggiore poi minore; asintoti per pendenza decrescente;
  intercette in ordine).
- Croce magenta sul punto con le linee verso gli assi, «[EXE]: coordinate»
  in alto, il nome della voce in basso a destra, «X=… Y=…» (o L=, e=, R=, la
  retta) in fondo (364–368, 373, 375); **EXE** lascia le coordinate scritte
  sul grafico.
- Valori analitici; intercette tutte quelle reali (anche fuori dalla
  finestra); nessuna: «Not Found». Esempi del manuale: X=(Y−2)²+3 fuoco
  (3,25; 2) e L=1 (5-60); (X+2)²+(Y+1)²=2² centro (−2, −1) (5-61).

## 6. File, record, strisce, MEMORY

- **OPTN › FILE** nella lista: OPEN, SAVE·AS dei `.pcconic` in
  `PICOCALC/CONIC` sulla microSD. Versione **2** (tipo, riga di ogni lista,
  nove valori, Step, colore); i file della v1.17.0–v1.26.0 (versione 1) si
  aprono (il modello «(Y−K)²/B²−(X−H)²/A²=1» della Base diventa R9 con A e B
  scambiati: stessa curva). Link li porta come file tipizzati.
- **OPTN › → CAS** (v1.34.0), nella lista e sul grafico: l'equazione cartesiana della
  conica con i valori di adesso, a coefficienti interi se si può
  ([CAS.md](CAS.md#collegamenti)).
- Record: sezione **`0x0108` v2** ([STORAGE.md](STORAGE.md)); la v1 si legge.
  Tornando alla v1.26.0 la sezione v2 resta conservata e isolata (Conic riparte
  dai valori iniziali), ritornando alla v1.27.0 si rilegge intatta.
- eActivity: striscia **Conics Graph** (il grafico; senza dati del grafico
  apre l'Editor) e **Conics Editor** (la lista).
- MEMORY: voce **CONICS** (le impostazioni), cancellabile.

## 7. Differenze inevitabili

D1 schermo 320 × 320; D2 tasti della PicoCalc; D3 CONICS nel record e nel
`.pcconic`, non in `CONICS.g3m`; D4 icone nostre; D5 parametro di POL e
PARAM scelto dal nucleo (curva intera); D6 modello R9 della Base con A e B
scambiati alla lettura; D7 SKETCH senza Inverse; D8 messaggi in italiano dopo
il nome Casio; D9 OPTN del grafico con la sola voce PAN. Dettagli in §7
dell'analisi.
