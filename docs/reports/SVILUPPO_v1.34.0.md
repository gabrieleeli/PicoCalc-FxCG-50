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
| 4, 5 | @C45@ | CA-58, CA-59, CA-60; CA-61…CA-66 (un commit solo: i test stanno nello stesso file) |
| chiusura | @CFINE@ | errori trovati dal fuzzing, documenti, cancello |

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
@ERR@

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

