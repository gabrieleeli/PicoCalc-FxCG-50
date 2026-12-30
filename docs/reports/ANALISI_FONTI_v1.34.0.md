# Analisi delle fonti — v1.34.0: modalità CAS (fase B)

Scritto **prima** del codice. Continua [ANALISI_FONTI_v1.33.0.md](ANALISI_FONTI_v1.33.0.md)
(fonti, licenze, come Giac entra nel firmware: nulla cambia) e il progetto
[PROGETTO_CAS.md](PROGETTO_CAS.md). Solo **Pimoroni Pico Plus 2 W**; l'immagine del Pico 2 W
resta quella della v1.33.0 salvo la versione. La fx-CG50 non ha un CAS: nessun capitolo del
manuale, nessun testo di Casio.

## 1. Fonti e punto di partenza

| # | Fonte | Uso |
|---|---|---|
| 1 | Codice a `main` = `b017130` (v1.33.0, merge della PR #19) | punto di partenza; build di riferimento nel worktree `/home/user/ref133` |
| 2 | Giac 2.1.0 e LibTomMath 1.3.0 già in `third_party` | nessun sorgente nuovo |
| 3 | MicroPython v1.24.1 | solo per rigenerare `micropython_embed` con il modulo `cas` |
| 4 | SymPy 1.13.3 e mpmath, solo sul PC | riferimento indipendente, **non un oracolo** |
| 5 | Regole di calcolo dei libri di scuola (metodi di scomposizione, regole di derivazione e integrazione, limiti notevoli, studio del segno) | nomi dei metodi in STEPS e ordine delle voci di STUDY |

## 2. Tabella delle voci

Un test per voce. «Aperta dalla fase A» c'è solo **CA-12**, nella parte del caso generale.

| # | Voce | Che cosa si considera completo |
|---|---|---|
| CA-12 | `factor` con più lettere, caso generale | qualsiasi polinomio in più lettere a coefficienti razionali; risultato controllato con i valori e con l'aritmetica modulare |
| CA-51 | sistemi non lineari di 2 equazioni | polinomiali in x, y: tutte le coppie reali, esatte o ≈; ogni coppia sostituita nelle due equazioni; coppie estranee scartate |
| CA-52 | disequazioni irrazionali, esponenziali, logaritmiche, goniometriche | dominio compreso; le goniometriche con le famiglie `+kT` |
| CA-53 | **STEPS** | §4: scomposizioni con il nome del metodo, derivate, equazioni, disequazioni, integrali, limiti |
| CA-54 | **STUDY** | §3: dominio, simmetrie, zeri, segno, limiti, asintoti, y′, massimi e minimi, y″, flessi, grafico |
| CA-55 | matrici con lettere | somma, prodotto, potenza, `det`, `inverse`, `transpose`, `rank` (con i valori del parametro), `eigenval` |
| CA-56 | equazioni differenziali | `dsolve`: 1º ordine lineari e a variabili separabili, 2º ordine lineari a coefficienti costanti; condizioni iniziali; soluzione sostituita nell'equazione |
| CA-57 | numeri complessi | `cexpand` (a+bi), `polar` (r e^(iθ)), `nroots` (radici n-esime) |
| CA-58 | striscia CAS in eActivity | tipo 25, foglio proprio della striscia; documenti vecchi leggibili |
| CA-59 | modulo `cas` di Python | comandi come funzioni; un errore del CAS è un'eccezione |
| CA-60 | CATALOG e aiuto | ogni comando con sintassi, descrizione e un esempio che si esegue |
| CA-61 | Graph → CAS | la funzione scelta si apre nel CAS, anche per STUDY |
| CA-62 | Equation → CAS | l'equazione o il sistema si apre nel CAS, con i passaggi |
| CA-63 | CAS → Table | la funzione va in una riga Y libera e si apre Table |
| CA-64 | CAS ↔ matrici Mat A–Z | verso Run-Matrix solo matrici numeriche; matrice già usata: conferma |
| CA-65 | Conic Graphs e Geometry → CAS | l'equazione dell'oggetto scelto |
| CA-66 | Program | funzioni CAS nella libreria `fx` per C, C++, C# e Java |

Per CA-61…CA-66: EXIT torna alla modalità di partenza; nessun dato sovrascritto senza conferma;
tutto passa da `cas.hpp` (servizio `service::Cas`, il bit 31 tenuto libero apposta) ed è
dichiarato nel registro; in Examination ogni strada è bloccata, con un test ciascuna.

## 3. STUDY

`study(f)` o `study(f,x)`. Una voce **non determinata si scrive** («non determinato»), con il motivo.

| Voce | Come si calcola | Controllo |
|---|---|---|
| Dominio | `Machine::domain` | valori della funzione dentro e fuori |
| Simmetrie | f(−x) = ±f(x), periodo | identità verificata; altrimenti un punto che la smentisce |
| Intersezioni con gli assi | f(0), f(x) = 0 | sostituzione |
| Segno | f(x) > 0 | studio del segno nostro |
| Limiti | ai bordi del dominio, da ogni lato | valori vicino al punto |
| Asintoti | verticali, orizzontali, obliqui dai limiti | differenza f(x) − (mx+q) → 0 |
| y′ | derivata, punti in cui manca | derivata numerica |
| Crescenza, massimi e minimi | y′ > 0; segno di y′ ai due lati | valori vicino al punto |
| y″ | derivata seconda | derivata numerica |
| Concavità, flessi | y″ > 0; cambio di segno | idem |
| Grafico | `graph::GraphEngine` e `graph_view`, finestra scelta dai punti trovati | — |

Funzioni periodiche: lo studio vale su un periodo e i risultati portano `+kT`.

## 4. STEPS

`steps(comando)` con dentro `factor`, `diff`, `solve` (equazione o disequazione), `int`, `limit`,
oppure direttamente un'equazione. I passaggi li scrive **il nostro codice**, non Giac (che non li dà).

Regola: **un passaggio falso non esce mai**. Ogni riga porta il tipo di legame con la precedente
e un controllo indipendente dalla regola che l'ha prodotta:

| Legame | Significato | Controllo |
|---|---|---|
| = | stessa espressione | stesso valore in più punti (modulo un primo per i polinomi); per un ∫ si confrontano le derivate |
| ⇔ | stesse soluzioni | soluzioni finali tutte valide e nessuna in più; per le disequazioni stessa verità in molti punti |
| ⇒ | possono comparire soluzioni estranee | le soluzioni finali valgono; la riga **lo dice** |
| • | calcolo a parte (Δ, C.E., t = x²) | la relazione stessa è vera |

L'ultima riga è il risultato del CAS. Se una riga non passa, o non si trova una strada, si mostra
solo il risultato con «Passaggi non trovati».

| Argomento | Metodi |
|---|---|
| Scomposizioni | raccoglimento totale e parziale; differenza di quadrati, somma e differenza di cubi, quadrato e cubo di binomio, quadrato di trinomio; trinomio speciale; sostituzione (biquadratica); completamento del quadrato; Ruffini con la radice; interi in fattori primi |
| Derivate | somma, costante, prodotto, quoziente, potenza, catena, tabella delle elementari |
| Equazioni | 1º e 2º grado (Δ), fattori e annullamento del prodotto, sostituzione, fratte con C.E., irrazionali, valore assoluto, esponenziali, logaritmiche, goniometriche elementari |
| Disequazioni | 1º e 2º grado, prodotto e quoziente con lo studio dei segni |
| Integrali | linearità, tabella, sostituzione, per parti (anche ciclici), fratti semplici, potenze di seno e coseno; definito con F(b)−F(a) |
| Limiti | sostituzione diretta, raccoglimento, semplificazione, limiti notevoli, razionalizzazione, De l'Hôpital, 1^∞, lati diversi |

## 5. Decisioni

| # | Decisione | Motivo |
|---|---|---|
| F-1 | Passaggi e studio stanno in `Result::details`, testo canonico come il resto | record e file senza oggetti di Giac |
| F-2 | La sezione `0x0118` e i `.pccas` passano alla **versione 2 solo se servono** (foglio con passaggi o studi): altrimenti si scrive ancora la 1 | la v1.33.0 continua ad aprire i fogli senza passaggi |
| F-3 | F4 della prima pagina (lasciato libero nella v1.33.0) apre **STUDY e STEPS**; le funzioni nuove hanno pagine in coda | nessun tasto della v1.33.0 cambia |
| F-4 | Il grafico di STUDY ha una V-Window sua | la V-Window di Graph è un dato dell'utente |
| F-5 | Matrici = elenchi di righe (`List` di `List`); i conti li fa il nostro codice, i valori li controlla `Machine` | la forma canonica riordina i fattori: con le matrici sarebbe sbagliato |
| F-6 | Striscia di eActivity: maschera a 64 bit in `decodeParts` sulla sola Plus | 25 modalità non stanno in 24 bit; il formato dei documenti non cambia |
| F-7 | Un motore solo: chi lo usa fuori dalla modalità (Python, Program) lo apre per la chiamata e lo richiude | la memoria torna tutta; se il CAS è bloccato (esame) la chiamata è un errore |
| F-8 | «Risultato estraneo» e «serve una condizione» si scrivono **nella riga** del passaggio | regola della richiesta |
