# Collaudo su PicoCalc fisica — v1.22.0 (Python alla parità del capitolo 17)

Questa procedura verifica sul dispositivo la v1.22.0
([reports/SVILUPPO_v1.22.0.md](reports/SVILUPPO_v1.22.0.md)): sulla **Pimoroni
Pico Plus 2 W** la modalità **Python** alla parità del capitolo 17
([PYTHON.md](PYTHON.md)) con gli script in `PICOCALC/CODE/PY`, l'`import` dalla
cartella e dalle librerie di `PICOCALC/LIB/PY` ([LIBRARIES.md](LIBRARIES.md)),
casioplot sulla tela di 384 × 192 punti, turtle, matplotl e la sezione
`0x0114` **versione 2** del record. Il **Raspberry Pi Pico 2 W è congelato**:
si controlla solo che sia rimasto quello della v1.16.0. **Nessuna voce è stata
provata su hardware**: fino a quando i risultati non arrivano dal dispositivo
nessuna voce è dichiarata provata. Riportare per ogni prova l'esito (OK / KO /
non eseguita), le righe di log richieste e, dove indicato, una foto o un tempo.

Le prove **HW-01…HW-333** delle versioni precedenti
([v1.8.0](HARDWARE_TEST_v1.8.0.md) … [v1.21.0](HARDWARE_TEST_v1.21.0.md))
restano valide e vanno eseguite con il firmware 1.22.0. Prove aggiuntive:
**HW-334…HW-353**, sulla Plus salvo dove indicato.

## 0. Preparazione

1. UF2 della release `v1.22.0` (`picocalc_fxai_pico_plus_2w-v1.22.0.uf2`,
   `picocalc_fxai_pico2w-v1.22.0.uf2`), controllati con `sha256sum -c SHA256SUMS`,
   oppure compilati con `scripts/build.sh --board …`.
2. Log USB dall'accensione (righe `[mem]`, `[psram]`, `[flash]`, `[DIAG]`, `[fault]`).
3. Un dispositivo con la **v1.21.0** installata, due o tre script `.py` nella
   cartella della v1.17.0 `PICOCALC/PY` (flash interna e SD) e qualche riga
   nella SHELL (per la sezione `0x0114` v1).
4. Due microSD FAT32 (una normale e una **quasi piena**) e un adattatore con
   l'interruttore di **protezione dalla scrittura**.
5. Sul PC il repository con `tests/sim/python_v122`, `tests/python_corpus`,
   `docs/examples/program/py` e `libraries/py`, e CPython 3 per confrontare le
   uscite.
6. Rete Wi-Fi con accesso a Internet configurata in SYSTEM; un cronometro.

## 1. Prove

