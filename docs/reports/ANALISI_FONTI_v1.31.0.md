# Analisi delle fonti — v1.31.0: Memory, System e Link alla parità

Scritto **prima** del codice della v1.31.0 (fase 1). Obiettivo, **solo sulla
Pimoroni Pico Plus 2 W**: portare **Memory**, **System** e **Link** alla
parità completa con i capitoli 11 «Memory Manager», 12 «System Manager» e 13
«Comunicazione di dati» della fx-CG50. Link passa da Base ad **Available**;
Memory e System, oggi segnate Available senza una tabella di parità, lo
restano solo con questa tabella completa.

Il **Raspberry Pi Pico 2 W resta congelato**: immagine identica alla v1.30.0
salvo i byte della versione e della data, stessi simboli
(`arm-none-eabi-nm`), schermate identiche, `architecture_test` verde con le
23 modalità. Memory e System esistono anche sul Pico 2 W: i loro sorgenti di
oggi restano nel ramo `#else`, il codice nuovo è in file compilati solo per la
Plus.

Regole che non cambiano ([CONTINUE.md](../../CONTINUE.md)): documenti,
commenti e messaggi in italiano; il manuale solo come descrizione del
comportamento (nessun testo, codice o grafica di Casio oltre ai nomi dei
comandi, dei menu e dei messaggi); un test per voce; Available solo con la
tabella completa; nessun «TESTED ON HARDWARE» senza prova fisica; schermate
nuove dalla **467**; prove su hardware dalla **HW-551**.

