# Distribution — guida (v1.32.0, parità con il capitolo 18)

MENU › **O**. Solo **Pimoroni Pico Plus 2 W**, stato **Available**. Calcola e
disegna otto distribuzioni di probabilità: Binomial, Normal, Poisson, Geometric,
Hypergeometric, Student-t, χ² e F. Descrizione del comportamento presa dalla guida
fx-CG50 3.60; nessun codice, grafica o testo copiato. Tabella delle voci:
[reports/ANALISI_FONTI_v1.32.0.md](reports/ANALISI_FONTI_v1.32.0.md); rapporto:
[reports/SVILUPPO_v1.32.0.md](reports/SVILUPPO_v1.32.0.md).

Tasti della PicoCalc: F1–F5, **F6** = SHIFT+F1, **SHIFT** = F7, **OPTN** = F8,
**SET UP** = F10, **AC** = Shift+Esc, EXE = Enter, EXIT = Esc.

Le voci segnate **(estensione)** non ci sono sulla fx-CG50.

## In breve

1. Scegli la distribuzione con ↑ ↓ e premi EXE.
2. Sulla riga **Tail** premi F1–F4 per dire quale probabilità vuoi.
3. Scrivi ogni valore seguito da EXE; su **Execute** premi EXE.
4. Sul grafico scrivi un altro numero: cambia il valore evidenziato e tutto si
   ricalcola. Con ◀ ▶ evidenzi la probabilità: scrivila e ottieni x.

Esempio: Normal, F1, x 36, σ 2, μ 35 dà P(X≤36)=0.6914. Scrivendo 37.5 si ha
0.8943; poi ▶, 0.8, EXE dà x = 36.683.

## Tail

| Tasto | Forma | Valori |
|---|---|---|
| F1 | P(X≤x) | x |
| F2 | P(Lower≤X≤Upper) | Lower, Upper |
| F3 | P(X≥x) | x |
| F4 | P(X=x), solo discrete | x |

I valori restano memorizzati per ogni distribuzione. Per un estremo infinito si
scrive 9.99E99 (o −9.99E99). F6 **DETAIL** spiega i parametri mostrati.

| Distribuzione | Parametri |
|---|---|
| Binomial | Numtrial (intero ≥ 0), p (0 ≤ p ≤ 1) |
| Normal | σ > 0, μ |
| Poisson | λ > 0 |
| Geometric | p (0 < p ≤ 1); x parte da 1 |
| Hypergeometric | n, M, N interi con n ≤ N e M ≤ N |
| Student-t | df > 0, anche non intero |
| χ² | df intero positivo |
| F | n:df, d:df interi positivi |

## Schermata del grafico

In alto la formula e i parametri; sotto la curva con l'area, o le barre: piene e
colorate dentro l'intervallo, tratteggiate fuori.

| Tasto | Che cosa fa |
|---|---|
| cifre | «Enter Value» sul valore evidenziato; EXE ricalcola, EXIT annulla |
| ◀ ▶ | evidenzia x (o Lower, Upper) e p |
| ↓ ↑ | passa ai parametri e torna alla formula **(estensione)** |
| OPTN | F1 EDIT o VIEW (valore intero), F2–F5 cambia Tail, ▶ PICTURE, FadeI/O, BGV-WIN |
| F1 LIMIT | sposta il limite con ◀ ▶; ↑ ↓ cambia limite, EXE conferma, EXIT annulla **(estensione)** |
| F5 TABLE | tabella dei valori **(estensione)** |
| F6 (o SHIFT F6) G⇔T | grafico ⇔ parametri |
| SHIFT F3 V-WIN | finestra del grafico, in sola lettura |
| SHIFT 5 FORMAT | colore della distribuzione (anche dalle altre due schermate) |

- **Calcolo inverso**: si scrive p. C'è con X≤ e X≥, e con ≤X≤ solo per la Normale
  (intervallo simmetrico intorno a μ). Negli altri casi p si può solo guardare
  (VIEW).
