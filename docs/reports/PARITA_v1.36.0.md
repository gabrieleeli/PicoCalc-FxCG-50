# Parità con la guida fx-CG50, versione 3.60 — v1.36.0

Fonte: *fx-CG50 Software User's Guide*, versione **3.60** in inglese (678 pagine, SHA-256
`c0746892…c70e5e`), letta solo come descrizione del comportamento: nessun testo, grafica o PDF nel
repository. La guida **3.00** in italiano era la fonte delle versioni fino alla v1.31.0; Statistics fu
scritta senza nessuna delle due.

Ogni riga: voce, pagina, stato nella v1.35.0, che cosa cambia nella v1.36.0. Le voci che erano già
presenti e uguali sono raccolte per gruppo. Test: `tests/parity_v1360_test.cpp` (stesso
identificativo), salvo dove è scritto un altro nome. Tutto solo sulla Pimoroni Pico Plus 2 W, salvo le
righe con «due schede» (errori veri del motore comune).

## Capitolo 2 — Run-Matrix

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C2-01 | r∠θ si calcola prima di × e ÷ (`2∠30×3∠45 = 6∠75`) | 2-3, 2-37 | diversa: errore | corretta, due schede |
| C2-02 | nei modi a+bi e r∠θ la radice di indice n di un negativo è quella principale | 2-36 | diversa: `³ˣ√(−8) = −2` | corretta, due schede |
| C2-03 | Complex Mode Real con `i` nell'espressione: conto complesso, risultato a+bi; `ln 2i + ln(−2)` resta Non-Real ERROR | 2-35 | mancante: Non-Real ERROR | aggiunta, due schede |
| C2-04 | `10 nPr 4`, `10 nCr 4` tra i due numeri | 2-3, 2-22 | mancante: solo `nCr(10,4)` | aggiunta, due schede |
| C2-05 | Input/Output Line: `2^3^2 = 64`; Math: 512 | 2-16 | diversa: 512 sempre | corretta in Run-Matrix, due schede |
| C2-06 | Σ e Π con l'ultimo termine prima del primo: errore | 2-34 | diversa: 0 (Π: 1) | corretta, due schede |
| C2-07 | 0^0: Math ERROR | α-15 | diversa: 1 | corretta, due schede |
| C2-08 | ˣ√y con un indice qualsiasi diverso da 0 | α-15 | diversa: solo interi da 2 a 99 | corretta, due schede |
| C2-10 | AC ferma d/dx, d²/dx², ∫, Σ, Solve, FMin, FMax | 2-27…2-35 | mancante: calcolatrice bloccata | aggiunta, due schede (R-03) |
| C2-09 | aritmetica, frazioni, √ e π, Fix, Sci, Norm, Eng, ENG, funzioni, random, Pol, Rec, GCD, LCM, MOD, logica, ▶Simp, SolveN, basi, Mat, Vct, conversioni | 2-1…2-66 | presente | esempi della guida in prova |

**Più larghi della calcolatrice** (restano): sin, cos e tan oltre 9×10⁹ gradi, dove la fx-CG50 dà
Math ERROR (α-14); Σ e ∫ annidate, che la guida vieta (2-29…2-35).

## Capitolo 6 — Statistics

| # | Voce | Pagina | v1.35.0 | v1.36.0 |
|---|---|---|---|---|
| C6-01 | Q1Q3 Type OnData: il primo dato con frequenza cumulata ≥ 1/4 e ≥ 3/4 | 6-14 | diversa: a 1/4 esatto la media di due dati | corretta (`statistics_test`) |
| C6-02 | frequenze decimali, con la regola di Std per Q1, Med e Q3 | 6-13 | mancante: Argument ERROR | aggiunta (`statistics_test`) |
| C6-04 | Color Link per tipo: X&Y, OnlyX, OnlyY; On; X&Freq, OnlyX | 6-3, 6-4 | diversa: solo Scatter e xyLine, con altre voci | corretta |
| C6-05 | Graph Color Auto; «Link» con Color Link acceso | 6-5 | mancante | aggiunta |
| C6-06 | colori delle parti: Pie Area, Pie Border; Hist Area, Hist Border; Box, Whisker, Outlier Color, Box Inside; Area e Border di Data1–Data3; Normal e Lighter | 6-5…6-7 | mancante | aggiunta, anche in Spreadsheet |
| C6-07 | bordo Clear | 6-5 | mancante | aggiunta |
| C6-08 | Condition ERROR (Data3 senza Data2, Bar con un altro tipo), Dimension ERROR | 6-10 | mancante | aggiunta |
| C6-09 | Pie: al massimo 20 dati, fette A, B, C… | 6-8 | mancante | aggiunta |
| C6-10 | Y-CAL sul grafico di una regressione (SHIFT F5) | 6-26 | mancante | aggiunta |
| C6-11 | il grafico di SinReg porta Angle a Rad | 6-20 | mancante | aggiunta |
| C6-12 | grafico di un test: F1 statistica con il puntatore (due punti con due code), F2 p; valori in Z, T, C o F e in P | 6-34, 6-37, 6-40, 6-43 | mancante | aggiunta |
| C6-13 | GphColor nei test | 6-34 | mancante | aggiunta |
| C6-14 | ANOVA: Save Res con una lista per colonna, da List 1 a 22 | 6-43 | diversa: tutto in una lista | corretta |
| C6-15 | grafico d'interazione: TRACE, valori in A e M | 6-45 | mancante | aggiunta |
| C6-16 | C-Level tra 1 e 100 = percentuale | 6-48 | mancante: Argument ERROR | aggiunta |
| C6-17 | frequenza negativa: Out of Domain | 6-2 | diversa: Argument ERROR | corretta |
| C6-18 | ▶MAT nel test χ² a due vie | 6-42 | mancante | aggiunta |
| C6-19 | i colori nuovi si salvano: sezione `0x0101` v2 e `.pcsheet` v3 **solo se usati**, così le versioni vecchie leggono il resto | — | — | formato |
| C6-20 | StdDev_σ( e Variance_σ²( in Run-Matrix; nomi StdDev( e Variance( | 6-31 | mancante; nomi S-Dev( e Var( | aggiunta |
| C8-T | comandi TEST in Run-Matrix (OneSampleZTest … TwoWayANOVA): List Ans, Mat Ans, VARS | 6-32, 8-46…8-49 | mancante | aggiunta: OPTN › STAT › TEST, CATALOG |
| — | StatGraph, 20 tipi, SELECT, 1-VAR, 2-VAR, 12 regressioni, residui, COPY, x̂, ŷ, P( Q( R( t(, test, intervalli | 6-1…6-50 | presente | — |
| — | DIST | 6-50…6-65 | presente (v1.32.0) | — |
