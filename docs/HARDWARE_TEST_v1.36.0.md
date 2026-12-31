# Collaudo su PicoCalc fisica — v1.36.0 (revisione completa)

Chi comincia da qui faccia prima [COLLAUDO_ESSENZIALE.md](COLLAUDO_ESSENZIALE.md): sono le 20 prove che
dicono se la calcolatrice funziona. Questa procedura aggiunge ciò che è cambiato nella v1.36.0
([REVISIONE](reports/REVISIONE_v1.36.0.md)). **Nessuna voce è stata provata su hardware.**

Per ogni prova: esito (OK, KO, non eseguita), righe di log richieste e, dove indicato, foto o tempi. Le prove
**HW-01…HW-675** delle versioni precedenti restano valide. Prove aggiuntive: **HW-676…HW-695**, sulla Pimoroni
Pico Plus 2 W salvo dove indicato.

## 0. Preparazione

1. UF2 della `v1.36.0` e della `v1.35.0` per le due schede, controllati con `sha256sum -c SHA256SUMS`.
2. Copia della microSD sul PC.
3. Log USB dall'accensione (righe `[mem]`, `[fault]`, `[DIAG]`).

## 1. Pila e blocchi (prima di tutto)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-676 | Tutte e due le schede: Run-Matrix, 31 parentesi aperte e `1`, EXE; poi 31 volte `√(1+` e `1`; poi in Graph come Y1 | 1; un numero; la curva | nessun `[fault]`; righe `[mem]` |
| HW-677 | Program: `Collaudo.java`; una somma di 100 termini in C; `toString()` di 100 liste una dentro l'altra | uscita giusta; giusta; «Nesting ERROR» | **secondi** tra RUN e la prima uscita |
| HW-678 | Wi-Fi: cambiare solo la password sbagliata in quella giusta e riprovare; AC durante una richiesta e subito un'altra; dieci domande di fila | si collega; risponde alla domanda giusta; nessun riavvio | log |
| HW-679 | CAS: `diff(` con 28 volte `√(1+`, `study(x^3-3*a*x+1,x)`, SYSTEM › DIAG › CAS | risultato o «Stack ERROR» | riga «Pila» |
| HW-680 | AC durante `Σ(Σ(x,x,1,99999),y,1,99999)`, `∫(sin(x²),0,1000)`, `SolveN(sin(1/x),x,0.001,1)` e il SOLVER con FMin | «Break» | tempo più lungo |

## 2. Dati

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-681 | Aggiornare dalla v1.35.0 con dati in ogni modalità | tutto come prima | log |
| HW-682 | Tornare alla v1.35.0, spegnere e riaccendere due volte, ripassare alla v1.36.0 | dati uguali; se la v1.35.0 non legge qualcosa lo ritrova la v1.36.0 | log |
| HW-683 | Con la v1.36.0: installare una versione successiva, quando ci sarà, salvare e tornare indietro | avviso, salvataggi sospesi, dati intatti | foto |
| HW-684 | Riempire la memoria (foglio grande, foto di sfondo, 3D) e usare eActivity, Recursion, Python, cattura | «Memory ERROR» e si va avanti; nessuna riga persa | foto |
| HW-685 | Togliere la microSD durante il salvataggio di un `.pceact` | file vecchio o nuovo, mai a metà | elenco dei file |

## 3. Risultati

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-686 | Line: `2^3^2`. Math: `2∠30×3∠45` in r∠θ, `10 nCr 4`, `∫(1/x,1,1E10)` | 64; 6∠75; 210; 23.02585093 | esito, secondi dell'integrale |
| HW-687 | Le stesse di HW-686 e `³ˣ√(−8)` in a+bi su una fx-CG50 | uguali | foto delle due |
| HW-688 | Statistics: 1-VAR di 1 2 3 4 con OnData; CubicReg con gli anni 2000–2011 | Q1 = 1, Q3 = 3; coefficienti come sul PC | foto |
| HW-689 | Statistics: grafico di un test, F1 e F2; Hist e Pie con colori diversi per le parti; ANOVA con Save Res | valori, colori, una lista per colonna | foto |
| HW-690 | Raspberry Pi Pico 2 W: HW-676, HW-680, HW-686, poi tutte le modalità una volta | come sulla Plus, dove la modalità c'è | log |

## 4. Examination

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-691 | EXAM › ENTER con F1, F2, F3, F4 (uno per volta, uscendo con il PC) | cornice verde, magenta, gialla, ciano; lettere IB, UK, NL, TX | foto: i colori si distinguono? |
| HW-692 | In ogni tipo: Geometry, Picture Plot, 3D Graph, `CrossP(`; in Texas anche `Y>` in Graph | bloccati come in [LINK.md](LINK.md#examination) | esito |
| HW-693 | Non toccare i tasti per un minuto; poi Alt e `-` | luce al minimo, mai spenta; tempo e versione | foto |

## 5. Relay

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-694 | Relay con `--verbose` e una domanda dalla PicoCalc | nel log non c'è il testo né una chiave | log |
| HW-695 | Mentre un altro computer tiene aperta una connessione muta (`nc host 8443`), una domanda dalla PicoCalc | risposta normale | secondi |

## Esito

| Voce | Valore |
|---|---|
| Data, modulo, revisione della scheda | |
| Prove OK / KO / non eseguite | |
| Tempi (HW-677, HW-680, HW-686) | |
