# Documentazione

## Da leggere per primi

| Documento | Contenuto |
|---|---|
| [INSTALLATION.md](INSTALLATION.md) | UF2, compilazione, relay AI, configurazione |
| [COLLAUDO_ESSENZIALE.md](COLLAUDO_ESSENZIALE.md) | le 20 prove più importanti sulla PicoCalc, per chi non programma |
| [reports/RECAP_v1.36.0.md](reports/RECAP_v1.36.0.md) | che cosa fa il progetto, parità modalità per modalità, differenze inevitabili |
| [reports/REVISIONE_v1.36.0.md](reports/REVISIONE_v1.36.0.md) | errori trovati nella revisione, problemi noti, che cosa è stato controllato e che cosa no |
| [reports/PARITA_v1.36.0.md](reports/PARITA_v1.36.0.md) | confronto con la guida 3.60 capitolo per capitolo |
| [ROADMAP.md](ROADMAP.md) | che cosa resta e proposte |
| [../CONTINUE.md](../CONTINUE.md) | stato e istruzioni per riprendere lo sviluppo |

## Guide delle modalità

| Modalità | Guida |
|---|---|
| Run-Matrix | [RUN_MATRIX.md](RUN_MATRIX.md) |
| Statistics, Distribution | [STATISTICS.md](STATISTICS.md), [DISTRIBUTION.md](DISTRIBUTION.md) |
| eActivity | [EACTIVITY.md](EACTIVITY.md) |
| Spreadsheet | [SPREADSHEET.md](SPREADSHEET.md) |
| Graph, Table, Dyna Graph, Recursion, Conic Graphs | [GRAPH_PARITY.md](GRAPH_PARITY.md), [TABLE.md](TABLE.md), [DYNA_GRAPH.md](DYNA_GRAPH.md), [RECURSION.md](RECURSION.md), [CONIC_GRAPHS.md](CONIC_GRAPHS.md) |
| Equation | [EQUATION.md](EQUATION.md) |
| Program, Python e librerie | [PROGRAM.md](PROGRAM.md), [PYTHON.md](PYTHON.md), [LIBRARIES.md](LIBRARIES.md), [esempi](examples/program/README.md) |
| Financial | [FINANCIAL.md](FINANCIAL.md) |
| Link, Memory, System | [LINK.md](LINK.md), [MEMORY.md](MEMORY.md), [SYSTEM.md](SYSTEM.md) |
| Geometry, Picture Plot, 3D Graph | [GEOMETRY.md](GEOMETRY.md), [PICTURE_PLOT.md](PICTURE_PLOT.md), [GRAPH3D.md](GRAPH3D.md) |
| CAS | [CAS.md](CAS.md) |
| Conversion, Symbols | [CONVERSION.md](CONVERSION.md) (unità, generata dal test), [PHYSICAL_CONSTANTS.md](PHYSICAL_CONSTANTS.md), [SYMBOL_CHEATSHEET.md](SYMBOL_CHEATSHEET.md) |
| AI Chat | [AI_INTEGRATION.md](AI_INTEGRATION.md) |

## Riferimento tecnico

| Documento | Contenuto |
|---|---|
| [ARCHITECTURE.md](ARCHITECTURE.md), [APPLICATIONS_ARCHITECTURE.md](APPLICATIONS_ARCHITECTURE.md) | strati, ciclo principale, registro delle modalità, servizi condivisi |
| [MATH_ENGINE.md](MATH_ENGINE.md), [GRAPH_ENGINE.md](GRAPH_ENGINE.md), [GRAPHICS_ENGINE.md](GRAPHICS_ENGINE.md) | parser e metodi numerici, motore dei grafici, disegno |
| [STORAGE.md](STORAGE.md), [FILE_FORMATS.md](FILE_FORMATS.md), [PCGRAPH_FORMAT.md](PCGRAPH_FORMAT.md) | che cosa va dove, record e sezioni, formati dei file |
| [HARDWARE.md](HARDWARE.md), [PICO_PLUS_2W.md](PICO_PLUS_2W.md) | PicoCalc, schede, memoria, build |
| [TESTING.md](TESTING.md), [BUILD_STATUS.md](BUILD_STATUS.md), [FEATURE_MATRIX.md](FEATURE_MATRIX.md) | test, numeri dell'ultima verifica, stato di ogni funzione |
| [CHANGELOG.md](CHANGELOG.md) | cronologia voce per voce |

## Versione per versione

Le note sono quelle della GitHub Release; l'analisi delle fonti ha la tabella delle voci scritta prima del
codice, lo sviluppo le prove e gli errori trovati, il collaudo le prove da fare sulla PicoCalc.