- Nelle discrete l'inversa dà un intero: il più piccolo x con P(X≤x) ≥ p, o il più
  grande con P(X≥x) ≥ p. La formula mostra poi la probabilità **vera** di quell'x:
  Binomial 5, 0.5 con p 0.8 dà x = 3 e 0.8125.
- I valori della formula hanno sei caratteri e sono **troncati**, come sulla
  fx-CG50: 0.96875 si legge 0.9687. OPTN F1 mostra il valore intero.
- Mentre scrivi, formula e grafico mostrano già il risultato **(estensione)**; il
  valore cambia davvero solo con EXE.
- p (o x dopo un'inversa) va in **Ans** **(estensione)**.

## Limiti del grafico

Come sulla fx-CG50 il grafico non si apre con: Numtrial ≥ 100 000; p di Binomial
fino a 0.00001 o da 0.99999 (0 e 1 vanno bene); σ ≥ 1E10 o μ fuori da ±1E10;
λ ≥ 1 000; p di Geometric ≤ 0.00001 o da 0.99999 a 1 escluso; n ≥ 201, M o N ≥
100 000; df di χ² ≥ 1E16; df di F ≥ 2 000 001. Un messaggio dice quale limite. Le
funzioni di F6 PD/CD calcolano anche oltre.

## Tabella dei valori (estensione)

x, P(X=x) (o la densità f(x)), P(X≤x), P(X≥x): fino a 999 righe.
**F1 SET** sceglie Start, End e Step; **F2 STORE** copia la colonna evidenziata in
una lista, o le quattro colonne in quattro liste di seguito. In basso il valore
intero della cella. AC o EXIT fermano il calcolo e tornano al grafico.

## SET UP e immagini

SET UP: Angle, Grid (On, Off, Line), Axes (On, Off, Scale), Label, **Background**
(F1 None, F2 PICT n, F3 OPEN), Display. Grid, Axes e Label sono propri di
Distribution; lo sfondo e il suo Fade sono quelli di Graph. Alla scelta di uno
sfondo si può usare la sua V-Window (F1 Yes) invece di quella automatica.

OPTN ▶ **PICTURE** salva e richiama immagini `.pcpict` (Pict 1–20 o un nome),
**FadeI/O** schiarisce lo sfondo a passi del 5 %, **BGV-WIN** scrive la finestra
attuale nel file dello sfondo. SHIFT F4 toglie l'immagine richiamata. Durante
Examination queste voci sono bloccate, perché usano la microSD.

## Le 24 funzioni: F6 PD/CD (estensione)

Dalla schermata di scelta, F6 apre l'elenco di densità, cumulate e inverse che la
fx-CG50 tiene in Statistics › DIST: Data Variable o List, Tail di Inverse Normal,
L.List e U.List (nelle discrete L.List può essere 0), **Save Res**, risultato in
**Ans** o **ListAns**, DRAW per le continue. Le inverse discrete ripetono il calcolo
con l'area diminuita di un'unità sull'ultima cifra: se x cambia compare WARNING!
con i due valori.

## eActivity, memoria, precisione

- Striscia **Distribution** di eActivity (estensione): si riapre sulla schermata
  lasciata.
- MEMORY, Link e disco USB: voce **DIST** (fino alla v1.31.0 `DISTRIB`; i file
  vecchi si leggono). Lo stato è nella sezione `0x0117` versione 2.
- Il motore è comune a Statistics, Run-Matrix, Spreadsheet e Program: errore
  relativo sotto 1E−11 sui riferimenti di mpmath, anche nelle code minuscole
  (P(X≥10) della normale standard = 7.62E−24) e con milioni di gradi di libertà.

## Differenze dalla fx-CG50

Schermo 320 × 320: le otto distribuzioni si vedono insieme e la finestra
automatica ha una regola propria. Icone e retino disegnati da noi, immagini
`.pcpict` al posto di `g3p`, tasti della PicoCalc, calcoli in `double`. Le scelte
non verificabili senza una fx-CG50 sono le voci V1–V11 dell'analisi.
