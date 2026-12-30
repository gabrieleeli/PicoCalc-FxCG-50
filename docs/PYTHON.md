# Python (v1.22.0, parità del capitolo 17)

Solo **Pimoroni Pico Plus 2 W**. MENU › **L**. **MicroPython v1.24.1** (porta
*embed*, licenza MIT, `third_party/micropython`) alla **parità del capitolo 17**
del manuale fx-CG50 (descrizione del comportamento, nessun testo o codice
copiato), con gli script sulla **microSD**. Stato **Available** dalla v1.22.0
(Base nella v1.17.0). Analisi e tabella voce per voce (PY-01…PY-82):
[reports/ANALISI_FONTI_v1.22.0.md](reports/ANALISI_FONTI_v1.22.0.md); scelte e
differenze: [reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md).

## 1. Dove stanno gli script

- `PICOCALC/CODE/PY` sulla microSD, lo stesso archivio di [Program](PROGRAM.md),
  con le sottocartelle. Testo ASCII o UTF-8; si salvano con **CR+LF** come la
  calcolatrice; aprendo un file creato sul PC le tabulazioni diventano **due
  spazi**.
- (v1.23.0) Uscendo dall'editor con la microSD estratta lo script modificato
  resta in memoria, si riapre al ritorno e si salva quando la scheda torna.
- Alla prima apertura, se in `PICOCALC/PY` (SD; fino alla v1.22.1 anche la flash interna: la cartella
  della v1.17.0–v1.21.0) ci sono script non ancora convertiti, la modalità
  propone **una volta** di copiarli in `CODE/PY` (Sì/No; gli originali restano).
- Senza microSD l'elenco mostra «Inserire la scheda SD»; SD piena o protetta
  dalla scrittura: i messaggi di Program.

## 2. Elenco dei file (17-1, 17-4, 17-26)

Cartelle prima, poi i `.py` in ordine alfabetico (senza distinzione di
maiuscole) con i **byte** a destra; `[nome]` è una cartella.

