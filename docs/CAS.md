# CAS — guida (v1.35.0)

MENU › **P**. Solo **Pimoroni Pico Plus 2 W**. Calcola con le formule invece che con i
decimali: scompone, semplifica, deriva, integra, risolve equazioni. La fx-CG50 non ha
questa modalità. Il motore è **Giac** 2.1.0 modificato (GPL-3.0-or-later,
[third_party/giac](../third_party/giac/README.md)); lettura, controllo dei risultati e
interfaccia sono di questo progetto. Voci e progetto:
[reports/PROGETTO_CAS.md](reports/PROGETTO_CAS.md); rapporti:
[v1.33.0](reports/SVILUPPO_v1.33.0.md) (algebra, analisi, equazioni),
[v1.34.0](reports/SVILUPPO_v1.34.0.md) (studio di funzione, passaggi, collegamenti) e
[v1.35.0](reports/SVILUPPO_v1.35.0.md) (parametri, equazioni differenziali, algebra
lineare, più variabili, serie, trasformate).

Tasti della PicoCalc: F1–F5, **F6** = SHIFT+F1 (▶, pagina seguente), **OPTN** = F8,
**VARS** = F9, **SET UP** = F10, **→** = SHIFT+Enter, **AC** = Shift+Esc, EXE = Enter,
EXIT = Esc.

## In breve

1. Scrivi `x^4`, ▶, `-5x^2`, ▶, `+4` ed EXE.
2. Con la riga vuota premi F1 e scegli **factor**: il comando si applica subito
   all'ultimo risultato e dà (x−2)(x−1)(x+1)(x+2).
3. Se la riga non è vuota, lo stesso menu scrive `factor(` e tu completi.

