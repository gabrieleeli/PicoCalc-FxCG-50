# Analisi delle fonti — v1.30.0: Picture Plot alla parità

Scritto **prima** del codice della v1.30.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Picture Plot** dalla Base della v1.17.0
alla parità completa con il capitolo 15 «Picture Plot» della fx-CG50, così la
modalità passa ad **Available** (niente triangolo ambra, campo `missing`
vuoto).

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.29.0
salvo i byte della versione e della data, stessi simboli agli stessi
indirizzi (`arm-none-eabi-nm`), schermate identiche, `architecture_test`
verde con le 23 modalità. Ogni modifica ai file comuni (`graph_app.cpp`,
`graph_plot.cpp`, `graph_files.cpp`, `statistics_plus_app.cpp`,
`memory_app.cpp`, `typed_files.cpp`, `workspace_sections.cpp`,
`app_registry.cpp`, `eactivity.cpp`…) è dietro `FXAI_MODE_PICTUREPLOT` con il
codice della v1.29.0 nel ramo `#else`, oppure in file compilati solo per la
Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi, dei menu e dei messaggi); un test per voce; Available solo con la
tabella completa; nessun «TESTED ON HARDWARE» senza prova fisica; schermate
nuove dalla **435**; prove su hardware dalla **HW-529**.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `990d88f` (v1.29.0: merge della PR #13 `0f980cf` e dei documenti della PR #14) | punto di partenza; build di riferimento delle due schede nel worktree `/home/user/ref129` (fase 0) |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/PICTURE_PLOT.md (Base), docs/TESTING.md, ANALISI_FONTI e SVILUPPO v1.29.0 (metodo) | regole, struttura |
| 3 | `include/picture_plot.hpp`, `src/picture_plot.cpp` (stato, sezione `0x0111` v1, `.pcplot` v1), `src/apps/picture_plot_app.cpp` (Base); `GraphApp` (`graph_app.cpp`, `graph_plot.cpp`, `graph_files.cpp`: sfondo con Fade, TRACE, ZOOM, V-WIN, SKETCH, G-SOLVE, PAN, Modify, PICTURE, elenco delle relazioni), `graph_engine.hpp` (grafici «incollati»), `pict.hpp`/`pict.cpp` (`.pcpict` v1/v2), `StatisticsApp` con `StatSource` (v1.29.0), `stat_engine` (`FitTask`, `Fit::expression`), `stat_plot.cpp`, `graph2d`/`graph_view`, `mode_shell` (`TypedFileMenu`, `FileDialog`), `file_store` (`AtomicWrite`), `memory_app.cpp`, `eactivity.cpp` | la Base da portare alla parità e i moduli da riusare |
| 4 | **Guida dell'utilizzatore fx-CG50, software 3.00, italiano** (623 pagine), letta dalla storia di git (`git show b527364:fx-CG50_Soft_IT.pdf`) nello scratchpad della sessione, **mai ricommittata**; testo con `pdftotext -layout`, le 18 pagine del capitolo rese in immagine (`pdftoppm`) e guardate una per una | **capitolo 15 per intero** (15-1…15-18 = PDF 521–538); rimandi: 1-38 (CAPTURE), 5-5 (V-Window), 5-8/5-9 (ZOOM), 5-10/5-11 (PAN, sfondo del grafico e BGV-WIN), 5-12 (Fade I/O dello sfondo), 5-20…5-22 (PICTURE, Picture Memory 1–20, SAVE·AS), 5-36…5-38 (Modify), 5-50…5-54 (SKETCH, TRACE, G-SOLVE), 6-16/6-17/6-24 (tipi e risultati delle regressioni, COPY e DRAW), 10-17 (striscia «Picture Plot» di eActivity), 11-3/11-4 (gruppo `@PICTPLT` e voce `PICTPLOT` del Memory Manager, icone `.g3p`/`.g3b`), 11-6 (DETAIL con l'anteprima delle immagini), 13-5 (`PICTPLOT.g3m` nel backup), α-11 (errore «Too many plots»), voci di SET UP 1-3x (Graph Func, Sketch Line, Grid, Axes, Label, Coord, Angle, Complex Mode, Display) |
| 5 | Riferimento numerico indipendente: `tests/picture_plot_reference.py`, Python puro (solo libreria standard), scritto dal manuale senza guardare il C++: regressioni sui punti (12 tipi; Sin e Logistic con un metodo proprio, confrontati sul residuo), valori T, trasformazioni degli assi di AXTRANS (sinistra compressa, ritagliata, proporzionale; destra T-Y e T-X con Axtrans Wind Auto e Manual), conversione pixel ↔ coordinate e salti 1–9 del puntatore | `--check` in CTest |

Lettura dei tasti negli esempi: nell'estrazione del testo `K` = OPTN, `!` =
SHIFT, `J` = EXIT, `w` = EXE, `d`/`e` = ←/→, `f`/`c` = ↑/↓, `!m` = SHIFT MENU
(SET UP), `!f` = SHIFT 5 (FORMAT), `!6` = SHIFT F6 (G⇔T), `b`…`j` = 1…9.

### 1.1 Esempi del capitolo 15

Il capitolo ha pochi numeri: le fotografie degli esempi non sono disponibili
(e non si possono copiare). Gli esempi che danno numeri o comportamenti
verificabili:

| # | Pagina | Esempio | Test |
|---|---|---|---|
| X1 | 15-13 | Plot List di quattro punti (4,7; −1,4) (3,3; 0,6) (1,7; 2) (0; 2,5) con **T = 0, 1, 2, 3** (Start 0, Step 1 iniziali) | `picture_plot_test` `timeValues`; `picture_plot_flow_test` `plotListExample` |
| X2 | 15-15 | Time Setting **Start 1, Step 1,5** (`1 EXE 1.5 EXE`) → T = **1; 2,5; 4; 5,5** | `picture_plot_test` `timeSetting`; `picture_plot_flow_test` `timeSettingExample` |
| X3 | 15-15 | Limiti: **−1,0E+10 < Start < 1,0E+10**, **0 < Step < 1,0E+10** (fuori: errore) | `picture_plot_test` `timeLimits` |
| X4 | 15-12 | Fade I/O del 20 % digitato (`2 0 EXE`); a passi del 5 % con ←/→ (5-12) | `picture_plot_flow_test` `fadeExample` |
| X5 | 15-8 | Tasti 1–9: il puntatore salta al centro di una delle nove zone dello schermo (7 8 9 in alto, 1 2 3 in basso) | `picture_plot_test` `jumpZones`; `picture_plot_flow_test` `jumpKeys` |
| X6 | 15-11 | Regressione quadratica sui punti, risultato con a, b, c, r², MSe, la formula y=ax²+bx+c, COPY e DRAW (i numeri della schermata vengono da una foto: si verifica la regressione X² sui punti di X1 contro il riferimento Python) | `picture_plot_test` `regressionReference`; `picture_plot_flow_test` `regQuadDraw` |
| X7 | 15-9 | Spostamento di un punto: EDIT parte dal primo punto, ←/→ scelgono, EXE seleziona (lampeggia), il puntatore porta il punto, EXE lo mette e passa al punto successivo; in basso «T=…» e «n/N» | `picture_plot_flow_test` `editMove` |
| X8 | 15-8 | Flipbook: ogni punto messo fa passare al fotogramma successivo; PLAY Auto mostra tutti i fotogrammi **tre volte**; Manual con ←/→ | `picture_plot_flow_test` `bookPlot`, `playAuto`, `playManual` |
| X9 | 15-7 | Fino a **50 punti** su un'immagine singola nella fx-CG50 (qui **999**, risposta D-4), uno per fotogramma su un flipbook; oltre: «Too many plots» (α-11) | `picture_plot_test` `plotLimit`; `picture_plot_flow_test` `tooManyPlots` |
| X10 | 15-16, 15-17 | AXTRANS: Switch in tre modi (compressa in orizzontale, ritaglio con Cutout spostato con ←/→, proporzionale); P-LINK fa lampeggiare il primo punto a sinistra e a destra, ←/→ lo spostano | `picture_plot_test` `axtransTransforms`; `picture_plot_flow_test` `axtransSwitch`, `axtransCutout`, `pLink` |

