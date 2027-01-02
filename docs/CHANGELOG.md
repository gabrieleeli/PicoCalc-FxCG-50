# Changelog

## v1.36.0 — revisione completa

Base: `main` = `4602f73` (v1.35.0, PR #21). Nessuna modalità nuova. Errori, uno per riga:
[reports/REVISIONE_v1.36.0.md](reports/REVISIONE_v1.36.0.md) (R-01…R-51); confronto con la guida 3.60:
[reports/PARITA_v1.36.0.md](reports/PARITA_v1.36.0.md); rapporto:
[reports/SVILUPPO_v1.36.0.md](reports/SVILUPPO_v1.36.0.md). **Nessuna prova su hardware fisico**: si comincia da
[COLLAUDO_ESSENZIALE.md](COLLAUDO_ESSENZIALE.md), poi [HARDWARE_TEST_v1.36.0.md](HARDWARE_TEST_v1.36.0.md)
(HW-676…HW-695).

### Corretto, sulle due schede
- **Dati persi**: un record scritto da una versione più nuova non si sovrascrive più, i salvataggi si sospendono
  e un avviso lo dice; se la memoria finisce a metà di un tasto la calcolatrice non si blocca e nessun
  documento resta a metà.
- **Blocchi**: 20 o più parentesi annidate finivano la pila della scheda; AC ferma Σ, Π, ∫, d/dx, Solve, SolveN,
  FMin, FMax, Seq e il SOLVER.
- **Ciò che si scrive è ciò che si calcola**: `x(x+1)²` valeva (x(x+1))², `ln3²` (ln 3)², `log25` log₂5, `ln20`
  zero, `2E3²` un altro numero; `X Mat A` e `A sin(x)` si leggevano come altri nomi; `sin12.5` era un errore.
  Davanti a una parentesi la moltiplicazione sottintesa viene dopo la funzione, come nella guida: `sin 2(3)` è
  sin(2)·3.
- **Risultati falsi**: `³ˣ√`, `∠` e `nCr` con le priorità della guida, `2^3^2` in Line, `tan(90)` e `Arg` nei modi
  complessi, ∫ con estremi singolari o intervalli enormi, `Solve` che si fermava su un residuo piccolo, radici
  vicine o multiple di POLY, regressioni con gli anni come X, radici false in G-Solve.

### Corretto, solo Pimoroni Pico Plus 2 W
- **Program**: compilare una somma di 13 termini o un testo di 6 pezzi finiva la pila della scheda; tipo del
  risultato di `<<` e `>>`; `uint` con una costante in C#; rami `#if` spenti di C#.
- **CAS**: condizioni sulle soluzioni con un parametro, integrali di valori assoluti e parti intere, somme con i
  fattoriali, `simplify` di radici.
- **Spreadsheet**: un numero attaccato a una funzione si leggeva cifra per cifra (`=sin12` era sin 2).
- **Statistics**: quartili OnData come nella guida, frequenze decimali. **Conic Graphs**: intercette vicine o
  tangenti. **eActivity**: strisce Conics e Financial delle versioni 1.17.0–1.27.0.
- **Relay**: un cliente muto non blocca gli altri; `--verbose` non scrive più le conversazioni.

### Aggiunto per la parità con la guida 3.60 (solo Plus)
- **Examination**: i quattro tipi IB, UK, NL e Texas, con i loro blocchi.
- **Statistics**: colori delle parti dei grafici, Color Link per tipo, Y-CAL sulle regressioni, puntatore e p sul
  grafico dei test, TRACE sull'interazione, ▶MAT, ANOVA con una lista per colonna.
- **Run-Matrix**: comandi TEST, StdDev_σ e Variance_σ², Lower e Upper nelle distribuzioni discrete.
- **List**: più valori in una cella, FORMAT, `List n[0]`, CSV su una lista o su tutto il file.
- **Geometry**: la prima lunghezza ridimensiona tutta la figura, Area Calc con le formule.

### Cambiato
- In Examination Geometry, Picture Plot e 3D Graph sono bloccate (fino alla v1.35.0 si aprivano).
- La sezione `0x0101` e i `.pcsheet` passano alla versione nuova solo se usano i colori nuovi; la sezione `0x0005`
  c'è solo per un esame diverso da IB. Record e file vecchi si aprono come prima.
- README, CONTINUE, ROADMAP e TESTING riscritti; le copie di prima sono in `docs/archive`.

## v1.35.0 — CAS completo

Base: `main` = `7418488` (v1.34.0, PR #20). Funzioni nuove **solo sulla Pimoroni Pico Plus 2 W**;
il **Raspberry Pi Pico 2 W** è identico salvo la versione. Analisi e voci:
[reports/ANALISI_FONTI_v1.35.0.md](reports/ANALISI_FONTI_v1.35.0.md) (CA-67…CA-96); rapporto:
[reports/SVILUPPO_v1.35.0.md](reports/SVILUPPO_v1.35.0.md); guida: [CAS.md](CAS.md). **Nessuna
prova su hardware fisico**, tempi compresi: procedura
[HARDWARE_TEST_v1.35.0.md](HARDWARE_TEST_v1.35.0.md) (HW-651…HW-675).

### Corretto (solo Pimoroni Pico Plus 2 W)
- Un nome sconosciuto di 3 o più lettere attaccato a «(» è un errore, con il comando simile;
  prima `laplace(sin(x))` dava `e*a^2*c*l^2*p*sin(x)`.
- **STUDY**: valori assoluti e tratti (tratti costanti, punti angolosi, cuspidi), un parametro con
  i casi, funzioni miste (e⁻ˣ·sin x esatta, sin x/x con segno esatto e il resto ≈ in un intervallo
  dichiarato).
- `system` con disequazioni; `solve` di disequazioni di 1º e 2º grado con un parametro, con i casi.
- Errori della v1.34.0 trovati per strada: soluzioni perse o false in `solve(√(x−k)=0)`,
  `solve(sign(x−1)·x²=0)`, `solve((x−1)³=0)`, `system(x²y=1,xy²=1)`, limiti di funzioni che
  oscillano, soluzioni perse di `y'=e^(x−y)`, dominio di una funzione a tratti, segno di un
  determinante con lettere (rifiutato dal controllo).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **STEPS** per prodotto di matrici, det, inverse, rank, simplify, domain, dsolve, sistemi non
  lineari e di disequazioni, e per i comandi nuovi.
- **dsolve**: omogenee, Bernoulli, esatte, Eulero, variazione delle costanti, sistemi 2×2.
- **MATRIX**: rref, kernel, image, charpoly, eigenvec, diagonal, dot, cross, norm, angle, proj;
  sistemi lineari con un parametro.
- **MULTI**: gradient, hessian, jacobian, diverg, curl, tangent, limit2, critical, lagrange, int2,
  int3; sistemi polinomiali con 3 o più equazioni.
- **SERIES**: converge, radius, fourier, laplace, ilaplace, lapsolve, ftransf; `sum` di serie di
  potenze con l'intervallo.
- CATALOG, Python (`cas.laplace`…), Program (`fx_cas("laplace(…)")`), strisce di eActivity.
- SYSTEM › DIAG › CAS: anche i tempi di quindici comandi interi (N1…N15).

### Cambiato
- F4 e F5 della quarta pagina del CAS, prima vuoti, aprono MULTI e SERIES.
- Il formato del foglio e dei `.pccas` **non** cambia.

## v1.34.0 — CAS, fase B (Available)

Base: `main` = `b017130` (v1.33.0, PR #19). Funzioni nuove **solo sulla Pimoroni Pico Plus
2 W**; il **Raspberry Pi Pico 2 W** è identico salvo la versione. Analisi e voci:
[reports/ANALISI_FONTI_v1.34.0.md](reports/ANALISI_FONTI_v1.34.0.md) (CA-12, CA-51…CA-66);
rapporto: [reports/SVILUPPO_v1.34.0.md](reports/SVILUPPO_v1.34.0.md); guida:
[CAS.md](CAS.md). **Nessuna prova su hardware fisico**, tempi compresi: procedura
[HARDWARE_TEST_v1.34.0.md](HARDWARE_TEST_v1.34.0.md) (HW-626…HW-650).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **STUDY**: studio di funzione completo con il grafico; una voce che non si trova si dichiara.
- **STEPS**: i passaggi di scomposizioni (con il nome del metodo), derivate, integrali,
  limiti, equazioni, disequazioni e sistemi lineari; ogni riga è controllata.
- Scomposizioni in più lettere; due equazioni non lineari; disequazioni irrazionali,
  esponenziali, logaritmiche e goniometriche; matrici con lettere (det, inverse, transpose,
  rank, eigenval); dsolve; numeri complessi (cexpand, polar, croots).
- **CATALOG** con un esempio per comando.
- Collegamenti: Graph, Equation, Conic Graphs e Geometry → CAS; CAS → Graph, Table;
  CAS ↔ Mat A–Z. EXIT torna alla modalità di partenza; niente si sovrascrive senza conferma.
- Striscia CAS in eActivity, modulo `cas` in Python, funzioni CAS nella libreria `fx` di
  Program per C, C++, C# e Java.
- In Examination il CAS è bloccato da ognuna di queste strade.

### Cambiato
- F4 della prima pagina del CAS, prima vuoto, apre STUDY; CATALOG e MATRIX nella terza,
  una quarta pagina con TABLE, ▶MAT e MAT▶.
- La sezione `0x0118` e i `.pccas` passano alla versione 2 **solo se il foglio ha passaggi o
  studi**; la v1.33.0 legge gli altri.

### Corretto
- `solve((x²−1)/(x−1)=2)` dava x≈1, che è fuori dal dominio.

## v1.33.0 — CAS, fase A (Base)

Base: `main` = `6629ac2` (v1.32.0, PR #18). Funzioni nuove **solo sulla Pimoroni Pico Plus
2 W**; il **Raspberry Pi Pico 2 W** è identico salvo la versione. Progetto:
[reports/PROGETTO_CAS.md](reports/PROGETTO_CAS.md) (CA-01…CA-50, X1…X30); analisi:
[reports/ANALISI_FONTI_v1.33.0.md](reports/ANALISI_FONTI_v1.33.0.md); rapporto:
[reports/SVILUPPO_v1.33.0.md](reports/SVILUPPO_v1.33.0.md); guida: [CAS.md](CAS.md).
**Nessuna prova su hardware fisico**, tempi compresi: procedura
[HARDWARE_TEST_v1.33.0.md](HARDWARE_TEST_v1.33.0.md) (HW-607…HW-625).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- Modalità **CAS** (MENU › P, Base): simplify, expand, factor, apart, together, collect,
  subst, trigexp, trigred, lnexp, lncol, gcd, lcm, quo, rem, approx, diff, int, limit,
  taylor, sum, prod, solve, system, nsolve, domain.
- Foglio di lavoro con input e risultati in 2D, condizioni («con x≠1»), soluzioni scartate,
  modifica di una riga con il ricalcolo delle seguenti, S⇔D, COPY, GRAPH, variabili e
  funzioni proprie, SET UP.
- Ogni risultato è ricontrollato da codice nostro; se il controllo non riesce non si mostra.
- AC ferma ogni calcolo; memoria (1 MB), pila e tempo hanno un tetto; uscendo la memoria
  torna tutta.
- Sezione del record `0x0118`, file `.pccas`, voce **CAS** di MEMORY; bloccata in
  Examination.
- SYSTEM › DIAG › F3 CAS: trenta esempi con i millisecondi.

### Componenti
- **Giac** 2.1.0 (GPL-3.0-or-later), modificato: `third_party/giac` con l'elenco delle
  modifiche; LibTomMath 1.3.0 (Unlicense). Il README non dice più che tutto il firmware è
  scritto da zero.

### Invariato
- `fx::exact` e Run-Matrix; il firmware del Pico 2 W.

## v1.32.0 — Distribution alla parità (Available), motore delle distribuzioni

Base: `main` = `58a7eeb` (v1.31.0, PR #17). Funzioni nuove **solo sulla Pimoroni Pico
Plus 2 W**; il **Raspberry Pi Pico 2 W** riceve soltanto la correzione del motore
numerico, approvata dal proprietario (D-4). Analisi:
[reports/ANALISI_FONTI_v1.32.0.md](reports/ANALISI_FONTI_v1.32.0.md) (DS-01…DS-81,
estensioni EX-01…EX-07, lacune ST-01…ST-07, difetti N1–N7, voci V1–V11); rapporto:
[reports/SVILUPPO_v1.32.0.md](reports/SVILUPPO_v1.32.0.md); guida:
[DISTRIBUTION.md](DISTRIBUTION.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.32.0.md](HARDWARE_TEST_v1.32.0.md) (HW-583…HW-606).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Distribution Available** (capitolo 18): scelta fra otto distribuzioni, Tail X≤,
  ≤X≤, X≥, X=, DETAIL, grafico con barre o area e la formula modificabile (ricalcolo e
  calcolo inverso), EDIT e VIEW, G⇔T, V-WIN in sola lettura, FORMAT, SET UP con
  Background, PICTURE, Fade I/O, BGV-WIN, limiti di 18-11.
- Estensioni: anteprima mentre si scrive, parametri modificabili dal grafico, LIMIT,
  TABLE con STORE nelle liste, striscia di eActivity.
- Statistics › DIST: GphColor, G-SOLVE › P-CAL, Stat Wind Manual, L.List nelle C.D
  discrete, z:Low e z:Up con Data List, WARNING! delle inverse discrete.

### Cambiato
- MENU › O apre la scelta delle otto distribuzioni; le 24 funzioni della v1.18.0 sono
  dietro **F6 PD/CD**, con gli stessi valori.
- MEMORY, Link e `@MainMem`: la voce `DISTRIB` si chiama **`DIST`** e non chiede la
  conferma, come nella guida (11-3); i file vecchi si leggono.
- Statistics › DIST: L.List e U.List partono da List 1 e List 2 anche nelle C.D
  discrete (prima solo Upper List, con Lower 0: ora L.List = 0); il parametro di
  Poisson si chiama λ.
- Sezione del record `0x0117` versione 2 (la 1 si legge).

### Corretto (le due schede)
- **N1**: χ² cumulata sbagliata con df oltre circa 50 000 (df 1E6: 0.4216 invece di
  0.5002).
- **N2**: code alte calcolate come 1 − cdf: cifre perse, poi zero.
- **N3**: PoissonCD con Upper 9.99E99 in errore.
- **N4** (A2 della v1.13.1): HypergeoPD e BinomialPD con argomenti grandi.
- **N5–N7**: t e F con gradi di libertà enormi, inverse con aree minuscole.

### Test
- Nuovi `dist_math_test` (due schede), `distribution_test`, `distribution_flow_test`;
  `tools/dist_reference.py` (mpmath e scipy); harness `fuzz_dist`; schermate 509–539.
- Plus 118/118, Pico 2 W 56/56, anche con ASan/UBSan e TSan. Firmware: Plus
  4 650 516 B (+78 436), Pico 2 W 1 965 784 B (+8 000, solo il motore corretto).

## v1.31.0 — Memory, System e Link alla parità (Available)

Base: `main` = `b4b5bdf` (v1.30.0, PR #15). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (immagine identica alla v1.30.0 salvo
la versione; schermate identiche, salvo le cifre della versione nella 295).
Analisi: [reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md)
(voci MEM-01…MEM-77, SYS-01…SYS-35, LNK-01…LNK-68, decisioni Q1–Q23, differenze
D1–D13, voci da confermare V1–V10, risposte del proprietario D-1…D-9); rapporto:
[reports/SVILUPPO_v1.31.0.md](reports/SVILUPPO_v1.31.0.md); guide:
[MEMORY.md](MEMORY.md), [SYSTEM.md](SYSTEM.md), [LINK.md](LINK.md); formati:
[FILE_FORMATS.md](FILE_FORMATS.md), [STORAGE.md](STORAGE.md). **Nessuna prova su
hardware fisico**: procedura [HARDWARE_TEST_v1.31.0.md](HARDWARE_TEST_v1.31.0.md)
(HW-551…HW-582).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Memory** (capitolo 11): MAIN con ogni voce della memoria principale e i suoi
  byte, STRGMEM con file e cartelle di `PICOCALC`; SELECT, COPY in file
  `.pcmem`, SEARCH, MKEFLDR e RENFLDR, DETAIL e anteprima, DELETE, BACKUP SAVE e
  LOAD, OPT.
- **System** (capitolo 12): DISPLAY, PWRProp con spegnimento della luce e
  riposo, LANGUAGE (Italiano, English), VERSION, otto RESET con la doppia
  conferma quando si cancellano file, BattSet, UserName, OS Update.
- **Link Available** (capitolo 13): TRANSMIT e RECV voce per voce, file e
  cartelle; CABLE USB o USB C-C (**due PicoCalc con un cavo USB-C – USB-C**);
  WAKEUP; CAPTURE in ogni schermata (`.pcpict` o BMP).
- **USB Flash**: la microSD come disco del computer con `@MainMem`, aggiornamento
  della memoria principale all'espulsione, `SAVE-F`.
- **Link v2**: richieste con risposta, ripresa dei file, elenco, lettura,
  scrittura, schermo dal vivo; nuovi comandi `info ls get put mkdir rm memory
  screen` in `tools/picocalc_link.py`. La v1 e i `.pclink` restano.
- **Examination** (appendice β): ENTER, UNLOCK, cornice verde, icona, tempo
  trascorso, modalità e comandi bloccati, uscita dal PC, da un'altra PicoCalc o
  dopo 12 ore. Non è una garanzia per una commissione.
- Sezioni del record `0x0003` (System) e `0x010D` versione 2 (Link).

### Cambiato
- Lo schermo si spegne dopo 30 secondi e la calcolatrice va a riposo dopo 10
  minuti (SYSTEM › PWRProp per cambiarli o toglierli).
- MEMORY e SYSTEM dal menu principale aprono le schermate nuove; il SET UP di
  SHIFT MENU è identico a prima.
- SEND › ALL non c'è più: TRANSMIT › MAIN › ALL o BACKUP.
- La porta USB-C del modulo è gestita da `usb_pico.cpp` con descrittori propri,
  uguali a quelli dell'SDK per la seriale e per `picotool`.

### Corretto
- **E0-1**: SEND › ALL metteva la password del Wi-Fi e il token del relay nel
  pacchetto. Ora nessun backup, file o trasferimento li contiene. I vecchi
  `.pclink` creati con ALL possono contenerli: meglio cancellarli.
- **E0-2**: `tools/picocalc_link.py` proponeva cartelle non più valide.
- **E0-3**: dopo un avvio con un record salvato PxlTest( dava sempre 0.
- Il driver host USB dell'SDK fermava il firmware staccando il cavo a metà di una
  trama: si compila una copia che va avanti (E3, da provare su hardware).

### Test
- `memory_manager_test`, `system_manager_test`, `link_v2_test`, `memory_flow_test`,
  `system_flow_test`, `link_flow_test`; `fuzz_mainmem` e `fuzz_memsys` nuovi,
  `fuzz_link` esteso. Plus 115/115, Pico 2 W 55/55, anche con ASan/UBSan e TSan;
  fuzzing ≥ 300 s senza artefatti; simulatore: 492 schermate identiche (nuove
  467–508); relay 15/15.

## v1.30.0 — Picture Plot alla parità (Available)

Base: `main` = `990d88f` (v1.29.0, PR #13 e #14). **Solo Pimoroni Pico Plus 2 W**;
il **Raspberry Pi Pico 2 W resta congelato** (Picture Plot non è nella sua
immagine; immagine identica alla v1.29.0 salvo la versione; schermate
identiche, salvo le cifre della versione nella 295). Analisi:
[reports/ANALISI_FONTI_v1.30.0.md](reports/ANALISI_FONTI_v1.30.0.md) (esempi
X1–X10, voci PP-01…PP-112, decisioni Q1–Q25, differenze D1–D11, voci da
confermare V1–V8, risposte del proprietario D-1…D-4); rapporto:
[reports/SVILUPPO_v1.30.0.md](reports/SVILUPPO_v1.30.0.md); guida:
[PICTURE_PLOT.md](PICTURE_PLOT.md); formati: [FILE_FORMATS.md](FILE_FORMATS.md),
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.30.0.md](HARDWARE_TEST_v1.30.0.md) (HW-529…HW-550).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Picture Plot Available** (capitolo 15): lista delle immagini al primo
  ingresso con cartelle, OPEN, DELETE, SEARCH, DETAIL con l'anteprima; poi si
  riapre l'ultima immagine.
- **Flipbook** `.pcbook` (fino a 30 fotogrammi): un punto per fotogramma,
  PLAY Auto (tre giri) e Manual; **MAKE** crea un flipbook da una cartella di
  immagini.
- Schermata con «Press [OPTN]» e la barra a tre pagine; frecce che scorrono gli
  assi con l'immagine ferma; **Plot** con i tasti 1–9, UNDO che rimette il
  punto, fino a 999 punti, «Too many plots»; **EDIT** con il lampeggio.
- Colori e forme dei punti (Plot Color, Plot Type, SHIFT 5 FORMAT, FORMAT del
  singolo punto in TRACE); DELETE.
- **Plot List** con X, Y e il **tempo T** (SET Start e Step), EDIT, DEL·BTM,
  DEL-ALL, JUMP, STORE e RECALL delle colonne.
- **AXTRANS** T-Y e T-X: lato sinistro compresso, ritagliato (Cutout) o
  proporzionale, Axtrans Wind Auto/Manual, P-LINK, REG sul lato destro.
- **REG** con i 12 tipi e le schermate di Statistics (COPY, DRAW): la
  regressione disegnata si segue con TRACE e si analizza con G-SOLVE.
- **DefG** (lista di Graph, solo Y=) e **MODIFY**; **TRACE, ZOOM, V-WIN,
  SKETCH, G-SOLVE, PAN, PICTURE** di Graph sopra l'immagine (GraphApp ospitata
  con l'interfaccia nuova `GraphHost`).
- **Fade I/O**, SET UP proprio (Axtrans Wind, Plot Color, Plot Type, Sketch
  Color e le voci comuni), impostazioni e V-Window salvate con l'immagine.
- Dati nel **file compagno** `.pcplot` v2 accanto all'immagine (l'immagine non
  cambia mai); sezione `0x0111` **versione 2**; `.pcplot` e sezione v1 letti.
- **PICTPLOT** in MEMORY; striscia «Picture Plot» di eActivity con lo stato v2.
- **`tools/pict_tool.py`**: fotografie PNG/JPEG/BMP → `.pcpict`, sequenze →
  `.pcbook`, ritorno in PNG, immagini di prova (Pillow facoltativo).
- **Video** con `tools/pict_tool.py video` (serve ffmpeg): un tratto del video
  diventa un flipbook di al più 30 fotogrammi, presi uno ogni K del video, e il
  compagno `.pcplot` con il **tempo T in secondi** già impostato; anche
  `tobook --step`.

### Cambiato
- Picture Plot apre la lista dei file al primo ingresso (la Base apriva la
  schermata vuota); i menu sono sotto OPTN come nel manuale; F4 LIST in List 1
  e List 2 è sostituito da STORE di Plot List; la finestra propria della Base
  è diventata la V-Window di Graph.
- MEMORY ha la quindicesima voce PICTPLOT (la riga del salvataggio automatico
  sotto la barra non ci sta più).
- `StatSource` ha `drawFit` (DRAW preso dalla modalità ospite) e Statistics
  esporta la barra delle regressioni (`kStatRegMenu`).

### Corretto
- E1: un `.pcplot` della v1.17.0 con una finestra che la V-Window non accetta si
  apriva ma non si rileggeva dopo il salvataggio: ora prende la V-Window
  iniziale (trovato da `fuzz_modes`).

### Test
- `picture_plot_test` (910 controlli, con il riferimento Python
  `tests/picture_plot_reference.py --check`), `picture_plot_flow_test`
  (1 577), `pict_tool_py` (con un video vero quando c'è ffmpeg); `fuzz_pictplot` nuovo. Plus 109/109, Pico 2 W 55/55,
  anche con ASan/UBSan e TSan; fuzzing ≥ 300 s senza artefatti; simulatore: 450
  schermate identiche (nuove 435–466); relay 15/15.

## v1.29.0 — Spreadsheet alla parità (Available)

Base: `main` = `8ea7717` (v1.28.0, PR #12). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (Spreadsheet non è nella sua immagine;
immagine identica alla v1.28.0 salvo la versione e la data; schermate identiche,
salvo la cifra della versione nella 295). Analisi:
[reports/ANALISI_FONTI_v1.29.0.md](reports/ANALISI_FONTI_v1.29.0.md) (esempi
X1–X12, voci SS-01…SS-138, decisioni Q1–Q30, differenze D1–D9, voci da
confermare V1–V11); rapporto:
[reports/SVILUPPO_v1.29.0.md](reports/SVILUPPO_v1.29.0.md); guida:
[SPREADSHEET.md](SPREADSHEET.md); formati: [FILE_FORMATS.md](FILE_FORMATS.md),
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.29.0.md](HARDWARE_TEST_v1.29.0.md) (HW-507…HW-528).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Spreadsheet Available** (capitolo 9): costanti fissate all'immissione, testi
  con le virgolette, formule con GRAB, $, :, If, CELL, RELATNL; una cella vuota
  vale 0, un testo o un errore citati danno ERROR.
- Comandi **CellIf, CellMin, CellMax, CellMean, CellMedian, CellSum, CellProd**.
- Selezione con SHIFT 8, righe, colonne e foglio interi; JUMP con le cinque voci.
- CUT, COPY e PASTE ripetibile, **SEQ**, FILL, **SORTASC/SORTDES**, **INSERT,
  DELETE, CLEAR** con i riferimenti e gli intervalli aggiornati.
- **FORMAT** (SHIFT 5) e **formattazione condizionale** con due condizioni per
  cella e l'icona nella barra di stato.
- **GRAPH e CALC** sugli intervalli di celle con le schermate di Statistics,
  TRACE, Color Link, cambio del colore dal grafico alla cella.
- **STORE** (VAR, LIST, FILE, MAT, VCT) e **RECALL** (LIST, FILE, MAT, VCT); i
  colori delle celle arrivano nelle liste (sezione comune `0x0002`).
- **Auto Save** sulla microSD (regole A1–A8), NEW con il nome, DELETE dalla lista,
  **CSV** LOAD, SAVE·AS, SET con riga e colonna dell'errore.
- Ricalcolo a passi anche nella ricerca delle dipendenze; AC lo ferma e i valori
  nuovi restano.
- SET UP Auto Calc, Show Cell, Move; striscia di eActivity con dati propri;
  **S-SHEET** in MEMORY; **STORE › S-SHT** in Geometry; `.pcsheet` e sezione
  `0x0103` **versione 2** (la v1 si legge senza perdite).

### Cambiato
- `sin 30` o `7+3` in una cella ora si calcolano (prima diventavano testo); un
  testo nuovo vuole le virgolette. I testi dei fogli vecchi restano testi.
- COL→L, L→COL, CALC e SELECT della Base sono sostituiti da STORE, RECALL, FILE ›
  RECALCS e SHIFT 8.
- L'immagine supera 0x401000: il controllo in sola lettura della flash della
  v1.22.1 non è più attivo (annunciato dalla v1.24.0). Da ≤ v1.22.1 si passa
  **prima dalla v1.23.0**: altrimenti i file della flash interna si perdono, senza
  avviso.

### Corretto
- E1–E4 del rapporto (testi che il file non rileggeva, nomi interni delle celle
  scrivibili, valori vecchi letti durante un ricalcolo, limite del record).

### Test
- `spreadsheet_test` (10 944 controlli, con il riferimento Python
  `tests/spreadsheet_reference.py --check`), `spreadsheet_flow_test` (1 864);
  `fuzz_sheet` rifatto, `fuzz_sheetui` nuovo. Plus 105/105, Pico 2 W 55/55,
  anche con ASan/UBSan e TSan; fuzzing ≥ 300 s senza artefatti; simulatore: 418
  schermate identiche (nuove 399–434); relay 15/15.

## v1.28.0 — Financial alla parità (Available)

Base: `main` = `800b325` (v1.27.0, PR #11). **Solo Pimoroni Pico Plus 2 W**;
il **Raspberry Pi Pico 2 W resta congelato** (Financial non è nella sua
immagine e OPTN › TVM di Run-Matrix resta quello della v1.16.0; immagine
identica alla v1.27.0 salvo la versione; le 381 schermate degli script
identiche, salvo la cifra della versione nella 295). Analisi:
[reports/ANALISI_FONTI_v1.28.0.md](reports/ANALISI_FONTI_v1.28.0.md) (esempi
del manuale X1–X9, voci FN-01…FN-105, decisioni Q1–Q21, differenze D1–D10,
voci da confermare V1–V5: il manuale inglese non era scaricabile); rapporto:
[reports/SVILUPPO_v1.28.0.md](reports/SVILUPPO_v1.28.0.md); guida:
[FINANCIAL.md](FINANCIAL.md); formati: [FILE_FORMATS.md](FILE_FORMATS.md),
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.28.0.md](HARDWARE_TEST_v1.28.0.md) (HW-485…HW-506).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Financial Available** (capitolo 7): menu Financial(1/2) e (2/2); SET UP
  Payment BEGIN/END, Date Mode 365/360, Periods/YR. Annual/Semi, Graph Color
  (con Label, Background, Fade I/O di Graph); indicatori «→End», «365»,
  «Annu 365».
- Nove pagine con la schermata del risultato (REPEAT, AMORTZN/COMPND, TABLE,
  MEMO, GRAPH; OPTN →Ans): Simple Interest 365/360, Compound Interest (I% con
  Newton e bisezione di ripiego), Cash Flow con Csh = List n, ▶LIST e LIST,
  Amortization (INT con il segno di PMT, I%'), Conversion, **Cost/Sel/Margin**,
  **Days** con «Input a Date», d1±D e l'anno di 360 giorni, **Depreciation**
  SL/FP/SYD/DB con I% di FP e la TABLE, **Bond** PRC/INT/CST/YLD con
  Annual/Semi, 365/360 e MEMO con le date delle cedole.
- **GRAPH** con la V-Window automatica, **SHIFT F1 TRACE**, **SHIFT 5
  FORMAT**, etichette CASH/TIME e sfondo.
- Run-Matrix: **OPTN › FINANCE** a due livelli, **VARS › FINANCE**,
  `Cmpd_…` con P/Y e C/Y facoltativi che salvano argomenti e risultato nelle
  variabili, SET UP rispettato da Smpl_, Cmpd_, Amt_, Days_Prd, **Bond_PRC**
  (lista {PRC, INT, CST}) e **Bond_YLD**; comandi **DateMode365/360,
  PmtBgn/PmtEnd, PeriodsAnnual/PeriodsSemi** (anche nel CATALOG).
- Program: `cost`, `sell`, `margin`, `bondPrc`, `bondYld` nella libreria `fx`
  dei quattro linguaggi; i comandi di SET UP con `command`.
- Striscia **Financial** che riapre il risultato, voce **FINANCE** in MEMORY,
  `.pcfin` e sezione **`0x010B` versione 2** (la v1 si legge; i flussi della
  v1 vanno in List 1 se è vuota; la v1.27.0 conserva la sezione v2 senza
  leggerla).
- Un solo motore: sulla Plus le funzioni finanziarie di `calc_library` usano
  il nucleo `fx::fin`.

### Corretto
- E1–E3 (fase 4, `fuzz_financial`): IRR e I% con flussi denormali o di un solo
  segno davano un tasso qualsiasi; con FV enorme o PV = PMT = 0 si accettava un
  tasso lontano dalla radice (tolleranza ora relativa ai termini
  dell'equazione); il grafico di Amortization oltre il `double` aveva segni e
  finestra infiniti («Math ERROR»).
- Un campo non toccato tiene il valore pieno (YLD dopo PRC perdeva cifre).

### Test
- `financial_test` (67 casi, 358 controlli, con il riferimento Python
  `tests/financial_reference.py --check` confrontato con numpy-financial e
  QuantLib), `financial_flow_test` (60 casi, 254 controlli); `fuzz_financial`
  nuovo. Plus 102/102, Pico 2 W 55/55, anche con ASan/UBSan e TSan; fuzzing
  ≥ 300 s senza artefatti; simulatore: 382 schermate identiche (nuove
  376–398); relay 15/15.

## v1.27.0 — Conic Graphs alla parità (Available)

Base: `main` = `af59b99` (v1.26.0). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (Conic Graphs non è nella sua
immagine, identica alla v1.26.0 salvo la versione: **4 byte** diversi, la
cifra «6» → «7» nelle quattro stringhe di «1.26.0»; stessi 6 119 simboli agli
stessi indirizzi; le 358 schermate degli script identiche salvo la cifra della
versione nella 295). Il modulo comune `fx::conicmath` non cambia: Geometry è
identica. Analisi:
[reports/ANALISI_FONTI_v1.27.0.md](reports/ANALISI_FONTI_v1.27.0.md) (30
modelli con fonte e certezza, voci CG-01…CG-75, decisioni Q1–Q21,
differenze D1–D9); rapporto:
[reports/SVILUPPO_v1.27.0.md](reports/SVILUPPO_v1.27.0.md); guida:
[CONIC_GRAPHS.md](CONIC_GRAPHS.md); formati: [FILE_FORMATS.md](FILE_FORMATS.md),
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.27.0.md](HARDWARE_TEST_v1.27.0.md) (HW-463…HW-484).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Conic Graphs Available** (5-48/5-49): F1 RECT, F2 POL, F3 PARAM con i
  **30 modelli** (9 cartesiani, 15 polari, 6 parametrici), formule su due
  livelli e icone; coefficienti con le **condizioni** mostrate, valori
  condivisi per lettera, F6 DRAW e «Math ERROR» con la condizione violata.
- **MODIFY** (5-36…5-38): Step, riga in magenta, ← → con il grafico di prima
  tenue, valori scritti, «Too Many Variables», OPTN › COPY verso Graph con
  «Expression in use».
- Grafico con **SHIFT F1 TRACE** (X/Y, R/θ, T), **SHIFT F2 ZOOM**, **SHIFT
  F3 V-WIN**, **SHIFT F4 SKETCH**, **OPTN › PAN**, **SHIFT 5 FORMAT**,
  **SHIFT MENU SET UP**; V-Window e Setup di Graph condivisi.
- **SHIFT F5 G-SOLVE** per tipo della curva (5-59…5-61), anche per POL e
  PARAM: FOCUS, VERTEX, LENGTH, e, DIRECTX, SYMMETRY, CENTER, RADIUS,
  ASYMPT, X-ICEPT, Y-ICEPT, con ← → ed EXE.
- Strisce **Conics Graph**/**Conics Editor**, voce **CONICS** in MEMORY,
  `.pcconic` e sezione **`0x0108` versione 2** (la v1 si legge; la v1.26.0
  conserva la sezione v2 senza leggerla).

### Corretto
- E1 (sviluppo): con coefficienti estremi accettati dalle condizioni
  l'intervallo dei rami delle parabole e delle iperboli era infinito.

### Test
- `conic_test` (48 casi, 52 572 controlli, con il riferimento Python
  `tests/conic_reference.py --check`), `conic_flow_test` (38 casi);
  `fuzz_conic` nuovo. Plus 99/99, Pico 2 W 55/55, anche con ASan/UBSan e TSan;
  fuzzing ≥ 300 s senza artefatti; simulatore: 359 schermate identiche (nuove
  354–375); relay 15/15.

## v1.26.0 — Dyna Graph alla parità (Available)

Base: `main` = `5f6a30a` (v1.25.0). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (Dyna Graph non è nella sua
immagine, identica alla v1.25.0 salvo la versione: **4 byte** diversi, la cifra «5» → «6» nelle quattro stringhe di «1.25.0» (la data coincide perché la build di riferimento della v1.25.0, da `5f6a30a`, è dello stesso giorno); stessi 6 119
simboli agli stessi indirizzi; le 322 schermate degli script della v1.25.0
identiche salvo la cifra della versione nella 295). Analisi:
[reports/ANALISI_FONTI_v1.26.0.md](reports/ANALISI_FONTI_v1.26.0.md) (voci
DG-01…DG-40, decisioni Q1–Q14, differenze D1–D7); rapporto:
[reports/SVILUPPO_v1.26.0.md](reports/SVILUPPO_v1.26.0.md); guida:
[DYNA_GRAPH.md](DYNA_GRAPH.md); formati: [FILE_FORMATS.md](FILE_FORMATS.md),
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.26.0.md](HARDWARE_TEST_v1.26.0.md) (HW-441…HW-462).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Dyna Graph Available** (5-42…5-44): lista Y1–Y20 **condivisa con Graph**
  (Y=, r=, Param, colore e stile, FORMAT) con la selezione propria di Dyna;
  SELECT, DELETE, TYPE, **BUILT-IN** (sette tipi), **RECALL**; V-Window di
  Graph (INITIAL, TRIG, STANDRD); OPTN › FORMAT, OPEN, SAVE·AS.
- **VAR**: coefficienti della funzione (variabili A–Z), SEL della Dynamic
  Var, SET (Start, End, Pitch: Argument ERROR, Range ERROR oltre 100
  grafici), SPEED con **Stop&Go**, Slow, Normal, Fast.
- **Disegno** a passi con la cache dei grafici: Cont, **Stop** (10 disegni),
  Stop&Go (EXE, → + ← −), **AC** = Break e menu della velocità con
  **STORE**, valore e funzione sullo schermo, r= e Param su Tθ, coefficiente
  legato solo nel calcolo, punti non definiti come in Graph.
- **SET UP** di Dyna: Dynamic Type, **Locus**, **Y=Draw Speed** High, poi le
  voci di Graph; sfondo e **Fade I/O** (OPTN durante il disegno).
- **Dynamic Graph Memory** (STORE/RECALL, un insieme di condizioni) e voce
  **DYNA MEM** in MEMORY.
- Comandi **D SelOn**, **D SelOff**, **D Var**, **Y=Type**, **r=Type**,
  **ParamType**, **LocusOn**, **LocusOff**, **Y=DrawSpeedNorm**,
  **Y=DrawSpeedHigh** in Run-Matrix, nei programmi e nel CATALOG;
  **DrawDyna** apre il disegno (EXIT torna indietro). La striscia «Dynamic
  Graph» di eActivity si apre sul disegno con la parte Graph.
- `.pcdyna` **versione 2** e sezione **`0x0105` versione 2**; la versione 1
  della v1.17.0 si legge (la funzione propria si adotta nella lista); la
  v1.25.0 conserva la sezione v2 senza leggerla.

### Correzioni
- **E1** (solo Plus): Graph › TOOL › BUILT-IN scriveva `Asin(Bx+C)`,
  `Acos(Bx+C)`, `Atan(Bx+C)`, letti come arcoseno, arcocoseno, arcotangente;
  ora `A sin(Bx+C)`… (`dyna_flow_test` `graphBuiltinE1`).

### Test e cancello
- Nuovi: `dyna_test` (23 casi, 366 controlli), `dyna_flow_test` (30 casi, 117 controlli, con il tempo del
  fotogramma), riferimento Python `tests/dyna_reference.py`, harness
  `fuzz_dyna`; aggiornati `base_flow_test`, `base_modes_test`,
  `workspace_v117_test`, `graph_cmd_v112_test`, `apps_init_test`,
  `architecture_test`, `fuzz_modes`.
- Numeri del cancello (test, sanitizer, fuzzing, simulatore, firmware) in
  [BUILD_STATUS.md](BUILD_STATUS.md) e nel rapporto.

## v1.25.0 — geometria analitica completa del piano in Geometry

Base: `main` = `215a08b` (v1.24.0). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (Geometry non è nella sua immagine,
identica alla v1.24.0 salvo la versione: 4 byte, la cifra «4» → «5» nelle
quattro stringhe di «1.24.0», con la build di riferimento dello stesso giorno;
stessi 6 119 simboli agli stessi indirizzi; le 300 schermate degli script della v1.24.0 identiche salvo la cifra della versione nella 295). Analisi:
[reports/ANALISI_FONTI_v1.25.0.md](reports/ANALISI_FONTI_v1.25.0.md) (voci
GA-01…GA-84); rapporto: [reports/SVILUPPO_v1.25.0.md](reports/SVILUPPO_v1.25.0.md);
guida: [GEOMETRY.md](GEOMETRY.md) (con gli esempi da scuola); formato:
[FILE_FORMATS.md](FILE_FORMATS.md). **Nessuna prova su hardware fisico**:
procedura [HARDWARE_TEST_v1.25.0.md](HARDWARE_TEST_v1.25.0.md) (HW-417…HW-440).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Geometria analitica del piano in Geometry**: ogni oggetto nuovo è
  **legato ai genitori** (si aggiorna spostandoli, solo ciò che ne dipende),
  diventa **indefinito** quando non è calcolabile e torna quando la figura lo
  permette, e vale con Undo/Redo, Delete a cascata, FORMAT, etichette,
  Transform, animazioni, tabella e file. Menu con quattro schede: i titoli
  mostrano «…» dal lato delle schede nascoste e ◀▶ (schermate 318–322).
  - **Draw › Analytic**: Point (x,y), Line Equation (`y=mx+q`, `ax+by+c=0`,
    `x=k`), Line Point-Slope, Circle Equation (centro-raggio o generale),
    Circle 3 Points. Le equazioni passano dal motore di calcolo unico; un
    errore di sintassi è «Syntax ERROR», un'equazione che non è l'oggetto
    «Math ERROR» e nulla si crea.
  - **Construct › Triangle**: baricentro, circocentro e circonferenza
    circoscritta, incentro e circonferenza inscritta, ortocentro, altezza e
    mediana (piede e segmento), retta di Eulero. **Construct › Analytic**:
    circonferenza dei nove punti, piede della perpendicolare, punto che divide
    un segmento nel rapporto k, **tangenti da un punto** a una circonferenza o
    a una conica, asse radicale e tangenti comuni di due circonferenze,
    **fasci** di rette (proprio e improprio) e di circonferenze con il
    parametro k che si scrive, si blocca e si anima.
  - **Coniche** (Draw › Conic): parabola da fuoco e direttrice o da vertice e
    fuoco, ellisse e iperbole da due fuochi e un punto, conica per cinque
    punti, conica da equazione (canonica o generale, anche ruotata e
    traslata). **Construct › Conic**: fuochi, vertici, centro, assi,
    direttrici, asintoti legati. Tangente in un punto e tangenti da un punto
    esterno, intersezioni con una linea (2) e con una circonferenza (fino a
    4), punto legato alla conica (si anima, lascia la traccia), Transform
    con l'immagine legata. Le degeneri danno «Math ERROR».
  - **Luoghi** (Construct › Conic › Locus): la curva del punto dipendente
    mentre il punto motore percorre il suo percorso (241 campioni, senza
    allocazioni nel disegno); retta, circonferenza o conica **riconosciuta**
    con la tolleranza dichiarata 1E−06 sul residuo, altrimenti «Equazione non
    riconosciuta».
  - **Casella di misura** (OPTN): 32 misure nuove (`MType` 19–50) — distanza
    punto-retta e di rette parallele, posizioni reciproche, intersezioni,
    punto medio, equazioni implicita (coefficienti interi), generale e
    dell'asse, punti notevoli, raggi, tipo di triangolo, allineati,
    conciclici, centro, potenza, distanza dei centri, k dei fasci; per le
    coniche equazione canonica e generale, tipo (dal discriminante),
    vertici, fuochi, direttrici, assi, semiassi, eccentricità, asintoti,
    parametro p, area dell'ellisse; incidenza e posizione punto/retta/
    circonferenza e conica; equazione e tipo del luogo. Scrivere e F2 LOCK
    sui valori bloccabili (Argument ERROR sugli altri), F3 PASTE anche dei
    testi (si aggiornano), F4 TABLE, `@n` nelle espressioni.
  - **Formule**: F6 **FORMULA** nella casella (al posto di CLOSE; OPTN
    chiude) mostra la formula generale, i dati sostituiti e il risultato,
    **esatto** (frazioni, radicali, multipli di π) quando i dati sono
    razionali; File › Key Help › F6 **FORMUL** apre l'**indice delle
    formule** in sette pagine.
  - File `.pcgeo` e sezione `0x0110` **versione 3** (si scrive la versione
    minima: una costruzione senza oggetti nuovi resta versione 2 e si apre
    con la v1.24.0); le versioni 1 e 2 si leggono come prima. Limiti
    invariati: 1 000 oggetti con la PSRAM, 250 senza.
- **Conic Graphs** usa il modulo comune delle coniche (`fx::conicmath`) per
  vertici, fuochi, asintoti ed eccentricità, con l'uscita invariata.

### Corretto
Nessun errore delle versioni pubblicate. Gli errori trovati durante lo
sviluppo (tra cui il rumore del risolutore dei blocchi nei testi delle coniche
dopo una scrittura, corretto con la Jacobiana per differenze centrali, e i
titoli dei menu con quattro schede troncati) sono nel
[rapporto](reports/SVILUPPO_v1.25.0.md#5-errori-trovati), ognuno con il suo test.

### Limiti e compatibilità
- **Ritorno alla v1.24.0**: possibile. I file `.pcgeo` senza oggetti nuovi
  (versione 2) si aprono, quelli in versione 3 danno «Data ERROR»; una
  sezione `0x0110` versione 3 nel workspace è conservata byte per byte come
  le altre sezioni più nuove (la v1.24.0 riparte senza quella costruzione) e
  la v1.25.0 la ritrova.
- Non ci sono: l'intersezione di **due coniche** («Argument ERROR»), i luoghi
  di luoghi, la potenza di un punto rispetto a una conica (solo la
  circonferenza). Scrivere b su una conica da equazione cambia anche a se a
  non è bloccato (il risolutore fa il passo più piccolo): bloccare a prima.
- Tolleranze dichiarate in [GEOMETRY.md](GEOMETRY.md) §11: tra le altre, nei
  testi delle coniche un asse entro 1E−06 rad da un asse cartesiano è
  parallelo e i termini sotto 1E−07 (relativi) valgono zero.

### Test
- Nuovi (Plus): `geometry_analytic_test` (396 controlli), `conic_math_test`
  (178), `geometry_conic_test` (99), `geometry_conic_measure_test` (96),
  `geometry_conic_flow_test` (50, con i tempi del disegno),
  `geometry_v125_flow_test` (78); `geometry_test` (versione 3 del formato) e
  `architecture_test` (sorgenti nuovi senza interfaccia) aggiornati; fuzzer `fuzz_geometry` con
  il parser `.pcgeo` v3, l'analizzatore delle equazioni, le coniche e i
  luoghi (semi nuovi).
- Simulatore: `tests/sim/geometry_v125.txt` (schermate 318–339); 144,
  180–182, 186 e 190 rifatte (schede, F6 FORMULA, FORMUL); 295 rifatta (la
  versione 1.25.0).

## v1.24.0 — Recursion alla parità, niente più migrazioni della flash interna

Base: `main` = `1b280ee` (v1.23.0). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (immagine identica alla v1.23.0
salvo la versione e la data: 4 byte, le cifre della versione, con la build di
riferimento dello stesso giorno; stessa mappa dei simboli, 273 schermate del
simulatore identiche). Analisi:
[reports/ANALISI_FONTI_v1.24.0.md](reports/ANALISI_FONTI_v1.24.0.md);
rapporto: [reports/SVILUPPO_v1.24.0.md](reports/SVILUPPO_v1.24.0.md); guide:
[RECURSION.md](RECURSION.md), [STORAGE.md](STORAGE.md). **Nessuna prova su
hardware fisico**: procedura [HARDWARE_TEST_v1.24.0.md](HARDWARE_TEST_v1.24.0.md)
(HW-392…HW-416).

> **Da ≤ v1.22.1 bisogna passare prima dalla v1.23.0; altrimenti i file della
> flash interna si perdono.** La v1.24.0 non li copia più: li riconosce in sola
> lettura e avvisa a ogni avvio finché l'immagine resta sotto 0x3E0000.

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Recursion alla parità** con le sezioni 5-45…5-49 del manuale: la modalità
  è **Available** (niente più triangolo ambra); tutte le 39 voci RC-01…RC-39
  dell'analisi.
  - **Tre successioni** an, bn, cn e tre tipi con le formule separate:
    **an = f(n)**, **an+1 = f(n, an, bn, cn)**, **an+2 = f(n, an, an+1, bn,
    bn+1, cn, cn+1)**; menu di inserimento **n.an··** per tipo (an+2 su due
    pagine), Syntax ERROR per i termini non ammessi; **SEL+S** (selezione,
    stile e colore come in Graph), **DELETE** con la conferma.
  - **SET**: Start/End da 0 a 999 (Range ERROR se Start ≥ End), origine
    **a0/a1**, termini iniziali per tipo, **anStr bnStr cnStr** per la
    ragnatela; **SET UP**: ΣDisplay, Dual Screen, Draw Type.
  - **Tabella** calcolata a passi (AC = Break con le righe già fatte), colonne
    **Σan Σbn Σcn**, cursore con il valore della cella, FORMULA, DEL.
  - **Grafici**: **GPH-CON** e **GPH-PLT** (an o Σan) con gli stili e i colori,
    **PHASE** con due e tre successioni e con le somme, **WEB-GPH** a linee
    (EXE, ↑↓) con il **giudizio** finale — converge a L, diverge, ciclo di
    periodo p, indeterminato — controllato da un riferimento Python
    indipendente (estensione); **TRACE**, **ZOOM** (BOX, FACTOR, IN, OUT,
    AUTO, ORIG, + −), **V-WIN**, **SKETCH**, spostamento con le frecce, **G⇔T**,
    **Dual Screen T+G** (grafico in alto, tabella in basso).
  - Run-Matrix › VARS › **RECURSION**: FORMULA (`"…"→bn+1` memorizza la
    formula), RANGE, **Result** (la tabella come matrice; Memory ERROR senza
    tabella).
  - File `.pcrecur` **v2** (quelli della v1.17.0–v1.23.0 si aprono, i più
    nuovi danno «operazione non supportata»); sezione `0x0107` **v2** del
    record (la v1 si legge; tornando alla v1.23.0 la sezione resta).
- **Migrazioni della flash interna tolte**: non ci sono più la copia del
  LittleFS della v1.9.0–v1.22.1 sulla microSD, l'importazione del record della
  v1.8.0 né la schermata SYSTEM › FLASH (F3); LittleFS non è più nel firmware
  della Plus. Spariscono i **soffitti** dell'immagine (0x3E0000 e 0x401000):
  l'unico limite è il budget del 90 % della partizione (14 141 030 B).
- **Avviso per chi salta la v1.23.0** (servizio `OLDFLASH`): all'avvio il
  firmware legge **in sola lettura** il superblocco del LittleFS vecchio
  (0x401000) e, se manca il record nuovo, il record della v1.8.0 (0x3E0000);
  se ci sono file non copiati mostra a ogni avvio un avviso a tutto schermo
  (schermata 296) che dice di installare la v1.23.0. Con un workspace della
  v1.8.0 non importato lo stato non si salva, così la v1.23.0 può ancora
  importarlo. La sezione `0x0001` della v1.23.0 resta nel record byte per byte.
- SYSTEM › DIAG: **FLS** scrive sempre il settore diagnostico (0xEFC000); la
  riga **INT** dice in sola lettura che cosa resta della flash vecchia.
  `[FLASHOLD]` di eActivity resta.

### Corretto
Nessun errore delle versioni pubblicate. I dieci errori trovati durante lo
sviluppo (E1–E10: salvataggio con il workspace della v1.8.0 non importato,
glifo «≤» dell'avviso, menu dei tipi, nomi `rec_` dopo una cifra, barra dopo
un Syntax ERROR, puntatore di BOX e SKETCH, ZOOM AUTO del WEB, riquadro del
«=», harness del fuzzer con Ran#, `architecture_test` sul Pico 2 W) sono nel
[rapporto](reports/SVILUPPO_v1.24.0.md#5-errori-trovati), ognuno con il suo test.

### Limiti e compatibilità
- **Da ≤ v1.22.1**: installare prima la **v1.23.0** con la microSD e lasciar
  finire la copia, poi la v1.24.0. Le versioni future con l'immagine oltre
  0x3E0000 non potranno più nemmeno avvisare.
- **Ritorno alla v1.23.0**: possibile; il workspace si legge e la sezione di
  Recursion v2 resta conservata (la v1.23.0 riparte con la sua Recursion di
  base) e la v1.24.0 la ritrova.
- Recursion: G-Solve non c'è (come nel manuale); il giudizio della ragnatela è
  un'estensione: al massimo 1 000 passi, converge con 20 passi uguali entro
  1E−10, cicli di periodo 2–16.

### Test
- Nuovi (Plus): `old_flash_test` (77 controlli, con la flash **reale** della
  v1.22.1 non migrata e quella lasciata dalla v1.23.0), `recursion_test` (143:
  20 casi e 12 ragnatele del riferimento, VARS, file e record),
  `recursion_flow_test` (106, flusso dei tasti), `recursion_reference_py`
  (`tests/recursion_reference.py --check`); fuzzer `fuzz_oldflash` e
  `fuzz_recursion` (con l'ingresso di E9 nel corpus).
- Tolti con il codice: `flash_migration_test`, `flash_migration_v1221_test`,
  `legacy_readonly_test`, `fuzz_migration`.
- Cambiati: `architecture_test` (nessun simbolo di LittleFS e delle migrazioni
  sulla Plus, nessun soffitto, Recursion Available, `FXAI_MODE_RECURSION`
  nelle opzioni della build), `board_profile_test`, `system_diag_test`,
  `apps_init_test`, `base_flow_test`, `base_modes_test`, `program_flow_test`,
  `workspace_v115_test`, `workspace_v117_test`; fuzzer `fuzz_modes`.
- Simulatore: `tests/sim/storage_v124.txt` al posto di `storage_v123.txt`
  (schermate 288 e 291–296; tolte le schermate della copia 284–287, 289 e
  290; 295 rifatta: versione e «Dati salvati» del record senza la sezione della copia; 296 nuova, l'avviso);
  `tests/sim/recursion_v124.txt` (297–317); 128 (Recursion senza triangolo)
  e 133–135 (Recursion di `base_v117.txt`) rifatte.

## v1.23.0 — tutti i file dell'utente sulla microSD, partizione del firmware allargata

Base: `main` = `0c84348` (v1.22.1). **Solo Pimoroni Pico Plus 2 W**; il
**Raspberry Pi Pico 2 W resta congelato** (immagine identica alla v1.22.1
salvo la versione e la data: 13 byte, stessa mappa dei simboli, 273
schermate del simulatore identiche). Analisi:
[reports/ANALISI_FONTI_v1.23.0.md](reports/ANALISI_FONTI_v1.23.0.md);
rapporto: [reports/SVILUPPO_v1.23.0.md](reports/SVILUPPO_v1.23.0.md); guida:
[STORAGE.md](STORAGE.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.23.0.md](HARDWARE_TEST_v1.23.0.md) (HW-372…HW-391).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Tutti i file dell'utente sulla microSD**: `userFiles()` restituisce solo la
  scheda per Graph, Run-Matrix, editor delle matrici, Statistics, 3D Graph,
  eActivity, Geometry, Picture Plot, Spreadsheet, Dyna Graph, Recursion, Conic
  Graphs, Financial, Link, Memory, Program e Python. La **flash interna** tiene
  solo il **record del workspace** (lo stato di lavoro, invariato), che non
  tocca mai la SD (0 operazioni per autosalvataggio, apertura delle modalità,
  cronologia di Run-Matrix).
- SYSTEM: la voce **«Archivio file» sparisce**; **F3 FLASH** mostra la flash
  della versione precedente e la copia. Il byte dell'archivio nel record si
  legge per compatibilità e si riscrive microSD.
- **Partizione del firmware** da 0x000000 a 0xEFBFFF (15 712 256 B); settore
  diagnostico a 0xEFC000, subito prima di BTstack; BTstack, record (0xEFF000)
  e ultimo settore invariati. Budget al 90 % (14 141 030 B) e due **soffitti**
  dell'immagine finché ci sono le migrazioni: 0x3E0000 (record della v1.8.0) e
  0x401000 (LittleFS della v1.22.1); la build fallisce oltre.
- **Copia dei file della flash interna** (LittleFS della v1.9.0–v1.22.1) sulla
  microSD al primo avvio: montaggio in **sola lettura** al vecchio indirizzo e
  con la vecchia geometria (mai `lfs_format`: nel firmware LittleFS è
  compilato con `LFS_READONLY`), stessi percorsi, cartelle anche vuote,
  salvataggi interrotti della v1.22.1 risolti, confronto e verifica **byte per
  byte**, conflitti: la SD vince e la **copia completa** della flash va in
  `PICOCALC/FLASHOLD/` con la stessa struttura (nessun file rinominato),
  rapporto `PICOCALC/FLASHMIG.txt`, sezione `0x0001` nel record e solo dopo
  l'invalidazione del superblocco. A passi (barra, AC), automatica all'avvio e
  quando la SD compare nel menu principale; senza SD, con la SD piena,
  protetta o estratta resta in sospeso senza perdite; corrente tolta in
  qualunque punto: riprende senza doppioni.
- eActivity: voce **`[FLASHOLD]`** alla radice quando ci sono conflitti: la
  sessione vede quella cartella come `PICOCALC` (anche nelle strisce), quindi i
  documenti ritrovano le immagini e gli sfondi della flash.
- **Senza microSD** ogni apertura o salvataggio dice «microSD assente:
  inserire la microSD» (piena: «microSD piena: liberare spazio»; protetta o
  estratta: «errore di lettura/scrittura della microSD…»); un documento di
  eActivity il cui salvataggio non è riuscito resta aperto e si salva da solo
  quando la scheda torna.
- DIAG: MEM con il settore diagnostico, il workspace e l'area della v1.22.1;
  `INT` legge il LittleFS vecchio in sola lettura; `FLS` rimandata finché il
  settore diagnostico è l'ultimo blocco di quel LittleFS.

### Corretto
- **E1** (Program, Python): uscendo dall'editor con la microSD estratta il
  testo modificato si perdeva in silenzio; ora resta in memoria, si riapre e
  si salva quando la scheda torna, si scarta solo con il No della conferma.
- **E5** (migrazione): due file diversi della stessa lunghezza che finiscono
  con il loro CRC-32 (per esempio due `.pcpict`) hanno lo stesso CRC; il
  confronto e la verifica sono byte per byte.
- **E10** (salvataggio atomico, dalla v1.13.1; trovato da `fuzz_migration`):
  salvare un file nel percorso di una cartella con lo stesso nome spostava la
  cartella, con tutto il contenuto, in `<nome>.bak`. Sulla Plus, dove le
  cartelle della SD le crea anche il PC, il salvataggio ora risponde «nome
  gia' usato» e le cartelle `<file>.tmp`/`<file>.bak` non si toccano mai;
  nella copia una cartella della SD con il nome di un file della flash è un
  conflitto, una cartella con il nome del `.tmp` ferma la copia con un
  messaggio. Il Pico 2 W resta com'era (congelato).

### Limiti e compatibilità
- Chi passa da una versione **≤ v1.22.1 direttamente** a una versione futura
  con l'immagine oltre i 4 MiB **perde i file della flash interna**: passare
  prima dalla v1.23.0 e lasciare finire la copia.
- **Ritorno alla v1.22.1** dopo la copia: il workspace si legge (la sezione
  `0x0001` si conserva), i file sono sulla SD; scegliendo la flash interna la
  v1.22.1 trova il superblocco invalidato e formatta un archivio vuoto. File
  salvati di nuovo nella flash si copiano tornando alla v1.23.0.
- L'importazione del workspace della v1.8.0 resta possibile finché l'immagine
  sta sotto 0x3E0000.

### Test
- Nuovi (Plus): `flash_migration_test` (9 896 controlli), `flash_migration_v1221_test`
  (99, flash reale della v1.22.1 dal generatore `gen_littlefs_v1_22_1.cpp.txt`
  compilato contro `0c84348`), `legacy_readonly_test` (23, lettore con
  `LFS_READONLY`), `storage_split_test` (130); fuzzer `fuzz_migration` con i
  7 ingressi di E10 nel corpus (`tests/fixtures/fuzz/fuzz_migration_same_name_*.bin`).
- Cambiati: `architecture_test` (nessun percorso verso LittleFS sulla Plus,
  record e autosalvataggio senza file system), `board_profile_test` (mappa
  nuova, soffitti, UF2 sbagliato), `system_diag_test`, `internal_fs_test`,
  `lists_csv_test`, `matrix_test`, `run_matrix_v111_test`,
  `workspace_v115_test`, `program_flow_test`, `python_flow_test`.
- Simulatore: comandi `flashcopy`, `flashdir`, `reboot`, `slow`; schermate
  284–295 (`tests/sim/storage_v123.txt`); lo script `run_matrix_v111.txt`
  imposta Mode senza contare i campi di SYSTEM (schermata 60 identica).

## v1.22.1 — CONVERSION completo, catalogo delle costanti, Graph e Table alla parità

Base: `main` = `00c8de6` (v1.22.0). La v1.22.1 porta in `main` le funzioni di
**tre branch mai uniti**, adattate al codice della v1.22.0 senza unire le
versioni vecchie: `claude/blissful-albattani-1dx6nb` (CONVERSION),
`claude/physical-constants-codata-rtl5rv` (costanti) e
`claude/graph-table-parity-v118-1is1v6` (Graph e Table). Tutte le funzioni
nuove sono **solo sulla Pimoroni Pico Plus 2 W**; il **Raspberry Pi Pico 2 W
resta congelato** alla v1.16.0 (stesse modalità e schermate; l'immagine
cresce di 13 556 B per il disegno di Graph e Table nel modulo condiviso
`graph_view.cpp`). Inventario dei 30 branch:
[reports/ANALISI_FONTI_v1.22.1.md](reports/ANALISI_FONTI_v1.22.1.md);
rapporto: [reports/SVILUPPO_v1.22.1.md](reports/SVILUPPO_v1.22.1.md); guide:
[CONVERSION.md](CONVERSION.md), [PHYSICAL_CONSTANTS.md](PHYSICAL_CONSTANTS.md),
[GRAPH_PARITY.md](GRAPH_PARITY.md), [TABLE.md](TABLE.md). **Nessuna prova su
hardware fisico**: procedura [HARDWARE_TEST_v1.22.1.md](HARDWARE_TEST_v1.22.1.md)
(HW-354…HW-371).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **CONVERSION completo** (MENU › K): 77 grandezze raggruppate e 771 unità con
  i fattori esatti e le fonti, prefissi SI e IEC, conversioni non lineari (dB,
  pH, AWG, L/100 km) e derivate (fotone, E=mc², kT, moli con la massa
  molare), 19 conversioni di formato (basi, IEEE-754, numeri romani, Unicode,
  date, coordinate, colori…), taglie, valute con i tassi inseriti
  dall'utente; ricerca, SWAP, ALL, PREFIX, COPY, preferiti e recenti; il
  valore si scrive come espressione, il risultato è esatto quando possibile e
  va in Ans.
- **OPTN › CONVERT** e `valore[da]▶[a]` di Run-Matrix leggono la **stessa
  tabella**: le 106 unità della fx-CG50 danno gli stessi risultati di prima
  bit per bit; le altre unità e i prefissi si scrivono a mano
  (`10[nm]▶[eV]`, `30[dBm]▶[W]`).
- **Catalogo delle costanti**: 73 costanti CODATA 2022, esatte SI 2019 e
  astronomiche IAU in 7 gruppi, un'unica tabella per il parser (nomi della
  v1.13 invariati, alias), la cronologia e l'editor (glifi come `mₑ`, un solo
  token per `g₀`), **OPTN › CONST a due livelli** (gruppo → costante), le
  **7 pagine COSTANTI di Symbols** con valore, unità e incertezza, e le unità
  di CONVERSION che dipendono da costanti.
- **Graph e Table alla parità del capitolo 5**: **Dual Screen G+G** (V-Window
  del sotto-schermo, COPY, indicatori S/E, ZOOM sul sotto-schermo), **Graph to
  Table** (EXE nel TRACE, CHANGE, R•DEL, LISTMEM), **T+G** in Table, FORMAT
  durante lo SKETCH, suffissi ° ʳ ᵍ negli editor (OPTN › ANGLE), coordinate
  accanto al puntatore, tasto della variabile nel TRACE, immagini `.pcpict`
  **v2 a due livelli**, **cartelle** sotto `PICOCALC/PICT`, cursore del Fade
  I/O, `Graph Y=sin`; Setup con «Dual Screen».
- Glifi nuovi: ø ħ ‰ ⇄ ₕ ₖ ₘ ₙ ₚ ⊕ ☉.
- Record v12: sezioni nuove `0x0104` (Graph), `0x0106` (Table) e `0x0113`
  (preferenze di CONVERSION), scritte solo se diverse dai valori iniziali;
  parte Dual delle strisce di eActivity; chiavi nuove del `.pcgraph`.

### Corretto (solo Pimoroni Pico Plus 2 W)
- E1–E6 del branch di Graph e Table: Tangent e Norm dello SKETCH, colore del
  primo grafico, FORMAT dei grafici incollati, TRACE dopo GPH-CON, EXE nella
  lista delle funzioni, STYLE e FORMAT di Table ([GRAPH_PARITY.md](GRAPH_PARITY.md)).
- `docs/RUN_MATRIX.md` indicava 103 unità di CONVERT: la tabella ne ha sempre
  avute 106 (anche sul Pico 2 W).

### Compatibilità
- Il record della v1.22.0 si legge senza avvisi; tornando alla v1.22.0 le
  sezioni `0x0104`, `0x0106` e `0x0113` restano nel record e la v1.22.1 le
  ritrova (provato con il codice vero della v1.22.0). Le immagini a due
  livelli e le cartelle di `PICOCALC/PICT` non si aprono con la v1.22.0.

### Interno
- Tre servizi solo Plus (`FXAI_SERVICE_UNITS`, `FXAI_SERVICE_PHYSCONST`,
  `FXAI_SERVICE_GRAPHPARITY`) con il controllo della mappa del linker del
  Pico 2 W; `architecture_test` valuta gli `#if` di scheda e di servizio.
- Budget della Plus invariato (90 %): `-Os` sul codice freddo
  (`FXAI_PLUS_COLD_SIZE_SOURCES`) e sul controller di Python, con la riduzione
  della tela di casioplot spostata nel nucleo (`py::drawReduced`); immagine
  della Plus di 3 758 596 B (89,6 %, +25 672 B sulla v1.22.0).
- Test nuovi `conversion_v114_test`, `physical_constants_test`,
  `graph_v118_test`, `table_v118_test`, `workspace_v118_test`,
  `workspace_v1221_test` (record reali della v1.22.0 sulle due schede e
  ritorno alla v1.22.0); fuzzer nuovi `fuzz_conversion` e `fuzz_dual`;
  schermate 256–283 (259 rigenerata per il raggio di Bohr CODATA 2022).

## v1.22.0 — Python alla parità del capitolo 17

Base: `main` = `c055018` (v1.21.0). Sulla **Pimoroni Pico Plus 2 W** la
modalità **Python** arriva alla parità con il **capitolo 17** del manuale
fx-CG50 e passa da Base ad **Available**, con gli script sulla microSD. Il
**Raspberry Pi Pico 2 W resta congelato** alla v1.16.0 (immagine identica
salvo la stringa della versione). Analisi:
[reports/ANALISI_FONTI_v1.22.0.md](reports/ANALISI_FONTI_v1.22.0.md);
rapporto: [reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md); guide:
[PYTHON.md](PYTHON.md), [LIBRARIES.md](LIBRARIES.md); esempi:
[examples/program/py](examples/program/py). **Nessuna prova su hardware
fisico**: procedura [HARDWARE_TEST_v1.22.0.md](HARDWARE_TEST_v1.22.0.md)
(HW-334…HW-353).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Script sulla microSD** in `PICOCALC/CODE/PY` (l'archivio di Program) con
  le cartelle: elenco con i byte, RUN, OPEN, NEW con le regole dei nomi del
  manuale (1–8 lettere o cifre, niente cifra iniziale, parole riservate o
  doppioni), SHELL, DELETE con conferma, SEARCH; file salvati con CR+LF come
  la calcolatrice. Gli script della cartella `PICOCALC/PY` delle versioni
  precedenti si convertono una volta, su richiesta.
- **Editor** con le due pagine del manuale: FILE (SAVE, SAV·AS), RUN
  («Salvare ed eseguire?»), SYMBOL, CHAR, A⇔a; COMMAND (if, if·else, if·elif,
  for, for·range, while), OPERAT, JUMP (TOP, BOTTOM, LINE), SEARCH; rientro
  automatico di due spazi dopo `:`, SHIFT+EXE senza rientro, evidenziazione.
- **CATALOG** (SHIFT+4 o OPTN) con le categorie Built-in, math, random,
  casioplot, turtle, matplotl, Symbol e la ricerca per prefisso.
- **SHELL** con la storia di 200 righe (↑ ↓ evidenziano, EXE copia, ← →
  scorrono), «SHELL Initialized», errori **in rosso** con il file e la riga;
  dall'editor EXIT porta il cursore sulla riga dell'errore.
- **MicroPython** a livello EXTRA_FEATURES: f-string, testo unicode, numeri
  complessi, `collections`, **`random`**; `import` dalla **cartella dello
  script** e dalle **librerie Python** di `PICOCALC/LIB/PY` (nell'indice
  `frazioni` e `statistica`, 14 librerie in tutto), con le maiuscole come
  CPython.
- **casioplot** sulla tela di **384 × 192** punti (ridotta di 5/6 sullo
  schermo senza perdere le linee sottili), tre dimensioni del testo, colori
  controllati; **turtle** (geometria uguale a `turtle.TNavigator` di CPython)
  e **matplotl** (`plot`, `scatter`, `bar`, `hist`, `boxplot`, `text`,
  `arrow`, assi e tacche automatici, `import matplotlib.pyplot` come alias).
- Sezione `0x0114` del record **versione 2** (cartella, ultimo script).

### Corretto
- Un sorgente Python non UTF-8 (per esempio scritto sul PC in Latin-1) creava
  stringhe non valide che MicroPython leggeva oltre la fine: ora è un
  `SyntaxError` con la riga, come in CPython (anche con `exec`, `eval` e
  `compile`), trovato da `fuzz_python`.
- L'archivio dei programmi non considera più libero un nome che non è
  riuscito a controllare: un errore di lettura della SD non può più far
  scrivere NEW, COPY, MOVE o la migrazione sopra un file esistente.

### Interno
- Controller d'interfaccia della Plus ancora a `-O2` portati a `-Os`
  (−130 KB) prima di aggiungere Python: immagine della Plus di 3 732 924 B
  (89,0 %, −34 636 B sulla v1.21.0).
- `py::SdFiles` (`src/python_files.cpp`) fornisce i file per `import` alla
  modalità e ai test; turtle e matplotl sono scritti in Python
  (`src/python_modules`, `tools/python_modules.py`).
- Test nuovi `python_test` (corpus contro CPython 3.13, tartaruga contro
  CPython), `python_flow_test` (una voce del capitolo 17 per caso),
  `python_modules_test`; `fuzz_python` importa dalla SD; schermate 245–255.

## v1.21.0 — Java in Program, capitolo 8 completo

Base: `main` = `807e4dc` (v1.20.0). Sulla **Pimoroni Pico Plus 2 W**
**Program** aggiunge **Java** (sottoinsieme di Java 17, confrontato con il
JDK 21) a C, C++ e C#, completa la tabella del **capitolo 8** nei quattro
linguaggi e passa da Base ad **Available**. Il **Raspberry Pi Pico 2 W resta
congelato** alla v1.16.0 (immagine identica salvo la stringa della versione).
Analisi: [reports/ANALISI_FONTI_v1.21.0.md](reports/ANALISI_FONTI_v1.21.0.md);
rapporto: [reports/SVILUPPO_v1.21.0.md](reports/SVILUPPO_v1.21.0.md); guide:
[PROGRAM.md](PROGRAM.md), [LIBRARIES.md](LIBRARIES.md); esempi:
[examples/program](examples/program/README.md). **Nessuna prova su hardware
fisico**: procedura [HARDWARE_TEST_v1.21.0.md](HARDWARE_TEST_v1.21.0.md)
(HW-314…HW-333).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Java** interpretato dal sorgente: file `.java` in `PICOCALC/CODE/JAVA`,
  progetti con i **pacchetti come cartelle** (`util/Util.java` con
  `package util;`), RUN da qualsiasi file del progetto. Classi con l'accesso
  controllato, ereditarietà, classi astratte, interfacce con metodi `default`
  e `static`, classi interne, locali e anonime, **generici con la
  cancellazione** (campi `static` e inizializzazione condivisi, tipi grezzi),
  `record`, `enum` con campi e metodi, `sealed`, lambda e riferimenti a
  metodo, `switch` con le frecce e `yield`, `var`, `instanceof` con il
  modello, blocchi di testo, autoboxing con la cache, inizializzazione delle
  classi al primo uso con `ExceptionInInitializerError`.
- **Eccezioni come il JDK**: pile con le righe `at Classe.metodo(File.java:N)`,
  `Caused by:`, `... N more`, `Suppressed:` del try-with-resources,
  `NullPointerException` con i messaggi della JEP 358; un'eccezione non
  catturata stampa il testo del JDK, esce con il codice 1 e apre l'editor
  sulla riga.
- **Libreria `java.*`**: `String` con le espressioni regolari, `StringBuilder`,
  wrapper, `Math`/`StrictMath` (fdlibm), `Character`, `String.format`/`printf`
  con i controlli del Formatter del JDK, `Scanner`, `Random` con la sequenza
  del JDK, `ArrayList`, `LinkedList`, `ArrayDeque`, `HashMap` nell'ordine del
  JDK, `LinkedHashMap`, `TreeMap`, `HashSet`, `TreeSet`, `PriorityQueue`,
  `Collections`, `Arrays`, `Objects`, `Optional`, `java.util.function`, file
  nella cartella del programma; `Double.toString` con le cifre del JDK; la
  libreria `fx` anche in Java (`Fx.…`).
- **Librerie Java** in `PICOCALC/LIB/JAVA` con `import`: `frazioni`,
  `polinomi` (dipende da `frazioni`) e `statistica` nell'indice (12 librerie);
  esempi `Polinomi.java` e `Statistiche.java`.
- **Capitolo 8 completo** nei quattro linguaggi: NEW con **sette modelli** per
  linguaggio (anche per i progetti) e la **password**, `*` dei file protetti,
  **RECENT** (F5 della pagina 3) che riapre alla riga e colonna salvate,
  **file senza nome senza SD** nel linguaggio di SET UP, **numeri di riga**
  facoltativi, **JUMP › MATCH** con le parentesi senza compagna in rosso,
  sostituzione **una per volta** (SÌ, NO, TUTTI), **MENU** dei costrutti e
  delle funzioni `fx`, **CHAR** con 52 simboli UTF-8, **CALLS** nel DEBUG con
  la scelta della cornice e le sue variabili, «SD in sola lettura
  (protezione)» distinta da «SD piena: liberare spazio». SET UP: Linguaggio,
  Numeri di riga, Ricerca (Aa=aa). Sezione `0x010A` **versione 3**.
- L'editor disegna i caratteri UTF-8 interi; la console espande le
  tabulazioni.

### Corretto
- Sul dispositivo i reali avevano al massimo 9 cifre esatte in `printf` (C),
  `cout` (C++) e `ToString` (C#): la Plus usa ora il printf della newlib
  (difetto della v1.20.0 non visibile nei test sul PC; da provare con
  HW-316).

### Test
- Suite nuova `program_java_ref_test` (6 tabelle del JDK: `Double.toString`
  e `Float.toString` su 131 685 casi, `String.format`, `Random`, ordine delle
  collezioni, `Character`); `program_corpus_test` con 33 programmi Java
  identici a javac/java 21 (uscita e codice d'uscita), 84 in tutto; i 28
  modelli confrontati con gcc, g++, Mono e javac/java; `program_flow_test`,
  `program_lang_test` (LJ, CALLS), `code_store_test` (SD in sola lettura con
  una scheda protetta simulata). Fuzzer nuovo `fuzz_java`. Simulatore con
  `sd off|on|ro`; screenshot 224–244, 6 rigenerati (Program non più «Base»,
  barra del DEBUG su due pagine, RECENT, SET UP).
- Il cancello ha trovato con UBSan un trabocco dell'`int` in
  `Random.nextInt(bound)` (corretto) e la prova finale del formattatore 13
  differenze dal JDK (corrette, corpus `FormatoLimiti`).

## v1.20.0 — Program sulla microSD: C, C++, C# e librerie

Base: `main` = `bcd28af` (v1.19.0). Sulla **Pimoroni Pico Plus 2 W**
**Program** usa la microSD: i programmi **C, C++ e C#** sono file sorgente
standard in `PICOCALC/CODE/<LING>`, con un gestore dei file, un editor per il
codice, il DEBUG, la libreria `fx` completa e un **gestore delle librerie**.
Program resta **Base** fino a Java (v1.21.0). Il **Raspberry Pi Pico 2 W resta
congelato** alla v1.16.0. Analisi: [reports/ANALISI_FONTI_v1.20.0.md](reports/ANALISI_FONTI_v1.20.0.md);
rapporto: [reports/SVILUPPO_v1.20.0.md](reports/SVILUPPO_v1.20.0.md); guide:
[PROGRAM.md](PROGRAM.md), [LIBRARIES.md](LIBRARIES.md); esempi:
[examples/program](examples/program/README.md). **Nessuna prova su hardware
fisico**: procedura [HARDWARE_TEST_v1.20.0.md](HARDWARE_TEST_v1.20.0.md)
(HW-296…HW-313).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Programmi sulla microSD** come sorgenti standard senza righe aggiunte
  (`.c/.h`, `.cpp/.hpp`, `.cs`), progetti = cartelle (fino a 64 file);
  salvataggi atomici (una SD tolta lascia il file vecchio intatto), «Inserire
  la scheda SD», «SD piena»; nella flash solo impostazioni, file recenti e
  cursore (sezione `0x010A` versione 2). Migrazione dei `.pcprog` e degli
  script della v1.17.0 da flash e SD.
- **Gestore dei file**: EXE, EDIT, NEW (file, progetto, cartella dai
  modelli), DEL, DEL-ALL con conferma, SEARCH dall'inizio del nome, RENAME,
  COPY, MOVE, SORT, password chiesta per EDIT e DEBUG (non per RUN).
- **Editor**: numeri di riga, evidenziazione, rientro automatico, parentesi
  corrispondente, FIND/REPLACE, UNDO/REDO, JUMP, ERR, copia/incolla, SAVE·AS,
  **file fino a 4 MB a blocchi** (256 KB per intero).
- **RUN** a passi con input, Ctrl+D (fine dell'input), AC = Break, errori con
  file, riga e colonna e cursore sull'errore, GRAPH per i disegni.
- **DEBUG**: STEP, OVER, OUT, CONT, punti d'interruzione (BRK) che scattano
  all'ingresso della riga, pila delle chiamate, VARS con oggetti, array e
  contenitori espandibili, AC in pausa.
- **Nucleo dell'interprete nuovo** per C11, C++17 e C# 10 in sottoinsieme
  (tabelle LK/LC/LP/LS dell'analisi): macchina a pila iterativa, heap con GC,
  eccezioni, puntatori controllati, classi, template e generici, lambda,
  librerie standard (stdio/stdlib/string/math; string, iostream, iomanip,
  fstream, sstream, contenitori e algoritmi; Console, Math, Convert,
  collezioni, StringBuilder, File e stream); file confinati nella cartella del
  programma. Funzioni della libreria utilizzabili come puntatori a funzione e
  delegati.
- **Libreria `fx`** in C (`fx_…`), C++ (`fx::…`) e C# (`Fx.…`): calcolo anche
  esatto, variabili, liste, matrici, testo e tasti, grafica come i comandi
  del capitolo 8, statistiche 1-Var e 2-Var, 12 regressioni, distribuzioni,
  finanza (TVM, flussi di cassa, ammortamento, tassi, giorni).
- **Gestore delle librerie** (Program › LIB): INFO, INST dall'indice
  (Wi-Fi + HTTPS con mbedTLS, impronte SHA-256 controllate durante lo
  scaricamento), UPD (versione più vecchia solo con conferma), DEL con avviso
  sulle librerie che ne dipendono, VERIF, LOCAL da `LIB/IMPORT`; dipendenze
  semver con conflitti e cicli rifiutati, firmware minimo, installazione
  atomica con giornale e recupero dopo un'interruzione; indice nella cache per
  l'uso senza rete. URL dell'indice in SET UP.
- Cartella **`libraries/`** con l'indice e 9 librerie (C: matrici,
  statistica, trasformazioni; C++: frazioni, geometria2d, polinomi; C#:
  finanza, matrici, statistica), `tools/libraries.py` (impronte e indice),
  `tools/picocalc_link.py send-library`.
- Esempi completi in `docs/examples/program` (equazioni di secondo grado,
  trasformazioni con le matrici, statistiche di un CSV, duello a turni, uso di
  una libreria installata).

### Corretto
- Geometry: un `.pcgeo` della v1.17.0 con il centro della vista oltre 1e150
  si apriva ma, salvato nel formato 2, non si rileggeva (trovato da
  `fuzz_modes`).

### Test
- Suite nuove (solo Plus): `program_lang_test` (un caso per costrutto e il
  debugger), `program_corpus_test` (51 programmi confrontati byte per byte con
  gcc, g++ e Mono), `code_store_test`, `lib_manager_test`, `libraries_test`,
  `program_flow_test`, `https_lib_test` (server HTTPS locale),
  `libraries_index_test`. Fuzzer nuovi `fuzz_c`, `fuzz_cpp`, `fuzz_cs`,
  `fuzz_libjson`, `fuzz_http`, `fuzz_codestore`. Screenshot 203–223; 141 e 142
  rigenerati (la Program della v1.17.0).

## v1.19.0 — Geometry alla parità

Base: `main` = `a7c861b` (v1.18.0). Sulla **Pimoroni Pico Plus 2 W**
**Geometry** arriva alla **parità completa** con il capitolo 14 del manuale
fx-CG50 e passa da Base ad **Available**. Il **Raspberry Pi Pico 2 W resta
congelato** alla v1.16.0 (immagine identica salvo la stringa della versione).
Analisi e tabella di parità: [reports/ANALISI_FONTI_v1.19.0.md](reports/ANALISI_FONTI_v1.19.0.md);
rapporto: [reports/SVILUPPO_v1.19.0.md](reports/SVILUPPO_v1.19.0.md); guida:
[GEOMETRY.md](GEOMETRY.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.19.0.md](HARDWARE_TEST_v1.19.0.md) (HW-272…HW-295).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Menu a tendina** F1 File/View, F2 Edit/Option/Properties, F3 Draw/Draw Spec,
  F4 Construct, F5 Transform, F6 Animate con le schede (◀ ▶) e le cifre;
  puntatore con passo rotondo, salti 1–9 e i tasti diretti (+ − . x * v, DEL,
  AC, OPTN, SHIFT F3, SHIFT MENU, SHIFT 5); Key Help in tre schermate.
- **Draw** (Point anche legato a una curva, Line Segment, Infinite Line, Ray,
  Vector, Circle, Arc, SemiCirc, 3-Point Arc) e **Draw Spec** (Triangle, Isosc
  Triangle, Rectangle, Square, Polygon, Regular n-gon, Function f(x)) con le
  figure che restano isoscele, rettangoli, quadrati e regolari.
- **Construct** (Perp Bisector, Perpendicular, Midpoint, Intersection, Angle
  Bisector, Parallel, Tangent, Attached Angle) e **Transform** (Reflection,
  Translation con i valori o con un vettore, Rotation, Dilation, Symmetry):
  costruzioni e immagini **restano legate** ai genitori (grafo delle
  dipendenze con ricalcolo incrementale); casi degeneri con tolleranze
  dichiarate (oggetti indefiniti che tornano).
- **Casella di misura** (OPTN): coordinate, lunghezza, pendenza, direzione,
  angolo e supplementare, incidenza, tangenza, congruenza, area, perimetro,
  equazione, componenti, raggio, circonferenza, angolo di rotazione, fattore;
  un valore scritto cambia la figura e la **blocca** (risolutore a passi con
  AC; vincoli incompatibili rifiutati); PASTE delle misure che si aggiornano,
  Expression con @n, Label, Number Format.
- **Option e Properties**: Text, Clr Constraint, Show All/Hide, Area Calc,
  ordine di disegno, Fade I/O, Store/Recall/Clear Picture (Pict 1–20); **FORMAT**
  con cinque tratti, sette colori, aree Normal/Lighter, colore del testo.
- **Edit**: Undo/Redo, Select All/Deselect All/Select Figure, Delete con i
  dipendenti, Clear All; spostamento della selezione. **View**: Zoom Box, Pan,
  Scroll, Zoom In/Out, Zoom to Fit, assi e griglia, V-Window; File › Option e
  SET UP (Number Format, angolo, unità di lunghezza, griglia, assi).
- **Animate**: Add/Replace Animation su segmenti, rette, semirette, vettori,
  circonferenze, archi e funzioni; Trace; Edit Animation (Steps, t0, t1,
  Times); Go (once/repeat) con AC; tabella delle misure con STORE › LIST e
  STORE › STAT (Statistics).
- File **`.pcgeo` versione 2** e sezione `0x0110` versione 2; i file e la
  sezione della v1.17.0 si leggono (migrati in punti e figure legate).

### Corretto
- Trovati dal fuzzing (`fuzz_geometry`) nel codice nuovo e corretti prima della
  pubblicazione: punti non rimessi a posto dopo un'animazione con dei blocchi;
  blocchi non risolti dopo il cambio dell'angolo di una rotazione.
- Trovato da AddressSanitizer: STORE › STAT della tabella usava la schermata
  di Geometry dopo averla chiusa aprendo Statistics.
- `tools/fuzz/run_fuzz.sh` si fermava con più di 3 000 stringhe nei test.

### Test
- **`geometry_test`** (nucleo, un caso per voce, proprietà su costruzioni
  casuali, migrazione della v1.17.0) e **`geometry_flow_test`** (tasti della
  PicoCalc sul firmware completo, un caso per voce) nuovi; `architecture_test`
  (Geometry Available, nucleo senza interfaccia), `apps_init_test`; fuzzer
  **`fuzz_geometry`** (formato e sequenze di comandi con le invarianti);
  screenshot 175–202 (144 e 172 rigenerati).

## v1.18.0 — Statistics alla parità, Distribution Base

Base: `main` = `aa2923c` (v1.17.0). Sulla **Pimoroni Pico Plus 2 W**
**Statistics** arriva alla **parità completa** con il capitolo 6 del manuale
fx-CG50 e **Distribution** (capitolo 18) entra nel registro come modalità
**Base**. Il **Raspberry Pi Pico 2 W resta congelato** alla v1.16.0 (immagine
identica salvo la stringa della versione). Analisi e tabella di parità:
[reports/ANALISI_FONTI_v1.18.0.md](reports/ANALISI_FONTI_v1.18.0.md);
rapporto: [reports/SVILUPPO_v1.18.0.md](reports/SVILUPPO_v1.18.0.md); guide:
[STATISTICS.md](STATISTICS.md), [DISTRIBUTION.md](DISTRIBUTION.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.18.0.md](HARDWARE_TEST_v1.18.0.md) (HW-246…HW-271).

### Nuovo (solo Pimoroni Pico Plus 2 W)
- **Editor delle liste** su tre pagine (GRAPH CALC TEST INTR DIST / SRT-A SRT-D
  DEL DEL-ALL INS / ADD JUMP COLOR FILE CSV): ordinamento di più liste con la
  lista base, inserimento sopra e sotto, JUMP, **colori** delle liste,
  **formule nella testa** con ricalcolo automatico e Circular ERROR, List File
  dall'editor, CSV dalla barra.
- **StatGraph1–3** con SET (20 tipi: Scatter, xyLine, NPPlot, Pie, Hist,
  MedBox, N-Dist, Broken, 11 regressioni, Bar), DefG, SELECT, Mark Type, Graph
  Color, Color Link, Outliers, Start/Width, % Sto List, Stick Style; Stat Wind
  Auto/Manual, TRACE, V-Window, CALC dal grafico.
- **CALC**: 1-VAR e 2-VAR con le frequenze, Q1Q3 Type Std/OnData; **12
  regressioni** (anche a+bx, **Sin** e **Logistic**, calcolate a passi con AC)
  con r, r², MSe secondo il manuale, residui nella Resid List, COPY nell'elenco
  Y1–Y20 di Graph, DRAW.
- **TEST** (Z 1-S/2-S/1-P/2-P, t 1-S/2-S con Pooled, LinearReg t, χ² GOF con
  CNTRB, χ² 2-way con la matrice attesa, 2-Sample F, ANOVA a una e due vie con
  il grafico d'interazione), **INTR** (Z e t), **DIST** con le 24 funzioni (PD,
  CD, inverse; Data List/Variable; Ans, ListAns, Save Res; DRAW con l'area).
- **SET UP** di Statistics; **VARS › STAT** in Run-Matrix con X, Y, GRAPH,
  PTS, INPUT, TEST, INTR, DIST (valori dell'ultimo calcolo); x̂( e ŷ( per i 12
  tipi.
- **Distribution** (MENU › O, 24ª icona, Base): le 24 funzioni con Data
  Variable/List, Ans/ListAns, Save Res, DRAW, AC; sezione `0x0117`; stesso
  nucleo (`dist_core`) del DIST di Statistics.
- Record v12: sezioni `0x0101` (Statistics) e `0x0117` (Distribution).
- Nucleo `stat_engine` e `dist_core` verificati contro **scipy, numpy e
  statsmodels** (`tools/stat_reference.py`, 483 valori, tolleranze dichiarate).

### Corretto
- Trovati dal fuzzing (`fuzz_stats`) nel codice nuovo e corretti prima della
  pubblicazione: risultati infiniti con dati enormi (ora Math ERROR), InvN con
  la coda destra e un'area minuscola, F C.D con gradi di libertà enormi (NaN).

### Test
- `statistics_test` esteso (nucleo contro i riferimenti), **`statistics_flow_test`**
  nuovo (un caso per voce), Distribution in `apps_init_test`, `base_modes_test`,
  `base_flow_test`; `architecture_test` (Distribution Base solo sulla Plus,
  motore DIST unico, Pico 2 W con 23 modalità); fuzzer **`fuzz_stats`**;
  screenshot 148–174 (52, 53 e 84 rigenerati: editor e VARS › STAT nuovi).

## v1.17.0 — base di tutte le modalità

Base: `main` = `eb2338a` (v1.16.0). Ogni modalità del registro si apre, fa il
suo lavoro principale, salva e rimette a posto il suo stato ed esce senza
perdite di memoria. Sulla **Pimoroni Pico Plus 2 W** arrivano dieci modalità
nel nuovo stato **Base** (aperte e usabili, parità con la fx-CG50 non ancora
completa). Il **Raspberry Pi Pico 2 W resta congelato** alla v1.16.0 (solo una
correzione condivisa). Dalla v1.18.0 una modalità per versione arriva alla
parità completa, a partire da Statistics. Analisi:
[reports/ANALISI_FONTI_v1.17.0.md](reports/ANALISI_FONTI_v1.17.0.md);
rapporto: [reports/SVILUPPO_v1.17.0.md](reports/SVILUPPO_v1.17.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.17.0.md](HARDWARE_TEST_v1.17.0.md) (HW-220…HW-245).

### Nuovo
- **Stato Base** nel registro (`AppStatus::Base`, `isOpen()`): la modalità si
  apre come una Available, con un triangolo ambra sull'icona e «EXE: apri
  (base)»; Available resta riservato alla parità completa.
- Dieci modalità **Base**, solo sulla Pimoroni Pico Plus 2 W, ognuna sul guscio
  comune con la sua sezione del record, il suo tipo di file in MEMORY › FILES e
  le operazioni lunghe interrompibili con AC:
  - **Spreadsheet** (MENU › 4): celle A1…Z999, numeri, testi, formule `=` con
    riferimenti relativi e assoluti e intervalli (Sum, Mean, Min, Max,
    Median…), ricalcolo automatico a passi, «Circular ERROR», EDIT › COPY,
    CUT, PASTE, FILL, CLEAR su blocchi, colonna ↔ List, file `.pcsheet`
    ([SPREADSHEET.md](SPREADSHEET.md));
  - **Dyna Graph** (MENU › 6): funzione con un coefficiente variabile,
    Start/End/Pitch di VARS › DYNA, animazione sulla V-Window di Graph con tre
    velocità, Cont/Stop, file `.pcdyna` ([DYNA_GRAPH.md](DYNA_GRAPH.md));
  - **Recursion** (MENU › 8): an+1 e an+2 con a0/a1, tabella con Σan, grafico
    dei punti e ragnatela; la formula an+1 della v1.13.0 resta la stessa
    variabile; file `.pcrecur` ([RECURSION.md](RECURSION.md));
  - **Conic Graphs** (MENU › 9): parabole, circonferenza, ellisse, iperboli;
    disegno, TRACE, G-SOLVE (vertice, fuoco, centro, raggio, asintoti,
    eccentricità); file `.pcconic` ([CONIC_GRAPHS.md](CONIC_GRAPHS.md));
  - **Program** (MENU › B): programmi C, C++ e C# sul nucleo della v1.15.0,
    elenco, NEW con il modello del dialetto, editor con la sintassi colorata,
    RUN con input e AC, errori con riga, colonna e cursore, grafici in Graph;
    file `.pcprog` (dialetto nella prima riga) e `.c/.cpp/.cs` ([PROGRAM.md](PROGRAM.md));
  - **Financial** (MENU › C): interesse semplice e composto sulle variabili
    di VARS › TVM (BGN/END), flussi di cassa (NPV, IRR, PBP, NFV),
    ammortamento, conversione dei tassi, giorni tra due date, →Ans; file
    `.pcfin` ([FINANCIAL.md](FINANCIAL.md));
  - **Link** (MENU › E): invio e ricezione su USB seriale del workspace e dei
    file in pacchetti `.pclink` (trame con CRC-32, conferme, ritrasmissione,
    Time Out, AC), APPLY con conferma; strumento **`tools/picocalc_link.py`**
    per il PC (send, receive, list) ([LINK.md](LINK.md));
  - **Geometry** (MENU › H): punti, segmenti, rette, circonferenze, poligoni;
    selezione, MOVE, MEASURE, ZOOM, PAN; file `.pcgeo` ([GEOMETRY.md](GEOMETRY.md));
  - **Picture Plot** (MENU › I): sfondo `.pcpict`, punti numerati con il
    cursore, List 1/List 2, regressione di Statistics sopra lo sfondo; file
    `.pcplot` ([PICTURE_PLOT.md](PICTURE_PLOT.md));
  - **Python** (MENU › L): **MicroPython v1.24.1** (licenza MIT,
    `third_party/micropython`), SHELL con blocchi e cronologia, script `.py`,
    `input()`, AC → KeyboardInterrupt, esecuzione a passi su una pila propria,
    heap separato (512 KB in PSRAM, 48 KB in SRAM), modulo `casioplot`
    ([PYTHON.md](PYTHON.md)).
- Record del workspace **v12** (solo Plus): firma di scheda e versione, CRC-32
  per sezione; una sezione di modalità danneggiata viene isolata (la modalità
  riparte dai valori iniziali con «Data ERROR: dati danneggiati di …») invece
  di rendere illeggibile il record; migrazione dal record v11 della v1.16.0
  ([STORAGE.md](STORAGE.md)).
- Strisce dell'eActivity Conics, Recur, Dynamic Graph, Financial,
  SpreadSheet, Geometry e Picture Plot disponibili sulla Plus (parti `0x40 +
  AppId`).
- Servizio **ModeCore** (nuclei puri delle modalità Base, `mode_codec.hpp`);
  `ui::TypedFileMenu` e campi dei moduli nel guscio comune; porta USB seriale
  nella piattaforma (`Platform::serialPort`, solo Plus).

### Corretto
- Conversion non segnava Ans da salvare: un risultato portato in Ans si
  perdeva con un riavvio prima di un altro salvataggio (trovato da
  `apps_init_test`; correzione condivisa con il Pico 2 W).

### Cambiato
- Tipi di file della Plus: Spreadsheet usa `.pcsheet` (prima `.sheet`, mai
  scritto), Program apre anche `.pcprog`; nuovi tipi Dyna Graph, Recursion,
  Conic Graphs, Financial e Link ([FILE_FORMATS.md](FILE_FORMATS.md)). Il
  Pico 2 W tiene la tabella della v1.16.0.
- La schermata «non disponibile» di E-CON4 sostituisce lo screenshot 19 (le
  modalità aperte non hanno più quella schermata); MEMORY › FILES e il menu
  delle strisce mostrano i tipi nuovi della Plus (screenshot 105, 106, 115).

### Test
- `apps_init_test` (due profili): ogni modalità aperta in sette casi
  d'inizializzazione con sei controlli, comprese le perdite dell'allocatore.
- `base_modes_test`, `base_flow_test`, `workspace_v117_test`, `link_tool_test`
  (solo Plus); fuzzer `fuzz_sheet`, `fuzz_link`, `fuzz_modes`, `fuzz_python`;
  `architecture_test` controlla lo stato Base, ModeCore e il congelamento del
  Pico 2 W; 20 screenshot nuovi (128–147).

## v1.16.0 — eActivity su entrambe le schede; Raspberry Pi Pico 2 W congelato

Base: `main` = `08a4e6a` (v1.15.0). Milestone **M2**: eActivity alla parità
con il capitolo 10 del manuale fx-CG50 sul **Raspberry Pi Pico 2 W** e sulla
**Pimoroni Pico Plus 2 W**. Con questa versione il Pico 2 W è **congelato**:
le versioni successive aggiungono modalità solo alla Plus. Analisi:
[reports/ANALISI_FONTI_v1.16.0.md](reports/ANALISI_FONTI_v1.16.0.md);
rapporto: [reports/SVILUPPO_v1.16.0.md](reports/SVILUPPO_v1.16.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.16.0.md](HARDWARE_TEST_v1.16.0.md) (HW-202…HW-219).

### Nuovo
- **eActivity** (MENU › 3), Available su entrambe le schede:
  - elenco dei documenti `PICOCALC/EACT/*.pceact` con cartelle fino a tre
    livelli; OPEN, NEW (nomi A–Z 0–9 { } ' ~), DELETE («Delete eActivity?»),
    SEARCH («Not Found»), MEMO con JUMP, EDIT, DETAIL, DELETE, DEL-ALL;
  - righe di **testo** (255 byte, a capo sulle parole, EXE a capo, A⇔a, CHAR,
    AC sulla riga visualizzata) con **espressioni Math** incorporate (MATH e
    modelli, senza a capo);
  - righe di **calcolo** valutate dal nucleo di Run-Matrix (forme esatte, S⇔D
    da OPTN) e **ricalcolo** delle righe seguenti fino alla riga di **stop**, a
    passi, interrompibile con AC («Break»);
  - INSERT (TEXT, CALC, STOP, PICTURE), DEL-LINE con conferma, JUMP,
    SHIFT ↑/↓, COLOR › MARKER e › CHAR, **memo** (una per riga, colore,
    Catalog, VIEW, DETAIL, «Only one memo allowed per line.»);
  - **immagini** `.pcpict` di `PICOCALC/PICT` e `PICOCALC/CAPT` con FORMAT
    (Line Style, Line Color, Clear);
  - **strisce** (24 tipi del manuale): RUN, Graph, Graph Editor, Table
    Editor, Stat Graph, List Editor, Solver, Notes, Matrix Editor, Vector
    Editor, Simul Equation, Poly Equation, 3D Graph, 3D Graph Editor; ogni
    striscia conserva i propri dati, la modalità si apre con la barra di stato
    azzurra e torna con SHIFT ' o MENU; SHIFT , cambia applicazione; FILE ›
    SIZE; le strisce di modalità non disponibili (o di versioni future) sono
    conservate e mostrate «non disponibile»;
  - memorie Mat/Vct/List **separate per documento** ('MAT/VCT, 'LIST);
    SAVE, SAVE·AS con sovrascrittura, OPT, CAPACITY, «Salvare il file?»;
  - limite del documento aperto: **24 KB** sul Pico 2 W, **256 KB** sulla
    Plus; oltre, «Memory ERROR» e il documento resta com'era.
- Record del workspace: sezione `0x0102` (cartella, ultimo file, dati del menu
  principale durante un documento o una striscia, rimessi a posto dopo
  un'interruzione di alimentazione). Formato del documento in
  [FILE_FORMATS.md](FILE_FORMATS.md).
- Codifica del workspace **per parti** (Graph, Table, Lists, Equation,
  Matrices, Graph3D, History) con la garanzia forte.
- Sessione da striscia nel `Context` (le modalità aprono la schermata della
  striscia senza conoscere eActivity).

### Cambiato
- Barra F1–F6 a più pagine: «▶» per la pagina seguente (il font non ha «▷»).
- Pico 2 W: eActivity e i sorgenti fuori dai percorsi di calcolo e di disegno
  sono compilati con `-Os`; immagine più piccola della v1.15.0 nonostante
  eActivity ([BUILD_STATUS.md](BUILD_STATUS.md)).
- Errori della fx-CG50 come titolo della finestra: «Not Found», «No MEMO»,
  «Invalid Name», «Break».

### Test
- `eactivity_test` (una prova per ogni voce E01–E56, due profili),
  `fuzz_eactivity` (documenti e controller guidato da tasti); `architecture_test`
  fallisce se le modalità Available del Pico 2 W cambiano dopo la v1.16.0;
  20 screenshot nuovi (108–127), i 97 precedenti identici.

## v1.15.0 — fondamenta comuni delle modalità

Base: `main` = `72d0921` (v1.14.0 + recap). Nessuna modalità nuova: le
modalità Available sono quelle della v1.14.0 su entrambe le schede. Prima
milestone (M1) del piano che porta il Pico 2 W alla v1.16.0 con eActivity e la
Pimoroni Pico Plus 2 W fino alla parità delle modalità realizzabili. Analisi:
[reports/ANALISI_FONTI_v1.15.0.md](reports/ANALISI_FONTI_v1.15.0.md);
rapporto: [reports/SVILUPPO_v1.15.0.md](reports/SVILUPPO_v1.15.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.15.0.md](HARDWARE_TEST_v1.15.0.md) (HW-190…HW-201).

### Nuovo
- **Modalità e servizi per scheda** (F1): opzioni `FXAI_MODE_<NOME>` e
  `FXAI_SERVICE_<NOME>` in `cmake/fxai_sources.cmake`, campo `boards` nel
  registro; sul Pico 2 W le modalità della Plus mostrano «Non disponibile sul
  Raspberry Pi Pico 2 W: richiede la Pimoroni Pico Plus 2 W (flash e RAM).»
- **Controllo dell'immagine bloccante**: superare la partizione o il margine
  (32 KiB sul Pico 2 W, 10 % sulla Plus) è un errore del build, come un oggetto
  o un simbolo di una modalità esclusa nella mappa del linker.
- **Record del workspace v11** (F2): coda di sezioni TLV; le sezioni di
  modalità che il firmware non ha (o di versioni più nuove) sono conservate e
  riscritte intatte; lettura v1–v10 invariata (nuova fixture della v1.14.0).
- **File tipizzati** (F3): tabella dei tipi per scheda (`PICOCALC/EACT` su
  entrambe; `PROG`, `SHEET`, `PY`, `GEOM`, `PPLOT` sulla Plus), intestazione con
  versione e CRC, testo UTF-8 per sorgenti e script, API comune atomica,
  `FileDialog` unico (regola dei nomi, sovrascrittura, ricerca, conferma),
  **MEMORY › F3 FILES** con i file per tipo ([FILE_FORMATS.md](FILE_FORMATS.md)).
- **Guscio comune** `ModeShell` (F4): pila di schermate, barra F1–F6 da tabella
  con sottomenu/pagine/SHIFT, lista, conferma, richiesta di valore, SET UP da
  tabella, VARS e CATALOG dai resolver; **TABLE** portata sul guscio con gli
  stessi screenshot.
- **Editor di testo multiriga** (F5) con a capo, ricerca, salto alla riga,
  clipboard di testo del `Context`, limiti per scheda.
- **StepTask** (F6): lavoro a passi con budget di unità e di tempo, AC →
  «Break», avanzamento; il calcolo progressivo del **3D Graph** passa al
  runner con lo stesso budget (screenshot identici).
- Solo **Pimoroni Pico Plus 2 W**: grafico 2D condiviso a schermo diviso (F7),
  `BindingResolver` con celle A1…Z999, intervalli e nomi legati dallo stesso
  lexer e «Circular ERROR» (F8), **nucleo dell'interprete dei programmi in C,
  C++ e C#** (F9, decisione dell'utente per Program).

### Strumenti
- `tools/map_sizes.py` (dimensioni per modulo dalla mappa del linker),
  `tools/sim_compare.py` (confronto pixel per pixel di tutti gli screenshot e
  compressione senza perdita); fuzzing: `fuzz_typedfile`, `fuzz_texteditor`,
  `fuzz_program`, `fuzz_workspace` con le sezioni, `fuzz_expr` con celle e nomi
  legati; `FUZZ_ONLY` in `run_fuzz.sh`.

## v1.14.0 — completamento totale di 3D Graph

Base: tag `v1.13.1` (commit `62b3f8f` = `main`). Il **3D Graph** raggiunge la
parità con la fx-CG50 (capitolo 16 del manuale software, OS 3.x): ogni voce
della tabella di parità è presente o è una differenza inevitabile
documentata. Analisi: [reports/ANALISI_FONTI_v1.14.0.md](reports/ANALISI_FONTI_v1.14.0.md);
rapporto e tabella finale: [reports/SVILUPPO_v1.14.0.md](reports/SVILUPPO_v1.14.0.md);
guida: [GRAPH3D.md](GRAPH3D.md). **Nessuna prova su hardware fisico**:
procedura [HARDWARE_TEST_v1.14.0.md](HARDWARE_TEST_v1.14.0.md) (HW-170…HW-189).

### Nuovo
- **Tipi di grafico**: modelli Line (EXPRESS, VECTOR, P&V, POINTS), Plane
  (EXPRESS, VECTOR, POINTS), Sphere (FACTOR, EXPAND), Cylinder, Cone con le
  condizioni «Invalid Setting» del manuale; input diretto Z=, Param (Xst,
  Yst, Zst in S e T), Rot X e Rot Y (solidi di rotazione); fino a tre grafici
  di tipo qualsiasi nella stessa scena.
- **Lista**: `1:`…`3:` con il `:` evidenziato, SELECT, DELETE con conferma,
  TYPE e ←/→, schermata Select Template, 3D-GMEM STORE/RECALL 1–20, DRAW o
  EXE, FORMAT con Line Color e Area Color (Clear compreso).
- **V-Window 3D**: X/Y/Z, Xgrid/Ygrid (2–50), S/T con Sgrid/Tgrid, Angle θ e
  φ in gradi, INITIAL, 3D-VMEM 1–6, «Out of Domain» e «Invalid Setting».
- **SET UP** della modalità: Axes, Box, Label, Plot/LineCol, Input/Output,
  Angle, Display; tasti • e , sul grafico.
- **Grafico**: rotazione con i tasti (θ e φ della V-Window), ROTATE
  automatico (due giri, AC), ZOOM IN/OUT/VIEW-X/VIEW-Y/VIEW-Z/ORIGINAL,
  SKETCH (Cls, Plot, Text), PICTURE STORE (Pict 1–20), CAPTURE (SHIFT 7),
  G⇔T; superficie nell'Area Color con il reticolo nel Line Color, scatola,
  etichette e indicatore degli assi.
- **TRACE** su ogni tipo con X/Y/Z, Next/Back e finestra delle coordinate.
- **G-Solve**: CROSS (sezioni analitiche X/Y/Z, UP/DOWN, viste), INTSECT
  (retta–retta, retta–piano, piano–piano; NOT FOUND, INFINITE) e RELATION
  (intersecanti, perpendicolari, parallele, sghembe, coincidenti…).
- **MEMORY**: cancellazione separata di 3D Graph, 3D G-Mem e 3D V-Win.

### Motore e memoria
- `graph3d_model` (nuovo, puro): modello, validazione, geometria canonica,
  INTSECT/RELATION analitici, codifica delle G-Mem e del record.
- `graph3d` (riscritto): reticoli di ogni tipo, taglio esatto al box,
  proiezione θ/φ, z-buffer condiviso da superfici, reticoli e rette (PSRAM)
  o pittore (SRAM), sezioni CROSS; calcolo progressivo interrotto da AC;
  immagine della scena in PSRAM per TRACE/SKETCH.
- Limiti: 50 punti per lato con la PSRAM, 25 senza; 3D G-Mem 64 KB / 12 KB;
  Memory ERROR senza memoria trattenuta.

### Workspace
- **Record v10**: il blocco 3D della versione 5 non è più scritto in mezzo al
  record; il nuovo stato del 3D Graph va in coda. I record v5–v9 vengono
  convertiti (Z1–Z3 → grafici Z=, griglia in punti, yaw/pitch → θ/φ con la
  stessa orientazione). Fixture nuova `tests/fixtures/workspace_v1_13_1_graph3d.inc`
  generata con i sorgenti della v1.13.1.

### Test e strumenti
- `tests/graph3d_v114_test.cpp` (541 controlli per profilo), `graph3d_test`
  portato alla nuova API, `oom_test`, `architecture_test` (gruppo 3D),
  `limits_smoke`; fuzzing `tools/fuzz/fuzz_graph3d.cpp` (ha trovato una
  conversione di NaN in `int` con coordinate enormi, corretta con un test);
  simulatore `tests/sim/graph3d_v114.txt` (screenshot 88–104) e
  `tests/sim/graph3d.txt` (40–43 rigenerati).

### Cambiamenti di comportamento
- La lista del 3D Graph è vuota al primo avvio (prima Z1 = sin(x)cos(y)).
- EXE sulla lista disegna (come la fx-CG50); per modificare una riga ←/→ o
  TYPE; digitando su una riga vuota o Z= si apre l'input di Z= (estensione).
- La griglia è il numero di punti (2–50) per asse; prima celle 5–128.
- AUTO sull'intervallo z è in OPTN › Z-AUTO (estensione).

## v1.13.1 — versione di correzione

Base: tag `v1.13.0` (commit `a72d901` = `main`). **Nessuna funzione nuova**:
solo correzioni di errori, incoerenze e documentazione. Elenco completo con
gravità, riproduzione e causa: [reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md);
rapporto: [reports/SVILUPPO_v1.13.1.md](reports/SVILUPPO_v1.13.1.md).
**Nessuna prova su hardware fisico**: procedura [HARDWARE_TEST_v1.13.1.md](HARDWARE_TEST_v1.13.1.md).

### Correzioni
- **Workspace** (E01, alta): un record v1–v8 con un coefficiente di EQUATION
  non finito, un'equazione del Solver oltre 255 caratteri o una lista con un
  elemento non finito veniva caricato, ma il record salvato subito dopo era
  rifiutato all'avvio successivo (workspace azzerato). Ora si applicano gli
  stessi controlli alla lettura; i record validi si leggono come prima.
- **Distribuzioni** (E02, E03, E14, E15, E16): `HypergeoCD`/`InvHypergeoCD`
  con x, n o M grandi non terminavano (ora somma sul solo supporto, al più
  10⁶ termini); `InvBinomialCD`/`InvPoissonCD`/`InvHypergeoCD` in tempo
  lineare invece che quadratico (stessi risultati); `InvGeoCD` con p piccolo
  non terminava e `GeoCD`/`GeoPD` perdevano precisione; `InvPoissonCD` oltre
  10⁶ restituiva 1000000 (ora Argument ERROR); `HypergeoPD` poteva superare 1
  con argomenti grandi.
- **EQUATION** (E04): un coefficiente con una funzione non polinomiale di `i`
  (`1E10+Abs(i)`, `Conjg`, `ReP`…) poteva avere una forma esatta sbagliata.
- **nCr / nPr** (E05): ammessi n < 1E10 come sulla fx-CG50 (prima n ≤ 100000),
  risultato < 1E100.
- **CSV** (E06): righe e colonne si controllano prima di allocare; un file
  con troppe righe o colonne dà Dimension ERROR invece di esaurire la memoria
  del Pico 2 W.
- **File** (E07): un salvataggio dopo un salvataggio interrotto completa prima
  quello interrotto: due interruzioni di seguito non possono più lasciare un
  file troncato.
- **Statistics** (E08, E09): intervallo t con C-Level vicino a 1 e `InvTCD`
  nelle code estreme corretti, `InvTCD(0.5, df)` = 0; 1-Variable con le
  frequenze senza replicare i dati in memoria.
- **Σ / Π e Ran#** (E10, E12): estremi oltre 9,2E18 e `Ran# n` fuori intervallo
  non provocano più conversioni indefinite (sulla PicoCalc Σ poteva non
  terminare).
- **VARS** (E17): V-WIN e TABLE mostrano Xmin…Tptch, TblStart… invece dei nomi
  interni.

### Test e strumenti
- Nuova suite `fixes_v1131_test` (un gruppo per errore, ognuno fallisce con
  la v1.13.0); build con sanitizer: UBSan bloccante (`-fno-sanitize-recover`,
  E11), prima un comportamento indefinito non faceva fallire i test.
- Fuzzing con libFuzzer + ASan/UBSan di parser, workspace, CSV, `.pcgraph`,
  EQUATION e sequenze di tasti: strumenti in `tools/fuzz` (`run_fuzz.sh`).

### Problemi aperti
- A1–A6 di [reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md#problemi-rimasti-aperti),
  tra cui il SOLVER di EQUATION con SolveN/FMin/FMax nell'equazione (Time Out
  solo dopo un calcolo lungo) e nessun collaudo su hardware.

### Documentazione
- `TESTING.md` con i numeri reali (E13); script del simulatore aggiornati al
  nuovo ordine di OPTN e screenshot 17, 18, 51, 55, 60 rigenerati (E18).

## v1.13.0 — completamento totale di Run-Matrix (parità con la fx-CG50)

Base: tag `v1.11.0` (commit `f6933fd`), unito con la v1.12.0 di EQUATION (commit `51691de` di `main`). Analisi delle
fonti e tabella di parità iniziale: [reports/ANALISI_FONTI_v1.13.0.md](reports/ANALISI_FONTI_v1.13.0.md);
rapporto con la tabella finale: [reports/SVILUPPO_v1.13.0.md](reports/SVILUPPO_v1.13.0.md).
**Nessuna prova su hardware fisico**: procedura [HARDWARE_TEST_v1.13.0.md](HARDWARE_TEST_v1.13.0.md).

### Calcolo (stesso parser, stesso AST, stesso valutatore)
- **CALC**: Solve con limiti e forma `a=b`, **SolveN** (fino a 10 soluzioni in
  List Ans), **FMin/FMax** (`{x, f(x)}`), **Σ/Π con variabile e passo**, ∫ con
  tolleranza, d²/dx² anche come modello, funzioni vietate negli argomenti di
  Solve/SolveN/FMin/FMax (manuale 2-28).
- **PROB**: Ran# n (sequenze 1–10, `Ran# 0`), RanInt#/RanNorm#/RanBin# con n,
  **RanList#**, **RanSamp#**, **P( Q( R( t(**.
- **NUMERIC** Rnd (cifre del display); **ANGLE** ʳ ᵍ ° ′ ″, Pol/Rec in List
  Ans; **COMPLEX** ∠ in input, ►r∠θ / ►a+bi; Arg elemento per elemento.
- **STAT** in Run-Matrix: x̂( ŷ( (ultima regressione di Statistics), 24
  distribuzioni (Norm, t, χ², F, Binomial, Poisson, Geo, Hypergeo: PD, CD,
  Inv…CD), S-Dev(, Var(, Mean/Median con frequenze.
- **TVM** (22 funzioni) e **CONVERT** (11 categorie, 103 unità).
- Simboli **P** ed **E**, **ENG / ENG←**, overflow |x| ≥ 10¹⁰⁰ (Math ERROR).
- **Simplify Manual**: frazioni non ridotte per tutte le operazioni (m.c.m.
  dei denominatori per + e −, prodotti per × e ÷); ▶Simp su una frazione
  irriducibile senza «F=».
- **Base-N**: Bin a 16 bit; variabili A–F in Hex distinte dalle cifre (`v_a`,
  VARS o Alt+lettera, sottolineate); liste e matrici nella base della riga.
- Nuovo modulo del motore `calc_library` (unità, distribuzioni, TVM, nomi,
  CATALOG): puro calcolo.

### Run-Matrix
- Istruzioni multiple **`:`** e **`◢`**; **stringhe** e **Str 1–20**;
  **function memory f1–f20** (OPTN › FUNCMEM); variabili **r** e **θ**;
  variabili di sistema assegnabili (`10→Xmax`, Xfct, TblStart, D Start,
  R Start, a0…, n I% PV PMT FV P/Y C/Y, `"formula"→an+1`).
- **List "nome"**, **List File 1–6** (SET UP, budget comune), **Sub Name**,
  `n→Dim List k`, `Fill(v, List/Mat)` che modifica la memoria.
- Matrici: forme esatte **senza il limite di 64 elementi** (budget per
  scheda), celle decimali conservate, **Swap / \*Row / \*Row+ / Row+**.
- VARS completo: V-WIN (anche in scrittura), FACTOR, STAT, GRAPH, DYNA, TABLE
  (Result), RECURSION, EQUATION (SimRes, SimCoef, PlyRes, PlyCoef della v1.12.0), TVM, Str.
- **OPTN nell'ordine della fx-CG50**; **CATALOG** (SHIFT 4); **CAPTURE**
  (SHIFT 7) con RclCapt.
- Messaggi dell'Appendice α: `Argument ERROR` al posto di «Type ERROR»,
  `Complex Number In List / In Matrix`, `Can't Solve!`, `Iteration ERROR`,
  `Range ERROR`.

### Comandi grafici
- **PxlTest(**, **Graph Y> Y< Y≥ Y≤ X> X< X≥ X≤**, **G∫dx**, **SketchNormal /
  Thick / Broken / Dot / Thin**, **StoPict / RclPict / BG-Pict / RclCapt**,
  **DrawGraph, DrawStat, DrawDyna, DrawR-Con/Plt, DrawWeb, DrawFTG-Con/Plt**,
  **G-SelOn/Off**; disegnati dal motore e dal renderer di GRAPH.
- I grafici dei comandi si salvano nei progetti `.pcgraph` (righe `c=`).

### Editor Math/Line
- Conversione testo ↔ albero esatta nelle due direzioni (corpus di test);
  parentesi implicite di una frazione accostata a un operando
  (`6÷2[1/3]` = 9, come sulla calcolatrice); testo Line con le parentesi
  minime; modelli **d²/dx²** e **Σ/Π con la variabile**; nomi dei comandi
  grafici come un solo token.
- Font: glifi ◢ ʳ ᵍ ′ ″ ŷ x̂ x̄ ȳ Å disegnati dal progetto.

### Workspace
- **Record v9** in coda al v7 (List File, Sub Name, regressione, r e θ, Str,
  function memory, variabili di Dyna/Recursion/TVM, formula an+1, celle
  decimali, ENG, ◢ e risultati stringa della cronologia); v1–v8 letti senza
  perdite; fixture della v1.11.0 e della v1.12.0 (migrazioni v7→v9 e v8→v9).

### Test
- Nuove suite `calc_v112_test`, `run_matrix_v112_test`, `graph_cmd_v112_test`,
  `editor_v112_test`; `architecture_test` più severo (parser unico,
  `calc_library` puro, separazione di Run-Matrix ampliata); script del
  simulatore `tests/sim/run_matrix_v112.txt` (screenshot 77–87).

### Firmware
- Il motore dei grafici usato da DrawFTG e da TABLE Result (VARS) è allocato
  sullo heap: i frame dei comandi grafici e di `Workspace::special` sono
  al massimo 400 e 176 byte (`-fstack-usage`) sullo stack da 32 KB.
- Build delle due schede senza warning: immagine di 1 841 608 byte sulla Plus
  (44 % di 4 MB) e di 1 832 772 byte sul Pico 2 W (87 % di 2 MB).

## v1.12.0 — completamento di EQUATION: SIML, POLY e SOLVER come la fx-CG50

Base: tag `v1.11.0` (commit `f6933fd`, uguale a `origin/main`). Analisi delle
fonti con la tabella di parità: [reports/ANALISI_FONTI_v1.12.0.md](reports/ANALISI_FONTI_v1.12.0.md);
rapporto: [reports/SVILUPPO_v1.12.0.md](reports/SVILUPPO_v1.12.0.md); guida:
[EQUATION.md](EQUATION.md). **Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.12.0.md](HARDWARE_TEST_v1.12.0.md).

### EQUATION (manuale fx-CG50 4-1…4-5, 1-29, 1-33)
- Schermate del manuale: "Select Type" (SIMUL, POLY, SOLVER; INEQ come
  estensione), "Number of Unknowns?" / "Degree?", griglia dei coefficienti con
  intestazione `aₙX+bₙY=cₙ`, parentesi di matrice, cella corrente e valore in
  forma naturale in basso a destra; tasti **SOLVE DELETE CLEAR EDIT**, EXE
  verso la cella successiva, EXIT che annulla l'immissione, **REPEAT**.
- **Coefficienti come espressioni** dello stesso parser di Run-Matrix
  (frazioni, radici, π, A–Z, Ans, complessi) conservati **in forma esatta**
  (anche complessa) e modificabili con EDIT; editor Math/Line di Run-Matrix
  (nuovo widget `MathField`).
- **SIML** 2–6 incognite: Gauss-Jordan esatto (frazioni, radicali, π,
  complessi) o in virgola mobile con equilibratura e pivoting; soluzioni in
  colonna con la forma naturale; **No Solution**; **Infinitely Many
  Solutions con la formula** (`X=−½i`, `Y=1.4−1.8i−(2+i)Z`, `Z=Z`); decimali
  solo per i risultati che dipendono da decimali digitati.
- **POLY** grado 2–6: reali in ordine decrescente poi complesse, radici
  multiple una volta con **×k**, Complex Mode **Real / a+bi / r∠θ** (anche
  esatto: `1∠π`), radici esatte (`(1+√5)/2`, `(−3+√11 i)/2`, `√2`, radici
  razionali) con scomposizione senza quadrati (Yun), Underflow / Ma ERROR
  dell'intervallo di calcolo.
- **SOLVER**: equazione in input naturale, tabella delle variabili (A–Z
  nell'ordine dell'equazione), **Lower/Upper**, scelta dell'incognita, F6
  SOLVE, RECALL, DELETE; risultato `V=…`, **Lft**, **Rgt**, **Retry**;
  messaggi **No Variable**, **Can't Solve!**, **Time Out**; la variabile
  risolta resta memorizzata.
- **S⇔D** (F5) sulle soluzioni; formati Norm/Fix/Sci/Eng anche in 2D;
  risultati lunghi scorrevoli con ◀ ▶.
- **VARS › EQUATION** in Run-Matrix: `SimRes`, `SimCoef`, `PlyRes`, `PlyCoef`
  (nomi dello stesso lexer, risolti dal workspace con `CollectionResolver`,
  risultato in MatAns; la Rref con No Solution / Infinitely Many Solutions).

### Comune
- **SET UP** aperto da una modalità: EXIT torna a quella modalità (prima al
  menu principale); EQUATION riprende dalla stessa schermata.
- Titoli degli errori senza "ERROR" della fx-CG50 (Can't Solve!, Time Out,
  No Variable, Underflow) nella finestra di errore.
- **Correzione dell'editor Math** (tutte le modalità): un modello di frazione
  seguito da un fattore implicito (`½X`) era letto come `1/(2X)`; ora il testo
  lineare è `((1)/(2))X` e si reimporta come frazione. `GT²` eleva al quadrato
  solo `T` (prima `(GT)²`), come sulla fx-CG50. Le espressioni già salvate
  conservano il loro testo.

### Dati
- Record del workspace **v8**: EQUATION in coda (coefficienti `eq::Number`
  con forma esatta, griglia SIML fissa 6×7, equazione, Lower/Upper, variabile
  del Solver, ultime soluzioni). I record v1–v7 si leggono senza perdite:
  coefficienti convertiti con il decimale più corto, celle del sistema attivo
  alla loro riga e colonna, valore iniziale del Solver nella variabile X.
  Fixture della v1.11.0 (`tests/fixtures/workspace_v1_11_0.inc`).
- `limits.hpp`: `kEquationUnknowns`, `kEquationDegree`,
  `kEquationExpression`, `kSolverEvaluations`.

### Test
- Nuova suite `equation_v112_test` (esempi del manuale, casi numerici
  difficili, migrazione v7→v8, VARS, editor); `architecture_test` più severo
  (servizio EquationCore, nessuna lettura propria dei numeri, nessun percorso
  numerico separato, Run-Matrix solo tramite `CollectionResolver`);
  `apps_flow_test` adattato alle nuove schermate. Script
  `tests/sim/equation.txt`, screenshot 08 e 62–76.

## v1.11.0 — completamento di Run-Matrix: List 1–26, CSV, MatAns/ListAns, Line (INS, ⌟), simboli ingegneristici, Simp, Base-N, comandi grafici

Base: tag `v1.10.0` (commit `dfdb08b`, uguale a `origin/main`). Analisi delle
fonti: [reports/ANALISI_FONTI_v1.11.0.md](reports/ANALISI_FONTI_v1.11.0.md);
rapporto: [reports/SVILUPPO_v1.11.0.md](reports/SVILUPPO_v1.11.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.11.0.md](HARDWARE_TEST_v1.11.0.md).

### Liste
- **List 1–26** nei calcoli (`List 26[3]`, `→List 20`), in Statistics (editor
  con 26 colonne, SET XList/YList per CALC, GRAPH e TEST) e in GRAPH/TABLE
  (grafici da lista, variabile della tabella, LISTMEM, progetti `.pcgraph`).
- **Sottonomi** delle liste (riga SUB dell'editor, 8 caratteri) salvati nel
  workspace.
- Budget di tutte le liste per scheda (`limits::kListStoreElements`): 1 530
  elementi sul Pico 2 W (l'occupazione massima della v1.10.0), 20 000 sulla
  Pico Plus 2 W; `Memory ERROR` oltre, senza modifiche.

### File CSV
- Nuovo modulo `csv_io` (motore, nessuna UI): CSV LOAD / SAVE·AS dall'editor
  delle liste (OPTN) e dall'editor MAT/VCT (F4), sulla microSD e sulla flash
  interna (LittleFS), cartella `PICOCALC/CSV`, scrittura atomica.
- Separatore `,`/`;` e simbolo decimale `.`/`,` (SET UP e CSV SET);
  intestazione con virgolette ignorata; CR/LF/CRLF; errori `Format ERROR`,
  `Dimension ERROR`, `Memory ERROR`, `Storage ERROR`, `Complex Number In Data`.

### Run-Matrix
- **Schermate MatAns / VctAns / ListAns**: i risultati oltre 6×6 (o 20
  elementi) si aprono in una griglia scorrevole con la cella corrente; F4
  dalla cronologia.
- **Editor MAT/VCT**: celle con espressioni, forme esatte (`1/3`, `2√3`, `π/4`)
  e numeri complessi; colonne scorrevoli con ◀ ▶ e indicazione `r c`; F4 CSV.
  Le memorie fino a 64 elementi conservano le forme esatte (`Mat A×6`
  esatto).
- **Modalità Line**: INS (SHIFT DEL) per la sovrascrittura (`OVR`), frazioni
  `⌟` (`2⌟3`, `1⌟2⌟3`) in input e nei risultati, risultati più lunghi della
  riga scorrevoli con ←/→.
- **SHIFT+INS** in Math: il valore a destra del cursore diventa l'argomento
  del modello successivo (`1+(2+3)+4` → `1+√(2+3)+4`).
- **Simboli ingegneristici** (OPTN › ESYM: m µ n p f k M G T) e display **Eng**
  con i simboli (`999k+25k` = `1.024M`).
- **▶Simp** e **▶Simp n** con il fattore mostrato (`5/20  F=3`), impostazione
  **Simplify** Auto/Manual.
- **Base-N intera** (SET UP › Mode: Dec, Hex, Bin, Oct): interi a 32 bit in
  complemento a due, And/Or/Xor/**Xnor** bit a bit, **Not**, **Neg**, prefissi
  d h b o, ▶Dec/▶Hex/▶Bin/▶Oct; ogni riga ricorda la sua base.
- **Comandi grafici** (OPTN › SKETCH): Cls, ViewWindow, Graph Y=/r=/X=/(X,Y)=,
  Plot/PlotOn/PlotOff/PlotChg, Line, F-Line, Circle, Vertical, Horizontal,
  Text, PxlOn/PxlOff/PxlChg, Tangent, Normal, Inverse; li esegue il nuovo
  interprete `graph_commands` e li disegna GRAPH, che si apre sul grafico ed
  EXIT torna a Run-Matrix.

### Motore
- Un solo lexer/parser/valutatore: nuovi token `#k`… (simboli ingegneristici,
  postfissi), letterali `a⌟b`/`a⌟b⌟c`, operatore `Xnor`, funzione `Neg(`,
  prefisso `0d`; `parseExpression(testo, base)` ed `EvalContext::integerBase`
  per la modalità Base-N; `CalcValue::exact` per le forme esatte delle memorie.
- `FormattedNumber::symbol`: Eng con i simboli f…T.
- Glifo `⌟` (U+231F) disegnato dal progetto nei due font (`tools/gen_fonts.py`,
  `MANUAL_GLYPHS`).

### Workspace
- Record **versione 7**: Base-N, Simplify, formato CSV, liste di Statistics,
  List 7–26, sottonomi, forme esatte delle memorie, base e frazione ▶Simp
  della cronologia, grafici dei comandi. I record v1–v6 si leggono ancora:
  nuovo fixture generato con i sorgenti della v1.10.0
  (`tests/fixtures/workspace_v1_10_0.inc`).

### Architettura
- Nuovo servizio `GraphCmd` (`graph_commands.hpp`) nel registro; Run-Matrix
  collegato a GRAPH (e GRAPH a Run-Matrix); sezioni dati dei membri e dei
  metodi delle liste (`dataSectionOfMember`). Il test di architettura è più
  stretto: Run-Matrix non può usare `ws.graph`, `SketchItem`,
  `CommandGraph`, `graph::` né primitive di disegno, deve passare da
  `graphcmd::execute` e GRAPH deve disegnare i grafici dei comandi; i nuovi
  moduli `value`, `csv_io` e `graph_commands` sono nel livello del motore.

### Comportamenti cambiati volutamente
- In Line il tasto frazione scrive `⌟` invece di `/` (come la fx-CG50).
- Display Eng: simboli ingegneristici invece di ×10ⁿ tra f e T; in Eng i
  risultati frazionari si mostrano in decimale (S⇔D per la forma esatta).
- Nella riga SUB dell'editor delle liste EXE scende alla prima cella.

### Test
- Nuove suite `lists_csv_test`, `calc_v111_test`, `run_matrix_v111_test`;
  suite esistenti adattate solo ai cambiamenti voluti (versione del record,
  List 7–26 ora valide, F1 in Line, formato Eng). Screenshot 52–61 nuovi e
  quelli di GRAPH, TABLE, 3D e Run-Matrix rigenerati, compressi senza
  perdita. Numeri in [TESTING.md](TESTING.md).

## v1.10.0 — matrici, vettori e liste; editor MAT/VCT; Math/Line; CLIP; parentesi colorate; cursore sugli errori

Base: `main` al commit `bb2bdee` (la v1.9.0; il tag `v1.9.0` mancante viene
creato su quel commit dal workflow di release). Analisi delle fonti:
[reports/ANALISI_FONTI_v1.10.0.md](reports/ANALISI_FONTI_v1.10.0.md); rapporto:
[reports/SVILUPPO_v1.10.0.md](reports/SVILUPPO_v1.10.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.10.0.md](HARDWARE_TEST_v1.10.0.md).

### Matrici, vettori e liste nel parser
- Valori di prima classe dello **stesso parser e dello stesso AST**:
  `[[1,2][3,4]]`, `{1,2,3}`, `Mat A`–`Mat Z`, `Vct A`–`Vct Z`, `List 1`–`List 6`,
  `Mat Ans`, `Vct Ans`, `List Ans`, elementi `Mat A[1,2]`, `List 1[3]`.
  Nuovo tipo `CalcValue` (`include/value.hpp`) e nuova API `evaluateAny()` /
  `evaluateExactAny()`; i valutatori scalari esistenti accettano le stesse
  espressioni quando il risultato è un numero (`Det Mat A`, `DotP(…)`).
- Operazioni del manuale fx-CG50 (2-49…2-63, 3-7…3-16): + − × tra matrici,
  numero × matrice, potenze intere e inversa, `Det`, `Trn`, `Identity`, `Dim`,
  `Augment`, `Fill`, `Ref`, `Rref`, `Mat→List`, `List→Mat`, `DotP`, `CrossP`,
  `Angle`, `UnitV`, `Norm`; liste elemento per elemento con `Sum`, `Prod`, `Min`,
  `Max`, `Mean`, `Median`, `Cuml`, `Percent`, `ΔList`, `SortA`, `SortD`, `Seq`.
- Forme esatte negli elementi (`[[1,2][3,4]]^−1` = `[[−2,1][3/2,−1/2]]`), anche
  con S⇔D; numeri complessi negli elementi nei modi a+bi e r∠θ.
- Errori nello stile della fx-CG50: `Dimension ERROR` (`DimensionError`),
  `Type ERROR` (`TypeError`), matrice singolare, limiti della scheda.
- Memorizzazione: `→Mat A`, `→Vct A`, `→List 1`, `→Mat A[r,c]`,
  `→List 1[n]`, `{m,n}→Dim Mat A`; risposte in `MatAns`, `VctAns`, `ListAns`
  (Ans resta l'ultimo numero).
- Limiti per scheda (`limits.hpp`): lato 40 / 999, 400 / 10 000 elementi per
  matrice, 1 200 / 20 000 elementi in tutte le memorie (Pico 2 W / Pico Plus 2 W).

### Editor MAT/VCT (Run-Matrix, SHIFT 3)
- Elenco Mat A–Z / Vct A–Z (e Ans in sola lettura) con le dimensioni, DIM,
  celle con EXE verso destra, ROW-OP (SWAP, ×Rw, ×Rw+, Rw+), ROW e COLUMN
  (DELETE, INSERT, ADD), DELETE, DEL-ALL, M⇔V; valori nel workspace, quindi
  conservati cambiando applicazione e dopo lo spegnimento (record v6).
- MATH › MAT/VCT: modelli 2×2, 3×3, m×n fino a 6×6, 2×1, 3×1, 1×2, 1×3;
  risultati disegnati a griglia fino a 6×6 (liste fino a 20 elementi).

### Editor delle espressioni
- **Modalità Math / Line** (SYSTEM › Input/Output, primo campo del SET UP,
  salvato e indicato nella barra di stato): in Line l'input e i risultati
  sono su una riga e i tasti dei modelli inseriscono testo lineare; il cambio
  converte la riga in corso.
- **Selezione parziale CLIP** (SHIFT 8, frecce, F1 COPY, F2 CUT, DEL; SHIFT 9
  PASTE; Ctrl+C/X/V): limitata al campo del cursore o all'intero modello, con
  le parentesi sempre bilanciate.
- **Parentesi colorate** per livello (blu, rosso, verde, magenta, nero), con
  contrasto verificato (≥ 4,5:1) su ogni sfondo dell'input; nere dopo
  l'esecuzione.
- **Cursore sulla causa di un errore**: il lexer e il parser conservano la
  posizione di token e sotto-espressioni (`ast::Node::pos/len`,
  `ErrorLocation`), il valutatore indica la sotto-espressione che non riesce
  (`EvalInfo::error`), l'editor riporta la posizione nell'albero
  (`ast::SerializeMap`, `NaturalEditor::markError`): il cursore va alla fine
  della causa e la causa resta evidenziata.

### Workspace
- Record **versione 6**: modalità Input/Output, memorie Mat/Vct/MatAns/VctAns/
  ListAns, risultati lista/matrice/vettore della cronologia (con le forme
  esatte). I record delle versioni 1–5 (v1.6.0–v1.9.0) si leggono ancora:
  verificato con un record generato dai sorgenti della v1.9.0
  (`tests/fixtures/workspace_v1_9_0.inc`).
- MEMORY: nuova voce "Matrici e vettori" (conteggio e cancellazione).

### Correzioni
- `List 1`…`List 6` scritti in Run-Matrix davano "non disponibile qui": ora
  sono le liste di Statistics (in GRAPH restano un elemento per grafico).
- `^` e la frazione dopo una lista o una matrice digitate (`{1,2}^2`) creavano
  una base vuota: ora l'intero gruppo è l'operando.
- Un record salvato più grande della memoria libera all'avvio (es. Pico Plus
  2 W con la PSRAM disattivata) faceva terminare il firmware con
  `std::bad_alloc` prima del ciclo principale: ora l'avvio prosegue con un
  workspace vuoto, mostra "Memory ERROR" e **sospende i salvataggi**, così i
  dati in flash non vengono sovrascritti (`oom_test`).

### Compilazione e pubblicazione
- Nuovo workflow GitHub Actions `.github/workflows/release.yml`: test host di
  entrambi i profili (anche ASan/UBSan e TSan), test del relay, firmware UF2
  per Pimoroni Pico Plus 2 W e Raspberry Pi Pico 2 W, pacchetto di release;
  con l'avvio manuale crea il tag e la GitHub Release con i file compilati
  nella stessa esecuzione.

### Test
- Nuove suite `matrix_test` (parser, valutazione numerica ed esatta, errori e
  posizioni, memorie, nucleo di Run-Matrix, record v6, retrocompatibilità) e
  `editor_v110_test` (modelli MAT/VCT, Math/Line, CLIP, parentesi colorate e
  contrasto, cursore sugli errori, 600 sequenze casuali di modifica, flussi
  completi sul firmware con riavvio). Suite esistenti adattate solo dove la
  v1.10.0 cambia volutamente il comportamento (versione del record, primo
  campo del SET UP). Numeri in [TESTING.md](TESTING.md).

## v1.9.0 — consolidamento: v1.8.0 completa + Pimoroni Pico Plus 2 W

Branch canonico: `main` (tag `v1.9.0` creato dal workflow di release della v1.10.0 sul commit `bb2bdee`). Il primo lavoro sulla 1.9.0 era stato
sviluppato su `main`/`version/v1.5.4` e non conteneva le 24 commit della
v1.6.0–v1.8.0; questa versione le riunisce: architettura e funzioni della
v1.8.0 al completo, layer hardware e di memoria della prima 1.9.0 portato su
quell'architettura. Rapporto completo:
[reports/CONSOLIDAMENTO_v1.9.0.md](reports/CONSOLIDAMENTO_v1.9.0.md).
**Nessuna prova su hardware fisico**: procedura
[HARDWARE_TEST_v1.9.0.md](HARDWARE_TEST_v1.9.0.md).

### Scheda e build
- Scheda principale **Pimoroni Pico Plus 2 W** (`FXAI_BOARD=PICO_PLUS_2W`,
  predefinita), profilo alternativo Raspberry Pi Pico 2 W (`PICO2W`); una
  cartella di build e un UF2 per scheda (`picocalc_fxai_<scheda>.uf2`);
  `scripts/build.sh --board ...`, `build_pico2w.sh` invariato nell'uso.
- `-O2` predefinito su entrambe (era `-O3`), `-fstack-usage`, controllo della
  dimensione dell'immagine nella partizione firmware, LTO sperimentale.
- `scripts/make_release.sh` produce lo zip dei sorgenti, i due UF2 e
  `SHA256SUMS`. **Corretto**: il controllo "UF2 aggiornato" confrontava le date
  dei file, ma il Pico SDK tocca `CMakeLists.txt` a ogni build quando compila
  picotool dai sorgenti, quindi dopo la seconda scheda il primo UF2 risultava
  sempre vecchio; ora `build.sh` registra il commit dei sorgenti e l'hash
  dell'UF2 e la release li verifica.
- Pin della PicoCalc invariati (driver ufficiali della v1.8.0: LCD su SPI1,
  tastiera STM32 su I²C1, microSD su SPI0), raccolti in `board_config.hpp`.

### Memoria (Pico Plus 2 W)
- Driver PSRAM APS6404L con self-test all'avvio e avvio solo in SRAM in caso
  di guasto; pool SRAM/PSRAM (TLSF), `operator new` instradato (≥ 512 byte in
  PSRAM), `std::pmr`, sicuro su due core.
- Limiti: persistenti per scheda (Plus: liste da **999** elementi come la
  fx-CG50, cronologia di 200 righe; Pico 2 W invariato); RAM scelti dai pool
  presenti (curve di GRAPH 400 000 punti, PICT 1 MB, 3D griglia 128 con
  z-buffer); strutturali invariati.
- Record del workspace da 1 MB (2 × 512 KB) sulla Plus.

### Flash
- Partizioni: firmware, settore diagnostico, **LittleFS** (≈ 11 MB sulla Plus,
  ≈ 1,9 MB sul Pico 2 W) come archivio interno per progetti e immagini GRAPH
  (SYSTEM → "Archivio file"), BTstack, workspace.
- **Corretto**: lo slot B del workspace usava l'ultimo settore della flash, che
  il workaround del bootrom per l'erratum RP2350-E10 sovrascrive durante gli
  aggiornamenti UF2; ora nessun salvataggio lo scrive (sul Pico 2 W la
  posizione della v1.8.0 è conservata: i dati sopravvivono all'aggiornamento).
- **Corretto per le schede con PSRAM**: `flash_range_program` riceveva i dati
  direttamente dal buffer del chiamante; ora passano da un buffer di rimbalzo
  in SRAM (un buffer in PSRAM non è leggibile con l'XIP fermo); cancellazione
  un settore alla volta; verifica/ripristino della configurazione QMI M1.
- Migrazione una tantum del workspace di una v1.8.0 eseguita sulla stessa Plus.
- **UF2 della scheda sbagliata**: all'avvio viene letto il JEDEC ID della flash;
  con un'immagine Plus su un Pico 2 W (chip da 4 MB) le regioni oltre il chip
  sono disattivate invece di finire, per aliasing degli indirizzi, sul
  firmware e sui dati; l'avvio dice quale UF2 installare.

### Applicazioni
- **3D Graph** (prima solo modello dati): Z1–Z3, finestra 3D, griglia,
  rotazione, zoom, AUTO, campionamento incrementale, z-buffer in PSRAM o
  algoritmo del pittore, una famiglia di colore per superficie (blu, rosso,
  verde), salvato nel workspace (record **v5**); screenshot 40–43 dal
  simulatore, che con il profilo Plus usa ora il pool PSRAM come il modulo.
- GRAPH: budget dei punti dalla memoria presente; **layer statici in PSRAM**
  durante TRACE e puntatore (immagine identica al pixel; sul PC 0,05 ms invece
  di 18,6 ms per passo con 249 000 punti).
- SYSTEM: INFO con SRAM/PSRAM; DIAG con memoria/PSRAM, allocatore su 1 e 2
  core, flash↔PSRAM, LCD, flash interna, oltre a microSD e GRAPH; impostazione
  "Archivio file". MEMORY: cancellazione delle funzioni 3D.

### Robustezza
- Stack del core 0 con guardia MSPLIM, HardFault con rapporto al riavvio.
- **Corretto**: segnalare "Memory ERROR" allocava memoria (il messaggio era una
  `std::string`), quindi con la memoria esaurita l'eccezione usciva dal ciclo
  principale; errori, toast e finestra d'errore ora usano buffer riservati.
- **Corretto**: un `std::bad_alloc` durante l'autosalvataggio usciva dal ciclo
  principale (terminazione del firmware); ora "Memory ERROR: salvataggio
  rimandato" e le modifiche restano in attesa: il salvataggio riparte da solo
  quando la memoria torna (prima la modifica andava persa se non ne seguiva
  un'altra). Il ciclo principale intercetta comunque ogni eccezione residua.
- `deserializeWorkspace` non tiene più un `Workspace` (5,4 KB) sullo stack.
- 3D: corretta la normalizzazione dello yaw per rotazioni negative oltre 360°.

### Test
- Suite host eseguita per **entrambi i profili** (`FXAI_TEST_BOARD`), con
  ASan/UBSan e ThreadSanitizer (allocatore su due thread). Nuove suite:
  `mem_pools_smoke`, `mem_new_smoke`, `psram_selftest_smoke`, `limits_smoke`
  (dalla prima 1.9.0, adattate), `internal_fs_test`, `graphics_memory_test`,
  `graph3d_test`, `board_profile_test`, `system_diag_test`, `oom_test`.
  Numeri in [BUILD_STATUS.md](BUILD_STATUS.md) e [TESTING.md](TESTING.md).

### Rimosso (sostituito già nella v1.6.0–v1.8.0)
- Window manager, `ui.cpp`, driver LCD PIO, `main.cpp`, `graph_renderer` e
  emulatore SDL2 della base v1.5.4 modificati dalla prima 1.9.0: le loro
  funzioni esistono nell'architettura della v1.8.0 (framework delle app,
  driver ufficiali, motore GRAPH, simulatore con screenshot).
- `FXAI_ENABLE_CAS` (riservava memoria per un modulo CAS inesistente),
  `FXAI_ENABLE_SD` (la v1.8.0 ha lo stack microSD completo), contatore di avvii
  scritto in flash a ogni accensione, buffer AI da 2 MB (il protocollo del
  relay limita le risposte a 4000 caratteri).
- Opzione `FXAI_ENABLE_3D` della prima 1.9.0: non aveva effetto su alcun
  sorgente (la modalità 3D è sempre compilata e si adatta alla memoria).
- Test `flash_fs_smoke`, `graphics_memory_smoke`, `oom_smoke`,
  `system_app_smoke` della prima 1.9.0: non più compilati (API della base
  v1.5.4); i loro controlli sono in `internal_fs_test`, `board_profile_test`,
  `graphics_memory_test`, `graph3d_test`, `oom_test`, `expression_test` e
  `system_diag_test`.

## 1.9.0 (prima versione, sostituita) — supporto Pico Plus 2 W sulla base v1.5.4

Branch `version/v1.9.0` (= `main` fino al consolidamento), commit `f1f3089` e
`9ed7fdb`. Driver PSRAM, memoria multi-pool, limiti dinamici, LittleFS,
grafico 3D, diagnostica e test della memoria sviluppati sul codice della
v1.5.4 (senza la v1.6.0–v1.8.0). Questi componenti sono stati portati nella
v1.9.0 consolidata; il resto (UI e driver della v1.5.4) era già stato
sostituito dalla v1.6.0–v1.8.0. La cronologia completa resta nella storia Git.

## v1.8.0 (continuazione) — collaudo di GRAPH e microSD, completamento di TABLE

Sullo stesso branch `version/v1.8.0`. Verifiche su PC; **nessuna prova sulla
PicoCalc fisica** (procedura in [HARDWARE_TEST_v1.8.0.md](HARDWARE_TEST_v1.8.0.md)).
Rapporto: [reports/SESSIONE_v1.8.0_COLLAUDO_TABLE.md](reports/SESSIONE_v1.8.0_COLLAUDO_TABLE.md).

### GRAPH
- `graph_verify_test`: ogni punto disegnato entro 1 pixel dalla curva vera
  (18 casi Y= e X=, r=, Param), discontinuità, domini, G-Solve, derivate e
  integrali contro valori analitici.
- Corretto: ∫dx attraverso un polo dava un numero senza senso → "Math ERROR:
  integrale divergente"; integrali di funzioni a salto imprecisi (4,500001)
  → divisione ai salti e ai picchi integrabili.
- Corretto: tratti PEN illimitati potevano rendere impossibile il salvataggio
  del workspace in flash → 1200 punti in totale; messaggio "Memoria flash
  piena" con la dimensione.
- Tratteggio delle disequazioni 4 volte più rapido (immagine identica).

### microSD
- Corretto: dopo l'estrazione e il reinserimento della scheda tra due
  operazioni ogni accesso falliva → reinizializzazione, nuovo montaggio e un
  nuovo tentativo; lettura ripetuta dopo un errore transitorio.
- Corretto: scheda non formattata segnalata come file danneggiato → stato
  `Unformatted` con istruzioni.
- Test sull'intera pila (GraphApp → FatFs → protocollo SD → scheda simulata),
  guasti, dimensioni, cartelle, scheda piena; `sd_interop_test` con
  fsck.fat/fsck.exfat/mtools; `tools/sd_image_tool`; simulatore con
  `PICOCALC_SD_IMAGE`.
- SYSTEM → F2 DIAG: test della microSD e tempi di GRAPH sul dispositivo,
  stampati anche sulla seriale USB.

### TABLE
- Riscritta: lista delle relazioni propria (SELECT, DELETE, TYPE Y=/r=/Param,
  STYLE, SET, TABLE), Setup (Variable Range/List, Derivative, Angle), fino a
  999 righe, celle di 6 caratteri, EDIT, ROW DELETE/INSERT/ADD, DELETE,
  LISTMEM, GPH-CON/GPH-PLT dalle righe effettive — [TABLE.md](TABLE.md).
- Corretti: lettura fuori dai limiti dopo un intervallo non valido; modulo SET
  che non si chiudeva con valori errati.
- Workspace versione 4 (righe e impostazioni della tabella), `.pcgraph` con
  `tablevar`/`tablefunc`.

### Test
- 25 test CTest (24 suite, 7169 controlli + 41 di interoperabilità), anche con
  ASan/UBSan; UF2 senza warning (3 012 096 byte).

## v1.8.0 — 2026-11-08 — Sessione GRAPH

Branch `version/v1.8.0` (creato da `version/v1.7.0`, commit `72285e9`).
Non ancora provata sulla PicoCalc fisica. Parità con la fx-CG50 **non**
completa: elenco voce per voce in [GRAPH_PARITY.md](GRAPH_PARITY.md).

### Motore GRAPH (nuovo, `graph_model`, `graph_engine`, `graph_solve`)
- Modello separato dall'interfaccia: 20 funzioni, 12 tipi (Y=, r=, Param,
  X=, Y>/Y</Y≥/Y≤, X>/X</X≥/X≤), stili e colori, V-Window con T e Xdot,
  Setup della modalità, memorie, SKETCH.
- Viewport con clipping di Liang–Barsky; campionamento adattivo incrementale
  con rilevamento di poli, salti e bordi di dominio; Draw Type Plot; bordi
  delle disequazioni; limite di 6000 punti per curva e 24 000 in totale.
- Intervalli `[a,b]`, sovrapposizioni `[A=…]`, grafici da lista, funzioni
  composte (`Y1(x)`, ≤ 5 livelli) tramite `FunctionResolver` nel valutatore
  condiviso; grafici incollati (≤ 10).
- G-Solve con Brent–Dekker, minimizzazione di Brent, derivata di Ridders,
  Gauss–Kronrod adattivo e area divisa alle radici.
- ZOOM BOX/FACTOR/IN/OUT/AUTO/ORIGINAL/SQUARE/ROUND/INTEGER/PREVIOUS e preset
  TRIG/STANDRD/INITIAL.

### Modalità GRAPH (riscritta)
- Lista delle relazioni Y1–Y20 con TYPE (13 voci, CONVERT), TOOL (STYLE,
  GPH-MEM, BUILT-IN, FORMAT, FILE), MODIFY, DRAW; editor naturale con VARS
  GRAPH e riferimenti.
- V-Window a 10 campi con INITIAL/TRIG/STANDRD, V-MEM, SQUARE, BGV-WIN; Setup
  proprio della modalità (16 voci) aperto dal tasto SETUP dentro GRAPH.
- Disegno incrementale non bloccante (600 valutazioni per ciclo), Simul Graph,
  livelli (sfondo con Fade, riempimenti Union/Intsect, area ∫dx, griglia,
  assi con scala ed etichette, immagine richiamata, curve, SKETCH, punti).
- TRACE con valore digitato, cambio grafico, derivata, linee ausiliarie e
  punti con etichetta; ZOOM; PAN; SKETCH (Cls, Tangent, Norm, Inverse,
  Plot/PlotOn/PlotOff/PlotChg, Line/F-Line, Circle, Vertical, Horz, PEN,
  Text, elenco degli elementi); G-SOLVE completo con ∫dx ROOT/INTSECT/MIXED;
  Modify con COPY; 20 memorie grafiche; PICTURE STORE/SAVE•AS/RECALL/OPEN,
  esportazione BMP, immagine di sfondo.
- Progetti `.pcgraph` sulla microSD: NEW, OPEN, SAVE, SAVE AS, RENAME,
  DELETE, file manager con spazio libero; errori di scheda assente/piena/
  danneggiata come "Storage ERROR".
- TABLE sullo stesso motore: colonne dY/dX, GPH-CON/GPH-PLT, → TABLE e
  GRAPH tra le due modalità.

### File e microSD (nuovo)
- Interfaccia `files::FileSystem`, scrittura atomica con verifica CRC e
  recupero dopo interruzione, scheda in RAM con iniezione di guasti.
- Formati documentati: `.pcgraph` (testo con CRC-32), `PCGMEM`, `.pcpict`
  (RLE RGB565), BMP ([PCGRAPH_FORMAT.md](PCGRAPH_FORMAT.md)).
- Protocollo SD in SPI (SDSC/SDHC/SDXC), FatFs R0.16 in `third_party/fatfs`,
  bus SPI0 della PicoCalc (GP16–19, card detect GP22).

### Persistenza
- Workspace versione 3 (stato GRAPH); lettura delle versioni 1 e 2 con
  correzione delle V-Window che non superano i nuovi controlli.

### Correzioni
- Le funzioni composte contano anche i riferimenti dentro gli argomenti; i
  riempimenti non coprono più gli assi; un nuovo G-Solve cancella l'area ∫dx
  precedente; i marcatori dei risultati non escono dall'area del grafico;
  heap esaurito durante il disegno → "Memory ERROR" senza ripetizioni.

### Test
- Nuove suite `graph_engine_test`, `graph_solve_test`, `graph_file_test`,
  `graph_app_test`, `sd_fatfs_test`: 22 suite, 6540 controlli, tutti superati
  anche con ASan/UBSan. Screenshot 06, 07, 20–34 da `tests/sim/graph.txt`.
- UF2 compilato senza warning nei sorgenti del progetto (2 874 880 byte,
  `picotool info` verificato); stack dei frame di GRAPH misurato con
  `-fstack-usage`.

## v1.7.0 — 2026-11-08 — Sessione 1: audit, architettura delle applicazioni, Run-Matrix

Branch `version/v1.7.0` (partito da `claude/peaceful-euler-auyrm5` = v1.6.0 + documentazione).
Non ancora provata sulla PicoCalc fisica.

### Architettura
- Registro delle 23 modalità (`app_registry.hpp/.cpp`): stato (Available / Planned /
  External), responsabilità, servizi condivisi, sezioni del workspace, collegamenti
  consentiti, file sorgente. Usato da launcher, AppManager e test.
- Modelli dati iniziali delle modalità future (`app_models.hpp/.cpp`): Recursion,
  Dyna Graph, Conic Graphs (con classificazione), 3D Graph, Financial, Spreadsheet
  (riferimenti di cella), file di Program/Python/eActivity, Geometry, Picture Plot.
- `SymbolsApp` in un modulo proprio; `docs/APPLICATIONS_ARCHITECTURE.md`.
- `architecture_test`: verifica registro ↔ sorgenti ↔ firmware, separazione delle
  app (Run-Matrix solo calcoli e risultati), stratificazione motore/UI, assenza di
  cicli di include.

### Motore matematico
- Aritmetica esatta (`exact.hpp/.cpp`): razionali, radicali con due termini,
  multipli di π; valutatore esatto sullo stesso AST del parser.
- Operatori relazionali e logici, Int÷, Rmdr, MOD_Exp, RndFix, RanNorm#, RanBin#,
  frazioni miste, decimali periodici, variabili condivise (Xmin…, TblStart…).
- Arrotondamento di Fix/Sci come la calcolatrice (0.125 → 0.13 in Fix2).

### Run-Matrix
- Risultati esatti (frazioni, √, π) con le regole di visualizzazione della CG50;
  S⇔D che non altera il valore; Ans e A–Z conservano la forma esatta.
- Frac Result d/c / ab/c (System) e conversione per singolo risultato; modello di
  frazione mista; vista e input dei numeri periodici; radice con indice modificabile.
- Cronologia: modifica sul posto con ricalcolo delle righe successive, riuso di
  espressione o risultato, eliminazione; →A~F; VARS per categorie (A–Z, Ans,
  V-WIN, TABLE); OPTN con LOGIC, RELAZIONI e RISULTATO; "≈" sui risultati numerici;
  barra di scorrimento della cronologia; indicatore d/c / ab/c nella barra di stato.

### Persistenza
- Formato del workspace versione 2 (valori esatti, Frac Result, Ans complesso);
  i record v1.6.0 (versione 1) vengono ancora letti.

### Test
- Nuove suite `exact_test`, `run_matrix_test`, `architecture_test`; 17 suite in
  totale, tutte superate anche con ASan/UBSan. Screenshot 12–19 dal simulatore.
- UF2 compilato senza warning nei sorgenti del progetto; stack dei nuovi frame
  misurato con `-fstack-usage` sul target.

## v1.6.0 — 2026-11-08 — prima build RP2350 per PicoCalc + Pico 2 W

Prima versione che **compila per l'RP2350** (UF2 verificato con `picotool`). Non
ancora provata sulla PicoCalc fisica. Dettagli in [BUILD_STATUS.md](BUILD_STATUS.md).

### Piattaforma
- Driver riscritti secondo i sorgenti ufficiali ClockworkPi: LCD ST7365P su SPI1
  hardware a 25 MHz con la sequenza di init ufficiale (RGB666, `INVON`, gamma),
  tastiera STM32 su I2C1 con STOP + attesa di 16 ms (macchina a stati non bloccante),
  batteria e retroilluminazione via registri STM32.
- Aggiornamento parziale del display a tile 16×16 senza secondo framebuffer.
- Eccezioni C++ abilitate, `lwipopts.h`/`mbedtls_config.h`, linker script con
  stack da 32 KB.
- Storage flash A/B con CRC-32 e `flash_safe_execute`, autosalvataggio.
- Simulatore host con screenshot PNG; build host con CMake/CTest.

### Interfaccia
- Framework di app (`AppManager`) con tasti globali MENU, EXIT lungo, SHIFT, SET UP,
  finestre di errore in stile CG50, toast.
- Font GNU Unifont 8×16 e Spleen 6×12; barra di stato e tasti funzione F1–F6.
- Menu principale a icone con 23 modalità; quelle non realizzate sono marcate e
  aprono una spiegazione.

### Matematica
- Pipeline unica tokenizer → AST → valutatore (reale e complesso) al posto dei due
  parser precedenti; priorità Casio, funzioni prefisse, costanti, Base-N, DMS,
  Pol/Rec, ∫/d/dx/d²/dx²/Σ/Π/SOLVE.
- Editor Natural con undo/redo, copia/incolla, scorrimento, metriche uniche con il
  renderer (cursore allineato).
- Limiti contro l'esaurimento dello stack: 320 token, 32 livelli di annidamento,
  12 modelli annidati e 400 nodi nell'editor, budget di stack di 16 KB per
  valutazione; catene lunghe (`1+2+…+n`) valutate in modo iterativo.

### Modalità
- Nuove: Statistics, Graph, Table, Equation, System, Memory, Conversion, AI Chat.
- Run-Matrix con storia, OPTN, VARS, S⇔D, numeri complessi.

### AI
- Relay Python con SDK ufficiali Anthropic (`claude-opus-5-5`, fallback lato server
  sui rifiuti) e OpenAI; token per dispositivo, limiti, TLS.
- Client firmware Wi-Fi + HTTPS con verifica obbligatoria del certificato.

### Test
- 14 suite host, 4495 controlli, anche con ASan/UBSan; 15 test del relay.

### Correzioni rispetto alla v1.5.4
- Vedi la tabella "Audit della v1.5.4" in [BUILD_STATUS.md](BUILD_STATUS.md).
- Rimossi i moduli sostituiti (vecchio `ui.cpp`, `graph_renderer`,
  `window_manager`, `widget_system`, PIO-SPI, frontend SDL); i loro test sono stati
  portati sulle nuove API.

## v1.5.2-dev — Casio-style 20-mode launcher
- Sostituita la griglia generica 3x3 con una griglia 4x5 che riproduce le 20 modalità visibili nell'immagine di riferimento FX-CG50: Run-Matrix, Statistics, eActivity, Spreadsheet, Graph, Dyna Graph, Table, Recursion, Conic Graphs, Equation, Program, Financial, E-CON4, Link, Memory, System, Geometry, Picture Plot, 3D Graph e Conversion.
- Ogni modalità ha un riquadro dedicato con colore, pittogramma compatto, etichetta e badge del tasto (1–9, A–K), ispirati alle icone originali.
- Aggiunti due riquadri separati per AI Chat e Symbols/Cheatsheet, mantenendo le funzioni specifiche del progetto.
- Aggiornata la navigazione a 4 colonne e 5 righe; RUN-MATRIX, GRAPH e Cheatsheet restano collegati. Le altre modalità aprono una schermata esplicita di modulo non ancora implementato.
- Aggiornati i test del launcher; suite host completa superata. Rendering verificato con compilazione host di `src/ui.cpp`; test su LCD fisico e build UF2 restano da eseguire.

## v1.5.2-dev — Symbol Cheatsheet app
- Aggiunta al launcher una decima app, SYMBOLS / CHEATSHEET, mantenendo le nove voci esistenti.
- Implementata una guida offline in inglese con 15 pagine: aritmetica, potenze/radici, alfabeti greci minuscolo/maiuscolo, costanti matematiche/fisiche (inclusi ln2, ln10 e g0), funzioni, calcolo, insiemi/logica, statistica, grafici, complessi/matrici/vettori, unità e notazione.
- Navigazione con frecce: sinistra/destra cambia categoria, su/giù seleziona la voce, ESC torna al launcher.
- Il pannello inferiore mostra un esempio/nota per la voce selezionata.
- Tabelle `constexpr`, nessuna allocazione dinamica, rete o framebuffer aggiuntivo.
- Aggiunti test host per contenuti, navigazione e apertura/chiusura dell'app. Il supporto del parser è distinto esplicitamente dalla notazione descritta.

## v1.5.1-dev — input matematico automatico
- `^` crea automaticamente una struttura Power nell'editor naturale: l'esponente viene scritto in apice senza premere F3.
- `sqrt` e `cbrt` diventano modelli di radice quadrata/cubica; `root3`–`root99` inseriscono radici di indice arbitrario senza F2.
- Aggiunta la conversione di tutte le 24 lettere greche minuscole e maiuscole dai nomi ASCII alla notazione grafica compatta.
- Esteso il formatter con costanti fisiche del progetto (`c`, `G`, `h`, `Nₐ`, `k_B`, `qₑ`, `g₀`) e costanti matematiche (`τ`, `φ`, costante di Eulero-Mascheroni, `√2`, `ln 2`, `ln 10`).
- Il parser valuta gli alias descrittivi delle costanti fisiche, evitando collisioni con le variabili di memoria a singola lettera.
- La conversione è locale, senza rete, task in background o framebuffer aggiuntivo. Le scorciatoie F1–F6 restano disponibili.
- Aggiunti test automatici per input, rendering greco, potenze, radici di indice 3–99 e costanti; suite host completa superata.
- Limite noto: le lettere greche sono simboli visuali e non variabili numeriche assegnabili; il font 5×7 usa approssimazioni bitmap compatte.


## v0.3
- Esteso il parser scientifico con fattoriale postfix, moltiplicazione implicita, modulo, funzioni numeriche, funzioni a due argomenti e conversioni angolari.
- Aggiunti test automatici per le nuove funzioni del parser.
- Aggiunta schermata calcolatrice compatta per il display 320x320: input, risultato, messaggio di stato, cronologia e griglia funzioni.
- Impostata la vista calcolatrice come schermata iniziale.
- Aggiornato lo stato del progetto per distinguere UI applicativa da driver LCD/tastiera ancora non operativi.

## v0.2
- Aggiunte valutazione di espressioni in x/y, composizione, inversa numerica, disequazioni quadratiche e campionamento 3D corretto.
- Corretto l'ordine di precedenza tra segno unario ed esponente (`-2^2 = -4`, `2^-2 = 0.25`).

## v0.4 — memoria, editor e statistiche
- Aggiunto `CalculatorMemory`: 26 variabili A-Z, Ans, PreAns e memoria indipendente M; supporto alla lettura delle variabili direttamente nelle espressioni.
- Aggiunto formatter per notazione matematica leggibile: radice `√`, π, moltiplicazione `×`, divisione `÷` e potenze con apici Unicode.
- Aggiunto `MatrixEditor` con quattro slot MatA–MatD, dimensioni fino a 4×4, modifica/lettura celle e accesso alle matrici per le operazioni esistenti.
- Aggiunto `StatisticsEditor` con sei liste, inserimento/cancellazione, statistiche descrittive e regressione lineare.
- Aggiunti ANOVA a una via, test t a un campione, test t appaiato e a due campioni (Welch o varianze uguali) e intervallo t per la media, con beta incompleta regolarizzata e quantile t numerico.
- Aggiunti disegni UI dedicati per editor matrici e liste statistiche.
- Test host estesi per memoria, formatter, editor, ANOVA, test t e intervalli di confidenza.

## v0.5 (solver algebraico)
- Aggiunta API esplicita `solveLinearEquation(a,b)` per equazioni di primo grado.
- Confermato il supporto alle equazioni di secondo grado tramite `solveQuadratic` (che gestisce anche i casi degeneri lineari, identità e impossibilità).
- Confermato il supporto alle disequazioni di primo e secondo grado tramite `solvePolynomialInequality`.
- Aggiunte unione e intersezione di insiemi soluzione rappresentati da intervalli.
- Aggiunto `solveInequalitySystem` per risolvere sistemi di disequazioni in una variabile, intersecando i singoli insiemi soluzione.
- `solveLinearSystem` risolve sistemi quadrati di equazioni lineari; non è un risolutore generale di sistemi non lineari.
- Aggiunti test automatici per equazione lineare, sistema 2x2, unione, intersezione e sistema di disequazioni.


## v1.0 — riferimento emulatore fx-CG50 e calibrazione LCD
- Registrato l'emulatore indipendente Casio fx-CG50 come riferimento esterno per menu, tasti e comportamento UI.
- Documentata la separazione tra SH7305/SH-4A + LCD R61524 dell'emulatore e RP2350 + ST7365P del PicoCalc.
- Aggiunta schermata di calibrazione LCD con barre RGB565, griglia e marcatori angolari, attivabile a compile-time.
- Nessun firmware Casio, dump ROM o asset proprietario importato.

## v1.1 — specifica verificabile di parità fx-CG50
- Aggiunta una matrice completa delle famiglie di funzionalità pubblicate da Casio per la fx-CG50.
- Distinti algoritmi host, applicazioni utilizzabili, integrazione hardware e funzioni dipendenti da periferiche esterne.
- Documentati i limiti dell'emulatore SH-4A come riferimento e il divieto tecnico di considerarlo un firmware RP2350 pronto all'uso.
- Definiti criteri di test per evitare dichiarazioni di parità non verificate.
- Suite host v1.0 eseguita: PASS. Nessuna nuova funzione matematica o prova hardware è dichiarata in questa release.

## v1.2 — Punto A: ampliamento del core matematico

- Aggiunto `point_a.hpp/.cpp` con sessione Run-Matrix, operazioni avanzate per matrici/vettori, frazioni, complessi, Base-N, calcolo numerico, conversioni, prefissi SI e costanti.
- Integrato il nuovo modulo nei target Pico SDK e desktop e nella suite host.
- Rafforzata la gestione overflow delle frazioni esistenti.
- Estesi i test automatici; suite host: PASS.
- La UI Natural V.P.A.M. 2D, l'integrazione completa delle modalità e la verifica sul PicoCalc restano esplicitamente aperte.

## v1.3 — Natural V.P.A.M. editor (incremento)
- Aggiunto modello ad albero editabile per righe, frazioni, radicali, potenze, indici e gruppi.
- Aggiunti eventi logici tastiera, navigazione gerarchica, cancellazione e cursore 2D.
- Aggiunta serializzazione per il parser esistente e layout con linee di frazione/radicale.
- Aggiunta `ui::drawNaturalEditor()` e integrazione nei target firmware/desktop/test.
- Test host, ASan/UBSan e compilazione isolata UI superati.
- Mappatura I2C fisica, workspace nel main, scrolling, undo/redo e test UF2/hardware restano aperti.

## v1.4 — integrazione tastiera e Run-Matrix

- Aggiunto decoder host-testable per il FIFO tastiera PicoCalc (state nel byte alto, keycode nel byte basso), basato sulle definizioni del firmware ClockworkPi.
- Collegati F1–F6, frecce, Backspace, Delete, Enter, Esc e caratteri ASCII al controller applicativo.
- Aggiunto `RunMatrixController`: launcher → Run-Matrix → editor Natural V.P.A.M. → `RunMatrixSession` → risultato/errore.
- Il `main.cpp` ora esegue il loop di input e aggiorna la schermata solo quando arriva un evento valido.
- Aggiunta schermata Run-Matrix e test host del decoder e del flusso end-to-end.
- La mappatura applicativa F1–F6 è documentata; la verifica su hardware e la build UF2 restano da fare.

## 2026-11-07 — Fase 1 audit + Fase 2 Graphics Engine

- Eseguito inventario di firmware, desktop, header, test e roadmap della release v1.4.
- Aggiunto canvas RGB565 riutilizzabile e senza allocazioni dinamiche; collegato al framebuffer esistente del driver.
- Aggiunte primitive geometriche, clipping, bitmap/layer e blending RGB565.
- Mantenute le API legacy `board::clear`, `board::pixel` e `board::rect`.
- Aggiunti test host grafici e aggiornati BUILD_STATUS e documentazione driver.
- Host test matematici e grafici superati. Build UF2 e display fisico non verificati.

## 2026-11-07 — Fase 3: font bitmap condiviso (incremento iniziale)

- Estratto il font 5×7 dal driver e creato `font_renderer` indipendente dall'hardware.
- Aggiunte misurazione, newline, scala bitmap 1×/2×/3× e clipping.
- Aggiunti glifi dedicati per simboli matematici selezionati e test host/sanitizer.
- `board::text()` usa il renderer condiviso; il Math Layout Engine 2D completo resta da implementare.

## 1.4.2 — UI integration increment

- Added recursive math layout module and wired it into natural editor screens.
- Added 3x3 keyboard-navigable launcher and connected RUN-MATRIX and GRAPH.
- Added Cartesian graph renderer with expression sampling, zoom and trace.
- Added reusable panel/title/popup/selection widgets and non-blocking animation
  timeline primitive.
- Added Canvas dirty bounds and partial LCD flush path.
- Added host tests for layout, graph, launcher, widgets, animation and dirty
  rectangles. Physical hardware and Pico SDK build remain unverified.


## 1.5.0-dev — Window Manager increment

- Added a fixed-capacity, allocation-free C++20 Window Manager.
- Centralized window registration, active screen selection, event dispatch and draw dispatch.
- Added per-window focus state and a bounded open/close navigation stack.
- Registered Home, Run-Matrix, Graph and Unavailable in the firmware main loop.
- Preserved the existing RunMatrixController and Graphics Engine interfaces.
- Added focused host tests and a Pico 2 W build script / hardware validation checklist.
- Host regression suite passes; RP2350 build and physical hardware validation remain pending.

## 1.5.2-dev — Run-Matrix fase 1: storico visibile

- Collegata la cronologia reale della `RunMatrixSession` alla schermata Run-Matrix.
- La UI mostra gli ultimi due calcoli precedenti con espressione in notazione naturale e risultato; il calcolo corrente resta nel pannello Risultato.
- Ridisposti pannelli e messaggi per il display 320×320, senza cambiare il motore di valutazione.
- Eseguita l'intera suite host: PASS.
- Questa è una prima tranche, non una dichiarazione di parità con fx-CG50. Replay con frecce, undo/redo, clipboard, menu/catalogo, formati e verifica fisica restano da implementare.

## Run-Matrix phase 2 — input testuale naturale e guida italiana

- Added function-style keyboard entry for `sqrt(3)`, `root3(27)`, ordinary function calls and parenthesized/negative exponents.
- Added parser aliases `rootN(x)`, numerical `integral(f(x),a,b)` and `derivative(f(x),x)`.
- Added natural display aliases for integral and derivative notation.
- Matched Run-Matrix history retention to the fx-CG50 manual's 30 calculation entries.
- Expanded the symbol guide to 16 Italian pages with short definitions and examples.
- Host test suite passes; PicoCalc firmware/hardware validation remains outstanding.

## 1.5.2-dev — Run-Matrix fase 3: modelli VPAM di calcolo

- Aggiunti nodi strutturati modificabili per integrale, derivata e sommatoria, con campi separati e navigazione SU/GIU.
- Collegata la serializzazione dei modelli al parser; aggiunta la sommatoria discreta inclusiva `sum(f,a,b)` con limiti interi e limite di ampiezza.
- Renderer naturale: simboli ∫, d/dx e Σ; le forme ASCII restano compatibili con la tastiera PicoCalc.
- Aggiunti test su modelli annidati con potenze, navigazione, simboli e valutazione.
- Non sono ancora assegnati tasti fisici dedicati ai tre modelli; il calcolo integrale/derivativo è numerico, non simbolico. Test hardware e build UF2 non eseguiti.


## 1.5.3-dev — VPAM parser correctness increment (2026-11-07)

- Audited the actual v1.5.3 archive: its embedded VERSION was `1.5.2-dev`; the working tree now identifies itself as `1.5.3-dev`.
- Standardized the public n-th-root call to `root(degree, radicand)`, matching the requested ASCII syntax. Updated NaturalEditor serialization, natural formatting, cheatsheet and tests.
- Added two-argument `frac(numerator, denominator)` while preserving one-argument `frac(x)` as the fractional-part function.
- Added callable `factorial(n)`, `nCr(n,r)` and `nPr(n,r)` aliases with integer/range validation.
- Added regression tests for `root(4,16)`, fractions, factorial, combinations, permutations and invalid inputs.
- Full host suite: PASS. Pico SDK/ARM toolchain are not configured here; no UF2 build or physical-device test is claimed.
- Remaining major VPAM work: a shared typed AST, full parser-to-editor structural conversion, structural selection/clipboard/undo-redo, complete matrix/vector/complex expression parsing, natural function and calculus templates, and renderer scrolling.

## 1.5.3-dev — VPAM shared AST increment (2026-11-07)

- Introduced `fx::ast::Node` / `Kind` as the canonical typed tree in `expression_ast.hpp`.
- Replaced the editor-owned node declaration with aliases to the shared AST; the renderer continues to consume that same node type.
- Centralized AST shape validation and scalar serialization; incomplete structures and currently unsupported subscript/matrix evaluation fail explicitly.
- Added `evaluate(const fx::ast::Node&, x)` so the calculator can evaluate the exact tree exposed by the natural editor.
- Added host smoke coverage for fraction/power trees, direct evaluation, invalid shape rejection and editor/evaluator type sharing.
- Important boundary: the legacy text parser still evaluates while parsing; parser-to-AST conversion and native AST evaluation are the next increment, not claimed complete.

## 2026-11-07 — VPAM AST end-to-end foundation
- Added precedence-aware `parseExpression()` producing typed AST nodes.
- Replaced AST evaluation's serialize-and-reparse bridge with a direct recursive visitor for the supported scalar subset.
- Added editor import through `NaturalEditor::setExpression()` and renderer support for binary, unary, and function-call nodes.
- Expanded VPAM smoke coverage to parse/evaluate/editor/render integration.
- Documented remaining VPAM parity gaps explicitly.
