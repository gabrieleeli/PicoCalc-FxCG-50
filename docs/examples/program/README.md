# Esempi di Program e di Python (v1.20.0, Java dalla v1.21.0, Python dalla v1.22.0)

Programmi completi per la modalità **Program** della Pimoroni Pico Plus 2 W
([PROGRAM.md](../../PROGRAM.md)) e script per la modalità **Python**
([PYTHON.md](../../PYTHON.md)). Si copiano sulla microSD nella cartella del
loro linguaggio (`PICOCALC/CODE/C`, `CODE/CPP`, `CODE/CS`, `CODE/JAVA`,
`CODE/PY`), con il PC o con `tools/picocalc_link.py`, e si aprono dal gestore
dei file di Program o dall'elenco di Python.

| File | Linguaggio | Cosa mostra | Serve |
|---|---|---|---|
| [`cpp/Equazioni.cpp`](cpp/Equazioni.cpp) | C++ | equazioni di secondo grado lette fino a Ctrl+D, radici reali e complesse, `fx::setVar` (X e Y della calcolatrice) | — |
| [`cpp/Trasformazioni.cpp`](cpp/Trasformazioni.cpp) | C++ | matrici con `std::vector`, rotazione, simmetria, scala, traslazione e composizione in coordinate omogenee; disegno con `fx::line` (F6 GRAPH) | — |
| [`cs/StatisticheCSV.cs`](cs/StatisticheCSV.cs) | C# | file CSV nella cartella del programma (`File.ReadAllLines`), media, deviazione, mediana, `Fx.Stat1Var`, `Fx.Regression`, colonne nelle liste 1 e 2 per Statistics | — |
| [`cs/Duello.cs`](cs/Duello.cs) | C# | gioco a turni con classi, proprietà, `switch` su stringhe e un generatore pseudo-casuale proprio | — |
| [`c/FigureLibreria.c`](c/FigureLibreria.c) | C | uso di una libreria installata (`#include <trasformazioni.h>`, che dipende da `matrici`) | libreria `trasformazioni` (Program › LIB) |
| [`java/Polinomi.java`](java/Polinomi.java) | Java | frazioni e polinomi a coefficienti razionali: somma, prodotto, potenze, derivata, valore e radici razionali, eccezione per il denominatore zero (`import picocalc.polinomi.Polinomio;`) | librerie `polinomi` e `frazioni` (v1.21.0) |
| [`java/Statistiche.java`](java/Statistiche.java) | Java | coppie (x, y) lette con `Scanner` fino alla fine dell'input: media, deviazioni, quartili e retta di regressione con la libreria `statistica` (`import picocalc.statistica.Statistica;`) | libreria `statistica` (v1.21.0) |
| [`java/Collaudo.java`](java/Collaudo.java) | Java | una somma e un testo lunghi: serve alla prova 11 di [COLLAUDO_ESSENZIALE](../../COLLAUDO_ESSENZIALE.md) | — |
| [`py/Frazioni.py`](py/Frazioni.py) | Python | somme di frazioni egizie, numero misto, lettura da testo, ordinamento (`from frazioni import Frazione, da_testo`) | libreria Python `frazioni` (v1.22.0) |
| [`py/Statistiche.py`](py/Statistiche.py) | Python | voti di una classe: media, mediana, moda, deviazioni, quartili, regressione lineare (`import statistica as st`) | libreria Python `statistica` (v1.22.0) |

Ogni esempio ha l'uscita attesa (`.out`) e, se legge l'input, le righe date
(`.in`). `libraries_test` li esegue tutti con l'interprete dopo aver
installato le librerie di [`libraries/`](../../../libraries) e confronta le
uscite; le stesse uscite si ottengono con g++, gcc (`-std=gnu11` per `M_PI`),
Mono e javac/java 21 togliendo le sole chiamate alla libreria `fx`, e con
CPython 3 per gli script Python (con le cartelle delle librerie in
`sys.path`).
