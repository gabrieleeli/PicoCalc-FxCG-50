# Geometry — guida completa (v1.25.0)

Solo **Pimoroni Pico Plus 2 W**. MENU › **H**. Dalla v1.19.0 Geometry è alla
**parità completa** con il capitolo 14 del manuale della fx-CG50 (stato
**Available**); la tabella voce per voce è in
[reports/ANALISI_FONTI_v1.19.0.md](reports/ANALISI_FONTI_v1.19.0.md) e lo
stato finale in [reports/SVILUPPO_v1.19.0.md](reports/SVILUPPO_v1.19.0.md).
Grafica e testi sono del progetto; il manuale è servito solo come descrizione
del comportamento.

Dalla **v1.25.0** Geometry fa anche la **geometria analitica del piano** di una
scuola superiore: punti notevoli del triangolo, rette e circonferenze da un
dato numerico o da un'equazione scritta, tangenti, due circonferenze, fasci,
**coniche** e **luoghi**, con le misure nella casella e la schermata
**Formule** (formula, dati sostituiti, risultato esatto quando si può). Ogni
oggetto nuovo resta **legato** ai genitori come le costruzioni della v1.19.0
(§3–§6); analisi in
[reports/ANALISI_FONTI_v1.25.0.md](reports/ANALISI_FONTI_v1.25.0.md) (voci
GA-01…GA-84), stato finale in
[reports/SVILUPPO_v1.25.0.md](reports/SVILUPPO_v1.25.0.md).

![Menu File](screenshots/175_geometry_file.png)

## 1. Lo schermo e i tasti

- In alto le **coordinate del puntatore** e una riga che dice cosa fare
  («Line Segment: secondo punto», «Select Axis») o cosa è selezionato («1
  vertice selezionato», «3 lati selezionati»); senza strumento attivo, il nome
  dell'oggetto sotto il puntatore («Segmento AB»).
- In basso la barra dei sei menu: **F1 File**, **F2 Edit**, **F3 Draw**,
  **F4 Constr**, **F5 Transf**, **F6 Anim**. Ogni tasto apre un menu a tendina;
  ◀ ▶ cambiano **scheda** (File/View, Edit/Option/Properties,
  Draw/Draw Spec/Analytic/Conic, Construct/Triangle/Analytic/Conic), le cifre
  1–9 scelgono la voce, EXIT chiude. Quando le schede non stanno nel titolo
  del menu si vedono quelle vicine alla scheda aperta, con «…» dal lato delle
  altre.
- Sulla PicoCalc: F6 = SHIFT+F1, SHIFT = F7, OPTN = F8, SET UP = F10, MENU = Tab,
  EXIT = Esc, AC = Break, DEL = Backspace.

| Tasto | Effetto |
|---|---|
| Frecce | muovono il puntatore a passi «rotondi» (0,25 alla scala iniziale); con SHIFT ×4; la vista segue il puntatore |
| 1–9 | il puntatore salta al centro di uno dei nove settori dello schermo (7 8 9 in alto) |
| EXE | con uno strumento: mette il punto; senza: seleziona o deseleziona l'oggetto sotto il puntatore |
| AC | Deselect All; annulla lo strumento; ferma un'animazione |
| DEL | cancella la selezione (e ciò che ne dipende) |
| x | Select Figure |
| * | Undo/Redo |
| v | sposta la selezione con le frecce (EXE posa, AC annulla); senza selezione: Pan |
| + / − | Zoom In / Zoom Out (×2) |
| . | Scroll |
| OPTN (anche EXIT a riposo) | casella di misura |
| SHIFT F3 | V-Window (Xmin, Xmax, Ymid, F1 INITIAL) |
| SHIFT MENU | SET UP (le stesse voci di File › Option) |
| SHIFT 5 | FORMAT della selezione (colori, linee, aree) |
| MENU | menu principale |

Nei moduli (Option, SET UP, V-Window, FORMAT, Edit Animation) **EXIT
conferma** e **AC annulla**; File › Key Help mostra queste tabelle in tre
schermate. Aperta da una **striscia di eActivity**, Geometry torna al documento
con MENU, SHIFT ' o EXIT a riposo senza selezione (la casella si apre con OPTN).

## 2. File e View

