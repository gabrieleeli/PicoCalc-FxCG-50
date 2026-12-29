# System — guida (v1.31.0, alla parità con il capitolo 12)

Solo **Pimoroni Pico Plus 2 W**. MENU › **G**. Stato **Available**. Tabella di
parità: [reports/ANALISI_FONTI_v1.31.0.md](reports/ANALISI_FONTI_v1.31.0.md)
(SYS-01…SYS-35). SHIFT MENU (F10) apre il **SET UP** di sempre, identico.

| Pagina | Tasto | Schermata |
|---|---|---|
| 1 | F1 **DISPLAY** | ←/→ luminosità dello schermo, ↑/↓ passano alla luce della tastiera; F1 INITIAL |
| 1 | F2 **PWRProp** | Auto Power Off (10 Min, 60 Min, Off) e Backlight Duration (30 Sec, 1 Min, 3 Min, Off) |
| 1 | F3 **LANGUAGE** | lingua dei messaggi; F6 MENU per la lingua dei menu |
| 1 | F4 **VERSION** | firmware, librerie installate, lingue |
| 1 | F5 **RESET** | le otto cancellazioni, qui sotto |
| 2 | F1 **BattSet** | tipo di batteria (18650 agli ioni di litio) e carica |
| 2 | F2 **UserName** | nome (≤ 19), società (≤ 19) e password (≤ 8); F1 EDIT, F2 DELETE |
| 2 | F3 **SETUP** · F4 **INFO** | impostazioni con Wi-Fi e AI; informazioni |
| 2 | F5 **OS Update** | salva e riavvia in BOOTSEL per copiare il nuovo UF2 |
| 3 | F1 **DIAG** | diagnostica |

## Risparmio energetico

Dopo il tempo scelto dall'ultimo tasto si spegne la luce; il primo tasto la
riaccende e agisce anche. Allo scadere di Auto Power Off la calcolatrice salva e
va a **riposo**: schermo e luci spenti, e un tasto riporta alla **stessa
schermata**. Lo spegnimento vero avviene solo con LINK › WAKEUP Off e un
controllore della tastiera che lo permette (BIOS 1.4 o successivo). Non si
spegne durante un calcolo, un programma, una richiesta di rete o un
trasferimento.

## Lingua

Italiano o English. In inglese ci sono Memory, System, Link, le conferme, gli
errori e le finestre comuni; il resto delle modalità resta in italiano.

## RESET

| Tasto | Impostazioni | Memoria principale | Librerie | Altri file di `PICOCALC` | Wi-Fi, token, nome utente |
|---|---|---|---|---|---|
| F1 SETUP | cancella | — | — | — | — |
| F2 MAIN | cancella | cancella | — | — | — |
| F3 ADD-IN | — | — | cancella | — | — |
| F4 STRGMEM | — | — | — | cancella | — |
| F5 A&S | — | — | cancella | cancella | — |
| ▶ F1 M&S | cancella | cancella | — | cancella | — |
| ▶ F2 ALL | cancella | cancella | cancella | cancella | cancella |
| ▶ F3 LANGUAGE | torna alla lingua iniziale | — | — | — | — |

Quando si cancellano file della microSD le conferme sono **due**; niente fuori
da `PICOCALC` si tocca mai. Dopo ALL ripartono le scelte della prima accensione:
lingua, luminosità, risparmio energetico, batteria.

La password del nome utente serve solo a cambiarlo o cancellarlo, come sulla
fx-CG50: non protegge i file.
