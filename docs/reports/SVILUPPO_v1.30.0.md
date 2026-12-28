# Sviluppo della v1.30.0 — Picture Plot alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Picture Plot arriva alla parità con il
capitolo 15 della fx-CG50 «Picture Plot» (con i rimandi 1-38, 5-5…5-12,
5-20…5-22, 5-36…5-38, 5-50…5-54, 6-16/6-17/6-24, 10-17, 11-3…11-6, 13-5,
α-11) e passa da Base ad **Available**: immagini e **flipbook** con la lista dei
file, Plot con i salti 1–9 e un punto per fotogramma, UNDO, EDIT, PLAY, colori e
forme, **Plot List** con il tempo T, STORE e RECALL, **AXTRANS** T-Y/T-X, **REG**
con le schermate di Statistics, **Y=f(x)** e **MODIFY**, TRACE, ZOOM, V-WIN,
SKETCH, G-SOLVE, PAN e PICTURE di Graph sopra l'immagine, **Fade I/O**, SET UP,
file compagno `.pcplot` e sezione `0x0111` versione 2, PICTPLOT in MEMORY.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.30.0.md](ANALISI_FONTI_v1.30.0.md) (esempi X1–X10, voci
PP-01…PP-112, decisioni Q1–Q25, differenze D1–D11, formati, voci da confermare
V1–V8, risposte del proprietario D-1…D-4). Guida:
[PICTURE_PLOT.md](../PICTURE_PLOT.md). Il **Raspberry Pi Pico 2 W resta
congelato** (§8). **Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.30.0.md](../HARDWARE_TEST_v1.30.0.md) (HW-529…HW-550).

## 1. Fonti e Git

Fonte: la **Guida dell'utilizzatore fx-CG50 in italiano** (software 3.00), letta
dalla storia di git (`git show b527364:fx-CG50_Soft_IT.pdf`) solo nello spazio
temporaneo della sessione, mai ricommittata: capitolo 15 per intero (PDF
521–538, testo e le 18 pagine in immagine) e le pagine citate sopra. Le
regressioni, i tempi T, le trasformazioni di AXTRANS, i salti e le coordinate
hanno un riferimento indipendente, `tests/picture_plot_reference.py`, scritto
dal manuale in Python puro.

Risposte del proprietario prima della fase 2: **D-1** dati nel file compagno
`.pcplot` accanto all'immagine; **D-2** flipbook `.pcbook` dal PC e con MAKE;
**D-3** convertitore `tools/pict_tool.py`; **D-4** fino a 999 punti come la Base.

