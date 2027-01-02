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
| verifica finale | `30d149a`, `3fc2793`, `eedce3b` e seguenti | rilettura, R-49…R-51, fuzzing, numeri |

## 2. Che cosa si è trovato

51 voci: 26 di gravità alta, 16 media, 9 bassa; due (R-13 e R-36) sono sospetti corretti per prudenza, mai
riprodotti. I più gravi non si vedevano sul PC:

- **Pila** (R-45, R-46). Il PC ha 8 MB di pila, la PicoCalc 32 KB. Un livello di parentesi ne chiedeva 1,1 KB e
  il limite dichiarato era di 32 livelli; un programma con una somma di 13 termini arrivava a 32 KB. Si sono
  trovati compilando le prove per ARM a 32 bit e provandole con qemu su una pila dipinta. Per cercare gli altri
  casi c'è `tools/recursion_check.py`: chiede al compilatore il grafo delle chiamate di ogni sorgente e
  pretende un limite per ogni ricorsione.
- **Ciò che si scrive** (R-49, R-50, R-51). `x(x+1)²`, `log25`, `ln3²` davano un altro numero in tutte le modalità:
  le prove partivano dal testo interno, già con tutte le parentesi, e non dai tasti. Si sono trovati dal fuzzer del
  foglio, che ha messo in dubbio i nomi attaccati, e poi con righe a caso scritte a tasti.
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

Con i sorgenti della consegna; fra parentesi i numeri di partenza della v1.35.0.

| Prova | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest | 136/136 (133) | 58/58 (56) |
| AddressSanitizer + UBSan | 136/136, nessun rapporto | 58/58, nessun rapporto |
| ThreadSanitizer | `mem_pools_tsan` superato | superato |
| Esercizi del CAS con SymPy e mpmath | 857 (653) | — |
| Relay | 18/18 (15) | — |
| Fuzzing | 38 programmi, 41 giri da almeno 300 s; i 28 che toccano il codice cambiato dopo, ripetuti. Cinque casi trovati: due difetti del firmware (R-49, colore dei grafici) e tre controlli sbagliati dei fuzzer; corretti, e nell'ultimo giro nessun artefatto | — |
| Build con una modalità spenta per volta | 12 build su 12 superate | — |
| Simulatore | 623 schermate (617): 6 nuove e 18 rifatte, guardate una per una | 604 a confronto con la v1.35.0: 9 diverse, tutte volute |
| Ricorsioni (`tools/recursion_check.py`) | 219 sorgenti, 141 cicli, 0 senza limite | stessi sorgenti comuni |
| Pila su ARM con qemu | principale 19 KB su 32; CAS al più 4,2 KB oltre il controllo, riserva 8 KB; compilatore di Program 576 KB su 768; programma 38,5 KB su 48 | principale, come la Plus |
| Firmware | nessun avviso | nessun avviso |

`cas_reference_py` è saltato da CTest quando manca SymPy: lo si è eseguito a parte, il file è quello che lo script
rigenera. Qemu esegue il codice ARM a 32 bit, ma non è la scheda: tempi e memorie vere restano da misurare.

## 6. Firmware e memoria

| Voce | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| Immagine | **10 740 224 B**, 68 % della partizione (v1.35.0: 10 637 644) | **2 002 724 B**, 95 % (v1.35.0: 1 965 784) |
| Margine sul limite | 3 400 806 B su 14 141 030 | 61 660 B su 2 064 384 |
| RAM statica | `__end__` = `0x200510BC`, +152 B | `0x2004A8EC`, +32 B |

Sul Pico 2 W crescono soprattutto l'analizzatore delle espressioni (tante funzioni piccole al posto di una, perché la
pila non si riempia), l'editor (R-51) e le correzioni dei calcoli.

## 7. Errori introdotti e trovati durante la revisione

Trovati rileggendo tutte le modifiche e guardando le schermate, corretti prima della consegna:

| Errore | Prova |
|---|---|
| Statistics › CSV › LOAD › FILE azzerava le liste prima di sapere se il file andava bene: con una cella vuota in mezzo a una colonna si perdevano | `parity_v1360_test` (C3-04) |
| Statistics › SET: scorrendo i tipi di grafico lo stile di uno passava all'altro | `parity_v1360_test` (C6-06), schermate 154 e 155 |
| Run-Matrix: l'altezza di una riga con una matrice poteva restare quella di un risultato vecchio | lettura del codice |
| eActivity: il titolo in modo MARKER restava tagliato | schermata 113 |
| Statistics e Spreadsheet › SET: il colore del grafico poteva diventare 255 e allora il file `.pcsheet` e la sezione del record non si rileggevano più. Un vettore si usava nella stessa chiamata che lo spostava, e l'ordine degli argomenti è scelto dal compilatore: con GCC per il PC andava bene, con clang no, per la scheda non si sa | `fuzz_sheetui`; tutte le prove compilate anche con clang; `clang-tidy` (`bugprone-use-after-move`) su tutti i sorgenti |
