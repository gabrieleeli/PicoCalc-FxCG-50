# Recursion — guida completa (v1.24.0)

Solo **Pimoroni Pico Plus 2 W**. MENU › **8**. Stato **Available** dalla
v1.24.0: parità con le sezioni 5-45…5-49 del manuale fx-CG50 (v3.60), più il
giudizio di convergenza della ragnatela (estensione, §7). Il manuale è usato
solo come descrizione del comportamento: nessun testo, codice o grafica Casio.
Analisi delle voci RC-01…RC-39:
[reports/ANALISI_FONTI_v1.24.0.md](reports/ANALISI_FONTI_v1.24.0.md) §5;
sviluppo: [reports/SVILUPPO_v1.24.0.md](reports/SVILUPPO_v1.24.0.md).

> ⚠️ Nessuna voce è provata su hardware: procedura
> [HARDWARE_TEST_v1.24.0.md](HARDWARE_TEST_v1.24.0.md) (HW-392 e seguenti).

## 1. Le formule

![Elenco delle formule](screenshots/297_recursion_list.png)

Fino a **tre successioni** an, bn, cn, tutte dello stesso tipo. **F3 TYPE**
sceglie il tipo; ogni tipo tiene le sue tre formule (cambiare tipo non le
cancella):

| Tipo (F3 TYPE) | Forma | Termini usabili nella formula |
|---|---|---|
| F1 **an** | an = f(n) (termine generale) | solo n |
| F2 **an+1** | an+1 = f(n, an, bn, cn) | n, an, bn, cn |
| F3 **an+2** | an+2 = f(n, an, an+1, bn, bn+1, cn, cn+1) | n, an, an+1, bn, bn+1, cn, cn+1 |

- ↑↓ scelgono la riga; **EXE** (o un carattere qualsiasi) apre la formula
  nell'editor naturale; EXE conferma, EXIT annulla.
- **F4 n.an··** inserisce i termini del tipo: an → `n`; an+1 → `n an bn cn`;
  an+2 → `n an an+1 bn bn+1` e, con ▶, `cn cn+1`. Il menu compare anche
  mentre si scrive.
- Un termine che il tipo non ammette (per esempio an+1 dentro an+1 = f(…)) dà
  **Syntax ERROR** e la formula resta quella di prima; oltre 255 caratteri
  **Memory ERROR**.
- **F1 SEL+S**: F1 **SELECT** seleziona o toglie la successione (il segno
  «=» evidenziato, come in Graph, vuol dire selezionata: tabella e grafici
  usano solo quelle), F2 **STYLE** (Normal, Thick, Broken, Dot, Thin), F3
  **COLOR** (i 7 colori di Graph).
- **F2 DELETE** cancella la formula della riga, con conferma (F1 Sì, F6 No).
- **SHIFT F3 V-WIN**: la V-Window condivisa con Graph.
- **OPTN**: FILE (OPEN, SAVE·AS) dei file `.pcrecur` (§9).

![TYPE](screenshots/298_recursion_type_menu.png) ![STYLE](screenshots/299_recursion_style_popup.png)

## 2. SET: intervallo e termini iniziali

![SET](screenshots/300_recursion_set.png)

**F5 SET** apre la tabella delle impostazioni:

- **Start** ed **End**: interi, 0 ≤ Start < End ≤ 999 (Range ERROR
  altrimenti; il limite 999 è del progetto);
- **F1 a0 / F2 a1**: l'origine dei termini (n parte da 0 o da 1); con a1,
  Start deve essere almeno 1;
- i **termini iniziali** del tipo: an+1 → a0 b0 c0 (a1 b1 c1 con l'origine
  a1); an+2 → a0 a1 b0 b1 c0 c1 (a1 a2 b1 b2 c1 c2); an = f(n) non ne ha;
- **anStr bnStr cnStr**: il punto di partenza della ragnatela (§5);
- EXE passa al campo dopo; **F6 OK** controlla e salva.

