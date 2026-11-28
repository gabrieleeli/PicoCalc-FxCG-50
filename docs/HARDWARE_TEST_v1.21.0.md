# Collaudo su PicoCalc fisica — v1.21.0 (Java in Program, capitolo 8 completo)

Questa procedura verifica sul dispositivo la v1.21.0
([reports/SVILUPPO_v1.21.0.md](reports/SVILUPPO_v1.21.0.md)): sulla **Pimoroni
Pico Plus 2 W** Program con **Java** accanto a C, C++ e C#
([PROGRAM.md](PROGRAM.md)), le voci del capitolo 8 che mancavano nella
v1.20.0 (NEW con i modelli e la password, `*`, RECENT, file senza nome senza
SD, numeri di riga facoltativi, JUMP › MATCH, sostituzione una per volta,
MENU, CHAR, CALLS, SD in sola lettura), le librerie Java in `PICOCALC/LIB/JAVA`
([LIBRARIES.md](LIBRARIES.md)) e la sezione `0x010A` **versione 3** del record
v12. Il **Raspberry Pi Pico 2 W è congelato**: si controlla solo che sia
rimasto quello della v1.16.0. **Nessuna voce è stata provata su hardware**:
fino a quando i risultati non arrivano dal dispositivo nessuna voce è
dichiarata provata. Riportare per ogni prova l'esito (OK / KO / non eseguita),
le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-313** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.20.0](HARDWARE_TEST_v1.20.0.md))
restano valide e vanno eseguite con il firmware 1.21.0. Prove aggiuntive:
**HW-314…HW-333**, sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.21.0` (`picocalc_fxai_pico_plus_2w-v1.21.0.uf2`,
   `picocalc_fxai_pico2w-v1.21.0.uf2`), controllati con `sha256sum -c SHA256SUMS`,
   oppure compilati con `scripts/build.sh --board …`.
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[flash]`, `[DIAG]`, `[fault]`).
3. Un dispositivo con la **v1.20.0** installata, qualche programma in
   `PICOCALC/CODE` e due file aperti di recente (per la sezione `0x010A` v2).
4. Due microSD FAT32 (una normale e una **quasi piena**) e un adattatore con
   l'interruttore di **protezione dalla scrittura**.
5. Sul PC il repository con `docs/examples/program/java`,
   `tests/program_corpus/java` e `libraries/java`, e un JDK 21 (`javac`/`java`)
   per confrontare le uscite.
6. Rete Wi-Fi con accesso a Internet configurata in SYSTEM; un cronometro.

