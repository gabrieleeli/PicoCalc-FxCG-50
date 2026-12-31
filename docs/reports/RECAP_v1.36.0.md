# Recap del progetto e parità con la Casio fx-CG50 — v1.36.0

Fotografia alla chiusura della v1.36.0, fatta leggendo codice, registro delle modalità, prove e
documenti. Prende il posto del [recap della v1.14.0](RECAP_v1.14.0.md), quando le modalità complete erano
3 su 20.

> In breve: sulla **Pimoroni Pico Plus 2 W** ci sono 20 delle 21 modalità della fx-CG50 (manca E-CON4,
> che vuole un accessorio), tutte alla parità con la guida 3.60 salvo le differenze del §5. In più ci sono
> CAS, Conversion, AI Chat e Symbols. **Nessuna funzione è mai stata provata sulla PicoCalc**: tutto ciò
> che segue vale per il codice, provato sul PC.

## 1. Che cos'è

Firmware in C++20 per la **ClockworkPi PicoCalc** che riproduce il comportamento della Casio fx-CG50
(schermate, tasti, messaggi, risultati esatti). Non è un emulatore e non contiene codice, grafica o testi
di Casio. Una chat AI passa da un relay HTTPS, che tiene le chiavi lontane dalla calcolatrice.

| Voce | Valore |
|---|---|
| Schede | **Pimoroni Pico Plus 2 W** (RP2350B, 16 MB di flash, 8 MB di PSRAM), principale; **Raspberry Pi Pico 2 W** (4 MB di flash), congelata alla v1.16.0 |
| Codice | circa 155 000 righe di sorgenti e 66 000 di prove, più Giac, LibTomMath, MicroPython, FatFs e LittleFS |
| Menu | 25 voci: 21 della fx-CG50, 4 in più |
| Dati | lo stato di lavoro nella flash interna, i file dell'utente sulla microSD (sul Pico 2 W anche nella flash interna) |

Dimensioni, numeri dei test e memoria dell'ultima verifica: [BUILD_STATUS](../BUILD_STATUS.md).

## 2. Come ci si è arrivati

