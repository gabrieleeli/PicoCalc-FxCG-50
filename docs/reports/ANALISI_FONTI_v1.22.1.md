# Analisi delle fonti — v1.22.1 (integrazione dei branch mai uniti)

Rapporto scritto **prima** dell'integrazione e aggiornato con le verifiche.
Base: `main` = `00c8de6` (v1.22.0 con le note di rilascio della PR #4, tag
`v1.22.0`). Obiettivo della v1.22.1: portare in `main` tutte le funzioni
sviluppate su branch mai uniti, **senza** il merge delle versioni vecchie
(che riporterebbe indietro codice, documenti, `VERSION` e screenshot della
v1.13–v1.18) e senza perdere niente di quello che `main` ha già.

## 1. Metodo

Per ogni branch remoto (30, più quello di lavoro):

1. `git log 00c8de6..origin/<branch>`: i commit che `main` non contiene;
2. se il branch è un antenato di `main` (`git merge-base --is-ancestor`), il
   suo contenuto è già tutto in `main`;
3. altrimenti, poiché le versioni sono entrate in `main` come **commit unici**
   (squash) e `git cherry` non riconosce le patch, si confronta l'**albero
   finale** del branch con quello del commit di versione di `main`
   corrispondente (`git diff <commit di main> origin/<branch>`): un diff vuoto
   vuol dire che ogni file, funzione, test e documento del branch è in `main`
   così com'era alla fine del branch;
4. per i branch con un diff non vuoto si confrontano file per file i sorgenti
   (`git diff <base> origin/<branch>` contro `git diff <base> main`), le
   funzioni e i test, per sapere che cosa manca.

## 2. Tabella dei branch

«Commit fuori» = `git rev-list --count 00c8de6..origin/<branch>`.

