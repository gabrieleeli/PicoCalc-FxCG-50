# Statistics — guida (v1.18.0, parità con il capitolo 6; DIST completato nella v1.32.0)

MENU › **2**. Sulla **Pimoroni Pico Plus 2 W** Statistics è alla **parità
completa** con il capitolo 6 del manuale fx-CG50 (il manuale descrive il
comportamento; nessun codice, grafica o testo copiato). Tabella delle voci,
decisioni e differenze: [reports/ANALISI_FONTI_v1.18.0.md](reports/ANALISI_FONTI_v1.18.0.md),
[reports/SVILUPPO_v1.18.0.md](reports/SVILUPPO_v1.18.0.md).
Sul **Raspberry Pi Pico 2 W** (congelato) Statistics resta quella della v1.16.0
(liste, 1/2-Var, 9 regressioni, grafici di base, Z/t, DIST di base).

Tasti della PicoCalc: F1–F5, **F6** = SHIFT+F1, **SHIFT** = F7, **OPTN** = F8,
**VARS** = F9, **SET UP** = F10, **AC** = Shift+Esc, EXE = Enter, EXIT = Esc.

## Editor delle liste

List 1–26 (999 elementi l'una, budget della scheda), quattro colonne visibili,
numeri di riga a sinistra, valore completo della cella in basso.

| Pagina | F1 | F2 | F3 | F4 | F5 | F6 |
|---|---|---|---|---|---|---|
| 1 | GRAPH | CALC | TEST | INTR | DIST | ▶ |
| 2 | SRT-A | SRT-D | DEL | DEL-ALL | INS | ▶ |
| 3 | ADD | JUMP | COLOR | FILE | CSV | ▶ |

- **Celle**: si digita un'espressione (stesso motore di Run-Matrix) e EXE; EXE su
  una cella piena la modifica; Backspace o DEL la cancella (le seguenti salgono).
- **SRT-A / SRT-D**: «How Many Lists?» (1–6), poi la lista base e le altre
  liste, riordinate come la base. Liste di lunghezza diversa: Dimension ERROR.
- **DEL-ALL** cancella la lista del cursore dopo la conferma (il sottonome
  resta); OPTN › DEL-ALL cancella tutte le liste.
- **INS** inserisce uno 0 sopra il cursore, **ADD** sotto.
- **JUMP**: TOP, BOTTOM, ROW (numero di riga).
- **Riga SUB** (↑ dalla prima cella): sottonome fino a 8 caratteri, usabile
  come `List "QTY"` nei calcoli; si nasconde con SET UP › Sub Name Off.
- **Testa della lista** (↑ dalla riga SUB): una **formula** genera la lista,
  per esempio `List 1*2` o `Seq(X^2,X,1,10,1)`, ed è ricalcolata quando cambiano
  le liste che cita (anche all'ingresso nella modalità). Una formula che cita
  sé stessa o un ciclo di formule: **Circular ERROR**. Modificare a mano una
  cella della lista toglie la formula (DEL sulla testa la toglie). La testa
  della lista con una formula è sottolineata.
- **COLOR**: colore dei dati della lista (Blue, Red, Magenta, Green, Cyan,
  Yellow, Black); usato anche dai grafici con Color Link OnData. Dalla v1.29.0
  un dato può avere un colore suo, quello della cella di Spreadsheet da cui
  arriva con STORE › LIST o FILE; COLOR toglie i colori dei singoli dati.
- **FILE**: List File 1–6 (l'intestazione mostra «Fn» fuori dal File 1).
- **Più valori insieme**: `{6,7,8}` in una cella riempie le celle seguenti. **SHIFT 5** (FORMAT) cambia il
  colore del dato, o di tutta la lista se il cursore è sulla testa.
- **CSV**: LOAD, poi **LIST** (dalla lista del cursore) o **FILE** (tutto il file di liste), SAVE·AS (tutte
  le liste), SET (separatore e decimale); anche da OPTN. File in `PICOCALC/CSV` sull'archivio
  scelto in SYSTEM.

## SET UP (SHIFT MENU)

Stat Wind (Auto: V-Window dai dati; Manual: la V-Window di Graph), Resid List
(None o List n: i residui di ogni regressione), Q1Q3 Type (Std: mediane delle
metà; OnData: il primo dato con frequenza cumulata almeno 1/4 e 3/4), List File, Sub Name, Angle, Display.

## Grafici (GRAPH)

GRAPH1, GRAPH2, GRAPH3 disegnano lo StatGraph scelto; **SELECT** accende e
spegne i tre grafici (DrawOn/DrawOff) e DRAW li disegna insieme; **SET** apre
le impostazioni dello StatGraph (F1–F3 per sceglierlo, F5 **DefG** lo riporta
ai valori iniziali: Scatter, List 1, List 2, Frequency 1, quadrato).

| Tipo | Voci del SET |
|---|---|
| Scatter, xyLine | XList, YList, Frequency, Mark Type (Square, Cross, Dot, Circle), Color Link (Off, X&Y, OnlyX, OnlyY), Graph Color (anche Auto) |
| NPPlot | XList, Frequency, Mark Type, Color Link (Off, On), Graph Color (quantili normali di (i − 0,5)/n) |
| Hist, Broken | XList, Frequency, Color Link (Off, X&Freq, OnlyX), Graph Color; Hist Area e Hist Border; **Start** e **Width** chiesti prima del disegno (EXE su Start passa a Width, EXE su Width disegna) |
| MedBox | XList, Frequency, colori di Box, Whisker, Outlier e Box Inside, Outliers (baffi fino ai dati entro Q1 − 1,5·IQR e Q3 + 1,5·IQR, outlier come punti) |
| N-Dist | XList, Frequency, Graph Color (curva con x̄ e σx) |
| X, Med, X², X³, X⁴, Log, Exp (ae^bx, ab^x), Power, Sin, Logistic | come Scatter: punti e curva della regressione |
| Pie | Data (al più 20 dati, fette A, B, C…), Display (%, Data, None), % Sto List (percentuali nella lista), Pie Area, Pie Border |
| Bar | Data1, Data2, Data3 (None o lista), Stick Style (Length, Horiz), Area e Border di ogni serie |

I colori delle parti possono essere Normal, Lighter o, per il bordo, Clear. «Condition ERROR»: Data3 senza
Data2, o Bar insieme a un altro tipo. «Dimension ERROR»: liste di lunghezza diversa.

Nella schermata del grafico: **CALC** (1-VAR, 2-VAR e le regressioni sulle
liste del primo grafico disegnato; DRAW sovrappone la curva), **TRACE**
(← → tra i punti, le classi, i cinque valori del box; ↑ ↓ cambia grafico),
**V-WIN** (modifica la finestra e la V-Window di Graph), **SHIFT F5 › Y-CAL** (y della curva di una
regressione per un x scritto). Il grafico di SinReg porta Angle a Rad.

## CALC

1-VAR (x̄, Σx, Σx², σx, sx, n, minX, Q1, Med, Q3, maxX, Mod, Mod:n, Mod:F),
2-VAR (x̄, Σx, Σx², σx, sx, n, ȳ, Σy, Σy², σy, sy, Σxy, minX, maxX, minY, maxY),
**REG**: X (ax+b, a+bx), Med, X², X³, X⁴ | Log, Exp (ae^bx, ab^x), Pwr, Sin,
Lgst; **SET**: 1Var XList, 1Var Freq, 2Var XList, 2Var YList, 2Var Freq.

| Regressione | Risultati | MSe |
|---|---|---|
| ax+b, a+bx, Log, Exp, Power | a, b, r, r², MSe | Σ scarti² /(n − 2) sulla scala del modello lineare (ln y per Exp e Power) |
| Med-Med | a, b (punti x1…y3 in VARS › STAT › PTS) | — |
| X², X³, X⁴ | coefficienti, R², MSe | /(n − 3), /(n − 4), /(n − 5) |
| Sin (y = a·sin(bx+c)+d, radianti) | a, b, c, d, MSe | /(n − 2) |
| Logistic (y = c/(1+a·e^(−bx))) | a, b, c, MSe | /(n − 2) |

Sin e Logistic sono calcolate a passi (stima iniziale e Levenberg–Marquardt):
la schermata «Calcolo in corso» mostra la percentuale e **AC** dà «Break».
Nel risultato: **COPY** apre l'elenco Y1–Y20 di GRAPH e scrive la formula
nella Yn scelta (Sin con il suffisso ʳ: giusta anche in Deg), **DRAW** disegna
punti e curva. Con SET UP › Resid List i residui vanno nella lista.

## TEST, INTR, DIST

Moduli con **Data** List/Variable dove la fx-CG50 lo prevede, verso
dell'ipotesi (≠ < >), **Save Res** (None o List n: i risultati in colonna),
**CALC** (F1) e **DRAW** (F6, curva della statistica con l'area del p-value: F1 mette il puntatore sulla
statistica, F2 mostra p; i valori vanno in Z, T, C o F e in P). **GphColor** sceglie il colore. C-Level tra 1 e
100 vale come percentuale. Una frequenza può essere decimale; negativa: «Out of Domain».

- **TEST**: Z (1-SMPL, 2-SMPL, 1-PROP, 2-PROP), t (1-SMPL, 2-SMPL con Pooled,
  REG), CHI (GOF con Observed, Expected, df e CNTRB; 2WAY con Observed e
  Expected in Mat A–Z, ▶MAT apre l'editor), F (2 campioni), ANOVA (How Many 1 o 2: Factor A,
  Factor B, Dependent; due vie con disegno bilanciato, DRAW = grafico
  d'interazione con TRACE; Save Res usa una lista per colonna, da List 1 a 22). L'ANOVA gira a passi (AC = Break).
- **INTR**: Z (1-SMPL, 2-SMPL, 1-PROP, 2-PROP), t (1-SMPL, 2-SMPL con Pooled).
- **DIST**: NORM (Npd, Ncd, InvN con Tail Left/Right/Central), t, CHI, F,
  BINOMIAL | POISSON, GEO, H.GEO, ognuna con PD, CD e inversa. Data Variable:
  risultato in **Ans** e grafico per le continue; Data List: un risultato per
  elemento in **ListAns** (e Save Res), con **L.List** e **U.List** per le CD (nelle
  discrete L.List può essere 0; Normal C.D mostra anche z:Low e z:Up). Inverse e liste
  a passi (AC = Break). È lo stesso nucleo della modalità **Distribution**.
  Dalla v1.32.0: **GphColor** sceglie il colore del grafico; sul grafico di una PD
  **SHIFT F5 G-SOLVE › P-CAL** chiede x, porta il puntatore sulla curva e scrive x e p
  nelle variabili X e P; con SET UP › Stat Wind **Manual** il grafico usa la V-Window
  attuale. Le inverse discrete rifanno il calcolo con l'area diminuita di un'unità
  sull'ultima cifra: se x cambia compare **WARNING!** con i due valori.

## VARS › STAT (Run-Matrix e le altre modalità)

X, Y, GRAPH (a–e, r, r², MSe, Q1, Q3, Med, Mod, H-Start, H-pitch), PTS
(x1…y3 del Med-Med), INPUT (n, x̄, sx, n1, n2, x̄1, x̄2, sx1, sx2, sp), TEST
(p, z, t, χ², F, p̂, p̂1, p̂2, df, se, r, r², righe dell'ANOVA), INTR (Left,
Right, p̂, p̂1, p̂2, df), DIST (p, xInv, x1InvN, x2InvN, zLow, zUp, tLow, tUp):
i valori dell'**ultimo calcolo**, conservati nel record (sezione `0x0101`).
x̂( e ŷ( di OPTN › STAT usano l'ultima regressione (tutti i 12 tipi; X³ e X⁴
danno le radici reali in una lista; Sin non ha x̂).

## Differenze inevitabili

Disegni e colori propri; tasti della PicoCalc; la terza pagina dell'editor
raccoglie funzioni che la fx-CG50 raggiunge con altri tasti; frequenze fino
a 100 000; Sin e Logistic con un metodo iterativo proprio (su dati mal
condizionati può trovare un altro minimo locale); ANOVA a due vie solo
bilanciata. La striscia «Stat Graph» di eActivity porta le liste e, dalla v1.36.0,
anche gli StatGraph. Dettagli in [ANALISI_FONTI §5](reports/ANALISI_FONTI_v1.18.0.md#5-differenze-inevitabili-previste).
