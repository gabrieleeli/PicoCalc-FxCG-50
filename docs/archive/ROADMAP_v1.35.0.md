> Copia di `docs/ROADMAP.md` com'era alla v1.35.0 (commit `4602f73`). La roadmap attuale è
> [ROADMAP.md](../ROADMAP.md).

# Roadmap — dopo la v1.35.0

**Piano dalla v1.17.0** ([reports/ANALISI_FONTI_v1.17.0.md](../reports/ANALISI_FONTI_v1.17.0.md)):
la v1.17.0 è la **base di tutte le modalità** (ogni modalità del registro si
apre, fa il suo lavoro principale, salva e rimette a posto lo stato, esce senza
perdite; dieci modalità nuove nello stato **Base** sulla Pimoroni Pico Plus
2 W). Da qui **una modalità per versione arriva alla parità completa** con la
fx-CG50 e passa da Base (o da Available incompleta) ad Available, con la sua
tabella di parità scritta prima del codice e il cancello completo (test su
entrambi i profili anche con i sanitizer, fuzzing, simulatore, firmware nei
budget, relay, documentazione) e un solo commit su `main`.

| Versione | Modalità alla parità completa | Note | Schede |
|---|---|---|---|
| v1.15.0 | fondamenta comuni (fatta) | ModeShell, file tipizzati, record v11, StepTask, TextEdit; Graph2D, Binding, Interp solo Plus | entrambe |
| v1.16.0 | **eActivity** (cap. 10, fatta); il **Pico 2 W è congelato** | | entrambe |
| v1.17.0 | **base di tutte le modalità** (fatta) | stato Base, `apps_init_test`, record v12, dieci modalità Base | Plus (inizializzazione: entrambe) |
| v1.18.0 | **Statistics** (cap. 6, fatta) | parità completa sulla Plus: editor a tre pagine con formule e colori, StatGraph1–3 con 20 tipi, 12 regressioni con residui, TEST (Z, t, χ², F, ANOVA), INTR, DIST con le 24 funzioni, VARS › STAT; **Distribution** (cap. 18) nel registro come modalità Base | Plus |
| v1.19.0 | **Geometry** (cap. 14, fatta) | parità completa sulla Plus: Draw/Draw Spec, Construct e Transform legati ai genitori (grafo delle dipendenze, ricalcolo incrementale), casella di misura con blocchi e risolutore a passi, testo, etichette, FORMAT, Undo/Redo, View, animazioni con traccia e tabella, `.pcgeo` v2; Geometry **Available** | Plus |
| v1.20.0 | **Program** (cap. 8 come modalità, fatta: C, C++, C#) | programmi come sorgenti standard sulla microSD (`PICOCALC/CODE`), gestore dei file (NEW, RENAME, COPY, MOVE, DEL-ALL, SEARCH, password), editor con file grandi a blocchi, DEBUG, nucleo dell'interprete nuovo confrontato con gcc/g++/Mono, libreria `fx` completa, gestore delle librerie (indice HTTPS, SHA-256, dipendenze, installazione atomica); Program resta **Base** | Plus |
| v1.21.0 | **Program: Java** (fatta) | sottoinsieme di Java 17 (riferimento JDK 21) sul nucleo della v1.20.0 (classi, interfacce, generici con la cancellazione, record, enum, lambda, eccezioni con le pile del JDK, `java.util`, `Scanner`, `String.format` con i controlli del Formatter), progetti con i pacchetti, librerie Java (`LIB/JAVA`), 33 programmi confrontati con javac/java 21; tabella del capitolo 8 completa per i quattro linguaggi → Program **Available** | Plus |
| v1.22.0 | **Python (cap. 17, fatta)** | parità del capitolo 17 con gli script sulla microSD (`PICOCALC/CODE/PY`): elenco, editor con i menu del manuale, CATALOG, SHELL con la storia, errori in rosso, casioplot sulla tela 384 × 192, `random`, `turtle`, `matplotl`, `import` dalla cartella e dalle librerie (`LIB/PY`), sorgenti confrontati con CPython 3.13 → Python **Available** | Plus |
| v1.22.1 | **Graph e Table** (cap. 5, fatta) e integrazione dei branch mai uniti | Dual Screen G+G, Graph to Table e T+G, FORMAT nello SKETCH, suffissi, immagini a due livelli e cartelle, E1–E6 (dal branch della v1.18.0); **CONVERSION completo** e **catalogo delle costanti** (dai branch della v1.14.0), [reports/ANALISI_FONTI_v1.22.1.md](../reports/ANALISI_FONTI_v1.22.1.md) | Plus |
| v1.23.0 | **file dell'utente sulla microSD** (fatta) | tutti i file dell'utente sulla microSD, la flash interna solo per il record dello stato di lavoro; partizione del firmware fino a 0xEFC000 (budget 90 % = 14 141 030 B, soffitti 0x3E0000 e 0x401000 finché ci sono le migrazioni); copia dei file della flash della v1.22.1 sulla scheda con i conflitti in `PICOCALC/FLASHOLD`, [reports/ANALISI_FONTI_v1.23.0.md](../reports/ANALISI_FONTI_v1.23.0.md) | Plus |
| v1.24.0 | **Recursion** (5-45…5-49, fatta) e **migrazioni della flash interna tolte** | tre successioni an bn cn, tipi an = f(n), an+1, an+2, origine a0/a1, tabella a passi con Σ, GPH-CON/PLT, PHASE, WEB a linee con il giudizio di convergenza, TRACE/ZOOM/SKETCH, Dual Screen T+G, VARS › RECURSION; Recursion **Available**. Niente più copia del LittleFS della v1.22.1 né importazione della v1.8.0: nessun soffitto, budget del 90 % unico limite; avviso in sola lettura per chi salta la v1.23.0, [reports/ANALISI_FONTI_v1.24.0.md](../reports/ANALISI_FONTI_v1.24.0.md) | Plus |
| v1.25.0 | **geometria analitica del piano in Geometry** (fatta, PR #9 unita in `5f6a30a`, tag `v1.25.0`; scelta del proprietario al posto di Dyna Graph) | punti notevoli, rette e circonferenze da equazione, tangenti, due circonferenze, fasci, coniche con gli elementi legati, luoghi riconosciuti, 32 misure nuove, Formule con i risultati esatti, `.pcgeo` v3; modulo comune delle coniche `fx::conicmath` (anche per Conic Graphs), [reports/ANALISI_FONTI_v1.25.0.md](../reports/ANALISI_FONTI_v1.25.0.md) | Plus |
| v1.26.0 | **Dyna Graph** (5-42…5-44, fatta, PR #10 dal branch `claude/charming-lamport-o8enbn`, tag `v1.26.0`) | lista condivisa con Graph (Y=, r=, Param) con la selezione propria, BUILT-IN, VAR/SEL/SET/SPEED, Stop&Go, Cont/Stop, AC con il menu della velocità, Locus, Y=Draw Speed, Fade I/O, Dynamic Graph Memory e DYNA MEM, D SelOn/D Var/…/DrawDyna anche nel CATALOG, `.pcdyna` e sezione `0x0105` v2; Dyna Graph **Available**, [reports/ANALISI_FONTI_v1.26.0.md](../reports/ANALISI_FONTI_v1.26.0.md) | Plus |
| v1.27.0 | **Conic Graphs** (5-48/5-49, 5-59…5-61, Modify 5-36…5-38; fatta, PR #11 dal branch `claude/eloquent-meitner-ykb4h4` unita in `800b325`, tag con la conferma del proprietario) | RECT (9 modelli), POL e PARAM con tutti i modelli delle liste, coefficienti con le condizioni, MODIFY, FORMAT, G-SOLVE per tipo (anche sulle forme POL e PARAM), TRACE, ZOOM, SKETCH, PAN, V-Window e Setup condivisi, strisce di eActivity, voce CONICS in MEMORY, `.pcconic` e sezione `0x0108` v2 (sul modulo comune `fx::conicmath` della v1.25.0) → Available, [reports/ANALISI_FONTI_v1.27.0.md](../reports/ANALISI_FONTI_v1.27.0.md) | Plus |
| v1.28.0 | **Financial** (cap. 7; fatta, PR #12 unita in `8ea7717`, tag `v1.28.0`) | menu a due schermate, SET UP (Payment, Date Mode 365/360, Periods/YR., Graph Color), Simple, Compound, Cash Flow su List n, Amortization, Conversion, Cost/Sel/Margin, Days con 360 giorni, Depreciation SL/FP/SYD/DB con TABLE, Bond PRC/YLD con MEMO, GRAPH con TRACE e FORMAT, OPTN › FINANCE e VARS › FINANCE, Bond_PRC/Bond_YLD e comandi di SET UP in Run-Matrix e Program, `.pcfin` e sezione `0x010B` v2 → Available, [reports/ANALISI_FONTI_v1.28.0.md](../reports/ANALISI_FONTI_v1.28.0.md) | Plus |
| v1.29.0 | **Spreadsheet** (cap. 9; fatta, PR #13 dal branch `claude/inspiring-dirac-tenqdj` unita in `0f980cf`, tag `v1.29.0`) | costanti, testi e formule come nel manuale, GRAB, CLIP, JUMP, SEQ, FILL, SORT, INSERT, DELETE, CLEAR, CellIf…CellProd, FORMAT, CONDIT, GRAPH e CALC con le schermate di Statistics e Color Link, STORE e RECALL, CSV, Auto Save sulla microSD, striscia, S-SHEET in MEMORY, STORE › S-SHT in Geometry, `.pcsheet` e sezione `0x0103` v2 → Available, [reports/ANALISI_FONTI_v1.29.0.md](../reports/ANALISI_FONTI_v1.29.0.md) | Plus |
| v1.30.0 | **Picture Plot** (cap. 15; fatta, PR #15 dal branch `claude/wizardly-johnson-yinzzg` unita in `b4b5bdf`, tag `v1.30.0`) | immagini e flipbook `.pcbook` con la lista dei file e MAKE, Plot con un punto per fotogramma, UNDO, EDIT, PLAY, Plot List con il tempo T, STORE e RECALL, AXTRANS T-Y/T-X, regressioni e Y=f(x) sopra l'immagine con le schermate di Graph (`GraphHost`) e Statistics, Fade I/O, SET UP, file compagno `.pcplot` v2, sezione `0x0111` v2, PICTPLOT in MEMORY, `tools/pict_tool.py` → Available, [reports/ANALISI_FONTI_v1.30.0.md](../reports/ANALISI_FONTI_v1.30.0.md) | Plus |
| v1.31.0 | **Memory, System e Link** (cap. 11–13; fatta, PR #17 dal branch `claude/dreamy-volta-qo3jgl` unita in `58a7eeb`, tag `v1.31.0`) | memoria principale voce per voce e file `.pcmem`, STRGMEM, BACKUP, OPT; risparmio energetico, lingua, RESET, nome utente; Link v2, due PicoCalc con un cavo USB-C – USB-C, disco USB con `@MainMem`, schermo dal vivo, CAPTURE ovunque, Examination → Available, [reports/ANALISI_FONTI_v1.31.0.md](../reports/ANALISI_FONTI_v1.31.0.md) | Plus |
| v1.32.0 | **Distribution** (cap. 18; fatta, branch `claude/tender-planck-o9p9jt`, PR #18 unita in `6629ac2`, tag `v1.32.0`) | otto distribuzioni con Tail, grafico con ricalcolo e inversa, colori, sfondo, PICTURE, Fade I/O; estensioni: anteprima, LIMIT, TABLE, striscia; Statistics › DIST con GphColor, P-CAL, L.List e WARNING; sezione `0x0117` v2; **motore delle distribuzioni corretto sulle due schede** → Available, [reports/ANALISI_FONTI_v1.32.0.md](../reports/ANALISI_FONTI_v1.32.0.md) | Plus (motore: entrambe) |
| v1.33.0 | **CAS**, fase A (fatta, branch `claude/tender-albattani-7r2pmf`, PR #19 unita in `b017130`, tag `v1.33.0`) | calcolo simbolico con il motore Giac modificato, voci CA-01…CA-50: algebra, derivate, integrali, limiti, sviluppi, somme, equazioni, disequazioni, sistemi lineari; ogni risultato ricontrollato; foglio di lavoro, `.pccas`, sezione `0x0118` → **Base**, [reports/PROGETTO_CAS.md](../reports/PROGETTO_CAS.md), [reports/SVILUPPO_v1.33.0.md](../reports/SVILUPPO_v1.33.0.md). Manca la misura dei tempi sulla scheda | Plus |
| v1.34.0 | **CAS**, fase B (fatta, branch `claude/optimistic-thompson-f7kczy`, PR #20 unita in `7418488`) | STUDY con il grafico, STEPS, `factor` in più lettere, sistemi non lineari, disequazioni trascendenti, matrici, equazioni differenziali, complessi, CATALOG, striscia di eActivity, modulo Python, collegamenti con Graph, Equation, Table, Mat A–Z, Conic Graphs, Geometry e Program (CA-12 e CA-51…CA-66) → **Available**, [reports/SVILUPPO_v1.34.0.md](../reports/SVILUPPO_v1.34.0.md). Manca la misura dei tempi sulla scheda | Plus |
| **v1.35.0** | **CAS completo** (fatta, branch `claude/hopeful-noether-rvgjho`, PR #21 da unire, tag con la conferma del proprietario) | corretti i limiti della v1.34.0 (nomi sconosciuti, valori assoluti, parametri, funzioni miste, sistemi di disequazioni); passaggi per matrici, equazioni differenziali, sistemi; equazioni differenziali, algebra lineare, vettori, più variabili, serie, trasformate (CA-67…CA-96), [reports/SVILUPPO_v1.35.0.md](../reports/SVILUPPO_v1.35.0.md). Manca la misura dei tempi sulla scheda | Plus |
| v1.36.0 | chiusura: revisione completa e recap | proposta: rilettura dell'intera tabella di parità con la **guida 3.60** (le analisi fino alla v1.31.0 usano la 3.00 in italiano; per Statistics › DIST erano sfuggite sette voci), pulizia dei documenti, recap; punti di partenza in `CONTINUE.md` §2.0 | entrambe |

La v1.18.0 (Statistics), la v1.19.0 (Geometry), la v1.20.0 (Program in C,
C++ e C#), la v1.21.0 (Java, Program **Available**), la v1.22.0 (Python
**Available**) e la v1.22.1 (Graph e Table alla parità, CONVERSION completo,
catalogo delle costanti) sono fatte
([reports/SVILUPPO_v1.18.0.md](../reports/SVILUPPO_v1.18.0.md),
[reports/SVILUPPO_v1.19.0.md](../reports/SVILUPPO_v1.19.0.md),
[reports/SVILUPPO_v1.20.0.md](../reports/SVILUPPO_v1.20.0.md),
[reports/SVILUPPO_v1.21.0.md](../reports/SVILUPPO_v1.21.0.md),
[reports/SVILUPPO_v1.22.0.md](../reports/SVILUPPO_v1.22.0.md),
[reports/SVILUPPO_v1.22.1.md](../reports/SVILUPPO_v1.22.1.md)). La **v1.23.0**
porta tutti i file dell'utente sulla microSD e allarga la partizione del
firmware ([reports/SVILUPPO_v1.23.0.md](../reports/SVILUPPO_v1.23.0.md)): le
versioni successive **scalano di uno** (Recursion v1.24.0 … chiusura
v1.32.0). La **v1.24.0** porta Recursion alla parità e toglie le migrazioni
della flash interna ([reports/SVILUPPO_v1.24.0.md](../reports/SVILUPPO_v1.24.0.md)).
La **v1.25.0** porta in Geometry la geometria analitica completa del piano
([reports/SVILUPPO_v1.25.0.md](../reports/SVILUPPO_v1.25.0.md)): le versioni
successive **scalano di uno** (Dyna Graph v1.26.0 … chiusura, ora v1.35.0). La
**v1.26.0** porta Dyna Graph alla parità ed è Available
([reports/SVILUPPO_v1.26.0.md](../reports/SVILUPPO_v1.26.0.md)), sul branch
`claude/charming-lamport-o8enbn` (base `main` = `5f6a30a`), unita con la
PR #10 e pubblicata con il tag `v1.26.0`. La
**v1.27.0** porta Conic Graphs alla parità ed è Available
([reports/SVILUPPO_v1.27.0.md](../reports/SVILUPPO_v1.27.0.md)), sul branch
`claude/eloquent-meitner-ykb4h4` (base `main` = `af59b99`), unita con la
PR #11 (`800b325`), tag `v1.27.0`. La **v1.28.0** porta Financial alla parità ed è Available
([reports/SVILUPPO_v1.28.0.md](../reports/SVILUPPO_v1.28.0.md)), sul branch
`claude/bold-planck-gk3piw` (base `main` = `800b325`), unita con la PR #12
(`8ea7717`), tag `v1.28.0`. La
**v1.29.0** porta Spreadsheet alla parità ed è Available
([reports/SVILUPPO_v1.29.0.md](../reports/SVILUPPO_v1.29.0.md)), sul branch
`claude/inspiring-dirac-tenqdj` (base `main` = `8ea7717`), unita con la PR #13
(`0f980cf`) e con i documenti della PR #14 (`990d88f`), tag `v1.29.0`.
La **v1.30.0** porta Picture Plot alla parità ed è
Available ([reports/SVILUPPO_v1.30.0.md](../reports/SVILUPPO_v1.30.0.md)), sul
branch `claude/wizardly-johnson-yinzzg` (base `main` = `990d88f`), unita
con la PR #15 (`b4b5bdf`), tag `v1.30.0`. La **v1.31.0** porta Memory, System e Link alla
parità ([reports/SVILUPPO_v1.31.0.md](../reports/SVILUPPO_v1.31.0.md)), sul branch
`claude/dreamy-volta-qo3jgl` (base `main` = `b4b5bdf`), unita con la PR #17
(`58a7eeb`), tag `v1.31.0`.

**Budget della Plus nella v1.31.0**: immagine di **4 572 080 B** (+266 120 B sulla
v1.30.0), restano **9 568 950 B** nel budget del 90 %.

**Budget della Plus nella v1.30.0**: immagine di **4 305 960 B** (+66 240 B sulla
v1.29.0), restano **9 835 070 B** nel budget del 90 %.

**Budget della Plus nella v1.29.0**: immagine di **4 239 720 B** (+158 440 B sulla
v1.28.0), restano **9 901 310 B** nel budget del 90 %.

**Budget della Plus nella v1.28.0**: immagine di **4 081 280 B** (+52 148 B
sulla v1.27.0), restano **10 059 750 B** nel budget del 90 %; l'immagine
supera la riga informativa 0x3E0000: il controllo in sola lettura del record
della v1.8.0 non è più attivo (chi salta la v1.23.0 passa prima dalla
v1.23.0, come detto dalla v1.24.0).

**Budget della Plus nella v1.27.0**: immagine di **4 029 132 B** (+43 572 B
sulla v1.26.0), restano **10 111 898 B** nel budget del 90 %; il controllo in
sola lettura del record della v1.8.0 resta attivo per altri **34 100 B**
(riga 0x3E0000, non un soffitto).

**Budget della Plus nella v1.26.0**: immagine di **3 985 560 B** (+34 856 B
sulla v1.25.0), restano **10 155 470 B** nel budget del 90 %; il controllo in
sola lettura del record della v1.8.0 resta attivo per altri **77 672 B**
(riga 0x3E0000, non un soffitto: chi salta la v1.23.0 deve comunque passare
prima dalla v1.23.0).

**Budget della Plus dalla v1.24.0**: la partizione arriva a 0xEFC000 e
l'**unico limite** è il budget del 90 % (**14 141 030 B**): la v1.24.0 non
contiene più le migrazioni, quindi non ci sono soffitti. Con la v1.24.0
(3 777 160 B) restano **10 363 870 B**. Il controllo in sola lettura per chi salta
la v1.23.0 funziona finché l'immagine resta sotto 0x3E0000 (4 063 232 B):
oltre, la regione si spegne e l'avviso non compare più (le note di rilascio
della v1.24.0 dicono di passare prima dalla v1.23.0). Nella v1.23.0 i soffitti
erano 0x3E0000 e 0x401000 (restavano 288 824 B). Prima
della v1.23.0: immagine di 3 758 596 B, 16 277 B sotto il 90 % di 4 MiB. La v1.22.1 ha già usato la
«prima riserva» (controller di Python a `-Os`, con la riduzione della tela
spostata nel nucleo) e il codice freddo (editor naturale, cronologia di
Run-Matrix, diagnostica, avvio, Link, file, HTTPS, widget, comandi grafici):
le riserve misurate che restano sono motori di calcolo (`equation.cpp`
−25,7 KB, `stat_engine.cpp` −24,1 KB, `statistics.cpp` −12,2 KB,
`exact.cpp` −11,6 KB a `-Os`), da valutare con i tempi sul Cortex-M33;
l'ordine delle versioni successive è una proposta da confermare all'inizio di ognuna (cosa manca a ogni modalità Base è
nel campo `missing` del registro e in [FEATURE_MATRIX.md](../FEATURE_MATRIX.md)).
E-CON4 resta External.

Il **Raspberry Pi Pico 2 W è congelato alla v1.16.0**: le versioni successive
aggiungono funzioni solo alla Pimoroni Pico Plus 2 W; sul Pico 2 W entrano
soltanto correzioni di errori condivise (controllo in `architecture_test`, che
fallisce se cambia l'insieme delle modalità aperte del Pico 2 W). Le prove su
hardware continuano la numerazione: la v1.20.0 arriva a HW-313, la v1.21.0 a
HW-333, la v1.22.0 a HW-353, la v1.22.1 a HW-371. Nella v1.22.1 l'immagine del
Pico 2 W cresce di 13 556 B senza funzioni nuove (disegno di Graph e Table
spostato nel modulo condiviso `graph_view.cpp`; comportamento identico alla
v1.22.0, 245 schermate del simulatore uguali pixel per pixel).

La v1.14.0 completa il **3D Graph** (capitolo 16 del manuale fx-CG50: modelli
Line, Plane, Sphere, Cylinder, Cone, grafici Z=, Param, Rot X/Y, V-Window con
θ e φ, Setup, FORMAT, 3D G-Mem e V-Mem, rotazione e viste, TRACE, G-Solve
CROSS/INTSECT/RELATION; [GRAPH3D.md](../GRAPH3D.md),
[reports/SVILUPPO_v1.14.0.md](../reports/SVILUPPO_v1.14.0.md)). La v1.13.1 corregge gli errori trovati nella revisione completa della v1.13.0
([reports/ERRORI_v1.13.1.md](../reports/ERRORI_v1.13.1.md)); restano aperti i
punti A1–A6 di quel documento (A2: precisione di HypergeoPD con argomenti
tutti grandi; A3: risultati sotto 1E−99 in Run-Matrix da verificare su una
fx-CG50; A5: collaudo fisico; A6: SOLVER di EQUATION con SolveN/FMin/FMax
nell'equazione, Time Out solo dopo un calcolo lungo).

Il progetto **non** ha la parità con la Casio fx-CG50 e non va presentato come
tale: le tabelle sotto elencano ciò che manca. Fanno eccezione **Run-Matrix**
(dalla v1.13.0, [reports/SVILUPPO_v1.13.0.md](../reports/SVILUPPO_v1.13.0.md)),
**Statistics** (dalla v1.18.0 sulla Plus, [STATISTICS.md](../STATISTICS.md), [reports/SVILUPPO_v1.18.0.md](../reports/SVILUPPO_v1.18.0.md)),
**Geometry** (dalla v1.19.0 sulla Plus, [GEOMETRY.md](../GEOMETRY.md), [reports/SVILUPPO_v1.19.0.md](../reports/SVILUPPO_v1.19.0.md)),
**EQUATION** (dalla v1.12.0, [reports/SVILUPPO_v1.12.0.md](../reports/SVILUPPO_v1.12.0.md))
**3D Graph** (dalla v1.14.0, [reports/SVILUPPO_v1.14.0.md](../reports/SVILUPPO_v1.14.0.md))
ed **eActivity** (dalla v1.16.0, [reports/SVILUPPO_v1.16.0.md](../reports/SVILUPPO_v1.16.0.md)),
con ogni voce della tabella di parità presente o documentata come differenza
inevitabile; dopo sono arrivate alla parità, sulla Plus, anche Program, Python, Graph e Table, Recursion, Dyna Graph, Conic Graphs, Financial, Spreadsheet, Picture Plot (v1.30.0), **Memory, System e Link** (v1.31.0) e **Distribution** (v1.32.0): nessuna modalità è più **Base**. Il documento storico
`archive/CG50_PARITY_ROADMAP.md` descrive gli obiettivi delle versioni precedenti.
La v1.9.0 ha unito la v1.8.0 al supporto del Pimoroni Pico Plus 2 W
([reports/CONSOLIDAMENTO_v1.9.0.md](../reports/CONSOLIDAMENTO_v1.9.0.md)); la
v1.10.0 ha aggiunto a Run-Matrix matrici, vettori e liste, l'editor
MAT/VCT, Math/Line, CLIP, parentesi colorate e il cursore sugli errori
([reports/SVILUPPO_v1.10.0.md](../reports/SVILUPPO_v1.10.0.md)); la v1.11.0 ha
completato Run-Matrix: List 1–26 e sottonomi, CSV, MatAns/ListAns,
celle esatte e complesse, INS/⌟/scorrimento in Line, SHIFT+INS, simboli
ingegneristici, Simp, Base-N intera e comandi grafici
([reports/SVILUPPO_v1.11.0.md](../reports/SVILUPPO_v1.11.0.md)); la v1.12.0
ha completato EQUATION (SIML, POLY, SOLVER, VARS › EQUATION;
[EQUATION.md](../EQUATION.md), [reports/SVILUPPO_v1.12.0.md](../reports/SVILUPPO_v1.12.0.md)); la v1.13.0
(`main`) ha completato la parità di Run-Matrix: List "nome" e List File, P/E e ENG,
Simplify Manual, Base-N completa, tutti i comandi grafici, round trip
Math/Line, CALC/PROB/STAT/CONVERT/TVM, CATALOG e CAPTURE
([reports/SVILUPPO_v1.13.0.md](../reports/SVILUPPO_v1.13.0.md)). Le release
successive si creano solo quando i rispettivi incrementi sono completati e
verificati. La matrice di parità di GRAPH è in
[GRAPH_PARITY.md](../GRAPH_PARITY.md).

## 0. Recap e fondamenta delle applicazioni

Il recap della v1.14.0 con la parità modalità per modalità è in
[reports/RECAP_v1.14.0.md](../reports/RECAP_v1.14.0.md). Prima di realizzare le
modalità mancanti, la v1.15.0 mette le basi comuni (budget per scheda, record
v11 a sezioni estensibili, file tipizzati, guscio delle modalità, grafico 2D con
Dual Screen, espressioni con variabili legate, lavoro a passi interrompibile,
editor multiriga, nucleo dell'interprete, studio di MicroPython); seguono le
modalità una per versione, dalla più piccola e più riusata alla più grande.

## 1. Collaudo su hardware (priorità massima, richiede la PicoCalc)

Nessuna funzione è stata provata sulla PicoCalc, né con il Pimoroni Pico Plus 2 W
né con il Pico 2 W. Procedure in [HARDWARE_TEST_v1.9.0.md](../HARDWARE_TEST_v1.9.0.md)
(PSRAM: rilevamento, self-test, frequenza, convivenza con la cache XIP e le
scritture flash; partizioni della flash da 16 MB; JEDEC ID; 3D; prestazioni con
i limiti della PSRAM; guasti), [HARDWARE_TEST_v1.8.0.md](../HARDWARE_TEST_v1.8.0.md)
e [HARDWARE.md](../HARDWARE.md#collaudo-consigliato-sul-dispositivo): display
(RGB666/RGB565, orientamento), tastiera (codici, ripetizione, tempi I2C), flash
(salvataggio, blackout), batteria, Wi-Fi/TLS/relay, stabilità. Per Run-Matrix:
tempi di risposta della valutazione esatta (fattorizzazione di radicandi grandi)
e del ricalcolo della cronologia (40 righe sul Pico 2 W, 200 sulla Plus). Per GRAPH: tempi del disegno
incrementale (600 valutazioni per ciclo), reattività della tastiera durante il
disegno, colori delle curve e dei riempimenti sul pannello, memoria libera con
20 grafici e immagini di sfondo. Per la microSD (SPI0, GP16–19, GP22):
inizializzazione di schede SDHC e SDXC exFAT reali, clock massimo affidabile,
estrazione durante il salvataggio, progetti scritti dal PC.

## 2. Prossima sessione (proposta)

Il collaudo software di GRAPH e della microSD e il completamento di TABLE
sono stati fatti nella v1.8.0 (rapporto
[reports/SESSIONE_v1.8.0_COLLAUDO_TABLE.md](../reports/SESSIONE_v1.8.0_COLLAUDO_TABLE.md));
la v1.9.0 ha aggiunto il supporto della Pico Plus 2 W, il 3D Graph e le liste da
999 elementi sulla Plus; la v1.10.0 le matrici, i vettori e le liste in
Run-Matrix con l'editor MAT/VCT e quattro voci del Punto 3. Restano, in ordine:

| # | Voce | Note |
|---|---|---|
| 0 | **Esito del collaudo fisico** della v1.13.1 sulla Pico Plus 2 W | procedure [HARDWARE_TEST_v1.13.1.md](../HARDWARE_TEST_v1.13.1.md), [HARDWARE_TEST_v1.13.0.md](../HARDWARE_TEST_v1.13.0.md), [HARDWARE_TEST_v1.12.0.md](../HARDWARE_TEST_v1.12.0.md), [HARDWARE_TEST_v1.11.0.md](../HARDWARE_TEST_v1.11.0.md), [HARDWARE_TEST_v1.10.0.md](../HARDWARE_TEST_v1.10.0.md), [HARDWARE_TEST_v1.9.0.md](../HARDWARE_TEST_v1.9.0.md) e [HARDWARE_TEST_v1.8.0.md](../HARDWARE_TEST_v1.8.0.md); correggere i KO prima del resto e aggiornare a TESTED ON HARDWARE solo le voci provate |
| 1 | Dual Screen G+G (COPY, SWAP), GtoT e T+G, Graph to Table | **fatti nella v1.22.1** (Plus) |
| 2 | Dyna Graph, Recursion, Conic Graphs | **fatti** (v1.26.0, v1.24.0, v1.27.0; Plus) |
| 3 | FORMAT durante lo SKETCH | **fatto nella v1.22.1** (Plus; i suffissi angolari °/ʳ/ᵍ sono fatti nella v1.13.0) |
| 4 | Completamenti di matrici e liste | **fatti nella v1.10.0 e nella v1.11.0**: matrici/vettori/liste nel parser, editor MAT/VCT, List 1–26 e sottonomi, CSV, MatAns/ListAns, celle esatte e complesse; **v1.13.0**: List File 1–6, `List "nome"` nei calcoli, RanList#/RanSamp# e tutte le funzioni di lista |
| 5 | Punto 3: Natural V.P.A.M. ↔ formato lineare | **fatto** (v1.10.0–v1.13.0), dettaglio sotto |

### Punto 3: Natural V.P.A.M. ↔ formato lineare

Stato (v1.13.0): tutte le voci sono fatte. Editor e parser condividono `ast::Node`; l'editor produce
il testo lineare canonico (`ast::serialize`) e lo reimporta strutturalmente
(`NaturalEditor::setExpression`); Run-Matrix usa solo questa pipeline. Le voci
1, 3, 4, 6 e 8 sono state fatte nella v1.10.0 (con i limiti scritti accanto):

| # | Voce | Note |
|---|---|---|
| 1 | Impostazione **Input/Output Math/Line** (SET UP) | **fatto (v1.10.0)**; INS, ⌟ e risultati scorrevoli nella v1.11.0 |
| 2 | Round-trip garantito testo ↔ albero | **fatto (v1.13.0)**: `Group` per le parentesi che contengono modelli, `root(n,x)` con qualsiasi indice, modello d²/dx², Σ/Π con variabile e passo; corpus `serialize(import(t)) == t` in `editor_v112_test` |
| 3 | Cursore sul punto dell'errore dopo EXIT | **fatto (v1.10.0)**: `ErrorLocation`, `ast::SerializeMap`, `NaturalEditor::markError` |
| 4 | Selezione parziale CLIP (copia/taglia di un intervallo) | **fatto (v1.10.0)**, con le parentesi sempre bilanciate |
| 5 | SHIFT+INS: usare un'espressione esistente come argomento di un modello | **fatto (v1.11.0)** |
| 6 | Colori delle parentesi per livello (blu, rosso, verde, magenta, nero) | **fatto (v1.10.0)**: `NaturalDrawOp::color`, `math::Palette` |
| 7 | Regola del segno × obbligatorio prima di una frazione e parentesi implicite (`2 1/3` → `2(1/3)` nel lineare) | **fatto (v1.13.0)**: `ast::impliedFraction` |
| 8 | Modelli MAT/VCT modificabili nell'editor | **fatto (v1.10.0)** (fino a 6×6) |
| 9 | Visualizzazione in Graph/Table/Equation delle espressioni con gli stessi modelli | **fatto**: `math_renderer` condiviso (Graph/Table v1.10.0, Equation v1.12.0) |

Non anticipato in questa sessione per non interferire: nessuna modifica al
formato canonico del testo lineare esistente (salvo l'aggiunta di `mixed(…)` e
del suffisso periodico `_cifre`, già coperti da test di round-trip).

## 3. Motore matematico

| Funzione | Note |
|---|---|
| ~~Matrici, vettori e liste come valori del parser; MAT/VCT/List in Run-Matrix~~ | **fatto nella v1.10.0** (List 1–26 dalla v1.11.0) |
| ~~Simboli ingegneristici, Simp, Base-N intera, comandi grafici di Run-Matrix~~ | **fatti nella v1.11.0**, completati nella v1.13.0 |
| ~~Base-N completa (A–F in Hex, liste e matrici, bit per base)~~ | **fatto nella v1.13.0** |
| ~~Simboli P/E, ENG→/←ENG~~ | **fatto nella v1.13.0** |
| ~~Simplify Manual~~ | **fatto nella v1.13.0** (regole del manuale) |
| ~~RanList#, RanSamp#, Ran# con sequenze~~ | **fatto nella v1.13.0** |
| ~~SolveN, FMin/FMax, distribuzioni, CONVERT, TVM~~ | **fatto nella v1.13.0** (`calc_library`) |
| Derivate/integrali simbolici, limiti | fuori dall'ambito: la fx-CG50 non ha un CAS |

## 4. Modalità

Stato e progetto di ogni modalità in [APPLICATIONS_ARCHITECTURE.md](../APPLICATIONS_ARCHITECTURE.md).

| Modalità | Contenuto da realizzare |
|---|---|
| Statistics | **parità completata nella v1.18.0** sulla Plus ([STATISTICS.md](../STATISTICS.md)), DIST completato nella v1.32.0 con la guida 3.60 (ST-01…ST-07); il resto del capitolo 6 va riletto con la 3.60 (v1.35.0). Il Pico 2 W congelato resta alla v1.16.0. Differenze inevitabili: frequenze intere, Sin/Logistic con un metodo iterativo proprio, ANOVA a due vie bilanciata |
| Distribution | **parità completata nella v1.32.0** sulla Plus ([DISTRIBUTION.md](../DISTRIBUTION.md), DS-01…DS-81); differenze inevitabili D1–D7 di [reports/ANALISI_FONTI_v1.32.0.md](../reports/ANALISI_FONTI_v1.32.0.md); voci V1–V11 da confermare con una fx-CG50 |
| CAS | non c'è sulla fx-CG50: estensione. **Available nella v1.34.0** sulla Plus ([CAS.md](../CAS.md), CA-01…CA-66) |
| Graph | **parità completata nella v1.22.1** sulla Plus ([GRAPH_PARITY.md](../GRAPH_PARITY.md)): Dual Screen G+G e GtoT con COPY e SWAP, Graph to Table, FORMAT nello SKETCH; i comandi grafici di Run-Matrix sono completi dalla v1.13.0. Il Pico 2 W congelato resta senza Dual Screen |
| Table | **parità completata nella v1.22.1** sulla Plus ([TABLE.md](../TABLE.md)): Dual Screen T+G con i due riquadri, LISTMEM con 999 elementi. Il Pico 2 W congelato resta senza Dual Screen e a 255 elementi |
| Equation | **parità completata nella v1.12.0** ([EQUATION.md](../EQUATION.md)); restano come estensioni: interfaccia per i sistemi di disequazioni; forme esatte di quozienti complessi (`1/(1+i)`) e delle radici cubiche |
| Recursion | **parità completata nella v1.24.0** sulla Plus ([RECURSION.md](../RECURSION.md)); estensione: giudizio scritto della ragnatela; Dual Screen T+G in alto e in basso come Graph e Table |
| Dyna Graph | **parità completata nella v1.26.0** sulla Plus ([DYNA_GRAPH.md](../DYNA_GRAPH.md)); differenze inevitabili D1–D7 di [reports/ANALISI_FONTI_v1.26.0.md](../reports/ANALISI_FONTI_v1.26.0.md) (schermo, tasti, al più 100 grafici, pause a tempo, DYNA MEM nel record e nel `.pcdyna`, lettere R T X Y E I non coefficienti) |
| Conic Graphs | **parità completata nella v1.27.0** sulla Plus ([CONIC_GRAPHS.md](../CONIC_GRAPHS.md)); differenze inevitabili D1–D9 di [reports/ANALISI_FONTI_v1.27.0.md](../reports/ANALISI_FONTI_v1.27.0.md) (schermo, tasti, CONICS nel record e nel `.pcconic`, icone proprie, parametro scelto dal nucleo, R9 della Base, SKETCH senza Inverse, messaggi, OPTN con la sola PAN) |
| Financial | **Available dalla v1.28.0** (capitolo 7, FN-01…FN-105) |
| Spreadsheet | **parità completata nella v1.29.0** sulla Plus ([SPREADSHEET.md](../SPREADSHEET.md), SS-01…SS-138); differenze inevitabili D1–D9 di [reports/ANALISI_FONTI_v1.29.0.md](../reports/ANALISI_FONTI_v1.29.0.md) |
| Program | **Available dalla v1.21.0** (C, C++, C#, Java; capitolo 8 completo). eActivity: parità dalla v1.16.0 |
| Geometry | **parità completata nella v1.19.0** sulla Plus ([GEOMETRY.md](../GEOMETRY.md)); differenze inevitabili D1–D9 di [reports/ANALISI_FONTI_v1.19.0.md](../reports/ANALISI_FONTI_v1.19.0.md) (grafica propria, tasti, casella anche con OPTN, Clr Constraint non tocca le costruzioni, sfondi `.pcpict`); STORE › S-SHT (D8) c'è dalla v1.29.0 |
| Picture Plot | **parità completata nella v1.30.0** sulla Plus ([PICTURE_PLOT.md](../PICTURE_PLOT.md), PP-01…PP-112); differenze D1–D9 di [reports/ANALISI_FONTI_v1.30.0.md](../reports/ANALISI_FONTI_v1.30.0.md) |
| 3D Graph | **parità completata nella v1.14.0** ([GRAPH3D.md](../GRAPH3D.md)); differenze inevitabili: griglia ≤ 25 e pittore senza PSRAM, tasti della PicoCalc; collaudo su hardware (HW-170…HW-189) |
| Memory, System, Link | **parità completata nella v1.31.0** sulla Plus ([MEMORY.md](../MEMORY.md), [SYSTEM.md](../SYSTEM.md), [LINK.md](../LINK.md), 180 voci); differenze D1–D13 di [reports/ANALISI_FONTI_v1.31.0.md](../reports/ANALISI_FONTI_v1.31.0.md); il protocollo Casio non è supportato. Rimandati: finestra a più trame di Link (velocità), traduzione completa in inglese |
| Python | **parità completata nella v1.22.0** sulla Plus ([PYTHON.md](../PYTHON.md)); differenze inevitabili DP1–DP14 di [reports/SVILUPPO_v1.22.0.md](../reports/SVILUPPO_v1.22.0.md) (MicroPython 1.24.1 invece di 1.9.4 e i suoi limiti rispetto a CPython, disegno ridotto sullo schermo da 320 punti, sequenze di `random`) |
| E-CON4 | non realizzabile (data logger esterno); al più import CSV nelle liste |

## 5. Piattaforma

- microSD: driver SPI + FatFs presenti dalla v1.8.0 (progetti GRAPH, immagini),
  recupero dopo estrazione verificato sul PC, diagnostica SYSTEM → DIAG;
  da collaudare su hardware; da estendere a programmi, documenti e backup del
  workspace; accesso multiblocco (CMD18/CMD25) per file grandi.
- PSRAM: collaudo del timing (oggi valori SparkFun per l'APS6404L) e, se stabile,
  frequenza più alta; `PSRAM_PICOCALC` (PSRAM della mainboard) è solo
  un'interfaccia.
- Gestione energetica: riposo e spegnimento dalla v1.31.0, da collaudare (HW-564…HW-567).
- DMA e clock SPI più alto per il display, se il collaudo lo consente.
- Animazioni di transizione tra le schermate (primitiva già presente).

## 6. AI

- Prova con chiavi reali e misura dei tempi di risposta dal Pico.
- Eventuale streaming della risposta (oggi la risposta arriva intera).
