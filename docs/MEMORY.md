# Memory — guida (v1.31.0, alla parità con il capitolo 11)

Solo **Pimoroni Pico Plus 2 W**. MENU › **F**. Stato **Available**. Tabella di
parità: [reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md)
(MEM-01…MEM-77). Sul Raspberry Pi Pico 2 W congelato resta la schermata della
v1.16.0.

## Le due memorie

| Memoria | Che cosa contiene | Dove sta |
|---|---|---|
| **MAIN** (memoria principale) | variabili, liste, matrici, memorie, impostazioni e lo stato di ogni modalità | record nella flash |
| **STRGMEM** (archivio) | i file: programmi, fogli, costruzioni, immagini, eActivity, file di memoria | cartella `PICOCALC` della **microSD**, mostrata come `SMEM\` |

I programmi, i fogli e le costruzioni con un nome sono file della microSD: in
MAIN c'è solo lo stato aperto. Il resto della scheda (cartelle fuori da
`PICOCALC`) non si vede e nessun comando lo tocca.

## Schermata iniziale

| Tasto | Che cosa fa |
|---|---|
| F1 **MAIN** | voci della memoria principale con i byte; EXE apre i gruppi (MAT_VCT, LISTFILE, STRING…) |
| F2 **STRGMEM** | file e cartelle della microSD |
| F4 **BACKUP** | F1 SAVE salva tutta la memoria principale in `BACKUP.pcmem`, F2 LOAD la rilegge |
| F5 **OPT** | recupera i salvataggi interrotti, toglie i residui e misura lo spazio; mai i file dell'utente |

## Nelle liste

| Tasto | Che cosa fa |
|---|---|
| F1 **SELECT** | sceglie o toglie la voce; su un gruppo o una cartella vale per tutto il contenuto (segno pieno = tutto, vuoto = una parte) |
| F2 **COPY** | da MAIN a un file `.pcmem` (cartella, F1 SAVE·AS, nome); da STRGMEM le voci del file tornano in MAIN |
| F3 **SEARCH** | primo nome che comincia con i caratteri scritti (fino a 8) |
| F4 **FOLDER** | (STRGMEM) MKEFLDR crea, RENFLDR rinomina una cartella |
| F5 **DETAIL** o → | (STRGMEM) nome, tipo, dimensione; ancora → l'anteprima di un'immagine o di un flipbook; ↑/↓ il file seguente |
| F6 **DELETE** | voci, file e cartelle scelti, con conferma |

Senza voci scelte COPY e DELETE lavorano su quella evidenziata. Copiando in MAIN
si chiede conferma («Already Exists») per matrici, vettori, liste, memorie dei
grafici e le altre voci indicate dal manuale: **F1** sovrascrive, **F6** salta,
**AC** ferma. Lo spazio si controlla prima di scrivere («Memory Full»); sotto il
10 % di batteria la copia non parte. Le cartelle usate dal firmware (`EACT`,
`CODE`, `PICT`…) si aprono e si svuotano ma non si rinominano.

## Che cosa non esce mai dalla calcolatrice

La password del Wi-Fi, il token del relay e la password del nome utente non sono
mai in BACKUP, nei file `.pcmem`, in `@MainMem` o in un trasferimento. Dopo un
LOAD su un'altra PicoCalc vanno riscritti.

## Differenze dalla fx-CG50

- File di memoria propri (`.pcmem`): g1m, g2m e g3m non si leggono e non si
  scrivono.
- Tutti i livelli di cartelle (non tre), 1 000 voci per cartella (non 200) e i
  nomi interi.
- DETAIL non mostra la data: la PicoCalc non ha un orologio.
- «Fragmentation ERROR» non può succedere su una microSD.

Formato dei file: [FILE_FORMATS.md](FILE_FORMATS.md).
