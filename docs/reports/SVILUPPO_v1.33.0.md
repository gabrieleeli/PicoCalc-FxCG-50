# Sviluppo della v1.33.0 — CAS, fase A (Base)

Solo **Pimoroni Pico Plus 2 W**: modalità **CAS** (MENU › P), calcolo simbolico con il
motore **Giac** 2.1.0 modificato. Stato **Base**: la fase B (CA-12 generale, CA-51…CA-60) è la v1.34.0. Il
**Raspberry Pi Pico 2 W** resta identico alla v1.32.0 salvo la versione.

Progetto e voci: [PROGETTO_CAS.md](PROGETTO_CAS.md) (proposte D-1…D-5 approvate); analisi:
[ANALISI_FONTI_v1.33.0.md](ANALISI_FONTI_v1.33.0.md); guida: [CAS.md](../CAS.md).
**Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.33.0.md](../HARDWARE_TEST_v1.33.0.md) (HW-607…HW-625).

> **I tempi sulla scheda non sono misurati.** Quelli del progetto (§2.1) sono stime.
> SYSTEM › DIAG › F3 **CAS** esegue X1…X30 e mostra i millisecondi (HW-607).

## 1. Fasi

Branch `claude/tender-albattani-7r2pmf`, base `main` = `6629ac2` (v1.32.0, PR #18).

| Fase | Commit | Contenuto |
|---|---|---|
| A0–A4 | `e226d0b` | analisi e licenze, Giac e LibTomMath in `third_party`, porta, memoria, conversione, comandi, controllo dei risultati, DIAG › CAS |
| A5 | `7004a5e` | interfaccia, record, file, MEMORY, Examination, `fuzz_cas` |
| A6 | da `b6fe683` a `534e1d3` | errori trovati dal fuzzing, guida, documenti, cancello |

## 2. Che cosa cambia

| Modulo | Che cosa fa | Dove |
|---|---|---|
| Giac, LibTomMath | motore, in **un solo oggetto** con i simboli locali | `third_party/giac` ([README](../../third_party/giac/README.md)), `third_party/libtommath`, `cmake/fxai_giac.cmake` |
| `fx::cas::port` | l'unico file che include Giac; scambia solo testo | `src/cas_port.cpp` |
| Memoria del motore | 48 KB di SRAM e 1 MB di PSRAM, tetto, AC, controllo della pila, variabili globali rimesse com'erano | `src/cas_memory.cpp` |
| Parser | `ParseOptions::symbolic`: comandi, lettere, funzioni definite (stesso lexer) | `src/expression.cpp` |
| `cas::Expr` | albero, forma canonica, testo, disegno 2D | `src/cas_convert.cpp`, `src/math_renderer.cpp` |
| Calcoli | lavoro a passi su una coroutine, comandi, note e condizioni | `src/cas.cpp`, `src/cas_solve.cpp`, `src/cas_calculus.cpp` |
| Controllo | valutatore proprio con la stima dell'errore, radici, quadratura | `src/cas_verify.cpp` |
| Modalità | foglio, menu, ricalcolo, COPY, GRAPH, VARS, SET UP, file | `src/apps/cas_app.cpp`, `cas_view.cpp` |
| Integrazioni | sezione `0x0118`, `.pccas`, voce CAS di MEMORY, blocco in Examination, DIAG › CAS | `src/cas_state.cpp`, `src/workspace_sections.cpp`, `src/main_memory.cpp`, `src/typed_files.cpp`, `src/cas_bench.cpp` |

`fx::exact` e Run-Matrix non sono cambiati.

## 3. Copertura

| Voci | Esito |
|---|---|
| CA-01…CA-11, CA-13…CA-43 | fatte: `cas_test`, almeno un caso per voce |
| CA-12 | la parte di fase A: fattor comune, prodotti notevoli, quadratiche |
| CA-44, CA-45 | fatte: `cas_port_test`, `cas_flow_test` |
| CA-46…CA-50 | fatte: `cas_flow_test`, con i tasti veri |
| X1…X30 | tutti, con il testo atteso (`cas_test`) |
| Riferimento | 423 esercizi di `tools/cas_reference.py` (SymPy 1.13.3 e mpmath): 423 giusti |

Dove il CAS e SymPy non concordano decide il dominio: X29 (`ln(x−1)+ln(x+1)=ln 3`) ha
la sola soluzione 2.

## 4. Decisioni prese durante lo sviluppo

| Decisione | Motivo |
|---|---|
| Disequazioni, domini, esistenza dei limiti e convergenza li decide il nostro codice | Giac dà risposte sbagliate in casi semplici (analisi §4) |
| Un errore interno di Giac vale «non trovato», il motore riparte | nessun crash, nessun risultato a metà |
| In gradi e gradianti primitive, limiti e sviluppi si calcolano in radianti | in gradi Giac dà primitive sbagliate: il controllo le scartava e il CAS diceva «non trovata» anche per 1/(x²+4) |
| Le note sono in blu, gli avvisi in rosso | «k intero qualsiasi» in rosso sembrava un errore |
| Senza memoria si entra lo stesso | il foglio salvato si può leggere; l'errore arriva al primo calcolo |
| F4 della prima pagina resta vuoto | è il posto di STUDY (fase B) |
| Lo schermo si ridisegna al massimo ogni 150 ms durante un calcolo | disegnare a ogni passo ruberebbe tempo al calcolo |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| G1 | Giac, `usual.cc` | derivare arcsin, arccos, arctan **in gradi o gradianti: crash** (costanti che puntano alla funzione sbagliata) | `__prod` | `fuzz_cas`; `cas_test` |
| G2 | Giac, `usual.cc` | in gradianti il fattore era π/180 | π/200 | `cas_test` |
| G3 | Giac, `usual.cc`, `sym2poly.cc` | un'ipotesi scritta dentro la lettera, che è una costante: crash; sulla scheda una scrittura in flash | senza contesto non si memorizza | `fuzz_cas`; `cas_test` |
| G4 | Giac, `intg.cc` | ultimo elemento di un vettore vuoto (`int(√(sin(10/x)))`) | controllo; in più ogni indice fuori da un `imvector` ora ferma il calcolo | `fuzz_cas`; `cas_test` |
| G5 | Giac, `poly.h` | ciclo **senza fine e senza domanda di arresto** con un 1/0 nascosto: AC non bastava | limite ai giri, e una domanda ogni 128 allocazioni | `fuzz_cas`; `cas_test` |
| G6 | Giac, `gen.cc`, `input_lexer.ll` | `undef`, `+oo` o un'altra espressione al posto di numeri e testi troppo lunghi | Memory ERROR | `cas_port_test` |
| G7 | Giac, `vector.h`; porta | un arresto **durante un'allocazione** (AC o memoria finita) trovava un vettore a metà, o attraversava una `malloc` dichiarata `noexcept`: crash | allocare prima di cambiare lo stato; `malloc`, `exit`, `abort`, `assert` che possono lanciare, anche per LibTomMath | `fuzz_cas`; `cas_port_test` (arresto a un'allocazione qualsiasi), anche sull'oggetto ARM con qemu |
| G8 | Giac, limiti; LibTomMath | `2^300000`: il limite era di 80 milioni di bit e la conversione in decimale, quadratica, non chiede mai se fermarsi (1,7 s sul PC, un blocco sulla scheda); le cifre stavano sulla pila | limiti a 86 000 bit e 4 000 cifre, controllati dai bit | trovato rifacendo `cas_port_test` a 32 bit; `cas_port_test`, `cas_test` |
| E1 | `cas_calculus` | `Σ(−1)^k` = 1 | «La serie non converge» | `cas_test` |
| E2 | `cas_verify` | il campionamento delle oscillazioni cadeva sui multipli di 2π; un numero minuscolo valeva zero | punti irregolari; «troppo piccolo» non conclude | `cas_test` |
| E3 | `cas_solve` | periodo infinito convertito in intero | controllo | `fuzz_cas` |
| E4 | `cas_app` | SET UP con la memoria finita: modulo vuoto, crash | prima il modulo, poi la pagina | `apps_init_test` |
| E5 | `cas_view` | `diff(p·q²)` rispetto a q mostrava «d/dp»; `0.1+0.2` appariva come 1/10+1/5 | l'eco usa la variabile scelta e i decimali scritti | schermate; `cas_flow_test` |
| E6 | `cas_convert` | nelle note x²·3 diventava «x^23», «xcos(x)» | il segno si toglie solo dove la lettura non cambia | `cas_flow_test` |
| E7 | `cas.cpp` | un risultato troppo lungo diceva «Nessuna forma chiusa trovata» | «Risultato troppo lungo da mostrare» | `cas_flow_test` |

