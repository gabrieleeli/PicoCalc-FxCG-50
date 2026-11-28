# Sviluppo della v1.21.0 — Java in Program e capitolo 8 completo

Obiettivo della versione: **Java** (sottoinsieme di Java 17) in Program sulla
Pimoroni Pico Plus 2 W, interpretato dal sorgente come C, C++ e C# (file
`.java` in `PICOCALC/CODE/JAVA`, pacchetti = sottocartelle, librerie in
`PICOCALC/LIB/JAVA`), e la tabella del **capitolo 8** completa per i quattro
linguaggi, così che Program diventi **Available**. Analisi, tabelle e
decisioni scritte prima del codice:
[ANALISI_FONTI_v1.21.0.md](ANALISI_FONTI_v1.21.0.md). Il **Raspberry Pi Pico 2
W resta congelato** alla v1.16.0. **Nessuna prova su hardware**:
[HARDWARE_TEST_v1.21.0.md](../HARDWARE_TEST_v1.21.0.md) (HW-314…HW-333).

## 1. Git

| Voce | Valore |
|---|---|
| Partenza | `main` = `807e4dc` (v1.20.0); `git fetch origin main` all'inizio e prima della pubblicazione |
| Branch di lavoro | `claude/blissful-knuth-x1ei65` (commit intermedi: analisi, parser e libreria di Java, eccezioni, corpus, tabelle del JDK, progetti e librerie, capitolo 8, screenshot, budget, correzioni dalle prove differenziali) |
| Pubblicazione | un solo commit su `main` in fast-forward, «PicoCalc FxCG-50 v1.21.0: Java in Program …» |

## 2. Decisioni

