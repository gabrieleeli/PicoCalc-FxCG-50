# Sviluppo della v1.34.0 — CAS, fase B (Available)

Solo **Pimoroni Pico Plus 2 W**: la modalità **CAS** (MENU › P) passa da Base ad **Available**
con lo studio di funzione, i passaggi, i comandi rimasti e i collegamenti con le altre
modalità. Il **Raspberry Pi Pico 2 W** resta identico alla v1.33.0 salvo la versione.

Voci e decisioni: [ANALISI_FONTI_v1.34.0.md](ANALISI_FONTI_v1.34.0.md) (CA-12, CA-51…CA-66,
F-1…F-8); guida: [CAS.md](../CAS.md); fase A: [SVILUPPO_v1.33.0.md](SVILUPPO_v1.33.0.md).
**Nessuna prova su hardware**: procedura
[HARDWARE_TEST_v1.34.0.md](../HARDWARE_TEST_v1.34.0.md) (HW-626…HW-650).

> **I tempi sulla scheda non sono misurati**, né quelli della fase A (HW-607) né quelli di
> STUDY e STEPS (HW-626…HW-628).

## 1. Punti

Branch `claude/optimistic-thompson-f7kczy`, base `main` = `b017130` (v1.33.0, PR #19).

| Punto | Commit | Contenuto |
|---|---|---|
| — | `67fbd0e` | analisi e tabella delle voci, prima del codice |
| 1 | `8ce941b` | STUDY (CA-54) con il grafico del motore di Graph |
| 2 | `80fbfca` | STEPS (CA-53) |
| 3 | `a77a10c` | CA-12, CA-51, CA-52, CA-55, CA-56, CA-57 |
| 4, 5 | `febbce8` | CA-58, CA-59, CA-60; CA-61…CA-66 (un commit solo: i test stanno nello stesso file) |
| chiusura | da `dc7127a` | errori trovati dal fuzzing, documenti, cancello |

## 2. Copertura

| Voce | Esito | Prova |
|---|---|---|
| CA-12 | fatta: polinomi in più lettere a coefficienti razionali | `cas_b_test`, `cas_steps_test` |
| CA-51 | fatta: due equazioni polinomiali in x, y, coppie reali esatte o ≈ | `cas_b_test`, `fuzz_cas` |
| CA-52 | fatta: irrazionali, esponenziali, logaritmiche, goniometriche | `cas_b_test`, `cas_steps_test` |
| CA-53 | fatta: **271 esercizi con passaggi**, di cui **62 scomposizioni** (richiesti 200 e 50) | `cas_steps_test` |
| CA-54 | fatta: **59 studi** con le voci attese (richiesti 40) | `cas_study_test`, `cas_flow_b_test` |
| CA-55 | fatta | `cas_b_test`, `fuzz_cas` |
| CA-56 | fatta: 1º ordine lineari e a variabili separabili, 2º ordine lineari a coefficienti costanti | `cas_b_test` |
| CA-57 | fatta | `cas_b_test`, `fuzz_cas` |
| CA-58 | fatta; un documento e un record scritti con i sorgenti della v1.33.0 si leggono uguali | `cas_flow_b_test`, `eactivity_test` |
| CA-59 | fatta | `cas_flow_b_test` |
| CA-60 | fatta: 37 comandi, ognuno con un esempio che dà il risultato scritto | `cas_b_test`, `cas_flow_b_test` |
| CA-61…CA-65 | fatte, con EXIT che torna alla modalità di partenza | `cas_flow_b_test` |
| CA-66 | fatta: C, C++, C#, Java | `cas_flow_b_test` |
| Examination | menu, `open`, Graph (due voci), Equation (due voci), Conic Graphs, Geometry, `openCas`, `returnTo`, striscia, Python, quattro linguaggi di Program, nucleo: tutte bloccate | `cas_flow_b_test` |

CA-63 e CA-64 partono dal CAS: in Examination non si apre, quindi non c'è una strada in più.

Il controllo di passaggi e studi nei test **non** usa quello del firmware:
`tests/cas_steps_judge.hpp` e `tests/cas_study_audit.hpp` sono scritti a parte e lavorano con
derivate, limiti e integrali numerici; li usa anche il fuzzer.

## 3. Che cosa cambia

| Modulo | Che cosa fa | Dove |
|---|---|---|
| STUDY | voci dai calcoli già controllati, grafico con finestra propria | `src/cas_study.cpp`, `src/apps/cas_detail.cpp` |
| STEPS | regole nostre, un controllo per riga | `src/cas_steps*.cpp` |
| Comandi | matrici, sistemi non lineari, equazioni differenziali, complessi | `src/cas_matrix.cpp`, `src/cas_more.cpp`, `src/cas_solve.cpp` |
| CATALOG | una tabella sola per aiuto, esempi e test | `src/cas_help.cpp` |
| Collegamenti | dal testo della calcolatrice a quello del CAS con confronto dei valori; matrici | `src/cas_link.cpp`, `Context::openCas`, `returnTo` |
| eActivity | striscia 25; `decodeParts` fino a 56 modalità sulla Plus | `src/eactivity.cpp`, `src/workspace.cpp` |
| Python, Program | `_cas` e `cas.py`; `fx_cas`, `fx::cas`, `Fx.Cas`, `Fx.cas` | `third_party/micropython/usermod/picocalc/modcas.c`, `src/python_port.cpp`, `src/program_fx.cpp` |
| Record e file | versione 2 di `0x0118` e `.pccas` solo se servono | `src/cas_state.cpp` |
| Registro | servizio `Cas` (bit 31), collegamenti dichiarati | `src/app_registry.cpp` |

## 4. Decisioni prese durante lo sviluppo

| Decisione | Motivo |
|---|---|
| Un passaggio che non passa il controllo butta via **tutti** i passaggi | meglio nessuna spiegazione che una falsa |
| Il blocco di Examination sta nel nucleo (`cas::allowed`), oltre che nell'apertura delle modalità | una strada nuova non lo può dimenticare |
| Una funzione arriva nel CAS solo se ha gli **stessi valori** della calcolatrice in 8 punti; le memorie A–Z diventano il loro valore e l'avviso lo scrive | `1/2G` e gli angoli si leggono in modi diversi |
| GRAPH, TABLE e ▶MAT non partono da una striscia | scriverebbero fuori dal documento |
| X1…X6 di Equation diventano x, y, z, t, u, v | nomi di una lettera nel CAS |
| f(x) di Geometry è in radianti: se il SET UP dice gradi e il valore cambia, non si apre | aprirebbe un'altra funzione |

## 5. Errori trovati

| # | Dove | Errore | Correzione | Test |
|---|---|---|---|---|
| E1 | `cas_solve` (**fase A**) | `solve((x²−1)/(x−1)=2)` dava x≈0.9999999963, un punto escluso; anche il riferimento lo accettava | le discontinuità eliminabili si scartano; riferimento corretto (1 caso su 423) | `cas_test`, `cas_reference_test` |
| E2 | `cas_study` | agli estremi di √(4−x²) i double non decidono se f esiste | segni esatti | `cas_study_test` |
| E3 | `cas_study` | periodo di tan dimezzato; limite di xˣ a −∞ fuori dal dominio | corretti | `cas_study_test` |
| E4 | `cas_study` | x^(3−3x) dichiarava dominio x>0 e intersezione y=0 | l'intersezione guarda il dominio dichiarato | `cas_study_test` |
| E5 | `cas_detail` | riferimento a un albero temporaneo: crash | copia | schermate, ASan |
| E6 | `cas_convert` | «(a o b) o c» con parentesi inutili | uniti | schermate |
| E7 | `cas_steps_factor` | `__int128` non esiste sull'ARM a 32 bit: il firmware non compilava | 64 bit con il controllo dell'overflow | build della Plus |
| E8 | giudice dei test | con e^x per x→∞ il giudice usciva dai double e dava per falso un passaggio vero | tiene l'ultimo valore finito; due limiti infiniti dello stesso segno sono uguali | trovato da `fuzz_cas`; due casi in `cas_steps_test`, sette in `fuzz_cas_judge_*` |
| E9 | Conic Graphs, Geometry → CAS | la modalità usava la propria schermata dopo che l'apertura del CAS l'aveva liberata | il CAS si apre quando il tasto è finito (`Context::openPendingCas`), per tutte le modalità | `cas_flow_b_test` con ASan |

## 6. Che cosa non è verificato e che cosa non fa

- Nulla è stato provato su una PicoCalc: tempi, leggibilità, prontezza di AC.
- I controlli sono numerici: riducono molto il rischio di una riga falsa, non sono una
  dimostrazione.
- **STEPS** copre `factor`, `diff`, `int`, `limit`, `solve` e i `system` lineari. Per un
  sistema non lineare o un'equazione che non segue una strada scolastica mostra il risultato
  e «passaggi non trovati»; `dsolve` e le matrici non hanno passaggi e lo dice.
- **STUDY** di funzioni che mescolano periodiche e non periodiche (`sin(x)/x`, `tan(x)³/(x²+1)`)
  lascia molte voci «non determinato».
- `dsolve` non fa le equazioni omogenee, di Bernoulli, esatte, né i coefficienti variabili del
  2º ordine; i sistemi non lineari sono di due equazioni.

## 7. Test, fuzzing, simulatore

| Prova | Pico Plus 2 W | Pico 2 W |
|---|---|---|
| CTest | **127/127** | **56/56** |
| ASan + UBSan | **127/127**, nessun rapporto | **56/56** |
| TSan | superato (`mem_pools_tsan`) | superato |
| Relay | 15/15 | — |

Test nuovi (solo Plus): `cas_study_test` (65 controlli), `cas_steps_test` (278), `cas_b_test`
(251), `cas_flow_b_test` (725). `tools/cas_reference.py --check`: 423 esercizi, file uguale.
`third_party/giac/update.sh --check`: originali più `fxai.patch`; Giac non è cambiato.

Un test della fase A è cambiato perché è cambiata la funzione: CA-41 si aspettava che un
sistema non lineare fosse rifiutato, ora controlla la soluzione. `cas_flow_test` aspetta STUDY
su F4 e `eactivity_test` una striscia in più. Nessun test tolto.

**Fuzzing** (almeno 300 s per corsa, ASan e UBSan, corse in parallelo). `fuzz_cas` ora inventa
esercizi di scuola con i passaggi, studi di funzione, matrici, sistemi, numeri complessi e testi
per i collegamenti, e li fa controllare dai giudici dei test. **Codice finale, quattro corse
(330–346 s): 12 720 prove, nessun artefatto**; circa 79 000 in tutto, contando le corse di prova.
Per strada ha dato nove segnalazioni: tutte falsi allarmi dei giudici (limiti infiniti, limiti che
convergono come 1/ln x, un polo preso per uno zero), corretti; sette sono in
`tests/fixtures/fuzz/fuzz_cas_judge_*`. **Nessun risultato o passaggio falso del CAS, nessun
crash, nessun timeout.**

Gli altri harness toccati, senza artefatti: `fuzz_ui` 16 138 (312 s), `fuzz_conic` 2 054 358
(308 s), `fuzz_geometry` 58 478 (304 s), `fuzz_equation` 411 875 (321 s), `fuzz_eactivity` 725
(302 s, tasti) e 3 859 385 (304 s, solo documenti), `fuzz_mainmem` 41 093 (317 s), `fuzz_memsys` 5 321
(307 s), `fuzz_python` 1 002 899 (309 s), `fuzz_program` 1 049 262 (309 s), `fuzz_c` 416 579
(308 s), `fuzz_cpp` 362 676 (310 s), `fuzz_cs` 494 513 (310 s), `fuzz_java` 454 500 (308 s),
`fuzz_dual` 15 925 (318 s); prima dell'ultima correzione, che riguarda solo l'apertura delle
modalità: `fuzz_expr` 322 386 (314 s), `fuzz_workspace` 869 541 (306 s), `fuzz_modes` 2 827 236
(308 s), `fuzz_typedfile` 31 438 753 (311 s).

**Pila da 48 KB**: 367 comandi (tutti gli studi, i passaggi e gli esempi del CATALOG) compilati
per ARM Linux a 32 bit con qemu-arm: al massimo **17 828 B** su 49 152
(`study((x^3-1)/x^2)`); `cas_steps_test`, `cas_study_test`, `cas_b_test`, `cas_test`,
`cas_reference_test` e `cas_port_test` danno gli stessi risultati. Chi chiama il CAS da Python o
Program usa al più 1 992 B della propria pila (margine di Python: 4 096 B).
`tools/cas_probe/run_arm.sh` sull'oggetto del firmware: 184 interruzioni, 587 arresti a
un'allocazione qualsiasi, nessun calcolo successivo sbagliato.

**Simulatore**: 587 schermate della Plus: 526 identiche alla v1.33.0, **33 nuove** (571–603,
guardate una per una), 28 rifatte per un cambiamento voluto: 23 del CAS fra la 541 e la 570 (F4
STUDY, le pagine dei tasti, `dsolve` nel menu), 115 (una striscia in più), 177 (→ CAS in Edit),
237 (le funzioni CAS di Program), 295 e 485 (la versione). `cas_v133.txt` ha due F6 in più per
la quarta pagina.

**Ritorno alla v1.33.0** (con il codice di `b017130` compilato per il PC): un foglio senza
passaggi si legge (3 righe su 3); con uno studio la v1.33.0 parte dal foglio vuoto, conserva la
sezione e la riscrive; in tutti e due i casi la v1.34.0 ritrova il foglio identico.

## 8. Firmware e memoria

| | Pimoroni Pico Plus 2 W | Raspberry Pi Pico 2 W |
|---|---|---|
| Immagine | **9 788 304 B** (+595 296) | **1 965 784 B**, come la v1.33.0 |
| Margine al budget | 4 352 726 B (budget 14 141 030 B) | 98 600 B (budget 2 064 384 B) |
| RAM statica | +60 B | invariata |
| Memoria del CAS | invariata: 48 KB di SRAM, 1 MB di PSRAM, 48 KB di pila, solo mentre serve | — |
| Frame di stack nuovo più grande | `cas::EvalTask::run` 1 080 B | — |
| Warning | **nessuno** (compilazione da zero) | nessuno (da zero) |

**Raspberry Pi Pico 2 W**: rispetto alla build di `b017130` cambiano **4 byte**, la cifra della
versione in quattro stringhe; i 6 146 simboli hanno gli stessi indirizzi. 541 schermate di tutti
gli script confrontate tra i due simulatori: diverse solo la 295 e la 483, nella cifra della
versione.
