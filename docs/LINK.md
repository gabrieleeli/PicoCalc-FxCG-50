# Link — guida (v1.31.0, alla parità con il capitolo 13)

Solo **Pimoroni Pico Plus 2 W**. MENU › **E**. Stato **Available**. Tabella di
parità: [reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md)
(LNK-01…LNK-68). Formati e protocolli sono propri del progetto: con le
calcolatrici Casio non si scambia niente.

> **Non provato su hardware.** Il disco USB, il cavo tra due PicoCalc e il
> risveglio sono verificati solo sul PC con porte simulate: seguire
> [HARDWARE_TEST_v1.31.0.md](HARDWARE_TEST_v1.31.0.md), e **prima** di collegare
> due PicoCalc fare la prova HW-571 con il tester.

Si usa sempre la porta **USB-C del modulo Pimoroni**, quella raggiungibile da
fuori; la USB-C di ricarica della PicoCalc non trasferisce dati di Link.

## Schermata iniziale

| Tasto | Che cosa fa |
|---|---|
| F1 **TRANSMIT** | MAIN o STRGMEM, poi SELECT (scelta nuova) o CURRENT (quella di prima); nella lista F1 SELECT, F2 ALL, F6 TRANSMIT |
| F2 **RECV** | attende; ogni voce si applica quando arriva |
| F3 **EXAM** | Examination: UNLOCK, ENTER, APP, EXIT |
| F4 **CABLE** | USB (computer), **USB C-C** (un'altra PicoCalc), CONNECT (apre la finestra di collegamento) |
| F5 **WAKEUP** | con On il collegamento di un cavo risveglia la calcolatrice e apre la finestra, o la mette in ricezione |
| F6 **CAPTURE** | formato delle catture: Memory (`.pcpict`) o BMP |

**SHIFT 7** cattura la schermata in ogni modalità (Capt 1–20, cartella `CAPT`).

## Due PicoCalc

1. Un cavo **USB-C – USB-C** tra le porte dei due moduli.
2. Su tutte e due LINK › CABLE › **USB C-C**.
3. Su quella che riceve F2 **RECV**.
4. Sull'altra F1 **TRANSMIT**: voci della memoria principale oppure file e
   cartelle della microSD, anche molti e senza limite di 8 MB.

Per le voci che esistono già chi riceve sceglie F1 Yes, F6 No (salta) o AC
(ferma). Se il cavo si stacca, ciò che è arrivato resta; un file grande riprende
da dov'era. Durante l'invio la porta di chi trasmette fa da host, poi torna
normale.

## Computer: disco USB

Collegando il cavo compare «Select Connection Mode»:

- F1 **USB Flash**: la microSD diventa un disco del computer, senza programmi.
  La cartella `PICOCALC/@MainMem` contiene la memoria principale, un file per
  voce: cancellare un file cancella la voce, aggiungere un `.pcmem` la copia.
  Per finire **espellere** il disco: la calcolatrice aggiorna la memoria
  principale. Staccando il cavo senza espellere la memoria principale non
  cambia. Ciò che non si riconosce finisce in `SAVE-F`; un programma messo in
  `@MainMem/PROGRAM` va in `CODE`.
- F2 **ScreenRecv**: lo schermo dal vivo sul computer.

## Computer: `tools/picocalc_link.py`

Con la PicoCalc in RECV:

```bash
python3 tools/picocalc_link.py info --port /dev/ttyACM0
python3 tools/picocalc_link.py ls PICOCALC/CODE --port /dev/ttyACM0
python3 tools/picocalc_link.py get PICOCALC/PICT --port /dev/ttyACM0
python3 tools/picocalc_link.py put prova.py:PICOCALC/CODE/PY/prova.py --port /dev/ttyACM0
python3 tools/picocalc_link.py screen --port /dev/ttyACM0
```

`mkdir`, `rm` (con conferma sulla PicoCalc) e `memory` (voci di un `.pcmem`)
completano i comandi v2; `send`, `receive`, `list` e `send-library` restano.
Senza dipendenze (usa pyserial se c'è). I pacchetti `.pclink` della v1.17.0 si
ricevono e si applicano ancora.

## Examination

EXAM › **ENTER**, poi il tipo di esame, F1 per confermare, il messaggio, tasto **2**, EXIT. Per i
tipi diversi da IB c'è un avviso in più: F1 continua, F6 torna alla scelta.

| Tasto | Tipo | Cornice, icona | Bloccato in più |
|---|---|---|---|
| F1 | IB | verde, IB | comandi dei vettori, Geometry, Picture Plot, 3D Graph |
| F2 | UK | magenta, UK | Geometry, Picture Plot |
| F3 | NL | gialla, NL | come IB; i risultati con radici o π sono decimali (Input/Output diventa **M/M**) |
| F4 | Texas (US) | ciano, TX | come IB; niente grafici di disequazioni, in Graph e in Run-Matrix |

I quattro tipi sono quelli della guida 3.60 (v1.36.0; fino alla v1.35.0 ce n'era uno, che lasciava
aprire Geometry, Picture Plot e 3D Graph). In un esame si rientra solo nello stesso tipo. Per tutti:

- cornice colorata su tutta la schermata e icona lampeggiante, più lenta dopo 15 minuti; ALPHA (Alt)
  e `-` mostrano il tempo trascorso e la versione;
- senza tasti la luce scende al minimo dopo 30 secondi e non si spegne;
- la memoria principale parte vuota; la tua resta nella flash e torna all'uscita;
- spente eActivity, Memory, Program, Python, CAS, AI Chat, Conversion e Symbols; `:` e `◢` in
  Run-Matrix; la microSD, la rete, i trasferimenti, lo schermo al PC (anche se era già aperto), il
  nome utente e OS Update;
- un riavvio o un RESET restano in esame e fanno ripartire il tempo.

Si esce collegando un computer (USB Flash e fine del collegamento), con UNLOCK o
un invio da un'altra PicoCalc, oppure al risveglio dopo 12 ore.

> **Non è una garanzia per una commissione**: il firmware si può sostituire
> dalla porta USB. Prima di un esame chiedere se la PicoCalc è ammessa.

## Protocollo

Trame `0x7E 'P' | tipo | seq u16 | lunghezza u16 (≤ 1024) | dati | CRC-32`. Link
v2 aggiunge richieste con una risposta ciascuna (HELLO, ITEM, LIST, GET, PUT,
MKDIR, DELETE, SCREEN, UNLOCK); la v1 (BEGIN, DATA, END, ACK, NAK, ABORT) è
sempre accettata. Dettagli in [FILE_FORMATS.md](FILE_FORMATS.md).
