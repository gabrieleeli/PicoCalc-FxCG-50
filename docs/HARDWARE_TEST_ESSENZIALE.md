# Primo collaudo essenziale — v1.28.0 su Pimoroni Pico Plus 2 W

Una sola seduta per sapere se la base funziona sulla PicoCalc vera: avvio,
display, tastiera, memoria, microSD, salvataggio. Va fatta **prima** delle prove
HW-01…HW-506, che restano la procedura completa.

I tasti e i risultati attesi sono stati provati nel **simulatore** della
v1.28.0. **Nessuna voce è ancora provata sul dispositivo.** I codici E-01…E-14
sono solo di questa pagina.

## Prima di cominciare

**Servono:** PicoCalc con Pico Plus 2 W, cavo USB-C dati, un computer, una
microSD **senza dati importanti** in FAT32 (non quella originale della PicoCalc).

**Attenzione, prima di installare:**

- L'UF2 sostituisce il firmware presente. Se vuoi poter tornare indietro, tieni
  da parte il suo UF2.
- Se sulla scheda c'è già questo progetto, guarda la versione in SYSTEM › F1
  INFO. Da **v1.22.1 o precedente** fermati: installa prima la **v1.23.0** e
  avviala con la microSD, altrimenti i file della flash interna non vengono
  copiati ([STORAGE.md](STORAGE.md)).
- Se il modulo è un **Pico 2 W**, questo UF2 non va bene.

**Installazione**

1. File: `picocalc_fxai_pico_plus_2w-v1.28.0.uf2`, SHA-256
   `121eff9165ee2ccb7b8696f4b0cac6543241d562b1624f3154f829c22f9ae500`.
2. Tieni premuto **BOOT** sul modulo mentre colleghi il suo USB-C al computer:
   appare l'unità `RP2350`.
3. Copia l'UF2 sull'unità. Il modulo si riavvia da solo.

**Spegnere davvero:** con l'USB del modulo collegato la scheda può restare
alimentata. Dove è scritto «spegni», scollega anche l'USB.

**Tasti**

| Funzione | Sulla PicoCalc | Funzione | Sulla PicoCalc |
|---|---|---|---|
| EXE | Enter | MENU | Tab |
| EXIT | Esc | F6 | Shift+F1 |
| AC | Shift+Esc | → (memorizza) | Shift+Enter |

## A. Accensione, display, tastiera (senza microSD)

| # | Che cosa fare | Che cosa deve succedere | Esito |
|---|---|---|---|
| E-01 | Accendi | menu principale con le icone, senza finestre di errore; testo dritto e leggibile, nessun bordo tagliato | |
| E-02 | Guarda i colori delle icone | Run-Matrix **arancione**, Statistics **verde**, eActivity **rosa**, Graph **blu**, sfondo bianco | |
| E-03 | Nel menu usa le quattro frecce | il riquadro si sposta di un'icona per pressione; tenendo premuto continua | |
| E-04 | Premi `1`, scrivi `1/3+1/6`, EXE | risultato ½ in frazione | |
| E-05 | `7`, Shift+Enter, `A`, EXE; poi `A*6`, EXE | 7 e poi 42 | |
| E-06 | Scrivi `qwertyuiopasdfghjklzxcvbnm`, AC; poi `0123456789+-*/().,=`, AC | ogni tasto dà il suo carattere, nessuno perso o doppio (`*` e `/` appaiono come × e ÷); AC cancella la riga | |
| E-07 | Tieni premuto Esc | torna al menu principale | |

**Se E-01 fallisce, fermati qui** e manda foto e descrizione: le altre prove non
direbbero nulla di più.

## B. Diagnostica automatica

Inserisci la microSD.

| # | Che cosa fare | Che cosa deve succedere | Esito |
|---|---|---|---|
| E-08 | Dal menu `G`, poi F1 | Firmware «PicoCalc FX 1.28.0»; PSRAM intorno a 8000 KB, **non** «DISABILITATA»; la batteria ha un valore plausibile | |
| E-09 | Esc, poi F2 (DIAG). Scorri con ↓ e fotografa **tutte** le schermate | in alto «DIAGNOSTICA: tutto OK»; nessuna riga rossa con `!` | |

