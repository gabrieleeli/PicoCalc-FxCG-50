# Sviluppo della v1.35.0 — CAS completo

Solo **Pimoroni Pico Plus 2 W**: corretti i limiti trovati nel **CAS** (MENU › P) e aggiunta la
parte universitaria, con i passaggi. Il **Raspberry Pi Pico 2 W** resta identico alla v1.34.0
salvo la versione. La revisione finale prevista per questa versione passa alla v1.36.0.

Voci e decisioni: [ANALISI_FONTI_v1.35.0.md](ANALISI_FONTI_v1.35.0.md) (CA-67…CA-96, G-1…G-6);
guida: [CAS.md](../CAS.md); fasi precedenti: [v1.33.0](SVILUPPO_v1.33.0.md),
[v1.34.0](SVILUPPO_v1.34.0.md). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.35.0.md](../HARDWARE_TEST_v1.35.0.md) (HW-651…HW-675).

> **I tempi sulla scheda non sono misurati**, né questi né quelli delle fasi A e B. HW-651 li
> raccoglie tutti da SYSTEM › DIAG.

## 1. Punti

Branch `claude/hopeful-noether-rvgjho`, base `main` = `7418488` (v1.34.0, PR #20).

| Punto | Commit | Contenuto |
|---|---|---|
| — | `421515c` | analisi e tabella delle voci, prima del codice |
| 1, 3 | `ec854df` | nomi sconosciuti; sistemi con disequazioni |
| 2 | `4ea726a` | studio con valore assoluto e tratti |
| 4 | `6d0a7af` | disequazioni con parametro |
| 5 | `27169f2`, `5e2314f` | studio con un parametro |
| 6 | `6f4a489` | studio di funzioni miste |
| 7, 8 | `e2240d3`, `1572652` | passaggi; equazioni differenziali |
| 9, 10 | `91ec600` | algebra lineare; vettori |
| 11, 12 | `60a058a`, `d10ec36` | più variabili; sistemi polinomiali |
| 13, 14 | `56fa371` | serie; trasformate |
| CA-96, chiusura | da `82db148` | riferimento SymPy, menu, Python, Program, fuzzer, documenti, cancello |

Alcuni punti stanno nello stesso commit perché toccano gli stessi file e gli stessi test.

## 2. Copertura

**Tutti i 14 punti sono fatti** e ogni esempio della richiesta è un test con il risultato chiesto.

| Punto | Voci | Prova |
|---|---|---|
| 1 | CA-67 | `cas_c_test` |
| 2, 5, 6 | CA-68, CA-71, CA-72 | `cas_study_test` (121 controlli), 30 studi di `cas_reference_test` con estremi e flessi di mpmath |
| 3, 4 | CA-69, CA-70 | `cas_c_test`, `cas_reference_test` |
| 7 | CA-73…CA-76, CA-95 | `cas_steps_test` (384); ogni comando nuovo con passaggi è riprovato con `steps(…)` nel suo test |
| 8 | CA-77, CA-78 | `cas_ode_test` (100), 22 equazioni contro `mpmath.odefun` |
| 9, 10 | CA-79…CA-82 | `cas_linear_test` (151), matrici e vettori contro SymPy |
| 11, 12 | CA-83…CA-88 | `cas_multi_test` (142), derivate, integrali, punti critici e 15 sistemi contro SymPy |
| 13 | CA-89…CA-91 | `cas_series_test` (86), carattere e somme contro SymPy e mpmath |
| 14 | CA-92…CA-94 | `cas_transform_test` (102), trasformate contro gli integrali di mpmath |
| tutti | CA-96 | `cas_flow_b_test` (797), `cas_b_test` (338: ogni voce del CATALOG dà il risultato scritto) |

I test nuovi hanno giudici propri, che non usano i controlli del firmware: derivate e quadrature
numeriche, somme parziali, Runge-Kutta, sostituzioni.

## 3. Che cosa cambia

| Modulo | Che cosa fa |
|---|---|
| `src/expression.cpp`, `src/cas_convert.cpp` | nomi sconosciuti; i comandi nuovi valgono solo attaccati a «(», così i testi della v1.34.0 si leggono come prima |
| `src/cas_param.*`, `src/cas_study_param.cpp` | i casi di un parametro |
| `src/cas_waves.cpp`, `src/cas_study.cpp` | funzioni miste; tratti, punti angolosi, cuspidi |
| `src/cas_ode.*` | equazioni differenziali: il metodo lo sceglie e lo esegue il nostro codice, Giac fa gli integrali |
| `src/cas_linear.cpp`, `src/cas_steps_linear.cpp` | algebra lineare e vettori |
| `src/cas_multi.cpp`, `src/cas_polysystem.cpp` | più variabili; sistemi polinomiali |
| `src/cas_series.cpp`, `src/cas_transform.cpp` | serie; trasformate, con una tabella nostra |
| `src/cas_steps_matrix.cpp`, `src/cas_steps_more.cpp` | passaggi di matrici, simplify, domain, sistemi |
| `src/cas_bench.cpp` | DIAG: N1…N15, comandi interi con il controllo |

Giac non è cambiato (`third_party` identica alla v1.34.0). Il formato di `0x0118` e dei `.pccas`
non è cambiato.

## 4. Errori trovati

**Nella v1.34.0**

| # | Errore | Correzione |
|---|---|---|
| E1 | `solve(√(x−k)=0,x)`: «Nessuna soluzione reale» | si accetta √0 |
| E2 | `solve((x−1)³=0)` aggiungeva x≈1.0000005 (anche negli autovalori) | radici multiple riconosciute |
| E3 | `solve(sign(x−1)·x²=0)` perdeva x=1 | si provano i confini di segni e tratti |
| E4 | `limit(e^(−x)·sin(x)²,x,−∞)` = ∞ | «non esiste»: oscilla |
| E5 | `y'=e^(x−y)` perdeva soluzioni (costante scritta e^C) | costante qualsiasi |
| E6 | `simplify((x³−8)/(x²−4))` restava com'era | frazione ridotta |
| E7 | `domain` di una funzione a tratti metteva le condizioni di un tratto in tutti | ognuno le sue |
| E8 | `system(x²y=1,xy²=1)`: «Infinite soluzioni» | la soluzione |
| E9 | Giac sbaglia il segno di certi determinanti a blocchi: il controllo li rifiutava | sviluppo per minori |
| E10 | nota «≈» su estremi esatti; un 2×2 con disequazioni in coda le prendeva per ipotesi | corretti |

**Durante lo sviluppo**, trovati dai test: `converge(1/k!)` divergente («1/∞!» preso per un
limite); una serie a segni alterni scritta (−3)ᵏ/(3ᵏk) creduta divergente; `y''+y=1/cos x` con
`floor()`; la GRAPH offerta nelle schermate senza grafico; parentesi inutili in «a e b e c». Giac
dà `laplace(√t)=0`: la tabella è nostra. Il fuzzer ha trovato comandi semplici molto lenti
(`steps(dsolve(y'=sin(x)-y,1,3))` 1,9 s sul PC, `dsolve(y''=tan(x),0,0,1)` 80 s e «Stack ERROR»):
erano semplificazioni **facoltative** di Giac che non arrivano in fondo. Ora hanno un tetto di 60 000
richieste di arresto (`Job::attempt`): 0,08 s e 0,06 s, e nessun risultato dei test è cambiato.

## 5. Risultati attesi cambiati

Nessun test tolto o indebolito.

| Test | Prima | Ora | Perché |
|---|---|---|---|
| `cas_test` CA-42 | `solve(a*x>1,x)` rifiutata | i tre casi | punto 4 |
| `cas_study_test` | `study(a*x^2)` rifiutato | chiede la variabile | punto 5 |
| `cas_study_test` | sin(x)/x con voci mancanti | nessuna mancante | punto 6 |
| `cas_flow_b_test` | `study(a x)`: messaggio | menu «Variabile?» | punto 5 |
| `cas_flow_b_test` | CATALOG, lettera t: `taylor` | `tangent`, poi `taylor` | comandi nuovi in ordine alfabetico |
| `cas_steps_test` | testo dell'errore di `steps` | testo nuovo | l'elenco dei comandi è cambiato |
| `system_diag_test` | 33 righe | 48 | N1…N15 |

## 6. Che cosa non è verificato e che cosa non fa

- **Nulla è stato provato su una PicoCalc**: tempi, leggibilità, prontezza di AC.
- I controlli sono numerici: riducono molto il rischio di un risultato falso, non sono una
  dimostrazione.
- Un solo parametro nei casi, anche negli studi e nei sistemi lineari.
- `study(sin(x)/x)`: estremi e flessi ≈ e solo nell'intervallo scritto.
- `limit2` risponde solo con due cammini diversi o con una maggiorazione; altrimenti lo dice.
- Un sistema polinomiale con radici una dentro l'altra (`system(x^2+y^2=1,z-x*y=-4,x*y*z=2)`)
  chiede 7 s sul PC: sulla scheda può finire in «Time Out».
- `lagrange` con un solo vincolo; `system` non lineare solo polinomiale.
- `converge` non decide serie come Σ sin(k)/k (servirebbe Dirichlet).
- `ilaplace` non fa denominatori di 4º grado che non si scompongono sui razionali; niente delta di
  Dirac, quindi niente trasformata di Fourier di 1 o di sin x.
- `dsolve` fino al 2º ordine, lineari a coefficienti costanti o di Eulero.
- Non hanno passaggi: `taylor`, `gcd`, `lcm`, `quo`, `rem`, `eigenval`, `transpose`, i comandi
  dei numeri complessi e le riscritture diverse da `factor` e `simplify`.

## 7. Test, fuzzing, simulatore

@@GATE@@

## 8. Firmware e memoria

| | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
@@FW@@
