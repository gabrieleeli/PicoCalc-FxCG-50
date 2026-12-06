# Collaudo su PicoCalc fisica — v1.27.0 (Conic Graphs alla parità)

Questa procedura verifica sul dispositivo la v1.27.0
([reports/SVILUPPO_v1.27.0.md](reports/SVILUPPO_v1.27.0.md)): sulla **Pimoroni
Pico Plus 2 W** Conic Graphs è alla parità con la fx-CG50 (manuale 5-48/5-49,
5-59…5-61, Modify 5-36…5-38) ed è **Available** ([CONIC_GRAPHS.md](CONIC_GRAPHS.md)).
Il **Raspberry Pi Pico 2 W è congelato**: la sua immagine è quella della
v1.26.0 salvo la versione. **Nessuna voce è stata provata su hardware**: fino a
quando i risultati non arrivano dal dispositivo nessuna voce è dichiarata
provata. Riportare per ogni prova l'esito (OK / KO / non eseguita), le righe di
log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-462** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.26.0](HARDWARE_TEST_v1.26.0.md))
restano valide con il firmware 1.27.0, salvo quelle di Conic Graphs della
v1.17.0 (il modulo Base è sostituito: valgono le prove qui sotto). Prove
aggiuntive: **HW-463…HW-484**, sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.27.0` (`picocalc_fxai_pico_plus_2w-v1.27.0.uf2`,
   `picocalc_fxai_pico2w-v1.27.0.uf2`) e della **v1.26.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Una Plus con la v1.26.0 in cui Conic Graphs (Base) ha l'iperbole verticale
   con A = 3, B = 2, H = 1, K = −1 e, sulla microSD, un file
   `PICOCALC/CONIC/*.pcconic` salvato con la v1.26.0 (versione 1).
4. Un Raspberry Pi Pico 2 W con la v1.26.0. Un cronometro.

## 1. Aggiornamento

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-463 | Plus: aggiornamento **v1.26.0 → v1.27.0**; MENU › 9 | nessun avviso; nel menu principale Conic Graphs senza il triangolo di «Base» (schermata 128); la lista RECT con la nona riga scelta, (Y−K)²/A²−(X−H)²/B²=1 con **A = 2, B = 3**, H = 1, K = −1 (stessa curva della v1.26.0: vertici (1, −3) e (1, 1)); SYSTEM › INFO «1.27.0» | foto, log |
| HW-464 | **Pico 2 W**: aggiornamento v1.26.0 → v1.27.0 | identico alla v1.26.0 (le stesse 23 modalità, Conic Graphs non presente); INFO 1.27.0 | foto |

## 2. Liste, coefficienti, disegno

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-465 | F1 RECT, F2 POL, F3 PARAM; su/giù in ogni lista (354–356) | formule leggibili su due livelli (frazioni delle ellissi, delle iperboli e delle polari), icone coerenti con le curve; frecce ↑/↓ di scorrimento; ogni lista ricorda la sua riga | foto |
| HW-466 | RECT 6 (AX²+AY²+BX+CY+D=0): A = 1, B = −4, C = 2, D = −4 (357); POL 1: P = 2 (358) | condizioni a destra delle righe e la congiunta su una riga propria; nella parabola polare la riga E=1 è grigia e il cursore la salta | foto |
| HW-467 | 5-49: RECT 2 con A = 2, B = 1, C = −1, F6 DRAW (359); EXIT EXIT, POL 5, A = 2, DRAW (360) | parabola aperta a destra; circonferenza di centro (2, 0) e raggio 2 | foto |
| HW-468 | RECT 1 con A = 0, F6; RECT 6 con D = 1, B = C = 0, F6 | «Math ERROR: (A≠0)»; «Math ERROR: ((B²+C²−4AD)>0)», nessun disegno | foto |
| HW-469 | **Tempo del disegno**: iperbole RECT 8 (A = 1, B = 2) e ellisse polare (E = 0,8, P = 1) con la V-Window INITIAL; cronometrare da F6 al grafico completo e il ridisegno dopo ZOOM IN | grafico completo in meno di 0,2 s, nessuno sfarfallio; sul PC il ridisegno completo costa 0,06 ms | tempi, video |

## 3. Modify

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-470 | 5-38: PARAM 2 con A = 2, H = 0, K = 0, F1 MODIFY; giù, ← (H = −1); giù, ← (K = −1) (362) | coefficienti e Step in basso a sinistra, la riga in magenta con ▶, «MODIFY» in basso a destra, la riga d'aiuto in alto; a ogni passo il grafico di prima resta giallo chiaro dietro al nuovo | foto, impressione di fluidità |
| HW-471 | Su Step: `0.5` EXE; → sul coefficiente A; `-2` EXE su A; `0` EXE su Step; RECT 1 con A = 1, ← | A = 2,5 poi −2; «Math ERROR: Step > 0»; «Math ERROR: (A≠0)» e A resta 1 | foto |
| HW-472 | OPTN › COPY (363) su una riga di Graph usata per il grafico e poi su una vuota; EXIT; in Graph la riga copiata | «Expression in use» e nessuna copia; la riga vuota riceve la conica con i valori (X=, Y=, r= o Param), non selezionata; EXIT torna ai coefficienti con i valori nuovi | foto |

## 4. Grafico: TRACE, ZOOM, SKETCH, PAN, FORMAT, SET UP

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-473 | F1…F6 senza SHIFT sul grafico; SHIFT (le etichette TRACE ZOOM V-WIN SKETCH G-SOLV) | niente si apre senza SHIFT | foto |
| HW-474 | SHIFT F1 TRACE su RECT 5, POL 5 (361) e PARAM 5; ← → (CTRL ×10); su/giù sull'iperbole | X=, Y=; R=, θ= nell'unità di Angle; T=, X=, Y=; su/giù passa all'altro ramo | foto |
| HW-475 | SHIFT F2 ZOOM (369): IN, OUT, AUTO, ORIGINAL, PREVIOUS, BOX; + e − | la finestra cambia come in Graph; AUTO porta Y sulla curva | foto |
| HW-476 | SHIFT F4 SKETCH: Tangent (370) e Norm sulla parabola, Circle, Text; Cls | tangente e normale nel punto di TRACE scelto con ← → ed EXE; Cls cancella | foto |
| HW-477 | OPTN › PAN (371): EXE, frecce, EXE, EXIT | il puntatore afferra, la finestra segue le frecce, EXE ridisegna | foto |
| HW-478 | SHIFT 5 FORMAT (372) dalla lista, dai coefficienti e dal grafico; SHIFT MENU SET UP (374): Angle Deg, Grid Line, Background PICT 1 | il colore scelto vale per il disegno; Setup condiviso con Graph (in Graph le stesse scelte); lo sfondo dietro la conica | foto |

## 5. G-SOLVE

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-479 | 5-60: X=(Y−2)²+3 con Xmin −1, Xmax 10, Ymin −5, Ymax 5; SHIFT F5 (364) FOCUS (365), EXE; LENGTH (366); DIRECTX (367); X-ICEPT (368); Y-ICEPT | fuoco (3,25; 2) con la croce magenta e le coordinate scritte dopo EXE; «L=1»; X=2.75; X=7; «Not Found» | foto |
| HW-480 | 5-61: (X+2)²+(Y+1)²=2²; SHIFT F5 CENTER (373), RADIUS | X=−2 Y=−1; R=2 | foto |
| HW-481 | Ellisse RECT 7 A = 3, B = 2, H = 1, K = −1: FOCUS → ←, VERTEX → → → →; iperbole RECT 8 A = 3, B = 4: ASYMPT → (375); un'iperbole polare (POL 12, E = 2, P = 1): menu e FOCUS | due fuochi e quattro vertici a giro; Y=1.333333333X e Y=−1.333333333X; l'iperbole polare ha il menu dell'iperbole e un fuoco nell'origine | foto |

## 6. File, record, eActivity, MEMORY

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-482 | OPTN › FILE › SAVE·AS `CONICA`; riavvio; OPEN `CONICA`; OPEN del `.pcconic` della v1.26.0 | `PICOCALC/CONIC/CONICA.pcconic` (v2) rimette tipo, modello, valori, Step e colore; il file v1 si apre (iperbole verticale con A e B scambiati, stessa curva) | foto, byte del file |
| HW-483 | Ritorno alla **v1.26.0** con la sezione `0x0108` v2 nel workspace, poi di nuovo v1.27.0 | la v1.26.0 si avvia con il workspace (Conic Graphs ai valori iniziali, il resto intatto) e rifiuta `CONICA.pcconic` con un messaggio (versione più recente), senza bloccarsi; tornando alla v1.27.0 Conic Graphs ha di nuovo i suoi valori | foto, log |
| HW-484 | eActivity: striscia **Conics Graph** senza aver disegnato, poi dopo DRAW; striscia **Conics Editor**; MEMORY › CONICS › DELETE | prima l'Editor, poi il grafico con i valori salvati; l'Editor apre la lista; MEMORY riporta Conic ai valori iniziali | foto |