Le domande della fase 0 hanno le risposte in
[ANALISI_FONTI §10](ANALISI_FONTI_v1.21.0.md#10-domande-aperte-e-risposte-scelte) (QJ1–QJ30). Durante lo sviluppo
si sono aggiunte:

| # | Decisione | Motivo |
|---|---|---|
| S1 | Riferimento di Java: **JDK 21** (`javac -g`, `java` con `-Duser.language=en -Duser.country=US`, uscita UTF-8). Tre livelli di prova: un caso per costrutto (sezione LJ di `program_lang_test`), il **corpus** (`tests/program_corpus/java`, 33 programmi con l'uscita della console e il codice d'uscita, da `tools/program_corpus_ref.py`) e le **tabelle del JDK** (`tests/program_java_ref`, `tools/java_ref_tables.py`, QJ28: migliaia di casi di `Double.toString`, `String.format`, `Random`, ordine delle collezioni, `Character`) | come il corpus della v1.20.0, il confronto con l'implementazione vera ha trovato la maggior parte dei difetti (§6) |
| S2 | `Math.pow`/`Math.log` con la libm, `StrictMath.pow`/`log`/`cbrt` con un **port di fdlibm** (`src/program_fdlibm.cpp`), `Math.cbrt` = fdlibm (il JDK 21 delega), `Random.nextGaussian` con il `log` di fdlibm come il JDK, `Math.pow(10, k)` esatto con `strtod` | misurato su 20 000 casi: gli intrinsics di HotSpot coincidono con glibc al 99,35 % (`pow`) e 99,98 % (`log`), con fdlibm al 90,6 % e 97,2 %; `StrictMath` è fdlibm per definizione |
| S3 | `Double.toString`/`Float.toString`: il decimale **più corto** che si rilegge uguale e, a parità, il più vicino (algoritmo di Giulietti del JDK 19+), con la regola delle due cifre (`4.9E-324`); calcolato con la precisione minima di `"%.*e"` che `strtod`/`strtof` rilegge uguale (ricerca binaria) e il controllo del vicino alle potenze di due, dove l'intervallo di arrotondamento è asimmetrico | `std::to_chars` dava gli stessi risultati ma le sue tabelle costavano **131 KB** di flash; 131 685 casi (tutte le potenze di due dei `double` e dei `float` con i vicini, subnormali, valori casuali) identici al JDK, tabella `RefPotenzeDue` |
| S4 | Eccezioni come il JDK: pila presa alla **creazione**, righe `\tat Classe.metodo(File.java:N)`, `Caused by:` con `... N more`, `Suppressed:` rientrate; eccezione non catturata: il testo del JDK sulla console (`Exception in thread "main" …`) e **codice d'uscita 1**, più la finestra d'errore con file e riga come gli altri linguaggi (manuale 8-6), senza ripetere la pila | le uscite dei programmi devono coincidere con il PC; la finestra porta l'editor sulla riga |
| S5 | Messaggi delle `NullPointerException` come la JEP 358 con i nomi di `javac -g` (`because "s" is null`, DJ6); lambda nella pila come `Classe.lambda$metodo$n`, i riferimenti a metodo nascosti | i messaggi aiutano a capire l'errore come sul PC |
| S6 | Inizializzazione delle classi al primo uso (JLS 12.4), errori nell'inizializzazione come la JLS 12.4.2 (`ExceptionInInitializerError` con la causa, poi `NoClassDefFoundError` con la causa del JDK 21); classi generiche come dopo la **cancellazione dei tipi**: un solo insieme di campi `static` e un solo `<clinit>` per classe generica (la «classe cancellata», la prima istanza), `instanceof` e cast grezzi, `getClass()` unico, nome grezzo per i membri `static` | i generici sono istanziati per argomento (come i template del nucleo comune); la cancellazione si vede solo dove Java la rende visibile |
| S7 | Generici: l'invarianza non si controlla (la covarianza è accettata) e un tipo grezzo va in ogni istanza dello stesso generico (conversione non controllata, JLS 5.1.9) | ogni programma accettato da `javac` si comporta allo stesso modo; qualche programma che `javac` rifiuta qui gira (DJ13) |
| S8 | Un **progetto** è la cartella di primo livello in `CODE/<LING>`: RUN da un file qualsiasi del progetto, anche in un pacchetto (`util/Util.java`), compila tutto il progetto | i pacchetti di Java sono sottocartelle |
| S9 | **NEW con i modelli** (PM-05): sette per linguaggio (Ciao, Input e calcolo, Funzioni, Classi, Collezioni, File, Grafico fx), gli stessi programmi nei quattro linguaggi; in un progetto il modello va nel file principale con il modulo `util` di Ciao; Python solo Ciao fino alla v1.22.0; in Java il nome del file deve essere il nome di una classe (identificatore non riservato, nessuna iniziale maiuscola aggiunta); `Rettangolo` come nome del file rinomina la classe del modello in `Rett` | i 28 modelli sono provati contro gcc, g++, Mono e javac/java (uscite identiche, tranne Grafico fx che sul PC non c'è) e dall'interfaccia in `program_flow_test` |
| S10 | **Password a NEW** (vuota = nessuna); in un progetto protegge il file principale; il file appena creato si apre senza chiederla | come la fx-CG50 (8-10), estesa ai progetti |
| S11 | **RECENT** è F5 della pagina 3 dell'elenco (non F6): MIGR resta in SET UP | nelle barre con più pagine F6 è «▷» e la barra (`mode_shell.cpp`) è condivisa con il Pico 2 W congelato |
| S12 | JUMP è un sottomenu (TOP, BTM, LINE, MATCH, ERR): dopo la scelta torna la barra; la pagina 3 dell'editor tiene TOP, BTM, ERR e aggiunge MENU e CHAR | stesse azioni della v1.20.0 raggiungibili dalla pagina 3 |
| S13 | MATCH e le parentesi in rosso usano l'evidenziazione del linguaggio (stringhe, caratteri, commenti e i blocchi di testo di Java non contano); una chiusa si abbina all'aperta del suo tipo più vicina e le aperte sopra restano senza compagna; il calcolo si fa una volta per versione del testo, fino a 65 536 parentesi (oltre: niente rosso, MATCH sul testo semplice) | una sola parentesi sbagliata non colora di rosso il resto del file |
| S14 | REPL «Uno per volta» va **dall'inizio alla fine del testo** (senza ricominciare); SÌ, NO, TUTTI (le rimanenti), EXIT; un solo passo di UNDO per tutta la sostituzione; «Ricerca: Aa=aa» vale per FIND e REPL e confronta senza maiuscole le lettere ASCII | prevedibile; le lettere accentate si confrontano come sono |
| S15 | MENU: costrutti del linguaggio (C# con le graffe a capo come i modelli), il cursore nel primo punto da completare, una pagina di funzioni `fx` con i nomi del linguaggio; CHAR: griglia di 52 simboli (ASCII, matematica, lettere accentate italiane) inseriti in UTF-8. L'editor ora disegna i caratteri UTF-8 interi (prima byte per byte) e le tabulazioni come uno spazio | i caratteri accentati nelle stringhe dei programmi si vedono come sul PC |
| S16 | CALLS: la cornice scelta mostra la sua riga (in arancione) e VARS le sue variabili; STEP, OVER, OUT e CONT ripartono sempre dalla cornice in cima; BRK nel DEBUG mette il punto sulla riga mostrata; la barra del DEBUG ha due pagine (STOP passa alla seconda) | API del nucleo già esistente: `Machine::variables(frame)` |
| S17 | File senza nome senza SD (PM-15/SD-02): il linguaggio viene dal nuovo campo «Linguaggio» di SET UP (`newDialect`, nel record dalla v1.17.0), modello Ciao, RUN/DEBUG dal testo dell'editor (i file del programma in `CODE/<LING>` se la SD torna), SAVE chiede il nome in `CODE/<LING>`, EXIT con modifiche chiede conferma; il file senza nome non entra in RECENT | come previsto dall'analisi (§6.3) |
| S18 | SD in sola lettura (SD-03): dopo una scrittura rifiutata con IoError l'archivio prova una scrittura di controllo (`CODE/.probe`, poi cancellata); «SD in sola lettura (protezione)», distinta da «SD piena: liberare spazio»; il livello dei file comune non cambia | il Pico 2 W è congelato; l'errore di FatFs per la protezione è lo stesso IoError delle schede rimosse |
| S19 | Sulla Plus `snprintf` è quello della **newlib** (esatto) invece del printf leggero del Pico SDK, che limita i reali a 9 cifre (poi zeri) e arrotonda con i `double` | difetto latente della v1.20.0 trovato con S3: sul dispositivo `printf("%.17g")` in C, `double.ToString()` in C#, `cout` con la precisione e i formati di Java avrebbero dato cifre sbagliate (i test girano sul PC con glibc); +10 KB; `architecture_test` lo controlla; il Pico 2 W resta con il printf del Pico SDK |
| S20 | Budget della flash: oltre alla scelta dell'analisi (i 14 sorgenti a `-Os` del Pico 2 W anche sulla Plus, −154 KB) i controller di **Statistics, Geometry e Table** sono a `-Os` (`FXAI_PLUS_UI_SIZE_SOURCES`, −53 KB), come previsto dall'analisi (§7) se la stima venisse superata | Java e il capitolo 8 pesano 275 KB contro i 117 stimati (§8) |
| S21 | `Character` esatto come il JDK fino a U+017F, per il greco e il cirillico (con il supplemento) e per i blocchi principali come intervalli (ebraico, arabo, cifre arabo-indiche, devanagari, thai, kana, CJK, hangul, larghezza piena); `String.toUpperCase` con ß → SS, le legature e ŉ | DJ7 più stretta: tabella `RefCaratteri` (1 508 righe identiche al JDK) |
| S22 | La console espande le tabulazioni ogni 4 colonne (le pile del JDK usano `\t`) | prima si vedeva «?» |
| S23 | L'intestazione dell'esecuzione mostra il programma (o il progetto) eseguito, non l'ultimo file aperto nell'editor | RUN dall'elenco di un altro file |
| S24 | `String.format`/`printf`/`formatted` come il `java.util.Formatter` del JDK 21: **due passate** (prima si leggono e si controllano tutte le specifiche, poi si stampano), con le eccezioni e i messaggi del JDK (`DuplicateFormatFlagsException`, `IllegalFormatFlagsException`, `FormatFlagsConversionMismatchException`, `MissingFormatWidthException`, `IllegalFormatWidthException`, `IllegalFormatPrecisionException`, `IllegalFormatArgumentIndexException`, `IllegalFormatCodePointException`); `%a` con le cifre esadecimali del JDK (arrotondamento al pari, subnormali normalizzati); un `float` si formatta come il `double` che vale (`%.10f` di `0.1f` = `0.1000000015`); un `Object[]` da solo dopo il formato è l'array dei varargs; `%c` fuori dal piano base con le coppie di surrogati. Le conversioni di data e ora (`%tY`…) si controllano come nel JDK (precisione, flag, lettere, tipo dell'argomento); con un `long` danno `UnsupportedOperationException` | la prova differenziale finale (corpus `FormatoLimiti`, ~150 specifiche) ha trovato le differenze di F24; le date richiederebbero fusi orari e calendari che la PicoCalc non ha |

## 3. Scostamenti dall'analisi

| Voce dell'analisi | Implementato | Motivo |
|---|---|---|
| §6.2 RECENT su F6 della pagina 3 | F5 (S11) | F6 è «▷» |
| §7 stima di 117 KB per Java e il capitolo 8 | 280 KB (Java 263 KB, controller e archivio 18 KB): S3 (−131 KB), S19 (+10 KB), S20 (−53 KB), S24 (+5 KB); immagine all'89,8 % (budget 90 %) | la libreria di Java è più grande del previsto (javadoc, messaggi del JDK, tabelle) |
| LJ-29: `obj.<T>m()` non supportato | **supportato** (argomenti di tipo espliciti sui metodi generici) | serviva al corpus |
| §5.1 `StringBuilder.capacity()` | non supportato (errore chiaro «StringBuilder non ha il membro 'capacity'») | il valore dipende dalla politica di crescita interna del JDK; nessun programma del corpus lo usa |
| §5.4 `Arrays.asList`: «`set` scrive nell'array» | lista a dimensione fissa **copiata** dall'array: `set` non scrive nell'array e le modifiche all'array non si vedono (DJ8 estesa); il tipo (`List<Integer>` da `Integer[]`, `List<int[]>` da `int[]`) è quello di Java | una vista viva richiederebbe un oggetto collegato all'array |
| §5.6 file di Java | i file scritti da un programma si scrivono alla chiusura (o alla fine del programma), come in C, C++ e C# (scrittura atomica della v1.20.0): `flush()` non scrive e un file aperto in scrittura esiste solo dopo `close()` (DJ12) | il JDK crea il file all'apertura e `flush()` lo scrive; leggere un file prima di chiuderlo è raro |
| §5.7 campi di `Fx.Stat1`: `n, mean, sum, sumSq, sigma, s, min, q1, med, q3, max` | gli stessi nomi del C++ (`n mean sum sumSq popSd sampleSd min q1 median q3 max`) | un solo elenco per i linguaggi con i nomi in camelCase (PROGRAM.md §7) |
| LJ-22 costanti degli `enum` con un corpo | come previsto: non supportate (errore chiaro) | |
| PM-05: modelli solo per i file | anche per i progetti (S9, S10) | |

## 4. Cosa c'è nel codice

| Parte | File | Note |
|---|---|---|
| Front-end di Java | `src/program_parse_java.cpp`, `src/program_compile_java.cpp` (e le parti di Java in `program_compile*.cpp`) | parser di Java sull'AST comune; regole dei tipi di Java (boxing, overload in tre fasi, ternario, costanti JLS 15.29, assegnazione definita, catture effettivamente final, accesso), classi interne/locali/anonime (`this$0`, `val$x`), inizializzazione delle classi, generici con la cancellazione, lambda e riferimenti a metodo |
| Libreria di Java | `src/program_lib_java.cpp` (`java.lang`, formati, eccezioni, `Character`), `src/program_lib_java_util.cpp` (`java.util`, `java.util.function`, `java.io`, `java.nio.file`), `src/program_regex.cpp` (espressioni regolari di `String`), `src/program_fdlibm.cpp` | natives con la semantica del javadoc e i messaggi del JDK |
| Macchina | `src/program_vm.cpp` | `ClassInit` con la classe cancellata e lo stato d'errore, pila delle eccezioni di Java, `NullPointerException` per istruzione, eccezioni soppresse nel try-with-resources |
| Archivio | `src/code_store.cpp` | 28 modelli, nomi dei file Java, `writeProtected`/`message(st, fs)` (SD-03) |
| Modalità | `src/apps/program_app.cpp`, `src/program_mode.cpp` (record `0x010A` v3) | voci del capitolo 8 (§2 S9–S23) |
| Librerie Java | `libraries/java/{frazioni,polinomi,statistica}` (12 librerie nell'indice) | `polinomi` dipende da `frazioni` |
| Strumenti | `tools/program_corpus_ref.py` (Java), `tools/java_ref_tables.py`, `tools/fuzz/fuzz_lang.cpp` (`fuzz_java`), `tests/sim/program_v121.txt`, simulatore con `sd off\|on\|ro` | |
| Esempi | `docs/examples/program/java` (`Polinomi.java`, `Statistiche.java` con le uscite) | usano le librerie Java |

## 5. Differenze inevitabili

Come previsto ([ANALISI_FONTI §8](ANALISI_FONTI_v1.21.0.md#8-differenze-inevitabili-previste)),
DJ1–DJ11, con DJ7 più stretta (S21) e DJ8 estesa ad `Arrays.asList`. In più:

| # | Differenza | Perché |
|---|---|---|
| DJ12 | I file scritti da un programma si scrivono alla chiusura: `flush()` non scrive e il file esiste solo dopo `close()` | scrittura atomica comune ai quattro linguaggi (§3) |
| DJ13 | L'invarianza dei generici non si controlla e i tipi grezzi vanno in ogni istanza: qualche programma che `javac` rifiuta qui gira | S7: i programmi accettati da `javac` si comportano allo stesso modo |
| DJ14 | Le collezioni immutabili (`List.of`, `Set.of`, `Map.of`) hanno il nome di classe delle implementazioni normali nei messaggi (`class java.util.ArrayList cannot be cast…` invece di `java.util.ImmutableCollections$List12`) | le classi interne del JDK non esistono qui |
| DJ15 | Il nome di una classe locale vale in tutta la classe che la contiene (internamente ha una chiave unica); `javac` lo limita al blocco | come DJ13: si accettano più programmi, nessun comportamento diverso |
| DJ16 | La numerazione delle lambda nella pila (`lambda$main$0`) segue l'ordine dei corpi dopo l'analisi; in casi annidati può differire da `javac` | si vede solo nelle righe `at` delle pile |
| DJ17 | Un `StringBuilder` o una collezione molto grandi finiscono l'heap prima del JDK (2 MB, `OutOfMemoryError: Java heap space`, LJ-30) | limite della PSRAM per programma |

## 6. Errori trovati durante lo sviluppo

| # | Trovato da | Errore | Correzione | Prova |
|---|---|---|---|---|
| F1 | sezione LJ | `switch` come espressione: il risultato finiva nello slot sbagliato (un `LocalVar&` di `initVariable` restava pendente quando `addLocal` riallocava il vettore degli scope) | `BlockScope::vars` è una `std::list` (riferimenti stabili) con uno `static_assert` sullo spostamento | LJ-14, ASan |
| F2 | sezione LJ | ternario con `char` e costanti, varargs scelti prima dei boxing, classi vuote, tipi grezzi, costanti `char` | regole della JLS (15.25, 15.12.2) | LJ-07, LJ-08, LJ-11 |
| F3 | corpus | `getMessage()` di un'eccezione di Java dava il testo di C# («Exception of type…»); `toString`/`equals` predefiniti di `Object` sbagliati | i nativi di Java al posto di quelli comuni | corpus `Eccezioni` |
| F4 | corpus | stringhe costanti non condivise (`"a" + "b" == "ab"` falso), `final` riassegnabili | costanti della JLS 15.29, `final` costanti | LJ-09, LJ-10 |
| F5 | corpus | wildcard, metodi generici nelle classi generiche, deduzione dal risultato delle lambda, istanze vecchie ambigue, diamond nei `return` | deduzione e risoluzione dei generici | corpus `Generici` |
| F6 | corpus | `@FunctionalInterface` letto come il nome di un tipo; `Interfaccia.super.m()`; metodi `default` sulle lambda; `instanceof Integer` | parser e chiamate | corpus `Interfacce` |
| F7 | tabelle del JDK | `Math.cbrt`, `10^23` (`Math.pow(10, 23)` = `1.0000000000000001E23`), `Float.toString(2^-24)` diversi dal JDK | S2, S3 | `RefReali`, `RefPotenzeDue` |
| F8 | corpus | import di un tipo, `import static`, `Classe.Annidata` importata; codice d'uscita dopo un'eccezione non catturata | risoluzione dei nomi, `exitCode_` | corpus `Progetti` |
| F9 | sezione LJ | il messaggio del `catch` irraggiungibile non aveva «Syntax ERROR:» | prefisso esplicito | LJ-27 |
| F10 | `program_flow_test` | RUN dal file di un pacchetto (`util/Util.java`) eseguiva solo la cartella del pacchetto | S8 | flusso «progetto Java» |
| F11 | screenshot 229 | la pila di un'eccezione non catturata di Java compariva due volte e le tabulazioni come «?» | S4, S22 | `tests/sim/program_v121.txt` |
| F12 | screenshot 239 | finito un DEBUG la barra restava quella del DEBUG | barra di RUN alla fine | `program_flow_test` |
| F13 | revisione della specifica (LJ-25) | campi `static` delle classi generiche separati per istanza; `Box.n` grezzo dava un errore; i `<clinit>` delle classi create durante i corpi non si compilavano | S6 | corpus `GenericiStatici` |
| F14 | build del firmware | `__int128` e `thread_local` (non esistono sull'ARM del Pico) nel codice di Java | modulo su 64 bit senza segno; il `Random` di `Math.random()` nella macchina | build della Plus, corpus `LimitiNumeri` |
| F15 | build del firmware | immagine della Plus 3 929 832 B, oltre il budget | S3, S20 | controllo bloccante del 90 % |
| F16 | lettura del Pico SDK durante F15 | il printf del Pico SDK tronca i reali a 9 cifre: sul dispositivo C, C++, C# (dalla v1.20.0) e Java avrebbero stampato cifre sbagliate | S19 | `architecture_test`, HW-316 |
| F17 | prove differenziali | `Short.parseShort`/`Byte.parseByte` fuori intervallo con il messaggio di `parseInt`; `Arrays.asList(Integer[])` era `List<Integer[]>`; `Math.scalb`, `Float.intBitsToFloat`, `Arrays.asList()`, `Class.getSuperclass()`, `Class.toString()` («class X») mancanti | messaggi e nativi del JDK | corpus `LimitiNumeri`, `ArrayComeLista`, `GenericiStatici` |
| F18 | prove differenziali | try-with-resources: con un'eccezione del corpo e una di `close()` si otteneva un errore interno (semantica di C#); `getSuppressed()` vuoto | S4: JLS 14.20.3 | corpus `RisorseSoppresse` |
| F19 | prove differenziali | eccezione in un inizializzatore `static` senza `ExceptionInInitializerError` | S6: JLS 12.4.2 | corpus `ErroriInizializzazione` |
| F20 | prove differenziali | `Classe.x()` con un campo `static x` prendeva il campo | in Java i metodi prima dei campi anche con il nome della classe | corpus `PanoramicaOggetti` |
| F21 | prove differenziali | `Optional.map(v -> v * 2)` era `Optional<Object>` (poi `filter(v -> v > 5)` non compilava) | il tipo dal risultato della lambda | corpus `PanoramicaAvanzata` |
| F22 | prove differenziali | `Character` fuori dal Latin-1 e `getNumericValue` degli apici e delle frazioni diversi dal JDK; `"ß".toUpperCase()` | S21 | `RefCaratteri` |
| F23 | UBSan nel cancello (`--sanitize`, `program_java_ref_test`) | `Random.nextInt(bound)` con un limite non potenza di due: il controllo del rifiuto `u - r + m < 0` traboccava l'`int` del C++ (comportamento non definito; in Java è il riporto voluto); anche la somma di `nextLong()` e i numeri delle specifiche di formato (`%99999999999d`) potevano traboccare | aritmetica senza segno a 32 e 64 bit come in Java; numeri del formato letti con il limite dell'`int` (F24) | `program_java_ref_test` con UBSan, corpus `FormatoLimiti` |
| F24 | prova differenziale del formattatore (dopo F23) | `%.d` dava un'eccezione non dichiarata (`Throwable`), `%-d` e `%0s` erano accettati, `%#010x` dava `0000000xff`, `%010f` di `-Infinity` dava `-0Infinity`, `%c` di `0x1F600` un solo carattere, `%.10f` di `0.1f` le cifre del `float`, `String.format(f, args)` con `Object[] args` stampava l'array, `%0$d` e gli indici enormi davano `MissingFormatArgumentException`; `AbstractMethodError` non dichiarata | S24 | corpus `FormatoLimiti` (33° programma Java) |

## 7. Test, fuzzing, simulatore

| Verifica | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **73/73**: 69 suite con 23 120 controlli (suite nuova: `program_java_ref_test`) | **54/54**: 52 suite con 16 782 controlli |
| Suite cambiate | `program_lang_test` 279 (LJ, DB-05 nei quattro linguaggi), `program_corpus_test` 86 (51 programmi C/C++/C# e 33 Java), `program_java_ref_test` 13 (6 tabelle), `code_store_test` 391 (28 modelli, SD-03, nomi Java), `program_flow_test` 336 (capitolo 8, 28 modelli dall'interfaccia, progetto Java), `base_modes_test` 453 (record v3, blocchi di testo), `architecture_test` 2 988 (Program Available, printf della newlib), `libraries_test` 64, `apps_init_test` e `base_flow_test` con il NEW nuovo | `architecture_test` 2 522 |
| ASan + UBSan (bloccante), TSan | **73/73** e TSan superato sul codice finale; il primo giro ha trovato F23 (UBSan, `program_java_ref_test`) | **54/54**, TSan superato (il profilo del Pico 2 W non compila i sorgenti di Java) |
| Corpus differenziale | 33 programmi Java identici a `javac -g`/`java` 21 (uscita e codice d'uscita; `FormatoLimiti` con ~170 specifiche di formato, F24); i 51 di C, C++ e C# invariati; i 28 modelli identici a gcc, g++, Mono e javac/java | — |
| Prove differenziali sparse | 131 685 `toString` di reali, 1 508 righe di `Character`, tre panoramiche dei costrutti comuni (§6 F17–F22) | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovo: `fuzz_java` **456 366** esecuzioni in 312 s sul codice finale (copertura 57 033; il giro precedente, prima di S24, 403 165 in 310 s); toccati: `fuzz_c` 310 013 (318 s), `fuzz_cpp` 218 727 (329 s), `fuzz_cs` 308 757 (326 s), `fuzz_program` 760 511 (317 s), `fuzz_modes` 708 455 (333 s), `fuzz_ui` 7 994 (311 s), `fuzz_codestore` 130 643 (312 s): **nessun crash, nessun timeout, nessun artefatto**. Questi sette sono stati eseguiti prima di F23/F24, che cambiano solo la libreria di Java (`program_lib_java*.cpp`, `program_compile_java.cpp`), raggiunta soltanto dai programmi Java di `fuzz_java` | — |
| Simulatore (`tools/sim_compare.py`) | **234 identici** al confronto finale: 207 precedenti invariati, 6 rigenerati per cambiamenti voluti (128 e 172: Program non è più «Base» nel menu; 212 e 213: la barra del DEBUG su due pagine; 216: RECENT al posto di MIGR nella pagina 3; 223: i campi nuovi di SET UP), 21 nuovi (224–244, `tests/sim/program_v121.txt`) | le stesse schermate |
| Relay AI | 15/15 (`unittest`, ambiente virtuale con `anthropic` e `openai` di `requirements.txt`) | — |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **3 767 560 B** = 89,8 % della partizione da 4 MB (+127 936 B sulla v1.20.0; budget 3 774 873 B: restano 7 313 B) | **1 944 228 B**, identica alla v1.20.0 salvo la stringa della versione e la data (5 byte) |
| RAM statica | 314 488 B fino a `__end__` = `0x2004CA78` (+952 B: lo stato delle classi di Java e del record v3); heap SRAM 177 544 B | invariata |
| Warning del compilatore | nessuno | nessuno |

Flash del codice di Program sulla Plus (mappa del linker, `tools/map_sizes.py`):

| Parte | Flash (B) |
|---|---:|
| Interprete (lexer, parser, compilatore, macchina, heap, formati, librerie native dei quattro linguaggi, `fx`, progetto, coroutine) | 949 276 |
| — di cui Java: parser 35 507, compilatore 47 883, `java.lang` e il Formatter 85 440, `java.util`/`io`/`nio` 76 391, espressioni regolari 13 598, fdlibm 3 912 | 262 731 |
| Archivio (`code_store` con i modelli), librerie (`lib_manager`, `json_lite`, `sha256`), HTTPS (`lib_fetch`, `fetch_pico`) | 103 098 |
| Controller (`program_app`, `program_mode`) | 72 298 |
| **Totale** | **1 124 672** (+280 040 sulla v1.20.0) |

Budget: la prima immagine completa della v1.21.0 era di 3 929 832 B (93,7 %).
Le misure (§2 S3, S19, S20) l'hanno portata a 3 762 468 B; il Formatter del JDK
(S24) aggiunge 5 092 B, per un'immagine finale di 3 767 560 B. Il margine per la
v1.22.0 (Python alla parità del capitolo 17) è piccolo: la v1.22.0 dovrà
portare a `-Os` altri controller freddi della Plus (Run-Matrix, Graph, 3D
Graph, Equation, editor delle matrici, Link, Financial: circa 250 KB a `-O2`)
prima di aggiungere il suo codice.

Dettagli e hash degli UF2: [BUILD_STATUS.md](../BUILD_STATUS.md).

## 9. Cancello

| Controllo | Esito |
|---|---|
| `git fetch origin main` | `main` fermo a `807e4dc`: fast-forward |
| `tests/run_host_tests.sh` (due profili) | 73/73 e 54/54 |
| `--sanitize --tsan` | Plus 73/73 e TSan, Pico 2 W 54/54 e TSan; il primo giro ha trovato F23, corretto e ripetuto sul codice finale |
| Corpus differenziale | 84/84 programmi (33 Java) identici a javac/java, gcc, g++ e Mono |
| Fuzzing ≥ 300 s per harness nuovo o toccato | 8 harness (1 nuovo, 7 toccati) da 310 a 333 s, nessun crash; `fuzz_java` ripetuto sul codice finale (§7) |
| Simulatore | 207 identici, 6 rigenerati con il motivo, 21 nuovi; confronto finale 234/234 |
| Firmware | due schede `--clean`, nessun warning; Plus 3 767 560 B = 89,8 % (< 90 %, restano 7 313 B); Pico 2 W 1 944 228 B, identico alla v1.20.0 salvo la stringa della versione e la data |
| Congelamento del Pico 2 W | `architecture_test` («Pico 2 W frozen at v1.16.0»); immagine confrontata byte per byte con la v1.20.0 compilata nello stesso ambiente: **5 byte diversi**, la cifra della versione in quattro punti («1.20.0» → «1.21.0») e una cifra della data |
| Relay | 15/15 |
| Documentazione | ANALISI_FONTI e SVILUPPO v1.21.0, PROGRAM, LIBRARIES, STORAGE, FILE_FORMATS, esempi Java in `docs/examples/program/java`, HARDWARE_TEST_v1.21.0, FEATURE_MATRIX, ROADMAP, BUILD_STATUS, CHANGELOG, TESTING, README, docs/README, releases/v1.21.0, CONTINUE, VERSION |