## 2. Che cosa dice il manuale (riassunto con parole nostre)

- **Scopo** (15-1, 15-2): mettere punti (tracciati) su una fotografia o
  un'immagine e analizzarne le coordinate: grafici Y=f(x) sopra l'immagine
  (anche con Modify), regressioni sui punti disegnate sopra, tempo T per
  ogni punto e grafici T-X o T-Y (AXTRANS). Sulla schermata X-Y SKETCH e
  G-SOLVE funzionano come in Graph.
- **SET UP proprio** (15-2): Axtrans Wind (Auto/Manual: l'asse X o Y del lato
  destro di AXTRANS segue o no la V-Window del lato sinistro), Plot Color
  (sette colori, Magenta iniziale), Plot Type (tre forme, la croce iniziale),
  Sketch Color (sette colori, Magenta iniziale).
- **Lista dei file** (15-3, 15-5): all'ingresso la prima volta compare la
  lista delle immagini (`g3p` = un'immagine, `g3b` = più immagini, fino a
  30); poi si riapre da sola l'ultima immagine aperta. F1 OPEN (anche EXE),
  DELETE, SEARCH, DETAIL (anteprima, 11-6). Cartelle come nel Memory
  Manager.
- **Schermata Picture Plot** (15-3, 15-7): l'immagine con gli assi e
  «Press [OPTN]»; i menu sono sotto OPTN: FILE (OPEN, SAVE, SAVE·AS), Plot,
  List, DefG, MODIFY, ▷ AXTRNS (T-Y, T-X), REG, EDIT, DELETE, PLAY (Auto,
  Manual), ▷ PICTURE (1~20, SAVE·AS), PAN, FadeI/O. Le frecce scorrono gli
  assi, l'immagine resta ferma (15-11). SHIFT F1…F5 = TRACE, ZOOM, V-WIN,
  SKETCH, G-SOLVE come in Graph (15-18); SHIFT F6 G⇔T passa tra Picture
  Plot, AXTRANS e Plot List, una volta che sono state aperte (15-12).
- **Plot** (15-7, 15-8): puntatore al centro, frecce o tasti 1–9 (nove
  zone), EXE mette un punto, OPTN F2 UNDO toglie l'ultimo (e rifatto lo
  rimette), OPTN F3 EDIT, OPTN F1 PICTURE; EXIT o SHIFT EXIT (QUIT) finisce.
  Testa «[EXE]:Plot [EXIT]:End» e il segno «Plot». Fino a 50 punti (g3p),
  uno per fotogramma (g3b).
- **Fotogrammi** (15-8): con un `g3b` ogni punto fa passare all'immagine
  successiva; PLAY Auto le mostra tutte tre volte, Manual con ←/→, EXIT
  torna. I `g3b` si aprono solo in Picture Plot.
- **EDIT** (15-9): parte dal primo punto, ←/→ scelgono, EXE seleziona (il
  punto lampeggia, testa «[EXE]:Plot [EXIT]:Cancel»), il puntatore lo porta
  dove si vuole, EXE lo mette e passa al successivo; testa «[EXE]:Select
  [EXIT]:End», in basso «T=valore» e «numero/totale», segno «Edit».
- **Colori** (15-9, 15-18): Plot Color del SET UP o SHIFT 5 FORMAT
  sulla schermata cambiano il colore di tutti i punti (e del testo di Plot
  List); in TRACE SHIFT 5 FORMAT cambia il colore del solo punto sotto il
  cursore (anche il testo della sua riga).
- **DELETE** (15-10): conferma Yes/No, cancella tutti i punti.
- **DefG** (15-10): lista delle relazioni di Graph (dati condivisi), solo il
  tipo Y= (F3 «Y»), senza F5 MODIFY; MODIFY si fa dalla schermata Picture
  Plot sull'unica Y= con variabili (5-36: da una a cinque variabili, una
  sola espressione con variabili).
- **REG** (15-10, 15-11): la barra dei tipi come 6-24 (ax+b, a+bx, Med, X²,
  X³, X⁴, Log, aebx, abx, Power, Sin, Logistic); i risultati come 6-17 (a,
  b, c…, r, r², MSe, formula), F5 COPY nella lista delle relazioni, F6 DRAW
  disegna il grafico sopra i punti.
- **PAN** (15-11): come Graph (5-10).
- **Fade I/O** (15-12): luminosità dell'immagine 0 % (com'è) … 100 % (tutta
  bianca), ←/→ (a passi del 5 %, 5-12) o le cifre, EXE conferma; solo per
  immagini a 16 bit; si salva nel file con SAVE o SAVE·AS.
- **Plot List** (15-13…15-15): colonne X, Y, T con i numeri delle righe, il
  testo del colore del punto; F1 AXTRNS, F2 EDIT (solo X e Y), F3 DEL·BTM
  (sull'ultima riga la cancella, altrimenti prima la evidenzia), F4 DEL-ALL
  con conferma, F5 SET (Time Setting: Start, Step), ▷ JUMP (TOP, BOTTOM),
  Plot, REG, STORE (colonna X o Y in una lista), RECALL (una lista nella
  colonna X o Y), senza i colori; EXIT, SHIFT EXIT, SHIFT F6 tornano alla
  schermata.
- **AXTRANS** (15-14…15-17): schermo diviso, a sinistra i punti X-Y
  sull'immagine, a destra i punti (T, Y) o (T, X); Grid sempre Off, Label
  sempre On, Axes solo On o Scale (Off torna a On); l'asse T si imposta da
  solo all'apertura; OPTN: F1 Switch (compressa in orizzontale → ritaglio →
  proporzionale), F2 Cutout (solo con il ritaglio: ←/→ spostano il riquadro,
  EXE), F3 List, F4 REG (sui punti del lato destro), F5 P-LINK (lampeggio
  dei punti corrispondenti, ←/→, EXIT); EXIT o SHIFT F6 tornano a Plot List.
- **Salvataggio** (15-5…15-7): SAVE scrive i dati di Picture Plot nel file
  dell'immagine senza toccare i dati dell'immagine; SAVE·AS sceglie la
  cartella e un nome di otto caratteri. Nel file: Axtrans Wind, Plot Color,
  Plot Type, Sketch Color, Sketch Line, Grid, Axes, Label (questi quattro
  sono comuni a tutte le modalità: entrando in Picture Plot tornano quelli
  del file) e la V-Window (si rilegge a ogni apertura e a ogni ingresso,
  resta uscendo); Graph Func, Angle, Complex Mode, Coord, Display restano
  della calcolatrice.
- **Altri capitoli**: un'immagine di Picture Plot può fare da sfondo in
  Graph (5-10); striscia «Picture Plot» in eActivity (10-17); gruppo
  `@PICTPLT` con la voce `PICTPLOT` nel Memory Manager (11-3) e nel backup
  (13-5); DETAIL con l'anteprima dei `g3p`/`g3b` (11-6); errore «Too many
  plots» (α-11).

## 3. Stato nella v1.29.0 (Base della v1.17.0)

