# CAS — guida (v1.34.0)

MENU › **P**. Solo **Pimoroni Pico Plus 2 W**. Calcola con le formule invece che con i
decimali: scompone, semplifica, deriva, integra, risolve equazioni. La fx-CG50 non ha
questa modalità. Il motore è **Giac** 2.1.0 modificato (GPL-3.0-or-later,
[third_party/giac](../third_party/giac/README.md)); lettura, controllo dei risultati e
interfaccia sono di questo progetto. Voci e progetto:
[reports/PROGETTO_CAS.md](reports/PROGETTO_CAS.md); rapporti:
[v1.33.0](reports/SVILUPPO_v1.33.0.md) (algebra, analisi, equazioni) e
[v1.34.0](reports/SVILUPPO_v1.34.0.md) (studio di funzione, passaggi, collegamenti).

Tasti della PicoCalc: F1–F5, **F6** = SHIFT+F1 (▶, pagina seguente), **OPTN** = F8,
**VARS** = F9, **SET UP** = F10, **→** = SHIFT+Enter, **AC** = Shift+Esc, EXE = Enter,
EXIT = Esc.

## In breve

1. Scrivi `x^4`, ▶, `-5x^2`, ▶, `+4` ed EXE.
2. Con la riga vuota premi F1 e scegli **factor**: il comando si applica subito
   all'ultimo risultato e dà (x−2)(x−1)(x+1)(x+2).
3. Se la riga non è vuota, lo stesso menu scrive `factor(` e tu completi.

Ogni lettera è una variabile: `xy` vuol dire x per y. `e`, `i`, `π`, `∞` sono costanti.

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
| 4 | TABLE | ▶MAT | MAT▶ | — | — |

- **S⇔D** passa dal valore esatto al decimale. Il segno ≈ dice che il decimale è
  arrotondato. Se hai scritto un decimale (`0.1+0.2`) si vede prima il decimale: 0.3.
- **COPY** copia il risultato: in Run-Matrix si incolla con CTRL V. Con più soluzioni
  chiede quale.
- **GRAPH** scrive una funzione di una variabile nella prima riga Y libera e apre Graph.
  Se Graph non la legge con gli stessi valori, lo dice e non scrive nulla. **TABLE** fa lo
  stesso e apre Table.
- **CATALOG** (anche SHIFT 4) elenca tutti i comandi con la forma, una descrizione e un
  esempio: F1 lo inserisce, F2 calcola l'esempio.

## Studio di funzione

`study(x/(x^2-1))`, oppure F4 › **study** con la riga vuota per l'ultimo risultato. F4
sulla riga scelta apre le voci: dominio, simmetrie, intersezioni, segno, limiti,
asintoti, derivata prima, dove cresce, massimi e minimi, derivata seconda, concavità,
flessi. Una voce che non si riesce a determinare resta nell'elenco con «non determinato» e
il motivo.

**F1 GRAPH** disegna la funzione con gli asintoti tratteggiati e i punti trovati: F1 IN,
F2 OUT, F3 ORIG, F4 POINT (passa da un punto all'altro), F6 ▶GRAPH la manda in Graph.
Una funzione periodica si studia su un periodo; i risultati portano `+2kπ`.

## Passaggi

`steps(factor(x^3-6x^2+11x-6))`, oppure F4 › **steps** dopo un calcolo: ripete l'ultima
riga con i passaggi. F4 li mostra uno per riga con il nome della regola: raccoglimento,
prodotto notevole, trinomio speciale, Ruffini, discriminante, per parti, De l'Hôpital…

| Segno | Vuol dire |
|---|---|
| = | la stessa espressione, scritta in un altro modo |
| ⇔ | le stesse soluzioni |
| ⇒ | possono comparire soluzioni estranee: la riga lo dice e alla fine c'è la verifica |

Funziona con `factor`, `diff`, `int`, `limit`, `solve` (equazioni e disequazioni) e
`system` lineari. Ogni riga è controllata; se una non passa, o non c'è una strada nota, si
vede solo il risultato con «passaggi non trovati».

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
| `dsolve` | `dsolve(y'=2y,0,3)` | y=3e²ˣ |
| `nsolve` | `nsolve(cos(x)=x)` | x≈0.7390851332 |
| `domain` | `domain(√(x-1)/(x-3))` | 1≤x<3 o x>3 |
| `det`, `inverse`, `transpose` | `det([[a,b][c,d]])` | a·d−b·c |
| `rank`, `eigenval` | `rank([[a,1][1,a]])` | 2; «rango 1 per a=−1», «per a=1» |
| `cexpand`, `polar`, `croots` | `cexpand((1+i)^3)` | −2+2i |
| `study`, `steps` | vedi sopra | |

- **Matrici**: `[[1,2][3,4]]`, oppure MATRIX › [2×2]; anche con lettere. Si sommano, si
  moltiplicano e si elevano a potenza con + × ^.
- **dsolve**: 1º ordine lineari o a variabili separabili, 2º ordine lineari a coefficienti
  costanti. y′ si scrive con l'apostrofo. In fondo le condizioni: x₀, y₀ e, per il 2º
  ordine, y′₀.
- **system**: lineare fino a 6 incognite, oppure due equazioni anche non lineari.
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
- «Nessuna primitiva elementare trovata» vuol dire **trovata**: di solito non esiste,
  ma non è una prova. Il definito dà allora un valore numerico, con ≈.
- «L'integrale diverge» e «Il limite non esiste» sono risposte, non errori.
- I passaggi e gli studi passano da controlli con i numeri: riducono molto il rischio di
  una riga sbagliata, non sono una dimostrazione.
- Le equazioni di grado alto che non si scompongono danno radici ≈.
- «Memory ERROR», «Stack ERROR», «Time Out»: il calcolo è troppo grande; la sessione
  resta intatta.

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

SYSTEM › DIAG › F3 **CAS** esegue trenta esempi e mostra i millisecondi.
