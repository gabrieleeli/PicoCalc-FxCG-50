# Dyna Graph — guida (v1.26.0, Available)

Solo **Pimoroni Pico Plus 2 W**. MENU › **6**. Comportamento delle sezioni
5-42…5-44 del manuale fx-CG50 v3.60, descritto con parole nostre; la tabella di
parità DG-01…DG-40 è in
[reports/ANALISI_FONTI_v1.26.0.md](reports/ANALISI_FONTI_v1.26.0.md) e la
copertura dei test in [reports/SVILUPPO_v1.26.0.md](reports/SVILUPPO_v1.26.0.md).
Sul Raspberry Pi Pico 2 W la modalità non esiste (immagine congelata).

Dyna Graph disegna una funzione più volte facendo variare uno dei suoi
coefficienti (la **Dynamic Var**) da Start a End a passi di Pitch: ogni valore
è un grafico, e i grafici si susseguono come un'animazione.

## 1. Lista delle relazioni (Dynamic Func)

All'ingresso c'è la lista **Y1–Y20 di Graph**: le stesse funzioni, con tipo,
colore e stile della linea. Ciò che si scrive qui si vede in Graph e viceversa.
La selezione di Dyna (il segno sull'«=») è **propria** di Dyna e non tocca
quella di Graph.

| Tasto | Che cosa fa |
|---|---|
| ↑ ↓ | scorre le righe (20, in cerchio) |
| EXE, o un carattere | scrive o modifica la funzione della riga (Syntax ERROR prima di scrivere); la riga scritta diventa l'unica selezionata. Con il tipo Param si scrivono due righe, Xt e Yt |
| F1 SELECT | seleziona o deseleziona la riga; solo i tipi Y=, r= e Param (gli altri: «Invalid graph type») |
| F2 DELETE | cancella la riga, con conferma |
| F3 TYPE | F1 Y=, F2 r=, F3 Param per la riga |
| F4 VAR | apre la VAR della funzione selezionata (§2) |
| F5 BUILT-IN | i sette tipi: Y=Ax+B, Y=A(x−B)²+C, Y=Ax²+Bx+C, Y=Ax³+Bx²+Cx+D, Y=Asin(Bx+C), Y=Acos(Bx+C), Y=Atan(Bx+C); il tipo scelto si scrive nella riga (testo `A sin(Bx+C)`…) e la seleziona da sola |
| F6 RECALL | richiama la Dynamic Graph Memory (§5) e disegna subito; vuota: «Memory ERROR» |
| SHIFT F3 V-WIN | la V-Window di Graph (§4) |
| SHIFT MENU (SET UP) | il Setup di Dyna (§4) |
| OPTN | 1 FORMAT (colore e stile della riga, gli stessi di Graph), 2 OPEN, 3 SAVE·AS (file `.pcdyna`, §5) |
| EXIT | menu principale |

Errori della selezione: nessuna riga selezionata → «No item is selected»; più
di una → «Too Many Functions».

## 2. VAR: coefficienti, intervallo, velocità

La VAR elenca i **coefficienti** della funzione selezionata: le lettere A–Z
diverse dalla variabile (x per Y=, θ per r=, T per Param) e dai nomi riservati
del parser (R, T, X, Y, E, I: differenza D7). I valori sono quelli delle
variabili A–Z della memoria, le stesse di Run-Matrix. Il coefficiente
evidenziato in blu è la **Dynamic Var**.

| Tasto | Che cosa fa |
|---|---|
| ↑ ↓ | scorre i coefficienti |
| EXE, o una cifra | scrive il valore del coefficiente (nella variabile A–Z); EXE passa al seguente |
| F1 SEL | il coefficiente evidenziato diventa la Dynamic Var |
| F2 SET | Start, End, Pitch (gli stessi di VARS › DYNA in Run-Matrix); EXE passa al campo seguente, EXIT o F6 OK conferma |
| F3 SPEED | F1 Stop&Go, F2 Slow, F3 Normal, F4 Fast |
| F6 DYNA | avvia il disegno (§3) |
| EXIT | torna alla lista |

Funzione senza coefficienti, o Dynamic Var che non c'è nella funzione: «No
Variable». Limiti dell'intervallo: Pitch nullo o di segno contrario a
End − Start → «Argument ERROR»; più di **100** grafici → «Range ERROR»
(differenza D4); Start = End dà un solo grafico.

Velocità: tra un grafico e il seguente una pausa di 600 ms (Slow), 300 ms
(Normal) o 150 ms (Fast) (differenza D5: il Cortex-M33 calcola un grafico in
molto meno tempo della pausa).

## 3. Il disegno

Il disegno usa la **V-Window di Graph**, il colore e lo stile della riga e il
Draw Type del Setup (Connect o Plot). In alto a sinistra il valore della
Dynamic Var («A=2»), a destra la velocità; con Graph Func On, in basso, la
funzione. Ogni grafico si calcola a passi brevi (la tastiera resta sempre
pronta) e si conserva: un grafico già calcolato si ridisegna subito.

- **Cont** (Dynamic Type del Setup): Start → End → Start… senza fine.
- **Stop**: avanti e indietro, si ferma dopo **10** disegni (con Start 2, End 5,
  Pitch 1: 2, 3, 4, 5, 4, 3, 2, 3, 4, 5); a fine disegno EXE ricomincia.
- **Stop&Go**: il primo grafico e poi una pausa; **EXE** il grafico seguente
  nell'ordine del disegno, **→** o **+** il valore seguente, **←** o **−** il
  precedente.
- **AC**: interrompe il calcolo in corso (Break) e apre il **menu della
  velocità**: F1 Stop&Go, F2 Slow, F3 Normal, F4 Fast riprendono alla velocità
  scelta; F5 **STORE** salva la Dynamic Graph Memory (con conferma); EXIT o AC
  riprendono.
- **OPTN**: Fade I/O dello sfondo (← → a passi del 5 %, EXIT chiude).
- **EXIT**: fine del disegno, ritorno alla VAR (alla lista dopo RECALL; a
  Run-Matrix, al programma o al documento se il disegno era partito da lì).

Il coefficiente variabile è legato **solo nel calcolo**: la variabile A–Z
della memoria non cambia. I punti non definiti (Math ERROR in un punto)
interrompono la linea come in Graph. I tipi r= e Param usano Tθmin, Tθmax e
Tθptch della V-Window.

Nel disegno di Dyna non ci sono Trace, Zoom, Sketch né tabelle (come sulla
calcolatrice).

## 4. Setup e V-Window

**SET UP** (SHIFT MENU dalla lista o dalla VAR): le tre voci di Dyna, salvate
nella sezione di Dyna del record, poi le voci di Graph condivise.

| Voce | Valori |
|---|---|
| Dynamic Type | Cont, Stop |
| Locus | Off, On: i grafici già disegnati restano sovrapposti fino alla fine del disegno (avanti e indietro non li cancellano) |
| Y=Draw Speed | Norm; High: un punto sì e uno no dell'asse x (metà delle valutazioni), solo per Y= |
| Draw Type, Angle, Grid, Axes, Label, Graph Func, Background | quelle di Graph (lo sfondo è una Picture Memory) |

**V-Window** (SHIFT F3): quella di Graph, condivisa (Xmin…Yscale, Tθmin,
Tθmax, Tθptch); F1 INITIAL, F2 TRIG, F3 STANDRD, F6 OK.

## 5. Dynamic Graph Memory e file

**STORE** (F5 del menu della velocità) conserva **un** insieme di condizioni
(un secondo STORE sostituisce il primo): riga, testo, tipo, colore e stile della
funzione, Dynamic Var, valori degli altri coefficienti, Start/End/Pitch,
velocità, Dynamic Type, Locus, Y=Draw Speed e V-Window. **RECALL** (F6 della
lista) le rimette e disegna subito. In MEMORY la voce **DYNA MEM** mostra se è
usata («1 insieme» o «vuota») e la cancella.

OPTN › OPEN e SAVE·AS: file `.pcdyna` **v2** in `PICOCALC/DYNA` con le stesse
condizioni della Dynamic Graph Memory (formato in [FILE_FORMATS.md](FILE_FORMATS.md));
i `.pcdyna` **v1** della v1.17.0 si aprono e la loro funzione va nella riga
evidenziata.

La sezione `0x0105` del record è **v2** (stato di Dyna e Dynamic Graph
Memory); la v1 della v1.17.0 si legge e la sua funzione propria si adotta nella
prima riga libera della lista ([STORAGE.md](STORAGE.md)).

## 6. Comandi, VARS, eActivity

Run-Matrix e programmi (anche dal CATALOG, SHIFT 4):

| Comando | Effetto |
|---|---|
| `D SelOn n`, `D SelOff n` | seleziona o deseleziona Yn per Dyna (n da 1 a 20) |
| `D Var v` | la Dynamic Var (una lettera) |
| `Y=Type`, `r=Type`, `ParamType` | il tipo delle funzioni nuove di Graph |
| `LocusOn`, `LocusOff` | Locus del Setup |
| `Y=DrawSpeedNorm`, `Y=DrawSpeedHigh` | Y=Draw Speed del Setup |
| `DrawDyna` | controlla le condizioni (gli stessi errori di DYNA) e apre il disegno di Dyna; EXIT torna a Run-Matrix o al programma |

I comandi diversi da DrawDyna mostrano «Done» e non aprono nulla. Sulla tastiera
della PicoCalc l'editor matematico non inserisce spazi: `D Var B` si scrive dal
CATALOG (gli altri comandi si possono anche battere lettera per lettera).

VARS › DYNA: **D Start**, **D End**, **D pitch** si leggono e si assegnano in
Run-Matrix (`1→D Start`).

eActivity: la striscia **Dynamic Graph** conserva lo stato di Dyna e la parte
Graph (funzioni, V-Window) e si apre direttamente sul disegno; EXIT torna al
documento.

## 7. Differenze inevitabili

D1 schermo 320 × 320; D2 tasti della PicoCalc (+ e − come → e ← in Stop&Go);
D3 la striscia porta anche la parte Graph; D4 al più 100 grafici; D5 pause a
tempo; D6 DYNA MEM nel record e nel `.pcdyna`; D7 le lettere R, T, X, Y, E, I
non sono coefficienti. Dettagli in
[reports/ANALISI_FONTI_v1.26.0.md](reports/ANALISI_FONTI_v1.26.0.md) §6.

## Schermate

Dal simulatore (`tests/sim/dyna_v126.txt`): 340 BUILT-IN, 341 lista, 342 VAR,
343 SET, 344 SPEED, 345 animazione, 346 menu della velocità, 347 STORE, 348 SET
UP, 349 Locus, 350 OPTN, 351 MEMORY con DYNA MEM, 352 DrawDyna da Run-Matrix,
353 ritorno a Run-Matrix; 131–132 (`base_v117.txt`) rifatte.