Branch `claude/wizardly-johnson-yinzzg`, base `main` = `990d88f` (v1.29.0, PR
#13 e documenti della PR #14):

| Fase | Commit | Contenuto |
|---|---|---|
| 0 | `f6ac4bd` | stato controllato (PR #13 e #14 unite, tag `v1.29.0` non pubblicato), CONTINUE.md e ROADMAP allineati; build di riferimento della v1.29.0 in `/home/user/ref129` |
| 1 | `fcca3ae`, `be0fe5e` | `ANALISI_FONTI_v1.30.0.md`, risposte D-1…D-4 |
| 2 | `52047ba` | nucleo, formati, `picture_plot_test`, riferimento Python, `tools/pict_tool.py` |
| 3 | `1396a48` | `GraphHost`, `StatSource::drawFit`, controller, MEMORY, registro Available, `picture_plot_flow_test`, schermate 435–466 |
| 4 | `951a385` | `fuzz_pictplot`, errore E1, versione 2 della sezione nel record, Pico 2 W identico |
| 5 | (questo) | `VERSION` 1.30.0, documentazione |

## 2. Che cosa cambia

| Modulo | v1.29.0 | v1.30.0 (Plus) | Dove |
|---|---|---|---|
| Nucleo `fx::pplot` | sfondo per nome, punti, finestra propria, regressione | punti con il colore, limite (999 o un punto per fotogramma), UNDO che rimette, salti 1–9, tempo T, EDIT, STORE/RECALL, AXTRANS (trasformazioni e finestre), Fade, PLAY, regressioni disegnate a sinistra e a destra; sezione `0x0111` e `.pcplot` v2 con la v1, flipbook `.pcbook`, MAKE | `src/picture_plot.cpp`, `src/picture_plot_file.cpp`, `include/picture_plot.hpp` |
| GraphApp | — | **`GraphHost`**: fotogramma con il Fade al posto dello sfondo, punti nello strato dei grafici (anche in PICTURE), regressione come grafico in più «Regression» (TRACE, G-SOLVE), TRACE sui punti con SHIFT 5 FORMAT, SKETCH propri con Sketch Color, DefG solo Y= senza MODIFY | `src/apps/graph_app.cpp`, `graph_plot.cpp`, `include/apps.hpp`, `include/graph_engine.hpp` (`setPlotLabel`) |
| Statistics | `StatSource` per Spreadsheet | `StatSource::drawFit` (DRAW preso dall'ospite), `kStatRegMenu` | `src/apps/statistics_plus_app.cpp` |
| Controller | un sorgente della Base | tre sorgenti: schermata, Plot, EDIT, PLAY, Fade, file con `files::AtomicWrite` a passi; lista dei file, Plot List, SET UP, tempo T; AXTRANS e REG; `PicturePlotApp::Probe` | `src/apps/picture_plot_app.cpp`, `_list.cpp`, `_axtrans.cpp`, `picture_plot_ui.hpp` |
| MEMORY | 14 voci | **PICTPLOT** (quindicesima) | `src/apps/memory_app.cpp` |
| Strumenti | — | `tools/pict_tool.py` (fotografie, flipbook, ritorno in PNG, immagini di prova; **video** con ffmpeg → flipbook e compagno con il tempo T in secondi) | `tools/pict_tool.py`, `tests/fixtures/pictplot` |
| Registro | Base | **Available**, `missing` vuoto | `src/app_registry.cpp` |

Ogni modifica a un file comune è dietro `FXAI_MODE_PICTUREPLOT` con il codice
della v1.29.0 nel ramo `#else` (in `graph_plot.cpp` le macro `FX_SKETCH`,
`FX_SKETCH_COLOR` e `FX_SKETCH_COLOR_GS` ridanno sul Pico 2 W le espressioni
della v1.29.0, §8).

## 3. Copertura PP-01…PP-112

| Voci | Che cosa | Test |
|---|---|---|
| PP-01…PP-15 | apertura, lista dei file, file | `picture_plot_flow_test`, `picture_plot_test` |
| PP-16…PP-22 | schermata e menu | `picture_plot_flow_test` |
| PP-23…PP-33 | Plot | `picture_plot_flow_test`, `picture_plot_test` |
| PP-34…PP-41 | fotogrammi, PLAY | `picture_plot_flow_test`, `picture_plot_test` |
| PP-42…PP-51 | EDIT, colori, DELETE | `picture_plot_flow_test`, `picture_plot_test` |
| PP-52…PP-67 | Plot List, tempo T | `picture_plot_flow_test`, `picture_plot_test` (riferimento Python) |
| PP-68…PP-79 | AXTRANS | `picture_plot_flow_test`, `picture_plot_test` (riferimento Python) |
| PP-80…PP-86 | regressioni | `picture_plot_test` (riferimento Python), `picture_plot_flow_test` |
| PP-87…PP-91 | Y=f(x), DefG, MODIFY | `picture_plot_flow_test` |
| PP-92…PP-95 | Fade I/O | `picture_plot_flow_test`, `picture_plot_test` |
| PP-96…PP-103 | funzioni comuni con Graph | `picture_plot_flow_test` |
| PP-104…PP-106 | SET UP | `picture_plot_flow_test`, `picture_plot_test` |
| PP-107…PP-112 | altri capitoli, errori, formati, registro | `picture_plot_flow_test`, `picture_plot_test`, `architecture_test`, `fuzz_*` |

**112/112** voci fatte; ogni caso citato nella colonna dei test dell'analisi è
una funzione dei sorgenti dei test (controllato con uno script). Gli esempi
X1–X10 del manuale danno i valori stampati (X2: T = 1; 2,5; 4; 5,5).

## 4. Decisioni prese durante lo sviluppo

| # | Decisione |
|---|---|
| Q1 | Le funzioni comuni con Graph sono la GraphApp vera, ospitata con `GraphHost` (come Statistics dentro Spreadsheet nella v1.29.0): stessi TRACE, G-SOLVE, SKETCH, Modify e PICTURE |
| Q2 | REG apre i risultati di Statistics con un `StatSource`; DRAW passa la regressione a Picture Plot con `drawFit` |
| PP-85 | La regressione disegnata si toglie quando i punti cambiano (DRAW di nuovo); il colore non la tocca |
| D10 | SAVE·AS: F1 salva nella cartella aperta, F2 OPEN o EXE entrano nella cartella evidenziata |
| D11 | Gli SKETCH di Picture Plot sono della sua schermata (non quelli salvati di Graph) e si tolgono aprendo un'altra immagine; anche i segni di G-SOLVE |
| — | Sezione `0x0111` con la versione 2 nell'intestazione del record: la v1.29.0 la conserva senza leggerla (§7) |
| D12 | Video (richiesta del proprietario dopo il cancello, solo lo strumento del PC; il firmware non cambia): `pict_tool.py video` usa ffmpeg e ffprobe, prende un fotogramma ogni K del video (K il più piccolo che fa stare il tratto in 30 fotogrammi, oppure `--every`, `--fps`), 512 colori e il filtro `hqdn3d` per stare nei 4 MB, e scrive il compagno `.pcplot` v2 con il tempo T in secondi. Il compagno è uguale byte per byte a quello che il firmware scrive con FILE › SAVE per un flipbook appena aperto (`toolVideoCompanion`); i fotogrammi estratti sono quelli del video al tempo Start + k·Step (23 su 23 identici in una prova a parte) |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | formati (`fuzz_modes`) | un `.pcplot` della v1.17.0 (o la sezione v1) con una finestra che la V-Window rifiuta si apriva, ma il `.pcplot` v2 scritto dopo non si rileggeva più | la finestra della v1 non valida diventa la V-Window iniziale (i punti restano); regressione della v1 solo con coefficienti finiti | `fileV1BadWindow`, fixture `fuzz_modes_pictplot_view_1.bin` |

Corretti anche, prima del cancello: il Pico 2 W cresceva di 128 B perché in
`GraphApp::drawOverlays` il colore di SKETCH si leggeva da `ctx` invece che dal
riferimento locale `gs` (macro `FX_SKETCH_COLOR_GS`); i segni di G-SOLVE
restavano aprendo un'altra immagine.

## 6. Tempi

Sul PC (profilo Plus, `-O2`, `picture_plot_flow_test` `drawTime`, con la build
dei fuzzer in parallelo):

| Disegno | Tempo |
|---|---|
| schermata con l'immagine 320 × 282 e 999 punti | 0,36 ms |
| AXTRANS T-Y con 999 punti | 0,66 ms |

Un flipbook si legge tutto all'apertura (fino a 4 MB); le scritture (SAVE,
SAVE·AS dell'immagine, MAKE) vanno a passi con `files::AtomicWrite` e la
tastiera risponde, AC le interrompe. Sul Cortex-M33 i tempi sono da misurare
(HW-536, HW-546, HW-549).

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **109/109**: `picture_plot_test` 910 controlli, `picture_plot_flow_test` 1 577, `picture_plot_reference_py`, `pict_tool_py`, `architecture_test` 4 192 |
| CTest Pico 2 W | **55/55** (`architecture_test` 2 751, 23 modalità) |
| ASan + UBSan, TSan | Plus 109/109, Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto |
| Riferimento Python | `tests/picture_plot_reference.py --check`: Python puro; le 15 regressioni a forma chiusa coincidono entro 1E−9 relativo, Sin e Logistic hanno un residuo non più grande del riferimento |
| Fuzzing (≥ 300 s, senza artefatti, codice finale) | `fuzz_pictplot` nuovo 1 508 e 1 769 esecuzioni (308 s e 317 s; ogni ingresso è una sequenza di tasti con il disegno della schermata, oppure i formati), `fuzz_modes` 4 360 693 (306 s; il giro precedente ha trovato E1), `fuzz_workspace` 1 192 193 (304 s), `fuzz_eactivity` 1 329 (309 s) e 3 752 232 sui soli documenti (303 s); prima della correzione di E1 e della versione della sezione, sullo stesso codice di GraphApp e Statistics: `fuzz_ui` 10 974 (307 s), `fuzz_dual` 14 192 (318 s), `fuzz_stats` 1 493 783 (308 s), `fuzz_sheetui` 10 839 (306 s), `fuzz_typedfile` 74 818 147 (305 s) |
| Simulatore Plus | **450 identiche** a `docs/screenshots`: 412 identiche alla v1.29.0, **32 nuove** (435–466), 6 rifatte per un cambiamento voluto: 105, 351 e 432 MEMORY con PICTPLOT (lo script di Spreadsheet sale di una voce in più per S-SHEET); 145 Picture Plot alla parità, con `base_v117.txt` adattato; 172 menu senza il triangolo di Picture Plot; 295 la versione |
| Simulatore Pico 2 W | 417 schermate, simulatori compilati da `990d88f` e da questo codice: 416 identiche, la 295 cambia solo nelle cifre della versione |
| Ritorno alla v1.29.0 | un record della v1.30.0 letto e riscritto dal codice di `990d88f` (che conserva la sezione `0x0111` v2 senza leggerla) e riletto dalla v1.30.0: Picture Plot, variabili e liste uguali |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 305 960 B** (`__flash_binary_end` = `0x1041B428`), +66 240 B sulla v1.29.0 (4 239 720 B), con la lista dei file, Plot List e i moduli a `-Os` come gli altri controller; UF2 8 612 864 B | **1 957 784 B**, come la v1.29.0; UF2 3 916 288 B |
| Budget del 90 % (14 141 030 B) | restano **9 835 070 B** | — |
| RAM statica | 318 368 B, +256 B | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; il più grande nuovo `ppui::openSetup` **1 544 B**, poi `drawAxtrans` 576 B | invariati |
| Confronto con la v1.29.0 | — | **8 byte** diversi, le cifre «29» → «30» nelle quattro stringhe della versione; **6 119 simboli agli stessi indirizzi** (`arm-none-eabi-nm`); con `VERSION` ancora 1.29.0 l'immagine era identica byte per byte |
| Warning del compilatore | nessuno | nessuno |

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 112/112 |
| Test su entrambi i profili, anche con ASan/UBSan e TSan | Plus 109/109, Pico 2 W 55/55 |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 435 | sì, con 6 rifatte per un cambiamento voluto |
| Plus sotto il 90 % della partizione | sì: 4 305 960 B su 14 141 030 B |
| Pico 2 W congelato (immagine, simboli, schermate, 23 modalità) | sì |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-529…HW-550 da fare) |

## 10. Non fatto

- Riconoscimento automatico o inseguimento degli oggetti nelle immagini: come
  sulla fx-CG50 i punti si mettono a mano.
- Scambio di immagini con la fx-CG50 (`g3p`/`g3b`): formati propri del progetto
  (D3); le fotografie arrivano dal PC con `tools/pict_tool.py`.
- Prove su hardware (HW-529…HW-550): nessuna; in particolare i confronti con
  una fx-CG50 delle voci V1–V8 e i tempi sul Cortex-M33 (HW-535, HW-536,
  HW-546, HW-549).
- Tag e release `v1.30.0` (e `v1.29.0`, ancora da pubblicare): li crea il
  proprietario con `release.yml` dopo l'unione in `main`.
