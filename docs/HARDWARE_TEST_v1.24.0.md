# Collaudo su PicoCalc fisica — v1.24.0 (migrazioni tolte, Recursion completa)

Questa procedura verifica sul dispositivo la v1.24.0
([reports/SVILUPPO_v1.24.0.md](reports/SVILUPPO_v1.24.0.md)): sulla **Pimoroni
Pico Plus 2 W** il firmware non contiene più le migrazioni della flash interna
(copia dei file del LittleFS della v1.22.1 e importazione del record della
v1.8.0), guarda quelle aree **in sola lettura** e avvisa chi salta la v1.23.0
([STORAGE.md](STORAGE.md)); **Recursion** è completa
([RECURSION.md](RECURSION.md)). Il **Raspberry Pi Pico 2 W è congelato**: la sua
immagine è quella della v1.23.0 salvo la versione e la data. **Nessuna voce è
stata provata su hardware**: fino a quando i risultati non arrivano dal
dispositivo nessuna voce è dichiarata provata. Riportare per ogni prova l'esito
(OK / KO / non eseguita), le righe di log richieste e, dove indicato, una foto o
un tempo.

Le prove **HW-01…HW-391** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.23.0](HARDWARE_TEST_v1.23.0.md))
restano valide con il firmware 1.24.0, salvo quelle della migrazione della
v1.23.0 (HW-372…HW-386 e HW-389: la v1.24.0 non copia più i file; si rifanno
con la v1.23.0 prima di passare alla v1.24.0) e la Recursion di base della
v1.17.0 (sostituita da HW-401…HW-415). Prove aggiuntive: **HW-392…HW-416**,
sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.24.0` (`picocalc_fxai_pico_plus_2w-v1.24.0.uf2`,
   `picocalc_fxai_pico2w-v1.24.0.uf2`) e della **v1.23.0**, controllati con
   `sha256sum -c SHA256SUMS`, oppure compilati con `scripts/build.sh --board …`
   (Plus 3 777 160 B, Pico 2 W 1 957 784 B, [BUILD_STATUS.md](BUILD_STATUS.md)).
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[flash]`, `[DIAG]`, `[fault]`).
3. **Plus A**: v1.23.0 installata, migrazione della v1.23.0 **finita**, microSD
   con file di ogni modalità (Graph con sfondo, eActivity con immagine, CSV,
   foglio, Geometry, Picture Plot, Dyna, Conic, Financial, un `.pcrecur` salvato
   dalla v1.23.0 con an+1 = 0.5an+1, Start 0, End 8, a0 1) e, se possibile, la
   cartella `PICOCALC/FLASHOLD` di un conflitto. Annotare cronologia, variabili,
   funzioni di Graph e la formula di Recursion.
