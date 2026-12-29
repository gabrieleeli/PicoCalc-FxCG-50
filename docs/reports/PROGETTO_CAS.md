# Progetto — modalità CAS (calcolo simbolico)

Documento di progetto, scritto **prima** del codice (29 dicembre 2026, `main` =
`6629ac2`, v1.32.0). La fx-CG50 non ha un CAS: qui non c'è un capitolo del manuale
da raggiungere, quindi la tabella CA-01…CA-60 (§4) fa da «parità». Solo
**Pimoroni Pico Plus 2 W**; il Pico 2 W resta congelato e la sua immagine non cambia.

Le scelte con **[D-n]** sono proposte da confermare (§10): senza una risposta
diversa del proprietario valgono così come sono scritte.

## 1. Che cosa deve fare

Una modalità nuova, **CAS** (tasto **P**, il primo libero), dove si scrive
un'espressione con le lettere e si ottiene un risultato **esatto**: semplificare,
scomporre, risolvere, derivare, integrare, limiti, sviluppi. In più, per lo
studio: **passaggi** e **studio di funzione**.

Tre regole che vengono prima di tutto il resto:

1. **Mai un risultato sbagliato.** Se il CAS non sa fare un calcolo restituisce
   l'espressione com'era e lo dice («Nessuna forma chiusa trovata»). Un numero
   approssimato ha sempre `≈`.
2. **Ogni risultato si controlla da solo** prima di essere mostrato (§5.6).
3. **Mai bloccare la calcolatrice**: AC interrompe sempre, la memoria ha un tetto.

## 2. Motore: Giac modificato

La prima stesura proponeva un motore scritto da zero e scartava Giac **senza averlo
provato**. La prova del 29 dicembre 2026 dice il contrario: Giac 2.1.0 ha già una
configurazione per Numworks (Cortex-M7) e si compila anche per il Cortex-M33.

| Scelta | Pro | Contro | Esito |
|---|---|---|---|
| **Giac modificato** (GPL3 o successiva, compatibile con la LICENSE GPL3) | maturo, molto più potente; provato qui sul Cortex-M33 | circa 5 MB di flash; stato globale; codice di terzi da adattare e aggiornare | **scelto [D-1]** |
| motore proprio | tutto sotto controllo | mesi di algoritmi difficili per arrivare a meno | no |
| Eigenmath (BSD 2 clausole) | piccolo | algebra più debole | no |

### 2.1 La prova

Sorgenti `giac_2.1.0.1+dfsg2` di Debian e libtommath 1.3.0, `arm-none-eabi-g++`
13.2.1 `-Os`, **senza RTTI**, 49 calcoli (`tools/cas_probe/cases.inc`) eseguiti con
`qemu-arm -cpu cortex-m33`. **Nessuna prova su una scheda vera.**

| Misura | Valore |
|---|---|
| **Collegamento nel firmware vero** | riuscito con la v1.32.0 della Plus e il Pico SDK 2.2.0, nessun simbolo in conflitto. La build di partenza ha lo stesso SHA-256 di BUILD_STATUS |
| **Immagine con Giac** | **9 628 780 B** (+4 978 264), restano **4 512 250 B** nel budget del 90 % |
| **RAM statica** | 332 876 B (+8 264) |
| **Picco dello heap** | sotto i 30 KB in 47 casi su 49; 136 KB per ∫ 1/x² da −1 a 1, **155 KB** per (x+y+1)^20 |
| **Pila** | fino a 14 088 B |
| **Memoria a fine sessione** | nessuna crescita nei 49 calcoli |
| **AC** | 501 interruzioni in punti diversi: 501 uscite pulite e calcolo dopo sempre giusto; circa 40 B persi per interruzione |
| Risultati | giusti, salvo i comportamenti di §2.2; uguali in due emulatori |

**Velocità, solo stimata.** Istruzioni contate con Unicorn 2.1.3, più un modello della
cache XIP del RP2350 (16 KB, 2 vie, righe da 8 byte; flash a 75 MHz, CPU a 150 MHz).
Il modello **non è tarato** su una scheda: l'errore può essere di un fattore 2 o 3.

