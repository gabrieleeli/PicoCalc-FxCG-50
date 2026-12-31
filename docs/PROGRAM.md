# Program — guida (v1.21.0)

Solo **Pimoroni Pico Plus 2 W**. MENU › **B**. Al posto del Casio Basic del
capitolo 8 della fx-CG50, Program esegue **sottoinsiemi interpretati di C,
C++, C# e Java** scritti, salvati e organizzati come **file sorgente standard
sulla microSD**. Stato: **Available** dalla v1.21.0 (la tabella del capitolo
8 è completa per i quattro linguaggi). Analisi e tabelle costrutto per
costrutto: [ANALISI_FONTI_v1.20.0.md](reports/ANALISI_FONTI_v1.20.0.md) (C,
C++, C#, capitolo 8) e [ANALISI_FONTI_v1.21.0.md](reports/ANALISI_FONTI_v1.21.0.md)
(Java, voci completate); scelte e differenze:
[SVILUPPO_v1.20.0.md](reports/SVILUPPO_v1.20.0.md),
[SVILUPPO_v1.21.0.md](reports/SVILUPPO_v1.21.0.md); librerie:
[LIBRARIES.md](LIBRARIES.md); esempi completi:
[examples/program](examples/program/README.md).

## 1. Dove stanno i programmi

```
PICOCALC/CODE/C      .c  .h
PICOCALC/CODE/CPP    .cpp .hpp .h
PICOCALC/CODE/CS     .cs
PICOCALC/CODE/JAVA   .java (i pacchetti sono sottocartelle: util/Util.java con package util;)
PICOCALC/CODE/PY     .py (gli script di Python, v1.22.0)
PICOCALC/LIB/<LING>/<libreria>   librerie installate (LIBRARIES.md)
```

- Un programma è **un file sorgente qualsiasi**, senza righe aggiunte: si
  apre e si compila uguale sul PC. Un **progetto** è una cartella di primo
  livello in `CODE/<LING>`: RUN della cartella o di un suo file, anche in una
  sottocartella (un pacchetto di Java), compila tutti i sorgenti del
  linguaggio della cartella e delle sottocartelle (al più 64 file).
- In Java la classe `public` sta nel file con il suo nome
  (`Rubrica.java` → `public class Rubrica`), come vuole `javac`.
- (v1.23.0) Uscendo dall'editor con la microSD estratta il testo non si perde:
  resta in memoria, si riapre tornando in Program e si salva da solo quando la
  scheda torna (prima il salvataggio fallito era ignorato). I `.pcprog` della
  v1.17.0 si cercano solo sulla SD: quelli della flash interna ci arrivano con
  la copia dei file della flash della v1.23.0.
- La flash interna tiene solo le impostazioni, i file recenti con la riga e
  la colonna e la posizione del cursore (record del workspace, sezione
  `0x010A` versione 3). **Senza microSD** Program mostra «Inserire la scheda
  SD» e NEW apre un **file senza nome** (§2); con la SD piena «SD piena:
  liberare spazio»; con la SD protetta dall'interruttore dell'adattatore «SD
  in sola lettura (protezione)»; mai un crash.
- **Salvataggi atomici**: si scrive un file temporaneo, si verifica, poi si
  rinomina. Una SD tolta durante il salvataggio lascia il file vecchio
  intatto. Gli stessi salvataggi atomici valgono per i file scritti dai
  programmi (scritti alla chiusura del file o alla fine del programma; dopo un
  errore o AC sono scartati; in Java anche `flush()` non scrive, DJ12).
- **Migrazione** dalla v1.17.0: i `.pcprog` di `PICOCALC/PROG` (flash o SD)
  e gli script di `PICOCALC/PY` diventano sorgenti standard nelle cartelle
  del loro linguaggio (`HELLO.pcprog` con `// pcprog: C++` →
  `CODE/CPP/HELLO.cpp`). Program la propone alla prima apertura (menu
  *Converti in PICOCALC/CODE (originali tenuti)* / *Converti ed elimina gli
  originali dalla flash* / *Non chiedere più*; EXIT la ripropone al prossimo
  ingresso); si rilancia con **MIGR** di SET UP.

## 2. Gestore dei file

Elenco della cartella con le sottocartelle tra parentesi, dimensione dei
file, `*` dopo il nome dei file protetti da password (come la fx-CG50),
ordinamento per nome, tipo o dimensione. Lettera = salto al primo nome che
inizia così; EXE apre una cartella o esegue un file; EXIT sale di una
cartella.

| Pagina | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | **EXE** (RUN) | **EDIT** | **NEW** (file, progetto, cartella) | **DEL** (conferma) | **DEL·A** (tutto il contenuto della cartella, conferma) |
| 2 | **SRC** (SEARCH: nomi che iniziano con il testo, anche nelle sottocartelle) | **REN** | **COPY** | **MOVE** | **SORT** |
| 3 | **PASS** (password) | **LIB** | **SETUP** | **DEBUG** | **RECENT** |

- **NEW › File** o **Progetto** › **modello** › nome › **password** (vuota =
  nessuna). Sette modelli per linguaggio, gli stessi programmi in C, C++, C#
  e Java: *Ciao*, *Input e calcolo* (due numeri, somma e media), *Funzioni*
  (fattoriale ricorsivo e iterativo), *Classi* (una classe `Rettangolo`; in C
  una `struct`), *Collezioni* (C: array e `qsort`; C++: `vector` e `map`; C#:
  `List` e `Dictionary`; Java: `ArrayList` e `HashMap`), *File* (scrive e
  rilegge `dati.txt`), *Grafico fx* (y = sin x in Graph, F6). Un progetto ha
  il modello nel file principale e un modulo `util` (C/C++: `util.h` e
  `util.c`/`.cpp`; C#: `Util.cs`; Java: il pacchetto `util/Util.java`); la
  password di un progetto protegge il file principale. **NEW › Cartella**
  chiede solo il nome. Per Python c'è solo *Ciao*; dalla v1.22.0 gli script
  si scrivono ed eseguono nella modalità [Python](PYTHON.md), il cui NEW crea
  un file vuoto come la calcolatrice (17-2).
- **RECENT**: gli ultimi 8 file aperti, il più recente per primo; EXE riapre
  il file nell'editor alla riga e alla colonna in cui lo si è lasciato; un
  file sparito esce dall'elenco con «File non trovato».
- **Senza microSD** NEW apre un **file senza nome** nel linguaggio di SET UP
  (modello *Ciao*): si modifica, si esegue (RUN, DEBUG), ma SAVE dice
  «Inserire la scheda SD»; con la SD inserita SAVE chiede il nome e salva in
  `CODE/<LING>`. EXIT da un file senza nome modificato chiede «Il file senza
  nome si perde. Uscire?».
- **Nomi**: 1–40 caratteri `A-Z a-z 0-9 _ - .` (la fx-CG50 ne ammette 8
  maiuscoli, differenza D2); in Java il nome di un file nuovo è un
  identificatore che non è una parola riservata.
- **Password** come sulla fx-CG50: chiesta per EDIT e DEBUG (e per toglierla),
  non per RUN; una password vuota la toglie. Si conserva come impronta SHA-256
  in `PICOCALC/CODE/.passwords` e segue il file in REN/MOVE/COPY; protegge
  l'interfaccia, non il file sul PC (D4).

## 3. Editor

Numeri di riga (si nascondono in SET UP: resta una colonna di 2 pixel per i
punti d'interruzione), **evidenziazione** (parole chiave, tipi, stringhe e
blocchi di testo, numeri, commenti, direttive), **rientro automatico** dopo
`{` e `}` riallineata, **parentesi corrispondente** evidenziata e **parentesi
senza compagna in rosso** (stringhe, caratteri e commenti non contano),
caratteri UTF-8 interi (lettere accentate nelle stringhe), cursore con la
colonna nella barra.

| Pagina | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | **RUN** (salva ed esegue) | **SAVE** | **FIND** (SHIFT+FIND: successivo) | **REPL** (uno per volta o tutti) | **JUMP** › TOP, BTM, LINE (riga), MATCH (parentesi compagna), ERR |
| 2 | **UNDO** | **REDO** | **SAV·AS** | **BRK** (punto d'interruzione sulla riga) | **DEBUG** |
| 3 | **TOP** | **BTM** | **ERR** (cursore sull'ultimo errore, anche in un altro file) | **MENU** (costrutti e funzioni `fx`) | **CHAR** (simboli) |

- **REPL**: testo, sostituto, poi *Uno per volta* (ogni occorrenza dall'inizio
  del testo è evidenziata: F1 **SÌ** sostituisce, F2 **NO** salta, F3 **TUTTI**
  sostituisce le rimanenti, EXIT finisce; un solo UNDO annulla tutto) o
  *Tutti*; alla fine «N sostituzioni». SET UP › **Ricerca** «Aa≠aa» / «Aa=aa»
  vale per FIND e REPL.
- **JUMP › MATCH** porta il cursore sulla parentesi compagna di quella sotto
  (o prima del) cursore; senza compagna: «Parentesi senza compagna».
- **MENU**: i costrutti del linguaggio del file (`if`, `if / else`, `for`,
  `while`, `do / while`, `switch`, funzione o metodo, classe o `struct`,
  `try / catch`, `main`, stampa, lettura) inseriti al cursore con il rientro
  della riga e il cursore nel primo punto da completare; l'ultima voce apre
  le **funzioni fx** del linguaggio (`fx_calc`, `fx::calc`, `Fx.Calc`,
  `Fx.calc`…). **CHAR**: griglia di simboli (`{ } [ ] ( ) < > & | ^ ~ …`,
  π θ ≤ ≥ ≠ ° ± × ÷ √ ∞ Σ α β λ μ à è é ì ò ù), frecce ed EXE.

Tastiera: Ctrl+S salva, Ctrl+Z/Ctrl+Y annulla/ripete, Ctrl+F trova,
Ctrl+frecce selezionano, Ctrl+C/X/V copia/taglia/incolla, Tab inserisce
quattro spazi; EXIT salva e torna all'elenco. Nelle domande (Trova,
Sostituisci, riga, password) il testo proposto si sostituisce scrivendo o si
cancella con DEL; in *Sostituisci con* il testo vuoto cancella le
occorrenze.

**File grandi**: fino a 256 KB il file si apre per intero; da 256 KB a
**4 MB** (limite dichiarato e provato da `program_flow_test`) si apre **a
blocchi** di righe intere: Pagina giù alla fine del blocco e Pagina su
all'inizio passano al blocco successivo o precedente (il blocco modificato
si salva con una riscrittura atomica del file). L'interprete esegue file fino
a 256 KB ciascuno e progetti fino a 1 MB.

## 4. RUN, input, errori

- **RUN** (F1 dell'editor o EXE nell'elenco) salva, compila il sorgente
  dalla SD e lo esegue **a passi**: l'interfaccia resta viva, **AC = Break**
  in ogni momento (anche durante l'input o in pausa). L'uscita scorre sul
  display (le tabulazioni ogni 4 colonne); F6 **GRAPH** mostra i disegni
  della libreria `fx`; F2 **EDIT** torna all'editor.
- **Annidamento** (v1.36.0): si compila su una pila di 768 KB, che basta per somme di 250 termini, 50 livelli di
  parentesi o di blocchi e 120 `else if`; oltre c'è «Stack ERROR» con la riga. In esecuzione, una libreria che
  scende in più di circa 50 oggetti uno dentro l'altro (il testo di liste dentro liste, un confronto che ne chiama
  un altro) dà «Nesting ERROR». Le chiamate del programma a sé stesso arrivano a 2 000.
- **Input**: la riga con «?» raccoglie una riga di testo (`scanf`, `cin`,
  `Console.ReadLine`, `Scanner`, `BufferedReader.readLine`); **Ctrl+D** chiude
  l'input (EOF: `scanf` restituisce `EOF`, `cin` diventa falso, `ReadLine` e
  `readLine` restituiscono `null`, `Scanner.hasNext…` diventa falso).
- **Errori** con file, riga e colonna, nel nome della fx-CG50 (Syntax, Math,
  Dimension, Memory, Nesting, Argument, Go…) o dell'eccezione del linguaggio
  (`NullReferenceException`, `std::out_of_range`, `java.lang.NullPointerException`…):
  la finestra d'errore, poi EXIT porta l'editor sul punto dell'errore con la
  riga evidenziata. In **Java** un'eccezione non catturata scrive sulla
  console quello che scrive il JDK (`Exception in thread "main" …`, le righe
  `at Classe.metodo(File.java:N)`, `Caused by:`, `Suppressed:`) e il programma
  finisce con il codice 1.

## 5. DEBUG (estensione, D8)

DEBUG (F5 della pagina 2 dell'editor o F4 della pagina 3 dell'elenco) esegue
il programma in pausa prima della prima istruzione di `main`. La schermata
mostra la funzione, il file e la riga **che sta per essere eseguita**, sette
righe di sorgente intorno (con i punti d'interruzione in rosa) e le variabili
della funzione.

| Pagina | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | **STEP** (alla prossima riga, anche dentro le funzioni chiamate) | **OVER** (alla prossima riga della stessa funzione) | **OUT** (torna al chiamante, sulla riga della chiamata) | **CONT** (fino al prossimo punto d'interruzione) | **VARS** (variabili locali e globali `::nome`, oggetti, array e contenitori espandibili con EXE) |
| 2 | **CALLS** (pila delle chiamate) | **BRK** (punto d'interruzione sulla riga mostrata) | **STOP** | | |

**CALLS** elenca le cornici (la più interna per prima: funzione, file e
riga); EXE ne sceglie una: il sorgente mostra la sua riga (in arancione, con
«cornice 2 di 3») e VARS le sue variabili. STEP, OVER, OUT e CONT ripartono
sempre dalla cornice in cima. Un **punto d'interruzione** (BRK sulla riga
nell'editor o nel DEBUG) scatta quando l'esecuzione **entra** nella riga: un
ciclo scritto su una riga sola si ferma una volta, il corpo di un ciclo su
più righe a ogni giro, una funzione ricorsiva in ogni chiamata. AC in pausa
ferma il programma e chiude i file.

## 6. I linguaggi

Tabelle complete (LK, LC, LP, LS) in
[ANALISI_FONTI_v1.20.0.md §4](reports/ANALISI_FONTI_v1.20.0.md) e (LJ) in
[ANALISI_FONTI_v1.21.0.md §4–5](reports/ANALISI_FONTI_v1.21.0.md). In breve:

- **C (C11)**: tipi interi a 8–64 bit (modello LP64, overflow con
  avvolgimento, D9), `float`/`double`, array fino a 4 dimensioni e a
  lunghezza variabile con **controllo dei limiti**, struct, enum, typedef,
  **puntatori controllati** (NULL, oltre la fine, dopo `free` → errore),
  puntatori a funzione (anche alle funzioni della libreria: `integra(sin, 0,
  M_PI)`), preprocessore, `stdio.h` (printf/scanf completi, file), `stdlib.h`
  (malloc/calloc/realloc/free controllati, qsort, bsearch, rand), `string.h`,
  `ctype.h`, `math.h`, `time.h`, `limits.h`, `float.h`, `stdint.h`,
  `stdbool.h`. `strcmp`/`memcmp` restituiscono la differenza dei byte come
  glibc.
- **C++ (C++17)**: classi con accesso controllato, costruttori (liste di
  inizializzazione, delega, copia), distruttori a fine blocco, ereditarietà
  semplice e `virtual`, overload di funzioni e operatori (anche `friend
  operator<<`), riferimenti, namespace, **template** di funzione e di classe
  (anche con parametri interi e con lambda come argomenti), `auto`, range-for,
  binding strutturati, `enum class`, lambda con catture, eccezioni;
  `std::string`, `iostream`/`iomanip`, `fstream`/`sstream`, `vector`, `map`,
  `set`, `unordered_map`/`unordered_set` (ordine d'inserimento, D10),
  `pair`, `stack`, `queue`, `deque`, `list`, `<algorithm>`/`<numeric>`
  essenziali. Un `ofstream` locale si scrive alla fine del suo blocco (come il
  distruttore).
- **C# (C# 10)**: classi, struct, proprietà, interfacce (anche
  `IComparable<T>`), ereditarietà, generici dell'utente con vincoli, enum,
  `switch` senza fall-through, nullable, lambda e delegati (`Func`, `Action`,
  `Predicate`, `Comparison`; anche `Math.Sin` come delegato), eccezioni .NET
  con i messaggi inglesi di .NET, stringhe UTF-16, `StringBuilder`,
  interpolazione con allineamento e formati, `List`, `Dictionary`,
  `HashSet`, `Queue`, `Stack`, `File`/`StreamReader`/`StreamWriter`
  confinati, `Math`, `Convert`, `Parse`/`TryParse`, `Random` con la sequenza
  di .NET. I numeri si scrivono con la **cultura invariante** (`3.5`,
  `1,234.50`, `Infinity`).
- **Java (Java 17, v1.21.0)**: classi con accesso controllato, costruttori
  (`this(…)`, `super(…)`), blocchi d'inizializzazione e `static`
  (inizializzazione al primo uso, JLS 12.4), ereditarietà con metodi virtuali,
  `abstract`, `final`, interfacce con metodi `default` e `static`, classi
  **annidate, interne, locali e anonime** (catture effettivamente final),
  **enum** con campi e metodi, **record**, `sealed`, **generici** con limiti e
  wildcard (come dopo la cancellazione dei tipi: un solo insieme di campi
  `static`), **lambda** e **riferimenti a metodo**, `switch` classico e con le
  frecce, anche come espressione con `yield`, `var`, `instanceof` con il
  modello, blocchi di testo, autoboxing con la cache −128…127 e `==` per
  identità, eccezioni con `try`/`catch`/`finally`, multi-catch e
  try-with-resources (eccezioni soppresse). Libreria: `String` (anche
  `split`, `replaceAll`, `matches` con le espressioni regolari),
  `StringBuilder`, wrapper, `Math`/`StrictMath`, `Character`,
  `String.format`/`printf` con i formati e i controlli del Formatter del JDK
  (anche `%a`; non le date `%t…`), `Scanner`, `Random` con la
  sequenza del JDK, `ArrayList`, `LinkedList`, `ArrayDeque`, `HashMap`
  (nell'ordine del JDK), `LinkedHashMap`, `TreeMap`, `HashSet`, `TreeSet`,
  `PriorityQueue`, `Collections`, `Arrays`, `Objects`, `Optional`,
  `java.util.function`, file con `BufferedReader`, `PrintWriter`, `Files` e
  `Path` nella cartella del programma. I numeri si scrivono con
  `Locale.ROOT` (DJ1); `Double.toString` dà le cifre del JDK.
- **Non supportati** con un errore chiaro e la posizione: union, campi di
  bit, variadiche dell'utente, ereditarietà multipla, specializzazione e
  template variadici, smart pointer, `std::function`, LINQ, `async`, `record`
  di C#, tuple, `switch` come espressione in C#; in Java thread, stream
  (`stream()`, `Collectors`), reflection, annotazioni dell'utente, costanti
  degli `enum` con un corpo, `BigInteger`/`BigDecimal`, `java.time`, `Pattern`;
  il resto delle righe «non supportato» delle tabelle.

I file aperti dai programmi stanno **nella cartella del programma** (percorsi
relativi; `..` o assoluti → errore). Le librerie installate si usano con
`#include <nome.h>` (C/C++), `using Namespace;` (C#) o `import
pacchetto.Classe;` (Java).

## 7. Libreria `fx` (servizi della calcolatrice)

Stessi servizi nei quattro linguaggi; i nomi seguono le convenzioni di
ciascuno: **C** `fx_nome` in minuscolo (`fx_getvar`, `fx_stat1var`), **C++**
`fx::nome` in camelCase (`fx::getVar`, `fx::stat1Var`), **C#** `Fx.Nome` in
PascalCase (`Fx.GetVar`, `Fx.Stat1Var`), **Java** `Fx.nome` in camelCase
(`Fx.getVar`, `Fx.stat1Var`, senza import).

| Gruppo | C++ (esempi) |
|---|---|
| Calcolo | `calc("2+3*sin(1)")`, `calcExact("1/3+1/6")` (risultato esatto come testo), `getAns()` |
| Variabili, liste, matrici | `getVar('A')`, `setVar('A', v)`, `getList(n, i)`, `getList(n)` (vettore), `setList(n, i, v)`, `setList(n, vettore)`, `listSize(n)`, `getMat('A', r, c)`, `setMat(...)`, `matRows`, `matCols`, `getMatrix('A')`, `setMatrix('A', vv)` |
| Testo e tasti | `locate(col, riga, valore)`, `clrText()`, `getKey()`, `waitKey()`, `pause()` (◢, EXE prosegue) |
| Grafica (in Graph, F6) | `cls()`, `viewWindow(xmin, xmax, xscl, ymin, ymax, yscl)`, `plot(x, y)`, `line(x1, y1, x2, y2)`, `circle(x, y, r)`, `text(x, y, "s")`, `graphY("x^2")`, `vertical(x)`, `horizontal(y)`, `pxlOn/pxlOff/pxlChg/pxlTest(r, c)`, `setColor("Red")`, `drawGraph()`, `command("comando Run-Matrix")` |
| Statistiche | `stat1Var(lista)` o `stat1Var(vettore)` → `n mean sum sumSq popSd sampleSd min q1 median q3 max`; `stat2Var(...)` → `n meanX … sumXY minX maxX minY maxY`; `regression(tipo, x, y)` → `a b c d e r r2 n` con i tipi 0–11 della fx-CG50 (0 ax+b, 1 Med-Med, 2 quadratica, 3 cubica, 4 quartica, 5 log, 6 ae^bx, 7 ab^x, 8 potenza, 9 sin, 10 logistica, 11 a+bx) |
| Distribuzioni | `normPD/normCD/invNorm`, `tPD/tCD/invT`, `chiPD/chiCD/invChi`, `fPD/fCD/invF`, `binomPD/binomCD/invBinom`, `poissonPD/poissonCD/invPoisson`, `geoPD/geoCD/invGeo` (motore di OPTN › STAT › DIST) |
| CAS (v1.34.0) | `cas("factor(x^2-1)")` (testo), `casValue("sqrt(2)")` (numero), `casNotes()` (condizioni e soluzioni scartate dell'ultimo calcolo); in C `fx_cas`, `fx_cas_value`, `fx_cas_notes`, in C# `Fx.Cas`…; comandi in [CAS.md](CAS.md#comandi). Dalla v1.35.0 anche i comandi universitari (`cas("laplace(sin(t))")`); `converge(…)` dà la frase con il carattere. Un risultato che manca è un errore del programma; bloccato in Examination |
| Finanza | `tvmN/tvmI/tvmPV/tvmPMT/tvmFV`, `smplSI/smplSFV`, `npv/nfv/pbp/irr`, `amortBal/amortInt/amortPrn/amortSumInt/amortSumPrn`, `eff/apr`, `days` (motore di Financial) |

In C i risultati statistici sono struct (`FxStat1`, `FxStat2`, `FxReg`) e
le liste si passano come array con la lunghezza (`fx_stat1var_data(a, n)`);
in C# i campi sono in PascalCase (`s.Mean`, `r.A`); in Java `Fx.Stat1`,
`Fx.Stat2` e `Fx.Reg` hanno i campi del C++ e le liste si passano come
`double[]`. In C# e Java un errore di un servizio è una `FxException`.

## 8. SET UP

**Indice LIB**: indirizzo HTTPS dell'`index.json` delle librerie
(predefinito: la cartella `libraries/` di questo repository su GitHub);
**Ordine**: nome, tipo o dimensione; **Linguaggio**: C, C++, C# o Java del
file senza nome (senza microSD); **Numeri di riga**: Sì/No; **Ricerca**:
«Aa≠aa» (maiuscole distinte) o «Aa=aa» per FIND e REPL; F5 **MIGR** ripete
la migrazione.

## 9. Differenze dalla fx-CG50 e dal PC

D1 linguaggi al posto del Casio Basic (i comandi del capitolo 8 sono la
libreria `fx`); D2 nomi lunghi; D3 cartelle e progetti; D4 password nella SD;
D5 niente SAVE/LOAD in testo (i programmi sono già testo); D6 niente `Prog`
(include/using/import e librerie); D7 grafica e tasti della PicoCalc; D8
DEBUG come estensione; D9 overflow con avvolgimento e LP64; D10 ordine
d'inserimento degli `unordered_*`; D11 nessun distruttore per i temporanei
del C++; D12 `time()` dall'accensione. Dettagli in
[ANALISI_FONTI_v1.20.0.md §8](reports/ANALISI_FONTI_v1.20.0.md).

Java rispetto al JDK 21 (DJ1–DJ17): `Locale.ROOT`, eccezioni *checked* non
controllate alla compilazione, `hashCode()` d'identità e ordine di
`Set.of`/`Map.of` fissi, messaggi delle `NullPointerException` con i nomi
delle variabili, `Character` esatto fino a U+017F, per il greco, il cirillico
e i blocchi principali, viste delle collezioni come copie (`subList`,
`headMap`, `Arrays.asList`…), l'ultimo bit di `Math.sin`…, `currentTimeMillis`
dall'accensione, solo le cornici del programma nelle pile, file scritti alla
chiusura, generici senza il controllo dell'invarianza. Dettagli in
[ANALISI_FONTI_v1.21.0.md §8](reports/ANALISI_FONTI_v1.21.0.md) e
[SVILUPPO_v1.21.0.md §5](reports/SVILUPPO_v1.21.0.md).

## 10. Come è provato

`program_lang_test` (un caso per costrutto, uscite di gcc/g++/.NET/JDK,
debugger DB-01…DB-07 e CALLS nei quattro linguaggi), `program_corpus_test`
(84 programmi in `tests/program_corpus`, 33 in Java, con le uscite prodotte
da gcc, g++, Mono e javac/java 21, confrontate byte per byte, anche il codice
d'uscita), `program_java_ref_test` (tabelle del JDK: `Double.toString`,
`String.format`, `Random`, ordine delle collezioni, `Character`),
`program_core_test`, `code_store_test` (anche i 28 modelli contro i
compilatori veri e la SD in sola lettura), `program_flow_test`
(dall'interfaccia: gestore dei file, NEW con i modelli e la password, RECENT,
editor, MATCH, sostituzione uno per volta, MENU, CHAR, file grandi, password,
DEBUG con CALLS, file senza nome, SD in sola lettura, progetto Java, LIB),
`libraries_test` (librerie del repository ed esempi), i fuzzer `fuzz_c`,
`fuzz_cpp`, `fuzz_cs`, `fuzz_java`, `fuzz_program`, `fuzz_codestore` e gli
screenshot 203–244 del simulatore. Prove sul dispositivo:
[HARDWARE_TEST_v1.21.0.md](HARDWARE_TEST_v1.21.0.md).
