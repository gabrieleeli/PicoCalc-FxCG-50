# Build status — v1.36.0 (revisione completa, sulle due schede)

Stato delle build per versione; le novità sono in [CHANGELOG.md](CHANGELOG.md).
Le sezioni dopo "v1.36.0" descrivono le build delle versioni precedenti.

## v1.36.0 — branch `claude/stoic-meitner-cqdamx`

Build con `scripts/build.sh --board <scheda>` (Release, stesse opzioni della v1.35.0), Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1 ([reports/SVILUPPO_v1.36.0.md](reports/SVILUPPO_v1.36.0.md)).
**Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W**: cambia, ma solo per errori veri del codice comune, elencati in
> [REVISIONE](reports/REVISIONE_v1.36.0.md#correzioni-che-valgono-anche-per-il-raspberry-pi-pico-2-w).
> Le modalità sono le stesse della v1.16.0.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (21 480 960 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (4 006 400 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **10 740 224 byte** = 68 % della partizione; budget 90 % = 14 141 030 B: restano **3 400 806 B**; **+102 580 byte** sulla v1.35.0 | **2 002 724 byte** = 95 %; budget 2 064 384 B: restano **61 660 B**; **+36 940 byte** |
| RAM statica | `__end__` = `0x200510BC`, **+152 B** | `__end__` = `0x2004A8EC`, **+32 B** |
| Pila del CAS | al più 4 256 B oltre il controllo; riserva 8 192 B | — |
| Warning | **nessuno** | nessuno |
| SHA-256 dell'UF2 locale | `70f024abc98a2990a29ba712bc70580efeaa5980341dff8cacc1b65da9d98de8` | `97e24baa65b703a996265299a41dd623b0316f8dd79fab158a592487b40ae76c` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **136/136** | **58/58** |
| AddressSanitizer + UBSan (`--sanitize`) | **136/136**, nessun rapporto | **58/58**, nessun rapporto |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 18/18 | — |
| Riferimenti | `tools/cas_reference.py --check` (857 esercizi): uguale | — |
| Fuzzing | 38 programmi, 41 giri da almeno 300 s; i 28 che toccano il codice cambiato dopo, ripetuti. Cinque casi trovati: due difetti del firmware (R-49, colore dei grafici) e tre controlli sbagliati dei fuzzer; corretti, e nell'ultimo giro nessun artefatto | — |
| Una modalità spenta per volta (`tests/test_modes_off.sh`) | 12 build su 12 superate | — |
| Ricorsioni (`tools/recursion_check.py`) | 141 cicli in 219 sorgenti, nessuno senza limite | — |
| Compatibilità | record scritti dalla v1.36.0 e letti dalla v1.35.0, e al contrario: uguali | come la Plus |
| Simulatore (`tools/sim_compare.py`) | **623 schermate**: 599 identiche alla v1.35.0, **6 nuove** (634–639), 18 rifatte | 604 a confronto con la v1.35.0: 9 diverse, tutte volute |

## v1.35.0 — branch `claude/hopeful-noether-rvgjho`

Build con `scripts/build.sh --board <scheda>` (Release, stesse opzioni della v1.34.0), Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1 ([reports/SVILUPPO_v1.35.0.md](reports/SVILUPPO_v1.35.0.md)).
**Nessuna prova su hardware**; i tempi del CAS non sono misurati.

> **Raspberry Pi Pico 2 W congelato**: 1 965 784 byte, **identico alla v1.34.0** salvo **4 byte**,
> la cifra della versione in quattro stringhe (build di riferimento da `7418488`); i 6 146 simboli
> hanno gli stessi indirizzi.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (21 276 160 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 932 160 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **10 637 644 byte** (`__flash_binary_end` = `0x10A2514C`) = 68 % della partizione; budget 90 % = 14 141 030 B: restano **3 503 386 B**; **+849 340 byte** sulla v1.34.0 | **1 965 784 byte**; budget 2 064 384 B: restano **98 600 B** |
| RAM statica | `__end__` = `0x20051024`, **+160 B** | invariata |
| Pila del CAS | 44 604 B su 49 152 nel caso peggiore provato (fermata dal controllo) | — |
| SHA-256 dell'UF2 locale | `22911d35bc2f5487fc2d9bcb0184b34515f9588eb9756f9d239cda9b39e05867` | `bf4c746e5a26facc979ae918dc0827c2734615b303282c442d6dd9b3f2eb84ec` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **133/133** (sei suite nuove del CAS) | **56/56** |
| AddressSanitizer + UBSan (`--sanitize`) | **133/133**, nessun rapporto | **56/56** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Riferimenti | `tools/cas_reference.py --check` (653 esercizi): uguale; `third_party` identica alla v1.34.0 | — |
| Fuzzing | `fuzz_cas` esteso: 7 374 prove in quattro corse da almeno 330 s; altri 12 harness toccati, almeno 300 s; nessun artefatto | — |
| ARM con qemu | `run_arm.sh`: 184 interruzioni, 587 arresti, 0 calcoli sbagliati; undici suite del CAS verdi a 32 bit con la pila di 48 KB | — |
| Compatibilità | foglio della v1.34.0 aperto uguale e riscritto con gli stessi byte; foglio della v1.35.0 letto dalla v1.34.0 | come prima |
| Simulatore (`tools/sim_compare.py`) | **617 schermate**: 581 identiche alla v1.34.0, **30 nuove** (604–633, guardate una per una), 6 rifatte | immagine del firmware identica: non rifatto |

## v1.34.0 — branch `claude/optimistic-thompson-f7kczy`

Build con `scripts/build.sh --board <scheda>` (Release, stesse opzioni della v1.33.0), Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1. CAS Available solo sulla Plus
([reports/SVILUPPO_v1.34.0.md](reports/SVILUPPO_v1.34.0.md)). **Nessuna prova su hardware**; i
tempi del CAS non sono misurati.

> **Raspberry Pi Pico 2 W congelato**: 1 965 784 byte, **identico alla v1.33.0** salvo
> **4 byte**, la cifra della versione in quattro stringhe (build di riferimento da `b017130`);
> i 6 146 simboli di `arm-none-eabi-nm` hanno gli stessi indirizzi.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (19 577 344 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 932 160 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **9 788 304 byte** (`__flash_binary_end` = `0x10955B90`) = 62 % della partizione; budget 90 % = 14 141 030 B: restano **4 352 726 B**; **+595 296 byte** sulla v1.33.0 | **1 965 784 byte**; budget 2 064 384 B: restano **98 600 B** |
| RAM statica | `__end__` = `0x20050F84`, **+60 B** | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; `cas::EvalTask::run` 1 080 B; pila del CAS: 17 828 B su 49 152 nel caso peggiore provato | invariati |
| Warning | **nessuno** (compilazione da zero) | nessuno (da zero) |
| SHA-256 dell'UF2 locale | `c0417743945735fd41e76e81ae03d8133a14e8e644b5cb925d11623becce6744` | `84d294ee1a949c6629e16ba492e7dc6a30cce71792c457aa17b108d7e54f1fef` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **127/127** (nuovi: `cas_study_test`, `cas_steps_test`, `cas_b_test`, `cas_flow_b_test`) | **56/56** |
| AddressSanitizer + UBSan (`--sanitize`) | **127/127**, nessun rapporto | **56/56** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Riferimenti | `tools/cas_reference.py --check` (423 esercizi) e `third_party/giac/update.sh --check`: uguali | — |
| Fuzzing | `fuzz_cas` esteso, codice finale: 12 720 prove in quattro corse da almeno 330 s, nessun artefatto; altri 18 harness toccati, almeno 300 s ciascuno, nessun artefatto; dettagli nel [rapporto](reports/SVILUPPO_v1.34.0.md#7-test-fuzzing-simulatore) | — |
| ARM con qemu | `tools/cas_probe/run_arm.sh`: 184 interruzioni, 587 arresti a un'allocazione qualsiasi, 0 calcoli successivi sbagliati; sei suite del CAS verdi a 32 bit con la pila di 48 KB | — |
| Compatibilità | record della v1.34.0 letto, modificato e riscritto dal codice di `b017130` e riletto: foglio identico, anche con studi e passaggi; documento eActivity e record della v1.33.0 letti dalla v1.34.0 | come prima |
| Simulatore (`tools/sim_compare.py`) | **587 schermate**: 526 identiche alla v1.33.0, **33 nuove** (571–603, guardate una per una), 28 rifatte | 541 schermate: 539 identiche alla v1.33.0, due diverse solo nella cifra della versione |

## v1.33.0 — branch `claude/tender-albattani-7r2pmf`

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli elenchi `-Os`; Giac e
LibTomMath a `-Os`), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1. Modalità CAS solo sulla
Plus ([reports/SVILUPPO_v1.33.0.md](reports/SVILUPPO_v1.33.0.md)). **Nessuna prova su
hardware**; i tempi del CAS non sono misurati.

> **Raspberry Pi Pico 2 W congelato**: 1 965 784 byte, **identico alla v1.32.0** salvo
> **6 byte**: la cifra della versione in quattro stringhe e il giorno della data di
> compilazione (build di riferimento da `6629ac2`); i 6 146 simboli di `arm-none-eabi-nm`
> hanno gli stessi indirizzi.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (18 386 944 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 932 160 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **9 193 008 byte** (`__flash_binary_end` = `0x108C4630`) = 58 % della partizione; budget 90 % = 14 141 030 B: restano **4 948 022 B**; **+4 542 492 byte** sulla v1.32.0, quasi tutti di Giac | **1 965 784 byte** (`0x101DFED8`); budget 2 064 384 B: restano **98 600 B** |
| RAM statica | `__end__` = `0x20050F48`, **+9 028 B** | invariata (`0x2004A8CC`) |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `cas::EvalTask::run` 752 B (Giac usa la pila della coroutine) | invariati |
| Warning | **nessuno** del compilatore (compilazione da zero) | nessuno (da zero) |
| SHA-256 dell'UF2 locale | `1953cc2e4116671951df93c531034ec49d69e07d88cc6bd6b9d4a3c98960a41c` | `f6b6455b2dac2c503b2def832158f68a4c3443a9f4212e52f65771486e4b8c91` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **123/123** (nuovi: `cas_port_test`, `cas_test`, `cas_reference_test`, `cas_flow_test`, `cas_reference_py`) | **56/56** |
| AddressSanitizer + UBSan (`--sanitize`) | **123/123**, nessun rapporto | **56/56** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Riferimenti | `tools/cas_reference.py --check` (423 esercizi, SymPy 1.13.3 e mpmath) uguale alla fixture; `third_party/giac/update.sh --check`: sorgenti = originali più `fxai.patch` | — |
| Fuzzing | `fuzz_cas` nuovo, codice finale: 35 053 calcoli e 3 755 sequenze di tasti (almeno 330 s per processo), nessun artefatto; altri sette harness nel [rapporto](reports/SVILUPPO_v1.33.0.md#7-test-fuzzing-simulatore) | — |
| Oggetto ARM con qemu | `tools/cas_probe/run_arm.sh`: 49 comandi, 184 interruzioni, 587 arresti a un'allocazione qualsiasi, 0 calcoli successivi sbagliati; compilati per ARM Linux a 32 bit, `cas_test`, `cas_reference_test` e `cas_port_test` danno gli stessi risultati | — |
| Compatibilità | record della v1.33.0 letto, modificato e riscritto dal codice di `6629ac2` e riletto: foglio del CAS identico | come prima |
| Simulatore (`tools/sim_compare.py`) | **554 schermate**: 517 identiche alla v1.32.0, **31 nuove** (540–570, guardate una per una), 6 rifatte (128, 172, 295, 485, 501, 507) | 510 schermate: 508 identiche alla v1.32.0, due diverse solo nella cifra della versione |

## v1.32.0 — branch `claude/tender-planck-o9p9jt`

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli elenchi
`-Os` della v1.31.0), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1. Sulla Plus
Distribution alla parità e sette voci di Statistics › DIST; sulle due schede il motore
`dist_math` ([reports/SVILUPPO_v1.32.0.md](reports/SVILUPPO_v1.32.0.md)). **Nessuna
prova su hardware.**

> **Raspberry Pi Pico 2 W**: l'immagine **cambia per la correzione approvata dal
> proprietario (D-4)**: 1 965 784 byte, **+8 000**. Confronto dei simboli con la build
> di `58a7eeb`: diversi solo `fx::distmath` (nuovo), le funzioni delle distribuzioni di
> `fx::stats` e `fx::calclib` e tre test statistici che le chiamano (`tTest1`,
> `zTest1`, `zInterval`). Nessuna funzione, schermata o modalità nuova: 479 schermate
> di tutti gli script confrontate tra i due simulatori, diverse solo le due con la
> cifra della versione.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (9 302 016 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 932 160 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 650 516 byte** (`__flash_binary_end` = `0x1046F614`) = 29 % della partizione; budget 90 % = 14 141 030 B: restano **9 490 514 B**; **+78 436 byte** sulla v1.31.0 | **1 965 784 byte** (`0x101DFED8`); budget 2 064 384 B: restano **98 600 B** |
| RAM statica | `__end__` = `0x2004EC04`, **+520 B** | invariata (`0x2004A8CC`) |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `dmode::decode` 984 B | massimo invariato; il più grande nuovo `distmath::fQuantile` 240 B |
| Warning | **nessuno** del compilatore (compilazione da zero, 596 file) | nessuno (da zero, 363 file) |
| SHA-256 dell'UF2 locale | `79181e02fc08dc76a84bfff284dbc950576339e755660cd45b85a3acf5ef9188` | `2551250f062fc13acf9c6d7488b16a75fc6f4ab86d4a1cb99e5a594c5911badc` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **118/118** (nuovi: `dist_math_test`, `distribution_test`, `distribution_flow_test`) | **56/56** (nuovo: `dist_math_test`) |
| AddressSanitizer + UBSan (`--sanitize`) | **118/118**, nessun rapporto | **56/56** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Riferimenti numerici | `tools/dist_reference.py --check` (77 casi) e `tools/stat_reference.py --check` (483 valori) uguali alle fixture | gli stessi |
| Fuzzing (≥ 300 s per harness nuovo o toccato, sul codice finale) | `fuzz_dist` nuovo 4 028 esecuzioni con i tasti (337 s) e 2 804 226 sul solo nucleo (331 s), `fuzz_stats` 1 215 581 (335 s), `fuzz_modes` 3 030 960 (334 s), `fuzz_expr` 315 838 (315 s), `fuzz_ui` 15 096 (326 s), `fuzz_eactivity` 694 (321 s) e 3 799 781 sui soli documenti (330 s), `fuzz_workspace` 1 500 954 (331 s), `fuzz_mainmem` 42 730 (320 s), `fuzz_memsys` 4 154 (316 s). Nessun crash; un caso lento di `fuzz_eactivity` ([rapporto](reports/SVILUPPO_v1.32.0.md) §8) | — |
| Compatibilità | record della v1.32.0 letto, modificato e riscritto dal codice di `58a7eeb` e riletto: Distribution identica; documento eActivity con la striscia Distribution idem; la voce `DIST` v2 rifiutata dalla v1.31.0 senza cambiare nulla; record e voce `DISTRIB` della v1.31.0 letti dalla v1.32.0 | record della v1.31.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **523 schermate**: 486 identiche alla v1.31.0, **31 nuove** (509–539, guardate una per una), 6 rifatte per un cambiamento voluto: 115 (la barra di scorrimento del menu STRIP, una voce in più), 169 (campo GphColor), 172 (menu senza il triangolo di Distribution), 173 (titolo dell'elenco), 295 e 485 (la versione) | 479 schermate: 477 identiche alla v1.31.0, due diverse solo nella cifra della versione |

## v1.31.0 — branch `claude/dreamy-volta-qo3jgl`

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli elenchi
`-Os` della v1.30.0), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1. Novità solo
sulla Plus ([reports/SVILUPPO_v1.31.0.md](reports/SVILUPPO_v1.31.0.md)): Memory,
System e Link alla parità, disco USB, ruolo di host per due PicoCalc,
Examination. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla v1.30.0**
> salvo la versione: **4 byte** diversi, la cifra «0» → «1» nelle quattro stringhe
> della versione (build di riferimento da `b4b5bdf`); i **6 119 simboli di
> `arm-none-eabi-nm` agli stessi indirizzi**; 449 schermate di tutti gli script
> confrontate tra i due simulatori, diversa solo la 295 (la cifra della versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (9 144 832 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 572 080 byte** (`__flash_binary_end` = `0x1045C3B0`) = 29 % della partizione; budget 90 % = 14 141 030 B: restano **9 568 950 B**; **+266 120 byte** sulla v1.30.0 | **1 957 784 byte**, come la v1.30.0 |
| RAM statica | `__end__` = `0x2004E9FC`, **+5 724 B** (buffer del disco e dell'host USB, servizi) | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `encodeMemoryItem` 1 728 B | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `2898842b6ec7a77a941a15cb2a20997835045a55273895db9719bb851264e81e` | `86f07edc11a6fd0f7852700481dd6d687e3a18dcad95e0a8b98abe1a786887d4` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **115/115** (nuovi: `memory_manager_test`, `system_manager_test`, `link_v2_test`, `memory_flow_test`, `system_flow_test`, `link_flow_test`) | **55/55** |
| AddressSanitizer + UBSan (`--sanitize`) | **115/115**, nessun rapporto | **55/55** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | `fuzz_mainmem` nuovo 40 896 esecuzioni (311 s), `fuzz_memsys` nuovo 6 951 (302 s; ogni ingresso è una sequenza di tasti con il disegno della schermata), `fuzz_link` 1 227 369 (304 s), `fuzz_workspace` 1 608 282 (303 s), `fuzz_typedfile` 76 778 897 (304 s), `fuzz_modes` 3 858 236 (306 s), `fuzz_ui` 15 702 (301 s) e 13 245 (330 s), `fuzz_eactivity` 3 685 (300 s) e 5 425 421 sui soli documenti (302 s). **Nessun crash, timeout o artefatto** | — |
| Compatibilità | sezione `0x010D` v1 letta; un record della v1.31.0 letto e riscritto dal codice di `b4b5bdf` (che conserva le sezioni `0x0003` e `0x010D` v2 senza leggerle) e riletto dalla v1.31.0: 38 voci su 38 uguali, con System e Link | record della v1.30.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **492 identiche** a `docs/screenshots`: 440 identiche alla v1.30.0, **42 nuove** (467–508), 10 rifatte per un cambiamento voluto: 105–107, 351, 432 e 466 (MEMORY), 143 (LINK), 128 e 172 (menu senza il triangolo di Link), 295 (la versione) | 449 schermate: 448 identiche alla v1.30.0, la 295 diversa solo nella cifra della versione |

## v1.30.0 — branch `claude/wizardly-johnson-yinzzg`

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli elenchi
`-Os` della v1.29.0 più `picture_plot_list.cpp`), Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1. Novità solo sulla Plus
([reports/SVILUPPO_v1.30.0.md](reports/SVILUPPO_v1.30.0.md)): Picture Plot alla
parità (Available), `GraphHost` in GraphApp, `StatSource::drawFit`, `.pcplot` e
sezione `0x0111` versione 2, flipbook `.pcbook`. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla v1.29.0**
> salvo la versione: **8 byte** diversi, le cifre «29» → «30» nelle quattro
> stringhe di «1.29.0» (build di riferimento dello stesso giorno, da `990d88f`;
> con `VERSION` ancora 1.29.0 l'immagine era identica byte per byte); i **6 119
> simboli di `arm-none-eabi-nm` agli stessi indirizzi**. 55/55 test; le 417
> schermate di tutti gli script uguali pixel per pixel tra i simulatori compilati
> da `990d88f` e da questo codice, salvo la 295 (le cifre della versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (8 612 864 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 305 960 byte** (`__flash_binary_end` = `0x1041B428`) = 27 % della partizione; budget 90 % = 14 141 030 B: restano **9 835 070 B**; **+66 240 byte** sulla v1.29.0 (4 239 720 B) | **1 957 784 byte**, come la v1.29.0 |
| RAM statica | **+256 B** (318 368 B di `.data/.bss`): stato di Picture Plot nel Workspace | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `ppui::openSetup` **1 544 B**, poi `ppui::drawAxtrans` 576 B | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `b506089cf1d9277db32051f088bfbb03378b455ccbc93537815de5cba95ae3fa` | `a48024b797e768bc313b4b23d80706a53d236009cc826b9487200b22d72c5695` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **109/109** (nuovi: `picture_plot_test` 910 controlli, `picture_plot_flow_test` 1 577, `picture_plot_reference_py`, `pict_tool_py`; `architecture_test` 4 192) | **55/55** (`architecture_test` 2 751) |
| AddressSanitizer + UBSan (`--sanitize`) | **109/109**, nessun rapporto | **55/55** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | `fuzz_pictplot` nuovo 1 508 e 1 769 esecuzioni (308 s, 317 s), `fuzz_modes` 4 360 693 (306 s), `fuzz_workspace` 1 192 193 (304 s), `fuzz_eactivity` 1 329 (309 s) e 3 752 232 sui soli documenti (303 s), `fuzz_ui` 10 974 (307 s), `fuzz_dual` 14 192 (318 s), `fuzz_stats` 1 493 783 (308 s), `fuzz_sheetui` 10 839 (306 s), `fuzz_typedfile` 74 818 147 (305 s). **Nessun crash, timeout o artefatto** sul codice finale (un giro precedente di `fuzz_modes` ha trovato E1, corretto) | — |
| Compatibilità | sezione `0x0111` v1 e `.pcplot` v1 letti (`sectionV1`, `fileV1`, `fileV1BadWindow`); un record della v1.30.0 passato dalla v1.29.0 torna uguale (Picture Plot, variabili, liste) | record della v1.29.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **450 identiche a `docs/screenshots`**: 412 identiche alla v1.29.0, 32 nuove (435–466, `picture_plot_v130.txt`), 6 rifatte per un cambiamento voluto (105, 351, 432 MEMORY con PICTPLOT; 145 Picture Plot alla parità, con `base_v117.txt` adattato; 172 menu senza il triangolo di Picture Plot; 295 la versione) | 417 schermate: 416 identiche alla v1.29.0, la 295 diversa solo nelle cifre della versione |

## v1.29.0 — branch `claude/inspiring-dirac-tenqdj` (PR #13, unita in `main`)

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli elenchi
`-Os` della v1.28.0 più i tre sorgenti del controller di Spreadsheet), Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1. Novità solo sulla Plus
([reports/SVILUPPO_v1.29.0.md](reports/SVILUPPO_v1.29.0.md)): Spreadsheet alla
parità (Available), `.pcsheet` e sezione `0x0103` versione 2, sezione comune
`0x0002`. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla v1.28.0**
> salvo la versione: **4 byte** diversi, la cifra «8» → «9» nelle quattro
> stringhe di «1.28.0» (build di riferimento dello stesso giorno, da `8ea7717`);
> i **6 119 simboli di `arm-none-eabi-nm` agli stessi indirizzi**. 55/55 test; le
> 417 schermate di tutti gli script uguali pixel per pixel tra i simulatori
> compilati da `8ea7717` e da questo codice, salvo la 295 (la cifra della
> versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (8 480 256 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 239 720 byte** (`__flash_binary_end` = `0x1040B168`) = 26 % della partizione; budget 90 % = 14 141 030 B: restano **9 901 310 B**; **+158 440 byte** sulla v1.28.0 (4 081 280 B); l'immagine supera anche 0x401000: i due controlli in sola lettura della flash vecchia (record della v1.8.0 e LittleFS della v1.22.1) non sono più attivi, come annunciato dalla v1.24.0 (da ≤ v1.22.1 si passa prima dalla v1.23.0) | **1 957 784 byte**, come la v1.28.0 |
| RAM statica | `__end__` = `0x2004D2A0`, **+832 B** (318 112 B di `.data/.bss`): stato di Spreadsheet e colori dei dati delle liste nel Workspace | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; i più grandi nuovi `loadSheet` **1 776 B**, `CellSource::load` **1 624 B**, `MemoryApp::draw` **1 592 B** (con la voce S-SHEET) | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `d8773af1842f716b1b1366890dfdde6f63745814e2636d6164cca31771dfbf16` | `6033dd862c6504a06f8d784f3426ecc91288b5985726045a67591d7ebd693a72` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **105/105** (nuovi: `spreadsheet_test` 10 944 controlli, `spreadsheet_flow_test` 1 864, `spreadsheet_reference_py`; `architecture_test` 4 126) | **55/55** (`architecture_test` 2 731) |
| AddressSanitizer + UBSan (`--sanitize`) | **105/105**, nessun rapporto | **55/55** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | `fuzz_sheet` 315 045 esecuzioni (321 s), `fuzz_sheetui` nuovo 13 856 (315 s), `fuzz_modes` 4 453 321 (304 s), `fuzz_ui` 11 321 (303 s), `fuzz_workspace` 1 723 935 (303 s), `fuzz_typedfile` 65 827 735 (307 s), `fuzz_eactivity` 2 123 (310 s) e 4 381 066 sui soli documenti (306 s), `fuzz_csv` 1 900 904 (306 s), `fuzz_geometry` 121 950 (302 s), `fuzz_expr` 347 621 (303 s), `fuzz_stats` 1 547 625 (310 s). **Nessun crash, timeout o artefatto** sul codice finale | — |
| Compatibilità | sezione `0x0103` v1 e `.pcsheet` v1 letti (`sectionV1`, `fileV1`); un record della v1.29.0 passato dalla v1.28.0 torna uguale (foglio, formati, colori dei dati) | record della v1.28.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **418 identiche a `docs/screenshots`**: 376 identiche alla v1.28.0, 36 nuove (399–434, `spreadsheet_v129.txt`), 6 rifatte per un cambiamento voluto (105 e 351 MEMORY con S-SHEET; 128 menu senza il triangolo di Spreadsheet; 129 e 130 Spreadsheet alla parità, con `base_v117.txt` adattato; 295 la versione) | 417 schermate: 416 identiche alla v1.28.0, la 295 diversa solo nella cifra della versione |

## v1.28.0 — branch `claude/bold-planck-gk3piw` (PR #12, unita in `main`)

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli stessi
elenchi `-Os` della v1.27.0), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1.
Novità solo sulla Plus ([reports/SVILUPPO_v1.28.0.md](reports/SVILUPPO_v1.28.0.md)):
Financial alla parità (Available), funzioni e comandi finanziari in Run-Matrix
e Program, `.pcfin` e sezione `0x010B` versione 2. **Nessuna prova su
hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.27.0** salvo la versione e la data: **5 byte** diversi, la cifra «7» →
> «8» nelle quattro stringhe di «1.27.0» e un byte della data di compilazione
> (la build di riferimento è del giorno prima); i **6 119 simboli di
> `arm-none-eabi-nm` agli stessi indirizzi** della build di riferimento della
> v1.27.0 (`800b325`); con `VERSION` ancora 1.27.0 l'immagine era identica
> byte per byte. 55/55 test; le 381 schermate di tutti gli script identiche
> pixel per pixel tra i simulatori compilati da `800b325` e da questo codice
> (con `VERSION` 1.28.0 la 295 cambia solo nella cifra della versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (8 163 328 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 081 280 byte** (`__flash_binary_end` = `0x103E4680`) = 25 % della partizione; budget 90 % = 14 141 030 B: restano **10 059 750 B**; nessun soffitto; righe informative: l'immagine supera 0x3E0000, quindi il controllo in sola lettura del record della v1.8.0 per chi salta la v1.23.0 **non è più attivo** (non un errore, annunciato dalla v1.24.0); quello del superblocco del LittleFS resta attivo per altri 117 120 B (0x401000); **+52 148 byte** sulla v1.27.0 (4 029 132 B: nucleo `fx::fin`, controller di Financial, funzioni e comandi di Run-Matrix e Program) | **1 957 784 byte**, come la v1.27.0 |
| RAM statica | `__end__` = `0x2004CF60`, **+120 B** (317 280 B di `.data/.bss`): lo stato di Financial nel Workspace | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; i più grandi nuovi `fillPage` **920 B**, `FinancialApp::key` **888 B** | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `121eff9165ee2ccb7b8696f4b0cac6543241d562b1624f3154f829c22f9ae500` | `388ac8d4c8c00c09b6147a498ec1e51bbd96fd2571a2922dc050c6920d0d87c6` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **102/102** (nuovi: `financial_test` 358 controlli, `financial_flow_test` 254, **`financial_reference_py`** con numpy-financial e QuantLib; `architecture_test` 3 965) | **55/55** (`architecture_test` 2 697: l'`#include "financial.hpp"` di `workspace.hpp`, inattivo sul Pico 2 W, non si conta più con il flag `FXAI_MODE_FINANCIAL` noto; gli altri controlli sono gli stessi) |
| AddressSanitizer + UBSan (`--sanitize`) | **102/102**, sul codice finale (dopo E1–E3), nessun rapporto | **55/55** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | **`fuzz_financial`** 1 783 390 esecuzioni (328 s) dopo E1–E3 (primi giri: errori del nucleo E1–E3 e dell'harness E4; sette fixture); `fuzz_modes` 444 984 (333 s), `fuzz_ui` 16 372 (334 s), `fuzz_workspace` 1 970 816 (328 s), `fuzz_typedfile` 105 943 214 (330 s), `fuzz_eactivity` 1 600 (317 s), tutti sul codice finale. **Nessun crash, timeout o artefatto** | — |
| Compatibilità | sezione `0x010B` v1 e `.pcfin` v1 letti (flussi in List 1); la v1.27.0 conserva la sezione v2 (`financial_test` `sectionV1V2`, `fileV1V2`) | record della v1.27.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **382 identiche a `docs/screenshots`**: 352 identiche alla v1.27.0, 23 nuove (376–398, `financial_v128.txt`), 7 rifatte per un cambiamento voluto (105, 351 FINANCE in MEMORY; 128, 172 menu; 139–140 Financial, `base_v117.txt` adattato; 295 la versione) | 381 schermate: 380 identiche alla v1.27.0, la 295 diversa solo nella cifra della versione |

## v1.27.0 — branch `claude/eloquent-meitner-ykb4h4` (PR #11, unita in `main`)

Build con `scripts/build.sh --board <scheda>` (Release, `-O2` con gli stessi
elenchi `-Os` della v1.26.0), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1.
Novità solo sulla Plus ([reports/SVILUPPO_v1.27.0.md](reports/SVILUPPO_v1.27.0.md)):
Conic Graphs alla parità (Available), `.pcconic` e sezione `0x0108` versione
2. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.26.0** salvo la versione: **4 byte** diversi, la cifra «6» → «7» nelle
> quattro stringhe di «1.26.0»; i **6 119 simboli di `arm-none-eabi-nm` agli
> stessi indirizzi** della build di riferimento della v1.26.0 (`9f24db2`); con
> `VERSION` ancora 1.26.0 l'immagine era identica byte per byte. 55/55 test;
> le 358 schermate di tutti gli script identiche pixel per pixel tra i
> simulatori compilati da `9f24db2` e da questo codice (con `VERSION` 1.27.0
> la 295 cambia solo nella cifra della versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (8 058 880 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | invariata (0x000000–0xEFBFFF, record 0xEFF000) | 2 MB, invariata |
| Immagine flash | **4 029 132 byte** (`__flash_binary_end` = `0x103D7ACC`) = 25 % della partizione; budget 90 % = 14 141 030 B: restano **10 111 898 B**; nessun soffitto; righe informative: il controllo in sola lettura del record della v1.8.0 resta attivo per altri **34 100 B** (0x3E0000), quello del superblocco del LittleFS per altri 169 268 B (0x401000); **+43 572 byte** sulla v1.26.0 (3 985 560 B: nucleo e controller di Conic Graphs) | **1 957 784 byte**, come la v1.26.0 |
| RAM statica | `__end__` = `0x2004CEE8`, **+48 B** (317 160 B di `.data/.bss`): lo stato di Conic Graphs nel Workspace | invariata |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `ConicGraphsApp::key` **1 296 B** | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `b99a1a7974a001f80603535d6b340b89bb937c746ad821f55ddcd8b711033c2d` | `da99fba903edbff84faf933bde09cef2d95b0ad5dee92cca9efb2da75a77be82` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **99/99** (nuovi: `conic_test` 52 572 controlli, `conic_flow_test` 204, **`conic_reference_py`**; `architecture_test` 3 957) | **55/55** (`architecture_test` 2 698) |
| AddressSanitizer + UBSan (`--sanitize`) | **99/99**, ripetuto dopo la correzione E1, nessun rapporto | **55/55** |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | **`fuzz_conic`** 5 820 923 esecuzioni (330 s) dopo E1 (il primo giro: 1 243 casi in tre classi, una del nucleo, due dell'harness; tre fixture); `fuzz_modes` 1 345 297 (329 s), `fuzz_ui` 19 080 (328 s), `fuzz_workspace` 2 235 236 (328 s), `fuzz_typedfile` 144 784 199 (330 s), `fuzz_eactivity` 4 755 (324 s). **Nessun crash, timeout o artefatto** | — |
| Compatibilità | sezione `0x0108` v1 e `.pcconic` v1 letti; la v1.26.0 conserva la sezione v2 (`conic_test` `sectionV1V2`, `fileV1V2`) | record della v1.26.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **359 identiche a `docs/screenshots`**: 329 identiche alla v1.26.0, 22 nuove (354–375, `conic_v127.txt`), 8 rifatte per un cambiamento voluto (105, 351 CONICS in MEMORY; 128, 172 menu; 136–138 Conic, `base_v117.txt` adattato; 295 la versione) | 358 schermate: 357 identiche alla v1.26.0, la 295 diversa solo nella cifra della versione |
| Tempo del disegno (PC, `conic_flow_test`) | ridisegno completo dell'iperbole con la cornice 0,06 ms | — |

## v1.26.0 — branch `claude/charming-lamport-o8enbn`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`
con gli stessi elenchi `-Os` della v1.25.0), Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1. Novità solo sulla Plus
([reports/SVILUPPO_v1.26.0.md](reports/SVILUPPO_v1.26.0.md)): Dyna Graph alla
parità con le sezioni 5-42…5-44 (Available), comandi di Dyna nel CATALOG,
`.pcdyna` e sezione `0x0105` versione 2, BUILT-IN di Graph corretto (E1).
**Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.25.0** salvo la versione: **4 byte** diversi, la cifra «5» → «6» nelle quattro stringhe di «1.25.0» (la data coincide perché la build di riferimento della v1.25.0, da `5f6a30a`, è dello stesso giorno); mappa del linker con 235 oggetti e
> simboli esclusi (come la v1.25.0: nessun sorgente nuovo), nessuno
> nell'immagine, e i **6 119 simboli di `arm-none-eabi-nm` agli stessi
> indirizzi** della v1.25.0; con `VERSION` ancora 1.25.0 l'immagine era
> identica byte per byte (stesso SHA-256 dell'UF2, `b5868b6d…`) alla build di
> riferimento della v1.25.0 (`5f6a30a`). 55/55 test; le 322 schermate degli
> script della v1.25.0 identiche pixel per pixel tra i simulatori compilati
> da `5f6a30a` e da questo codice (con `VERSION` 1.26.0 la 295 cambia solo nella cifra della versione).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 971 840 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | 0x000000–0xEFBFFF (15 712 256 B), settore diagnostico 0xEFC000, BTstack 0xEFD000, record 0xEFF000 (invariati) | 2 MB, invariata |
| Immagine flash | **3 985 560 byte** (`__flash_binary_end` = `0x103CD098`) = 25 % della partizione; budget 90 % = 14 141 030 B: restano **10 155 470 B**; nessun soffitto; righe informative: il controllo in sola lettura del record della v1.8.0 resta attivo per altri **77 672 B** (0x3E0000), quello del superblocco del LittleFS per altri 212 840 B (0x401000); **+34 856 byte** sulla v1.25.0 (3 950 704 B: controller e nucleo di Dyna Graph, comandi, DYNA MEM) | **1 957 784 byte** (`0x101DDF98`), come la v1.25.0 |
| Mappa del linker | le stesse 10 voci vietate, nessuna nell'immagine | 235 esclusi, nessuno nell'immagine |
| RAM statica | `__end__` = `0x2004CEB8`, **+200 B** (317 112 B di `.data/.bss`): l'oggetto `firmware` contiene il Workspace, che ora ha la Dynamic Graph Memory nello stato di Dyna | invariata (`0x2004A8CC`) |
| Heap SRAM | 176 456 byte (−200) | 186 164 byte |
| Frame di stack | massimo invariato `conicmath::recognize` **4 576 B**; il più grande nuovo `DynaGraphApp::key` **1 352 B** (poi `loadWindow` 1 072 B e `startDraw` 512 B); lo stack del core 0 è di 32 KB con MSPLIM | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `f184c10fbd4db5a9ec99b36f8d16eb307d3a9b7e2f0ed11ac72144717ec866ec` | `219e9445870376a024a0e1f53fb5419430d202da344c697147b24acaf0fdc752` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **96/96**: 90 suite C++ con **42 497** controlli (nuove: `dyna_test` 366, `dyna_flow_test` 117; `architecture_test` 3 950), `mem_pools_smoke`, `python_modules_test`, `link_tool_test`, `libraries_index_test`, `recursion_reference_py`, **`dyna_reference_py`** (riferimento Python indipendente di Dyna Graph) | **55/55**: 54 suite con gli stessi controlli della v1.25.0 salvo `architecture_test` 2 699 (la voce Dyna non è più tra le Base attese) |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | **96/96** sul codice finale (nessun rapporto dei sanitizer nel log; il primo giro, con la build partita prima di un'ultima modifica a `calc_library.cpp`, aveva 95/96) | **55/55** sul codice finale |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | **`fuzz_dyna`** (sezione v1/v2, `.pcdyna` v1/v2, sequenze di comandi, disegno a passi) 209 550 esecuzioni (316 s) dopo la correzione dell'harness (E3: il primo giro, 220 358 esecuzioni, aveva 3 casi di un letterale esadecimale oltre 64 bit, ora fixture); `fuzz_modes` 2 044 705 (305 s), `fuzz_workspace` 2 015 005 (302 s), `fuzz_typedfile` 78 576 787 (306 s), `fuzz_ui` 20 916 (313 s), `fuzz_eactivity` 1 933 (294 s, con la build del firmware in parallelo) e 553 (310 s), e con i soli documenti 8 667 106 (302 s). **Nessun crash, timeout o artefatto** | — |
| Compatibilità | sezione `0x0105` v1 e `.pcdyna` v1 della v1.17.0 letti (la funzione propria si adotta); la v1.25.0 conserva la sezione v2 (`dyna_test` `sectionV1V2`, `fileV1V2`) | record della v1.25.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **337 identiche a `docs/screenshots`: 318 identiche alla v1.25.0, 14 nuove (340–353, `dyna_v126.txt`), 5 rifatte per un cambiamento voluto (105: DYNA MEM in MEMORY; 128: Dyna senza il triangolo di Base; 131–132: Dyna alla parità, con `base_v117.txt` adattato; 295: la versione 1.26.0)** | 322 schermate degli script della v1.25.0 (simulatori compilati da `5f6a30a` e da questo codice): 321 identiche, la 295 diversa solo nella cifra della versione (con `VERSION` 1.25.0 identiche tutte e 322) |
| Tempo del fotogramma (PC, `dyna_flow_test`) | calcolo di un grafico Y= 0,151 ms (High 0,113 ms), r= 0,019 ms, Param 0,076 ms; disegno con un grafico 0,034 ms, con **Locus di 100 grafici 1,452 ms** | — |

## v1.25.0 — branch `claude/happy-cray-ux0q5d`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`
con gli stessi elenchi `-Os` della v1.24.0 più `geometry_formula.cpp` in
`FXAI_PLUS_UI_SIZE_SOURCES`), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1.
Novità solo sulla Plus ([reports/SVILUPPO_v1.25.0.md](reports/SVILUPPO_v1.25.0.md)):
geometria analitica completa del piano in Geometry (punti notevoli, rette e
circonferenze da equazione, tangenti, fasci, coniche, luoghi, Formule),
modulo comune delle coniche `fx::conicmath` (servizio `CONICMATH`, anche per
Conic Graphs), risolutore dei blocchi con la Jacobiana per differenze
centrali. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.24.0** salvo la versione: **4 byte** diversi, la cifra «4» → «5» nelle
> quattro stringhe di «1.24.0» (la data coincide perché la build di riferimento
> della v1.24.0, da `215a08b`, è dello stesso giorno); mappa del linker con 235
> oggetti e simboli esclusi (230 nella v1.24.0: in più `conic_math.cpp`, il
> simbolo del servizio `CONICMATH` e i tre sorgenti nuovi di Geometry
> `geometry_analytic.cpp`, `geometry_formula.cpp`, `geometry_conic.cpp`),
> nessuno nell'immagine, e i **6 119 simboli di `arm-none-eabi-nm` agli stessi
> indirizzi** della v1.24.0; con `VERSION` ancora 1.24.0 l'immagine era
> identica byte per byte (stesso SHA-256) alla build di riferimento. 55/55
> test; delle 300 schermate degli script della v1.24.0 299 sono identiche pixel
> per pixel e la 295 cambia solo nella cifra della versione.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 902 208 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | 0x000000–0xEFBFFF (15 712 256 B), settore diagnostico 0xEFC000, BTstack 0xEFD000, record 0xEFF000 (invariati) | 2 MB, invariata |
| Immagine flash | **3 950 704 byte** (`__flash_binary_end` = `0x103C4870`) = 25 % della partizione; budget 90 % = 14 141 030 B: restano **10 190 326 B**; nessun soffitto; righe informative: il controllo in sola lettura del record della v1.8.0 resta attivo per altri 112 528 B (0x3E0000), quello del superblocco del LittleFS per altri 247 696 B (0x401000); **+173 544 byte** sulla v1.24.0 (3 777 160 B: Geometry analitica, coniche, luoghi, Formule, modulo `fx::conicmath`) | **1 957 784 byte** (`0x101DDF98`), come la v1.24.0 |
| Mappa del linker | le stesse 10 voci vietate della v1.24.0, nessuna nell'immagine | 235 esclusi, nessuno nell'immagine |
| RAM statica | `__end__` = `0x2004CDF0`, **invariata** (le tabelle nuove sono in flash; i luoghi e le coniche usano lo heap e lo stack) | invariata (`0x2004A8CC`) |
| Heap SRAM | 176 656 byte (invariato) | 186 164 byte |
| Frame di stack | massimo nuovo `conicmath::recognize` **4 576 B** (256 punti del luogo sullo stack, nessuna allocazione; chiamato dal ricalcolo di un luogo), poi `triangleFormula` 2 504 B e `formulaOf` 2 160 B (schermata Formule); lo stack del core 0 è di 32 KB con MSPLIM; prima `libs::FolderSource::poll` 2 080 B | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `7f695e6ea5be3b8f72eb7b6d0710d686b25e5cf53f70ea0facbe39942873f3ac` | `b5868b6dea68a98869ef6cb2b37b5c8ce88c8cbc58301572af48c9a1030c29ac` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **93/93**: 88 suite C++ con **41 987** controlli (nuove: `geometry_analytic_test` 396, `conic_math_test` 178, `geometry_conic_test` 99, `geometry_conic_measure_test` 96, `geometry_conic_flow_test` 50, `geometry_v125_flow_test` 78; `architecture_test` 3 928), `mem_pools_smoke`, `python_modules_test`, `link_tool_test`, `libraries_index_test`, `recursion_reference_py` | **55/55**: 54 suite con **17 018** controlli (`architecture_test` 2 700) e `mem_pools_smoke` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | **93/93** sul codice finale (nessun rapporto dei sanitizer nel log) | **55/55** sul codice finale |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Fuzzing (≥ 300 s per harness toccato) | `fuzz_geometry` (parser `.pcgeo` v3, analizzatore delle equazioni, costruzioni, coniche, luoghi, scritture e blocchi) 111 098 esecuzioni (321 s) e, dopo la correzione del risolutore, 93 258 (323 s); `fuzz_modes` 1 857 263 (305 s), `fuzz_workspace` 1 651 156 (303 s), `fuzz_typedfile` 92 194 611 (305 s), `fuzz_ui` 17 695 (316 s). **Nessun crash, timeout o artefatto** | — |
| Compatibilità | `.pcgeo` e sezione `0x0110` v1 e v2 lette come prima; si scrive la v3 solo con oggetti nuovi (`geometry_analytic_test`, `geometry_conic_test`) | record della v1.24.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **323 identiche a `docs/screenshots`: 294 identiche alla v1.24.0, 22 nuove (318–339, `geometry_v125.txt`), 7 rifatte per un cambiamento voluto (144, 180–182, 186 e 190: schede, F6 FORMULA, FORMUL; 295: la versione 1.25.0)** | 300 schermate degli script della v1.24.0 (simulatori compilati da `215a08b` e da questo codice): 299 identiche, la 295 diversa solo nella cifra della versione (con `VERSION` 1.24.0 identiche tutte e 300) |
| Tempo del fotogramma (PC, `geometry_conic_flow_test`) | 20 coniche 0,87 ms, 20 coniche + 10 luoghi 1,09 ms, ricalcolo dei 10 luoghi 0,20 ms per passo | — |

## v1.24.0 — branch `ccr-5c1a4710-kf17x9`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`
con gli stessi elenchi `-Os` della v1.23.0; sulla Plus `old_flash.cpp` e
`rooted_fs.cpp` in `FXAI_PLUS_COLD_SIZE_SOURCES` al posto delle tre sorgenti
della migrazione), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1. Novità solo
sulla Plus ([reports/SVILUPPO_v1.24.0.md](reports/SVILUPPO_v1.24.0.md)):
Recursion alla parità (Available), migrazioni della flash interna tolte,
LittleFS fuori dal firmware, controllo in sola lettura della flash delle
versioni ≤ v1.22.1. **Nessun soffitto**: l'unico limite dell'immagine è il
budget del 90 % della partizione. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.23.0** salvo la versione: **4 byte** diversi, la cifra «3» → «4» nelle quattro stringhe di «1.23.0» (la data di compilazione coincide perché la build di riferimento della v1.23.0, da `1b280ee`, è dello stesso giorno; in una build di un altro giorno cambiano anche i 5 caratteri della data); mappa del linker con 230
> oggetti e simboli esclusi (231 nella v1.23.0: le tre sorgenti del servizio
> `FLASHMIG` e il suo simbolo al posto delle due di `OLDFLASH` e del suo),
> nessuno nell'immagine, e i **6 119 simboli di `arm-none-eabi-nm` agli stessi
> indirizzi** della v1.23.0; con `VERSION` ancora 1.23.0 l'immagine era
> identica byte per byte (stesso SHA-256) alla build di riferimento della
> v1.23.0 (`1b280ee`). 55/55 test; le 273 schermate degli script della v1.22.1
> identiche pixel per pixel.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 555 072 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | 0x000000–0xEFBFFF (15 712 256 B), settore diagnostico 0xEFC000, BTstack 0xEFD000, record 0xEFF000 (invariati) | 2 MB, invariata |
| Immagine flash | **3 777 160 byte** (`__flash_binary_end` = `0x1039A288`) = 24 % della partizione; budget 90 % = 14 141 030 B: restano **10 363 870 B**; **nessun soffitto** (dalla v1.23.0 la riserva del 10 % è 1 571 226 B); righe informative: il controllo in sola lettura del record della v1.8.0 resta attivo per altri 286 072 B (0x3E0000), quello del superblocco del LittleFS per altri 421 240 B (0x401000); +2 752 byte sulla v1.23.0 (3 774 408 B: tolti il lettore LittleFS, la migrazione e la schermata FLASH; aggiunti Recursion completa e il controllo) | **1 957 784 byte** (`0x101DDF98`), come la v1.23.0 |
| Mappa del linker | `lfs_`, `LittleFsFileSystem`, `LegacyFs`, `2fx4fmig` e gli oggetti `lfs.c.o`, `lfs_util.c.o`, `flash_fs.cpp.o`, `legacy_fs.cpp.o`, `flash_migration.cpp.o`, `flash_migration_view.cpp.o` vietati (10 voci): nessuno nell'immagine | 230 esclusi, nessuno nell'immagine |
| RAM statica | `__end__` = `0x2004CDF0` (+148 byte sulla v1.23.0) | invariata (`0x2004A8CC`) |
| Heap SRAM | 176 656 byte (−148) | 186 164 byte |
| Frame di stack | massimo invariato `libs::FolderSource::poll` 2 080 B (`SystemApp::enter` 1 904 B, +16); in Recursion al massimo 968 B (`RecursionApp::key`; `rec::table` 768 B, `rec::judge` 736 B) | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `e33916d16dbb7fc29d98409fc282d7b8906859682f351db68e027736b874147b` | `a646e773af7973daf26d63d39096b3764c04a1907d3f5ff0df71f25d791c19c4` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **87/87**: 82 suite C++ con **40 984** controlli (nuove: `old_flash_test` 77, `recursion_test` 143, `recursion_flow_test` 106; tolte con il codice: `flash_migration_test`, `flash_migration_v1221_test`, `legacy_readonly_test`; `architecture_test` 3 822), `mem_pools_smoke`, `python_modules_test`, `sd_interop_test`, `link_tool_test`, `libraries_index_test`, **`recursion_reference_py`** (riferimento Python indipendente di Recursion) | **55/55**: 54 suite con **16 990** controlli (`architecture_test` 2 672) e `mem_pools_smoke` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | **87/87** sul codice finale (UBSan bloccante; nessun rapporto dei sanitizer nel log) | **55/55** sul codice finale |
| ThreadSanitizer (`--tsan`) | superato (`mem_pools_tsan`) | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | sul codice finale: **`fuzz_recursion`** 160 390 esecuzioni (311 s), **`fuzz_oldflash`** 337 297 (302 s), `fuzz_modes` 919 157 (306 s), `fuzz_workspace` 1 453 688 (304 s), `fuzz_typedfile` 86 902 952 (305 s), `fuzz_expr` 548 796 (309 s), `fuzz_ui` 16 233 (321 s), `fuzz_eactivity` 3 809 (312 s) e con i soli documenti 4 470 536 (303 s). **Nessun crash, timeout o artefatto**; il primo giro di `fuzz_recursion` aveva trovato E9 (un errore dell'harness, non del firmware) | — |
| Compatibilità | la flash **reale** della v1.22.1 non migrata dà l'avviso e resta identica byte per byte; quella lasciata dalla v1.23.0 (superblocco cancellato, sezione `0x0001`) non lo dà e la sezione resta (`old_flash_test`); `.pcrecur` v1 e sezione `0x0107` v1 della v1.17.0–v1.23.0 si leggono, la v2 si conserva tornando alla v1.23.0 (`recursion_test`) | record della v1.23.0 come prima |
| Simulatore (`tools/sim_compare.py`) | **301 identici** a `docs/screenshots`: 274 identici alla v1.23.0, 22 nuovi (296 l'avviso, 297–317 Recursion), 5 rifatti per un cambiamento voluto (128 e 133–135: Recursion Available e alla parità; 295: «Dati salvati» del record senza la sezione della copia, e la versione 1.24.0); tolti 284–287, 289 e 290 (la copia della v1.23.0) | 273 identici alla v1.23.0 (gli script della v1.22.1 con i simulatori compilati dai due codici) |

## v1.23.0 — branch `claude/zen-albattani-zmbih1`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`
con gli stessi elenchi `-Os` della v1.22.1; sulla Plus anche
`legacy_fs.cpp`, `flash_migration.cpp`, `flash_migration_view.cpp` in
`FXAI_PLUS_COLD_SIZE_SOURCES`), Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1.
Novità solo sulla Plus ([reports/SVILUPPO_v1.23.0.md](reports/SVILUPPO_v1.23.0.md)):
file dell'utente solo sulla microSD, partizione del firmware fino a
0xEFC000, LittleFS compilato con `LFS_READONLY` (`flash_fs.cpp` escluso) per
la copia dei file della v1.22.1. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato**: 1 957 784 byte, **identico alla
> v1.22.1** salvo la versione e la data: 13 byte diversi (le 8 cifre di
> «1.22.1» → «1.23.0» in quattro stringhe e 5 caratteri della data di
> compilazione, «Nov 29» → «Dec  5»); mappa del linker con 231 oggetti e simboli esclusi (anche
> `2fx4fmig` della migrazione), nessuno nell'immagine, e i **1 970 simboli agli
> stessi indirizzi** della v1.22.1 (anche i 6 119 di `arm-none-eabi-nm`); con `VERSION` ancora 1.22.1 l'immagine era
> identica byte per byte (stesso SHA-256) alla build di riferimento della
> v1.22.1 (`0c84348`). 55/55 test; le 273 schermate degli script della v1.22.1
> identiche pixel per pixel.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 549 440 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Partizione | **0x000000–0xEFBFFF (15 712 256 B)**, settore diagnostico 0xEFC000, BTstack 0xEFD000, record 0xEFF000 (invariati) | 2 MB, invariata |
| Immagine flash | **3 774 408 byte** (`__flash_binary_end` = `0x103997C8`) = 24 % della partizione; budget 90 % = 14 141 030 B (margine 1 571 226 B); **soffitti** delle migrazioni: restano 288 824 B a 0x3E0000 (record della v1.8.0) e 423 992 B a 0x401000 (LittleFS della v1.22.1); +15 812 byte sulla v1.22.1 (lettore in sola lettura, migrazione a passi, schermata FLASH, `[FLASHOLD]` di eActivity, E1, E10) | **1 957 784 byte** (`0x101DDF98`), come la v1.22.1 |
| Mappa del linker | `lfs_format`, `lfs_file_write`, `lfs_remove`, `lfs_mkdir`, `LittleFsFileSystem` vietati: nessuno nell'immagine | 231 esclusi, nessuno nell'immagine |
| RAM statica | `__end__` = `0x2004CD5C` (+136 byte: membri della Plus di `Context` e `Firmware`) | invariata (`0x2004A8CC`) |
| Heap SRAM | 176 804 byte (−136) | 186 164 byte |
| Frame di stack | massimo invariato `libs::FolderSource::poll` 2 080 B | invariati (`SystemApp::enter` 1 968 B) |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `4af83ab309147fb88778b67467224563c143c463b39334a57a4110e375f52a54` | `8c4ee7db9f3f81ecaa58f0ad7c77cf08cddb90d4ee8e7a15d207b44eab5b3965` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | **86/86**: 82 suite C++ con **50 525** controlli (nuove: `flash_migration_test` 9 896, `flash_migration_v1221_test` 99, `legacy_readonly_test` 23, `storage_split_test` 130; `architecture_test` 3 667), `mem_pools_smoke`, `python_modules_test`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | **55/55**: 54 suite con **16 998** controlli (`architecture_test` 2 680), `mem_pools_smoke` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 86/86 sul codice finale (dopo E10) | 55/55 sul codice finale |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | sul codice finale (dopo E10): **`fuzz_migration`** 26 471 esecuzioni (314 s), `fuzz_ui` 16 735 (321 s), `fuzz_eactivity` 559 (305 s) e con i soli documenti 6 382 743 (301 s), `fuzz_python` 1 244 871 (306 s), `fuzz_codestore` 241 261 (310 s), `fuzz_dual` 18 672 (313 s); prima di E10, che non li tocca (non usano `writeAtomic` né la migrazione): `fuzz_workspace` 1 859 095 (304 s), `fuzz_typedfile` 87 028 441 (304 s), `fuzz_modes` 2 714 289 (305 s). **Nessun crash, timeout o artefatto**; il primo giro di `fuzz_migration` (29 600 esecuzioni) aveva trovato E10 | — |
| Compatibilità | la flash **reale** della v1.22.1 e il suo record («Archivio file» = Flash interna) si migrano senza perdite (`flash_migration_v1221_test`); il lettore con `LFS_READONLY` legge la stessa flash (`legacy_readonly_test`) | record della v1.22.0 come nella v1.22.1 |
| Simulatore (`tools/sim_compare.py`) | **285 identici**: i 273 precedenti invariati (la 60 dopo lo script reso indipendente dalla scheda), 12 nuovi (284–295) | 273 identici alla v1.22.1 (gli script della v1.22.1 con i simulatori compilati dai due codici) |

## v1.22.1 — branch `claude/picocalc-v1-22-1-integration-vfpept` (PR #6, unita in `main`)

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`; sulla Plus
`-Os` per `FXAI_PLUS_SIZE_SOURCES`, `FXAI_PLUS_UI_SIZE_SOURCES` — **nuovo**:
anche CONVERSION, unità, formati, costanti e Dual Screen — e per l'elenco
**nuovo** `FXAI_PLUS_COLD_SIZE_SOURCES`: editor naturale, cronologia di
Run-Matrix, diagnostica, avvio, Link, archivio dei file, HTTPS, widget,
comandi grafici e controller di Python), nello stesso ambiente della v1.22.0
(Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità: i tre branch mai uniti,
solo sulla Plus ([reports/SVILUPPO_v1.22.1.md](reports/SVILUPPO_v1.22.1.md)).
**Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 957 784 byte, **+13 556
> byte** sulla v1.22.0 **senza funzioni nuove**: il disegno di Graph e Table è
> passato nel modulo condiviso `graph_view.cpp` (lo stesso codice sulle due
> schede, nessuna copia del disegno vecchio). Prove: mappa del linker con 227
> oggetti e simboli esclusi (anche `units`, `unitfmt`, `physconst`,
> `storeGtoT`, `tableKeyGtoT`), nessuno nell'immagine; 55/55 test con le
> attese della v1.22.0; le 245 schermate del simulatore identiche pixel per
> pixel a quelle della v1.22.0. I blocchi a e b avevano lasciato l'immagine
> identica byte per byte alla v1.22.0. Rispetto alla misura dopo il blocco c
> (`8de4711`, `VERSION` 1.22.0) l'immagine finale cambia in 4 byte, la cifra
> della versione.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 518 208 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 916 288 byte) |
| Immagine flash | 3 758 596 byte (`__flash_binary_end` = `0x10395A04`) = 89,6 % della partizione da 4 MB (budget < 90 %: 3 774 873 B, **non alzato**, restano 16 277 B); +25 672 byte rispetto alla v1.22.0: CONVERSION (+94 496 B prima delle riduzioni), catalogo delle costanti (+9 128 B), Graph e Table (+28 964 B prima delle riduzioni), compensati da `-Os` sul codice freddo (−80 156 B) e sul controller di Python e sui comandi grafici (−26 760 B) | **1 957 784 byte** (`0x101DDF98`) = 93 % della partizione da 2 MB, +13 556 B per `graph_view.cpp` condiviso; restano 106 600 B sotto il budget di 2 064 384 B |
| Codice nuovo nell'immagine | `units.cpp`, `unit_formats.cpp`, `conversion_plus_app.cpp`, `physical_constants.cpp`, `graph_view.cpp`, `graph_dual.cpp`; `py::drawReduced` in `python_port.cpp` | `graph_view.cpp` (disegno spostato, nessuna funzione nuova) |
| RAM statica | 315 092 byte fino a `__end__` = `0x2004CCD4` (+264: preferenze di CONVERSION e stato del Dual Screen) | 305 356 byte (`0x2004A8CC`, +120: membri di `GraphApp` usati dal disegno condiviso, in `main::firmware`) |
| Heap SRAM | 176 940 byte (`__end__` → `0x20078000`) | 186 164 byte (−120) |
| Frame di stack (`-fstack-usage`) | massimo invariato `libs::FolderSource::poll` 2 080 B; `GraphApp::openProject` 1 856 B (nel ciclo principale); CONVERSION al massimo `unitfmt::convert` 600 B | massimo invariato `SystemApp::enter` 1 968 B; `GraphApp::openProject` 1 856 B e `newProject` 1 824 B (+120 ciascuno, la copia dello stato di Graph) |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `c3f9f149738645cafa1e3935c24affd108b012dba6cdb633a76438ba125edee6` | `5cfedee5c204ccae92715296ff47a27a3b08aea6284de7a32c15ea0e63b215ee` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 82/82: 77 suite C++ con **39 799** controlli (nuove: `conversion_v114_test` 5 636, `physical_constants_test` 9 688, `graph_v118_test` 514, `table_v118_test` 42, `workspace_v118_test` 35, `workspace_v1221_test` 25), `python_modules_test`, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | 55/55: 53 suite con **16 882** controlli (nuova: `workspace_v1221_test` 5; `architecture_test` 2 606), `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 82/82 sul codice finale | 55/55 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | sul codice finale: `fuzz_conversion` **105 512** esecuzioni (303 s), `fuzz_dual` **15 081** (320 s), `fuzz_workspace` **1 394 930** (306 s), `fuzz_expr` **321 687** (310 s), `fuzz_modes` **1 909 014** (306 s), `fuzz_ui` **12 201** (311 s), `fuzz_pcgraph` **2 552 746** (304 s), `fuzz_eactivity` **5 046** (303 s) e con i soli documenti **3 967 546** (303 s): **nessun crash, nessun timeout, nessun artefatto** | — |
| Compatibilità del record | record reali della v1.22.0 letti e riscritti uguali salvo la firma; ritorno alla v1.22.0 vera senza perdere le sezioni `0x0104`, `0x0106`, `0x0113` (`workspace_v1221_test`) | record reale della v1.22.0 (v11) letto e riscritto uguale |
| Simulatore (`tools/sim_compare.py`) | 273 identici: 245 precedenti invariati, 28 nuovi (256–283) | 245 identici alla v1.22.0 (stessi script, codice della v1.22.0 contro la v1.22.1) |

## v1.22.0


Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`; sulla Plus
`-Os` per il codice di Program fuori dal ciclo della macchina,
`FXAI_PLUS_SIZE_SOURCES`, e per i controller d'interfaccia,
`FXAI_PLUS_UI_SIZE_SOURCES`, **nuovo**: anche Run-Matrix, Graph, 3D Graph,
Equation, editor delle matrici, Link, Financial, Picture Plot, Distribution,
Dyna, Recursion, Spreadsheet, Conic, Symbols e i file di Geometry; printf
della newlib sulla Plus), nello stesso ambiente della v1.21.0 (Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1). Novità: Python alla parità del capitolo 17 sulla
Plus ([reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md)). **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte, confrontato
> byte per byte con la v1.21.0 compilata nello stesso ambiente: 5 byte
> diversi, la cifra della stringa della versione in quattro punti
> («1.21.0» → «1.22.0») e una cifra della data di compilazione; stesse
> modalità, stessa RAM statica; mappa del linker: 217 oggetti e simboli
> esclusi, nessuno nell'immagine.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 466 496 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 3 732 924 byte (`__flash_binary_end` = `0x1038F5BC`) = 89,0 % della partizione da 4 MB (budget < 90 %: 3 774 873 B, restano 41 949 B); −34 636 byte rispetto alla v1.21.0: controller d'interfaccia a `-Os` (−130 040 B), MicroPython a livello EXTRA_FEATURES con complessi, `collections`, `random` e import dei file (+19 920 B), Python nuovo (232 118 B in tutto: MicroPython 131 925, colla in C 3 611, sessione 13 590, import 7 960, turtle e matplotl come testo 28 091, controller 46 941) | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB, identica alla v1.21.0 salvo versione e data; restano 120 156 B sotto il budget di 2 064 384 B |
| Codice nuovo nell'immagine | `python_files.cpp`, `python_modules.cpp`, `pcevex.c`, `modrandom.c`; `python_port.cpp` e `python_app.cpp` riscritti; `code_store` (nomi di Python, S17) | nessuno |
| RAM statica | 314 828 byte fino a `__end__` = `0x2004CBCC` (+340: stato della SHELL e della tela, sezione `0x0114` v2) | 305 236 byte (`0x2004A854`, invariata) |
| Heap SRAM | 177 204 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| Frame di stack (`-fstack-usage`) | massimo invariato `libs::FolderSource::poll` 2 080 B; Python: `categories()` 1 616 B (nel ciclo principale), `PlotCanvas::drawString` 648 B sulla pila da 24 KB della coroutine di MicroPython | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `5c0f30413b45e31bb45f52f273eac1b00404c2d7aaa411f99168db4a6762de08` | `90034bfe2c53e30fb59a069d8c969b471fd2d44311c6f72b84bd7c7cb7d048f9` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 76/76: 71 suite C++ con **23 374** controlli (nuove: `python_test`, `python_flow_test`), `python_modules_test`, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | 54/54: 52 suite con **16 796** controlli (solo `architecture_test` cambia: 2 536), `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 76/76 sul codice finale | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | sul codice finale: `fuzz_python` 822 233 esecuzioni (308 s), `fuzz_codestore` 122 391 (318 s), `fuzz_modes` 596 731 (307 s), `fuzz_ui` 7 527 (317 s): nessun crash né artefatto; i giri precedenti hanno trovato F14 e F16 ([SVILUPPO §6](reports/SVILUPPO_v1.22.0.md)) | — |
| Prove differenziali | corpus Python di 6 programmi e 30 sequenze della tartaruga identici a CPython 3.13; i 84 programmi di Program invariati | — |
| Simulatore (`tools/sim_compare.py`) | 245 identici: 231 precedenti invariati, 3 rigenerati per cambiamenti voluti (146, 147, 172), 11 nuovi (245–255) | — |

## v1.21.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`; sulla Plus
`-Os` per il codice di Program fuori dal ciclo della macchina,
`FXAI_PLUS_SIZE_SOURCES`, e **nuovo** per i controller di Statistics,
Geometry e Table, `FXAI_PLUS_UI_SIZE_SOURCES`; **nuovo** sulla Plus il printf
della newlib, `pico_set_printf_implementation(compiler)`), nello stesso
ambiente della v1.20.0 (Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità:
Java in Program e il capitolo 8 completo sulla Plus
([reports/SVILUPPO_v1.21.0.md](reports/SVILUPPO_v1.21.0.md)). **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte, confrontato
> byte per byte con la v1.20.0 compilata nello stesso ambiente: 5 byte
> diversi, la cifra della stringa della versione in quattro punti
> («1.20.0» → «1.21.0») e una cifra della data di compilazione; stesse
> modalità, stessa RAM statica.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 536 128 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 3 767 560 byte (`__flash_binary_end` = `0x10397D08`) = 89,8 % della partizione da 4 MB (budget < 90 %: 3 774 873 B, restano 7 313 B); +127 936 byte rispetto alla v1.20.0 (codice di Program 1 124 672 B: interprete con le librerie native dei quattro linguaggi e `fx` 949 276 B, di cui Java 262 731 B; archivio, librerie e HTTPS 103 098 B; controller 72 298 B). La prima immagine completa della v1.21.0 era di 3 929 832 B (93,7 %): `Double.toString` senza `std::to_chars` (−131 KB) e i controller di Statistics, Geometry e Table a `-Os` (−53 KB); il printf della newlib costa circa 10 KB | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB, identica alla v1.20.0 salvo versione e data; restano 120 156 B sotto il budget di 2 064 384 B |
| Codice nuovo nell'immagine | front-end e libreria di Java (`program_parse_java`, `program_compile_java`, `program_lib_java`, `program_lib_java_util`, `program_regex`, `program_fdlibm`), voci del capitolo 8 in `program_app` e `code_store` (28 modelli), printf della newlib | nessuno (mappa: oggetti e simboli esclusi come nella v1.20.0, nessuno nell'immagine) |
| RAM statica | 314 488 byte fino a `__end__` = `0x2004CA78` (+952: stato delle classi di Java e record `0x010A` v3) | 305 236 byte (`0x2004A854`, invariata) |
| Heap SRAM | 177 544 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| Frame di stack (`-fstack-usage`) | massimo invariato `libs::FolderSource::poll` 2 080 B; `prog::compile` 1 840 B (+464, progetti con i pacchetti; nel ciclo principale, pila di 32 KB), `jv::format` 448 B; il codice dei programmi gira nella coroutine da 48 KB | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `7484f53640f79244515bd8c56d645b4efe4cb9ca0a39b363f22c66bb89074864` | `dfda7dc5eb1541ab519893e4dea7deab321f76084c74b4aec2d428b26e29fc5f` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 73/73: 69 suite C++ con **23 120** controlli (nuova: `program_java_ref_test`), `mem_pools_smoke`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | 54/54: 52 suite con **16 782** controlli (solo `architecture_test` cambia: 2 522), `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 73/73 (sul codice finale; il primo giro ha trovato F23) | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovo: `fuzz_java` 456 366 esecuzioni (312 s, sul codice finale); toccati: `fuzz_c` 310 013 (318 s), `fuzz_cpp` 218 727 (329 s), `fuzz_cs` 308 757 (326 s), `fuzz_program` 760 511 (317 s), `fuzz_modes` 708 455 (333 s), `fuzz_ui` 7 994 (311 s), `fuzz_codestore` 130 643 (312 s): nessun crash né artefatto. Il cancello ha trovato F23 con UBSan e F24 con il corpus ([SVILUPPO §6](reports/SVILUPPO_v1.21.0.md)) | — |
| Corpus differenziale | 84 programmi (C 12, C++ 25, C# 14, Java 33) identici a gcc, g++, Mono e javac/java 21, anche il codice d'uscita | — |
| Simulatore (`tools/sim_compare.py`) | 234 identici: 207 precedenti invariati, 6 rigenerati per cambiamenti voluti (128, 172, 212, 213, 216, 223), 21 nuovi (224–244) | — |

## v1.20.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`; **nuovo**:
sulla Plus `-Os` per il codice di Program fuori dal ciclo della macchina,
`FXAI_PLUS_SIZE_SOURCES`), nello stesso ambiente della v1.19.0 (Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità: Program sulla microSD con C, C++,
C# e il gestore delle librerie sulla Plus
([reports/SVILUPPO_v1.20.0.md](reports/SVILUPPO_v1.20.0.md)). **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte, confrontato
> byte per byte con la v1.19.0 compilata nello stesso ambiente: 9 byte diversi,
> le due cifre della stringa della versione in quattro punti («1.19.0» →
> «1.20.0») e la data di compilazione; stesse modalità, stessa RAM statica.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (7 280 128 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 3 639 624 byte (`__flash_binary_end` = `0x10378948`) = 87 % della partizione da 4 MB (budget < 90 %: 3 774 873 B, restano 135 249 B); +656 064 byte rispetto alla v1.19.0 (codice di Program 844 632 B: interprete con le librerie native e `fx` 699 134 B, archivio e librerie con `fetch_pico` per l'HTTPS 90 525 B, controller 54 973 B; al posto del nucleo e della modalità della v1.17.0). Senza `-Os` sul codice di Program l'immagine era di 3 965 572 B (94 %, oltre il budget) | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB, identica alla v1.19.0 salvo versione e data; restano 120 156 B sotto il budget di 2 064 384 B |
| Codice nuovo nell'immagine | `program_*` (lexer, parser, compilatore, macchina, heap, formati, librerie native C/C++/C#, `fx`), `code_store`, `lib_manager`, `lib_fetch`, `json_lite`, `sha256`, `coroutine` (estratta da Python), `fetch_pico`; `program_app` riscritto | nessuno (mappa: **208** oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 313 536 byte fino a `__end__` = `0x2004C8C0` (+800) | 305 236 byte (`0x2004A854`, invariata) |
| Heap SRAM | 177 984 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| Frame di stack (`-fstack-usage`) | nuovo massimo `libs::FolderSource::poll` 2 080 B (copia a blocchi dalla cartella `LIB/IMPORT`, nel ciclo principale; pila di 32 KB); `prog::compile` 1 376 B, `Compiler::assignImpl` 856 B, `formatPrintf` 680 B; il codice dei programmi gira nella coroutine da 48 KB | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `9f87858e3fdbed61b5e64c8d58cdaa3f41ad76fc5cb4096e2d884747c7ce8db5` | `8bff26623de208fb7c790c5ba64cc70d60df99f9b619cce99636397f9c92758d` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 72/72: 68 suite C++ con **22 482** controlli, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test`, `libraries_index_test` | 54/54: 52 suite con **16 722** controlli (solo `architecture_test` cambia: 2 462), `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 72/72 | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovi: `fuzz_c` 346 445 esecuzioni (314 s), `fuzz_cpp` 275 720 (322 s), `fuzz_cs` 366 416 (318 s), `fuzz_libjson` 6 771 667 (303 s), `fuzz_http` 4 499 522 (303 s), `fuzz_codestore` 139 861 (311 s); toccati: `fuzz_program` 848 339 (313 s), `fuzz_modes` 1 089 642 (306 s), `fuzz_ui` 6 606 (315 s): nessun crash né artefatto sul codice finale. Durante lo sviluppo i fuzzer hanno trovato F4, F8–F11, F19 e F21 ([SVILUPPO §6](reports/SVILUPPO_v1.20.0.md)) | — |
| Simulatore (`tools/sim_compare.py`) | 213 identici: 190 precedenti invariati, 2 rigenerati per cambiamenti voluti (141, 142), 21 nuovi (203–223) | — |

## v1.19.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`), nello stesso
ambiente della v1.18.0 (Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità:
Geometry alla parità con il capitolo 14 sulla Plus
([reports/SVILUPPO_v1.19.0.md](reports/SVILUPPO_v1.19.0.md)). **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte, confrontato
> byte per byte con la v1.18.0 compilata nello stesso ambiente: 4 byte diversi,
> tutti la cifra della stringa della versione; stesse modalità, stessa RAM statica.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (5 967 872 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 2 983 560 byte (`__flash_binary_end` = `0x102D8688`) = 71 % della partizione da 4 MB (budget < 90 %: 3 774 873 B); +176 344 byte rispetto alla v1.18.0: i sette moduli di Geometry 206 919 B, meno la Geometry della v1.17.0 (29 228 B) | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB; invariato |
| Codice nuovo nell'immagine | `geometry` (cinque file del nucleo), `geometry_app`, `geometry_view`; registro | nessuno (mappa: **185** oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 312 736 byte fino a `__end__` = `0x2004C5A0` (+128) | 305 236 byte (`0x2004A854`, invariata) |
| Heap SRAM | 178 784 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: `geo::transform` 784 B, `openSetup` 784 B, `geo::addSpec` 704 B, `GeometryApp::key` 584 B | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `7531c083d9a48b3e20c82570b9b7c066507c0f9fa84da4d82ec8c70cb7113ced` | `0548b1f031c4d2dada1e967d06ffbabe7fa7a75fdc5ba30deb0122e925eab53a` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 64/64: 61 suite C++ con **20 594** controlli, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test` | 54/54: 52 suite con **16 378** controlli, `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 64/64 | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovo: `fuzz_geometry` 82 133 esecuzioni; toccati: `fuzz_modes` 4 449 143, `fuzz_workspace` 1 670 584, `fuzz_ui` 10 634, `fuzz_eactivity` 1 108 con il controller e 6 249 384 sui soli documenti: nessun crash sul codice finale (due errori trovati da `fuzz_geometry` durante lo sviluppo e corretti) | — |
| Simulatore (`tools/sim_compare.py`) | 192 identici: 162 precedenti invariati, 2 rigenerati per cambiamenti voluti (144, 172), 28 nuovi (175–202) | — |

## v1.18.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`), nello stesso
ambiente della v1.17.0 (Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità:
Statistics alla parità con il capitolo 6 e Distribution Base sulla Plus
([reports/SVILUPPO_v1.18.0.md](reports/SVILUPPO_v1.18.0.md)). **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte, identico
> alla v1.17.0 salvo la stringa della versione e la data di compilazione
> (confronto byte per byte); stesse modalità, stessa RAM statica.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (5 615 104 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 2 807 216 byte (`__flash_binary_end` = `0x102AD5B0`) = 66 % della partizione da 4 MB (budget < 90 %: 3 774 873 B); +181 744 byte rispetto alla v1.17.0: controller di Statistics 108 340 B, nucleo 77 662 B, distribuzioni 15 316 B, Distribution 25 345 B, meno il controller della v1.16.0 | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB; invariato |
| Codice nuovo nell'immagine | `stat_engine`, `dist_core`, `statistics_plus_app`, `stat_plot`, `distribution`, `distribution_app`; blocchi `#if` in expression, calc_library, run_matrix_app, workspace, launcher, widgets, font_renderer | nessuno (mappa: **179** oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 312 608 byte fino a `__end__` = `0x2004C520` (+1 896) | 305 236 byte (`0x2004A854`, invariata) |
| Heap SRAM | 178 912 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: `stats::decode` 1 792 B, `stats::reset` 1 640 B, `drawRegression` 976 B, `StatisticsApp::key` 880 B | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `2a9990e3063659878abc8581be688c63b1660b1fa92246bb018221de97433f88` | `c56b8f66e58bc087b0563241e1476948ba0b4de27ff245be302a72c87a98a443` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 62/62: 59 suite C++ con **20 063** controlli, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test` | 54/54: 52 suite con **16 343** controlli, `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 62/62 | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Riferimenti numerici (`tools/stat_reference.py --check`) | 483 valori di scipy/numpy/statsmodels identici | — |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovo: `fuzz_stats` 1 378 441 esecuzioni; toccati: `fuzz_modes` 1 479 362, `fuzz_ui` 16 122, `fuzz_workspace` 2 262 380, `fuzz_expr` 680 923, `fuzz_eactivity` 979 con il controller e 9 130 371 sui soli documenti: nessun crash sul codice finale (tre errori trovati durante lo sviluppo e corretti) | — |
| Simulatore (`tools/sim_compare.py`) | 164 identici: 134 precedenti invariati, 3 rigenerati per cambiamenti voluti (52, 53, 84), 27 nuovi (148–174) | — |

## v1.17.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`), nello stesso
ambiente della v1.16.0 (Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità:
stato Base e dieci modalità Base sulla Plus, record v12, MicroPython
([reports/SVILUPPO_v1.17.0.md](reports/SVILUPPO_v1.17.0.md)). `picotool info
-a`: «PicoCalc FX-CG50 AI», versione `1.17.0 (pico_plus_2w)` / `1.17.0
(pico2w)`, SDK 2.2.0. **Nessuna prova su hardware.**

> **Raspberry Pi Pico 2 W congelato alla v1.16.0**: 1 944 228 byte (+16 B, la
> sola correzione condivisa di Conversion e la stringa di versione); stesse
> modalità, stessa RAM statica, budget 2 064 384 B.

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (5 251 584 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 2 625 472 byte (`__flash_binary_end` = `0x10280FC0`) = 62 % della partizione da 4 MB (budget < 90 %: 3 774 873 B); +527 924 byte rispetto alla v1.16.0: le dieci modalità Base (398 884 B, di cui Python e MicroPython 135 631 B) e l'interprete F9 ora collegato (105 270 B) | **1 944 228 byte** (`0x101DAAA4`) = 92 % della partizione da 2 MB; +16 byte |
| Codice nuovo nell'immagine | nuclei e controller di Spreadsheet, Dyna Graph, Recursion, Conic Graphs, Financial, Program, Link, Geometry, Picture Plot, Python; MicroPython v1.24.1; record v12; `TypedFileMenu`; porta USB seriale | nessuno (mappa: **169** oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 310 712 byte fino a `__end__` = `0x2004BDB8` (+1 548); 312 760 byte con la sezione `.heap` minima | 305 236 byte (`0x2004A854`, invariata); 307 284 byte con `.heap` |
| Heap SRAM | 180 808 byte (`__end__` → `0x20078000`) | 186 284 byte (invariato) |
| PSRAM | 8 MB come pool TLSF separato; Python vi prende 512 KB per l'heap di MicroPython solo mentre la modalità è aperta | — |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: `fillPage` di Financial 976 B, `DynaGraphApp::key` 808 B, `fillSet` di Recursion 664 B; MicroPython sulla pila della coroutine (24 KB): `pc_input` 264 B, `mp_execute_bytecode` 128 B per livello | invariati |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `b06018ccac8eaffbdbe79605c754748e36d27441b3626f784491009ee2df06ca` | `3047191f8b481ad4578a26a955e0c90ce5a5dbd5f2d3b45ef324a13dc720de15` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 61/61: 58 suite C++ con **18 623** controlli, `mem_pools_smoke`, `sd_interop_test`, `link_tool_test` | 54/54: 52 suite con **16 297** controlli, `mem_pools_smoke`, `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 61/61 | 54/54 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | nuovi: `fuzz_sheet` 551 536 esecuzioni, `fuzz_link` 3 543 604, `fuzz_modes` 2 457 080, `fuzz_python` 5 615 993; toccati: `fuzz_workspace` 2 370 949, `fuzz_ui` 16 191 (sul codice finale dei controller), `fuzz_typedfile` 118 272 391, `fuzz_eactivity` 3 024 con il controller e 13 830 763 sui soli documenti; ognuno ≥ 300 s: nessun crash né artefatto sul codice finale (durante lo sviluppo `fuzz_modes` aveva trovato i NaN in Financial) | — |
| Simulatore (`tools/sim_compare.py`) | 137 identici: 113 precedenti invariati, 4 rigenerati per cambiamenti voluti (19, 105, 106, 115), 20 nuovi (128–147) | — |

## v1.16.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`;
sul Pico 2 W `-Os` per i sorgenti di `FXAI_PICO2W_SIZE_SOURCES`), nello stesso
ambiente della v1.15.0 (Pico SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità:
eActivity su entrambe le schede
([reports/SVILUPPO_v1.16.0.md](reports/SVILUPPO_v1.16.0.md)). **Nessuna prova
su hardware.**

> **Dimensione finale del Raspberry Pi Pico 2 W (congelato alla v1.16.0):
> 1 944 212 byte** (budget 2 064 384 B; restano 120 172 B solo per correzioni
> di errori condivise).

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (4 195 840 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 889 152 byte) |
| Immagine flash | 2 097 548 byte (`__flash_binary_end` = `0x1020018C`) = 50 % della partizione da 4 MB (budget < 90 %: 3 774 873 B); +118 708 byte rispetto alla v1.15.0 (eActivity, parti del workspace, servizi ora collegati: editor di testo, guscio) | **1 944 212 byte** (`0x101DAA94`) = 92 % della partizione da 2 MB; **−25 596 byte** rispetto alla v1.15.0 nonostante eActivity, grazie a `-Os` su eActivity, record del workspace, file, impostazioni e relay AI |
| Codice nuovo nell'immagine | `eactivity.cpp` + `eactivity_app.cpp`, codifica per parti, sezione `0x0102`, sessione da striscia, editor di testo (memo), immagini nelle righe | gli stessi; `graph2d`, `binding`, `program_*` **non compilati** (mappa: 18 oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 309 164 byte fino a `__end__` = `0x2004B7AC` (+100); 311 212 byte con la sezione `.heap` minima | 305 236 byte (`0x2004A854`, +96); 307 284 byte con `.heap` |
| Heap SRAM | 182 356 byte (`__end__` → `0x20078000`) | 186 284 byte |
| PSRAM | 8 MB come pool TLSF separato | — |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: `decodePart` 1 080 B, `EActivityApp::docAction` 360 B, `eact::encode` 320 B, `execute` 288 B; nessuna ricorsione nuova | massimo `SystemApp::enter` 1 968 B (`-Os`), `decodePart` 1 048 B, `docAction` 360 B |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `4e3602db9adbab14b2126f232ddcf9d429d9ea41dd6a15b4972f53156b3384b9` | `f41d66441988a55cdad3938702a5adeac7d83ba4fcf8931796d2a76a6c8785a9` |

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 56/56: 54 suite C++ con **14 658** controlli, `mem_pools_smoke` (333 435), `sd_interop_test` | 53/53: 51 suite con **14 563** controlli, `mem_pools_smoke` (333 465), `sd_interop_test` |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 56/56 | 53/53 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (≥ 300 s per harness nuovo o toccato) | `fuzz_eactivity` 988 esecuzioni con il controller (firmware riavviato a ogni input) e 8 716 498 sui soli documenti (`FXAI_FUZZ_EACT_DOCS=1`), `fuzz_ui` 10 826, `fuzz_workspace` 2 208 879, ognuno ≥ 300 s: nessun crash né artefatto sul codice finale (prima della correzione la modalità documenti aveva trovato le righe con un a capo) | — |
| Simulatore (`tools/sim_compare.py`) | 97 schermate identiche agli screenshot pubblicati, 20 nuove (108–127) | — |

## v1.15.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, nello stesso ambiente della v1.14.0 (Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1). Novità: fondamenta comuni F1–F9
([reports/SVILUPPO_v1.15.0.md](reports/SVILUPPO_v1.15.0.md)); dalla v1.15.0 il
controllo dopo il link è **bloccante** (partizione, margine della scheda,
oggetti e simboli delle modalità/servizi esclusi nella mappa del linker).
**Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 958 272 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 940 352 byte) |
| Immagine flash | 1 978 840 byte (`__flash_binary_end` = `0x101E31D8`) = 47 % della partizione da 4 MB (budget < 90 %: 3 774 873 B); +30 816 byte rispetto alla v1.14.0 | **1 969 808 byte** (`0x101E0E90`) = 93 % della partizione da 2 MB; **budget ≤ 2 064 384 B** (margine di 32 KiB): restano 94 576 B per la v1.16.0; +30 628 byte |
| Codice nuovo nell'immagine | registro risolto, record v11, file tipizzati, `FileDialog` unico e MEMORY › FILES, guscio (TABLE), runner (3D), celle e nomi legati nel lexer; `graph2d`, `binding` e `program_*` compilati ma scartati dal linker finché nessuna modalità li usa | gli stessi; `graph2d`, `binding`, `program_*` **non compilati** (mappa: 18 oggetti/simboli esclusi, nessuno nell'immagine) |
| RAM statica | 309 064 byte fino a `__end__` = `0x2004B748` (+40); 311 112 byte contando la sezione `.heap` minima (valore del controllo dopo il link) | 305 140 byte (`0x2004A7F4`, +40); 307 188 byte con `.heap` |
| Heap SRAM | 182 456 byte (`__end__` → `0x20078000`) | 186 380 byte |
| PSRAM | 8 MB come pool TLSF separato | — |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: analizzatore dei programmi ≤ 304 B per livello con al più 48 livelli (≈ 19 KB nel caso peggiore, poi «Stack ERROR»), macchina non ricorsiva (`printf` 800 B, `step` 448 B) | come la Plus (senza l'interprete) |
| Warning | **nessuno** del compilatore | nessuno |
| SHA-256 dell'UF2 locale | `8a275975a47d97e0fd4a43f6b8b6e3275e364f5b365a5f4871d9e771a18c84f0` | `d99d412effadb5251cb3ebccf3c66378fdc7ad0fbc717eb7dd8848e6081023a2` |

Controlli del build provati sul PC (HW-200/HW-201): un margine di 200 000 B sul
Pico 2 W fa fallire il build («leaves less than 200000 B…»); una mappa con
`src/graph2d.cpp.o` fa fallire il controllo («excluded mode/service found in
the image»); `-DFXAI_SERVICE_GRAPH2D=ON` sul Pico 2 W è rifiutato dalla
configurazione.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 55/55: 53 suite C++ con **14 304** controlli, `mem_pools_smoke`, `sd_interop_test` | 52/52: 50 suite con **14 209** controlli |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 55/55 | 52/52 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (`tools/fuzz`, ≥ 300 s per harness nuovo o toccato) | `fuzz_workspace` 2 284 459, `fuzz_expr` 683 978, `fuzz_ui` 11 912, `fuzz_typedfile` 62 249 374, `fuzz_texteditor` 2 555 841, `fuzz_program` 2 532 316 esecuzioni: nessun crash | — |
| Simulatore (`tools/sim_compare.py`) | 94 schermate identiche agli screenshot pubblicati, 3 nuove (105–107) | — |

## v1.14.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, nello stesso ambiente delle versioni precedenti (Pico
SDK 2.2.0, `gcc-arm-none-eabi` 13.2.1). Novità: 3D Graph completo
([reports/SVILUPPO_v1.14.0.md](reports/SVILUPPO_v1.14.0.md)). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 896 832 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 878 912 byte) |
| Immagine flash | 1 948 024 byte (`__flash_binary_end` = `0x101DB978`) = 46 % della partizione firmware da 4 MB; +99 256 byte rispetto alla v1.13.1 (modello e disegno del 3D, controller, schermate) | 1 939 180 byte (`0x101D96EC`) = 92 % della partizione da 2 MB; +99 240 byte |
| RAM statica | 309 024 byte fino a `__end__` = `0x2004B720` (+1 728 byte: stato del controller del 3D) | 305 100 byte (`0x2004A7CC`, +1 728 byte) |
| Heap SRAM | 182 496 byte (`__end__` → `0x20078000`) | 186 420 byte |
| PSRAM | 8 MB come pool TLSF separato: anche reticoli, z-buffer (180 KB) e immagine della scena (180 KB) del 3D Graph | — |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 2 016 B; codice nuovo: `g3d::render` 1 800 B (poligoni tagliati di al più 12 punti), `Graph3DApp::loadWindowForm` 1 136 B, `drawList` 856 B, `drawPlot` 736 B; `readLegacyGraph3D` e `Workspace::resetAll` riportati sotto i 1 712 B azzerando lo stato 3D sul posto | come la Plus |
| Warning | **nessuno** del compilatore (resta l'avviso di CMake dell'SDK sulla ricerca di picotool) | nessuno |
| SHA-256 dell'UF2 locale | `68355c8be8e3e0969275a5d1598d61f7dafbbac2701c57963ddaebf68cc2efe2` | `ab2f3be0d44e7b8ef74f466159cbbbb133e58632fcba0ce7c524f442bc05269a` |

Gli UF2 allegati alla GitHub Release sono compilati dal workflow sul commit
pubblicato e verificati con `sha256sum -c SHA256SUMS`; i loro hash possono
differire da quelli locali.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 47/47: 45 suite C++ con **13 111** controlli (+541 di `graph3d_v114_test`), `mem_pools_smoke` (≈ 333 000 verifiche) e `sd_interop_test` (41) | 47/47: **13 105** controlli + ≈ 333 000 + 41 |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 47/47 | 47/47 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Fuzzing (`tools/fuzz`) | `fuzz_graph3d` ≈ 870 000 esecuzioni (un errore trovato e corretto: NaN convertito in `int` con coordinate enormi), `fuzz_workspace` 7,1 milioni con i record v10: nessun crash sul codice finale | — |
| Simulatore | `tests/sim/graph3d.txt` e `tests/sim/graph3d_v114.txt`: 21 schermate identiche agli screenshot pubblicati (40–43, 88–104) | — |

## v1.13.1

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, nello stesso ambiente della v1.13.0 (Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1). Solo correzioni ([reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md)).
**Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 698 176 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 680 768 byte) |
| Immagine flash | 1 848 768 byte (`__flash_binary_end` = `0x101C35C0`) = 44 % della partizione firmware da 4 MB; +7 160 byte rispetto alla v1.13.0 (controlli e calcoli corretti) | 1 839 940 byte (`0x101C1344`) = 88 % della partizione da 2 MB; +7 168 byte |
| RAM statica | 307 296 byte fino a `__end__` = `0x2004B060` (invariata) | 303 372 byte (`0x2004A10C`, invariata) |
| Frame di stack (`-fstack-usage`) | massimo `SystemApp::enter` 2 016 B; valutatore ricorsivo ≤ 328 B per livello (budget 16 KB, profondità 32); unico frame dinamico in `std::to_string` (limitato) | come la Plus |
| Warning | **nessuno** del compilatore (resta l'avviso di CMake dell'SDK sulla ricerca di picotool) | nessuno |
| SHA-256 dell'UF2 locale | `c9ab78b2044e294924252e87e421b7099e91b6893223e695674fb0373089d7e1` | `33e4dada2cb9299c4ffa761d37a1a9211748a45fae3179351d9ac37fa1ed3853` |

Gli UF2 allegati alla GitHub Release sono compilati dal workflow sul commit
pubblicato e verificati con `sha256sum -c SHA256SUMS`; i loro hash possono
differire da quelli locali.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 46/46: 44 suite C++ con **12 223** controlli (+142 di `fixes_v1131_test`), `mem_pools_smoke` (≈ 333 000 verifiche) e `sd_interop_test` (41) | 46/46: **12 217** controlli + ≈ 333 000 + 41 |
| AddressSanitizer + UBSan bloccante (`--sanitize`) | 46/46 | 46/46 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Analisi statica | cppcheck, GCC con warning extra, clang-tidy: nessun errore reale (dettaglio in [reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md#verifiche-senza-errori)) | stesso codice |
| Fuzzing (`tools/fuzz`) | parser, workspace, CSV, `.pcgraph`, EQUATION, tasti: nessun crash dopo le correzioni; un timeout del SOLVER di EQUATION con SolveN nell'equazione (A6, aperto) | — |
| Simulatore | 7 script, 77 schermate identiche agli screenshot pubblicati (script aggiornati all'ordine di OPTN; 17, 18, 51, 55, 60 rigenerati) | — |

## v1.13.0

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`)
sul codice unito con la v1.12.0 (EQUATION), una cartella per scheda, nello
stesso ambiente delle versioni precedenti (Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 683 840 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 666 432 byte) |
| Immagine flash | 1 841 608 byte (`__flash_binary_end` = `0x101C19C8`) = 44 % della partizione firmware da 4 MB; +161 920 byte rispetto alla v1.12.0 (libreria CALC/STAT/TVM/CONVERT, menu, CATALOG, comandi grafici) | 1 832 772 byte (`0x101BF744`) = 87 % della partizione da 2 MB; +161 856 byte |
| Resto della flash | invariato (diagnostica, LittleFS ≈ 11 MB anche per CSV, Pict e Capture, BTstack, workspace 2 × 512 KB) | invariato (LittleFS ≈ 1,9 MB, workspace 128 KB) |
| RAM statica | 307 296 byte fino a `__end__` = `0x2004B060` (+5 048 byte rispetto alla v1.12.0: glifi nuovi, tabelle dei nomi e del CATALOG, stato dei menu) | 303 372 byte (`0x2004A10C`, +5 048 byte) |
| Heap SRAM | 184 224 byte (`__end__` → `0x20078000`) | 188 148 byte |
| PSRAM | 8 MB come pool TLSF separato (liste di tutti i List File, matrici con le forme esatte, catture, coefficienti di EQUATION) | — |
| Stack | core 0: 32 KB con guardia MSPLIM; core 1: 4 KB in SCRATCH_X (invariati) | uguale |
| Frame di stack (`-fstack-usage`) | massimo `SystemApp::enter` 2 016 B (due voci nuove del SET UP; non è sul percorso di una ricorsione), poi `diag::testMemory` e `GraphApp::openProject` 1 712 B; codice nuovo: `evaluateStatement` 800 B, `evaluateEntry` 488 B, `RunMatrixApp::runAction` 480 B, comandi grafici al massimo 400 B, `CollEval::solveN` 392 B, `Workspace::special` 176 B (il motore dei grafici di DrawFTG e TABLE Result è sullo heap); la ricorsione del valutatore resta sotto il budget di 16 KB | uguale |
| Warning | **nessuno** del compilatore (0 righe `warning:`; resta l'avviso di CMake dell'SDK sulla ricerca di picotool, come nelle versioni precedenti) | nessuno |
| SHA-256 dell'UF2 locale | `f4eb56b52055cb3ee5ee605227ce31dfba3455991296bb1f8a5d0459b3eae61e` | `82b40c2acfe67eca7a64e1fa2455f18d486cdea61b582dc90f9dbeeb217b0deb` |

Gli UF2 allegati alla GitHub Release sono compilati dal workflow
`.github/workflows/release.yml` sul commit pubblicato e verificati con
`sha256sum -c SHA256SUMS`; i loro hash possono differire da quelli locali.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 45/45: 43 suite C++ con **12 081** controlli, `mem_pools_smoke` (≈ 333 000 verifiche) e `sd_interop_test` (41) | 45/45: **12 075** controlli + ≈ 334 000 + 41 |
| AddressSanitizer + UBSan (`--sanitize`) | 45/45 | 45/45 |
| ThreadSanitizer (`--tsan`, allocatore su due thread) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Simulatore | screenshot 77–87 nuovi (`tests/sim/run_matrix_v112.txt`), compressi senza perdita; lo script di EQUATION della v1.12.0 (`tests/sim/equation.txt`, adattato al VARS della v1.13.0) ridà gli screenshot 08 e 62–76 identici pixel per pixel | |

Suite della v1.13.0: `calc_v112_test` (207 controlli), `run_matrix_v112_test`
(152, con le migrazioni v7→v9 e v8→v9), `graph_cmd_v112_test` (56),
`editor_v112_test` (488); `architecture_test` 1 320. Il dispositivo non è
stato usato.

## v1.12.0 — EQUATION (tag `v1.12.0`, commit `51691de`)

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, stesso ambiente della v1.11.0 (Pico SDK 2.2.0,
`gcc-arm-none-eabi` 13.2.1). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 360 256 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 342 848 byte) |
| Versione nel binario | `1.12.0 (pico_plus_2w)` (`picotool` non installato in questo ambiente; lo verifica il workflow) | `1.12.0 (pico2w)` |
| Immagine flash | 1 679 688 byte (`__flash_binary_end` = `0x1019A148`) = 40 % della partizione da 4 MB; +84 732 byte rispetto alla v1.11.0 | 1 670 916 byte (`0x10197F04`) = 79 % della partizione da 2 MB; +84 748 byte |
| Resto della flash | invariato | invariato |
| RAM statica | 302 248 byte (−308: la vecchia griglia di EQUATION non c'è più) | 298 324 byte (−308) |
| Heap SRAM | 191 320 byte (`__end__` = `0x200494A8` → `0x20078000`) | 195 244 byte |
| PSRAM | 8 MB come pool TLSF separato (anche i coefficienti di EQUATION, ≈ 7,6 KB) | — |
| Frame di stack (`-fstack-usage`) | massimo invariato `SystemApp::enter` 1 840 B; codice nuovo: forma esatta dei complessi 784 B (tabelle sull'heap), `solveSimultaneous` 776 B, `solvePolynomial` 760 B, `numericPolynomial` 712 B, `EquationApp::solve` 552 B; nessuna ricorsione nuova | uguale |
| Warning | **nessuno** (0 righe `warning:`) | nessuno |
| SHA-256 dell'UF2 locale | `6f28c35d3744fc1d6b61a3634bf2308c5e0cf9bc055043b1a208bae8a48d1125` | `67fee0302167ee2d1fe98bfcd0fc661cc2d371966d5fa8ff4d4bd6fb608a1590` |

Gli UF2 della release sono compilati dal workflow sul commit pubblicato e
possono avere hash diversi da quelli locali.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 41/41: 39 suite C++ con **10 316** controlli, `mem_pools_smoke` (≈ 333 000) e `sd_interop_test` (41) | 41/41: **10 310** controlli + ≈ 334 000 + 41 |
| AddressSanitizer + UBSan (`--sanitize`) | 41/41 | 41/41 |
| ThreadSanitizer (`--tsan`) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |

## v1.11.0 — tag `v1.11.0`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, nello stesso ambiente della v1.9.0/v1.10.0 (Pico SDK
2.2.0, `gcc-arm-none-eabi` 13.2.1). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 190 784 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 172 864 byte) |
| `picotool info` | "PicoCalc FX-CG50 AI", versione `1.11.0 (pico_plus_2w)`, binary end `0x1018564C` | "PicoCalc FX-CG50 AI", versione `1.11.0 (pico2w)`, binary end `0x101833F8` |
| Immagine flash | 1 594 956 byte (`__flash_binary_end` = `0x1018564C`) = 38 % della partizione firmware da 4 MB; +79 684 byte rispetto alla v1.10.0 | 1 586 168 byte (`0x101833F8`) = 76 % della partizione da 2 MB; +79 652 byte |
| Resto della flash | invariato (diagnostica, LittleFS ≈ 11 MB anche per i CSV, BTstack, workspace 2 × 512 KB, ultimo settore libero) | invariato (LittleFS ≈ 1,9 MB, workspace 128 KB) |
| RAM statica | 302 556 byte fino a `__end__` = `0x200495DC` (+924 byte: glifo ⌟, stato delle nuove schermate e del dialogo dei file) | 298 632 byte (`0x20048688`, +924 byte) |
| Heap SRAM | 191 012 byte (`__end__` → `0x20078000`) | 194 936 byte |
| PSRAM | 8 MB come pool TLSF separato (liste, matrici, CSV letti, forme esatte da 512 byte in su) | — |
| Stack | core 0: 32 KB con guardia MSPLIM; core 1: 4 KB in SCRATCH_X (invariati) | uguale |
| Frame di stack (`-fstack-usage`) | massimo `SystemApp::enter` 1 840 B (le quattro voci nuove del SET UP; non è sul percorso di una ricorsione), poi `diag::testMemory` 1 712 B; codice nuovo: `evaluateEntry` 760 B (era 656), `csv::decode` 424 B, `graphcmd::Runner::run` 328 B, `AnswerView::open` 328 B, `MatrixEditorView::writeCell` 296 B, `Lexer::hexIdentifier` 152 B; la ricorsione del valutatore resta sotto il budget di 16 KB esistente | uguale |
| Warning | **nessuno** (0 righe `warning:` in tutta la build) | nessuno |
| SHA-256 dell'UF2 locale | `5aff577afbae2ee20a644f319ab166606170322cc962523097b569687fc53018` | `b6e04305448a7720f6a7089e3b6a05ac88c2fe72f5e386c61d5e9a4cb085ccbe` |

Gli UF2 allegati alla GitHub Release sono compilati dal workflow
`.github/workflows/release.yml` sul commit pubblicato (Ubuntu 24.04, stesso
SDK) e verificati con `sha256sum -c SHA256SUMS`; i loro hash sono in
`SHA256SUMS` nella release e possono differire da quelli locali se la
toolchain del runner non è identica byte per byte.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 40/40: 38 suite C++ con **9 757** controlli, `mem_pools_smoke` (≈ 333 000 verifiche) e `sd_interop_test` (41) | 40/40: **9 751** controlli + ≈ 334 000 + 41 |
| AddressSanitizer + UBSan (`--sanitize`) | 40/40 | 40/40 |
| ThreadSanitizer (`--tsan`, allocatore su due thread) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Simulatore | screenshot 52–61 nuovi; 06, 07, 18, 20–37, 40–45, 51 rigenerati; tutti compressi senza perdita | |

Nuove suite: `lists_csv_test` (721 controlli), `calc_v111_test` (133) e
`run_matrix_v111_test` (106); dettagli in [TESTING.md](TESTING.md). Il
dispositivo non è stato usato.

## v1.10.0 — tag `v1.10.0`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda, nello stesso ambiente della v1.9.0 (in fondo alla
pagina). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (3 031 552 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (3 013 632 byte) |
| `picotool info` | "PicoCalc FX-CG50 AI", versione `1.10.0 (pico_plus_2w)`, RP2350 ARM Secure, `pimoroni_pico_plus2_w_rp2350`, SDK 2.2.0 | "PicoCalc FX-CG50 AI", versione `1.10.0 (pico2w)`, RP2350 ARM Secure, `pico2_w`, SDK 2.2.0 |
| Immagine flash | 1 515 272 byte (`__flash_binary_end` = `0x10171F08`) = 36 % della partizione firmware da 4 MB; +129 056 byte rispetto alla v1.9.0 | 1 506 516 byte (`0x1016FCD4`) = 71 % della partizione da 2 MB; +129 000 byte |
| Resto della flash | invariato rispetto alla v1.9.0 (workspace 2 × 512 KB) | invariato (workspace 128 KB) |
| RAM statica | 301 632 byte fino a `__end__` = `0x20049240` (+2 188 byte: palette dei colori, stato dell'editor MAT/VCT e della selezione) | 297 708 byte (`0x200482EC`, +2 188 byte) |
| Heap SRAM | 191 936 byte (`__end__` → `0x20078000`) | 195 860 byte |
| PSRAM | 8 MB come pool TLSF separato (le matrici da 512 byte in su finiscono qui) | — |
| Stack | core 0: 32 KB con guardia MSPLIM; core 1: 4 KB in SCRATCH_X (invariati) | uguale |
| Frame di stack (`-fstack-usage`) | massimi invariati (`diag::testMemory` 1712 B, `GraphApp::openProject` 1696 B); codice nuovo: `CollEval::eval` 248 B (numerico) / 384 B (esatto), `CollEval::call` 504 B / 856 B, `MatrixEditorView` 368 B; la ricorsione delle collezioni passa per il controllo del budget di stack esistente | uguale |
| Warning | **nessuno** (0 righe `warning:` in tutta la build) | nessuno |
| Avvisi CMake | solo quello dell'SDK su picotool (compilato dai sorgenti) | uguale |
| SHA-256 dell'UF2 locale | `ad810d07598f8239d485429bdb27ea4fcaff033a4a1d792a97837e465d194553` | `ab6a3d7e8d5cd8eff64d818511873486ce305401b09e3dd02429b6076f58915e` |

Gli UF2 allegati alla GitHub Release sono compilati dal workflow
`.github/workflows/release.yml` sul commit pubblicato (Ubuntu 24.04, stesso
SDK) e verificati con `sha256sum -c SHA256SUMS`; i loro hash sono in
`SHA256SUMS` nella release e possono differire da quelli locali se la
toolchain del runner non è identica byte per byte.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 37/37: 35 suite C++ con **8 587** controlli, `mem_pools_smoke` (≈ 333 000 verifiche) e `sd_interop_test` (41) | 37/37: **8 581** controlli + ≈ 334 000 + 41 |
| AddressSanitizer + UBSan (`--sanitize`) | 37/37 | 37/37 |
| ThreadSanitizer (`--tsan`, allocatore su due thread) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| Simulatore | screenshot 12–19 rigenerati, 44–51 nuovi | |

Nuove suite: `matrix_test` (673 controlli) ed `editor_v110_test` (161); dettagli
in [TESTING.md](TESTING.md). Il dispositivo non è stato usato.

## v1.9.0 — `main`

Build pulite con `scripts/build.sh --clean --board <scheda>` (Release, `-O2`),
una cartella per scheda. Ambiente in fondo alla pagina (invariato; relay con
`anthropic` 2.7.0 e `openai` 3.48.0). **Nessuna prova su hardware.**

| Voce | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Output | `build/pico_plus_2w/picocalc_fxai_pico_plus_2w.uf2` (2 772 992 byte) | `build/pico2w/picocalc_fxai_pico2w.uf2` (2 755 584 byte) |
| `picotool info` | "PicoCalc FX-CG50 AI", versione `1.9.0 (pico_plus_2w)`, RP2350 ARM Secure, `pimoroni_pico_plus2_w_rp2350`, SDK 2.2.0 | "PicoCalc FX-CG50 AI", versione `1.9.0 (pico2w)`, RP2350 ARM Secure, `pico2_w`, SDK 2.2.0 |
| Immagine flash | 1 386 216 byte (`__flash_binary_end` = `0x101526E8`) = 33 % della partizione firmware da 4 MB | 1 377 516 byte (`0x101504EC`) = 65 % della partizione da 2 MB |
| Resto della flash | diagnostica 4 KB, LittleFS 11 248 KB, BTstack 8 KB, workspace 1024 KB (2 × 512 KB), ultimo settore libero (E10) | diagnostica 4 KB, LittleFS 1908 KB, BTstack 8 KB, workspace 128 KB nella posizione della v1.8.0 |
| RAM statica | 299 444 byte fino a `__end__` = `0x200491B4` (di cui 200 KB framebuffer) | 295 520 byte (`0x20048260`) |
| Heap SRAM | 192 076 byte (`__end__` → `0x20078000`) | 196 000 byte |
| PSRAM | 8 MB come pool TLSF separato, creato a runtime dopo il self-test; nessuna sezione statica in PSRAM | — |
| Stack | core 0: 32 KB (`0x20078000`–`0x20080000`, guardia MSPLIM); core 1: 4 KB in SCRATCH_X | uguale |
| Frame di stack massimi (`-fstack-usage`) | `diag::testMemory` 1712 B, `GraphApp::openProject` 1696 B, `main` 1584 B; moduli nuovi: `graph3d` 552 B, `Graph3DApp` 520 B, `board_pico` 608 B, `flash_fs` 456 B, `psram` 128 B, TLSF 40 B | uguale |
| Warning | **nessuno** (0 in tutta la build, SDK incluso; FatFs e LittleFS compilati con `-w`) | nessuno |
| Avvisi CMake | solo quello dell'SDK su picotool (non installato: compilato dai sorgenti) | uguale |
| SHA-256 dell'UF2 | `805a6c4912aae0ae65d7abb5b5350d9893cdc9bca6c9cf8ec23cdf3e99881f65` | `489911a97bcbfeab4c717cdc0bce2bd1f5f57a8589e49cff83d79a3beeb56591` |
| Riproducibilità | due build pulite in cartelle diverse e una incrementale producono UF2 identici byte per byte | uguale |

Rispetto alla v1.8.0 (`-O3`, 1 505 640 byte di immagine) l'immagine è più
piccola perché il livello predefinito ora è `-O2` (codice più compatto per la
cache XIP da 16 KB condivisa con la PSRAM); `-O3` resta disponibile
(`--opt O3`). La RAM statica cresce di 6,7 KB sulla Plus (stato del 3D,
metadati dei pool, buffer di rimbalzo della flash, buffer riservati per i
messaggi d'errore) e di 2,9 KB sul Pico 2 W, che non ha l'oggetto del pool
PSRAM.

### Test

| Suite | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest (`tests/run_host_tests.sh`) | 35/35: 33 suite C++ con 7 705 controlli, `mem_pools_smoke` (≈ 333 000 verifiche di integrità, numero variabile perché due thread si contendono i pool) e `sd_interop_test` (41) | 35/35: 7 699 controlli + ≈ 333 000 + 41 |
| AddressSanitizer + UBSan (`--sanitize`) | 35/35 | 35/35 |
| ThreadSanitizer (`--tsan`, allocatore su due thread) | superato | superato |
| Relay AI (Python, `unittest`) | 15/15 | — |
| v1.8.0 rieseguita come riferimento | 25/25, **7 179** controlli + 41 (la documentazione della v1.8.0 indicava 7169: il conteggio di `architecture_test` era fermo a 529, il test ne esegue 539) | |

`scripts/make_release.sh` (dopo le due build) produce lo zip dei sorgenti, i due
UF2 e `SHA256SUMS`; verificato su questo commit. Il pacchetto non è stato
pubblicato come release GitHub.

Dettagli per suite in [TESTING.md](TESTING.md). Le build dei test usano gli
stessi sorgenti portabili del firmware; il dispositivo non è stato usato.

## v1.8.0 — collaudo software di GRAPH e microSD, completamento di TABLE

Stesso ambiente. Build pulita con `scripts/build_pico2w.sh` (Release, `-O3`).

| Voce | Valore |
|---|---|
| Output | `build/pico2w/picocalc_fxai.uf2` (3 012 096 byte); `picotool info`: "PicoCalc FX-CG50 AI", versione 1.8.0, RP2350, `pico2_w`, SDK 2.2.0 |
| Immagine flash | ≈1470 KB (`__flash_binary_end` = `0x1016F968`) su 4096 KB (+67 KB: TABLE, diagnostica, ricerca dei poli, recupero della microSD) |
| RAM statica | ≈286 KB fino a `__end__` = `0x200476E8` (+16 byte) |
| Heap | ≈194 KB; stack 32 KB |
| Warning | nessuno nei sorgenti del progetto |
| Test host | 25 test CTest: 24 suite con 7169 controlli + `sd_interop_test` (41 controlli con fsck.fat, fsck.exfat, mtools); tutti superati anche con ASan + UBSan |
| Relay AI | 15 test Python superati |
| Stack | frame massimi dei moduli toccati: diagnostica 808 B, `writeAtomic` 640 B, `graph::integrate` 616 B, `TableApp::drawList` 424 B |
| Hardware | **non provato**: procedura in [HARDWARE_TEST_v1.8.0.md](HARDWARE_TEST_v1.8.0.md) |

## v1.8.0 (branch `version/v1.8.0`) — sessione GRAPH

Stesso ambiente della v1.7.0 (sotto). Build pulita con
`scripts/build_pico2w.sh` (Release, `-O3`).

| Voce | Valore |
|---|---|
| Output | `build/pico2w/picocalc_fxai.uf2` (2 874 880 byte); `picotool info`: nome "PicoCalc FX-CG50 AI", versione 1.8.0, RP2350 ARM Secure, `pico2_w`, SDK 2.2.0 |
| Immagine flash | ≈1403 KB (`__flash_binary_end` = `0x1015EDA4`) su 4096 KB; area dati utente (ultimi 128 KB) libera |
| RAM statica | ≈286 KB fino a `__end__` = `0x200476D8` (di cui 200 KB framebuffer) |
| Heap | ≈194 KB (`0x200476D8` → `0x20078000`) |
| Stack core 0 | 32 KB (`0x20078000`–`0x20080000`) |
| Warning | nessuno nei sorgenti del progetto; FatFs (`third_party/fatfs`) è compilato con `-w` |
| Test host | 22 suite, 6540 controlli, tutti superati; anche con ASan + UBSan |
| Relay AI | 15 test Python superati |
| Stack dei frame di GRAPH | misurato con `-fstack-usage` (massimo `GraphApp::openProject` 1712 byte, vedi [GRAPH_ENGINE.md](GRAPH_ENGINE.md#stack-e-prestazioni-sul-target)) |
| Hardware | **non provato** sulla PicoCalc (né display né microSD) |

Crescita rispetto alla v1.7.0: +273 KB di flash (motore GRAPH, G-Solve, nuova
interfaccia GRAPH, progetti e immagini, driver SD e FatFs), +3,2 KB di RAM
statica (stato GRAPH nel workspace, oggetti del driver SD, buffer LFN statico
di FatFs; il volume FatFs con il suo settore è allocato nell'heap); l'heap
scende di 3,2 KB. Memoria dei grafici a runtime limitata a 96 KB di punti
(`MaxTotalCurvePoints`) più le immagini RLE (≤ 96 KB ciascuna).

## v1.7.0 (branch `version/v1.7.0`)

Stesso ambiente della v1.6.0 (sotto), ricreato da zero nel container: toolchain
`gcc-arm-none-eabi` 13.2.rel1, Pico SDK 2.2.0 con i submodule tinyusb,
cyw43-driver, lwip, mbedtls.

| Voce | Valore |
|---|---|
| Output | `build/pico2w/picocalc_fxai.uf2` (2 315 776 byte, build pulita) |
| Immagine flash | ≈1130 KB (`__flash_binary_end` = `0x1011A978`) su 4096 KB; area dati utente (ultimi 128 KB) libera |
| RAM statica | ≈283 KB fino a `__end__` = `0x200469E4` (di cui 200 KB framebuffer) |
| Heap | ≈197 KB (`0x200469E4` → `0x20078000`) |
| Stack core 0 | 32 KB (`0x20078000`–`0x20080000`) |
| Warning | nessuno nei sorgenti del progetto (build pulita; solo i due avvisi CMake dell'SDK su picotool e btstack) |
| Test host | 17 suite, 5347 controlli, tutti superati; anche con ASan + UBSan |
| Relay AI | 15 test Python superati |
| Stack dei nuovi frame | misurato con `-fstack-usage` (vedi [MATH_ENGINE.md](MATH_ENGINE.md)) |
| Hardware | **non provato** sulla PicoCalc |

Crescita rispetto alla v1.6.0: +111 KB di flash (aritmetica esatta, valutatore
esatto, registro e modelli, nuova interfaccia di Run-Matrix), +2,6 KB di RAM
statica (forme esatte di A–Z/Ans nel workspace).

## Ambiente di build verificato

| Componente | Versione |
|---|---|
| Sistema | Ubuntu 24.04.5 (container x86_64) |
| Toolchain ARM | `arm-none-eabi-gcc` 13.2.1 (pacchetto `gcc-arm-none-eabi` 15:13.2.rel1-2) |
| Pico SDK | 2.2.0 (submodule: tinyusb, cyw43-driver, lwip, mbedtls 3.6.2) |
| CMake / Ninja | 3.28.3 / 1.11 |
| Compilatore host | g++ 13.3 (C++20, `-Wall -Wextra -Werror`) |
| Python (relay) | 3.13, `anthropic` 2.7.0, `openai` 3.48.0 (v1.9.0; v1.8.0: 2.6.0 / 3.46.0) |
| picotool | 2.2.0, compilato dall'SDK durante la build |

## Audit della v1.5.4 di partenza

La v1.5.4 **non poteva essere compilata per l'RP2350** e conteneva difetti che
avrebbero impedito il funzionamento sulla PicoCalc:

| # | Problema trovato | Correzione v1.6.0 |
|---|---|---|
| 1 | `board_port.cpp` usava `glyph()` non dichiarata → errore di compilazione | driver riscritto (`src/platform/pico/board_pico.cpp`) |
| 2 | Il Pico SDK disabilita le eccezioni C++, ma il motore usa `throw` ovunque | `PICO_CXX_ENABLE_EXCEPTIONS=1` |
| 3 | Link a `pico_cyw43_arch_lwip_*` senza `lwipopts.h` → errore | `src/platform/pico/config/lwipopts.h` |
| 4 | Stack di 2 KB (SCRATCH_Y 4 KB) insufficiente per parser ricorsivo ed eccezioni | linker script con stack da 32 KB in SRAM |
| 5 | Init LCD diversa dal driver ufficiale: senza `INVON` (colori invertiti), parametri B0/B1/B4/B6 scambiati, senza gamma | sequenza ufficiale ClockworkPi |
| 6 | Documentazione e codice affermavano che il display richiede PIO-SPI: i driver ufficiali usano **SPI1 hardware** | SPI1 a 25 MHz come i driver ufficiali |
| 7 | Lettura tastiera con repeated-start senza STOP e attesa (il driver ufficiale usa STOP + 16 ms) | macchina a stati non bloccante con STOP + attesa |
| 8 | Cursore dell'editor calcolato a 8 px/glifo, espressione disegnata a 6 px/glifo → cursore spostato | metriche uniche nel renderer |
| 9 | Test basati su `assert`: con `NDEBUG` tutti i controlli sparivano | macro `CHECK` sempre attive |
| 10 | `binomialPmf` andava in overflow (`nCr` a 64 bit) per n > ~60 | forma log-gamma |
| 11 | Due parser diversi (uno a stringa, uno AST con ~10 funzioni) | pipeline unica tokenizer → AST → valutatore |
| 12 | Nessun limite di lunghezza/annidamento: sul target ARM ogni livello del valutatore occupava ~1,3 KB di stack, quindi una somma di ~25 termini avrebbe superato lo stack da 32 KB (misurato con `-fstack-usage`) | frame ricorsivi ridotti a 32–128 byte, catene valutate in modo iterativo, limiti di token/annidamento, budget di stack con "Stack ERROR" |

## Risultati di build (firmware)

```
cmake -S . -B build/pico2w -G Ninja -DCMAKE_BUILD_TYPE=Release   (PICO_SDK_PATH=/opt/sdk/pico-sdk)
cmake --build build/pico2w
```

| Voce | Valore |
|---|---|
| Output | `build/pico2w/picocalc_fxai.uf2` (≈2,0 MB, famiglia `rp2350-arm-s`) |
| Immagine flash | ≈1019 KB su 4096 KB (include firmware CYW43, lwIP, mbedTLS) |
| Area dati utente | ultimi 128 KB della flash (2 slot A/B), nessuna sovrapposizione con l'immagine |
| RAM statica | ≈261 KB (di cui 200 KB framebuffer 320×320 RGB565) |
| Heap | ≈200 KB (`__end__` → `0x20078000`) |
| Stack core 0 | 32 KB (`0x20078000`–`0x20080000`) |
| Warning | nessuno nei sorgenti del progetto |

`picotool info -a` conferma: nome "PicoCalc FX-CG50 AI", versione 1.6.0,
`pico_board: pico2_w`, SDK 2.2.0, image type ARM Secure, target RP2350.

## Risultati dei test (host)

`tests/run_host_tests.sh` e `tests/run_host_tests.sh --sanitize` (ASan + UBSan):

| Suite | Controlli |
|---|---|
| expression_test | 142 |
| editor_test | 166 |
| math_engine_test | 108 |
| storage_test | 727 |
| app_test | 62 |
| apps_flow_test | 54 |
| solvers_test | 60 |
| statistics_test | 63 |
| ai_test | 138 |
| graphics_smoke | 57 |
| font_smoke | 2556 |
| animation_smoke | 6 |
| cheatsheet_smoke | 343 |
| vpam_ast_smoke | 13 |
| **Totale** | **4495 controlli, 0 errori** (con e senza sanitizer) |

Relay AI (`cd relay && python -m unittest discover -s tests`): **15 test superati**.

## Non verificato (richiede la PicoCalc fisica)

- Display: colori, orientamento, area visibile, velocità di aggiornamento.
- Tastiera: tutti i codici, tenuta/ripetizione, modificatori, tempi I2C.
- Batteria e retroilluminazione via registri STM32.
- Scrittura flash con `flash_safe_execute` e ripristino dopo riavvio/blackout.
- PSRAM APS6404L: rilevamento, self-test, frequenza, convivenza con la cache XIP e con le scritture flash (v1.9.0).
- Lettura del JEDEC ID della flash all'avvio e partizioni della flash da 16 MB della Pico Plus 2 W.
- Stack con guardia MSPLIM, rapporto HardFault, core 1 della diagnostica.
- Wi-Fi CYW43, DNS, handshake TLS con verifica del certificato, consumo di RAM di mbedTLS.
- Stabilità prolungata e consumi.

Nessun test "su hardware" è dichiarato superato: la matrice usa al massimo lo stato
**TESTED ON HOST**.
