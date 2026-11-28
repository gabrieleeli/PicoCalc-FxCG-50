# Analisi delle fonti — v1.21.0: Java in Program e capitolo 8 completo

Scritto **prima** del codice della v1.21.0 (fase 0). Obiettivo della versione:
aggiungere **Java** a Program sulla Pimoroni Pico Plus 2 W come quarto
linguaggio, sullo stesso nucleo della v1.20.0 (interpretato dal sorgente,
file `.java` standard sulla microSD in `PICOCALC/CODE/JAVA`, progetti come
cartelle con i **pacchetti come sottocartelle**, librerie in
`PICOCALC/LIB/JAVA`), e completare le voci del capitolo 8 rimandate dalla
v1.20.0 ([SVILUPPO_v1.20.0.md §3](SVILUPPO_v1.20.0.md#3-scostamenti-dallanalisi)).
**Program passa ad Available** solo se la tabella del §3 è completa per C,
C++, C# e Java e il cancello è verde.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): manuale fx-CG50
v3.60 solo come descrizione del comportamento; **Raspberry Pi Pico 2 W
congelato alla v1.16.0** (nessun byte nuovo nella sua immagine salvo la
stringa della versione: Program non vi esiste); codice nuovo solo sulla
**Pimoroni Pico Plus 2 W**; cancello completo; un test per voce; un solo
commit su `main` in fast-forward («PicoCalc FxCG-50 v1.21.0: Java in Program
…»); HARDWARE_TEST da **HW-314**; nessun «TESTED ON HARDWARE» senza prova
fisica. Le scelte tecniche hanno una risposta scritta qui (§10) senza chiedere
conferme, come richiesto.

## 1. Fonti

| # | Fonte | Uso |
|---|---|---|
| 1 | *fx-CG50 Software User's Guide* v3.60, capitolo 8 (pagine 8-1…8-14) | comportamento della modalità, già riassunto in [ANALISI_FONTI_v1.20.0 §1](ANALISI_FONTI_v1.20.0.md#1-fonti); nessun testo copiato |
| 2 | Codice a `main` = `807e4dc` (v1.20.0) | punto di partenza (§1.1, §2) |
| 3 | *The Java Language Specification*, Java SE 17 Edition (JLS 17) | semantica dei costrutti del §4 (tipi, conversioni, overflow, `switch`, inizializzazione delle classi §12.4, espressioni costanti §15.29, blocchi di testo §3.10.6, `record` §8.10) |
| 4 | *Java SE 17 API Specification* (javadoc di `java.lang`, `java.util`, `java.util.function`, `java.io`, `java.nio.file`) | comportamento delle classi della libreria del §5; gli algoritmi che la documentazione **specifica** (generatore di `java.util.Random`, `Collections.shuffle`, sintassi di `java.util.Formatter`, forma di `Double.toString`) sono riprodotti dalla descrizione |
| 5 | **OpenJDK 21.0.13.1** sul PC (`javac`, `java`, pacchetto di Ubuntu 24.04) | **riferimento differenziale**: uscite dei programmi del corpus, tabelle dei formati, dei semi di `Random`, dell'ordine di `HashMap` e dei messaggi delle eccezioni. Usato come una calcolatrice di prova: nessun codice dell'OpenJDK (GPL) è copiato; le implementazioni sono scritte dal comportamento documentato e osservato |

### 1.1 Punto di partenza verificato

| Controllo | Esito |
|---|---|
| `git fetch origin main` | `main` = `807e4dc` (v1.20.0); branch `claude/blissful-knuth-x1ei65` allineato con un merge senza riscritture (stesso albero di `main`) |
| Test della v1.20.0 | Plus 72/72 (22 482 controlli), Pico 2 W 54/54, ASan/UBSan/TSan, corpus 51/51 (cancello della v1.20.0) |
| Firmware della v1.20.0 | Plus **3 639 624 B** (87 % di 4 MB; budget 3 774 873 B: restano **135 249 B** per la v1.21.0 e la v1.22.0); Pico 2 W **1 944 228 B** |
| Prova di recupero della flash (§7) | gli stessi 14 sorgenti che sul Pico 2 W sono a `-Os` dalla v1.16.0 (eActivity, editor di testo, workspace, file, SYSTEM, MEMORY, AI Chat, shell delle modalità) compilati a `-Os` anche sulla Plus: immagine **3 485 192 B** (83 %), restano **289 681 B**; nessun warning |
| JDK | `javac 21.0.13.1`, `java` OpenJDK 21.0.13.1+2; le prove si eseguono con `-Duser.language=en -Duser.country=US` (§8, DJ1) |

Comportamenti del JDK 21 misurati prima del codice (programma di prova nel
blocco degli appunti, ripetuti nei test del §11):

| Area | Esempio misurato |
|---|---|
| `Double.toString` | `1.0`, `0.1`, `1.0E7`, `0.001`, `1.0E-4`, `33.333333333333336`, `2.0E23`, `4.9E-324`, `9.223372036854776E18`, `1.23456789E7`; `float`: `0.33333334`, `1.0E10`, `3.4028235E38` (cifre più corte, JDK 19+) |
| `String.format` | `%.1f` di 0.15 → `0.2`, `%.2f` di 0.125 → `0.13`, `%.2f` di 1.005 → `1.01`, `%.0f` di 0.5 → `1` (arrotondamento HALF_UP sulle cifre di `Double.toString`, non sul valore binario come il C); `%g` di 0.0001234 → `0.000123400`; `%,d` → `1,234,567`; `%h` di "hi" → `d01` |
| `Random(42)` | `nextInt()` = −1170105035, poi `nextInt(100)` = 63, `nextDouble()` = 0.6832234717598454, … `nextInt(5, 10)` = 7 |
| `HashMap` | 15 parole → ordine dei secchi della tabella di 32 dopo il raddoppio (`{banana=1, zebra=1, over=1, …}`); `HashSet` da `List.of(100, 5, 17, 33, 16, 1, 64, -3)` → `[16, 64, 17, 33, 1, -3, 100, 5]` |
| `PriorityQueue` | da `List.of(5, 3, 8, 1, 9, 2)` e `add(0)` → `[0, 3, 1, 5, 9, 8, 2]` (heap del JDK) |
| Identità | `Integer` 127 == 127 vero, 128 == 128 falso; letterali `"hi" == "hi"` vero, `new String("hi")` e `"h" + "i"` calcolato falso, `intern()` vero |
| Messaggi | `Index 5 out of bounds for length 3`, `Range [2, 1) out of bounds for length 3`, `For input string: "12a"`, `/ by zero`, `Cannot invoke "String.length()" because "<local8>" is null`, `class java.lang.String cannot be cast to class java.lang.Integer (…)` |

## 2. Cosa c'è oggi (v1.20.0, Base)

| Parte | Stato |
|---|---|
| Nucleo | sorgente → albero comune → istruzioni di una macchina a pila iterativa, valori da 16 byte, heap TLSF + GC, coroutine per i nativi che richiamano il programma, debug ([ANALISI_FONTI_v1.20.0 §5](ANALISI_FONTI_v1.20.0.md#5-progetto-del-nucleo-condiviso)) |
| Java | `program_parse_java.cpp` dà «Java arriva nella v1.21.0». Già pronti nel nucleo: `Dialect::Java`, i generi nativi `NK::JArrayList`…`NK::JOptional`, `MapObj` modo 2 (HashMap di Java), `StrWObj` con l'impronta in cache, `byte` con segno, metodi virtuali per definizione, `main` di Java cercato, la classe `Fx` con i nomi di Java (36 voci), le parole chiave dell'evidenziazione |
| Capitolo 8 | tutte le voci della tabella della v1.20.0 salvo le dieci rimandate: PM-01 segno `*`, PM-05 modelli e password a NEW, PM-13 RECENT, PM-15/SD-02 file senza nome senza SD, ED-01 numeri di riga nascosti, ED-04 MATCH e parentesi in rosso, ED-06 sostituzione una per volta e maiuscole, ED-11 MENU e CHAR, DB-05 CALLS, SD-03 SD in sola lettura |

## 3. Tabella di parità (a): il capitolo 8 per i quattro linguaggi

Legenda: ✔ presente e provato nella v1.20.0; **nuovo** = da fare nella
v1.21.0; — non applicabile. «comune» = codice indipendente dal linguaggio,
provato una volta e in più con un file Java. Test: **PF** =
`program_flow_test` (firmware guidato dai tasti), **CS** = `code_store_test`,
**LK** = `program_lang_test` (nucleo e linguaggi), **LM** = `lib_manager_test`,
**LB** = `libraries_test`; ogni voce ha un caso con l'id nel nome (per Java
il suffisso `-java`).

### 3.1 Elenco dei programmi (8-1, 8-2, 8-6, 8-7)

| Id | Voce | C | C++ | C# | Java | Test |
|---|---|---|---|---|---|---|
| PM-01 | Elenco di `CODE/<LING>` con cartelle, file e byte, ordine alfabetico; **`*` dopo il nome dei file protetti** come la fx-CG50 (oggi «(password)») | ✔ / **nuovo** `*` | ✔ / **nuovo** | ✔ / **nuovo** | **nuovo** (`JAVA`) | PF PM-01 |
| PM-02 | Navigazione nelle cartelle (e nei pacchetti di Java) | ✔ | ✔ | ✔ | **nuovo** | PF |
| PM-03 | EXE/RUN del file; progetto: il file con `main` (Java: la classe con `public static void main(String[])`; più d'una: si sceglie) | ✔ | ✔ | ✔ | **nuovo** | PF, LK |
| PM-04 | EDIT di ogni file del progetto | ✔ | ✔ | ✔ | **nuovo** | PF |
| PM-05 | **NEW con i modelli** (sette per linguaggio, §6.1) e **password facoltativa** come 8-10 | ◐ un modello | ◐ | ◐ | **nuovo** | PF PM-05: ogni modello dei quattro linguaggi compila ed esegue; password a NEW |
| PM-06…PM-11 | DEL, DEL-ALL, SEARCH, RENAME, COPY, MOVE, SORT | ✔ comune | ✔ | ✔ | ✔ con un file `.java` | PF, CS |
| PM-12 | SET UP: linguaggio dei file nuovi (anche Java), ordine, **numeri di riga**, **ricerca con maiuscole/minuscole**, indice delle librerie | ◐ | ◐ | ◐ | **nuovo** | PF |
| PM-13 | **RECENT**: gli ultimi 8 file aperti (nel record), riaperti nell'editor alla riga e colonna salvate | **nuovo** comune | | | | PF PM-13 |
| PM-14 | LIB dall'elenco | ✔ | ✔ | ✔ | **nuovo** (`LIB/JAVA`) | PF, LB |
| PM-15 | Senza microSD: «Inserire la scheda SD» e **NEW apre un file senza nome** che si esegue ma non si salva finché la SD non c'è | ◐ messaggio | | | | PF PM-15 (anche Java) |

### 3.2 Password (8-10, 8-11)

| Id | Voce | Quattro linguaggi | Test |
|---|---|---|---|
| PW-01 | Password a NEW (**nuovo**) o con PASS; `*` nell'elenco (**nuovo**) | comune | PF |
| PW-02…PW-04 | EDIT/DEBUG chiedono la password, RUN no, PASS la toglie, niente salto all'errore senza password | ✔ comune | PF |
| PW-05, PW-06 | `.passwords`; RENAME/COPY/MOVE la portano, DEL la toglie | ✔ comune | CS |

### 3.3 Esecuzione ed errori

| Id | Voce | C | C++ | C# | Java | Test |
|---|---|---|---|---|---|---|
| RN-01 | Esecuzione a passi, console, input (Java: `Scanner(System.in)`, `BufferedReader`) | ✔ | ✔ | ✔ | **nuovo** | LK, PF |
| RN-02 | AC = Break ovunque, nessun file aperto | ✔ | ✔ | ✔ | **nuovo** | LK, PF |
| RN-03 | Fine: «Done», console consultabile; Java: `System.exit(n)` mostra il codice | ✔ | ✔ | ✔ | **nuovo** | PF |
| RN-04 | Errori di compilazione con file, riga, colonna e salto all'editor | ✔ | ✔ | ✔ | **nuovo** | LK, PF |
| RN-05 | Errori di esecuzione con la pila; Java: `Exception in thread "main" java.lang.…: messaggio` e le righe `\tat Classe.metodo(File.java:N)` nella console | ✔ | ✔ | ✔ | **nuovo** | LK, PF |
| RN-06 | Limiti (memoria `OutOfMemoryError: Java heap space`, ricorsione `StackOverflowError`) | ✔ | ✔ | ✔ | **nuovo** | LK |
| RN-07 | GRAPH per i disegni di `Fx` | ✔ | ✔ | ✔ | **nuovo** | PF |
| RN-08 | `args` vuoto (`args.length` = 0) | ✔ | ✔ | ✔ | **nuovo** | LK |

### 3.4 Editor

| Id | Voce | Quattro linguaggi | Test |
|---|---|---|---|
| ED-01 | Numeri di riga; **SET UP li nasconde** (**nuovo**) | comune | PF ED-01 |
| ED-02 | Evidenziazione per linguaggio (Java: parole chiave, annotazioni `@`, blocchi di testo `"""`) | ✔ C/C++/C#, **nuovo** Java | PF, test dell'evidenziazione |
| ED-03 | Rientro automatico | ✔ comune | PF |
| ED-04 | Parentesi abbinate; **JUMP › MATCH** salta alla compagna, **parentesi senza compagna in rosso** (**nuovo**) | comune | PF ED-04 |
| ED-05 | TOP, BOTTOM, GOTO, ERR | ✔ comune (dentro JUMP, §6.4) | PF |
| ED-06 | SEARCH come 8-5; REPLACE **uno per volta con conferma** o tutti, **maiuscole/minuscole a scelta** (**nuovo**) | comune | PF ED-06 |
| ED-07…ED-10 | Copia/incolla, UNDO/REDO, SAVE/SAVE·AS, file a blocchi fino a 4 MB | ✔ comune | PF, CS |
| ED-11 | **MENU** dei costrutti del linguaggio e delle funzioni `fx` inseriti al cursore, **CHAR** dei simboli (**nuovo**) | per linguaggio | PF ED-11 (quattro linguaggi) |
| ED-12, ED-13 | Tab/UTF-8/BOM/CRLF; BRK | ✔ comune | PF |

### 3.5 DEBUG

| Id | Voce | C | C++ | C# | Java | Test |
|---|---|---|---|---|---|---|
| DB-01…DB-04 | DEBUG, STEP/OVER/OUT/CONT, punti d'interruzione, VARS (Java: campi, array, `ArrayList`, `HashMap`, `this`, oggetto esterno delle classi interne) | ✔ | ✔ | ✔ | **nuovo** | LK, PF |
| DB-05 | **CALLS**: pila delle chiamate con funzione, file e riga; **scelta di una cornice** che cambia la riga mostrata e VARS (**nuovo**) | **nuovo** | **nuovo** | **nuovo** | **nuovo** | LK DB-05, PF DB-05 |
| DB-06, DB-07 | Console in debug con input; errore che ferma con le variabili | ✔ | ✔ | ✔ | **nuovo** | LK, PF |

### 3.6 Archivio sulla microSD

| Id | Voce | Quattro linguaggi | Test |
|---|---|---|---|
| SD-01 | Struttura con `CODE/JAVA` e `LIB/JAVA` (**nuovo**) | comune | CS |
| SD-02 | Senza SD: file senza nome (**nuovo**, con PM-15) | comune | PF |
| SD-03 | SD piena («SD piena: liberare spazio») e **SD in sola lettura** («SD in sola lettura (protezione)», messaggio distinto: **nuovo**); il file precedente resta intatto | comune | CS SD-03, PF |
| SD-04…SD-06 | Scritture atomiche, SD tolta, file sorgenti veri | ✔ comune (provato con `.java`) | CS |
| SD-07 | Nomi di 1–40 caratteri; Java: il nome della classe pubblica deve essere il nome del file (errore come `javac`) e la cartella del pacchetto deve corrispondere a `package` | ✔ / **nuovo** Java | CS, LK |

### 3.7 Migrazione dalla v1.17.0 (MG-01…MG-04)

Comune, ✔ dalla v1.20.0. Java non esisteva nella v1.17.0: — per Java.
**Nuovo**: la sezione `0x010A` passa alla **versione 3** (opzioni della §6) e la
versione 2 si legge (`fuzz_modes`, `fuzz_workspace`, CS).

### 3.8 Libreria `fx` (FX-01…FX-08)

| Id | C | C++ | C# | Java | Test |
|---|---|---|---|---|---|
| FX-01…FX-08 (calcolo, variabili, liste, matrici, grafici, testo e tasti, statistiche, finanza) | ✔ | ✔ | ✔ | **nuovo**: classe `Fx` con i nomi di Java (`Fx.calc`, `Fx.getList(1)` → `double[]`, `Fx.getMatrix('A')` → `double[][]`, `Fx.stat1Var(1)` → `Fx.Stat1` con i campi `n`, `mean`…) | LK FX-01-java…FX-08-java |

Dopo la v1.21.0 ogni riga ha ✔ in tutte le colonne applicabili: è la
condizione per **Program Available**.

## 4. Specifica del sottoinsieme di Java 17 (b), costrutto per costrutto

Un costrutto **supportato** ha la semantica della JLS 17 salvo le note; uno
**non supportato** dà alla compilazione «Syntax ERROR: *costrutto* non
supportato» con file, riga e colonna, mai un comportamento sbagliato in
silenzio. Suite: **LJ** = la sezione Java di `program_lang_test` (un caso per
riga con l'uscita del JDK) e il corpus Java di `program_corpus_test`.

### 4.1 Lessico, file e programma

| Id | Costrutto | Stato |
|---|---|---|
| LJ-01 | Commenti `//`, `/* */`, `/** */`; identificatori con `$` e `_`; parole chiave di Java 17 (`var`, `record`, `yield`, `sealed`, `permits` contestuali); annotazioni `@Override` (controllata: errore se il metodo non sovrascrive), `@FunctionalInterface`, `@SuppressWarnings(…)`, `@Deprecated`, `@SafeVarargs` | supportato |
| LJ-02 | Letterali: interi decimali, `0x`, `0b`, ottali `017`, separatori `_`, suffisso `L`; reali con `.`, esponente, `f`/`F`, `d`/`D`, esadecimali `0x1p3`; `char` con gli escape `\b \t \n \f \r \s \" \' \\`, ottali `\0`…`\377` e `\uXXXX`; stringhe; **blocchi di testo** `"""` con la rimozione dello spazio iniziale comune, `\` a fine riga e `\s` (JLS §3.10.6); costanti fuori intervallo → errore come `javac` («numero troppo grande») | supportato |
| LJ-03 | File e classi: più classi in un file, **una sola `public`** con il nome del file (errore come `javac`: «la classe pubblica X deve stare in X.java»); `package a.b;` con la cartella `a/b` del progetto; `import a.b.C;`, `import a.b.*;`, `import static a.b.C.m;` e `.*`; `java.lang` implicito; le classi di `java.util`, `java.io`, `java.util.function`, `java.nio.file` **richiedono l'import** come con `javac` (errore: «ArrayList: manca import java.util.ArrayList o java.util.*»); nomi qualificati (`java.util.List<Integer>`) | supportato |
| LJ-04 | `public static void main(String[] args)` (anche `String... args`, `final`, `String args[]`); `args.length` = 0; codice d'uscita = `System.exit(n)` o 0, 1 per un'eccezione non catturata | supportato |

### 4.2 Tipi, aritmetica, conversioni

| Id | Costrutto | Stato |
|---|---|---|
| LJ-05 | `byte` (8 bit con segno), `short`, `int` (32), `long` (64), `char` (16 bit **senza segno**), `float` (arrotondato a 32 bit a ogni operazione), `double`, `boolean`; valori iniziali dei campi e degli elementi (0, `false`, `'\u0000'`, `null`); variabili locali usate prima dell'assegnazione → errore come `javac` (assegnazione definita, regola semplice: ogni percorso) | supportato |
| LJ-06 | Aritmetica di Java: overflow **avvolto** (definito dalla JLS), divisione intera verso zero, `%` con il segno del dividendo, divisione e resto interi per zero → `ArithmeticException: / by zero`, `Integer.MIN_VALUE / -1` = `MIN_VALUE` (nessuna eccezione), scorrimenti con il conteggio mascherato a 31/63, `>>>`, reali IEEE 754 (`NaN`, `Infinity`, `-0.0`), `%` sui reali come `fmod`; promozione numerica binaria (`byte + byte` è `int`) e unaria | supportato |
| LJ-07 | Conversioni: allargamenti impliciti (`int → long → float → double`, `char → int`), restringimenti solo con il cast; costanti intere assegnate a `byte`/`short`/`char` se nell'intervallo; assegnazioni composte con il cast implicito (`b += 1` su `byte`, `c += 2` su `char`); cast `double → int/long` **saturante** con `NaN → 0`, `long → int` troncato, `(char)` di un negativo, `(byte) 200` = −56 | supportato |
| LJ-08 | Operatori con precedenza e associatività di Java: assegnazioni composte, ternario (tipo del ternario numerico: `true ? 1 : 2.0` è `1.0`; `char` e costante `int` restano `char`), `&&`/`||` con corto circuito, `& | ^` anche su `boolean` senza corto circuito, `!`, `~`, confronti, `++`/`--` (anche su `char` e `double`), `instanceof` | supportato |
| LJ-09 | **Concatenazione** con `+` da sinistra a destra (`1 + 2 + "a"` = `"3a"`, `"a" + 1 + 2` = `"a12"`): `null` → `"null"`, `char`, `double`/`float` con `Double.toString`/`Float.toString`, oggetti con `toString()`, `+=` su `String`; **espressioni costanti** (JLS §15.29) calcolate alla compilazione e condivise come i letterali (`"a" + "b" == "ab"` vero, anche con variabili `final` costanti) | supportato |
| LJ-10 | `==` e `!=` sui riferimenti confrontano **l'identità**: stringhe (letterali e costanti condivisi, `new String`, risultati calcolati e `Scanner.next()` distinti, `intern()`), wrapper con la **cache −128…127** di `Integer`/`Long`/`Short`/`Byte`/`Character` (≤ 127) e `Boolean`, array, oggetti; `equals` confronta il contenuto | supportato |
| LJ-11 | **Autoboxing** e unboxing (`Integer`, `Long`, `Double`, `Float`, `Short`, `Byte`, `Character`, `Boolean`) negli assegnamenti, nelle chiamate, nell'aritmetica, nelle collezioni; unboxing di `null` → `NullPointerException`; risoluzione degli overload in tre fasi della JLS §15.12.2 (senza boxing, con boxing, con varargs; il più specifico) | supportato |

### 4.3 Istruzioni

| Id | Costrutto | Stato |
|---|---|---|
| LJ-12 | Blocchi, `if`/`else`, `while`, `do`/`while`, `for` (più variabili e aggiornamenti), **for-each** su array e `Iterable` (collezioni e classi dell'utente con `iterator()`), `break` e `continue` **con etichetta**, `return`, istruzione vuota, variabili `final`; `var` per le variabili locali (anche nel for-each) | supportato |
| LJ-13 | `switch` classico su `int`, `char`, `byte`, `short`, wrapper, `String` (con `equals`), `enum` (nomi senza qualificazione) con fall-through e `default`; etichette multiple `case 1, 2:`; costanti di compilazione nei `case` (anche `static final`); `case` doppio → errore | supportato |
| LJ-14 | `switch` con le frecce `case X ->` (Java 14) come istruzione e come **espressione** (valore, blocco con `yield`, `default`, esaustività degli `enum` controllata; `switch` su `String` senza `default` come espressione → errore come `javac`) | supportato |
| LJ-15 | `assert cond : msg;` analizzato e **non eseguito**, come il JDK senza `-ea` | supportato |

### 4.4 Classi e oggetti

| Id | Costrutto | Stato |
|---|---|---|
| LJ-16 | Classi: campi d'istanza e `static` con inizializzatori, metodi d'istanza e `static`, **overload**, costruttori (overload, `this(…)`, `super(…)`, costruttore predefinito), blocchi d'inizializzazione `{ }` e `static { }` nell'ordine del sorgente, `final` (campi, locali, parametri; riassegnazione → errore), `static final` costanti, `this`; accesso `private`, `protected`, del pacchetto e `public` **controllato** alla compilazione | supportato |
| LJ-17 | **Inizializzazione delle classi pigra** come la JLS §12.4: gli inizializzatori `static` di una classe girano al primo uso attivo (creazione, metodo statico, campo statico non costante), la classe di `main` prima di `main`; un ciclo tra classi si comporta come nel JDK (valori ancora a zero) | supportato |
| LJ-18 | **Ereditarietà**: `extends` di una classe, metodi **virtuali per definizione**, `super.metodo()`, `final` su metodi e classi, classi e metodi `abstract` (istanziarli → errore), polimorfismo, campi nascosti, costruttore della base implicito o esplicito, cast dei riferimenti con `ClassCastException` (messaggio del JDK: «class A cannot be cast to class B (A and B are in unnamed module of loader 'app')»), `instanceof` anche con il modello `o instanceof Cane c` (Java 16) | supportato |
| LJ-19 | `Object` come radice: `toString()` (predefinito `Nome@esadecimale`, DJ3), `equals(Object)` (identità), `hashCode()` (identità, DJ3), `getClass()` con `getName()` (`Esterna$Interna` per le annidate) e `getSimpleName()`; ridefiniti dall'utente e usati da `println`, dalla concatenazione e dalle collezioni | supportato |
| LJ-20 | **Interfacce**: metodi astratti, costanti, metodi `default` e `static`, più interfacce per classe, interfacce che ne estendono altre, variabili di tipo interfaccia; `Comparable<T>` (usata da `sort`, `TreeMap`, `TreeSet`, `PriorityQueue`, `Collections.max`), `Comparator<T>`, `Iterable<T>`/`Iterator<T>`, `Runnable`, `AutoCloseable`/`Closeable`, `Cloneable` | supportato |
| LJ-21 | Classi **annidate**: `static`, **interne** con il riferimento all'oggetto esterno (`Esterna.this.x`, `esterno.new Interna()`), **anonime** (`new Comparator<P>() { … }`, `new Runnable() { … }`) e locali, con la cattura delle variabili locali **effettivamente final** (modificarle → errore come `javac`) | supportato |
| LJ-22 | `enum`: costanti, `values()`, `valueOf(String)` (`IllegalArgumentException: No enum constant Colore.VIOLA`), `ordinal()`, `name()`, `toString()`, `compareTo`, `equals`, `switch`; enum con campi, costruttore privato, metodi, `implements`; costanti con un corpo proprio → non supportato | supportato |
| LJ-23 | `record` (Java 16): componenti, costruttore canonico generato, costruttore compatto e canonico esplicito, accessori `x()`, `toString()` (`Punto[x=1, y=2]`), `equals`, `hashCode` (31·h + h(componente)), metodi e campi `static`, `implements`; `record` annidato (implicitamente `static`) | supportato |
| LJ-24 | `sealed`, `non-sealed`, `permits` (Java 17): accettati e controllati in modo semplice (una classe non permessa che estende → errore) | supportato |

### 4.5 Generici e funzioni

| Id | Costrutto | Stato |
|---|---|---|
| LJ-25 | **Generici**: classi e interfacce dell'utente (`Coppia<K, V>`), metodi generici (`static <T extends Comparable<T>> T max(List<T> l)`), limiti `extends` (anche con `&`), wildcard `?`, `? extends T`, `? super T`, diamond `<>`, tipi grezzi; comportamento della **cancellazione**: un solo insieme di campi `static` per classe generica, `getClass()` uguale per ogni argomento, `instanceof` solo con il tipo grezzo o `<?>`, `(T[]) new Object[n]`, `new T()` → errore come `javac` | supportato |
| LJ-26 | **Lambda** (`x -> …`, `(a, b) -> { … }`, parametri con tipo o `var`) e **riferimenti a metodi** (`Classe::statico`, `oggetto::metodo`, `Classe::metodoIstanza`, `Classe::new`, `System.out::println`, `this::m`, `super::m`) verso le interfacce funzionali di `java.util.function` (§5.5) e **dell'utente** (`interface Op { double applica(double a, double b); }`); catture effettivamente final; metodi `default` delle interfacce funzionali | supportato |

### 4.6 Eccezioni

| Id | Costrutto | Stato |
|---|---|---|
| LJ-27 | `try`/`catch`/`finally`, **multi-catch** `catch (A \| B e)`, **try-with-resources** (`Scanner`, `BufferedReader`, `PrintWriter`, `FileWriter`, classi dell'utente con `close()`, chiusura in ordine inverso, eccezioni soppresse), `throw`, `throws` (accettato; il controllo delle eccezioni *checked* non si fa, DJ2), `catch` irraggiungibile dopo il tipo base → errore come `javac` | supportato |
| LJ-28 | Gerarchia: `Throwable` › `Exception` › `RuntimeException` (`ArithmeticException`, `ArrayIndexOutOfBoundsException` e `StringIndexOutOfBoundsException` sotto `IndexOutOfBoundsException`, `NullPointerException`, `ClassCastException`, `IllegalArgumentException` › `NumberFormatException`, `IllegalStateException`, `UnsupportedOperationException`, `ConcurrentModificationException`, `NoSuchElementException` › `InputMismatchException`, `NegativeArraySizeException`, `ArrayStoreException`, `UncheckedIOException`), `IOException` › `FileNotFoundException`, `InterruptedException`, `CloneNotSupportedException`; `Error` › `StackOverflowError`, `OutOfMemoryError`, `AssertionError`; eccezioni dell'utente (`extends Exception`/`RuntimeException` con `super(msg)` e `super(msg, causa)`); `getMessage()`, `getLocalizedMessage()`, `getCause()`, `toString()` con il nome qualificato (`java.lang.ArithmeticException: / by zero`, `Main$Errore: …` per le annidate), `printStackTrace()` (nella console: `toString()` e `\tat Classe.metodo(File.java:N)`), `getStackTrace().length`; eccezione non catturata come il JDK (RN-05) | supportato |

### 4.7 Non supportati (errore chiaro)

| Id | Costrutto | Stato |
|---|---|---|
| LJ-29 | thread (`Thread`, `Runnable` eseguito da un thread, `synchronized` come blocco: il modificatore dei metodi è accettato), **stream** (`stream()`, `Stream`, `IntStream`, `Collectors`), reflection, annotazioni dell'utente, `switch` con i modelli e i modelli dei `record` (Java 21), costanti degli `enum` con il corpo, `BigInteger`/`BigDecimal`, `java.time`, `java.util.regex.Pattern` (le espressioni regolari dei metodi di `String` sì, §5.2), moduli, `native`, metodi generici con argomenti di tipo espliciti sul ricevente `obj.<T>m()`, escape `\uXXXX` fuori dai letterali e dai commenti, covarianza degli array nell'assegnamento (`Object[] o = new String[2]`: errore; i varargs `Object...` accettano un array di riferimenti) | errore chiaro |
| LJ-30 | Limiti come gli altri linguaggi ([ANALISI_FONTI_v1.20.0 §5.7](ANALISI_FONTI_v1.20.0.md#57-limiti-con-la-psram--senza)): heap 2 MB → `OutOfMemoryError: Java heap space`, 2 000 chiamate → `StackOverflowError` | supportato |

## 5. La libreria di Java (natives)

Ogni metodo elencato ha la semantica del javadoc di Java 17; le uscite si
confrontano con il JDK 21 (§11). Fuori dall'elenco: «metodo non disponibile
sulla PicoCalc: …» alla compilazione.

### 5.1 `java.lang`

| Classe | Membri |
|---|---|
| `System` | `out`/`err` (`print`, `println` di ogni tipo, `char[]` come testo, `printf`, `format`, `flush`), `in` (per `Scanner` e `InputStreamReader`), `exit`, `currentTimeMillis`, `nanoTime` (dall'accensione), `lineSeparator`, `arraycopy` (`ArrayIndexOutOfBoundsException` come il JDK) |
| `String` | `length`, `charAt`, `isEmpty`, `isBlank`, `substring` (1 e 2 argomenti), `indexOf`/`lastIndexOf` (char/String, con l'inizio), `contains`, `startsWith` (anche con l'inizio), `endsWith`, `equals`, `equalsIgnoreCase`, `compareTo`, `compareToIgnoreCase`, `toUpperCase`, `toLowerCase`, `trim`, `strip`, `stripLeading`, `stripTrailing`, `replace` (char e testo), `replaceAll`, `replaceFirst`, `matches`, `split` (con e senza limite, con le regole del JDK sulle stringhe vuote finali), `toCharArray`, `chars` → non supportato, `concat`, `repeat`, `join`, `valueOf` (ogni tipo, `char[]`), `copyValueOf`, `format`, `formatted`, `hashCode` (formula di Java su UTF-16), `intern`, `charAt` fuori → `StringIndexOutOfBoundsException`; come il JDK `trim()`, `strip()`, `substring(0)`, `replace` senza occorrenze, `toUpperCase()` senza cambiamenti e `concat("")` restituiscono **la stessa stringa** |
| `StringBuilder` (e `StringBuffer`) | costruttori, `append` (ogni tipo), `insert`, `delete`, `deleteCharAt`, `reverse`, `setCharAt`, `charAt`, `length`, `indexOf`, `lastIndexOf`, `replace`, `setLength`, `substring`, `toString`, `isEmpty`, `capacity` |
| `Math` | `abs`, `max`, `min`, `pow`, `sqrt`, `cbrt`, `exp`, `log`, `log10`, `log1p`, `expm1`, `sin`, `cos`, `tan`, `asin`, `acos`, `atan`, `atan2`, `sinh`, `cosh`, `tanh`, `hypot`, `toRadians`, `toDegrees`, `floor`, `ceil`, `rint`, `round` (`floor(x + 0.5)` come il JDK, `long`/`int`), `signum`, `floorDiv`, `floorMod`, `abs` di `MIN_VALUE`, `addExact`/`subtractExact`/`multiplyExact`/`negateExact`/`toIntExact` (`ArithmeticException: integer overflow`), `random`, `PI`, `E` |
| Wrapper | `Integer`/`Long`/`Short`/`Byte`: `parseInt`/`parseLong` (anche con la base; `NumberFormatException: For input string: "x"`), `valueOf`, `toString` (anche con la base), `toBinaryString`, `toHexString`, `toOctalString`, `compare`, `sum`, `max`, `min`, `signum`, `bitCount`, `reverse`, `highestOneBit`, `numberOfTrailingZeros`, `MAX_VALUE`, `MIN_VALUE`, `SIZE`, `intValue`, `longValue`, `doubleValue`, `compareTo`, `equals`, `hashCode`; `Double`/`Float`: `parseDouble`, `valueOf`, `toString`, `compare`, `isNaN`, `isInfinite`, `isFinite`, `MAX_VALUE`, `MIN_VALUE`, `POSITIVE_INFINITY`, `NEGATIVE_INFINITY`, `NaN`, `sum`, `max`, `min`, `doubleToLongBits`; `Character`: `isDigit`, `isLetter`, `isLetterOrDigit`, `isAlphabetic`, `isWhitespace`, `isSpaceChar`, `isUpperCase`, `isLowerCase`, `toUpperCase`, `toLowerCase`, `getNumericValue`, `digit`, `forDigit`, `toString`, `valueOf`, `compare`, `MIN_VALUE`, `MAX_VALUE` (classificazione per U+0000–U+00FF esatta, DJ7); `Boolean`: `parseBoolean`, `valueOf`, `toString`, `TRUE`, `FALSE`, `logicalAnd`/`Or`/`Xor` |
| `Object`, `Objects` | §4.4; `Objects.equals`, `hash`, `hashCode`, `toString`, `isNull`, `nonNull`, `requireNonNull` (con il messaggio) |
| `Iterable`, `Comparable`, `Runnable`, `AutoCloseable`, `CharSequence`, `Number` | interfacce per i tipi dei parametri |
| Eccezioni | §4.6 |

### 5.2 Espressioni regolari dei metodi di `String`

`split`, `replaceAll`, `replaceFirst`, `matches`: motore proprio a ritorno
indietro con un limite di passi (oltre: «espressione regolare troppo
complessa»). Sintassi: letterali ed escape, `.`, classi `[abc]`, `[^a-z]`,
`[a-zA-Z0-9_]`, `\d \D \s \S \w \W`, ancore `^ $`, `\b`, gruppi `( )` e `(?: )`,
alternative `|`, quantificatori `* + ? {n} {n,} {n,m}` avidi e riluttanti
(`*?`), riferimenti `$1` nel testo di sostituzione; sintassi fuori elenco →
`PatternSyntaxException` con la posizione. `split` con una stringa di un solo
carattere non speciale non usa il motore (come il JDK).

### 5.3 Formati (`Double.toString`, `String.format`, `printf`)

- `Double.toString`/`Float.toString` come il JDK 19+ (cifre più corte che
  rileggono lo stesso valore): notazione decimale per 10⁻³ ≤ |x| < 10⁷ con
  almeno una cifra dopo il punto, altrimenti `d.dddE±n` senza `+`; `NaN`,
  `Infinity`, `-Infinity`, `-0.0`.
- `java.util.Formatter`: conversioni `%d %s %S %f %e %E %g %G %a`→ non
  supportato, `%x %X %o %c %C %b %B %h %H %n %%`; flag `- # + spazio 0 , (`;
  larghezza, precisione, indice `%2$s` e `%<s`; `%f`/`%e`/`%g` arrotondano
  **HALF_UP** le cifre di `Double.toString` (§1.1); `%s` di un oggetto chiama
  `toString()`; `Locale.ROOT` (DJ1). Errori come il JDK:
  `MissingFormatArgumentException: Format specifier '%d'`,
  `IllegalFormatConversionException: d != java.lang.String`,
  `UnknownFormatConversionException: Conversion = 'q'`.
- `Integer.toString`, `Long.toString`, la concatenazione e `println` usano gli
  stessi formati.

### 5.4 `java.util`

| Classe | Membri |
|---|---|
| `Scanner` (`System.in`, `String`, `File`) | `nextInt`, `nextLong`, `nextDouble`, `nextFloat`, `nextBoolean`, `next`, `nextLine` (dopo `nextInt` restituisce il resto della riga come il JDK), `hasNext`, `hasNextInt`, `hasNextDouble`, `hasNextLine`, `useDelimiter` (testo semplice), `close`; `InputMismatchException`, `NoSuchElementException` (fine dell'input: Ctrl+D) |
| `Random` | **sequenze del JDK** (generatore congruenziale a 48 bit documentato): costruttore con e senza seme (senza: dal tempo), `setSeed`, `nextInt()`, `nextInt(n)` (`IllegalArgumentException: bound must be positive`), `nextInt(a, b)`, `nextLong`, `nextDouble`, `nextFloat`, `nextBoolean`, `nextGaussian`; `Math.random()` con un `Random` interno |
| `ArrayList`, `LinkedList` | `add` (anche con l'indice), `addAll`, `get`, `set`, `remove(int)` e `remove(Object)` (come il JDK: `remove(Integer.valueOf(3))`), `removeIf`, `size`, `isEmpty`, `contains`, `indexOf`, `lastIndexOf`, `clear`, `sort(cmp)`, `forEach`, `iterator`, `listIterator` → non supportato, `subList` (copia, DJ8), `toArray`, `equals`, `hashCode`, `toString` (`[a, b]`), `replaceAll`; `LinkedList` anche come `Deque`; `IndexOutOfBoundsException: Index 3 out of bounds for length 3`; **`ConcurrentModificationException`** come gli iteratori del JDK |
| `HashMap`, `LinkedHashMap`, `TreeMap` | `put`, `get`, `getOrDefault`, `containsKey`, `containsValue`, `remove`, `size`, `isEmpty`, `clear`, `putAll`, `putIfAbsent`, `merge`, `compute`, `computeIfAbsent`, `computeIfPresent`, `keySet`, `values`, `entrySet` (viste per l'iterazione, `remove` dall'iteratore), `forEach`, `replaceAll`, `equals`, `toString` (`{k=v, …}`); **`HashMap` con l'ordine d'iterazione del JDK** (§9.4); `LinkedHashMap` nell'ordine d'inserimento; `TreeMap` ordinata (`Comparable` o `Comparator`) con `firstKey`, `lastKey`, `floorKey`, `ceilingKey`, `higherKey`, `lowerKey`, `firstEntry`, `lastEntry`, `pollFirstEntry`, `headMap`/`tailMap` (copie, DJ8), `descendingMap` (copia) |
| `HashSet`, `LinkedHashSet`, `TreeSet` | `add`, `remove`, `contains`, `size`, `isEmpty`, `clear`, `addAll`, `removeAll`, `retainAll`, `containsAll`, `iterator`, `forEach`, `toString`; `HashSet` nell'ordine di `HashMap`; `TreeSet` con `first`, `last`, `floor`, `ceiling`, `higher`, `lower`, `pollFirst`, `pollLast`, `descendingSet` (copia), `headSet`/`tailSet` (copie) |
| `ArrayDeque`, `Stack`, `PriorityQueue`, `Queue`, `Deque` | `push`, `pop`, `peek`, `poll`, `offer`, `add`, `addFirst`, `addLast`, `offerFirst`, `offerLast`, `pollFirst`, `pollLast`, `peekFirst`, `peekLast`, `removeFirst`, `removeLast`, `getFirst`, `getLast`, `element`, `remove`, `size`, `isEmpty`, `contains`, `iterator`, `toString`; `Stack`: `push`, `pop`, `peek`, `empty`, `isEmpty`, `search`, `get`, `size` (`EmptyStackException`); `PriorityQueue` con `Comparable` o `Comparator` e **l'ordine interno dello heap del JDK** (stampa e iterazione uguali) |
| `Iterator`, `Map.Entry` | `hasNext`, `next`, `remove`; `getKey`, `getValue`, `setValue`, `Map.entry(k, v)`, `Map.Entry.comparingByKey()`/`comparingByValue()` |
| `List`, `Set`, `Map`, `Collection` | come tipi; `List.of`, `Set.of`, `Map.of`, `Map.entry`, `List.copyOf` immutabili (`UnsupportedOperationException`; `List.of` con `null` → NPE; `Set.of`/`Map.of` duplicati → `IllegalArgumentException`; ordine DJ4) |
| `Collections` | `sort` (stabile, anche con `Comparator`), `reverse`, `shuffle` (con e senza `Random`, algoritmo documentato), `max`, `min`, `frequency`, `swap`, `fill`, `nCopies`, `addAll`, `emptyList`, `emptyMap`, `singletonList`, `unmodifiableList`/`Set`/`Map`, `reverseOrder` |
| `Arrays` | `toString`, `deepToString`, `sort` (anche un intervallo e con `Comparator` per gli oggetti), `fill`, `copyOf`, `copyOfRange`, `equals`, `deepEquals`, `asList` (lista a dimensione fissa sopra l'array: `set` scrive nell'array, `add` → `UnsupportedOperationException`), `binarySearch`, `hashCode`, `stream` → non supportato |
| `Optional` | `of`, `ofNullable`, `empty`, `isPresent`, `isEmpty`, `get` (`NoSuchElementException: No value present`), `orElse`, `orElseGet`, `orElseThrow`, `ifPresent`, `map`, `toString` (`Optional[3]`, `Optional.empty`) |
| `Objects`, `StringJoiner` | §5.1; `StringJoiner(sep, prefisso, suffisso)` con `add`, `toString`, `length`, `setEmptyValue` |

### 5.5 `java.util.function`

`Function` (`apply`, `andThen`, `compose`, `identity`), `BiFunction`,
`Supplier` (`get`), `Consumer` (`accept`, `andThen`), `BiConsumer`,
`Predicate` (`test`, `negate`, `and`, `or`, `not`), `BiPredicate`,
`UnaryOperator`, `BinaryOperator`, `IntBinaryOperator` (`applyAsInt`),
`IntUnaryOperator`, `IntPredicate`, `IntFunction`, `ToIntFunction`,
`ToDoubleFunction`, `DoubleUnaryOperator`, `DoubleBinaryOperator`,
`IntConsumer`, `BooleanSupplier`; `Comparator` con `compare`, `reversed`,
`thenComparing` (anche con la chiave), `comparing`, `comparingInt`,
`comparingDouble`, `naturalOrder`, `reverseOrder`, `nullsFirst`,
`nullsLast`. I combinatori sono oggetti nativi che richiamano le funzioni del
programma (§9.6).

### 5.6 File (`java.io`, `java.nio.file`), confinati nella cartella del programma

`File` (`exists`, `isFile`, `isDirectory`, `delete`, `getName`, `getPath`,
`length`, `createNewFile`, `mkdir`, `list`), `FileReader`, `FileWriter` (anche
in aggiunta), `BufferedReader` (`readLine` → `null` alla fine, `read`,
`ready`, `close`), `InputStreamReader(System.in)`, `BufferedWriter` (`write`,
`newLine`, `flush`, `close`), `PrintWriter` (`print`, `println`, `printf`,
`format`, `flush`, `close`; da un nome o da un `Writer`), `Scanner(File)`;
`Files.readAllLines`, `readString`, `writeString`, `write` (righe), `exists`,
`delete`, `lines` → non supportato, `Path.of`, `Paths.get`. Scrittura atomica
alla chiusura come gli altri linguaggi (ANALISI_FONTI_v1.20.0 §5.9). Fuori
dalla cartella: `FileNotFoundException: ../x.txt (Permission denied)`; file
mancante: `FileNotFoundException: x.txt (No such file or directory)`,
`NoSuchFileException: x.txt` per `Files`.

### 5.7 `Fx`

La classe `Fx` (FX-01…FX-08) è visibile **senza import** come la classe `Fx`
di C# (è la libreria del dispositivo, non esiste sul PC): `Fx.calc("2+3")`,
`Fx.getVar('A')`, `Fx.setList(1, new double[]{…})`, `Fx.getMatrix('A')` →
`double[][]`, `Fx.plot`, `Fx.drawGraph`, `Fx.stat1Var(1)` → `Fx.Stat1`
(`n`, `mean`, `sum`, `sumSq`, `sigma`, `s`, `min`, `q1`, `med`, `q3`, `max`),
`Fx.regression(…)`, `Fx.normCD(…)`, `Fx.tvmFV(…)`.

## 6. Voci del capitolo 8 da completare (progetto)

### 6.1 NEW con i modelli e la password (PM-05, PW-01)

NEW › File o Progetto › **modello** › nome › password (vuota = nessuna).
Sette modelli per linguaggio, tutti provati (compilano, girano, uscita
attesa): **Ciao**, **Input e calcolo** (legge due numeri, somma e media),
**Funzioni** (fattoriale ricorsivo e iterativo), **Classi** (in C: `struct`;
una classe `Rettangolo`), **Collezioni** (C: array e `qsort`; C++: `vector`
e `map`; C#: `List` e `Dictionary`; Java: `ArrayList` e `HashMap`), **File**
(scrive e rilegge `dati.txt` nella cartella), **Grafico fx** (disegna
y = sin x con `fx`). In Java il nome del file è il nome della classe (il
modello usa il nome scelto, che deve essere un identificatore valido).

### 6.2 RECENT (PM-13)

Pagina 3 dell'elenco › F6 **RECENT**: gli ultimi 8 file aperti (sezione
`0x010A`), il primo è l'ultimo usato; EXE riapre il file nell'editor alla riga
e alla colonna salvate; un file sparito si toglie dall'elenco con «File non
trovato».

### 6.3 Senza microSD (PM-15, SD-02)

Senza SD l'elenco mostra «Inserire la scheda SD» e i tasti NEW e RECENT
restano attivi: NEW apre un **file senza nome** nel linguaggio di SET UP
(modello Ciao), che si modifica ed esegue (RUN, DEBUG). SAVE senza SD →
«Inserire la scheda SD»; con la SD inserita SAVE chiede il nome (come
SAV·AS) e salva in `CODE/<LING>`. EXIT dal file senza nome con modifiche:
«Il file senza nome si perde. Uscire?».

### 6.4 Editor (ED-01, ED-04, ED-06, ED-11)

- **ED-01**: SET UP › «Numeri di riga: Sì/No» (record v3); senza numeri il
  testo parte dal bordo e il segno dei punti d'interruzione resta in una
  colonna di 2 pixel.
- **ED-04**: F5 **JUMP** diventa un sottomenu: TOP, BTM, LINE (vai alla riga),
  **MATCH** (salta alla parentesi compagna di quella sotto o prima del
  cursore; senza compagna: «Parentesi senza compagna»), ERR. Le parentesi
  **senza compagna** sono disegnate in rosso: l'abbinamento si calcola sul
  testo caricato (file intero fino a 256 KB, il blocco corrente per i file a
  blocchi) saltando stringhe, caratteri e commenti, una volta per versione
  del testo.
- **ED-06**: REPL › testo › sostituto › menu «Uno per volta / Tutti»; uno per
  volta evidenzia l'occorrenza e chiede F1 **SÌ** (sostituisce e passa alla
  successiva), F2 **NO** (salta), F3 **TUTTI** (le rimanenti), EXIT (fine); il
  conteggio finale «N sostituzioni». SET UP › «Ricerca: Aa≠aa / Aa=aa»
  (record v3) vale per FIND e REPL.
- **ED-11**: pagina 3 dell'editor: F4 **MENU** (costrutti del linguaggio del
  file — `if`, `if/else`, `for`, `while`, `do/while`, `switch`, funzione,
  classe/struct, `try/catch`, `main`, stampa, lettura — e una pagina con le
  funzioni `fx` del linguaggio; il testo si inserisce al cursore con il
  rientro della riga e il cursore nel primo punto da completare), F5 **CHAR**
  (griglia di simboli `{ } [ ] ( ) < > & | ^ ~ ! ? : ; # \ " ' % = + - * / _
  @ $ ` π θ ≤ ≥ ≠` ecc., scelti con le frecce ed EXE).

### 6.5 CALLS (DB-05)

Nel DEBUG la barra ha due pagine: STEP, OVER, OUT, CONT, VARS (F6 ▷) e
**CALLS**, BRK, STOP. CALLS mostra la pila (la cornice in cima per prima:
funzione, file, riga); ↑/↓ ed EXE scelgono una cornice: il sorgente mostra la
sua riga (evidenziata in un altro colore) e VARS le sue variabili; STEP e gli
altri comandi riprendono sempre dalla cornice in cima. API del nucleo:
`Runner::callStack()` esistente e `Runner::variables(frame)` nuovo.

### 6.6 SD in sola lettura (SD-03)

L'archivio distingue la scrittura rifiutata dalla SD (interruttore di
protezione dell'adattatore o file system montato in sola lettura: errore
del livello dei file «non scrivibile») dalla SD piena: SAVE, NEW, DEL, RENAME,
COPY, MOVE, PASS e LIB danno «SD in sola lettura (protezione)»; il livello
dei file condiviso (congelato con il Pico 2 W) non cambia: il codice
dell'archivio (solo della Plus) prova una scrittura di controllo
(`PICOCALC/CODE/.probe`) per distinguere i due casi quando la scrittura
fallisce senza spazio esaurito.

### 6.7 Record

Sezione `0x010A` **versione 3**: i campi della versione 2 più
`lineNumbers` (u8), `caseSensitive` (u8) e la riga/colonna di ogni file
recente (già nella v2 solo per l'ultimo); la v2 e la v1 si leggono; la
v1.20.0 che legge una v3 la isola («Data ERROR» di Program) senza toccare il
resto del record (come la v1.19.0 con la v2).

## 7. Budget della flash

| Voce | Byte |
|---|---|
| Plus v1.20.0 | 3 639 624 (budget 3 774 873, restano 135 249) |
| **Scelta**: sulla Plus anche i 14 sorgenti a `-Os` sul Pico 2 W dalla v1.16.0 (interfaccia e I/O, non calcolo) | 3 485 192 (−154 432), restano **289 681** |
| Stima della v1.21.0: parser di Java ~25 KB, compilatore ~12 KB, libreria `java.*` ~70 KB, voci del capitolo 8 ~10 KB | ~117 KB → circa 3 602 000 B (86 %) |
| Riserva per la v1.22.0 (Python: moduli, menu delle funzioni, CATALOG) | ≥ 150 KB |

Il Pico 2 W non cambia (la sua lista `-Os` è la stessa dalla v1.16.0). Se la
stima venisse superata, altri sorgenti d'interfaccia della Plus (statistiche,
geometria, tabelle: non i motori di calcolo né `graph_plot`) passano a `-Os`,
con la misura nel rapporto.

## 8. Differenze inevitabili (previste)

| # | Differenza | Motivo |
|---|---|---|
| DJ1 | `Formatter`, `Scanner` e `toUpperCase` usano **`Locale.ROOT`** (punto decimale): sul PC con la lingua italiana `printf("%.2f", 3.5)` scrive `3,50`; il corpus gira con `-Duser.language=en -Duser.country=US` | la PicoCalc non ha impostazioni locali; come la cultura invariante di C# (S3 della v1.20.0) |
| DJ2 | Le eccezioni *checked* non sono controllate alla compilazione: un programma che `javac` rifiuta per un `throws` mancante qui gira | ogni programma accettato da `javac` si comporta allo stesso modo; il controllo richiederebbe l'analisi dei flussi delle eccezioni di tutta la libreria |
| DJ3 | `hashCode()` d'identità (e quindi `toString()` predefinito `Nome@1b6d3586`, l'ordine di `HashMap` con chiavi senza `hashCode()` proprio e con chiavi `enum`) è deterministico (una sequenza fissa), nel JDK cambia a ogni esecuzione | il JDK non fissa questi valori |
| DJ4 | `Set.of`/`Map.of`: ordine d'iterazione d'inserimento; nel JDK è mescolato con un sale scelto a ogni avvio della JVM | il JDK non fissa l'ordine |
| DJ5 | `HashMap`: i secchi con 8 o più collisioni in una tabella di almeno 64 non diventano alberi: l'ordine d'iterazione dentro un secchio così è d'inserimento | caso rarissimo (impronte uguali) |
| DJ6 | I messaggi delle `NullPointerException` usano i nomi delle variabili come con `javac -g` (`because "s" is null`) e non `"<local4>"` | i nomi aiutano; le uscite normali non cambiano |
| DJ7 | `Character.isLetter`, `toUpperCase`… esatti per U+0000–U+00FF; oltre: lettere latine estese, greche e cirilliche con le regole di base | le tabelle Unicode intere non stanno nel budget |
| DJ8 | `subList`, `headMap`, `tailMap`, `headSet`, `tailSet`, `descendingMap/Set` sono **copie** e non viste (scrivere nella copia non cambia l'originale) | le viste vive richiederebbero oggetti collegati; uso comune: lettura |
| DJ9 | Le funzioni trascendenti (`Math.sin`…) possono differire dal JDK nell'ultimo bit sul dispositivo (libreria del Pico SDK) | la JLS permette 1 ulp a `Math` |
| DJ10 | `System.currentTimeMillis()` conta dall'accensione | la PicoCalc non ha l'orologio |
| DJ11 | La pila di `printStackTrace()` e dell'eccezione non catturata mostra solo le cornici del programma (non quelle interne del JDK come `at java.base/…`) | le cornici del JDK non esistono qui |

## 9. Progetto

### 9.1 Pipeline

Il caricatore del progetto (`program_project.cpp`) raccoglie i `.java` della
cartella del progetto **ricorsivamente** (i pacchetti), poi le librerie
richieste dagli `import` (`LIB/JAVA/<nome>`, campo `namespace` del manifest =
pacchetto). Ogni file passa dal lexer comune (parole chiave di Java, blocchi
di testo, letterali di Java) e da `parseJava` (nuovo, sul modello di
`program_parse_cs.cpp`) che produce lo stesso albero; l'analisi comune
risolve pacchetti e import, assegna slot e vtable, genera le stesse
istruzioni. Le regole proprie di Java sono nel compilatore dietro
`lang_ == Dialect::Java` (molte già predisposte nella v1.20.0).

### 9.2 Valori

- Primitivi: i `VK` esistenti (`C16` per `char`, `I8` per `byte`).
- **Wrapper** (`Integer`…): valori dello stesso `VK` del primitivo (nessun
  oggetto nell'heap) con un'**identità** nel campo `idx` del valore: 0 per i
  valori della cache −128…127 (e `Boolean`), un contatore per gli altri
  creati dal boxing; `==` tra due wrapper confronta valore e identità, le
  copie conservano l'identità (`b = a; a == b` vero). `null` è `VK::Null`.
- **Stringhe**: gli oggetti UTF-16 immutabili di C# (`StrWObj`, con
  l'impronta di Java in cache); `==` di Java confronta i puntatori; i
  letterali e le costanti sono già condivisi per programma (`PushS`);
  `intern()` usa una tabella per contenuto.
- Array: `ArrayObj` (rank 1 annidato come C# frastagliato), riferimenti.

### 9.3 Generici

Come C#: istanze per argomenti di tipo (il codice esistente), con il
comportamento della cancellazione di Java: i campi `static` e l'inizializzatore
statico appartengono alla **definizione** (condivisi da tutte le istanze),
`instanceof`/cast con il tipo grezzo accettano ogni istanza, `getClass()`
restituisce la stessa classe, i cast verso `T[]` e tra istanze diverse sono
senza controllo (come gli *unchecked cast*).

### 9.4 `HashMap` e `HashSet` nell'ordine del JDK

`MapObj` modo 2: tabella di potenza di due (16 iniziale, o
`tableSizeFor(capacità)`), impronta `h ^ (h >>> 16)` sull'`hashCode()` di
Java (stringhe `s[0]·31^(n−1)+…`, `Integer` = valore, `Long` =
`(int)(v ^ v >>> 32)`, `Double` dai bit, `Character`, `Boolean` 1231/1237,
`hashCode()` dell'utente chiamato dal programma, `record`, liste e insiemi
come il javadoc), secchio = `h & (n − 1)`, catena con l'inserimento in coda,
raddoppio quando la dimensione supera 0,75·n con la divisione di ogni catena
in «bassa» e «alta» che conserva l'ordine; rimozione dalla catena.
L'iterazione va per secchi e dentro il secchio per catena: è l'ordine del
JDK salvo DJ5. Costruttori `HashMap(int)`, `HashMap(Map)` e
`HashSet(Collection)` con le capacità del JDK.

### 9.5 Inizializzazione delle classi

Ogni classe con inizializzatori `static` non costanti ha un indicatore; il
compilatore emette un controllo `ClassInit` prima dei soli usi attivi fuori
dalla classe stessa (creazione, metodo statico, campo statico non costante);
la classe di `main` si inizializza prima di `main`. I campi `static final`
con un'espressione costante sono costanti di compilazione e non inizializzano
la classe (JLS §12.4.1).

### 9.6 Interfacce funzionali

Una lambda o un riferimento a metodo verso un'interfaccia funzionale è una
chiusura (`VK::Fn`, come in C#). Una chiamata `op.applica(a, b)` su un valore
di tipo interfaccia funzionale usa `CallI`: se il ricevente è una chiusura si
chiama la chiusura, se è un oggetto (classe dell'utente o anonima) il metodo
per selettore, se è un **combinatore nativo** (`Comparator.comparing(…)`,
`reversed()`, `andThen`, `negate`…: `NativeObj` con l'operazione e le funzioni
componenti) il nativo che lo valuta. I nativi che ricevono una funzione
(`sort`, `forEach`, `removeIf`, `computeIfAbsent`, `merge`…) usano un solo
aiuto `callFunctional` che tratta i tre casi. I metodi `default` di
un'interfaccia funzionale chiamati su una chiusura vanno al metodo
dell'interfaccia con `this` = la chiusura.

### 9.7 Classi interne e anonime

Una classe interna non statica ha un campo nascosto con l'oggetto esterno,
passato dal costruttore (`new Interna()` in un metodo d'istanza passa
`this`; `esterno.new Interna()` passa `esterno`); i nomi non trovati nella
classe si cercano nell'esterna attraverso il campo. Una classe anonima o
locale copia le variabili catturate in campi nascosti alla creazione (le
variabili sono effettivamente final: la copia è indistinguibile).

### 9.8 Eccezioni e uscita

Le classi delle eccezioni sono classi native del dialetto Java con i nomi
qualificati (`java.lang.ArithmeticException`) per `toString()` e
`getName()`; i guasti della macchina diventano le eccezioni di Java
(divisione per zero → `ArithmeticException`, indice di array →
`ArrayIndexOutOfBoundsException`, `null` → `NullPointerException`, cast →
`ClassCastException`, memoria → `OutOfMemoryError`, ricorsione →
`StackOverflowError`). Un'eccezione non catturata scrive nella console
`Exception in thread "main" ` + `toString()` e le righe `\tat …` e termina
con il codice 1; la finestra d'errore e il salto all'editor restano come
negli altri linguaggi.

### 9.9 Nuovi file

`src/program_parse_java.cpp` (parser), `src/program_lib_java.cpp` (lang,
stringhe, wrapper, Math, formati), `src/program_lib_java_util.cpp`
(collezioni, Scanner, Random, funzioni, file), `src/program_regex.cpp`
(motore delle espressioni regolari), modifiche a lexer, compilatore e
macchina dietro `Dialect::Java`; tutto solo della Plus (`FXAI_MODE_PROGRAM`)
e nella lista `-Os` (salvo le parti calde nella macchina).

## 10. Domande aperte e risposte scelte

| # | Domanda | Risposta |
|---|---|---|
| QJ1 | Quale Java? | linguaggio: sottoinsieme di **Java 17** (LTS delle scuole); riferimento per uscite e messaggi: **OpenJDK 21** installato; i costrutti di Java 18–21 non elencati danno l'errore chiaro |
| QJ2 | `==` sulle stringhe | identità come il JDK (§9.2): il classico errore `s == "si"` dopo `Scanner.next()` dà `false` come sul PC |
| QJ3 | `==` sui wrapper | identità con la cache −128…127 nel campo `idx` del valore (nessun oggetto per ogni boxing) |
| QJ4 | Ordine di `HashMap` | quello del JDK (§9.4): stampare una `HashMap` è comunissimo negli esercizi |
| QJ5 | Inizializzazione delle classi | pigra come la JLS §12.4 (§9.5): un ordine diverso cambierebbe in silenzio i valori dei campi `static` che dipendono da altre classi |
| QJ6 | Eccezioni *checked* | non controllate (DJ2) |
| QJ7 | Import | obbligatori come con `javac` fuori da `java.lang`; `Fx` senza import |
| QJ8 | Pacchetti | sottocartelle del progetto; `package` diverso dalla cartella → errore come `javac`; il progetto si compila intero come `javac` su tutti i file |
| QJ9 | Più `main` | un file: la classe pubblica (nome del file), altrimenti la prima con `main`; un progetto: si sceglie (PM-03) |
| QJ10 | Eccezione non catturata | console come il JDK (RN-05), codice 1, finestra d'errore e salto all'editor |
| QJ11 | `System.exit(n)` | fine immediata, «Codice d'uscita n» nella barra; i file aperti si chiudono come all'uscita normale |
| QJ12 | `assert` | non eseguito (JDK senza `-ea`) |
| QJ13 | Librerie Java | `language: "java"`, `namespace` = pacchetto, file `.java` con `package`; `import pacchetto.Classe;` le trova in `LIB/JAVA` |
| QJ14 | Espressioni regolari | motore proprio con un limite di passi (§5.2) |
| QJ15 | Generici | istanze come C# con il comportamento della cancellazione (§9.3) |
| QJ16 | Combinatori di `Comparator`/`Function` | oggetti nativi (§9.6), non un preludio in Java (che costerebbe analisi e memoria a ogni RUN e comparirebbe nel debug) |
| QJ17 | `Random(seed).nextInt(a, b)` | algoritmo dei generatori di Java 17 (`RandomGenerator`): un `nextInt()` e il rifiuto dei valori in eccesso; confrontato con il JDK |
| QJ18 | Modelli di NEW | sette per linguaggio (§6.1) |
| QJ19 | Dove sta RECENT | pagina 3 dell'elenco, F6 |
| QJ20 | File senza nome | solo in RAM, si esegue; SAVE chiede la SD e poi il nome (§6.3) |
| QJ21 | Numeri di riga e maiuscole | opzioni di SET UP nella sezione `0x010A` v3 |
| QJ22 | Parentesi in rosso nei file a blocchi | calcolate nel blocco caricato (un blocco è fatto di righe intere; una parentesi che si chiude in un altro blocco è segnata «senza compagna»: il limite è scritto in PROGRAM.md) |
| QJ23 | CALLS | la cornice scelta cambia vista e variabili, l'esecuzione riprende dalla cima |
| QJ24 | SD protetta | scrittura di controllo dell'archivio (§6.6); il livello dei file condiviso non cambia |
| QJ25 | Program Available | quando la tabella del §3 ha ✔ in ogni colonna applicabile e il cancello è verde |
| QJ26 | Flash | `-Os` della lista del Pico 2 W anche sulla Plus (§7) |
| QJ27 | Corpus Java | 25 programmi tipici (esercizi di scuola e di gara: stringhe, collezioni, classi, ereditarietà, interfacce, generici, lambda, eccezioni, ricorsione, matrici, `Scanner` con input) con le uscite di `javac`/`java` 21 generate da `tools/program_corpus_ref.py` e confrontate byte per byte, con il codice d'uscita |
| QJ28 | Tabelle del JDK | `tools/java_ref_tables.py` genera con il JDK le tabelle di `Double.toString`, `Float.toString`, `String.format`, `Random`, `hashCode` e ordine di `HashMap`/`HashSet`/`PriorityQueue` (migliaia di casi pseudo-casuali) salvate nel repository; il test le confronta senza bisogno del JDK |
| QJ29 | Debug di Java | VARS mostra campi, elementi di `ArrayList`/array, coppie di `HashMap`/`TreeMap`, `this` e `this$0` (l'oggetto esterno) |
| QJ30 | Nomi delle variabili nei messaggi di NPE | come `javac -g` (DJ6) |

## 11. Piano dei test, del fuzzing e del simulatore

| Suite | Contenuto |
|---|---|
| `program_lang_test` | sezione Java: LJ-01…LJ-30 (uscite del JDK scritte nel test), FX-01…FX-08 in Java, RN-* e DB-* in Java, **DB-05** (cornice scelta) per i quattro linguaggi |
| `program_corpus_test` | corpus `tests/program_corpus/java` (25 programmi) con le uscite del JDK 21 |
| `program_java_ref_test` (nuova) | le tabelle del JDK (QJ28): formati, `Random`, impronte, ordine di `HashMap`/`HashSet`/`PriorityQueue`/`TreeMap` |
| `program_flow_test` | PM-01 (`*`), PM-05 (28 modelli + password), PM-13, PM-15/SD-02, ED-01, ED-04, ED-06, ED-11, DB-05, SD-03 e il percorso completo di un progetto Java con pacchetti |
| `code_store_test` | `CODE/JAVA`, pacchetti come cartelle, SD-03 (sola lettura distinta dalla SD piena), sezione v3 |
| `libraries_test`, `lib_manager_test` | le tre librerie Java del repository installate, verificate e usate; manifest `java` |
| `architecture_test`, `apps_init_test` | file nuovi solo della Plus, Pico 2 W congelato, Program Available |
| Esistenti | tutte verdi sui due profili, con ASan+UBSan e TSan |

Fuzzer (≥ 300 s ciascuno sul codice finale): **nuovo** `fuzz_java` (parser,
compilatore ed esecuzione limitata di Java, semi dal corpus); **toccati**
`fuzz_c`, `fuzz_cpp`, `fuzz_cs` (compilatore e macchina comuni cambiati),
`fuzz_program`, `fuzz_codestore` (pacchetti, sola lettura), `fuzz_libjson`
(manifest `java`), `fuzz_modes` e `fuzz_workspace` (sezione v3), `fuzz_ui`
(Program). Simulatore: screenshot nuovi per il gestore con `JAVA`, l'editor
Java, i modelli, RECENT, MATCH e parentesi rosse, REPL uno per volta,
MENU/CHAR, CALLS, file senza nome, SD in sola lettura; i vecchi identici
salvo quelli della barra del DEBUG (due pagine) e dell'elenco con `*`,
rigenerati con il motivo.

## 12. Prove su hardware previste (HW-314…)

Java sul dispositivo (input da tastiera con `Scanner`, tempi: ciclo di 10⁶,
`fib(25)`, `ArrayList<Integer>` di 10 000 elementi ordinata, `HashMap` di
2 000 parole, `StringBuilder` di 50 KB, AC in ognuno), progetto con pacchetti
copiato dal PC e ricompilato con `javac`, libreria Java via Wi-Fi con una
dipendenza, eccezioni e `printStackTrace`, DEBUG con CALLS, file con
`PrintWriter`/`BufferedReader`/`Files` e la SD tolta, `Fx` da Java con GRAPH,
NEW con i modelli dei quattro linguaggi e la password, RECENT dopo il
riavvio, file senza nome senza SD, editor (numeri nascosti, MATCH, parentesi
rosse, REPL uno per volta, MENU, CHAR), SD protetta dall'interruttore, Pico 2 W
congelato, aggiornamento dalla v1.20.0 e ritorno (sezione v3), reattività
dell'interfaccia con i sorgenti a `-Os`. Dettaglio in
[HARDWARE_TEST_v1.21.0.md](../HARDWARE_TEST_v1.21.0.md).
