# Collaudo su PicoCalc fisica — v1.22.1 (CONVERSION, costanti, Graph e Table)

Questa procedura verifica sul dispositivo la v1.22.1
([reports/SVILUPPO_v1.22.1.md](reports/SVILUPPO_v1.22.1.md)): sulla **Pimoroni
Pico Plus 2 W** le funzioni dei tre branch mai uniti prima — **CONVERSION
completo** ([CONVERSION.md](CONVERSION.md)), il **catalogo delle costanti**
([PHYSICAL_CONSTANTS.md](PHYSICAL_CONSTANTS.md)) e **Graph e Table alla parità
del capitolo 5** ([GRAPH_PARITY.md](GRAPH_PARITY.md), [TABLE.md](TABLE.md)) —
con le sezioni nuove `0x0104`, `0x0106` e `0x0113` del record. Il **Raspberry Pi
Pico 2 W è congelato**: si controlla che si comporti come la v1.22.0 (la sua
immagine cresce di 13 556 B per lo spostamento del disegno di Graph e Table in
`graph_view.cpp`, senza funzioni nuove). **Nessuna voce è stata provata su
hardware**: fino a quando i risultati non arrivano dal dispositivo nessuna voce
è dichiarata provata. Riportare per ogni prova l'esito (OK / KO / non
eseguita), le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-353** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.22.0](HARDWARE_TEST_v1.22.0.md))
restano valide e vanno eseguite con il firmware 1.22.1. Prove aggiuntive:
**HW-354…HW-371**, sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.22.1` (`picocalc_fxai_pico_plus_2w-v1.22.1.uf2`,
   `picocalc_fxai_pico2w-v1.22.1.uf2`), controllati con `sha256sum -c SHA256SUMS`,
   oppure compilati con `scripts/build.sh --board …`.
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[flash]`, `[DIAG]`, `[fault]`).
3. Un dispositivo con la **v1.22.0** installata e un workspace usato (cronologia
   con `10[cm]▶[in]` e `physc*2`, Y1–Y2, un progetto `.pcgraph`, un'immagine
   `PICT01.pcpict`, uno sfondo con Fade 40 %).
4. Una microSD FAT32; sul PC il repository (screenshot 256–283) e un cronometro.