| Branch | Commit fuori | Base | Contenuto | Esito | Prova |
|---|---:|---|---|---|---|
| `claude/blissful-albattani-1dx6nb` | 4 | `62b3f8f` (v1.13.1) | CONVERSION completo: `units.cpp/hpp`, `unit_formats.cpp/hpp`, interfaccia nuova, CONVERT sulla tabella unica, `conversion_v114_test`, `fuzz_conversion`, glifi ø ħ ‰ ⇄, `docs/CONVERSION.md`, screenshot 88–96 | **mai in main → integrato (blocco a)** | i file nuovi non esistono in `main`; la modalità K di `main` aveva 10 grandezze metriche |
| `claude/physical-constants-codata-rtl5rv` | 6 | `62b3f8f` (v1.13.1) | tabella unica `physical_constants` (CODATA 2022, SI 2019, IAU), CONST a due livelli, pagine COSTANTI di SYMBOLS, glifi ħ ₕ ₖ ₘ ₙ ₚ ⊕ ☉, `physical_constants_test`, `docs/PHYSICAL_CONSTANTS.md` | **mai in main → integrato (blocco b)** | i file nuovi non esistono in `main`; `kConstants[]` di `main` aveva 22 nomi |
| `claude/graph-table-parity-v118-1is1v6` | 1 | `aa2923c` (v1.17.0) | Graph e Table alla parità: Dual Screen G+G, GtoT, T+G, FORMAT nello SKETCH, suffissi ° ʳ ᵍ, `graph_view.cpp`, `graph_dual.cpp`, `.pcpict` v2, cartelle, E1–E6, test e screenshot 148–160 | **mai in main → integrato (blocco c)** | `main` ha usato la v1.18.0 per Statistics; i file di Graph/Table di `main` sono quelli della v1.17.0 |
| `ccr-6804dfc4-cwp8zw` | 5 | `a7c861b` (v1.18.0) | v1.19.0 (Geometry) | già in main | albero = `bcd28af` (v1.19.0), diff vuoto |
| `ccr-b2793f7c-vk8p8o` | 6 | `dfdb08b` (v1.10.0) | v1.11.0 (List 1-26, CSV, Base-N) | già in main | albero = `f6933fd` (v1.11.0), diff vuoto |
| `ccr-bbf29b2b-0ipbnx` | 3 | `f6933fd` (v1.11.0) | v1.12.0 (EQUATION) | già in main | albero = `51691de` (v1.12.0), diff vuoto |
| `ccr-c8487682-nxk78e` | 1 | `bb2bdee` (v1.9.0) | una bozza di `docs/reports/ANALISI_FONTI_v1.10.0.md` | non necessario | `main` ha la versione finale dello stesso rapporto (dal branch `inspiring-maxwell`, commit `dfdb08b`); la bozza non contiene funzioni |
| `ccr-d10cca3d-ioq9ea` | 11 | `62b3f8f` (v1.13.1) | v1.14.0 (3D Graph) | già in main | albero = `b9aac14` (v1.14.0), diff vuoto |
| `claude/eager-wozniak-bg3tqx` | 10 | `aa2923c` (v1.17.0) | v1.18.0 (Statistics, Distribution) | già in main | albero = `a7c861b` (v1.18.0), diff vuoto |
| `claude/fervent-albattani-hepkis` | 14 | `eb2338a` (v1.16.0) | v1.15.0 e v1.16.0 (fondamenta, eActivity) | già in main | albero = `eb2338a` (v1.16.0), diff vuoto |
| `claude/inspiring-maxwell-xm4clv` | 8 | `bb2bdee` (v1.9.0) | v1.10.0 (matrici, MAT/VCT, CLIP) | già in main | albero = `dfdb08b` (v1.10.0), diff vuoto |
| `claude/intelligent-galileo-xc0332` | 7 | `62b3f8f` (v1.13.1) | v1.13.1 (correzioni E01–E17) | già in main | albero = `62b3f8f` (v1.13.1), diff vuoto |
| `claude/run-matrix-completamento-tbi679` | 10 | `51691de` (v1.12.0) | v1.12.0/v1.13.0 (Run-Matrix) | già in main | albero = `a72d901` (v1.13.0), diff vuoto |
| `claude/lucid-archimedes-mfu1m2` | 2 | `62b3f8f` (v1.13.1) | aggiunge e poi toglie `docs/prompts/PROMPT_CONVERSIONI_COSTANTI.md` | nessuna funzione; usato come riferimento (§5) | diff netto dalla base vuoto |
| `ccr-6be2b891-am1jl1` | 0 | `ef38534` | note di rilascio della v1.22.0 | già in main (PR #4, Fase 0) | antenato di `main` |
| `claude/blissful-knuth-x1ei65` | 0 | `1aa1bd7` | v1.20.0–v1.22.0 | già in main | antenato di `main` |
| `claude/eager-lamport-9fht7w` | 0 | `aa2923c` | v1.17.0 | già in main | antenato |
| `claude/practical-fermat-dteqcp` | 0 | `72d0921` | documenti v1.14.0 | già in main | antenato |
| `claude/laughing-mendel-jewowt` | 0 | `72285e9` | v1.7.0 | già in main | antenato |
| `claude/loving-meitner-jifxhg` | 0 | `c595ef6` | v1.8.0 | già in main | antenato |
| `claude/peaceful-euler-auyrm5` | 0 | `7dc65cd` | storia della v1.6/1.7 | già in main | antenato |
| `claude/pimoroni-pico-plus-2w-94lg56` | 0 | `9ed7fdb` | v1.9.0 (Pico Plus 2 W) | già in main | antenato |
| `ccr-90a0c133-k0rf3a` | 0 | `9ed7fdb` | v1.9.0 | già in main | antenato |
| `release/1.9.0` | 0 | `f1f3089` | v1.9.0 | già in main | antenato |
| `version/v1.5.4` … `version/v1.9.0` (5) | 0 | — | versioni storiche | già in main | antenati |

Esito: **tre branch** hanno funzioni mai entrate in `main`; tutti gli altri
sono già in `main` (albero identico al commit di versione o antenati), salvo
una bozza di documento superata e un documento di prompt senza funzioni.

## 3. Che cosa portare dai tre branch (e come)

Regola: niente merge delle versioni intere. Solo le funzioni nuove, adattate
al codice di oggi: record del workspace v12 a sezioni TLV, file tipizzati,
guscio comune, profili di scheda, `-Os` dei controller sulla Plus.

### 3.1 Blocco a — CONVERSION (`blissful-albattani`)

| Parte del branch | Adattamento in `main` |
|---|---|
| `units.cpp/hpp`, `unit_formats.cpp/hpp` | invariati (tabella identica: 77 categorie, 771 unità); servizio **solo Plus** `FXAI_SERVICE_UNITS` |
| `conversion_app.cpp` nuovo | diventa `src/apps/conversion_plus_app.cpp` (come `statistics_plus_app.cpp`); `conversion_app.cpp` tiene la v1.16.0 del Pico 2 W nell'`#else` |
| preferenze nella coda del record **v10** | il numero 10 è già della v1.14.0 di `main` (3D Graph): le preferenze vanno nella **sezione `0x0113`** (0x0100 + AppId::Conversion) del record v12, versione 1, in `Workspace::conversion` |
| CONVERT di Run-Matrix sulla tabella nuova | `calc_library.cpp`, `expression.cpp`, `point_a.cpp` con `#if FXAI_SERVICE_UNITS` (una sola tabella per scheda) |
| test, fuzzer, screenshot 88–96 | `conversion_v114_test` (record → sezione 0x0113), `fuzz_conversion`, `apps_flow_test`; screenshot **256–264** (88–96 sono di 3D Graph in `main`) |

### 3.2 Blocco b — costanti fisiche (`physical-constants-codata`)

| Parte del branch | Adattamento |
|---|---|
| `physical_constants.cpp/hpp` | servizio **solo Plus** `FXAI_SERVICE_PHYSCONST`; i valori usati anche dalle unità esposti in `physconst::value` |
| parser, `formatNatural`, `displayName`, `point_a`, editor, CONST, SYMBOLS | `#if FXAI_SERVICE_PHYSCONST`, la v1.16.0 nell'`#else` sul Pico 2 W |
| `units.cpp` (blocco a) aveva costanti CODATA 2018 proprie | **un solo numero per costante**: le unità atomiche, di Planck, G e GM leggono `physconst::value` (CODATA 2022); il fattore di `[u]` del menu CONVERT resta quello della fx-CG50 |
| nessuno screenshot | nuovi **265–270** (CONST, SYMBOLS) |

### 3.3 Blocco c — Graph e Table (`graph-table-parity-v118`)

Il branch aveva fatto un'**eccezione al congelamento** del Raspberry Pi Pico 2 W
(tutto su entrambe le schede, liste a 999 anche sul Pico 2 W). Nella v1.22.1
il Pico 2 W resta congelato:

| Parte del branch | Adattamento |
|---|---|
| `graph_view.cpp` (disegno spostato da `graph_plot.cpp` e `table_app.cpp`) | condiviso (stesso codice per le due schede, nessun duplicato) |
| `graph_dual.cpp` e tutte le funzioni nuove (Dual Screen, GtoT, T+G, FORMAT nello SKETCH, suffissi, cartelle, cursore del Fade, `.pcpict` v2, `Graph Y=sin`, E1–E6) | servizio **solo Plus** `FXAI_SERVICE_GRAPHPARITY` (`features::kGraphParity` e `#if`); sul Pico 2 W il comportamento della v1.16.0 |
| sezioni `0x0104`/`0x0106` su entrambe le schede | **solo Plus** |
| `kListMaxLength = 999` anche sul Pico 2 W (D4) | **non portato** (Pico 2 W congelato: 255) |
| manifest `tests/fixtures/pico2w_frozen_v1_17_0.txt`, `tools/freeze_manifest.py` | **non portati**: servivano a controllare l'eccezione al congelamento; qui il Pico 2 W si controlla con gli screenshot del simulatore (identici alla v1.22.0) e con l'immagine del firmware |
| margine bloccante del Pico 2 W a 81 920 B | **non portato** (budget del Pico 2 W invariato: 2 064 384 B) |
| screenshot 148–160 | **271–283** (148–174 sono di Statistics in `main`) |

Parità del branch (manuale v3.60, cap. 5 e Setup 1-35…1-37): 114 voci, 42
TESTED ON SIMULATOR, 71 TESTED ON HOST, 1 fuori ambito, nessuna mancante; 39
voci chiuse e 6 errori corretti (E1–E6), tutte ora **solo sulla Pimoroni Pico
Plus 2 W**. Tabella voce per voce: [GRAPH_PARITY.md](../GRAPH_PARITY.md) e
[TABLE.md](../TABLE.md).

## 4. Decisioni comuni

| # | Decisione |
|---|---|
| D1 | Una sola implementazione per scheda: le funzioni nuove dietro opzioni `fxai_feature` solo Plus (`UNITS`, `PHYSCONST`, `GRAPHPARITY`); sul Pico 2 W il codice della v1.16.0 resta nei rami `#else` (precedente: Statistics della v1.18.0) |
| D2 | Una sola tabella delle unità (CONVERSION, CONVERT, `[da]▶[a]`) e una sola tabella delle costanti (CONST, SYMBOLS, parser, unità) sulla Plus |
| D3 | Dati nuovi solo in **sezioni** del record v12 (0x0104, 0x0106, 0x0113, versione 1), scritte solo se diverse dai valori iniziali: un record senza le funzioni nuove resta byte per byte quello della v1.22.0 (salvo la firma) |
| D4 | Font: i glifi di a) e b) uniti senza doppioni (ħ di a), dentro `#if FXAI_BOARD_PICO_PLUS_2W`; `tools/gen_fonts.py` li emette così |
| D5 | Screenshot dei branch con numeri nuovi dopo il 255: 256–264, 265–270, 271–283 |
| D6 | Budget della Plus invariato (90 %): riduzioni con `-Os` sul codice freddo, misurate oggetto per oggetto |

