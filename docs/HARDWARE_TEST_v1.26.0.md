# Collaudo su PicoCalc fisica — v1.26.0 (Dyna Graph alla parità)

Questa procedura verifica sul dispositivo la v1.26.0
([reports/SVILUPPO_v1.26.0.md](reports/SVILUPPO_v1.26.0.md)): sulla **Pimoroni
Pico Plus 2 W** Dyna Graph è alla parità con le sezioni 5-42…5-44 del manuale
fx-CG50 ed è **Available** ([DYNA_GRAPH.md](DYNA_GRAPH.md)). Il **Raspberry Pi
Pico 2 W è congelato**: la sua immagine è quella della v1.25.0 salvo la
versione e la data. **Nessuna voce è stata provata su hardware**: fino a quando
i risultati non arrivano dal dispositivo nessuna voce è dichiarata provata.
Riportare per ogni prova l'esito (OK / KO / non eseguita), le righe di log
richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-440** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.25.0](HARDWARE_TEST_v1.25.0.md))
restano valide con il firmware 1.26.0, salvo quelle di Dyna Graph della v1.17.0
(il modulo Base è sostituito dalla lista e dalla VAR: valgono le prove qui
sotto). Prove aggiuntive: **HW-441…HW-462**, sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.26.0` (`picocalc_fxai_pico_plus_2w-v1.26.0.uf2`,
   `picocalc_fxai_pico2w-v1.26.0.uf2`) e della **v1.25.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[DIAG]`, `[fault]`).
3. Una Plus con la v1.25.0 in cui Dyna Graph (Base) ha una funzione propria
   (per esempio `A sin(X)`, Dynamic Var A, Speed Slow) e, sulla microSD, un
   file `PICOCALC/DYNA/*.pcdyna` salvato con la v1.25.0 (versione 1).
4. Un Raspberry Pi Pico 2 W con la v1.25.0. Un cronometro (o il telefono che
   riprende lo schermo a 60 fotogrammi al secondo).

## 1. Aggiornamento

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-441 | Plus: aggiornamento **v1.25.0 → v1.26.0**; MENU › 6 | nessun avviso; il workspace si legge; nel menu principale Dyna Graph senza il triangolo di «Base» (schermata 128); la lista Dynamic Func mostra le funzioni di Graph e, nella prima riga libera, `A sin(X)` della v1.25.0, selezionata; F4 VAR: Dynamic Var A, Speed Slow; SYSTEM › INFO «1.26.0» | foto, log |
| HW-442 | **Pico 2 W**: aggiornamento v1.25.0 → v1.26.0 | identico alla v1.25.0 (le stesse 23 modalità, Dyna Graph non presente); INFO 1.26.0 | foto |

## 2. Lista, VAR, intervallo

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-443 | Lista: F5 BUILT-IN (schermata 340), `5` (Y=Asin(Bx+C)); F1 SELECT due volte; F3 TYPE › r= e di nuovo Y=; F2 DELETE su una riga con conferma | la riga diventa `A sin(Bx+C)` selezionata da sola (341); SELECT toglie e rimette il segno; il tipo cambia; la riga cancellata è vuota anche in Graph | foto |
| HW-444 | In Graph (MENU › 5) la stessa riga; OPTN › FORMAT in Dyna: colore rosso, stile Thick | Graph mostra la funzione con colore e stile scelti in Dyna; Graph non è selezionata da Dyna (selezione propria) | foto |
| HW-445 | Selezionare due righe, F4 VAR; una riga con `3X`, F4 VAR; nessuna riga, F4 VAR | «Too Many Functions»; «No Variable»; «No item is selected» | foto |
| HW-446 | F4 VAR su `A sin(Bx+C)`: `2` EXE `1` EXE (schermata 342); ↓ e F1 SEL su B; F2 SET Start 0.5, End 3, Pitch 0.5 (343); SET con Pitch 0 e con Pitch 0.01 su 1…5 | A = 2, B = 1 nelle variabili di Run-Matrix (controllare con `A` EXE); B è la Dynamic Var (evidenziata); «Argument ERROR»; «Range ERROR» (più di 100 grafici) | foto |
| HW-447 | F3 SPEED (344): F1…F4; in Run-Matrix VARS › DYNA › D Start, `1→D Start` | la velocità scelta resta dopo EXIT e riavvio; D Start si legge e si assegna e la SET di Dyna lo mostra | foto |

