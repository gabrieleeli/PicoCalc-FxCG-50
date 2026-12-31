# Roadmap — dopo la v1.36.0

Tutte le modalità della fx-CG50 che la PicoCalc può avere ci sono, alla parità con la guida 3.60 salvo le
differenze inevitabili ([RECAP_v1.36.0](reports/RECAP_v1.36.0.md)). Che cosa ha portato ogni versione è
nella tabella di [README](README.md#versione-per-versione); la roadmap di prima è in
[archive/ROADMAP_v1.35.0.md](archive/ROADMAP_v1.35.0.md).

## 1. Collaudo sulla PicoCalc (viene prima di tutto)

Nessuna funzione è mai stata provata sulla PicoCalc, con nessuna delle due schede. Si comincia da
[COLLAUDO_ESSENZIALE.md](COLLAUDO_ESSENZIALE.md): 20 prove in ordine, scritte per chi non programma. Le
prove complete, voce per voce, sono nei documenti `HARDWARE_TEST_v*.md`.

Ogni prova che non va diventa un test che fallisce sul PC, quando si può, e poi una correzione.

## 2. Da confrontare con una fx-CG50 vera

Dove la guida non dice che cosa fa la calcolatrice.

| Voce | Dove |
|---|---|
| risultati sotto 1E−99 in Run-Matrix | [REVISIONE](reports/REVISIONE_v1.36.0.md), problemi noti |
| `³√(−8)` nei modi a+bi e r∠θ; MOD con un numero negativo | REVISIONE, R-11 e sospetti |
| V1–V5 di Financial, V1–V11 di Spreadsheet, V1–V8 di Picture Plot, V1–V11 di Distribution | `ANALISI_FONTI` delle versioni 1.28.0, 1.29.0, 1.30.0 e 1.32.0 |

## 3. Proposte, da decidere

Nessuna è cominciata.

| Proposta | Perché | Quanto costa | Consiglio |
|---|---|---|---|
| **GraphApp su `GraphPictures`** | sfondo, PICTURE, Fade I/O e BGV-WIN sono scritti due volte: dentro Graph e in `src/apps/graph_pictures.cpp`, usato da Distribution | Graph è comune alle due schede e il Raspberry Pi Pico 2 W è congelato: o la sua immagine cambia, o Graph tiene un ramo per scheda. Vanno rifatte le prove di Graph, Dual Screen e Picture Plot e il confronto delle schermate | non farla da sola: non corregge errori. Conviene quando si tocca di nuovo la parte immagini di Graph; solo sulla Plus, con il Pico 2 W che tiene il codice di oggi |
| **Traduzione completa in inglese** | oggi SYSTEM › LANGUAGE cambia i testi di Memory, System e Link (226 voci); il resto è in italiano, con i nomi dei tasti della calcolatrice | circa 3 500 testi in 170 file, compresi gli errori di Program e i passaggi del CAS; circa 150–200 KB di flash, che sulla Plus ci sono e sul Pico 2 W no | farla a gruppi, solo sulla Plus: prima menu, messaggi ed errori comuni, poi le modalità più usate, per ultimi CAS e Program. Una prova deve fallire se un testo resta senza traduzione |
| Finestra a più trame in Link | trasferimenti più veloci tra PC e PicoCalc | protocollo e strumento sul PC | dopo la misura della velocità vera |
| microSD a più settori (CMD18, CMD25) | file grandi più veloci | driver della scheda e prove sul simulatore | solo se il collaudo mostra attese lunghe |
| Display con DMA o clock più alto; PSRAM più veloce | disegno più fluido | driver, misure | solo dopo il collaudo |
| Risposte dell'AI mentre arrivano | oggi la risposta si vede tutta insieme | relay e chat | piccola, quando si vuole |
| Sistemi di disequazioni in Equation, forme esatte di `1/(1+i)` e delle radici cubiche | estensioni: la fx-CG50 non le ha | — | no, per la regola di questa revisione |

Il progetto dell'editor sul PC (PicoCalc Studio) è una proposta separata, nella PR #16.

## 4. Fuori dal progetto

- **E-CON4**: vuole il data logger di Casio.
- Formati e protocolli di Casio (`g3m`, `g3p`, `g3e`, Projector, Screen Receiver, cavo a tre poli).
- Funzioni nuove sul Raspberry Pi Pico 2 W: è congelato alla v1.16.0.