| Tempo stimato | Casi (su 49) |
|---|---|
| fino a 0,1 s | 36 |
| 0,1–1 s | 10 |
| 1–3 s | ∫ 1/(x⁸+1) ≈ 1,4–1,9 s; `factor(2^67-1)` ≈ 1,8–2,4 s |
| oltre | ∫ 1/x² da −1 a 1 ≈ **11–18 s**: Giac prova la quadratura numerica |

Giac controlla AC spesso: l'intervallo più lungo è di circa 25 ms, salvo 130 ms per
(x+y+1)^20 e 400 ms per la scomposizione di 2^67−1 (stime).

La misura vera si fa sulla scheda con `cas_bench.cpp` (§2.3).

### 2.2 Che cosa va corretto attorno a Giac

| Visto nella prova | Rimedio |
|---|---|
| `solve(x+` dà `[]` invece di un errore | l'input passa **prima** dal nostro parser, che dà Syntax ERROR |
| `x³-3x+1=0` dà `rootof(…)`, illeggibile | mai mostrare `rootof`: valori `≈` |
| `sin(x)=1/2` dà solo π/6 e 5π/6 | attivare tutte le soluzioni trigonometriche |
| `limit(1/x,x,0)` dà `infinity` senza segno | calcolare i due lati; se diversi, «non esiste» |
| `∫ 1/x² dx` da −1 a 1 dà `oo` | mostrare «diverge» |
| `√(x+3)=x+1` scarta −2 senza dirlo | l'avviso lo ricava il nostro controllo (§5.6), se possibile |
| forme poco leggibili (`2/4*x*…`) | semplificazione finale prima del disegno |
| `1000!` dà `oo`: **sbagliato** (`FACTORIAL_SIZE_LIMIT` = 254) | alzare il limite o dare Memory ERROR; cercare gli altri limiti silenziosi (`MPZ_MAXLOG2`) |
| ∫ 1/x² da −1 a 1: circa 15 s prima di `oo` | cercare **prima** i punti singolari nell'intervallo |
| AC con il solo segnale di Giac: alcuni cicli non finiscono e riempiono la memoria | `on_key_pressed()` **lancia un'eccezione** a ogni chiamata finché AC è attivo, con `on_key_enabled` = 1; poi si azzerano `ctrl_c`, `interrupted`, `kbd_interrupted` |
| `stackptr` = 0x20036000 (indirizzo della Numworks) se manca `NSPIRE_NEWLIB` | tenere quella definizione, o correggere la riga |

### 2.3 Come rifare la prova

`tools/cas_probe/build.sh <cartella fuori dal repository>` scarica i sorgenti (SHA-256
controllati), applica le modifiche, compila `libgiac.a` ed esegue i casi e le
interruzioni con `qemu-arm`. Le modifiche ai sorgenti sono quattro, tutte nello script.

Per la scheda: `cas_bench.cpp` e `cases.inc` tra i sorgenti della Plus, `libgiac.a` nel
collegamento e `casBench()` in `main_pico.cpp` dopo `board::init()`, come la schermata di
calibrazione. Mostra i millisecondi di ogni caso, poi pila e picchi, e avvia il firmware
normale. È codice di prova: non va nel prodotto.

Restano da provare: esecuzione dentro il firmware e tempi veri (solo sulla scheda), `new`
instradato ai due pool, 40 B persi per interruzione.

SymPy si usa **solo sul PC** come riferimento indipendente (`tools/cas_reference.py`).
**Non è un oracolo**: `solveset(log(x-1)+log(x+1)-log(3), x, Reals)` di SymPy 1.13.3
ha dato {−2, 2}, ma −2 è fuori dal dominio (X29); Giac ha dato 2.

## 3. Che cosa si vede

Un foglio di lavoro come la cronologia di Run-Matrix, 320 × 320:

