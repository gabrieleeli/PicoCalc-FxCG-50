# PicoCalc Studio — documento di progetto

**Stato: progetto con le decisioni D1–D4 confermate dal proprietario
([§14](#14-domande-aperte)). Nessun codice dell'app esiste ancora.**
Riferimento: firmware v1.30.0 (`main`, commit `b4b5bdf`), dicembre 2026.

PicoCalc Studio è un'app per computer (macOS, Windows, Linux) che accompagna
il firmware PicoCalc FxCG-50: trasferisce file, converte foto e video, installa
e personalizza il firmware, crea e prova app per la calcolatrice.

Nel testo **[M]** indica un valore misurato per questo documento (come, in
[appendice A](#appendice-a--misure)), **[D]** un valore preso dai sorgenti o dai
documenti del repository, **[S]** una stima da confermare. Il firmware non è
ancora stato provato su una PicoCalc vera: tutto ciò che riguarda velocità USB,
microSD, display e colori resta [S] fino al collaudo.

## Indice

1. [In breve: le decisioni proposte](#1-in-breve-le-decisioni-proposte)
2. [Obiettivi, utenti e casi d'uso](#2-obiettivi-utenti-e-casi-duso)
3. [Architettura](#3-architettura)
4. [«App per la PicoCalc»: che cosa significa](#4-app-per-la-picocalc-che-cosa-significa)
5. [Grafica: immagini, icone, font, schermate](#5-grafica-immagini-icone-font-schermate)
6. [Conversione dei contenuti: foto, video e altro](#6-conversione-dei-contenuti-foto-video-e-altro)
7. [Formati](#7-formati)
8. [Personalizzazione del firmware](#8-personalizzazione-del-firmware)
9. [Trasferimento](#9-trasferimento)
10. [Prova senza dispositivo: il simulatore](#10-prova-senza-dispositivo-il-simulatore)
11. [Repository e licenze](#11-repository-e-licenze)
12. [Distribuzione e aggiornamenti](#12-distribuzione-e-aggiornamenti)
13. [Rischi](#13-rischi)
14. [Domande aperte](#14-domande-aperte)
15. [Piano a versioni](#15-piano-a-versioni)
16. [Che cosa serve dal firmware](#16-che-cosa-serve-dal-firmware)
- [Appendice A — Misure](#appendice-a--misure)
- [Appendice B — Fonti esterne](#appendice-b--fonti-esterne)

---

## 1. In breve: le decisioni proposte

| Tema | Proposta | Perché, in una riga |
|---|---|---|
| Tecnologia | **Tauri 2**: nucleo in Rust, interfaccia web in TypeScript, codice C++ del firmware in un **processo separato** | app piccola, seriale e file nativi, editor web maturi; il simulatore resta il C++ vero |
| App per la PicoCalc | **pacchetto `.pcapp`** sulla microSD, eseguito dagli interpreti che esistono già (C, C++, C#, Java, Python) | nessun codice nativo di terzi, stessa app su firmware diversi grazie al livello di API |
| Prima di `.pcapp` | Studio esporta gli stessi progetti in `PICOCALC/CODE/<LING>` | funziona con il firmware di oggi, senza aspettare |
| Foto | `.pcpict` versione 1, con anteprima dal file prodotto | si legge su ogni firmware e ogni scheda |
| Video | **flipbook `.pcbook` con il tempo in `.pcplot`** per Picture Plot, già nella MVP | serve ad analizzare traiettorie; formati e firmware esistono già |
| Firmware su misura | profilo **`.pcfw`**, solo per la Pico Plus 2 W, build **locale** con toolchain scaricata su richiesta | il Pico 2 W è congelato; nessun server da mantenere |
| Trasferimento | nella MVP **microSD** e Link di oggi sulla USB del modulo; poi Link sulla **USB-C della PicoCalc** ed estensioni negoziate | la MVP non dipende da un firmware nuovo |
| Repository | **stesso repository**, cartella `studio/` | formati, simulatore e vettori di prova devono cambiare insieme al firmware |
| Licenza | **GPL-3.0**, come il firmware | Studio contiene codice del firmware |
| Linux | AppImage, `.deb`, `.rpm`, AUR; Flatpak dopo | USB e seriale dentro la sandbox di Flatpak richiedono lavoro in più |
| MVP (0.1) | trasferimento file, foto e video per Picture Plot, installazione del firmware ufficiale | tutto si può fare **senza toccare il firmware** |

Tre osservazioni cambiano le priorità dell'idea iniziale:

- **Togliere modalità dal firmware serve a poco sulla Pico Plus 2 W, e oggi
  per metà di esse non compila** ([§8.1](#81-come-funziona-oggi)).
  L'immagine occupa 4,31 MB su 14,14 MB di budget [M]: spegnere una modalità
  accorcia il menu, ma non dà né velocità né spazio di cui ci sia bisogno. Il
  valore della personalizzazione sta nelle icone, nelle opzioni del display e
  nelle modalità proprie. Per questo è l'ultima delle funzioni grandi. Se lo
  scopo è solo un menu più corto, basterebbe un'opzione «modalità visibili» in
  SYSTEM ([domanda D9](#14-domande-aperte)).
- **La USB-C della PicoCalc oggi non trasferisce file.** È collegata alla UART0
  con un convertitore seriale, ma il firmware la lascia spenta: Link usa la USB
  **del modulo Pico** ([§9.2](#92-le-due-porte-usb)). Per usare il cavo che si usa
  ogni giorno serve una modifica al firmware (FW-5); fino ad allora la via più
  comoda è la microSD.
- **Per «video» si intende l'analisi, non la visione.** Un video diventa al più 30
  fotogrammi su cui segnare i punti in Picture Plot. Un lettore di filmati non è
  previsto.

---

## 2. Obiettivi, utenti e casi d'uso

### 2.1 Obiettivi

1. Usare la PicoCalc con il computer **senza terminale**: oggi servono
   `picocalc_link.py`, `pict_tool.py`, CMake e la copia manuale dei file.
2. Mostrare sul computer **quello che si vedrà sul display**: stesse
   dimensioni, stessi colori a 16 bit, stesso firmware nel simulatore.
3. Non perdere mai dati: scritture atomiche, verifica dopo la copia, conferma
   prima di sostituire.
4. Funzionare senza rete, tranne per scaricare firmware, toolchain e
   aggiornamenti. Nessun account e nessuna telemetria.

### 2.2 Che cosa Studio non è

- Non è un clone dei programmi per PC di Casio, non apre i loro formati
  (`.g3p`, `.g3m`, `.g3a`) e non contiene materiale Casio.
- Non è un ambiente per sviluppare il nucleo del firmware: per quello restano
  gli strumenti del repository.
- Non è un negozio di app: un eventuale catalogo sarà un indice statico, come
  quello delle librerie.

### 2.3 Utenti

| Utente | Che cosa vuole | Che cosa sa fare |
|---|---|---|
| **Studente** | mettere foto, programmi e dati sulla calcolatrice, aggiornare il firmware | usa il computer, non il terminale |
| **Autore di app** | scrivere un programma con grafica, provarlo e darlo ad altri | conosce uno dei linguaggi di Program o Python |
| **Chi personalizza** | un firmware con le proprie icone e modalità | sa che cos'è un UF2, non vuole installare una toolchain a mano |
| **Proprietario e contributori** | pubblicare versioni, collaudare, raccogliere schermate e diagnostica | conosce tutto il progetto |

### 2.4 Casi d'uso passo per passo

**C1 — Mettere una foto sulla calcolatrice (MVP).** Marta vuole la foto di una
fontana in Picture Plot.
1. Trascina `fontana.jpg` nella finestra di Studio.
2. Sceglie «Picture Plot (320×282)», sposta il riquadro di ritaglio e lascia
   il dithering spento: l'anteprima 1:1 mostra il risultato e «124 KB».
3. Scrive il nome `FONTANA`; Studio accetta solo i nomi validi sulla scheda.
4. Inserisce la microSD nel computer e preme «Copia su PicoCalc».
5. Studio scrive un file temporaneo in `PICOCALC/PICT`, lo rilegge, confronta
   il CRC, lo rinomina in `FONTANA.pcpict` e propone di espellere la scheda.
6. Sulla PicoCalc: Picture Plot › OPEN › `FONTANA`.

**C2 — Mandare un programma via USB (MVP).** Luca ha scritto `primi.cpp`.
1. Collega la USB del modulo Pico ([§9.2](#92-le-due-porte-usb)); Studio mostra
   «PicoCalc su COM5».
2. Trascina `primi.cpp`; Studio propone `PICOCALC/CODE/CPP/primi.cpp`.
3. Preme «Invia». Studio mostra che cosa fare sulla calcolatrice:
   «MENU › E Link › F2 RECEIVE».
4. La barra arriva in fondo; Studio mostra il passo finale: «F1 APPLY per
   scrivere il file».
5. Sulla PicoCalc: Program › `CPP` › `primi.cpp` › RUN.

**C3 — Aggiornare il firmware (MVP).** Esce una versione nuova.
1. Studio la segnala e mostra le note di rilascio.
2. Marta sceglie la scheda (Pico Plus 2 W); Studio scarica l'UF2 e controlla
   impronta SHA-256, scheda, versione e dimensione
   ([§8.7](#87-verifica-delluf2)).
3. Studio ricorda di salvare il workspace e spiega come entrare in BOOTSEL, con la
   USB **del modulo**, non con la USB-C della PicoCalc.
4. Compare il disco `RP2350`: Studio chiede conferma e copia l'UF2.
5. Il disco sparisce, la scheda riparte e la porta seriale ricompare: Studio
   scrive «Installato, controlla la versione in SYSTEM». Non dichiara riuscito
   ciò che non può verificare.

**C4 — Salvare tutto prima di un aggiornamento (MVP).**
1. Con la microSD nel computer, «Copia di sicurezza» crea
   `PicoCalc-2027-01-15.zip` con la cartella `PICOCALC` e un elenco SHA-256.
2. Il workspace sta nella flash interna: Studio guida a inviarlo con Link ›
   SEND › ALL e aggiunge il `.pclink` ricevuto alla copia.
3. «Ripristina» mostra le differenze file per file prima di scrivere.

**C5 — Creare un gioco (0.2, poi 0.5).** Sara vuole «Serpente» in C++.
1. «Nuovo progetto» › C++ › modello «Gioco a griglia».
2. Scrive il codice; gli errori compaiono con file, riga e colonna, dati dallo
   **stesso compilatore** della calcolatrice.
3. «Prova» apre il simulatore con il progetto già in `CODE/CPP/SERPENTE`; i
   tasti del computer sono quelli della PicoCalc.
4. «Installa» copia il progetto sulla microSD o lo manda con Link.
5. Dalla versione 0.5 «Crea pacchetto» produce `SERPENTE.pcapp` con icona e
   versione, e l'app compare nel menu APPS della calcolatrice.

**C6 — Disegnare uno sprite e un'icona (0.4).**
1. Sara apre «Risorse» e crea «testa», 16×16.
2. Disegna con la tavolozza RGB565; accanto vede la figura 1:1 e a 320×320.
3. Crea l'icona 56×40 e la vede dentro una riproduzione del menu.
4. Salva: le risorse entrano nel progetto e il codice le usa per nome.

**C7 — Studiare il lancio di una palla (MVP).** Un professore ha filmato un lancio
con il telefono, a 30 fotogrammi al secondo.
1. Trascina `lancio.mp4` e sceglie sulla linea del tempo il tratto da 2,0 a 3,5 s.
2. Studio propone «23 fotogrammi, uno ogni 2, T = 0,0667 s»: sono fotogrammi veri
   del video, non interpolati.
3. Ritaglia la zona della traiettoria; il ritaglio vale per tutti i fotogrammi.
4. Segna i due estremi di un'asta lunga 1 m e l'origine: gli assi saranno in metri.
5. Preme «Copia su PicoCalc»: `LANCIO.pcbook` e `LANCIO.pcplot` vanno insieme in
   `PICOCALC/PICT` sulla microSD.
6. Sulla PicoCalc: Picture Plot › `LANCIO` › OPTN › Plot. Mette un punto per
   fotogramma; la colonna T è già in secondi.
7. AXTRNS › T-Y e REG › X²: dal coefficiente ricava l'accelerazione di gravità.

**C8 — Un firmware su misura (0.7).** Paolo non usa Financial e vuole icone sue.
1. «Firmware» › «Nuovo profilo» dalla v1.40.0, Pico Plus 2 W.
2. Spegne Financial e sostituisce due icone; la barra del budget si aggiorna.
3. La prima volta Studio chiede di scaricare la toolchain, con la dimensione.
4. «Compila»: pochi minuti; poi dimensione, SRAM ed esito dei test del profilo.
5. «Installa» segue C3; SYSTEM mostra `1.40.0+paolo`, non una versione ufficiale.

---

## 3. Architettura

### 3.1 Quanto codice del firmware si può riusare

Il firmware compila già sul PC: `tests/CMakeLists.txt` produce la libreria
`fxai_core` e il simulatore `picocalc_sim` con lo stesso codice della
calcolatrice.

| Parte | Dove | Riuso | Ostacoli |
|---|---|---|---|
| Codec dei file (`pict`, `typed_files`, `eactivity`, `spreadsheet`, `csv_io`, `link_protocol`…) | `src/*.cpp` | **alto**, C++ puro | fanno parte di `fxai_core`: conviene un solo processo che li contiene tutti |
| Compilatori di Program | `src/program_*.cpp` | **alto**: diagnostica con file, riga e colonna | nessuno per la sola compilazione; l'esecuzione usa le coroutine |
| Python (MicroPython 1.24.1) | `third_party/micropython`, `src/python_*.cpp` | **alto** | coroutine |
| Simulatore | `src/platform/host` | **alto** | oggi legge uno script; lo stato è in variabili globali, quindi **una PicoCalc per processo** |
| Disegno, font, icone | `src/graphics_engine.cpp`, `src/font_*.cpp`, `drawAppIcon` | **alto** per l'anteprima | nessuno |
| Driver del Pico | `src/platform/pico` | nessuno | solo hardware |

Le prove di portabilità fatte per questo documento:

| Bersaglio | Esito [M] | Che cosa manca |
|---|---|---|
| Linux, GCC 13 | compila (`RelWithDebInfo`) | con `Release` (`-O3`) due avvisi `format-truncation` di `unit_formats.cpp` diventano errori: si usa il tipo di build del progetto |
| Windows, mingw-w64 | non compila ancora: falliscono 5 file C++ su 170 sorgenti fuori da MicroPython, e tutto MicroPython per un solo header | `ucontext.h` (coroutine e Python: servono le Fiber di Windows), `alloca.h`, `malloc_usable_size`, `M_PI`, un inizializzatore `constinit` di `mem_pools.cpp`. Dopo queste correzioni va riprovato: altri errori possono comparire nel collegamento |
| WebAssembly, Emscripten | **non conclusivo**: la versione provata (3.1.6 di Ubuntu) non ha `<memory_resource>`, che il nucleo usa ovunque | un Emscripten recente; `ucontext` assente a esecuzione (Asyncify o Fiber); la raccolta dei registri di MicroPython richiede `setjmp` |

**Libreria, WebAssembly o processo separato?**

| Modo | Vantaggi | Problemi | Uso |
|---|---|---|---|
| Libreria C++ caricata nell'app | nessun processo in più | un crash o un ciclo infinito blocca Studio; stato globale: una sola calcolatrice, nessun riavvio pulito | no |
| WebAssembly nella pagina | isolato, un solo file per i tre sistemi, usabile anche in un sito | le coroutine richiedono Asyncify o l'API Fiber, più lente e da mantenere; secondo ambiente di compilazione | dopo la 1.0, per una demo nel browser |
| **Processo nativo separato (sidecar)** | è il codice già provato dai test del repository; si riavvia pulito; un crash non tocca Studio; più calcolatrici insieme | un eseguibile da compilare e firmare per ogni sistema | **scelto** |

### 3.2 Confronto delle tecnologie

| | **Tauri 2 + Rust** | **Qt 6 / C++** | **Electron** | **Flutter** |
|---|---|---|---|---|
| Interfaccia | web nella WebView del sistema | widget o QML | web in Chromium incluso | widget disegnati da Flutter |
| Riuso del firmware C++ | processo separato (o FFI) | **diretto**, stesso linguaggio e CMake | processo separato, WASM o modulo Node | processo separato o FFI |
| Editor di codice | CodeMirror 6 o Monaco | QScintilla o editor proprio | CodeMirror 6 o Monaco | pacchetti meno completi |
| Seriale, file, dischi | crate Rust mature | Qt SerialPort | moduli nativi Node da ricompilare | plugin di terzi, qualità variabile |
| Dimensione dell'app [S] | 10–20 MB | 40–80 MB | 100–200 MB | 30–60 MB |
| Memoria [S] | media | bassa | alta | media |
| Uguale sui tre sistemi | **no**: WebKitGTK, WKWebView, WebView2 | sì | **sì** | sì |
| Pacchetti Linux | AppImage, deb, rpm dallo strumento | da costruire a mano (linuxdeploy, CPack) | AppImage, deb, rpm da electron-builder | da costruire a mano |
| Aggiornamento automatico | incluso, con firma obbligatoria | da aggiungere | incluso o electron-updater | da aggiungere |
| Sicurezza | interfaccia separata, permessi dichiarati comando per comando | un solo processo | buona solo con configurazione attenta | un solo processo |
| Licenza | MIT/Apache-2.0 | LGPL-3.0/GPL-3.0 | MIT | BSD-3 |
| Rischio principale | difetti di WebKitGTK su Linux | più lavoro per editor e interfaccia curata | peso; aggiornamenti continui di Chromium | seriale, USB ed editor poco maturi sul desktop |

### 3.3 Raccomandazione: Tauri 2 + Rust

1. **Il lavoro di Studio sono file binari, porte seriali e dischi.** Rust è
   adatto: controlla gli accessi fuori dai limiti e ha librerie per i tre sistemi.
2. **L'interfaccia è fatta di editor**: codice, immagini, ritagli, linee del
   tempo. Nel mondo web esistono già; in Qt andrebbero in gran parte costruiti.
3. **Il vantaggio maggiore di Qt, il riuso diretto del C++, qui conta meno**:
   il simulatore va comunque in un processo separato, per lo stato globale e
   per isolare i programmi dell'utente. Con Tauri il codice riusato è lo stesso.
4. Pacchetti, aggiornamento firmato e CI per i tre sistemi sono già previsti.

Lo svantaggio serio è la WebView di Linux, con difetti noti su alcune schede
NVIDIA. Misure: interfaccia senza WebGL (l'immagine più grande è 320×320, basta
il canvas 2D), prova su WebKitGTK in CI e variabile
`WEBKIT_DISABLE_DMABUF_RENDERER=1` documentata.

**Quando cambiare idea.** Alla fine della 0.1 una prova di un giorno (simulatore
a 30 fps in una finestra Tauri su Ubuntu, Fedora e Arch) deve riuscire. Se non
riesce il ripiego è **Electron**, non Qt: l'interfaccia web, i formati e il
sidecar restano; si riscrive il collegamento con il sistema.

### 3.4 Componenti

```
┌──────────────── Interfaccia (TypeScript, WebView) ────────────────┐
│ Dispositivo · Foto · Video · Progetti · Risorse · Simulatore · FW │
└───────────────┬───────────────────────────────────────────────────┘
                │ comandi ed eventi tipizzati (IPC di Tauri)
┌───────────────┴────────────── Nucleo (Rust) ──────────────────────┐
│ formati    pcpict, pcbook, pcplot, pclink, pcapp, pcres, pcfw, uf2│
│ lavori     coda, avanzamento, annullamento, registro              │
│ progetti   cartelle, manifest, modelli                            │
└──┬──────────────┬──────────────┬──────────────┬───────────────────┘
   │ seriale      │ dischi       │ processi     │ rete
┌──┴─────┐  ┌─────┴──────┐ ┌─────┴───────┐ ┌────┴──────────────┐
│ Link   │  │ microSD    │ │ picocalc-   │ │ release, toolchain│
│ v1, v2 │  │ BOOTSEL    │ │ host · ffmpeg│ │ aggiornamenti     │
└────────┘  └────────────┘ │ picotool ·  │ └───────────────────┘
                           │ cmake       │
                           └─────────────┘
```

- **Interfaccia**: TypeScript con Svelte 5 e CodeMirror 6 (entrambi MIT).
  Non tocca mai file, porte o processi: chiede al nucleo.
- **Nucleo**: una libreria Rust (`studio-core`) senza dipendenze da Tauri,
  usata anche da un comando `picocalc-studio` per la CI e per gli esperti.
- **`picocalc-host`** (C++): un solo eseguibile fatto con `fxai_core`, tre usi:
  `sim` (la calcolatrice, [§10](#10-prova-senza-dispositivo-il-simulatore)),
  `check` (compila un progetto senza eseguirlo e dà gli errori in JSON),
  `codec` (apre e valida un file come farebbe la calcolatrice).
- **Strumenti esterni**: `ffmpeg` (video), `picotool` (dalla 0.3), CMake,
  Ninja e GCC per ARM (solo per il firmware su misura). Sempre processi separati.

**Due implementazioni dei codec?** La MVP scrive in Rust solo `.pcpict`,
`.pcbook`, `.pcplot`, `.pclink` e le trame di Link: sono piccoli e così la 0.1 non dipende
dal C++. Per evitare differenze ogni codec Rust si prova contro **vettori
comuni** (`tests/fixtures/studio/`) che il codice C++ legge e scrive nei test
del repository. I formati complessi (eActivity, Spreadsheet, Geometry…) non si
riscrivono: passano da `picocalc-host codec`.

### 3.5 Regole del nucleo

- Ogni operazione lunga è un **lavoro**: avanzamento, annullamento, esito in
  parole, registro. Annullare non lascia mai un file a metà.
- I dati che arrivano da fuori (microSD, seriale, pacchetti, rete) sono non
  fidati: limiti di dimensione prima di allocare, CRC, percorsi controllati con
  la stessa regola di `link::validPath`, nessuna scrittura fuori dalla cartella
  scelta. I lettori sono provati anche con il fuzzing.
- I messaggi d'errore dicono che cosa è successo e che cosa fare.
- Italiano e inglese dalla prima versione, con i testi in file separati.

---

## 4. «App per la PicoCalc»: che cosa significa

Oggi «app» può voler dire tre cose diverse.

### 4.1 Le tre strade

| | **A. Programmi di Program e Python** | **B. Pacchetto `.pcapp` dalla microSD** | **C. Modalità compilata nel firmware** |
|---|---|---|---|
| Che cos'è | sorgenti in `PICOCALC/CODE/<LING>` | un file con manifest, sorgenti, risorse e icona, eseguito dagli **interpreti di A** | codice C++ nel registro delle modalità |
| Esiste già | **sì** (C, C++, C#, Java, Python) | no: serve una modalità APPS nel firmware | sì, per chi sviluppa il firmware |
| Come si avvia | Program › cartella › RUN | MENU › APPS › icona | icona nel menu principale |
| Schermo | testo; disegni `fx` nella schermata Graph; Python: tela 384×192 ridotta | **320×320 intero**, sprite, testo, colori RGB565 | tutto |
| Tasti | `getKey`, `waitKey` | pressione, rilascio, tenuta | tutto |
| Velocità | interprete a pila | uguale ad A, ma sprite e riempimenti sono nativi | massima |
| Memoria | heap 2 MB (Program), 512 KB (Python) in PSRAM [D] | come A, più le risorse; dichiarata nel manifest | senza limite proprio |
| Limiti | 64 file, 1 MB per progetto, 256 KB per sorgente [D] | come A per i sorgenti; 8 MB per pacchetto | 14,14 MB di immagine [D] |
| **Sicurezza** | alta: niente puntatori veri, file solo nella cartella del programma, AC ferma sempre | **alta**: la stessa, più i permessi dichiarati | **nessuna barriera**: un errore blocca tutto o rovina i dati |
| **Compatibilità** | buona: `fx` è stabile di fatto, ma non ha un numero di versione | **buona e controllata**: livello di API nel manifest | nessuna: si ricompila a ogni versione |
| Installazione | copia di file | copia di un file, installazione atomica | nuovo UF2 |
| Schede | Pico Plus 2 W | Pico Plus 2 W | dipende dal profilo |
| Per chi | chi impara, calcoli e script | **chi vuole distribuire un'app** | contributori |

**Alternative scartate.** *Codice ARM nativo caricato dalla microSD*: il
RP2350 non ha una MMU, l'app avrebbe accesso a tutto (workspace, chiavi Wi-Fi) e
un'interfaccia binaria tra versioni del firmware sarebbe fragile. *WebAssembly
sulla calcolatrice* (wasm3, WAMR): isolato e più veloce, ma è un quarto
interprete da mantenere; il campo `engine` del manifest lascia la porta aperta.

### 4.2 Raccomandazione: B, costruita sopra A

**Un'app per la PicoCalc è un pacchetto `.pcapp` che gira nell'interprete.** Il
formato aggiunge ad A ciò che le manca (nome, icona, versione, risorse, schermo
intero) e non aggiunge un secondo motore di esecuzione. Si arriva in due passi:

1. **Senza toccare il firmware (Studio 0.2).** Il progetto di Studio è già
   organizzato come un pacchetto, ma «Installa» lo copia come progetto normale in
   `PICOCALC/CODE/<LING>/<NOME>/`. Usa solo il livello di API 1.
2. **Con la modalità APPS (firmware nuovo, Studio 0.5).** Lo stesso progetto
   diventa `.pcapp`, compare in APPS con la sua icona e può usare il livello 2.

La strada C resta documentata per i contributori e Studio la aiuta con la build
su misura ([§8](#8-personalizzazione-del-firmware)), ma non la chiama «app».

### 4.3 L'API dichiarata

| Livello | Contenuto | Disponibile |
|---|---|---|
| **1** | la libreria `fx` com'è nella v1.30.0 (calcolo, variabili, liste, matrici, statistiche, grafica di Graph, `getKey`) e per Python `casioplot` e i moduli attuali | da subito |
| **2** | schermo e risorse (tabella sotto) | con la modalità APPS |
| 3 e oltre | aggiunte, mai cambi: una funzione pubblicata non cambia significato | in seguito |

Livello 2, firme indicative da fissare con il firmware (`Fx.Screen…` in C# e
Java, `fx_screen_…` in C, modulo `fxscreen` in Python):

| Gruppo | Funzioni |
|---|---|
| Schermo | `size`, `clear(colore)`, `rgb(r, g, b)`, `present()` (invia solo ciò che è cambiato) |
| Disegno | `pixel`, `line`, `rect`, `fillRect`, `circle`, `text(x, y, testo, colore, font)`, `clip` |
| Risorse | `image("nome")`, `sprite("nome", fotogramma)`, `draw(risorsa, x, y)` con colore trasparente |
| Tasti | `pressed(tasto)`, `down(tasto)`, `released(tasto)`, `nextKey(attesa)` |
| Tempo | `millis()`, `frame(fps)` (attende il fotogramma seguente) |
| Dati | file nella propria cartella `DATA`; liste e variabili della calcolatrice solo con permesso |

Il disegno avviene nel framebuffer RGB565 da 320×320 che il firmware usa già e
`present()` passa dal confronto a riquadri 16×16 (`TileDiff`): un gioco che
cambia pochi sprite aggiorna poche zone ed evita il limite dei 10 fps. Restano
sempre del firmware **AC** (ferma l'app), i messaggi d'errore e la barra
dell'installazione.

### 4.4 Permessi e sicurezza

| Permesso | Senza permesso | Conferma |
|---|---|---|
| `data` (leggere le variabili, liste e matrici) | le funzioni danno errore | all'installazione |
| `data-write` (modificarle) | le funzioni danno errore | all'installazione, evidenziato |
| `network` | non esiste nel livello 2; il nome è riservato | — |

- L'installazione controlla dimensioni, CRC, SHA-256 di ogni file, percorsi e
  manifest, come fanno già le librerie, e **non esegue codice**.
- Il CRC scopre gli errori, non le manomissioni. Nella prima versione un
  pacchetto non è firmato e Studio lo dice («autore non verificato»). Una firma
  Ed25519 può entrare dopo, in una sezione facoltativa, se nascerà un catalogo.
- Prima di pubblicare la modalità APPS, gli interpreti vanno provati con il
  fuzzing anche con le funzioni del livello 2, soprattutto `draw` e `clip`.

### 4.5 Compatibilità tra le versioni

- Il manifest dichiara `api` (livello minimo) e `minFirmware` (per il messaggio).
- Un livello più alto di quello del firmware non si installa: «SERPENTE richiede
  il firmware v1.40.0 o successivo (questo è la v1.36.0)».
- Il firmware accetta tutti i livelli da 1 al proprio. Ogni livello ha le sue
  app di prova nel repository, eseguite a ogni versione.
- Aggiornare un'app conserva `DATA`; installare una versione più vecchia
  richiede una conferma, come per le librerie.

---

## 5. Grafica: immagini, icone, font, schermate

### 5.1 Che cosa permette il firmware di oggi

Le icone del menu (56×40) sono **disegnate da codice** (`drawAppIcon`), non da
immagini. I font sono bitmap generati da `tools/gen_fonts.py`: Medium 8×16
(GNU Unifont) e Small 6×12 (Spleen). Non esiste un modo per cambiarli senza
ricompilare. Quindi:

| Si disegna | Dove si vede | Serve dal firmware |
|---|---|---|
| Immagine 320×282 | Picture Plot, sfondo di Graph, eActivity | niente: `.pcpict` |
| Sprite, immagini, font e icona di un'app | dentro l'app e in APPS | modalità APPS |
| Icone del menu principale | firmware su misura | tabella di icone sostituibili ([§16](#16-che-cosa-serve-dal-firmware)) |
| Font del firmware | firmware su misura, più avanti | generazione dai file dell'utente; rischio alto per l'impaginazione |
| Tema caricato dalla microSD | — | **non proposto**: complica l'avvio per poco valore |

### 5.2 Strumenti

- **Editor di pixel**: matita, linea, rettangolo, riempimento, selezione,
  specchio, fotogrammi, trasparenza, annulla illimitato. Non un programma di
  fotoritocco: si importano PNG da strumenti migliori.
- **Editor di font**: griglia per glifo, importazione da BDF (formato aperto),
  avviso per i glifi mancanti, promemoria sulla licenza del font.
- **Composizione di schermate**: tela 320×320 con guide per barra di stato
  (18 px) e tasti funzione (20 px). Produce uno schema con posizioni e nomi, non
  codice generato, che andrebbe tenuto allineato.
- **Anteprima** 1:1, 2× e 3× a pixel netti, nel menu ricostruito o sul
  simulatore.

### 5.3 La tavolozza reale

- Il firmware lavora in **RGB565**: 65 536 colori. Verso il display invia 18 bit
  (RGB666), ma la sorgente resta a 16. L'anteprima usa la **stessa espansione**
  del firmware.
- Si offrono anche i colori con nome di `fx` e i 7 di Graph.
- **La resa del pannello non è nota.** L'anteprima è esatta nei valori, non
  nell'aspetto. Dopo il collaudo un'immagine di prova (scala di grigi e colori
  primari) permetterà una correzione facoltativa «come sul display». Fino ad
  allora Studio lo scrive accanto all'anteprima.

---

## 6. Conversione dei contenuti: foto, video e altro

### 6.1 Foto → `.pcpict`

| Passo | Scelte | Predefinito |
|---|---|---|
| Apertura | PNG, JPEG, WebP, BMP, TIFF; orientamento EXIF applicato; metadati (GPS compreso) **mai** copiati | — |
| Ritaglio | riquadro libero o con proporzioni fisse | proporzioni della destinazione |
| Scala | Lanczos per le foto, punto più vicino per la pixel art | Lanczos |
| Adattamento | dentro con bordi, riempi e taglia | riempi e taglia |
| Colori | 65 536, 4 096, 512 | 65 536 |
| Dithering | nessuno, ordinato (Bayer 4×4), Floyd–Steinberg | nessuno |
| Regolazioni | luminosità, contrasto, saturazione | nessuna |
| V-Window | nessuna, o Xmin…Ymax per allineare la foto agli assi | nessuna |

**Il dithering costa.** `.pcpict` comprime le ripetizioni di pixel uguali; il
dithering le elimina. Nel caso peggiore ogni pixel occupa 4 byte: 320×282 =
**361 KB**, entro 1 MB della Pico Plus 2 W ma oltre i 96 KB del Pico 2 W [D].
Studio mostra la dimensione in tempo reale e, per il Pico 2 W, propone meno
colori finché l'immagine non entra.

**Il bianco è trasparente** quando l'immagine è richiamata sopra un grafico
(RECALL). L'opzione «bianco opaco» sostituisce `0xFFFF` con il bianco più
vicino, `0xFFDF`.

Si scrive sempre la **versione 1**, leggibile da ogni firmware. Studio legge
anche la 2 (due livelli) e la conserva; non la crea.

### 6.2 Video → flipbook per Picture Plot

**Che cosa esiste già.** `tools/pict_tool.py video` usa `ffmpeg` per prendere i
fotogrammi e scrive due file con lo stesso nome ([PICTURE_PLOT.md](../PICTURE_PLOT.md)):

| File | Contenuto | Limiti [D] |
|---|---|---|
| `NOME.pcbook` | da 1 a 30 fotogrammi, ognuno un `.pcpict` da 320×282 | 30 fotogrammi, 4 MB |
| `NOME.pcplot` | tempo iniziale, passo in secondi, V-Window, impostazioni e punti | 1 MB |

Il firmware v1.30.0 li apre in Picture Plot: un punto per fotogramma, colonna T,
grafici T-X e T-Y, regressioni. **Studio non cambia i formati**: dà
un'interfaccia allo stesso percorso e toglie i calcoli a mano.

| Passo | Che cosa fa Studio | Rispetto a `pict_tool.py` |
|---|---|---|
| Apertura | MP4, MOV, AVI, MKV, WebM; durata, fps, rotazione del telefono | come oggi |
| Tratto | inizio e fine sulla linea del tempo, fotogramma per fotogramma | oggi `--start` e `--duration` |
| Scelta dei fotogrammi | uno ogni K, con K il più piccolo che sta in 30; K e tempo sempre visibili | come `--every` |
| Ritaglio | un riquadro unico per tutti i fotogrammi, con proporzioni 320×282 | **nuovo** (oggi `--fit`) |
| Rallentatore | si indica la velocità vera di ripresa (per esempio 240 fps salvati a 30): il passo T si corregge di 8 volte | **nuovo** |
| **Scala e origine** | due punti a distanza nota e un'origine: Studio scrive la V-Window in metri nel `.pcplot` | **nuovo**, senza modifiche al firmware |
| Rumore e colori | filtro contro il rumore, 512 o 4 096 colori | come oggi |
| Dimensione | stima continua; oltre 4 MB propone, nell'ordine, 512 colori, ritaglio, meno fotogrammi | oggi errore e si riprova |
| Anteprima | i fotogrammi riletti dal `.pcbook` prodotto | oggi `topng` |

Attenzioni che contano per la misura:

- **Fotogrammi a intervalli irregolari.** Molti telefoni registrano a frequenza
  variabile, mentre `.pcplot` ha un solo passo. Studio legge il tempo di ogni
  fotogramma, sceglie i più vicini a intervalli uguali e mostra l'errore massimo;
  oltre il 5 % del passo avvisa.
- **Scala uguale sui due assi.** Il rapporto della V-Window rispetta i pixel
  quadrati, altrimenti le distanze oblique sarebbero sbagliate.
- **Limiti fisici.** Studio ricorda che la telecamera deve stare ferma e
  perpendicolare al piano del moto e che l'asta deve stare nello stesso piano.
- Un `.pcbook` senza il suo `.pcplot` perde tempo e scala: i due file si copiano,
  rinominano ed eliminano insieme. Se sulla scheda esiste già un `.pcplot` con
  punti, Studio avvisa prima di sostituirlo.

**Dopo la MVP (0.6)**: ricerca automatica dell'oggetto sul computer. L'utente lo
indica nel primo fotogramma, Studio **propone** i punti negli altri e l'utente li
corregge; poi li salva nel `.pcplot`. Nella stessa versione si rilegge un
`.pcplot` dalla calcolatrice per esportare la tabella T, X, Y in CSV.

**`ffmpeg`** è un processo separato: quello installato, oppure una copia scaricata
su richiesta con impronta fissata. Non è nel pacchetto di Studio, per dimensione e
licenze.

**Un lettore di filmati non è previsto.** Era nella prima bozza con un formato
nuovo (`.pcvid`); il proprietario ha chiarito che i video servono solo a Picture
Plot. Il formato, il lettore e l'audio escono quindi dal progetto.

### 6.3 Altri contenuti, in ordine

| Contenuto | Da | A | Versione |
|---|---|---|---|
| CSV e liste | `.csv`, `.ods`, `.xlsx` (solo valori) | `PICOCALC/CSV/*.csv` con anteprima e correzione di separatore e virgola decimale | 0.3 |
| Matrici | CSV | CSV importato in Run-Matrix | 0.3 |
| Foglio di calcolo | `.csv`, `.xlsx` con le sole formule riconosciute | `.pcsheet`, tramite `picocalc-host` | 0.8 |
| eActivity | Markdown semplice (testo, formule, immagini) | `.pceact` più le immagini | 0.8 |
| Dalla calcolatrice | `.pcpict`, `.pcsheet`, `.pceact`, liste | PNG, CSV, Markdown/HTML | 0.3–0.8 |
| Audio | WAV, MP3, FLAC | **WAV IMA-ADPCM standard**, non un formato nuovo | se il firmware avrà l'audio |

---

## 7. Formati

### 7.1 Regole comuni

Sono quelle del progetto ([FILE_FORMATS.md](../FILE_FORMATS.md),
[PCGRAPH_FORMAT.md](../PCGRAPH_FORMAT.md)):

- interi little endian; testo UTF-8; limiti dichiarati e controllati prima di
  allocare; byte in più rifiutati;
- CRC-32 con polinomio `0xEDB88320` (`storage::crc32`);
- **le versioni vecchie si leggono sempre**; una versione più nuova si rifiuta
  con un messaggio chiaro e il file resta com'è;
- si scrive la **versione più bassa** che contiene i dati, così il file si apre
  anche sui firmware precedenti;
- un file danneggiato non viene mai corretto in silenzio;
- ogni formato nuovo ha documento, vettori di prova e fuzzer **prima** di
  essere usato.

### 7.2 Formati esistenti da supportare

| Formato | Cartella | Integrità | Studio legge | Studio scrive | Dalla |
|---|---|---|---|---|---|
| `.pcpict` v1, v2 | `PICT`, `CAPT` | CRC-32 | v1, v2 | v1 | 0.1 |
| `.pclink` v1 | `LINK` | CRC-32 | sì | sì | 0.1 |
| sorgenti `.c .cpp .cs .java .py` | `CODE/<LING>` | — | sì | sì | 0.1 (copia), 0.2 (editor) |
| `.bmp` | `PICT` | — | sì | no (si usa PNG) | 0.1 |
| CSV | `CSV` | — | sì | sì | 0.3 |
| `.pcbook` v1 | `PICT` | CRC-32 | sì | sì | 0.1 |
| `.pcplot` v1, v2 | accanto all'immagine | intestazione 16 byte | sì | v2 | 0.1 |
| librerie `library.json`, `index.json` | `LIB`, `LIB/IMPORT` | SHA-256 | sì | sì | 0.3 |
| `.pcgraph` | `GRAPH` | `crc32=` nel testo | sì | no | 0.8 |
| `.pceact`, `.pcsheet` | `EACT`, `SHEET` | intestazione 16 byte | sì | sì | 0.8 |
| `.pcgeo`, `.pcdyna`, `.pcrecur`, `.pcconic`, `.pcfin` | proprie | intestazione 16 byte | convalida e copia | no | 0.8 |
| record del workspace (v12) | flash interna, dentro `.pclink` | CRC-32 | solo versione ed elenco delle sezioni | no | 0.8 |

Fino alla versione in cui li conosce, Studio **copia** comunque ogni file, senza
aprirlo.

### 7.3 Formati nuovi

| Formato | A che cosa serve | Chi lo scrive | Chi lo legge |
|---|---|---|---|
| `.pcres` | immagini, sprite e font | Studio | firmware (app), build su misura |
| `.pcapp` | pacchetto di un'app | Studio | firmware, Studio |
| `.pcfw` | profilo di un firmware su misura | Studio o a mano | Studio, CMake |

`.pcres` e `.pcapp` usano l'**intestazione di 16 byte** dei file tipizzati:
magia `u32`, versione `u16`, flag `u16` = 0, lunghezza `u32`, CRC-32 `u32`.

#### `.pcres` versione 1 (magia `PCRS`, ≤ 1 MB)

| Campo | Contenuto |
|---|---|
| `u16` voci (≤ 256) | per ognuna: `u8` tipo, `str` nome (1–24 caratteri `a-z 0-9 _`), `u32` posizione, `u32` lunghezza |
| tipo 1, immagine | `u16` larghezza, `u16` altezza, `u16` fotogrammi, `u8` codifica (0 RGB565, 1 RLE come `.pcpict`, 2 tavolozza a 16 colori), `u8` trasparenza sì/no, `u16` colore trasparente, dati |
| tipo 2, font | `u8` larghezza, `u8` altezza, `u16` glifi, per ognuno `u32` codice Unicode e bit per riga |

Un tipo di voce sconosciuto si salta: si possono aggiungere tipi senza cambiare
versione.

#### `.pcapp` versione 1 (magia `PCAP`, ≤ 8 MB)

| Campo | Contenuto |
|---|---|
| `u32` + JSON | manifest `app.json` (≤ 16 KB) |
| `u16` file (≤ 128) | per ognuno: `str` percorso relativo, `u32` dimensione, SHA-256 (32 byte), dati |
| sezioni finali | `u16` tipo, `u32` lunghezza, dati; tipo 1 = firma (riservato); le sconosciute si saltano |

Manifest di esempio:

```json
{
  "format": 1,
  "id": "it.esempio.serpente",
  "name": "Serpente",
  "version": "1.0.0",
  "author": "Sara",
  "license": "MIT",
  "engine": "cpp",
  "entry": "src/main.cpp",
  "api": 2,
  "minFirmware": "1.40.0",
  "icon": "icona",
  "resources": "res/serpente.pcres",
  "permissions": [],
  "heapKB": 512
}
```

- `id` è la chiave dell'app: 3–48 caratteri `a-z 0-9 .`; `name` sta in 12
  caratteri; `engine` è `c`, `cpp`, `cs`, `java` o `py`. Un campo sconosciuto si
  ignora; un `engine` sconosciuto si rifiuta.
- Sulla scheda: `PICOCALC/APPS/<ID>/` con `app.json`, i file e `DATA/`, che
  l'aggiornamento non tocca. `<ID>` rispetta i limiti di `link::validPath`.
- L'installazione riusa il giornale atomico delle librerie (`lib_manager`): dopo
  un'interruzione c'è la versione vecchia o quella nuova.

#### `.pcfw` versione 1 (testo JSON)

È testo perché deve stare in Git ed essere modificabile a mano. La stessa
logica di `.pcgraph`, con il CRC in un campo.

```json
{
  "format": 1,
  "name": "paolo",
  "board": "PICO_PLUS_2W",
  "firmware": {"version": "1.40.0", "commit": "<40 cifre>"},
  "modes": {"FINANCIAL": false},
  "options": {"FXAI_LCD_RGB565": true},
  "icons": {"RunMatrix": "icone.pcres#calcoli"},
  "crc32": "8d2f01aa"
}
```

- Si scrivono **solo le differenze** dalla versione ufficiale: un profilo vecchio
  resta valido quando il firmware aggiunge modalità.
- `crc32` è calcolato sul JSON senza quel campo, con le chiavi ordinate e senza
  spazi. Se non corrisponde Studio avvisa («modificato a mano») e chiede: qui
  l'errore di copia è improbabile e la modifica a mano è legittima.
- Un nome di modalità sconosciuto è un errore, non si ignora.
- Migrazione da una versione del firmware a un'altra: Studio mostra che cosa è
  nuovo, che cosa è sparito e chiede.

---

## 8. Personalizzazione del firmware

### 8.1 Come funziona oggi

`fxai_feature(MODE|SERVICE …)` in `cmake/fxai_sources.cmake` crea le opzioni
`FXAI_MODE_*` e `FXAI_SERVICE_*`. Il registro (`src/app_registry.cpp`) mostra
come «Planned» una modalità esclusa e `check_firmware_size.cmake` verifica
dimensione e assenza dei simboli esclusi.

- **12 modalità** hanno un'opzione: eActivity, Spreadsheet, Dyna Graph,
  Recursion, Conic Graphs, Program, Financial, Link, Geometry, Picture Plot,
  Python, Distribution.
- **11 sono sempre compilate**: Run-Matrix, Statistics, Graph, Table, Equation,
  Memory, System, 3D Graph, Conversion, AI Chat, Symbols.
- Accendere una modalità su una scheda non prevista è un errore di CMake.

Che cosa succede davvero spegnendone una per volta [M] (profilo Plus, build
host del simulatore e di `architecture_test`):

| Modalità spenta | Compila? | `architecture_test` | Causa |
|---|---|---|---|
| Recursion, Link, Geometry, Picture Plot, Python, Distribution | **sì** | 0 errori | — |
| Dyna Graph, Conic Graphs, Financial | **no** | — | `memory_app.cpp` ha un `#error`: la voce PICTPLOT di MEMORY presume che ci siano tutte; Dyna Graph rompe anche `graph_commands.cpp` |
| Spreadsheet | **no** | — | la stessa voce di MEMORY; Picture Plot e Statistics usano tipi definiti da Spreadsheet |
| Program | **no** (collegamento) | — | `code_store.cpp`, del servizio Interp, chiama `progmode::decodeProgram` |
| eActivity | **no** | — | funzioni inutilizzate in `workspace_sections.cpp`, errori per `-Werror` |

**Oggi quindi solo 6 modalità su 12 si possono togliere una per volta**, e le
combinazioni non sono provate: le opzioni esistono per distinguere le due schede,
non per l'utente. Le cause sono poche e localizzate (soprattutto le posizioni
fisse dell'elenco di MEMORY), ma vanno corrette nel firmware prima della 0.7
([§16](#16-che-cosa-serve-dal-firmware), FW-6).

### 8.2 Quanto spazio si libera

Flash per funzione nella build Plus v1.30.0 [M], dalla mappa del linker (somma
per nome dei file, approssimata; il totale della mappa è l'8 % più grande
dell'immagine):

| Funzione | KB | | Funzione | KB |
|---|---:|---|---|---:|
| Interprete dei programmi (servizio) | 1 011 | | Conic Graphs + matematica | 101 |
| Geometry | 314 | | Picture Plot | 80 |
| Wi-Fi, rete e TLS | 381 | | Financial | 74 |
| Python | 212 | | Program, interfaccia | 71 |
| Statistica completa (servizio) | 181 | | Recursion | 54 |
| Spreadsheet | 155 | | eActivity | 53 |
| 3D Graph | 105 | | Dyna Graph | 50 |
| Unità di misura (servizio) | 100 | | Link | 17 |

Con tutto acceso si usa il **30 %** del budget (4 305 960 su 14 141 030 byte).
Studio lo dice nella schermata: «Togliere Financial libera 74 KB su 9,8 MB già
liberi».

### 8.3 Come rendere configurabili le modalità senza rompere i controlli

`architecture_test` descrive il **firmware ufficiale** e fa bene a essere
rigido: ogni servizio compilato esattamente sulle sue schede, le modalità della
v1.16.0 sempre aperte, l'insieme del Pico 2 W identico. **Non va indebolito.**

1. **Due tipi di build.** *Ufficiale*: nessun profilo, tutti i controlli di oggi,
   gli stessi byte di oggi. *Su misura*: `-DFXAI_PROFILE=<file>.pcfw`; la
   versione diventa `1.40.0+<nome>` e il programma `picocalc_fxai_custom`.
2. **Un test nuovo, `profile_test`**, per le build su misura:
   - le modalità aperte sono esattamente quelle del profilo;
   - ogni modalità aperta ha i servizi che dichiara nel registro;
   - nessun collegamento punta a una modalità chiusa;
   - **il workspace non perde dati**: un record con le sezioni di una modalità
     esclusa si rilegge e si riscrive identico (`preservedSections`);
   - `apps_init_test` apre e chiude ogni modalità rimasta.
3. **Il registro come unica fonte.** Un piccolo programma host, compilato con il
   registro vero, esporta `features.json`: modalità, servizi, dipendenze, schede,
   dimensione. Studio non contiene un proprio elenco di modalità.
4. **I servizi non si scelgono.** Studio mostra solo le modalità e calcola i
   servizi necessari; quelli rimasti senza utenti si tolgono da soli. Oggi una
   scelta sbagliata darebbe un errore del linker incomprensibile.
5. **Opzioni da aggiungere** alle modalità sempre compilate che si possono
   togliere: 3D Graph, Conversion, Symbols e AI Chat (con Wi-Fi e TLS solo se
   anche le librerie da Internet sono spente). Run-Matrix, Graph, Table,
   Statistics, Equation, Memory e System restano fisse: sono la calcolatrice.
6. **In CI** si compilano cinque profili fissi (ufficiale, minimo, senza
   programmazione, senza rete, icone sostituite) e ogni modalità spenta da sola,
   non le 4 096 combinazioni.
7. **Prima di tutto far compilare le combinazioni**: l'elenco di MEMORY va
   costruito dalle modalità presenti e i tipi comuni di Spreadsheet vanno
   spostati in un'intestazione condivisa. Finché non è fatto, Studio può offrire
   solo le sei modalità della tabella.

### 8.4 Il Pico 2 W congelato

**Studio non offre la personalizzazione per il Pico 2 W**: solo l'UF2 ufficiale.
Il congelamento vale perché l'immagine si controlla a ogni versione; ammettere
varianti vorrebbe dire mantenerle. Ogni modifica della [§16](#16-che-cosa-serve-dal-firmware)
nei file comuni deve lasciare **identica** l'immagine del Pico 2 W, con il
controllo che il progetto fa già a ogni versione.

### 8.5 Toolchain: inclusa o scaricata

| | Inclusa in Studio | **Scaricata su richiesta** | Quella del sistema |
|---|---|---|---|
| Dimensione di Studio | oltre 1 GB | invariata | invariata |
| Stessi risultati | sì | **sì**, versioni e impronte fissate | no: ogni distribuzione ha la sua |
| Senza rete | sì | dopo il primo uso | sì |
| Obblighi della GPL (GCC) | a carico di Studio | dell'editore originale | nessuno |

**Scelta: scaricata su richiesta**, con quella del sistema per gli esperti.

- Elenco firmato dentro ogni versione di Studio: indirizzo, SHA-256 e dimensione
  di Arm GNU Toolchain 13.2.Rel1, Pico SDK **2.2.0** con i sottomoduli, CMake,
  Ninja e picotool precompilato. Senza quest'ultimo l'SDK 2.x lo compila da sé
  e servirebbe un compilatore per il PC.
- Cartella dati dell'utente, senza permessi di amministratore; «Elimina
  toolchain» mostra lo spazio usato.
- Misure [M]: SDK con i sottomoduli necessari 115 MB; build 446 MB; prima build
  **163 s** su 4 core. Dimensione della toolchain ufficiale: da misurare [S:
  circa 1 GB installata].

### 8.6 Build locale o nel cloud

| | **Locale** | GitHub Actions nel fork dell'utente | Server del progetto |
|---|---|---|---|
| Costo per il progetto | nessuno | nessuno | server, sicurezza, abusi |
| Per l'utente | alcuni GB, minuti di CPU | account GitHub, gettone | niente |
| Riservatezza | piena | sorgenti e icone nel fork | da garantire |
| Funziona senza rete | sì | no | no |

**Scelta: locale.** GitHub Actions può arrivare dopo per chi ha un computer
lento. Un server del progetto non si propone.

### 8.7 Verifica dell'UF2

Prima di ogni installazione, ufficiale o su misura:

| Controllo | Come | Se fallisce |
|---|---|---|
| Integrità | SHA-256 confrontato con `SHA256SUMS` della release (ufficiale) o con quello della build | blocco |
| Struttura | blocchi da 512 byte, magie, numerazione completa, indirizzi dentro la flash della scheda | blocco |
| Famiglia | `rp2350-arm-s` (`0xE48BFF59`) | blocco |
| **Scheda** | *binary info*: nome del programma e versione, per esempio `1.30.0 (pico_plus_2w)` | blocco |
| Dimensione | dentro il budget della scheda | blocco |
| Versione più vecchia di quella installata | confronto semver | avviso: il workspace nuovo potrebbe non essere letto |
| Profilo su misura | nome, modalità tolte, dati che resteranno conservati ma non visibili | conferma |

La famiglia UF2 **non distingue le due schede**: sono entrambe RP2350. In
BOOTSEL il disco si chiama `RP2350` su entrambe. Per questo l'utente sceglie la
scheda e Studio controlla che l'UF2 le corrisponda. Se il firmware è già in
esecuzione la scheda si legge con `picotool info -d` o, dopo Link v2, dal
messaggio HELLO.

**Installazione**, in ordine di preferenza (sempre dalla USB **del modulo**: la USB-C
della PicoCalc non arriva al bootloader, [§9.2](#92-le-due-porte-usb)):

1. **Disco BOOTSEL**: copia del file. Nessun driver e nessuno strumento. È
   l'unico modo della MVP.
2. **picotool** (dalla 0.3): `picotool load -f` riavvia da solo in BOOTSEL se il
   firmware è in esecuzione, `picotool verify` rilegge la flash. Su Windows può
   servire il driver WinUSB, su Linux le regole udev.
3. **Riavvio dalla seriale**: aprire la porta a 1 200 baud riporta in BOOTSEL
   (attivo per impostazione predefinita nel Pico SDK). Studio lo usa solo dopo
   una conferma, perché interrompe ciò che la calcolatrice sta facendo.

---

## 9. Trasferimento

### 9.1 Il protocollo di oggi (Link v1)

Trame `0x7E 'P'` con CRC-32, 1 024 byte al massimo, una conferma per trama,
ritrasmissione dopo 1 s per 5 volte, «Time Out» dopo 15 s
([LINK.md](../LINK.md)). Limiti che contano per Studio [D]:

| Limite | Conseguenza per l'utente |
|---|---|
| La calcolatrice deve essere in Link › RECEIVE e alla fine serve APPLY | Studio guida con i tasti esatti |
| Pacchetto ≤ 8 MB, tenuto tutto in RAM | file grandi solo con la microSD |
| 256 voci; percorsi ≤ 96 byte, solo `A–Z a–z 0–9 / . _ - { } ' ~` | Studio propone nomi validi |
| SEND invia il workspace **o un file dei tipi tipizzati**: non foto, flipbook, CSV né sorgenti in `CODE` | dalla calcolatrice al PC per questi serve la microSD |
| Nessun elenco dei file, nessuna schermata, nessuna ripresa | estensioni sotto |

**La MVP usa v1 com'è**, dalla USB del modulo. Mandare foto, flipbook e programmi
è previsto, perché RECEIVE accetta ogni percorso valido sotto `PICOCALC/`.

*Annotazione per il firmware, non corretta qui:* lo strumento
`tools/picocalc_link.py` propone ancora le cartelle vecchie `PICOCALC/PY` e
`PICOCALC/PROG` e, per i CSV, `PICOCALC/LIST` invece di `PICOCALC/CSV`. Studio
usa quelle attuali.

### 9.2 Le due porte USB

Con la Pico Plus 2 W le porte USB-C sono **due** e non fanno la stessa cosa:

| | **USB-C della PicoCalc** (sul bordo) | **USB del modulo Pico** (dentro; USB-C sulla Plus, micro-USB sul Pico 2 W) |
|---|---|---|
| Uso previsto | ricarica e seriale | dati e installazione del firmware |
| Collegata a | convertitore CH340 → **UART0**, GP0 e GP1 [D, forum ClockworkPi] | USB del RP2350 |
| Nome sul computer | «USB-SERIAL CH340»: `COMx`, `/dev/ttyUSB0`, `/dev/cu.wchusbserial…` | `COMx`, `/dev/ttyACM0`, `/dev/cu.usbmodem…` |
| Identificativo | VID `0x1A86`, di solito PID `0x7523` [S] | VID `0x2E8A`, PID `0x0009` |
| **Link con la v1.30.0** | **no**: `pico_enable_stdio_uart(… 0)`, la UART0 è spenta [D] | sì |
| BOOTSEL e UF2 | no | sì |
| Velocità | quella della UART: 11 KB/s a 115 200 baud, 90 KB/s a 921 600 | USB Full Speed; 100–400 KB/s [S] |

**Oggi, con il solo cavo nella USB-C della PicoCalc**, il computer vede una porta
seriale ma il firmware non risponde. Studio la riconosce e lo spiega: «Questa porta
non è ancora usata dal firmware: usa la microSD, o la USB del modulo». Non prova
all'infinito.

**Proposta (FW-5): Link anche sulla UART0.** Il protocollo è già separato dalla porta
(`fx::link::Port`): serve una seconda porta accanto a `UsbSerialPort`, e Link ascolta
quella da cui arriva una trama valida. Si parte a 115 200 baud e, se le due parti sono
d'accordo, si sale a 921 600. Si può fare con Link v1, quindi prima di Link v2.

| File | Dimensione | 115 200 baud | 921 600 baud | microSD |
|---|---|---|---|---|
| Programma | 20 KB | 2 s | meno di 1 s | immediato |
| Foto | 200 KB | 18 s | 2–3 s | immediato |
| Flipbook al limite | 4 MB | **oltre 6 minuti** | circa 50 s | pochi secondi |

Tempi minimi calcolati, senza le attese delle conferme. Per i flipbook Studio propone
quindi per prima la **microSD**, anche quando il cavo funzionerà.

Le due porte vanno usate **una per volta**: il forum di ClockworkPi consiglia di
staccare il cavo del modulo prima di collegare la USB-C. Lo schema della scheda va
riletto e la prova fatta sulla PicoCalc vera prima di scrivere FW-5.

**Regole comuni**

- Più schede usano gli stessi identificativi: Studio conferma con uno scambio di
  trame, non con il nome.
- USB del modulo: **DTR deve essere attivo**, altrimenti il firmware considera la
  porta chiusa. Per il CH340 Windows e macOS possono richiedere il driver.
- Le righe di log viaggiano sulla stessa porta: il decodificatore le scarta e
  Studio le mostra in una finestra «Diario».
- Linux: messaggio preciso se manca il permesso (gruppo `dialout` su
  Debian/Ubuntu e Fedora, `uucp` su Arch) e regola udev nei pacchetti.
- Porta occupata da un altro programma: Studio lo dice e non insiste.

### 9.3 Estensioni: Link v2

Naturale occasione: la **v1.31.0** della roadmap (Memory, System, Link).

- **Negoziazione.** Studio invia `HELLO` (tipo 8). Un firmware vecchio scarta i
  tipi che non conosce [D]: nessuna risposta in 3 s significa v1. Un firmware
  nuovo risponde con versione, scheda, spazio libero e **capacità** (un bit per
  ogni funzione); Studio usa solo quelle.
- **Sessione «PC».** Una voce nuova in Link tiene la sessione aperta e mostra
  che cosa sta succedendo. Fuori da quella schermata il computer non legge e non
  scrive niente. **AC** chiude sempre.
- **Compatibilità.** Le trame restano quelle: cambiano solo i tipi in più. Il
  firmware nuovo continua ad accettare v1, e così `picocalc_link.py`.

| Funzione | Come | Note |
|---|---|---|
| Elenco delle cartelle | `LIST` percorso e posizione → voci con dimensione e data | solo sotto `PICOCALC/` |
| Leggere un file | `GET` percorso, posizione | qualsiasi tipo, anche foto e sorgenti |
| Scrivere un file | `PUT` percorso, dimensione, CRC → dati → verifica → rinomina | diretto sulla microSD: **cade il limite di 8 MB** |
| Cartelle e più file | Studio percorre l'albero; un `PUT` per file | ogni file è atomico, l'esito è per file |
| Creare, eliminare | `MKDIR`, `DELETE` | eliminare chiede conferma sulla calcolatrice |
| **Schermata** | `SCREEN` → framebuffer 320×320 in RLE | PNG; ripetuta, dà una vista dal vivo lenta |
| Workspace | come oggi | conferma sulla calcolatrice |
| Finestra | fino a 8 trame in volo, conferma cumulativa | solo se le misure mostrano che serve |

**Ripresa dopo un'interruzione.** Il ricevitore scrive in
`PICOCALC/LINK/<crc>.part` e ogni 64 KB rende durevole la posizione. Alla
riconnessione Studio ripete lo stesso `PUT`; la risposta contiene la posizione
raggiunta e il CRC di quella parte. Se coincide si continua, altrimenti si
ricomincia da zero. I `.part` più vecchi di 7 giorni si eliminano entrando in
Link.

**Velocità**: dipende dalla porta ([§9.2](#92-le-due-porte-usb)) e va misurata. Studio
mostra quella reale. Sulla UART la finestra di trame conta poco: il limite è la linea.

### 9.4 Se la PicoCalc si scollega

| Momento | Che cosa vede l'utente | Stato dei dati |
|---|---|---|
| Studio aperto, nessun trasferimento | «Scollegata»; si riconnette da sola | — |
| Durante l'invio, v1 | «Collegamento perso al 43 %. Riprova» | la calcolatrice scarta il pacchetto dopo 15 s: nessun file cambiato |
| Durante l'invio, v2 | «Ricollega per continuare dal 43 %» | file precedenti completi, quello in corso in `.part` |
| Dopo l'invio, prima di APPLY (v1) | «Ricevuto ma non applicato: Link › PACKETS» | il pacchetto è in `PICOCALC/LINK` |
| Durante la ricezione sul PC | file parziale eliminato (v1) o ripreso (v2) | nessun file incompleto con il nome vero |
| Copia dell'UF2 interrotta | «Rientra in BOOTSEL e ripeti» | il bootloader è in ROM: la scheda si recupera sempre |
| Il computer va in sospensione | come una disconnessione | come sopra |

### 9.5 microSD sul computer

- Studio propone i dischi rimovibili con la cartella `PICOCALC` e offre di
  crearla se manca. Non formatta mai una scheda.
- **Scrittura**: file temporaneo nella stessa cartella, `fsync`, rilettura con
  CRC, rinomina. Poi «Espelli», con l'API del sistema.
- Spazio libero controllato prima; scheda protetta e nomi non validi segnalati
  prima di iniziare.
- Conflitti: sostituire, tenere entrambi o saltare, con dimensione e data.
- Su macOS non si lasciano i file `._*` e `.DS_Store` nelle cartelle scritte.
- Estrarre un `.pclink` o ripristinare una copia non può scrivere fuori dalla
  cartella scelta.

---

## 10. Prova senza dispositivo: il simulatore

Il simulatore di oggi esegue il firmware vero con uno script e salva PNG. Studio
ha bisogno dello stesso motore, ma interattivo.

**`picocalc-host sim`** riceve comandi su stdin e risponde su stdout:

| Comando | Effetto |
|---|---|
| `start` | scheda, cartella o immagine della microSD, workspace iniziale |
| `key` | pressione, rilascio, tenuta, con gli stessi codici della tastiera vera |
| `step(ms)` | avanza l'orologio simulato; risponde con i riquadri cambiati |
| `frame` | l'intero framebuffer RGB565 (204 800 byte) |
| `sd off\|on\|ro` | scheda estratta, inserita, protetta |
| `serial` | porta seriale virtuale: Studio prova il **vero** protocollo di Link |
| `reset`, `state` | riavvio con la stessa flash; salva e ripristina |

Il protocollo ha un numero di versione e messaggi con la lunghezza davanti.

**La finestra**
- Schermo 1×, 2×, 3× a pixel netti. **Tastiera virtuale** cliccabile con la
  disposizione della PicoCalc; tasti del computer con una mappa modificabile.
- Schermata PNG (1× o 2×), GIF degli ultimi secondi, registrazione dei tasti in
  uno script `tests/sim` riproducibile: utile anche per i test del firmware.
- microSD virtuale su una cartella del progetto o su un'immagine.
- «Tempo reale» o «massima velocità».
- «Rallenta il display» simula i tempi calcolati per SPI. È una stima, indicata
  come tale.

**Che cosa il simulatore non prova**: velocità di calcolo reale, colori del
pannello, Wi-Fi, USB, consumo, errori elettrici della microSD. La finestra lo
ricorda in una riga; prima di pubblicare un'app Studio consiglia una prova sulla
calcolatrice.

**Robustezza**: se il processo si chiude o non risponde per 5 s, Studio offre di
riavviarlo e salva il registro. I file del progetto non si toccano: il
simulatore lavora su una copia.

---

## 11. Repository e licenze

### 11.1 Stesso repository o separato

| | **Stesso (`studio/`)** | Separato |
|---|---|---|
| Formati, vettori, simulatore | cambiano **nello stesso commit** del firmware | da sincronizzare (sottomodulo o pacchetto) |
| CI | da filtrare per percorso | indipendente |
| Versioni | due sequenze di tag: `v1.40.0` e `studio-v0.3.0` | semplici |
| Dimensione del clone | cresce | contenuta |
| Contributori | vedono tutto | più facile per chi lavora solo sull'app |

**Scelta: stesso repository.** Il rischio più grande è che app e firmware
interpretino in modo diverso lo stesso file: nello stesso repository un solo test
lo impedisce. Condizioni:

- la build del firmware non legge mai `studio/`, e il contrario è permesso solo
  verso `src/`, `include/`, `third_party/` e `tests/fixtures/`;
- i flussi di CI di Studio partono solo per `studio/**` e i percorsi condivisi;
  `release.yml` del firmware resta com'è, con la sua sequenza di versioni;
- i tag `studio-v*` non attivano mai la pubblicazione del firmware.

Si può separare in seguito conservando la storia della cartella.

```
studio/
  core/        libreria Rust (formati, Link, dischi, UF2, lavori)
  app/         Tauri e interfaccia
  cli/         comando picocalc-studio
  host/        picocalc-host (C++, usa fxai_core)
  packaging/   deb, rpm, AUR, AppImage, udev, icone
docs/studio/   questo documento, formati nuovi, guida
tests/fixtures/studio/   vettori comuni C++ e Rust
```

### 11.2 Licenze

- **Studio è GPL-3.0**, come il firmware: `picocalc-host` contiene il codice del
  firmware e viene distribuito insieme.
- Compatibili con GPL-3.0: MIT, Apache-2.0, BSD, MPL-2.0 (Tauri, Svelte,
  CodeMirror, `serialport`). In CI `cargo deny` e un controllo delle licenze npm
  rifiutano quelle non previste.
- Codice di terzi del firmware (FatFs, LittleFS, MicroPython, Unifont, Spleen) e
  picotool (BSD-3): avvisi nella finestra «Licenze» e nei pacchetti. libusb, usata
  da picotool, è LGPL-2.1: collegamento dinamico o sorgenti indicati.
- `ffmpeg`: processo separato, non distribuito con Studio.
- **Firmware su misura.** Chi dà ad altri il proprio UF2 deve offrire anche i
  sorgenti. «Esporta per condividere» crea uno zip con UF2, profilo `.pcfw`,
  commit, licenza e indirizzo dei sorgenti.
- **App degli utenti.** I sorgenti in un `.pcapp` hanno la licenza scelta
  dall'autore, obbligatoria nel manifest. I modelli di Studio sono CC0.
- **Nessun materiale Casio**: né icone, font, schermate, manuali, suoni o file di
  esempio, né nel repository né nei modelli. Icone nuove. Il nome «fx-CG50» si usa
  solo per descrivere la compatibilità, con la nota che il progetto è
  indipendente. Resta da valutare «FxCG-50» nel nome del progetto: l'app si
  chiama solo «PicoCalc Studio».
- «PicoCalc» è un nome di ClockworkPi: la descrizione dice «non ufficiale».

---

## 12. Distribuzione e aggiornamenti

### 12.1 Pacchetti

| Sistema | Formato | Requisiti minimi | Aggiornamento |
|---|---|---|---|
| macOS | `.dmg` universale (Apple Silicon e Intel) | macOS 12 | dentro l'app |
| Windows | installatore NSIS per utente, x64 | Windows 10 22H2, WebView2 | dentro l'app |
| Linux, universale | **AppImage** x86-64 | glibc di Ubuntu 22.04, WebKitGTK 4.1 | dentro l'app |
| Debian, Ubuntu | `.deb` | Debian 12, Ubuntu 22.04 | avviso con il collegamento |
| Fedora | `.rpm` | versioni supportate | avviso con il collegamento |
| Arch | AUR `picocalc-studio-bin`, poi `picocalc-studio` dai sorgenti | — | gestore dei pacchetti |
| Flatpak | dopo la 1.0 | — | Flathub |

ARM64 per Linux e Windows: su richiesta, dopo la 1.0.

**Perché AppImage prima di Flatpak.** Studio deve aprire porte seriali, dischi
rimovibili, USB grezzo (picotool) e una toolchain scaricata: dentro la sandbox di
Flatpak servono permessi larghi e adattamenti. AppImage non mette ostacoli.

Tutti i pacchetti Linux contengono la regola udev; con AppImage un pulsante la
mostra e spiega come installarla, senza chiedere la password dentro Studio.

### 12.2 Firma

| Sistema | Proposta | Costo | Note |
|---|---|---|---|
| macOS | Developer ID e **notarizzazione** | Apple Developer Program, 99 USD l'anno | senza, Gatekeeper blocca l'avvio e da macOS 15 non basta più Control-clic. Homebrew sta togliendo le app non firmate |
| Windows | **SignPath Foundation** (gratuita per progetti aperti) | 0 | build solo dalla CI, policy pubblica, editore mostrato «SignPath Foundation». La domanda può essere rifiutata |
| Windows, alternative | certificato OV commerciale; Azure Artifact Signing | a pagamento | per i privati Azure risulta disponibile solo in USA e Canada |
| Linux | `SHA256SUMS` firmato con minisign | 0 | repository apt e dnf firmati solo se ci sarà richiesta |
| Aggiornamenti | chiave propria di Tauri | 0 | chiave privata nei segreti della CI e una copia non in rete: **se si perde, gli utenti devono reinstallare a mano** |

La firma parte **dalla 1.0** (decisione D4); la domanda a SignPath e l'iscrizione al
programma Apple si fanno durante la 0.8, perché richiedono tempo. Fino ad allora le
versioni restano marcate «anteprima», con istruzioni
oneste per aprirle. Non si consiglia mai di disattivare le protezioni del sistema.

### 12.3 Aggiornamento automatico

- Controllo una volta al giorno, disattivabile; scarica solo dopo un sì; mostra le
  note di rilascio; mai durante un trasferimento o un'installazione.
- Due canali: *stabile* e *anteprima*. I file stanno nelle release di GitHub.
- Il firmware ha un avviso separato: **Studio non aggiorna mai il firmware da
  solo**.

### 12.4 CI

| Flusso | Quando | Che cosa fa |
|---|---|---|
| `studio-check` | ogni push su `studio/**` o percorsi condivisi | formato, lint, test Rust e TypeScript, vettori comuni con il C++, licenze |
| `studio-host` | come sopra | compila `picocalc-host` su Linux, Windows e macOS e confronta alcune schermate con `docs/screenshots` |
| `studio-package` | tag `studio-v*`, avvio manuale | pacchetti dei tre sistemi, `SHA256SUMS`, dalla 1.0 firma e notarizzazione, release in bozza |
| `studio-smoke` | dopo i pacchetti | installa su Ubuntu, Debian, Fedora, Arch, Windows e macOS puliti; avvia, converte una foto, avvia il simulatore |

La pubblicazione della release in bozza la fa il proprietario, come per il
firmware. L'AppImage si compila su Ubuntu 22.04, per la glibc più vecchia.

---

## 13. Rischi

| # | Rischio | Prob. | Danno | Proposta |
|---|---|---|---|---|
| R1 | Il firmware non è mai stato provato su una PicoCalc vera | alta | alto | la 0.1 serve anche al collaudo: installa, trasferisce, salva il diario seriale. I criteri «su dispositivo» sono separati dagli altri |
| R2 | Display più lento o colori diversi dal previsto | media | medio | misure prima di promettere tempi; correzione facoltativa dei colori |
| R3 | WebKitGTK difettoso su alcuni Linux | media | medio | niente WebGL, prove in CI, ripiego su Electron deciso alla fine della 0.1 |
| R4 | Studio e firmware leggono i file in modo diverso | media | alto | stesso repository, vettori comuni, codec C++ per i formati complessi |
| R5 | Dipendenza da modifiche del firmware | alta | medio | 0.1 e 0.2 senza firmware nuovo; dopo, capacità negoziate |
| R6 | Portabilità del simulatore su Windows | media | medio | modifiche del solo codice host ([§3.1](#31-quanto-codice-del-firmware-si-può-riusare)); se tardano, Windows riceve il simulatore dopo |
| R7 | La domanda a SignPath non è accettata | media | medio | versioni «anteprima» non firmate, poi certificato OV |
| R8 | Un'app maligna o difettosa | bassa | medio | interprete confinato, permessi, limiti, AC sempre attivo, fuzzing |
| R9 | UF2 sbagliato installato | bassa | medio | verifica della scheda; il bootloader in ROM permette sempre di ripartire |
| R10 | Toolchain ritirata dal sito di origine | bassa | medio | più indirizzi, stessa impronta; copia nelle release del progetto se la licenza lo permette |
| R11 | Progetto troppo grande per chi lo mantiene | **alta** | alto | ogni versione è utile da sola e ci si può fermare a ognuna; firmware su misura per ultimo |
| R12 | Marchi | bassa | alto | nessun materiale Casio, nome senza «Casio» e «fx», diciture «non ufficiale» |
| R13 | Spegnere modalità rompe la build: 6 su 12 oggi | **certa** | medio | correzioni FW-6 e build di ogni modalità spenta in CI, prima di promettere la 0.7 |
| R14 | L'utente collega la USB-C della PicoCalc e Link non risponde | **certa** oggi | alto | messaggio chiaro, microSD come via principale, FW-5 al più presto |
| R15 | Tempo o scala sbagliati in un flipbook: misure sbagliate senza accorgersene | media | alto | fotogrammi veri, passo ed errore sempre visibili, prova con un video sintetico di accelerazione nota |

---

## 14. Domande aperte

**Decise dal proprietario** (dicembre 2026). Ha chiarito inoltre che i video servono
a Picture Plot (fotogrammi in un flipbook da analizzare), non a essere riprodotti.

| # | Domanda | Decisione |
|---|---|---|
| **D1** | Tecnologia dell'app? | **Tauri 2 + Rust**; ripiego su Electron se la prova alla fine della 0.1 non riesce |
| **D2** | Che cos'è «un'app per la PicoCalc»? | **pacchetto `.pcapp`** interpretato, preceduto dai progetti in `CODE` |
| **D3** | Stesso repository o separato? | **stesso**, cartella `studio/` |
| **D4** | Quando si firmano le app? | **dalla 1.0**: quota Apple con notarizzazione e SignPath per Windows; prima, versioni «anteprima» non firmate |

**Ancora aperte**: vale la proposta finché il proprietario non decide altro. Vanno
confermate prima della versione che ne dipende.

| # | Domanda | Proposta |
|---|---|---|
| D5 | Link v2 entra nella v1.31.0 del firmware? | sì: HELLO, elenco, GET, PUT, schermata, ripresa; la finestra solo dopo le misure |
| D6 | Personalizzazione anche per il Pico 2 W? | no, solo l'UF2 ufficiale |
| D7 | Ricerca automatica dell'oggetto nei fotogrammi? | sì nella 0.6, come proposta da correggere a mano; la fx-CG50 non l'ha, quindi resta facoltativa |
| D8 | Lingue di Studio? | italiano e inglese |
| D9 | Un'opzione «modalità visibili» in SYSTEM, al posto di ricompilare? | sì, in una versione del firmware: costa poco e copre il caso più comune |
| D10 | Catalogo di app in rete? | no fino alla 1.0; poi un indice statico come quello delle librerie |
| D11 | Codice nativo o WebAssembly nelle app? | no; `engine` permette di riparlarne |
| D12 | Si può scaricare `ffmpeg` da Studio? | sì, su richiesta e con impronta fissata; prima si usa quello installato |
| D13 | Telemetria? | nessuna; i registri si inviano solo a mano |
| D14 | Link sulla USB-C della PicoCalc (FW-5) già nella v1.31.0? | **sì**, prima delle altre estensioni di Link: è la porta che si usa ogni giorno |

---

## 15. Piano a versioni

I numeri sono di Studio e non seguono quelli del firmware. Ogni versione è
completa da sola. I criteri «su dispositivo» richiedono la calcolatrice e sono
verificati dal proprietario; finché mancano, la nota di rilascio lo dice.

| Versione | Contenuto | Firmware necessario |
|---|---|---|
| **0.1 MVP** | file, foto, **video per Picture Plot**, installazione | v1.30.0 (di oggi); Link sulla USB-C della PicoCalc con FW-5 |
| 0.2 | progetti, editor, simulatore | v1.30.0 + portabilità host |
| 0.3 | Link v2, schermate, CSV, librerie, picotool | con Link v2 |
| 0.4 | risorse: immagini, sprite, icone, font | nessuno (uso completo dalla 0.5) |
| 0.5 | pacchetti `.pcapp` | con la modalità APPS |
| 0.6 | analisi dei video assistita | nessuno |
| 0.7 | firmware su misura | con i profili |
| 0.8 | eActivity, fogli, altri formati | nessuno |
| 1.0 | stabile e firmata | — |

### 0.1 — MVP: trasferire, convertire, installare

**Dentro**: microSD (sfoglia, copia, elimina, copia di sicurezza, espelli); Link
v1 nei due sensi, su entrambe le porte dove il firmware lo permette; foto → `.pcpict` e
`.pcpict` → PNG; **video → `.pcbook` con `.pcplot`** (tratto, fotogrammi, ritaglio, tempo,
scala); UF2 ufficiale scaricato o
locale, verifica e copia su BOOTSEL; diario seriale; pacchetti dei tre sistemi;
comando `picocalc-studio`.
**Fuori**: simulatore, editor, ricerca automatica dell'oggetto, picotool.

| Criterio di accettazione | Test |
|---|---|
| 200 immagini di prova convertite sono accettate da `pict::parse` del firmware e danno gli stessi pixel | vettori comuni Rust ↔ C++ in CI |
| Un `.pclink` creato da Studio passa `decodePackage`; uno del firmware si apre in Studio | vettori comuni |
| 1 000 trasferimenti nei due sensi contro `tests/link_peer` con rumore, trame perse e chiusure: ogni file è identico o l'errore è chiaro | integrazione, estende `link_tool_test` |
| Processo ucciso in qualunque punto della copia sulla microSD: il file con il nome vero è quello vecchio o quello nuovo | guasti simulati, ogni operazione |
| UF2 dell'altra scheda, troncato, con un bit cambiato o troppo grande: sempre rifiutato | unitari su UF2 costruiti |
| Percorsi ostili (`..`, assoluti, nomi riservati di Windows) mai scritti fuori dalla cartella | unitari e fuzzing (24 h senza errori) |
| Un `.pcbook` e un `.pcplot` creati da Studio si aprono con il codice di Picture Plot e con `pict_tool.py`: stessi fotogrammi, tempo e V-Window | vettori comuni Rust ↔ C++ ↔ Python |
| Video sintetico di una palla con accelerazione nota: con i punti nei centri veri, REG X² su T-Y dà 9,81 m/s² entro il 2 %, anche a 240 fps rallentato e con fotogrammi irregolari | percorso completo fino al simulatore |
| Nessun flipbook oltre 30 fotogrammi o 4 MB; un video lungo o mosso porta a una proposta, non a un errore finale | casi di prova generati con `ffmpeg` |
| Con la sola porta CH340 collegata a un firmware che non risponde: messaggio giusto entro 5 s | porta virtuale muta |
| Una foto da 12 megapixel si converte in meno di 2 s sulla macchina di CI | test di durata |
| Installazione, avvio e disinstallazione su Ubuntu, Debian, Fedora, Arch, Windows 11 e macOS puliti | `studio-smoke` |
| *Su dispositivo*: installazione da BOOTSEL, foto e **flipbook** via microSD aperti in Picture Plot, foto dalla USB del modulo, quale porta USB compare con ciascun cavo, programma eseguito, cavo staccato a metà | scheda di collaudo HW-S01… |

### 0.2 — Progetti e simulatore

**Dentro**: `picocalc-host` sui tre sistemi; finestra del simulatore con tastiera
virtuale, schermate e registrazione; progetti C, C++, C#, Java e Python con
modelli; editor con errori dal compilatore vero; «Installa» in `CODE/<LING>`.

| Criterio | Test |
|---|---|
| Gli script `tests/sim` eseguiti da `picocalc-host` danno le 450 schermate di `docs/screenshots` uguali pixel per pixel su Linux; un gruppo di 40 anche su Windows e macOS | confronto automatico |
| Gli 84 programmi di `tests/program_corpus` danno la stessa uscita nella finestra e nei test del firmware | integrazione |
| `check` dà lo stesso file, riga e messaggio della calcolatrice su 100 sorgenti con errori | confronto |
| Ciclo infinito o crash del simulatore: Studio risponde e lo riavvia entro 5 s, nessun file del progetto perso | guasti simulati |
| Almeno 30 aggiornamenti al secondo a 2× sulle tre WebView | misura in CI |
| Dal modello al programma avviato nel simulatore in meno di 10 azioni | percorso automatico dell'interfaccia |

### 0.3 — Link v2 e contenuti

**Dentro**: sfoglia la calcolatrice via USB; cartelle; ripresa; schermate; CSV,
liste, matrici; librerie; picotool.

| Criterio | Test |
|---|---|
| Studio nuovo con firmware v1, e strumento vecchio con firmware v2: tutto ciò che funzionava funziona | matrice 2×2 con simulatore e `link_peer` |
| 100 interruzioni in punti casuali su un file di 20 MB: dopo la ripresa SHA-256 uguale, mai un file parziale con il nome vero | porta virtuale con guasti |
| La schermata ricevuta è uguale al framebuffer | simulatore |
| CSV con virgola decimale, separatori diversi, 999 righe e valori non numerici: stessi valori in List 1–26 | andata e ritorno con il codice del firmware |
| *Su dispositivo*: velocità misurata e scritta nel documento | HW-S20… |

### 0.4 — Grafica

| Criterio | Test |
|---|---|
| PNG → `.pcres` → PNG senza differenze per immagini già in RGB565 | andata e ritorno |
| Anteprima uguale al rendering del firmware, pixel per pixel, su 50 casi | confronto con `picocalc-host` |
| Annulla e ripeti riportano sempre allo stesso stato | test con operazioni casuali |
| BDF importato: ogni glifo uguale all'originale | confronto |

### 0.5 — App `.pcapp`

| Criterio | Test |
|---|---|
| Tre app di esempio (C++, Java, Python) create, provate, impacchettate e installate senza terminale | percorso automatico |
| Installazione interrotta in ogni punto: versione vecchia o nuova, `DATA` intatta | guasti simulati nel firmware e in Studio |
| Pacchetti alterati, troppo grandi, con percorsi ostili o API più alta: rifiutati con il messaggio giusto | vettori e fuzzer `fuzz_pcapp` |
| Un'app non legge file fuori dalla sua cartella né variabili senza permesso | test dedicati |
| La stessa app gira su due versioni del firmware successive | simulatore |

### 0.6 — Analisi dei video assistita

**Dentro**: l'oggetto indicato nel primo fotogramma viene cercato negli altri; punti
proposti, da correggere uno per uno; salvataggio nel `.pcplot`; lettura di un `.pcplot`
dalla calcolatrice ed esportazione di T, X, Y in CSV.

| Criterio | Test |
|---|---|
| Su 20 video sintetici con posizione nota: errore medio entro 2 pixel del fotogramma ridotto | misura in CI |
| Se l'oggetto esce o si nasconde, il punto resta vuoto e segnalato: mai inventato | casi di prova |
| I punti salvati compaiono uguali in Plot List | simulatore |
| `.pcplot` → CSV: stessi valori di Plot List | confronto con il codice del firmware |
| *Su dispositivo*: lancio reale filmato, analizzato a mano e con i punti proposti, a confronto | HW-S40… |

### 0.7 — Firmware su misura

| Criterio | Test |
|---|---|
| Senza profilo, le immagini delle due schede sono identiche a quelle ufficiali | confronto dei byte nella CI del firmware |
| I cinque profili fissi compilano e passano `profile_test` | CI |
| Record con dati di una modalità esclusa: dopo il passaggio al firmware su misura e ritorno, dati identici | simulatore |
| Toolchain scaricata, verificata, usata e rimossa su macchine pulite dei tre sistemi | `studio-smoke` |
| Due build dello stesso profilo danno lo stesso UF2 | confronto |
| Differenza tra dimensione prevista e reale ≤ 5 % | CI |

### 0.8 — Documenti

| Criterio | Test |
|---|---|
| Ogni `.pceact` e `.pcsheet` creato si apre nel firmware e si riscrive identico | `picocalc-host codec` |
| Formule di `.xlsx` non riconosciute: elencate, mai trasformate in silenzio | casi di prova |

### 1.0 — Stabile

Pacchetti firmati e notarizzati; formati congelati; aggiornamento provato dalla
0.8 alla 1.0 sui tre sistemi; guida in italiano e inglese; accessibilità
(tastiera, contrasto, lettori di schermo) sulle schermate della MVP; **nessun
criterio «su dispositivo» ancora aperto**.

---

## 16. Che cosa serve dal firmware

Questo documento non cambia il firmware. Le richieste, da inserire nella
[ROADMAP](../ROADMAP.md) se approvate:

| # | Richiesta | Tocca l'immagine? | Serve a |
|---|---|---|---|
| FW-1 | Codice **host** portabile su Windows e WebAssembly ([§3.1](#31-quanto-codice-del-firmware-si-può-riusare)) | no: solo rami `!FXAI_ON_DEVICE` | 0.2 |
| FW-2 | Link v2: HELLO, elenco, GET, PUT, schermata, ripresa, sessione «PC» | sì, solo Plus | 0.3 |
| FW-3 | Correzione delle cartelle in `tools/picocalc_link.py` | no | subito |
| FW-4 | Modalità APPS, API livello 2, `.pcres`, `.pcapp`, fuzzer | sì, solo Plus | 0.5 |
| **FW-5** | **Link sulla USB-C della PicoCalc**: UART0 (GP0, GP1) come seconda `link::Port`, 115 200 e poi 921 600 baud; il più urgente ([§9.2](#92-le-due-porte-usb)) | sì, solo Plus | 0.1 |
| FW-6 | Ogni modalità facoltativa si può spegnere, da sola e in gruppo ([§8.1](#81-come-funziona-oggi)); `FXAI_PROFILE`, `profile_test`, esportazione del registro, opzioni per 3D Graph, Conversion, Symbols e AI Chat, icone sostituibili | no nell'immagine ufficiale | 0.7 |
| FW-7 | «Modalità visibili» in SYSTEM (D9) | sì, solo Plus | — |

---

## Appendice A — Misure

Ambiente: contenitore Linux x86-64, 4 core, Ubuntu 24.04, dicembre 2026, commit
`b4b5bdf`; build in cartelle temporanee, nessun file del repository modificato.

| Misura | Valore |
|---|---|
| Firmware Plus (GCC ARM 13.2, Pico SDK 2.2.0): configurazione + build | 5 s + 158 s |
| Immagine Plus | 4 305 960 byte (budget 14 141 030) |
| `.uf2` Plus | 8 612 864 byte |
| SRAM statica Plus | 318 368 byte su 520 KiB |
| Cartella di build | 446 MB |
| Pico SDK 2.2.0 con i sottomoduli necessari | 115 MB |
| Pacchetti Ubuntu di GCC ARM con newlib per tutte le architetture | circa 2,9 GB (la toolchain ufficiale va misurata) |
| `picocalc_sim` + `architecture_test`, prima build (4 core, con altre build in corso) | 273 s |
| `architecture_test` sulla base | 4 192 controlli, 0 errori |
| 12 build host con una modalità spenta | 6 riuscite, 6 fallite ([§8.1](#81-come-funziona-oggi)) |
| Nucleo con mingw-w64 e con Emscripten 3.1.6 | non compilano ([§3.1](#31-quanto-codice-del-firmware-si-può-riusare)) |

Tempi del display calcolati, non misurati: pixel × 24 (o 16) bit ÷ 25 MHz, senza
comandi e pause.

## Appendice B — Fonti esterne

Consultate a dicembre 2026; prezzi e condizioni vanno ricontrollati prima di
ogni impegno.

| Argomento | Fonte |
|---|---|
| Aggiornamenti in Tauri 2 | <https://v2.tauri.app/plugin/updater/> |
| Problemi grafici di WebKitGTK | <https://v2.tauri.app/develop/debug/linux-graphics/> |
| CI per i tre sistemi | <https://github.com/tauri-apps/tauri-action> |
| USB-C della PicoCalc, CH340 e UART0 (forum, da ricontrollare sullo schema) | <https://forum.clockworkpi.com/t/side-sockets-on-picocalc/18034>, <https://forum.clockworkpi.com/t/full-serial-i-o-on-picocalc/17312> |
| Condizioni di SignPath Foundation | <https://signpath.org/terms> |
| Homebrew e app non firmate | <https://brew.sh/2025/11/12/homebrew-5.0.0> |
| Strumenti precompilati per il Pico SDK | <https://github.com/raspberrypi/pico-sdk-tools> |

Da confermare perché basate su fonti secondarie o su conoscenze generali: limiti
geografici di Azure Artifact Signing, quota del programma Apple, dimensioni
tipiche delle app nella [§3.2](#32-confronto-delle-tecnologie).
