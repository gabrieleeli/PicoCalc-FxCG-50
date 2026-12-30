# Collaudo su PicoCalc fisica — v1.34.0 (CAS, fase B)

Questa procedura verifica sul dispositivo la v1.34.0
([reports/SVILUPPO_v1.34.0.md](reports/SVILUPPO_v1.34.0.md)): studio di funzione, passaggi,
comandi nuovi e collegamenti del **CAS** sulla **Pimoroni Pico Plus 2 W**. Il **Raspberry Pi
Pico 2 W** non cambia, salvo la versione. **Nessuna voce è stata provata su hardware.**
Riportare per ogni prova l'esito (OK / KO / non eseguita), le righe di log richieste e, dove
indicato, una foto o un tempo.

Le prove **HW-01…HW-625** restano valide (in HW-612 F4 della prima pagina ora è STUDY).
Prove aggiuntive: **HW-626…HW-650**.

## 0. Preparazione

1. UF2 della `v1.34.0` e della `v1.33.0` per le due schede, controllati con
   `sha256sum -c SHA256SUMS` o compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Copia di sicurezza della microSD sul PC.
3. Log USB dall'accensione (righe `[mem]`, `[fault]`, `[DIAG]`).

## 1. Tempi e pila (Pico Plus 2 W) — la misura più importante

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-626 | `study(x/(x^2-1))`, `study(x^3-3x)`, `study(x*e^(-x))`, `study(sin(x)^2)` | un elenco di voci per ciascuno, nessun «non determinato» | **secondi** di ognuno |
| HW-627 | `steps(factor(x^4-5x^2+4))`, `steps(solve(√(x+3)=x+1))`, `steps(int(x*e^x))`, `steps(limit((1-cos(x))/x^2,x,0))` | i passaggi, con l'ultima riga uguale al risultato | secondi |
| HW-628 | `det` e `inverse` di una matrice 4×4 con lettere; `dsolve(y''+3y'+2y=x)`; `system(x^2+y^2=25,x+y=7)` | un risultato o un messaggio | secondi |
| HW-629 | SYSTEM › DIAG dopo le prove sopra | nessun `[fault]`; pila massima del CAS sotto 48 KB | righe `[DIAG]` |
| HW-630 | AC durante `study(tan(x)^3/(x^2+1))`, cinque volte in momenti diversi; poi `2+3` | «Break»; il foglio non cambia; 5 | tempo più lungo |

## 2. Studio, passaggi, CATALOG (Pico Plus 2 W)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-631 | Studio di `x/(x^2-1)`: scorrere tutte le voci, F1 GRAPH, IN, OUT, ORIG, POINT | curva, tre asintoti tratteggiati, flesso nell'origine | foto |
| HW-632 | Dal grafico dello studio F6 ▶GRAPH; EXIT, MENU › P | la funzione in una riga Y libera; il foglio com'era | foto |
| HW-633 | Leggibilità dei passaggi: titoli blu, note grigie, frazioni alte | tutto leggibile a luce normale e bassa | foto |
| HW-634 | F4 › steps dopo `x^2-5x+6=0` risolta con solve | i passaggi dell'ultima riga | foto |
| HW-635 | CATALOG (SHIFT 4): lettera `t`, F2 EXAMPLE, F1 INSERT | esempio calcolato; il comando nell'editor | esito |
| HW-636 | Matrice 2×2 dal menu MATRIX, le frecce fra le celle, `inverse` | matrice in 2D; condizione «con a≠…» in blu | foto |
| HW-637 | y′ scritto con l'apostrofo: `dsolve(y'=2y,0,3)` | y=3e²ˣ | esito |

## 3. Collegamenti (Pico Plus 2 W)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-638 | Graph: riga con A e B in memoria, OPTN › → CAS; EXIT | valori di A e B sostituiti e scritti nell'avviso; si torna alla lista di Graph | foto |
| HW-639 | Graph, OPTN › → CAS: STUDY | lo studio già calcolato | secondi |
| HW-640 | Equation: SIML 3×3, POLY di 2º grado, INEQ, SOLVER; OPTN › → CAS e passaggi | la stessa equazione; EXIT torna alla schermata di prima | esito |
| HW-641 | CAS › TABLE con Y1–Y3 già scritte; poi con tutte le 20 righe occupate | va in Y4; con le righe piene solo un messaggio | esito |
| HW-642 | ▶MAT in Mat A già usata: No, poi Sì; MAT▶ | chiede conferma; Run-Matrix mostra le stesse frazioni | foto |
| HW-643 | Conic Graphs e Geometry (retta, circonferenza, conica, f(x)) → CAS | l'equazione giusta, a coefficienti interi | foto |
| HW-644 | eActivity: striscia CAS con due calcoli, salvare, spegnere, riaprire; aprire un documento della v1.33.0 | la striscia ha il suo foglio, quello del menu non cambia; il documento vecchio è intatto | esito, log |
| HW-645 | Python: `import cas; print(cas.solve("x^2=2"))`; Program: `fx_cas` nei quattro linguaggi; AC durante un `int` lungo | stesso risultato del CAS; AC ferma lo script | secondi |
| HW-646 | Dopo HW-645, chat AI e 3D Graph | funzionano come prima | esito, log |

## 4. Sicurezza e versioni

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-647 | Examination: CAS dal menu, da Graph, Equation, Conic Graphs, Geometry | sempre bloccato; all'uscita il foglio di prima | esito |
| HW-648 | Aggiornare dalla v1.33.0 con un foglio del CAS e dati in tutte le modalità | tutto intatto | log |
| HW-649 | Tornare alla v1.33.0 con un foglio senza passaggi, poi con uno studio; ripassare alla v1.34.0 | senza passaggi il foglio si legge; con uno studio la v1.33.0 lo lascia da parte e la v1.34.0 lo ritrova | esito |
| HW-650 | Raspberry Pi Pico 2 W: v1.33.0 → v1.34.0 | identico (23 modalità); INFO 1.34.0 | foto |
