# Analisi delle fonti — v1.25.0: geometria analitica completa del piano in Geometry

Scritto **prima** del codice della v1.25.0 (fase 1). Obiettivo della
versione, **solo sulla Pimoroni Pico Plus 2 W**: portare nell'app Geometry la
geometria analitica del piano di una scuola superiore (punti notevoli del
triangolo, rette e circonferenze da un dato numerico o da un'equazione
scritta, tangenti, due circonferenze, fasci, coniche, luoghi), con le misure
nella casella e una scheda che mostra le formule con i numeri sostituiti.

Il **Raspberry Pi Pico 2 W resta congelato**: Geometry non esiste sulla sua
immagine (`fxai_feature(MODE GEOMETRY BOARDS PICO_PLUS_2W …)`); i sorgenti
nuovi entrano solo in quella voce, quindi la sua immagine non cambia.

Dyna Graph, prevista come prossima in CONTINUE.md, slitta: la v1.25.0 è
questa (scelta del proprietario nella richiesta della sessione).

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; un test per voce; schermate nuove da
**318**; prove su hardware da **HW-417**; nessuna voce dichiarata provata su
hardware senza prova fisica; le scelte tecniche hanno una risposta scritta qui
(§9).

### Ambito di questa sessione

La richiesta ha sette fasi; in questa sessione si fanno **le fasi 1, 2, 4 e 5
per le parti 1–5, 8 e 9** (istruzione del proprietario). Restano per la
prossima sessione, con il punto di ripresa in CONTINUE.md:

| Rimandato | Che cosa |
|---|---|
| Fase 3 | motore delle coniche (parte 6) e dei luoghi (parte 7) con i loro test |
| Parti 6 e 7 nelle fasi 4 e 5 | Draw delle coniche, costruzioni e misure delle coniche, Constr › Luogo, tangenti da un punto a una conica, intersezioni conica-retta e conica-circonferenza |
| Fase 6 | cancello: sanitizer, fuzzing del parser `.pcgeo` e dell'analizzatore delle equazioni, schermate del simulatore dalla 318, build dei firmware con le dimensioni (Pico 2 W identica salvo versione e data), tempo del disegno |
| Fase 7 | `VERSION` 1.25.0, docs/GEOMETRY.md, CHANGELOG, FEATURE_MATRIX, HARDWARE_TEST_v1.25.0.md, SVILUPPO_v1.25.0.md |