| Versione | Che cosa ha portato | Note | Analisi | Sviluppo | Collaudo |
|---|---|---|---|---|---|
| 1.36.0 | revisione completa: errori corretti in tutte le modalità, voci mancanti della guida 3.60, quattro tipi di Examination | [note](releases/v1.36.0.md) | — | [sviluppo](reports/SVILUPPO_v1.36.0.md) | [collaudo](HARDWARE_TEST_v1.36.0.md) |
| 1.35.0 | CAS completo: equazioni differenziali, algebra lineare, più variabili, serie, trasformate | [note](releases/v1.35.0.md) | [analisi](reports/ANALISI_FONTI_v1.35.0.md) | [sviluppo](reports/SVILUPPO_v1.35.0.md) | [collaudo](HARDWARE_TEST_v1.35.0.md) |
| 1.34.0 | CAS: studio di funzione, passaggi, collegamenti con le altre modalità | [note](releases/v1.34.0.md) | [analisi](reports/ANALISI_FONTI_v1.34.0.md) | [sviluppo](reports/SVILUPPO_v1.34.0.md) | [collaudo](HARDWARE_TEST_v1.34.0.md) |
| 1.33.0 | CAS: calcolo simbolico con Giac modificato | [note](releases/v1.33.0.md) | [analisi](reports/ANALISI_FONTI_v1.33.0.md) | [sviluppo](reports/SVILUPPO_v1.33.0.md) | [collaudo](HARDWARE_TEST_v1.33.0.md) |
| 1.32.0 | Distribution (capitolo 18); motore delle distribuzioni corretto sulle due schede | [note](releases/v1.32.0.md) | [analisi](reports/ANALISI_FONTI_v1.32.0.md) | [sviluppo](reports/SVILUPPO_v1.32.0.md) | [collaudo](HARDWARE_TEST_v1.32.0.md) |
| 1.31.0 | Memory, System e Link (capitoli 11–13): due PicoCalc con un cavo, disco USB, Examination | [note](releases/v1.31.0.md) | [analisi](reports/ANALISI_FONTI_v1.31.0.md) | [sviluppo](reports/SVILUPPO_v1.31.0.md) | [collaudo](HARDWARE_TEST_v1.31.0.md) |
| 1.30.0 | Picture Plot (capitolo 15) | [note](releases/v1.30.0.md) | [analisi](reports/ANALISI_FONTI_v1.30.0.md) | [sviluppo](reports/SVILUPPO_v1.30.0.md) | [collaudo](HARDWARE_TEST_v1.30.0.md) |
| 1.29.0 | Spreadsheet (capitolo 9) | [note](releases/v1.29.0.md) | [analisi](reports/ANALISI_FONTI_v1.29.0.md) | [sviluppo](reports/SVILUPPO_v1.29.0.md) | [collaudo](HARDWARE_TEST_v1.29.0.md) |
| 1.28.0 | Financial (capitolo 7) | [note](releases/v1.28.0.md) | [analisi](reports/ANALISI_FONTI_v1.28.0.md) | [sviluppo](reports/SVILUPPO_v1.28.0.md) | [collaudo](HARDWARE_TEST_v1.28.0.md) |
| 1.27.0 | Conic Graphs (5-48, 5-59…5-61) | [note](releases/v1.27.0.md) | [analisi](reports/ANALISI_FONTI_v1.27.0.md) | [sviluppo](reports/SVILUPPO_v1.27.0.md) | [collaudo](HARDWARE_TEST_v1.27.0.md) |
| 1.26.0 | Dyna Graph (5-42…5-44) | [note](releases/v1.26.0.md) | [analisi](reports/ANALISI_FONTI_v1.26.0.md) | [sviluppo](reports/SVILUPPO_v1.26.0.md) | [collaudo](HARDWARE_TEST_v1.26.0.md) |
| 1.25.0 | geometria analitica in Geometry | [note](releases/v1.25.0.md) | [analisi](reports/ANALISI_FONTI_v1.25.0.md) | [sviluppo](reports/SVILUPPO_v1.25.0.md) | [collaudo](HARDWARE_TEST_v1.25.0.md) |
| 1.24.0 | Recursion (5-45…5-49); migrazioni della flash interna tolte | [note](releases/v1.24.0.md) | [analisi](reports/ANALISI_FONTI_v1.24.0.md) | [sviluppo](reports/SVILUPPO_v1.24.0.md) | [collaudo](HARDWARE_TEST_v1.24.0.md) |
| 1.23.0 | file dell'utente tutti sulla microSD (**passaggio obbligato** da una versione ≤ 1.22.1) | [note](releases/v1.23.0.md) | [analisi](reports/ANALISI_FONTI_v1.23.0.md) | [sviluppo](reports/SVILUPPO_v1.23.0.md) | [collaudo](HARDWARE_TEST_v1.23.0.md) |
| 1.22.1 | Graph e Table (capitolo 5), convertitore completo, catalogo delle costanti | [note](releases/v1.22.1.md) | [analisi](reports/ANALISI_FONTI_v1.22.1.md) | [sviluppo](reports/SVILUPPO_v1.22.1.md) | [collaudo](HARDWARE_TEST_v1.22.1.md) |
| 1.22.0 | Python (capitolo 17) | [note](releases/v1.22.0.md) | [analisi](reports/ANALISI_FONTI_v1.22.0.md) | [sviluppo](reports/SVILUPPO_v1.22.0.md) | [collaudo](HARDWARE_TEST_v1.22.0.md) |
| 1.21.0 | Java in Program (capitolo 8 completo) | [note](releases/v1.21.0.md) | [analisi](reports/ANALISI_FONTI_v1.21.0.md) | [sviluppo](reports/SVILUPPO_v1.21.0.md) | [collaudo](HARDWARE_TEST_v1.21.0.md) |
| 1.20.0 | Program sulla microSD: C, C++, C#, librerie | [note](releases/v1.20.0.md) | [analisi](reports/ANALISI_FONTI_v1.20.0.md) | [sviluppo](reports/SVILUPPO_v1.20.0.md) | [collaudo](HARDWARE_TEST_v1.20.0.md) |
| 1.19.0 | Geometry (capitolo 14) | [note](releases/v1.19.0.md) | [analisi](reports/ANALISI_FONTI_v1.19.0.md) | [sviluppo](reports/SVILUPPO_v1.19.0.md) | [collaudo](HARDWARE_TEST_v1.19.0.md) |
| 1.18.0 | Statistics (capitolo 6) | [note](releases/v1.18.0.md) | [analisi](reports/ANALISI_FONTI_v1.18.0.md) | [sviluppo](reports/SVILUPPO_v1.18.0.md) | [collaudo](HARDWARE_TEST_v1.18.0.md) |
| 1.17.0 | prima forma di tutte le modalità | [note](releases/v1.17.0.md) | [analisi](reports/ANALISI_FONTI_v1.17.0.md) | [sviluppo](reports/SVILUPPO_v1.17.0.md) | [collaudo](HARDWARE_TEST_v1.17.0.md) |
| 1.16.0 | eActivity (capitolo 10); da qui il Raspberry Pi Pico 2 W è congelato | [note](releases/v1.16.0.md) | [analisi](reports/ANALISI_FONTI_v1.16.0.md) | [sviluppo](reports/SVILUPPO_v1.16.0.md) | [collaudo](HARDWARE_TEST_v1.16.0.md) |
| 1.15.0 | fondamenta comuni: file, record a sezioni, lavori a passi | [note](releases/v1.15.0.md) | [analisi](reports/ANALISI_FONTI_v1.15.0.md) | [sviluppo](reports/SVILUPPO_v1.15.0.md) | [collaudo](HARDWARE_TEST_v1.15.0.md) |
| 1.14.0 | 3D Graph (capitolo 16) | [note](releases/v1.14.0.md) | [analisi](reports/ANALISI_FONTI_v1.14.0.md) | [sviluppo](reports/SVILUPPO_v1.14.0.md) | [collaudo](HARDWARE_TEST_v1.14.0.md) |
| 1.13.1 | prima revisione completa: 18 errori | [note](releases/v1.13.1.md) | — | [sviluppo](reports/SVILUPPO_v1.13.1.md) | [collaudo](HARDWARE_TEST_v1.13.1.md) |
| 1.13.0 | Run-Matrix (capitoli 1–3) | [note](releases/v1.13.0.md) | [analisi](reports/ANALISI_FONTI_v1.13.0.md) | [sviluppo](reports/SVILUPPO_v1.13.0.md) | [collaudo](HARDWARE_TEST_v1.13.0.md) |
| 1.12.0 | Equation (capitolo 4) | [note](releases/v1.12.0.md) | [analisi](reports/ANALISI_FONTI_v1.12.0.md) | [sviluppo](reports/SVILUPPO_v1.12.0.md) | [collaudo](HARDWARE_TEST_v1.12.0.md) |
| 1.11.0 | List 1–26, CSV, Base-N, comandi grafici | [note](releases/v1.11.0.md) | [analisi](reports/ANALISI_FONTI_v1.11.0.md) | [sviluppo](reports/SVILUPPO_v1.11.0.md) | [collaudo](HARDWARE_TEST_v1.11.0.md) |
| 1.10.0 | matrici, vettori e liste | [note](releases/v1.10.0.md) | [analisi](reports/ANALISI_FONTI_v1.10.0.md) | [sviluppo](reports/SVILUPPO_v1.10.0.md) | [collaudo](HARDWARE_TEST_v1.10.0.md) |

Altri rapporti: [RECAP_v1.14.0](reports/RECAP_v1.14.0.md), [ERRORI_v1.13.1](reports/ERRORI_v1.13.1.md),
[PROGETTO_CAS](reports/PROGETTO_CAS.md) (progetto della modalità CAS), [CONSOLIDAMENTO_v1.9.0](reports/CONSOLIDAMENTO_v1.9.0.md),
[SESSIONE_1_v1.7.0](reports/SESSIONE_1_v1.7.0.md), [SESSIONE_GRAPH_v1.8.0](reports/SESSIONE_GRAPH_v1.8.0.md),
[SESSIONE_v1.8.0_COLLAUDO_TABLE](reports/SESSIONE_v1.8.0_COLLAUDO_TABLE.md); collaudi [v1.8.0](HARDWARE_TEST_v1.8.0.md) e
[v1.9.0](HARDWARE_TEST_v1.9.0.md); documenti superati in [archive/](archive/).