| Tasto | Azione |
|---|---|
| F1 **RUN** | esegue lo script (la SHELL si inizializza) |
| F2 **OPEN**, EXE | apre lo script nell'editor; su una cartella entra (anche F1) |
| F3 **NEW** | nome di 1–8 lettere o cifre, non una cifra all'inizio né una parola riservata di Python, non un doppione (senza distinzione di maiuscole); F5 A⇔a; file vuoto |
| F4 **SHELL** | la SHELL (cartella degli `import`: quella dell'elenco) |
| F5 **DELETE** | elimina il file dopo la conferma |
| F6 **SEARCH** | cerca per le prime lettere del nome |
| EXIT | risale di una cartella, poi al MENU |

Senza file la barra ha solo NEW e SHELL. Un file oltre 256 KB non si apre
(«Invalid Data Size») ma si esegue con RUN.

## 3. Editor (17-4…17-8, 17-24, 17-25)

Nella barra di stato il nome, le righe totali e la riga del cursore; la sintassi
di Python è colorata (parole riservate, stringhe, commenti, numeri).

| Pagina | Tasti |
|---|---|
| 1 | F1 **FILE** › SAVE, SAV·AS · F2 **RUN** (con modifiche: «Salvare ed eseguire?», No resta nell'editor) · F3 **SYMBOL** · F4 **CHAR** (anche π θ ≤ ≥ ≠ ° ± × ÷ √ ∞ Σ α β λ μ à è é ì ò ù, in UTF-8) · F5 **A⇔a** |
| 2 (F6 ▷) | F1 **COMMAND** › if, if·els, if·elf, for, for·rg, while (il corpo rientrato, il cursore nel punto da completare) · F2 **OPERAT** (`== != > < >= <= = % \| ^ & ~ // ** += -=`) · F3 **JUMP** › TOP, BOTTOM, LINE · F4 **SEARCH** («Not Found»; SEARCH di nuovo per la seguente) |

- **EXE** va a capo con lo stesso rientro, **due spazi in più dopo `:`**;
  **SHIFT+EXE** va a capo senza rientro; TAB inserisce due spazi.
- CLIP e PASTE del manuale: **CTRL+C** copia la selezione (CTRL+frecce) o la
  riga, **CTRL+X** la taglia, **CTRL+V** incolla.
- **CATALOG**: SHIFT+4 oppure OPTN (§5).
- EXIT con modifiche chiede se salvare.

## 4. SHELL (17-14…17-17)

- `>>>`; F1 **RUN** o EXE eseguono la riga (fino a 255 caratteri); F2 A⇔a;
  F3 CHAR. I blocchi su più righe si scrivono con `...` (in più del manuale).
- Le righe del risultato vanno a capo a **509 caratteri**; la storia tiene
  **200 righe**: ↑ ↓ evidenziano una riga, EXE la copia nella riga di comando,
  ← → scorrono una riga lunga.
- La SHELL **si inizializza** (interprete nuovo, variabili e moduli
  dimenticati, disegno cancellato) prima di ogni RUN e quando la si lascia per
  un'altra schermata di Python: tornando mostra «SHELL Initialized». La storia
  resta finché si resta nella modalità.
- `input()` mostra il messaggio e aspetta la riga di comando; **AC** ferma lo
  script (`KeyboardInterrupt`, anche durante `input()`).
- **Errori** in **rosso** con il file e la riga (`File "geo.py", line 3`); ↑
  evidenzia la riga del messaggio, ← → la scorrono. EXIT torna alla schermata
  da cui si è partiti; se lo script è aperto nell'editor il cursore va sulla
  riga dell'errore.

## 5. CATALOG (17-9…17-11)

Categorie **All**, **Built-in**, **math**, **random**, **casioplot**,
**turtle**, **matplotl**, **Symbol** (F6 **CAT**; il catalogo ricorda l'ultima).
Scrivere le prime lettere (fino a 8) filtra le voci; F1 **INPUT** o EXE
inserisce. Blocchi del catalogo: `for:range(,)`, `for:range(,,)`,
`if·and:else`, `if·or:else`, `def:return`, `try:except`. I tasti SIN, LOG, √
della fx-CG50 non esistono sulla PicoCalc: si scrive il nome o si usa il
catalogo.

## 6. Moduli

| Modulo | Contenuto |
|---|---|
| incorporate | `abs all any bin bool bytearray bytes callable chr classmethod compile complex delattr dict dir divmod enumerate eval exec filter float frozenset getattr globals hasattr hash hex id input int isinstance issubclass iter len list locals map max memoryview min next object oct ord pow print property range repr reversed round set setattr slice sorted staticmethod str sum super tuple type zip`, le eccezioni standard; f-string, `str.format`, testo unicode, interi grandi, numeri complessi (`1j`); niente `open()` (gli script non scrivono file, come sulla calcolatrice) |
| `math` | `e pi tau inf nan sqrt pow exp expm1 log log2 log10 cos sin tan acos asin atan atan2 cosh sinh tanh acosh asinh atanh ceil floor trunc fabs fmod frexp ldexp modf copysign isfinite isinf isnan isclose degrees radians erf erfc gamma lgamma factorial` |
| `cmath` | `e pi sqrt exp log log10 cos sin phase polar rect` |
| `random` | `random uniform randint randrange choice getrandbits seed` (seme dall'orologio; `seed(n)` ripete la sequenza) |
| `casioplot` | `show_screen clear_screen set_pixel get_pixel draw_string` (§7) |
| `turtle` | sottoinsieme di quello di CPython (§8) |
| `matplotl` | sottoinsieme di `matplotlib.pyplot` (§9); `import matplotlib.pyplot as plt` funziona |
| `cas` (v1.34.0, esteso nella v1.35.0) | calcolo simbolico: una funzione per comando (`factor`, `solve`, `diff`, `integrate`, `limit`, `det`, `dsolve`, `eigenvec`, `gradient`, `laplace`…: [CAS.md](CAS.md#comandi)), `eval(testo)`, `value(testo)` (float o complex), `notes()`, `steps(testo)`, `study(testo)`, `solutions(equazione)`, `complex_mode()`; `converge(a)` dà il carattere di una serie come testo; espressioni e risultati sono testi, le matrici anche liste; `cas.CasError` se un risultato manca; bloccato in Examination |
| `collections` | `OrderedDict deque namedtuple` |
| `sys`, `gc` | `sys.exit`, `sys.path`, `sys.modules`, `sys.version`; `gc.collect`, `gc.mem_free` |

**import** (17-12, 17-13, 17-30…17-32): `import m`, `from m import *` (senza
i nomi con «_»), `from m import a, b`, i pacchetti (cartelle con
`__init__.py`). `sys.path` cerca:

1. `""`: la **cartella dello script** (dalla SHELL quella dell'elenco o del
   file aperto);
2. `/lib/<nome>`: le **librerie Python installate** in `PICOCALC/LIB/PY/<nome>`
   (Program › LIB, [LIBRARIES.md](LIBRARIES.md)), in ordine di nome;
3. `/builtin`: turtle e matplotl (scritti in Python, nella flash).

I nomi dei file si confrontano **con le maiuscole** come fa CPython anche sui
dischi che non le distinguono: `import util` non trova `Util.py`, e uno script
`Frazioni.py` che importa la libreria `frazioni` non importa se stesso.

## 7. casioplot e la schermata del disegno (17-18…17-23)

- Tela di **384 × 192** punti (x 0–383, y 0–191), mostrata **ridotta di 5/6**
  (320 × 160) sullo schermo della PicoCalc con la priorità all'inchiostro (una
  linea sottile non sparisce); `get_pixel` legge i valori esatti della tela.
- `set_pixel(x, y[, colore])` (nero predefinito), `get_pixel(x, y)` → `(R, G,
  B)` o `None` fuori dalla tela, `draw_string(x, y, testo[, colore[,
  dimensione]])` con `"small"` (6 × 12), `"medium"` (8 × 16, predefinita) e
  `"large"` (12 × 24); fuori dalla tela non si disegna e non c'è errore.
- Colori: lista o tupla di tre interi 0–255; altrimenti `TypeError` (non una
  sequenza di tre interi) o `ValueError` (fuori da 0–255).
- `show_screen()` mostra il disegno (in un ciclo a ogni chiamata); alla fine di
  uno script che ha disegnato si vede il risultato; `clear_screen()` cancella.
- EXIT, AC o SHIFT+EXIT tornano alla SHELL; un tasto durante lo script torna
  alla SHELL (AC lo ferma); `input()` o un errore tornano alla SHELL.

## 8. turtle

Origine al centro, x verso destra, y verso l'alto, un'unità = un punto della
tela, angoli in gradi, direzione 0 = est, `left` antiorario (geometria
confrontata con `turtle.TNavigator` di CPython 3). `forward fd backward bk
back right rt left lt goto setpos setposition setx sety setheading seth home
circle(raggio[, ampiezza[, passi]]) dot([dim[, colore]]) position pos xcor
ycor heading distance towards penup pu up pendown pd down isdown pensize width
pencolor fillcolor color colormode begin_fill end_fill filling speed
showturtle st hideturtle ht isvisible clear reset write(testo[, move[,
align]]) shape done mainloop`, la classe `Turtle` e `Vec2D`. Colori per nome
(black, white, red, green, blue, yellow, cyan, magenta, orange, purple, brown,
grey, gray, pink), `"#rrggbb"` o tuple con `colormode(1.0)` o `colormode(255)`.
La tartaruga è una freccia disegnata sopra la tela (non entra in
`get_pixel`); con `speed(0)` lo schermo si aggiorna alla fine.

## 9. matplotl

`plot([x,] y[, fmt][, color=…])`, `scatter(x, y)`, `bar(x, altezze[,
larghezza])`, `hist(dati[, bins])`, `boxplot(dati)`, `text(x, y, s)`,
`arrow(x, y, dx, dy)`, `axis([xmin, xmax, ymin, ymax])`, `axis("off" | "on" |
"auto")`, `xlim`, `ylim`, `grid([on])`, `title`, `xlabel`, `ylabel`, `clf`,
`cla`, `show`. Formati con le lettere dei colori (`b g r c m y k w`) e dei segni
(`-` linea, `o . + x * s ^ v d`); colori per nome; senza colore il ciclo di
matplotlib (tab10). Assi automatici con il 5 % di margine e le tacche «belle»
(1, 2, 5 × 10ⁿ); un grafico vuoto ha gli assi 0–1. `show()` disegna nella tela e
la mostra; poi si riparte da un grafico vuoto.

## 10. Memoria e tempi

- **Heap separato**: 512 KB nella PSRAM (48 KB in SRAM senza PSRAM),
  `MemoryError` quando finisce; heap e pila si liberano uscendo dalla modalità.
- L'interprete gira **a passi** su una pila propria (coroutine): la tastiera e
  il display restano vivi durante uno script lungo.
- Il record conserva la cartella dell'elenco, l'ultimo script e se la
  migrazione è già stata proposta (sezione `0x0114` v2, [STORAGE.md](STORAGE.md)).

## 11. Differenze dalla fx-CG50 e da CPython

Elenco completo in [SVILUPPO_v1.22.0 §5](reports/SVILUPPO_v1.22.0.md#5-differenze-inevitabili).
In breve: MicroPython 1.24.1 invece di 1.9.4 (più funzioni, qualche messaggio
diverso); nessun limite di 300 righe nell'editor (256 KB); disegno ridotto
sullo schermo da 320 punti; sequenze di `random` diverse dalla calcolatrice;
rispetto a CPython mancano `format()`, `math.log1p`, il passo nelle sezioni
delle stringhe e delle tuple (`s[::-1]`: `NotImplementedError`; con le liste
funziona) e alcuni metodi delle stringhe (`title`, `capitalize`, `zfill`,
`ljust`, `rjust`…); `str.upper` cambia solo le lettere ASCII; i reali si
stampano con 16 cifre significative al massimo e l'ordine dei dizionari grandi
non è quello d'inserimento.
