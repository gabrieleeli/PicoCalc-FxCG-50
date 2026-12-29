# Sviluppo della v1.31.0 — Memory, System e Link alla parità (Available)

Solo **Pimoroni Pico Plus 2 W**. Memory, System e Link arrivano alla parità con
i capitoli 11, 12 e 13 della fx-CG50, con l'appendice β (Examination), 1-38/1-39
(CAPTURE) e gli errori α-7…α-9. Link passa da Base ad **Available**.

Analisi scritta prima del codice:
[ANALISI_FONTI_v1.31.0.md](ANALISI_FONTI_v1.31.0.md) (180 voci, decisioni Q1–Q23,
differenze D1–D13, formati, voci da confermare V1–V10, risposte del proprietario
D-1…D-9). Guide: [MEMORY.md](../MEMORY.md), [SYSTEM.md](../SYSTEM.md),
[LINK.md](../LINK.md). Il **Raspberry Pi Pico 2 W resta congelato** (§8).
**Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.31.0.md](../HARDWARE_TEST_v1.31.0.md) (HW-551…HW-582).

## 1. Fonti e Git

Fonte: la **Guida dell'utilizzatore fx-CG50 in italiano** (software 3.00), letta
dalla storia di git solo nello spazio temporaneo della sessione, mai
ricommittata; solo come descrizione del comportamento.

Risposte del proprietario prima della fase 2: accettate le proposte D-1…D-9
salvo due. **D-3**: la modalità Examination si fa. **D-4**: due PicoCalc si
collegano con un cavo USB-C – USB-C tra i moduli Pimoroni.