Le risposte del proprietario sono nella
[§10](#10-domande-per-il-proprietario-una-sola-richiesta-prima-della-fase-2); le
voci che dipendono da una risposta hanno il segno (D-n).

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `b4b5bdf` (v1.30.0, merge della PR #15) | punto di partenza; build di riferimento delle due schede nel worktree `/home/user/ref130` (fase 0) |
| 2 | CONTINUE.md, docs/ROADMAP.md, docs/LINK.md, docs/STORAGE.md, docs/FILE_FORMATS.md, ANALISI_FONTI e SVILUPPO v1.30.0 (metodo) | regole, struttura |
| 3 | `memory_app.cpp`, `system_app.cpp`, `link_app.cpp`, `link_protocol.hpp/.cpp`, `workspace.hpp/.cpp`, `workspace_sections.cpp`, `file_store.hpp`, `typed_files.hpp`, `board_pico.cpp`, `main_pico.cpp`, `firmware.cpp`, `tools/picocalc_link.py` | stato nella v1.30.0 (§3) |
| 4 | **Guida dell'utilizzatore fx-CG50, software 3.00, italiano**, letta dalla storia di git (`git show b527364:fx-CG50_Soft_IT.pdf`) nello scratchpad, **mai ricommittata**; testo con `pdftotext -layout` e pagine guardate come immagini | **capitoli 11** (11-1…11-13 = PDF 420–432), **12** (12-1…12-8 = PDF 433–440), **13** (13-1…13-16 = PDF 441–456) per intero; rimandi 1-38/1-39 (CAPTURE, PDF 45–46), α-7…α-9 (messaggi, PDF 559–561), β-1…β-4 (Examination, PDF 568–571) |
| 5 | Pico SDK 2.2.0 e TinyUSB inclusi (`pico_stdio_usb`, classe MSC) | fattibilità di USB Flash (Q14), letta nel codice, **mai provata** |
| 6 | Forum ClockworkPi: [alimentazione e ricarica](https://forum.clockworkpi.com/t/new-picocalc-battery-charging/22330), [nuovo BIOS della tastiera 1.4](https://forum.clockworkpi.com/t/new-keyboard-bios-1-4/19258), [firmware della tastiera](https://forum.clockworkpi.com/t/custom-picocalc-bios-keyboard-firmware/17292), [prese laterali](https://forum.clockworkpi.com/t/side-sockets-on-picocalc/18034), [mappa dei GPIO](https://forum.clockworkpi.com/t/gpio-for-pico-calc-how-to-make-firmware-for-pico-calc/20905) | spegnimento, UART, USB-C: messaggi di utenti, **non** documentazione del produttore; ogni fatto preso da qui ha una prova su hardware |
| 7 | [PR #16](https://github.com/gabrieleeli/PicoCalc-FxCG-50/pull/16) (`docs/studio/PROGETTO_STUDIO.md`, aperta) §9 e §16 | richieste di PicoCalc Studio a Link: Link v2 (FW-2, decisione D5), cartelle di `picocalc_link.py` (FW-3) |

### 1.1 Esempi verificabili dei tre capitoli

I tre capitoli non hanno esempi numerici: descrivono procedure. Quelle che
danno un risultato controllabile:

| # | Pagina | Esempio | Test |
|---|---|---|---|
| X1 | 11-2 | `AAAABBBBCC.txt` diventa `AAAABB~1.txt`; estensione tagliata a tre caratteri | `memory_manager_test` `shortNames` |
| X2 | 11-7 | tre voci scelte dentro un gruppo: segno pieno sulle voci, segno vuoto sul gruppo; tornando alla schermata iniziale la scelta si perde | `memory_flow_test` `selectGroup` |
| X3 | 11-8 | dalla memoria principale: voci scelte → COPY → ROOT o cartella → nome → «Complete!» | `memory_flow_test` `copyToStorage` |
| X4 | 11-9 | verso la memoria principale: conferma solo per le voci «Sì»; Yes sovrascrive, No salta, AC annulla | `memory_flow_test` `copyToMain` |
| X5 | 11-10 | SEARCH `R` evidenzia il primo nome che comincia per R | `memory_flow_test` `searchR` |
| X6 | 11-11, 11-12 | BACKUP: SAVE, modifiche, LOAD: la memoria principale torna com'era | `memory_flow_test` `backupRoundTrip` |
| X7 | 12-5 | tabella dei tasti di RESET: che cosa cancella ogni tasto e che cosa resta | `system_manager_test` `resetTable` |
| X8 | 12-7 | nome utente: la password sbagliata lascia il cursore su Password, quella giusta passa a User Name | `system_flow_test` `userNamePassword` |
| X9 | 13-5, 13-6 | cartelle e nomi dei file di `@MainMem` | `memory_manager_test` `mainMemNames` |
| X10 | 13-12, 13-13 | invio di più voci tra due calcolatrici, conferma per voce, interruzione: ciò che è arrivato resta | `link_flow_test` `twoDevices` |

## 2. Che cosa dice il manuale (riassunto con parole nostre)

- **Memory** (cap. 11): due memorie, quella principale (area di lavoro) e
  quella di archiviazione (file). La schermata iniziale ha MAIN, STRGMEM,
  BACKUP e OPT. Le due liste mostrano nome e byte di ogni voce e lo spazio
  libero nella barra di stato; gruppi e cartelle si aprono con EXE. Sulle
  liste: SELECT, COPY verso l'altra memoria, SEARCH, DELETE; solo sull'archivio
  FOLDER (crea, rinomina) e DETAIL (dati del file, anteprima delle immagini).
  Una tabella (11-3, 11-4) dice quali voci chiedono conferma prima di
  sostituire dati esistenti. BACKUP salva e ricarica tutta la memoria
  principale in un file; OPT riordina la memoria di archiviazione.
- **System** (cap. 12): luminosità, risparmio energetico (spegnimento
  automatico e durata della luce), lingua dei messaggi e dei menu, lista delle
  versioni, otto operazioni di RESET, tipo di pile, nome utente con password,
  aggiornamento del sistema.
- **Link** (cap. 13): invio e ricezione tra due calcolatrici con il cavo a tre
  poli, scelta del cavo, Wakeup, formato delle catture dello schermo, menu
  della modalità Examination. Collegando l'USB una finestra chiede il modo:
  disco (la memoria di archiviazione più una cartella `@MainMem` con i dati
  della memoria principale, riletta alla fine), schermo dal vivo sul PC,
  proiettore.
- **Messaggi** (α-7…α-9): errori di memoria, di file e di comunicazione.

## 3. Stato nella v1.30.0

| Modalità | C'è | Manca |
|---|---|---|
| **Memory** | 15 voci della memoria principale con i byte e DELETE; FILES: file per tipo con DELETE; SAVE | voci singole (List n, Mat n, F-Mem n…), scelta di più voci, archivio come cartelle, COPY nei due versi, SEARCH, FOLDER, DETAIL, BACKUP, OPT, spazio libero nella barra di stato |
| **System** | un solo modulo (SET UP, luci come numeri, Wi-Fi, relay AI), INFO, DIAG, un RESET totale | tutte le schermate del capitolo 12 tranne le informazioni; risparmio energetico; lingua; nome utente |
| **Link** | pacchetti `.pclink` con il workspace intero **oppure un file**, su USB seriale; strumento Python | scelta di più voci, invio tra due PicoCalc, conferma per voce, CABLE, WAKEUP, CAPTURE, finestra di collegamento USB, disco USB, schermo dal vivo |

Due difetti trovati leggendo il codice, da correggere in questa versione:

- **E0-1 — segreti nel pacchetto.** SEND › ALL della v1.30.0 mette nel
  pacchetto il record intero, che contiene **la password del Wi-Fi e il token
  del relay in chiaro** (`src/workspace.cpp:767`). Chi riceve un `.pclink` li
  può leggere. Decisione Q6, domanda D-7.
- **E0-2 — cartelle vecchie nello strumento.** `tools/picocalc_link.py`
  (`FOLDERS`, riga 47) propone ancora `PROG`, `PY`, `PPLOT` e `LIST`, che dalla
  v1.20.0–v1.30.0 non sono più le cartelle giuste (`CODE/C`, `CODE/CPP`,
  `CODE/CS`, `CODE/PY`, `PICT`, `CSV`); mancano `.java`, `.pcgraph`, `.pcbook`.

## 4. Tabella di parità

Colonna «v1.30.0»: **C** = c'è già, **P** = parziale, **M** = manca, **—** =
non applicabile (motivo in §6). Test: **N** nucleo (`memory_manager_test`,
`system_manager_test`, `link_v2_test`), **I** interfaccia (`memory_flow_test`,
`system_flow_test`, `link_flow_test`), **A** `architecture_test`, **L**
`tools/test_picocalc_link.py`. «(V)» = da confermare su una fx-CG50 (§9).

### 4.1 Memory: schermata iniziale e liste

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| MEM-01 | 11-1 | Schermata iniziale: **F1 MAIN**, **F2 STRGMEM**, **F4 BACKUP**, **F5 OPT**; F3 e F6 vuoti | P (altra schermata) | I `home` |
| MEM-02 | 11-1, 11-2 | MAIN: lista delle voci con i **byte** di ognuna, solo quelle che contengono dati; ↑/↓ con ripetizione | P (15 voci fisse) | N `mainItems`; I `mainList` |
| MEM-03 | 11-2 | **Barra di stato**: spazio libero della memoria mostrata (principale: posto rimasto nel record; archivio: spazio della microSD), in Bytes o KBytes/MBytes | P | N `freeText`; I `statusFree` |
| MEM-04 | 11-2 | EXE apre un gruppo o una cartella, EXIT torna indietro (il cursore torna sul gruppo), SHIFT EXIT alla schermata iniziale | M | I `groupsOpenClose` |
| MEM-05 | 11-2 | STRGMEM: riga in alto con il **percorso** `SMEM\…` | M | N `smemPath`; I `storagePath` |
| MEM-06 | 11-2 | Nomi lunghi **abbreviati** a 8 caratteri con `~n` ed estensione a 3 (D-8: di norma il nome intero, abbreviato solo se non entra) | M | N `shortNames`; I `longNames` |
| MEM-07 | 11-2, α-7 | Limite di voci per cartella con l'avviso «Folder has over n files. Some will be skipped» (D-8: 1 000 invece di 200/300) | M | N `folderLimit`; I `folderLimitUi` |
| MEM-08 | 11-2, 11-5, α-7 | **Tre livelli** di cartelle; il quarto si vede e si cancella ma non si apre, «Sub-folders in this folder cannot be displayed» (D-8: qui si aprono tutti) | M | N `levels`; I `levelsUi` |
| MEM-09 | 11-2 | Caratteri ammessi nei nomi dei file venuti dal PC: elenco di 11-2; gli altri si mostrano con `?` | P | N `displayName` |
| MEM-10 | 11-5 | Archivio vuoto o memoria principale vuota: «No Data» | M | I `noData` |
| MEM-11 | 11-4, 11-5 | **Icona per tipo** di file (disegni nostri): file di memoria, eActivity, libreria, immagine, flipbook, BMP, testo, CSV, non supportato | M | N `fileKinds`; I `storageIcons` |
| MEM-12 | α-7 | microSD assente o tolta mentre la lista è aperta: messaggio e ritorno alla schermata iniziale, nessuna perdita | P | I `cardRemoved` |

### 4.2 Memory: voci della memoria principale (byte, COPY, DELETE, controllo di sovrascrittura)

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| MEM-13 | 11-3 | gruppo **@3DGRAPH**: `3DGRAPH` (No) | P | N `item3dGraph` |
| MEM-14 | 11-3 | `3DGMEM n`, n = 1–20 (Sì) | P (tutte insieme) | N `item3dGmem` |
| MEM-15 | 11-3 | `3DVWIN n`, n = 1–6 (No) | P (tutte insieme) | N `item3dVwin` |
| MEM-16 | 11-3 | `ALPHA MEM`: variabili A–Z, r, θ, Ans (No) | C | N `itemAlpha` |
| MEM-17 | 11-3 | `CONICS` (No) | C | N `itemConics` |
| MEM-18 | 11-3 | `DYNA MEM` (Sì) | C | N `itemDyna` |
| MEM-19 | 11-3 | `EQUATION` (No) | C | N `itemEquation` |
| MEM-20 | 11-3 | gruppo **F-MEM**: `F-MEM n`, n = 1–20 (No) | M | N `itemFmem` |
| MEM-21 | 11-3 | gruppo **G-MEM**: `G-MEM n`, n = 1–20 (Sì) | M | N `itemGmem` |
| MEM-22 | 11-3 | gruppo **@GEOM**: `@IMAGE`, la costruzione aperta (Sì); le costruzioni con un nome sono file `.pcgeo` in STRGMEM | M | N `itemGeometry` |
| MEM-23 | 11-3 | gruppo **LISTFILE**: `LIST n`, n = 1–26 e Ans, del file attivo, con sottonome, colori e formula (Sì) | P (tutte insieme) | N `itemList` |
| MEM-24 | 11-3 | `LISTFILE n`, n = 1–6: le 26 liste di un file (Sì) | M | N `itemListFile` |
| MEM-25 | 11-3 | gruppo **MAT_VCT**: `MAT A`…`MAT Z`, `MAT Ans` (Sì) | P (tutte insieme) | N `itemMatrix` |
| MEM-26 | 11-4 | `VCT A`…`VCT Z`, `VCT Ans` (Sì) | P (tutti insieme) | N `itemVector` |
| MEM-27 | 11-4 | gruppo **@PICTPLT**: `PICTPLOT` (Sì) | C | N `itemPictPlot` |
| MEM-28 | 11-4 | gruppo **PROGRAM**: i programmi sono file di testo in `CODE` e stanno in STRGMEM; in MAIN la voce `PROGRAM` con lo stato della modalità (ultimo file, recenti) (Sì) | M | N `itemProgram` |
| MEM-29 | 11-4 | `RECURSION` (No) | M | N `itemRecursion` |
| MEM-30 | 11-4 | gruppo **S-SHEET**: `_SETTING` (No) e il foglio aperto con il suo nome (Sì) | P (insieme) | N `itemSheet` |
| MEM-31 | 11-4 | `SETUP`: impostazioni di SET UP, **senza password e token** (No) | M | N `itemSetup` |
| MEM-32 | 11-4 | `STAT`: risultati e impostazioni statistiche (No) | M | N `itemStat` |
| MEM-33 | 11-4 | gruppo **STRING**: `STRING n`, n = 1–20 (No) | M | N `itemString` |
| MEM-34 | 11-4 | `SYSTEM`: cronologia di Run-Matrix (No); gli appunti sono volatili, quindi non sono una voce | P (storia) | N `itemSystem` |
| MEM-35 | 11-4 | `TABLE` (No) | M | N `itemTable` |
| MEM-36 | 11-4 | `FINANCE` (No) | C | N `itemFinance` |
| MEM-37 | 11-4 | gruppo **V-WIN**: `V-WIN n`, n = 1–6 (No) | M | N `itemVwin` |
| MEM-38 | 11-4 | `Y=DATA`: espressioni di Graph con stile e colore (No) | P | N `itemYData` |
| MEM-39 | 11-4 | dati di applicazioni in più (Sì): qui le modalità che la fx-CG50 non ha nella tabella: `EACT`, `DISTRIB`, `CONVERT`, `PYTHON`, `AI CHAT` | P (AI) | N `itemExtras` |
| MEM-40 | 11-3 | `E-CON4` (CPnnn, SUnnn, SDnnn, ECON4_n): non applicabile, la modalità non esiste | — | — |
| MEM-41 | 11-3, 11-9 | La colonna «Sì/No» è **una sola tabella** nel codice, usata da COPY, Link e disco USB | M | N `overwriteTable` |
| MEM-42 | 11-10 | DELETE di ogni voce la riporta allo stato iniziale senza toccare le altre | P | N `eraseEach` |

### 4.3 Memory: cartelle, dettaglio, scelta

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| MEM-43 | 11-5 | F4 FOLDER › **F1 MKEFLDR**: nome (≤ 8 caratteri A–Z 0–9 { } ' ~), EXE crea, EXIT annulla | M | N `folderName`; I `makeFolder` |
| MEM-44 | 11-5, α-7 | Nome non valido o già usato: «Invalid Name» | M | I `invalidName` |
| MEM-45 | 11-5 | F4 FOLDER › **F2 RENFLDR** sulla cartella evidenziata | M | I `renameFolder` |
| MEM-46 | — | Le cartelle con un significato per il firmware (`EACT`, `CODE`, `PICT`…) si aprono e si svuotano ma non si rinominano: messaggio | M | N `reservedFolders`; I `reservedFolder` |
| MEM-47 | 11-6 | F5 **DETAIL** o → su un file: nome, tipo, `Size(Byte)`, dimensioni delle immagini; EXIT o ← tornano | M | I `detail` |
| MEM-48 | 11-6 | Su un'immagine o un flipbook → apre l'**anteprima**, ← torna al dettaglio | M | N `previewScale`; I `preview` |
| MEM-49 | 11-6 | ↑/↓ nel dettaglio e nell'anteprima: file precedente o successivo della lista | M | I `detailNext` |
| MEM-50 | 11-7 | F1 **SELECT**: segno accanto alla voce, di nuovo F1 lo toglie; più voci insieme | M | N `selection`; I `selectToggle` |
| MEM-51 | 11-7 | Scegliere un gruppo o una cartella sceglie il contenuto; deselezionare lo deseleziona | M | N `selectionTree`; I `selectGroup` |
| MEM-52 | 11-7 | Solo una parte scelta: segno **pieno** sulle voci, **vuoto** sul gruppo | M | N `selectionPartial`; I `selectGroup` |
| MEM-53 | 11-7 | Tornando alla schermata iniziale la scelta si azzera | M | I `selectionCleared` |
| MEM-54 | 11-7, 11-10 | Senza voci scelte COPY e DELETE lavorano sulla voce evidenziata (V) | M | I `noSelection` |

### 4.4 Memory: COPY

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| MEM-55 | 11-8 | Da MAIN: **F2 COPY** › scelta della cartella con `ROOT` e le cartelle, F1 OPEN per entrare, **F1 SAVE·AS** | M | I `copyToStorage` |
| MEM-56 | 11-8 | Nome del file (≤ 8 caratteri), EXE copia, EXIT annulla; tutte le voci in **un solo file** | M | N `memoryFile`; I `copyToStorage` |
| MEM-57 | 11-8 | Formato: solo `.pcmem`, il nostro; F5 g3m e F6 g2m non ci sono (D2) | — | I `copyToStorage` |
| MEM-58 | 11-8 | «Complete!» alla fine; file già esistente: conferma | M | I `copyExisting` |
| MEM-59 | 11-9 | Da STRGMEM: solo file di memoria; un file di un altro tipo dà «**Invalid Type**» | M | I `invalidType` |
| MEM-60 | 11-9 | Il file si divide nelle sue voci; conferma «Already Exists» per ogni voce **Sì** che esiste già, nessuna conferma per le voci **No** | M | N `copyPlan`; I `copyToMain` |
| MEM-61 | 11-9 | F1 **Yes** sovrascrive, F6 **No** salta la voce, **AC** ferma la copia (ciò che è già copiato resta) | M | N `copyDecisions`; I `copyToMain` |
| MEM-62 | 11-9 | **Batteria scarica**: controllo prima della copia; la copia non parte | M | N `batteryGate`; I `lowBattery` |
| MEM-63 | 11-9 | «**Memory Full**» se il risultato non entra nella memoria principale o sulla microSD: controllato **prima** di scrivere | M | N `memoryFull`; I `memoryFullUi` |
| MEM-64 | 11-9, α-7 | «**Too Much Data**» se le voci superano i limiti (dati delle liste) | M | N `tooMuchData` |
| MEM-65 | — | File di memoria danneggiato: «Data ERROR», nessuna voce cambiata; voci di versione più nuova saltate con un avviso | M | N `damagedFile`, `newerItem`; fuzz |

### 4.5 Memory: DELETE, SEARCH, BACKUP, OPT

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| MEM-66 | 11-10 | F6 **DELETE** su voci, file e cartelle scelti, conferma F1 Yes / F6 No | P | I `deleteMain`, `deleteFiles` |
| MEM-67 | 11-5, 11-10 | DELETE di una cartella cancella tutto il contenuto, a passi, con avanzamento e AC | M | N `removeTree`; I `deleteTree` |
| MEM-68 | 11-10 | F3 **SEARCH**: fino a 8 caratteri; evidenzia il primo nome che comincia così; «Not Found» | M | N `searchPrefix`; I `searchR` |
| MEM-69 | 11-11 | F4 BACKUP › **F1 SAVE**: cartella, poi EXE; file `BACKUP.pcmem` con **tutta** la memoria principale | M | N `backupFile`; I `backupRoundTrip` |
| MEM-70 | 11-11 | Backup già presente: conferma; spazio insufficiente: «Memory Full»; fine: «Complete!» | M | I `backupExisting` |
| MEM-71 | 11-12 | La schermata BACKUP dice se c'è già un backup e dove | M | I `backupInfo` |
| MEM-72 | 11-12 | **F2 LOAD**: cartella; senza backup «No Data»; conferma; sostituisce tutta la memoria principale | M | I `backupLoad` |
| MEM-73 | — | LOAD non cambia Wi-Fi e token di questa calcolatrice (D-7); un backup danneggiato non cambia niente | M | N `backupSecrets`, `backupDamaged` |
| MEM-74 | 11-13 | F5 **OPT**: barra di avanzamento e «Complete!» | M | I `optimize` |
| MEM-75 | 11-13 | Su una microSD non serve ricompattare: OPT recupera i salvataggi interrotti, elimina i residui (`.tmp`, `.bak`, `.part`, cartelle temporanee) e misura lo spazio; mai file dell'utente | M | N `optimizePlan` |
| MEM-76 | 11-13 | Ottimizzazione automatica prima di dire «Storage Memory Full» | M | N `autoOptimize` |
| MEM-77 | α-7, α-8 | Messaggi «Storage Memory Full», «Data ERROR», «File System ERROR», «Fragmentation ERROR» con la spiegazione; il quarto non può succedere su FAT (D3) | P | N `errorNames` |

### 4.6 System: menu e DISPLAY

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| SYS-01 | 12-1 | SYSTEM dal menu principale: elenco e barra **DISPLAY, PWRProp, LANGUAGE, VERSION, RESET, ▷ BattSet, UserName, SETUP, INFO, OS Update, ▷ DIAG** | M (modulo unico) | I `home` |
| SYS-02 | — | Anche le voci del progetto: pagina 2 **SETUP** (F3, il modulo di oggi con Wi-Fi e AI) e **INFO** (F4), pagina 3 **DIAG** (F1); SHIFT MENU apre sempre il SET UP di oggi, identico | C | I `projectPages`, `setupUnchanged` |
| SYS-03 | 12-1 | F1 **DISPLAY**: barra della luminosità; → più chiaro, ← più scuro, effetto immediato | P (numero) | N `brightnessSteps`; I `display` |
| SYS-04 | 12-1 | DISPLAY › F1 **INITIAL**: luminosità iniziale | M | I `displayInitial` |
| SYS-05 | — | Anche la luce della tastiera (la fx-CG50 non l'ha): ↑/↓ scelgono la riga | P (numero) | I `keyboardLight` |
| SYS-06 | 12-1…12-8 | EXIT o SHIFT EXIT da ogni schermata tornano al menu di SYSTEM | M | I `exitKeys` |

### 4.7 System: risparmio energetico

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| SYS-07 | 12-2 | F2 **PWRProp**, riga Auto Power Off: **10 Min** / **60 Min** (D-6) | M | N `powerOptions`; I `powerProperties` |
| SYS-08 | 12-2 | Riga Backlight Duration: **30 Sec** / **1 Min** / **3 Min** (D-6) | M | N `powerOptions`; I `powerProperties` |
| SYS-09 | 12-2 | La luce si spegne dopo il tempo scelto dall'**ultimo tasto**; il primo tasto la riaccende (V: il tasto agisce anche) | M | N `powerMachine`; I `backlightOff` |
| SYS-10 | 12-2 | Spegnimento automatico: salva il workspace, spegne LCD e luci; un tasto riaccende sulla **stessa schermata** | M | N `powerMachine`; I `autoPowerOff` |
| SYS-11 | — | Non si spegne durante un calcolo a passi, un programma in esecuzione, una richiesta di rete o un trasferimento | M | N `powerInhibit`; I `noPowerOffBusy` |
| SYS-12 | — | Spegnimento vero con il BIOS della tastiera che lo permette, se Wakeup è Off (D-6) | M | N `powerOffPath` |

### 4.8 System: lingua e versioni

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| SYS-13 | 12-3 | F3 **LANGUAGE**: lista delle lingue dei **messaggi**; ↑/↓, F1 SELECT | M | I `language` |
| SYS-14 | 12-3 | Dopo SELECT una finestra nella lingua scelta; EXIT la chiude | M | I `languagePopup` |
| SYS-15 | 12-3 | F6 **MENU** / F6 **MESSAGE**: la lingua dei **menu** si sceglie a parte | M | I `languageMenu` |
| SYS-16 | 12-3 | I testi seguono la lingua scelta (D-5: quali testi) | M | N `translationsComplete`; I `englishScreens` |
| SYS-17 | 12-4 | F4 **VERSION**: versione del firmware, librerie installate con la versione, lingue; ↑/↓ | P (INFO) | N `versionList`; I `version` |

### 4.9 System: RESET

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| SYS-18 | 12-4, 12-5 | F5 RESET › F1 **SETUP**: solo le impostazioni ai valori iniziali | M | N `resetTable`; I `resetSetup` |
| SYS-19 | 12-4, 12-5 | F2 **MAIN**: impostazioni e memoria principale | P (RESET totale) | N `resetTable`; I `resetMain` |
| SYS-20 | 12-4, 12-5 | F3 **ADD-IN**: le librerie installate (`LIB`, `LIBDATA`) | M | N `resetTable`; I `resetAddin` |
| SYS-21 | 12-4, 12-5 | F4 **STRGMEM**: i file sotto `PICOCALC` tranne le librerie; mai fuori da `PICOCALC` | M | N `resetTable`, `resetStaysInside`; I `resetStorage` |
| SYS-22 | 12-4, 12-5 | F5 **A&S**: librerie e file | M | N `resetTable`; I `resetAddinStorage` |
| SYS-23 | 12-4, 12-5 | ▷ F1 **M&S**: impostazioni, memoria principale e file | M | N `resetTable`; I `resetMainStorage` |
| SYS-24 | 12-4, 12-5 | ▷ F2 **ALL**: tutto, anche Wi-Fi, token e nome utente | M | N `resetTable`; I `resetAll` |
| SYS-25 | 12-4, 12-5 | ▷ F3 **LANGUAGE**: lingue aggiuntive; qui le lingue sono nel firmware: torna alla lingua iniziale | M | N `resetTable`; I `resetLanguage` |
| SYS-26 | 12-5 | Conferma F1 Yes / F6 No con l'elenco di ciò che si perde, poi «Reset!» e EXIT; seconda conferma quando si cancellano file della microSD | P | I `resetConfirm` |
| SYS-27 | 12-6 | Dopo **ALL**: in sequenza lingua, luminosità, risparmio energetico, batteria, come alla prima accensione | M | I `firstRun` |
| SYS-28 | — | RESET interrotto (spegnimento a metà): al riavvio la memoria principale è vecchia o nuova, mai a metà | C | N `resetAtomic` |

### 4.10 System: batteria, nome utente, aggiornamento

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| SYS-29 | 12-6 | ▷ F1 **BattSet**: elenco dei tipi, F1 SELECT, avviso Yes/No; qui un solo tipo, 18650 agli ioni di litio, con carica e stato | M | I `battery` |
| SYS-30 | 12-7 | ▷ F2 **UserName**: User Name, Organization, stato della password | M | I `userName` |
| SYS-31 | 12-7 | F1 **EDIT**: senza dati il cursore su User Name; con dati prima la **password**: giusta → User Name, sbagliata → resta | M | N `userPassword`; I `userNamePassword` |
| SYS-32 | 12-7 | User Name e Organization ≤ **19** caratteri, password ≤ **8**; ↓ o EXE al campo dopo; conferma Yes/No | M | N `userLimits`; I `userNameEdit` |
| SYS-33 | 12-8 | F2 **DELETE**: password, conferma, cancellazione | M | I `userNameDelete` |
| SYS-34 | — | La password non si scrive mai in chiaro (impronta SHA-256 con sale); non protegge i file, solo il nome utente come sulla fx-CG50 | M | N `userPasswordHash` |
| SYS-35 | 12-8 | ▷ F5 **OS Update**: salva e riavvia in BOOTSEL per copiare il nuovo UF2, con conferma | M | I `osUpdate` |

### 4.11 Link: schermata iniziale e impostazioni

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-01 | 13-1 | Schermata iniziale con Cable Type, Wakeup, Capture e la barra **TRANSMIT, RECV, EXAM, CABLE, WAKEUP, CAPTURE** | P (SEND, RECEIVE, PACKETS) | I `home` |
| LNK-02 | — | I pacchetti `.pclink` della Base restano: si aprono da STRGMEM o da RECV, APPLY come oggi | C | I `packets` |
| LNK-03 | 13-1, 13-10 | F4 **CABLE** › F1 **USB** (PC) / F2 **USB C-C** (un'altra PicoCalc, al posto di 3PIN, D-4); F3 **CONNECT** apre la finestra di collegamento anche con il cavo già inserito all'accensione (Q13) | M | I `cable` |
| LNK-04 | 13-1 | Parametri: la velocità è quella dell'USB (12 Mbit/s) in tutti e due i casi; i parametri della seriale a tre poli non servono (D13) | M | N `cableRoles` |
| LNK-05 | 13-1 | F5 **WAKEUP** › On / Off, poi si torna alla schermata iniziale | M | I `wakeup` |
| LNK-06 | 13-1, 13-2 | Con Wakeup On il collegamento a un PC o a un'altra PicoCalc **risveglia** quella a riposo; con USB C-C entra da sola in ricezione | M | N `wakeupMachine`; I `wakeupReceive` |
| LNK-07 | 13-2 | F6 **CAPTURE** › F1 **Memory** (`.pcpict`) / F2 **BMP** (`.bmp`) | M | I `captureFormat` |
| LNK-08 | 1-38 | **SHIFT 7 CAPTURE in ogni schermata**: immagine `Capt n`, n = 1–20, in `CAPT`; EXIT annulla | P (Run-Matrix, 3D Graph) | N `captureNames`; I `captureEverywhere` |
| LNK-09 | 1-39 | Richiamo da Run-Matrix (OPTN CAPTURE, RclCapt) anche delle catture fatte altrove | P | I `captureRecall` |

### 4.12 Link: invio

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-10 | 13-11 | F1 **TRANSMIT** › **MAIN** o **STRGMEM**, poi F1 **SELECT** / F2 **CURRENT** | M | I `transmitMenu` |
| LNK-11 | 13-11 | CURRENT ripropone la scelta di prima; si dimentica cambiando modalità | M | I `transmitCurrent` |
| LNK-12 | 13-11 | Lista delle voci (le stesse di MEMORY) con F1 **SELECT**, F2 **ALL**, F6 **TRANSMIT**; segno sulle voci scelte | P (un file) | I `transmitSelect` |
| LNK-13 | 13-12 | Conferma: F1 Yes invia, F6 No torna alla scelta | M | I `transmitConfirm` |
| LNK-14 | 13-12 | Avanzamento per voce e totale, **AC** interrompe, «Complete!», EXIT alla schermata iniziale | P | I `transmitProgress` |
| LNK-15 | 13-13 | Invio con il ricevitore non in attesa: «Transmit ERROR» in pochi secondi | P (Time Out) | N `noReceiver`; I `transmitError` |
| LNK-16 | 13-13 | Anche **file e cartelle** della microSD, più di uno, senza il limite di 8 MB | P (un file ≤ 8 MB) | N `sendTree`; I `transmitFiles` |

### 4.13 Link: ricezione

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-17 | 13-11 | F2 **RECV**: attesa con AC; la ricezione parte da sola | C | I `receive` |
| LNK-18 | 13-12, 13-13 | Ogni voce si applica all'arrivo; conferma «[MAT A] Already Exists» per le voci **Sì** (F1 Yes, F6 No salta, AC ferma) | M (pacchetto intero) | N `receivePlan`; I `receiveOverwrite` |
| LNK-19 | 13-13 | Voci **No**: si sostituiscono senza conferma | M | N `receivePlan` |
| LNK-20 | 13-13 | Nessun dato per circa **6 minuti**: errore | P (15 s a metà) | N `receiveTimeout` |
| LNK-21 | 13-13 | Interruzione (AC, cavo, errore): **ciò che è arrivato resta**, la voce a metà si scarta | M | N `interrupted`; I `twoDevices` |
| LNK-22 | 13-13, α-9 | Memoria del ricevitore piena: «Memory Full», il resto non si trasferisce | M | N `receiverFull`; I `receiverFullUi` |
| LNK-23 | α-9 | Messaggi «USB Connect ERROR», «Com ERROR», «Transmit ERROR», «Receive ERROR», «Invalid Data Size», «Invalid Data Number» con la spiegazione | P | N `errorNames` |
| LNK-24 | α-9 | «Complex Number in Data», «Please Reconnect» (altri modelli, aggiornamento via cavo): non applicabili | — | — |
| LNK-25 | α-9 | «CSV error in row [A] or column [B]»: c'è già dove si legge un CSV | C | `csv_test` |

### 4.14 Link: collegamento USB con il PC

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-26 | 13-2 | Collegando l'USB a un PC: finestra «**Select Connection Mode**»; EXIT la chiude e tutto resta com'era | M | N `usbDialogRules`; I `connectionMode` |
| LNK-27 | 13-2 | La finestra non compare durante un calcolo, un grafico in corso o una figura che lampeggia | M | N `usbDialogRules`; I `noDialogBusy` |
| LNK-28 | 13-2, 13-3 | F1 **USB Flash** (D-1): la microSD diventa un **disco USB** del PC, senza programmi da installare | M | N `mscBlocks`; I `usbFlash` |
| LNK-29 | 13-4 | Prima «Preparing USB», poi una schermata fissa finché il PC è collegato; tasti senza effetto tranne la chiusura con conferma | M | I `usbFlash` |
| LNK-30 | 13-5 | Cartella **`@MainMem`**: un gruppo = una cartella, una voce = un file, con i nomi di 13-5/13-6 (estensione `.pcmem`) | M | N `mainMemNames`, `mainMemExport` |
| LNK-31 | 13-5 | Spazio insufficiente per `@MainMem`: «Storage Memory Full», il collegamento non parte | M | N `mainMemNoRoom` |
| LNK-32 | 13-4, 13-6 | Espulsione dal PC: «**Updating Main Memory**», la memoria principale prende il contenuto di `@MainMem`, «Complete!» | M | N `mainMemImport`; I `usbUpdate` |
| LNK-33 | 13-6 | File cancellato da `@MainMem` → voce cancellata; cartella `@MainMem` cancellata → memoria principale azzerata (con conferma, D8) | M | N `mainMemDeleted`; I `usbDeleted` |
| LNK-34 | 13-6 | File aggiunto con più voci: si divide, crea i gruppi; conferma per le voci **Sì** (V: solo per i file aggiunti) | M | N `mainMemAdded` |
| LNK-35 | 13-6, 13-7 | File non supportati, o oltre il terzo livello di `@MainMem`: spostati in **`SAVE-F`** | M | N `saveF` |
| LNK-36 | 13-7 | Contenuto più grande della memoria principale: «**Memory ERROR**», la memoria principale non cambia | M | N `mainMemTooBig` |
| LNK-37 | 13-7 | File di libreria in `@MainMem`: spostato nella cartella delle librerie da installare (`LIB/IMPORT`) | M | N `mainMemAddin` |
| LNK-38 | 13-7, 13-8 | Un `.txt` in `@MainMem/PROGRAM` diventa un programma; i programmi si modificano sul PC: qui sono sorgenti in `CODE`; un sorgente messo in `PROGRAM` va in `CODE/<linguaggio>` | P (`CODE` c'è già) | N `mainMemProgram` |
| LNK-39 | 13-8 | Installazione di file aggiuntivi dal PC: librerie in `LIB/IMPORT`, poi Program › LIB › LOCAL | C | `libraries_test` |
| LNK-40 | 13-9 | Cavo staccato o PC in sospensione senza espulsione: la microSD si rilegge, i file a metà di `@MainMem` si scartano, la memoria principale non cambia | M | N `mainMemUnsafe`; I `usbUnplugged` |
| LNK-41 | 13-9, α-8 | Scheda formattata o illeggibile dopo il collegamento: «File System ERROR» con la spiegazione; la calcolatrice si usa lo stesso (il record è nella flash) | M | N `badCard`; I `fileSystemError` |
| LNK-42 | 13-2 | F2 **ScreenRecv**: schermo dal vivo sul PC con `tools/picocalc_link.py screen` (D-2) | M | N `screenFrames`; L; I `screenReceive` |
| LNK-43 | 13-2 | F3 **ScreenR(XP)**: non applicabile (programma di Casio per Windows XP) | — | — |
| LNK-44 | 13-2, 13-16 | F4 **Projector**: non applicabile (protocollo dei proiettori Casio); ScreenRecv sul PC collegato al proiettore dà lo stesso risultato | — | — |
| LNK-45 | — | **Link v2** (D-2): capacità, elenco, lettura e scrittura di file, cartelle, cancellazione con conferma, ripresa; la v1 si accetta sempre | M | N `hello`, `sessionFiles`, `resume`, `v1Compatible`; L; fuzz |
| LNK-46 | — | `tools/picocalc_link.py`: cartelle giuste (E0-2), comandi v2, uscita con errore chiaro | P | L |

### 4.15 Link: due PicoCalc, Examination, altri modelli

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-47 | 13-10 | Due PicoCalc con un **cavo USB-C – USB-C** tra le porte dei moduli Pimoroni: USB C-C su tutte e due, RECV su una, TRANSMIT sull'altra; voci della memoria principale **e file e cartelle** della microSD (D-4) | M | N `hostSession`; I `twoDevices` |
| LNK-48 | 13-13…13-15 | Scambio con modelli Casio precedenti e tabelle di conversione: non applicabile (protocollo e formati Casio) | — | — |

### 4.16 Examination (menu EXAM di Link)

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-49 | β-4 | F3 **EXAM** › F1 **UNLOCK**, F2 **ENTER**, F3 **APP**, F4 **EXIT**: le ultime tre mostrano una guida a schermo | M | I `examMenu` |
| LNK-50 | β-1 | Ingresso: conferma F1 Yes, un messaggio da leggere, tasto **2**, una seconda finestra, EXIT | M | N `examEnterSteps`; I `examEnter` |
| LNK-51 | β-1 | Si entra da EXAM › ENTER (F1 sulla guida) e non con tre tasti all'accensione: l'interruttore della PicoCalc è del controllore della tastiera (D10) | — | I `examEnter` |
| LNK-52 | β-1 | Entrando restano solo Input/Output, Frac Result, Angle, Complex Mode, Display, Q1Q3 Type, le due lingue e il tipo di batteria; il resto parte dai valori iniziali | M | N `examKeptSettings` |
| LNK-53 | β-1 | La memoria principale dell'utente è **al sicuro nella flash** e torna com'era all'uscita; i dati creati durante l'esame si perdono | M | N `examBackup`; I `examRestores` |
| LNK-54 | β-1 | Modalità disattivate: eActivity, Memory, Program; l'icona è spenta e aprirla dà un messaggio | M | N `examBlockedModes`; I `examBlocked` |
| LNK-55 | β-1 | Disattivate anche le modalità che la fx-CG50 non ha (come le applicazioni aggiuntive): Python, AI Chat, Conversion, Symbols | M | N `examBlockedModes` |
| LNK-56 | β-1 | Disattivati i **comandi vettoriali** e `:` `◢` e l'a capo in Run-Matrix | M | N `examCommands`; I `examVectors` |
| LNK-57 | β-1 | Disattivati trasferimento dati, accesso alla microSD (tutte le modalità la vedono assente), librerie, nome utente, OS Update, rete | M | N `examNoStorage`; I `examNoFiles` |
| LNK-58 | β-2 | **Cornice verde** attorno a tutta la schermata e **icona lampeggiante** nella barra di stato, più lenta dopo circa 15 minuti | M | N `examBlink`; I `examFrame` |
| LNK-59 | β-2 | Spegnimento automatico dopo circa 60 minuti, qualunque sia la scelta di PWRProp | M | N `examPower` |
| LNK-60 | β-2 | ALPHA (−): finestra con il **tempo trascorso** | M | N `examElapsed`; I `examTime` |
| LNK-61 | β-2 | Riposo e risveglio: resta in Examination e i dati restano | M | I `examSleep` |
| LNK-62 | β-2 | Riavvio, batterie tolte, spegnimento dall'interruttore: resta in Examination, i dati dell'esame si perdono, il tempo riparte | M | N `examReboot`; I `examReboot` |
| LNK-63 | β-2 | RESET della memoria principale o nuovo ingresso: resta in Examination, dati persi, il tempo riparte | M | I `examReset` |
| LNK-64 | β-3 | Uscita collegando un **PC**: USB Flash, poi la fine del collegamento | M | I `examExitUsb` |
| LNK-65 | β-3 | Uscita dopo **12 ore**: al primo risveglio; un riavvio fa ripartire il conto | M | N `examTwelveHours`; I `examTwelveHours` |
| LNK-66 | β-3, β-4 | Uscita da **un'altra PicoCalc**: qui RECV, sull'altra EXAM › UNLOCK › Yes; anche un invio di dati la sblocca | M | N `examUnlock`; I `examUnlock` |
| LNK-67 | β-3 | Finestra all'uscita; cornice e icona scompaiono | M | I `examExitUsb` |

### 4.17 Registro

| Voce | Pag. | Comportamento atteso | v1.30.0 | Test |
|---|---|---|---|---|
| LNK-68 | — | Registro: Link **Available**, `missing` vuoto; Memory e System con la descrizione nuova; Pico 2 W invariato (23 modalità) | M | A; `apps_init_test` |

### 4.18 Conteggio

| Capitolo | Voci | Ci sono già | Parziali | Mancano | Non applicabili |
|---|---|---|---|---|---|
| 11 Memory | MEM-01…MEM-77 (77) | 6 | 18 | 51 | 2 |
| 12 System | SYS-01…SYS-35 (35) | 2 | 5 | 28 | 0 |
| 13 Link | LNK-01…LNK-68 (68) | 4 | 11 | 48 | 5 |
| **Totale** | **180** | 12 | 34 | 127 | 7 |

### 4.19 Scostamenti decisi durante lo sviluppo

Le righe qui sopra dicono ciò che il codice fa; rispetto alla prima stesura
cambiano: `SYSTEM` contiene solo la cronologia; le pagine 2 e 3 di SYSTEM;
CABLE › F3 CONNECT; il posto dell'indice di `@MainMem`; il ruolo in HELLO. Il
controllo automatico della tabella (`architecture_test`) verifica che ogni caso
nominato esista nei test.

## 5. Decisioni tecniche

**Q1 — Un solo elenco delle voci della memoria principale.** Modulo nuovo
`fx::mainmem` (`include/main_memory.hpp`, `src/main_memory.cpp`, solo Plus):
una tabella con gruppo, nome, controllo di sovrascrittura, nome del file in
`@MainMem` e le funzioni «c'è», «byte», «scrivi», «leggi», «cancella». La usano
MEMORY, TRANSMIT/RECV e il disco USB. La colonna Sì/No esiste in un solo posto.

**Q2 — Contenuto delle voci.** Le modalità che hanno già una sezione nel record
usano **la stessa codifica** (stessa versione, stessa lettura delle versioni
vecchie); le voci del blocco fisso (variabili, liste, matrici, memorie…) hanno
una codifica propria con la versione. Una voce si legge in un'area a parte e si
applica solo se è tutta valida.

**Q3 — I file dell'utente stanno in STRGMEM.** Sulla fx-CG50 programmi, fogli e
costruzioni con un nome sono nella memoria principale; qui sono file della
microSD dalla v1.20.0. In MAIN c'è lo stato aperto, in STRGMEM i file. COPY tra
le due memorie riguarda quindi solo i file di memoria (D1).

**Q4 — Radice di STRGMEM.** `SMEM\` è la cartella `PICOCALC` della microSD: il
resto della scheda (foto, altri firmware) non si vede e nessun comando lo può
toccare. Le cartelle interne che cominciano con un punto non si mostrano.

**Q5 — BACKUP.** `BACKUP.pcmem` contiene il record completo, comprese le
sezioni che questo firmware non conosce, quindi il ritorno è esatto. LOAD
decodifica tutto in un workspace a parte (PSRAM) e poi lo scambia.

**Q6 — Segreti (D-7).** Password del Wi-Fi, token del relay e impronta della
password utente non escono mai dalla calcolatrice: non sono in `SETUP`, BACKUP,
`@MainMem`, pacchetti e trasferimenti. Ricevendo o caricando, restano quelli di
questa calcolatrice. Vale anche per SEND › ALL compatibile con la v1 (E0-1).

**Q7 — OPT.** Usa `recover()` e i passi di `step::Task`. Cancella solo nomi che
il firmware stesso crea per i salvataggi. Il primo giro conta, il secondo
cancella: la barra è vera.

**Q8 — SYSTEM dal menu e SHIFT MENU.** Il menu apre le schermate nuove; SHIFT
MENU continua ad aprire il modulo di oggi con gli stessi campi nello stesso
ordine, così gli script del simulatore e le abitudini non cambiano.

**Q9 — Macchina del risparmio energetico.** Nucleo puro
(`include/power_policy.hpp`): ingressi tempo, ultimo tasto, «occupato»; uscite
«luce accesa», «luce spenta», «riposo». La piattaforma esegue. Nel simulatore
il tempo è quello simulato e lo stato si legge, senza cambiare le schermate.

**Q10 — Riposo e spegnimento (D-6).** Il riposo spegne la luce e il pannello,
rallenta il ciclo principale e continua a leggere la tastiera: un tasto
riaccende sulla stessa schermata, senza riavvio. Lo spegnimento vero passa dal
controllore della tastiera (registro `0x0E`, solo BIOS 1.4 e successivi secondo
il forum): si usa solo se il controllore dice di averlo. Il consumo a riposo non
è noto: lo misura HW-566.

**Q11 — Lingua (D-5).** Una funzione `tr()` con una tabella ordinata italiano →
inglese; in italiano restituisce il testo di oggi, quindi le schermate vecchie
non cambiano di un pixel. Un test controlla che ogni testo dei moduli coperti
abbia la traduzione e che entri nello spazio.

**Q12 — CAPTURE globale.** SHIFT 7 si gestisce in `AppManager` prima della
modalità, con la schermata com'era. Run-Matrix e 3D Graph tengono la loro
finestra, uguale. Fa eccezione ogni campo in cui SHIFT 7 scrive un carattere.

**Q13 — USB, configurazione normale invariata.** Oggi il PC vede una seriale e
l'interfaccia di reset di picotool: resta così. La finestra di collegamento
compare quando un PC configura la porta **dopo** l'avvio, non se il cavo era già
collegato accendendo, e non apre niente finché non si sceglie.

**Q14 — Disco USB (D-1).** Solo dopo F1 USB Flash il dispositivo si scollega e
si ripresenta come disco. FatFs lascia la scheda, il PC lavora sui blocchi; il
trasferimento dei blocchi avviene nel ciclo principale, non nell'interruzione
dell'USB. Firmware e PC non scrivono mai insieme. All'espulsione la scheda si
rimonta e `@MainMem` si legge e si cancella.

**Q15 — `@MainMem` dopo un incidente.** Un indice in `PICOCALC/.mainmem`,
accanto alla cartella e non dentro (così si riconosce anche la cartella
cancellata), con l'impronta di ogni file
scritto distingue «cancellato dal PC» da «mai scritto». Senza un'espulsione
regolare la memoria principale non si aggiorna: si chiede se leggere i file
validi.

**Q16 — Link v2 (D-2).** Stesse trame, tipi in più (§7). HELLO dice versione e
capacità; un dispositivo v1 non risponde e si usa la v1. Tra due PicoCalc il
trasferimento è voce per voce; con il PC c'è la sessione. Il computer non legge
e non scrive niente fuori dalla sessione aperta sulla calcolatrice.

**Q17 — Percorsi.** Ogni percorso ricevuto (Link, `@MainMem`) passa da un solo
controllo: solo sotto `PICOCALC`, niente `..`, niente nomi riservati, niente
file interni.

**Q18 — Due PicoCalc con un cavo USB-C – USB-C (D-4).** La porta USB-C del
modulo Pimoroni è di norma un *dispositivo* (la vede il PC). Il controllore
dell'RP2350 può fare anche da *host*: con CABLE = USB C-C la calcolatrice che
invia diventa host per la durata del trasferimento e vede l'altra come vede il
PC, una seriale CDC; quella che riceve resta com'è. Sopra c'è lo stesso Link v2.
Alla fine la porta torna dispositivo, anche dopo un errore. La USB-C **della
PicoCalc** (quella di ricarica, con il convertitore CH340) non c'entra. Le due
PicoCalc hanno ognuna la sua batteria: il cavo porta solo massa e dati. Secondo
il forum il modulo è alimentato da VSYS e un diodo impedisce di ridare tensione
alla porta; si conferma con il tester **prima** della prima prova (HW-571).

**Q21 — Examination senza una seconda copia.** Entrando si salva il record con
il segno «esame in corso» e **da quel momento la flash non si scrive più**: la
memoria principale dell'utente è lì. In RAM si lavora su un workspace vuoto. A un
riavvio il segno fa ripartire l'esame con un workspace vuoto; all'uscita si
rilegge il record e si toglie il segno. Non serve la microSD e non c'è un
momento in cui i dati dell'utente esistono solo in RAM.

**Q22 — Un solo punto che decide.** `fx::exam::allowed(AppId)` e un interruttore
unico sulla piattaforma (microSD, rete, trasferimenti «assenti») invece di un
controllo in ogni modalità: ciò che si aggiunge dopo nasce bloccato.

**Q23 — Che cosa non garantisce.** L'esame mostra e blocca come la fx-CG50, ma il
firmware si può sostituire dalla porta USB: **non** è una garanzia per una
commissione. La guida ENTER e la documentazione lo dicono.

**Q19 — Record e ritorno alla v1.30.0.** Impostazioni nuove di System nella
sezione comune **`0x0003`** v1; Link nella sezione `0x010D` **v2** (la v1 si
legge). La v1.30.0 conserva intatte tutte e due senza leggerle. Il blocco fisso
del record non cambia.

**Q20 — Nessuna schermata vecchia cambia**, tranne quelle delle tre modalità
rifatte: 105, 106, 107, 143, 351, 432, 466 e, se cambia il percorso, 295. Ogni
differenza si elenca in SVILUPPO.

## 6. Differenze motivate dalla fx-CG50

| # | Differenza | Motivo |
|---|---|---|
| D1 | La memoria di archiviazione è la cartella `PICOCALC` della microSD; programmi, fogli e costruzioni con un nome stanno lì e non in MAIN | la PicoCalc ha la microSD; un file solo per dato, modificabile anche dal PC |
| D2 | File di memoria `.pcmem` nostri; g1m, g2m, g3m, g1r, g2r non si leggono e non si scrivono | formati di Casio; il progetto usa solo formati propri |
| D3 | OPT recupera e pulisce invece di ricompattare; «Fragmentation ERROR» non può succedere | FAT su microSD non ha il problema della flash della fx-CG50 |
| D4 | DETAIL non mostra la data | la PicoCalc non ha un orologio |
| D5 | BattSet con un solo tipo di batteria | la PicoCalc usa 18650 ricaricabili: con altre pile sarebbe pericoloso |
| D6 | OS Update riavvia in BOOTSEL | è il modo di aggiornare un RP2350 |
| D7 | ADD-IN = librerie di Program; le lingue sono nel firmware | non ci sono applicazioni g3a né file g3l |
| D8 | `@MainMem` cancellata dal PC: prima di azzerare si chiede conferma | errore facile sul PC, perdita totale |
| D9 | Projector, ScreenR(XP), modelli Casio precedenti: non ci sono | protocolli proprietari di Casio |
| D10 | Examination si avvia da Link › EXAM › ENTER; il tempo conta solo ad apparecchio acceso o a riposo | l'accensione è del controllore della tastiera; non c'è un orologio |
| D13 | Al posto del cavo a tre poli, un cavo USB-C – USB-C tra i moduli | la PicoCalc non ha la presa a tre poli; la USB-C del modulo è raggiungibile da fuori (scelta del proprietario) |
| D11 | E-CON4 non c'è | richiede il data logger esterno |
| D12 | RESET sui file chiede due conferme e non esce mai da `PICOCALC` | la scheda può contenere altri dati dell'utente |

## 7. Formati

Interi little endian; `str` = `u16` lunghezza + byte UTF-8.

**File di memoria `.pcmem` v1** (file tipizzato: intestazione di 16 byte del
progetto, fourcc `PCMM`, versione 1, CRC-32):

| Campo | Contenuto |
|---|---|
| `u8` tipo | 0 = voci scelte, 1 = BACKUP |
| `str` origine | scheda e versione del firmware che l'ha scritto |
| `u16` voci (≤ 512) | per ognuna: `u16` id del gruppo, `u16` numero, `str` nome (≤ 32 byte), `u16` versione della codifica, `u32` lunghezza, dati |
| BACKUP | una sola voce: il record v12 senza i segreti (≤ 512 KB) |

**`@MainMem`**: `PICOCALC/@MainMem/<cartella>/<voce>.pcmem`, cartelle `@3DGRAPH`,
`FMEM`, `GEOM`, `GMEM`, `LISTFILE`, `MAT_VCT`, `@PICTPLT`, `PROGRAM`, `SSHEET`,
`VMEM`, `ROOT`; un file = una voce; indice `PICOCALC/.mainmem` con percorso,
lunghezza e CRC di ogni file scritto.

**Sezione `0x0003` v1 (System)**: `u8` spegnimento, `u8` durata della luce, `u8`
lingua dei messaggi, `u8` lingua dei menu, `u8` tipo di batteria, `u8` prima
configurazione da fare, `u8` Examination in corso, `str` User Name (≤ 19), `str` Organization (≤ 19), `u8`
password presente, 16 byte di sale, 32 byte di impronta.

**Sezione `0x010D` v2 (Link)**: `u8` cavo, `u8` Wakeup, `u8` formato di CAPTURE,
poi i campi della v1.

**Link v2** (trame della v1: `0x7E 'P'`, tipo, `u16` seq, `u16` lunghezza ≤ 1024,
dati, CRC-32):

| Tipo | Nome | Dati |
|---|---|---|
| 8 | HELLO | versione, ruolo (0 PicoCalc, 1 computer), scheda, firmware, `u32` capacità, `u32` KB liberi |
| 9 | ITEM | gruppo, numero, nome, controllo di sovrascrittura, lunghezza, CRC → risposta: invia, salta, ferma |
| 10–14 | LIST, GET, PUT, MKDIR, DELETE | percorso relativo, posizione, dimensione, CRC |
| 15 | SCREEN | 320 × 320 RGB565 compresso a righe uguali |
| 16 | RESULT | codice dell'errore e testo |
| 17 | UNLOCK | fine di Examination sulla calcolatrice che riceve |

Ripresa: `PICOCALC/LINK/<crc>.part` con la posizione resa sicura ogni 64 KB. La
PicoCalc non ha un orologio: i `.part` si tolgono con OPT o dopo il
trasferimento riuscito, non «dopo sette giorni» come scritto in
PROGETTO_STUDIO §9.3.

## 8. Lavoro, tolleranze, piano

- **Nucleo**: `main_memory`, `storage_browser` (elenco, livelli, alberi, OPT),
  `power_policy`, `system_manager` (RESET, utente, versioni, lingua),
  `link_session` (v2, sopra `link_protocol`), `usb_disk` (blocchi, `@MainMem`), `exam_mode`.
- **Piattaforma Pico Plus**: pannello e luci, registro di spegnimento,
  descrittori e classe disco, ruolo di host con la classe CDC, BOOTSEL.
- **Interfaccia**: `memory_plus_app`, `system_plus_app`, `link_plus_app`; i
  sorgenti di oggi restano al Pico 2 W.
- **Tolleranze**: andata e ritorno di ogni voce **byte per byte**; schermo
  ricevuto uguale pixel per pixel; BACKUP → LOAD → record identico tranne i
  segreti.
- **Budget** (Plus): stima +150…250 KB su 4 305 960 B, molto sotto il 90 %
  (14 141 030 B); RAM statica in più ≤ 4 KB, buffer nella PSRAM.

| Fase | Contenuto |
|---|---|
| 2 | nucleo e formati, `memory_manager_test`, `system_manager_test`, `link_v2_test`, strumento Python v2 con il suo test; correzioni E0-1 ed E0-2 |
| 3 | controller, piattaforma, registro Available, `memory_flow_test`, `system_flow_test`, `link_flow_test` (un caso per voce), `tests/sim/memory_v131.txt`, `system_v131.txt`, `link_v131.txt` dalla **467** |
| 4 | cancello: due profili anche `--sanitize --tsan`; fuzzing ≥ 300 s: nuovi `fuzz_mainmem` (`.pcmem`, `@MainMem`) e `fuzz_memsys` (tasti nelle tre modalità), toccati `fuzz_link`, `fuzz_workspace`, `fuzz_typedfile`, `fuzz_modes`, `fuzz_ui`, `fuzz_eactivity`; simulatore; firmware delle due schede; Pico 2 W con `arm-none-eabi-nm`; relay 15/15; ritorno alla v1.30.0 |
| 5 | VERSION 1.31.0, guide `MEMORY.md`, `SYSTEM.md`, `LINK.md`, HARDWARE_TEST_v1.31.0, SVILUPPO, CHANGELOG, BUILD_STATUS, TESTING, ROADMAP, ripresa dalla v1.32.0 Distribution; PR verso `main` |

**Che cosa non si può verificare qui.** Disco USB, cavo tra due PicoCalc, risveglio, spegnimento
e consumi dipendono dall'hardware: nel cancello si provano il nucleo e la
compilazione, non il funzionamento sulla scheda. Finché le prove HW-551… non
sono fatte resta scritto «non provato su hardware».

## 9. Voci da confermare (V) e prove su hardware previste

| # | Voce | Scelta | Prova |
|---|---|---|---|
| V1 | COPY e DELETE senza voci scelte | voce evidenziata | HW-552 (fx-CG50) |
| V2 | Il tasto che riaccende la luce agisce anche? | sì a luce spenta, no a riposo | HW-564 (fx-CG50) |
| V3 | Conferma per le voci «Sì» rileggendo `@MainMem` | solo per i file aggiunti o cambiati | HW-575 (fx-CG50) |
| V4 | CURRENT senza una scelta precedente | lista senza voci scelte | HW-569 (fx-CG50) |
| V5 | EXIT dalla finestra di collegamento USB | si chiude, nessun collegamento | HW-573 (fx-CG50) |
| V6 | Registro `0x0E` del BIOS della tastiera e riaccensione | usato solo se dichiarato | HW-567 (PicoCalc) |
| V7 | Consumo a riposo | da misurare | HW-566 (PicoCalc) |
| V8 | Cavo USB-C – USB-C tra due moduli: nessuna tensione su VBUS dalla PicoCalc (tester, a cavo staccato), riconoscimento, ritorno alla porta verso il PC | funziona, secondo il codice dell'SDK e il forum | HW-571 (due PicoCalc) |
| V9 | Disco USB con Windows, macOS e Linux, velocità, ritorno alla seriale e a picotool | funziona | HW-574 (PicoCalc) |
| V10 | Schermo dal vivo: immagini al secondo | da misurare | HW-577 (PicoCalc) |

I numeri HW sono provvisori: l'elenco definitivo parte dalla **HW-551** nella
fase 5.

## 10. Domande per il proprietario (una sola richiesta, prima della fase 2)

Risposte del proprietario (29 dicembre 2026), prima della fase 2:

| # | Domanda | Proposta | Risposta |
|---|---|---|---|
| D-1 | **USB Flash**: la microSD come disco USB del PC, con `@MainMem`? | **sì**, come il manuale; è la parte con più rischio, perché si prova solo sulla scheda | **sì, come proposto** |
| D-2 | **Link v2** (decisione D5 di PicoCalc Studio): quanto ne entra ora? | **tutto tranne la finestra a più trame**: capacità, voci, elenco, lettura e scrittura, ripresa, schermo dal vivo | **sì, come proposto** |
| D-3 | **Modalità Examination** | **non farla**: EXAM spiega perché; un blocco non riconosciuto potrebbe far credere che la PicoCalc sia ammessa a un esame | **farla** |
| D-4 | **Due PicoCalc** (3PIN) | **UART a tre fili** su GP4/GP5 del connettore laterale, da confermare sulla scheda | **cavo USB-C – USB-C** tra le porte dei moduli Pimoroni, raggiungibili da fuori, anche per condividere file |
| D-5 | **Lingue** | **Italiano e English**: in inglese le tre modalità, conferme, errori e finestre comuni; il resto resta in italiano. Tradurre tutto (circa 2 100 testi) sarebbe una versione a parte | **sì, come proposto** |
| D-6 | **Risparmio energetico** | valori del manuale (**30 secondi** e **10 minuti**) più la scelta **Off**; allo scadere **riposo** con ritorno alla stessa schermata, spegnimento vero solo con Wakeup Off e un BIOS che lo permette | **sì, come proposto** |
| D-7 | **Password del Wi-Fi e token** in backup, file e trasferimenti | **mai**: restano sulla calcolatrice; dopo un LOAD su un'altra PicoCalc vanno riscritti | **sì, come proposto** |
| D-8 | **Limiti di STRGMEM** | più della fx-CG50: **tutti i livelli** di cartelle si aprono (i progetti Java ne hanno più di tre), **1 000 voci** per cartella, nomi interi | **sì, come proposto** |
| D-9 | **RESET STRGMEM, A&S, M&S e ALL** cancellano i file della microSD | **sì, solo dentro `PICOCALC`**, con due conferme | **sì, come proposto** |
