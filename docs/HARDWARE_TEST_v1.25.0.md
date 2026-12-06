# Collaudo su PicoCalc fisica — v1.25.0 (geometria analitica del piano in Geometry)

Questa procedura verifica sul dispositivo la v1.25.0
([reports/SVILUPPO_v1.25.0.md](reports/SVILUPPO_v1.25.0.md)): sulla **Pimoroni
Pico Plus 2 W** Geometry fa la **geometria analitica del piano** (punti
notevoli, rette e circonferenze da un dato numerico o da un'equazione,
tangenti, due circonferenze, fasci, coniche, luoghi, misure nuove nella
casella, schermata Formule e indice delle formule:
[GEOMETRY.md](GEOMETRY.md)). Il **Raspberry Pi Pico 2 W è congelato**: la sua
immagine è quella della v1.24.0 salvo la versione e la data. **Nessuna voce è
stata provata su hardware**: fino a quando i risultati non arrivano dal
dispositivo nessuna voce è dichiarata provata. Riportare per ogni prova l'esito
(OK / KO / non eseguita), le righe di log richieste e, dove indicato, una foto o
un tempo.

Le prove **HW-01…HW-416** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.24.0](HARDWARE_TEST_v1.24.0.md))
restano valide con il firmware 1.25.0; quelle di Geometry della v1.19.0
(HW-272…HW-295) valgono ancora, con F6 della casella che ora è **FORMULA** (la
casella si chiude con OPTN). Prove aggiuntive: **HW-417…HW-440**, sulla Plus
salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.25.0` (`picocalc_fxai_pico_plus_2w-v1.25.0.uf2`,
   `picocalc_fxai_pico2w-v1.25.0.uf2`) e della **v1.24.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Una Plus con la v1.24.0 e, sulla microSD, una costruzione di Geometry
   salvata con la v1.24.0 (`PICOCALC/GEOM/*.pcgeo`, versione 2).
4. Un Raspberry Pi Pico 2 W con la v1.24.0. Un cronometro.

## 1. Aggiornamento

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-417 | Plus: aggiornamento **v1.24.0 → v1.25.0** | nessun avviso; il workspace si legge; MENU › H Geometry riapre la costruzione di prima; File › Open apre il `.pcgeo` della v1.24.0; SYSTEM › INFO «1.25.0» | foto, log |
| HW-418 | **Pico 2 W**: aggiornamento v1.24.0 → v1.25.0 | identico alla v1.24.0 (le stesse 23 modalità, Geometry non presente); INFO 1.25.0 | foto |

## 2. Draw › Analytic, Construct › Triangle e Analytic

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-419 | F3 › ◀ ▶ fino ad Analytic e a Conic; F4 › ◀ ▶ fino a Triangle, Analytic e Conic | i titoli dei menu come le schermate 318–322 (con quattro schede «…» dal lato di quelle nascoste e ◀▶ sempre visibili) | foto |
| HW-420 | Draw › Analytic: Point (x,y) `2,1`; Line Equation `3x-4y+5=0`, `y=2x-1`, `x=3`; Circle Equation `(x-1)^2+(y+2)^2=9`, `x^2+y^2-4x+2y-4=0`; errori `2x+*y` (Syntax ERROR) e `x^2+y=1` come retta («Math ERROR», nulla si crea) | oggetti dove previsto; gli errori non creano nulla e Undo non ha passi in più | foto |
| HW-421 | Line Point-Slope (punto con EXE, `m` 2 e poi `V`); Circle 3 Points con `-3,-1,3,-1,1,3` | retta per il punto con pendenza 2, poi verticale; circonferenza x²+y²=10 con i tre punti | foto |
| HW-422 | Triangolo A(−3,−1) B(3,−1) C(1,3): Construct › Triangle › Centroid, Circumcircle, Orthocenter, Euler Line; poi Incircle, Altitude, Median | schermata 323; spostando C (selezione, `v`, frecce) tutto segue in modo fluido; con C allineato ad A e B gli oggetti spariscono (indefiniti) e tornano | foto, impressione di fluidità |
| HW-423 | Construct › Analytic: Tangents da un punto esterno a una circonferenza; Radical Axis e Common Tangent di due circonferenze; Ratio Point con k = 2 e k = −1 | due tangenti con i punti di tangenza; asse radicale; tangenti comuni che esistono; k = −1 «Math ERROR» | foto |
| HW-424 | Fasci: Line Pencil (k = 1), Parallel Pencil, Circle Pencil; casella «Parametro k» scritto `3`; Anim › Add Animation con il solo membro selezionato, Go (once) | il membro cambia con k; l'animazione di k da −3 a 3 si vede, AC la ferma; tempo di un giro | foto, tempo |

## 3. Coniche e luoghi

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-425 | Draw › Conic › Conic Equation `9x^2+25y^2=225`, `x^2/16-y^2/9=1`, `5x^2-6xy+5y^2=8`, `xy=1`, `y=x^2-4x+3`; poi `x^2-y^2=0` | le cinque coniche disegnate senza buchi né segmenti spuri (anche i due rami dell'iperbole); `x^2-y^2=0` «Math ERROR», nulla si crea | foto |
| HW-426 | Parab Foc+Dir (fuoco (0,1), direttrice y = −1), Parab Vert+Foc, Ellipse 2 Foci e Hyperbola 2 Foci con i punti scelti con EXE (riga del puntatore «Ellipse: primo fuoco»…), Conic 5 Points | schermate 335 e 319; spostando un fuoco la conica cambia; con il fuoco sulla direttrice la parabola sparisce e torna | foto |
| HW-427 | Construct › Conic: Foci, Vertices, Center, Axes, Directrices dell'ellisse; Asymptotes dell'iperbole; Center della parabola | schermata 329; la parabola senza centro «Math ERROR» | foto |
| HW-428 | Tangents dal punto (5, 4) all'ellisse; Tangent col puntatore su un punto della conica; Intersection della conica con una retta e con una circonferenza | schermata 334 (x = 5 e la retta per D); 2 punti con la retta, fino a 4 con la circonferenza | foto |
| HW-429 | Punto su una conica (Draw › Point sulla curva), Add Animation con la conica come percorso, Trace, Go (once); Transform › Rotation e Reflection della conica | il punto gira sull'ellisse (un giro) lasciando la traccia; le immagini restano legate | foto, tempo del giro |
| HW-430 | Luogo del punto medio (esempio di GEOMETRY.md §10): O(−3,−2), circonferenza `(x-3)^2+(y-2)^2=4`, P sulla circonferenza, M punto medio, Construct › Conic › Locus | schermata 337; casella «Equazione: x²+y²=1» (338); spostando O il luogo segue | foto, impressione di fluidità |

## 4. Casella, Formule e indice

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-431 | Punto (2,1) e retta 3x−4y+5=0: OPTN «Distanza: 1.40», F6 FORMULA | schermate 325–326: «d = 7/5 = 1.40»; leggibilità di √, ², ·, −, ₀ sul pannello | foto ravvicinata |
| HW-432 | Ellisse `9x^2+25y^2=225`: OPTN, ◀ ▶ su tutte le voci (Equazione, Eq. generale, Tipo conica, Centro, Vertici, Fuochi, Direttrici, Assi, Semiassi, Eccentricità, Parametro p, Area); F6 su Tipo e su Eccentricità | schermate 330–333; «e = 4/5 = 0.80», «S = 15π ≈ 47.12» | foto |
| HW-433 | Scrivere `6` su Semiasse a, poi F2 LOCK; F2 LOCK su Tipo conica | la conica cambia e a resta 6 spostando altro; sul Tipo «Argument ERROR: misura non bloccabile» | foto |
| HW-434 | F3 PASTE di Fuochi e di Eccentricità; F4 TABLE di Eccentricità e di Tipo conica; un'espressione con `@1` | testi che si aggiornano; TABLE rifiuta il Tipo (solo testo); l'espressione segue la misura | foto |
| HW-435 | Punto dentro, sopra e fuori dall'ellisse: Posizione; retta secante, tangente, esterna: Posizione e Intersezioni | «Interno / Sulla conica / Esterno», «Secante / Tangente / Esterna» e i punti | foto |
| HW-436 | File › Key Help › F6 FORMUL, ◀ ▶ sulle sette pagine, F1 KEYS | schermate 327–328; le tre pagine dei tasti restano | foto |

## 5. File, compatibilità, prestazioni

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-437 | File › Save as `CONICHE` con coniche, luogo, fasci e misure bloccate; riavvio; File › Open | `PICOCALC/GEOM/CONICHE.pcgeo` (versione 3) si riapre identico (luogo ricalcolato, blocchi, tabella, animazioni) | foto, byte del file |
| HW-438 | Una costruzione **senza** oggetti nuovi salvata con la v1.25.0, aperta con la **v1.24.0** | si apre (versione 2) | foto |
| HW-439 | Ritorno alla **v1.24.0** con una costruzione v3 nel workspace, poi di nuovo v1.25.0 | la v1.24.0 si avvia con il workspace (Geometry senza quella costruzione, il resto intatto) e conserva la sezione `0x0110` v3; `CONICHE.pcgeo` vi dà «Data ERROR»; tornando alla v1.25.0 la costruzione del workspace c'è ancora | foto, log |
| HW-440 | Tempo del ridisegno: 20 coniche (le equazioni del test `frameTime` in `tests/geometry_conic_flow_test.cpp`) e 10 luoghi; tenere premuta una freccia con il puntatore; poi trascinare con `v` il centro della circonferenza da cui dipendono i luoghi | il puntatore si muove senza ritardi evidenti; cronometrare 20 passi di trascinamento; log `[mem]` senza errori; nessun `[fault]` (sul PC: 1,1 ms per fotogramma, 0,2 ms per ricalcolare i 10 luoghi) | tempi, log |