```
┌──────────────────────────────────────┐
│ CAS        Rad  Real  Esatto         │  barra di stato
├──────────────────────────────────────┤
│ 1  factor(x⁴−5x²+4)                  │
│            (x−2)(x−1)(x+1)(x+2)      │
│ 2  ∫ x·eˣ dx                         │
│                       (x−1)eˣ + C    │
│ 3  solve(√(x+3)=x+1)                 │
│                 x=1   ⚑ scartata −2  │  avviso
│ ▸ _                                  │  input 2D
├──────┬──────┬──────┬──────┬────┬─────┤
│ALGEB │CALC  │SOLVE │STUDY │MATH│  ▷  │
└──────┴──────┴──────┴──────┴────┴─────┘
```

| Tasto | Menu |
|---|---|
| F1 ALGEB | simplify, expand, factor, apart (fratti semplici), together, collect, subst, trigexp, trigred |
| F2 CALC | d/dx, ∫, ∫ definito, lim (anche da destra e da sinistra), taylor, Σ, Π |
| F3 SOLVE | solve, sistema, disequazione, nsolve, domain |
| F4 STUDY | studio di funzione (fase B) |
| F5 MATH | modelli di scrittura (come `MathField`) e ∞ |
| F6 ▷ | seconda pagina: S⇔D, COPY, GRAPH, STEPS (fase B), VARS, DEL-ALL |

- Un comando si può anche **scrivere** per intero. Con il cursore su una riga vuota,
  F1–F3 lo applicano ad `Ans`: `x^4-5x²+4` EXE, poi F1 › factor.
- Se la variabile manca si usa quella che c'è; se ce n'è più di una si preferisce x,
  altrimenti si chiede con una finestra.
- **S⇔D** passa da esatto a `≈`. Un risultato più largo dello schermo scorre con ◀ ▶,
  uno più alto con ▲ ▼.
- `→` memorizza: `x²−1→f(x)` definisce una funzione, `3→a` un valore. Sono variabili
  **del CAS**: le A–Z di Run-Matrix non si toccano, e una lettera non definita qui
  resta una lettera **[D-3]**. RECALL le legge su richiesta.
- SET UP: Angle, Complex Mode (quelli comuni), Variabili reali Sì/No, Mostra +C.
- **COPY** porta il risultato in Run-Matrix (appunti), **GRAPH** in una riga Y libera.

## 4. Tabella delle funzioni

Fase **A** = v1.33.0 (la modalità esce come **Base**); fase **B** = v1.34.0
(**Available**). Un test per voce.