## 5. Il prompt di `lucid-archimedes` come riferimento

Il documento `docs/prompts/PROMPT_CONVERSIONI_COSTANTI.md` (aggiunto e tolto
nel branch) chiedeva un catalogo completo di unità e costanti con una sola
fonte di verità. Confronto con quello che entra nella v1.22.1:

| Richiesta del prompt | Nella v1.22.1 |
|---|---|
| unica tabella delle unità letta da CONVERSION, CONVERT, `[da]▶[a]` | sì (`units.cpp`, sulla Plus) |
| ~30 categorie elencate (lunghezza … concentrazione) | 77 categorie, 771 unità; consumo di carburante come relazione inversa |
| unica tabella delle costanti letta da parser, glifi, CONST, SYMBOLS, `point_a` | sì (`physical_constants.cpp`), più le unità di `units.cpp` |
| CODATA 2022, esatte SI 2019, IAU | sì (73 costanti in 7 gruppi) |
| nomi vecchi del parser invariati | sì (`physical_constants_test`) |
| «girare sul Pico 2 W» | **no**: dalla v1.16.0 il Pico 2 W è congelato; le funzioni sono solo sulla Plus |
| `docs/UNITS_AND_CONSTANTS.md` | sostituito da `docs/CONVERSION.md` (generato dal test) e `docs/PHYSICAL_CONSTANTS.md` |

## 6. Verifiche dopo l'integrazione

Numeri in [SVILUPPO_v1.22.1.md](SVILUPPO_v1.22.1.md): test dei due profili,
sanitizer, fuzzing, simulatore (Plus contro gli screenshot, Pico 2 W contro la
v1.22.0), firmware delle due schede e relay.
