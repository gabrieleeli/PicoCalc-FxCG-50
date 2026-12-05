# Collaudo su PicoCalc fisica — v1.23.0 (file sulla microSD, partizione allargata)

Questa procedura verifica sul dispositivo la v1.23.0
([reports/SVILUPPO_v1.23.0.md](reports/SVILUPPO_v1.23.0.md)): sulla **Pimoroni
Pico Plus 2 W** tutti i file dell'utente vanno sulla **microSD**, la flash
interna tiene solo il **record del workspace**, la partizione del firmware
arriva a 0xEFC000 e i file che la v1.22.1 aveva nella flash interna si
**copiano sulla microSD** al primo avvio ([STORAGE.md](STORAGE.md)). Il
**Raspberry Pi Pico 2 W è congelato**: la sua immagine è quella della v1.22.1
salvo la versione e la data. **Nessuna voce è stata provata su hardware**:
fino a quando i risultati non arrivano dal dispositivo nessuna voce è
dichiarata provata. Riportare per ogni prova l'esito (OK / KO / non eseguita),
le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-371** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.22.1](HARDWARE_TEST_v1.22.1.md))
restano valide e vanno eseguite con il firmware 1.23.0, salvo quelle che
scelgono «Archivio file» = Flash interna sulla Plus (la voce non c'è più: si
fanno con la microSD). Prove aggiuntive: **HW-372…HW-391**, sulla Plus salvo
dove indicato.

## 0. Preparazione