| # | Prova | Atteso | Da riportare |
|---|---|---|---|
| HW-334 | Aggiornamento dalla v1.21.0 alla v1.22.0 sulla Plus; MENU › L | nessun avviso di sezione danneggiata (la `0x0114` v1 si rilegge come v2, la storia della SHELL scartata); Python nel menu senza il segno di «Base»; la proposta di convertire gli script di `PICOCALC/PY` compare **una volta**: Sì li copia in `CODE/PY` (originali tenuti), riaprendo la modalità non ricompare | foto, log `[flash]` |
| HW-335 | **Pico 2 W**: aggiornamento alla v1.22.0 | stesse modalità e schermate della v1.21.0 (Python «non disponibile»), dimensione dell'immagine come in BUILD_STATUS | foto del menu |
| HW-336 | Elenco: copiare `tests/sim/python_v122/*.py` in `CODE/PY` e `tests/python_corpus/Classi.py` in `CODE/PY/corso`; RUN, OPEN, NEW, SHELL, DELETE (Sì e No), SEARCH; una cartella vuota | come lo screenshot 245: cartelle prima, ordine alfabetico senza maiuscole, byte a destra; nella cartella vuota solo NEW e SHELL | foto |
| HW-337 | NEW: `prova`, `1abc` (cifra iniziale), `while` (parola riservata), `PROVA` (doppione con le maiuscole), un nome di 9 caratteri; F5 A⇔a | `prova.py` nuovo e vuoto nell'editor; gli altri rifiutati con il messaggio; la nona lettera non entra; A⇔a inverte le lettere | foto dei messaggi |
| HW-338 | Editor: COMMAND › for·rg, il corpo, EXE dopo `:` e SHIFT+EXE; FILE › SAVE e SAV·AS; aprire il file sul PC; un file del PC con le tabulazioni | rientro di due spazi dopo `:`, lo stesso rientro altrimenti, nessun rientro con SHIFT+EXE; sul PC il file ha CR+LF; aprendo il file del PC le tabulazioni sono due spazi; barra di stato con nome, righe e riga | foto, `hexdump -C` di una riga |
| HW-339 | SYMBOL, OPERAT, CHAR (π, ≤, à) nell'editor e CHAR nella SHELL | inseriti nel punto del cursore; il file sul PC è UTF-8 corretto | foto, file sul PC |
| HW-340 | JUMP › TOP, BOTTOM, LINE 3; SEARCH di una parola presente due volte e di una assente; CTRL+C, CTRL+X, CTRL+V su una riga e su una selezione (CTRL+frecce) | il cursore va dove indicato; SEARCH di nuovo trova la seconda; «Not Found»; copia, taglia e incolla come in Program | foto |
| HW-341 | CATALOG con OPTN e con SHIFT+4: F6 CAT › math, «s», INPUT; di nuovo CATALOG (ricorda math); `for:range(,)` dal Built-in | come lo screenshot 248; voci inserite con il cursore nel punto da completare | foto |
| HW-342 | SHELL: `for i in range(250): print(i)`, ↑ fino alla prima riga, EXE su una riga, ← → su `print('x' * 600)`; EXIT e di nuovo SHELL; `input()` e AC durante `input()` | la storia tiene 200 righe; EXE copia la riga nella riga di comando; le righe lunghe scorrono; «SHELL Initialized» tornando; AC dà `KeyboardInterrupt` | foto |
| HW-343 | RUN di `errore.py` (importa `util.py`) dall'elenco e dall'editor; ↑ sulla riga dell'errore, ← →; EXIT | traceback in rosso con `errore.py` riga 4 e `util.py` riga 4 (screenshot 250, 251); dall'editor EXIT porta il cursore sulla riga dell'errore | foto |
| HW-344 | casioplot: `onda.py`; `get_pixel(383, 96)`; `set_pixel(0, 0, (300, 0, 0))` e `set_pixel(0, 0, 5)` | come lo screenshot 252 (onda intera sui 320 punti, testo nelle tre dimensioni leggibile); `get_pixel` dà il colore esatto della tela; `ValueError` e `TypeError` | foto del pannello, tempo del disegno |
| HW-345 | turtle: `stella.py`, poi lo stesso con `speed(5)` | come lo screenshot 253; con `speed(5)` si vede il movimento, la freccia sopra il disegno | tempi con `speed(0)` e `speed(5)` |
| HW-346 | matplotl: `grafico.py`; uno script con `import matplotlib.pyplot as plt`, `hist` e `boxplot` | come lo screenshot 254; l'alias funziona | foto, tempo del primo `import matplotl` |
| HW-347 | `import` dalla cartella dello script: un pacchetto `geo/__init__.py` con `geo/aree.py`; `Util.py` con `import util` e con `import Util` | il pacchetto si importa; `import util` dà `ImportError` (le maiuscole contano come in CPython), `import Util` funziona | foto |
| HW-348 | **LIB Python via Wi-Fi**: Program › LIB › INST di `frazioni` e `statistica`; poi in Python RUN di `Frazioni.py` e `Statistiche.py` (da `docs/examples/program/py`) | piano, VERIF OK; uscite identiche ai `.out` (screenshot 249 per `Frazioni.py`) | foto |
| HW-349 | Tempi e memoria: ciclo di 10⁶ iterazioni, `import turtle` e `import matplotl` la prima volta, 200 `show_screen()` in un ciclo, uno script da 200 KB (RUN dall'elenco); AC durante un disegno lungo | tempi; AC ferma sempre; heap stabile dopo l'uscita dalla modalità (`[mem]`) | tempi, log `[mem]` |
| HW-350 | Uno script scritto sul PC in **Latin-1** con `s = "città"`; lo stesso salvato in UTF-8 | `SyntaxError: Non-UTF-8 code starting with '\xe0' on line 1` in rosso, dall'editor EXIT va alla riga; in UTF-8 gira e `len(s)` è 5 | foto |
| HW-351 | Senza microSD, con la SD protetta, con la SD quasi piena: elenco, NEW, SAVE | «Inserire la scheda SD», «SD in sola lettura (protezione)», «SD piena: liberare spazio»; nessun file perso o a metà | foto |
| HW-352 | Il corpus `tests/python_corpus` (6 programmi, `Ingresso.py` con le righe di `Ingresso.in`) e `random.seed(1)` seguito da cinque `random.random()` due volte | uscite identiche ai `.out`; le due sequenze uguali | elenco degli esiti |
| HW-353 | Ritorno alla v1.21.0 dopo la v1.22.0 sulla Plus, poi di nuovo alla v1.22.0 | la v1.21.0 isola la sezione `0x0114` versione 2 («Data ERROR» di Python) senza perdere il resto; gli script restano in `CODE/PY`; tornando alla v1.22.0 la cartella e l'ultimo script si rileggono | esito |