DIAG scrive un file di prova sulla microSD e lo cancella, e scrive in un settore
della flash riservato. Non tocca i tuoi dati.

**Log sul computer (facoltativo ma utile).** Con l'USB del modulo collegato apri
la porta seriale (`screen /dev/ttyACM0 115200` su Linux, `/dev/tty.usbmodem*` su
macOS, PuTTY su Windows) e **solo dopo** ripeti F2. Il firmware non aspetta il
computer all'avvio, quindi le righe `[psram]`, `[mem]` e `[fault]` stampate
all'accensione di solito vanno perse: non è un guasto. La riga INT compare solo
sullo schermo.

## C. Grafici, microSD, salvataggio

| # | Che cosa fare | Che cosa deve succedere | Esito |
|---|---|---|---|
| E-10 | MENU, `5`, F6; poi F1 e tieni premuto → | seno blu continuo; il cursore di TRACE scorre senza scatti forti e le coordinate cambiano | |
| E-11 | Esc due volte. F4, `5`, `4`, scrivi `PROVA1`, EXE | «Progetto salvato: PROVA1» | |
| E-12 | F2, F1 (cancella Y1); F4, `5`, `2`, F1, EXE | l'elenco mostra `PROVA1.pcgraph`; dopo EXE torna Y1=sin(x) | |
| E-13 | Estrai la microSD. F4, `5`, `4`, EXE. Poi Esc, reinserisci la scheda, F4, `5`, `4`, `B`, EXE | senza scheda «Storage ERROR: microSD assente», nessun blocco; con la scheda «Progetto salvato: B» | |
| E-14 | MENU, **aspetta 5 secondi**, spegni (USB scollegato), riaccendi; `1`, `A`, EXE | i calcoli di prima sono ancora lì e A vale 7 | |

In E-12 il secondo F1 risponde «Sì» alla domanda «Modifiche non salvate».

## D. Se tutto il resto è OK (facoltativo)

| Prova | Che cosa deve succedere |
|---|---|
| MENU, `J`, scrivi `sin(x)cos(y)`, F6, F6; poi ← → | superficie blu ondulata che ruota; annota i secondi del calcolo |
| MENU, `L`, F4, `print(2**100)`, EXE | `1267650600228229401496703205376` |
| Poi `while True:pass`, EXE due volte, AC | «KeyboardInterrupt» e la shell torna pronta, senza riavvii |
| MENU, `G`, sei volte ↓, `60`, EXE, F6 | la luce dello schermo si abbassa |

## Se qualcosa non va

| Sintomo | Che cosa annotare |
|---|---|
| Schermo nero o bianco | retroilluminazione accesa o no; se collegando l'USB del modulo il computer vede una porta seriale |
| Rosso e blu scambiati, colori negativi, immagine specchiata | foto del menu principale |
| Tasti morti, doppi o sbagliati | quali tasti e che cosa compare |
| «PSRAM disabilitata» | testo completo della finestra |
| Riavvio o «System ERROR: riavvio dopo…» | testo completo e ultimi tasti premuti |
| Errore della microSD | marca, capacità, formato della scheda, righe SD di DIAG |

Un KO in una prova non impedisce le altre, salvo E-01.

## Rapporto da copiare

```
Data:
Mainboard PicoCalc:            Modulo: Pico Plus 2 W
Firmware prima:                Firmware ora (E-08):
microSD (marca, GB, formato):
E-01:      E-02:      E-03:      E-04:      E-05:
E-06:      E-07:      E-08:      E-09:      E-10:
E-11:      E-12:      E-13:      E-14:
Facoltative:
Note sui KO:
Foto allegate: menu principale, INFO, DIAG (tutte)
```

Per ogni voce: OK, KO o non eseguita. Ogni KO si riproduce con un test, quando
possibile, e si corregge prima di Spreadsheet (v1.29.0).
