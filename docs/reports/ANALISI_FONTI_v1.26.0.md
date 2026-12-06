# Analisi delle fonti — v1.26.0: Dyna Graph alla parità

Scritto **prima** del codice della v1.26.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Dyna Graph** dalla Base della v1.17.0 alla
parità completa con le sezioni **5-42…5-44** del manuale fx-CG50 v3.60 (PDF
pp. 183–186) e alle pagine collegate (Setup 1-37, VARS 1-32, comandi 8-20,
8-41, 8-55/8-56, errori α-3, eActivity 10-17/10-22, MEMORY 13-5), così la
modalità passa ad **Available** (niente triangolo ambra, campo `missing`
vuoto).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.25.0
salvo i byte della versione, stessi simboli agli stessi indirizzi, schermate
identiche, `architecture_test` verde con le 23 modalità. Ogni modifica ai
file comuni è dietro `FXAI_BOARD_PICO_PLUS_2W` o `FXAI_MODE_DYNAGRAPH` con il
codice di prima nel ramo `#else`, oppure in file compilati solo per la Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi e dei messaggi); un test per voce; Available solo con la tabella
completa; nessun «TESTED ON HARDWARE» senza prova fisica; schermate nuove
dalla **340**; prove su hardware dalla **HW-441**.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `5f6a30a` (v1.25.0, merge della PR #9) | punto di partenza; build di riferimento delle due schede in un worktree separato (fase 0) |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/DYNA_GRAPH.md, docs/BUILD_STATUS.md, ANALISI_FONTI e SVILUPPO v1.24.0 (Recursion, modello Base → Available sopra Graph), SVILUPPO v1.25.0 (`fx::conicmath`) | regole, struttura, numeri del cancello precedente |
| 3 | `include/dyna.hpp`, `src/dyna.cpp`, `src/apps/dyna_app.cpp`, sezione `0x0105` (`FXAI_MODE_CODEC(dyna…)` in `src/workspace_sections.cpp`), `.pcdyna` (`PCDY` v1, `src/typed_files.cpp`), `DrawDyna` in `src/graph_commands.cpp`, VARS › DYNA (`modeVars.dynaStart/End/Pitch`), striscia «Dynamic Graph» (`src/eactivity.cpp`), voce `missing` di Dyna in `src/app_registry.cpp`, `DynaGraphModel` in `include/app_models.hpp` | la Base della v1.17.0 da portare alla parità |
| 4 | Graph: `include/graph_model.hpp` (Y1–Y20, tipi, colori, stili, Setup), `include/graph_engine.hpp` (`GraphEngine`, `Plot::bindName`, `coefficients`), `include/graph_view.hpp` (cornice, penne, colori), `src/apps/graph_app.cpp` (`kBuiltIn`, FORMAT) | riuso: lista, motore, disegno |
| 5 | **Manuale fx-CG50 v3.60, PDF ufficiale** (`fx-CG50_Soft_v360_EN.pdf`, 678 pagine, scaricato da casio.com; copertina «fx-CG50 (Version 3.60)»). Letto come descrizione del comportamento | 5-42 (PDF 183), 5-43 (184), 5-44 (185), 5-45 in alto (186); 1-32 (VARS › DYNA), 1-37 (Setup: Dynamic Type, Locus, Y=Draw Speed), 5-2 (lista delle relazioni di Graph, Dyna Graph e Table), 5-12 (Fade I/O in Dyna: OPTN F1), 5-38 (BUILT-IN di Graph uguale a quello di Dyna), 8-20 (DrawDyna), 8-41 (Dynamic Graph nei programmi), 8-55/8-56 (menu DYNA, TYPE, LOCUS, Y=SPEED, DISPLAY Dyna dei programmi), α-3 (errori di Graph e Dyna), 10-17/10-22 (striscia Dynamic Graph, DYNA MEM), 13-5 (DYNA MEM nel Memory Manager e in Link) |

La lettura dei tasti negli esempi del manuale usa il font dei tasti di Casio:
nell'estrazione del testo `m` = MENU, `!` = SHIFT, `J` = EXIT, `w` = EXE,
`A` = AC, `f`/`c` = cursore su/giù o le cifre 5/2 secondo il contesto, `b` =
1, `a` = 0, `e` = cursore destro o 4, `d` = cursore sinistro o 3. Gli esempi
sono stati decifrati confrontando i valori (es. «2(SET) c w f w b w J» =
Start 2, End 5, Pitch 1: l'esempio dice «da 2 a 5 con passo 1»).

## 2. Che cosa dice il manuale (riassunto con parole nostre)

**Uso (5-42).** Si sceglie un tipo di funzione dalla lista BUILT-IN (sette
tipi), se serve si cambia il colore con FORMAT, si danno i valori dei
coefficienti e si indica quale coefficiente varia (la *Dynamic Var*), poi
inizio, fine e passo, la velocità, e si disegna. Il Setup dice il *Dynamic
Type*: continuo, oppure arresto automatico **dopo 10 disegni**.

**Velocità (5-42, passo 8).** Quattro: pausa dopo ogni disegno (**Stop&Go**),
metà della normale (**Slow**), normale (**Normal**), doppia (**Fast**), F1–F4
del menu SPEED. Con Stop&Go il primo grafico resta fermo; ogni EXE mostra il
grafico del valore seguente; → (o +) va al valore seguente, ← (o −) al
precedente; EXIT esce dal disegno.

**BUILT-IN (5-42, nota 1; 5-38).** Sette tipi: Y=Ax+B, Y=A(x−B)²+C,
Y=Ax²+Bx+C, Y=Ax³+Bx²+Cx+D, Y=Asin(Bx+C), Y=Acos(Bx+C), Y=Atan(Bx+C). Dopo
TYPE si può scrivere anche una funzione propria. La lista BUILT-IN di Graph
(TOOL › BUILT-IN) è la stessa.

**Errore (5-42).** «Too Many Functions» se per il Dynamic Graph è selezionata
più di una funzione.

**Esempio 1 (5-43).** y = A(x−1)²−1, A da 2 a 5 passo 1, Dynamic Type Stop:
10 disegni «ripete da 1 a 4» (le figure 1→2→3→4 e ritorno): la sequenza dei
valori è 2, 3, 4, 5, 4, 3, 2, 3, 4, 5. Tasti: MENU Dyna; SHIFT F3 V-WIN, F1
INITIAL, EXIT; SHIFT MENU (Setup), giù, F2 Stop, EXIT; F5 BUILT-IN, giù, F1
SELECT (secondo tipo: A(x−B)²+C); SHIFT 5 FORMAT, Black; **F4 VAR**: A=2,
B=1, C=−1; **F2 SET** (Start 2, End 5, Pitch 1, EXIT); **F3 SPEED**, F3
Normal, EXIT; **F6 DYNA**. Quindi: nella lista delle relazioni F5 = BUILT-IN,
F4 = VAR; nella schermata VAR F2 = SET (intervallo), F3 = SPEED, F6 = DYNA.

**Locus (5-43, 5-44).** Con «Locus» On nel Setup i grafici disegnati al
variare del coefficiente restano sovrapposti. Esempio 2: y = Ax (Ax+B con
B=0), A da 1 a 4 passo 1, Setup giù giù F1 On (Locus è la terza voce),
velocità Normal, 10 disegni.

**Graph Calculation DOT Switching (5-44).** Setup «Y=Draw Speed» (quarta
voce): **Norm** disegna tutti i punti dell'asse x (iniziale), **High** uno sì
e uno no (più veloce). Vale solo per i grafici «Dynamic Func Y=».

**Dynamic Graph Memory (5-44, 5-45).** Conserva **un solo insieme** di
condizioni del Dynamic Graph per richiamarle e disegnare subito. Per salvare:
durante il disegno AC porta al **menu di regolazione della velocità**, F5
STORE, conferma F1 Yes. Per richiamare: dalla lista delle relazioni **F6
RECALL** richiama e disegna.

**Setup (1-37).** Dynamic Type {Cont}/{Stop} (continuo / arresto dopo 10
disegni); Locus {On}/{Off}; Y=Draw Speed {Norm}/{High}. **VARS › DYNA
(1-32)**: Start, End, Pitch del coefficiente. **Fade I/O (5-12)**: in Dyna
Graph con OPTN F1. **Lista delle relazioni (5-2)**: la stessa schermata appare
entrando in Graph, Dyna Graph o Table; ogni riga ha il suo colore.

**Programmi (8-20, 8-41, 8-55, 8-56).** `DrawDyna` esegue il disegno con le
condizioni del programma. Sintassi d'esempio: `Y=Type`, `"AX²−3"→Y1`,
`D Var A`, `1→D Start`, `5→D End`, `1→D pitch`, `DrawDyna`. Menu DYNA dei
programmi: **D SelOn**, **D SelOff**, **D Var**, TYPE **Y=Type**,
**r=Type**, **ParamType**; Setup: **LocusOn**, **LocusOff**,
**Y=DrawSpeedNorm**, **Y=DrawSpeedHigh**; DISPLAY › Dyna = DrawDyna. Il menu
SET UP dei programmi non ha un comando per il Dynamic Type.

**Errori (α-3).** «Range ERROR» (V-Window oltre i limiti al ridisegno), «No
Variable» (nessuna variabile nella funzione usata per il Dynamic Graph), «No
item is selected» (disegno senza dati selezionati); dalla 5-42 «Too Many
Functions».

**eActivity (10-17, 10-22).** Striscia «Dynamic Graph» = dati della schermata
del grafico di Dyna Graph; aprendo i `.g1e/.g2e` dei modelli vecchi le DYNA
MEM delle strisce si cancellano. **MEMORY (13-5)**: voce «DYNA MEM» (Dynamic
Graph memory), file `DYNA MEM.g3m` in Link.

**Che cosa il manuale non dice.** Il numero massimo di grafici di una
passata e il relativo messaggio; il colore della traccia del Locus; il
comportamento con Start = End o con il passo di segno sbagliato; che cosa
fanno AC ed EXIT nel menu della velocità; se ZOOM e TRACE ci sono in Dyna
(non sono citati: la sezione ha solo V-Window, Setup, FORMAT, OPTN Fade I/O);
la tabella da formula e i calcoli dal grafico in Dyna (non citati: l'unico
«Graph Calculation» della sezione è il DOT Switching, cioè Y=Draw Speed).
Ogni punto ha una risposta in §5 o una differenza in §6.

## 3. Stato nella v1.25.0 (Base della v1.17.0)

| Che cosa | v1.25.0 |
|---|---|
| Funzione | una sola funzione **propria** di Dyna (testo in `dyna::State::function`), non la lista Y1–Y20 di Graph; solo Y= |
| Coefficiente | lettera A–Z scelta con ◀ ▶, legato solo nel calcolo (memoria A–Z invariata) |
| Intervallo | Start/End/Pitch = VARS › DYNA; >100 grafici Range ERROR, passo nullo o di segno sbagliato Argument ERROR |
| Dynamic Type | Cont = avanti e indietro; **Stop = una passata** (il manuale: 10 disegni) |
| Velocità | Slow, Normal, Fast; **manca Stop&Go**; ←/→ o F1/F2 cambiano la velocità |
| AC | ferma il disegno (EXE riprende); **manca il menu della velocità** con STORE |
| BUILT-IN, Locus, Y=Draw Speed, Dynamic Graph Memory | **mancano** (i sette tipi sono in `graph_app.cpp` per Graph e in `app_models.cpp`, non usati da Dyna) |
| FORMAT, stili, colori | mancano (il grafico è sempre del primo colore) |
| r=, Param | mancano |
| Setup | nessuno (`ownsSetup` vero ma senza schermata) |
| V-Window | F2 V-WIN (sei campi, senza INITIAL/TRIG/STANDRD, senza T) |
| File | `.pcdyna` v1: sezione v1 + Start/End/Pitch |
| Record | sezione `0x0105` v1 (testo, lettera, tipo, velocità) |
| DrawDyna | disegna Y1 con **A** da D Start a D End come grafici dei comandi (al più 10), senza D Var né selezione |
| Striscia | parte `ModeBase + DynaGraph` sola (la funzione propria viaggia nella sezione) |
| MEMORY | nessuna voce |

## 4. Tabella di parità DG-01…DG-40

Stato: **F** fatto, **P** parziale, **M** manca nella v1.25.0. Test: nome del
caso (una voce un caso); `dyna_test` è il nucleo puro (fase 2),
`dyna_flow_test` il controller con i tasti veri (fase 3).

### 4.1 Lista delle relazioni e menu

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-01 | 5-2, 5-42 | All'ingresso la lista delle relazioni **Y1–Y20 condivisa con Graph** (stesse funzioni, tipi, colori e stili; ciò che si scrive in Dyna si vede in Graph e viceversa), intestazione «Dynamic Func»; la **selezione di Dyna è propria** (bit `select` della sezione, i comandi D SelOn/D SelOff, distinti da G-SelOn) | M | lista sopra `ws.functions`; selezione in `dyna::State::select` | `dyna_flow_test` `listSharedWithGraph` |
| DG-02 | 5-42 | F1 **SELECT** alterna la selezione Dyna della riga; ammessi solo Y=, r=, Param (gli altri tipi restano visibili ma non selezionabili: «Invalid graph type») | M | `dyna::canSelect` | `dyna_test` `selectTypes`; `dyna_flow_test` `selectToggle` |
| DG-03 | 5-2 | F2 **DELETE** con conferma Yes/No cancella la riga (come Graph) | M | dialogo di conferma | `dyna_flow_test` `deleteLine` |
| DG-04 | 5-42 n.1, 8-55 | F3 **TYPE**: Y=, r=, Param per la riga; la funzione si scrive dopo il tipo | M | menu TYPE | `dyna_flow_test` `typeMenu` |
| DG-05 | 5-42 | Scrittura e modifica della funzione nella riga (editor di Graph: EXE conferma, la riga si seleziona); Param su due righe Xt/Yt | P | editor in linea come Graph | `dyna_flow_test` `editFunction` |
| DG-06 | 5-42 p.5 | **FORMAT** (SHIFT 5): colore (7) e stile della linea (5) della riga, gli stessi di Graph | M | dialogo FORMAT | `dyna_flow_test` `formatColorStyle` |
| DG-07 | 5-42 n.1, 5-38 | F5 **BUILT-IN**: i sette tipi nell'ordine dell'esempio (il secondo è A(x−B)²+C); F1 SELECT scrive il tipo scelto nella riga evidenziata come Y= e la seleziona per Dyna | M | `dyna::builtinText` (testo canonico), lista | `dyna_test` `builtinTexts`, `builtinValues` (riferimento Python); `dyna_flow_test` `builtinSelect` |
| DG-08 | 5-44 | F6 **RECALL**: richiama la Dynamic Graph Memory e disegna subito; memoria vuota: messaggio | M | DG-27 | `dyna_flow_test` `recallDraws` |

### 4.2 VAR, intervallo, velocità

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-09 | 5-42 p.6, n.2 | F4 **VAR**: i coefficienti della funzione selezionata (lettere diverse dalla variabile x, θ o T), con i valori delle variabili A–Z della memoria, modificabili; EXE passa al seguente | M | `GraphEngine::coefficients`; scrittura in `ws.memory` | `dyna_test` `coefficientsOf`; `dyna_flow_test` `varValues` |
| DG-10 | 5-42 p.6 | F1 **SEL** nella VAR sceglie la **Dynamic Var** tra i coefficienti (segnata); la scelta resta (D Var) | P | `State::variable` | `dyna_flow_test` `varSelectDynamic` |
| DG-11 | α-3 | Nessun coefficiente nella funzione, o D Var assente dalla funzione: **«No Variable»** | M | `dyna::check` | `dyna_test` `errorNoVariable` |
| DG-12 | 5-42 p.7, 1-32 | F2 **SET**: Start, End, Pitch (= VARS › DYNA D Start, D End, D pitch) | F | resta, con EXIT | `dyna_flow_test` `setRange` |
| DG-13 | — (Q5) | Limiti: Pitch nullo o di segno contrario a End−Start → «Argument ERROR»; più di **100** grafici → «Range ERROR»; Start = End → un grafico | F | invariati (D4) | `dyna_test` `frameValuesLimits` (riferimento Python) |
| DG-14 | 5-42 p.8 | F3 **SPEED**: F1 Stop&Go, F2 Slow, F3 Normal, F4 Fast; la scelta resta nella sezione | P | `Speed::StopGo` nuovo | `dyna_flow_test` `speedMenu` |
| DG-15 | 5-42 p.8 (Q6) | Tempi: Slow = metà della Normal, Fast = il doppio (pause tra i grafici 600/300/150 ms) | P | `frameDelayMs` | `dyna_test` `speedRatios` |

### 4.3 Disegno (DYNA)

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-16 | 5-42 p.9 | F6 **DYNA** dalla VAR avvia il disegno sulla V-Window di Graph; ogni grafico calcolato a passi (StepTask), la tastiera sempre pronta | P | `dyna::FrameTask` | `dyna_flow_test` `dynaStarts` |
| DG-17 | 5-42 | Più di una funzione selezionata: **«Too Many Functions»**; nessuna: **«No item is selected»** | M | `dyna::check` | `dyna_test` `errorSelection` |
| DG-18 | 1-37, 5-43 | Dynamic Type **Cont**: avanti e indietro senza fine (Start→End→Start…) | F | `dyna::Sequence` | `dyna_test` `sequenceCont` |
| DG-19 | 1-37, 5-43 | Dynamic Type **Stop**: arresto dopo **10** disegni, avanti e indietro (2,3,4,5,4,3,2,3,4,5 nell'esempio); a fine passata l'ultimo grafico resta, EXE ricomincia, EXIT torna alla VAR | P | `Sequence` (10 disegni) | `dyna_test` `sequenceStopTen` (riferimento Python); `dyna_flow_test` `stopAfterTen` |
| DG-20 | 5-42 n.3 | **Stop&Go**: primo grafico e pausa; EXE il seguente nell'ordine del disegno; → o + il valore seguente, ← o − il precedente (fermi agli estremi); EXIT esce | M | `Sequence::step`, `jump` | `dyna_test` `sequenceStopGo`; `dyna_flow_test` `stopGoKeys` |
| DG-21 | 5-44 (Q7) | **AC** durante il disegno: interrompe il calcolo in corso (Break) e apre il **menu della velocità** (pausa): F1–F4 scelgono la velocità e riprendono; F5 STORE; EXIT o AC chiudono il menu e riprendono | M | menu della velocità | `dyna_flow_test` `acSpeedMenu` |
| DG-22 | 5-42 n.3 | **EXIT** durante il disegno: fine, ritorno alla VAR | P | | `dyna_flow_test` `exitToVar` |
| DG-23 | (Q8) | Sullo schermo il valore del coefficiente («A=2») e, con Graph Func On, la funzione | F | | `dyna_flow_test` `valueShown` |
| DG-24 | 5-42 p.5 | Il grafico usa colore e stile della riga (FORMAT) e il Draw Type del Setup (Connect/Plot) | M | penne di `graph_view` | `dyna_flow_test` `frameColorStyle` |
| DG-25 | 8-55 | Tipi **r=** e **Param** disegnati con Tθmin/Tθmax/Tθptch della V-Window | M | campionamento del nucleo | `dyna_test` `framePolarParam` |
| DG-26 | (Q4) | Il coefficiente variabile è legato solo nel calcolo: la memoria A–Z non cambia; gli altri coefficienti sono le variabili della memoria | F | `Plot::bindName` | `dyna_test` `bindingMemoryUnchanged` |
| DG-27 | 5-42 (Q9) | Valori non definiti (Math ERROR in un punto) interrompono la linea come in Graph; una funzione che non si compila dà il suo errore prima del disegno | P | | `dyna_test` `frameUndefinedPoints` |

### 4.4 Setup, V-Window, Locus

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-28 | 1-37 | Setup (SHIFT MENU) proprio di Dyna: **Dynamic Type** (Cont/Stop), **Locus** (On/Off), **Y=Draw Speed** (Norm/High) nella sezione; poi le voci comuni a Graph (Draw Type, Angle, Coord, Grid, Axes, Label, Graph Func, Background) **condivise** con Graph | M | schermata Setup | `dyna_flow_test` `setupItems` |
| DG-29 | 5-43 | **Locus On**: i grafici già disegnati restano sovrapposti fino alla fine del disegno (avanti e indietro non li cancella); colore della traccia = colore della riga (Q10) | M | cache dei fotogrammi | `dyna_test` `locusFrames`; `dyna_flow_test` `locusOverlay` |
| DG-30 | 5-44 | **Y=Draw Speed High**: un punto sì e uno no dell'asse x (metà delle valutazioni), solo per Y=; r= e Param invariati | M | campionamento del nucleo | `dyna_test` `drawSpeedHigh` (riferimento Python) |
| DG-31 | 5-43 p.2 | **V-Window** (SHIFT F3) di Graph, condivisa: Xmin…Yscale, Tθmin/max/ptch, F1 INITIAL, F2 TRIG, F3 STANDRD | P | | `dyna_flow_test` `vwindowInitial` |
| DG-32 | 5-12 | Sfondo (Setup Background di Graph) dietro il disegno e **OPTN F1 Fade I/O** (← → a passi del 5 %, EXIT) | M | | `dyna_flow_test` `backgroundFade` |

### 4.5 Dynamic Graph Memory

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-33 | 5-44 | **STORE** (F5 del menu della velocità) con conferma Yes/No: un solo insieme di condizioni (Q3); un secondo STORE sostituisce il primo | M | `dyna::Memory` | `dyna_test` `memoryStoreReplace`; `dyna_flow_test` `storeConfirm` |
| DG-34 | 5-44 (Q3) | Che cosa conserva: riga, testo, tipo, colore e stile della funzione, Dynamic Var, valori dei coefficienti, Start/End/Pitch, velocità, Dynamic Type, Locus, Y=Draw Speed, V-Window; il RECALL rimette tutto (anche se nel frattempo funzione o V-Window sono cambiate) e disegna | M | `Memory::capture/apply` | `dyna_test` `memoryRoundtrip` |

### 4.6 Integrazioni

| Voce | Pag. | Comportamento atteso | v1.25.0 | Piano | Test |
|---|---|---|---|---|---|
| DG-35 | 1-32 | VARS › DYNA: Start, End, Pitch richiamati in Run-Matrix e assegnabili (`1→D Start`) | F | invariato | `dyna_test` `varsDyna` |
| DG-36 | 8-20, 8-41, 8-55, 8-56 | Comandi di Run-Matrix e dei programmi: **D SelOn n**, **D SelOff n**, **D Var v**, **Y=Type**, **r=Type**, **ParamType**, **LocusOn**, **LocusOff**, **Y=DrawSpeedNorm**, **Y=DrawSpeedHigh**, **DrawDyna**; DrawDyna apre il disegno di Dyna con le condizioni (EXIT torna a Run-Matrix) | P | `graph_commands.cpp` (Plus) | `dyna_test` `commands`, `catalogCommands` (anche nel CATALOG); `dyna_flow_test` `drawDynaFromRun` |
| DG-37 | 10-17 | Striscia «Dynamic Graph» di eActivity: conserva lo stato di Dyna **e** la parte Graph (funzioni, V-Window); si apre sul disegno | P | parti `ModeBase+Dyna` e `Graph` | `dyna_flow_test` `stripOpensDraw`; `eactivity_test` invariato |
| DG-38 | 13-5 | MEMORY: voce «DYNA MEM» (la Dynamic Graph Memory) visibile e cancellabile | M | voce Plus in `memory_app.cpp` | `dyna_flow_test` `memoryManagerItem` |
| DG-39 | — (Q11) | `.pcdyna` **v2** (le condizioni della Dynamic Graph Memory: funzione, coefficienti, Locus, V-Window…), i **v1** si aprono (la funzione propria va nella riga evidenziata), i più nuovi rifiutati; Link li porta come file tipizzati | P | `encodeFile`/`decodeFile` | `dyna_test` `fileV1V2`; `typed_files_test`; `fuzz_dyna` |
| DG-40 | — (Q12) | Sezione **`0x0105` v2** (la v1 si legge e la sua funzione propria si adotta nella lista); tornando alla v1.25.0 la sezione v2 resta conservata e isolata, Dyna riparte dai valori iniziali senza perdite | P | codec con versione | `dyna_test` `sectionV1V2`; `workspace_v117_test` (record della v1.25.0); `fuzz_modes`, `fuzz_workspace` |

**Voce del registro «tabella da formula».** Il campo `missing` della v1.17.0
cita «la tabella da formula». Il manuale (5-42…5-45) **non** prevede in Dyna
né una tabella né i calcoli dal grafico (G-Solve, TRACE): l'unica funzione di
calcolo della sezione è «Graph Calculation DOT Switching», cioè il Setup
Y=Draw Speed (DG-30). La tabella da formula è della modalità Table (5-32) e
resta lì. Decisione: la voce esce dal campo `missing`; nella schermata del
disegno non ci sono TRACE, ZOOM, G-Solve né tabella (verificato dal caso
`dyna_flow_test` `no_trace_no_table`, che controlla che F1…F6 del disegno
non aprano altro che OPTN/Fade e il menu della velocità).

## 5. Decisioni tecniche (risposte scritte)

**Q1 — Fotogrammi ricalcolati o in cache?** In **cache**: ogni grafico,
calcolato una volta a passi (StepTask), si conserva come polilinea di schermo
(`int16` x,y, `graph::PenUp` per le interruzioni) in un `dyna::FrameCache`
allocato con il pool della PSRAM (`fx::limits`), così il moto avanti e
indietro, il Locus e i ridisegni non rivalutano la funzione. La cache si
svuota se cambiano funzione, coefficienti, V-Window, intervallo, Y=Draw Speed
o Draw Type (chiave = hash delle condizioni).

**Q2 — Limite di memoria.** Totale dei punti della cache =
`graph::maxTotalCurvePoints()` (400 000 punti = 1,6 MB con la PSRAM, 24 000
senza), diviso tra i fotogrammi: ogni grafico ha al più `total / grafici`
punti (con 100 grafici 4 000 punti, più di 12 colonne per punto di una Y= a
piena larghezza: 320 colonne = 640 punti). Un grafico che supera il suo
limite si tronca e lo segnala (come `Curve::truncated` di Graph). Con 100
grafici Y= la cache usa circa 100 × 642 × 4 B ≈ 257 KB.

**Q3 — Formato della Dynamic Graph Memory.** Un insieme (manuale) nella
sezione `0x0105` v2: `u8` presente, `u8` riga (0–19), `u8` tipo, testi Xt e
Yt (≤ 255 B), `u8` colore, `u8` stile, `u8` Dynamic Var, `u8` numero dei
coefficienti (≤ 26) con lettera e `f64`, `f64` Start, End, Pitch, `u8`
velocità, `u8` Dynamic Type, `u8` Locus, `u8` Y=Draw Speed, V-Window (9 ×
`f64`). Il RECALL riscrive la riga d'origine, la seleziona (unica), rimette i
coefficienti nella memoria A–Z e la V-Window, poi disegna.

**Q4 — Coefficienti.** Gli altri coefficienti sono le variabili A–Z della
memoria (la VAR le modifica come sulla calcolatrice); il coefficiente
variabile è legato solo nel calcolo (`Plot::bindName`), come nella v1.17.0:
dopo il disegno la sua variabile ha il valore di prima.

**Q5 — Intervallo.** Il manuale non dà limiti: restano quelli della v1.17.0
(Argument ERROR con Pitch nullo o di segno contrario a End − Start; Range
ERROR oltre **100** grafici, come `DynaGraphModel::MaxFrames`; numero dei
grafici = ⌊(End − Start)/Pitch + 1e−9⌋ + 1, valore k = Start + k·Pitch).

**Q6 — Tempi.** Il manuale dà solo i rapporti (metà, doppio): pausa dopo
ogni grafico Slow 600 ms, Normal 300 ms, Fast 150 ms (la v1.17.0 aveva
800/350/120, non nei rapporti). Il tempo di calcolo del grafico si somma (sul
PC < 1 ms per una Y= a piena larghezza).

**Q7 — AC.** Il manuale: AC durante il disegno porta al menu della velocità.
Il calcolo in corso di un grafico si interrompe (Break dello StepTask) e il
disegno si ferma finché il menu è aperto; F1–F4 scelgono la velocità e
riprendono (dal grafico interrotto, ricalcolato), F5 STORE chiede la
conferma, EXIT o un altro AC chiudono il menu e riprendono alla velocità di
prima.

**Q8 — Testi sullo schermo.** In alto a sinistra «A=2» (lettera e valore
nel formato di Graph), in alto a destra la velocità; con Graph Func On la
funzione nella riga sotto (come Graph).

**Q9 — Errori nei punti.** Come Graph: un punto non definito interrompe la
linea; un errore di sintassi o di compilazione si mostra prima di disegnare.

**Q10 — Colore della traccia del Locus.** Il manuale non lo dice: la
traccia usa **il colore e lo stile della riga** (FORMAT), lo stesso del
grafico corrente, così ciò che si sceglie con FORMAT vale per tutto il
disegno. Il Locus non richiede `conicmath::recognize`: non c'è nulla da
riconoscere, è la sovrapposizione dei grafici.

**Q11 — `.pcdyna` v2.** Stesso contenitore `PCDY` dei file tipizzati con
versione 2; il corpo è la Dynamic Graph Memory di Q3 (un insieme di
condizioni). I v1 (sezione v1 + Start/End/Pitch) si leggono: la funzione
propria diventa una Y= nella riga evidenziata, il coefficiente la Dynamic
Var. Un v2 non si apre nella v1.25.0 (versione più nuova rifiutata dal
contenitore: limite dichiarato nelle note di rilascio).

**Q12 — Sezione `0x0105` v2.** Il primo byte è la versione del formato (1 o
2), così la stessa codifica serve il record, la striscia e i file. v2:
`u8` 2, `u8` Dynamic Var, `u8` Dynamic Type (0 Cont, 1 Stop), `u8` velocità
(0 Slow, 1 Normal, 2 Fast, 3 Stop&Go: i valori della v1 restano), `u8`
Locus, `u8` Y=Draw Speed, `u32` selezione (bit 0–19), `u8` riga
evidenziata, poi la Dynamic Graph Memory (Q3). v1 letta: la funzione propria
resta in `State::legacy` finché la modalità (o DrawDyna) la adotta nella
prima riga vuota (o, se nessuna è vuota, in Y20), selezionata. Tornando alla
v1.25.0 la sezione v2 è «più nuova»: il record la conserva byte per byte
(`preservedSections`) e Dyna riparte dai valori iniziali; ritornando alla
v1.26.0 si rilegge intatta.

**Q13 — Striscia.** La parte della modalità porta la sezione v2; la
striscia «Dynamic Graph» aggiunge la parte Graph (funzioni, V-Window, Setup),
perché le funzioni sono quelle di Graph (D3).

**Q14 — DrawDyna.** Sulla Plus non disegna più grafici dei comandi: controlla
le condizioni (selezione Dyna, D Var, intervallo; errori α-3) e chiede alla
Run-Matrix di aprire Dyna sul disegno (`dyna::State::drawRequest`, non
salvato); EXIT torna a Run-Matrix. Sul Pico 2 W (Dyna assente) il codice di
prima resta nel ramo `#else`.

## 6. Differenze inevitabili

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320: area del grafico 320 × 282 (Graph), non 384 × 216 | pannello della PicoCalc |
| D2 | Tasti: F1–F6, SHIFT, OPTN, VARS, AC, EXIT, EXE e le frecce sono quelli della tastiera della PicoCalc (mappa di `docs/KEYS.md`); + e − funzionano come → e ← in Stop&Go | tastiera |
| D3 | Funzioni condivise con Graph anche nei documenti: la striscia «Dynamic Graph» porta anche la parte Graph | progetto delle parti di eActivity |
| D4 | Al più 100 grafici per disegno (Range ERROR) | memoria della cache; il manuale non dà un limite |
| D5 | Pause tra i grafici a tempo (600/300/150 ms) invece della velocità di disegno della calcolatrice | il Cortex-M33 calcola un grafico molto più in fretta |
| D6 | DYNA MEM nella sezione del record e nel `.pcdyna`, non in `DYNA MEM.g3m` | formati propri del progetto (nessun formato Casio) |
| D7 | Le lettere R, T, X, Y, E, I non sono coefficienti (VAR non le elenca, «No Variable» se D Var è una di esse): sono la variabile e i nomi riservati del parser di Graph (r, T, x, y, esponente, unità immaginaria); i tipi BUILT-IN usano A, B, C, D | parser comune delle espressioni (aggiunta nella fase 2) |

## 7. Tolleranze

- Valori dei fotogrammi: k-esimo = Start + k·Pitch calcolato in `double`
  (nessun accumulo), uguali al riferimento Python **bit per bit**.
- Valori delle funzioni BUILT-IN nei punti di prova: |Δ| ≤ 1e−12·max(1, |y|)
  rispetto a Python (`math.sin`… con radianti).
- Punti di schermo dei grafici: uguali a quelli del campionamento di Graph
  della stessa funzione con il coefficiente sostituito (Y=Draw Speed Norm),
  pixel per pixel.

## 8. Stime

- **Byte** (Plus): nucleo `dyna.cpp` ~10 KB, controller ~30 KB a `-Os`
  (`FXAI_PLUS_UI_SIZE_SOURCES`), comandi ~2 KB: **+40…50 KB** su 3 950 704 B
  (v1.25.0). Resta molto sotto il budget del 90 % (14 141 030 B); la riga
  informativa di 0x3E0000 (oggi 112 528 B liberi) **non** dovrebbe essere
  superata.
- **Tempi sul Cortex-M33** (150 MHz, valutatore ad albero, ~15–30 µs per
  valutazione di un polinomio di terzo grado): Y= a piena larghezza 320
  valutazioni ≈ 5–10 ms per grafico (High: la metà); Param con Tθptch π/60 su
  2π ≈ 121 valutazioni doppie ≈ 5 ms; 100 grafici con il Locus ≈ 1 s di
  calcolo, poi ridisegni dalla cache (100 × 640 segmenti ≈ 20–40 ms). Da
  misurare con HW-441…: sul PC si misura in fase 4.
- **Stack**: nessuna ricorsione nuova; il frame più grande atteso è quello
  del controller (< 1 KB).

## 9. Piano delle fasi

| Fase | Contenuto |
|---|---|
| 2 | nucleo puro `fx::dyna`: BUILT-IN, `check`, `frameValues`, `Sequence` (Cont, Stop 10, Stop&Go), `FrameTask` con High, `FrameCache`/Locus, `Memory`, codifica v1 → v2 di sezione e file, comandi; `dyna_test`, `tests/dyna_reference.py --check` |
| 3 | controller (`dyna_app.cpp` diviso in `dyna_app.cpp` e `dyna_view.cpp`), Setup, V-Window, FORMAT, menu della velocità, OPTN Fade, VARS e comandi in Run-Matrix, striscia, MEMORY, file; `dyna_flow_test`; `apps_init_test`, `base_modes_test`, `base_flow_test`, `workspace_v117_test`; Dyna Available |
| 4 | cancello: due profili anche con i sanitizer, `fuzz_dyna` nuovo e gli harness toccati ≥ 300 s, simulatore (schermate dalla 340, `tests/sim/dyna_v126.txt`), firmware, relay |
| 5 | VERSION 1.26.0, guida `docs/DYNA_GRAPH.md`, rapporti e note |
