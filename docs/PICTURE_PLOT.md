# Picture Plot — guida (v1.30.0, Available)

Solo **Pimoroni Pico Plus 2 W**. MENU › **I**. Parità con il capitolo 15
«Picture Plot» della fx-CG50 (voci PP-01…PP-112 di
[reports/ANALISI_FONTI_v1.30.0.md](reports/ANALISI_FONTI_v1.30.0.md), numeri e
test in [reports/SVILUPPO_v1.30.0.md](reports/SVILUPPO_v1.30.0.md)). Si mettono
punti su una fotografia o un'immagine e se ne analizzano le coordinate:
regressioni e grafici Y=f(x) sopra l'immagine, tempo T per ogni punto e grafici
T-X o T-Y (AXTRANS). Nessuna prova su hardware:
[HARDWARE_TEST_v1.30.0.md](HARDWARE_TEST_v1.30.0.md).

## Immagini e flipbook

| File | Che cos'è | Da dove arriva |
|---|---|---|
| `.pcpict` | un'immagine (320 × 282 o più piccola) | PICTURE di Graph, CAPTURE, sfondi, `tools/pict_tool.py topict` dal PC |
| `.pcbook` | un **flipbook**: da 1 a 30 fotogrammi della stessa dimensione (come i `g3b`) | `tools/pict_tool.py tobook` (immagini) o `video` (un video) dal PC, oppure **MAKE** nella lista dei file da una cartella di `.pcpict` |
| `.pcplot` | i dati di Picture Plot dell'immagine con lo stesso nome, **accanto all'immagine** (`FONTANA.pcpict` + `FONTANA.pcplot`): l'immagine non cambia mai e resta leggibile da ogni modalità, versione e scheda | FILE › SAVE e SAVE·AS; `tools/pict_tool.py video` (o `tobook --step`) lo scrive con il tempo T |

Le immagini stanno in `PICOCALC/PICT` e `PICOCALC/CAPT` (con le cartelle). I
`.pcplot` della v1.17.0 (`PICOCALC/PPLOT`) si aprono ancora dalla cartella
«PPLOT» della lista: SAVE li riscrive come compagni della loro immagine.

### Dal PC: fotografie e sequenze

```bash
python3 tools/pict_tool.py topict foto.jpg -o FONTANA.pcpict
```

```bash
python3 tools/pict_tool.py tobook f01.png f02.png f03.png -o PALLA.pcbook
```

```bash
python3 tools/pict_tool.py topng PALLA.pcbook -o controllo.png
```