## 3. Disegno

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-448 | F6 DYNA con Dynamic Var A, 0.5…3 passo 0.5, Normal, Cont | animazione avanti e indietro senza fine (345), valore «A=…» in alto a sinistra, velocità a destra, funzione in basso; nessuno sfarfallio; la variabile A della memoria resta 2 dopo EXIT | foto o video, impressione di fluidità |
| HW-449 | Slow, Normal, Fast: cronometrare 10 passaggi tra grafici | pause di circa 600, 300 e 150 ms (6, 3 e 1,5 s per 10 passaggi); Slow il doppio di Normal, Fast la metà | tempi |
| HW-450 | Setup (SHIFT MENU, schermata 348): Dynamic Type Stop con Start 2, End 5, Pitch 1 | 2, 3, 4, 5, 4, 3, 2, 3, 4, 5 e arresto; EXE ricomincia | foto, sequenza osservata |
| HW-451 | Speed Stop&Go: EXE, →, +, ←, − | il primo grafico e la pausa; EXE il seguente nell'ordine; → e + il valore seguente, ← e − il precedente (fermi agli estremi) | foto |
| HW-452 | Durante il disegno AC (346): F1…F4; di nuovo AC e EXIT; AC e AC | il calcolo si interrompe e compare il menu della velocità; F1–F4 riprendono alla velocità scelta; EXIT e AC riprendono | foto |
| HW-453 | r= `Aθ` (Tθ 0…2π) e Param `Xt=A cos(T)`, `Yt=sin(BT)`; una funzione con punti non definiti `A/x` e `sqrt(x-A)` | spirali e curve di Lissajous con Tθ della V-Window; le linee si interrompono dove la funzione non è definita, senza segmenti spuri | foto |
| HW-454 | Background (Setup) con una Picture Memory; OPTN durante il disegno, ← → , EXIT | lo sfondo dietro il disegno; Fade I/O a passi del 5 % | foto |

## 4. Locus e prestazioni (Cortex-M33)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-455 | Locus On (Setup), `A sin(Bx+C)` con A da 0.5 a 3 passo 0.5, Fast (349) | i grafici già disegnati restano sovrapposti (colore della traccia), anche tornando indietro, fino a EXIT | foto |
| HW-456 | **Fluidità con 100 grafici**: Y1 = `A sin(Bx+C)`, B = 1, C = 0, A da 0.1 a 10 passo 0.1, V-Window Ymin −10 Ymax 10, Fast, Cont; prima Locus Off, poi Locus On; poi Y=Draw Speed High | primo passaggio (calcolo): tempo da Start a End; secondi passaggi (dalla cache): pause regolari di 150 ms senza ritardi; con Locus On a 100 curve sovrapposte il ritmo resta regolare e i tasti (AC, EXIT) rispondono subito; log `[mem]` senza errori, nessun `[fault]`; sul PC: calcolo di un grafico 0,15 ms (High 0,11 ms), disegno con Locus di 100 grafici 1,5 ms | tempi dei passaggi (Off, On, High), video, log |
| HW-457 | Come HW-456 con r= `Aθ` e Tθptch 2π/1000 | il disegno resta regolare (1000 punti per grafico, cache di 100 grafici) | tempi, log `[mem]` |

## 5. Dynamic Graph Memory, MEMORY e file

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-458 | Durante il disegno AC › F5 STORE (347) › No e poi Sì; EXIT; cambiare funzione, coefficienti, intervallo; F6 RECALL; MEMORY (351) | «No» riprende il disegno senza salvare; dopo «Sì» RECALL rimette funzione, riga, coefficienti, Start/End/Pitch, velocità, Locus, V-Window e disegna subito; MEMORY «DYNA MEM 1 insieme», DELETE la svuota (RECALL «Memory ERROR») | foto |
| HW-459 | OPTN › SAVE·AS `ONDA`; riavvio; OPTN › OPEN `ONDA`; OPEN del `.pcdyna` della v1.25.0 | `PICOCALC/DYNA/ONDA.pcdyna` (v2) rimette le condizioni; il file v1 si apre con la funzione nella riga evidenziata | foto, byte del file |
| HW-460 | Ritorno alla **v1.25.0** con la sezione `0x0105` v2 nel workspace, poi di nuovo v1.26.0 | la v1.25.0 si avvia con il workspace (Dyna Graph con i valori iniziali, il resto intatto) e conserva la sezione v2; tornando alla v1.26.0 Dyna e la Dynamic Graph Memory ci sono ancora; la v1.25.0 rifiuta `ONDA.pcdyna` con un messaggio di errore (versione del file più recente), senza bloccarsi | foto, log |

## 6. Comandi ed eActivity

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-461 | Run-Matrix: CATALOG (SHIFT 4) › `D SelOn ` `2` EXE, `D Var ` `B` EXE, `LocusOff` EXE, `DrawDyna` EXE, EXIT (352–353); un programma con le stesse righe | «Done» per i primi; DrawDyna apre il disegno di Y2 con Dynamic Var B; EXIT torna a Run-Matrix (o al programma, che continua) | foto |
| HW-462 | eActivity: striscia **Dynamic Graph** con una funzione; salvare il documento, riaprirlo, aprire la striscia | la striscia si apre sul disegno con le condizioni salvate (funzioni e V-Window comprese); EXIT torna al documento | foto |