| # | Voce | Fase |
|---|---|---|
| CA-01 | interi senza limite a 64 bit e razionali esatti (tetto 2 000 cifre, poi Memory ERROR) | A |
| CA-02 | forma canonica automatica: ordine dei termini, simili raccolti, 0 e 1, potenze | A |
| CA-03 | radicali esatti: √12 = 2√3, 1/√2 razionalizzato, √(x²) = \|x\| | A |
| CA-04 | costanti π, e, i, ∞, −∞; indefinito dichiarato (0/0, ∞−∞) | A |
| CA-05 | valori notevoli di sin, cos, tan e inverse, ln, e^ | A |
| CA-06 | input: ogni lettera è una variabile, `xy` = x·y; `=`, `<`, `≤`, `>`, `≥` | A |
| CA-07 | un decimale scritto (0.5) resta esatto (1/2), il risultato si mostra decimale come in Run-Matrix | A |
| CA-08 | variabili e funzioni del CAS: `→`, richiamo, VARS, cancellazione, definizione circolare = errore | A |
| CA-09 | ipotesi: variabili reali; `x>0` come condizione di un comando (`simplify(√(x²), x>0)` = x) | A |
| CA-10 | `expand` (anche potenze di somme) | A |
| CA-11 | `factor` su ℚ, una variabile, fino al grado 30 | A |
| CA-12 | `factor` in più variabili | A: fattor comune, prodotti notevoli, quadratiche; B: caso generale |
| CA-13 | MCD, mcm, quoziente e resto di polinomi | A |
| CA-14 | `simplify` di frazioni algebriche, con le condizioni di esistenza (x ≠ 1) | A |
| CA-15 | `apart` e `together` | A |
| CA-16 | `collect`, `subst` | A |
| CA-17 | `trigexp`, `trigred`, sin²+cos² = 1, tan = sin/cos | A |
| CA-18 | logaritmi ed esponenziali: raccolta e sviluppo **solo** dove vale il dominio | A |
| CA-19 | scomposizione di interi (`factor(360)`) | A |
| CA-20 | S⇔D: valore `≈` di ogni risultato senza variabili | A |
| CA-21 | derivata di ogni funzione del CAS, ordine n, parziali | A |
| CA-22 | derivata di \|x\| e a tratti, con i punti esclusi | A |
| CA-23 | limiti finiti e all'infinito, forme indeterminate | A |
| CA-24 | limiti destro e sinistro; «non esiste» quando sono diversi | A |
| CA-25 | `taylor` in un punto, ordine fino a 20 | A |
| CA-26 | integrali immediati e per sostituzione lineare | A |
| CA-27 | integrali per sostituzione (derivata interna riconosciuta) | A |
| CA-28 | integrali per parti (anche ciclici: eˣ sin x) | A |
| CA-29 | integrali di tutte le funzioni razionali con denominatore scomponibile su ℚ in fattori di grado ≤ 2 | A |
| CA-30 | integrali di potenze e prodotti di sin e cos; radici di quadratiche | A |
| CA-31 | definiti con la primitiva, **controllando le discontinuità nell'intervallo** | A |
| CA-32 | impropri: valore, oppure «diverge» | A |
| CA-33 | senza primitiva: ∫ resta scritto; il definito dà il valore numerico con `≈` | A |
| CA-34 | Σ e Π simbolici: polinomi, geometrica | A |
| CA-35 | `solve` lineari, quadratiche, polinomi che si scompongono, biquadratiche, binomie | A |
| CA-36 | equazioni con lettere: soluzioni con le condizioni (a ≠ 0) | A |
| CA-37 | fratte, irrazionali, con valori assoluti: soluzioni estranee scartate e **dette** | A |
| CA-38 | esponenziali e logaritmiche | A |
| CA-39 | goniometriche con tutte le soluzioni (+2kπ) | A |
| CA-40 | grado > 2 non scomponibile: radici `≈` (`solvers.hpp`), mai formule illeggibili | A |
| CA-41 | sistemi lineari fino a 6 incognite, anche indeterminati e impossibili | A |
| CA-42 | disequazioni razionali, fratte, con \|·\|; risultato a intervalli | A |
| CA-43 | `domain` (campo di esistenza) | A |
| CA-44 | AC interrompe ogni calcolo; barra di avanzamento | A |
| CA-45 | memoria e tempo limitati, errori puliti, sessione intatta | A |
| CA-46 | cronologia: modifica e ricalcolo, DEL, DEL-ALL, CLIP e PASTE | A |
| CA-47 | risultati lunghi scorrevoli nelle due direzioni | A |
| CA-48 | record: sezione `0x0118`, voce `CAS` in MEMORY, file `.pccas` | A |
| CA-49 | COPY verso Run-Matrix, GRAPH verso una riga Y libera | A |
| CA-50 | bloccata in Examination (§6) | A |
| CA-51 | sistemi non lineari di 2 equazioni | B |
| CA-52 | disequazioni irrazionali, esponenziali, logaritmiche, goniometriche | B |
| CA-53 | **STEPS**: passaggi di derivate, integrali, equazioni, limiti | B |
| CA-54 | **STUDY**: dominio, simmetrie, zeri, segno, limiti, asintoti, y′, massimi e minimi, y″, flessi, grafico | B |
| CA-55 | matrici simboliche: determinante, inversa, autovalori, rango con parametro | B |
| CA-56 | equazioni differenziali: 1º ordine lineari e a variabili separabili, 2º ordine lineari a coefficienti costanti | B |
| CA-57 | numeri complessi: cexpand, forma polare, radici n-esime | B |
| CA-58 | striscia CAS in eActivity | B |
| CA-59 | modulo `cas` in Python | B |
| CA-60 | CATALOG e aiuto con un esempio per ogni comando | B |

### 4.1 Esempi di accettazione

Verificati con SymPy 1.13.3 e, X15 e X29, ragionando sul dominio. Il testo esatto
può avere un altro ordine: il test confronta il **valore** e, a parte, la forma.

