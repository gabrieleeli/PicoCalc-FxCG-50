# TABLE — v1.22.1 (parità completa con la fx-CG50 sulla Pimoroni Pico Plus 2 W)

Tabelle numeriche delle funzioni della lista delle relazioni, come nella
modalità Table della fx-CG50 (manuale, capitolo 5, pagine 5-32…5-37; il
manuale è usato solo come riferimento di comportamento). Codice:
`include/table_model.hpp`, `src/table_model.cpp` (logica, senza interfaccia),
`src/apps/table_app.cpp` (modalità), `src/apps/graph_plot.cpp`
(GPH-CON/GPH-PLT disegnati da GRAPH), `src/apps/graph_view.cpp` (v1.22.1:
riquadro della tabella e grafico dei punti, condivisi con GRAPH per il T+G e il
GtoT). Dalla v1.22.1 (branch della parità della v1.18.0, mai unito prima) Table ha la
**parità completa** sulla **Pimoroni Pico Plus 2 W**; il Raspberry Pi Pico 2 W,
congelato alla v1.16.0, non ha le voci nuove (STYLE resta il colore, niente
FORMAT, ANGLE, T+G e TRACE sulle righe; LISTMEM a 255):
tabella voce per voce in [GRAPH_PARITY.md](GRAPH_PARITY.md) (§9, T01–T13).

## Funzioni

Le funzioni Y1…Y20 sono **le stesse di GRAPH** (stessa memoria, stessi colori
e stessa selezione). La lista delle relazioni di TABLE mostra tutte le righe;
la tabella usa solo le funzioni selezionate del **tipo della tabella**
(Table Func):

| Tipo (TYPE) | Variabile | Colonne |
|---|---|---|
| Y= | X | Y1, Y2, … |
| r= | θ | r1, r2, … |
| Param | T | Xt1, Yt1, Xt2, Yt2, … |

Come sulla CG50 non si possono mescolare tipi diversi nella stessa tabella;
le righe di altri tipi (X=, disequazioni, …) sono mostrate in grigio e non
entrano nella tabella. Una riga vuota prende il tipo della tabella.

Tasti della lista: F1 SELECT, F2 DELETE (con conferma), F3 TYPE, F4 STYLE
(stile della linea del grafico di GPH-CON, v1.22.1), F5 SET, F6 TABLE, EXE o →
per modificare la riga (editor naturale: F1 a/b, F2 √, F3 potenza, F4
variabile, F5 |x|, OPTN › ANGLE °/ʳ/ᵍ dalla v1.22.1), digitare per
sostituirla. OPTN › FORMAT (Line Style, Line Color) cambia il colore della
colonna e del grafico (manuale 5-33, come FORMAT di Graph). SETUP apre il Setup
della modalità.

## Variabile (Setup "Variable") e SET

- **Range**: SET → Start, End, Step (Step > 0, Start ≤ End); righe Start,
  Start+Step, … fino a End (tolleranza di arrotondamento: −0.3…0.3 passo 0.1
  dà esattamente 0 al centro).
- **List 1…6**: i valori della lista diventano la variabile.
- Setup di TABLE: Variable (Range, List 1–26 dalla v1.11.0), Derivative (On/Off), Angle
  (Deg/Rad/Gra), **Dual Screen** (T+G / Off, v1.22.1). Derivative e Angle sono
  condivisi con GRAPH; Dual Screen di Table è separato da quello di Graph.

Limiti: **999 righe** (Memory ERROR oltre); lista vuota → Dimension ERROR;
Step ≤ 0 o End < Start → Argument ERROR (il modulo SET torna ai valori
precedenti, EXIT esce).

## La tabella

- F6 TABLE genera la tabella; le righe restano (anche dopo lo spegnimento,
  nel workspace in flash) finché non si genera di nuovo o si cancella.
- Celle di **al massimo 6 caratteri** compreso il segno (manuale 5-33), con
  il maggior numero di cifre significative: `-2.625`, `0.3333`, `1.23E6`,
  `1.3E-4`; `ERROR` dove la funzione non è definita. In basso il valore
  completo della cella selezionata nel formato di visualizzazione corrente
  (`dY/dX=` / `dr/dθ=` per le colonne delle derivate).
- Derivative On aggiunge una colonna di derivata per ogni funzione (Y1',
  Yt1' = dY/dX per le parametriche, r1' = dr/dθ); una funzione con
  intervallo `[a,b]` o sovrapposizione `[A=…]` dà errore (manuale 5-34).
- Cursore: ←/→ tra le colonne (anche la colonna della variabile), ↑/↓,
  PgUp/PgDn, Home/End. Si vedono 4 colonne di funzioni e ~12 righe; lo
  scorrimento segue il cursore.

Tasti della tabella:

