# Collaudo su PicoCalc fisica — v1.33.0 (CAS, fase A)

Questa procedura verifica sul dispositivo la v1.33.0
([reports/SVILUPPO_v1.33.0.md](reports/SVILUPPO_v1.33.0.md)): la modalità **CAS** sulla
**Pimoroni Pico Plus 2 W**. Il **Raspberry Pi Pico 2 W** non cambia, salvo la versione.
**Nessuna voce è stata provata su hardware.** Riportare per ogni prova l'esito (OK / KO /
non eseguita), le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-606** restano valide. Prove aggiuntive: **HW-607…HW-625**.

## 0. Preparazione

1. UF2 della `v1.33.0` e della `v1.32.0` per le due schede, controllati con
   `sha256sum -c SHA256SUMS` o compilati con `scripts/build.sh --board …`
   (dimensioni in [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Copia di sicurezza della microSD sul PC.
3. Log USB dall'accensione (righe `[mem]`, `[fault]`, `[DIAG]`).

## 1. Tempi e memoria (Pico Plus 2 W) — la misura più importante

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-607 | SYSTEM › DIAG › **F3 CAS**: X1…X30 | trenta righe con i millisecondi, nessun errore | **tutte le righe**, pila e memoria massime (anche dal log `[DIAG]`) |
| HW-608 | Gli stessi X9, X22, X24, X26 scritti nella modalità CAS (qui c'è anche il controllo dei risultati) | stesso risultato della guida | secondi mostrati dalla barra |
| HW-609 | `factor(x^30-1)`, `int(sin(x)^20*cos(x)^14)`, `expand((x+y+z)^20)` | un risultato o un messaggio, mai un blocco | secondi |
| HW-610 | Entrare e uscire dal CAS 20 volte, ogni volta un calcolo; SYSTEM › DIAG, memoria libera prima e dopo | SRAM e PSRAM libere uguali | valori |

## 2. Uso (Pico Plus 2 W)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-611 | Aggiornare dalla v1.32.0 con dati in tutte le modalità; aprire MENU › P | dati intatti; foglio vuoto con gli esempi; nessun `[fault]` | foto, log |
| HW-612 | `x^4`, ▶, `-5x^2`, ▶, `+4`, EXE; F1, factor | (x−2)(x−1)(x+1)(x+2) | foto |
| HW-613 | Leggibilità: frazioni, integrali con gli estremi, limiti, note blu e avvisi rossi | tutto leggibile a luce normale e bassa | foto |
| HW-614 | **AC** durante `int(sin(x)^20*cos(x)^14)`, dieci volte in momenti diversi; poi `2+3` | «Break» entro mezzo secondo; il foglio non cambia; 5 | tempo più lungo |
| HW-615 | EXIT e MENU durante un calcolo | EXIT ferma; MENU esce, e al ritorno il CAS calcola | esito |
| HW-616 | `expand((x+y+z)^60)` | un errore di memoria o «Risultato troppo lungo…»; il foglio resta | testo, tempo |
| HW-617 | Riga 1 `x+1`, riga 2 `Ans^2`, riga 3 `expand(Ans)`; ↑ tre volte, EXE, cambiare in `x+3`, EXE | si ricalcolano tutte e tre: x²+6x+9 | foto |
| HW-618 | `expand((x+y)^12)`, ↑, tenere premuto ▶ | il risultato scorre senza scatti | esito |
| HW-619 | COPY di `∫ 1/(1+x²)` da 0 a 1 e incolla in Run-Matrix; GRAPH di `diff(x^3-3x)` | 0.7853981634; Y libera con 3x²−3 | foto |
| HW-620 | Deg, Rad e Gra dal SET UP: `sin(30)`, `diff(atan(x))`, `int(1/(x^2+4))` | in Deg 1/2; 180/(π(x²+1)); π·atan(x/2)/360 | foto |
| HW-621 | Foglio con 20 righe: spegnere, riaccendere; SAVE·AS, DEL-ALL, OPEN; estrarre la microSD e riprovare | tutto torna; senza scheda un messaggio | esito, log |
| HW-622 | Examination: MENU › P | modalità bloccata; all'uscita il foglio di prima | esito |
| HW-623 | Dopo il CAS: chat AI, Python e 3D Graph | funzionano come prima | esito, log |
| HW-624 | Tornare alla v1.32.0, usare la calcolatrice, ripassare alla v1.33.0 | la v1.32.0 funziona; il foglio del CAS torna | esito |

## 3. Raspberry Pi Pico 2 W

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-625 | Aggiornamento v1.32.0 → v1.33.0 | identico alla v1.32.0 (le stesse 23 modalità, CAS non presente); INFO 1.33.0 | foto |