La tabella delle versioni è nel [README](../../README.md#versioni). In breve: base e grafici fino alla
v1.9.0; Run-Matrix, Equation e 3D Graph fino alla v1.14.0; dalla v1.15.0 le fondamenta comuni e poi una
modalità per versione fino alla v1.32.0; CAS dalla v1.33.0 alla v1.35.0; questa revisione.

## 3. Architettura in una pagina

```
Modalità (src/apps/*_app.cpp)      un controller per modalità, stato in un *_ui.hpp
Cornice   AppManager · Context · registro · ModeShell · widget (Form, liste, griglie, file)
Disegno   ui_kit · math_renderer · natural_editor · graph_view · canvas a riquadri 16×16
Nuclei    run_matrix · equation · graph_* · statistics · distribution · spreadsheet · geometry · conic ·
          recursion · dyna · financial · picture_plot · graph3d · program_* · cas_* · python_port
Motore    expression (un solo parser e valutatore) · exact · calc_library · dist_math · conic_math · units
Dati      Workspace a sezioni → record con CRC in due copie nella flash; file tipizzati sulla microSD
Schede    porta Pico (LCD, tastiera I2C, SD, USB, Wi-Fi) · porta PC (simulatore e prove)
```

- `architecture_test` controlla che ogni modalità usi solo i servizi e i dati che dichiara.
- Un lavoro lungo è un `step::Task` a passi: AC lo ferma e lo schermo resta vivo.
- CAS, Program e Python girano su una pila propria.

## 4. Parità modalità per modalità

«Guida» è il capitolo della guida 3.60. **Completa**: ogni voce della tabella di parità c'è, è una
differenza inevitabile del §5, oppure è scritta nell'ultima colonna. Il confronto voce per voce è in
[PARITA_v1.36.0](PARITA_v1.36.0.md) e, per i capitoli già completi, nelle `ANALISI_FONTI` della versione
indicata.

| # | Modalità | Guida | Plus | Pico 2 W | Versione | Che cosa resta diverso, oltre al §5 |
|---|---|---|---|---|---|---|
| 1 | Run-Matrix | 1, 2, 3 | Completa | Completa | 1.13.0, 1.36.0 | celle complesse nelle liste 1–26: solo in List Ans e nelle matrici; accetta anche Σ e ∫ annidati |
| 2 | Statistics | 6 | Completa | v1.16.0 | 1.18.0, 1.36.0 | Sin e Logistic con un metodo proprio |
| 3 | eActivity | 10 | Completa | Completa | 1.16.0 | strisce E-CON4 |
| 4 | Spreadsheet | 9 | Completa | — | 1.29.0 | — |
| 5 | Graph | 5 | Completa | senza Dual Screen | 1.22.1 | Dual Screen sopra e sotto |
| 6 | Dyna Graph | 5-42…5-44 | Completa | — | 1.26.0 | al più 100 grafici |
| 7 | Table | 5-32…5-37 | Completa | senza Dual Screen | 1.22.1 | — |
| 8 | Recursion | 5-45…5-49 | Completa | — | 1.24.0 | — |
| 9 | Conic Graphs | 5-48, 5-59…5-61 | Completa | — | 1.27.0 | — |
| 10 | Equation | 4 | Completa | Completa | 1.12.0 | — |
| 11 | Program | 8 | Completa, con altri linguaggi | — | 1.21.0 | C, C++, C#, Java al posto del Basic Casio |
| 12 | Financial | 7 | Completa | — | 1.28.0 | — |
| 13 | E-CON4 | — | Non realizzabile | — | — | vuole il data logger di Casio |
| 14 | Link | 13, β | Completa, tra PicoCalc | — | 1.31.0, 1.36.0 | nessuno scambio con calcolatrici Casio |
| 15 | Memory | 11 | Completa | v1.16.0 | 1.31.0 | — |
| 16 | System | 12 | Completa | v1.16.0 | 1.31.0 | lingua: solo Memory, System e Link |
| 17 | Geometry | 14 | Completa | — | 1.19.0, 1.36.0 | — |
| 18 | Picture Plot | 15 | Completa | — | 1.30.0 | — |
| 19 | 3D Graph | 16 | Completa | griglia ridotta | 1.14.0 | — |
| 20 | Python | 17 | Completa | — | 1.22.0 | MicroPython 1.24.1 invece di 1.9.4 |
| 21 | Distribution | 18 | Completa | — | 1.32.0 | — |

**In più rispetto alla fx-CG50**

| Modalità | Che cosa fa |
|---|---|
| CAS (Plus) | calcolo simbolico con studio di funzione e passaggi ([CAS.md](../CAS.md)) |
| Conversion | 77 grandezze e 771 unità sulla Plus; le conversioni metriche sul Pico 2 W |
| AI Chat | Claude e ChatGPT dal relay |
| Symbols | guida dei simboli, 73 costanti fisiche sulla Plus |

## 5. Differenze inevitabili, in un posto solo

### Valgono per tutte le modalità

| Differenza | Perché |
|---|---|
| Schermo 320 × 320 invece di 384 × 216: i grafici sono 320 × 282, le tabelle hanno altre righe e colonne | pannello della PicoCalc |
| Tasti: F6 = SHIFT F1, SHIFT = F7, OPTN = F8, VARS = F9, SET UP = F10, AC = SHIFT Esc | tastiera della PicoCalc |
| Icone, disegni e colori propri; ▶ al posto di ▷ | nessuna grafica di Casio; caratteri disponibili |
| Messaggi con il nome della calcolatrice e la spiegazione in italiano | scelta del progetto |
| File del progetto (`.pcgraph`, `.pcsheet`, `.pcpict`, `.pcmem`…) sulla microSD: `g1m`, `g3m`, `g3p`, `g3e` non si leggono | formati di Casio |
| Calcoli in virgola mobile a 64 bit (circa 15 cifre), non decimali | processore |
| Nessuna data nei file e nei certificati | la PicoCalc non ha un orologio |
| Codici QR del CATALOG | portano al sito di Casio |

### Per modalità

| Modalità | Differenza | Perché |
|---|---|---|
| Graph, Table | Dual Screen sopra e sotto, con F6 SOTTO/SOPRA e indicatori S/E | schermo quadrato |
| Graph | cartelle delle immagini di un livello, da `PICOCALC/PICT` | archivio del progetto |
| Dyna Graph | pause a tempo tra i grafici; R, T, X, Y, E, I non sono coefficienti | processore più veloce; nomi riservati |
| Conic Graphs | l'intervallo del parametro lo sceglie il programma; SKETCH senza Inverse; PICTURE solo da Graph | la curva è sempre intera; una conica non è una funzione |
| Statistics | frequenze fino a 100 000; ANOVA a due vie con lo stesso numero di dati per cella | limiti scelti |
| Spreadsheet | 5 colonne e 12 righe; nessun limite di 30 KB; Auto Save con regole proprie | schermo e archivio |
| Financial | →Ans nella schermata del risultato | aggiunta |
| Program | C, C++, C# e Java con la libreria `fx`; sorgenti normali, modificabili sul PC | scelta del proprietario (v1.21.0) |
| Python | disegno 384 × 192 ridotto a 320 × 160; file fino a 256 KB; `random` con altre sequenze; i limiti di MicroPython rispetto a CPython (DP8–DP14 di [SVILUPPO_v1.22.0](SVILUPPO_v1.22.0.md)) | schermo; versione di MicroPython |
| Memory | la memoria di archiviazione è la cartella `PICOCALC`; OPT ripulisce invece di ricompattare | microSD con FAT |
| System | un solo tipo di batteria; OS Update riavvia in BOOTSEL; la lingua sta nel firmware | hardware |
| Link | cavo USB-C tra due PicoCalc; niente Projector, Screen Receiver e altri modelli Casio; disco USB con conferma prima di cancellare la memoria | presa a tre poli assente; protocolli di Casio |
| Examination | si avvia da Link › EXAM, non all'accensione; il tempo conta solo ad apparecchio acceso | l'accensione è del controllore della tastiera |
| Geometry | casella di misura anche con OPTN; Clr Constraint non tocca le costruzioni | tastiera; costruzioni sempre legate |
| Picture Plot | 999 punti su un'immagine sola; MAKE per creare un flipbook; dati in un file accanto all'immagine | scelta del proprietario; formati propri |
| 3D Graph | sul Pico 2 W 25 punti per lato e nessun z-buffer | memoria |
| eActivity | documenti fino a 256 KB (24 KB sul Pico 2 W); immagini larghe 320 punti | memoria e schermo |
| Distribution | 24 funzioni, LIMIT, tabella e striscia in più | aggiunte approvate |

**Più larghe della calcolatrice**: seno, coseno e tangente oltre 9×10⁹ gradi; ∫, Σ, d/dx annidati fino a
quattro volte; List Ans con i due estremi per InvNormCD centrale; cronologia di 200 righe.

**Da confrontare con una fx-CG50 vera**, perché la guida non lo dice: vedi [ROADMAP](../ROADMAP.md), §2.

## 6. Raspberry Pi Pico 2 W

È congelato alla v1.16.0: Run-Matrix, Statistics di base, eActivity, Graph, Table, Equation, 3D Graph,
Memory, System, Conversion, AI Chat e Symbols. Riceve solo le correzioni di errori del codice comune;
quelle di questa versione sono elencate in [REVISIONE](REVISIONE_v1.36.0.md). Le altre modalità mostrano
«Non disponibile sul Raspberry Pi Pico 2 W».

## 7. Come si verifica

- Prove automatiche sul PC per le due schede, con riferimenti esterni: SymPy, mpmath, SciPy, statsmodels,
  gcc, g++, .NET e Mono, javac, CPython.
- Controlli della memoria e delle corse (ASan, UBSan, TSan), fuzzing dei formati e dei tasti.
- Simulatore con il confronto delle schermate pixel per pixel.
- Pila misurata sul codice ARM; dimensioni controllate a ogni build.

**Il punto debole resta uno**: nessuna prova fisica. Si comincia da
[COLLAUDO_ESSENZIALE](../COLLAUDO_ESSENZIALE.md).

## 8. Problemi aperti e proposte

Problemi noti, con il motivo per cui restano: [REVISIONE](REVISIONE_v1.36.0.md), «Problemi già noti».
Proposte non fatte (GraphApp su `GraphPictures`, traduzione in inglese e altre): [ROADMAP](../ROADMAP.md), §3.