| # | Input | Risultato |
|---|---|---|
| X1 | `factor(x^4-5x²+4)` | (x−2)(x−1)(x+1)(x+2) |
| X2 | `factor(x^4+4)` | (x²−2x+2)(x²+2x+2) |
| X3 | `simplify((x³-1)/(x²-1))` | (x²+x+1)/(x+1), con x ≠ 1 |
| X4 | `apart((3x+5)/(x²-x-2))` | 11/(3(x−2)) − 2/(3(x+1)) |
| X5 | `expand((x-2)^5)` | x⁵−10x⁴+40x³−80x²+80x−32 |
| X6 | `2^200` | 1606938044258990275541962092341162602522202993782792835301376 |
| X7 | `diff(x²e^(-x))` | x(2−x)e⁻ˣ |
| X8 | `diff(ln((x-1)/(x+1)))` | 2/(x²−1) |
| X9 | `∫ x·eˣ dx` | (x−1)eˣ + C |
| X10 | `∫ 1/(x²+4) dx` | arctan(x/2)/2 + C |
| X11 | `∫ (3x+5)/(x²-x-2) dx` | 11/3·ln\|x−2\| − 2/3·ln\|x+1\| + C |
| X12 | `∫ sin²x dx` | x/2 − sin(x)cos(x)/2 + C |
| X13 | `∫ ln x dx` da 1 a e | 1 |
| X14 | `∫ 1/x² dx` da 1 a ∞ | 1 |
| X15 | `∫ 1/x² dx` da −1 a 1 | **diverge** (la primitiva usata alla cieca darebbe −2) |
| X16 | lim x→0 `sin(3x)/x` | 3 |
| X17 | lim x→∞ `(1+2/x)^x` | e² |
| X18 | lim x→∞ `√(x²+x)-x` | 1/2 |
| X19 | lim x→0 `1/x` | non esiste (−∞ da sinistra, +∞ da destra) |
| X20 | `taylor(eˣcos x, x, 0, 4)` | 1 + x − x³/3 − x⁴/6 |
| X21 | `solve(x^4-5x²+4=0)` | −2, −1, 1, 2 |
| X22 | `solve(√(x+3)=x+1)` | 1; scartata −2 |
| X23 | `solve(4^x-3·2^x+2=0)` | 0, 1 |
| X24 | `solve((x-1)/(x+2)≥0)` | x < −2 oppure x ≥ 1 |
| X25 | sistema `2x+a=5`, `x-a=1` | x = 2, a = 1 |
| X26 | `solve(x²-2x-a=0, x)` | 1 ± √(a+1), reali per a ≥ −1 |
| X27 | `solve(x³-3x+1=0)` | ≈ −1.879385, 0.347296, 1.532089 |
| X28 | `∫ e^(-x²) dx` | resta scritto: nessuna forma elementare |
| X29 | `solve(ln(x-1)+ln(x+1)=ln 3)` | 2; scartata −2 |
| X30 | `simplify(√(x²))` | \|x\|, mai x |

## 5. Architettura

### 5.1 File

| File | Contenuto |
|---|---|
| `third_party/giac/` | sorgenti ridotti ai file usati, licenza, README con versione, SHA-256, **elenco delle modifiche** e come aggiornarli |
| `third_party/libtommath/` | interi senza limite (licenza Unlicense) |
| `src/cas_port.cpp` | ciò che Giac chiede al sistema: memoria, orologio, interruzione, schermo e tastiera finti |
| `include/cas.hpp`, `src/cas.cpp` | unica interfaccia: `Session`, `Request`, `Result`, `EvalTask`; **nessun altro file include Giac** |
| `src/cas_convert.cpp` | `ast::Node` → testo di Giac e risultato → `ast::Node` |
| `src/cas_verify.cpp` | controllo dei risultati (§5.6) |
| `src/apps/cas_app.cpp`, `cas_view.cpp`, `cas_ui.hpp` | controller, disegno, stato |

Le modifiche a Giac restano poche, piccole e segnate con `FXAI`; ciò che si può
risolvere in `cas_port.cpp` non si tocca nei sorgenti. Codice di terzi con `-w`, come
MicroPython; il nostro resta senza warning. Il README del progetto va corretto: il CAS
non è «scritto da zero».