Un'immagine `.pcpict` di `PICOCALC/PICT` o `CAPT` come sfondo (F1 FILE ›
PICT); cursore con le frecce (×4 con SHIFT), F2 PLOT o EXE mette un punto
numerato, F3 UNDO; finestra propria Xmin…Ymax (F6 V-WIN, senza la V-Window
di Graph); F4 LIST manda le coordinate in List 1 e List 2; F5 REG con nove
regressioni disegnate in rosso, coefficienti nella testa; `.pcplot` v1 in
`PICOCALC/PPLOT` (NEW, OPEN, SAVE·AS); fino a 999 punti. Mancano: menu sotto
OPTN, lista dei file con la riapertura automatica, fotogrammi e PLAY, EDIT,
colori e forme, FORMAT, DELETE, Plot List, tempo T, AXTRANS, Y=f(x) con
DefG e MODIFY, i dodici tipi di REG con i risultati, COPY e DRAW, TRACE,
ZOOM, V-WIN, SKETCH, G-SOLVE, PAN, PICTURE, Fade I/O, SET UP proprio, SAVE,
impostazioni nel file, salti 1–9, limite di 50 punti, MEMORY, DETAIL.

## 4. Tabella di parità PP-01…PP-112

Stato nella v1.29.0: **F** fatto, **P** parziale, **M** manca. Test: **N** =
`picture_plot_test` (nucleo puro, fase 2, con il riferimento Python), **I** =
`picture_plot_flow_test` (controller con i tasti veri, fase 3), **A** =
`architecture_test`, **W** = test del workspace (`workspace_v117_test` e il
nuovo `picture_plot_test` `section*`). «(V)» = da confermare su una fx-CG50
(§9).

### 4.1 Apertura, lista dei file, file

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-01 | 15-5 | Al **primo ingresso** (nessuna immagine aperta prima) compare la **lista dei file** delle immagini | M (schermata vuota) | I `firstEntryList` |
| PP-02 | 15-5 | Negli ingressi successivi si **riapre da sola l'ultima immagine** con i suoi punti (stato nel record) | P (solo lo sfondo per nome) | I `reopenLast` |
| PP-03 | 15-3, 15-5 | Lista: immagini (`.pcpict`) e flipbook (`.pcbook`, §7) di `PICOCALC/PICT` e `PICOCALC/CAPT`, con le cartelle; ↑/↓ scelgono, F1 OPEN o EXE aprono un file o una cartella, EXIT risale | P (dialogo semplice senza cartelle) | I `fileListFolders` |
| PP-04 | 15-3 | F2 **DELETE** di un file con conferma (immagine e dati di Picture Plot); cancellare il file aperto chiude l'immagine | M | I `fileDelete` |
| PP-05 | 15-3 | F3 **SEARCH**: nome (anche parziale) nella cartella, il primo trovato evidenziato | M | I `fileSearch` |
| PP-06 | 15-3, 11-6 | F4 **DETAIL**: nome, tipo, dimensione, numero dei fotogrammi e dei punti, poi (→) l'**anteprima** dell'immagine; ↑/↓ passano al file successivo | M | I `fileDetail` |
| PP-07 | 15-3 | OPTN F1 FILE › **OPEN** riporta alla lista dei file | P | I `fileMenuOpen` |
| PP-08 | 15-6 | FILE › **SAVE** scrive i dati di Picture Plot del file aperto (sostituisce i precedenti), **senza toccare i dati dell'immagine** | M | N `fileRoundTrip`; I `saveKeepsImage` |
| PP-09 | 15-7 | FILE › **SAVE·AS**: scelta della cartella (ROOT o una cartella con F1 OPEN), F1 SAVE·AS, nome fino a **8 caratteri**; il file nuovo è una copia dell'immagine con i dati, e diventa quello aperto | P (solo `.pcplot` con il nome) | I `saveAsFolder` |
| PP-10 | 15-6 | SAVE·AS su un nome che esiste: conferma della sostituzione | M | I `saveAsOverwrite` |
| PP-11 | 15-5 | Aprire un file con i dati di Picture Plot rimette punti, colori, forme, tempo T, Fade, regressione disegnata, impostazioni e V-Window salvati | P (punti e finestra) | N `fileRoundTrip`; I `openRestores` |
| PP-12 | 15-5 | Un'immagine con i dati di Picture Plot si usa ancora nelle altre modalità (sfondo di Graph, Geometry), che non vedono i punti; usarla altrove non tocca i dati | M | I `otherModesImage` |
| PP-13 | 15-8 | I flipbook si aprono **solo in Picture Plot** (Graph e Geometry non li elencano) | M | I `bookOnlyHere` |
| PP-14 | — | I file `.pcplot` v1 della v1.17.0 (`PICOCALC/PPLOT`) si aprono ancora: immagine di sfondo, punti, finestra e regressione | — | N `fileV1`; I `openV1File` |
| PP-15 | 15-6 | Aprire un altro file o uscire con modifiche non salvate: i dati restano nel record (si ritrovano rientrando); OPEN di un altro file con modifiche chiede conferma | M | I `unsavedOpen` |