## 1. Prove

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-314 | Aggiornamento dalla v1.20.0 alla v1.21.0 sulla Plus; Program; RECENT (F5 della pagina 3) | nessun avviso di sezione danneggiata (la sezione `0x010A` v2 si rilegge come v3); RECENT elenca i file aperti con la v1.20.0; Program compare nel menu senza il segno di «Base» | foto, log `[flash]` |
| HW-315 | **Pico 2 W**: aggiornamento alla v1.21.0 | stesse modalità e schermate della v1.20.0 (Program «non disponibile»), dimensione dell'immagine come in BUILD_STATUS | foto del menu |
| HW-316 | **Reali esatti sul dispositivo** (printf della newlib, S19 del rapporto): in C `printf("%.17g %.20f\n", 0.1, 1.0/3)`; in C# `Console.WriteLine(0.1 + 0.2)`; in Java `System.out.println(0.1 + 0.2)` e `System.out.println(1e23)`; in C++ `std::cout << std::setprecision(17) << 0.1` | `0.10000000000000001 0.33333333333333331483`, `0.30000000000000004`, `0.30000000000000004` e `1.0E23`, `0.10000000000000001` — le stesse cifre del PC (con il printf del Pico SDK della v1.20.0 le cifre oltre la nona erano zeri) | foto delle uscite |
| HW-317 | NEW › File in `CODE/JAVA`: i sette modelli uno dopo l'altro (nome `Mod0`…`Mod6`, password vuota), RUN di ognuno (Input e calcolo con 4 e 6) | uscite come in `program_flow_test` (es. `Somma: 10.0`, `Media: 5.0`, `[3, 7, 19, 25, 42]`, `Bruno: 27` per primo); Grafico fx: F6 GRAPH mostra y = sin x | foto di tre uscite e del grafico |
| HW-318 | NEW con la **password** (`segreto`) e NEW › Progetto con la password; elenco | il file si apre subito; nell'elenco `Rubrica.java*`; EDIT chiede la password; nel progetto è protetto solo il file principale | foto dell'elenco |
| HW-319 | Java: `NonCatturata.java` del corpus (copiata in `CODE/JAVA`) | la console mostra `Exception in thread "main" …`, le righe `at` rientrate, `Caused by:` e `... 2 more` come il JDK; «Fine (codice 1)»; la finestra d'errore con file e riga | foto della console |
| HW-320 | Java: tutti i programmi di `tests/program_corpus/java` (33, con gli `.in` dove ci sono) | uscite identiche ai `.out` (confronto sul PC dopo averle copiate dalla console o scritte in un file); nessun `[fault]` | elenco degli esiti, tempi dei tre più lenti |
| HW-321 | Tempi di Java: ciclo di 10⁶ iterazioni, `fib(25)` ricorsiva, 20 000 oggetti in un `ArrayList` ordinato, `HashMap` di 5 000 parole, `StringBuilder` di 50 000 caratteri; AC durante ognuno | tempi; AC = Break sempre; heap stabile (`[mem]`) | tempi, log `[mem]` |
| HW-322 | Progetto Java con un pacchetto: NEW › Progetto (Ciao) in `CODE/JAVA`, RUN da `Main.java`, poi EDIT di `util/Util.java` e RUN da lì; un errore di tipo in `Util.java` | `Ciao da …`; da `Util.java` si esegue tutto il progetto; l'errore apre `util/Util.java` alla riga giusta | foto |
| HW-323 | **LIB Java via Wi-Fi**: INST di `polinomi` (dipende da `frazioni`) e di `statistica`; `Polinomi.java` e `Statistiche.java` di `docs/examples/program/java` | piano con la dipendenza, VERIF OK, uscite come nei `.out` | foto |
| HW-324 | RECENT: aprire tre file, spostare il cursore (riga 12, colonna 5) in uno, uscire, riaprire dal menu RECENT; cancellare un file dal PC e sceglierlo | si riapre alla riga e colonna salvate; «File non trovato» e il file sparisce dall'elenco | foto |
| HW-325 | **Senza microSD**: Program, NEW, scrittura, RUN, DEBUG, SAVE, EXIT; poi SD inserita e SAVE | file senza nome nel linguaggio di SET UP (prova anche Java); RUN e DEBUG funzionano; SAVE senza SD: «Inserire la scheda SD»; EXIT con modifiche chiede conferma; con la SD SAVE chiede il nome e salva in `CODE/<LING>` | foto |
| HW-326 | SD con l'**interruttore di protezione**: SAVE, NEW, DEL, REN; poi SD **quasi piena** | «SD in sola lettura (protezione)» (distinto), «SD piena: liberare spazio»; nessun file perso o a metà | foto |
| HW-327 | Editor: SET UP › Numeri di riga: No (e di nuovo Sì); JUMP › MATCH su un `{` e su una `(` senza compagna; una `(` dentro una stringa | senza numeri il testo parte dal bordo e il punto d'interruzione resta come colonna rossa; MATCH salta alla compagna, «Parentesi senza compagna» per l'altra, in rosso; quella nella stringa non conta | foto |
| HW-328 | REPL uno per volta (SÌ, NO, TUTTI, EXIT) su un file di 2 000 righe; SET UP › Ricerca Aa=aa e FIND | occorrenze evidenziate una alla volta, «N sostituzioni», UNDO in un passo; la ricerca ignora le maiuscole solo con Aa=aa; tempi accettabili | foto, tempo |
| HW-329 | MENU (costrutti e funzioni fx) e CHAR (π, ≤, à) nei quattro linguaggi | testo inserito con il rientro e il cursore nel punto da completare; i caratteri UTF-8 si vedono interi nell'editor e il file sul PC è UTF-8 corretto | foto, file sul PC |
| HW-330 | DEBUG con una ricorsione (`Calcoli.cpp` della schermata 239, poi lo stesso in Java): CONT tre volte, CALLS, scelta della seconda cornice, VARS, BRK nella cornice, STEP | CALLS elenca le cornici; la cornice scelta mostra la sua riga in arancione e le sue variabili; STEP riparte dalla cima | foto |
| HW-331 | Java con le eccezioni nei punti delicati: try-with-resources con `close()` che lancia (`RisorseSoppresse.java`), `ErroriInizializzazione.java` | uscite come i `.out` (righe `Suppressed:`; `ExceptionInInitializerError`, poi `NoClassDefFoundError` con la causa) | foto |
| HW-332 | Statistics, Geometry e Table (compilate con `-Os` nella v1.21.0): le prove HW di queste modalità delle versioni precedenti, con l'attenzione ai tempi di risposta dei tasti | nessuna differenza percepibile rispetto alla v1.20.0 | tempi di un ricalcolo di Statistics con 500 dati e di una costruzione di Geometry con 50 oggetti |
| HW-333 | Ritorno alla v1.20.0 dopo la v1.21.0 sulla Plus, poi di nuovo alla v1.21.0 | la v1.20.0 isola la sezione `0x010A` versione 3 («Data ERROR» di Program) senza perdere il resto; i programmi restano sulla SD; tornando alla v1.21.0 tutto si rilegge (SET UP compreso) | esito |
