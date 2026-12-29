# Collaudo su PicoCalc fisica — v1.31.0 (Memory, System e Link alla parità)

Questa procedura verifica sul dispositivo la v1.31.0
([reports/SVILUPPO_v1.31.0.md](reports/SVILUPPO_v1.31.0.md)): sulla **Pimoroni
Pico Plus 2 W** Memory, System e Link sono alla parità con i capitoli 11–13
della fx-CG50. Il **Raspberry Pi Pico 2 W è congelato**: la sua immagine è
quella della v1.30.0 salvo la versione e la data. **Nessuna voce è stata provata
su hardware**: finché i risultati non arrivano dal dispositivo nessuna voce è
dichiarata provata. Riportare per ogni prova l'esito (OK / KO / non eseguita),
le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-550** delle versioni precedenti restano valide, salvo quelle
sulle schermate di MEMORY, SYSTEM e LINK, sostituite da quelle qui sotto. Prove
aggiuntive: **HW-551…HW-582**, sulla Plus salvo dove indicato. HW-552, HW-564,
HW-569, HW-573 e HW-575 confrontano le scelte V1–V5 dell'analisi
([reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md) §9) con una
**fx-CG50 vera**, se disponibile.

## 0. Preparazione

1. UF2 della `v1.31.0` e della `v1.30.0` per le due schede, controllati con
   `sha256sum -c SHA256SUMS` o compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. **Copia di sicurezza della microSD** sul PC: diverse prove cancellano file.
3. Log USB dall'accensione (righe `[mem]`, `[kbd]`, `[usb]`, `[fault]`).
4. Per HW-571 e HW-572: due PicoCalc con la Plus, un cavo **USB-C – USB-C** per
   dati e un **tester**.

## 1. Memory

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-551 | Aggiornare dalla v1.30.0; aprire MEMORY, MAIN e un gruppo | tutti i dati di prima; byte per voce; nessun `[fault]` | foto, log |
| HW-552 | (V1) COPY e DELETE senza voci scelte, su PicoCalc e fx-CG50 | PicoCalc: la voce evidenziata | foto delle due |
| HW-553 | STRGMEM su una scheda con molti file e una cartella di 1 000 voci | elenco leggibile, avviso oltre 1 000 | tempo di apertura |
| HW-554 | DETAIL e anteprima di `.pcpict`, `.bmp` e `.pcbook` | immagini giuste | foto |
| HW-555 | COPY da MAIN a un file, DELETE delle voci, COPY dal file | voci uguali a prima; Yes, No e AC come descritti | foto |
| HW-556 | BACKUP SAVE, RESET MAIN, BACKUP LOAD | tutto come prima; Wi-Fi e token non toccati | foto |
| HW-557 | Estrarre la microSD durante COPY, DELETE di una cartella e BACKUP | messaggio, nessun blocco; la scheda si legge sul PC | log |
| HW-558 | OPT dopo aver tolto corrente durante un salvataggio | «Complete!»; file vecchio o nuovo, mai a metà | elenco dei file |

## 2. System

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-559 | DISPLAY: tutti i passi dello schermo e della tastiera, INITIAL | effetto immediato | foto al minimo e al massimo |
| HW-560 | LANGUAGE English per messaggi e menu, poi Italiano | testi che entrano nelle finestre | foto |
| HW-561 | RESET SETUP, MAIN, STRGMEM con una cartella `FOTO` fuori da `PICOCALC` | `FOTO` intatta | elenco dei file |
| HW-562 | RESET ALL e sequenza della prima accensione | quattro schermate in ordine | foto |
| HW-563 | UserName con password: EDIT con quella giusta e con quella sbagliata | sbagliata: non si entra | — |
| HW-564 | (V2) Backlight 30 Sec: il tasto che riaccende agisce anche?, su PicoCalc e fx-CG50 | PicoCalc: sì a luce spenta | esito delle due |
| HW-565 | Auto Power Off 10 Min dentro Graph; un tasto | stessa schermata, salvataggio fatto | tempo, log |
| HW-566 | (V7) Corrente dalla batteria: accesa, luce spenta, a riposo | valori da misurare | mA |
| HW-567 | (V6) WAKEUP Off e Auto Power Off con il BIOS della tastiera installato (riga `[kbd] BIOS`) | BIOS ≥ 1.4: spegnimento vero; altrimenti riposo | versione, esito |
| HW-568 | OS Update | compare il disco RP2350; copiato l'UF2 i dati restano | log |

## 3. Link

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-569 | (V4) TRANSMIT › CURRENT senza una scelta precedente, su PicoCalc e fx-CG50 | PicoCalc: lista senza voci scelte | foto delle due |
| HW-570 | SHIFT 7 in cinque modalità, formato Memory e BMP; richiamo da Run-Matrix | immagini identiche allo schermo | file |
| HW-571 | (V8) **Prima di collegare due PicoCalc**: cavo inserito in una sola, CABLE USB C-C, TRANSMIT; con il tester tra VBUS e GND all'altro capo | **nessuna tensione**. Se si misurano circa 5 V **non** collegare le due PicoCalc e segnalarlo | volt a riposo e durante TRANSMIT |
| HW-572 | Solo se HW-571 è a posto: due PicoCalc, RECV e TRANSMIT di voci, di una cartella e di un file di 20 MB; cavo staccato a metà e ripresa | dati uguali; ripresa; poi la porta si vede di nuovo dal PC | log, `sha256sum`, tempo |
| HW-573 | (V5) EXIT da «Select Connection Mode», su PicoCalc e fx-CG50 | PicoCalc: si chiude, nessun collegamento | foto delle due |
| HW-574 | (V9) USB Flash con Windows, macOS e Linux: copia di 50 MB nei due versi, espulsione | file uguali; dopo l'espulsione la seriale e `picotool` funzionano | MB/s, `sha256sum` |
| HW-575 | (V3) In `@MainMem` cancellare una matrice, aggiungere un `.pcmem`, aggiungere un `.txt` in `PROGRAM`, espellere; su fx-CG50 il corrispondente | voce cancellata, conferma per le aggiunte, programma in `CODE` | foto |
| HW-576 | USB Flash: staccare il cavo senza espellere, durante una copia | memoria principale invariata; scheda leggibile | log |
| HW-577 | (V10) ScreenRecv con `picocalc_link.py screen --live` | immagine uguale allo schermo | immagini al secondo |
| HW-578 | A riposo con WAKEUP On: collegare il PC, poi un'altra PicoCalc | finestra; ricezione | esito |

## 4. Examination, ritorno

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-579 | ENTER, un calcolo in ogni modalità permessa, una bloccata, SHIFT 7, tempo trascorso | cornice e icona visibili; blocchi con il messaggio | foto |
| HW-580 | In esame: spegnere dall'interruttore e riaccendere; poi uscire dal PC | ancora in esame, tempo da zero; all'uscita tutti i dati di prima | foto, log |
| HW-581 | UNLOCK da un'altra PicoCalc (dopo HW-571); 12 ore di riposo | si esce; dati di prima | tempo |
| HW-582 | Ritorno alla **v1.30.0** e poi di nuovo v1.31.0; Pico 2 W con la v1.31.0 | dati intatti; le impostazioni nuove di System e Link si ritrovano; sul Pico 2 W nessuna differenza | foto, log |