L'immagine si adatta dentro 320 × 282 (`--fit cover` la ritaglia) e i colori
scendono a 4 096 (o a 512 se l'immagine compressa supererebbe 1 MB). Serve
Pillow per PNG e JPEG; senza Pillow lo strumento legge e scrive PPM. Con
`--step S` (e `--t-start T`) `tobook` scrive anche il compagno `PALLA.pcplot`
con il tempo T già impostato.

### Dal PC: video

```bash
python3 tools/pict_tool.py video lancio.mp4 -o LANCIO.pcbook
```

```bash
python3 tools/pict_tool.py video lancio.mp4 -o LANCIO.pcbook --start 2 --duration 1.5
```

Serve **ffmpeg** (con ffprobe) nel PATH; Pillow non serve. Va bene ogni
formato che ffmpeg legge (MP4, MOV, AVI, MKV, WebM…). Lo strumento:

1. legge con ffprobe la durata e i fotogrammi al secondo del video;
2. prende **un fotogramma ogni K** del video, con K il più piccolo che fa stare
   il tratto scelto (`--start`, `--duration`) in 30 fotogrammi (`--frames` per
   meno), così i tempi sono quelli veri dei fotogrammi: 3 s a 30 fps → uno ogni
   3, ogni 0,1 s. Si sceglie anche a mano: `--every K`, oppure `--fps F` (a
   intervalli regolari, anche fra due fotogrammi del video);
3. riduce ogni fotogramma a 320 × 282 (`--fit`), toglie il rumore della
   fotocamera (filtro `hqdn3d`, `--no-denoise` per tenerlo) e usa 512 colori
   (`--colors 4096` per averne di più): un video vero ha molti più dettagli
   di un disegno e il flipbook deve restare sotto i 4 MB;
4. scrive `LANCIO.pcbook` e accanto il compagno **`LANCIO.pcplot`** con il
   **tempo T in secondi**: Start 0 (`--t-start` per un altro) e Step = tempo
   fra due fotogrammi scelti (`--no-plot` per non scriverlo).

Si copiano i due file nella stessa cartella di `PICOCALC/PICT`. Aperto il
flipbook, Plot mette un punto per fotogramma e la colonna T di Plot List è già
in secondi: AXTRANS T-Y e T-X e le regressioni danno posizione, velocità e
accelerazione nelle unità del video. Se il tratto non sta nei 4 MB lo strumento
lo dice: meno fotogrammi (`--frames`), un tratto più corto o meno mosso. I
punti si mettono a mano, come sulla fx-CG50: non c'è un riconoscimento
automatico dell'oggetto.

## Lista dei file

Al **primo ingresso** compare la lista delle immagini; poi si riapre da sola
l'ultima immagine con i suoi punti. F1 **OPEN** (o EXE) apre un'immagine o una
cartella, F2 **DELETE** cancella l'immagine e i suoi punti (con conferma), F3
**SEARCH** cerca un nome, F4 **DETAIL** mostra i dettagli e (→) l'anteprima, F5
**MAKE** crea un flipbook dalle immagini della cartella. EXIT risale.

## Schermata

L'immagine a tutto schermo con gli assi e «Press [OPTN]». OPTN apre la barra:

| Pagina | F1 | F2 | F3 | F4 | F5 |
|---|---|---|---|---|---|
| 1 | FILE (OPEN, SAVE, SAVE·AS) | Plot | List | DefG | MODIFY |
| 2 | AXTRNS (T-Y, T-X) | REG | EDIT | DELETE | PLAY (Auto, Manual) |
| 3 | PICTURE (1~20, SAVE·AS) | PAN | FadeI/O | | |

Le frecce scorrono gli assi (l'immagine resta ferma). SHIFT F1…F5 = **TRACE,
ZOOM, V-WIN, SKETCH, G-SOLVE** di Graph; SHIFT F6 **G⇔T** passa tra la
schermata, AXTRANS e Plot List; SHIFT 5 **FORMAT** cambia il colore di tutti i
punti; SHIFT MENU **SET UP**.

## Plot, fotogrammi, EDIT

- **Plot**: puntatore al centro, frecce (×8 con SHIFT) o tasti **1–9** (nove
  zone dello schermo), EXE mette un punto; OPTN: PICTURE, **UNDO** (un secondo
  UNDO lo rimette), EDIT; EXIT finisce. Fino a **999 punti** su un'immagine
  (la fx-CG50 ne ha 50, scelta del proprietario), oltre «Too many plots».
- **Flipbook**: ogni punto fa passare al fotogramma successivo, un punto per
  fotogramma. **PLAY** › Auto mostra i fotogrammi tre volte, Manual con ←/→.
- **EDIT**: dal primo punto, ←/→ scelgono, EXE seleziona (il punto lampeggia),
  il puntatore lo porta dove si vuole, EXE lo mette e passa al successivo;
  EXIT annulla. In basso T e «n/N».
- **DELETE** cancella tutti i punti (Yes/No).

## Plot List e tempo T

OPTN › List: X, Y e T di ogni punto nel suo colore. F2 **EDIT** (o un numero
digitato) cambia X o Y (anche con un'espressione); F3 **DEL·BTM** cancella
l'ultima riga (da un'altra riga prima la evidenzia); F4 **DEL-ALL**; F5 **SET**:
Time Setting con Start e Step (−1E+10 < Start < 1E+10, 0 < Step < 1E+10;
T = Start + k·Step); ▶ **JUMP** (TOP, BOTTOM), **Plot**, **REG**, **STORE** (la
colonna in una lista 1–26) e **RECALL** (una lista nella colonna; righe
aggiunte con 0 o tolte), senza i colori.

## AXTRANS

F1 AXTRNS › T-Y o T-X: a sinistra i punti X-Y sull'immagine, a destra (T, Y) o
(T, X), con Grid Off, Label On e Axes On o Scale. L'asse T si adatta ai punti;
con **Axtrans Wind** Auto l'asse verticale di destra segue la V-Window, con
Manual si adatta ai punti e SHIFT F3 lo cambia. OPTN: **Switch** (compressa →
ritaglio → proporzionale), **Cutout** (←/→ spostano il riquadro, EXE), **List**,
**REG** (sui punti di destra, DRAW a destra), **P-LINK** (lo stesso punto
lampeggia ai due lati, ←/→). EXIT o SHIFT F6 tornano a Plot List.

## REG, Y=f(x), funzioni di Graph

- **REG**: la barra dei tipi di Statistics (ax+b, a+bx, Med, X², X³, X⁴, Log,
  aebx, abx, Power, Sin, Logistic) e la schermata dei risultati di Statistics
  (COPY in una Yn, **DRAW** sopra i punti). La regressione disegnata si segue
  con TRACE e si analizza con G-SOLVE («Regression»); si toglie quando i punti
  cambiano. VARS › STAT e x̂/ŷ di Statistics non cambiano.
- **DefG**: la lista delle relazioni di Graph (stessi dati), solo il tipo Y=,
  senza MODIFY; **MODIFY** dalla schermata sull'unica Y= con variabili.
- **TRACE** va prima su un grafico, ↑/↓ passano ai punti; su un punto SHIFT 5
  FORMAT cambia il suo colore (anche in Plot List).
- **SKETCH** usa Sketch Color; **PICTURE** salva la schermata con i punti in
  Pict 1–20 o con un nome; **PAN** trascina gli assi.

## Fade I/O e SET UP

**FadeI/O**: ←/→ a passi del 5 % o il valore diretto, EXE; si salva nel file con
SAVE. **SET UP**: Axtrans Wind, Graph Func, Plot Color, Plot Type (quadrato,
croce, pieno), Sketch Color, Sketch Line, Angle, Complex Mode, Coord, Grid,
Axes, Label, Display. Nel file: Axtrans Wind, Plot Color, Plot Type, Sketch
Color, Sketch Line, Grid, Axes, Label e la V-Window; entrando in Picture Plot
le impostazioni comuni e la V-Window tornano quelle del file aperto.

## Altro

MEMORY › **PICTPLOT** cancella lo stato del record (le immagini restano); la
striscia «Picture Plot» di eActivity porta lo stato nel documento; un'immagine
con i dati di Picture Plot si usa come sfondo in Graph come ogni `.pcpict`.

Differenze inevitabili (D1–D11 dell'analisi): schermo 320 × 320 con AXTRANS a
159 + 160 colonne, tasti della PicoCalc, formati del progetto (nessun
`g3p`/`g3b`), file compagno, MAKE, 999 punti, SAVE·AS con F1/F2, SKETCH
propri di Picture Plot.
