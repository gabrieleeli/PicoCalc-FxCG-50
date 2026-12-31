# Le 20 prove più importanti sulla PicoCalc

Per la **v1.36.0** con la **Pimoroni Pico Plus 2 W**. Non serve saper programmare. Il firmware non è mai
stato provato su una PicoCalc: queste prove dicono se funziona davvero. Vanno fatte **in ordine**, perché
le prime controllano le parti da cui dipendono le altre.

**Tempo**: circa un'ora e mezza, più la prova 20.

## Prima di cominciare

Servono: la PicoCalc con il modulo Pimoroni e le batterie cariche, una microSD (FAT32, meglio vuota, con
una copia di ciò che contiene), un cavo USB-C per dati, un computer, un telefono per le foto e l'orologio.

**Per ogni prova annota**: numero, **OK** o **KO**, ciò che è scritto in «Annota». Se è KO fai una foto e
scrivi l'ultimo tasto premuto. Se la calcolatrice non risponde più: conta fino a 30, fai la foto, poi
spegni e riaccendi.

**Come si leggono i tasti**

| Scritto qui | Sulla PicoCalc |
|---|---|
| EXE | Enter |
| EXIT | Esc |
| MENU | Tab |
| AC | Shift e Esc insieme |
| F6 | Shift e F1 insieme |
| ×, ÷, ^ | `*`, `/`, `^` |

Le modalità si aprono da MENU con il numero o la lettera che si vede sull'icona.

## Le prove

### 1. Si accende

- **Premi**: con la PicoCalc spenta tieni premuto **BOOT** sul modulo e collega il cavo al computer:
  compare un disco `RP2350`. Copiaci il file `picocalc_fxai_pico_plus_2w-v1.36.0.uf2`.
- **Vedi**: il disco sparisce da solo e sullo schermo arriva il menu con le icone colorate. La prima volta
  ci sono prima quattro schermate di benvenuto: EXE o F6 per andare avanti.
- **Annota**: quanti secondi passano dall'accensione al menu.

### 2. Lo schermo è giusto

- **Premi**: MENU, poi freccia giù fino in fondo e di nuovo su.
- **Vedi**: scritte dritte e leggibili, icone di colori diversi (Run-Matrix arancione, Statistics verde,
  eActivity rosa), nessuna riga strana, niente che lampeggia.
- **Annota**: foto dello schermo intero. Se i colori sembrano scambiati, per esempio rosso al posto del blu, scrivilo.

### 3. La tastiera è giusta

- **Premi**: MENU, `1`, poi scrivi piano `1234567890+x`. Poi AC e riscrivilo più in fretta che puoi.
- **Vedi**: ogni carattere una volta sola, nell'ordine giusto.
- **Annota**: caratteri persi o doppi, e se il tasto risponde subito o in ritardo.

### 4. Il primo calcolo

- **Premi**: AC, `1/3+1/6`, EXE. Poi F5.
- **Vedi**: la frazione **1/2** a destra; con F5 diventa **0.5**.
- **Annota**: OK o KO.

### 5. I dati restano dopo lo spegnimento

- **Premi**: `7*8`, EXE. Aspetta **dieci secondi**. Spegni dall'interruttore, aspetta cinque secondi,
  riaccendi, MENU, `1`.
- **Vedi**: ci sono ancora `7×8` e **56**.
- **Annota**: che cosa c'è e che cosa manca. **Se si è perso tutto, fermati qui**: le altre prove dopo.

### 6. La calcolatrice si controlla da sola

- **Premi**: con la microSD dentro, MENU, `G`, F6, F6, F1. Aspetta la fine, può volerci un minuto.
- **Vedi**: in alto **DIAGNOSTICA: tutto OK** e tutte le righe con un `+`.
- **Annota**: foto di **tutte** le righe, scorrendo con la freccia giù. Sono la prova più utile per chi
  corregge: memoria, tempi, schermo, scheda.

### 7. La microSD funziona

- **Premi**: MENU, `F`, F4, F1, F6 fino a trovare SAVE, scegli **ROOT** e conferma con F1. Poi spegni, togli
  la scheda e mettila nel computer.
- **Vedi**: sulla calcolatrice «Complete!»; sul computer la cartella `PICOCALC` con dentro un file di
  backup.
- **Annota**: marca e dimensione della scheda; se il computer la apre senza chiedere di ripararla.

### 8. La microSD tolta all'improvviso

- **Premi**: rimetti la scheda, accendi, MENU, `F`, F2. Mentre vedi l'elenco **togli la scheda** e premi
  freccia giù ed EXE un po' di volte. Rimettila.
- **Vedi**: un messaggio, per esempio «Inserire la scheda SD». Nessun blocco. Rimessa la scheda l'elenco torna.
- **Annota**: che cosa è comparso.

### 9. Un grafico

- **Premi**: MENU, `5`, F2, F1, `x*x-4`, EXE, F6. Finito il disegno F5, EXE.
- **Vedi**: una parabola che si disegna un pezzo alla volta; poi un puntatore rosso con **X=-2 Y=0**. Con la
  freccia destra passa a **X=2**.
