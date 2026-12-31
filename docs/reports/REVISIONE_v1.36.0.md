# Revisione completa — v1.36.0

Una riga per errore. Base: `main` = `4602f73` (v1.35.0, PR #21 unita). Le voci mancanti o diverse
rispetto alla guida 3.60 stanno nelle tabelle di [PARITA_v1.36.0.md](PARITA_v1.36.0.md).

**Gravità**: **alta** = dati persi, risultato falso o calcolatrice bloccata; **media** = risultato
sbagliato in un caso raro, funzione che non va, messaggio che porta fuori strada; **bassa** = aspetto,
lentezza, strumenti, documenti.

**Stato**: *corretto* (il test fallisce sulla v1.35.0 e passa ora), *solo su hardware*, *accettato*
(con il motivo), *sospetto* (non riprodotto).

## Punto di partenza (v1.35.0)

Build di riferimento nel worktree `/home/user/ref135` (`4602f73`, Pico SDK 2.2.0, GCC ARM 13.2.1).

| Prova | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest | 133/133 (`cas_reference_py` saltato senza SymPy, provato a parte) | 56/56 |
| Relay | 15/15 | — |
| Immagine | 10 637 644 B | 1 965 784 B |
| SHA-256 dell'UF2 | `22911d35…9e05867`, uguale a BUILD_STATUS | `bf4c746e…f2eb84ec`, uguale a BUILD_STATUS |

## Errori

| # | Gravità | File | Come si riproduce | Causa | Correzione | Test | Stato |
|---|---|---|---|---|---|---|---|
| R-01 (A1) | alta | `src/firmware.cpp`, `src/storage.cpp` | record integro che questa versione non legge (scritto da un firmware più recente); due modifiche | partiva vuoto e due salvataggi cancellavano tutti e due gli slot | si prova lo slot precedente; i salvataggi si sospendono con un avviso a ogni avvio; SYSTEM RESET li fa riprendere | `fixes_v1360_test` | corretto, sulle due schede |
| R-02 | bassa | `tools/picocalc_link.py` | `send FOGLIO.pccas` senza percorso | la cartella del CAS mancava dall'elenco (le altre cartelle vecchie erano già state corrette nella v1.31.0) | `.pccas` → `CAS`; una prova confronta l'elenco con `typed_files.cpp` | `test_picocalc_link.py` | corretto |
| R-03 | alta | `src/expression.cpp`, `src/firmware.cpp`, `board_pico.cpp` | Run-Matrix: `Σ(Σ(x,x,1,99999),y,1,99999)`, EXE: la calcolatrice non risponde più, nemmeno ad AC | nessuna domanda di arresto nel motore; la guida (2-28, 2-34, 2-35) dice che AC ferma il calcolo | il motore chiede di AC ogni 32 valutazioni di Σ, Π, ∫, d/dx, Solve, SolveN, FMin, FMax, Seq e del SOLVER; «Break» | `fixes_v1360_test` | corretto, sulle due schede; prontezza da misurare sulla scheda |
| R-04 (A6) | media | `src/equation.cpp` | SOLVER con `SolveN(…)`, `FMin(…)` o `FMax(…)` nell'equazione: Time Out dopo decine di secondi sul PC | ogni prova ne contava una, ma ne costa migliaia | contano per 100; e AC ferma (R-03) | `fixes_v1360_test` | corretto |
| R-05 | bassa | `src/apps/run_matrix_app.cpp` | cronologia piena (200 righe): ogni tasto costa 10 volte tanto; è il caso lento di `fuzz_eactivity` | a ogni tasto si rileggeva e si misurava tutta la cronologia | si tengono le altezze e si costruiscono solo le righe che si vedono | `run_matrix_test`, schermate uguali | corretto |
| R-06 | media | `src/stat_engine.cpp` | 1-VAR con frequenze decimali: Argument ERROR | regola scritta nella v1.18.0 senza la guida 3.60 (6-13) | frequenze decimali con la regola di 6-13; negative: Out of Domain | `statistics_test`, esempio di 6-13 | corretto |
| R-07 | bassa | `src/apps/stat_plot.cpp` | xyLine con frequenza 0 sul primo dato: una linea parte dall'angolo dello schermo | il punto di partenza non c'era ancora | si unisce solo a un punto già disegnato | `parity_v1360_test` | corretto |
| R-08 | alta | `src/stat_engine.cpp` | 1-VAR, Q1Q3 Type OnData con n multiplo di 4: dati 1 2 3 4 danno Q1 = 1.5 e Q3 = 3.5 invece di 1 e 3 | media di due dati anche dove la guida si ferma sul dato (6-14) | OnData prende il primo dato con frequenza cumulata almeno 1/4 e 3/4 | `statistics_test`, esempio di 6-14 | corretto |
| R-09 | media | `src/expression.cpp` | `2∠30×3∠45` in r∠θ: errore; `10 nCr 4` scritto come sulla calcolatrice: Syntax ERROR | ∠ aveva la priorità del prodotto; nPr e nCr solo come funzioni | priorità della guida (2-3) | `parity_v1360_test` C2-01, C2-04 | corretto, sulle due schede |
| R-10 | media | `src/expression.cpp`, `src/run_matrix.cpp` | Complex Mode Real: `ln(2i)` dà Non-Real ERROR invece di 0.693…+1.570…i | un argomento immaginario era rifiutato sempre (2-35, nota *1) | con `i` nell'espressione il conto è complesso; un argomento reale senza risultato reale resta un errore | `parity_v1360_test` C2-03 | corretto, sulle due schede |
| R-11 | alta | `src/expression.cpp` | modi a+bi e r∠θ: `³√(−8)` con ˣ√ dà −2 invece di 1+1.732…i | radice reale usata anche nei modi complessi (2-36) | radice principale; in Real resta −2 | `parity_v1360_test` C2-02 | corretto, sulle due schede; ³√ in a+bi da confermare su una fx-CG50 vera |
| R-12 | alta | `src/expression.cpp`, `src/run_matrix.cpp` | Input/Output Line: `2^3^2` dà 512 invece di 64 | la regola di Math valeva anche in Line (2-16) | in Line si legge da sinistra; in Math e nelle altre modalità 512 | `parity_v1360_test` C2-05 | corretto, sulle due schede |
| R-13 | bassa | `src/expression.cpp` | non riprodotto dalla calcolatrice: il conto numerico rifiuta prima oltre 100 001 termini | nella forma esatta di Σ e Π la differenza dei limiti era fatta tra interi a 64 bit e poteva traboccare | la distanza si calcola in virgola mobile | lettura del codice | sospetto, tolto per prudenza |
| R-14 | media | `src/expression.cpp` | `0^0` dà 1; Σ e Π con il primo limite maggiore dell'ultimo danno 0 e 1; ˣ√ con indice decimale: errore | regole diverse dalla guida (α-15, 2-34) | Math ERROR, Argument ERROR, indice qualsiasi diverso da 0 | `parity_v1360_test` C2-06…C2-08, `math_engine_test` | corretto, sulle due schede |
| R-15 | media | `src/geometry_measure.cpp`, `src/apps/geometry_app.cpp` | Geometry: triangolo sullo schermo, base portata a 120: si sposta un solo vertice e la figura diventa piatta | si applicava lo spostamento minimo anche alla prima misura (14-46) | la prima lunghezza ridimensiona tutto | `parity_v1360_test` C14-01 | corretto |
| R-16 | media | `src/eactivity.cpp` | eActivity: nel menu principale StatGraph1 è NPPlot; in una striscia Stat Graph nuova compare NPPlot, e cambiandolo in Hist cambia anche nel menu principale | la striscia portava solo le liste, non le impostazioni di Statistics (10-17, 10-19) | la striscia ha anche StatGraph, SET e SET UP; una striscia vecchia si apre come prima | `eactivity_test` | corretto |
| R-17 | alta | `src/workspace.cpp` | documento eActivity con una striscia Conics scritta da una versione tra 1.17.0 e 1.26.0, o Financial tra 1.17.0 e 1.27.0: «Data ERROR: dati della striscia danneggiati» | la versione dei dati non era nella striscia e si leggeva sempre con quella nuova | la dice il primo byte dei dati | `fixes_v1360_test` | corretto; i dati nel file non erano stati toccati |
| R-18 | bassa | `src/equation.cpp` | SOLVER: `x^2=3+)`: il cursore va sul terzo carattere invece che sulla parentesi | posizione contata nel secondo membro | si somma la lunghezza del primo membro | `fixes_v1360_test` | corretto, sulle due schede |
| R-19 | bassa | `src/expression.cpp` | `sin(1E−16)` in Rad dà 0 | ogni seno sotto 1E−15 diventava 0, non solo il residuo vicino ai multipli di π | si toglie il residuo solo oltre 1 radiante | `fixes_v1360_test` | corretto, sulle due schede |
| R-20 | alta | `src/expression.cpp` | modi a+bi e r∠θ: `tan(90)` dà 1.63E16 invece di Math ERROR; `sin(180)×1E20` dà 12246 invece di 0 | nei modi complessi si usava il seno complesso, senza i valori esatti | un angolo reale segue lo stesso calcolo in tutti i modi | `fixes_v1360_test` | corretto, sulle due schede |
| R-21 | alta | `src/expression.cpp` | a+bi: `√(i^(−2))` dà −i invece di i; `ln(1/(i×i))` dà −πi; `Arg(Conjg(−2))` dà −180 | lo zero con il segno meno sceglieva il lato sbagliato del taglio | i risultati escono con lo zero positivo | `fixes_v1360_test`; 54 000 casi casuali con mpmath | corretto, sulle due schede |
| R-22 | media | `src/expression.cpp` | a+bi: `ImP(e^(iπ))` dà 1.22E−16 e `√(e^(−iπ))` dà −i | residuo dell'esponenziale complesso | e^z e z^w senza il residuo dei multipli di π/2 | `fixes_v1360_test` | corretto, sulle due schede |
| R-23 | alta | `src/expression.cpp` | `∫(1/x,1,1E10)` dà 19.49 invece di 23.03; `∫(x^(−0.9),0,1)` 8.59 invece di 10; `∫(1/x,−1,2)` e `∫(tan(x),0,π/2)`, che divergono, danno un numero | ogni tratto si fermava dopo 18 dimezzamenti, senza dirlo | si divide il tratto con l'errore più grande, poi si prova una formula per gli estremi singolari; se la tolleranza non si raggiunge, Time Out (guida 2-32) | `fixes_v1360_test`, 35 integrali con mpmath | corretto, sulle due schede. Resta il caso della guida (2-33): un picco molto stretto in un intervallo largo |
| R-24 | media | `src/expression.cpp` | `d/dx(ln(x),1E−5)`: Non-Real ERROR; `d/dx(1/x,1E−3)`: Math ERROR | passo fisso di 1E−3 anche vicino a zero | se il passo non va si riprova con uno proporzionale a x | `fixes_v1360_test` | corretto, sulle due schede |
| R-25 | alta | `src/expression.cpp`, `src/equation.cpp` | `Solve(e^(−x),1)` dà 30, `Solve(1/x,1)` dà 1.76E13; `Solve(ln(x),3)`: Non-Real ERROR; SOLVER `1/x=1E−6` dà 999999.948 | bastava un residuo piccolo; un passo fuori dal dominio fermava tutto | conta solo un metodo di Newton che si ferma davvero; il passo fuori dominio si dimezza | `fixes_v1360_test` | corretto, sulle due schede |
| R-26 | alta | `src/equation.cpp`, `src/math_engine.cpp`, `src/solvers.cpp` | POLY: `6x²−5E−8x−2E−16=0` dà una radice doppia 4.17E−9 invece di 1.13E−8 e −2.95E−9; le radici 0.0004 e 0.0001 accanto a 50000 e 30000 diventano 0.00025 doppia; una radice tripla −3.5 dà −3.500009 | distanze confrontate con 1 e non con le radici | confronti relativi, raffinamento delle radici multiple, controllo del polinomio | `fixes_v1360_test`; 2 579 polinomi e sistemi con sympy e mpmath | corretto, sulle due schede |
| R-27 | alta | `src/stat_engine.cpp`, `src/math_engine.cpp`, `src/statistics.cpp` | regressioni con gli anni come X (2000…2011): CubicReg sul Raspberry Pi Pico 2 W dà a = −9.4E−6 invece di 3.3E−4; sulla Plus QuartReg ha tre cifre giuste | potenze quasi uguali | si calcola con X centrate e poi si torna alle potenze di x | `statistics_test`, `fixes_v1360_test` | corretto, sulle due schede |
| R-28 | alta | `src/graph_solve.cpp` | G-Solve › ROOT di `Y=e^(10x)−1`: cento radici false da −6.29 e la vera (0) persa; `Y=x⁴+1` con la finestra −1000…1000 ha una radice in 0; MAX di `e^(−x²)−0.5` si ferma su punti della coda; `(x−0.5)(x−0.501)` senza radici | lo zero toccato si riconosceva rispetto al valore più grande della finestra; l'arrotondamento di un tratto piatto sembrava pieno di massimi | confronto con i valori vicini e con il rumore; un massimo deve scendere davvero dai due lati; un minimo che cambia segno dà due radici | `graph_solve_test`; 50 funzioni con mpmath | corretto, sulle due schede |
| R-29 | alta | `src/program_vm.cpp` | Program C/C++/C#/Java: `unsigned v = 7; v << 30` dà 7516192768 invece di 3221225472; Java `1 << 40L` dà 1099511627776 invece di 256 | il tipo del risultato di uno spostamento era quello più largo fra i due operandi | il tipo è quello del solo operando a sinistra, promosso | `program_corpus` (`c/shifts`, `java/ShiftTypes`), uscite di gcc e javac | corretto |
| R-30 | alta | `src/program_compile_expr.cpp`, `src/program_compile_call.cpp` | Program C#: con `uint u`, `u % 15 + 1` non si compila; `uint.MaxValue + 1` dà 4294967296 invece di 0 | una costante intera non negativa vicino a un `uint` o `ulong` faceva passare il conto a `long` | la costante prende il tipo dell'altro operando, come nelle regole del linguaggio | `program_corpus` (`cs/UnsignedMix`), uscita di mcs | corretto |
| R-31 | bassa | `src/ui_kit.cpp`, `src/apps/system_app.cpp`, `conversion_plus_app.cpp`, testi di Geometry, CAS, System | un messaggio d'errore lungo più di tre righe perdeva la fine, un avviso più largo dello schermo pure; l'ultima riga delle valute copriva l'aiuto; in diagnostica una voce su più righe copriva la riga in fondo; titoli tagliati nella barra di stato | misure fisse | la finestra d'errore passa a quattro righe da 40, l'avviso va su due righe, spazi rivisti | `fixes_v1360_test` (`longMessages`); 312 000 tasti casuali nelle 26 modalità con il controllo dei testi | corretto, sulle due schede |
| R-32 | media | `src/exam_mode.cpp`, `src/apps/link_app.cpp`, `plus_services.cpp`, `src/exact.cpp` | Examination: c'era un tipo solo, e lasciava aprire Geometry, Picture Plot e 3D Graph, che nell'esame IB sono bloccate | la v1.31.0 seguiva la guida 3.00, che ha un esame solo | i quattro tipi della guida 3.60 (IB, UK, NL, Texas): ingresso, cornice, blocchi, luce al minimo; tabella in PARITA, appendice β | `parity_v1360_test` (`exams`), `link_v2_test` | corretto |
| R-33 | media | `src/apps/plus_services.cpp` | aprire ScreenRecv (schermo al PC), poi entrare in Examination: il PC continua a ricevere lo schermo durante l'esame | il servizio in sottofondo non si fermava entrando | si ferma all'ingresso | `link_flow_test` (`examStopsScreenReceive`) | corretto |
| R-34 | media | `src/conic.cpp` | Conic Graphs, G-Solve › Y-ICEPT di `R=2Acosθ` con A=14.551 (tangente all'asse): due intercette ±1E-8 invece di una; circonferenza con H=−1000, K=−0.81195, R=1000: «Not Found»; due intercette vicine (1 e 1.000001) contate come una | le intercette si calcolavano dalla forma generale, che perde cifre | si calcolano dal centro e dai semiassi | `fixes_v1360_test` (`conicIntercepts`); 390 curve a caso con il riferimento Python | corretto |

## Problemi già noti (CONTINUE.md §5)

| Problema | Ancora vero? | Esito |
|---|---|---|
| record illeggibile dopo un ritorno a un firmware vecchio (A1) | sì | corretto, R-01 |
| SOLVER con SolveN, FMin, FMax: Time Out dopo minuti (A6) | sì | corretto, R-04; AC ora ferma |
| HypergeoPD con argomenti grandi (A2) | no, dalla v1.32.0 | chiuso |
| risultati sotto 1E−99 in Run-Matrix (A3) | sì | accettato: la guida dà l'intervallo dei risultati (1-6, α-13) ma non dice che cosa mostra la calcolatrice; da confrontare con una fx-CG50 vera |
| screenshot 01–05 e 09–11 (A4) | sì | accettato: documentazione storica, nessuna guida li usa come riferimento |
| nessun collaudo (A5) | sì | solo su hardware: `docs/COLLAUDO_ESSENZIALE.md` |
| `fuzz_eactivity` lento per `RunMatrixApp::draw` | sì | corretto, R-05 |
| striscia Stat Graph senza gli StatGraph (v1.18.0) | sì | corretto, R-16 |
| cartelle vecchie in `tools/picocalc_link.py` | in parte: mancava solo `.pccas` | corretto, R-02 |
| build host con una modalità spenta | sì: 7 su 13 non si compilavano (Dyna Graph, eActivity, Program, Link, CAS, Picture Plot, Spreadsheet) | corretto: `tests/test_modes_off.sh` prova le 12 modalità una per volta. Spreadsheet no, accettato: Memory e Link ne salvano il foglio, Statistics e Picture Plot ne usano i dati; CMake lo dice |
| un firmware ≤ 1.16.0 non legge il record v12 | sì | accettato: è il ritorno a una versione vecchia; dalla 1.36.0 in poi i dati nuovi non si perdono (R-01) |
| ritorno a versioni vecchie che isolano le sezioni nuove (v1.19–v1.22) | sì | accettato: la sezione resta nel record e si ritrova tornando avanti |
| Sin e Logistic: altro minimo locale su dati mal condizionati | sì | accettato: la guida non descrive il metodo |
| record del Raspberry Pi Pico 2 W superato da molte chat | sì | accettato: avviso «Memoria flash piena» e dati di prima intatti |
| certificati TLS senza data (nessun RTC) | sì | accettato: la catena e il nome si controllano, la scadenza no; vedi punto 5 |
| `f_getfree` lento, settore singolo sulla microSD, scritture della flash che mascherano gli IRQ, ritardo di 16 ms della tastiera | sì | solo su hardware: servono misure |
| tempi, leggibilità, colori, Wi-Fi, TLS, USB, PSRAM, coroutine di Python sul Cortex-M33 | sì | solo su hardware |

## Risultati attesi cambiati

| Test | Prima | Ora | Fonte |
|---|---|---|---|
| `statistics_test`, `stat_reference.inc` | OnData: a 1/4 esatto la media di due dati | il dato | guida 3.60, 6-14 |
| `statistics_test` | frequenza 1.5 rifiutata | accettata; rifiutata una negativa | guida 3.60, 6-2 e 6-13 |
| `apps_init_test` | record illeggibile: si parte vuoti e si sovrascrive | avviso, salvataggi sospesi fino al RESET | R-01 |
| `math_engine_test` | `root(2.5,16)` rifiutata | 3.0314331330208 (mpmath); rifiutato l'indice 0 | guida 3.60, α-15 |
| `matrix_test` | `[[1+i]]` in Real: Non-Real ERROR | matrice complessa; `[[ln(−2)]]` resta un errore | guida 3.60, 2-35 |
| `calc_v112_test` | SolveN senza soluzioni: «Can't Solve!» | «No Solution» | guida 3.60, 2-28 |
| `statistics_flow_test` | CSV › LOAD apre subito i file | prima si sceglie LIST o FILE | guida 3.60, 3-19 |
| `cas_flow_b_test` | le strisce di Statistics della v1.33.0 si riscrivono con gli stessi byte | gli stessi dati, più la parte di Statistics | R-16 |