### 4.2 Schermata e menu

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-16 | 15-7 | Schermata: immagine a tutto schermo con gli assi (Axes, Grid, Label del SET UP), i grafici e i punti; testa «Press [OPTN]» | P | I `mainScreen` |
| PP-17 | 15-3 | **OPTN** apre la barra: FILE, Plot, List, DefG, MODIFY, ▷; seconda pagina AXTRNS, REG, EDIT, DELETE, PLAY, ▷; terza PICTURE, PAN, FadeI/O | M (barra F1–F6 diretta) | I `optnPages` |
| PP-18 | 15-3 | EDIT e DELETE solo **con dei punti** sulla schermata; PLAY solo con un flipbook (altrimenti errore) | M | I `menuConditions` |
| PP-19 | 15-11 | **Frecce** sulla schermata: scorrono gli assi X-Y in su, giù, a sinistra, a destra; **l'immagine resta ferma** | M (frecce = cursore) | I `scrollAxes` |
| PP-20 | 15-18 | SHIFT F1…F5 = **TRACE, ZOOM, V-WIN, SKETCH, G-SOLVE** come in Graph | P (finestra propria) | I `graphKeys` |
| PP-21 | 15-12 | **SHIFT F6 G⇔T**: Picture Plot → AXTRANS → Plot List → Picture Plot, con le schermate già aperte (le altre si saltano) | M | I `gtCycle` |
| PP-22 | — | EXIT sulla schermata: nessun effetto (resta l'immagine); MENU torna al menu principale (V) | P | I `exitMain` |

### 4.3 Plot

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-23 | 15-7 | OPTN F2 **Plot**: modo Plot con il **puntatore al centro** dello schermo, testa «[EXE]:Plot [EXIT]:End», segno «Plot» | P | I `plotMode` |
| PP-24 | 15-7 | **Frecce** spostano il puntatore di un punto dello schermo (ripetizione veloce tenendo premuto; ×8 con SHIFT, estensione) | P (passo 3) | I `pointerMove` |
| PP-25 | 15-8 | **Tasti 1–9**: il puntatore salta al centro di una delle nove zone (3 × 3) | M | N `jumpZones`; I `jumpKeys` |
| PP-26 | 15-7 | **EXE** mette un punto nella posizione del puntatore, con le coordinate della V-Window (pixel → X, Y); il punto ha la forma e il colore del SET UP | P | N `pixelToPlane`; I `plotPoint` |
| PP-27 | 15-7 | OPTN F2 **UNDO** toglie l'ultimo punto; un secondo UNDO lo **rimette** | P (solo togliere) | N `undoRedo`; I `undoRedo` |
| PP-28 | 15-7 | OPTN F3 **EDIT** dal modo Plot entra nello spostamento dei punti | M | I `plotToEdit` |
| PP-29 | 15-3 | OPTN F1 **PICTURE** dal modo Plot: Picture Memory 1~20 e SAVE·AS (come PP-82) | M | I `plotPicture` |
| PP-30 | 15-7 | EXIT o SHIFT EXIT (QUIT) finiscono il modo Plot | M | I `plotExit` |
| PP-31 | 15-7, α-11 | Al più **999 punti** su un'immagine singola (la fx-CG50 ne ha 50: estensione scelta dal proprietario, D-4); il 1000° dà «**Too many plots**» | P (999, errore diverso) | N `plotLimit`; I `tooManyPlots` |
| PP-32 | 15-1 | Coordinate visibili: nella riga in basso X e Y del puntatore (Coord On del SET UP) (V) | P | I `pointerCoords` |
| PP-33 | 15-7 | Un punto messo fuori dalla V-Window (dopo uno scorrimento) resta nei dati e si rivede quando torna visibile | M | N `pointsOutside` |

### 4.4 Fotogrammi (flipbook)

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-34 | 15-8 | Un flipbook contiene **fino a 30 immagini**; si apre sul primo fotogramma (o su quello del punto successivo da mettere) | M | N `bookFrames`; I `bookOpen` |
| PP-35 | 15-8 | In modo Plot ogni punto messo **passa al fotogramma successivo**; il punto k appartiene al fotogramma k | M | N `frameOfPlot`; I `bookPlot` |
| PP-36 | 15-7 | Su un flipbook si mette **un punto per fotogramma**: dopo l'ultimo, «Too many plots» | M | N `plotLimit`; I `bookLimit` |
| PP-37 | 15-7 | UNDO su un flipbook torna al fotogramma del punto tolto | M | I `bookUndo` |
| PP-38 | 15-8 | OPTN ▷ F5 **PLAY** › F1 **Auto**: tutti i fotogrammi in sequenza, **tre volte**, poi si torna | M | N `playSchedule`; I `playAuto` |
| PP-39 | 15-8 | PLAY › F2 **Manual**: ←/→ indietro e avanti tra i fotogrammi | M | I `playManual` |
| PP-40 | 15-8 | EXIT da PLAY torna alla schermata di prima con il suo fotogramma | M | I `playExit` |
| PP-41 | 15-14 | Sulla schermata (fuori da Plot) si vede il fotogramma dell'ultimo punto messo; in EDIT quello del punto scelto | M | I `bookEditFrame` |

### 4.5 EDIT, colori, DELETE

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-42 | 15-9 | OPTN ▷ F3 **EDIT**: il puntatore sul **primo punto**, testa «[EXE]:Select [EXIT]:End», segno «Edit», in basso **T=** del punto e **n/N** | M | I `editMode` |
| PP-43 | 15-9 | ←/→ passano al punto precedente o successivo | M | I `editMove` |
| PP-44 | 15-9 | EXE **seleziona** il punto (lampeggia), testa «[EXE]:Plot [EXIT]:Cancel»; frecce e 1–9 spostano il puntatore | M | I `editMove` |
| PP-45 | 15-9 | EXE mette il punto nella nuova posizione e il puntatore va al **punto successivo** (se c'è); EXIT annulla lo spostamento | M | N `movePlot`; I `editMove`, `editCancel` |
| PP-46 | 15-9 | EXIT o SHIFT EXIT finiscono EDIT | M | I `editExit` |
| PP-47 | 15-9 | **Plot Color** del SET UP cambia il colore di **tutti** i punti | M | N `recolorAll`; I `setupPlotColor` |
| PP-48 | 15-9 | **SHIFT 5 FORMAT** sulla schermata: dialogo dei colori; cambia tutti i punti e anche Plot Color del SET UP | M | I `formatAll` |
| PP-49 | 15-9, 15-13 | Il colore del punto è anche il colore del suo testo in Plot List | M | I `listColors` |
| PP-50 | 15-2 | **Plot Type**: tre forme (quadrato vuoto, croce, quadrato pieno), la croce iniziale | M | N `plotTypes`; I `setupPlotType` |
| PP-51 | 15-10 | OPTN ▷ F4 **DELETE**: «Cancellare tutti i punti?» F1 Yes / F6 No | M | I `deleteAll` |

### 4.6 Plot List

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-52 | 15-13 | OPTN F3 **List**: tabella con numeri di riga e colonne **X, Y, T**, testo nel colore del punto; la cella scelta in evidenza e il suo valore pieno in basso a destra | M (F4 in List 1/2) | I `plotListScreen` |
| PP-53 | 15-13 | Frecce: cella di X o Y (T non si sceglie) | M | I `plotListCursor` |
| PP-54 | 15-13 | F2 **EDIT** (o un numero digitato): modifica il valore di X o Y; EXE; il punto si sposta sulla schermata | M | N `editCoordinate`; I `plotListEdit` |
| PP-55 | 15-13 | EDIT con un'espressione (`2/3`, `sin 30`) o un valore non valido: valore calcolato o errore del motore unico | M | I `plotListExpr` |
| PP-56 | 15-14 | F3 **DEL·BTM**: sull'ultima riga la cancella; su un'altra riga prima **evidenzia l'ultima**, al secondo F3 la cancella | M | N `deleteBottom`; I `delBottom` |
| PP-57 | 15-14 | F4 **DEL-ALL**: conferma Yes/No, cancella tutti i punti | M | I `delAll` |
| PP-58 | 15-15 | F5 **SET**: «Time Setting» con Start e Step; EXE o EXIT tornano; i T si aggiornano | M | N `timeSetting`; I `timeSettingExample` |
| PP-59 | 15-15 | Start e Step fuori da −1,0E+10 < Start < 1,0E+10, 0 < Step < 1,0E+10: errore (Out of Domain di SET UP, α) | M | N `timeLimits`; I `timeLimitsUi` |
| PP-60 | 15-14 | T del punto k = Start + k·Step (k da 0, nell'ordine in cui i punti sono stati messi) | M | N `timeValues` |
| PP-61 | 15-4 | ▷ F1 **JUMP** › TOP / BOTTOM | M | I `plotListJump` |
| PP-62 | 15-4 | ▷ F2 **Plot**: esce da Plot List ed entra nel modo Plot | M | I `plotListToPlot` |
| PP-63 | 15-4 | ▷ F3 **REG**: barra delle regressioni sui punti X-Y (come PP-71) | M | I `plotListReg` |
| PP-64 | 15-13 | ▷ F4 **STORE**: colonna X o Y (quella della cella scelta) in una lista 1–26 scelta, **senza i colori** | P (List 1/2 fisse) | I `plotListStore` |
| PP-65 | 15-13 | ▷ F5 **RECALL**: una lista 1–26 nella colonna X o Y, senza i colori; righe che mancano create con l'altra coordinata a 0, righe in più tolte se la lista è più corta (V) | M | N `recallColumn`; I `plotListRecall` |
| PP-66 | 15-14 | EXIT, SHIFT EXIT o SHIFT F6 tornano alla schermata Picture Plot | M | I `plotListExit` |
| PP-67 | 15-13 | Plot List vuota (nessun punto): tabella vuota, solo SET, Plot, RECALL utili; EDIT e DEL·BTM non fanno nulla | M | I `plotListEmpty` |

### 4.7 AXTRANS

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-68 | 15-15 | F1 **AXTRNS** da Plot List (o OPTN ▷ F1 dalla schermata) › F1 **T-Y** / F2 **T-X** | M | I `axtransOpen` |
| PP-69 | 15-14 | Schermo diviso: a sinistra i punti **X-Y** sull'immagine, a destra i punti (**T, Y**) o (**T, X**) con una linea di separazione | M | N `axtransPoints`; I `axtransScreen` |
| PP-70 | 15-16 | A destra l'asse T si imposta da solo all'apertura (Tmin…Tmax dei punti con un margine), qualunque sia Axtrans Wind | M | N `axtransTWindow` |
| PP-71 | 15-2 | **Axtrans Wind Auto**: l'asse verticale di destra = Ymin…Ymax (T-Y) o Xmin…Xmax (T-X) della sinistra; **Manual**: indipendente (si adatta ai punti con un margine, e SHIFT F3 V-WIN lo cambia) | M | N `axtransWind`; I `axtransManual` |
| PP-72 | 15-16 | In AXTRANS **Grid sempre Off, Label sempre On**, Axes solo On o Scale (Off diventa On) | M | N `axtransSettings`; I `axtransAxes` |
| PP-73 | 15-16 | OPTN F1 **Switch**: lato sinistro (1) compresso in orizzontale → (2) ritaglio senza compressione → (3) proporzionale → (1) | M | N `axtransTransforms`; I `axtransSwitch` |
| PP-74 | 15-17 | OPTN F2 **Cutout** (solo nel modo 2): riquadro sull'immagine intera, ←/→ lo spostano, EXE conferma | M | N `cutoutClamp`; I `axtransCutout` |
| PP-75 | 15-16 | OPTN F3 **List** torna a Plot List | M | I `axtransList` |
| PP-76 | 15-16 | OPTN F4 **REG**: regressione sui punti del lato destro ((T, Y) o (T, X)), risultati, COPY, DRAW sul lato destro | M | N `regressionTime`; I `axtransReg` |
| PP-77 | 15-17 | OPTN F5 **P-LINK**: lampeggiano il primo punto a sinistra e il corrispondente a destra; ←/→ cambiano punto; EXIT ferma | M | I `pLink` |
| PP-78 | 15-16, 15-17 | EXIT o SHIFT F6 tornano a Plot List | M | I `axtransExit` |
| PP-79 | 15-15 | AXTRANS con meno di un punto: errore (nessun punto da mostrare) (V) | M | I `axtransEmpty` |

### 4.8 Regressioni

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-80 | 15-10, 6-24 | OPTN ▷ F2 **REG**: la barra dei tipi di Statistics: X › ax+b / a+bx, Med, X², X³, X⁴, ▷ Log, Exp › aebx / abx, Pwr, Sin, Lgst (12 tipi) | P (9 tipi da un elenco) | N `regressionReference`; I `regMenu` |
| PP-81 | 15-11, 6-17 | **Risultati** con la schermata di Statistics: titolo (QuadReg…), coefficienti, r, r², MSe secondo il tipo, formula; Sin e Logistic a passi con AC | P (coefficienti nella testa) | I `regResults` |
| PP-82 | 15-11 | F5 **COPY**: la formula in una riga Yn della lista delle relazioni (condivisa con Graph) | M | I `regCopy` |
| PP-83 | 15-11 | F6 **DRAW**: il grafico della regressione sopra i punti e l'immagine, con il nome «Regression»; si può seguire con TRACE e analizzare con G-SOLVE (15-2) | P (curva disegnata, nessuna analisi) | I `regQuadDraw`, `regTraceSolve` |
| PP-84 | 6-16 | Dati insufficienti o non adatti (meno di 2 punti, Log con x ≤ 0…): l'errore di Statistics (Dimension ERROR, Math ERROR…) | P | N `regressionErrors`; I `regErrors` |
| PP-85 | — | La regressione disegnata vale per i punti da cui è calcolata: cambiando i punti (nuovo punto, UNDO, EDIT, Plot List, RECALL) si toglie e si ridisegna con un altro DRAW; il colore dei punti non la tocca (V) | P | N `regressionFollows` |
| PP-86 | — | La regressione di Picture Plot non cambia x̂/ŷ e i risultati di VARS › STAT di Statistics (stato della modalità) (V) | — | I `regKeepsStat` |

### 4.9 Y=f(x), DefG, MODIFY

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-87 | 15-10 | OPTN F4 **DefG**: la lista delle relazioni di Graph (stessi dati di Graph), operazioni come in Graph | M | I `defgList` |
| PP-88 | 15-10 | Nella DefG di Picture Plot si usa **solo il tipo Y=**: F3 mostra «Y» (nessun altro tipo); F5 MODIFY non c'è | M | I `defgYOnly` |
| PP-89 | 15-10 | Le Y= selezionate si disegnano sopra l'immagine e sotto i punti; gli altri tipi della lista (r=, Param…) non si disegnano in Picture Plot | M | I `drawYFunctions` |
| PP-90 | 15-10, 5-36 | OPTN F5 **MODIFY**: sull'unica Y= con da 1 a 5 variabili; Step, valori con ←/→, COPY; errori come 5-36 | M | I `modify` |
| PP-91 | 15-10 | EXIT dalla DefG torna alla schermata Picture Plot | M | I `defgExit` |

### 4.10 Fade I/O

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-92 | 15-12 | OPTN ▷ ▷ F3 **FadeI/O**: cursore della luminosità 0…100 % | M | I `fadeSlider` |
| PP-93 | 15-12, 5-12 | ←/→ a passi del **5 %**; cifre per il valore diretto (`2 0 EXE` = 20 %); EXE conferma | M | N `fadeClamp`; I `fadeExample` |
| PP-94 | 15-12 | L'immagine schiarisce verso il bianco (0 % com'è, 100 % tutta bianca); punti e grafici non cambiano | M | N `fadePixel`; I `fadeDraw` |
| PP-95 | 15-12 | Fade si salva nel file con SAVE o SAVE·AS (non da solo) | M | N `fileRoundTrip`; I `fadeSaved` |

### 4.11 Funzioni comuni con Graph

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-96 | 15-18, 5-52 | SHIFT F1 **TRACE**: sui grafici (Y= e regressione) come Graph; con dei punti il cursore va **prima sul grafico** e ↑/↓ passano tra grafici e **punti**; sui punti ←/→ vanno da un punto all'altro con le coordinate | M | I `tracePlots` |
| PP-97 | 15-18 | In TRACE su un punto, **SHIFT 5 FORMAT** cambia il colore di **quel** punto (e del suo testo in Plot List) | M | N `recolorOne`; I `traceFormat` |
| PP-98 | 15-18, 5-8 | SHIFT F2 **ZOOM** come Graph (BOX, FACTOR, IN, OUT, AUTO, ORIGINAL, SQUARE, ROUND, INTEGER, PREVIOUS…); l'immagine non si ingrandisce | P | I `zoom` |
| PP-99 | 15-18, 5-5 | SHIFT F3 **V-WIN**: la V-Window di Graph (Xmin…Yscale), INITIAL, TRIG, STANDRD | P (4 valori propri) | I `vwin` |
| PP-100 | 15-18, 5-50 | SHIFT F4 **SKETCH** come Graph (Cls, Tangent, Norm, Inverse, PLOT, LINE, Circle, Vertical, Horz, PEN, Text) con il colore **Sketch Color** del SET UP | M | I `sketch` |
| PP-101 | 15-18, 5-54 | SHIFT F5 **G-SOLVE** come Graph (ROOT, MAX, MIN, Y-ICEPT, INTSECT, Y-CAL, X-CAL, ∫dx) sui grafici Y= e sulla regressione | M | I `gsolve` |
| PP-102 | 15-11, 5-10 | OPTN ▷ ▷ F2 **PAN**: trascinamento degli assi con il puntatore come Graph; EXIT finisce | M | I `pan` |
| PP-103 | 15-3, 5-21 | OPTN ▷ ▷ F1 **PICTURE** › **1~20** (Picture Memory `PICT01`…`PICT20`) e **SAVE·AS** (cartella e nome): la schermata attuale (immagine come si vede, assi, grafici, punti) come `.pcpict` | M | I `pictureStore` |

### 4.12 SET UP

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-104 | 15-2, 15-6 | SHIFT MENU **SET UP** di Picture Plot: Axtrans Wind, Graph Func, Plot Color, Plot Type, Sketch Color, Sketch Line, Angle, Complex Mode, Coord, Grid, Axes, Label, Display (valori iniziali: Auto, Magenta, croce, Magenta) | M (solo F6 V-WIN) | I `setupScreen` |
| PP-105 | 15-6 | Nel file: Axtrans Wind, Plot Color, Plot Type, Sketch Color, Sketch Line, Grid, Axes, Label e la V-Window; **entrando** in Picture Plot Sketch Line, Grid, Axes, Label e V-Window tornano quelli del file aperto (anche se cambiati in un'altra modalità); uscendo restano | M | N `sharedSettings`; I `settingsFromFile` |
| PP-106 | 15-6 | Graph Func, Angle, Complex Mode, Coord, Display restano della calcolatrice (comuni, non nel file) | M | I `settingsCalculator` |

### 4.13 Altri capitoli, errori, limiti, formati

| Voce | Pag. | Comportamento atteso | v1.29.0 | Test |
|---|---|---|---|---|
| PP-107 | 5-10 | Un'immagine con i dati di Picture Plot si sceglie come **sfondo di Graph** (Background) come ogni `.pcpict` | M | I `graphBackground` |
| PP-108 | 10-17 | Striscia **«Picture Plot»** di eActivity: la schermata di Picture Plot con i dati della striscia (immagine aperta, punti, impostazioni); senza microSD l'immagine manca ma i punti restano | P (stato della Base) | I `stripPicturePlot`; `eactivity_test` |
| PP-109 | 11-3, 13-5 | **MEMORY**: voce **PICTPLOT** (i dati di Picture Plot del record: file aperto, punti, impostazioni) con la dimensione e la cancellazione | M | I `memoryPictplot` |
| PP-110 | α-11 | Messaggio «**Too many plots**» (con la spiegazione in italiano dopo il nome Casio) | M | N `plotLimit` |
| PP-111 | — | **Formati versionati**: `.pcplot` v2 e sezione `0x0111` v2 (la v1 della v1.17.0 si legge), flipbook `.pcbook` v1; file danneggiati rifiutati senza perdere lo stato | P (v1) | N `sectionV2`, `sectionV1`, `fileV1`, `bookFormat`; W; fuzz |
| PP-112 | — | Registro: Picture Plot **Available**, `missing` vuoto; Pico 2 W invariato (23 modalità) | M (Base) | A; `apps_init_test` |

## 5. Decisioni tecniche (risposte scritte)

### 5.1 Architettura: GraphApp ospitata, come Statistics in Spreadsheet

**Q1 — Un solo Graph.** Le funzioni comuni con Graph (TRACE, ZOOM, V-WIN,
SKETCH, G-SOLVE, PAN, Modify, PICTURE, DefG) non si riscrivono: Picture Plot
possiede una `GraphApp` e la apre «ospitata» (come `StatisticsApp` dentro
Spreadsheet nella v1.29.0) con un'interfaccia nuova **`GraphHost`** (solo
Plus, dietro `FXAI_MODE_PICTUREPLOT`):

| Metodo | Che cosa dà a GraphApp |
|---|---|
| `frame()` | l'immagine di sfondo (il fotogramma attuale) con il Fade di Picture Plot, al posto del Background del SET UP di Graph |
| `drawPlots(canvas, viewport, blink)` | i punti, disegnati nello strato dei grafici (anche nelle immagini di PICTURE) |
| `extraGraphs()` | il grafico della regressione disegnata (testo dell'espressione), tracciabile e analizzabile come un grafico incollato, con il nome «Regression» |
| `plotCount()`, `plotAt(k, x, y)`, `recolor(k, colore)` | TRACE sui punti e SHIFT 5 FORMAT in TRACE |
| `sketchColor()` | il colore delle operazioni di SKETCH (Sketch Color) |
| `yOnly()` | lista delle relazioni con il solo tipo Y=, senza MODIFY, e solo le Y= disegnate |

GraphApp ospitata lascia all'ospite OPTN, SHIFT F6, SHIFT MENU ed EXIT della
schermata del grafico (`hostIdle()` dice quando restituire i tasti). Così
TRACE, G-SOLVE, SKETCH e Modify di Picture Plot sono gli stessi di Graph,
con gli stessi test.

**Q2 — Regressioni con Statistics.** REG usa la barra dei tipi di Statistics
(esportata come `kStatRegMenu`, accanto a `kStatGraphMenu` e
`kStatCalcMenu`) e apre la schermata dei risultati di `StatisticsApp`
ospitata con un **`StatSource`** di Picture Plot (posti TwoX/TwoY = X e Y
dei punti, oppure T e Y/X in AXTRANS): stesso `stat_engine` (`FitTask`, Sin e
Logistic a passi con AC), stessa schermata, stesso COPY. **DRAW** chiama un
metodo nuovo di `StatSource`, `drawFit(fit)`: se l'ospite lo prende,
Statistics torna inattiva e Picture Plot disegna la regressione
(`Fit::expression()` come grafico in più di GraphApp). Il `StatSource` di
Spreadsheet non cambia (il metodo ha un'implementazione vuota).

**Q3 — Stato.** `pplot::State` (nucleo puro) tiene: file aperto (percorso e
tipo), punti (x, y, colore), fotogramma attuale, Start e Step di T, Fade,
impostazioni proprie (Axtrans Wind, Plot Color, Plot Type, Sketch Color) e la
copia di quelle salvate nel file (Sketch Line, Grid, Axes, Label,
V-Window), regressione disegnata a sinistra e a destra (tipo e coefficienti),
modo di AXTRANS (T-Y/T-X, Switch, Cutout), schermate già aperte (per G⇔T),
«da salvare». La V-Window di lavoro è quella di Graph (`ws.view`), come dice
15-6: si riscrive dal file aperto a ogni ingresso, resta uscendo.

### 5.2 File

**Q4 — Dove vanno i dati di Picture Plot (domanda D-1 al proprietario).** La
fx-CG50 li aggiunge al file dell'immagine. Un `.pcpict` con dei byte in più
non si legge più con i firmware precedenti né con il Pico 2 W congelato
(`pict::parse` controlla la lunghezza e il CRC finale). Proposta: un **file
compagno `.pcplot` v2 accanto all'immagine**, con lo stesso nome
(`PICOCALC/PICT/FONTANA.pcpict` + `PICOCALC/PICT/FONTANA.pcplot`): l'immagine
non cambia mai (ogni versione e ogni scheda la leggono), SAVE scrive solo il
compagno con `files::writeAtomic`, SAVE·AS copia l'immagine con il nome nuovo
(a passi, `files::AtomicWrite`) e scrive il compagno, DELETE cancella i due.
La lista dei file mostra le immagini (il compagno non si vede), con un segno
per quelle che hanno i dati di Picture Plot.

**Q5 — Flipbook (domanda D-2).** Il progetto non ha un formato con più
immagini: nuovo **`.pcbook` v1** (fino a 30 fotogrammi `.pcpict` della
stessa dimensione, §7). Si crea dal PC con lo strumento nuovo
`tools/pict_tool.py` (Q6) e, sulla PicoCalc, da una cartella di immagini con
la voce **MAKE** della lista dei file (estensione: la fx-CG50 non crea `g3b`).
Un flipbook si legge tutto in memoria (PSRAM) a passi all'apertura, fino a 4
MB codificati; ogni fotogramma resta codificato e si decodifica riga per riga
al disegno.

**Q6 — Fotografie (domanda D-3).** La PicoCalc non ha una fotocamera: senza
un convertitore Picture Plot lavorerebbe solo su schermate salvate.
Strumento per il PC `tools/pict_tool.py` (Python 3, Pillow se c'è, altrimenti
solo PPM/`.pcpict`): PNG/JPEG/BMP → `.pcpict` 320 × 282 (ridimensionata e
centrata), riduzione dei colori a 4 096 con un filtro leggero perché l'RLE
del `.pcpict` resti sotto il limite (1 MB con la PSRAM), più immagini →
`.pcbook`, e il contrario (`.pcpict`/`.pcbook` → PNG) per controllare.
Test in CTest con immagini generate (nessuna fotografia nel repository).

**Q7 — `.pcplot` v1.** I file della Base (in `PICOCALC/PPLOT`, con lo sfondo
per nome) compaiono nella lista come cartella «PPLOT»: aprirli carica
l'immagine nominata (da `PICT` o `CAPT`), i punti (fino a 999), la finestra
(diventa la V-Window) e la regressione (diventa disegnata). SAVE li scrive
poi come compagno v2 dell'immagine.

**Q8 — Nome e cartelle.** SAVE·AS: otto caratteri (A–Z, a–z, 0–9, `_`, `-`,
come gli altri file del progetto); ROOT = `PICOCALC/PICT`; cartelle di primo
e secondo livello sotto `PICT` (come Graph dalla v1.22.1).

**Q9 — Record.** La sezione `0x0111` v2 contiene lo stato (Q3) e, se il file
non è salvato, i punti: niente immagini (l'immagine si rilegge dalla scheda
entrando). Senza microSD o con il file sparito si vede la schermata senza
immagine con i punti e un avviso; Plot List, AXTRANS e REG funzionano.

### 5.3 Punti, fotogrammi, tempo

**Q10 — Coordinate.** Un punto messo con il puntatore prende le coordinate
del centro del pixel nella V-Window attuale (`Viewport::mathX/mathY` di
Graph); i valori modificati in Plot List sono esatti. Il disegno arrotonda
al pixel più vicino.

**Q11 — Salti 1–9.** La zona (colonna c, riga r) dello schermo 320 × 282 è
divisa in tre parti uguali; il puntatore va al centro della zona (pixel
interi, arrotondati per difetto).

**Q12 — UNDO.** Ricorda l'ultimo punto tolto: un secondo UNDO lo rimette (se
non si è messo un punto nel frattempo). Su un flipbook il fotogramma
attuale segue (quello del punto successivo da mettere).

**Q13 — Fotogrammi.** Il punto k sta sul fotogramma k (da 0). Fuori dal modo
Plot si mostra il fotogramma dell'ultimo punto (il primo se non ce ne sono);
in Plot quello del punto da mettere; in EDIT quello del punto scelto; in
PLAY quello riprodotto. PLAY Auto: un fotogramma ogni 300 ms (V), tre giri,
poi si torna.

**Q14 — T.** T(k) = Start + k × Step calcolato ogni volta (non per somme
successive, nessun errore che cresce); si mostrano con il formato di Display.

**Q15 — RECALL.** La lista va nella colonna (X o Y) della cella scelta. Se la
lista ha più elementi dei punti si aggiungono punti con l'altra coordinata a
0 e il colore di Plot Color, fino al limite (oltre: Too many plots, niente
cambia); se ne ha meno, i punti in più si tolgono (V). Elementi non reali:
Non-Real ERROR.

### 5.4 AXTRANS

**Q16 — Geometria.** La metà sinistra è larga 159 pixel, una colonna di
separazione, la destra 160 (lo schermo dei grafici è 320 × 282).
Switch: (1) l'immagine intera (320 × 282) compressa in orizzontale a 159 ×
282, punti e assi con la stessa trasformazione; (2) una finestra di 159
colonne dell'immagine senza compressione, a partire dalla colonna del Cutout
(0…161, ←/→ di 8 pixel; il riquadro si vede sull'immagine intera); (3)
l'immagine ridotta mantenendo le proporzioni (159 × 140, centrata in
verticale).

**Q17 — Destra.** Asse T: da Tmin a Tmax dei punti con il 10 % di margine
(con un solo punto ±1). Asse verticale: Auto = Ymin…Ymax (T-Y) o Xmin…Xmax
(T-X) della V-Window; Manual = il campo dei valori con il 10 % di margine,
che SHIFT F3 V-WIN può cambiare (una V-Window propria del lato destro, nel
file). Grid Off, Label On, Axes On o Scale come Q PP-72.

**Q18 — REG di AXTRANS.** Stessa barra e stessi risultati, con X = T e Y =
la coordinata del lato destro; DRAW disegna sul lato destro (la regressione
del lato destro è separata da quella del lato sinistro e resta nel file).

### 5.5 Colori e forme

**Q19 — Tavolozza.** Plot Color e Sketch Color usano i sette colori di Graph
(`GraphColor`: Black, Blue, Red, Magenta, Green, Cyan, Yellow nell'ordine del
manuale). Ogni punto ha il suo colore (FORMAT in TRACE); Plot Color e FORMAT
sulla schermata li cambiano tutti.

**Q20 — Forme.** Quadrato vuoto 7 × 7, croce spessa 7 × 7, quadrato pieno 7 ×
7, disegnate dal progetto (D7). Il punto che lampeggia (EDIT, P-LINK)
alterna il suo colore e il bianco ogni 250 ms.

### 5.6 Altro

**Q21 — Limite (risposta D-4: 999).** 999 punti su un'immagine (come la Base
della v1.17.0; la fx-CG50 ne ha 50), tanti punti quanti fotogrammi su un
flipbook; oltre, «Too many plots».

**Q22 — SHIFT F6 G⇔T.** Il giro parte dalla schermata Picture Plot e passa
per le schermate aperte almeno una volta da quando il file è aperto (si
salvano nello stato).

**Q23 — EXIT sulla schermata** non fa nulla (le altre modalità con un'immagine
a tutto schermo restano); per cambiare file c'è FILE › OPEN.

**Q24 — MEMORY.** La voce PICTPLOT è la quindicesima (dopo S-SHEET):
dimensione della sezione `0x0111`, cancellazione = stato iniziale (la
prossima volta si apre la lista dei file). I file sulla scheda non si
toccano.

**Q25 — eActivity.** La striscia porta lo stato v2 nel documento; l'immagine
è quella del percorso salvato (se manca la scheda, solo i punti). FILE ›
SAVE e SAVE·AS dentro la striscia scrivono sulla scheda come fuori (come
nella Base).

## 6. Differenze inevitabili dalla fx-CG50

| # | Differenza | Motivo |
|---|---|---|
| D1 | Schermo 320 × 320 e area del grafico 320 × 282; AXTRANS con due metà di 159 e 160 colonne | pannello della PicoCalc |
| D2 | Tasti della PicoCalc; SHIFT EXIT (QUIT) = SHIFT + ESC | tastiera |
| D3 | Immagini `.pcpict` e flipbook `.pcbook` del progetto, non `g3p`/`g3b` (formati Casio non usati); dati di Picture Plot nel file compagno `.pcplot` (Q4, salvo risposta diversa); le fotografie arrivano dal PC con `tools/pict_tool.py` | formati del progetto, nessuna fotocamera |
| D4 | ▶ al posto di ▷ nella barra F1–F6 | il font della PicoCalc non ha ▷ |
| D5 | Messaggi in italiano dopo il nome Casio («Too many plots: …») | convenzione del progetto |
| D6 | Disegni dei punti, del puntatore, del cursore della luminosità propri | nessuna grafica di Casio |
| D7 | Nessun contenuto CASIO da scaricare (edu.casio.com): immagini dell'utente | diritti |
| D8 | MAKE nella lista dei file per creare un flipbook (estensione) | la PicoCalc non ha un altro modo di crearli |
| D9 | Fino a 999 punti su un'immagine singola invece di 50 | scelta del proprietario (D-4), come la Base |
| D10 | SAVE·AS: F1 SAVE·AS salva nella cartella aperta (alla radice: ROOT = `PICOCALC/PICT` o la cartella evidenziata), F2 OPEN o EXE entrano nella cartella evidenziata | la barra di una sola riga della PicoCalc (sulla fx-CG50 F1 vale OPEN o SAVE·AS secondo il passo) |
| D11 | Gli SKETCH di Picture Plot sono propri della schermata di Picture Plot (non quelli salvati di Graph) e si tolgono aprendo un'altra immagine | lo stato di Graph (`ws.graph.sketch`) non si mescola con quello di Picture Plot |

## 7. Formati

**Compagno `.pcplot` v2** (file tipizzato con l'intestazione dei file del
progetto, fourcc `PCPP`, versione 2; interi little endian; `str` = `u16`
lunghezza + byte):

| Parte | Contenuto |
|---|---|
| intestazione | `u8` versione 2, `u8` tipo dell'immagine (0 `.pcpict`, 1 `.pcbook`), `u32` CRC dei dati dell'immagine a cui si riferisce (un'immagine sostituita dal PC si riconosce: i punti restano, un avviso) |
| impostazioni | `u8` Axtrans Wind, Plot Color, Plot Type, Sketch Color, Sketch Line, Grid, Axes, Label; V-Window (9 × `f64`); V-Window del lato destro di AXTRANS (Manual); `u8` Fade |
| tempo | `f64` Start, `f64` Step |
| punti | `u16` numero (≤ 999), per punto `f64` x, `f64` y, `u8` colore |
| regressioni | due volte (sinistra, destra di AXTRANS): `u8` tipo + 1 (0 = nessuna), `u8` numero dei coefficienti, `f64` coefficienti |
| AXTRANS | `u8` T-Y/T-X, `u8` Switch (0–2), `u16` colonna del Cutout |

**Lettura della v1** (`.pcplot` della v1.17.0, Q7) e della **sezione `0x0111`
v1** (stesso contenuto con il nome del file): punti, finestra
(Xmin…Ymax, scale 1), regressione (tipi 0–8 della Base → `stats::Reg`).

**Sezione `0x0111` v2**: `u8` versione 2, percorso del file aperto (`str`,
vuoto = nessuno, la prossima volta la lista dei file), `u8` stato (bit 0 da
salvare, bit 1 file mai aperto), fotogramma attuale, schermate aperte (bit
AXTRANS, Plot List), poi gli stessi campi del compagno.

**Flipbook `.pcbook` v1**: `char[8]` «PCFLIPBK», `u16` versione 1, `u16`
fotogrammi (1–30), `u16` larghezza, `u16` altezza (uguali per tutti), per
fotogramma `u32` lunghezza + un `.pcpict` completo (v1 o v2, con il suo
CRC), `u32` CRC-32 di tutto il resto. Lettura rifiutata (con il motivo) se
un fotogramma non si legge o ha un'altra dimensione.

## 8. Lavoro, tolleranze, piano

- **Nucleo** `src/picture_plot.cpp` (+ `src/picture_plot_file.cpp` per
  `.pcplot` v1/v2, `.pcbook` e la sezione), `include/picture_plot.hpp`:
  punti e limiti, UNDO, salti, coordinate, tempo, EDIT, RECALL/STORE,
  AXTRANS (trasformazioni dei due lati, finestre), PLAY (calendario),
  Fade, codifiche.
- **GraphApp**: `GraphHost` (Q1), `drawFit` in `StatSource` (Q2) e
  `kStatRegMenu`; tutto dietro `FXAI_MODE_PICTUREPLOT`.
- **Controller** in tre sorgenti (`src/apps/picture_plot_app.cpp`,
  `_list.cpp` per lista dei file e Plot List, `_axtrans.cpp`), stato in
  `src/apps/picture_plot_ui.hpp`.
- **Tolleranze**: coefficienti delle regressioni uguali al riferimento Python
  entro 1E−9 relativo (forme chiuse) e residuo di Sin e Logistic non più
  grande di quello del riferimento + 1E−9; trasformazioni di AXTRANS e salti
  esatti al pixel; T esatti (stessa formula); pixel ↔ coordinate entro 1E−12
  relativo.
- **Byte** (Plus): +60…100 KB su 4 239 720 B, molto sotto il 90 %
  (14 141 030 B).

| Fase | Contenuto |
|---|---|
| 2 | nucleo, formati, `picture_plot_test`, `tests/picture_plot_reference.py --check` in CTest, `tools/pict_tool.py` con il suo test |
| 3 | `GraphHost`, `drawFit`, controller, MEMORY, eActivity, registro Available, `picture_plot_flow_test` (un caso per voce), `tests/sim/picture_plot_v130.txt` dalla 435 con immagini generate in `tests/sim/picture_plot_v130/` |
| 4 | cancello: due profili con i sanitizer, fuzzing ≥ 300 s (`fuzz_pictplot` nuovo, `fuzz_modes`, `fuzz_workspace`, `fuzz_typedfile`, `fuzz_ui`, `fuzz_eactivity`, `fuzz_stats`, `fuzz_dual` se GraphApp cambia), simulatore, firmware, Pico 2 W con `arm-none-eabi-nm`, relay |
| 5 | VERSION 1.30.0 e documentazione |

## 9. Voci da confermare su una fx-CG50 (V)

| # | Voce | Scelta | Prova |
|---|---|---|---|
| V1 | PP-22, Q23: EXIT sulla schermata Picture Plot | nessun effetto | HW-531 |
| V2 | PP-32: coordinate del puntatore nel modo Plot | in basso con Coord On | HW-532 |
| V3 | PP-65, Q15: RECALL di una lista di lunghezza diversa | righe aggiunte con 0 o tolte | HW-537 |
| V4 | PP-79: AXTRANS senza punti | errore | HW-539 |
| V5 | PP-85: la regressione disegnata dopo un cambiamento dei punti | si toglie (DRAW di nuovo) | HW-541 |
| V6 | PP-86: x̂/ŷ di Statistics dopo un REG di Picture Plot | non cambiano | HW-541 |
| V7 | Q13: velocità di PLAY Auto | 300 ms per fotogramma | HW-535 |
| V8 | Q17: asse verticale del lato destro con Axtrans Wind Manual | adattato ai punti, V-WIN propria | HW-538 |

## 10. Domande per il proprietario (una sola richiesta, prima della fase 2)

Risposte del proprietario (28 dicembre 2026), prima della fase 2:

| # | Domanda | Proposta | Risposta |
|---|---|---|---|
| D-1 | Dove salvare i dati di Picture Plot (Q4) | file compagno `.pcplot` accanto all'immagine | **file compagno** |
| D-2 | Flipbook (Q5) | formato nuovo `.pcbook`, dal PC e con MAKE sulla PicoCalc | **`.pcbook`, dal PC e con MAKE** |
| D-3 | Convertitore delle fotografie (Q6) | `tools/pict_tool.py` con i test | **sì** |
| D-4 | Limite dei punti di un'immagine (Q21) | 50, come la fx-CG50 | **999, come la Base** (D9) |
