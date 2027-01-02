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
| R-31 | bassa | `src/ui_kit.cpp`, `src/apps/system_app.cpp`, `conversion_plus_app.cpp`, testi di Geometry, CAS, System | un messaggio d'errore lungo più di tre righe perdeva la fine, un avviso più largo dello schermo pure; l'ultima riga delle valute copriva l'aiuto; in diagnostica una voce su più righe copriva la riga in fondo; titoli tagliati nella barra di stato; errori di sintassi con il titolo «ERROR» in Graph, Table, Equation, 3D Graph, Conic | misure fisse | la finestra d'errore passa a quattro righe da 40, l'avviso va su due righe, spazi rivisti | `fixes_v1360_test` (`longMessages`); 312 000 tasti casuali nelle 26 modalità con il controllo dei testi | corretto, sulle due schede |
| R-32 | media | `src/exam_mode.cpp`, `src/apps/link_app.cpp`, `plus_services.cpp`, `src/exact.cpp` | Examination: c'era un tipo solo, e lasciava aprire Geometry, Picture Plot e 3D Graph, che nell'esame IB sono bloccate | la v1.31.0 seguiva la guida 3.00, che ha un esame solo | i quattro tipi della guida 3.60 (IB, UK, NL, Texas): ingresso, cornice, blocchi, luce al minimo; tabella in PARITA, appendice β | `parity_v1360_test` (`exams`), `link_v2_test` | corretto |
| R-33 | media | `src/apps/plus_services.cpp` | aprire ScreenRecv (schermo al PC), poi entrare in Examination: il PC continua a ricevere lo schermo durante l'esame | il servizio in sottofondo non si fermava entrando | si ferma all'ingresso | `link_flow_test` (`examStopsScreenReceive`) | corretto |
| R-34 | media | `src/conic.cpp` | Conic Graphs, G-Solve › Y-ICEPT di `R=2Acosθ` con A=14.551 (tangente all'asse): due intercette ±1E-8 invece di una; circonferenza con H=−1000, K=−0.81195, R=1000: «Not Found»; due intercette vicine (1 e 1.000001) contate come una | le intercette si calcolavano dalla forma generale, che perde cifre | si calcolano dal centro e dai semiassi | `fixes_v1360_test` (`conicIntercepts`); 390 curve a caso con il riferimento Python | corretto |
| R-35 | alta | `src/app_manager.cpp`, `src/natural_editor.cpp`, `src/apps/eactivity_app.cpp`, `src/eactivity.cpp`, `src/file_store.cpp`, `src/python_port.cpp`, `src/apps/system_app.cpp`, funzioni `noexcept` che allocano | la memoria finisce a metà di un tasto: la calcolatrice si blocca (apertura di Recursion, Conic, System; cattura dello schermo; modello di matrice; avvio di Python; Auto Save di Spreadsheet) oppure, in eActivity, si perde la seconda metà di una riga divisa o il file salvato non si rilegge | eccezioni fuori dai punti che le raccolgono, funzioni dichiarate `noexcept` che allocano, modifiche in due tempi | un solo punto raccoglie tutto; una modalità che non si apre torna al menu; la memoria si prende prima di modificare; il cursore fuori posto si rimette | `oom_keys_test` (ogni allocazione fatta fallire, una alla volta, più tasti a caso); 13 800 guasti a caso nelle 26 modalità | corretto, sulle due schede |
| R-36 | media | `src/platform/pico/net_pico.cpp`, `fetch_pico.cpp`, `usb_pico.cpp` | non riproducibile sul PC (serve il Wi-Fi): letto nel codice. La memoria finisce mentre arriva una risposta: l'eccezione attraversa lwIP e mbedTLS, che sono in C. Una risposta DNS arrivata dopo AC valeva per la richiesta seguente. Cambiando solo la password del Wi-Fi restava in uso la vecchia | richiami da C senza raccolta delle eccezioni; nome dell'host non confrontato | richiami protetti, nome confrontato, password confrontata; il disco USB non resta con un puntatore vecchio | — (compila sulle due schede; HW-678) | **sospetto**, corretto per lettura, sulle due schede |
| R-37 | alta | `src/cas.cpp`, `src/cas_solve.cpp`, `src/cas_calculus.cpp` | CAS, equazioni con un parametro: `solve((x-a)/(x+2)=0,x)` dà x=a senza «con a≠−2»; `solve(√(x-a)=√(2x-1),x)` scrive «valida se √(1-2a)=√(1-2a)»; `solve(√(x+a)=x,x)` perde la soluzione per −1/4≤a<0; `x³−ax=0` scrive «reali per a≥0» anche per x=0; `solve(sin(x)=a,x)` scrive «a intero qualsiasi»; `sum(q^k,k,0,n)` senza «con q≠1» | le condizioni venivano dal testo del risultato, non dall'equazione nel punto trovato | condizioni calcolate sull'equazione, scritte accanto alla soluzione a cui si riferiscono | `cas_reference_test`, tipo A (36 equazioni per 4–9 valori del parametro); 1 040 a caso | corretto |
| R-38 | alta | `src/cas_verify.cpp` | CAS: `simplify(√(4a+1-2√(4a+1)+1))` dà √(4a+1)−1, negativo per −1/4<a<0 | il controllo numerico si fermava ai primi otto punti, nessuno in quel tratto | si provano anche i punti ai lati degli zeri di ciò che sta sotto una radice o in un valore assoluto | `cas_reference_test` | corretto |
| R-39 | alta | `src/cas_calculus.cpp` | CAS: `sum(1/k!,k,0,∞)` risponde «La serie non converge» (vale e); `limit(1/x!,x,∞)` dà «1/∞!» | Giac risponde «1/∞!», che passava per un numero diverso da zero | ∞!=∞ e un numero diviso ∞ è 0; il resto si rifiuta | `cas_reference_test` (14 somme), `cas_series_test` | corretto |
| R-40 | alta | `src/cas_calculus.cpp` | CAS: `int(abs(sin(x)),x,0,2π)` dà 0 (vale 4); `int(abs(ln(x)),x,1/2,2)` è negativo; `int(abs(x^3-x),x,-2,2)` dà 4 (vale 5) | sugli spigoli la quadratura di controllo non converge e il valore passava senza confronto, mentre la primitiva salta | l'integrale si divide dove un valore assoluto, un segno, un tratto o una parte intera cambia; il confronto si fa sempre | `cas_reference_test` (30 integrali), risultati di mpmath | corretto |
| R-41 | media | `src/cas_solve.cpp` | CAS: `solve(floor(x)=2,x)` elenca venti punti a caso (x≈2.05, 21/10…) invece di 2≤x<3 | la ricerca numerica prende i punti del suo passo | lo dice: «le soluzioni riempiono un intervallo» | `cas_c_test` | corretto |
| R-42 | alta | `relay/picocalc_relay/server.py` | relay con `--cert`: ci si collega e si resta zitti (`nc host 8443`): nessun altro è più servito, senza limite di tempo | l'inizio del TLS avveniva nel ciclo che accetta i collegamenti | avviene nel thread di quel cliente, con 20 s di tempo; anche una richiesta a metà si chiude (408) | `test_tls_with_certificate_verification`, `test_slow_client_is_dropped` | corretto |
| R-43 | media | `relay/picocalc_relay/server.py` | relay con `--verbose`: il testo delle domande e delle risposte finisce nel log, contro ciò che dice la documentazione | il livello DEBUG valeva anche per le librerie di Anthropic e OpenAI, che scrivono le richieste intere | `--verbose` vale solo per il relay | `test_verbose_never_logs_contents_or_keys` | corretto |
| R-44 | bassa | `relay/picocalc_relay/server.py` | relay: una cronologia lunga con elementi che non sono oggetti dà 500 invece di 400 | manca un controllo | controllo | `test_malformed_history` | corretto |
| R-45 | alta | `src/expression.cpp`, `include/cas_expr.hpp`, `src/cas*.cpp` | Run-Matrix (e Graph, Table, Spreadsheet, file `.pcgraph`…): 30 parentesi aperte e un numero, EXE. Il limite dichiarato è di 32 livelli, ma ogni livello chiede 1 112 B di pila: 35,6 KB su 32. Nel CAS `√(1+√(1+…` con 30 livelli arriva a 45,7 KB su 48 senza che il controllo se ne accorga | l'analizzatore aveva una funzione per ogni priorità e teneva errori e testi nella cornice; le funzioni nostre del CAS non guardavano la pila | un ciclo solo per gli operatori, il resto in funzioni a parte: circa 450 B per livello (14 KB in tutto); il CAS guarda la pila anche nelle sue funzioni, con 8 KB di riserva. Alberi ed errori identici in 960 000 analisi casuali | `fixes_v1360_test` (`nestedParentheses`); misure su ARM con qemu | corretto, sulle due schede; da provare sulla scheda (COLLAUDO, prova 10) |
| R-46 | alta | `src/program_project.cpp`, `src/program_compile*.cpp`, `src/program_vm.cpp`, `src/program_lib_java*.cpp`, `src/program_regex.cpp` | Program: `r=a+a+…` con 13 termini, un testo Java con 6 pezzi, 15 parentesi, 15 `f(f(…`: la compilazione supera i 32 KB della pila principale e la calcolatrice si blocca. Dei nostri 88 programmi di prova 14 ne chiedono più di 27 KB. In esecuzione, `toString()` di 70 liste una dentro l'altra supera i 48 KB | si compilava sulla pila principale, con un limite di livelli (256) che non dice quanta pila serve | si compila su una pila di 768 KB nella PSRAM (48 KB senza PSRAM) e ogni funzione che scende guarda quanta ne resta: «Stack ERROR» o «Nesting ERROR» invece del blocco | `fixes_v1360_test` (`compileStack`, `nestedValues`); misure su ARM con qemu | corretto; tempi e PSRAM da provare sulla scheda (COLLAUDO, prova 11) |
| R-47 | media | `src/program_lex.cpp` | Program C#: un file con molte direttive in un ramo `#if` spento fa cadere la compilazione; `#error` in un ramo spento la ferma | due funzioni si chiamavano a vicenda, un livello per direttiva; l'errore si dava prima di guardare il ramo | un ciclo; nel ramo spento `#error` non conta (uscita di mcs) | `fixes_v1360_test` (`inactiveBranch`) | corretto |
| R-48 | bassa | `src/lib_manager.cpp`, `src/code_store.cpp` | copiare o cancellare in Program una cartella con più di cento cartelle una dentro l'altra, preparata sul PC: circa 30 KB di pila | nessun limite di profondità | al più 32 livelli, poi un errore | `fixes_v1360_test` (`deepFolders`) | corretto |
| R-49 | alta | `src/expression.cpp` | Run-Matrix, Graph, Equation, CAS: `log25` → 2.3219 (log₂5), `ln20` → 0, `ln25` → 3.4657, `log100` → Math ERROR, `sin12.5` → Syntax ERROR, `ln1E3` secondo la variabile E; Spreadsheet: `=sin12` → 0.909 (sin 1·2), `=2sin30` → 0, `=det(MatAB1)` con la variabile B al posto della cella B1 | `log2`, `log10`, `ln2`, `ln10`, `sqrt2` erano nomi, presi prima del numero; una cifra dentro una parola si leggeva senza decimali né esponente, nel foglio una per una | un nome che è una funzione più cifre vale solo davanti a «(»; un numero attaccato si legge come tutti gli altri. `log 1.23` è l'esempio della guida (2-16) | `fixes_v1360_test` (`attachedNumbers`), `cas_c_test` | corretto, sulle due schede |
| R-50 | alta | `src/expression.cpp`, `src/natural_editor.cpp` | `X` e poi Mat A dal menu: il prodotto X·M·A·t·A; `Mat A Mat B`: Mat A per quattro variabili; `A sin(0.5)` → arcoseno; `cos H` → coseno iperbolico; `A Int÷ 2` → Syntax ERROR | l'editor toglie gli spazi e le parole attaccate si leggevano come un altro nome o come lettere | Mat, Vct, List e Int÷ si riconoscono anche dopo una lettera; le maiuscole distinguono `Asin` (A × sin) da `asin` | `fixes_v1360_test` (`attachedWords`) | corretto, sulle due schede |
| R-51 | alta | `src/natural_editor.cpp`, `include/expression_ast.hpp`, `src/expression.cpp` | in Math, a tasti, con X = 2: `x(x+1)²` → 36, non 18; `ln3²` → (ln 3)²; `2E3²` → 2·E·9; `½x` dopo sin → sin(½)·x; 6/2 frazione e poi `!` → 6/(2!); da Math a Line `x²3` → `x^23`; aprendo in Math `x^2sin(x)` → `x^(2sin)(x)`; `sin 2(3)` → sin 6 | la base di ² prendeva ogni lettera davanti alla parentesi; il testo interno legava la potenza alla funzione; l'importazione non fermava l'esponente dove lo ferma il parser; la moltiplicazione davanti a «(» era prima delle funzioni (guida, 2-3) | base, testo interno, conversione in riga e importazione seguono le priorità della guida; confronto a tasti con 200 000 righe a caso | `fixes_v1360_test` (`typedPowers`), `cas_c_test` | corretto, sulle due schede |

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
| pila del CAS: 44 604 B su 49 152 (punto 4) | sì, ed era peggio: vedi R-45 | corretto; con il limite spostato in ogni punto dei calcoli si va oltre il controllo di 4,2 KB al più, e la riserva è di 8 KB; `tools/recursion_check.py` controlla che nessuna ricorsione del firmware sia senza limite |
| tempi, leggibilità, colori, Wi-Fi, TLS, USB, PSRAM, coroutine di Python sul Cortex-M33 | sì | solo su hardware |

## Risultati attesi cambiati

| Test | Prima | Ora | Fonte |
|---|---|---|---|
| `statistics_test`, `stat_reference.inc` | OnData: a 1/4 esatto la media di due dati | il dato | guida 3.60, 6-14 |
| `statistics_test` | frequenza 1.5 rifiutata | accettata; rifiutata una negativa | guida 3.60, 6-2 e 6-13 |
| `apps_init_test` | record illeggibile: si parte vuoti e si sovrascrive | avviso, salvataggi sospesi fino al RESET | R-01 |
| `physical_constants_test` | `ln2`, `ln10`, `sqrt2`: un nome solo | la funzione e il suo numero, con lo stesso valore | R-49; guida 3.60, 2-16 |
| `math_engine_test` | `root(2.5,16)` rifiutata | 3.0314331330208 (mpmath); rifiutato l'indice 0 | guida 3.60, α-15 |
| `matrix_test` | `[[1+i]]` in Real: Non-Real ERROR | matrice complessa; `[[ln(−2)]]` resta un errore | guida 3.60, 2-35 |
| `calc_v112_test` | SolveN senza soluzioni: «Can't Solve!» | «No Solution» | guida 3.60, 2-28 |
| `statistics_flow_test` | CSV › LOAD apre subito i file | prima si sceglie LIST o FILE | guida 3.60, 3-19 |
| `cas_flow_b_test` | le strisce di Statistics della v1.33.0 si riscrivono con gli stessi byte | gli stessi dati, più la parte di Statistics | R-16 |
| `cas_series_test` | «termine generale» di k!: criterio dell'ordine di grandezza | «il termine generale tende a +∞» | il limite di k! ora è noto (R-39), e il primo criterio dell'elenco documentato decide |
| `link_v2_test`, `workspace_v115_test`, `cas_flow_b_test` | un tipo di Examination, con Geometry, Picture Plot e 3D Graph aperte | i quattro tipi, con i blocchi di ognuno | guida 3.60, β-1 |

## Correzioni che valgono anche per il Raspberry Pi Pico 2 W

Nessuna funzione nuova: sono errori del codice comune. L'immagine passa da 1 965 784 a 1 991 932 B, con un
limite di 2 064 384.

- **Dati**: R-01 (record di un'altra versione), R-35 (memoria finita a metà di un tasto).
- **Blocchi**: R-03 (AC ferma i calcoli lunghi), R-04, R-45 (tante parentesi).
- **Risultati**: R-49, R-50, R-51 (ciò che si scrive e ciò che si calcola), R-09…R-12, R-14 (regole della guida),
  R-18…R-28 (calcoli), R-27 (regressioni).
- **Aspetto e rete**: R-05, R-31; R-36 (letta nel codice, da provare con il Wi-Fi).

## Che cosa è stato controllato e che cosa no

Confronti fatti in questa revisione, oltre alle prove automatiche. «Diversi» conta le differenze rimaste
dopo le correzioni, escluse quelle dichiarate.

| Modalità | Casi a confronto | Riferimento | Diversi |
|---|---|---|---|
| Run-Matrix | 200 000 righe scritte a tasti e confrontate con il testo; 44 000 reali, 54 000 complessi, 12 000 tra matrici, liste e Base-N, 33 000 numeri mostrati; 35 integrali; derivate, Σ, Solve | mpmath, SymPy, Python | 0; resta il picco stretto in ∫ (guida, 2-32) |
| Statistics | regressioni, test e intervalli su dati piccoli, enormi, uguali, vicini | SciPy, statsmodels, mpmath | 0; sotto 1E−300 il risultato è 0 |
| Distribution | 2 100 | mpmath, SciPy | 0 |
| eActivity | gli stessi motori delle altre modalità; strisce nelle prove automatiche | — | 0 |
| Spreadsheet | 62 471 celle e comandi con dati nuovi | riferimento in Python | 0 |
| Graph, Table, Dyna Graph | 50 funzioni in G-Solve; i valori sono quelli di Run-Matrix | mpmath | 0 |
| Recursion | tabelle e ragnatele rigenerate con dati nuovi | riferimento in Python | 0 |
| Conic Graphs | 390 curve | riferimento in Python | 0 |
| Equation | 2 579 polinomi e sistemi; 40 casi del SOLVER | SymPy, mpmath | 0 |
| Program | 613 programmi a caso in C, C++ e Java, altri in C#, 88 del corpus | gcc, g++, mcs e Mono, javac | 0; Mono diverge da .NET oltre la quindicesima cifra |
| Financial | 6 000 | Python con mpmath | 0 |
| Geometry | 18 594 misure (punti notevoli, raggi, angoli, aree) | mpmath | 0 |
| 3D Graph | 1 200 intersezioni di rette e piani, anche paralleli e coincidenti | mpmath | 0 |
| Picture Plot | regressioni di Statistics; riferimento già nelle prove | Python | 0 |
| Python | 12 400 espressioni | CPython | solo le differenze dichiarate di MicroPython |
| CAS | 204 esercizi nuovi nelle prove, più circa 7 200 comandi a caso e 170 letti uno per uno | SymPy, mpmath | 0 |
| Conversion | 518 unità | pint, il resto letto a mano | 0 |
| Memory, System, Link, AI Chat, Symbols | nessun calcolo: flussi dai tasti, protocollo, file | — | — |

**Interfaccia e stato**: 78 esplorazioni con 4 000 tasti a caso ciascuna in tutte le modalità, con la ricerca
di testi tagliati o sovrapposti; 13 800 allocazioni fatte fallire a caso; 52 giri con la microSD tolta, piena
o con file rovinati; ogni documento delle versioni vecchie presente nelle prove si apre ancora.

**Pila**: `tools/recursion_check.py` ha guardato il grafo delle chiamate di 219 sorgenti (19 000 funzioni):
140 ricorsioni, tutte con un limite. Restano fuori le chiamate attraverso puntatori a funzione e il codice
di Giac, che guarda la pila a ogni allocazione. Su ARM (qemu) la pila principale arriva a 19 KB su 32 con le
espressioni più annidate, quella del CAS si ferma al più 4,2 KB oltre il controllo, che ne lascia 8.

**Sicurezza**

| Che cosa | Prova | Esito |
|---|---|---|
| percorsi di Program, Python e delle librerie | `..`, nomi assoluti, nomi lunghi, archivi con percorsi falsi | non si esce da `PICOCALC` |
| Program e Python | cicli senza fine, memoria e ricorsione senza limite, liste dentro liste | AC, «Memory ERROR» o «Nesting ERROR»; R-46, R-47, R-48 |
| file rovinati | ogni formato, fuzzing | un messaggio; i dati di prima restano |
| librerie scaricate | impronta SHA-256, risposta tagliata, certificato sbagliato | rifiutate |
| USB e Link | trame false, lunghezze sbagliate, cavo staccato | rifiutate |
| Wi-Fi e TLS | nome e catena del certificato controllati; risposta DNS non richiesta | R-36, solo letto |
| relay | cliente muto, richieste sbagliate, testo delle domande nel log | R-42, R-43, R-44 |
| chiavi e token | cercati in schermate, file, catture, backup, log e diagnostica | mai presenti |

**Non controllato**: tutto ciò che si vede solo sulla PicoCalc (tempi, colori, tastiera, batteria, PSRAM,
microSD, USB, Wi-Fi e TLS veri); il confronto con una fx-CG50 vera; le chiamate vere ad Anthropic e OpenAI.

## Sospetti

- `MOD` con un numero negativo: segue la guida, ma l'esempio non chiarisce il segno.
- ˣ√ con indice dispari di un negativo nei modi complessi: radice principale (R-11), da confrontare.
- R-13 e R-36: corretti per prudenza, mai riprodotti.
- `sin(30)²`: qui vale (sin 30)², perché le funzioni si scrivono con la loro parentesi. Presa alla lettera, la
  tabella delle priorità della guida (2-3) darebbe sin(30²): da confrontare con una fx-CG50 vera.

## Proposte, non fatte

GraphApp su `GraphPictures` e la traduzione completa in inglese: motivo, costo e consiglio in
[ROADMAP](../ROADMAP.md), §3.