La tabella del §3 elenca **tutte** le voci della richiesta (anche quelle
rimandate, con lo stato «rimandata»), così la prossima sessione riparte da qui.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `215a08b` (v1.24.0, merge della PR #8), branch di sessione `ccr-ba5034d0-580kpo` | punto di partenza |
| 2 | CONTINUE.md, docs/GEOMETRY.md, docs/CONIC_GRAPHS.md, docs/FILE_FORMATS.md, ANALISI_FONTI e SVILUPPO v1.19.0 e v1.24.0 | regole, modello di Geometry (grafo, definizioni, tolleranze §4.4 della v1.19.0), formato `.pcgeo` v2 |
| 3 | `include/geometry.hpp`, `src/geometry*.cpp`, `src/geometry_internal.hpp`, `src/apps/geometry_app.cpp`, `geometry_view.cpp`, `geometry_ui.hpp` | nucleo e controller da estendere |
| 4 | `tests/geometry_test.cpp`, `tests/geometry_flow_test.cpp`, `tools/fuzz/fuzz_geometry.cpp` | casi esistenti da non rompere |
| 5 | `src/conic.cpp`, `include/conic.hpp` (Conic Graphs, Base) | matematica delle coniche da riusare nella fase 3 (§8) |
| 6 | `include/expression.hpp` (`parseExpression`, `EvalContext::bind`, `evaluateReal`), `include/exact.hpp` (razionali, radicali quadratici, π) | motore di calcolo unico per l'analizzatore delle equazioni; valori esatti della scheda Formule |
| 7 | Formule della geometria analitica del piano (programmi della scuola secondaria di secondo grado: distanza, punto medio, retta, fasci, circonferenza, triangolo, potenza, asse radicale) | descrizione delle formule; nessun testo copiato |

Prova del motore (build host della Plus): `parseExpression` accetta il
prodotto implicito (`2x+3y-1`, `xy`, `2(x+1)`, `x y`), le maiuscole `X`, `Y`
se legate e `x^2`; **non** accetta `²` (Syntax ERROR: simbolo non supportato),
che l'analizzatore converte in `^2` prima di passare il testo al motore. `1/2x`
vale 1/(2x) come sulla calcolatrice.

## 2. Che cosa esiste già (v1.19.0–v1.24.0) e non si rifà

| Funzione | Dove | Voce della v1.25.0 che la usa |
|---|---|---|
| Distanza tra due punti, lunghezza di un segmento | casella, `MType::Distance` | GA-44 (verifica), Formule |
| Punto medio (costruzione) | Constr › Midpoint, `Def::Midpoint` | GA-08 (mediana) |
| Pendenza, direzione, equazione esplicita di segmenti e rette | `MType::Slope`, `Direction`, `Equation` | GA-45, GA-46 |
| Raggio, circonferenza, area, equazione canonica della circonferenza | `MType::Radius`, `Circumference`, `Area`, `Equation` | GA-58, GA-59 |
| Area di un poligono (formula di Gauss) | `area()` in `geometry_measure.cpp` | GA-56 (verifica) |
| Angolo tra due linee | `MType::Angle`, `Supplementary` | GA-42 (verifica) |
| Intersezioni retta-retta, retta-circonferenza, circonferenza-circonferenza | Constr › Intersection | GA-28 (verifica) |
| Simmetrico di un punto rispetto a un punto o a una retta | Transform › Symmetry / Reflection: immagine `Def::Image` **legata** | GA-11, GA-12 (verifica) |
| Tangente in un punto di una curva | Constr › Tangent | — |
| Trace, animazioni di un punto su un percorso, tabella | Anim | GA-34 (k animato) |

## 3. Tabella voce → stato (GA-01…GA-84)

Legenda: **nuova** = da fare in questa sessione; **esiste** = c'è già, si
verifica con un test; **rimandata** = fasi 3, 6, 7 o parti 6–7. Colonna
«Test»: `at` = `geometry_analytic_test` (nucleo), `vf` =
`geometry_v125_flow_test` (tasti veri), `gt` = `geometry_test` esistente.

### 3.1 Parte 1 — punti, rette e triangoli (F4 Constr, schede ◀ ▶)

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-01 | Baricentro (tre punti o un triangolo) | nuova | punto `Def::Centroid` (genitori: i tre vertici) | at, vf |
| GA-02 | Circocentro | nuova | `Def::Circumcenter` | at, vf |
| GA-03 | Circonferenza circoscritta | nuova | circonferenza `Def::Circumcircle` | at, vf |
| GA-04 | Incentro | nuova | `Def::Incenter` | at |
| GA-05 | Circonferenza inscritta | nuova | `Def::Incircle` | at, vf |
| GA-06 | Ortocentro | nuova | `Def::Orthocenter` | at |
| GA-07 | Altezza dal vertice: segmento e piede | nuova | piede `Def::Foot` + segmento vertice–piede (`TwoPoints`) | at, vf |
| GA-08 | Mediana | nuova | punto medio del lato opposto + segmento | at, vf |
| GA-09 | Piede della perpendicolare (proiezione ortogonale) | nuova | `Def::Foot` (retta e punto) | at, vf |
| GA-10 | Punto che divide un segmento nel rapporto k (AP/PB = k) | nuova | `Def::RatioPoint`, `vars = {k}` | at, vf |
| GA-11 | Simmetrico di un punto rispetto a un punto | esiste | Transform › Symmetry (immagine legata) | at |
| GA-12 | Simmetrico di un punto rispetto a una retta | esiste | Transform › Reflection (immagine legata) | at |
| GA-13 | Retta di Eulero | nuova | retta `Def::EulerLine` per G e O | at, vf |
| GA-14 | Circonferenza dei nove punti | nuova | `Def::NinePoint` (centro N = (O+H)/2, raggio R/2) | at |
| GA-15 | F4 Constr con più schede: Construct, Triangle, Analytic | nuova | `kTConstruct` a tre schede | vf |

### 3.2 Parte 2 — oggetti da un dato numerico (F3 Draw, scheda «Analytic»)

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-16 | Retta per un punto con pendenza m, oppure verticale | nuova | `Def::PointSlope` (`vars = {m}`, `flag` 1 = verticale); il punto si sceglie prima o con EXE | at, vf |
| GA-17 | Retta da equazione: y=mx+q, ax+by+c=0, x=k | nuova | `Def::LineEq` (`vars = {a, b, c}`) | at, vf |
| GA-18 | Circonferenza da equazione: (x−a)²+(y−b)²=r², x²+y²+ax+by+c=0 | nuova | `Def::CircleEq` (`vars = {xc, yc, r}`) | at, vf |
| GA-19 | Circonferenza per tre punti (selezionati o scritti come coordinate) | nuova | `Def::Circumcircle`; con tre punti selezionati li usa, altrimenti chiede `x1,y1,x2,y2,x3,y3` e crea i tre punti liberi | at, vf |
| GA-20 | Punto da coordinate scritte | nuova | punto libero da `x,y` | vf |
| GA-21 | Analizzatore delle equazioni con il motore unico; errori senza creare nulla | nuova | `ana::analyzeEquation` (§5); «Syntax ERROR» del motore, «Math ERROR: …» se non rappresenta l'oggetto | at, vf |
| GA-22 | Scheda Draw › Analytic | nuova | terza scheda di F3 | vf |

### 3.3 Parte 3 — tangenti da un punto esterno

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-23 | Constr › Tangents: punto + circonferenza → due tangenti e i punti di tangenza, legati; punto sulla curva → una tangente; interno → indefinite | nuova | punti `Def::TangentPoint` e rette `Def::TangentFrom` (flag 0/1) | at, vf |
| GA-24 | Tangenti da un punto a una conica | fatta nella seconda sessione (fasi 3–4) | `TangentPoint`/`TangentFrom` con una conica (ramo 0/1) | `conic_math_test`, `geometry_conic_test`, `geometry_conic_flow_test` |

### 3.4 Parte 4 — due circonferenze

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-25 | Posizione reciproca (esterne, tangenti esterne, secanti, tangenti interne, interne, concentriche, coincidenti) | nuova | `MType::Position` (sola lettura) | at, vf |
| GA-26 | Distanza dei centri | nuova | `MType::CenterDistance` (scrivibile, bloccabile) | at |
| GA-27 | Asse radicale | nuova | retta `Def::RadicalAxis` | at, vf |
| GA-28 | Punti d'intersezione | esiste | Constr › Intersection (verifica con le posizioni del GA-25) | at |
| GA-29 | Tangenti comuni esterne e interne | nuova | rette `Def::CommonTangent` (flag 0–1 esterne, 2–3 interne) | at, vf |

### 3.5 Parte 5 — fasci

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-30 | Fascio proprio di rette per un punto: y − y0 = k(x − x0) | nuova | retta `Def::PencilLine` (`vars = {k}`) | at, vf |
| GA-31 | Fascio improprio (parallele a una retta data): y = mx + k, o x = k se la data è verticale | nuova | retta `Def::PencilParallel` | at, vf |
| GA-32 | Fascio di circonferenze da due generatrici: f1 + k·f2 = 0 | nuova | circonferenza `Def::PencilCircle` (indefinita per k = −1, dove il membro è l'asse radicale, e se r² ≤ 0) | at, vf |
| GA-33 | k modificabile nella casella | nuova | `MType::PencilParam` scrivibile e bloccabile (`k` è uno scalare del risolutore) | at, vf |
| GA-34 | Animate su k come un punto su un percorso | nuova | animazione con `point == path` = l'oggetto del fascio; t0…t1 sono i valori di k | at, vf |
| GA-35 | Equazione del membro attuale | nuova | `MType::Equation` (e `GeneralEq` per le circonferenze) sull'oggetto del fascio | at |
| GA-36 | Misura: centro del fascio | nuova | `MType::PencilCenter`: coordinate per il fascio proprio, «improprio» per quello di parallele | at |
| GA-37 | Misura: retta del fascio per un punto dato | nuova | `MType::PencilThrough` (fascio + punto): il k del membro per il punto e la sua equazione (sola lettura) | at, vf |

### 3.6 Parte 8 — misure nuove nella casella (OPTN)

| ID | Selezione → misura | Stato | Tipo (`MType`) | Scrivibile | Test |
|---|---|---|---|---|---|
| GA-38 | punto + retta: distanza \|ax0+by0+c\|/√(a²+b²) | nuova | `LineDistance` | sì (≥ 0) | at, vf |
| GA-39 | due rette parallele: distanza | nuova | `LineDistance` (indefinita se non parallele) | sì | at |
| GA-40 | due rette: parallele / coincidenti / perpendicolari / incidenti | nuova | `Position` | no (calcolata) | at |
| GA-41 | due rette: intersezione | nuova | `Intersections` (delle rette che contengono le linee) | no | at |
| GA-42 | due rette: angolo | esiste | `Angle`, `Supplementary` | sì | gt |
| GA-43 | segmento o due punti: punto medio | nuova | `Midpoint` | no | at |
| GA-44 | segmento o due punti: distanza | esiste | `Distance` | sì | gt, at |
| GA-45 | segmento o due punti: pendenza | esiste (segmento) / nuova (due punti) | `Slope` | sì | at |
| GA-46 | equazione esplicita (verticale: x=k) | esiste (segmento) / nuova (due punti) | `Equation` | no | at |
| GA-47 | equazione implicita ax+by+c=0 (coefficienti interi quando i dati sono razionali) | nuova | `ImplicitEq` | no | at |
| GA-48 | asse del segmento (equazione) | nuova | `Bisector` | no | at |
| GA-49 | tre punti o triangolo: area col determinante | nuova (tre punti) / esiste (poligono) | `Area` | sì | at |
| GA-50 | perimetro | nuova (tre punti) / esiste | `Perimeter` | no | at |
| GA-51 | coordinate di baricentro, circocentro, incentro, ortocentro | nuova | `Centroid`, `Circumcenter`, `Incenter`, `Orthocenter` | no | at |
| GA-52 | raggi circoscritto e inscritto | nuova | `Circumradius`, `Inradius` | sì (> 0) | at |
| GA-53 | tipo: scaleno/isoscele/equilatero; acutangolo/rettangolo/ottusangolo | nuova | `TriangleType` | no | at |
| GA-54 | tre punti allineati Sì/No | nuova | `Collinear` | no | at |
| GA-55 | quattro punti conciclici Sì/No | nuova | `Concyclic` | no | at |
| GA-56 | poligono: area con la formula di Gauss, coerente con Area | esiste | `Area` (shoelace) | sì | at |
| GA-57 | circonferenza: centro | nuova | `Center` | sì (x,y) | at |
| GA-58 | circonferenza: raggio | esiste | `Radius` | sì | gt |
| GA-59 | circonferenza: equazione canonica e generale | esiste (canonica) / nuova (generale) | `Equation`, `GeneralEq` | no | at |
| GA-60 | punto + circonferenza: interno / esterno / sulla circonferenza | nuova | `Position` | no | at |
| GA-61 | punto + circonferenza: potenza d² − r² | nuova | `Power` | sì | at |
| GA-62 | retta + circonferenza: secante / tangente / esterna | nuova | `Position` | no | at |
| GA-63 | retta + circonferenza: intersezioni | nuova | `Intersections` | no | at |
| GA-64 | tutte incollabili con F3 PASTE (testi che si aggiornano) | nuova | `Def::MeasureAt` con i tipi nuovi (fino a 4 operandi) | — | at, vf |
| GA-65 | numeriche usabili in Expression con `@n` | nuova | come le misure di oggi | — | at |
| GA-66 | numeriche aggiungibili con F4 TABLE | nuova | `addTableColumn` (rifiuta le misure di solo testo) | — | at, vf |
| GA-67 | dove ha senso: scrivi e F2 LOCK; le misure in sola lettura dichiarate | nuova | colonna «Scrivibile»; F2 LOCK su una misura in sola lettura: «Argument ERROR: misura non bloccabile» | — | at, vf |
| GA-68 | punto + conica, retta + conica | fatta nella seconda sessione (fase 5) | `Incidence`, `Position`, `Intersections` | Incidenza sì | `geometry_conic_measure_test`, `geometry_conic_flow_test` |

### 3.7 Parte 9 — scheda «Formule»

| ID | Voce | Stato | Realizzazione | Test |
|---|---|---|---|---|
| GA-69 | Dalla casella F6 FORMULA: la formula della misura scelta con i numeri sostituiti e il risultato | nuova | `formulaOf(State, MSpec)` (nucleo puro, `src/geometry_formula.cpp`), schermata `formula` | at, vf |
| GA-70 | Risultati esatti (frazioni, radicali) dove il motore lo permette | nuova | dati razionali (denominatore ≤ 10 000) → `exact::Value`; altrimenti solo il decimale | at |
| GA-71 | Indice delle formule (sola lettura) da File › Key Help | nuova | F6 FORMUL nella schermata Key Help (le tre pagine dei tasti restano), pagine con ◀ ▶ | at, vf |

### 3.8 Parti 6 e 7 — coniche e luoghi (fatte nella seconda sessione: fasi 3–5)

Rimandate nella prima sessione, fatte nella seconda (commit `3cf3e22`,
`11b0fe5`, `c9b77a5`; stato finale in SVILUPPO_v1.25.0.md §3). Test: `cm` =
`conic_math_test`, `gc` = `geometry_conic_test`, `gcf` =
`geometry_conic_flow_test`, `gcm` = `geometry_conic_measure_test`.

| ID | Voce | Stato | Test |
|---|---|---|---|
| GA-72 | Draw: parabola da fuoco+direttrice o vertice+fuoco; ellisse e iperbole da due fuochi + un punto; conica per 5 punti; conica da equazione (canonica e generale, anche ruotata) | fatta: `Def` 52–57 | cm, gc, gcf |
| GA-73 | Matematica comune con Conic Graphs (`src/conic.cpp` estratto in un modulo comune) | fatta: `fx::conicmath` (§8.1), uscita di Conic Graphs invariata | cm, `base_modes_test` |
| GA-74 | Misure delle coniche: tipo (B²−4AC), equazioni, centro/vertici, fuochi, direttrici, assi, a, b, e, asintoti, p, area dell'ellisse | fatta: `MType` 41–50 (§7.2.1) | gcm, gcf |
| GA-75 | Costruzioni legate: fuochi, vertici, centro, assi, direttrici, asintoti | fatta: `Def` 58–63 | gc, gcf |
| GA-76 | Tangente in un punto e da un punto esterno; intersezioni conica-retta e conica-circonferenza | fatta: `Tangent`, `TangentPoint`, `TangentFrom`, `Intersection` (flag 0–3) con le coniche; due coniche: «Argument ERROR» | cm, gc, gcf |
| GA-77 | Punto legato alla conica (animazione, Trace) | fatta: `On` con t (un giro = 1; parabola t reale) | gc |
| GA-78 | Transform delle coniche con l'immagine legata | fatta: `ImageCurve` di una conica (similitudini; le altre mappe: indefinita) | cm, gc |
| GA-79 | Constr › Luogo: punto motore + punto dipendente → curva campionata legata | fatta: `Def::Locus` 64, `Kind::Locus`, 241 campioni | gc, gcf |
| GA-80 | Riconoscimento del luogo (retta, circonferenza, conica) con regressione e tolleranza dichiarata | fatta: `conicmath::recognize`, `EpsFit` 1e-6 (§8.3) | cm, gc, gcm |

### 3.9 Trasversali

| ID | Voce | Stato | Test |
|---|---|---|---|
| GA-81 | Ogni oggetto nuovo legato ai genitori, ricalcolo incrementale, «indefinito» quando non calcolabile | nuova | at (proprietà P1–P6, §7) |
| GA-82 | Undo/Redo, Delete a cascata, FORMAT, etichette, Transform, animazioni, tabella | nuova | at, vf |
| GA-83 | `.pcgeo` e sezione `0x0110` **versione 3** solo se serve (si scrive la 2 quando basta); lettura delle versioni 1 e 2; FILE_FORMATS.md | nuova | at |
| GA-84 | Limiti invariati (1 000 / 250 oggetti): un oggetto nuovo conta uno | nuova | at |

## 4. Formule (nucleo `fx::geo::ana`, `src/geometry_analytic.cpp`)

Punti P = (x, y); A, B, C vertici; a = |BC|, b = |CA|, c = |AB|; S area;
p semiperimetro. Retta r: ax + by + c = 0, oppure due punti. Circonferenza
Γ: centro C = (xc, yc), raggio r; forma generale x² + y² + αx + βy + γ = 0
con α = −2xc, β = −2yc, γ = xc² + yc² − r².

| Oggetto / misura | Formula |
|---|---|
| distanza | d = √((x2−x1)² + (y2−y1)²) |
| punto medio | M = ((x1+x2)/2, (y1+y2)/2) |
| pendenza | m = (y2−y1)/(x2−x1), indefinita se x1 = x2 |
| retta per due punti | (y2−y1)x − (x2−x1)y + x2y1 − x1y2 = 0; esplicita y = mx + q, q = y1 − m x1; verticale x = x1 |
| implicita mostrata | coefficienti interi primi tra loro con il primo non nullo positivo se i dati sono razionali (denominatori ≤ 10 000); altrimenti m x − y + q = 0 (o x − k = 0) |
| asse di AB | (x2−x1)x + (y2−y1)y − (x2²−x1²+y2²−y1²)/2 = 0 |
| distanza punto–retta | d = \|a x0 + b y0 + c\| / √(a² + b²) |
| distanza tra parallele | d = \|c2 − c1\| / √(a² + b²) con gli stessi a, b |
| posizione di due rette | parallele se \|sin θ\| ≤ ε, coincidenti se anche la distanza ≤ ε·s, perpendicolari se \|cos θ\| ≤ ε |
| intersezione di due rette | Cramer: x = (b1c2 − b2c1)/(a1b2 − a2b1), y = (c1a2 − c2a1)/(a1b2 − a2b1) |
| piede della perpendicolare | H = A + t·(B − A), t = (P − A)·(B − A)/\|B − A\|² |
| rapporto k | P = (A + k B)/(1 + k), k ≠ −1 (AP/PB = k, con segno) |
| area del triangolo | S = \|det\|/2, det = (x2−x1)(y3−y1) − (x3−x1)(y2−y1) |
| area del poligono (Gauss) | S = \|Σ (xi yi+1 − xi+1 yi)\|/2 |
| baricentro | G = (A + B + C)/3 |
| circocentro | D = 2[(x1(y2−y3) + x2(y3−y1) + x3(y1−y2)]; xO = Σ (xi²+yi²)(yj−yk)/D, yO = Σ (xi²+yi²)(xk−xj)/D |
| incentro | I = (aA + bB + cC)/(a + b + c) |
| ortocentro | H = A + B + C − 2O |
| raggi | R = abc/(4S), r = S/p |
| retta di Eulero | per G e O (G ≠ O) |
| nove punti | centro N = (O + H)/2, raggio R/2 |
| tipo | lati uguali entro ε; con c il lato massimo: a² + b² − c² = 0 (ε·c²) rettangolo, > 0 acutangolo, < 0 ottusangolo |
| allineati | \|det\| ≤ ε·\|AB\|·\|AC\| (nessun lato nullo: punti coincidenti = allineati) |
| conciclici | un terno non allineato: \|PO\| − R entro ε·s per il quarto; un terno allineato di punti distinti: No |
| circonferenza da equazione | αx + βy + γ dopo aver diviso per il coefficiente di x² (uguale a quello di y², nessun xy): C = (−α/2, −β/2), r² = α²/4 + β²/4 − γ > 0 |
| potenza | π(P) = \|PC\|² − r² = xP² + yP² + αxP + βyP + γ |
| posizione punto–circonferenza | π < 0 interno, = 0 (\|d − r\| ≤ ε·s) sulla circonferenza, > 0 esterno |
| posizione retta–circonferenza | δ = distanza centro–retta: δ < r secante, δ = r tangente, δ > r esterna |
| posizione di due circonferenze | d = \|C1C2\|: d = 0 concentriche (coincidenti se anche r1 = r2); d > r1+r2 esterne; = tangenti esterne; \|r1−r2\| < d < r1+r2 secanti; = \|r1−r2\| tangenti interne; < interne |
| asse radicale | 2(C1 − C2)·P = (\|C1\|² − r1²) − (\|C2\|² − r2²) |
| tangenti da P esterno | α = arccos(r/\|PC\|), T = C + r·rot(±α)(P − C)/\|P − C\|; tangente per T perpendicolare a CT |
| tangenti comuni | normale n unitaria con n·(C2 − C1) = σ r2 − r1 (σ = +1 esterne, −1 interne), n = (k/d)u ± √(1 − k²/d²) u⊥; retta n·P = n·C1 − r1 |
| fascio proprio | y − y0 = k(x − x0) |
| fascio improprio | y = mx + k (base non verticale), x = k (base verticale) |
| fascio di circonferenze | (1 + k)(x² + y²) + (α1 + kα2)x + (β1 + kβ2)y + γ1 + kγ2 = 0; k = −1 asse radicale (non è una circonferenza: indefinito) |
| k per un punto | proprio: (yP − y0)/(xP − x0); improprio: yP − m xP (o xP); circonferenze: −f1(P)/f2(P) |

## 5. Analizzatore delle equazioni (GA-21)

1. Il testo si divide al segno `=` fuori dalle parentesi: nessun `=` vuol dire
   «… = 0», più di uno è «Syntax ERROR: un solo =». `²` diventa `^2`, `−`
   (U+2212) diventa `-`. Lunghezza massima 128 (come f(x)).
2. I due membri si leggono con `parseExpression` (gli errori di sintassi sono
   quelli del motore, con la posizione) e si valutano con `x`, `y`, `X`, `Y`
   legati (`EvalContext::bind`): f(x, y) = sinistra − destra.
3. I coefficienti della quadrica A x² + B xy + C y² + D x + E y + F si ricavano
   da f in (0,0), (±1,0), (0,±1), (1,1); poi f si confronta con il polinomio
   in **sei punti di prova** non sulla griglia: uno scarto oltre
   1e−9·max(1, |coefficienti|, |f|) vuol dire che l'equazione non è di secondo
   grado → «Math ERROR: equazione non riconosciuta». Una valutazione che fallisce
   (dominio, divisione per zero, numero complesso) è un «Math ERROR».
4. Coefficienti sotto 1e−12·max|coef| sono zero.
5. Retta: A = B = C = 0 e (D, E) ≠ (0, 0), altrimenti «Math ERROR: non è una
   retta». Circonferenza: B = 0 e A = C ≠ 0 (scarti relativi ≤ 1e−9), r² > 0,
   altrimenti «Math ERROR: non è una circonferenza» (o «circonferenza
   degenere» per r² ≤ 1e−12·scala²). La fase 3 userà lo stesso analizzatore per
   le coniche (tutta la quadrica).

Nulla si crea finché l'analisi non è finita (transazione del nucleo).

## 6. Casi degeneri e tolleranze dichiarate

Scala s = max(1, |coordinate in gioco|), come nella v1.19.0 (§4.4 di
ANALISI_FONTI_v1.19.0, valide anche qui).

| Caso | Regola | Tolleranza |
|---|---|---|
| triangolo degenere (baricentro, circocentro, incentro, ortocentro, circonferenze, retta di Eulero, nove punti, raggi, tipo) | \|det\| ≤ ε·\|AB\|·\|AC\|·2 (come l'arco per tre punti), o un lato nullo → **indefinito** (anche il baricentro, per coerenza tra i punti notevoli: D3) | ε = 1e−12 |
| retta di Eulero di un triangolo equilatero | \|GO\| ≤ ε·s → indefinita | ε = 1e−12 |
| piede su una retta per due punti coincidenti | \|AB\| ≤ ε·s → indefinito | ε = 1e−12 |
| rapporto k = −1 | \|1 + k\| ≤ ε → indefinito; alla creazione «Math ERROR» | ε = 1e−12 |
| tangenti da un punto | \|PC\| − r entro ε·s: una tangente (la seconda indefinita); \|PC\| < r: indefinite | ε = 1e−9 (= `EpsTangent`) |
| asse radicale, tangenti comuni | circonferenze concentriche (\|C1C2\| ≤ 1e−12·s): indefiniti; tangenti comuni inesistenti (una dentro l'altra, interne di due secanti): indefinite; tangenti coincidenti (circonferenze tangenti): la seconda indefinita | 1e−12, 1e−9 |
| fascio di circonferenze | \|1 + k\| ≤ 1e−12 (asse radicale) o r² ≤ 1e−12·s² → indefinito | |
| fascio improprio | base verticale se \|dx\| ≤ 1e−15·\|dy\| (come `Equation`) | |
| posizioni, tipo del triangolo, allineati, conciclici, sulla circonferenza, retta tangente | uguaglianza a meno di ε·s (lunghezze) o ε (seni e coseni) | ε = 1e−9 (= `EpsYesNo`) |
| due rette per la misura di posizione e d'intersezione | parallele se \|sin θ\| ≤ 1e−9 (la Constr › Intersection resta a 1e−12) | 1e−9 |
| analizzatore | §5 | 1e−9, 1e−12 |
| valori esatti della scheda Formule | un dato è razionale se p/q con q ≤ 10 000 ricostruisce il double entro 1e−12·max(1, \|x\|) | |
| testi delle coniche (equazioni, elementi, Formule; aggiunta del cancello) | un asse entro 1e−6 rad da un asse cartesiano conta come parallelo (φ esatto, B = 0 nell'equazione generale); coefficienti, spostamenti del centro e termini sotto 1e−7 relativi valgono zero. Il risolutore dei blocchi usa la Jacobiana per differenze centrali (errore ~1e−12 invece di ~1e−7), così una scrittura su una conica non lascia rumore | 1e−6 rad, 1e−7 |

Alla **creazione** una costruzione indefinita dà «Math ERROR» e non crea
nulla (come Intersection e Angle Bisector oggi); le costruzioni a più
risultati (tangenti, tangenti comuni) nascono se almeno uno è definito. Dopo,
quando la figura si muove, l'oggetto diventa indefinito (non si disegna, le
misure dicono «Undefined») e torna appena la figura lo permette.

## 7. Modello e formato dei file

### 7.1 Definizioni nuove (in coda a quelle della v1.19.0)

| Valore | `Def` | Tipo | Genitori | Scalari | Flag |
|---|---|---|---|---|---|
| 32 | `Centroid` | punto | 3 punti | — | — |
| 33 | `Circumcenter` | punto | 3 punti | — | — |
| 34 | `Incenter` | punto | 3 punti | — | — |
| 35 | `Orthocenter` | punto | 3 punti | — | — |
| 36 | `Foot` | punto | linea, punto — oppure punto P, punti A, B | — | — |
| 37 | `RatioPoint` | punto | 2 punti o un segmento/vettore | k | — |
| 38 | `TangentPoint` | punto | circonferenza, punto | — | ramo 0/1 |
| 39 | `EulerLine` | retta | 3 punti | — | — |
| 40 | `RadicalAxis` | retta | 2 circonferenze | — | — |
| 41 | `CommonTangent` | retta | 2 circonferenze | — | 0–1 esterne, 2–3 interne |
| 42 | `TangentFrom` | retta | circonferenza, punto | — | ramo 0/1 |
| 43 | `PointSlope` | retta | punto | m | 1 = verticale |
| 44 | `LineEq` | retta | — | a, b, c | — |
| 45 | `PencilLine` | retta | punto | k | — |
| 46 | `PencilParallel` | retta | linea | k | — |
| 47 | `Circumcircle` | circonferenza | 3 punti | — | — |
| 48 | `Incircle` | circonferenza | 3 punti | — | — |
| 49 | `NinePoint` | circonferenza | 3 punti | — | — |
| 50 | `CircleEq` | circonferenza | — | xc, yc, r | — |
| 51 | `PencilCircle` | circonferenza | 2 circonferenze | k | — |

Nessun `Kind` nuovo: gli oggetti nuovi sono punti, rette e circonferenze e
ereditano disegno, selezione, punti legati, animazioni, Transform (immagine
`Image`/`ImageCurve`), FORMAT e cancellazione a cascata. Scalari del
risolutore (blocchi): `m` di `PointSlope` non verticale, `a, b, c` di
`LineEq`, `xc, yc, r` di `CircleEq`, `k` dei tre fasci. Spostamento con `v`:
`LineEq` e `CircleEq` selezionate si traslano (c' = c − a·dx − b·dy; centro + (dx, dy)).

### 7.2 Misure nuove (in coda a `MType`)

19 `LineDistance` «Distanza», 20 `Position` «Posizione», 21 `Intersections`
«Intersezioni», 22 `Midpoint` «Punto medio», 23 `ImplicitEq` «Eq.
implicita», 24 `Bisector` «Asse», 25 `Centroid` «Baricentro», 26
`Circumcenter` «Circocentro», 27 `Incenter` «Incentro», 28 `Orthocenter`
«Ortocentro», 29 `Circumradius` «R circoscr.», 30 `Inradius` «r inscritta»,
31 `TriangleType` «Tipo», 32 `Collinear` «Allineati», 33 `Concyclic`
«Conciclici», 34 `Center` «Centro», 35 `GeneralEq` «Eq. generale», 36
`Power` «Potenza», 37 `CenterDistance` «Dist. centri», 38 `PencilParam`
«Parametro k», 39 `PencilCenter` «Centro fascio», 40 `PencilThrough` «k per
il punto». Bloccabili: 19, 29, 30, 34, 36, 37, 38 (più `Area` con tre punti,
già bloccabile). Una misura ha al più **4** operandi (conciclici).

Scelte della fase 5 (codice in `src/geometry_measure.cpp`):

- nella casella i tipi nuovi vengono **dopo** quelli di prima (anche dopo
  «Etichetta»), così le posizioni delle voci delle versioni precedenti non
  cambiano;
- di solo testo (niente `@n` né TABLE): 20, 21, 23, 24, 31, 35; Sì/No: 32,
  33; coppie (x, y): 22, 25–28, 34, 39; 40 vale k (numero) con l'equazione
  del membro tra parentesi; 39 su un fascio improprio è il testo
  «Improprio (m=…)»;
- 21 vale anche per due circonferenze (verifica del GA-28); 20, 21, 36, 37
  vogliono circonferenze complete, 34 e 35 anche gli archi;
- incollate: le equazioni (23, 24, 35) da sole, 20, 21, 31 come
  «etichetta: testo», le altre come «etichetta=valore» con l'unità di
  lunghezza (19, 29, 30, 37; 36 al quadrato);
- valori scritti: 29, 30 > 0; 19, 37 ≥ 0; 34 chiede «x,y».

#### 7.2.1 Misure delle coniche e dei luoghi (fase 5 delle parti 6–8)

41 `ConicType` «Tipo conica», 42 `Vertices` «Vertici», 43 `Foci`
«Fuochi», 44 `Directrices` «Direttrici», 45 `Axes` «Assi», 46 `SemiAxisA`
«Semiasse a», 47 `SemiAxisB` «Semiasse b», 48 `Eccentricity`
«Eccentricità», 49 `Asymptotes` «Asintoti», 50 `ConicParam` «Parametro p»
(nella stessa versione 3 del `.pcgeo`). Valgono anche per coniche e luoghi i
tipi di prima `Equation` (forma canonica), `GeneralEq`, `Center`, `Area`
(ellisse), `Incidence`, `Position` e `Intersections`.

- **Una conica**: Equazione, Eq. generale, Tipo, Centro (non per la
  parabola), Vertici, Fuochi, Direttrici (non per la circonferenza), Assi,
  Semiassi a e b (non per la parabola), Eccentricità, Asintoti (solo
  iperbole), Parametro p, Area (solo ellisse), Etichetta: le voci dipendono
  dal tipo attuale; una conica indefinita le mostra tutte («Undefined»).
- **Testi**: canonica con gli assi paralleli agli assi cartesiani
  `(x-1)²/9+(y-2)²/4=1`, parabola `y=ax²+bx+c` / `x=ay²+by+c`, iperbole
  equilatera `(x-x₀)(y-y₀)=k`; ruotata `X²/a²+Y²/b²=1, φ=30°` (φ nell'unità
  delle Option); generale con interi primi tra loro se i coefficienti sono
  razionali (i coefficienti scritti per Conic Equation); tipo «Ellisse
  (B²-4AC<0)»; punti separati da spazi, rette (`explicitText`) da «; ».
- **Sola lettura** (testo: niente `@n` né TABLE): 41–45 e 49. **Bloccabili e
  scrivibili**: 46, 47, 50 (> 0) e 48 (≥ 0), più `Center` e `Area` come per la
  circonferenza; i sei coefficienti di `ConicEq` diventano variabili del
  risolutore (come a, b, c di `LineEq`). Unità di lunghezza su 46, 47, 50.
- **Punto + conica** (GA-68): Incidenza (distanza al primo ordine con segno,
  negativa dentro; F2 LOCK porta il punto sulla conica) e Posizione
  «Interno / Sulla conica / Esterno» (interno = regione del fuoco). La
  **potenza** resta della sola circonferenza: per una conica non c'è una
  potenza intrinseca (il valore dell'equazione dipende dalla normalizzazione).
- **Retta + conica**: Posizione «Secante / Tangente / Esterna» e
  Intersezioni lungo la retta (D13: le linee valgono come rette intere).
  **Circonferenza + conica**: Intersezioni (al più 4, ordinate sulla
  circonferenza; «Infinite» se la conica è la stessa circonferenza).
- **Luogo** (GA-80): Equazione, Eq. generale e Tipo della curva riconosciuta
  (retta, circonferenza, conica, punto), altrimenti «Equazione non
  riconosciuta» / «Non riconosciuto»; i termini sotto `LocusTol` = 1e-9
  (relativa alla scala) valgono zero (rumore della regressione).
- **Formule**: formula generale, dati e risultato esatto quando a, b, c sono
  razionali o radicali (b = √(c² − a²), c dalla distanza focale); per punto e
  conica f(P) e f(F) con i coefficienti della casella. Indice: tre pagine nuove
  (Parabola, Ellisse e iperbole, Coniche e luoghi): `FormulaPages` = 7.

### 7.3 `.pcgeo` e sezione `0x0110` versione 3

Stessa codifica della versione 2 (FILE_FORMATS.md) con tre differenze:
definizioni fino a 51, tipi di misura fino a 40, misure (blocchi, colonne,
misure incollate) con 1–4 operandi, e animazioni «di parametro» con
`punto == percorso` = un oggetto di fascio (t0, t1 sono i valori di k).
**Si scrive la versione 3 solo se la costruzione usa qualcosa di nuovo**,
altrimenti la 2: un file o un record senza oggetti nuovi resta leggibile
dalla v1.19.0–v1.24.0. Si leggono le versioni 1 (v1.17.0, migrata), 2 e 3;
una versione 2 con valori della 3 è rifiutata (garanzia forte). Il record v12
isola una sezione `0x0110` v3 se si torna alla v1.24.0 (come per le sezioni
più nuove delle altre modalità): salvare prima la costruzione in un file.
La fase 3 aggiungerà le coniche e i luoghi nella stessa versione 3 (nessun
file v3 è ancora uscito).

## 8. Coniche: riuso di Conic Graphs (per la fase 3)

`src/conic.cpp` ha solo i sei modelli canonici della v1.17.0 con assi
paralleli agli assi cartesiani (punti, rami parametrici, G-Solve su
`State` con `MathError`): non ci sono la forma generale ruotata, i cinque
punti né le tangenti. Nella fase 3 la parte matematica (rami, vertici, fuochi,
asintoti, eccentricità) va estratta in un modulo comune senza dipendenze
dalla modalità (`src/conic_math.cpp`), usato da Conic Graphs e da Geometry,
con la forma generale A x² + B xy + C y² + D x + E y + F = 0 (rotazione con
l'angolo θ = ½·atan2(B, A − C)) e l'analizzatore del §5.

### 8.1 Modulo comune `fx::conicmath` (fatto nella fase 3)

`include/conic_math.hpp` / `src/conic_math.cpp` (servizio `CONICMATH`, solo
Pimoroni Pico Plus 2 W; nessuna interfaccia, nessuna allocazione). Conic
Graphs ne usa vertici, fuochi, asintoti ed eccentricità (uscita invariata:
`tests/base_modes_test.cpp` passa con gli stessi confronti esatti), Geometry
ne usa i tipi `Pt`, `Line`, `Quadric` (`geometry_analytic.hpp`).

- **Forma canonica** `Canonical {type, x, y, phi, a, b, p}`: centro (vertice
  della parabola), angolo dell'asse focale (verso vertice → fuoco per la
  parabola), semiassi a ≥ b (ellisse), a trasverso e b coniugato (iperbole),
  p = distanza fuoco–direttrice (parabola, Y² = 2 p X nel riferimento locale).
- **Elementi**: c = √(a² − b²) (ellisse), √(a² + b²) (iperbole), p/2
  (parabola); fuochi C ∓ c u; vertici C ∓ a u, C ∓ b v; direttrici a distanza
  a²/c dal centro (p/2 dal vertice); asintoti di direzione a u ± b v; e = c/a;
  semilato retto b²/a (p); area π a b.
- **Costruzioni**: fuoco + direttrice (V = punto medio fuoco–piede, p =
  distanza), vertice + fuoco (p = 2|VF|), due fuochi + punto (a = semisomma o
  semidifferenza delle distanze), cinque punti (autovettore del minimo
  autovalore di Σ r rᵀ, r = [x², xy, y², x, y, 1], su punti normalizzati;
  Jacobi 6×6).
- **Parametrizzazione** (punto legato, animazione, Trace, luoghi): ellisse
  C + a cos t u + b sin t v; iperbole C + a sec t u + b tan t v (t ∈ [0, 2π),
  indefinito per |cos t| ≤ 1e-9); parabola V + (p t²/2) u + p t v (t ∈ [−10, 10]).
- **Tangenti**: in un punto = polare; da un punto esterno: intersezione della
  polare con la conica; il ramo 0 è quello in verso antiorario rispetto a
  R → P (R = centro, fuoco per la parabola), come per la circonferenza
  (GA-24). Interno (regione del fuoco): nessuna tangente; sulla curva: una;
  centro dell'iperbole: nessuna; punto di un asintoto: una.
- **Intersezioni**: retta nel riferimento locale normalizzato (equazione di
  secondo grado, tangenza se il punto di minimo dista ≤ EpsTangent dalla
  curva); circonferenza con u = tan(θ/2) (quartica; radici reali per
  bisezione tra i punti critici; le tangenze sono i punti critici sulla curva;
  θ = π a parte).
- **Similitudini** (Transform): centro e direzione dell'asse trasformati,
  a, b, p moltiplicati per √|det|; una mappa non simile è indefinita.
- **Riconoscimento dei luoghi** (GA-80): al più 256 campioni finiti
  (sottocampionati), normalizzati (media, scarto quadratico medio); in ordine
  punto, retta (minimi quadrati totali), circonferenza (Kåsa), conica non
  degenere (minimi quadrati algebrici); vince la prima con residuo massimo
  (distanza al primo ordine, relativa alla scala della nuvola) ≤ tolleranza.

### 8.3 Tolleranze dichiarate delle coniche

| Costante | Valore | Uso |
|---|---|---|
| `EpsDisc` | 1e-9 | \|B² − 4AC\| ≤ EpsDisc·(A² + B² + C²): parabola |
| `EpsDegenerate` | 1e-12 | conica degenere (rette, un punto), fuochi coincidenti, punti coincidenti (relativa alla scala) |
| `EpsTangent` | 1e-9 | punto sulla curva e tangenza (distanza al primo ordine relativa alla scala) |
| `EpsUnique` | 1e-10 | conica per cinque punti: secondo autovalore / massimo (non unica: quattro punti allineati) |
| `EpsFit` | 1e-6 | riconoscimento del luogo: residuo massimo relativo alla dimensione della nuvola |
| `MaxFitPoints` | 256 | campioni del riconoscimento (4 KB di pila) |

## 9. Interfaccia

| Dove | Che cosa |
|---|---|
| F3 Draw | schede Draw, Draw Spec, **Analytic**: Point (x,y), Line Equation, Line Point-Slope, Circle Equation, Circle 3 Points |
| F4 Constr | schede **Construct** (le otto voci di oggi), **Triangle** (Centroid, Circumcenter, Circumcircle, Incenter, Incircle, Orthocenter, Altitude, Median, Euler Line), **Analytic** (Nine-Point Circ, Perp Foot, Ratio Point, Tangents, Radical Axis, Common Tangent, Line Pencil, Parallel Pencil, Circle Pencil) |
| selezione del triangolo | tre punti (nell'ordine di selezione) oppure un triangolo (poligono di tre vertici); Altitude e Median: il vertice + il lato opposto, oppure tre punti con il vertice per primo, oppure il triangolo + un suo vertice |
| richieste numeriche | Ratio Point «k (AP/PB):», fasci «k:», Point-Slope «m (V = verticale):», equazioni «Retta:», «Circonferenza:», punti «x,y» |
| casella | F6 **FORMULA** al posto di CLOSE (la casella si chiude con OPTN, come oggi); EXIT nella schermata Formule torna alla casella |
| Key Help | F6 **FORMUL**: indice delle formule (sola lettura), ◀ ▶ per le pagine, F1 KEYS torna ai tasti; le tre pagine dei tasti restano |
| Anim › Add Animation | con il solo oggetto di un fascio selezionato: anima k (t0 = −3, t1 = 3, modificabili in Edit Animation) |

## 10. Piano dei test (questa sessione)

| Suite | Che cosa |
|---|---|
| `geometry_analytic_test` (nuova, Plus) | fase 2: tutte le formule del §4 su esempi da scuola con i valori noti (calcolati a mano e con frazioni), casi degeneri del §6, analizzatore del §5 (forme accettate, Syntax ERROR, Math ERROR); fase 4: definizioni nuove legate (ricalcolo incrementale = completo), indefinito e ritorno, Undo con l'istantanea, Delete a cascata, Transform, animazione di k, `.pcgeo` v3 e v2 (scrittura della versione minima, lettura delle versioni 1–3, rifiuto di una v2 con valori v3), limiti; fase 5: misure GA-38…GA-67, formule GA-69…GA-71 con i valori esatti |
| `geometry_v125_flow_test` (nuova, Plus) | tasti veri: menu a schede, Draw › Analytic con le richieste e gli errori, Constr Triangle/Analytic, casella con le misure nuove, PASTE, TABLE, LOCK, FORMULA, indice delle formule da Key Help, animazione di k |
| `geometry_test`, `geometry_flow_test` | invariati e verdi (nessun comportamento della v1.19.0 cambia, salvo F6 della casella: §9) |
| proprietà (seme fisso) | P1 baricentro = media e sulle mediane; P2 O equidistante dai vertici; P3 I equidistante dai lati; P4 G, O, H allineati con HG = 2·GO; P5 tangenti perpendicolari al raggio nel punto di tangenza; P6 potenza = prodotto dei segmenti di una secante |

## 11. Decisioni

| # | Decisione |
|---|---|
| D1 | Il nucleo analitico (`fx::geo::ana`) lavora su strutture semplici (punti, rette implicite, circonferenze) senza `State`: le definizioni nuove di `geometry.cpp` e le misure lo chiamano; l'analizzatore delle equazioni usa il motore unico (`parseExpression`/`evaluateReal`) e nient'altro |
| D2 | Nessun `Kind` nuovo nelle parti 1–5: tutto è punto, retta o circonferenza, così disegno, selezione, Transform e animazioni valgono senza codice nuovo |
| D3 | Il baricentro di un triangolo degenere è **indefinito** come gli altri punti notevoli (la media dei tre punti esisterebbe, ma «baricentro del triangolo» no) |
| D4 | Le costruzioni nuove alla creazione danno «Math ERROR» se il risultato è indefinito (come Intersection oggi); le tangenti e le tangenti comuni nascono se almeno una esiste, le altre restano indefinite e compaiono quando la figura lo permette |
| D5 | Simmetrici di un punto (GA-11, GA-12): esistono già con Transform (immagine legata); nessuna voce doppia in Constr |
| D6 | Il rapporto k è AP/PB con segno (P = (A + kB)/(1 + k)): k > 0 divisione interna, k < 0 esterna; k = 1 è il punto medio |
| D7 | Fascio improprio come y = mx + k: k è l'ordinata all'origine del membro (x = k per una base verticale), indipendente dalla lunghezza della retta base |
| D8 | Animazione di k con `punto == percorso` nel record (nessun campo nuovo); la tabella può avere la colonna «Parametro k» |
| D9 | `.pcgeo`/`0x0110`: si scrive la versione **minima** che rappresenta la costruzione (2 o 3) |
| D10 | F6 della casella diventa **FORMULA** (la richiesta lo indica); CLOSE resta su OPTN, come scritto in GEOMETRY.md |
| D11 | L'indice delle formule è una seconda serie di pagine della schermata Key Help (F6 FORMUL), così File › Key Help resta com'è per i tasti |
| D12 | Le misure di solo testo nuove (posizione, tipo, equazioni implicita, generale e dell'asse, intersezioni) si incollano come **testi che si aggiornano** (`MeasureAt`); l'Equation esplicita di oggi resta incollata come testo fisso (comportamento della v1.19.0, test esistenti) |
| D13 | Intersezione e posizione di due rette nella casella usano le **rette** che contengono le linee (come a scuola); Constr › Intersection resta sui segmenti e le semirette |
| D14 | Valori esatti della scheda Formule solo con dati razionali «piccoli» (q ≤ 10 000) e con le operazioni esatte di `exact.hpp` (razionali e radicali quadratici a due termini); altrimenti la formula mostra il decimale nel Number Format delle Option |
| D15 | Retta da equazione: il verso della direzione è quello delle x crescenti (delle y crescenti se verticale), così Direzione e i punti legati non dipendono da come si è scritta l'equazione |

## 12. Prove su hardware previste (HW-417…, fase 7)

Tempi del ridisegno con molte costruzioni nuove legate (centinaia di punti
notevoli e fasci) e dell'animazione di k sul Cortex-M33; leggibilità di √, ²,
·, − nella schermata Formule sul pannello. Nessuna voce è dichiarata provata
finché non lo è.