1. UF2 della release `v1.23.0` (`picocalc_fxai_pico_plus_2w-v1.23.0.uf2`,
   `picocalc_fxai_pico2w-v1.23.0.uf2`), controllati con `sha256sum -c SHA256SUMS`,
   oppure compilati con `scripts/build.sh --board …` (Plus 3 774 408 B,
   Pico 2 W 1 957 784 B, [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[flash]`, `[fmig]`, `[DIAG]`, `[fault]`).
3. Una Plus con la **v1.22.1** installata e **«Archivio file» = Flash interna**
   con dentro: un progetto Graph `SINE.pcgraph` con lo sfondo Pict 3 e un
   overlay di CAPTURE, `PICT03` e un'immagine `IMG` in PICT, una cattura in
   CAPT, un CSV di liste e uno di Mat A, un documento eActivity con una riga
   immagine `IMG.pcpict` e una striscia Graph, un documento in
   `EACT/SCUOLA/A/B` (tre livelli) e una cartella vuota `EACT/VUOTA`, un file
   per Spreadsheet, Geometry (con sfondo), Picture Plot (con sfondo), Dyna,
   Recursion, Conic, Financial; un pacchetto ricevuto con Link. Annotare i
   byte di ogni file (MEMORY › F3 FILES) e fotografare il documento eActivity.
4. Due microSD FAT32: **A** vuota; **B** con `PICOCALC/PICT/IMG.pcpict` di un
   contenuto diverso (un'altra immagine con lo stesso nome). Una microSD con
   l'interruttore di protezione. Un cronometro.
5. Sul PC il repository (screenshot 284–295) e `tools/picocalc_link.py`.

## 1. Prove

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-372 | Aggiornamento alla v1.23.0 **senza microSD**; accensione | finestra «Storage ERROR: inserire la microSD per copiare N file della flash interna (restano intatti)» (screenshot 284); MENU usabile; cronologia, variabili, funzioni di Graph come prima (record della v1.22.1 letto) | foto, log `[flash]` e `[fmig]` |
| HW-373 | SYSTEM: la voce «Archivio file» non c'è; F3 FLASH | screenshot 285–286: N file e cartelle, «microSD assente…»; F2 FILE elenca i file con i byte annotati (screenshot 287) | foto |
| HW-374 | Senza SD: Graph › FILE › OPEN, Statistics › CSV LOAD, eActivity, Program, Run-Matrix › CAPTURE | ogni volta «microSD assente: inserire la microSD» (screenshot 288), nessun blocco; la modalità resta usabile | foto di due casi |
| HW-375 | Nel menu principale inserire la microSD **A** | entro ~2 s si apre SYSTEM › FLASH e la copia parte da sola con la barra (screenshot 289) e finisce con «Migrazione finita: N file copiati…» (screenshot 290) | foto, tempo della copia, log |
| HW-376 | Sul PC: la scheda A | tutti i file nello stesso percorso con gli stessi byte; `EACT/VUOTA` e `EACT/SCUOLA/A/B` presenti; `PICOCALC/FLASHMIG.txt` con l'elenco; nessun `.tmp`/`.bak` | elenco con i byte (`ls -lR`), `FLASHMIG.txt` |
| HW-377 | Riaprire dalla SD: il progetto SINE in Graph (sfondo e overlay), il documento eActivity (immagine e striscia Graph), lo SKETCH, i CSV, il foglio, la costruzione con lo sfondo, Picture Plot con lo sfondo, il file di Dyna/Recursion/Conic/Financial | tutto si apre come nella v1.22.1, immagini comprese | foto del documento e del grafico |
| HW-378 | DIAG dopo la migrazione | MEM: «diag 0xEFC000 workspace 1.0M (A/B) 0xEFF000», «file: microSD; flash v1.22.1 11.0M a 0x401000 (sola lettura)»; INT: «LittleFS v1.22.1: area libera…», «migrazione finita: …»; FLS eseguita e OK; SD OK | righe `[DIAG]` |
| HW-379 | Ripetere HW-372…HW-375 su un'altra Plus con la v1.22.1 e la microSD **B** (conflitto su `IMG.pcpict`) | «1 conflitti»; sulla SD `PICT/IMG.pcpict` è ancora quella della scheda B; `PICOCALC/FLASHOLD/` contiene **tutti** i file della flash con la stessa struttura | `ls -lR PICOCALC/FLASHOLD`, foto della schermata |
| HW-380 | eActivity con la scheda B: voce `[FLASHOLD]` (screenshot 291–293), aprire il documento | la riga immagine mostra l'immagine **della flash**; la striscia Graph mostra il suo sfondo; nella cartella principale lo stesso documento mostra l'immagine della scheda B (screenshot 294); EXIT dalla radice della copia torna alla cartella principale | foto delle due versioni |
| HW-381 | **Alimentazione tolta durante la copia** (staccare la batteria/USB a metà della barra, con un file grande, ≥ 1 MB, nella flash) | al riavvio con la SD la copia riparte e finisce; sulla SD nessun file parziale, nessun doppione, nessun `.tmp`; i file identici ai byte annotati | log, `ls -lR` |
| HW-382 | Ripetere HW-381 staccando l'alimentazione subito dopo «Migrazione finita» (entro 1 s) | al riavvio niente da copiare oppure la migrazione finisce subito («0 copiati, N uguali»); DIAG INT «area libera» | log |
| HW-383 | SD **piena** (riempita sul PC lasciando 100 KB) al primo avvio | «microSD piena: servono … KB, liberi … KB»; i file restano nella flash (F2 FILE); liberato spazio sul PC e reinserita, la copia riparte | foto |
| HW-384 | SD **protetta** dall'interruttore | «microSD protetta in scrittura: togliere la protezione»; nessuna perdita | foto |
| HW-385 | **SD estratta a metà della copia** | «microSD assente…»; reinserita nel menu principale la copia riparte e finisce; nessun `.tmp` rimasto | foto, `ls -lR` |
| HW-386 | AC durante la copia; poi EXIT dalla schermata con la SD inserita | «Break: copia interrotta…»; nel menu principale la copia **non** riparte da sola finché la SD non viene tolta e reinserita; SYSTEM › F3 › F1 RIPRENDI la finisce | foto |
| HW-387 | **SD estratta durante il salvataggio di un file**: eActivity (EXIT › Sì), editor di Program (MENU), editor di Python (MENU) | eActivity: «microSD assente…», il documento resta aperto con le modifiche e si salva da solo entro ~1 s dal reinserimento («Salvato …»); Program/Python: tornando nella modalità l'editor ha ancora il testo e si salva al reinserimento; nessuna perdita | foto, contenuto dei file sul PC |
| HW-388 | **Tempi dell'autosalvataggio e dell'apertura delle modalità** con la cronologia piena (200 righe), liste da 900 elementi, Mat A 20×20: cronometrare l'autosalvataggio (toast/LED) e l'apertura di Run-Matrix, Graph, Statistics, EQUATION, 3D Graph, con e **senza** microSD, confrontati con la v1.22.1 sullo stesso dispositivo | tempi uguali alla v1.22.1 (lo stato di lavoro non tocca la SD; nessuna differenza con o senza scheda) | tabella dei tempi |
| HW-389 | Ritorno alla **v1.22.1** dopo la migrazione, poi di nuovo v1.23.0 | v1.22.1: il workspace si legge, «Archivio file» = microSD, i file sono sulla SD; scegliendo Flash interna trova un LittleFS vuoto (formattato). Salvare un file nella flash con la v1.22.1, tornare alla v1.23.0: quel file si copia sulla SD | foto, log |
| HW-390 | UF2 della Plus copiato su un **Pico 2 W** (chip da 4 MB) | avviso dell'UF2 sbagliato come nella v1.22.1; nessuna lettura né cancellazione della flash oltre il chip; reinstallando l'UF2 del Pico 2 W i suoi dati ci sono | foto, log `[flash]` |
| HW-391 | **Pico 2 W**: aggiornamento alla v1.23.0 | identico alla v1.22.1 (SYSTEM con «Archivio file», LittleFS interno, DIAG INT con la prova di scrittura); INFO 1.23.0 | foto |
