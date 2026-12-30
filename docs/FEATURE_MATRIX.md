# Feature matrix — v1.35.0

La v1.35.0 completa il **CAS** sulla **Pimoroni Pico Plus 2 W**: corregge i limiti della v1.34.0 e
aggiunge equazioni differenziali, algebra lineare, vettori, più variabili, serie e trasformate
(CA-67…CA-96, [reports/SVILUPPO_v1.35.0.md](reports/SVILUPPO_v1.35.0.md)). Il **Raspberry Pi
Pico 2 W** è identico salvo la versione.

La v1.34.0 completa la modalità **CAS** (da Base ad **Available**), solo sulla **Pimoroni
Pico Plus 2 W**: STUDY, STEPS, i comandi rimasti e i collegamenti, voci CA-12 e CA-51…CA-66
([reports/ANALISI_FONTI_v1.34.0.md](reports/ANALISI_FONTI_v1.34.0.md),
[reports/SVILUPPO_v1.34.0.md](reports/SVILUPPO_v1.34.0.md), [CAS.md](CAS.md)). Il **Raspberry
Pi Pico 2 W** è identico alla v1.33.0 salvo la versione. Nessuna voce è provata su hardware.

La v1.33.0 aggiunge la modalità **CAS** (stato **Base**, fase A), solo sulla **Pimoroni
Pico Plus 2 W**: calcolo simbolico con il motore Giac modificato, voci CA-01…CA-50
([reports/PROGETTO_CAS.md](reports/PROGETTO_CAS.md), [CAS.md](CAS.md),
[reports/SVILUPPO_v1.33.0.md](reports/SVILUPPO_v1.33.0.md)). Il **Raspberry Pi Pico 2 W**
è identico alla v1.32.0 salvo la versione. Nessuna voce è provata su hardware.

La v1.32.0 porta **Distribution** alla parità con il capitolo 18 della fx-CG50, solo
sulla **Pimoroni Pico Plus 2 W** (**Available**), e colma sette lacune di Statistics ›
DIST ([reports/ANALISI_FONTI_v1.32.0.md](reports/ANALISI_FONTI_v1.32.0.md),
[reports/SVILUPPO_v1.32.0.md](reports/SVILUPPO_v1.32.0.md),
[DISTRIBUTION.md](DISTRIBUTION.md)). **Sulle due schede** il motore numerico delle
distribuzioni è nuovo e corregge i difetti N1–N7 (χ² con molti gradi di libertà, code
minuscole, HypergeoPD con argomenti grandi…). Il **Raspberry Pi Pico 2 W** non ha
altre novità. Nessuna voce è provata su hardware.

La v1.31.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Memory, System e
Link** alla parità con i capitoli 11–13 della fx-CG50; Link passa da Base ad
**Available** ([reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md),
[reports/SVILUPPO_v1.31.0.md](reports/SVILUPPO_v1.31.0.md), [MEMORY.md](MEMORY.md),
[SYSTEM.md](SYSTEM.md), [LINK.md](LINK.md)). Il **Raspberry Pi Pico 2 W resta
congelato**: immagine della v1.30.0 salvo la versione e la data. Nessuna voce è
provata su hardware.

La v1.30.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Picture Plot** alla
parità con il capitolo 15 della fx-CG50 ed è **Available**: immagini `.pcpict`
e flipbook `.pcbook` (fino a 30 fotogrammi, PLAY), lista dei file con DETAIL e
MAKE, Plot con i salti 1–9 e un punto per fotogramma, UNDO, EDIT, colori e
forme, Plot List con il tempo T, STORE e RECALL, AXTRANS T-Y/T-X con Switch,
Cutout e P-LINK, REG con le schermate di Statistics, DefG e MODIFY, TRACE,
ZOOM, V-WIN, SKETCH, G-SOLVE, PAN e PICTURE di Graph sopra l'immagine, Fade
I/O, SET UP, file compagno `.pcplot` v2 e sezione `0x0111` v2, PICTPLOT in
MEMORY; `tools/pict_tool.py` converte le fotografie dal PC
([reports/ANALISI_FONTI_v1.30.0.md](reports/ANALISI_FONTI_v1.30.0.md),
[reports/SVILUPPO_v1.30.0.md](reports/SVILUPPO_v1.30.0.md),
[PICTURE_PLOT.md](PICTURE_PLOT.md)). Il **Raspberry Pi Pico 2 W resta
congelato**: immagine della v1.29.0 salvo la versione e la data. Nessuna voce è
provata su hardware.

La v1.29.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Spreadsheet** alla
parità con il capitolo 9 della fx-CG50 ed è **Available**: celle, GRAB, CLIP,
JUMP, SEQ, FILL, SORT, INSERT, DELETE, CLEAR, comandi Cell…, FORMAT, CONDIT,
GRAPH e CALC con le schermate di Statistics, STORE e RECALL, CSV, Auto Save,
striscia, S-SHEET in MEMORY, STORE › S-SHT in Geometry, `.pcsheet` e sezione
`0x0103` versione 2
([reports/ANALISI_FONTI_v1.29.0.md](reports/ANALISI_FONTI_v1.29.0.md),
[reports/SVILUPPO_v1.29.0.md](reports/SVILUPPO_v1.29.0.md),
[SPREADSHEET.md](SPREADSHEET.md)). Il **Raspberry Pi Pico 2 W resta congelato**:
immagine della v1.28.0 salvo la versione e la data. Nessuna voce è provata su
hardware ([HARDWARE_TEST_v1.29.0.md](HARDWARE_TEST_v1.29.0.md)).

La v1.28.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Financial** alla
parità con il capitolo 7 della fx-CG50 ed è **Available**: menu a due
schermate, SET UP (Payment, Date Mode 365/360, Periods/YR., Graph Color),
Simple, Compound, Cash Flow (List n, ▶LIST), Amortization, Conversion,
Cost/Sel/Margin, Days (365/360, d1±D), Depreciation (SL, FP, SYD, DB, TABLE),
Bond (PRC, INT, CST, YLD, MEMO), GRAPH con TRACE e FORMAT, OPTN › FINANCE e
VARS › FINANCE in Run-Matrix, Bond_PRC/Bond_YLD e i comandi di SET UP anche
in Program, striscia di eActivity, FINANCE in MEMORY, `.pcfin` e sezione
`0x010B` versione 2
([reports/ANALISI_FONTI_v1.28.0.md](reports/ANALISI_FONTI_v1.28.0.md),
[reports/SVILUPPO_v1.28.0.md](reports/SVILUPPO_v1.28.0.md),
[FINANCIAL.md](FINANCIAL.md)). Il **Raspberry Pi Pico 2 W resta congelato**:
immagine della v1.27.0 salvo la versione. Nessuna voce è provata su hardware
([HARDWARE_TEST_v1.28.0.md](HARDWARE_TEST_v1.28.0.md)).

La v1.27.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Conic Graphs** alla
parità con la fx-CG50 (5-48/5-49, 5-59…5-61, Modify 5-36…5-38) ed è
**Available**: F1 RECT, F2 POL, F3 PARAM con i 30 modelli, coefficienti con le
condizioni, MODIFY con Step e COPY, FORMAT, TRACE, ZOOM, V-WIN, SKETCH, PAN,
SET UP di Graph, G-SOLVE per tipo della curva anche per le forme polari e
parametriche, strisce di eActivity, CONICS in MEMORY, `.pcconic` e sezione
`0x0108` versione 2
([reports/ANALISI_FONTI_v1.27.0.md](reports/ANALISI_FONTI_v1.27.0.md),
[reports/SVILUPPO_v1.27.0.md](reports/SVILUPPO_v1.27.0.md),
[CONIC_GRAPHS.md](CONIC_GRAPHS.md)). Il **Raspberry Pi Pico 2 W resta
congelato**: immagine della v1.26.0 salvo la versione. Nessuna voce è provata
su hardware ([HARDWARE_TEST_v1.27.0.md](HARDWARE_TEST_v1.27.0.md)).

La v1.26.0, **solo sulla Pimoroni Pico Plus 2 W**, porta **Dyna Graph** alla
parità con le sezioni 5-42…5-44 ed è **Available**: lista delle relazioni
condivisa con Graph (Y=, r=, Param, colori, stili) con la selezione propria,
BUILT-IN, VAR con SEL/SET/SPEED, Stop&Go, Cont e Stop (10 disegni), AC con il
menu della velocità, Locus, Y=Draw Speed, sfondo con Fade I/O, Dynamic Graph
Memory (STORE, RECALL, DYNA MEM in MEMORY), comandi D SelOn/D SelOff/D Var/
LocusOn/…/DrawDyna anche nel CATALOG, striscia di eActivity sul disegno;
`.pcdyna` e sezione `0x0105` versione 2
([reports/ANALISI_FONTI_v1.26.0.md](reports/ANALISI_FONTI_v1.26.0.md),
[reports/SVILUPPO_v1.26.0.md](reports/SVILUPPO_v1.26.0.md),
[DYNA_GRAPH.md](DYNA_GRAPH.md)). Il **Raspberry Pi Pico 2 W resta
congelato**: immagine della v1.25.0 salvo la versione e la data. Nessuna voce
è provata su hardware ([HARDWARE_TEST_v1.26.0.md](HARDWARE_TEST_v1.26.0.md)).

La v1.25.0, **solo sulla Pimoroni Pico Plus 2 W**, porta in **Geometry** la
**geometria analitica del piano** di una scuola superiore: punti notevoli del
triangolo, rette e circonferenze da un dato numerico o da un'equazione
scritta (analizzatore con il motore di calcolo unico), tangenti, due
circonferenze, fasci, **coniche** (cinque costruzioni e l'equazione, elementi
legati, tangenti, intersezioni) e **luoghi** con il riconoscimento della
curva; misure nuove nella casella e schermata **Formule** con i risultati
esatti; `.pcgeo` e sezione `0x0110` versione 3 solo quando serve
([reports/ANALISI_FONTI_v1.25.0.md](reports/ANALISI_FONTI_v1.25.0.md),
[reports/SVILUPPO_v1.25.0.md](reports/SVILUPPO_v1.25.0.md),
[GEOMETRY.md](GEOMETRY.md)). Conic Graphs usa la stessa matematica delle
coniche (`conic_math`) con l'uscita invariata. Il **Raspberry Pi Pico 2 W
resta congelato**: immagine della v1.24.0 salvo la versione e la data. Nessuna
voce è provata su hardware
([HARDWARE_TEST_v1.25.0.md](HARDWARE_TEST_v1.25.0.md)).

La v1.24.0, **solo sulla Pimoroni Pico Plus 2 W**, toglie dal firmware le
**migrazioni della flash interna** (copia dei file del LittleFS della
v1.9.0–v1.22.1, importazione del record della v1.8.0, schermata SYSTEM ›
FLASH) e i soffitti dell'immagine: l'unico limite è il budget del 90 % della
partizione. Chi salta la v1.23.0 vede un avviso **in sola lettura** a ogni
avvio (i file restano intatti per la v1.23.0). **Recursion** arriva alla
parità con le sezioni 5-45…5-49 ed è **Available**
([reports/ANALISI_FONTI_v1.24.0.md](reports/ANALISI_FONTI_v1.24.0.md),
[reports/SVILUPPO_v1.24.0.md](reports/SVILUPPO_v1.24.0.md),
[RECURSION.md](RECURSION.md), [STORAGE.md](STORAGE.md)). Il **Raspberry Pi
Pico 2 W resta congelato**: immagine della v1.23.0 salvo la versione e la
data. Nessuna voce è provata su hardware
([HARDWARE_TEST_v1.24.0.md](HARDWARE_TEST_v1.24.0.md)).

La v1.23.0 mette **tutti i file dell'utente sulla microSD** (Plus) e lascia
alla flash interna solo il record del workspace
([reports/SVILUPPO_v1.23.0.md](reports/SVILUPPO_v1.23.0.md)).

La v1.22.1 integra le funzioni di tre branch mai uniti, **solo sulla Pimoroni
Pico Plus 2 W**: **CONVERSION completo** (77 grandezze, 771 unità con prefissi
SI e IEC, 19 formati, taglie, valute; OPTN › CONVERT e `[da]▶[a]` sulla stessa
tabella), il **catalogo delle costanti** (73 costanti CODATA 2022, SI 2019 e
IAU: parser, OPTN › CONST, Symbols) e **Graph e Table alla parità del capitolo
5** (Dual Screen G+G, Graph to Table, T+G, FORMAT nello SKETCH, suffissi,
immagini a due livelli e cartelle, E1–E6)
([reports/ANALISI_FONTI_v1.22.1.md](reports/ANALISI_FONTI_v1.22.1.md),
[reports/SVILUPPO_v1.22.1.md](reports/SVILUPPO_v1.22.1.md),
[CONVERSION.md](CONVERSION.md), [PHYSICAL_CONSTANTS.md](PHYSICAL_CONSTANTS.md),
[GRAPH_PARITY.md](GRAPH_PARITY.md), [TABLE.md](TABLE.md)). Il **Raspberry Pi
Pico 2 W resta congelato alla v1.16.0**: nessuna funzione nuova; la sua
immagine cresce di 13 556 B per lo spostamento del disegno di Graph e Table in
`graph_view.cpp`, con le schermate del simulatore identiche alla v1.22.0.
Nessuna voce è provata su hardware ([HARDWARE_TEST_v1.22.1.md](HARDWARE_TEST_v1.22.1.md)).