Registrazione: `fxai_feature(MODE CAS BOARDS PICO_PLUS_2W SYMBOLS CasApp 2fx3cas …)`,
`features::kCas`, `AppId::Cas` **in coda** dopo `Distribution` (id 24).

### 5.2 Memoria

- Le allocazioni piccole restano in SRAM finché c'è posto (regola di oggi), poi PSRAM; in tutto
  con un **tetto** (proposta: 1 MB, contro i 155 KB del caso peggiore). Oltre: Memory ERROR e la sessione resta com'era.
- Giac ha stato globale e tabelle proprie: **un solo contesto**, creato aprendo la
  modalità e distrutto uscendo; un test controlla che la memoria torni al punto di
  partenza dopo molte aperture.
- Cronologia, variabili, record e file tengono solo il **testo canonico**, mai oggetti di Giac.
- `fx::exact` resta a Run-Matrix **senza modifiche**.

### 5.3 Pila e AC

Giac è ricorsivo e la pila del core 0 è di 32 KB. Il calcolo gira in una
`fx::coro::Coroutine` con pila propria (48 KB; misurati fino a 14 KB),
dentro uno `step::Task`. Giac controlla già spesso l'interruzione (`control_c`,
`TIMEOUT`): lì si aggancia lo `yield()` a tempo scaduto. AC fa lanciare
un'eccezione dallo stesso punto (§2.2). La coroutine **deve finire** prima del distruttore e le eccezioni non la
attraversano. I tratti senza controllo (libtommath su numeri enormi) vanno cercati e
misurati. Attenzione al controllo di pila di `gen.cc`: i limiti vanno dati per la pila
della coroutine.

### 5.4 Parser: che cosa c'è già (provato il 29 dicembre 2026)

Letti già oggi come serve: `x^2-5x+6=0` (nodo `=`), `diff(x^2,x)`, `solve(x^2=4,x)`,
`x<3`, `xy` = x·y, e gli interi lunghi (restano **testo**, nessuna cifra persa).
Rifiutati: `factor(…)`, `limit(…)`. Serve `ParseOptions::symbolic`, solo con
`FXAI_MODE_CAS`, che aggiunge i nomi dei comandi e le chiamate `f(x)` definite
dall'utente. **Un solo lexer**: nessun secondo parser. Limiti attuali: 320 token,
annidamento 32, 9 argomenti.

### 5.5 Comandi

Ogni comando del §3 corrisponde a uno o più comandi di Giac in **una sola tabella**
(`factor`, `partfrac`, `normal`, `int`, `limit`, `series`, `solve`, `linsolve`,
`desolve`, `tabvar`…). Dove la risposta di Giac non rispetta le regole del §1 la
corregge `cas.cpp`, non l'interfaccia. L'utente non scrive comandi di Giac fuori tabella
(niente file, programmi o grafici).

### 5.6 Controllo automatico

| Risultato | Controllo |
|---|---|
| riscrittura (simplify, factor, expand…) | stesso valore in almeno 8 punti del dominio |
| primitiva | la derivata, meno la funzione, è zero (simbolico, poi numerico) |
| definito | confronto con la quadratura di `integrateFunction` |
| soluzione | sostituita nell'equazione **originale**, dominio compreso |
| limite | valori della funzione vicino al punto; se non è conclusivo non smentisce |

Un controllo fallito **non** mostra il risultato: riga «Risultato non verificato» e
input invariato. Nei test e nel fuzzing è un errore.

### 5.7 Trappole già trovate nel codice

- `service::` usa 31 bit su 32: per il CAS basta `ModeCore`; il bit 31 si tiene per
  quando altre modalità useranno `cas.hpp` (fase B). Attenzione a `1u << 32`.
- `decodeParts` (`src/workspace.cpp`) ammette 24 strisce in un `u32`: CA-58 richiede
  un `u64`.
- `mainmem::kinds()`, `workspaceSectionCodecs`, `FileType` (in coda), icona del
  launcher, `modeCoreHeaders`, `modeCompiled`, `architecture_test`, testi in
  `ui_language_table.inc`: vanno aggiornati tutti.