| Voce | Uso |
|---|---|
| File › New | nuova costruzione (conferma se ce n'è una); le opzioni restano |
| File › Open | elenco dei `.pcgeo` in `PICOCALC/GEOM` (microSD; fino alla v1.22.1 anche la flash interna, come scelto in SYSTEM); F1 nell'elenco = DELETE con conferma. Si aprono anche i file della v1.17.0 (formato 1), convertiti in punti e figure legate |
| File › Save as | nome fino a 8 caratteri, sovrascrittura con conferma |
| File › Key Help | tre schermate di aiuto sui tasti |
| File › Option | Number Format (Fix0–9, Sci1–10, Norm; iniziale Fix2), Angle (Deg, Rad), Length Unit (Off, mm, cm, m, km, inch, feet, yard, mile), Grid (Off, On a punti, Line), Grid Space (0,01–1000), Axes (Off, On, Scale) |
| View › Zoom Box | due angoli: il riquadro riempie lo schermo |
| View › Pan / Scroll | le frecce spostano la vista; EXIT finisce |
| View › Zoom In / Zoom Out | ×2 / ×½ |
| View › Zoom to Fit | inquadra tutti gli oggetti visibili (non le funzioni) |
| View › Axes / Grid | cambiano gli assi (On, Scale, Off) e la griglia (On, Line, Off) |

![Griglia e assi con la scala](screenshots/192_geometry_grid_axes.png)

## 3. Draw e Draw Spec

Ogni punto messo sopra una linea o una curva **resta legato** a quell'oggetto
(si sposta solo lungo di esso); un punto già esistente sotto il puntatore viene
riusato. I punti prendono le etichette A, B, C… (dopo Z: A1, B1…). Gli
strumenti restano attivi finché non si preme EXIT.

| Voce | Come |
|---|---|
| Point | EXE per ogni punto |
| Line Segment, Infinite Line, Ray, Vector | due punti |
| Circle | centro, poi un punto della circonferenza |
| Arc | centro, inizio, poi la direzione della fine (antiorario) |
| SemiCirc (Diam) | gli estremi del diametro (antiorario dal primo) |
| 3-Point Arc | inizio, un punto intermedio, fine |
| Triangle, Isosc Triangle, Rectangle, Square | due angoli di un riquadro; l'isoscele, il rettangolo e il quadrato **restano** tali quando si spostano i vertici (il quadrato prende il lato minore del riquadro) |
| Polygon | EXE per vertice; EXE sul primo vertice chiude; EXIT lascia la spezzata aperta |
| Regular n-gon | numero di lati (3–12), poi il riquadro; resta regolare |
| Function f(x) | Y= con il motore di calcolo unico, sempre in radianti |

Un riquadro di un solo punto disegna la figura più grande che sta nello
schermo. Al più 50 vertici per poligono.

![Figure di Draw Spec](screenshots/202_geometry_draw_spec_shapes.png)
![Archi](screenshots/201_geometry_arcs.png)

### Draw › Analytic (v1.25.0)

Oggetti da un dato numerico o da un'equazione scritta. Le equazioni passano
dal **motore di calcolo unico** (prodotto implicito `2x+3y`, `x^2` o `x²`,
frazioni, π, variabili A–Z): un errore di sintassi è il «Syntax ERROR» del
motore; un'equazione che non rappresenta l'oggetto dà «Math ERROR» (per
esempio «non è una retta», «equazione non riconosciuta») e **nulla si crea**.

| Voce | Richiesta | Risultato |
|---|---|---|
| Point (x,y) | `x,y` | punto libero |
| Line Equation | «Retta:» `y=mx+q`, `ax+by+c=0`, `x=k` | retta libera: si sposta con `v`; le misure scritte nella casella (pendenza, distanza…) ne cambiano i coefficienti |
| Line Point-Slope | il punto selezionato (o scelto con EXE), poi «m (V = verticale):» | retta per il punto con pendenza m, legata al punto |
| Circle Equation | «Circonferenza:» `(x-a)^2+(y-b)^2=r^2` o `x^2+y^2+ax+by+c=0` | circonferenza libera (Centro e Raggio si scrivono nella casella); r² ≤ 0: «Math ERROR» |
| Circle 3 Points | tre punti selezionati, oppure `x1,y1,x2,y2,x3,y3` (crea i tre punti) | circonferenza per i tre punti, legata; punti allineati: «Math ERROR» |

![Draw › Analytic](screenshots/318_geometry_draw_analytic.png)

### Draw › Conic (v1.25.0)

| Voce | Selezione (o punti con EXE) | Risultato |
|---|---|---|
| Parab Foc+Dir | il fuoco (punto) e la direttrice (linea), selezionati prima | parabola legata ai due |
| Parab Vert+Foc | vertice, poi fuoco | parabola (p = 2·\|VF\|) |
| Ellipse 2 Foci | due fuochi e un punto della curva | ellisse (a = semisomma delle distanze) |
| Hyperbola 2 Foci | due fuochi e un punto della curva | iperbole (a = semidifferenza) |
| Conic 5 Points | cinque punti | conica per i cinque punti (anche ruotata) |
| Conic Equation | «Conica:» canonica o generale, anche ruotata: `x^2/25+y^2/9=1`, `5x^2-6xy+5y^2=8`, `xy=1`, `y=x^2-4x+3` | conica libera: Centro, Semiasse a e b, Parametro p, Eccentricità e Area scritti nella casella ne cambiano i coefficienti A…F |

Senza la selezione giusta la voce apre lo strumento e la riga in alto dice
quale punto mettere («Ellipse: primo fuoco»…); i punti già esistenti sotto il
puntatore si riusano. Le coniche degeneri (`x^2-y^2=0`, due rette; un punto;
nessun punto reale) danno «Math ERROR» e non si creano. Una conica si
seleziona con EXE sulla curva, prende FORMAT, Hide, l'etichetta, Delete a
cascata e Undo come le altre curve. Un **punto messo sulla conica** resta
legato (si sposta lungo la curva, si anima, lascia la traccia).

![Draw › Conic](screenshots/319_geometry_draw_conic.png)
![Parabola da fuoco e direttrice](screenshots/335_geometry_parabola_focus_directrix.png)

## 4. Construct: le costruzioni restano legate

Si seleziona prima (EXE sugli oggetti), poi si sceglie la voce. Ogni oggetto
costruito è **legato ai genitori** (grafo delle dipendenze): spostando un punto
si aggiorna tutto ciò che ne dipende, e solo quello (ricalcolo incrementale).

| Voce | Selezione | Risultato |
|---|---|---|
| Perp Bisector | un segmento (o un lato) o due punti | asse |
| Perpendicular | una linea e un punto | perpendicolare per il punto |
| Midpoint | un segmento o due punti | punto medio |
| Intersection | due tra segmenti, rette, semirette, vettori, circonferenze, archi; dalla v1.25.0 anche una conica con una linea o una circonferenza | tutti i punti d'intersezione (con una conica: 2 con una linea, al più 4 con una circonferenza; due coniche: «Argument ERROR») |
| Angle Bisector | due linee che si incontrano | le due bisettrici |
| Parallel | una linea e un punto | parallela, con i segni ">" sulle due linee |
| Tangent | «Select Curve»: EXE vicino al punto della circonferenza, dell'arco, del grafico o della conica | punto legato e tangente |
| Attached Angle | due lati | la misura dell'angolo, posata dove si sceglie con «Select Display Position» |

Quando una costruzione non si può fare (rette diventate parallele, cerchi
concentrici, punti coincidenti) l'oggetto diventa **indefinito**: non si
disegna e le misure dicono «Undefined»; torna appena la figura lo permette.
Tolleranze dichiarate in ANALISI_FONTI §4.4.

![Costruzioni](screenshots/185_geometry_construct_result.png)

### Construct › Triangle (v1.25.0)

Selezione: **tre punti** (nell'ordine di selezione) oppure **un triangolo**
(poligono di tre vertici). Per Altitude e Median: il vertice e il lato
opposto, oppure tre punti con il vertice per primo, oppure il triangolo e un
suo vertice. Un triangolo degenere (vertici allineati) rende tutto indefinito.

| Voce | Risultato (legato ai vertici) |
|---|---|
| Centroid | baricentro G (media dei vertici) |
| Circumcenter / Circumcircle | circocentro O / circonferenza circoscritta |
| Incenter / Incircle | incentro I / circonferenza inscritta |
| Orthocenter | ortocentro H |
| Altitude | piede dell'altezza e segmento vertice–piede |
| Median | punto medio del lato opposto e segmento |
| Euler Line | retta per G e O (indefinita nel triangolo equilatero) |

![Construct › Triangle](screenshots/320_geometry_construct_triangle.png)

### Construct › Analytic (v1.25.0)

| Voce | Selezione | Risultato |
|---|---|---|
| Nine-Point Circ | tre punti o un triangolo | circonferenza dei nove punti (centro (O+H)/2, raggio R/2) |
| Perp Foot | una linea e un punto | piede della perpendicolare (proiezione ortogonale) |
| Ratio Point | un segmento o due punti, poi «k (AP/PB):» | P = (A + kB)/(1 + k): k > 0 interno, k < 0 esterno, k = −1 «Math ERROR» |
| Tangents | una circonferenza (o una conica) e un punto | le due tangenti per il punto e i punti di tangenza; punto sulla curva: una; interno: nessuna («Math ERROR» alla creazione, poi indefinite) |
| Radical Axis | due circonferenze | asse radicale (indefinito se concentriche) |
| Common Tangent | due circonferenze | le tangenti comuni esterne e interne che esistono |
| Line Pencil | il centro (un punto), poi «k:» | fascio proprio y − y₀ = k(x − x₀) |
| Parallel Pencil | la retta base, poi «k:» | fascio improprio y = mx + k (x = k se la base è verticale) |
| Circle Pencil | due circonferenze, poi «k:» | fascio f₁ + k·f₂ = 0 (k = −1 è l'asse radicale: indefinito) |

Il **k** di un fascio si cambia scrivendo «Parametro k» nella casella, si
blocca con F2 LOCK e si **anima** come un punto su un percorso (§9).

![Construct › Analytic](screenshots/321_geometry_construct_analytic.png)

### Construct › Conic e Locus (v1.25.0)

| Voce | Selezione | Risultato (legato alla conica) |
|---|---|---|
| Foci | una conica | i fuochi (uno per la parabola; per la circonferenza il centro) |
| Vertices | una conica | i vertici (quattro dell'ellisse, due dell'iperbole, uno della parabola) |
| Center | ellisse o iperbole | il centro (la parabola non ce l'ha: «Math ERROR») |
| Axes | una conica | gli assi di simmetria (uno per la parabola) |
| Directrices | una conica | le direttrici (non per la circonferenza) |
| Asymptotes | un'iperbole | i due asintoti |
| Locus | il **punto motore** (un punto legato a un percorso: segmento, retta, circonferenza, arco, funzione o conica) e il **punto del luogo** (che ne dipende) | il **luogo**: la curva descritta dal secondo punto mentre il motore percorre il suo percorso (241 campioni) |

Gli elementi seguono la conica (se diventa un'altra conica, per esempio
un'ellisse che diventa circonferenza, quelli che non esistono più diventano
indefiniti e tornano quando la figura lo permette). Il **luogo** si aggiorna
quando si sposta qualunque oggetto da cui dipende; nella casella mostra
l'equazione della curva **riconosciuta** (retta, circonferenza o conica, con
la tolleranza dichiarata 1·10⁻⁶ sul residuo relativo alla dimensione della
curva) oppure «Equazione non riconosciuta».

![Construct › Conic](screenshots/322_geometry_construct_conic.png)
![Elementi della conica](screenshots/329_geometry_conic_elements.png)
![Tangenti da un punto esterno](screenshots/334_geometry_conic_tangents.png)

Le coniche si **trasformano** con Transform (riflessione, traslazione,
rotazione, dilatazione, simmetria): l'immagine è una conica legata.

## 5. Transform: le immagini restano legate

Si selezionano le figure (con **x** si prende tutta la figura), poi:

| Voce | Poi |
|---|---|
| Reflection | «Select Axis»: EXE su un segmento, una retta, una semiretta o un lato |
| Translation | X e Y |
| Trans(Sel Vec) | «Select Vector»: EXE sul vettore |
| Rotation | «Sel Rotation Center» (EXE su un punto o su uno spazio vuoto: il centro viene creato), poi l'angolo antiorario nell'unità delle Option |
| Dilation | centro, poi il fattore (0,1 ≤ \|k\| ≤ 10) |
| Symmetry | «Select Center Point»: simmetria centrale (rotazione di 180°) |

Le immagini hanno i vertici con l'apice (A′, B′…) e restano **legate**: se si
sposta un vertice dell'originale, l'asse, il centro o il vettore, l'immagine si
aggiorna. Le funzioni f(x) non si trasformano. Con la casella di misura, un
punto e la sua immagine mostrano l'angolo di rotazione o il fattore di
dilatazione, che si possono anche riscrivere.

## 6. La casella di misura

**OPTN** (o EXIT quando non c'è altro da chiudere) apre la casella in basso;
**EXIT** rimanda i tasti al disegno lasciandola visibile (si può cambiare la
selezione e la casella segue); **OPTN** di nuovo la chiude. ◀ ▶ o **F1 TYPE**
scelgono il tipo di misura secondo la selezione:

| Selezione | Misure |
|---|---|
| un punto | Coordinate (bloccabili: il punto resta fisso) |
| due punti | Lunghezza; Angolo di rotazione / Fattore se uno è l'immagine dell'altro |
| tre punti | Angolo al secondo punto |
| un segmento | Lunghezza, Pendenza, Direzione, Equazione |
| un vettore | Lunghezza, Componenti, Pendenza, Direzione, Equazione |
| una retta o una semiretta | Pendenza, Direzione, Equazione |
| una circonferenza | Raggio, Circonferenza, Area, Equazione |
| un arco | Raggio, Circonferenza (lunghezza dell'arco), Equazione |
| un poligono, o lati che chiudono una figura | Area, Perimetro |
| due linee | Angolo, Supplementare (e Congruenza se sono due segmenti) |
| un punto e una curva | Incidenza (Sì/No) |
| una retta e una circonferenza, o due circonferenze | Tangenza (Sì/No) |
| un testo o una misura incollata | Etichetta; un'espressione: Espressione |

- **Scrivere un valore** (cifre, poi EXE; per due valori «x,y») cambia la
  figura con lo spostamento più piccolo possibile e **blocca** la misura: da
  lì in poi resta vera anche quando si spostano i punti (gli altri si
  adattano). **F2 LOCK** blocca il valore attuale (per Sì/No: lo rende vero) o
  sblocca. Blocchi incompatibili danno «Math ERROR: vincoli incompatibili» e
  non cambiano nulla. Il calcolo è un lavoro a passi: AC lo interrompe.
- **F3 PASTE** incolla la misura sullo schermo come testo che si aggiorna
  (nome di 14 caratteri al più, modificabile con F5 LABEL o Option › Label;
  il formato dei numeri con Option › Number Format).
- **F4 TABLE** aggiunge la misura alla tabella delle animazioni.
- **F6 FORMULA** (v1.25.0; la casella si chiude con OPTN) apre la schermata
  **Formule** della misura scelta: la formula generale, i dati sostituiti e il
  risultato, **esatto** (frazioni, radicali, π) quando i dati sono razionali
  con denominatore fino a 10 000, altrimenti decimale nel Number Format delle
  Option. EXIT torna alla casella.
- Un valore che porta la figura fuori dallo schermo fa inquadrare la vista.
- **La prima lunghezza scritta** in una costruzione (segmento, vettore, lato, circonferenza, arco)
  **ridimensiona tutto**, vista compresa: la forma resta quella disegnata (v1.36.0, guida 14-46). Non vale
  se c'è già un oggetto dato da un'equazione o una funzione.
- **`**`** davanti a un'area: i lati della figura si tagliano e il numero non è l'area che si vede.

![Lunghezza scritta e bloccata](screenshots/186_geometry_measure_lock.png)

### Misure della geometria analitica (v1.25.0)

Le voci nuove vengono **dopo** quelle di prima (anche dopo «Etichetta»).
«Testo» = misura di sola lettura che si incolla come testo che si aggiorna ma
non entra in `@n` né in TABLE; «scrivibile» = si scrive e si blocca.

| Selezione | Misure nuove |
|---|---|
| un punto e una linea | **Distanza** \|ax₀+by₀+c\|/√(a²+b²) (scrivibile, ≥ 0) |
| due linee | **Distanza** (solo se parallele), **Posizione** (parallele, coincidenti, perpendicolari, incidenti: testo), **Intersezioni** (delle rette che le contengono: testo) |
| due punti o un segmento | **Punto medio**, Pendenza, Equazione, **Eq. implicita** ax+by+c=0 (interi quando i dati sono razionali), **Asse** (equazione) |
| tre punti o un triangolo | **Area** (determinante, scrivibile), **Perimetro**, **Baricentro**, **Circocentro**, **Incentro**, **Ortocentro**, **R circoscr.** e **r inscritta** (scrivibili, > 0), **Tipo** (scaleno/isoscele/equilatero, acutangolo/rettangolo/ottusangolo), **Allineati** (Sì/No) |
| quattro punti | **Conciclici** (Sì/No) |
| una circonferenza | **Centro** (scrivibile «x,y»), **Eq. generale** x²+y²+ax+by+c=0 |
| un punto e una circonferenza | **Posizione** (interno, sulla circonferenza, esterno), **Potenza** d²−r² (scrivibile) |
| una retta e una circonferenza | **Posizione** (secante, tangente, esterna), **Intersezioni** |
| due circonferenze | **Posizione** (esterne, tangenti esterne, secanti, tangenti interne, interne, concentriche, coincidenti), **Dist. centri** (scrivibile), **Intersezioni** |
| un oggetto di un fascio | **Parametro k** (scrivibile), Equazione del membro, **Centro fascio** («Improprio (m=…)» per le parallele) |
| un fascio e un punto | **k per il punto** (il k del membro che passa per il punto, con l'equazione) |
| una conica | **Equazione** canonica (con assi paralleli agli assi cartesiani `(x-1)²/9+(y-2)²/4=1`, parabola `y=ax²+bx+c`, iperbole equilatera `(x-x₀)(y-y₀)=k`, ruotata `X²/a²+Y²/b²=1, φ=30°`), **Eq. generale** (interi primi tra loro se i coefficienti sono razionali), **Tipo conica** (dal discriminante B²−4AC), **Centro**, **Vertici**, **Fuochi**, **Direttrici**, **Assi**, **Semiasse a** e **Semiasse b**, **Eccentricità**, **Asintoti** (iperbole), **Parametro p** (semilato retto; per la parabola la distanza fuoco–direttrice), **Area** (ellisse, πab): voci secondo il tipo attuale |
| un punto e una conica | Incidenza, **Posizione** (interno = dalla parte del fuoco, sulla conica, esterno) |
| una retta e una conica | **Posizione** (secante, tangente, esterna), **Intersezioni** |
| una circonferenza e una conica | **Intersezioni** (al più 4) |
| un luogo | **Equazione**, **Eq. generale** e **Tipo conica** della curva riconosciuta, altrimenti «Equazione non riconosciuta» |

Scrivibili sulle coniche: Semiasse a, Semiasse b, Parametro p (> 0),
Eccentricità (≥ 0), Centro e Area; la conica cambia con lo spostamento più
piccolo dei suoi genitori (o dei suoi coefficienti, se scritta con
un'equazione: allora scrivendo b può cambiare anche a; per tenerlo fermo
bloccarlo prima con F2 LOCK su «Semiasse a»). Le misure di sola lettura con F2 LOCK danno «Argument ERROR:
misura non bloccabile».

![Casella sul punto e la retta](screenshots/325_geometry_box_point_line.png)
![Formula della distanza punto-retta](screenshots/326_geometry_formula_point_line.png)
![Tipo della conica](screenshots/331_geometry_box_conic_type.png)
![Formula del tipo](screenshots/332_geometry_formula_conic_type.png)

**Indice delle formule.** File › Key Help, poi **F6 FORMUL**: sette pagine di
sola lettura (◀ ▶): Punti e rette, Triangoli, Circonferenze, Fasci,
Parabola, Ellisse e iperbole, Coniche e luoghi; F1 KEYS torna alle tre pagine
dei tasti.

![Indice delle formule](screenshots/327_geometry_formula_index.png)
![Indice: coniche e luoghi](screenshots/328_geometry_formula_index_conics.png)

## 7. Option, Properties e FORMAT

| Voce | Uso |
|---|---|
| Option › Text | testo di 31 caratteri, posato con EXE |
| Option › Label | etichetta dell'oggetto selezionato (14 caratteri) |
| Option › Expression | formula con le misure incollate: `@1`, `@2`… e `@1X`, `@1Y` per coordinate e componenti; si aggiorna con la figura |
| Option › Number Format | formato delle misure incollate scelte (senza selezione: quello iniziale) |
| Option › Clr Constraint | toglie i blocchi e i vincoli delle figure di Draw Spec (che diventano poligoni liberi); le costruzioni e le trasformazioni restano legate |
| Option › Show All / Hide | mostra tutto / nasconde la selezione |
| Option › Area Calc | ◀ ▶ scelgono la figura, si scrive un calcolo con le aree e il risultato porta i nomi delle figure; con le figure già scelte, la loro somma |
| Properties › to the front / to the back / All TEXT | ordine di disegno |
| Properties › Fade I/O | luminosità dello sfondo (0–100 %) |
| Properties › Store Picture | l'area del disegno in Pict 1–20 (gli stessi file di Graph, `PICOCALC/PICT`) |
| Properties › Recall Picture / Clear Picture | sfondo da una Pict / nessuno sfondo |
| Properties › Format (anche SHIFT 5) | Line Style (Normal, Thick, Thin, Broken, Dot), Line Color, Area Color (o Clear), Paint Style (Normal, Lighter), Char Color, con le sole voci che valgono per la selezione |

![FORMAT](screenshots/188_geometry_format.png)

## 8. Edit

**Undo/Redo** (anche `*`) annulla l'ultima operazione; scelto di nuovo la
rifà (un livello, come la fx-CG50). Clear All, la vista e il SET UP non si
annullano. **Select All**, **Deselect All** (anche AC), **Select Figure**
(anche `x`), **Delete** (anche DEL: cancella anche ciò che dipende dagli oggetti
scelti), **Clear All** (conferma). **→ CAS** (v1.34.0): con un solo oggetto scelto apre
nel CAS la sua equazione: retta (anche di un segmento), circonferenza (anche di un arco),
conica, luogo riconosciuto o f(x). f(x) usa i radianti: con un altro angolo nel SET UP, se
il valore cambia, un messaggio lo dice ([CAS.md](CAS.md#collegamenti)).

## 9. Animate

1. Selezionare **un punto** (libero o già legato al percorso) e **il
   percorso** (segmento, retta, semiretta, vettore, lato, circonferenza, arco,
   funzione o, dalla v1.25.0, conica), poi Animate › **Add Animation**
   (Replace Animation toglie quelle di prima). Si possono animare fino a 16
   punti insieme. Sulla conica t va da 0 a 1 per un giro dell'ellisse e
   dell'iperbole (i due rami), sulla parabola è il parametro della curva.
   v1.25.0: con il **solo oggetto di un fascio** selezionato, Add Animation
   anima il suo **k** (t0 = −3, t1 = 3, da cambiare in Edit Animation), e la
   tabella può avere la colonna «Parametro k».
2. **Trace**: i punti selezionati lasciano la traccia.
3. **Edit Animation**: per ogni punto Steps (2–100, iniziale 20), t0 e t1
   (−10…10: 0 è l'inizio del percorso, 1 la fine; sulla circonferenza 1 è un
   giro; sulla funzione t è la x), Times (per Go (repeat): 0 = senza fine);
   F5 DELETE, F6 DEL-ALL.
4. **Go (once)** / **Go (repeat)**: AC o EXIT fermano; alla fine i punti
   tornano dov'erano e la traccia resta sullo schermo.
5. **Add Table** (o F4 TABLE nella casella): la misura diventa una colonna
   (al più 26; coordinate e componenti danno due colonne). **Display Table**
   mostra una riga per passo (calcolata a passi se l'animazione non è ancora
   stata eseguita); F1 STORE › LIST salva la colonna in List 1–26, STORE ›
   S-SHT (v1.29.0) tutta la tabella in un foglio `.pcsheet` nuovo con il nome
   scritto (un valore indefinito resta una cella vuota), STORE › STAT mette
   tutte le colonne in List 1… e apre Statistics; F2 DELETE / DEL-ALL.

![Traccia del punto medio](screenshots/197_geometry_animation_trace.png)
![Tabella](screenshots/198_geometry_table.png)

## 10. Esempi da scuola

**Traslare un triangolo con un vettore.** F3 › ▶ › 1 Triangle, due angoli del
riquadro, EXIT. F3 › 5 Vector, due punti, EXIT. EXE dentro il triangolo, `x`
(tutta la figura). F5 › 3 Trans(Sel Vec), EXE sul vettore: compare A′B′C′,
legato; spostando un estremo del vettore (selezione, `v`, frecce, EXE) il
triangolo immagine si sposta. Con la casella sulle due figure si verifica che
l'area è la stessa.

![Traslazione](screenshots/193_geometry_translate_vector.png)

**Ruotare un triangolo di 90° attorno all'origine.** Disegnare il triangolo,
selezionarlo con `x`, F5 › 4 Rotation, EXE sull'origine (il centro viene
creato se non c'è), scrivere `90`, EXE. Selezionando un vertice e la sua
immagine, la casella mostra «Ang. rotazione: 90°»; scrivendo `45` la rotazione
cambia.

![Rotazione](screenshots/194_geometry_rotate_90.png)

**Simmetria rispetto a una retta.** F3 › 3 Infinite Line per due punti
(per esempio y = x), poi la figura; selezionare la figura (`x`), F5 › 1
Reflection, EXE sulla retta. Spostando la retta l'immagine si ribalta di
conseguenza; riflettere due volte rimette i punti al loro posto.

![Simmetria assiale](screenshots/195_geometry_reflection.png)

**Omotetia di fattore 2.** Disegnare un quadrato (F3 › ▶ › 4), selezionarlo,
F5 › 5 Dilation, EXE sul centro, `2`, EXE. Selezionando i due quadrati e
incollando l'area con OPTN › F3 PASTE si legge 1 e 4: con fattore k le
lunghezze si moltiplicano per |k| e l'area per k².

![Omotetia](screenshots/196_geometry_dilation_2.png)

### Esempi di geometria analitica (v1.25.0)

I menu ricordano l'ultima scheda aperta: le sequenze qui sotto partono da una
costruzione nuova (File › 1 New) e dicono la scheda con ◀ ▶.

**Distanza di un punto da una retta.** F3 › ▶ ▶ (Analytic) › 1 Point (x,y),
`2,1`, EXE; F3 › 2 Line Equation, `3x-4y+5=0`, EXE. AC, poi EXE sul punto e
sulla retta, **OPTN**: «Distanza: 1.40». **F6 FORMULA** mostra
d = |ax₀+by₀+c|/√(a²+b²) = |3·2+(−4)·1+5|/√(3²+(−4)²) = **7/5** = 1.40.
Scrivendo `2` nella casella e EXE la distanza diventa 2 (con lo spostamento
più piccolo del punto e della retta) e la misura resta bloccata.

![Distanza punto-retta](screenshots/325_geometry_box_point_line.png)
![Formula](screenshots/326_geometry_formula_point_line.png)

**Baricentro, circocentro e retta di Eulero.** Tre punti con F3 › Analytic ›
1: `-3,-1`, `3,-1`, `1,3`. Selezionare i tre punti (EXE su ognuno), F4 › ▶
(Triangle) › 1 Centroid; di nuovo i tre punti e 3 Circumcircle, 6
Orthocenter, 9 Euler Line. Con i tre vertici selezionati la casella dice
«Baricentro: (0.33, 0.33)» e F6 FORMULA G = ((x₁+x₂+x₃)/3, (y₁+y₂+y₃)/3) =
(1/3, 1/3). Spostando un vertice (selezione, `v`, frecce) baricentro,
circonferenza, ortocentro e retta di Eulero lo seguono; G, O e H restano
allineati.

![Punti notevoli](screenshots/323_geometry_triangle_centroid_box.png)
![Formula del baricentro](screenshots/324_geometry_formula_centroid.png)

**Circonferenza per tre punti.** F3 › Analytic › 5 Circle 3 Points, poi
`-3,-1,3,-1,1,3`, EXE: nascono i tre punti e la circonferenza legata; la
casella sulla circonferenza dice Centro (0, 0), Raggio 3.16 (√10 nella
schermata Formule), Equazione x²+y²=10, Eq. generale. Con tre punti già selezionati la voce usa quelli; con tre
punti allineati «Math ERROR: punti allineati».

**Tangenti da un punto esterno.** F3 › ▶ ▶ ▶ (Conic) › 6 Conic Equation,
`9x^2+25y^2=225` (o una circonferenza con Circle Equation); F3 › Analytic ›
1, `5,4`. Selezionare la curva e il punto, F4 › Analytic › 4 Tangents: le due
tangenti (qui x = 5 e una retta per il punto D sull'ellisse) e i punti di
tangenza, legati. Spostando il punto dentro la curva le tangenti diventano
indefinite e tornano quando il punto esce.

![Tangenti all'ellisse](screenshots/334_geometry_conic_tangents.png)

**Parabola da fuoco e direttrice.** F3 › Analytic › 1, `0,1` (il fuoco); F3 ›
Analytic › 2, `y=-1` (la direttrice). Selezionare il punto e la retta, F3 ›
Conic › 1 Parab Foc+Dir: la parabola x² = 4y. La casella sulla parabola dice
«Equazione: y=0.25x²», e poi Tipo conica, Vertici (0, 0), Fuochi, Direttrici,
Assi, Eccentricità 1, Parametro p = 2. Spostando il fuoco o la direttrice la
parabola cambia; con il fuoco sulla direttrice è indefinita.

![Parabola](screenshots/335_geometry_parabola_focus_directrix.png)
![Casella della parabola](screenshots/336_geometry_box_parabola.png)

**Luogo del punto medio.** Il punto O `-3,-2` (Analytic › 1) e la
circonferenza `(x-3)^2+(y-2)^2=4` (Analytic › 4). F3 › ◀ (Draw) › 1 Point,
EXE sulla circonferenza: il punto P resta legato a essa; EXIT. Selezionare O
e P, F4 › ◀ (Construct) › 3 Midpoint: il punto medio M. Selezionare P (il
motore) e M, F4 › Conic › 7 Locus: compare la circonferenza descritta da M.
La casella sul luogo dice «Equazione: x²+y²=1» (centro nel punto medio di O e
del centro, raggio la metà); F6 FORMULA dice come è stata riconosciuta
(241 campioni, regressione, residuo massimo e tolleranza). Spostando O il
luogo si aggiorna.

![Luogo del punto medio](screenshots/337_geometry_locus_midpoint.png)
![Casella del luogo](screenshots/338_geometry_box_locus.png)
![Formula del luogo](screenshots/339_geometry_formula_locus.png)

## 11. File, memoria e limiti

| Voce | Valore |
|---|---|
| File | `.pcgeo` versione 2 (oggetti con definizioni e genitori, blocchi, animazioni, tabella, opzioni, vista, sfondo); dalla v1.25.0 **versione 3** solo se la costruzione usa la geometria analitica, le coniche o i luoghi (altrimenti resta la 2, leggibile dalla v1.19.0–v1.24.0); legge il formato 1 della v1.17.0 ([FILE_FORMATS.md](FILE_FORMATS.md)) |
| Record del workspace | sezione `0x0110` versione 2 o 3 con la stessa regola (la versione 1 si migra; danneggiata = isolata; una v3 è isolata tornando a un firmware più vecchio: salvare prima la costruzione in un file) |
| Oggetti | 1 000 con la PSRAM, 250 senza («Memory ERROR» oltre, nulla si perde); una conica, un luogo, un fascio contano uno (i 241 campioni del luogo non si salvano: si ricalcolano) |
| Altri limiti | 50 vertici, 16 animazioni, 64 blocchi, 26 colonne, 100 righe, testi di 31 caratteri, etichette di 14; equazioni di 128 caratteri; misure con al più 4 operandi |
| Tolleranze dichiarate (v1.25.0) | allineamento, posizioni, tangenza, «sulla curva»: 1·10⁻⁹ relativo alla scala; casi degeneri: 1·10⁻¹²; parabola se \|B²−4AC\| ≤ 1·10⁻⁹·(A²+B²+C²); luogo riconosciuto se il residuo massimo ≤ 1·10⁻⁶ della dimensione della curva (ANALISI_FONTI_v1.25.0 §6 e §8.3); nei testi delle coniche un asse entro 1·10⁻⁶ rad da un asse cartesiano è parallelo e i termini sotto 1·10⁻⁷ (relativi) valgono zero |
| Differenze dalla fx-CG50 | ANALISI_FONTI §6 (D1–D9): grafica propria, tasti della PicoCalc, casella anche con OPTN, Option in Edit, Clr Constraint non tocca le costruzioni, nessun riscalamento nascosto, sfondi `.pcpict`, STORE › STAT in più di S-SHT (S-SHT c'è dalla v1.29.0: la D8 è risolta), voci in più (3-Point Arc, tratti Broken e Dot, Axes e Grid in View, Clear Picture) |
| Estensioni della v1.25.0 | la geometria analitica (schede Analytic e Conic, misure nuove, F6 FORMULA, indice delle formule) **non c'è** nella fx-CG50: è un'aggiunta del progetto, con le decisioni D1–D15 di ANALISI_FONTI_v1.25.0 §11 e quelle di SVILUPPO_v1.25.0 |
