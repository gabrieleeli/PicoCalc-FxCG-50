# MicroPython per la modalità Python (v1.17.0, v1.22.0; solo Pimoroni Pico Plus 2 W)

- `micropython_embed/`: pacchetto generato dalla porta **embed** di
  MicroPython **v1.24.1** (licenza MIT, `LICENSE`), non modificato, tranne
  `port/mphalport.c` tolto (l'I/O è in `usermod/picocalc/pyglue.c`).
- `mpconfigport.h`: configurazione del progetto. v1.22.0: ROM level
  **EXTRA_FEATURES** (f-string, testo unicode, metodi speciali, `math`
  completo), double, interi lunghi, **complessi**, `collections`, **`random`**,
  **import dei file** `.py` (dalla microSD e dai moduli scritti in Python),
  KeyboardInterrupt, hook della VM per il lavoro a passi, `input()` della
  PicoCalc; `eval`, `exec` e `compile` del nucleo spenti e sostituiti da quelli
  di `usermod/picocalc/pcevex.c`; niente `time`, `io`, `os`, `struct`,
  `uctypes`, `help`, `execfile`.
- `usermod/picocalc/`: codice in C nel modulo utente del pacchetto:
  - `modcasioplot.c` (scritto per il progetto): `casioplot` con le primitive
    private `_line`, `_rect`, `_turtle`, `_text_size` e `input()`;
  - `pyglue.c` (scritto per il progetto): colla verso `src/python_port.cpp`
    (inizializzazione, esecuzione, cornici dell'errore, `sys.path`, import dei
    file attraverso il fornitore `py::Files`, controllo dell'UTF-8 dei sorgenti);
  - `pcevex.c`: `eval`, `exec` e `compile` **derivati** da `py/builtinevex.c`
    (licenza MIT, Damien P. George) con il controllo dell'UTF-8 del sorgente come
    in CPython (un letterale con byte non validi creerebbe una `str` non valida
    che MicroPython leggerebbe oltre la fine);
  - `modcas.c` (scritto per il progetto, v1.34.0): `_cas.run(testo, complesso)`, la porta
    verso il CAS usata dal modulo `cas` (`src/python_modules/cas.py`);
  - `modrandom.c`: `extmod/modrandom.c` di MicroPython v1.24.1 copiato **senza
    modifiche** (la porta embed copia solo `py/`).

Rigenerare il pacchetto (serve Python 3 e un checkout di MicroPython v1.24.1):

```bash
git clone --depth 1 --branch v1.24.1 https://github.com/micropython/micropython.git /tmp/micropython
make -C third_party/micropython MICROPYTHON_TOP=/tmp/micropython
rm -rf third_party/micropython/build-embed third_party/micropython/micropython_embed/port/mphalport.c
```

Va rigenerato quando cambia `mpconfigport.h` o quando un file di `usermod`
usa una QSTR nuova (`MP_QSTR_…`); a parte la data in `genhdr/mpversion.h` il
risultato è riproducibile.