- Il launcher ha 4 colonne: la 25ª icona apre una settima riga.
- Un file condiviso toccato può cambiare l'immagine del Pico 2 W: confronto con la
  build di riferimento.

## 6. Esami

In **Examination** la modalità resta **bloccata**: `exam::allowed()` nega già tutto
ciò che non elenca, e un test lo fissa. Prima di portare la PicoCalc a una prova va
comunque letto il regolamento: molti vietano il calcolo simbolico, e quasi tutti il
Wi-Fi. `FXAI_MODE_CAS=OFF` costruisce un firmware senza CAS.

## 7. Budget

Immagine della v1.32.0: 4 650 516 B, restano **9 490 514 B**. Con Giac:
9 628 780 B misurati (§2.1), meno togliendo aiuto, tartaruga e grafici. Obiettivi: esercizio tipico sotto 1 s; AC sentito entro
100 ms; nessuna funzione oltre 4 KB di frame.

## 8. Prove

| Prova | Contenuto |
|---|---|
| `cas_port_test`, `cas_convert_test`, `cas_test` | un caso per voce CA e X1–X30, memoria restituita, AC in ogni punto |
| `tools/cas_reference.py` + `tests/cas_reference_cases.inc` | almeno 400 esercizi; `--check` in CTest senza SymPy obbligatorio |
| proprietà su espressioni casuali | (∫f)′ = f; expand(factor(p)) = p; mcd·mcm = a·b; ogni soluzione verifica |
| `cas_flow_test` | tasti, AC a metà, memoria esaurita, record e file, ritorno alla v1.32.0 |
| `fuzz_cas` | ≥ 300 s: testo libero ed espressioni generate, controllo §5.6 attivo |
| cancello solito | due profili, sanitizer, TSan, simulatore, firmware senza warning, relay, Pico 2 W identico |

## 9. Fasi

| Fase | Contenuto | Si passa oltre se |
|---|---|---|
| **A0** | build di riferimento, `ANALISI_FONTI_v1.33.0.md`, licenze | numeri uguali a BUILD_STATUS |
| **A1** | Giac e libtommath in `third_party`, `cas_port`, prova del §2 rifatta nel progetto | X1–X30 sul PC; **firmware della Plus collegato**, dentro il budget, senza RTTI |
| **A2** | memoria in PSRAM con il tetto, coroutine, AC, contesto creato e distrutto | CA-44, CA-45; nessuna perdita |
| **A3** | conversione nei due sensi, tabella dei comandi, correzioni del §2.2 | CA-01…CA-43 |
| **A4** | controllo automatico §5.6, riferimento SymPy | almeno 400 esercizi |
| **A5** | controller, disegno, record, file, MEMORY | CA-46…CA-50 |
| **A6** | fuzzing, misure, documenti, cancello → **v1.33.0, Base** | tutto verde |
| **B** | CA-12 e CA-51…60 (Giac ne calcola già buona parte; STEPS e STUDY restano da scrivere) → **v1.34.0, Available** | tutto verde |

**A1 è il punto di decisione**: il collegamento e il budget sono già provati (§2.1);
se sulla scheda i tempi fossero inutilizzabili, ci si ferma e si riferisce prima di scrivere
l'interfaccia. I tempi veri li dà solo la scheda: A1 lascia una voce di diagnostica che
esegue X1–X30 e mostra i millisecondi.

## 10. Domande per il proprietario

| # | Domanda | Proposta |
|---|---|---|
| D-1 | motore proprio o Giac? | **Giac modificato** (§2) |
| D-2 | numero di versione? La v1.33.0 era la «chiusura» | CAS v1.33.0 e v1.34.0, **chiusura v1.35.0** |
| D-3 | le lettere A–Z memorizzate in Run-Matrix valgono nel CAS? | **no**, solo con RECALL: altrimenti `x²−1` darebbe un numero |
| D-4 | variabili reali o complesse? | **reali**, secondo Complex Mode |
| D-5 | una versione o due? | **due**: prima il CAS completo, poi passaggi, studio, eActivity e Python |