![SET con l'origine a1](screenshots/316_recursion_set_a1.png)

## 3. SET UP

![SET UP](screenshots/301_recursion_setup.png)

SHIFT MENU (SET UP) dentro Recursion:

| Voce | Valori | Effetto |
|---|---|---|
| ΣDisplay | On / Off | colonne Σan Σbn Σcn nella tabella; menu an / Σan in GPH-CON, GPH-PLT e PHASE |
| Dual Screen | T+G / Off | grafico e tabella insieme (§6) |
| Draw Type | Connect / Plot | lo stesso di Graph: PHASE e y = f(x) della ragnatela con le linee o con i punti |

## 4. TABLE

![Tabella con le somme](screenshots/302_recursion_table_sigma.png)

**F6 TABLE** calcola le righe da n = Start a End per le successioni
selezionate, **a passi** (la calcolatrice resta reattiva; 1 000 righe in
pochi passi). **AC** interrompe: «Break: calcolo interrotto», con le righe
già calcolate sullo schermo (ma la tabella non viene memorizzata).

- Il cursore si muove sulle celle (↑↓←→, HOME/END, PGUP/PGDN); il valore
  intero della cella è in basso («an(3)=1.68»).
- Colonne: n, an, bn, cn (selezionate) e, con ΣDisplay On, Σan Σbn Σcn
  (somma da Start fino alla riga).
- **F1 FORMULA** torna alle formule; **F2 DEL** cancella la tabella (con
  conferma: anche VARS › RECURSION › Result la perde).
- **F3 PHASE**, **F4 WEB-GPH**, **F5 GPH-CON**, **F6 GPH-PLT**: i grafici.
- SHIFT F3 V-WIN, SHIFT F6 G⇔T (al grafico già disegnato).

Errori: «Math ERROR: … (n=N)» con il termine dove il calcolo si è fermato;
un termine oltre 1E100 dà «Math ERROR: termine oltre 1E100 (n=N)».

![an = 3n−1](screenshots/313_recursion_an_list.png) ![Tabella di an = f(n)](screenshots/314_recursion_an_table.png)
![an+2 = an+1 + an](screenshots/315_recursion_an2_list.png)

## 5. Grafici

| Tasto della tabella | Grafico |
|---|---|
| F5 **GPH-CON** | n sull'asse X, i termini su Y, uniti da linee con lo stile e il colore di ogni successione; con ΣDisplay On il menu F1 an / F6 Σan |
| F6 **GPH-PLT** | come GPH-CON, con i soli punti |
| F3 **PHASE** | due successioni: la prima (in ordine alfabetico) su X, l'altra su Y, con il colore della prima; tre successioni: F1 a•b, F2 b•c, F3 a•c; con ΣDisplay On anche le somme (F6 Σan con due, F4–F6 Σa•b Σb•c Σa•c con tre) |
| F4 **WEB-GPH** | la ragnatela (§5.1) |

Nel grafico: **F1 TRACE** (←→ sui punti n, ↑↓ cambia successione, coordinate
in basso; sulla fase X e Y della coppia), **F2 ZOOM** (BOX, FACTOR, IN, OUT,
AUTO, ORIG; anche i tasti + e −), **F3 V-WIN**, **F4 SKETCH** (Cls, Plot,
Line, Vert, Hztl: sovrapposti, ridisegnati dopo zoom e spostamenti, mai
salvati), **F6 G⇔T** alla tabella. Le frecce senza TRACE spostano la
finestra. **EXIT** torna alla tabella. Non c'è G-Solve, come nel manuale
(5-47): SHIFT F5 non fa nulla.

![GPH-CON](screenshots/303_recursion_gph_con.png) ![TRACE](screenshots/304_recursion_trace.png)
![PHASE](screenshots/305_recursion_phase.png)
![ZOOM BOX](screenshots/309_recursion_zoom_box.png) ![SKETCH](screenshots/310_recursion_sketch.png)

### 5.1 WEB-GPH (ragnatela)

![Ragnatela a passi](screenshots/306_recursion_web_steps.png) ![Giudizio](screenshots/307_recursion_web_verdict.png)

Solo con il tipo **an+1** e per le successioni selezionate la cui formula usa
soltanto il proprio termine (an+1 = f(an), bn+1 = f(bn)…: niente n, niente
altre successioni); altrimenti «Math ERROR: WEB richiede an+1=f(an)».

- Si vedono y = f(x) di ogni successione (stile e colore suoi; con Draw Type
  Plot solo i punti e lo stile non vale) e la retta y = x.
- Il puntatore parte da **anStr** (bnStr, cnStr); ogni **EXE** disegna una
  linea della ragnatela (due per termine: fino a 2·(End − Start)); **↑↓**
  scelgono la successione.
- In basso: «an: EXE linea 6/24», poi il **giudizio** (§7).

## 6. Dual Screen

![Dual Screen T+G](screenshots/308_recursion_dual_screen.png)

Con Dual Screen **T+G** il grafico occupa la parte **alta** dello schermo e
la tabella quella **bassa** (lo schermo diviso comune di Graph e Table, in
alto e in basso; l'analisi della fase 0 diceva per errore «a sinistra e a
destra»). G⇔T (F6 nel grafico, SHIFT F6 nella tabella) sposta il cursore tra
le due parti; TRACE, ZOOM e SKETCH valgono nella parte alta.

## 7. Giudizio della ragnatela (estensione)

Il manuale dice solo che la ragnatela mostra se la successione converge o
diverge; la PicoCalc lo **scrive**, dopo l'ultima linea, con un calcolo a passi
(«giudizio… 40%») da anStr:

- al massimo **1 000** passi di x → f(x);
- **diverge**: f non è definita o |x| supera 1E100;
- **converge a L**: |f(x) − x| ≤ 1E−10·max(1, |x|) per **20** passi di fila
  (L nel formato di visualizzazione);
- **ciclo di periodo p**: tra gli ultimi 64 valori, p da 2 a 16 che si ripete;
- altrimenti **indeterminato (1000 passi)**.

Lo stesso criterio è scritto in Python in `tests/recursion_reference.py`
(riferimento indipendente, 20 casi di tabella e 12 di ragnatela: convergenza,
divergenza, ciclo), confrontato con il C++ da `recursion_test`.

## 8. VARS di Run-Matrix

![VARS › RECURSION › FORMULA](screenshots/311_recursion_vars_formula.png) ![Result](screenshots/312_recursion_vars_result.png)

VARS › **RECURSION**:

- **FORMULA**: an an+1 an+2 bn bn+1 bn+2 cn cn+1 cn+2 e n. `"0.5bn+1"→bn+1`
  memorizza la formula del tipo (controllata come nell'editor); dentro le
  formule i nomi sono i termini.
- **RANGE**: R Start, R End, a0 a1 a2 b0 b1 b2 c0 c1 c2, anStart bnStart
  cnStart.
- **Result**: la tabella come matrice (colonna n e una colonna per ogni
  successione selezionata) in MatAns; senza tabella «Memory ERROR: nessuna
  tabella di Recursion (TABLE)».

## 9. File e workspace

- **OPTN › FILE**: OPEN e SAVE·AS di `PICOCALC/RECUR/*.pcrecur` sulla microSD.
  Il formato **v2** salva tipo, origine, le tre formule di ogni tipo, selezioni,
  stili e colori, ΣDisplay, Dual Screen, Start/End, termini iniziali e
  anStr…cnStr. I file **v1** della v1.17.0–v1.23.0 si aprono (tipo, formula,
  Start/End, a0/a1); un file di una versione più nuova dà «operazione non
  supportata».
- Record del workspace: sezione **0x0107 v2** (la v1 della v1.17.0–v1.23.0 si
  legge e diventa v2 al primo salvataggio). Tornando alla v1.23.0 la sezione v2
  resta conservata: la v1.23.0 riparte con la Recursion di base (an+1 e Start/End
  restano, perché sono variabili comuni), e la v1.24.0 la ritrova intera.

## 10. Limiti

| Che cosa | Limite |
|---|---|
| n | interi da 0 a 999 (Start < End) |
| Successioni | tre (an, bn, cn), tutte dello stesso tipo |
| Formula | 255 caratteri (come le memorie di funzione) |
| Termini | |x| < 1E100 |
| Ragnatela | 2·(End − Start) linee; giudizio in 1 000 passi |

## 11. Differenze dalla fx-CG50

- Il giudizio scritto della ragnatela è un'estensione (§7).
- Dual Screen T+G in alto e in basso (§6), come Graph e Table della PicoCalc.
- n fino a 999 (limite del progetto, come la versione Base).
- Testi e messaggi in italiano; i nomi dei comandi sono quelli del manuale.