## 6. Che cosa non è verificato

- Nulla è stato provato su una PicoCalc: **tempi**, leggibilità, prontezza di AC. In
  particolare la velocità di Giac con la PSRAM è ignota.
- Il controllo dei risultati è numerico: riduce molto il rischio, non è una dimostrazione.
- «Nessuna primitiva elementare trovata» non prova che non esista.
- In Giac restano circa 200 cicli `while (1)`: AC funziona dove il ciclo alloca memoria o
  chiede; un ciclo che non fa nessuna delle due cose lo bloccherebbe. Il fuzzing ne ha
  trovato uno (G5), corretto.

## 7. Test, fuzzing, simulatore

| Prova | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest | **123/123** | **56/56** |
| ASan + UBSan | **123/123**, nessun rapporto (Giac si compila senza sanitizer, come MicroPython) | **56/56** |
| TSan | superato (`mem_pools_tsan`) | superato |
| Relay | 15/15 | — |

Test nuovi (solo Plus): `cas_port_test` (2 397 controlli), `cas_test` (377),
`cas_reference_test` (423), `cas_flow_test` (246), `cas_reference_py` (si salta se manca
SymPy).

**Fuzzing** (almeno 300 s per harness). `fuzz_cas` sul codice finale, quattro processi:
35 053 calcoli (tre processi, 330–348 s) e 3 755 sequenze di tasti (341 s): **nessun crash,
nessun timeout, nessun risultato falso**; una corsa uguale appena prima dell'ultima
correzione (G8) ne aveva fatti 61 160 e 7 756, anch'essa pulita. Per ogni calcolo il fuzzer controlla da sé, con i
numeri, il valore, le soluzioni, le derivate e le primitive. Gli altri harness toccati, prima
delle ultime due correzioni (G7 e G8, che riguardano solo i file del CAS): `fuzz_expr` 287 599
(309 s), `fuzz_ui` 18 390 (309 s), `fuzz_workspace` 1 421 916 (329 s), `fuzz_modes`
5 341 186 (332 s), `fuzz_mainmem` 35 487 (318 s), `fuzz_typedfile` 62 640 931 (332 s),
`fuzz_memsys` 4 738 (316 s): nessun artefatto.