- **Annota**: secondi per il disegno, foto.

### 10. Tante parentesi

Nella v1.35.0 questa prova avrebbe bloccato la calcolatrice.

- **Premi**: MENU, `1`, AC, poi **30 volte** `(`, poi `1`, EXE.
- **Vedi**: **1**. Non «Stack ERROR» e non un riavvio.
- **Annota**: OK o KO.

### 11. Un programma

Anche questa avrebbe bloccato la v1.35.0.

- **Prima**: dal computer copia `docs/examples/program/java/Collaudo.java` nella microSD, nella cartella
  `PICOCALC/CODE/JAVA` (creala se non c'è).
- **Premi**: MENU, `B`, freccia giù tre volte fino a **[JAVA]**, EXE, poi F1 su `Collaudo.java`.
- **Vedi**: `somma 210, cateti 3 e 4, ipotenusa 5.0, area 6, perimetro 12.0.` e **Collaudo riuscito**.
- **Annota**: secondi tra F1 e la scritta.

### 12. Python

- **Premi**: MENU, `L`, F4, `print(2**100)`, EXE.
- **Vedi**: **1267650600228229401496703205376**.
- **Annota**: secondi per aprire la SHELL.

### 13. Il calcolo simbolico

- **Premi**: MENU, `P`, `solve(x*x=2,x)`, EXE. Poi `study(x*x*x-3x,x)`, EXE.
- **Vedi**: **x=−√2 o x=√2**; poi uno studio di funzione con dominio, zeri, massimi e minimi, che si scorre
  con la freccia giù.
- **Annota**: i secondi di tutti e due. Nessuno li ha mai misurati: sono un dato importante.

### 14. AC ferma un calcolo lungo

- **Premi**: MENU, `P`, `study(x*x+10*sin(x),x)`, EXE e, dopo due secondi, **AC**. Rifallo tre volte.
- **Vedi**: «Break», poi si può scrivere subito.
- **Annota**: il tempo più lungo tra AC e «Break».

### 15. Un'equazione

- **Premi**: MENU, `A`, F2, F1, poi `1` EXE, `-5` EXE, `6` EXE, F1.
- **Vedi**: **X1 = 3** e **X2 = 2**.
- **Annota**: OK o KO.

### 16. Un foglio di calcolo che si ritrova

- **Premi**: MENU, `4`, poi `12` EXE, `30` EXE, `=A1+A2` EXE. Poi MENU, aspetta dieci secondi, spegni,
  riaccendi, MENU, `4`.
- **Vedi**: **42** nella terza riga, prima e dopo lo spegnimento.
- **Annota**: OK o KO.

### 17. La luce si spegne e torna

- **Premi**: resta nel foglio e non toccare niente. Dopo la prova premi una freccia.
- **Vedi**: dopo circa 30 secondi la luce si spegne; dopo 10 minuti la calcolatrice va a riposo. Un tasto
  riporta alla **stessa** schermata.
- **Annota**: i tempi, e se il tasto l'ha svegliata subito.

### 18. Il computer vede la microSD

- **Premi**: accendi, collega il cavo alla USB-C **del modulo Pimoroni**. Nella finestra premi F1.
- **Vedi**: sul computer compare un disco con la cartella `PICOCALC`. Copiaci un file qualsiasi e poi
  **espelli** il disco.
- **Annota**: sistema del computer, se il disco compare, se il file si apre dopo averlo riletto.

### 19. Il Wi-Fi e la chat

Solo se hai preparato il relay ([AI_INTEGRATION.md](AI_INTEGRATION.md)). Altrimenti scrivi «non eseguita».

- **Premi**: MENU, `M`, F6 per scrivere rete, password, indirizzo del relay e token. Poi `ciao`, EXE.
- **Vedi**: una risposta. Se la rete non c'è, un messaggio: mai un blocco.
- **Annota**: secondi per la risposta. **Non** fotografare la schermata delle impostazioni.

### 20. Un giorno di uso normale

- **Premi**: usala come vuoi per qualche ora, anche passando in fretta da una modalità all'altra.
- **Vedi**: nessun riavvio da sola, nessun dato sparito.
- **Annota**: ogni cosa strana, con che cosa stavi facendo; quanto è durata la batteria.

## Alla fine

Manda l'elenco con OK e KO, le foto della prova 6 e i tempi delle prove 1, 9, 11, 13 e 14. Con quelli si
decide che cosa correggere per primo. Le prove complete, per chi vuole andare avanti, sono in
[HARDWARE_TEST_v1.36.0.md](HARDWARE_TEST_v1.36.0.md) e nei documenti delle versioni precedenti.

**Prove da non fare da soli**: il collegamento di **due PicoCalc** con un cavo (prima va misurato con un
tester, HW-571) e l'ingresso in **Examination** senza un computer vicino, perché per uscire serve quello.