## 1. Prove

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-354 | Aggiornamento dalla v1.22.0 alla v1.22.1 sulla Plus; MENU › 1, 5, 7, K, N | nessun avviso di sezione danneggiata; cronologia, Y1–Y2, V-Window, progetto e immagini come prima; Setup di Graph con «Dual Screen» al posto di «Fade I/O» | foto, log `[flash]` |
| HW-355 | **Pico 2 W**: aggiornamento alla v1.22.1 | stesse modalità e schermate della v1.22.0: Conversion a 10 grandezze, CONST con 10 voci, Symbols a 17 pagine, Setup di Graph con «Fade I/O», STYLE di Table = colore; immagine come in BUILD_STATUS | foto del menu e del Setup |
| HW-356 | CONVERSION: elenco raggruppato, ricerca «poll», Lunghezza cm → in con il valore `1/3` | come gli screenshot 256–258: risultato decimale ed esatto, in Ans | foto |
| HW-357 | CONVERSION: F3 ALL, F2 SWAP, F4 PREFIX (Pa → kPa, B → GiB), F5 COPY e Ctrl+V in Run-Matrix | come gli screenshot 259–260; COPY incolla il numero leggibile dal parser | foto |
| HW-358 | Fotone 532 nm → eV; formato colori `#E8601E`; date `2026-11-17` con ALL | come gli screenshot 261–264 (anteprima del colore sul pannello) | foto del pannello |
| HW-359 | Valute: F1 senza tasso, F4 TASSI USD 1.08, 100 EUR → USD; preferito e recente; spegnere e riaccendere | «Argument ERROR» senza tasso; 108; dopo il riavvio tasso, preferito e recente ci sono (sezione `0x0113`) | foto, log `[flash]` |
| HW-360 | Run-Matrix: `100[°C]▶[°F]`, `1[atm]▶[mmHg]`, `10[nm]▶[eV]`, `1[px]▶[in]`; OPTN › CONVERT | 212, 760, 123.984…, «Syntax ERROR» per `[px]`; il menu CONVERT ha le 106 unità della fx-CG50 nell'ordine del manuale | foto |
| HW-361 | Run-Matrix OPTN › CONST › Atomiche e nucleari › mₑ, `×`, CONST › Universali › c, `^2`, EXE; `g0^2` scritto a mano e richiamato dalla cronologia | come gli screenshot 265–267: 8.187105788×10⁻¹⁴; `g₀` è un solo token (9.80665² = 96.17…) anche dalla cronologia | foto |
| HW-362 | Symbols: pagine COSTANTI 5/23 … 11/23, scorrimento oltre 6 voci, riquadro con nome, valore, incertezza | come gli screenshot 268–270; glifi ħ ₕ ₖ ₘ ₙ ₚ ⊕ ☉ leggibili sul pannello | foto del pannello |
| HW-363 | Graph: Setup › Dual Screen G+G; V-Window F6 SOTTO; OPTN › COPY; S/E nella lista; ZOOM IN | come gli screenshot 271–275: principale sopra, sotto-schermo sotto con la sua V-Window; lo ZOOM cambia il sotto-schermo | foto, tempo del ridisegno dei due riquadri |
| HW-364 | Graph to Table: TRACE + EXE su tre punti, OPTN › CHANGE, R•DEL, LISTMEM in List 3 | come gli screenshot 276–277; List 3 con le righe della tabella | foto |
| HW-365 | Table: Setup › Dual Screen T+G, GPH-CON, TRACE (le righe della tabella), CHANGE, AC | come gli screenshot 282–283; il grafico resta sopra la tabella attiva | foto |
| HW-366 | Coordinate accanto al puntatore (Coord On), una disequazione Y> in TRACE («X:», «Y:»), il tasto X,θ,T durante il TRACE | come lo screenshot 278; la finestra del valore si apre col tasto della variabile | foto |
| HW-367 | SKETCH › Tangent con OPTN › FORMAT (Dot, Red) durante l'operazione; Plot e Text dopo FORMAT | come lo screenshot 279; stile e colore valgono per l'operazione in corso | foto |
| HW-368 | PICTURE › SAVE•AS in una cartella nuova (NEW F) sotto `PICOCALC/PICT`; OPEN dalla cartella; Fade I/O col cursore ←/→ | come lo screenshot 280; l'immagine si riapre con i due livelli; il Fade schiarisce solo lo sfondo | foto, file sulla SD |
| HW-369 | Editor di Graph e Table: OPTN › ANGLE (° ʳ ᵍ) in `sin(30°)` con l'angolo in radianti | come lo screenshot 281; il grafico usa i gradi indicati | foto |
| HW-370 | Tempi sul Cortex-M33: conversione con 771 unità (ALL), ricerca, G+G con 10 grafici, GtoT con 999 righe, disegno di casioplot (riduzione della tela spostata nel nucleo, controller di Python a `-Os`) | tempi paragonabili alla v1.22.0 (casioplot) e fluidi; nessun `[fault]` | tempi, log `[mem]` |
| HW-371 | Ritorno alla v1.22.0 dopo la v1.22.1 sulla Plus (con tassi, preferiti, G+G e T+G impostati), salvataggio, poi di nuovo alla v1.22.1 | la v1.22.0 parte senza avvisi e conserva le sezioni `0x0104`, `0x0106`, `0x0113`; tornando alla v1.22.1 tassi, preferiti, recenti e Dual Screen ci sono ancora (le immagini a due livelli e le cartelle non si aprono con la v1.22.0) | esito, log `[flash]` |