**Arresti**: 352 interruzioni con AC e 1 468 a un'allocazione qualsiasi nel test; fuori dal
test altre 44 100 in tre serie. Sull'**oggetto del firmware** (Cortex-M33 con qemu-arm,
`tools/cas_probe/run_arm.sh`): 184 interruzioni, 587 arresti a un'allocazione qualsiasi,
nessun calcolo successivo sbagliato; picco di memoria del motore 153 176 B su 1 MB.
Compilati per ARM Linux a 32 bit con la pila di 48 KB della scheda, `cas_test`,
`cas_reference_test` e `cas_port_test` sono verdi. Su 80 comandi, anche pesanti, il tratto più
lungo senza una domanda di arresto dura 0,66 ms sul PC.

**Simulatore**: 554 schermate della Plus: 517 identiche alla v1.32.0, **31 nuove**
(540–570, guardate una per una), 6 rifatte per un cambiamento voluto: 128, 172, 501 e 507
(la barra di scorrimento del menu, una modalità in più), 295 e 485 (la versione).

**Ritorno alla v1.32.0** (con il codice di `6629ac2` compilato per il PC): legge il record,
conserva la sezione `0x0118` senza aprirla, riscrive; la v1.33.0 ritrova il foglio identico.

## 8. Firmware e memoria

| | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **9 193 008 B** (+4 542 492) | **1 965 784 B**, come la v1.32.0 |
| Margine al budget | 4 948 022 B (budget 14 141 030 B) | 98 600 B (budget 2 064 384 B) |
| RAM statica | +9 028 B | invariata |
| Memoria del CAS | 48 KB di SRAM, 1 MB di PSRAM e 48 KB di pila, solo con la modalità aperta | — |
| Frame di stack nuovo più grande | `EvalTask::run` 752 B (senza quelli di Giac, che girano sulla pila della coroutine) | — |
| Warning | **nessuno** (compilazione da zero) | nessuno (da zero) |

**Raspberry Pi Pico 2 W**: rispetto alla build di riferimento di `6629ac2` cambiano **6
byte**: la cifra della versione in quattro stringhe e il giorno della data di compilazione
(«29» → «30»); i 6 146 simboli hanno gli stessi indirizzi. 510 schermate di tutti gli script
confrontate tra i due simulatori: diverse solo la 295 e la 483, nella cifra della versione.