4. **Plus B**: v1.22.1 installata con **«Archivio file» = Flash interna** e
   qualche file dentro (un progetto Graph, un'immagine, un documento eActivity);
   annotare i byte (MEMORY › F3 FILES).
5. Se disponibile, **Plus C** con la v1.8.0 (workspace nella flash a 0x3E0000).
6. Un Raspberry Pi Pico 2 W con la v1.23.0. Un cronometro.

## 1. Aggiornamento e flash interna

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-392 | **Plus A**: aggiornamento **v1.23.0 → v1.24.0** | nessun avviso all'avvio; cronologia, variabili, liste, matrici, funzioni di Graph, V-Window come prima; tutti i file della microSD si aprono come con la v1.23.0 (Graph con sfondo, documento eActivity con l'immagine, CSV, foglio, costruzione, Picture Plot, Dyna, Conic, Financial); SYSTEM › INFO «1.24.0», «File: microSD» (screenshot 295) | foto, log `[flash]` |
| HW-393 | **Plus A**: eActivity con la cartella `FLASHOLD` di un conflitto della v1.23.0 | la voce `[FLASHOLD]` c'è e apre i documenti della copia con le loro immagini (screenshot 291–294) | foto |
| HW-394 | **Plus A**: Recursion dopo l'aggiornamento | MENU › 8 senza triangolo; la formula an+1 della v1.23.0 e Start/End ci sono; il `.pcrecur` della v1.23.0 si apre (OPTN › FILE › OPEN) con tipo, formula, Start/End, a0 | foto |
| HW-395 | **Plus A**: SYSTEM › DIAG (F2 tutte le prove) | MEM con il settore diagnostico a 0xEFC000; **FLS eseguita e OK** (sempre, senza rinvii); INT «flash ≤ v1.22.1 (sola lettura): nessun file da copiare» (oppure «controllo non attivo» se l'immagine supera 0x401000); SD OK | righe `[DIAG]` |
| HW-396 | **Plus B** (v1.22.1, file nella flash interna): aggiornamento **direttamente** alla v1.24.0 | a ogni avvio l'avviso a tutto schermo «Ci sono file della flash interna di una versione ≤ 1.22.1 non ancora copiati: installa la v1.23.0, avviala con la microSD e poi torna alla v1.24.0» (screenshot 296); EXIT porta al menu principale; il workspace della v1.22.1 si legge; DIAG INT «LittleFS con file non copiati: installare la v1.23.0» | foto, log `[flash]` |
| HW-397 | **Plus B**: usare la v1.24.0 per qualche minuto (salvare un file sulla SD), poi installare la **v1.23.0** con la microSD | la v1.23.0 trova i file della flash **intatti** e li copia sulla SD con gli stessi byte (la v1.24.0 non ha scritto nulla in quell'area); il file salvato con la v1.24.0 resta | foto della migrazione, `ls -lR` |
| HW-398 | **Plus B**: di nuovo la v1.24.0 | nessun avviso; DIAG INT «nessun file da copiare» o «migrazione v1.23.0 finita (…)»; file tutti sulla SD | foto, righe `[DIAG]` |
| HW-399 | **Plus C** (v1.8.0, se disponibile): aggiornamento diretto alla v1.24.0 | avviso «C'e' un workspace della v1.8.0 non ancora importato…»; nessun salvataggio del record (cambiare un'impostazione, riavviare: non resta); poi v1.23.0: importa il workspace della v1.8.0; poi v1.24.0: nessun avviso | foto, log |
| HW-400 | **Pico 2 W**: aggiornamento v1.23.0 → v1.24.0 | identico alla v1.23.0 (SYSTEM con «Archivio file», LittleFS interno, DIAG INT con la prova di scrittura, Recursion non presente); INFO 1.24.0 | foto |

## 2. Recursion (Plus)

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-401 | Formule: an+1 = −0.8an+2 (un carattere apre la riga, F4 n.an·· o F2 inserisce an), bn+1 = 0.5bn+1 | elenco come la schermata 297; il «=» evidenziato nel colore della successione | foto |
| HW-402 | F3 TYPE: an (an = 3n−1 con F4 › n), an+2 (an+2 = an+1 + an, F4 su due pagine con ▶) | menu della schermata 298; le formule di ogni tipo restano separate; an+1 in an+1 = f(…) dà Syntax ERROR e la formula non cambia | foto |
| HW-403 | F1 SEL+S: SELECT, STYLE (Thick), COLOR; F2 DELETE (No, poi Sì) | schermata 299; la successione tolta non va in tabella né nei grafici | foto |
| HW-404 | F5 SET: Start 0, End 12, a0 0, b0 4, bnStr 4; poi F2 a1 con Start 0 | schermata 300; con a1 e Start 0 «Range ERROR»; con Start 1, a1 1, a2 1 (an+2) va bene (schermata 316) | foto |
| HW-405 | SHIFT MENU (SET UP): ΣDisplay On; F6 TABLE | colonne n an bn Σan Σbn (schermata 302); il valore della cella in basso | foto |
| HW-406 | **Tabella da 1 000 righe** (End 999, an+1 = an + 1): cronometrare; ripetere e premere **AC** a metà | la tabella arriva senza blocchi della tastiera (tempo); AC: «Break: calcolo interrotto», righe fatte sullo schermo | tempo, foto |
| HW-407 | F5 GPH-CON (con Σ: F1 an), ZOOM AUTO, F1 TRACE (←→, ↑↓), ZOOM IN/OUT/BOX/FACTOR/ORIG, + e −, frecce senza TRACE, SHIFT F3 V-WIN | schermate 303, 304, 309; il punto della traccia e le coordinate seguono i tasti; la finestra si sposta con le frecce | foto |
| HW-408 | F6 GPH-PLT; SKETCH (Line, Vert, Plot, Hztl, Cls) | i soli punti; gli schizzi restano dopo zoom e spostamenti e spariscono con Cls (schermata 310) | foto |
| HW-409 | F3 PHASE con due successioni e con tre (a•b, b•c, a•c), anche con ΣDisplay On | schermata 305; con tre il sottomenu; Σa•b… con Σ | foto |
| HW-410 | F4 **WEB-GPH**: EXE una linea alla volta, ↑↓ cambiano successione, ZOOM AUTO | schermata 306; dopo l'ultima linea il giudizio: an+1 = −0.8an+2 «converge a 1.111111111» (schermata 307); an+1 = 2an+1 da 3 «diverge»; an+1 = 3.5an(1−an) da 0.5 «ciclo di periodo 4»; tempo del giudizio | foto, tempi |
| HW-411 | WEB con il tipo an+2 o una formula con n | «Math ERROR: WEB richiede an+1=f(an)» | foto |
| HW-412 | SET UP Dual Screen T+G; GPH-PLT; G⇔T (F6 / SHIFT F6) | grafico in alto, tabella in basso (schermata 308); il cursore passa da una parte all'altra; TRACE e ZOOM nella parte alta | foto |
| HW-413 | Run-Matrix › VARS › RECURSION › FORMULA (`"0.5bn+1"→bn+1`), RANGE (R End), Result | schermata 311; la formula compare in Recursion; Result dà la matrice in MatAns (schermata 312); dopo F2 DEL della tabella Result dà «Memory ERROR» | foto |
| HW-414 | OPTN › FILE › SAVE·AS `SUCC`, poi riavvio e OPEN | `PICOCALC/RECUR/SUCC.pcrecur` sulla SD (schermata 317); dopo il riavvio lo stato (tipo, tre formule, stili, Start/End, termini, Σ) c'è; OPEN lo ricarica | foto, byte del file |
| HW-415 | Ritorno alla **v1.23.0** con lo stato della v1.24.0, poi di nuovo v1.24.0 | la v1.23.0 si avvia (Recursion di base con an+1 e Start/End); la v1.24.0 ritrova le tre formule, gli stili e i termini (sezione v2 conservata) | foto |

## 3. Memoria e prestazioni

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-416 | Log all'avvio e SYSTEM › INFO dopo HW-401…HW-415 | `[mem]` e `[psram]` come nella v1.23.0; nessun `[fault]`; tempi di apertura delle modalità e dell'autosalvataggio uguali alla v1.23.0 (HW-388) | log, tempi |
