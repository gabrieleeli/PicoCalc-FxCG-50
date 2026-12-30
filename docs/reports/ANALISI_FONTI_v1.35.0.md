# Analisi delle fonti — v1.35.0: «CAS completo»

Scritto **prima** del codice. Continua [ANALISI_FONTI_v1.34.0.md](ANALISI_FONTI_v1.34.0.md)
(fonti, licenze e modo in cui Giac entra nel firmware: nulla cambia). Solo **Pimoroni Pico Plus
2 W**; l'immagine del Raspberry Pi Pico 2 W resta quella della v1.34.0 salvo la versione. La
fx-CG50 non ha un CAS: nessun testo di Casio.

La revisione finale prevista per la v1.35.0 passa alla **v1.36.0** (richiesta del proprietario).

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `7418488` (v1.34.0, merge della PR #20) | punto di partenza; build di riferimento nel worktree `/home/user/ref134` |
| 2 | Giac 2.1.0 già in `third_party` | nessun sorgente nuovo, nessuna modifica prevista |
| 3 | SymPy 1.13.3 e mpmath, solo sul PC | riferimento indipendente, **non un oracolo** |
| 4 | Metodi dei libri di analisi 1 e 2, geometria e algebra lineare del primo anno | nomi dei metodi e ordine dei passaggi |

Che cosa sa già fare Giac nella nostra porta (provato con `cas_port_test -`): `laplace`,
`ilaplace`, `rref`, `ker`, `gbasis`, `sum` di serie di potenze, `solve` di un sistema
polinomiale. Che cosa **non** va usato così com'è:

| Comando di Giac | Che cosa dà | Quindi |
|---|---|---|
| `desolve` di `y'=(x+y)/(x-y)` | non finisce | classificazione e metodo sono nostri; Giac fa solo gli integrali |
| `desolve(y''+y=tan(x))` | `im(atan(e^(ix)))` | variazione delle costanti nostra |
| `desolve` di un sistema | errore | autovalori nostri |
| `rref([[a,1],[1,a]])` | l'identità, senza dire a≠±1 | condizioni sui parametri nostre |
| `sum(x^k/k,k,1,inf)` | `-ln(abs(1-x))`, senza intervallo | raggio, estremi e forma con `ln(1-x)` nostri |
| `jacobian`, `fourier_an` | non calcolati | derivate e integrali per elemento |
| `sum((-1)^k x^(2k+1)/(2k+1)!)` | `x sin(\|x\|)/\|x\|` | si semplifica con i valori |

## 2. Tabella delle voci

Un gruppo di test per voce, almeno 15 esercizi per ogni punto della richiesta.

### Parte 1 — correzioni

| # | Punto | Comportamento | Controllo del risultato | Test |
|---|---|---|---|---|
| CA-67 | 1 | tre o più lettere sconosciute attaccate a «(» sono un errore, con il comando simile se c'è (`laplac(` → `laplace`, `grad(` → `gradient`); `xy`, `a(x+1)`, `xy(x+1)`, `xsin(x)` e le funzioni definite dall'utente restano validi; i nomi nuovi valgono solo davanti a «(» | — (lettura) | `cas_c_test`: messaggio e posizione; testi della v1.34.0 riletti uguali |
| CA-68 | 2 | `study` con valore assoluto, segno e tratti: la funzione si apre nei suoi tratti; costante, crescente e decrescente per tratto; massimi e minimi anche lungo un tratto costante; punti angolosi, cuspidi, salti nominati | ogni tratto: stessi valori della funzione; pendenza numerica del tratto | `cas_study_test` |
| CA-69 | 3 | `system` di disequazioni e misti in una incognita (intersezione); in due incognite se le equazioni danno un numero finito di punti | valori di verità di ogni relazione in molti punti | `cas_c_test` |
| CA-70 | 4 | disequazioni di 1º e 2º grado (anche fratte o a fattori lineari) con **un** parametro: i casi in cui cambia la risposta, ognuno con il suo insieme | per ogni caso più valori del parametro: la disequazione numerica risolta da capo | `cas_c_test` |
| CA-71 | 5 | `study` con un parametro: valori critici del parametro, poi per ogni caso zeri, crescenza, estremi, flessi; senza la variabile la chiede | in ogni caso, due o più valori del parametro: studio numerico della funzione | `cas_study_test` |
| CA-72 | 6 | prodotto di e^(ax) (o di una funzione che non si annulla) per una periodica: esatto, con le famiglie +kπ; `sin(x)/x` e simili: segno esatto dagli zeri, resto numerico in un intervallo **dichiarato**; un limite che non esiste per oscillazione illimitata si dice | famiglie provate per k=−3…3; limiti: due successioni con valori lontani | `cas_study_test` |

### Parte 2 — passaggi

| # | Punto | Comportamento | Controllo di ogni riga | Test |
|---|---|---|---|---|
| CA-73 | 7 | `det` (Sarrus, Laplace, triangolarizzazione), `inverse` (Gauss-Jordan o aggiunta), `rank` (riduzione a scala), prodotto (riga per colonna) | valore del determinante; stessa combinazione di righe; M·M⁻¹=I | `cas_steps_test` |
| CA-74 | 7 | `dsolve`, tutti i tipi, con il nome del metodo | la soluzione nell'equazione; ogni integrale derivato | `cas_steps_test` |
| CA-75 | 7 | `simplify` (scomposizione, frazioni, identità, logaritmi), `domain` (condizioni una per una, intersezione) | valori; insiemi confrontati in molti punti | `cas_steps_test` |
| CA-76 | 7 | sistemi non lineari (sostituzione, somma e prodotto, eliminazione), sistemi di disequazioni | soluzioni sostituite; insiemi confrontati | `cas_steps_test` |

### Parte 3 — università

| # | Punto | Comando | Controllo del risultato | Test |
|---|---|---|---|---|
| CA-77 | 8 | `dsolve`: omogenee, Bernoulli, esatte (anche con fattore integrante di una variabile), Eulero, variazione delle costanti; soluzione implicita quando l'esplicita non c'è; soluzioni perse scritte | la soluzione, anche implicita, derivata e messa nell'equazione | `cas_ode_test` |
| CA-78 | 8 | `dsolve(x'=…,y'=…)`: sistemi 2×2 a coefficienti costanti, anche con termine noto | derivata delle due componenti | `cas_ode_test` |
| CA-79 | 9 | `rref`, `kernel`, `image`, `charpoly` | stesso spazio delle righe; M·v=0; ranghi; det(λI−M) in più punti | `cas_linear_test` |
| CA-80 | 9 | `eigenvec` (molteplicità algebrica e geometrica), `diagonal` (P e D, o perché non si può) | M·v=λv; M·P=P·D e det P≠0 | `cas_linear_test` |
| CA-81 | 9 | `system` lineare con **un** parametro: discussione per ogni valore (Rouché-Capelli) | ranghi con i numeri; soluzione sostituita | `cas_linear_test` |
| CA-82 | 10 | `dot`, `cross`, `norm`, `angle`, `proj` | formula rifatta con i numeri; ortogonalità | `cas_linear_test` |
| CA-83 | 11 | `gradient`, `hessian`, `jacobian`, `diverg`, `curl`, `tangent` | derivate parziali numeriche | `cas_multi_test` |
| CA-84 | 11 | `limit2(f,x,y,a,b)`: due cammini con limiti diversi, o maggiorazione in polari; altrimenti «non si decide» | valori su molte rette e curve | `cas_multi_test` |
| CA-85 | 11 | `critical`: massimi, minimi, selle con l'hessiana; se non decide, segno di f vicino al punto o «hessiana nulla» | gradiente nullo; valori vicini | `cas_multi_test` |
| CA-86 | 11 | `lagrange(f,g=0)` in 2 o 3 variabili, un vincolo | vincolo e gradienti paralleli; valori lungo il vincolo | `cas_multi_test` |
| CA-87 | 11 | `int2`, `int3` con estremi anche variabili | quadratura numerica | `cas_multi_test` |
| CA-88 | 12 | `system` di 3 o più equazioni polinomiali | ogni soluzione in ogni equazione; ricerca numerica di quelle mancanti | `cas_c_test` |
| CA-89 | 13 | `converge(a,k)`: termine generale, rapporto, radice, confronto asintotico, Leibniz, integrale | somme parziali | `cas_series_test` |
| CA-90 | 13 | `radius(a,k,x)`: raggio, intervallo, estremi; `sum` di serie di potenze con l'intervallo | somma parziale dentro il raggio | `cas_series_test` |
| CA-91 | 13 | `fourier(f,x,a,b)`: a₀, aₙ, bₙ sul periodo [a,b] | coefficienti con la quadratura per più n | `cas_series_test` |
| CA-92 | 14 | `laplace`, `ilaplace` | integrale numerico per più s; andata e ritorno | `cas_transform_test` |
| CA-93 | 14 | `lapsolve(eq,y0,…)`: equazione con condizioni in 0, con Y(s) scritta | soluzione nell'equazione e condizioni | `cas_transform_test` |
| CA-94 | 14 | `ftransf(f,x,w)` delle funzioni comuni; convenzione F(ω)=∫f·e^(−iωx)dx | quadratura per più ω | `cas_transform_test` |
| CA-95 | 7 | passaggi dei comandi della parte 3 dove esiste un procedimento da libro | come sopra | `cas_steps_test` |
| CA-96 | — | menu, CATALOG con esempio calcolato, `docs/CAS.md`, eActivity, Python, Program; Examination | ogni strada bloccata | `cas_flow_b_test` |

## 3. Decisioni

| # | Decisione | Motivo |
|---|---|---|
| G-1 | I casi di un parametro si scrivono come righe di `Result::details` (titolo = condizione, testo = risposta), come gli studi | formato del record invariato: nessuna versione nuova di `0x0118` e `.pccas` |
| G-2 | I nomi nuovi dei comandi si riconoscono **solo** davanti a «(» | un testo della v1.34.0 con le stesse lettere si legge come prima |
| G-3 | Il metodo di una `dsolve` lo sceglie e lo esegue il nostro codice; i passaggi sono quelli del calcolo vero, non un racconto a parte | un solo codice da controllare |
| G-4 | Una soluzione implicita F(x,y)=C è un risultato valido | y²=x²(2ln\|x\|+C) è la forma dei libri |
| G-5 | Un limite in due variabili si dà solo con una maggiorazione controllata o con due cammini diversi | i valori numerici da soli non bastano |
| G-6 | Trasformata di Fourier senza delta: una funzione che la richiede è «non disponibile» | niente distribuzioni nel CAS |

Regola di sempre: **Giac propone, il nostro codice decide**. Se un controllo non passa la riga
dice «Risultato non verificato»; se una strada non c'è, «non disponibile» con il motivo.