| Tasto | Funzione |
|---|---|
| F1 FORMULA / EXIT | torna alla lista delle relazioni |
| F2 DELETE | cancella la tabella (con conferma) |
| F3 ROW | DELETE (riga), INSERT (copia della riga sopra di essa), ADD (copia sotto); poi EDIT cambia il valore |
| F4 EDIT / EXE | nuovo valore della variabile della riga (anche espressioni: `pi/4`); un valore non valido (1/0) dà errore e lascia il valore originale |
| cifra, `-`, `.`, `(` | come EDIT, con il primo carattere digitato |
| F5 GPH-CON / F6 GPH-PLT | GRAPH disegna i punti della tabella collegati / isolati (Y=: (x, y); r=: polare; Param: (Xt, Yt)); G⇔T, EXIT o AC tornano alla tabella; TRACE va da una riga della tabella all'altra (anche con Variable = LIST o righe modificate, v1.22.1); Zoom, Sketch, FORMAT e PAN funzionano |
| OPTN → LISTMEM | copia la colonna del cursore (anche la variabile) in List 1–26 (v1.11.0); 999 valori per lista sulla Plus (255 sul Pico 2 W congelato), 1 530 / 20 000 in tutte le liste (Pico 2 W / Plus); una cella non definita dà errore |

## T+G: tabella e grafico insieme (v1.22.1, manuale 5-36, 5-37)

Con SET UP › Dual Screen = **T+G** la schermata della tabella è divisa: il
grafico sta **sopra** (320×140) e la tabella **sotto** (sulla fx-CG50 a
sinistra e a destra: la PicoCalc ha uno schermo quadrato, differenza DI-1 di
[GRAPH_PARITY.md](GRAPH_PARITY.md)). La tabella resta attiva con tutti i suoi
tasti; GPH-CON / GPH-PLT disegnano i punti nel riquadro sopra e rendono attivo
il grafico (TRACE sulle righe, con la riga della tabella che segue il
puntatore; Zoom, Sketch, PAN); OPTN › CHANGE o AC rendono attiva di nuovo la
tabella e il grafico resta disegnato fino a FORMULA, DELETE o una tabella
nuova. Screenshot 159, 160.

Le colonne delle funzioni non si modificano direttamente (manuale 5-34).

## Dal CAS (v1.34.0, solo Pimoroni Pico Plus 2 W)

Il tasto **TABLE** del CAS scrive una funzione di una variabile nella prima riga Y libera e
apre Table ([CAS.md](CAS.md#collegamenti)). Le righe già usate non cambiano mai.

## Persistenza

- Workspace in flash, **versione 4**: variabile, lista, tipo, righe generate
  (anche modificate) e stato della tabella; i record v1–v3 sono letti (la
  tabella va generata di nuovo). v1.22.1: il Dual Screen T+G nella sezione
  `0x0106` del record (scritta solo se attivo, solo sulla Plus) e nella
  chiave `tabledual=On` del `.pcgraph`.
- Progetto `.pcgraph`: `table=Start;End;Step`, `tablevar=Range|List1…6`,
  `tablefunc=Y=|r=|Param` (chiavi aggiunte in modo compatibile). Le righe
  non fanno parte del progetto e non lo marcano come modificato.

## Memoria e prestazioni

Le righe occupano 8 byte ciascuna (≤ 8 KB); le celle non sono memorizzate:
sono calcolate per le righe visibili a ogni ridisegno (al più ~50 celle; le
derivate usano Ridders). Il motore è ricompilato solo quando cambiano
funzioni, variabili A–Z, liste, angolo, Derivative o tipo (impronta FNV-1a).
Tempi sul RP2350 da misurare (vedi `docs/HARDWARE_TEST_v1.8.0.md`, HW-34).

## Scelte e differenze rispetto alla CG50

- INSERT/ADD inseriscono una copia della riga (il valore si cambia con
  EDIT): il manuale dice solo «insert/add row» e non il valore della riga
  nuova, quindi non è una differenza.
- Liste di 999 elementi come la CG50 sulla **Pimoroni Pico Plus 2 W**; sul
  Pico 2 W congelato 255 per lista e 1 530 in tutto (record del workspace da
  59,75 KB): la decisione D4 del branch (999 anche sul Pico 2 W) non è entrata.
- Con una sovrapposizione `[A=…]` senza Derivative la colonna usa il primo
  valore di A.
- T+G sopra/sotto invece che sinistra/destra; «dY/dX=» nella riga del valore
  in basso (la riga in alto è la barra di stato): differenze DI-1 e DI-5 di
  [GRAPH_PARITY.md](GRAPH_PARITY.md).
- Il Dual Screen di Table e quello di Recursion sono due impostazioni separate, ognuna nel SET UP
  della sua modalità ([RECURSION.md](RECURSION.md)); sulla fx-CG50 è una sola.

## Test

`table_test` (171 controlli): righe (intervalli positivi, negativi, misti,
limiti), celle di 6 caratteri, valori contro formule chiuse (polinomio,
seno in Rad e Deg, esponenziale, logaritmo, razionale con polo, radice),
derivate, r= e Param, flussi da tastiera (lista, SET, TABLE, modifica della
funzione e aggiornamento, scorrimento, EDIT, ROW, LISTMEM, GPH-CON, DELETE,
Variable = List, Setup, STYLE, SELECT, 999 righe), persistenza v4 e lettura
v3, chiavi `.pcgraph`. Screenshot `32`, `35`–`37`.

v1.22.1 (solo Plus): `table_v118_test` ( FORMAT e STYLE, ANGLE, AC dopo
GPH-CON, TRACE sulle righe, PAN, T+G, LISTMEM a 999), `workspace_v118_test`
(sezione `0x0106`, parte Dual delle strisce), `graph_v118_test` (GtoT).
Screenshot `159`, `160`.
