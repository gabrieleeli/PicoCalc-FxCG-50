# Analisi delle fonti — v1.33.0: modalità CAS (fase A)

Scritto **prima** dell'interfaccia (fase A0). Il progetto, con le voci CA-01…CA-60 e gli
esempi X1…X30, è [PROGETTO_CAS.md](PROGETTO_CAS.md); le proposte D-1…D-5 sono **approvate**.
Qui ci sono le fonti, le licenze, la build di partenza e ciò che si è trovato provando
Giac dentro il progetto. Solo **Pimoroni Pico Plus 2 W**; il Pico 2 W resta congelato.

La fx-CG50 non ha un CAS: nessun capitolo del manuale, nessun testo di Casio.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `6629ac2` (v1.32.0, merge della PR #18) | punto di partenza; build di riferimento nel worktree `/home/user/ref132` |
| 2 | Branch `claude/wizardly-davinci-eqv4oz` (`d87299e`) | progetto e prova di fattibilità |
| 3 | **Giac 2.1.0** di B. Parisse e altri (`giac_2.1.0.1+dfsg2.orig.tar.xz` di Debian, SHA-256 `3fd4f06a…6c0a`) | motore; `third_party/giac`, con [README](../../third_party/giac/README.md) e `fxai.patch` |
| 4 | **libtommath 1.3.0** (`libtommath_1.3.0.orig.tar.gz` di Debian, SHA-256 `6d099e93…3149`) | interi senza limite; `third_party/libtommath`, senza modifiche |
| 5 | SymPy 1.13.3, solo sul PC | riferimento indipendente, **non un oracolo** (X29) |

Build di riferimento della v1.32.0 (29 dicembre 2026, Pico SDK 2.2.0,
`arm-none-eabi-g++` 13.2.1), **identiche** a BUILD_STATUS anche negli SHA-256:

| Scheda | Immagine | SHA-256 dell'UF2 |
|---|---|---|
| Pimoroni Pico Plus 2 W | 4 650 516 B | `79181e02fc08dc76a84bfff284dbc950576339e755660cd45b85a3acf5ef9188` |
| Raspberry Pi Pico 2 W | 1 965 784 B | `2551250f062fc13acf9c6d7488b16a75fc6f4ab86d4a1cb99e5a594c5911badc` |

La prova del progetto rifatta da zero: gli stessi 49 risultati e 501 interruzioni pulite.

## 2. Licenze

| Componente | Licenza | Compatibile con la GPL 3 del progetto |
|---|---|---|
| Giac | GPL 3 o successiva | sì; il firmware con il CAS è un'opera derivata: sorgenti, modifiche e istruzioni sono nel repository |
| `tinymt32.cc` dentro Giac | BSD 3 clausole (Mutsuo Saito, Makoto Matsumoto) | sì |
| libtommath | Unlicense (pubblico dominio) | sì |

## 3. Come entra nel firmware

- **Un oggetto solo** (`cmake/fxai_giac.cmake`): Giac, libtommath e `src/cas_port.cpp`
  collegati con `ld -r`; tutti i simboli diventano locali tranne tre. Nessun nome di Giac
  può scontrarsi con il firmware.
- **Memoria propria**: `new`, `malloc`… di quell'oggetto diventano funzioni di
  `src/cas_memory.cpp`, che danno memoria da due blocchi (48 KB in SRAM per le
  allocazioni piccole, 1 MB in PSRAM). Le variabili globali e i costruttori statici
  stanno in sezioni a parte: i costruttori partono aprendo la modalità; chiudendo, i due
  blocchi si restituiscono e le variabili tornano com'erano. Quindi la memoria torna tutta
  **per costruzione**, anche i circa 40 B che Giac perde a ogni interruzione, e un calcolo
  fermato a metà non può lasciare il motore in uno stato strano.
- Si toglie `first.cc`, che **ridefinisce `operator new` e `delete` globali**: nella prova
  scavalcava i pool del firmware senza che il collegamento lo dicesse.
- I testi di aiuto (826 KB) e i file che danno solo codice vuoto non ci sono.

## 4. Che cosa va corretto attorno a Giac

Oltre alla tabella del progetto (§2.2), provando circa 200 comandi si sono trovati
risultati **sbagliati** o presentati male:

| Comando | Giac | Che cosa deve fare il CAS |
|---|---|---|
| `int(tan(x),x,0,pi)` | `0` | «diverge»: i punti singolari si cercano prima |
| `solve(x^2-2>0,x)` | aggiunge `-√2`, che non è soluzione | disequazioni con uno studio del segno nostro |
| `solve(x^3-3x+1>0,x)` | aggiunge una radice; `rootof` | idem |
| `solve(a*x>1,x)` | `[]` (nessuna soluzione) | con un parametro: «non trovata» |
| `lnexpand(ln(x*y))` | `ln(x)+ln(y)` | vero solo per x, y > 0: `ln│x│+ln│y│` |
| `linsolve([a*x+y=1,x+a*y=1],…)` | `1/(a+1)` senza condizioni | «a ≠ 1, a ≠ −1» |
| `limit(abs(x)/x,x,0)` | un **testo** di errore come risultato | limiti dai due lati |
| `diff(sign(x),x)`, `diff(abs(x),x)` | senza i punti esclusi | condizioni scritte nella riga |
| `domain(tan(x),x)` | `x≠π/2` (uno solo) | tutte le soluzioni |
| numeri oltre il limite di Giac (qui portato a 86 000 bit) | `undef` | Memory ERROR |
| numeri con troppe cifre da scrivere (qui oltre 4 000) | il testo `Integer_too_large_for_display` | Memory ERROR |
| testo oltre 4 096 caratteri | calcola la parola `Parse_string_too_large` | nessun limite (memoria permettendo) |
| `int(sin(x^2),x)` | un'espressione complessa con `erf` | «nessuna primitiva elementare» |

Regola che ne segue: **Giac propone, il nostro codice decide**. Disequazioni, campo di
esistenza, esistenza dei limiti, convergenza degli integrali e scelta delle soluzioni non
si prendono mai da Giac senza un controllo nostro (§5.6 del progetto).

## 5. Decisioni prese in corso d'opera

| # | Decisione |
|---|---|
| E-1 | Tra Giac e il resto passa solo **testo**: `cas_port.cpp` è l'unico file che include Giac |
| E-2 | `third_party/giac/update.sh` rifà le cartelle dai sorgenti originali più `fxai.patch`; `--check` controlla che coincidano |
| E-3 | `withsqrt(0)` per `factor`: la scomposizione resta su ℚ (CA-11) |
| E-4 | `proba_epsilon` = 0: niente algoritmi che sbagliano con una probabilità piccola |