Ogni lettera è una variabile: `xy` vuol dire x per y. `e`, `i`, `π`, `∞` sono costanti.
Un nome di tre o più lettere attaccato a «(» deve essere un comando o una funzione tua:
`laplce(sin(x))` dà «laplce( sconosciuto: forse laplace(». Per il prodotto si scrive il
segno ×: `abc*(x+1)`; con una o due lettere non serve, `a(x+1)` è un prodotto.

## Il foglio

Ogni riga mostra a sinistra ciò che hai scritto e a destra il risultato. In blu le
condizioni («con x≠1»), le soluzioni scartate e altre note; in rosso perché un risultato
manca.

| Tasto | Che cosa fa |
|---|---|
| ↑ ↓ | sceglie una riga; se è più alta dello schermo la scorre |
| ◀ ▶, Home, End | scorre un risultato largo |
| EXE sulla riga scelta | la rimette nell'editor: dopo EXE si ricalcolano anche **le righe seguenti** |
| DEL sulla riga scelta | la cancella |
| CTRL C, X, V | copia, taglia, incolla |
| AC | ferma il calcolo; il foglio resta com'era |

Un calcolo si ferma da solo dopo 2 minuti. Si tengono le ultime 60 righe.

| Pagina | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | ALGEB | CALC | SOLVE | STUDY | MATH |
| 2 | S⇔D | COPY | GRAPH | VARS | DEL-ALL |
| 3 | OPEN | SAVE·AS | RECALL | MATRIX | CATALOG |
| 4 | TABLE | ▶MAT | MAT▶ | MULTI | SERIES |

- **S⇔D** passa dal valore esatto al decimale. Il segno ≈ dice che il decimale è
  arrotondato. Se hai scritto un decimale (`0.1+0.2`) si vede prima il decimale: 0.3.
- **COPY** copia il risultato: in Run-Matrix si incolla con CTRL V. Con più soluzioni
  chiede quale.
- **GRAPH** scrive una funzione di una variabile nella prima riga Y libera e apre Graph.
  Se Graph non la legge con gli stessi valori, lo dice e non scrive nulla. **TABLE** fa lo
  stesso e apre Table.
- **CATALOG** (anche SHIFT 4) elenca tutti i comandi con la forma, una descrizione e un
  esempio: F1 lo inserisce, F2 calcola l'esempio.
- **MATRIX**, **MULTI** e **SERIES** sono i menu dell'università: algebra lineare e vettori,
  più variabili, serie e trasformate.

## Studio di funzione

`study(x/(x^2-1))`, oppure F4 › **study** con la riga vuota per l'ultimo risultato. F4
sulla riga scelta apre le voci: dominio, simmetrie, intersezioni, segno, limiti,
asintoti, derivata prima, dove cresce, massimi e minimi, derivata seconda, concavità,
flessi. Una voce che non si riesce a determinare resta nell'elenco con «non determinato» e
il motivo.

**F1 GRAPH** disegna la funzione con gli asintoti tratteggiati e i punti trovati: F1 IN,
F2 OUT, F3 ORIG, F4 POINT (passa da un punto all'altro), F6 ▶GRAPH la manda in Graph.
Una funzione periodica si studia su un periodo; i risultati portano `+2kπ`.

- **Valore assoluto e tratti**: `study(x+abs(x-1))` scrive la funzione tratto per tratto,
  dove è costante, e indica punti angolosi e cuspidi con le due derivate.
- **Con un parametro**: `study(x^3-k*x,x)` divide i valori di k in casi («Se k>0», «Se k≤0»)
  e studia ciascuno. Il parametro è uno solo; senza la variabile la calcolatrice la chiede.
- **Funzioni miste**: `e^(-x)*sin(x)` è esatta. Per `sin(x)/x` dominio, zeri, segno e limiti
  sono esatti; massimi, minimi e flessi, che sono infiniti e senza formula, sono ≈ e **solo
  nell'intervallo scritto** accanto.

## Passaggi

`steps(factor(x^3-6x^2+11x-6))`, oppure F4 › **steps** dopo un calcolo: ripete l'ultima
riga con i passaggi. F4 li mostra uno per riga con il nome della regola: raccoglimento,
prodotto notevole, trinomio speciale, Ruffini, discriminante, per parti, De l'Hôpital…

| Segno | Vuol dire |
|---|---|
| = | la stessa espressione, scritta in un altro modo |
| ⇔ | le stesse soluzioni |
| ⇒ | possono comparire soluzioni estranee: la riga lo dice e alla fine c'è la verifica |

Funziona con:

- `factor`, `diff`, `int`, `limit`, `simplify`, `domain`;
- `solve` e `system`: equazioni, disequazioni, sistemi lineari, non lineari e di disequazioni;
- `dsolve` e `lapsolve`, tutti i tipi;
- matrici e vettori: prodotto (`steps([[1,2][3,4]]*[[0,1][1,0]])`), `det`, `inverse`, `rank`,
  `rref`, `kernel`, `image`, `charpoly`, `eigenvec`, `diagonal`, `dot`, `cross`, `norm`,
  `angle`, `proj`;
- tutti i comandi di MULTI e di SERIES.

Non ha passaggi per gli altri comandi (`taylor`, `gcd`, `eigenval`…) e lo dice. Ogni riga è
controllata; se una non passa, o non c'è una strada nota, si vede solo il risultato con
«passaggi non trovati».

## Comandi

La variabile si può omettere: se le lettere sono più di una, la calcolatrice la chiede.
Le condizioni si aggiungono in fondo: `simplify(√(x^2),x>0)` dà x.

| Comando | Esempio | Risultato |
|---|---|---|
| `simplify` | `simplify((x^2-1)/(x-1))` | x+1, con x≠1 |
| `factor` | `factor(360)` | 2³·3²·5 |
| `expand` | `expand((x-2)^5)` | x⁵−10x⁴+40x³−80x²+80x−32 |
| `apart`, `together` | `apart((3x+5)/(x^2-x-2))` | 11/(3(x−2)) − 2/(3(x+1)) |
| `collect` | `collect(a x+b x,x)` | x(a+b) |
| `subst` | `subst(x^2+1,x=3)` | 10 |
| `trigexp`, `trigred` | `trigred(sin(x)^2+cos(x)^2)` | 1 |
| `lnexp`, `lncol` | `lnexp(ln(x*y))` | ln\|x\|+ln\|y\|, con xy>0 |
| `gcd`, `lcm`, `quo`, `rem` | `gcd(x^2-1,x-1)` | x−1 |
| `approx` | `approx(√(2))` | 1.414213562 |
| `diff` | `diff(x^2e^(-x))`, `diff(f,x,3)` | x(2−x)e⁻ˣ |
| `int` | `int(x*e^x)`, `int(f,x,a,b)` | (x−1)eˣ + C |
| `limit` | `limit(sin(3x)/x,x,0)` | 3 |
| `taylor` | `taylor(e^x*cos(x),x,0,4)` | 1+x−x³/3−x⁴/6 |
| `sum`, `prod` | `sum(k,k,1,n)` | n(n+1)/2 |
| `solve` | `solve(√(x+3)=x+1)` | x=1, scartata x=−2 |
| | `solve((x-1)/(x+2)≥0)` | x<−2 o x≥1 |
| | `solve(2sin(x)=1)` | x=π/6+2kπ o x=5π/6+2kπ |
| | `solve(√(x+1)<x-1)`, `solve(sin(x)>1/2)` | x>3; π/6+2kπ<x<5π/6+2kπ |
| `system` | `system(x+y=3,x-y=1)` | x=2 e y=1 |
| | `system(x+y=5,x*y=6)` | x=2 e y=3 o x=3 e y=2 |
| | `system(x^2-4>0,x-3<0)` | x<−2 o 2<x<3 |
| | `system(x+y+z=6,x*y*z=6,x+y=3)` | (1,2,3) e (2,1,3) |
| `solve` con lettere | `solve(a*x>1,x)` | a>0: x>1/a; a<0: x<1/a; a=0: nessuna |
| | `solve(√(x+a)=x,x)` | x=(1+√(4a+1))/2 o x=(1−√(4a+1))/2, la seconda «solo con −1/4≤a e a≤0» |
| `dsolve` | `dsolve(y'=2y,0,3)` | y=3e²ˣ |
| `nsolve` | `nsolve(cos(x)=x)` | x≈0.7390851332 |
| `domain` | `domain(√(x-1)/(x-3))` | 1≤x<3 o x>3 |
| `det`, `inverse`, `transpose` | `det([[a,b][c,d]])` | a·d−b·c |
| `rank`, `eigenval` | `rank([[a,1][1,a]])` | 2; «rango 1 per a=−1», «per a=1» |
| `cexpand`, `polar`, `croots` | `cexpand((1+i)^3)` | −2+2i |
| `study`, `steps` | vedi sopra | |

**Algebra lineare e vettori** (menu MATRIX)

| Comando | Esempio | Risultato |
|---|---|---|
| `rref` | `rref([[1,2,3][4,5,6]])` | [[1,0,−1][0,1,2]] |
| `kernel`, `image` | `kernel([[1,2][2,4]])` | la base (2,−1), dimensione 1 |
| `charpoly` | `charpoly([[1,2][3,4]])` | x²−5x−2, cioè det(xI−M) |
| `eigenvec` | `eigenvec([[2,1][1,2]])` | (1,−1) per 1, (1,1) per 3, con le molteplicità |
| `diagonal` | `diagonal([[2,1][0,2]])` | «Non diagonalizzabile: l'autovalore 2 ha molteplicità algebrica 2 e geometrica 1» |
| `system` con un parametro | `system(k*x+y=1,x+k*y=1)` | i casi k≠±1, k=−1, k=1 |
| `dot`, `cross` | `cross({1,2,3},{4,5,6})` | (−3,6,−3) |
| `norm`, `angle`, `proj` | `angle({1,0},{1,1})` | π/4, nell'unità del SET UP |

Un vettore si scrive `{1,2,3}` o come una matrice con una riga o una colonna.

**Più variabili** (menu MULTI)

| Comando | Esempio | Risultato |
|---|---|---|
| `gradient`, `hessian` | `gradient(x^2*y)` | (2xy, x²) |
| `jacobian` | `jacobian({x*y,x+y})` | [[y,x][1,1]] |
| `diverg`, `curl` | `curl({y,-x,0})` | (0,0,−2) |
| `tangent` | `tangent(x^2+y^2,{1,2})` | z=2x+4y−5 |
| `limit2` | `limit2(x*y/(x^2+y^2),x,y,0,0)` | «Il limite non esiste: 0 lungo y=0, 1/2 lungo y=x» |
| `critical` | `critical(x^3+y^3-3x*y)` | sella in (0,0), minimo in (1,1) |
| `lagrange` | `lagrange(x*y,x^2+y^2=8)` | massimo 4, minimo −4 e dove |
| `int2` | `int2(x*y,y,0,x,x,0,1)` | 1/8: prima quello interno, in y |
| `int3` | `int3(x*y*z,z,0,1,y,0,1,x,0,1)` | 1/8 |

Le variabili sono x, y, z se ci sono; altrimenti si scrivono: `gradient(a*u*v,{u,v})`.

**Serie e trasformate** (menu SERIES)

| Comando | Esempio | Risultato |
|---|---|---|
| `converge` | `converge((-1)^k/k)` | «La serie converge, ma non assolutamente», criterio di Leibniz |
| `radius` | `radius(x^k/k)` | −1≤x<1, raggio 1, con il perché agli estremi |
| `sum` | `sum(x^k/k,k,1,∞)` | −ln(1−x), per −1≤x<1 |
| `fourier` | `fourier(x^2)` | π²/3+Σ 4(−1)ⁿcos(nx)/n², con a₀, aₙ, bₙ |
| `laplace`, `ilaplace` | `laplace(sin(t))` | 1/(s²+1), per s>0 |
| `lapsolve` | `lapsolve(y''+y=0,0,1)` | y=sin x: condizioni y(0), y′(0) |
| `ftransf` | `ftransf(e^(-abs(x)))` | 2/(w²+1) |

- `converge` prova nell'ordine: termine generale, rapporto, radice, confronto con 1/kᵖ,
  integrale, Leibniz. Se nessuno decide lo dice.
- `fourier(f,x,a,b)`: il periodo va da a a b; senza, da −π a π.
- La trasformata di Fourier è F(w)=∫f(x)·e^(−iwx)dx. Le funzioni che non si possono integrare su
  tutta la retta (1, sin x, il gradino) danno una delta di Dirac, che qui non c'è: il CAS lo dice.
- Un ritardo e^(−cs) diventa un tratto: `ilaplace(e^(-2s)/s)` dà piecewise(t<2,0,1).

- **Matrici**: `[[1,2][3,4]]`, oppure MATRIX › [2×2]; anche con lettere. Si sommano, si
  moltiplicano e si elevano a potenza con + × ^.
- **dsolve**: 1º ordine lineari, a variabili separabili, omogenee, di Bernoulli, esatte; 2º ordine
  lineari a coefficienti costanti (anche con la variazione delle costanti) e di Eulero; sistemi di
  due equazioni lineari: `dsolve(x'=y,y'=-x)`. y′ si scrive con l'apostrofo. In fondo le
  condizioni: x₀, y₀ e, per il 2º ordine, y′₀. Le soluzioni che la formula perde sono nelle note
  («anche y=0»). Un secondo membro a tratti con le condizioni in 0 passa da Laplace.
- **system**: lineare fino a 6 incognite; non lineare con 2 o più equazioni polinomiali; di
  disequazioni in una incognita, anche con equazioni.
- **Con un parametro**: le disequazioni di 1º e 2º grado danno i casi, uno per riga. Il parametro
  è uno solo; con un'ipotesi in fondo (`a>0`) resta solo il suo caso.

I modelli ∫, frazione, radice e potenza stanno in F2 e in F5 (o OPTN).

## Variabili e funzioni

`7→a` memorizza un valore, `x^2-1→f(x)` una funzione; poi `f(3)+a` dà 15. Sono
**separate** dalle variabili A–Z di Run-Matrix. VARS le elenca: F1 INSERT, F2 DELETE,
F3 DEL-ALL, F4 **RECALL** copia una lettera da Run-Matrix (A diventa a; E e I restano
maiuscole). `Ans` è l'ultimo risultato.

## SET UP

| Voce | Significato |
|---|---|
| Angle | Deg, Rad, Gra: è quello di tutta la calcolatrice |
| Complex Mode | Real: niente soluzioni complesse; a+bi: ammesse |
| Var. reali | Sì: le lettere sono numeri reali, √(x²) = \|x\| |
| Mostra + C | aggiunge + C alle primitive |

## Che cosa garantisce, che cosa no

- Ogni risultato è **ricontrollato** da un secondo calcolo scritto da noi: una primitiva
  si deriva, una soluzione si sostituisce, una riscrittura si confronta in più punti. Se
  il controllo non riesce la riga dice «Risultato non verificato» e non mostra nulla.
  È un controllo numerico, non una dimostrazione.
- Con un parametro, accanto a ogni soluzione c'è quando vale: «con a≠−2», «x=√(a) solo con a≥0». Le
  condizioni vengono dall'equazione di partenza (v1.36.0).
- Un integrale definito si divide da solo dove un valore assoluto, un segno o una parte intera
  cambia: `int(abs(sin(x)),x,0,2π)` = 4 (v1.36.0; la v1.35.0 dava 0).
- «Nessuna primitiva elementare trovata» vuol dire **trovata**: di solito non esiste,
  ma non è una prova. Il definito dà allora un valore numerico, con ≈.
- «L'integrale diverge» e «Il limite non esiste» sono risposte, non errori.
- I passaggi e gli studi passano da controlli con i numeri: riducono molto il rischio di
  una riga sbagliata, non sono una dimostrazione.
- Le equazioni di grado alto che non si scompongono danno radici ≈.
- «Memory ERROR», «Stack ERROR», «Time Out»: il calcolo è troppo grande; la sessione
  resta intatta.
- Che cosa **non** fa: più di un parametro nei casi; limiti in due variabili che non si decidono con
  due cammini o con una maggiorazione; trasformate fuori dalla tabella (`ilaplace(1/(s^4+1))`,
  distribuzioni); equazioni differenziali oltre il 2º ordine o a coefficienti variabili diversi da
  quelle di Eulero; punti critici che il metodo non trova tutti. In questi casi lo scrive.

## Collegamenti

EXIT dal foglio torna alla modalità da cui si è partiti.

| Da | Come | Che cosa arriva |
|---|---|---|
| Graph | OPTN › → CAS, → CAS: STUDY | la riga scelta; le memorie A–Z diventano il loro valore (scritto nell'avviso) |
| Equation | OPTN › → CAS, → CAS: passaggi | il sistema, l'equazione, la disequazione o quella del SOLVER |
| Conic Graphs | OPTN › → CAS | l'equazione della conica con i valori di adesso |
| Geometry | Edit › → CAS | la retta, la circonferenza, la conica, il luogo riconosciuto o f(x) scelta |

| Verso | Come | Regola |
|---|---|---|
| Graph, Table | GRAPH, TABLE | nella prima riga Y **libera**; se non c'è, un messaggio |
| Run-Matrix | ▶MAT, poi Mat A–Z | solo matrici di numeri reali; se la matrice esiste già chiede conferma |
| dal Run-Matrix | MAT▶ | la matrice scelta, con frazioni e radici esatte |

- **eActivity**: STRIP › CAS è un foglio che vive nel documento, separato da quello della
  modalità.
- **Python**: `import cas`, poi `cas.solve("x^2=2","x")`; vedi [PYTHON.md](PYTHON.md).
- **Program**: `fx_cas("…")` in C, `fx::cas` in C++, `Fx.Cas` in C#, `Fx.cas` in Java; vedi
  [PROGRAM.md](PROGRAM.md).

## Memoria e file

Il motore usa fino a 1 MB di PSRAM solo mentre la modalità è aperta: uscendo torna tutta.
Foglio e variabili si salvano da soli con il resto (sezione `0x0118`), sono la voce
**CAS** di MEMORY e i file `PICOCALC/CAS/NOME.pccas`. In un file si conserva il testo,
non lo stato del motore. Un risultato oltre 12 000 caratteri si salva come «da calcolare».

In **Examination** il CAS è bloccato, anche dai collegamenti, da eActivity, da Python e da
Program.

SYSTEM › DIAG › F3 **CAS** esegue trenta esempi del motore (X1–X30) e quindici comandi interi
(N1–N15) e mostra i millisecondi.
