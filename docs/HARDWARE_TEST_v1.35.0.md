# Collaudo su PicoCalc fisica — v1.35.0 (CAS completo)

Questa procedura verifica sul dispositivo la v1.35.0
([reports/SVILUPPO_v1.35.0.md](reports/SVILUPPO_v1.35.0.md)): correzioni e parte universitaria del
**CAS** sulla **Pimoroni Pico Plus 2 W**. Il **Raspberry Pi Pico 2 W** non cambia, salvo la
versione. **Nessuna voce è stata provata su hardware.** Riportare per ogni prova l'esito (OK / KO /
non eseguita), le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-650** restano valide; i tempi mai misurati di HW-607 e HW-626…HW-630 si
raccolgono con HW-651. Prove aggiuntive: **HW-651…HW-675**.

## 0. Preparazione

1. UF2 della `v1.35.0` e della `v1.34.0` per le due schede, controllati con
   `sha256sum -c SHA256SUMS` o compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Copia di sicurezza della microSD sul PC.
3. Log USB dall'accensione (righe `[mem]`, `[fault]`, `[DIAG]`).

## 1. Tempi e pila (Pico Plus 2 W) — la misura più importante

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-651 | SYSTEM › DIAG › F3 CAS, fino a «Pila» | X1…X30 (motore) e N1…N15 (comandi interi della v1.35.0) senza FAIL; pila sotto 48 KB, memoria sotto 1 MB | **tutte le righe `[DIAG]`**, con i millisecondi |
| HW-652 | `study(sin(x)/x)`, `study(e^(-x)*sin(x))`, `study(x^3-k*x,x)` | gli studi del §2 | **secondi** di ognuno |
| HW-653 | `steps(dsolve(y'+y=x*y^2))`, `steps(dsolve(y''+y=tan(x)))`, `dsolve(y'=(x^2+y^2)/(x*y),1,2)` | passaggi e soluzioni | secondi |
| HW-654 | `inverse` e `eigenvec` di una matrice 4×4 di interi; `system(x^2+y^2+z^2=14,x+y+z=6,x*y*z=6)` | un risultato o un messaggio | secondi |
| HW-655 | `ftransf(1/(x^2+1))`, `fourier(e^x)`, `limit2(x^2*y/(x^2+y^2),x,y,0,0)` | un risultato | secondi: il controllo numerico è la parte lunga |
| HW-656 | AC durante `study(x^2+10*sin(x))`, `steps(dsolve(y''+y=tan(x)))` e `ftransf(1/(x^2+1))`, cinque volte ciascuno in momenti diversi; poi `2+3` | «Break»; il foglio non cambia; 5 | tempo più lungo tra AC e «Break» |
| HW-657 | SYSTEM › DIAG dopo le prove sopra | nessun `[fault]` | righe `[DIAG]` |

## 2. Correzioni

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-658 | `laplce(sin(t))`, `grd(x)`, `a(x+1)`, `xy` | due errori con il comando simile, nome evidenziato; due prodotti | foto |
| HW-659 | `study(x+abs(x-1))` e F1 GRAPH | costante per x≤1, minimo 1, punto angoloso in x=1; spigolo nel grafico | foto |
| HW-660 | `study(x^3-k*x)` senza la variabile | chiede la variabile; con x i casi k>0 e k≤0 | foto |
| HW-661 | `system(x^2-4>0,x-3<0)`, `solve(a*x>1,x)` | x<−2 o 2<x<3; tre casi | foto |

## 3. Università

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-662 | Le quattro equazioni differenziali di [CAS.md](CAS.md): omogenea, Bernoulli, Eulero, tan x | come nella guida, con «anche y=0» | foto |
| HW-663 | Menu MATRIX: `eigenvec`, `diagonal` con una matrice scritta nel modello 2×2 | autovettori con le molteplicità, o perché non si può | foto |
| HW-664 | Menu MULTI: `gradient`, `critical`, `int2` | risultati leggibili, vettori in riga | foto |
| HW-665 | Menu SERIES: `converge`, `radius`, `fourier`, `laplace`, `ilaplace` | criterio usato in blu; Σ leggibile | foto |
| HW-666 | Un risultato più largo dello schermo (`dsolve(y''+y=tan(x))`): ◀ ▶ | scorre fino in fondo | esito |
| HW-667 | CATALOG: lettera `l`, scorrere, F2 EXAMPLE su `lapsolve` | esempio calcolato | esito |

## 4. Collegamenti, sicurezza, versioni

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-668 | Python: `import cas; print(cas.laplace("sin(t)"), cas.converge("1/k^2"))` | 1/(s^2+1) e la frase con il carattere | secondi |
| HW-669 | Program: `fx_cas("gradient(x^2*y)")` nei quattro linguaggi | [[2*x*y,x^2]] | esito |
| HW-670 | eActivity: striscia CAS con `steps(laplace(t*sin(t)))`, salvare, spegnere, riaprire | la striscia com'era | esito, log |
| HW-671 | Examination: CAS dal menu, da Graph, Python e Program | sempre bloccato; all'uscita il foglio di prima | esito |
| HW-672 | Aggiornare dalla v1.34.0 con un foglio che ha studi, passaggi e un `.pccas` | tutto uguale, riga per riga | log |
| HW-673 | Tornare alla v1.34.0 con un foglio della v1.35.0 e ripassare alla v1.35.0 | la v1.34.0 lo mostra (non sa ricalcolare i comandi nuovi) | esito |
| HW-674 | Dopo un'ora di uso del CAS: chat AI, 3D Graph, salvataggio | funzionano come prima | log |
| HW-675 | Raspberry Pi Pico 2 W: v1.34.0 → v1.35.0 | identico (23 modalità); INFO 1.35.0 | foto |