La v1.22.0 porta **Python alla parità del capitolo 17** sulla **Pimoroni Pico
Plus 2 W** (stato **Available**): script `.py` sulla microSD in
`PICOCALC/CODE/PY` con le cartelle e i byte (RUN, OPEN, NEW con i nomi del
manuale, SHELL, DELETE, SEARCH), editor con FILE, SYMBOL, CHAR, A⇔a, COMMAND,
OPERAT, JUMP, SEARCH e il rientro di due spazi, CATALOG per categorie, SHELL
con la storia di 200 righe e gli errori in rosso, MicroPython v1.24.1 a livello
EXTRA_FEATURES (f-string, testo unicode, complessi, `random`), casioplot sulla
tela di 384 × 192 punti, **turtle** e **matplotl**, `import` dalla cartella e
dalle librerie di `PICOCALC/LIB/PY` (due librerie d'esempio)
([reports/ANALISI_FONTI_v1.22.0.md](reports/ANALISI_FONTI_v1.22.0.md),
[reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md),
[PYTHON.md](PYTHON.md)). Il **Raspberry Pi Pico 2 W resta congelato alla
v1.16.0** (immagine identica salvo la stringa della versione). Nessuna voce è
provata su hardware ([HARDWARE_TEST_v1.22.0.md](HARDWARE_TEST_v1.22.0.md)).
La v1.21.0 aggiunge **Java** a Program sulla **Pimoroni Pico Plus 2 W** e
porta Program allo stato **Available**: sottoinsieme di Java 17 interpretato
dal sorgente (`.java` in `PICOCALC/CODE/JAVA`, pacchetti = cartelle, librerie
in `PICOCALC/LIB/JAVA`, tre librerie d'esempio), classi, interfacce, generici
con la cancellazione, record, enum, lambda, eccezioni con le pile del JDK,
la libreria `java.*` più usata, tutte confrontate con javac/java 21 (33
programmi del corpus e 6 tabelle del JDK), e la **tabella del capitolo 8
completa** nei quattro linguaggi: modelli e password a NEW, `*`, RECENT,
file senza nome senza SD, numeri di riga facoltativi, JUMP › MATCH,
sostituzione una per volta, MENU, CHAR, CALLS, SD in sola lettura
([reports/ANALISI_FONTI_v1.21.0.md](reports/ANALISI_FONTI_v1.21.0.md),
[reports/SVILUPPO_v1.21.0.md](reports/SVILUPPO_v1.21.0.md),
[PROGRAM.md](PROGRAM.md)). Il **Raspberry Pi Pico 2 W resta congelato alla
v1.16.0** (immagine identica salvo la stringa della versione). Nessuna voce è
provata su hardware ([HARDWARE_TEST_v1.21.0.md](HARDWARE_TEST_v1.21.0.md)).
La v1.20.0 porta **Program** sulla microSD della **Pimoroni Pico Plus 2 W**:
programmi in **C, C++ e C#** come file sorgente standard in
`PICOCALC/CODE/<LING>` (progetti = cartelle), gestore dei file con le funzioni
del capitolo 8 (NEW, RUN, EDIT, RENAME, COPY, MOVE, DEL, DEL-ALL, SEARCH,
ordinamento, password), editor con numeri di riga, evidenziazione, rientro,
parentesi, trova/sostituisci, undo/redo e file fino a 4 MB a blocchi, DEBUG
passo passo con punti d'interruzione e variabili, un **nucleo
dell'interprete nuovo** (macchina a pila iterativa, GC, eccezioni, librerie
standard) confrontato con gcc, g++ e Mono su 51 programmi, la libreria `fx`
con statistiche, distribuzioni e finanza, e il **gestore delle librerie**
(indice HTTPS, SHA-256, dipendenze semver, installazione atomica). Program
resta **Base** fino a Java (v1.21.0)
([reports/ANALISI_FONTI_v1.20.0.md](reports/ANALISI_FONTI_v1.20.0.md),
[reports/SVILUPPO_v1.20.0.md](reports/SVILUPPO_v1.20.0.md),
[PROGRAM.md](PROGRAM.md), [LIBRARIES.md](LIBRARIES.md)). Il **Raspberry Pi
Pico 2 W resta congelato alla v1.16.0**. Nessuna voce è provata su hardware
([HARDWARE_TEST_v1.20.0.md](HARDWARE_TEST_v1.20.0.md)).
La v1.19.0 porta **Geometry alla parità completa** con il capitolo 14 del
manuale fx-CG50 sulla **Pimoroni Pico Plus 2 W** (stato **Available**): Draw e
Draw Spec, Construct e Transform legati ai genitori (grafo delle dipendenze con
ricalcolo incrementale), casella di misura con blocchi risolti a passi,
misure incollate ed espressioni, FORMAT, Undo/Redo, View, animazioni con
traccia e tabella verso le liste e Statistics, file `.pcgeo` versione 2 con la
lettura della versione 1
([reports/ANALISI_FONTI_v1.19.0.md](reports/ANALISI_FONTI_v1.19.0.md),
[reports/SVILUPPO_v1.19.0.md](reports/SVILUPPO_v1.19.0.md), [GEOMETRY.md](GEOMETRY.md)).
Il **Raspberry Pi Pico 2 W resta congelato alla v1.16.0**. Nessuna voce è
provata su hardware ([HARDWARE_TEST_v1.19.0.md](HARDWARE_TEST_v1.19.0.md)).
La v1.18.0 porta **Statistics alla parità completa** con il capitolo 6 del
manuale fx-CG50 sulla **Pimoroni Pico Plus 2 W** (editor delle liste a tre
pagine con formule e colori, StatGraph1–3 con 20 tipi di grafico, 12
regressioni, TEST, INTR, DIST, VARS › STAT; valori verificati contro
scipy/numpy/statsmodels) e aggiunge **Distribution** (capitolo 18) come
modalità **Base** con il nucleo delle distribuzioni condiviso
([reports/ANALISI_FONTI_v1.18.0.md](reports/ANALISI_FONTI_v1.18.0.md),
[reports/SVILUPPO_v1.18.0.md](reports/SVILUPPO_v1.18.0.md)). Il **Raspberry Pi
Pico 2 W resta congelato alla v1.16.0** (immagine identica salvo la stringa
della versione). Nessuna voce è provata su hardware
([HARDWARE_TEST_v1.18.0.md](HARDWARE_TEST_v1.18.0.md)).
La v1.17.0 è la **base di tutte le modalità**: ogni modalità del registro si
apre, fa il suo lavoro principale, salva e rimette a posto il suo stato ed
esce senza perdite di memoria (`apps_init_test` su tutte le modalità aperte,
due profili). Sulla **Pimoroni Pico Plus 2 W** arrivano dieci modalità nello
stato **Base** del registro (aperte e usabili, parità con la fx-CG50 non
ancora completa; icona con il triangolo ambra): Spreadsheet, Dyna Graph,
Recursion, Conic Graphs, Financial, Program, Link, Geometry, Picture Plot e
Python (MicroPython) (Picture Plot è Available dalla v1.30.0), con il record del workspace **v12**
([reports/ANALISI_FONTI_v1.17.0.md](reports/ANALISI_FONTI_v1.17.0.md),
[reports/SVILUPPO_v1.17.0.md](reports/SVILUPPO_v1.17.0.md)). Il **Raspberry
Pi Pico 2 W resta congelato alla v1.16.0** (stesse modalità, solo correzioni
condivise). Dalla v1.18.0 una modalità per versione arriva alla parità
completa, a partire da Statistics. Nessuna voce è provata su hardware
([HARDWARE_TEST_v1.17.0.md](HARDWARE_TEST_v1.17.0.md)).
La v1.16.0 (milestone M2) porta **eActivity** alla parità con il capitolo 10
del manuale fx-CG50 su **entrambe le schede**: ogni voce della tabella di
parità è presente o è una differenza inevitabile documentata
([reports/ANALISI_FONTI_v1.16.0.md](reports/ANALISI_FONTI_v1.16.0.md),
[reports/SVILUPPO_v1.16.0.md](reports/SVILUPPO_v1.16.0.md)). Con questa
versione il **Raspberry Pi Pico 2 W è congelato**: le versioni successive
aggiungono modalità solo alla Pimoroni Pico Plus 2 W. Nessuna voce è provata
su hardware ([HARDWARE_TEST_v1.16.0.md](HARDWARE_TEST_v1.16.0.md)).
La v1.15.0 mette le **fondamenta comuni** delle modalità mancanti, senza
modalità nuove: modalità e servizi per scheda, record del workspace **v11** a
sezioni, file tipizzati e MEMORY › FILES, guscio comune (TABLE portata sopra),
editor di testo, lavoro a passi interrompibile con AC (3D Graph portato sopra)
e, solo sulla Pimoroni Pico Plus 2 W, grafico 2D a schermo diviso, espressioni
con variabili legate e celle, nucleo dell'interprete dei programmi C/C++/C#
([reports/ANALISI_FONTI_v1.15.0.md](reports/ANALISI_FONTI_v1.15.0.md),
[reports/SVILUPPO_v1.15.0.md](reports/SVILUPPO_v1.15.0.md)). Le modalità
Available restano quelle della v1.14.0 su entrambe le schede. Nessuna voce è
provata su hardware ([HARDWARE_TEST_v1.15.0.md](HARDWARE_TEST_v1.15.0.md)).
La v1.14.0 completa il **3D Graph** alla parità con la fx-CG50 (capitolo 16
del manuale): ogni voce della tabella di parità è presente o è una differenza
inevitabile documentata ([reports/SVILUPPO_v1.14.0.md](reports/SVILUPPO_v1.14.0.md),
[GRAPH3D.md](GRAPH3D.md)); record del workspace v10. Nessuna voce è provata su
hardware ([HARDWARE_TEST_v1.14.0.md](HARDWARE_TEST_v1.14.0.md)).
La v1.13.1 è una versione di correzione della v1.13.0: nessuna funzione
nuova e nessuno stato cambiato; 18 errori corretti, ognuno con un test
([reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md)). Nessuna voce è
provata su hardware ([HARDWARE_TEST_v1.13.1.md](HARDWARE_TEST_v1.13.1.md)).
La v1.13.0 porta Run-Matrix alla parità con la fx-CG50: ogni voce della
tabella di parità è presente o è una differenza inevitabile documentata
([reports/SVILUPPO_v1.13.0.md](reports/SVILUPPO_v1.13.0.md#5-tabella-di-parità-finale)).
La v1.12.0 aggiunge il completamento di **EQUATION** (SIML, POLY e SOLVER come
il capitolo 4 del manuale fx-CG50, VARS › EQUATION, record v8;
[EQUATION.md](EQUATION.md), [reports/SVILUPPO_v1.12.0.md](reports/SVILUPPO_v1.12.0.md)).
La v1.11.0 contiene tutte le funzioni della v1.10.0 più il completamento di
Run-Matrix: List 1–26 con i sottonomi, file CSV di liste e matrici,
schermate MatAns/ListAns, celle esatte e complesse nell'editor MAT/VCT,
modalità Line con INS, ⌟ e risultati scorrevoli, SHIFT+INS, simboli
ingegneristici e display Eng, Simp, Base-N intera e comandi grafici
([reports/SVILUPPO_v1.11.0.md](reports/SVILUPPO_v1.11.0.md)). v1.10.0:
matrici, vettori e liste nel parser, editor MAT/VCT, Math/Line, CLIP,
parentesi colorate, cursore sugli errori
([reports/SVILUPPO_v1.10.0.md](reports/SVILUPPO_v1.10.0.md)). Origine dei
componenti della v1.9.0: [reports/CONSOLIDAMENTO_v1.9.0.md](reports/CONSOLIDAMENTO_v1.9.0.md).

Stati (in italiano tra parentesi):

| Stato | Significato |
|---|---|
| **NOT STARTED** (mancante) | nessun codice |
| **IN PROGRESS** (in sviluppo) | codice parziale o solo modello dati |
| **IMPLEMENTED** (implementata) | codice presente, senza test automatici dedicati |
| **TESTED ON HOST** (testata su host) | test automatici su PC superati (stesso sorgente del firmware) |
| **TESTED ON SIMULATOR** (testata su simulatore) | in più, flusso verificato nel simulatore host con screenshot (`docs/screenshots/`) |
| **TESTED ON HARDWARE** (testata su hardware) | provata sulla PicoCalc fisica |
| **COMPLETE** | testata su hardware e con la funzionalità CG50 corrispondente completa |

Stato del **registro** delle modalità (`AppStatus`, diverso dallo stato di
verifica qui sopra): **Available** = parità con la fx-CG50 raggiunta (secondo
la tabella di parità della sua versione); **Base** (v1.17.0) = la modalità si
apre ed è usabile, con le funzioni principali, ma la parità non è completa
(icona con il triangolo ambra, «EXE: apri (base)»); **Planned** = schermata
«non disponibile»; **External** = richiede hardware esterno (E-CON4).

Nessuna voce è TESTED ON HARDWARE: la PicoCalc fisica non è stata usata (né
con il Pico 2 W né con il Pimoroni Pico Plus 2 W). "TESTED ON HOST" vale per
entrambi i profili di scheda: la suite gira con `FXAI_TEST_BOARD=PICO_PLUS_2W`
e `PICO2W`.
Nessuna voce è COMPLETE e il progetto **non** ha la parità con la fx-CG50.

## Piattaforma e hardware

| Funzione | Stato | Note |
|---|---|---|
| Build UF2 Pimoroni Pico Plus 2 W (RP2350B, `pimoroni_pico_plus2_w_rp2350`) | TESTED ON HOST | build eseguita senza warning nei sorgenti del progetto; controllo della dimensione nella partizione firmware |
| Build UF2 Raspberry Pi Pico 2 W (profilo alternativo) | TESTED ON HOST | build eseguita senza warning; UF2 con nomi distinti per scheda |
| Selezione della scheda (`FXAI_BOARD`), cartelle di build separate, `board_config.hpp` con `static_assert` sui pin e sulle risorse | TESTED ON HOST | `board_profile_test` |
| Driver PSRAM APS6404L (QMI CS1, GPIO47, QPI 75 MHz, self-test all'avvio) | IMPLEMENTED | self-test TESTED ON HOST con modelli di guasto (`psram_selftest_smoke`); driver da collaudare (HW-40…HW-45) |
| Avvio solo in SRAM se la PSRAM manca o fallisce il self-test | TESTED ON HOST | limiti RAM al profilo SRAM, diagnostica e messaggio (`system_diag_test`, `limits_smoke`) |
| Pool SRAM/PSRAM (TLSF), politiche, `operator new` instradato, `std::pmr` | TESTED ON HOST | `mem_pools_smoke` (anche ThreadSanitizer), `mem_new_smoke`, `oom_test` |
| "Memory ERROR" senza crash e senza allocazioni nel percorso dell'errore | TESTED ON HOST | `oom_test` con `operator new` instradato e SRAM limitata |
| Autosalvataggio dopo un "Memory ERROR": modifiche conservate e salvate appena la memoria torna | TESTED ON HOST | `oom_test` (nessun nuovo tasto: il salvataggio riparte da solo e il record contiene la modifica) |
| Limiti persistenti per scheda, limiti RAM dalla memoria presente | TESTED ON HOST | `limits_smoke` |
| Partizioni della flash (firmware, diagnostica, LittleFS, BTstack, workspace); v1.23.0 sulla Plus: firmware fino a 0xEFC000, settore diagnostico prima di BTstack; v1.24.0: nessun soffitto dell'immagine (budget 90 % = 14 141 030 B), nessuna regione scrivibile fuori da record, diagnostica e BTstack | TESTED ON HOST | `board_profile_test`, `check_firmware_size` |
| v1.23.0 (Plus): tutti i file dell'utente sulla microSD, lo stato di lavoro solo nel record (0 operazioni sulla SD per autosalvataggio, apertura delle modalità, cronologia) | TESTED ON HOST | `storage_split_test`, `architecture_test`; da collaudare (HW-374, HW-387, HW-388) |
| v1.23.0 (Plus): copia dei file della flash interna della v1.22.1 sulla microSD (sola lettura, confronto byte per byte, conflitti in `FLASHOLD`, interruzioni, SD assente/piena/protetta) | **tolta nella v1.24.0** (resta nella v1.23.0: da ≤ v1.22.1 si passa prima dalla v1.23.0) | prove della v1.23.0 (HW-372…HW-386) |
| v1.24.0 (Plus): controllo **in sola lettura** del LittleFS della v1.22.1 (superblocco a 0x401000) e del record della v1.8.0 (0x3E0000): avviso a tutto schermo a ogni avvio, flash mai scritta, record non salvato finché c'è un workspace della v1.8.0 da importare; riga INT di DIAG; FLS sempre; `[FLASHOLD]` di eActivity invariato | TESTED ON HOST | `old_flash_test` (flash reale della v1.22.1), `board_profile_test`, `system_diag_test`, `fuzz_oldflash`; screenshot 291–296; da collaudare (HW-392…HW-399) |
| Ultimo settore mai scritto (erratum RP2350-E10) | TESTED ON HOST | `board_profile_test` |
| Capacità reale della flash letta all'avvio (JEDEC ID): regioni oltre il chip disattivate con un UF2 della scheda sbagliata | IMPLEMENTED | decodifica e limiti TESTED ON HOST (`board_profile_test`, `system_diag_test`); lettura sul chip da collaudare (HW-40, HW-49) |
| Scritture flash con buffer di rimbalzo SRAM e verifica QMI M1 | IMPLEMENTED | logica TESTED ON HOST con la PSRAM simulata (`system_diag_test`); da collaudare (HW-45) |
| Stack core 0 da 32 KB con guardia MSPLIM, HardFault con rapporto al riavvio | IMPLEMENTED | da collaudare (HW-42, HW-81) |
| Core 1 (stress dell'allocatore su due core) | IMPLEMENTED | solo diagnostica; da collaudare (HW-44) |
| Driver LCD ST7365P (SPI1, init ufficiale, RGB666) | IMPLEMENTED | da collaudare; opzione RGB565 |
| Aggiornamento parziale LCD (tile 16×16) | TESTED ON HOST | `TileDiff`, test in app_test |
| DMA per il flush LCD | NOT STARTED | non conveniente: il collo di bottiglia è il bus SPI (vedi HARDWARE.md) |
| Tastiera STM32 I2C (FIFO, stati, modificatori) | IMPLEMENTED | decoder TESTED ON HOST; trasporto I2C da collaudare |
| Pressione prolungata / ripetizione | TESTED ON HOST | ripetizione generata dallo STM32, long-press nel decoder |
| Batteria e retroilluminazione | IMPLEMENTED | registri 0x05/0x0A/0x0B |
| Storage flash A/B con CRC | TESTED ON HOST | test di interruzione di alimentazione; driver Pico da collaudare |
| LittleFS sulla flash interna come archivio dei file utente (Pico 2 W; sulla Plus fino alla v1.22.1) | TESTED ON HOST | `internal_fs_test` (anche interruzioni di alimentazione); da collaudare (HW-47, HW-70) |
| Migrazione del workspace v1.8.0 sulla Pico Plus 2 W (fino alla v1.23.0; dalla v1.24.0 solo sul Pico 2 W: la Plus avvisa e lascia l'importazione alla v1.23.0) | TESTED ON HOST | `board_profile_test` con un record generato dai sorgenti v1.8.0 |
| microSD (SPI0 GP16–19, card detect GP22) | IMPLEMENTED | protocollo SD, recupero dopo estrazione/errori e FatFs TESTED ON HOST con scheda simulata (`sd_fatfs_test`); volumi FAT16/FAT32/exFAT verificati con fsck.fat, fsck.exfat e mtools (`sd_interop_test`); bus SPI0 reale da collaudare ([STORAGE.md](STORAGE.md), [HARDWARE_TEST_v1.8.0.md](HARDWARE_TEST_v1.8.0.md)) |
| Diagnostica sul dispositivo (SYSTEM → DIAG: memoria/PSRAM, allocatore su 1 e 2 core, flash↔PSRAM, LCD, microSD, flash interna, tempi GRAPH, log USB) | TESTED ON HOST | `system_diag_test`, `graph_app_test`; serve per il collaudo fisico |
| Wi-Fi CYW43 | IMPLEMENTED | da collaudare |
| HTTPS (lwIP altcp_tls + mbedTLS, verifica obbligatoria) | IMPLEMENTED | parser HTTP TESTED ON HOST |
| Gestione energetica / sospensione | NOT STARTED | |

## Interfaccia

| Funzione | Stato |
|---|---|
| Menu principale a icone (23 modalità sul Pico 2 W, 25 sulla Plus con Distribution dalla v1.18.0 e CAS dalla v1.33.0; accesso diretto 1–9/A–N, O, P; v1.19.0: Geometry senza il segno Base) | TESTED ON SIMULATOR (accesso diretto verificato da architecture_test; screenshot 172 rigenerato) |
| Segno delle modalità Base (triangolo ambra sull'icona, «EXE: apri (base)»; solo Pimoroni Pico Plus 2 W) | TESTED ON SIMULATOR (v1.17.0, screenshot 128) |
| Inizializzazione di ogni modalità aperta: avvio a freddo, dopo SYSTEM › RESET, record v11 valido/corrotto/troncato, solo SRAM, memoria quasi esaurita (Memory ERROR senza crash), microSD assente/presente; barra F1–F6, uscita con MENU e dalle strisce, nessuna perdita dell'allocatore, stato dopo uscita, rientro e riavvio | TESTED ON HOST (v1.17.0, `apps_init_test`, due profili) |
| Registro delle modalità (stato, servizi, dati, collegamenti) e test di architettura | TESTED ON HOST |
| Barra di stato (angolo, display, complessi, Frac Result, batteria, Wi-Fi, SHIFT) | TESTED ON SIMULATOR |
| Tasti funzione F1–F6 stile CG50, SHIFT one-shot | TESTED ON HOST |
| Finestre di errore stile CG50 (Math/Syntax/Non-Real ERROR) | TESTED ON HOST |
| Menu popup, form, liste di risultati, griglie di celle | TESTED ON HOST |
| Font Unifont 8×16 e Spleen 6×12 (greco, simboli matematici; ⌟ disegnato dal progetto, v1.11.0) | TESTED ON HOST |
| Animazioni di transizione | IN PROGRESS (primitiva `ui::Animation`, non usata nelle schermate) |
| Simulatore host con screenshot PNG | TESTED ON HOST |

## Editor Natural V.P.A.M. e renderer 2D

| Funzione | Stato |
|---|---|
| Frazioni, radici quadrate e n-esime, potenze, indici, parentesi | TESTED ON HOST |
| \|x\|, logₐb, eˣ, 10ˣ, x², x⁻¹ | TESTED ON HOST |
| ∫ dx, d/dx, Σ, Π come modelli 2D | TESTED ON HOST |
| Navigazione dentro/fuori dai modelli, su/giù tra campi | TESTED ON HOST |
| Parole atomiche (sin, π, θ, Ans) | TESTED ON HOST |
| Undo / redo, copia / incolla (Ctrl+Z/Y/C/V) | TESTED ON HOST |
| Frazione mista `□ □/□`, radice con indice modificabile, periodo (linea sopra le cifre) | TESTED ON SIMULATOR |
| Selezione parziale con il cursore (CLIP: SHIFT 8, COPY, CUT, SHIFT 9 PASTE; parentesi sempre bilanciate) | TESTED ON SIMULATOR (v1.10.0) |
| Scorrimento orizzontale dell'input | TESTED ON HOST |
| Matrici/vettori come modelli 2D modificabili (MATH › MAT/VCT, fino a 6×6) | TESTED ON SIMULATOR (v1.10.0) |
| Modalità di input/output Math e Line (SET UP › Input/Output, persistente) | TESTED ON SIMULATOR (v1.10.0) |
| Parentesi colorate per livello (blu, rosso, verde, magenta, nero) | TESTED ON SIMULATOR (v1.10.0; contrasto verificato sul PC, colori sul pannello reale non provati) |
| Cursore ed evidenziazione sulla causa di un errore | TESTED ON SIMULATOR (v1.10.0) |
| Sovrascrittura (INS) in modalità Line, SHIFT+INS (argomento di un modello) | TESTED ON SIMULATOR (v1.11.0) |
| Frazioni ⌟ in modalità Line (input e risultati) | TESTED ON SIMULATOR (v1.11.0) |
| Risultati più lunghi della riga scorrevoli (←/→ sulla riga selezionata) | TESTED ON SIMULATOR (v1.11.0) |

## Motore matematico

| Funzione | Stato |
|---|---|
| Aritmetica, priorità Casio (moltiplicazione implicita prioritaria) | TESTED ON HOST |
| Funzioni prefisse senza parentesi (sin 2x) | TESTED ON HOST |
| Trigonometriche, inverse, iperboliche e inverse; Deg/Rad/Gra | TESTED ON HOST |
| Valori esatti a multipli di 90°/100 gon | TESTED ON HOST |
| ln, log, log₂, logₐb, exp, radici, potenze razionali di negativi | TESTED ON HOST |
| n!, nCr, nPr (senza overflow), gcd, lcm, mod, int, intg, frac, round | TESTED ON HOST |
| rand(), randint() | TESTED ON HOST |
| Variabili A–Z, Ans, PreAns, memorizzazione con →, anche →A~F | TESTED ON HOST |
| Forma esatta conservata in Ans/PreAns/A–Z | TESTED ON HOST |
| Variabili di altre modalità via workspace (VARS: V-WIN, TABLE) | TESTED ON SIMULATOR |
| Costanti matematiche e fisiche | TESTED ON HOST |
| Numeri complessi nel parser (a+bi, r∠θ, arg, conj, re, im) | TESTED ON HOST |
| Formati Norm1/Norm2/Fix/Sci/Eng (10 cifre; Eng con i simboli f…T dalla v1.11.0, P ed E dalla v1.13.0) | TESTED ON SIMULATOR |
| Aritmetica esatta: razionali, radicali a√b/c (≤ 2 termini), multipli di π | TESTED ON HOST |
| Valutazione esatta sullo stesso AST (trigonometria ai multipli di 30°/45°, radici, log esatti, n!, nCr…) | TESTED ON HOST |
| S⇔D con valore interno preservato; regole di visualizzazione CG50 (10 caratteri, limiti radicali e π) | TESTED ON SIMULATOR |
| Frac Result d/c ↔ ab/c (impostazione e per risultato) | TESTED ON SIMULATOR |
| Numeri periodici: vista del periodo e input periodico | TESTED ON SIMULATOR |
| Arrotondamento di visualizzazione come la calcolatrice (mantissa 15 cifre, per eccesso a metà) | TESTED ON HOST |
| Operatori relazionali e logici (= ≠ < > ≤ ≥, And, Or, Xor, Not) | TESTED ON HOST |
| Int÷, Rmdr, MOD_Exp, RndFix, RanNorm#, RanBin# | TESTED ON HOST |
| Simboli ingegneristici in input (m µ n p f k M G T, OPTN › ESYM; P ed E dalla v1.13.0) | TESTED ON SIMULATOR (v1.11.0) |
| CALC: Solve con limiti ed equazione, SolveN, FMin, FMax, Σ/Π con variabile e passo, ∫ con tolleranza, d²/dx² (anche modello), funzioni vietate negli argomenti | TESTED ON SIMULATOR (v1.13.0) |
| PROB: Ran# n, RanInt#/RanNorm#/RanBin# con n, RanList#, RanSamp#, P( Q( R( t( | TESTED ON HOST (v1.13.0) |
| NUMERIC Rnd; ANGLE ʳ ᵍ ° ′ ″; Pol/Rec in List Ans; COMPLEX ∠, ►r∠θ, ►a+bi | TESTED ON HOST (v1.13.0) |
| STAT in Run-Matrix: x̂ ŷ, 24 distribuzioni, S-Dev, Var, Mean/Median con frequenze, Min/Max di due liste | TESTED ON SIMULATOR (v1.13.0) |
| TVM (22 funzioni) e CONVERT (103 unità) | TESTED ON SIMULATOR (v1.13.0) |
| ENG / ENG←, overflow ≥ 10¹⁰⁰ | TESTED ON SIMULATOR (v1.13.0) |
| Simplify Manual con la regola del m.c.m. per tutte le operazioni tra frazioni | TESTED ON HOST (v1.13.0) |
| Base-N: Bin a 16 bit, variabili A–F in Hex, liste e matrici nella base | TESTED ON HOST (v1.13.0) |
| ▶Simp con e senza fattore (F=n), Simplify Auto/Manual | TESTED ON SIMULATOR (v1.11.0) |
| Simboli P, E e conversioni ►ENG/►ENG← | TESTED ON SIMULATOR (v1.13.0; voce corretta nel recap della v1.14.0, vedi «ENG / ENG←» sopra) |
| Base-N (letterali 0x/0b/0o, visualizzazione Hex/Bin/Oct) | TESTED ON HOST |
| Modalità Base-N intera (Mode Dec/Hex/Bin/Oct, 32 bit in complemento a due) con And, Or, Xor, Xnor, Not, Neg e prefissi d h b o | TESTED ON SIMULATOR (v1.11.0) |
| Sessagesimale (dms, °, visualizzazione DMS) | TESTED ON HOST |
| Pol / Rec | TESTED ON HOST |
| Integrali (Gauss-Kronrod adattivo), derivate (Ridders), d²/dx² | TESTED ON HOST |
| Σ, Π, SOLVE nel parser | TESTED ON HOST |
| Derivate/integrali simbolici, limiti | NOT STARTED |
| Matrici: somma, prodotto, det, inversa, trasposta, traccia, RREF, sistemi (API C++) | TESTED ON HOST |
| Matrici come valori nel parser: + − × ^, inversa, Det, Trn, Identity, Dim, Augment, Fill, Ref, Rref, Mat→List, List→Mat, Norm, elementi `Mat A[r,c]`, forme esatte, complessi | TESTED ON HOST (v1.10.0) |
| Vettori come valori nel parser: DotP, CrossP, Angle, UnitV, Norm, `Vct A[n]` | TESTED ON HOST (v1.10.0) |
| Liste come valori nel parser: aritmetica elemento per elemento, Sum, Prod, Min, Max, Mean, Median, Cuml, Percent, ΔList, SortA/D, Seq, Augment, `List 1[n]` | TESTED ON HOST (v1.10.0; List 1–26 dalla v1.11.0) |
| Forme esatte conservate nelle memorie Mat/Vct (fino a 64 elementi nella v1.11.0; dalla v1.13.0 senza limite per memoria, budget della scheda, celle decimali conservate) | TESTED ON HOST (v1.13.0) |
| Errori Dimension ERROR / Type ERROR con posizione | TESTED ON HOST (v1.10.0) |
| Vettori: somma, prodotto scalare/vettoriale, norma, angolo (API C++) | TESTED ON HOST |
| Conversioni metriche (10 grandezze, prefissi SI; Pico 2 W) | TESTED ON HOST |
| Plus (v1.22.1): unica tabella delle unità (77 categorie, 771 unità, prefissi SI/IEC, lineari, affini, inverse, funzioni; fattori esatti e fonti), conversioni esatte, 19 conversioni di formato | TESTED ON HOST | `conversion_v114_test` (5 636 controlli), `fuzz_conversion`; [CONVERSION.md](CONVERSION.md) generato dal test |
| Plus (v1.22.1): catalogo delle costanti (73, CODATA 2022, SI 2019, IAU) per parser, glifi, CONST, SYMBOLS e unità; nomi della v1.13 invariati | TESTED ON HOST | `physical_constants_test` (9 688 controlli); [PHYSICAL_CONSTANTS.md](PHYSICAL_CONSTANTS.md) |
| Limiti di lunghezza/annidamento e budget di stack ("Stack ERROR", "Memory ERROR") | TESTED ON HOST (budget del firmware verificato solo con `-fstack-usage`) |

## Modalità

| Modalità | Stato | Note |
|---|---|---|
| Run-Matrix | TESTED ON SIMULATOR | forme esatte, S⇔D, frazioni miste, periodo, cronologia modificabile con ricalcolo, OPTN, VARS, Base-N, DMS (dettagli in RUN_MATRIX.md) |
| Run-Matrix: cronologia modificabile sul posto con ricalcolo delle righe successive | TESTED ON SIMULATOR | |
| Run-Matrix: matrici/vettori/liste (MAT/VCT/List) e memorie MatAns/VctAns/ListAns | TESTED ON SIMULATOR | v1.10.0, [RUN_MATRIX.md](RUN_MATRIX.md#matrici-vettori-e-liste-v1100) |
| Run-Matrix: editor MAT/VCT (DIM, celle, ROW-OP, ROW, COLUMN, DELETE, DEL-ALL, M⇔V) | TESTED ON SIMULATOR | v1.10.0; dalla v1.11.0 celle con espressioni esatte e complesse, colonne scorrevoli con la cella corrente, CSV LOAD/SAVE·AS |
| Run-Matrix: schermate MatAns / VctAns / ListAns oltre 6×6 o 20 elementi | TESTED ON SIMULATOR | v1.11.0 |
| Run-Matrix: comandi grafici (Cls, ViewWindow, Graph Y=/r=/X=/(X,Y)=, Plot…, Line, F-Line, Circle, Vertical, Horizontal, Text, Pxl…, Tangent, Normal, Inverse) disegnati da GRAPH | TESTED ON SIMULATOR | v1.11.0 |
| Run-Matrix: PxlTest(, Graph Y>/Y</Y≥/Y≤ e X…, G∫dx, Sketch…, StoPict/RclPict/BG-Pict/RclCapt, DrawGraph, DrawStat, DrawDyna, DrawR, DrawWeb, DrawFTG, G-SelOn/Off; grafici dei comandi nei `.pcgraph` | TESTED ON SIMULATOR | v1.13.0 |
| Run-Matrix: istruzioni multiple `:` e `◢`, Str 1–20, function memory f1–f20, r e θ, variabili di sistema assegnabili | TESTED ON HOST | v1.13.0 |
| Run-Matrix: List "nome", List File 1–6, Sub Name, n→Dim List, Fill sulle memorie, Swap/\*Row/\*Row+/Row+ | TESTED ON HOST | v1.13.0 |
| Run-Matrix: OPTN nell'ordine della fx-CG50, VARS completo (FACTOR, STAT, GRAPH, DYNA, TABLE Result, RECURSION, EQUATION, TVM, Str), CATALOG (SHIFT 4), CAPTURE (SHIFT 7) | TESTED ON SIMULATOR | v1.12.0 |
| Editor: round-trip testo ↔ albero esatto (corpus), parentesi implicite delle frazioni, testo Line minimo | TESTED ON HOST | v1.13.0 |
| Statistics | TESTED ON SIMULATOR | **v1.18.0: parità completa con il capitolo 6 sulla Pimoroni Pico Plus 2 W** (righe sotto, [STATISTICS.md](STATISTICS.md)); sul Pico 2 W congelato la v1.16.0: List 1–26 con sottonomi (v1.11.0), SET XList/YList, CSV LOAD/SAVE·AS, 1/2-Var, 9 regressioni, grafici, DIST, test Z/t, intervalli |
| Liste: file CSV su microSD e flash interna (separatore e decimale configurabili, scrittura atomica) | TESTED ON HOST | v1.11.0, anche con interruzione di alimentazione sulla flash interna |
| Liste: List File 1–6 e riferimento per sottonome (`List "QTY"`) | TESTED ON HOST | v1.13.0 (vedi le righe di Run-Matrix; voce corretta nel recap della v1.14.0) |
| Statistics (Plus): editor a tre pagine (GRAPH CALC TEST INTR DIST / SRT-A SRT-D DEL DEL-ALL INS / ADD JUMP COLOR FILE CSV), SRT-A/SRT-D su più liste, colori delle liste, formule nella testa con ricalcolo e Circular ERROR, List File dall'editor | TESTED ON SIMULATOR | v1.18.0, `statistics_flow_test` E01–E13; screenshot 148–150 |
| Statistics (Plus): StatGraph1–3 (SET con DefG, SELECT), Scatter, xyLine, NPPlot, Histogram e Broken con Start/Width, MedBox con outlier, N-Dist, Pie con % Sto List, Bar (3 liste, Length/Horiz), 11 regressioni come tipo; marcatori, Graph Color, Color Link; Stat Wind Auto/Manual, TRACE, V-Window, CALC dal grafico | TESTED ON SIMULATOR | v1.18.0, G01–G19; screenshot 151–159 |
| Statistics (Plus): CALC 1-VAR e 2-VAR con frequenze e Q1Q3 Type Std/OnData; 12 regressioni (ax+b, a+bx, Med-Med, X²–X⁴, Log, ae^bx, ab^x, Power, **Sin**, **Logistic**) con r, r², MSe del manuale, residui (Resid List), COPY in Yn, DRAW; Sin e Logistic in step::Task con AC | TESTED ON SIMULATOR | v1.18.0, valori contro scipy/numpy (`statistics_test`, `tools/stat_reference.py`); C01–C05, R01–R18; screenshot 160–162 |
| Statistics (Plus): TEST Z (1-S, 2-S, 1-P, 2-P), t (1-S, 2-S con Pooled, LinearReg), χ² GOF (CNTRB) e 2-way (Mat attesa), 2-Sample F, ANOVA a una e due vie (step::Task, grafico d'interazione); List/Var, Save Res, DRAW con l'area | TESTED ON SIMULATOR | v1.18.0, contro scipy/statsmodels; T01–T14; screenshot 163–167 |
| Statistics (Plus): INTR Z (1-S, 2-S, 1-P, 2-P) e t (1-S, 2-S con Pooled) | TESTED ON SIMULATOR | v1.18.0, I01–I06; screenshot 168 |
| Statistics (Plus): DIST con le 24 funzioni (PD, CD, inverse di Normale, t, χ², F, Binomiale, Poisson, Geometrica, Ipergeometrica), List/Var, Ans e ListAns, Save Res, DRAW; inverse e liste in step::Task con AC | TESTED ON SIMULATOR | v1.18.0, D01–D12; nucleo `dist_core` condiviso con Distribution; screenshot 169–170 |
| Statistics (Plus): SET UP (Stat Wind, Resid List, Q1Q3 Type, List File, Sub Name, Angle, Display); sezione `0x0101` del record v12 (StatGraph, SET, colori, formule, risultati) isolata se danneggiata | TESTED ON HOST | v1.18.0, U01–U02; screenshot 171 |
| VARS › STAT (Plus): X, Y, GRAPH, PTS, INPUT, TEST, INTR, DIST con i valori dell'ultimo calcolo; x̂( e ŷ( per i 12 tipi | TESTED ON SIMULATOR | v1.18.0, A01–A02, R17; screenshot 84 rigenerato |
| Graph: 20 funzioni Y=, r=, Param, X=, 8 disequazioni, intervalli, sovrapposizioni, liste, funzioni composte | TESTED ON SIMULATOR | matrice completa in [GRAPH_PARITY.md](GRAPH_PARITY.md) |
| Graph: TRACE, ZOOM (13 voci), V-Window e memorie, SKETCH (12 voci), G-SOLVE (ROOT…∫dx MIXED), Modify, memorie grafiche, PICT, sfondo | TESTED ON SIMULATOR / TESTED ON HOST | voce per voce in GRAPH_PARITY.md |
| Graph: progetti `.pcgraph` su microSD (NEW/OPEN/SAVE/SAVE AS/RENAME/DELETE) | TESTED ON SIMULATOR | scheda simulata; formato in [PCGRAPH_FORMAT.md](PCGRAPH_FORMAT.md) |
| Graph: budget dei punti 40 000/400 000 con la PSRAM (6000/24 000 senza) | TESTED ON HOST | `graphics_memory_test`: 20 parametriche dense complete con la PSRAM, troncate senza |
| Graph: layer statici in PSRAM durante TRACE/puntatore | TESTED ON HOST | immagine identica al pixel a un ridisegno completo (`graphics_memory_test`) |
| Graph: Dual Screen G+G/GtoT, Graph to Table | TESTED ON SIMULATOR | **v1.22.1, solo Plus**: `graph_v118_test`, screenshot 271–277; Pico 2 W: non presente (congelato) |
| Graph (Plus, v1.22.1): FORMAT durante lo SKETCH, suffissi ° ʳ ᵍ negli editor, coordinate accanto al puntatore, tasto della variabile, AC torna alla lista, immagini `.pcpict` v2 a due livelli, cartelle sotto `PICOCALC/PICT`, cursore del Fade I/O, `Graph Y=sin`, correzioni E1–E5 | TESTED ON SIMULATOR | `graph_v118_test`, screenshot 278–281; [GRAPH_PARITY.md](GRAPH_PARITY.md) |
| Graph: disegno dei comandi grafici di Run-Matrix (EXIT torna a Run-Matrix) | TESTED ON SIMULATOR | v1.11.0 |
| Grafici impliciti (f(x,y)=0) | NOT STARTED | non presenti nella modalità Graph della CG50 (Conic Graphs) |
| Table: lista delle relazioni, Y=/r=/Param, SET, Variable Range/List, derivate, celle di 6 caratteri | TESTED ON SIMULATOR | [TABLE.md](TABLE.md), screenshot 32, 35–37 |
| Table: EDIT, ROW DELETE/INSERT/ADD, DELETE, LISTMEM, GPH-CON/GPH-PLT dalle righe | TESTED ON HOST | `table_test` |
| Table: Dual Screen T+G | TESTED ON SIMULATOR | **v1.22.1, solo Plus**: `table_v118_test`, screenshot 282–283 |
| Table (Plus, v1.22.1): STYLE = stile della linea e OPTN › FORMAT (E6), OPTN › ANGLE, TRACE sulle righe della tabella (E4), AC dopo GPH-CON | TESTED ON HOST | `table_v118_test`, `table_test` |
| Equation: schermate e tasti del manuale (Select Type, Number of Unknowns/Degree, SOLVE DELETE CLEAR EDIT, REPEAT, EXE/EXIT) | TESTED ON SIMULATOR | v1.12.0; screenshot 08, 62–76 (`tests/sim/equation.txt`) |
| Equation: coefficienti come espressioni esatte e complesse, editor Math/Line, EDIT | TESTED ON SIMULATOR | v1.12.0 |
| Equation SIML 2–6: soluzioni esatte/decimali, No Solution, Infinitely Many Solutions con la formula, complessi, S⇔D | TESTED ON SIMULATOR | v1.12.0 (`equation_v112_test`) |
| Equation POLY 2–6: radici esatte, ordine del manuale, ×k, Complex Mode Real/a+bi/r∠θ, Underflow / Ma ERROR | TESTED ON SIMULATOR | v1.12.0 |
| Equation SOLVER: qualsiasi variabile, tabella, Lower/Upper, Lft/Rgt, RECALL/DELETE, Retry, No Variable, Can't Solve!, Time Out | TESTED ON SIMULATOR | v1.12.0 |
| VARS › EQUATION in Run-Matrix (SimRes, SimCoef, PlyRes, PlyCoef → MatAns) | TESTED ON SIMULATOR | v1.12.0 |
| SET UP aperto da una modalità: EXIT torna alla modalità | TESTED ON HOST | v1.12.0 |
| Disequazioni polinomiali 1–6 (estensione, F4 INEQ) | TESTED ON SIMULATOR | |
| Sistemi di disequazioni (interfaccia) | NOT STARTED | estensione non presente sulla fx-CG50; API `solveInequalitySystem` (grado ≤ 2) TESTED ON HOST |
| System / Set Up | TESTED ON HOST | |
| Memory | TESTED ON HOST | |
| Conversion | TESTED ON SIMULATOR | **v1.22.1, Plus**: convertitore completo (categorie raggruppate, ricerca, SWAP, ALL, PREFIX, COPY, preferiti e recenti nella sezione `0x0113`, valute), `apps_flow_test`, screenshot 256–264; Pico 2 W: 10 grandezze (v1.16.0) |
| AI Chat (Claude / ChatGPT) | TESTED ON HOST | con trasporto simulato; rete reale da collaudare |
| Symbols (guida) | TESTED ON SIMULATOR | **v1.22.1, Plus**: 7 pagine COSTANTI con scorrimento, screenshot 268–270; Run-Matrix OPTN › CONST a due livelli, screenshot 265–267 |
| eActivity (v1.16.0, entrambe le schede): elenco dei file con cartelle (3 livelli), OPEN, NEW, DELETE («Delete eActivity?»), SEARCH («Not Found»), MEMO (JUMP, EDIT, DETAIL, DELETE, DEL-ALL, «No MEMO») | TESTED ON SIMULATOR | `eactivity_test` (due profili); screenshot 108, 109, 126, 127 |
| eActivity: righe di testo (255 byte, a capo sulle parole, EXE a capo, AC sulla riga visualizzata, A⇔a, CHAR), espressioni Math nel testo (MATH, modelli, ← → dentro e fuori), TEXT ⇔ CALC | TESTED ON SIMULATOR | screenshot 110, 111, 120 |
| eActivity: righe di calcolo con il nucleo di Run-Matrix (forme esatte, S⇔D da OPTN, scorrimento), ricalcolo delle righe seguenti fino alla riga di stop a passi con AC → Break | TESTED ON SIMULATOR | screenshot 112; `fuzz_eactivity` |
| eActivity: INSERT (TEXT, CALC, STOP, PICTURE), DEL-LINE con conferma, JUMP (TOP, BOTTOM, PageUp, PageDown), SHIFT ↑/↓, barra di scorrimento | TESTED ON HOST | `eactivity_test` |
| eActivity: COLOR › MARKER e › CHAR (SET, EXIT, più righe, non sul risultato); MEMO (INSERT con colore, finestra di 255 byte, icona, Catalog, VIEW, DETAIL, DELETE, «Only one memo allowed per line.») | TESTED ON SIMULATOR | screenshot 113, 114, 124 |
| eActivity: immagini `.pcpict` di PICT e CAPT (selezione con bordo rosso, FORMAT con Line Style/Line Color/Clear, DELETE, «Image wrong size for insertion.») | TESTED ON SIMULATOR | screenshot 122, 123; differenza D1 |
| eActivity: strisce (24 tipi, titolo di 16 caratteri, dati propri indipendenti dal menu principale, barra di stato azzurra, SHIFT ' e MENU tornano, SHIFT , cambia applicazione, FILE › SIZE, tipi non disponibili conservati); RUN, Graph, Graph Editor, Table Editor, Stat Graph, List Editor, Solver, Matrix/Vector Editor, Simul/Poly Equation, 3D Graph/3D Graph Editor, Notes | TESTED ON SIMULATOR | screenshot 115–119; Conics, Recur, Dynamic, Financial, SpreadSheet, Geometry, Picture Plot arrivano sulla Plus con le loro modalità; E-CON External |
| eActivity: memorie Mat/Vct/List separate per file ('MAT/VCT, 'LIST), SAVE, SAVE·AS con sovrascrittura, OPT, CAPACITY, «Salvare il file?» Sì/No/AC, limite del documento 24 KB (Pico 2 W) / 256 KB (Plus) con «Memory ERROR» senza perdita | TESTED ON SIMULATOR | screenshot 121, 125; `eactivity_test` |
| 3D Graph (v1.14.0): lista con SELECT/DELETE/TYPE/3D-GMEM/DRAW e FORMAT (Line/Area Color); modelli Line (EXPRESS, VECTOR, P&V, POINTS), Plane (EXPRESS, VECTOR, POINTS), Sphere (FACTOR, EXPAND), Cylinder, Cone con le condizioni «Invalid Setting»; Z=, Param (S, T), Rot X, Rot Y | TESTED ON SIMULATOR | `graph3d_v114_test`, `graph3d_test` (due profili); screenshot 88–96, 100, 103–104 |
| 3D Graph: V-Window (X/Y/Z, Xgrid/Ygrid, S/T, θ/φ, INITIAL, 3D-VMEM, Out of Domain / Invalid Setting), Setup (Axes, Box, Label, Plot/LineCol, tasti • e ,) | TESTED ON SIMULATOR | `graph3d_v114_test`; screenshot 99, 101, 102 |
| 3D Graph: rotazione con i tasti e ROTATE (due giri, AC), ZOOM IN/OUT/VIEW-X/Y/Z/ORIGINAL, SKETCH, PICTURE, CAPTURE, TRACE (Next/Back, coordinate), G-Solve CROSS / INTSECT / RELATION (NOT FOUND, INFINITE) | TESTED ON SIMULATOR | `graph3d_v114_test` (geometria analitica e modalità); screenshot 93–98 |
| 3D Graph: z-buffer condiviso in PSRAM (pittore senza PSRAM), taglio esatto al box, calcolo progressivo con AC, Memory ERROR senza memoria trattenuta, cache dell'immagine per TRACE | TESTED ON SIMULATOR | `graph3d_v114_test`, `graph3d_test`, `oom_test`, `limits_smoke`; fuzzing `tools/fuzz/fuzz_graph3d.cpp` |
| Spreadsheet (v1.29.0, **Available**, solo Plus): costanti, testi e formule, errori, casella di modifica, menu del manuale, GRAB, CLIP, righe, colonne e foglio interi, JUMP (SS-01…SS-32) | TESTED ON SIMULATOR | `spreadsheet_test` (riferimento Python `tests/spreadsheet_reference.py`), `spreadsheet_flow_test`; screenshot 129, 130, 399–405; [SPREADSHEET.md](SPREADSHEET.md) |
| Spreadsheet: file con Auto Save (SD assente, piena, protetta, estratta, file diverso), NEW, OPEN, DELETE, SAVE·AS, RECALCS, ricalcolo a passi con AC, Circular ERROR, CSV (SS-33…SS-55, SS-134…SS-136, SS-138) | TESTED ON SIMULATOR | `spreadsheet_flow_test`, `spreadsheet_test`, `lists_csv_test`, `fuzz_sheetui`; screenshot 414–417, 433, 434 |
| Spreadsheet: COPY, CUT, PASTE, SEQ, FILL, SORT, INSERT, DELETE, CLEAR con i riferimenti aggiornati (R1–R8), comandi CellIf…CellProd (SS-56…SS-88) | TESTED ON SIMULATOR | `spreadsheet_test` (riferimento Python), `spreadsheet_flow_test`, `fuzz_sheet`; screenshot 406, 407, 411 |
| Spreadsheet: FORMAT, formattazione condizionale, GRAPH e CALC con Color Link, STORE, RECALL, SET UP (SS-89…SS-126, SS-137) | TESTED ON SIMULATOR | `spreadsheet_test`, `spreadsheet_flow_test`; screenshot 408–410, 412, 413, 418–431 |
| Spreadsheet: striscia, S-SHEET in MEMORY, STORE › S-SHT di Geometry, `.pcsheet` e sezione `0x0103` v2 con la v1 letta, registro (SS-127…SS-133) | TESTED ON SIMULATOR | `spreadsheet_flow_test`, `spreadsheet_test`, `geometry_flow_test`, `architecture_test`; fuzzing `fuzz_sheet`, `fuzz_modes`, `fuzz_workspace`, `fuzz_typedfile`; screenshot 432 |
| Dyna Graph (v1.26.0, **Available**, solo Plus): lista Y1–Y20 condivisa con Graph (Y=, r=, Param, FORMAT colore e stile) con la selezione propria (SELECT, «Invalid graph type», «No item is selected», «Too Many Functions»), DELETE, TYPE, scrittura, BUILT-IN (7 tipi), RECALL (DG-01…DG-08) | TESTED ON SIMULATOR | `dyna_test`, `dyna_flow_test`; screenshot 131, 340, 341, 350; [DYNA_GRAPH.md](DYNA_GRAPH.md) |
| Dyna Graph: VAR con i coefficienti (variabili A–Z), SEL della Dynamic Var, «No Variable», SET Start/End/Pitch (Argument ERROR, Range ERROR oltre 100 grafici), SPEED Stop&Go/Slow/Normal/Fast con pause 600/300/150 ms (DG-09…DG-15) | TESTED ON SIMULATOR | `dyna_test` (riferimento Python `tests/dyna_reference.py`), `dyna_flow_test`; screenshot 342–344 |
| Dyna Graph: DYNA a passi con la cache dei grafici, Cont, Stop (10 disegni), Stop&Go (EXE, → + ← −), AC = Break e menu della velocità, EXIT, valore e funzione sullo schermo, colore e stile della riga, r= e Param su Tθ, coefficiente legato solo nel calcolo, punti non definiti (DG-16…DG-27) | TESTED ON SIMULATOR | `dyna_test`, `dyna_flow_test` (con il tempo del fotogramma); screenshot 132, 345, 346 |
| Dyna Graph: SET UP (Dynamic Type, Locus, Y=Draw Speed e le voci di Graph), Locus, Y=Draw Speed High, V-Window di Graph (INITIAL, TRIG, STANDRD), sfondo e Fade I/O (DG-28…DG-32) | TESTED ON SIMULATOR | `dyna_test`, `dyna_flow_test`; screenshot 348, 349 |
| Dyna Graph: Dynamic Graph Memory (STORE con conferma, RECALL, DYNA MEM in MEMORY), VARS › DYNA, comandi D SelOn/D SelOff/D Var/Y=Type/r=Type/ParamType/LocusOn/LocusOff/Y=DrawSpeedNorm/High/DrawDyna (Run-Matrix, programmi, CATALOG), striscia di eActivity, `.pcdyna` e sezione `0x0105` v2 con la lettura della v1 (DG-33…DG-40) | TESTED ON SIMULATOR | `dyna_test`, `dyna_flow_test`, `base_flow_test`, `workspace_v117_test`; fuzzing `fuzz_dyna`, `fuzz_modes`, `fuzz_workspace`; screenshot 347, 351–353 |
| Recursion (v1.24.0, **Available**, solo Plus): tipi an = f(n), an+1, an+2 con tre successioni an, bn, cn e le formule di ogni tipo; n.an··; SEL+S (SELECT, STYLE, COLOR); DELETE; Syntax ERROR per i termini non ammessi (RC-01…RC-08) | TESTED ON SIMULATOR | `recursion_test`, `recursion_flow_test`; screenshot 297–299, 313, 315; [RECURSION.md](RECURSION.md) |
| Recursion: SET (Start < End ≤ 999, origine a0/a1, termini iniziali, anStr…cnStr), SET UP (ΣDisplay, Dual Screen, Draw Type), tabella a passi con le colonne Σ, AC = Break, cursore, FORMULA, DEL (RC-09…RC-16) | TESTED ON SIMULATOR | `recursion_test` (riferimento Python, 20 casi), `recursion_flow_test`; screenshot 133, 134, 300–302, 314, 316 |
| Recursion: GPH-CON, GPH-PLT (an / Σan), PHASE con due e tre successioni e le somme, TRACE, ZOOM (BOX, FACTOR, IN, OUT, AUTO, ORIG, + −), V-WIN, SKETCH, pan, G⇔T, Dual Screen T+G; G-Solve assente come nel manuale (RC-17…RC-19, RC-24…RC-32) | TESTED ON SIMULATOR | `recursion_flow_test`; screenshot 303–305, 308–310 |
| Recursion: WEB-GPH a linee con EXE e il giudizio converge / diverge / ciclo / indeterminato (estensione, stesso algoritmo nel riferimento Python) (RC-20…RC-23) | TESTED ON SIMULATOR | `recursion_test` (12 ragnatele), `recursion_flow_test`, `fuzz_recursion`; screenshot 135, 306, 307 |
| Recursion: VARS › RECURSION › FORMULA, RANGE, Result; `.pcrecur` v2 (v1 letti); sezione `0x0107` v2 con ritorno alla v1.23.0; errori e limiti (RC-33…RC-39) | TESTED ON HOST | `recursion_test`, `fuzz_recursion`, `fuzz_typedfile`, `fuzz_modes`; screenshot 311, 312, 317 |
| Conic Graphs (v1.27.0, **Available**, solo Plus): F1 RECT, F2 POL, F3 PARAM con i 30 modelli (9 cartesiani, 15 polari, 6 parametrici), formule su due livelli e icone, coefficienti con le condizioni ((A≠0), (R>0), (0<E<1), ((B²+C²−4AD)>0)…), valori per lettera condivisi, F6 DRAW, «Math ERROR» con la condizione (CG-01…CG-29) | TESTED ON SIMULATOR | `conic_test` (riferimento Python `tests/conic_reference.py`), `conic_flow_test`; screenshot 136, 354–360; [CONIC_GRAPHS.md](CONIC_GRAPHS.md) |
| Conic Graphs: MODIFY con Step, riga in magenta, ← → con il grafico di prima tenue, valori scritti, Too Many Variables, condizioni, EXIT con i valori nuovi, OPTN COPY verso Graph con «Expression in use» (CG-30…CG-39) | TESTED ON SIMULATOR | `conic_test`, `conic_flow_test`; screenshot 362, 363 |
| Conic Graphs: grafico sulla V-Window e con il Setup di Graph, Range ERROR, SHIFT 5 FORMAT, SHIFT F1 TRACE (X/Y, R/θ, T), F1…F6 senza SHIFT inerti, SHIFT F2 ZOOM, SHIFT F3 V-WIN, SHIFT F4 SKETCH, OPTN PAN, scorrimento, SHIFT MENU SET UP (CG-40…CG-51) | TESTED ON SIMULATOR | `conic_flow_test`; screenshot 138, 361, 369–372, 374 |
| Conic Graphs: SHIFT F5 G-SOLVE per tipo (parabola FOCUS/VERTEX/LENGTH/e/DIRECTX/SYMMETRY/X-ICEPT/Y-ICEPT, circonferenza CENTER/RADIUS, ellisse FOCUS(2)/VERTEX(4)/CENTER/e, iperbole con ASYMPT), anche POL e PARAM, ← → ed EXE, «Not Found» (CG-52…CG-66) | TESTED ON SIMULATOR | `conic_test` (riferimento Python), `conic_flow_test`; screenshot 137, 364–368, 373, 375 |
| Conic Graphs: strisce Conics Graph/Conics Editor, CONICS in MEMORY, `.pcconic` e sezione `0x0108` v2 con la v1 letta e il ritorno alla v1.26.0, registro Available, Pico 2 W e Geometry invariati, errori (CG-67…CG-75) | TESTED ON SIMULATOR | `conic_test`, `conic_flow_test`, `base_flow_test`, `architecture_test`; fuzzing `fuzz_conic`, `fuzz_modes`, `fuzz_workspace`; screenshot 105, 351 |
| Financial (v1.28.0, **Available**, solo Plus): menu a due schermate, SET UP (Payment, Date Mode, Periods/YR., Graph Color, Label/Background/Fade di Graph), Simple 365/360, Compound (TVM con BGN/END, I% con Newton e bisezione), Cash Flow con List n e ▶LIST, Amortization (segno di PMT, I%'), Conversion, Cost/Sel/Margin, Days (Input a Date, PRD, d1±D, 360 giorni), Depreciation SL/FP/SYD/DB con TABLE, Bond (PRC, INT, CST, YLD, MEMO, CPD, Annual/Semi), risultato con REPEAT, GRAPH con TRACE e FORMAT, OPTN →Ans (FN-01…FN-87) | TESTED ON SIMULATOR | `financial_test` (riferimento Python `tests/financial_reference.py`, numpy-financial, QuantLib), `financial_flow_test`, `fuzz_financial`; screenshot 139, 140, 376–398; [FINANCIAL.md](FINANCIAL.md) |
| Financial in Run-Matrix e Program (v1.28.0, solo Plus): OPTN › FINANCE a due livelli, VARS › FINANCE, Cmpd_… con P/Y e C/Y facoltativi e le variabili, Smpl_/Days_Prd con Date Mode, Amt_/Cmpd_ con Payment, Bond_PRC/Bond_YLD con Periods/YR., comandi DateMode365/360, PmtBgn/PmtEnd, PeriodsAnnual/Semi, CATALOG; libreria fx cost/sell/margin/bondPrc/bondYld; striscia, MEMORY, `.pcfin` e sezione `0x010B` v2 (FN-88…FN-105) | TESTED ON HOST | `financial_test`, `financial_flow_test`, `base_flow_test`, `workspace_v117_test`, `fuzz_modes`, `fuzz_workspace` |
| Program (v1.20.0, Base, solo Plus): gestore dei file di `PICOCALC/CODE` con cartelle e progetti, NEW file/progetto/cartella dai modelli, EXE, EDIT, RENAME, COPY, MOVE, DEL, DEL-ALL con conferma, SEARCH dall'inizio del nome, SORT, password chiesta per EDIT | TESTED ON SIMULATOR | `program_flow_test`, `code_store_test`; screenshot 141, 142, 203–205, 215, 216; [PROGRAM.md](PROGRAM.md) |
| Program: editor con numeri di riga, evidenziazione, rientro automatico, parentesi corrispondente, FIND/REPLACE, UNDO/REDO, JUMP, ERR, copia/incolla, SAVE/SAVE·AS atomici, file fino a 4 MB a blocchi (256 KB per intero) | TESTED ON SIMULATOR | `program_flow_test` (file di 3 MB), `code_store_test`, `fuzz_ui`; screenshot 206, 207, 211 |
| Program: RUN a passi con input, Ctrl+D (EOF), AC = Break, errori con file, riga e colonna, cursore sull'errore; GRAPH per i disegni | TESTED ON SIMULATOR | `program_flow_test`, `program_lang_test`; screenshot 208–210 |
| Program: DEBUG con STEP/OVER/OUT/CONT, punti d'interruzione all'ingresso della riga, pila delle chiamate, variabili e figli, AC in pausa | TESTED ON SIMULATOR | `program_lang_test` DB-01…DB-07, `program_flow_test`; screenshot 212–214 |
| Program: nucleo dell'interprete (C11, C++17, C# 10 in sottoinsieme; tabelle LK/LC/LP/LS dell'analisi), GC, eccezioni, librerie standard, file confinati nella cartella del programma | TESTED ON HOST | `program_lang_test`, `program_core_test`, `program_corpus_test` (51 programmi = gcc/g++/Mono), `fuzz_c`, `fuzz_cpp`, `fuzz_cs`, `fuzz_program` |
| Program: libreria `fx` (calcolo, variabili, liste, matrici, testo e tasti, grafica, statistiche 1-Var/2-Var e 12 regressioni, distribuzioni, finanza) in C, C++ e C# | TESTED ON HOST | `program_lang_test`, `libraries_test` (esempi) |
| Program: migrazione dei `.pcprog` e `.py` della v1.17.0 da flash e SD | TESTED ON HOST | `code_store_test`, `program_flow_test` |
| Program (v1.21.0, **Available**, solo Plus): Java 17 in sottoinsieme (riferimento JDK 21: classi, interfacce con metodi default e static, classi interne, locali e anonime, generici con la cancellazione e i campi static condivisi, record, enum con campi e metodi, lambda e riferimenti a metodi, switch con le frecce e `yield`, `var`, `instanceof` con il modello, blocchi di testo, autoboxing con la cache, eccezioni con le pile del JDK, multi-catch, try-with-resources con le soppresse, `ExceptionInInitializerError`) | TESTED ON HOST | `program_corpus_test` (33 programmi = javac/java 21, anche il codice d'uscita), `program_lang_test` (LJ), `fuzz_java`; [PROGRAM.md](PROGRAM.md) |
| Program (v1.21.0): libreria `java.*` (`String` con le espressioni regolari, `StringBuilder`, wrapper, `Math`/`StrictMath`, `Character`, `String.format`/`printf` con i controlli del Formatter, `Scanner`, `Random` del JDK, collezioni nell'ordine del JDK, `Collections`, `Arrays`, `Objects`, `Optional`, `java.util.function`, file nella cartella del programma) e `fx` in Java | TESTED ON HOST | `program_java_ref_test` (6 tabelle del JDK), `program_corpus_test`, `libraries_test` |
| Program (v1.21.0): progetti Java con i pacchetti come cartelle, `import` da `PICOCALC/LIB/JAVA`, librerie d'esempio `frazioni`, `polinomi` (dipende da `frazioni`) e `statistica` | TESTED ON SIMULATOR | `program_flow_test`, `libraries_test`; [LIBRARIES.md](LIBRARIES.md) |
| Program (v1.21.0): capitolo 8 completo — NEW con 7 modelli per linguaggio e la password (PM-05), `*` dei file protetti (PM-13), RECENT con riga e colonna, file senza nome senza SD (PM-15/SD-02), numeri di riga facoltativi (ED-01), JUMP › MATCH con le parentesi senza compagna in rosso (ED-04), sostituzione una per volta SÌ/NO/TUTTI (ED-06), MENU dei costrutti e delle funzioni fx e CHAR (ED-11), CALLS con la scelta della cornice (DB-05), «SD in sola lettura (protezione)» (SD-03) | TESTED ON SIMULATOR | `program_flow_test`, `program_lang_test`, `code_store_test`; screenshot 224–244 |
| Program (v1.21.0): reali con tutte le cifre sul dispositivo (printf della newlib al posto di quello del Pico SDK, che si fermava a 9 cifre) | TESTED ON HOST | `architecture_test` (printf della newlib nel firmware della Plus); sul dispositivo: HW-316 |
| Librerie (v1.20.0, solo Plus): LIB con INFO, INST, UPD (downgrade con conferma), DEL (avviso sulle dipendenti), VERIF, LOCAL, INDEX; manifest e indice con SHA-256, semver e firmware minimo; piano con dipendenze, conflitti e cicli; installazione atomica con giornale e recupero; AC | TESTED ON SIMULATOR | `lib_manager_test`, `libraries_test`, `program_flow_test`, `fuzz_libjson`; screenshot 217–222; [LIBRARIES.md](LIBRARIES.md) |
| Librerie: scaricamento HTTPS (mbedTLS) con streaming verso la SD, impronta e dimensione controllate mentre arrivano | TESTED ON HOST (server HTTPS locale, `https_lib_test`, `fuzz_http`); NOT TESTED ON HARDWARE (Wi-Fi reale: HW-305) |
| Librerie: invio dal PC (`picocalc_link.py send-library`) e cartella `LIB/IMPORT` | TESTED ON HOST (`link_tool_test`, `libraries_test`) |
| Memory (v1.31.0, **Available**, solo Plus): voci della memoria principale con i byte, `.pcmem`, STRGMEM, SELECT, COPY con conferma e controllo dello spazio, SEARCH, cartelle, DETAIL e anteprima, DELETE, BACKUP senza segreti, OPT | TESTED ON SIMULATOR | `memory_manager_test`, `memory_flow_test`, `fuzz_mainmem`, `fuzz_memsys`; screenshot 105–107, 467–481; [MEMORY.md](MEMORY.md) |
| System (v1.31.0, **Available**, solo Plus): DISPLAY, PWRProp, LANGUAGE, VERSION, RESET, BattSet, UserName, OS Update | TESTED ON SIMULATOR | `system_manager_test`, `system_flow_test`, `fuzz_memsys`; screenshot 482–492; riposo, spegnimento e BOOTSEL da collaudare (HW-564…HW-568); [SYSTEM.md](SYSTEM.md) |
| Link v2 (v1.31.0, **Available**, solo Plus): TRANSMIT e RECV voce per voce, file e cartelle con ripresa, CABLE, WAKEUP, CAPTURE ovunque, schermo dal vivo, comandi del PC | TESTED ON SIMULATOR | `link_v2_test`, `link_flow_test`, `link_tool_test`, `fuzz_link`; screenshot 143, 493–500, 504; [LINK.md](LINK.md) |
| Due PicoCalc con un cavo USB-C – USB-C (ruolo di host) e microSD come disco USB (MSC) con `@MainMem` | nucleo TESTED ON HOST; USB **NOT TESTED ON HARDWARE** | `hostSession`, `mscBlocks`, `mainMem*`; HW-571…HW-576 |
| Examination (v1.31.0, solo Plus): blocchi, cornice, tempo, uscita | TESTED ON SIMULATOR | `link_v2_test` (`exam*`), `link_flow_test`; screenshot 505–508; HW-579…HW-581 |
| Link v1 (v1.17.0, solo Plus; ancora accettato dalla v1.31.0): invio e ricezione su USB seriale di workspace e file tipizzati in pacchetti `.pclink` (trame con CRC, conferme, ritrasmissione, AC, Time Out), APPLY con conferma; strumento `tools/picocalc_link.py` per il PC | TESTED ON SIMULATOR | `base_modes_test` (porta in memoria), `link_tool_test` (andata e ritorno con il PC), `fuzz_link`; screenshot 143; USB reale da collaudare (HW-235…HW-238); [LINK.md](LINK.md) |
| Geometry (v1.19.0, **Available**, solo Plus): menu F1 File/View, F2 Edit/Option/Properties, F3 Draw/Draw Spec, F4 Construct, F5 Transform, F6 Animate con le schede ◀ ▶; puntatore con passo rotondo, SHIFT ×4, salti 1–9; tasti diretti + − . x * v, DEL, AC, OPTN, SHIFT F3, SHIFT MENU, SHIFT 5 | TESTED ON SIMULATOR | v1.19.0, `geometry_flow_test` K01–K03; screenshot 175–184; [GEOMETRY.md](GEOMETRY.md) |
| Geometry: File (New, Open con DELETE, Save as, Key Help, Option), `.pcgeo` versione 2 e lettura dei file della v1.17.0; View (Zoom Box, Pan, Scroll, Zoom In/Out, Zoom to Fit, Axes On/Scale/Off, Grid On/Line/Off, V-Window) | TESTED ON SIMULATOR | F01–F05, V01–V10, P01–P02; screenshot 190–192 |
| Geometry: Draw (Point anche legato a una curva, Line Segment, Infinite Line, Ray, Vector, Circle, Arc, SemiCirc, 3-Point Arc) e Draw Spec (Triangle, Isosc Triangle, Rectangle, Square, Polygon chiuso o aperto, Regular n-gon, Function f(x)); figure vincolate che restano tali | TESTED ON SIMULATOR | D01–D17 (`geometry_test`, `geometry_flow_test`); screenshot 144, 200–202 |
| Geometry: Construct (Perp Bisector, Perpendicular, Midpoint, Intersection, Angle Bisector, Parallel, Tangent, Attached Angle) **legati ai genitori**, ricalcolo incrementale, casi degeneri con tolleranze dichiarate (oggetti indefiniti che tornano) | TESTED ON SIMULATOR | C01–C11; proprietà G07–G12; screenshot 185 |
| Geometry: Transform (Reflection, Translation, Trans(Sel Vec), Rotation, Dilation, Symmetry) con le immagini legate all'originale e alla trasformazione | TESTED ON SIMULATOR | T01–T09; proprietà G01–G06 (riflessione due volte = identità, rotazione isometrica, dilatazione k → area ×k²); screenshot 193–196 |
| Geometry: casella di misura (coordinate, lunghezza, pendenza, direzione, angolo, supplementare, incidenza, tangenza, congruenza, area, perimetro, equazione, componenti, raggio, circonferenza, angolo di rotazione, fattore, etichetta, espressione); valore scritto con lo spostamento minimo e **blocco**; LOCK/UNLOCK; vincoli incompatibili rifiutati; risolutore in step::Task con AC | TESTED ON SIMULATOR | M01–M22, G14; screenshot 186 |
| Geometry: PASTE (misure incollate aggiornate), Text, Label, Expression con @n, Number Format, Clr Constraint, Show All/Hide, Area Calc, to the front/back, All TEXT, Fade I/O, Store/Recall/Clear Picture (Pict 1–20), FORMAT (5 tratti, 7 colori, aree Normal/Lighter, colore del testo) | TESTED ON SIMULATOR | O01–O14; screenshot 187–189 |
| Geometry: Edit (Undo/Redo a un livello, Select All, Deselect All, Select Figure, Delete con i dipendenti, Clear All non annullabile), selezione con EXE, spostamento della selezione | TESTED ON SIMULATOR | E01–E08 |
| Geometry: Animate (Add/Replace Animation su segmento, retta, semiretta, vettore, circonferenza, arco, funzione; Trace; Edit Animation; Go once/repeat con AC; Add Table, Display Table, STORE › LIST, STORE › STAT, DELETE, DEL-ALL); animazioni e tabella in step::Task, punti rimessi a posto | TESTED ON SIMULATOR | A01–A12; screenshot 197–199 |
| Geometry: SET UP (Grid, Grid Space, Axes, Angle, Length Unit, Number Format), sezione `0x0110` versione 2 (versione 1 migrata, danneggiata isolata), limiti con Memory ERROR (1 000 oggetti con la PSRAM, 250 senza) | TESTED ON HOST | S01, P03, P04; `fuzz_geometry` (formato e sequenze di comandi) |
| Geometry v1.25.0: F3 Draw › **Analytic** (Point (x,y), Line Equation, Line Point-Slope, Circle Equation, Circle 3 Points) con l'analizzatore delle equazioni sul motore unico (Syntax ERROR del motore, Math ERROR senza creare nulla) | TESTED ON SIMULATOR | GA-16…GA-22 (`geometry_analytic_test`, `geometry_v125_flow_test`); screenshot 318 |
| Geometry v1.25.0: F4 Construct › **Triangle** (baricentro, circocentro, circonferenze circoscritta e inscritta, incentro, ortocentro, altezza, mediana, retta di Eulero) e › **Analytic** (nove punti, piede, punto nel rapporto k, tangenti da un punto, asse radicale, tangenti comuni, fasci proprio, improprio e di circonferenze con k scrivibile e animabile), tutto **legato** e indefinito quando non calcolabile | TESTED ON SIMULATOR | GA-01…GA-37, GA-81…GA-84; proprietà P1–P6; screenshot 320–321, 323–324 |
| Geometry v1.25.0: **coniche** — F3 Draw › Conic (parabola da fuoco e direttrice e da vertice e fuoco, ellisse e iperbole da due fuochi e un punto, conica per cinque punti, conica da equazione anche ruotata), F4 Construct › Conic (fuochi, vertici, centro, assi, direttrici, asintoti legati), tangenti in un punto e da un punto esterno, intersezioni con rette e circonferenze, punto legato e animazione, Transform; matematica comune con Conic Graphs (`conic_math`, uscita di Conic Graphs invariata) | TESTED ON SIMULATOR | GA-24, GA-72…GA-78 (`conic_math_test`, `geometry_conic_test`, `geometry_conic_flow_test`, `base_modes_test`); screenshot 319, 322, 329, 334–336 |
| Geometry v1.25.0: **luoghi** (Construct › Conic › Locus: punto motore su un percorso e punto dipendente, 241 campioni, aggiornati con la figura) con il riconoscimento di retta, circonferenza o conica (tolleranza dichiarata 1·10⁻⁶) o «Equazione non riconosciuta» | TESTED ON SIMULATOR | GA-79, GA-80; screenshot 337–339 |
| Geometry v1.25.0: casella con le misure nuove (distanza punto-retta, posizioni, intersezioni, punto medio, equazioni implicita e generale, asse, punti notevoli, raggi, tipo di triangolo, allineati, conciclici, centro, potenza, distanza dei centri, k dei fasci; per le coniche tipo, vertici, fuochi, direttrici, assi, semiassi, eccentricità, asintoti, parametro p, area; punto, retta e circonferenza con una conica); scrivere/LOCK dove ha senso, PASTE, `@n`, TABLE | TESTED ON SIMULATOR | GA-38…GA-68 (`geometry_analytic_test`, `geometry_conic_measure_test`); screenshot 325, 330–331, 336, 338 |
| Geometry v1.25.0: **F6 FORMULA** (formula, dati sostituiti, risultato esatto con frazioni, radicali e π) e indice delle formule in sette pagine (Key Help › F6 FORMUL) | TESTED ON SIMULATOR | GA-69…GA-71; screenshot 324, 326–328, 332–333, 339 |
| Geometry v1.25.0: `.pcgeo` e sezione `0x0110` **versione 3** solo se la costruzione usa oggetti o misure nuovi (altrimenti la 2), lettura delle versioni 1–3, v2 con valori della v3 rifiutata; limiti invariati (1 000 / 250 oggetti) | TESTED ON HOST | GA-83, GA-84; `fuzz_geometry` (con i semi `fuzz_geometry_v3_conics_*`), `fuzz_modes`, `fuzz_workspace` |
| Picture Plot (v1.30.0, **Available**, solo Plus): lista delle immagini e dei flipbook con cartelle, OPEN, DELETE, SEARCH, DETAIL e anteprima, MAKE; riapertura dell'ultima immagine; FILE › SAVE e SAVE·AS con il compagno `.pcplot` (immagine mai modificata); `.pcplot` v1 letti (PP-01…PP-15) | TESTED ON SIMULATOR | `picture_plot_test` (riferimento Python `tests/picture_plot_reference.py`), `picture_plot_flow_test`; screenshot 145, 435–439, 463; [PICTURE_PLOT.md](PICTURE_PLOT.md) |
| Picture Plot: schermata con «Press [OPTN]» e la barra a tre pagine, frecce che scorrono gli assi, SHIFT F1…F5 di Graph, SHIFT F6 G⇔T; Plot con il puntatore, tasti 1–9, UNDO che rimette, fino a 999 punti, «Too many plots»; flipbook con un punto per fotogramma, PLAY Auto (tre giri) e Manual; EDIT con il lampeggio; FORMAT, Plot Color, Plot Type, DELETE (PP-16…PP-51) | TESTED ON SIMULATOR | `picture_plot_flow_test`; screenshot 440–442, 456, 457, 464, 465 |
| Picture Plot: Plot List con X, Y, T nei colori dei punti, EDIT, DEL·BTM, DEL-ALL, SET (Start, Step), JUMP, Plot, REG, STORE, RECALL; AXTRANS T-Y/T-X con le tre disposizioni, Cutout, P-LINK, Axtrans Wind Auto/Manual, REG a destra (PP-52…PP-79) | TESTED ON SIMULATOR | `picture_plot_test`, `picture_plot_flow_test`; screenshot 443–450 |
| Picture Plot: REG con i 12 tipi e le schermate di Statistics (COPY, DRAW «Regression» tracciabile e analizzabile), DefG solo Y=, MODIFY, Fade I/O, TRACE sui punti con SHIFT 5 FORMAT, ZOOM, V-WIN, SKETCH con Sketch Color, G-SOLVE, PAN, PICTURE, SET UP con le impostazioni del file (PP-80…PP-106) | TESTED ON SIMULATOR | `picture_plot_flow_test` (GraphApp ospitata con `GraphHost`, StatisticsApp con `StatSource::drawFit`); screenshot 451–455, 458–462 |
| Picture Plot: sfondo di Graph, striscia di eActivity, PICTPLOT in MEMORY, «Too many plots», `.pcplot` v2, `.pcbook` v1 e sezione `0x0111` v2 con la v1 letta, registro (PP-107…PP-112) | TESTED ON HOST | `picture_plot_test`, `picture_plot_flow_test`, `fuzz_pictplot`, `fuzz_modes`, `architecture_test`; screenshot 466 |
| `tools/pict_tool.py` (v1.30.0): fotografie PNG/JPEG/BMP → `.pcpict`, sequenze → `.pcbook`, ritorno in PNG, immagini di prova; **video** (ffmpeg) → `.pcbook` con un fotogramma ogni K e il compagno `.pcplot` con il tempo T in secondi | TESTED ON HOST | `pict_tool_py` (`--self-test`, con un video vero quando c'è ffmpeg), le immagini e il compagno dello strumento letti dal firmware in `picture_plot_test` (`toolFixtures`, `toolVideoCompanion`: compagno uguale byte per byte) e in `picture_plot_flow_test` (`bookFromVideo`) |
| Python (v1.17.0, Base, solo Plus): MicroPython v1.24.1 vero (interi grandi, `math`, eccezioni), SHELL con blocchi e cronologia, script `.py` con l'editor di testo, `input()`, AC → KeyboardInterrupt, esecuzione a passi su una pila propria (coroutine), heap separato 512 KB PSRAM / 48 KB SRAM, `casioplot` | TESTED ON SIMULATOR | `base_modes_test`, `fuzz_python`; screenshot 146, 147; pila e MSPLIM sul dispositivo da collaudare (HW-241…HW-243); [PYTHON.md](PYTHON.md) |
| Python (v1.22.0, **Available**, solo Plus): elenco di `PICOCALC/CODE/PY` con cartelle e byte, RUN, OPEN, NEW (1–8 caratteri, niente cifra iniziale né parole riservate né doppioni), SHELL, DELETE con conferma, SEARCH; migrazione di `PICOCALC/PY` proposta una volta; messaggi della SD (PY-01…PY-09) | TESTED ON SIMULATOR | `python_flow_test`, `code_store_test`; screenshot 245, 246 |
| Python (v1.22.0): editor con FILE › SAVE/SAV·AS (CR+LF), RUN con «Salvare ed eseguire?», SYMBOL, CHAR (UTF-8), A⇔a, COMMAND (if, if·else, if·elif, for, for·range, while), OPERAT, JUMP › TOP/BOTTOM/LINE, SEARCH («Not Found»), rientro di due spazi dopo `:`, SHIFT+EXE, CTRL+C/X/V, evidenziazione, file grandi «Invalid Data Size» (PY-10…PY-23) | TESTED ON SIMULATOR | `python_flow_test`; screenshot 247 |
| Python (v1.22.0): CATALOG (SHIFT+4, OPTN) con le categorie All, Built-in, math, random, casioplot, turtle, matplotl, Symbol, ricerca per prefisso, blocchi del catalogo (PY-30, PY-31) | TESTED ON SIMULATOR | `python_flow_test`; screenshot 248 |
| Python (v1.22.0): SHELL con la storia di 200 righe, righe del risultato fino a 509 caratteri, evidenziazione e copia, «SHELL Initialized», `input()`, AC; errori in rosso con file e riga, EXIT alla riga dell'errore nell'editor (PY-40…PY-47, PY-70, PY-71) | TESTED ON SIMULATOR | `python_flow_test`, `python_test`; screenshot 249–251, 255 |
| Python (v1.22.0): casioplot sulla tela di 384 × 192 punti ridotta di 5/6, tre dimensioni del testo, colori controllati; turtle (geometria = `turtle.TNavigator` di CPython) e matplotl (`plot`, `scatter`, `bar`, `hist`, `boxplot`, `text`, `arrow`, assi e tacche automatici; alias `matplotlib.pyplot`) (PY-50…PY-56, PY-66, PY-67) | TESTED ON SIMULATOR | `python_test` (tabella di CPython), `python_flow_test`; screenshot 147, 252–254 |
| Python (v1.22.0): MicroPython a livello EXTRA_FEATURES (f-string, testo unicode, complessi, `collections`, `random` con il seme dall'orologio), `import` dalla cartella dello script e da `PICOCALC/LIB/PY` con le maiuscole come CPython, sorgenti UTF-8 controllati (anche `exec`/`eval`/`compile`), librerie `frazioni` e `statistica`; sezione `0x0114` v2 (PY-60…PY-68, PY-80) | TESTED ON HOST | `python_test` (corpus di 6 programmi = CPython 3.13), `libraries_test`, `base_modes_test`, `fuzz_python`; differenze DP1–DP14 in [reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md) |
| CAS (v1.33.0, **Available** dalla v1.34.0, solo Plus): numeri esatti, forma canonica, algebra, logaritmi, trigonometria (CA-01…CA-20; CA-12 completa dalla v1.34.0) | TESTED ON SIMULATOR | `cas_test`, `cas_reference_test` (423 esercizi contro SymPy e mpmath); screenshot 540–544; [CAS.md](CAS.md) |
| CAS: derivate, limiti, sviluppi, integrali, somme (CA-21…CA-34) | TESTED ON SIMULATOR | `cas_test`, `cas_reference_test`, `fuzz_cas`; screenshot 545–552 |
| CAS: equazioni, disequazioni, sistemi lineari, dominio (CA-35…CA-43) | TESTED ON SIMULATOR | `cas_test`, `cas_reference_test`, `fuzz_cas`; screenshot 548, 566, 569 |
| CAS: AC, memoria, pila e tempo con un tetto, memoria restituita uscendo (CA-44, CA-45) | TESTED ON HOST | `cas_port_test` (352 interruzioni, 1 468 arresti a un'allocazione qualsiasi), `cas_flow_test`, `apps_init_test`; screenshot 557–558 |
| CAS: foglio, ricalcolo, scorrimento, record `0x0118`, `.pccas`, MEMORY, COPY, GRAPH, VARS, SET UP, Examination (CA-46…CA-50) | TESTED ON SIMULATOR | `cas_flow_test`, `memory_manager_test`, `typed_files_test`; screenshot 551–570 |
| CAS (v1.34.0): STUDY, studio di funzione con il grafico (CA-54) | TESTED ON SIMULATOR | `cas_study_test` (59 studi, con un controllo indipendente), `cas_flow_b_test`, `fuzz_cas`; screenshot 571–579, 595 |
| CAS (v1.34.0): STEPS, passaggi (CA-53) | TESTED ON SIMULATOR | `cas_steps_test` (271 esercizi, 62 scomposizioni, giudice scritto a parte), `fuzz_cas`; screenshot 580–586, 597 |
| CAS (v1.34.0): più lettere, sistemi non lineari, disequazioni trascendenti, matrici, dsolve, complessi (CA-12, CA-51, CA-52, CA-55…CA-57) | TESTED ON SIMULATOR | `cas_b_test`, `fuzz_cas`; screenshot 587–589 |
| CAS (v1.34.0): striscia di eActivity, modulo `cas` di Python, CATALOG (CA-58…CA-60) | TESTED ON SIMULATOR | `cas_flow_b_test`, `cas_b_test`, `eactivity_test`; screenshot 590, 591, 602, 603 |
| CAS (v1.34.0): collegamenti con Graph, Equation, Table, Mat A–Z, Conic Graphs, Geometry, Program (CA-61…CA-66); blocco in Examination da ogni strada | TESTED ON SIMULATOR | `cas_flow_b_test`, `fuzz_cas`; screenshot 592–601 |
| CAS (v1.35.0): nomi sconosciuti con il comando simile (CA-67) | TESTED ON SIMULATOR | `cas_c_test`; screenshot 612 |
| CAS (v1.35.0): STUDY con valori assoluti e tratti, con un parametro, funzioni miste (CA-68, CA-71, CA-72) | TESTED ON SIMULATOR | `cas_study_test`, `cas_reference_test`; screenshot 604–611 |
| CAS (v1.35.0): sistemi di disequazioni, disequazioni con un parametro (CA-69, CA-70) | TESTED ON SIMULATOR | `cas_c_test`, `cas_reference_test`; screenshot 613, 614 |
| CAS (v1.35.0): passaggi di matrici, dsolve, simplify, domain, sistemi e comandi nuovi (CA-73…CA-76, CA-95) | TESTED ON SIMULATOR | `cas_steps_test` e i test dei comandi; screenshot 616–618, 624, 627, 631, 632 |
| CAS (v1.35.0): equazioni differenziali di tutti i tipi del 1º anno, sistemi 2×2 (CA-77, CA-78) | TESTED ON SIMULATOR | `cas_ode_test`, `cas_reference_test`, `fuzz_cas`; screenshot 615 |
| CAS (v1.35.0): algebra lineare, sistemi con parametro, vettori (CA-79…CA-82) | TESTED ON SIMULATOR | `cas_linear_test`, `cas_reference_test`, `fuzz_cas`; screenshot 619–621 |
| CAS (v1.35.0): più variabili, sistemi polinomiali (CA-83…CA-88) | TESTED ON SIMULATOR | `cas_multi_test`, `cas_reference_test`, `fuzz_cas`; screenshot 622–625 |
| CAS (v1.35.0): serie, serie di Fourier, trasformate (CA-89…CA-94) | TESTED ON SIMULATOR | `cas_series_test`, `cas_transform_test`, `cas_reference_test`, `fuzz_cas`; screenshot 626–632 |
| CAS (v1.35.0): menu MULTI e SERIES, CATALOG, Python, Program, eActivity, Examination; fogli della v1.34.0 uguali (CA-96) | TESTED ON SIMULATOR | `cas_flow_b_test` (foglio calcolato dalla v1.34.0), `cas_b_test`; screenshot 622, 626, 633 |
| SYSTEM › DIAG › CAS: X1…X30 e N1…N15 con millisecondi, pila e memoria | TESTED ON HOST | `system_diag_test`; i tempi sulla scheda **non sono misurati** |
| Distribution (v1.32.0, Available, solo Plus): otto distribuzioni, Tail X≤ ≤X≤ X≥ X=, DETAIL, valori per distribuzione (DS-01…DS-25) | TESTED ON SIMULATOR | `distribution_test`, `distribution_flow_test`; screenshot 509–511; [DISTRIBUTION.md](DISTRIBUTION.md) |
| Distribution: p, code, calcolo inverso di ogni Tail (DS-26…DS-37) | TESTED ON SIMULATOR | `distribution_test`, `dist_math_test` contro mpmath; screenshot 519 |
| Distribution: grafico con la formula modificabile, barre o area, EDIT/VIEW, Tail da OPTN, G⇔T, V-WIN, limiti di 18-11, colori, SET UP, sfondo, PICTURE, Fade I/O, BGV-WIN (DS-38…DS-75) | TESTED ON SIMULATOR | `distribution_flow_test`; screenshot 512–520, 523–536 |
| Distribution: voce DIST di MEMORY, Link e `@MainMem`, Examination, CAPTURE, sezione `0x0117` v2, AC e calcoli superati (DS-76…DS-81) | TESTED ON HOST | `memory_manager_test`, `memory_flow_test`, `distribution_test`, `distribution_flow_test`, `fuzz_dist` |
| Distribution, estensioni: anteprima, parametri dal grafico, LIMIT, TABLE con STORE, striscia, le 24 funzioni (EX-01…EX-07) | TESTED ON SIMULATOR | `distribution_flow_test`, `base_flow_test`; screenshot 173–174, 513, 520–522, 537 |
| Statistics › DIST (Plus): GphColor, G-SOLVE › P-CAL, Stat Wind Manual, L.List, z:Low/z:Up, WARNING, λ (ST-01…ST-07) | TESTED ON SIMULATOR | v1.32.0, `statistics_flow_test`; screenshot 169, 538–539 |
| Motore delle distribuzioni (le due schede): N1–N7 | TESTED ON HOST | v1.32.0, `dist_math_test` (2 798 controlli), `tools/dist_reference.py` |
| Statistics (fase 1 della v1.17.0) | TESTED ON SIMULATOR | solo inizializzazione (`apps_init_test`); parità completa nella v1.18.0 |
| E-CON4 | NOT STARTED | richiede un data logger esterno: non realizzabile sulla PicoCalc (stato External) |

## Persistenza

| Dato | Stato |
|---|---|
| Impostazioni, variabili, Ans | TESTED ON HOST |
| Storia Run-Matrix (con forma esatta, vista, frazione mista) | TESTED ON HOST |
| Lettura dei record v1.6.0 (formato versione 1) | TESTED ON HOST |
| Liste statistiche (List 1–26 e sottonomi dalla v1.11.0, record v7) | TESTED ON HOST |
| Stato di GRAPH (20 funzioni, V-Window, Setup, memorie V-Window e grafiche, SKETCH) e di TABLE (range, variabile, tipo, righe) — record v4 | TESTED ON HOST |
| Record v5 (v1.9.0): 3D Graph e archivio dei file; lettura dei record v4 della v1.8.0 | TESTED ON HOST |
| Record v10 (v1.14.0): 3D Graph completo (funzioni, V-Window, Setup, zoom, 3D G-Mem, 3D V-Win); migrazione v1…v9 con le fixture v1.6.0…v1.13.1 | TESTED ON HOST |
| Liste di 999 elementi e cronologia di 200 righe (Pico Plus 2 W) | TESTED ON HOST |
| Lettura dei record v3 (GRAPH v1.8.0 prima di TABLE) | TESTED ON HOST |
| Record oltre la capacità della flash: messaggio "Memoria flash piena" con la dimensione | TESTED ON HOST |
| Lettura dei record v1.7.0 (versione 2) e correzione delle V-Window legacy | TESTED ON HOST |
| Progetti `.pcgraph` e immagini `.pcpict`/BMP sulla microSD, scrittura atomica e recupero | TESTED ON HOST (scheda simulata, pila completa GraphApp → FatFs → SD) |
| Progetti e immagini sulla flash interna (LittleFS), scelta in SYSTEM (Pico 2 W; sulla Plus fino alla v1.22.1) | TESTED ON HOST |
| Coefficienti Equation (record v8: forme esatte e complesse, equazione, Lower/Upper, soluzioni) | TESTED ON HOST |
| Conversazioni AI (cancellabili da AI Chat e Memory) | TESTED ON HOST |
| Record v11 (v1.15.0): coda di sezioni TLV, sezioni sconosciute o più nuove conservate e riscritte intatte, sezioni corrotte/troncate/duplicate rifiutate; lettura v1…v10 con le fixture v1.6.0…v1.14.0 | TESTED ON HOST |
| File tipizzati (v1.15.0): cartelle per tipo, intestazione con versione e CRC, testo UTF-8, elenco/apri/salva/salva come/rinomina/elimina atomici su microSD e LittleFS, anche con interruzione di alimentazione | TESTED ON HOST |
| MEMORY › FILES (v1.15.0; sul Pico 2 W, sulla Plus sostituito da STRGMEM nella v1.31.0): file per tipo con numero e spazio, eliminazione con conferma | TESTED ON SIMULATOR |
| Documenti eActivity `.pceact` (v1.16.0): righe, attributi, memo, risultati, strisce con le parti del workspace, memorie del file; tipi sconosciuti conservati; scrittura atomica | TESTED ON HOST (`eactivity_test`, `fuzz_eactivity`) |
| Sezione `0x0102` del record (v1.16.0): cartella, ultimo file, dati del menu principale durante un documento o una striscia, rimessi a posto dopo un'interruzione | TESTED ON HOST (`eactivity_test`, `fuzz_workspace`) |
| Programmi `.pcprog` e script `.py` (v1.17.0, solo Plus): testo UTF-8 nel file tipizzato, dialetto nella prima riga (v1.20.0: si leggono solo per la migrazione) | TESTED ON HOST (`base_modes_test`, `base_flow_test`) |
| Programmi sulla microSD (v1.20.0, solo Plus): sorgenti standard in `PICOCALC/CODE/<LING>`, scritture atomiche con interruzione dopo ogni byte, «Inserire la scheda SD», «SD piena», password in `CODE/.passwords`, sezione `0x010A` versione 2 (v1.21.0: versione 3 con numeri di riga, ricerca con le maiuscole e riga e colonna dei recenti; «SD piena: liberare spazio», «SD in sola lettura (protezione)», `CODE/JAVA`) | TESTED ON HOST (`code_store_test`, `fuzz_codestore`, `workspace_v117_test`) |
| File `.pcsheet`, `.pcdyna`, `.pcrecur`, `.pcconic`, `.pcfin`, `.pcgeo`, `.pcplot`, `.pclink` (v1.17.0, solo Plus) | TESTED ON HOST (`base_modes_test`, `fuzz_sheet`, `fuzz_modes`, `fuzz_link`) |
| Record v12 (v1.17.0, solo Plus): firma della scheda e della versione, CRC per sezione, sezioni `0x0100 + AppId` delle dieci modalità (`0x0103`, `0x0105`, `0x0107`, `0x0108`, `0x010A`, `0x010B`, `0x010D`, `0x0110`, `0x0111`, `0x0114`), sezione danneggiata isolata con avviso all'avvio, migrazione dal record v11 della v1.16.0 (fixture); parti delle modalità nelle strisce dell'eActivity | TESTED ON HOST (`workspace_v117_test`, `apps_init_test`, `fuzz_workspace`) |
| Record v12 (v1.18.0, solo Plus): sezione `0x0101` di Statistics (StatGraph1–3, SET di CALC, SET UP, colori e formule delle 26 liste, risultati dell'ultimo calcolo) e `0x0117` di Distribution, scritte solo se diverse dai valori iniziali, isolate se danneggiate; un record senza le sezioni (v1.17.0 e prima) si legge con i valori iniziali | TESTED ON HOST (`statistics_test`, `statistics_flow_test` U02, `base_modes_test`, `fuzz_stats`, `fuzz_workspace`) |
| Record v12 (v1.22.1, solo Plus): sezioni `0x0104` (Dual Screen di Graph), `0x0106` (T+G di Table) e `0x0113` (preferenze di CONVERSION), scritte solo se diverse dai valori iniziali, isolate se danneggiate; parte Dual delle strisce di eActivity; il record reale della v1.22.0 si legge e si riscrive uguale salvo la firma; la v1.22.0 vera conserva le tre sezioni e tornando alla v1.22.1 non si perde nulla | TESTED ON HOST (`workspace_v1221_test` con le fixture del tag v1.22.0, `workspace_v118_test`, `conversion_v114_test`, `fuzz_workspace`, `fuzz_dual`) |
| Matrici e vettori salvati nel workspace (record v6) | TESTED ON HOST (v1.10.0) |
| Matrici e liste come file CSV (manuale 2-48, 3-18) | TESTED ON HOST (v1.11.0) |
| Record v9 (v1.13.0): List File, Sub Name, r e θ, Str, function memory, variabili Dyna/Recursion/TVM, celle decimali, ENG/◢/stringhe della cronologia; lettura dei record v7 della v1.11.0 (fixture) | TESTED ON HOST |
| Record v7 (v1.11.0): Base-N, Simplify, CSV, List 7–26, sottonomi, forme esatte delle memorie, ▶Simp e base della cronologia, grafici dei comandi; lettura dei record v6 della v1.10.0 | TESTED ON HOST |
| Record v8 (v1.12.0): dati di EQUATION in coda; lettura senza perdite dei record v7 della v1.11.0 (fixture) | TESTED ON HOST |

## Fondamenta comuni delle modalità (v1.15.0)

| Servizio | Schede | Stato |
|---|---|---|
| Modalità e servizi per scheda (`FXAI_MODE_*`, `FXAI_SERVICE_*`, campo `boards` del registro, testo «Non disponibile sul Raspberry Pi Pico 2 W…») | entrambe | TESTED ON HOST (`architecture_test`) |
| Controllo dell'immagine: partizione e margine come errori, nessun oggetto/simbolo di una modalità esclusa nella mappa del linker | entrambe | TESTED ON HOST (build del firmware) |
| Guscio comune `ModeShell`: pila di schermate, barra F1–F6 con sottomenu, pagine e SHIFT, lista, conferma, richiesta di valore, SET UP da tabella, VARS e CATALOG dai resolver | entrambe | TESTED ON HOST (`mode_shell_test`) |
| TABLE sul guscio comune | entrambe | TESTED ON SIMULATOR (screenshot 06, 07, 20–37 identici) |
| Editor di testo multiriga (a capo, ricerca, salto alla riga, clipboard, limiti per scheda, memoria esaurita) | entrambe | TESTED ON HOST (`text_editor_test`, `fuzz_texteditor`) |
| Lavoro a passi interrompibile (StepTask): budget di unità e di tempo, AC → Break, avanzamento | entrambe | TESTED ON HOST (`step_task_test`) |
| 3D Graph sul servizio StepTask | entrambe | TESTED ON SIMULATOR (screenshot 88–104 identici) |
| Grafico 2D condiviso: schermo pieno, G+G, GtoT, T+G; sorgenti di punti; TRACE e ZOOM; disegno incrementale identico al completo | Pico Plus 2 W | TESTED ON HOST (`graph2d_test`) |
| BindingResolver: variabili legate, celle A1…Z999 e intervalli dallo stesso lexer, Circular ERROR | Pico Plus 2 W | TESTED ON HOST (`binding_test`, `fuzz_expr`) |
| Nucleo dell'interprete C, C++, C#: macchina iterativa, controllo di flusso, funzioni, array, stringhe, I/O, input in attesa, comandi grafici e `fx::calc`, budget, AC, errori con riga e colonna | Pico Plus 2 W | TESTED ON HOST (`program_core_test`, `fuzz_program`) |

## Relay AI

| Funzione | Stato |
|---|---|
| Claude (Anthropic SDK, `claude-opus-5-5`, fallback server-side sui rifiuti) | TESTED ON HOST (API simulata) |
| ChatGPT (OpenAI SDK, modello configurato dall'operatore) | TESTED ON HOST (API simulata) |
| Token per dispositivo (hash SHA-256), limiti di dimensione e frequenza | TESTED ON HOST |
| TLS integrato con verifica del certificato | TESTED ON HOST |
| Prova con chiavi reali | NOT STARTED (richiede chiavi e credito dell'utente) |