Branch `claude/dreamy-volta-qo3jgl`, base `main` = `b4b5bdf` (v1.30.0, PR #15):

| Fase | Commit | Contenuto |
|---|---|---|
| 0 | `061e5fa` | stato controllato, CONTINUE e ROADMAP allineati, build di riferimento della v1.30.0 |
| 1 | `b211cdc`, `e0c435d` | analisi e risposte del proprietario |
| 2–3 | `6252bc5`, `caec257` | nucleo, formati, controller, porta USB-C, test |
| 4–5 | `1b30997`, `52ec490`, (questo) | schermate, fuzzer, correzioni, `VERSION` 1.31.0, documentazione |

## 2. Che cosa cambia

| Modulo | Che cosa fa | Dove |
|---|---|---|
| `fx::mainmem` | elenco unico delle 32 specie di voci della memoria principale: nome, byte, controllo di sovrascrittura, codifica, cancellazione; `.pcmem`, `CopyPlan`, record senza segreti | `src/main_memory.cpp` |
| `fx::smem` | elenco e cartelle di `PICOCALC`, scelta ad albero, cancellazione e OPT a passi | `src/storage_browser.cpp` |
| `fx::sys`, `fx::power` | impostazioni nuove, nome utente, RESET, versioni; macchina del risparmio energetico | `src/system_state.cpp`, `system_manager.cpp`, `power_policy.cpp` |
| `fx::link` v2 | richieste con risposta, invio e ricezione voce per voce, ripresa, telecomando dal PC, schermo | `src/link_session.cpp` |
| `fx::usbdisk` | blocchi della microSD per il PC, `@MainMem` in uscita e in entrata | `src/usb_disk.cpp` |
| `fx::exam` | che cosa è ammesso, tempi, workspace dell'esame | `src/exam_mode.cpp` |
| Lingua | `tr()` e tabella italiano → inglese | `src/ui_language.cpp`, `ui_language_table.inc` |
| Controller | MEMORY, SYSTEM, LINK, liste comuni; servizi in ogni schermata (riposo, CAPTURE, finestra di collegamento, cornice dell'esame) | `src/apps/memory_plus_app.cpp`, `system_plus_app.cpp`, `link_app.cpp`, `memory_browser.cpp`, `plus_services.cpp` |
| Piattaforma | una porta USB-C per tre usi, uno alla volta: seriale, disco, host; riposo del pannello, spegnimento, BOOTSEL | `src/platform/pico/usb_pico.cpp`, `board_pico.cpp`, `cmake/usb_host_sources.cmake` |
| Strumento | `info ls get put mkdir rm memory screen` | `tools/picocalc_link.py` |

Tutto sta dietro `FXAI_SERVICE_MEMSYS`; nel ramo `#else` resta il codice della
v1.30.0, con le funzioni nello stesso ordine.

## 3. Copertura

| Voci | Che cosa | Test |
|---|---|---|
| MEM-01…MEM-77 | capitolo 11 | `memory_manager_test`, `memory_flow_test` |
| SYS-01…SYS-35 | capitolo 12 | `system_manager_test`, `system_flow_test` |
| LNK-01…LNK-68 | capitolo 13, Examination | `link_v2_test`, `link_flow_test`, `link_tool_test`, `architecture_test` |

**180/180** voci: 173 fatte e 7 non applicabili, con il motivo (E-CON4, formati e
protocolli Casio, proiettori, Windows XP). Ogni caso nominato nella tabella
esiste nei test: lo controlla `architecture_test`.

## 4. Decisioni prese durante lo sviluppo

| Decisione | Motivo |
|---|---|
| L'indice di `@MainMem` sta accanto alla cartella (`PICOCALC/.mainmem`) | si riconosce anche la cartella cancellata dal PC |
| CABLE › F3 CONNECT | la finestra di collegamento non compare da sola se il cavo era già inserito all'accensione |
| Entrando e uscendo da Examination le modalità si ricreano | il testo in scrittura e gli appunti non devono passare da una parte all'altra |
| Gli appunti non sono nella voce `SYSTEM` | sono volatili: non stanno nel record |
| La porta USB si spegne e si riaccende a ogni cambio di uso | senza farlo, TinyUSB crede ancora valido il collegamento di prima |
| Il driver host dell'SDK si compila in una copia con sei righe cambiate | l'originale ferma il firmware se si stacca il cavo a metà di una trama; la configurazione si ferma se quelle righe cambiano |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E0-1 | Link (v1.17.0) | SEND › ALL metteva password del Wi-Fi e token del relay nel pacchetto | record pubblico senza segreti ovunque | `backupSecrets`, `fuzz_mainmem` |
| E0-2 | `picocalc_link.py` | cartelle non più valide | cartelle di oggi | `link_tool_test` |
| E0-3 | record | dopo l'avvio con un record PxlTest( dava sempre 0 | la lettura del record non cancella più il collegamento allo schermo | `recordKeepsPixelProbe` |
| E1 | RESET (nuovo) | senza microSD il RESET dei file finiva come riuscito | controllo della scheda prima della conferma | `resetConfirm` |
| E2 | Examination (nuovo) | riga di input e appunti passavano dentro e fuori dall'esame | modalità ricreate | `link_flow_test` |
| E3 | porta USB (nuovo) | cavo staccato tra due PicoCalc a metà trama: `panic` del driver host | copia del driver che va avanti | da provare: HW-572 |
| E4 | schermate (nuovo) | frecce mostrate come «?», righe tagliate, icona EXAM sopra il titolo | testo a capo, simboli del font, posto per l'icona | schermate 482, 486, 488, 490, 507, 508 |
| E5 | Examination (nuovo) | se all'uscita il record dell'utente non si leggeva, il firmware salvava la memoria vuota dell'esame **sopra** quella dell'utente | si resta nell'esame, la flash non si scrive e un messaggio chiede di riaccendere | `examUnreadable` |

E3 è stato trovato leggendo il codice dell'SDK ed E5 rileggendo il nostro, non con una prova.

## 6. Che cosa non è verificato

Sul PC si provano il nucleo (blocchi del disco, `@MainMem`, protocollo,
macchina del riposo) e l'interfaccia, con porte simulate. **Non** sono provati,
perché dipendono dall'hardware: il disco USB con i sistemi operativi veri, il
ruolo di host e il cavo tra due PicoCalc, la tensione sul cavo (HW-571), il
risveglio, lo spegnimento con il controllore della tastiera, i consumi, i tempi.

## 7. Test, fuzzing, simulatore

| Voce | Risultato |
|---|---|
| CTest Plus | **115/115**: `memory_manager_test` 3 847 controlli, `system_manager_test` 1 896, `link_v2_test` 1 064, `memory_flow_test` 246, `system_flow_test` 161, `link_flow_test` 310, `architecture_test` 4 655 |
| CTest Pico 2 W | **55/55** (`architecture_test` 2 849, 23 modalità) |
| ASan + UBSan, TSan | Plus 115/115, Pico 2 W 55/55, `mem_pools_tsan` superato sulle due schede; nessun rapporto |
| Fuzzing (≥ 300 s, senza artefatti) | `fuzz_mainmem` nuovo 40 896 esecuzioni (311 s), `fuzz_memsys` nuovo 6 951 (302 s; ogni ingresso è una sequenza di tasti con il disegno della schermata), `fuzz_link` 1 227 369 (304 s), `fuzz_workspace` 1 608 282 (303 s), `fuzz_typedfile` 76 778 897 (304 s), `fuzz_modes` 3 858 236 (306 s), `fuzz_ui` 15 702 (301 s) e 13 245 (330 s), `fuzz_eactivity` 3 685 (300 s) e 5 425 421 sui soli documenti (302 s) |
| Simulatore Plus | **492 identiche** a `docs/screenshots`: 440 identiche alla v1.30.0, **42 nuove** (467–508), 10 rifatte per un cambiamento voluto: 105–107, 351, 432 e 466 (MEMORY), 143 (LINK), 128 e 172 (menu senza il triangolo di Link), 295 (la versione) |
| Simulatore Pico 2 W | 449 schermate, simulatori compilati da `b4b5bdf` e da questo codice: 448 identiche, la 295 cambia solo nella cifra della versione |
| Ritorno alla v1.30.0 | un record della v1.31.0 letto e riscritto dal codice di `b4b5bdf` (che conserva le sezioni `0x0003` e `0x010D` v2 senza leggerle) e riletto dalla v1.31.0: 38 voci su 38 uguali, con System e Link |
| Relay AI | 15/15 |

## 8. Firmware e memoria

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **4 572 080 B** (`__flash_binary_end` = `0x1045C3B0`), +266 120 B sulla v1.30.0 (4 305 960 B), 29 % della partizione; UF2 9 144 832 B | **1 957 784 B**, come la v1.30.0; UF2 3 916 288 B |
| Budget del 90 % (14 141 030 B) | restano **9 568 950 B** | — |
| RAM statica | `__end__` = `0x2004E9FC`, **+5 724 B**: buffer del disco (2 KB) e della parte host di TinyUSB, stato dei servizi | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` 4 576 B; il più grande nuovo `encodeMemoryItem` 1 728 B | invariati |
| Confronto con la v1.30.0 | — | **4 byte** diversi, la cifra «0» → «1» nelle quattro stringhe della versione; **6 119 simboli agli stessi indirizzi** (`arm-none-eabi-nm`) |
| Warning del compilatore | nessuno | nessuno |

La RAM statica supera la stima dell'analisi (≤ 4 KB) di circa 1,7 KB: è il ruolo
di host USB, che richiede i suoi buffer nella SRAM.

## 9. Cancello

| Requisito | Esito |
|---|---|
| Tabella di parità completa, un test per voce | 180/180 |
| Test su entrambi i profili, anche con ASan/UBSan e TSan | Plus 115/115, Pico 2 W 55/55 |
| Fuzzing ≥ 300 s per harness nuovo o toccato, nessun artefatto | sì (§7) |
| Vecchie schermate identiche, nuove dalla 467 | sì, con 10 rifatte per un cambiamento voluto |
| Plus sotto il 90 % della partizione | sì: 4 572 080 B su 14 141 030 B |
| Pico 2 W congelato (immagine, simboli, schermate, 23 modalità) | sì: 4 byte (la versione), 6 119 simboli uguali, 448 schermate su 449 identiche, la 295 solo nella cifra della versione |
| Record compatibile all'indietro | sì: un record della v1.31.0 letto e riscritto dalla v1.30.0 torna uguale (38 voci, System e Link compresi) |
| Relay | 15/15 |
| «TESTED ON HARDWARE» | **no**: nessuna prova fisica (HW-551…HW-582 da fare) |

## 10. Non fatto

- Finestra a più trame di Link v2 (solo velocità) e traduzione completa in
  inglese delle altre modalità: scelte del proprietario (D-2, D-5).
- Prove su hardware (HW-551…HW-582): nessuna.
- Tag e release `v1.31.0`: li crea il proprietario dopo l'unione in `main`.
