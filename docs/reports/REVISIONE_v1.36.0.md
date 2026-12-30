# Revisione completa — v1.36.0

Una riga per errore. Base: `main` = `4602f73` (v1.35.0, PR #21 unita). Le voci mancanti o diverse
rispetto alla guida 3.60 stanno nelle tabelle di [PARITA_v1.36.0.md](PARITA_v1.36.0.md).

**Gravità**: **alta** = dati persi, risultato falso o calcolatrice bloccata; **media** = risultato
sbagliato in un caso raro, funzione che non va, messaggio che porta fuori strada; **bassa** = aspetto,
lentezza, strumenti, documenti.

**Stato**: *corretto* (il test fallisce sulla v1.35.0 e passa ora), *solo su hardware*, *accettato*
(con il motivo), *sospetto* (non riprodotto).

## Punto di partenza (v1.35.0)

Build di riferimento nel worktree `/home/user/ref135` (`4602f73`, Pico SDK 2.2.0, GCC ARM 13.2.1).

| Prova | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| CTest | 133/133 (`cas_reference_py` saltato senza SymPy, provato a parte) | 56/56 |
| Relay | 15/15 | — |
| Immagine | 10 637 644 B | 1 965 784 B |
| SHA-256 dell'UF2 | `22911d35…9e05867`, uguale a BUILD_STATUS | `bf4c746e…f2eb84ec`, uguale a BUILD_STATUS |

## Errori

| # | Gravità | File | Come si riproduce | Causa | Correzione | Test | Stato |
|---|---|---|---|---|---|---|---|
| R-01 (A1) | alta | `src/firmware.cpp`, `src/storage.cpp` | record integro che questa versione non legge (scritto da un firmware più recente); due modifiche | partiva vuoto e due salvataggi cancellavano tutti e due gli slot | si prova lo slot precedente; i salvataggi si sospendono con un avviso a ogni avvio; SYSTEM RESET li fa riprendere | `fixes_v1360_test` | corretto, sulle due schede |
| R-02 | bassa | `tools/picocalc_link.py` | `send FOGLIO.pccas` senza percorso | la cartella del CAS mancava dall'elenco (le altre cartelle vecchie erano già state corrette nella v1.31.0) | `.pccas` → `CAS`; una prova confronta l'elenco con `typed_files.cpp` | `test_picocalc_link.py` | corretto |
| R-03 | alta | `src/expression.cpp`, `src/firmware.cpp`, `board_pico.cpp` | Run-Matrix: `Σ(Σ(x,x,1,99999),y,1,99999)`, EXE: la calcolatrice non risponde più, nemmeno ad AC | nessuna domanda di arresto nel motore; la guida (2-28, 2-34, 2-35) dice che AC ferma il calcolo | il motore chiede di AC ogni 32 valutazioni di Σ, Π, ∫, d/dx, Solve, SolveN, FMin, FMax, Seq e del SOLVER; «Break» | `fixes_v1360_test` | corretto, sulle due schede; prontezza da misurare sulla scheda |
| R-04 (A6) | media | `src/equation.cpp` | SOLVER con `SolveN(…)`, `FMin(…)` o `FMax(…)` nell'equazione: Time Out dopo decine di secondi sul PC | ogni prova ne contava una, ma ne costa migliaia | contano per 100; e AC ferma (R-03) | `fixes_v1360_test` | corretto |
| R-05 | bassa | `src/apps/run_matrix_app.cpp` | cronologia piena (200 righe): ogni tasto costa 10 volte tanto; è il caso lento di `fuzz_eactivity` | a ogni tasto si rileggeva e si misurava tutta la cronologia | si tengono le altezze e si costruiscono solo le righe che si vedono | `run_matrix_test`, schermate uguali | corretto |
| R-06 | alta | `src/stat_engine.cpp` | 1-VAR con frequenze decimali: Argument ERROR; con Q1Q3 Type OnData e n multiplo di 4, Q1 e Q3 sbagliati (dati 1 2 3 4: 1.5 e 3.5 invece di 1 e 3) | regole scritte nella v1.18.0 senza la guida 3.60 (6-13, 6-14) | frequenze decimali con la regola di 6-13; OnData si ferma sul dato | `statistics_test`, esempi di 6-13 e 6-14 | corretto |
| R-07 | bassa | `src/apps/stat_plot.cpp` | xyLine con frequenza 0 sul primo dato: una linea parte dall'angolo dello schermo | il punto di partenza non c'era ancora | si unisce solo a un punto già disegnato | `parity_v1360_test` | corretto |

## Problemi già noti (CONTINUE.md §5)

(si completa al punto 1)

## Risultati attesi cambiati

| Test | Prima | Ora | Fonte |
|---|---|---|---|
| `statistics_test`, `stat_reference.inc` | OnData: a 1/4 esatto la media di due dati | il dato | guida 3.60, 6-14 |
| `statistics_test` | frequenza 1.5 rifiutata | accettata; rifiutata una negativa | guida 3.60, 6-2 e 6-13 |
