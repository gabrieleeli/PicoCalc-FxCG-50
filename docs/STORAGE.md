# Memorizzazione: flash interna e microSD (v1.9.0, v1.11.0, v1.12.0, v1.13.0, v1.15.0, v1.17.0, v1.20.0, v1.23.0, v1.24.0)

## Che cosa va dove (v1.23.0 e v1.24.0, Pimoroni Pico Plus 2 W)

| Dove | Che cosa | Modulo |
|---|---|---|
| **microSD** (unico archivio dei file) | **ogni file** che l'utente salva, apre, importa o esporta: progetti `.pcgraph`, immagini `.pcpict`, `.bmp` e catture (`PICOCALC/PICT`, `PICOCALC/CAPT`), CSV di liste e matrici, documenti `.pceact` con le cartelle, `.pcsheet`, `.pcgeo`, `.pcplot` (dalla v1.30.0 accanto alle immagini) e i flipbook `.pcbook`, i file delle modalità della v1.17.0 (`.pcdyna`, `.pcrecur`, `.pcconic`, `.pcfin`, `.pclink`), programmi e librerie (`PICOCALC/CODE`, `LIB`), il rapporto della migrazione `PICOCALC/FLASHMIG.txt` | `file_store`, `fatfs_store`, `sd_card`, `sd_spi_pico.cpp`, `csv_io`, `typed_files`, `code_store` |
| **flash interna, record del workspace** (0xEFF000, 1 MiB, A/B con CRC: invariato) | lo **stato di lavoro**, veloce e disponibile anche senza SD: impostazioni e SET UP, variabili, Ans, MatAns/ListAns, cronologia di Run-Matrix, liste e matrici in memoria, funzioni Y=/r=/parametriche e Setup di Graph, V-Window e memorie grafiche, SKETCH, Table, coefficienti di EQUATION, 3D Graph, stato di Statistics, Geometry, eActivity, Recursion (sezione `0x0107` v2 dalla v1.24.0) e delle altre modalità, conversazioni AI, preferenze di CONVERSION, l'esito della migrazione della v1.23.0 (sezione `0x0001`: dalla v1.24.0 conservata byte per byte) | `storage.hpp/.cpp`, `workspace.cpp`, `workspace_sections.cpp` |
| flash interna, **LittleFS della v1.9.0–v1.22.1** (0x401000) e **record della v1.8.0** (0x3E0000) | v1.23.0: i file della v1.22.1 si copiano sulla microSD (§ [Migrazione dei file della flash interna](#migrazione-dei-file-della-flash-interna-v1230)) e il record della v1.8.0 si importa. **v1.24.0: nessuna copia né importazione**; il firmware legge in sola lettura il superblocco (8 KiB) e il record vecchio e, se ci sono dati non copiati, avvisa a ogni avvio (§ [Flash delle versioni ≤ v1.22.1 nella v1.24.0](#flash-delle-versioni--v1221-nella-v1240)) | `old_flash.cpp` (v1.24.0); `legacy_fs.cpp`, `flash_migration.cpp` (solo v1.23.0) |

Regole (verificate da `architecture_test` e `storage_split_test`):
- **nessuna** lettura o scrittura dello stato di lavoro passa dalla SD:
  autosalvataggio, apertura delle modalità (quelle che non mostrano un elenco
  di file), cronologia di Run-Matrix e disegno fanno 0 operazioni sulla
  scheda; `storage.cpp`, `workspace.cpp`, `workspace_sections.cpp` e
  `Firmware::saveNow()` non usano un file system;
- **nessun** file dell'utente resta nella flash interna: `userFiles()`
  (`src/apps/widgets.cpp`) restituisce solo la microSD, `Platform::internalFiles()`
  vale `nullptr`; nella v1.23.0 il firmware conteneva solo il lettore di
  LittleFS (`lfs.c` con `LFS_READONLY`), dalla v1.24.0 **nessun** codice di
  LittleFS (la mappa del linker della Plus non deve contenere `lfs_`,
  `LittleFsFileSystem`, `LegacyFs`, `2fx4fmig`);
- senza microSD, con la scheda piena o protetta, ogni apertura o salvataggio
  mostra «microSD assente: inserire la microSD», «microSD piena: liberare
  spazio», «errore di lettura/scrittura della microSD (scheda estratta o
  protetta in scrittura?)» (Program e Python: «SD in sola lettura
  (protezione)»); le modalità restano usabili con lo stato del record. Un file
  aperto quando la SD viene estratta (documento di eActivity, editor di
  Program e Python) resta in memoria e si salva da solo quando la scheda torna;
  si scarta solo con il «No» della conferma.

Raspberry Pi Pico 2 W (congelato): tutto come nella v1.22.1 (tabella sotto,
SYSTEM › «Archivio file» = microSD o Flash interna).

### Fino alla v1.22.1 (e sul Pico 2 W)

| Memoria | Contenuto | Modulo |
|---|---|---|
| Flash interna, **record del workspace** (due slot A/B) | impostazioni, variabili, Ans, cronologia Run-Matrix, liste, funzioni e Setup di GRAPH, memorie V-Window e grafiche, SKETCH, TABLE, coefficienti, conversazioni AI, **3D Graph** (funzioni, V-Window, Setup, 3D G-Mem, 3D V-Win), archivio scelto per i file | `storage.hpp/.cpp`, `workspace.cpp` |
| Flash interna, **LittleFS** (v1.9.0) | file utente interni: progetti GRAPH `.pcgraph`, immagini `.pcpict`, `.bmp`, file CSV di liste e matrici (v1.11.0) | `flash_fs.hpp/.cpp`, `third_party/littlefs` |
| microSD della PicoCalc | progetti GRAPH `.pcgraph`, immagini `.pcpict`, esportazioni `.bmp`, file CSV (v1.11.0) | `file_store`, `fatfs_store`, `sd_card`, `sd_spi_pico.cpp`, `csv_io` |

Il workspace in flash conserva lo stato di lavoro anche senza scheda. I file
dell'utente vanno sulla microSD oppure, scegliendo SYSTEM → "Archivio file" =
Flash interna, su LittleFS: le due memorie hanno la stessa interfaccia
`files::FileSystem` e lo stesso salvataggio atomico, quindi GRAPH le usa allo
stesso modo.

## Mappa della flash (v1.24.0)

| Area | Pimoroni Pico Plus 2 W (16 MB), **v1.24.0** | Raspberry Pi Pico 2 W (4 MB), invariata |
|---|---|---|
| Firmware | **0x000000–0xEFBFFF (15 712 256 B)**, budget 90 % = **14 141 030 B**, **nessun soffitto**; immagine 3 777 160 B, liberi 10 363 870 B | 0x000000–0x1FFFFF (2 MB) |
| Settore diagnostico | 0xEFC000 (4 KB): DIAG FLS lo scrive **sempre** | 0x200000 (4 KB) |
| Record della v1.8.0 | 0x3E0000 (128 KiB): **solo letto** se manca il record nuovo, finché l'immagine resta sotto | — (il Pico 2 W ha il suo record a 0x3E0000) |
| LittleFS della v1.22.1 | 0x401000: **solo letto** il superblocco (8 KiB), finché l'immagine resta sotto; nessun file system nel firmware | 0x201000–0x3DDFFF (≈ 1,9 MB) |
| BTstack (riservato) | 0xEFD000 (8 KB) | 0x3DE000 (8 KB) |
| Record del workspace | 0xEFF000–0xFFEFFF (1 MB, 2 × 512 KB) | 0x3E0000–0x3FFFFF (128 KB) |
| Ultimo settore | 0xFFF000: mai scritto | 0x3FF000: mai scritto dai nuovi salvataggi |

Nella v1.24.0 il firmware della Plus scrive solo il record del workspace, il
settore diagnostico e BTstack: le finestre sulle aree vecchie sono `FlashRegion`
in sola lettura (scrittura e cancellazione rifiutate) e si spengono da sole
quando l'immagine le copre. `check_firmware_size.cmake` lo dice con due righe
informative (non bloccanti): quanti byte mancano a 0x3E0000 e a 0x401000.

### Flash delle versioni ≤ v1.22.1 nella v1.24.0

> **Da ≤ v1.22.1 bisogna passare prima dalla v1.23.0; altrimenti i file della
> flash interna si perdono.** La v1.24.0 non li copia più.

| Che cosa trova all'avvio | Che cosa fa |
|---|---|
| superblocco del LittleFS a 0x401000 tutto 0xFF (mai usato, o chiuso dalla migrazione della v1.23.0) e nessun record della v1.8.0 da importare | nulla; DIAG INT «flash ≤ v1.22.1 (sola lettura): nessun file da copiare» (più l'esito della migrazione della v1.23.0, se c'è la sezione `0x0001`) |
| superblocco con dati (LittleFS o altro) | **avviso a tutto schermo** a ogni avvio (SYSTEM, schermata 296): «Ci sono file della flash interna di una versione ≤ 1.22.1 non ancora copiati: installa la v1.23.0, avviala con la microSD e poi torna alla v1.24.0»; EXIT porta al menu principale; nulla viene scritto né cancellato |
| record della v1.8.0 valido e nessun record nuovo | avviso «C'e' un workspace della v1.8.0 non ancora importato…»; **il record non si salva** (così la v1.23.0, che importa solo se il record nuovo manca, può ancora importarlo) |
| immagine sopra la regione (o chip più piccolo) | regione spenta: DIAG INT «controllo non attivo» |

Il controllo funziona **solo finché l'immagine resta sotto 0x3E0000** (record
della v1.8.0) e 0x401000 (superblocco): una versione più grande scriverebbe
quei settori con l'UF2 e non potrebbe più avvisare. **Dalla v1.28.0 l'immagine
supera 0x3E0000 e dalla v1.29.0 anche 0x401000**: i due controlli sono spenti e
chi salta la v1.23.0 perde quei file senza avviso. Test: `old_flash_test`
(flash reale della v1.22.1 non migrata, flash migrata dalla v1.23.0, flash
vuota, dati non LittleFS, record della v1.8.0, regioni spente: la flash resta
identica byte per byte), `board_profile_test`, `system_diag_test`,
`fuzz_oldflash`.

## Mappa della flash (v1.23.0)

| Area | Pimoroni Pico Plus 2 W (16 MB), **v1.23.0** | Raspberry Pi Pico 2 W (4 MB), invariata |
|---|---|---|
| Firmware | **0x000000–0xEFBFFF (15 712 256 B)** | 0x000000–0x1FFFFF (2 MB) |
| Settore diagnostico | **0xEFC000** (4 KB, subito prima di BTstack) | 0x200000 (4 KB) |
| LittleFS | nessuno (file sulla microSD); quello della v1.22.1 resta a 0x401000–0xEFCFFF finché la migrazione non è finita, in sola lettura | 0x201000–0x3DDFFF (≈ 1,9 MB) |
| BTstack (riservato) | 0xEFD000 (8 KB) | 0x3DE000 (8 KB) |
| Record del workspace | 0xEFF000–0xFFEFFF (1 MB, 2 × 512 KB) | 0x3E0000–0x3FFFFF (128 KB) |
| Ultimo settore | 0xFFF000: mai scritto | 0x3FF000: mai scritto dai nuovi salvataggi |

Partizione e soffitti (`cmake/fxai_board.cmake`, `include/board_config.hpp`
con i `static_assert`, `board_profile_test`, `cmake/check_firmware_size.cmake`):
- la partizione del firmware arriva al settore diagnostico; il **budget resta
  il 90 %** della partizione: margine 1 571 226 B, budget **14 141 030 B**;
- finché le migrazioni esistono l'immagine non deve raggiungere le aree che
  leggono, perché l'aggiornamento via UF2 scrive i settori dell'immagine e
  cancellerebbe quei dati: **< 0x3E0000** (4 063 232 B, il record della
  v1.8.0) e **≤ 0x401000** (4 198 400 B, il LittleFS della v1.22.1). La
  build fallisce oltre; la versione che dovrà superarli toglierà la
  migrazione relativa e lo scriverà nelle note di rilascio. Nella v1.23.0
  l'immagine è di 3 774 408 B (restano 288 824 B al primo soffitto);
- l'ultimo blocco del LittleFS vecchio (0xEFC000) è il settore diagnostico
  nuovo: DIAG lo scrive (prova FLS) solo quando la migrazione è finita o
  l'area è libera; prima mostra «FLS prova rimandata»;
- UF2 della Plus su un Pico 2 W (chip da 4 MB): il LittleFS vecchio e il suo
  superblocco sono oltre il chip, quindi le regioni sono spente (nulla si
  legge né si cancella), come il record e il settore diagnostico.

## Mappa della flash (v1.9.0–v1.22.1)

Partizioni calcolate da `cmake/fxai_board.cmake` e verificate da
`board_config.hpp` (`static_assert`) e da `board_profile_test`:

| Area | Pimoroni Pico Plus 2 W (16 MB) | Raspberry Pi Pico 2 W (4 MB) |
|---|---|---|
| Firmware | 0x000000–0x3FFFFF (4 MB) | 0x000000–0x1FFFFF (2 MB) |
| Settore diagnostico | 0x400000 (4 KB) | 0x200000 (4 KB) |
| LittleFS | 0x401000–0xEFCFFF (≈ 11,0 MB) | 0x201000–0x3DDFFF (≈ 1,9 MB) |
| BTstack (riservato) | 0xEFD000 (8 KB) | 0x3DE000 (8 KB) |
| Record del workspace | 0xEFF000–0xFFEFFF (1 MB, 2 × 512 KB) | 0x3E0000–0x3FFFFF (128 KB, 2 × 64 KB: **posizione della v1.8.0**) |
| Ultimo settore | 0xFFF000: mai scritto | 0x3FF000: mai scritto dai nuovi salvataggi |

**Ultimo settore (erratum RP2350-E10).** Durante l'aggiornamento via UF2 il
workaround del bootrom per l'erratum E10 sovrascrive l'ultimo blocco della
flash (pico-sdk PR #2412; l'SDK sposta per lo stesso motivo i dati BTstack).
Nella v1.8.0 lo slot B del workspace finiva nell'ultimo settore: un record più
grande di ~60 KB poteva perdere la sua coda all'aggiornamento successivo (lo
slot A avrebbe salvato il salvataggio precedente). Ora:
- sulla Plus il record finisce 4 KB prima della fine della flash;
- sul Pico 2 W il record resta dove lo metteva la v1.8.0 (così l'aggiornamento
  conserva i dati) ma `FlashDevice::reservedTail()` vale 4 KB: i salvataggi
  sono limitati a 59,75 KB per slot e non scrivono mai l'ultimo settore, mentre
  i record già presenti, anche più lunghi, vengono ancora letti;
- la regione della flash rifiuta comunque erase/program in quell'area.

**Migrazione dalla v1.8.0 (Pico Plus 2 W).** Se il nuovo archivio non contiene
record e all'indirizzo usato dalla v1.8.0 (0x3E0000, dentro la partizione
firmware della Plus ma oltre l'immagine) ce n'è uno valido, il workspace viene
importato una volta, in sola lettura, e salvato nel nuovo archivio al primo
autosalvataggio (toast "Dati della v1.8.0 importati"). Un record nuovo non
viene mai sostituito da quello vecchio (`board_profile_test`).
**v1.23.0**: con la partizione nuova l'area è ancora dentro il firmware e
sopra l'immagine (3,77 MB < 3,875 MB), quindi l'importazione resta corretta.
Smetterà di essere possibile quando l'immagine raggiungerà 0x3E0000
(4 063 232 B): la build ora fallisce prima (soffitto sopra), e quella versione
dovrà togliere l'importazione e dire nelle note che chi è ancora alla v1.8.0
passa prima da una versione ≤ v1.23.0.

**Scritture sicure con la PSRAM.** Flash e PSRAM condividono il bus QMI: ogni
erase/program passa da `flash_safe_execute()`, i dati vengono copiati in un
buffer di rimbalzo in SRAM da 1 KB (il workspace serializzato, grande, sta in
PSRAM sulla Plus e non sarebbe leggibile con l'XIP fermo), si cancella un
settore alla volta e la configurazione M1 della PSRAM viene verificata prima
di riprendere l'XIP ([PICO_PLUS_2W.md](PICO_PLUS_2W.md#5-flash-partizioni-e-protezioni)).

**Capacità reale del chip.** Prima di creare le regioni `board::init()` legge
il JEDEC ID della flash: se il chip è più piccolo della mappa della build (UF2
della Plus copiato su un Pico 2 W) le regioni oltre il chip vengono
disattivate, perché gli indirizzi oltre i 4 MB ricadrebbero sul firmware e sui
dati del Pico 2 W. Il workspace non viene salvato ("Salvataggio non
disponibile"), l'avvio indica l'UF2 da installare e i dati già presenti
restano intatti. Un ID non riconosciuto lascia la mappa della build.

## Migrazione dei file della flash interna (v1.23.0)

> Solo nella **v1.23.0**: la v1.24.0 non contiene più questo codice (§ [Flash
> delle versioni ≤ v1.22.1 nella v1.24.0](#flash-delle-versioni--v1221-nella-v1240)).

Solo Pimoroni Pico Plus 2 W. Codice: `src/legacy_fs.cpp` (lettore in sola
lettura), `src/flash_migration.cpp` (copia a passi), `src/apps/flash_migration_view.cpp`
(SYSTEM › F3 FLASH); progetto e decisioni in
[reports/ANALISI_FONTI_v1.23.0.md](reports/ANALISI_FONTI_v1.23.0.md) §6, §8.

La v1.23.0 si installa con un'immagine sotto i 4 MiB: l'aggiornamento via UF2
non tocca il LittleFS della v1.22.1 a 0x401000. Al primo avvio:

1. il LittleFS si **monta in sola lettura**, al vecchio indirizzo e con la
   vecchia geometria (2 812 blocchi da 4 KB, pagine da 256 byte, cache 512
   byte); **mai `lfs_format`** (la funzione non è nell'immagine). Blocchi 0 e
   1 cancellati → nulla da copiare; montaggio fallito con dati presenti →
   «LittleFS illeggibile», nessuna formattazione;
2. il **piano** elenca file e cartelle (anche vuote, anche oltre i tre
   livelli di `EACT`); i salvataggi interrotti della v1.22.1 si risolvono
   senza scrivere con le regole di `files::recover`: `X.tmp` + `X.bak` senza
   `X` vale come `X` (il `.tmp` era verificato), `X.bak` senza `X` vale come
   `X`, `X.tmp` da solo si ignora, i `.tmp`/`.bak` non si copiano;
3. il **confronto** con la SD è **byte per byte**: assente → si copia; uguale
   → si salta; diverso → **conflitto**, il file della SD non si tocca. Una
   **cartella** della SD con il nome di un file della flash è un conflitto;
   una cartella con il nome del suo `.tmp` ferma la copia con il messaggio
   «sulla microSD c'e' la cartella …: spostarla o rinominarla sul PC» (le
   cartelle dell'utente non si toccano mai, errore E10).
   (Il CRC-32 non basta: i file che finiscono con il loro CRC-32, come i
   `.pcpict`, hanno tutti il CRC 0x2144DF1C, e con un seme il CRC dipende solo
   dalla lunghezza; errore E5 di [SVILUPPO_v1.23.0](reports/SVILUPPO_v1.23.0.md));
4. la **copia** va a blocchi da 4 KB (StepTask, AC la interrompe):
   `percorso.tmp`, chiusura, rilettura dalla SD **confrontata byte per byte**
   con il file riletto dalla flash, rinomina; mai sopra un file esistente;
5. con almeno un conflitto **tutti** i file della flash vanno anche in
   `PICOCALC/FLASHOLD/` (o `FLASHOL1`…`FLASHOL9` se `FLASHOLD` contiene già
   file diversi) con la stessa struttura e gli stessi nomi: **nessun file si
   rinomina**, quindi le righe immagine dei `.pceact`, le strisce, gli sfondi
   di Picture Plot e Geometry e le PICT dei `.pcgraph` restano validi sia
   nella cartella principale (dove valgono i file della SD) sia nella copia
   (dove valgono quelli della flash). eActivity mostra alla radice la voce
   **`[FLASHOLD]`**: entrando, la sessione vede la copia come `PICOCALC`
   (anche dalle strisce), quindi i documenti ritrovano le loro immagini;
6. il **rapporto** `PICOCALC/FLASHMIG.txt` elenca copiati, uguali, conflitti,
   illeggibili e cartelle;
7. solo quando tutto è verificato il **record** riceve la sezione `0x0001`
   (sotto) e si salva subito; i riferimenti del record a file in conflitto si
   sistemano (il nome del file aperto di Graph, Spreadsheet, Geometry, Picture
   Plot ed eActivity si toglie, così SAVE chiede un nome; i percorsi
   dell'overlay e dello sfondo di Graph passano nella copia);
8. infine si **invalida il superblocco** (cancellazione dei blocchi 0 e 1,
   con una regione di due settori: il resto del LittleFS è una regione di sola
   lettura).

| Evento | Effetto |
|---|---|
| Corrente tolta prima del record | al riavvio la copia riprende: i file già copiati sono uguali e si saltano, un `.tmp` incompleto si toglie; nessun doppione (`flash_migration_test`: ogni operazione della SD e ogni n byte) |
| Corrente tolta tra record e superblocco | il LittleFS è ancora valido: la migrazione trova tutto uguale e finisce subito |
| SD assente all'avvio | «Storage ERROR: inserire la microSD per copiare N file della flash interna (restano intatti)»; il firmware controlla il card detect ogni 2 s nel menu principale e la copia parte quando la scheda c'è |
| SD piena (prima o durante) | «microSD piena: servono N KB, liberi M KB» o «microSD piena: liberare spazio»; nessun file parziale |
| SD protetta in scrittura | «microSD protetta in scrittura: togliere la protezione» |
| SD estratta a metà | «microSD assente»; il `.tmp` si toglie alla ripresa |
| AC | «Break»; si riprende con F1 o al riavvio |
| File illeggibili | si copiano gli altri; la migrazione finisce solo con F3 CONCLUDI (conferma), altrimenti resta in sospeso |
| EXIT dalla schermata con la SD inserita | nessun avvio automatico finché la scheda non viene tolta e reinserita; SYSTEM › F3 in ogni momento |

Finché la migrazione è in sospeso i file della flash restano intatti e si
leggono in sola lettura nella schermata FLASH (F2 FILE: percorso e byte); le
modalità usano solo la microSD (decisione D8).

**Sezione `0x0001` «Archivio» (record v12, versione 1, solo Plus)**: `u8` 1 =
migrazione finita, `u32` copiati, `u32` uguali, `u32` conflitti, `u32`
illeggibili lasciati su conferma, `u32` cartelle, `u16` + nome della cartella
dei conflitti (≤ 8 caratteri `files::validName`, vuoto = nessuna), `u32` CRC
dell'elenco (percorsi, dimensioni, CRC dei contenuti). Scritta solo quando una
migrazione è finita; le versioni ≤ v1.22.1 la conservano intatta.

**Ritorno alla v1.22.1 dopo la migrazione.** La v1.22.1 legge il record (la
sezione `0x0001` sconosciuta si conserva; il byte dell'archivio vale microSD,
quindi i file si cercano sulla SD, dove ci sono tutti). Alla prima operazione
sulla flash interna (SYSTEM › «Archivio file» = Flash interna, o DIAG `INT`)
trova il superblocco invalidato e **formatta un LittleFS vuoto**: nella flash
non c'era più nulla da perdere. Se poi si salvano file nuovi nella flash e si
torna alla v1.23.0, il superblocco è di nuovo valido e quei file si copiano
come la prima volta.

**Limite: aggiornamento diretto oltre i 4 MiB.** Il codice di LittleFS serve
ormai solo a questa migrazione e resta finché l'immagine sta sotto 0x401000.
Chi passa da una versione ≤ v1.22.1 **direttamente** a una versione con
l'immagine oltre i 4 MiB perde i file della flash interna (l'UF2 li
sovrascrive): deve passare prima da questa versione (o da una successiva che
abbia ancora la migrazione).

## Workspace in flash

Due slot con CRC-32 e numero di sequenza: si scrive sempre lo slot più
vecchio, quindi un'interruzione durante la scrittura lascia valido l'altro
(test di interruzione in ogni punto in `storage_test`). Il record è alla
**versione 11** (v1.15.0, fondamenta comuni): i campi della versione 10
restano identici e in coda c'è una **lista di sezioni TLV** (formato sotto);
dalla v1.15.0 ogni modalità nuova aggiunge una sezione invece di una versione
del formato, e le sezioni che un firmware non conosce (o di una versione più
nuova) sono conservate e riscritte intatte. La **versione 10**
(v1.14.0, completamento di 3D Graph): il blocco 3D della
versione 5 non è più scritto in mezzo al record e il nuovo stato del 3D Graph
va in coda (formato sotto); i record v5–v9 sono convertiti. La **versione 9**
(v1.13.0) aggiunge in coda List File, Sub Name e tipo
dell'ultima regressione, le variabili r e θ, le liste degli altri List File,
function memory, Str, le variabili di Dyna/Recursion/TVM e la formula an+1,
le celle decimali delle memorie e, per le righe della cronologia, ENG, i
risultati di ◢ e i risultati stringa (formato sotto). La **versione 8**
(v1.12.0) porta i dati di EQUATION in coda con le forme esatte (formato sotto)
e il blocco di EQUATION delle versioni 1–7 non viene più scritto. La **versione 7** (v1.11.0) aggiunge in coda Base-N, Simplify, formato CSV,
liste di Statistics, List 7–26 e i sottonomi, le forme esatte delle memorie,
base e frazione ▶Simp delle righe della cronologia e i grafici dei comandi
(formato sotto). La **versione 6** (v1.10.0) aggiunge la modalità
Input/Output, le memorie di matrici e vettori e i risultati
lista/matrice/vettore della cronologia. La versione 5 (v1.9.0) aggiunge l'archivio scelto per i file e lo
stato del 3D Graph (Z1–Z3, selezione, finestra 3D, griglia, vista). La
versione 3 (GRAPH v1.8.0) aggiunge le 20 funzioni di GRAPH con stile e Yt, il
Setup della modalità, le 6 memorie V-Window, le 20 memorie grafiche, gli
elementi SKETCH, l'immagine richiamata e il progetto aperto; la versione 4
(TABLE v1.8.0) la variabile, il tipo e le righe della tabella (≤ 999). I record
v1 (v1.6.0), v2 (v1.7.0), v3 e v4 (v1.8.0) e v5 (v1.9.0) sono letti: un
record v4 generato dai sorgenti della v1.8.0, un record v5 generato dai
sorgenti della v1.9.0 e un record v6 generato dai sorgenti della v1.10.0
sono nei test (`tests/fixtures/workspace_v1_8_0.inc`,
`tests/fixtures/workspace_v1_9_0.inc`, `tests/fixtures/workspace_v1_10_0.inc`:
la migrazione v6→v7 è provata da `lists_csv_test`), come il record v7 generato
dai sorgenti della v1.11.0 (`tests/fixtures/workspace_v1_11_0.inc`, migrazione
v7→v8 in `equation_v112_test`; `tests/fixtures/workspace_v1_11_0_run_matrix.inc`,
v7→v9 in `run_matrix_v112_test`), il record v9 generato dai sorgenti della v1.13.0
(`tests/fixtures/workspace_v1_12_0.inc`, migrazione v8→v9 in `run_matrix_v112_test`)
e il record v9 con dati 3D non predefiniti generato dai sorgenti della v1.13.1
(`tests/fixtures/workspace_v1_13_1_graph3d.inc`; la migrazione v1…v9 → v10 di
tutte le fixture è in `graph3d_v114_test`) e il record v10 generato dai
sorgenti della v1.14.0 (`tests/fixtures/workspace_v1_14_0.inc`, generatore in
`tests/fixtures/gen_workspace_v1_14_0.cpp.txt`; la lettura di tutte le fixture
v1…v10 e la riscrittura in v11 sono in `workspace_v115_test`);
le 6 funzioni della v1.6.0 diventano Y1–Y6 e la griglia booleana diventa Grid
On/Off; una V-Window che non supera i controlli viene corretta o sostituita da
quella iniziale, senza scartare il resto dei dati.

| Limite | Pico 2 W | Pico Plus 2 W |
|---|---|---|
| Capacità di un salvataggio | 59,75 KB | 511,75 KB |
| Cronologia Run-Matrix | 40 righe | 200 righe |
| Liste (List 1–26 in List File 1–6, v1.13.0) | 255 per lista, 1 530 in tutti i file (≈ 12 KB) | 999 per lista (fx-CG50), 20 000 in tutti i file (≈ 156 KB) |
| Forme esatte delle memorie di matrici (v1.13.0) | 400 (≈ 10 KB) | 4 000 (≈ 104 KB) |
| Str 1–20, function memory f1–f20 | 20 × 255 + 20 × 255 caratteri | come Pico 2 W |
| Sottonomi delle liste | 26 × 8 caratteri | 26 × 8 caratteri |
| Grafici dei comandi di Run-Matrix | 10 | 10 |
| EQUATION (v1.12.0): 6×7 + 7 + 7 coefficienti con forma esatta, equazione ≤ 255 caratteri, soluzioni ≤ 6×7 | ≈ 1,2–4 KB | ≈ 1,2–4 KB |
| Matrici e vettori (Mat/Vct A–Z, MatAns, VctAns) | 1 200 elementi in tutto (≈ 9,4 KB reali, 18,8 KB complessi), 400 per matrice, lato ≤ 40 | 20 000 elementi (≈ 156 KB reali, 312 KB complessi), 10 000 per matrice, lato ≤ 999 |
| Conversazione AI | 30 messaggi | 30 messaggi |

### Blocco della versione 6 (v1.10.0)

In coda al blocco della versione 5, in little endian:

| Campo | Contenuto |
|---|---|
| `u8` | Input/Output: 0 Math, 1 Line |
| 26 × valore | Mat A…Mat Z |
| 26 × valore | Vct A…Vct Z |
| 3 × valore | MatAns, VctAns, ListAns |
| `u16` n | risultati lista/matrice/vettore della cronologia |
| n × (`u16` indice, valore, `u8` indicatori, forme esatte) | indice della riga (crescente), valore (elementi omessi per i risultati oltre 6×6/20 elementi), indicatori 1 = forme esatte presenti, 2 = da input decimale; una forma esatta per elemento nello stesso formato dei campi esatti di A–Z |

Un *valore* è `u8` tipo (`0xFF` = non definito, 1 lista, 2 matrice, 3 vettore),
`u16` righe, `u16` colonne, `u8` indicatori (1 = parti immaginarie, 2 =
elementi omessi), poi gli elementi `f64` per righe e, se presenti, le parti
immaginarie. La lettura controlla tipo, forma, numeri finiti e i limiti della
scheda (lato, elementi per matrice, elementi totali): un record non valido
viene rifiutato per intero e il workspace resta quello precedente
(`matrix_test`).

### Blocco della versione 7 (v1.11.0)

In coda al blocco della versione 6, in little endian. Le liste 1–6 restano
nel blocco della versione 4 (stessa posizione di prima).

| Campo | Contenuto |
|---|---|
| 6 × `u8` | Mode (0 Comp, 1 Dec, 2 Hex, 3 Bin, 4 Oct), Simplify (0 Auto, 1 Manual), separatore CSV (`,` `;`), simbolo decimale CSV (`.` `,`), XList e YList di Statistics (0–25) |
| 20 × (`u16` n, n × `f64`) | List 7…List 26 |
| 26 × stringa | sottonomi delle liste (≤ 8 caratteri ASCII stampabili, niente `"`) |
| 55 × (`u8` presente, forme esatte) | forme esatte di Mat A–Z, Vct A–Z, MatAns, VctAns, ListAns: se presente, una forma per elemento (≤ 64 elementi, valore reale), nello stesso formato dei campi esatti di A–Z |
| `u16` n, n × (`u16` indice, `u8` base, `i64` numeratore, `i64` denominatore, `u32` fattore, `u8` indicatori) | righe della cronologia con base Base-N, frazione non ridotta (▶Simp, Simplify Manual) o comando grafico (indicatore 1) |
| `u8` n, n × (`u8` tipo, stringa, stringa, `u8` colore, `u8` stile) | grafici dei comandi (Y=, r=, X=, Param; al massimo 10) |

La lettura controlla ogni campo (valori ammessi, separatore ≠ decimale,
forme esatte coerenti con i valori memorizzati, budget di tutte le liste,
indici crescenti): un record non valido viene rifiutato per intero.

### Blocco della versione 9 (v1.13.0)

In coda al blocco della versione 8 (EQUATION, sotto), in little endian.

| Campo | Contenuto |
|---|---|
| 3 × `u8` | List File attivo (0–5), Sub Name (0/1), tipo dell'ultima regressione (`stats::RegType`, 0xFF = nessuna) |
| 2 × (`f64`, forma esatta, `u8` usata) | variabili r e θ |
| 6 × (26 × (`u16` n, n × `f64`), 26 × stringa) | List File 1–6: liste e sottonomi; lo slot del file attivo è vuoto (le sue liste sono List 1–26 dei blocchi precedenti) |
| 20 × stringa | function memory f1–f20 (≤ 255 caratteri, sintassi verificata) |
| 20 × stringa | Str 1–20 (≤ 255 caratteri) |
| 24 × `f64` | D Start, D End, D pitch, R Start, R End, a0…c2, anStart, bnStart, cnStart, n, I%, PV, PMT, FV, P/Y, C/Y |
| stringa | formula an+1 (≤ 255 caratteri) |
| 55 × (`u8` presente, bit) | celle digitate come decimali di Mat A–Z, Vct A–Z, MatAns, VctAns, ListAns (un bit per elemento) |
| `u16` n, n × (`u16` indice, `i8` ENG, `u8` k, k × stringa, stringa) | righe della cronologia con lo spostamento ENG, i risultati di ◢ e il risultato stringa |

La vista di una riga (`u8` del blocco della versione 2) ammette dalla
versione 9 i valori 8 (ENG), 9 (►r∠θ) e 10 (►a+bi). La lettura controlla
ogni campo e il budget di tutte le liste di tutti i file: un record non
valido viene rifiutato per intero (`run_matrix_v112_test`, record troncati).

**Regola della v1.13.1** (E01 di [reports/ERRORI_v1.13.1.md](reports/ERRORI_v1.13.1.md)):
un record si accetta solo se il record scritto al salvataggio successivo si
rilegge. I blocchi delle versioni precedenti hanno quindi gli stessi
controlli dei blocchi recenti: coefficienti di EQUATION finiti (blocco
v1–v7), equazione del Solver di al più 255 caratteri, elementi delle liste
finiti (blocchi v1–v8). Prima un record v1–v8 con questi dati veniva
caricato, ma il record v9 salvato subito dopo era rifiutato all'avvio
successivo (workspace azzerato). Il formato non cambia (versione 9); i record
validi si leggono come prima (fixture v1.6.0–v1.12.0); il fuzzing
(`tools/fuzz/fuzz_workspace.cpp`) controlla l'andata e ritorno di ogni record accettato.

### Blocco della versione 10 (v1.14.0, 3D Graph)

In coda al blocco della versione 9; dalla versione 10 il blocco 3D della
versione 5 (dopo il byte dell'archivio dei file) non viene più scritto.

| Campo | Contenuto |
|---|---|
| `u32` n, n byte | stato del 3D Graph codificato con `g3d::encode` (≤ 16 KB, sotto) |
| `f32` | zoom (0,05–20) |
| `u8` | 3D V-Win usate (bit k = memoria k+1, < 64) |
| 6 × (`u32` n, n byte) | 3D V-Win 1–6 (`g3d::encodeWindow`) |
| 20 × (`u32` n, n byte) | 3D G-Mem 1–20 (`g3d::encode`, vuota = libera; in tutto ≤ 12 KB sul Pico 2 W, 64 KB sulla Plus) |

`g3d::encode` (`graph3d_model.cpp`): `u8` formato (1); per ognuna delle tre
funzioni `u8` tipo (0 nessuno, 1 Z=, 2 Param, 3 Rot X, 4 Rot Y, 5 Line,
6 Plane, 7 Sphere, 8 Cylinder, 9 Cone), `u8` selezione, `u8` modulo dei
coefficienti, `u8` Line Color, `u8` Area Color, 3 stringhe (`u16` + byte, ≤
1000), 9 × `f64` coefficienti; poi la finestra (12 × `f64`: X, Y, Z, S, T
min/max, θ, φ; 4 × `u8`: Xgrid, Ygrid, Sgrid, Tgrid) e il Setup (`u8` Axes
1 | Box 2 | Label 4, `u8` Plot/LineCol). `g3d::encodeWindow` è `u8` formato (1)
più la stessa finestra. La lettura controlla ogni campo con le regole del
manuale (modelli validi secondo 16-10…16-12, colori non entrambi Clear, finestra
valida, Param con tre espressioni, lunghezze, budget): un record non valido è
rifiutato per intero.

Conversione dei record v5–v9: le superfici Z1–Z3 diventano grafici Z= con la
stessa selezione (righe vuote: nessun grafico), la finestra X/Y/Z resta, la
griglia in celle (5–128) diventa Xgrid = Ygrid = celle + 1 punti (al più 50),
yaw e pitch diventano θ = −(yaw + 90°) e φ = 90° − pitch (la stessa
orientazione), lo zoom resta. Con valori oltre 1E98 (accettati dalla v1.9.0)
si usa la finestra iniziale con la stessa vista.

### Coda della versione 11 (v1.15.0): sezioni TLV

In coda al blocco della versione 10.

| Campo | Contenuto |
|---|---|
| `u16` | numero di sezioni (≤ 64) |
| per sezione: `u16` | id (`0x0001`–`0x00FF` sezioni comuni, `0x0100` + AppId la sezione di una modalità) |
| `u16` | versione della sezione |
| `u32` n, n byte | dati (n ≤ 4 MB e dentro il record) |

Regole (`serializeWorkspace`/`deserializeWorkspace`, `src/workspace.cpp`;
codifiche in `src/workspace_sections.cpp`):
- le sezioni sono scritte in ordine di id crescente; id ripetuti o fuori
  ordine, lunghezze oltre il record o oltre 4 MB, più di 64 sezioni o byte in
  più dopo l'ultima rendono il record **non valido** (si usa l'altro slot);
- una sezione con id conosciuto e versione ≤ quella del firmware è decodificata
  dalla sua codifica (dati non validi: record non valido);
- una sezione **sconosciuta** o di una **versione più nuova** finisce in
  `Workspace::preservedSections` e viene riscritta byte per byte; se una
  codifica conosciuta ha lo stesso id, la sezione conservata più nuova vince
  (i dati del firmware successivo non si perdono);
- RESET (SYSTEM) cancella anche le sezioni conservate.

Nella v1.15.0 nessuna modalità nuova è disponibile, quindi il firmware non
scrive sezioni proprie (la coda è `u16 0`); il Pico 2 W e la Plus conservano
comunque quelle che trovano.

#### Sezione `0x0102` eActivity (v1.16.0, versione 1, entrambe le schede)

Scritta solo quando c'è qualcosa da ricordare (cartella, ultimo file o dati
salvati); un record senza questa sezione è quello di prima della v1.16.0.

| Campo | Contenuto |
|---|---|
| `u16` n, n byte | cartella dell'elenco sotto `PICOCALC/EACT` (vuota = radice, al più 3 livelli) |
| `u16` n, n byte | ultimo documento aperto (`NOME.pceact`) |
| `u32` n, n byte | memorie Mat/Vct/List **del menu principale** mentre un documento è aperto (codifica a parti, [FILE_FORMATS.md](FILE_FORMATS.md)) |
| `u32` n, n byte | parti del workspace **del documento** mentre una striscia è aperta |

Con un documento aperto il workspace contiene le memorie del documento
(manuale 10-9) e la sezione quelle del menu principale; con una striscia
aperta il workspace contiene i dati della striscia e la sezione quelli che
c'erano prima. Alla lettura del record i dati salvati vengono **rimessi a
posto** (prima le parti della striscia, poi le memorie) e i due campi si
svuotano: dopo un'interruzione di alimentazione si ritrovano i dati del menu
principale; le modifiche non salvate del documento si perdono, come sulla
fx-CG50. Un errore in questo ripristino non rende il record non valido.

### Versione 12 (v1.17.0, solo Pimoroni Pico Plus 2 W): firma e CRC per sezione

La Plus scrive la versione **12**; il Raspberry Pi Pico 2 W, congelato, scrive
ancora la versione 11. Differenze dalla versione 11:

| Posizione | Campo | Contenuto |
|---|---|---|
| subito dopo `u16` versione | `u16` n, n byte | **firma** del firmware che ha scritto il record: `"<scheda> <versione>"`, per esempio `pico_plus_2w 1.17.0` (≤ 64 byte; `Workspace::recordOrigin` dopo la lettura) |
| coda TLV, per sezione, dopo `u32` n | `u32` | **CRC-32** dei dati della sezione |

Sezioni delle modalità Base (id `0x0100 + AppId`, versione 1, codifiche in
`src/workspace_sections.cpp` con `include/mode_codec.hpp`; contenuto dei campi
come nei file, [FILE_FORMATS.md](FILE_FORMATS.md)):

| Id | Modalità | Contenuto |
|---|---|---|
| `0x0103` | Spreadsheet | **v1.29.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge): `u8` impostazioni (Auto Calc spento, Show Cell Form, Move Right, da salvare, già scritto sulla scheda, «solo nome»), cursore, prima riga e colonna visibili, nome del file, CRC dell'ultima scrittura, poi le celle, le condizioni e i grafici come nel `.pcsheet` v2 ([FILE_FORMATS.md](FILE_FORMATS.md)). I valori delle formule ci sono solo se le celle restano entro 448 KB: altrimenti si ricalcolano all'ingresso. Un foglio ancora più grande, già scritto sulla scheda, sta nel record solo per nome |
| `0x0105` | Dyna Graph | **v1.26.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge): `u8` Dynamic Var A–Z, `u8` Stop, `u8` velocità (0–3, 3 = Stop&Go), `u8` Locus, `u8` Y=Draw Speed, `u32` righe selezionate per Dyna (bit 0–19), `u8` riga della lista, `str` funzione propria della v1 non ancora adottata (vuota), `u8` Dynamic Graph Memory usata e, se 1, la memoria come nel `.pcdyna` v2 ([FILE_FORMATS.md](FILE_FORMATS.md)). Le funzioni sono quelle di Graph; Start/End/Pitch restano le variabili di modo della v1.13.0. Dalla **v1**: funzione, coefficiente, tipo e velocità; la funzione si adotta nella prima riga libera della lista. La v1.25.0 conserva la sezione v2 senza leggerla (sezione più recente) |
| `0x0107` | Recursion | tipo, formula an+2, Σan (an+1, Start, End, a0, a1 restano nelle variabili di modo) |
| `0x0108` | Conic Graphs | **v1.27.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge): `u8` tipo (0 RECT, 1 POL, 2 PARAM), 3 × `u8` riga della lista di ogni tipo, 9 × `f64` valori A B C D E H K P R (finiti), `f64` Step di Modify (> 0), `u8` colore (0–6, colori di Graph), `u8` disegnato (0/1, striscia Conics Graph). Dalla **v1**: `u8` modello 0–5 e `f64` A, B, H, K, R (il modello 5 diventa R9 con A e B scambiati). La v1.26.0 conserva la sezione v2 senza leggerla (sezione più recente) |
| `0x010A` | Program | **v1.21.0: versione 3** (il primo byte; la 1 della v1.17.0 e la 2 della v1.20.0 si leggono): ultimo file (percorso sulla SD), riga e colonna del cursore, linguaggio del file senza nome (SET UP › Linguaggio), fino a 8 file recenti, cartella aperta, URL dell'indice delle librerie, migrazione già proposta, ordinamento dell'elenco; dalla versione 3 numeri di riga (u8), ricerca con le maiuscole (u8) e la riga e la colonna (u32, u32) di ogni file recente (RECENT). I programmi non sono nel record: stanno sulla microSD ([§ Programmi e librerie](#programmi-e-librerie-sulla-microsd-v1200)) |
| `0x010B` | Financial | **v1.28.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge): `u8` SET UP (bit 0 BEGIN, bit 1 Date Mode 360, bit 2 Semi), `u8` Graph Color (0–6, Black…Yellow), `u8` pagina (0 menu … 9 Bond), `u8` schermata del menu (0/1), `u8` ultimo calcolo (0–31), `f64` n, I%, PV di Simple, I% di Cash, `u8` Csh = List n (1–26), `f64` PM1, PM2, n e I% di Conversion, Cst, Sel, Mrg, data d1 e d2 di Days (`u16` anno 1901–2099, `u8` mese, `u8` giorno 1–31), `f64` D, `f64` n, I%, PV, FV, j, Y−1 di Depreciation, date d1 e d2 di Bond, `f64` RDV, CPN, PRC, YLD, `u16` flussi della v1 da portare in List 1 (≤ 999) e `f64` per flusso; solo numeri finiti. Le variabili TVM restano in VARS › FINANCE. Dalla **v1**: BGN/END, SMPL, flussi di cassa (in List 1 alla prima apertura se è vuota), PM1/PM2, CNVT, date. La v1.27.0 conserva la sezione v2 senza leggerla (sezione più recente) |
| `0x010D` | Link | **v1.31.0: versione 2**: `u8` cavo (0 USB, 1 USB C-C), `u8` Wakeup, `u8` formato di CAPTURE (0 `.pcpict`, 1 `.bmp`), poi i campi della 1 (ultimo pacchetto ricevuto e statistiche; la 1 si legge). La v1.30.0 la conserva senza leggerla |
| `0x0003` | sezione comune (v1.31.0): System | versione 1: `u8` Auto Power Off, `u8` Backlight Duration, `u8` lingua dei messaggi, `u8` lingua dei menu, `u8` batteria, `u8` prima configurazione da fare, `u8` Examination in corso, `str` User Name, `str` Organization (≤ 19), `u8` password presente, 16 byte di sale, 32 byte di impronta. La v1.30.0 la conserva senza leggerla |
| `0x0005` | sezione comune (v1.36.0): tipo di Examination | versione 1: `u8` 1 UK, 2 NL, 3 Texas; scritta solo durante uno di questi esami (senza la sezione l'esame è IB). La v1.35.0 la conserva senza leggerla e riapre l'esame unico di prima |
| `0x0110` | Geometry | **v1.19.0: versione 2** (il primo byte; la 1 della v1.17.0 si migra): oggetti con definizioni e genitori, blocchi, animazioni, tracce, tabella, opzioni, vista, sfondo, contatori ([FILE_FORMATS.md](FILE_FORMATS.md#costruzioni-di-geometry-pcgeo-versione-2-v1190)) e il nome del file |
| `0x0111` | Picture Plot | **v1.30.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge): `str` percorso dell'immagine aperta (vuoto: nessuna; la prossima volta la lista dei file), `u8` tipo (0 nessuna, 1 `.pcpict`, 2 `.pcbook`), `u32` CRC dei dati dell'immagine, `u8` stato (bit 0 da salvare, bit 1 un'immagine è già stata aperta), `u16` fotogramma mostrato (< 30), `u8` schermate aperte per G⇔T (bit 0 AXTRANS, bit 1 Plot List), poi gli stessi campi del `.pcplot` v2 ([FILE_FORMATS.md](FILE_FORMATS.md)). Le immagini non sono nel record: si rileggono dalla microSD entrando. Dalla **v1**: sfondo per nome (in `PICT` o `CAPT`), finestra, punti, regressione (ricalcolata). La v1.29.0 conserva la sezione v2 senza leggerla (sezione più recente) |
| `0x0114` | Python | **v1.22.0: versione 2** (il primo byte; la 1 della v1.17.0 si legge, la sua storia della SHELL si scarta): cartella aperta nell'elenco di `CODE/PY` (≤ 255 byte), ultimo script (≤ 255), migrazione di `PICOCALC/PY` già proposta (u8). Gli script non sono nel record: stanno sulla microSD in `PICOCALC/CODE/PY` |
| `0x0101` | Statistics (v1.18.0) | StatGraph1–3 (tipo, liste, frequenza, marcatore, colore, Color Link, outlier, Pie, Bar, Start/Width), SET di CALC (1Var XList/Freq, 2Var Freq; 2Var XList/YList restano in `Settings`), SET UP (Stat Wind, Resid List, Q1Q3 Type), colori e formule delle 26 liste, risultati dell'ultimo calcolo (VARS › STAT); solo numeri finiti. **v1.36.0: versione 2**, scritta solo se si usano i colori delle parti dei grafici o Color Link nuovo; la 1 si legge |
| `0x0002` | sezione comune (v1.29.0): colori dei dati delle liste | scritta solo se ce ne sono: `u16` liste e per ognuna, in ordine crescente, `u16` List File × 26 + lista, `u16` lunghezza (1–999) e un `u8` colore per dato (0–6: Blue, Red, Magenta, Green, Cyan, Yellow, Black). La scrive STORE di Spreadsheet, la mostra l'editor di Statistics; la `0x0101` non cambia e i firmware più vecchi conservano la `0x0002` senza leggerla |
| `0x0117` | Distribution | **v1.32.0: versione 2** (il primo byte; la 1 della v1.18.0 si legge): `u8` riga della scelta (0–7), `u8` Grid, `u8` Axes, `u8` Label, `u8` L.List = 0, `u8` V-Window dello sfondo, `u8` schermata della striscia (0–2); per ognuna delle 8 distribuzioni (ordine Normal, t, χ², F, Binomial, Poisson, Geometric, Hypergeometric) `u8` Tail (0 X≤, 1 ≤X≤, 2 X≥, 3 X=), `u8` colore, 6 × `f64` (x, Lower, Upper, tre parametri); poi la codifica della **versione 1**: funzione scelta, Tail, Data, liste, Save Res, ultimo risultato, parametri di ogni funzione usata. Dalla **v1** i parametri usati passano alla distribuzione corrispondente e le 24 funzioni restano uguali. La v1.31.0 conserva la sezione v2 senza leggerla |
| `0x0118` | CAS (v1.33.0, solo Plus) | **versione 2** (v1.34.0) solo se il foglio ha passaggi o studi: ogni riga porta in più le voci (legame, titolo, testo, secondo testo, nota) e i dati del grafico; altrimenti si scrive ancora la 1, che la v1.33.0 legge. Versione 1: `u8` versione, opzioni (variabili reali, + C), nome dell'ultimo `.pccas`, Ans, definizioni (nome, parametri, testo), righe del foglio (input, variabile scelta, risultato, decimale, messaggio, note, S⇔D). Solo **testo canonico**, nessun oggetto di Giac. Limiti: 60 righe, 52 definizioni, un risultato oltre 12 000 caratteri resta «da calcolare», 96 KB in tutto (oltre, si lasciano le righe più vecchie). Una sezione rovinata si scarta intera |
| `0x0104` | Graph (v1.22.1) | Dual Screen di Graph: `u8` modo (0 Off, 1 G+G, 2 GtoT), V-Window del sotto-schermo (9 × `f64`, controllata come la V-Window), 20 × `u8` indicatori (0 principale, 1 «S» solo sotto, 2 «E» entrambi), `u8` tipo della tabella del GtoT (Y=, r=, Param), `u16` righe (≤ 999) + `f64` valori finiti |
| `0x0106` | Table (v1.22.1) | `u8` Dual Screen T+G (0 Off, 1 On) |
| `0x0113` | Conversion (v1.22.1) | `u8` numero dei tassi (16) e i tassi (`f64` ≥ 0, unità per 1 EUR; 0 = non impostato), `f64` DPI (0–100 000], `f64` massa molare (0–1E9], `u8` recenti (≤ 8) ciascuno con `u16` voce (tipo << 8 \| indice: 0 grandezza, 1 formato, 2 valute), `u16` da, `u16` a, `i8` prefisso da, `i8` prefisso a (−1…63), `u16` + testo del valore (≤ 64), `u8` preferiti (≤ 16) con `u16` voce |

Una modalità scrive la sua sezione solo quando lo stato è diverso da quello
iniziale. Regole di lettura in più rispetto alla versione 11:
- una sezione con il **CRC sbagliato**, o con il CRC giusto ma che la sua
  codifica non accetta, viene **isolata**: non entra nel workspace, la
  modalità riparte dai valori iniziali, l'id va in `Workspace::damagedSections`
  e all'avvio compare «Data ERROR: dati danneggiati di <modalità>: ripartono
  dai valori iniziali»; il record viene riscritto senza la sezione al primo
  salvataggio. Le altre sezioni e il blocco fisso si leggono normalmente;
- gli errori di struttura (id fuori ordine, lunghezze oltre il record, byte in
  più) rendono ancora non valido l'intero record (si usa l'altro slot);
- un record v11 della v1.16.0 si legge come prima (migrazione verificata con la
  fixture `tests/fixtures/workspace_v1_16_0.inc` in `workspace_v117_test`) e
  viene riscritto come v12 al primo salvataggio.

Parti delle strisce di eActivity (v1.17.0): oltre alle parti 1–7 della v1.16.0,
la parte `0x40 + AppId` contiene la sezione di una modalità Base nella stessa
codifica; resettarla rimette la modalità ai valori iniziali.

**Limite noto: ritorno a una versione precedente.** Un firmware fino alla
v1.16.0 non conosce la versione 12 e rifiuta il record (come per i ritorni
indietro delle versioni precedenti): parte con i valori iniziali e, al primo
salvataggio, scrive un record v11 al posto di quello v12. Prima di tornare alla
v1.16.0 sulla Plus conviene copiare i dati con MEMORY › BACKUP (v1.31.0; prima,
con Link e `tools/picocalc_link.py receive`); se si torna alla v1.17.0 prima che il
firmware vecchio abbia salvato, il record v12 è ancora lì e si legge. Il
Raspberry Pi Pico 2 W non è interessato (scrive sempre la versione 11).

**v1.19.0, ritorno alla v1.18.0 sulla Plus.** La v1.18.0 non conosce la
versione 2 della sezione `0x0110` (Geometry): la **isola** («Data ERROR: dati
danneggiati di Geometry»), Geometry riparte vuota e il resto del record si
legge; al primo salvataggio la sezione sparisce. Prima di tornare indietro
conviene salvare la costruzione con File › Save as (il `.pcgeo` versione 2 si
riapre tornando alla v1.19.0).

**v1.20.0, ritorno alla v1.19.0 sulla Plus.** La v1.19.0 non conosce la
versione 2 della sezione `0x010A` (Program): la isola («Data ERROR: dati
danneggiati di Program») e Program riparte dai valori iniziali; i programmi
convertiti restano sulla SD in `PICOCALC/CODE` (la v1.19.0 non li vede: usa
ancora `PICOCALC/PROG`, che la migrazione «originali tenuti» lascia al suo
posto).

**v1.21.0, ritorno alla v1.20.0 sulla Plus.** La v1.20.0 non conosce la
versione 3 della sezione `0x010A`: la isola («Data ERROR» di Program) e
Program riparte dai valori iniziali (SET UP, recenti); i programmi restano
sulla SD. Tornando alla v1.21.0 la sezione si rilegge.

**v1.22.0, ritorno alla v1.21.0 sulla Plus.** La v1.21.0 non conosce la
versione 2 della sezione `0x0114` (Python): la isola («Data ERROR» di Python)
e Python riparte dai valori iniziali; gli script restano sulla SD in
`PICOCALC/CODE/PY` (la v1.21.0 non li vede: la sua modalità Python usa ancora
`PICOCALC/PY`, che la migrazione «originali tenuti» lascia al suo posto).
Tornando alla v1.22.0 la cartella e l'ultimo script si rileggono.

**v1.22.1: sezioni nuove della Plus.** Le preferenze di CONVERSION (`0x0113`)
e il Dual Screen di Graph (`0x0104`) e di Table (`0x0106`) sono **sezioni
nuove** della versione 1, scritte solo quando lo stato non è quello iniziale:
un record senza queste funzioni resta byte per byte quello della v1.22.0 salvo
la firma (verificato con il record reale della v1.22.0 in
`workspace_v1221_test`). Il branch della v1.14.0 di CONVERSION metteva le
preferenze in coda a un record «v10», numero già usato dalla v1.14.0 di `main`:
nella v1.22.1 non esiste un record v10 di CONVERSION. Il Raspberry Pi Pico 2 W
congelato non scrive queste sezioni e conserva intatte quelle che trova.

**v1.22.1, ritorno alla v1.22.0 sulla Plus.** La v1.22.0 non conosce le tre
sezioni: le **conserva intatte** (`preservedSections`) e le riscrive al
salvataggio, senza isolarle e senza perdite; tornando alla v1.22.1 si
ritrovano tassi, preferiti, recenti e Dual Screen. Verificato con la v1.22.0
vera (fixture `tests/fixtures/workspace_v1_22_1_back.inc`, scritta dai
sorgenti del tag `v1.22.0`). Le immagini `.pcpict` versione 2 (a due livelli)
e le cartelle sotto `PICOCALC/PICT` non si aprono con la v1.22.0 (immagine
«creata da una versione più recente»): prima di tornare indietro conviene
salvare di nuovo le immagini senza livelli (Esporta BMP) o tenerle nella radice.

## Record scritto da un'altra versione (v1.36.0, le due schede)

All'avvio si legge lo slot più recente; se è integro ma questa versione non lo sa leggere (l'ha scritto un
firmware più nuovo) si prova quello precedente. In quel caso i **salvataggi si sospendono**: un avviso lo dice a
ogni avvio, i dati nuovi non si sovrascrivono e basta reinstallare la versione che li ha scritti. Se invece si
vuole ricominciare, SYSTEM › RESET li cancella e fa riprendere i salvataggi. Fino alla v1.35.0 si partiva vuoti,
e due salvataggi cancellavano tutto.

## Programmi e librerie sulla microSD (v1.20.0)

Solo **Pimoroni Pico Plus 2 W**. I programmi di Program sono **file sorgente
standard** sulla microSD, senza righe aggiunte; la flash tiene solo la sezione
`0x010A` del record (impostazioni, file recenti, cursore). Uso:
[PROGRAM.md](PROGRAM.md), [LIBRARIES.md](LIBRARIES.md).

```
PICOCALC/CODE/C | CPP | CS | JAVA | PY   programmi per linguaggio; una cartella = un progetto
                                         (PY: gli script della modalità Python, v1.22.0; le cartelle sono cartelle)
PICOCALC/CODE/.passwords                 password: percorso -> SHA-256 di "picocalc-code:" + password
PICOCALC/LIB/<LING>/<nome>/              librerie installate (library.json + file)
PICOCALC/LIB/IMPORT/                     repository copiato dal PC o ricevuto da Link
PICOCALC/LIB/.cache/index.json           ultimo indice scaricato
PICOCALC/LIB/.tmp/                       scaricamenti in corso e giornale dell'installazione
PICOCALC/LIBDATA/<LING>/<nome>/          file scritti dalle librerie
```

- **Scritture atomiche** (`files::writeAtomic`): file temporaneo, verifica,
  rinomina; vale per i salvataggi dell'editor (anche dei blocchi dei file
  grandi, con `Store::spliceBlock` che ricopia il file a pezzi), le password,
  il giornale delle librerie e i file scritti dai programmi (alla chiusura).
  `code_store_test` interrompe ogni operazione dopo ogni byte scritto e
  controlla che resti il file vecchio o quello nuovo, completo.
- **Stati**: senza SD «Inserire la scheda SD» (v1.21.0: NEW apre un file
  senza nome), SD piena «SD piena: liberare spazio», SD protetta
  dall'interruttore «SD in sola lettura (protezione)» (v1.21.0: dopo una
  scrittura rifiutata l'archivio prova a scrivere `CODE/.probe` e lo cancella;
  il livello dei file comune con il Pico 2 W non cambia), SD tolta durante
  un'operazione «errore di lettura/scrittura della SD»; nessuna operazione
  lascia file aperti.
- **Nomi**: 1–40 caratteri `A-Z a-z 0-9 _ - .`, niente punto iniziale; i
  file Java nuovi hanno il nome di una classe (identificatore non riservato).
- **Progetti**: una cartella di primo livello in `CODE/<LING>`; in Java i
  pacchetti sono sottocartelle (`util/Util.java` con `package util;`).
- **Migrazione dalla v1.17.0**: i `.pcprog` di `PICOCALC/PROG` (flash
  interna o SD; la prima riga `// pcprog: C|C++|C#` sceglie il linguaggio e
  sparisce) e gli script di `PICOCALC/PY` diventano sorgenti in
  `PICOCALC/CODE/<LING>`; un file già convertito uguale si salta, un nome già
  usato da un altro file prende un suffisso (`HELLO_1.cpp`). v1.22.0: la
  modalità Python propone una volta la stessa migrazione solo per
  `PICOCALC/PY`; un nome che non si riesce a controllare (errore di lettura
  della SD) non si considera mai libero: NEW, COPY, MOVE e la migrazione non
  scrivono sopra un file.
- **Python** (v1.22.0): `import` cerca nella cartella dello script e nelle
  librerie di `PICOCALC/LIB/PY/<nome>` con i nomi **con le maiuscole** come
  CPython (FAT non le distingue); i sorgenti devono essere UTF-8; gli script
  non scrivono file.
- **Limiti**: editor 256 KB per intero, 4 MB a blocchi; interprete 256 KB
  per file e 1 MB per progetto (librerie comprese), 64 file per progetto;
  librerie 256 KB per file, 1 MB e 64 file per libreria.

## File delle modalità (v1.15.0)

Tipi, cartelle, intestazione e regole dei nomi: [FILE_FORMATS.md](FILE_FORMATS.md)
(dalla v1.16.0 anche il contenuto dei documenti eActivity `.pceact`).

## File CSV (v1.11.0)

`include/csv_io.hpp`: cartella `PICOCALC/CSV`, nomi di 1–8 caratteri
`A-Z a-z 0-9 _ -` con estensione `.csv`, sulla memoria scelta in SYSTEM
(microSD o flash interna, stessa interfaccia `files::FileSystem`; v1.23.0:
sulla Pimoroni Pico Plus 2 W sempre la microSD).

| Regola | Dettaglio |
|---|---|
| Separatore / decimale | `,` o `;` / `.` o `,` (impostazione globale; `,` + `,` rifiutato) |
| Righe | CR, LF o CRLF; righe vuote finali ignorate; riga 1 con virgolette = intestazione ignorata; tabulatore non ammesso |
| Valori | numeri reali (`1`, `-2.5`, `1e+20`, `2,5` con decimale `,`); campi vuoti ammessi in fondo a una colonna di lista |
| Scrittura | `files::writeAtomic` (`.tmp`, CRC, `.bak`, rinomina); `csv::load` esegue prima `files::recover` sulla cartella |
| Dimensione massima letta | (max(elementi delle liste, elementi di una matrice)) × 24 byte + 4 KB: ≈ 484 KB sulla Plus, ≈ 41 KB sul Pico 2 W |
| Errori | `Storage ERROR` (scheda assente, file mancante, I/O), `Format ERROR` (testo non numerico, celle vuote nel mezzo, file vuoto o binario, tabulatore), `Dimension ERROR` (righe/colonne oltre i limiti), `Memory ERROR` (budget delle liste), `Complex Number In Data` (salvataggio di un elemento complesso) |

`internal_fs_test` e `lists_csv_test` provano il salvataggio con
interruzione di alimentazione in decine di punti sulla flash interna: dopo il
riavvio il file è quello vecchio o quello nuovo, mai un misto, e non restano
`.tmp`/`.bak`.

I tratti PEN dello SKETCH hanno un limite complessivo di 1200 punti; con 20
funzioni, 20 memorie grafiche piene e 64 elementi SKETCH lo stato GRAPH resta
sotto 60 KB (`graph_app_test`). Se il record supera comunque la capacità,
l'autosalvataggio mostra "Memoria flash piena: N KB > M KB (cancella memorie
grafiche, SKETCH, chat)". Se manca la memoria per serializzarlo compare
"Memory ERROR: salvataggio non riuscito" (prima della v1.9.0 l'eccezione
usciva dal ciclo principale).

## LittleFS sulla flash interna (v1.9.0; v1.23.0: solo Pico 2 W)

**v1.23.0**: sulla Pimoroni Pico Plus 2 W `LittleFsFileSystem` non è più
nel firmware (resta nei test sull'host, che scrivono le immagini della
v1.22.1); il LittleFS vecchio si legge solo con il lettore della migrazione
(sopra). Sul Pico 2 W tutto come prima.

`fx::files::LittleFsFileSystem` implementa `files::FileSystem` su LittleFS
v2.11.3 (blocchi da 4 KB, programmazione a pagine da 256 byte, cache 512 byte,
`block_cycles` 500 per il livellamento dell'usura):

- montato solo alla prima operazione (nessuna scrittura a ogni avvio);
  partizione vuota o estranea → formattata (non contiene altro);
- nomi confrontati senza distinguere maiuscole/minuscole ma conservati, come su
  FAT; `rename` rifiuta una destinazione esistente e `remove` una cartella non
  vuota, come il backend FatFs, così `writeAtomic()`/`recover()` funzionano
  uguali sulle due memorie;
- `internal_fs_test`: contratto completo, partizione piena, persistenza dopo lo
  smontaggio e **interruzione di alimentazione** in decine di punti di un
  salvataggio atomico: dopo il riavvio il file è sempre quello vecchio o quello
  nuovo, mai un misto, e non restano `.tmp`/`.bak`;
- DIAG la prova come la microSD (righe `INT`).

## Pila della microSD

```
GraphApp (graph_files.cpp)          progetti, PICT, sfondo, file manager
  └─ files::FileSystem               interfaccia: list, stat, openRead, openWrite,
     │                               remove, rename, makeDirs, freeSpace, status
     ├─ files::RamFileSystem         host: scheda in RAM con iniezione di guasti
     └─ files::FatFsFileSystem       FatFs R0.16 (third_party/fatfs)
          └─ sd::BlockDevice         settori da 512 byte
               ├─ sd::RamDisk        host: disco in RAM
               └─ sd::SdCard         protocollo SD in modalità SPI
                    └─ sd::SpiBus    trasporto
                         ├─ PicoSdBus   firmware: SPI0 del RP2350
                         └─ SimCard     host (sd_fatfs_test): scheda simulata
```

Ogni livello ha un'implementazione host, quindi il percorso completo
GraphApp → FatFs → protocollo SD è eseguito nei test senza hardware. Solo
`PicoSdBus` (poche righe sulle API `hardware_spi`/`hardware_gpio` del Pico SDK)
non è provato.

### Interfaccia `files::FileSystem`

Modellata sui servizi di FatFs, con esiti espliciti (`files::Status`):

| Esito | Significato / messaggio |
|---|---|
| `NoCard` | scheda assente o estratta ("Storage ERROR: scheda microSD assente") |
| `NotFound`, `Exists` | file o cartella mancante / già presente |
| `Full` | volume o directory pieni, anche a metà scrittura |
| `IoError` | errore di lettura/scrittura del dispositivo |
| `Corrupt` | file non valido |
| `Unformatted` | nessun volume FAT/exFAT sulla scheda ("scheda non formattata o file system non supportato: formattarla in FAT32 o exFAT dal computer") |
| `InvalidName`, `TooLarge`, `NotSupported` | nome non valido, file oltre i limiti, operazione non disponibile |

Operazioni di più alto livello (`file_store.cpp`): `readAll` con limite di
dimensione, `writeAtomic` (scrittura su `.tmp`, verifica del CRC, `.bak`,
rinomina) e `recover` per completare o annullare un salvataggio interrotto
(dettagli in [PCGRAPH_FORMAT.md](PCGRAPH_FORMAT.md#scrittura-atomica-e-recupero)).
v1.23.0 (E10, solo Plus): `writeAtomic` non scrive mai al posto di una
**cartella** con lo stesso nome (`Exists`, «nome gia' usato»; prima la
spostava in `<nome>.bak` con tutto il contenuto) e `recover` considera solo i
**file** `.tmp`/`.bak`: sulla microSD le cartelle le crea anche il PC.

### FatFs

FatFs R0.16 di ChaN, senza modifiche (provenienza e licenza in
`third_party/fatfs/README.md`), configurato in `third_party/fatfs/ffconf.h`:

| Opzione | Valore | Motivo |
|---|---|---|
| `FF_USE_LFN` | 1 (buffer statico) | estensioni lunghe (`.pcgraph`, `.pcpict`) |
| `FF_CODE_PAGE` | 437 | nomi ASCII |
| `FF_FS_EXFAT` | 1 | le microSD da 64 GB e oltre (SDXC) sono vendute in exFAT |
| `FF_LBA64` | 1 | settori a 64 bit e partizioni GPT (ammesso solo insieme a exFAT); le SD fino a 2 TB non ne hanno bisogno |
| `FF_FS_TINY` | 1 | un solo buffer di settore condiviso dai file (RAM) |
| `FF_FS_NORTC` | 1 | la PicoCalc non ha un orologio: data fissa 1/1/2026 |
| `FF_USE_MKFS` | solo host | i test formattano un disco in RAM; il firmware non formatta schede |

Le funzioni di I/O (`disk_status`, `disk_initialize`, `disk_read`,
`disk_write`, `disk_ioctl`) sono in `src/fatfs_store.cpp` e usano il
`BlockDevice` montato. Ogni operazione controlla la presenza della scheda: una
scheda estratta e reinserita viene reinizializzata e rimontata.

**Recupero dagli errori** (corretto nel collaudo della v1.8.0): se la scheda
viene estratta e reinserita *tra* due operazioni, il contatto del card detect
può non essere mai letto aperto; la scheda ha perso alimentazione e non
risponde più in modalità SPI. Prima la scheda restava "pronta" e ogni
operazione successiva falliva. Ora:

1. ogni comando senza risposta o con token di errore marca la scheda come non
   pronta (`SdCard::fail` → `reset`);
2. `FatFsFileSystem` esegue ogni operazione con `withVolume`: dopo un errore
   di I/O con la scheda non più pronta la reinizializza (CMD0…), rimonta il
   volume e ripete l'operazione **una volta**;
3. `files::readAll` ripete una volta la lettura completa dopo un errore di
   lettura transitorio (leggere non ha effetti collaterali).

Le scritture non vengono ripetute automaticamente: il salvataggio atomico
lascia intatto il file precedente e l'errore viene mostrato.

### Protocollo SD (SPI)

`sd::SdCard` segue la *SD Physical Layer Simplified Specification*:

1. ≥ 74 clock con CS alto a 400 kHz;
2. CMD0 (stato idle), CMD8 (tensione, distingue SD v2 da v1);
3. ACMD41 ripetuto fino a 1 s (con HCS per le v2), CMD58 per il bit CCS
   (indirizzamento a blocchi: SDHC/SDXC);
4. CMD16 (blocchi da 512 byte) per le schede a byte, CMD9 per la capacità
   (CSD v1 e v2);
5. clock a 12,5 MHz;
6. lettura CMD17 con attesa del token di dati, scrittura CMD24 con token,
   risposta di accettazione, attesa di fine programmazione e CMD13 (stato).

Timeout: 500 ms per le attese di pronto e di dati, 1 s per l'inizializzazione.
Schede MMC e accesso multiblocco (CMD18/CMD25) non sono implementati: ogni
settore è un comando separato (più lento ma sufficiente per file di qualche KB).

### PicoCalc: bus SPI0

Pin presi dai sorgenti ufficiali ClockworkPi (`Code/MP3Player/config.h`,
`Code/pico_multi_booter/boot.c`):

| Segnale | GPIO |
|---|---|
| SCK | GP18 |
| MOSI | GP19 |
| MISO | GP16 (pull-up) |
| CS | GP17 |
| Card detect | GP22 (basso = scheda inserita, pull-up interno) |

Pin, polarità del card detect e pull-up verificati sui sorgenti ufficiali
(`pico_multi_booter/boot.c`: `!gpio_get(SD_DET_PIN)` con pull-up); il loro
`sd_boot` usa ~15,6 MHz, il firmware 12,5 MHz.

**Da collaudare su PicoCalc fisica** (procedura in
[HARDWARE_TEST_v1.8.0.md](HARDWARE_TEST_v1.8.0.md)): inizializzazione con
schede reali (SDHC, SDXC exFAT), velocità, rilevamento dell'inserimento,
estrazione durante un salvataggio.

## Diagnostica sul dispositivo (SYSTEM → F2 DIAG)

`src/diagnostics.cpp` esegue sul dispositivo, senza toccare i dati
dell'utente: stato e descrizione della scheda (tipo SDSC/SDHC, capacità, FAT12/
16/32 o exFAT, cluster), tempo di inizializzazione e montaggio, spazio libero,
scrittura atomica di 64 KB con verifica CRC e velocità, lettura e confronto
byte per byte, salvataggio e rilettura di un progetto `.pcgraph`, rimozione
della cartella di prova `PICOCALC/DIAG`; poi i tempi di GRAPH. Ogni riga è
mostrata sullo schermo e stampata sulla seriale USB come `[DIAG] OK|FAIL ...`.
**v1.23.0 (Plus)**: la riga `INT` non scrive più nella flash: monta il
LittleFS della v1.22.1 in sola lettura e dice quanti file contiene e lo stato
della migrazione (in sospeso, finita, area libera); la prova `FLS` del settore
diagnostico (0xEFC000) è rimandata finché quel settore è l'ultimo blocco del
LittleFS vecchio; il gruppo MEM mostra il settore diagnostico, il workspace e
l'area della flash della v1.22.1.

## Immagini disco sul PC

- `board::host::FileDisk` (`src/platform/host/file_disk.*`): un `BlockDevice`
  su un file immagine.
- Simulatore: `PICOCALC_SD_IMAGE=scheda.img build/host/picocalc_sim ...` usa
  un'immagine FAT/exFAT (anche la copia di una scheda reale, es. con `dd`)
  tramite lo stesso FatFs del firmware.
- `build/host/sd_image_tool <immagine> put|get|ls|rm|mkdir|project|check|recover ...`
  scrive e legge file con il codice del firmware (`tools/sd_image_tool.cpp`);
  `sd_image_tool - sample FILE.pcgraph` crea un progetto di esempio.

## Test

| Suite | Cosa prova |
|---|---|
| `storage_test` | slot A/B, CRC, interruzione di alimentazione in ogni punto, round trip del record v4 |
| `run_matrix_test` | lettura del record v1.6.0 (fixture), V-Window legacy corretta senza perdere i dati |
| `graph_file_test` | codifica/decodifica di progetti, memorie e immagini; file danneggiati, troncati, di versione futura; `writeAtomic` e `recover` con guasti iniettati in ogni operazione (scrittura parziale, rinomina, rimozione, scheda estratta) |
| `sd_fatfs_test` | protocollo SD con schede simulate SDHC, SDv2 e SDv1 (CSD v1/v2, token, busy), formattazione FAT, nomi lunghi, salvataggio atomico, estrazione e reinserimento, scheda assente; scheda non formattata, scheda spenta e riaccesa tra due operazioni, errori di lettura permanenti e transitori, scritture rifiutate; dimensioni 0…300 000 byte ai bordi di settore e cluster, cartelle annidate, 150 file in una cartella, rinomina di sole maiuscole, nomi non validi, scheda piena con il file precedente intatto (302 controlli) |
| `graph_app_test` | progetti dal file manager: NEW, OPEN, SAVE, SAVE AS, RENAME, DELETE, scheda assente, scheda piena, ciclo completo 12.4 su `RamFileSystem` e sull'intera pila GraphApp → FatFs → protocollo SD → scheda simulata (con riavvio del firmware e scheda spenta/riaccesa), scheda non formattata, SYSTEM > DIAG |
| `sd_interop_test` | il codice del firmware scrive immagini FAT16, FAT32 ed exFAT create da `mkfs.fat`/`mkfs.exfat`; `fsck.fat`/`fsck.exfat` le trovano pulite; `mtools` rilegge i file byte per byte e scrive file (anche con nomi lunghi) che il firmware legge (41 controlli; saltato se gli strumenti non sono installati) |
| `flash_migration_test` (v1.23.0, Plus) | migrazione sul modello NOR: copia completa con le cartelle, ripetuta senza doppioni, conflitti e `FLASHOLD`/`FLASHOL1`, cartella che sulla SD è un file, file che sulla SD è una cartella e cartella con il nome del `.tmp` (E10), corrente tolta a ogni operazione e dopo n byte, record e superblocco interrotti, SD assente/piena/protetta/estratta, immagine da 1 MB, LittleFS vuoto, mai formattato, corrotto, `.tmp`/`.bak`, riferimenti del record, sezione `0x0001`, verifica che rifiuta un `.tmp` diverso con lo stesso CRC (E5), eActivity nella cartella dei conflitti con la sua immagine |
| `flash_migration_v1221_test` (v1.23.0, Plus) | la flash **reale** della v1.22.1 (fixture `littlefs_v1_22_1_plus.inc`) e il suo record: copia identica (SHA-256), i formati si riaprono, primo avvio dal firmware simulato |
| `legacy_readonly_test` (v1.23.0, Plus) | il lettore compilato con `LFS_READONLY` come nel firmware legge la stessa fixture senza scrivere |
| `storage_split_test` (v1.23.0, Plus) | 0 operazioni sulla SD per autosalvataggio, apertura delle modalità e cronologia; salvataggio e riapertura di ogni tipo dalla SD; SD assente, piena, protetta; file aperto con la SD estratta (E1) |

### Blocco della versione 8 (v1.12.0)

In coda al blocco della versione 7, in little endian. Il blocco di EQUATION
delle versioni 1–7 (in mezzo al record, coefficienti `f64`) non c'è più.

| Campo | Contenuto |
|---|---|
| `u8` | numero di incognite (2–6) |
| 42 × numero | coefficienti SIML, griglia 6×7 per righe (riga r, colonna c all'indice r·7+c) |
| `u8`, 7 × numero | grado (2–6) e coefficienti POLY dal grado più alto |
| stringa, 2 × `f64`, `u8` | equazione del Solver (≤ 255 caratteri), Lower, Upper (Lower < Upper), ultima variabile risolta (0 o `A`…`Z`) |
| 2 × `u8`, 7 × numero | grado (1–6) e relazione (0 >, 1 <, 2 ≥, 3 ≤) e coefficienti delle disequazioni |
| valore, `u8` presente, forme esatte | SimRes (matrice ≤ 6×7, vuota se non calcolata) con le forme esatte facoltative |
| valore, `u8` presente, forme esatte | PlyRes (matrice ≤ 6×1) |

Un *numero* è `u8` indicatori (1 = forma esatta, 2 = da input decimale),
`f64` parte reale, `f64` parte immaginaria e, se c'è la forma esatta, due campi
esatti (parte reale e immaginaria) nel formato di A–Z; la forma esatta deve
corrispondere al valore (tolleranza relativa 10⁻¹²), altrimenti il record è
rifiutato.

Migrazione dai record 1–7: ogni `f64` diventa un numero con la forma esatta
del decimale più corto che riproduce lo stesso double (nessuna perdita; non
interi segnati come decimali); le celle del sistema attivo n×(n+1) tornano
alla loro riga e colonna, le altre 42 − n(n+1) celle occupano nell'ordine le
posizioni libere della griglia; il valore iniziale del Solver (sempre per X)
diventa il valore della variabile X se X non era stata usata.
