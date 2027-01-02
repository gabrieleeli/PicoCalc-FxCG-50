# Sviluppo della v1.36.0 — revisione completa

Nessuna modalità nuova e nessuna funzione che la fx-CG50 non ha. Tre lavori: trovare e correggere gli errori in
tutto il firmware, completare le voci mancanti con la guida 3.60, chiudere i documenti.

| Documento | Che cosa contiene |
|---|---|
| [REVISIONE_v1.36.0](REVISIONE_v1.36.0.md) | una riga per errore, problemi noti, che cosa è stato controllato e che cosa no, correzioni del Pico 2 W, sicurezza, sospetti |
| [PARITA_v1.36.0](PARITA_v1.36.0.md) | confronto con la guida 3.60 capitolo per capitolo |
| [RECAP_v1.36.0](RECAP_v1.36.0.md) | parità modalità per modalità e differenze inevitabili |
| [HARDWARE_TEST_v1.36.0](../HARDWARE_TEST_v1.36.0.md) | HW-676…HW-695 |
| [COLLAUDO_ESSENZIALE](../COLLAUDO_ESSENZIALE.md) | le prime 20 prove, per chi non programma |

**Nessuna prova su hardware.**

## 1. Punti

Branch `claude/stoic-meitner-cqdamx`, base `main` = `4602f73` (v1.35.0, PR #21).

| Punto | Commit | Contenuto |
|---|---|---|
| 1, 2 | `40b38b7`, `4fc986d` | problemi noti; guida 3.60, capitoli 1–18 e appendici |
| 3 | `a5a61c8`, `1ef1c9d`, `2f36a64` | calcoli, Program, finestre, Examination, memoria esaurita |
| 4, 5 | `2f36a64`, `6128208` | CAS, relay, pila |
| 6 | `6128208`, `665e6a4` | documenti, schermate, versione |

## 2. Che cosa si è trovato

48 errori: 23 di gravità alta, 16 media, 9 bassa. I più gravi non si vedevano sul PC:

- **Pila** (R-45, R-46). Il PC ha 8 MB di pila, la PicoCalc 32 KB. Un livello di parentesi ne chiedeva 1,1 KB e
  il limite dichiarato era di 32 livelli; un programma con una somma di 13 termini arrivava a 32 KB. Si sono
  trovati compilando le prove per ARM a 32 bit e provandole con qemu su una pila dipinta. Per cercare gli altri
  casi c'è `tools/recursion_check.py`: chiede al compilatore il grafo delle chiamate di ogni sorgente e
  pretende un limite per ogni ricorsione.
- **Dati** (R-01, R-17, R-35). Un record di una versione più nuova, una striscia di eActivity vecchia, la memoria
  che finisce a metà di un tasto.
- **Risultati falsi** (R-19…R-30, R-37…R-40). Trovati confrontando casi a caso con SymPy, mpmath, SciPy e i
  compilatori veri: i test scritti a mano non ci arrivavano.
- **Relay** (R-42). Un cliente muto lo fermava per tutti.

## 3. Che cosa cambia nel codice

| Dove | Che cosa |
|---|---|
| `src/expression.cpp` | analizzatore con un ciclo solo per gli operatori; domanda di AC; integrazione, derivate e Solve riscritti dove davano risultati falsi |
| `src/program_project.cpp`, `src/coroutine.cpp` | la compilazione gira su una pila di 768 KB nella PSRAM |
| `src/program_*`, `src/cas_*` | controllo della pila nelle funzioni che scendono nei dati |
| `src/storage.cpp`, `src/firmware.cpp` | record di un'altra versione: salvataggi sospesi |
| `src/app_manager.cpp` | un'eccezione durante un tasto si ferma lì |
| `src/exam_mode.cpp`, `src/apps/link_app.cpp` | i quattro tipi di Examination |
| `src/apps/statistics_plus_app.cpp`, `stat_plot.cpp`, `src/stat_engine.cpp` | parità del capitolo 6 |
| `relay/picocalc_relay/server.py` | inizio del TLS nel thread del cliente, limite di tempo, log |

Formati: la sezione `0x0101` e i `.pcsheet` cambiano versione solo se usano i colori nuovi; la sezione `0x0005` c'è
solo per un esame diverso da IB. Un record scritto dalla v1.36.0 con dati in ogni modalità, letto e riscritto dai
sorgenti veri della v1.35.0, resta uguale salvo il byte della versione; lo stesso nell'altro verso.

## 4. Risultati attesi cambiati

Elenco con le fonti in [REVISIONE](REVISIONE_v1.36.0.md#risultati-attesi-cambiati). Nessun test è stato tolto.

## 5. Verifica

@@GATE@@

## 6. Firmware e memoria

@@FW@@

## 7. Errori introdotti e trovati durante la revisione

Trovati rileggendo tutte le modifiche e guardando le schermate, corretti prima della consegna:

| Errore | Prova |
|---|---|
| Statistics › CSV › LOAD › FILE azzerava le liste prima di sapere se il file andava bene: con una cella vuota in mezzo a una colonna si perdevano | `parity_v1360_test` (C3-04) |
| Statistics › SET: scorrendo i tipi di grafico lo stile di uno passava all'altro | `parity_v1360_test` (C6-06), schermate 154 e 155 |
| Run-Matrix: l'altezza di una riga con una matrice poteva restare quella di un risultato vecchio | lettura del codice |
| eActivity: il titolo in modo MARKER restava tagliato | schermata 113 |
