// The registry of modes (see app_registry.hpp). Keep it in sync with the
// sources: tests/architecture_test.cpp fails when a mode uses a service,
// a workspace section or a link that is not declared here.
#include "app_registry.hpp"
#include "board_config.hpp"
#include "features.hpp"
#include "graphics_engine.hpp"
#include <string_view>

namespace fx::app {
namespace {
using gfx::rgb888To565;
namespace s = service;
namespace d = data;
constexpr std::uint32_t AllData = (1u << data::Count) - 1;
constexpr std::uint32_t Ui = s::Widgets | s::Editor | s::Format;
// v1.15.0: guscio comune e file tipizzati, previsti per ogni modalita' nuova.
constexpr std::uint32_t Shell = s::ModeShell | s::TypedFiles;
constexpr std::uint8_t Plus = boards::PicoPlus2W;

const char* const kRunMatrixSrc[] = {"src/apps/run_matrix_app.cpp", "src/apps/matrix_editor.cpp", "src/apps/answer_view.cpp", "src/run_matrix.cpp", nullptr};
#if FXAI_BOARD_PICO_PLUS_2W
// v1.18.0: sulla Plus il controller alla parita' (statistics_app.cpp tiene la v1.16.0 nell'#else).
const char* const kStatisticsSrc[] = {"src/apps/statistics_app.cpp", "src/apps/statistics_plus_app.cpp", "src/apps/stat_plot.cpp", nullptr};
#else
const char* const kStatisticsSrc[] = {"src/apps/statistics_app.cpp", nullptr};
#endif
#if FXAI_SERVICE_GRAPHPARITY
// v1.22.1: Graph e Table alla parita' sulla Plus (Dual Screen in graph_dual.cpp); il disegno condiviso in graph_view.cpp.
const char* const kGraphSrc[] = {"src/apps/graph_app.cpp", "src/apps/graph_plot.cpp", "src/apps/graph_files.cpp", "src/apps/graph_view.cpp", "src/apps/graph_dual.cpp", nullptr};
#else
const char* const kGraphSrc[] = {"src/apps/graph_app.cpp", "src/apps/graph_plot.cpp", "src/apps/graph_files.cpp", "src/apps/graph_view.cpp", nullptr};
#endif
const char* const kTableSrc[] = {"src/apps/table_app.cpp", "src/apps/graph_view.cpp", nullptr};
const char* const kEquationSrc[] = {"src/apps/equation_app.cpp", "src/apps/math_field.cpp", "src/equation.cpp", nullptr};
#if FXAI_SERVICE_MEMSYS
// v1.31.0: sulla Plus i controller alla parita' (memory_app.cpp tiene la v1.16.0 nell'#if). I nuclei che
// lavorano su tutto il workspace (main_memory, system_manager, link_session, usb_disk, exam_mode) sono
// del servizio MEMSYS, non di una modalita'.
const char* const kMemorySrc[] = {"src/apps/memory_app.cpp", "src/apps/memory_plus_app.cpp", "src/apps/memory_browser.cpp", "src/storage_browser.cpp", nullptr};
const char* const kSystemSrc[] = {"src/apps/system_app.cpp", "src/apps/system_plus_app.cpp", "src/system_state.cpp", "src/power_policy.cpp", nullptr};
#else
const char* const kMemorySrc[] = {"src/apps/memory_app.cpp", nullptr};
const char* const kSystemSrc[] = {"src/apps/system_app.cpp", nullptr};
#endif
#if FXAI_SERVICE_UNITS
// v1.22.1: sulla Plus il controller completo e l'unica tabella delle unita' (conversion_app.cpp tiene la v1.16.0 nell'#else).
const char* const kConversionSrc[] = {"src/apps/conversion_app.cpp", "src/apps/conversion_plus_app.cpp", "src/units.cpp", "src/unit_formats.cpp", nullptr};
#else
const char* const kConversionSrc[] = {"src/apps/conversion_app.cpp", nullptr};
#endif
const char* const kAiChatSrc[] = {"src/apps/ai_chat_app.cpp", nullptr};
const char* const kSymbolsSrc[] = {"src/apps/symbols_app.cpp", nullptr};
const char* const kGraph3DSrc[] = {"src/apps/graph3d_app.cpp", "src/apps/graph3d_plot.cpp", nullptr};
const char* const kEActivitySrc[] = {"src/apps/eactivity_app.cpp", "src/eactivity.cpp", nullptr};
// v1.17.0: modalita' Base della Pimoroni Pico Plus 2 W (controller + nucleo proprio).
#if FXAI_BOARD_PICO_PLUS_2W
#define FXAI_SRC(name) kSrc##name
const char* const kSrcSpreadsheet[] = {"src/apps/spreadsheet_app.cpp", "src/apps/spreadsheet_forms.cpp", "src/apps/spreadsheet_view.cpp", "src/spreadsheet.cpp", "src/spreadsheet_edit.cpp", "src/spreadsheet_format.cpp", "src/spreadsheet_file.cpp", nullptr};
const char* const kSrcDyna[] = {"src/apps/dyna_app.cpp", "src/dyna.cpp", nullptr};
const char* const kSrcRecursion[] = {"src/apps/recursion_app.cpp", "src/recursion.cpp", nullptr};
const char* const kSrcConic[] = {"src/apps/conic_app.cpp", "src/conic.cpp", "src/conic_math.cpp", nullptr};   // v1.25.0: matematica comune
const char* const kSrcProgram[] = {"src/apps/program_app.cpp", "src/program_mode.cpp", nullptr};
const char* const kSrcFinancial[] = {"src/apps/financial_app.cpp", "src/financial.cpp", nullptr};
const char* const kSrcLink[] = {"src/apps/link_app.cpp", "src/link_protocol.cpp", nullptr};
// v1.19.0: Geometry alla parita' (nucleo puro in cinque file, controller e disegno).
const char* const kSrcGeometry[] = {"src/apps/geometry_app.cpp", "src/apps/geometry_view.cpp", "src/geometry.cpp", "src/geometry_build.cpp",
                                    "src/geometry_measure.cpp", "src/geometry_anim.cpp", "src/geometry_file.cpp",
                                    "src/geometry_analytic.cpp", "src/geometry_formula.cpp", "src/geometry_conic.cpp", "src/conic_math.cpp",
                                    nullptr};   // v1.25.0: nucleo analitico, Formule, coniche
const char* const kSrcPicturePlot[] = {"src/apps/picture_plot_app.cpp", "src/apps/picture_plot_list.cpp", "src/apps/picture_plot_axtrans.cpp", "src/picture_plot.cpp", "src/picture_plot_file.cpp", nullptr};
const char* const kSrcPython[] = {"src/apps/python_app.cpp", "src/python_port.cpp", "src/python_modules.cpp", "src/python_files.cpp", nullptr};
const char* const kSrcDistribution[] = {"src/apps/distribution_app.cpp", "src/apps/distribution_view.cpp", "src/apps/distribution_functions.cpp", "src/apps/graph_pictures.cpp", "src/distribution.cpp", nullptr};
// v1.33.0: CAS (calcolo simbolico): Giac, cas_port.cpp e cas_memory.cpp stanno sotto cas.cpp (cmake/fxai_giac.cmake).
const char* const kSrcCas[] = {"src/apps/cas_app.cpp", "src/apps/cas_view.cpp", "src/apps/cas_detail.cpp", "src/cas.cpp", "src/cas_state.cpp", "src/cas_convert.cpp",
                               "src/cas_solve.cpp", "src/cas_calculus.cpp", "src/cas_param.cpp", "src/cas_study_param.cpp", "src/cas_waves.cpp", "src/cas_ode.cpp", "src/cas_linear.cpp", "src/cas_multi.cpp", "src/cas_polysystem.cpp", "src/cas_series.cpp", "src/cas_transform.cpp", "src/cas_steps_matrix.cpp", "src/cas_steps_more.cpp", "src/cas_steps_linear.cpp", "src/cas_help.cpp", "src/cas_link.cpp", "src/cas_matrix.cpp", "src/cas_more.cpp", "src/cas_study.cpp", "src/cas_steps.cpp", "src/cas_steps_factor.cpp", "src/cas_steps_integral.cpp", "src/cas_steps_solve.cpp", "src/cas_steps_system.cpp", "src/cas_verify.cpp", nullptr};
#else
#define FXAI_SRC(name) nullptr
#endif
constexpr std::uint32_t Core = s::ModeCore;
#if FXAI_MODE_RECURSION
constexpr std::uint32_t RunRecursionData = d::Recursion;
#else
constexpr std::uint32_t RunRecursionData = 0;
#endif
// v1.26.0 (Plus): D SelOn, D Var, LocusOn... scrivono la sezione Dyna; DrawDyna apre Dyna (EXIT torna).
#if FXAI_MODE_DYNAGRAPH
constexpr std::uint32_t RunDynaData = d::Dyna;
constexpr std::uint32_t RunDynaLink = linkTo(AppId::DynaGraph);
#else
constexpr std::uint32_t RunDynaData = 0;
constexpr std::uint32_t RunDynaLink = 0;
#endif

// v1.34.0: i collegamenti verso il CAS (CA-61, CA-62, CA-65), solo dove c'e'.
#if FXAI_MODE_CAS
constexpr std::uint32_t CasService = s::Cas, CasLink = linkTo(AppId::Cas);
#else
constexpr std::uint32_t CasService = 0, CasLink = 0;
#endif
constexpr std::uint32_t LinkLink = features::kLink ? linkTo(AppId::Link) : 0;      // v1.36.0: Memory apre Link solo se c'e'
constexpr AppInfo kApps[AppCount] = {
    {AppId::RunMatrix, "Run-Matrix", "1", rgb888To565(232, 96, 30), AppStatus::Available,
     "Calcoli e risultati: input Math o Line, risultati esatti e decimali, matrici, vettori e liste con l'editor MAT/VCT e i CSV, schermate MatAns/ListAns, cronologia modificabile, variabili, Base-N intera, simboli ingegneristici, Simp, DMS, comandi grafici disegnati da Graph",
     nullptr, s::Expression | s::Exact | Ui | s::MathRender | s::MathCore | s::RunCore | s::Storage | s::Files | s::GraphCmd,
     // View, Table e Graph: scritti solo dai comandi grafici (graph_commands.hpp) e da
     // storeSystemVariable (->Xmax, ->TblStart, ->Xfct), mai direttamente; Lists solo con
     // i metodi del workspace (List "QTY", n->Dim List, Fill); Strings: Str, f1-f20, Dyna/Recursion/TVM.
     // v1.24.0 (Plus): "formula"->bn+1... e Result scrivono e leggono anche la sezione Recursion.
     d::Settings | d::Memory | d::History | d::Matrices | d::View | d::Table | d::Graph | d::Lists | d::Strings | RunRecursionData | RunDynaData,
     linkTo(AppId::Graph) | RunDynaLink, kRunMatrixSrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.18.0: parita' completa con il capitolo 6 (docs/reports/ANALISI_FONTI_v1.18.0.md).
    {AppId::Statistics, "Statistics", "2", rgb888To565(30, 160, 90), AppStatus::Available,
     "Editor di List 1-26 (sottonomi, colori, formule nella testa, List File 1-6, CSV, SRT-A/SRT-D su piu' liste, DEL, DEL-ALL, INS, ADD, JUMP), StatGraph1-3 con 20 tipi di grafico, Stat Wind e TRACE, CALC 1/2-Var con frequenze e 12 regressioni con residui e COPY, TEST (Z, t, chi^2, F, ANOVA a una e due vie), INTR, DIST con le 24 funzioni, VARS › STAT",
     nullptr, s::Expression | Ui | s::Stats | s::Storage | s::Files | s::ModeShell | s::StepTask,
     // View: V-Window per Stat Wind Manual; Memory: Ans della DIST; Matrices: chi^2 2-way
     // (le matrici si leggono e scrivono con collection/storeMatrix); StatData: sezione 0x0101;
     // Graph: solo Coord del SET UP, per Y-CAL (v1.36.0).
     d::Settings | d::Lists | d::Functions | d::View | d::Memory | d::Matrices | d::StatData | d::Graph, 0, kStatisticsSrc},
#else
    {AppId::Statistics, "Statistics", "2", rgb888To565(30, 160, 90), AppStatus::Available,
     "Liste 1-26 con sottonomi e file CSV, statistiche 1/2 variabili, regressioni, grafici statistici, distribuzioni, test e intervalli",
     nullptr, s::Expression | Ui | s::Stats | s::Storage | s::Files, d::Settings | d::Lists | d::Functions, 0, kStatisticsSrc},
#endif
    {AppId::EActivity, "eActivity", "3", rgb888To565(220, 40, 140), AppStatus::Available,
     "Documenti .pceact con righe di testo (espressioni Math, colori, marcatori, memo), righe di calcolo valutate dal nucleo di Run-Matrix con ricalcolo fino alla riga di stop, immagini PICT, strisce delle modalita' con i propri dati, Notes, memorie Mat/Vct/List per file",
     nullptr,
     s::Expression | s::Exact | Ui | s::MathRender | s::RunCore | s::Storage | s::Files | Shell | s::TextEdit | s::StepTask | s::EActivityCore,
     // Matrices e Lists: le memorie del file (10-9); le parti delle strisce passano solo da
     // encodeParts/decodeParts/resetPart del workspace.
     d::Settings | d::Memory | d::Matrices | d::Lists | d::EActivity,
     linkTo(AppId::RunMatrix) | linkTo(AppId::Graph) | linkTo(AppId::Table) | linkTo(AppId::Statistics) | linkTo(AppId::Equation) | linkTo(AppId::Graph3D),
     kEActivitySrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.29.0: parita' con il capitolo 9 (docs/reports/ANALISI_FONTI_v1.29.0.md, SS-01...SS-134).
    {AppId::Spreadsheet, "Spreadsheet", "4", rgb888To565(70, 150, 40), AppStatus::Available,
     "Foglio A..Z x 999 con costanti calcolate, testi e formule (GRAB, $, CellIf e comandi Cell), CLIP di righe e colonne, CUT/COPY/PASTE, SEQ, FILL, SORT, "
     "DELETE/INSERT, FORMAT e formattazione condizionale, GRAPH e CALC di Statistics sulle celle, STORE/RECALL, CSV, Auto Save dei .pcsheet",
     nullptr,
     // Files: CSV e scrittura a passi dei .pcsheet; Hardware: le celle in PSRAM. GRAPH e CALC sono le
     // schermate di StatisticsApp (apps.hpp) con i dati del foglio (StatSource).
     // Lists, Matrices, StatData: STORE, RECALL e le voci condivise del SET UP dei grafici.
     s::Expression | Ui | s::Stats | s::Storage | s::Files | Shell | s::TextEdit | s::StepTask | s::Binding | s::Hardware | Core,
     d::Settings | d::Memory | d::Lists | d::Matrices | d::StatData | d::Sheet, 0, FXAI_SRC(Spreadsheet), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Spreadsheet, "Spreadsheet", "4", rgb888To565(70, 150, 40), AppStatus::Planned,
     "Foglio A..Z x 999 righe con valori e formule (=A1+B2), statistiche sulle colonne",
     "Foglio di calcolo con formule e riferimenti non ancora implementato.",
     s::Expression | Ui | s::Stats | s::Storage | s::Models | Shell | s::TextEdit | s::StepTask | s::Graph2D | s::Binding, d::Settings | d::Memory | d::Lists, 0, nullptr, Plus},
#endif
    {AppId::Graph, "Graph", "5", rgb888To565(60, 70, 200), AppStatus::Available,
#if FXAI_SERVICE_GRAPHPARITY
     "Grafici Y=, r=, parametrici, X=, disequazioni (Y1..Y20); trace, zoom, V-Window, sketch con FORMAT, G-Solve, modify, memorie, PICT a due livelli "
     "e cartelle, progetti .pcgraph; Dual Screen G+G e Graph to Table (parita' del capitolo 5, v1.22.1)",
#else
     "Grafici Y=, r=, parametrici, X=, disequazioni (Y1..Y20); trace, zoom, V-Window, sketch, G-Solve, modify, memorie, PICT, progetti .pcgraph su microSD",
#endif
     nullptr, s::Expression | Ui | s::MathRender | s::Storage | s::GraphCore | s::Files | CasService,
     d::Settings | d::Memory | d::Functions | d::View | d::Table | d::Lists | d::Graph,
     linkTo(AppId::Table) | linkTo(AppId::RunMatrix) | CasLink, kGraphSrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.26.0: parita' con le sezioni 5-42...5-44 (docs/reports/ANALISI_FONTI_v1.26.0.md, DG-01...DG-40).
    {AppId::DynaGraph, "Dyna Graph", "6", rgb888To565(40, 110, 220), AppStatus::Available,
     "Lista Y1-Y20 di Graph (Y=, r=, Param) con selezione propria, BUILT-IN, VAR (Dynamic Var, SET Start/End/Pitch, SPEED Stop&Go/Slow/"
     "Normal/Fast), disegno a passi avanti e indietro (Cont/Stop), Locus, Y=Draw Speed, AC con STORE e RECALL della Dynamic Graph Memory, "
     "V-Window e sfondo di Graph con Fade I/O, DrawDyna, file .pcdyna",
     nullptr,
     // v1.26.0: la funzione e' una riga della lista di Graph (Functions), con la sua V-Window, i colori,
     // gli stili e il Draw Type di Graph (GraphCore, Graph); Lists: le liste nelle funzioni.
     // Files: lo sfondo (Setup Background di Graph, PICT) dietro il disegno.
     s::Expression | Ui | s::Storage | Shell | s::StepTask | s::Graph2D | s::GraphCore | s::Files | s::Binding | Core,
     d::Settings | d::Memory | d::Functions | d::View | d::Lists | d::Graph | d::Strings | d::Dyna, linkTo(AppId::RunMatrix), FXAI_SRC(Dyna), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::DynaGraph, "Dyna Graph", "6", rgb888To565(40, 110, 220), AppStatus::Planned,
     "Famiglie di grafici al variare di un coefficiente (Start/End/Pitch), sulla V-Window di Graph",
     "Grafici dinamici con parametro variabile non ancora implementati.",
     s::Expression | Ui | s::MathRender | s::Storage | s::Models | Shell | s::StepTask | s::Graph2D | s::Binding, d::Settings | d::Memory | d::View, 0, nullptr, Plus},
#endif
    {AppId::Table, "Table", "7", rgb888To565(120, 70, 200), AppStatus::Available,
#if FXAI_SERVICE_GRAPHPARITY
     "Tabelle di Y=, r= e parametriche (Y1..Y20) da range o lista, derivate, EDIT/ROW, LISTMEM, STYLE e FORMAT; GPH-CON/GPH-PLT verso Graph "
     "e Dual Screen T+G (parita' del capitolo 5, v1.22.1)",
#else
     "Tabelle di Y=, r= e parametriche (Y1..Y20) da range o lista, derivate, EDIT/ROW, LISTMEM; GPH-CON/GPH-PLT verso Graph",
#endif
     nullptr, s::Expression | Ui | s::MathRender | s::Storage | s::GraphCore | s::ModeShell, d::Settings | d::Memory | d::Functions | d::View | d::Table | d::Lists | d::Graph,
     linkTo(AppId::Graph), kTableSrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.24.0: parita' con le sezioni 5-45...5-49 (RC-01...RC-39 di ANALISI_FONTI_v1.24.0).
    {AppId::Recursion, "Recursion", "8", rgb888To565(40, 60, 160), AppStatus::Available,
     "Successioni an, an+1, an+2 (fino a tre: an bn cn), tabella a passi con \xCE\xA3, GPH-CON/GPH-PLT, PHASE, WEB con convergenza, "
     "TRACE/ZOOM/SKETCH, Dual Screen T+G, VARS FORMULA/RANGE/Result",
     nullptr,
     // GraphCore: V-Window, cornice, stili e colori di Graph; Hardware: righe della tabella in PSRAM;
     // Graph: Draw Type, fattori di ZOOM e linea dello SKETCH condivisi con Graph.
     s::Expression | Ui | s::Storage | Shell | s::StepTask | s::Graph2D | s::GraphCore | s::Hardware | s::Binding | Core,
     d::Settings | d::Memory | d::View | d::Graph | d::Strings | d::Recursion, 0, FXAI_SRC(Recursion), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Recursion, "Recursion", "8", rgb888To565(40, 60, 160), AppStatus::Planned,
     "Successioni an, an+1, an+2 (fino a tre), tabelle, grafici e diagrammi di fase",
     "Successioni ricorsive an+1 non ancora implementate.",
     s::Expression | Ui | s::Storage | s::Models | Shell | s::StepTask | s::Graph2D | s::Binding, d::Settings | d::Memory | d::View, 0, nullptr, Plus},
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.27.0: parita' con 5-48/5-49, 5-59...5-61 e Modify 5-36...5-38 (docs/reports/ANALISI_FONTI_v1.27.0.md, CG-01...CG-75).
    {AppId::ConicGraphs, "Conic Graphs", "9", rgb888To565(30, 140, 170), AppStatus::Available,
     "Parabole, circonferenze, ellissi e iperboli da 30 modelli RECT, POL e PARAM con le condizioni dei coefficienti, MODIFY con Step "
     "e COPY verso Graph, FORMAT, TRACE, ZOOM, SKETCH, PAN, G-SOLVE per tipo (FOCUS, VERTEX, LENGTH, e, DIRECTX, SYMMETRY, CENTER, "
     "RADIUS, ASYMPT, X-ICEPT, Y-ICEPT), V-Window e Setup di Graph, file .pcconic",
     nullptr,
     // v1.27.0: V-Window, Setup e sfondo di Graph (GraphCore, Graph, Files); COPY di Modify scrive una riga
     // della lista di Graph (Functions).
     s::Expression | Ui | s::Solvers | s::Storage | Shell | s::Graph2D | s::GraphCore | s::Files | CasService | Core,
     d::Settings | d::Memory | d::View | d::Functions | d::Graph | d::Conic, CasLink, FXAI_SRC(Conic), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::ConicGraphs, "Conic Graphs", "9", rgb888To565(30, 140, 170), AppStatus::Planned,
     "Parabole, circonferenze, ellissi e iperboli in forma cartesiana, polare e parametrica",
     "Grafici di coniche non ancora implementati.",
     s::Expression | Ui | s::Solvers | s::Storage | s::Models | Shell | s::Graph2D, d::Settings | d::View, 0, nullptr, Plus},
#endif
    {AppId::Equation, "Equation", "A", rgb888To565(240, 140, 20), AppStatus::Available,
     "SIML (2-6 incognite) e POLY (grado 2-6) con coefficienti esatti e complessi, soluzioni esatte, molteplicita' e Infinitely Many Solutions; SOLVER su qualsiasi variabile con Lower/Upper; disequazioni (estensione)",
     nullptr, s::Expression | s::Exact | Ui | s::MathRender | s::RunCore | s::Solvers | s::Storage | s::EquationCore | CasService,
     d::Settings | d::Memory | d::Equation, CasLink, kEquationSrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.21.0: parita' con il capitolo 8 nei quattro linguaggi (docs/reports/ANALISI_FONTI_v1.21.0.md).
    {AppId::Program, "Program", "B", rgb888To565(170, 160, 20), AppStatus::Available,
     "Programmi C, C++, C# e Java interpretati dal sorgente, salvati come file standard sulla microSD (PICOCALC/CODE, progetti = cartelle, pacchetti Java = sottocartelle): gestore dei file (NEW dai modelli con password, EDIT, DEL, DEL-ALL, SEARCH, RENAME, COPY, MOVE, password con '*', RECENT; senza SD un file senza nome); editor con numeri di riga, evidenziazione, rientro, JUMP con MATCH, parentesi senza compagna in rosso, trova/sostituisci uno per volta o tutti, MENU dei costrutti e delle funzioni fx, CHAR, annulla; RUN e DEBUG passo passo con variabili, CALLS e punti d'interruzione; librerie in PICOCALC/LIB (LIB: INSTALL dal Wi-Fi o dalla SD, UPDATE, REMOVE, VERIFY); libreria fx; errori con file, riga e colonna",
     nullptr,
     s::Expression | Ui | s::Storage | Shell | s::TextEdit | s::StepTask | s::Binding | s::Interp | s::GraphCmd | s::Network | s::Hardware | CasService | Core,
     d::Settings | d::Memory | d::Lists | d::Program | RunDynaData, linkTo(AppId::Graph) | RunDynaLink, FXAI_SRC(Program), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Program, "Program", "B", rgb888To565(170, 160, 20), AppStatus::Planned,
     "Programmi in C, C++ e C# (sottoinsiemi interpretati, decisione della v1.15.0) che usano il motore, i comandi grafici e il workspace",
     "Interprete dei programmi C, C++ e C# non ancora integrato in una modalita'.",
     s::Expression | s::Exact | s::RunCore | Ui | s::Storage | s::Models | Shell | s::TextEdit | s::StepTask | s::Graph2D | s::Binding | s::Interp | s::GraphCmd,
     d::Settings | d::Memory | d::Lists | d::Functions | d::View, 0, nullptr, Plus},
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.28.0: parita' con il capitolo 7 (docs/reports/ANALISI_FONTI_v1.28.0.md, FN-01...FN-105).
    {AppId::Financial, "Financial", "C", rgb888To565(230, 190, 20), AppStatus::Available,
     "Interesse semplice (365/360), composto (n, I%, PV, PMT, FV, P/Y, C/Y con BGN/END), Cash Flow (NPV, IRR, PBP, NFV, List n), "
     "ammortamento (BAL, INT, PRN, \xCE\xA3INT, \xCE\xA3PRN), conversione APR/EFF, Cost/Sel/Margin, giorni e date (365/360), "
     "deprezzamento (SL, FP, SYD, DB con TABLE), obbligazioni (PRC, INT, CST, YLD, MEMO, Annual/Semi); GRAPH con TRACE e FORMAT, "
     "SET UP, funzioni di OPTN \xE2\x80\xBA FINANCE in Run-Matrix e Program, file .pcfin",
     nullptr,
     // v1.28.0: Label, Background e Fade I/O di Graph (GraphCore, Files, Graph); Csh = List n (Lists);
     // variabili TVM di VARS (modeVars, Strings).
     s::Expression | Ui | s::Storage | Shell | s::GraphCore | s::Files | Core, d::Settings | d::Memory | d::Strings | d::Lists | d::Graph | d::Financial, 0,
     FXAI_SRC(Financial), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Financial, "Financial", "C", rgb888To565(230, 190, 20), AppStatus::Planned,
     "Interesse semplice e composto (TVM), flussi di cassa, ammortamento, conversioni di tasso",
     "Calcoli finanziari (TVM, interessi) non ancora implementati.",
     s::Expression | Ui | s::Solvers | s::Storage | s::Models | Shell | s::Graph2D | s::Binding, d::Settings | d::Memory, 0, nullptr, Plus},
#endif
    {AppId::ECon4, "E-CON4", "D", rgb888To565(130, 40, 180), AppStatus::External,
     "Acquisizione dati da sensori esterni (data logger)",
     "Richiede un data logger esterno e il suo protocollo: non supportato dalla PicoCalc.",
     s::Widgets | s::Storage, d::Settings | d::Lists, 0, nullptr},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.31.0: parita' con il capitolo 13 (docs/reports/ANALISI_FONTI_v1.31.0.md, LNK-01...LNK-68).
    {AppId::Link, "Link", "E", rgb888To565(70, 140, 140), AppStatus::Available,
     "TRANSMIT e RECV di voci della memoria principale, file e cartelle con un PC o un'altra PicoCalc (cavo USB-C - USB-C), ripresa dei trasferimenti, disco USB con @MainMem, "
     "schermo dal vivo, WAKEUP, formato di CAPTURE, Examination; strumento tools/picocalc_link.py",
     nullptr,
     s::Widgets | s::Storage | s::Files | Shell | s::StepTask | Core, AllData, 0, FXAI_SRC(Link), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Link, "Link", "E", rgb888To565(70, 140, 140), AppStatus::Planned,
     "Trasferimento del workspace (formato proprio con CRC) via USB seriale verso un PC",
     "Trasferimento dati via USB/seriale non ancora implementato; il protocollo Link Casio non e' supportato.",
     s::Widgets | s::Storage | Shell | s::StepTask, AllData, 0, nullptr, Plus},
#endif
#if FXAI_SERVICE_MEMSYS
    // v1.31.0: parita' con i capitoli 11 (MEM-01...MEM-77) e 12 (SYS-01...SYS-35).
    {AppId::Memory, "Memory", "F", rgb888To565(70, 110, 170), AppStatus::Available,
     "MAIN con le voci della memoria principale e STRGMEM con i file della microSD: SELECT, COPY nelle due direzioni (file .pcmem), SEARCH, DELETE, cartelle, DETAIL con anteprima, "
     "BACKUP e ripristino, OPT",
     nullptr, s::Widgets | s::Storage | s::Files | Shell | s::StepTask | Core, AllData, LinkLink, kMemorySrc},
    {AppId::System, "System", "G", rgb888To565(60, 130, 150), AppStatus::Available,
     "Luminosita', risparmio energetico e riposo, lingue dei messaggi e dei menu, versioni, RESET selettivo, batteria, nome utente, aggiornamento; SET UP, Wi-Fi, relay AI, "
     "informazioni e diagnostica",
     nullptr, Ui | s::Network | s::Storage | s::Files | s::ModeShell | s::StepTask | s::Diag | s::Hardware | Core, AllData, 0, kSystemSrc},
#else
    {AppId::Memory, "Memory", "F", rgb888To565(70, 110, 170), AppStatus::Available,
     "Gestione della memoria: uso, cancellazione selettiva, salvataggio del workspace",
     nullptr, s::Widgets | s::Storage | s::Files | s::TypedFiles, AllData, 0, kMemorySrc},
    {AppId::System, "System", "G", rgb888To565(60, 130, 150), AppStatus::Available,
     "Impostazioni (SET UP), retroilluminazione, Wi-Fi, relay AI, informazioni su memoria e PSRAM, diagnostica e reset",
     nullptr, Ui | s::Network | s::Storage | s::Diag | s::Hardware, AllData /* RESET clears the whole workspace */, 0, kSystemSrc},
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.19.0: parita' completa con il capitolo 14 (docs/reports/ANALISI_FONTI_v1.19.0.md).
    {AppId::Geometry, "Geometry", "H", rgb888To565(50, 110, 210), AppStatus::Available,
     "Draw e Draw Spec (punti anche legati alle curve, segmenti, rette, semirette, vettori, circonferenze, archi, triangoli, isosceli, rettangoli, quadrati, poligoni, n-goni, f(x)), Construct e Transform legati ai genitori (grafo delle dipendenze), casella di misura con blocchi, misure incollate, testo, etichette, colori e linee, Undo/Redo, View, animazioni con traccia e tabella verso List/Statistics, file .pcgeo",
     nullptr,
     // Files: Pict 1-20 (Store/Recall Picture); MathCore: f(x) sempre in radianti;
     // Lists: STORE > LIST e STAT della tabella; StepTask: animazioni e risolutore.
     s::Expression | Ui | s::Storage | Shell | s::Files | s::MathCore | s::StepTask | CasService | Core, d::Settings | d::Memory | d::Lists | d::Geometry,
     linkTo(AppId::Statistics) | CasLink, FXAI_SRC(Geometry), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Geometry, "Geometry", "H", rgb888To565(50, 110, 210), AppStatus::Planned,
     "Costruzioni geometriche (punti, rette, circonferenze, poligoni) e misure",
     "Costruzioni geometriche interattive non ancora implementate.",
     s::Expression | Ui | s::MathCore | s::Storage | s::Models | Shell | s::StepTask | s::Graph2D, d::Settings | d::Memory, 0, nullptr, Plus},
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.30.0: parita' con il capitolo 15 (docs/reports/ANALISI_FONTI_v1.30.0.md, PP-01...PP-112).
    {AppId::PicturePlot, "Picture Plot", "I", rgb888To565(40, 170, 80), AppStatus::Available,
     "Punti su immagini .pcpict e flipbook .pcbook (un punto per fotogramma, PLAY), EDIT, colori e forme, Plot List con il tempo T, "
     "STORE/RECALL, AXTRANS T-Y/T-X con Switch, Cutout e P-LINK, REG e grafici Y= sopra l'immagine con TRACE, ZOOM, V-WIN, SKETCH, "
     "G-SOLVE, PAN, PICTURE e MODIFY di Graph, Fade I/O, SET UP, dati nel file compagno .pcplot",
     nullptr,
     // v1.30.0: la schermata e' la GraphApp ospitata (GraphHost: funzioni Y= di Graph, V-Window, SKETCH, PICTURE);
     // REG apre le schermate di StatisticsApp (StatSource); Files: immagini, flipbook e compagni a passi.
     s::Expression | Ui | s::Stats | s::Storage | s::Files | Shell | s::StepTask | s::Graph2D | s::GraphCore | Core,
     d::Settings | d::Memory | d::Lists | d::Functions | d::View | d::Graph | d::PicturePlot, linkTo(AppId::Graph) | linkTo(AppId::Statistics),
     FXAI_SRC(PicturePlot), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::PicturePlot, "Picture Plot", "I", rgb888To565(40, 170, 80), AppStatus::Planned,
     "Punti su un'immagine di sfondo, liste di coordinate e regressioni",
     "Picture Plot non ancora implementato.",
     s::Expression | Ui | s::Stats | s::Storage | s::Models | Shell | s::Graph2D, d::Settings | d::Lists | d::View, 0, nullptr, Plus},
#endif
    {AppId::Graph3D, "3D Graph", "J", rgb888To565(70, 60, 190), AppStatus::Available,
     "Fino a 3 grafici: modelli Line, Plane, Sphere, Cylinder, Cone, Z=, Param, Rot X/Y; V-Window 3D, Setup, FORMAT, 3D G-Mem e V-Mem, rotazione, zoom e viste, TRACE, G-Solve (CROSS, INTSECT, RELATION), SKETCH, PICTURE; z-buffer in PSRAM",
     nullptr, s::Expression | Ui | s::MathRender | s::Storage | s::Files | s::Graph3D | s::StepTask, d::Settings | d::Memory | d::Graph3D, 0, kGraph3DSrc},
#if FXAI_SERVICE_UNITS
    {AppId::Conversion, "Conversion", "K", rgb888To565(220, 90, 120), AppStatus::Available,
     "Convertitore completo: 77 grandezze e 771 unita' (le 106 della fx-CG50 in comune con Run-Matrix), prefissi SI e IEC, "
     "conversioni non lineari (dB, pH, AWG, L/100 km) e derivate (fotone, E=mc\xC2\xB2, kT, moli), 19 formati (basi, IEEE-754, romani, "
     "date, colori...), taglie e valute con tassi dell'utente; valore come espressione, risultato esatto quando possibile e in Ans",
     nullptr, s::Expression | s::Exact | Ui | s::Units, d::Settings | d::Memory, 0, kConversionSrc},
#else
    {AppId::Conversion, "Conversion", "K", rgb888To565(220, 90, 120), AppStatus::Available,
     "Conversioni di unita' (10 grandezze, prefissi SI); il risultato va in Ans",
     nullptr, s::Expression | Ui | s::Units, d::Settings | d::Memory, 0, kConversionSrc},
#endif
#if FXAI_BOARD_PICO_PLUS_2W
    {AppId::Python, "Python", "L", rgb888To565(40, 120, 180), AppStatus::Available,
     "MicroPython (cap. 17): script .py in PICOCALC/CODE/PY con RUN, OPEN, NEW, SHELL, DELETE, SEARCH; editor con FILE, SYMBOL, CHAR, COMMAND, OPERAT, JUMP, SEARCH e rientro automatico; CATALOG; SHELL con la storia; moduli math, random, casioplot (384x192), turtle, matplotl; import dalla cartella e da LIB/PY",
     nullptr,
     s::Widgets | s::Editor | s::Storage | Shell | s::TextEdit | s::StepTask | s::Hardware | s::Interp | CasService | Core, d::Settings | d::Python, 0, FXAI_SRC(Python), Plus},
#else   // Pico 2 W congelato: la voce della v1.16.0, identica
    {AppId::Python, "Python", "L", rgb888To565(40, 120, 180), AppStatus::Planned,
     "Script MicroPython con heap separato e output sul display",
     "Runtime MicroPython non integrato in questa build.",
     s::Widgets | s::Storage | s::Models | Shell | s::TextEdit | s::StepTask | s::Graph2D, d::Settings, 0, nullptr, Plus},
#endif
    {AppId::AiChat, "AI Chat", "M", rgb888To565(0, 150, 200), AppStatus::Available,
     "Conversazione con Claude o ChatGPT tramite relay HTTPS (nessuna chiave sul dispositivo)",
     nullptr, s::Widgets | s::Editor | s::Network | s::Storage, d::Settings | d::Chat, linkTo(AppId::System), kAiChatSrc},
    {AppId::Symbols, "Symbols", "N", rgb888To565(130, 60, 170), AppStatus::Available,
     "Guida di simboli e funzioni", nullptr, s::Widgets | s::Help, 0, 0, kSymbolsSrc},
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.18.0 (cap. 18): Base sul nucleo delle distribuzioni condiviso con il DIST di Statistics; v1.32.0: parita' completa (DS-01...DS-81).
    {AppId::Distribution, "Distribution", "O", rgb888To565(210, 100, 40), AppStatus::Available,
     "Otto distribuzioni (Binomial, Normal, Poisson, Geometric, Hypergeometric, Student-t, chi^2, F) con quattro Tail, grafico con la formula modificabile (ricalcolo e calcolo inverso), "
     "colori, SET UP, sfondo, PICTURE; estensioni: anteprima mentre si scrive, limiti con il cursore, tabella dei valori, striscia di eActivity e le 24 funzioni P.D, C.D e inverse con Data List",
     nullptr,
     s::Expression | Ui | s::Stats | s::Storage | s::GraphCore | s::Files | Shell | s::StepTask | Core, d::Settings | d::Memory | d::Lists | d::Graph | d::Distribution, 0, FXAI_SRC(Distribution), Plus},
    // v1.33.0: estensione (la fx-CG50 non ha un CAS), fase A di docs/reports/PROGETTO_CAS.md.
    {AppId::Cas, "CAS", "P", rgb888To565(120, 40, 60), AppStatus::Available,
     "Calcolo simbolico esatto con il motore Giac: semplificare, scomporre anche con piu' lettere, derivate, limiti, integrali, sviluppi, equazioni, disequazioni, sistemi, matrici con lettere, "
     "equazioni differenziali, numeri complessi; STUDY (studio di funzione con il grafico), STEPS (passaggi), CATALOG con gli esempi; collegamenti con Graph, Equation, Table, Run-Matrix, Conic Graphs, "
     "Geometry, eActivity, Python e Program; controllo automatico dei risultati",
     nullptr,
     s::Expression | Ui | s::Storage | s::Files | Shell | s::StepTask | s::GraphCore | s::MathCore | Core, d::Settings | d::Memory | d::Functions | d::Matrices | d::Cas,
     linkTo(AppId::Graph) | linkTo(AppId::Table), FXAI_SRC(Cas), Plus},
#endif
};

#if FXAI_SERVICE_PHYSCONST
const char* const kHExpression[] = {"expression.hpp", "expression_ast.hpp", "value.hpp", "calc_library.hpp", "physical_constants.hpp", nullptr};
#else
const char* const kHExpression[] = {"expression.hpp", "expression_ast.hpp", "value.hpp", "calc_library.hpp", nullptr};
#endif
const char* const kHExact[] = {"exact.hpp", nullptr};
const char* const kHEditor[] = {"natural_editor.hpp", "line_editor.hpp", nullptr};
const char* const kHRender[] = {"math_renderer.hpp", nullptr};
const char* const kHFormat[] = {"number_format.hpp", nullptr};
const char* const kHSolvers[] = {"solvers.hpp", nullptr};
#if FXAI_BOARD_PICO_PLUS_2W
const char* const kHStats[] = {"statistics.hpp", "stat_engine.hpp", "dist_core.hpp", "dist_math.hpp", nullptr};   // v1.18.0; dist_math v1.32.0
#else
const char* const kHStats[] = {"statistics.hpp", "dist_math.hpp", nullptr};
#endif
const char* const kHMathCore[] = {"math_engine.hpp", "limits.hpp", nullptr};
const char* const kHWidgets[] = {"ui_kit.hpp", "app_widgets.hpp", "graphics_engine.hpp", "font_renderer.hpp", nullptr};
const char* const kHNetwork[] = {"net.hpp", "ai_protocol.hpp", "ai_client.hpp", nullptr};
const char* const kHStorage[] = {"storage.hpp", nullptr};
#if FXAI_SERVICE_UNITS
const char* const kHUnits[] = {"units.hpp", "unit_formats.hpp", "point_a.hpp", nullptr};   // v1.22.1: l'unica tabella delle unita'
#else
const char* const kHUnits[] = {"point_a.hpp", nullptr};
#endif
#if FXAI_SERVICE_PHYSCONST
const char* const kHHelp[] = {"cheatsheet.hpp", "physical_constants.hpp", nullptr};   // v1.22.1: pagine COSTANTI
#else
const char* const kHHelp[] = {"cheatsheet.hpp", nullptr};
#endif
const char* const kHRunCore[] = {"run_matrix.hpp", nullptr};
const char* const kHModels[] = {"app_models.hpp", nullptr};
const char* const kHGraphCore[] = {"graph_model.hpp", "graph_engine.hpp", "graph_solve.hpp", "table_model.hpp", "graph_view.hpp", "limits.hpp", nullptr};
const char* const kHFiles[] = {"file_store.hpp", "graph_file.hpp", "pict.hpp", "csv_io.hpp", nullptr};
#if FXAI_SERVICE_OLDFLASH
// v1.24.0 (Plus): avviso e riga INT del controllo in sola lettura della flash vecchia.
#if FXAI_MODE_CAS
const char* const kHDiag[] = {"diagnostics.hpp", "old_flash.hpp", "cas_bench.hpp", nullptr};   // v1.33.0: DIAG › CAS
#else
const char* const kHDiag[] = {"diagnostics.hpp", "old_flash.hpp", nullptr};
#endif
#else
const char* const kHDiag[] = {"diagnostics.hpp", nullptr};
#endif
const char* const kHGraph3D[] = {"graph3d.hpp", "graph3d_model.hpp", "limits.hpp", nullptr};
const char* const kHGraphCmd[] = {"graph_commands.hpp", nullptr};
const char* const kHEquation[] = {"equation.hpp", nullptr};
#if FXAI_BOARD_PICO_PLUS_2W
const char* const kHCas[] = {"cas.hpp", nullptr};                                          // v1.34.0
#endif
const char* const kHTypedFiles[] = {"typed_files.hpp", nullptr};
const char* const kHModeShell[] = {"mode_shell.hpp", nullptr};
const char* const kHTextEdit[] = {"text_editor.hpp", nullptr};
const char* const kHStepTask[] = {"step_task.hpp", nullptr};
const char* const kHGraph2D[] = {"graph2d.hpp", nullptr};
const char* const kHBinding[] = {"binding.hpp", nullptr};
#if FXAI_BOARD_PICO_PLUS_2W
// v1.20.0: l'interprete con l'archivio CODE/LIB sulla SD e il gestore delle librerie.
const char* const kHInterp[] = {"program.hpp", "code_store.hpp", "lib_manager.hpp", "lib_fetch.hpp", nullptr};
#else
const char* const kHInterp[] = {"program.hpp", nullptr};
#endif
const char* const kHEActivity[] = {"eactivity.hpp", "limits.hpp", nullptr};
#if FXAI_BOARD_PICO_PLUS_2W
// v1.17.0: tutti i nuclei delle modalita' Base (l'architecture_test permette a
// ogni modalita' solo il proprio, modeCoreHeaders).
const char* const kHModeCore[] = {"spreadsheet.hpp", "dyna.hpp", "recursion.hpp", "conic.hpp", "program_mode.hpp", "financial.hpp",
                                  "link_protocol.hpp", "geometry.hpp", "picture_plot.hpp", "python_port.hpp", "python_files.hpp", "distribution.hpp", "graph_pictures.hpp", "mode_codec.hpp", "limits.hpp",
                                  // v1.31.0: Memory, System e Link
                                  "main_memory.hpp", "storage_browser.hpp", "system_state.hpp", "system_manager.hpp", "power_policy.hpp", "link_session.hpp",
                                  "usb_disk.hpp", "exam_mode.hpp", "memory_browser.hpp", "plus_services.hpp", "ui_language.hpp", nullptr};
#endif
const char* const kHHardware[] = {"board_config.hpp", "mem_pools.hpp", "psram.hpp", "limits.hpp", "system_info.hpp", "system_runtime.hpp", nullptr};
const ServiceInfo kServices[service::Count] = {
    {s::Expression, "Expression", kHExpression}, {s::Exact, "Exact", kHExact}, {s::Editor, "Editor", kHEditor},
    {s::MathRender, "MathRender", kHRender}, {s::Format, "Format", kHFormat}, {s::Solvers, "Solvers", kHSolvers},
    {s::Stats, "Stats", kHStats}, {s::MathCore, "MathCore", kHMathCore}, {s::Widgets, "Widgets", kHWidgets},
    {s::Network, "Network", kHNetwork}, {s::Storage, "Storage", kHStorage}, {s::Units, "Units", kHUnits},
    {s::Help, "Help", kHHelp}, {s::RunCore, "RunCore", kHRunCore}, {s::Models, "Models", kHModels},
    {s::GraphCore, "GraphCore", kHGraphCore}, {s::Files, "Files", kHFiles}, {s::Diag, "Diag", kHDiag},
    {s::Graph3D, "Graph3D", kHGraph3D}, {s::Hardware, "Hardware", kHHardware}, {s::GraphCmd, "GraphCmd", kHGraphCmd},
    {s::EquationCore, "EquationCore", kHEquation},
    {s::TypedFiles, "TypedFiles", kHTypedFiles}, {s::ModeShell, "ModeShell", kHModeShell},
    {s::TextEdit, "TextEdit", kHTextEdit}, {s::StepTask, "StepTask", kHStepTask},
    {s::Graph2D, "Graph2D", kHGraph2D, Plus}, {s::Binding, "Binding", kHBinding, Plus},
    {s::Interp, "Interp", kHInterp, Plus},
    {s::EActivityCore, "EActivityCore", kHEActivity},
#if FXAI_BOARD_PICO_PLUS_2W
    {s::ModeCore, "ModeCore", kHModeCore, Plus},
    {s::Cas, "Cas", kHCas, Plus},
#endif
};
const char* const kDataNames[data::Count] = {"settings", "memory", "history", "functions", "view", "table", "lists", "equation", "chat", "graph", "graph3d", "matrices", "strings", "eactivity",
#if FXAI_BOARD_PICO_PLUS_2W
                                             "sheet", "dyna", "recursion", "conic", "financial", "program", "link", "geometry", "pictplot", "python",
                                             "statistics", "distribution", "cas",
#endif
};
// Membri e metodi del workspace che non hanno il nome di una sezione (v1.11.0).
struct MemberSection { const char* member; std::uint32_t section; };
const MemberSection kMembers[] = {
    {"listNames", d::Lists}, {"listName", d::Lists}, {"setListName", d::Lists}, {"setList", d::Lists},
    {"checkListLength", d::Lists}, {"listFits", d::Lists}, {"listElements", d::Lists},
    // v1.12.0: List "QTY", List File 1-6, Str, function memory, variabili di sistema
    {"listByName", d::Lists}, {"selectListFile", d::Lists}, {"listFiles", d::Lists},
    {"setString", d::Strings}, {"functionMemories", d::Strings}, {"setFunctionMemory", d::Strings}, {"modeVars", d::Strings}, {"setRecursionFormula", d::Strings}, {"functionMemory", d::Strings},
    // Una variabile di sistema puo' essere della V-Window, di TABLE, di GRAPH (Xfct) o di Dyna/Recursion/TVM.
    {"storeSystemVariable", d::View | d::Table | d::Graph | d::Strings},
    {"statisticVariable", d::Settings | d::Lists}, {"pixelProbe", d::Graph},
#if FXAI_SERVICE_UNITS
    {"system", d::Settings},       // v1.31.0: SYSTEM (sezione 0x0003)
    {"conversion", d::Settings},   // v1.22.1: preferenze di CONVERSION (sezione 0x0113)
#endif
#if FXAI_MODE_RECURSION
    {"setRecursionTerm", d::Strings | d::Recursion},   // v1.24.0: formula an+1 di an (modeVars) o delle altre
#endif
#if FXAI_MODE_SPREADSHEET
    {"listsOfFile", d::Lists}, {"storeListColumns", d::Lists | d::StatData}, {"listDataColor", d::Lists}, {"listDataColors", d::Lists},   // v1.29.0: STORE e RECALL
#endif
};
} // namespace

namespace {
// ---- v1.15.0 (F1): risoluzione per scheda e per opzioni della build
constexpr bool compiledFlag(AppId id) noexcept {
    switch (id) {
    case AppId::EActivity: return features::kEActivity;
    case AppId::Spreadsheet: return features::kSpreadsheet;
    case AppId::DynaGraph: return features::kDynaGraph;
    case AppId::Recursion: return features::kRecursion;
    case AppId::ConicGraphs: return features::kConicGraphs;
    case AppId::Program: return features::kProgram;
    case AppId::Financial: return features::kFinancial;
    case AppId::Link: return features::kLink;
    case AppId::Geometry: return features::kGeometry;
    case AppId::PicturePlot: return features::kPicturePlot;
    case AppId::Python: return features::kPython;
#if FXAI_BOARD_PICO_PLUS_2W
    case AppId::Distribution: return features::kDistribution;
    case AppId::Cas: return features::kCas;
#endif
    default: return true;                  // modalita' della v1.14.0 ed estensioni: sempre compilate
    }
}
constexpr std::uint8_t kThisBoard = board::config::kIsPicoPlus2W ? boards::PicoPlus2W : boards::Pico2W;
constexpr const char* kBoardMissing = "Non disponibile sul Raspberry Pi Pico 2 W: richiede la Pimoroni Pico Plus 2 W (flash e RAM).";
constexpr AppInfo resolve(AppInfo a) noexcept {
    if ((a.boards & kThisBoard) == 0) {
        if (a.status != AppStatus::External) a.status = AppStatus::Planned;
        a.missing = kBoardMissing;
        a.sources = nullptr;
        a.links = 0;
    } else if (!compiledFlag(a.id) && isOpen(a.status)) {
        a.status = AppStatus::Planned;
        a.missing = "Modalita' esclusa da questa build (opzione FXAI_MODE disattivata).";
        a.sources = nullptr;
        a.links = 0;
    }
    return a;
}
struct ResolvedApps {
    AppInfo items[AppCount];
    constexpr ResolvedApps() : items{} { for (std::size_t i = 0; i < AppCount; ++i) items[i] = resolve(kApps[i]); }
};
constexpr ResolvedApps kResolved{};
} // namespace

const char* const kNotOnThisBoard = kBoardMissing;
std::uint8_t thisBoard() noexcept { return kThisBoard; }
bool modeCompiled(AppId id) noexcept { return compiledFlag(id); }
const AppInfo& declaredAppInfo(std::size_t index) noexcept { return kApps[index < AppCount ? index : 0]; }
bool serviceCompiled(std::uint32_t bit) noexcept {
    switch (bit) {
    case service::TypedFiles: return features::kTypedFiles;
    case service::ModeShell: return features::kModeShell;
    case service::TextEdit: return features::kTextEdit;
    case service::StepTask: return features::kStepTask;
    case service::Graph2D: return features::kGraph2D;
    case service::Binding: return features::kBinding;
    case service::Interp: return features::kInterp;
#if FXAI_BOARD_PICO_PLUS_2W
    case service::Cas: return features::kCas;
#endif
    default: return true;
    }
}

std::uint32_t dataSectionOfMember(const char* member) noexcept {
    if (!member) return 0;
    const std::string_view m(member);
    for (std::size_t i = 0; i < data::Count; ++i) if (m == kDataNames[i]) return 1u << i;
    for (const auto& e : kMembers) if (m == e.member) return e.section;
    return 0;
}

const AppInfo& appInfo(AppId id) noexcept {
    const auto i = static_cast<std::size_t>(id);
    return kResolved.items[i < AppCount ? i : 0];
}
const AppInfo& appInfoAt(std::size_t index) noexcept { return kResolved.items[index < AppCount ? index : 0]; }
const ServiceInfo& serviceInfo(std::size_t index) noexcept { return kServices[index < service::Count ? index : 0]; }
const char* dataSectionName(std::size_t index) noexcept { return kDataNames[index < data::Count ? index : 0]; }
#if FXAI_BOARD_PICO_PLUS_2W
const char* const* modeCoreHeaders(AppId id) noexcept {
    static const char* const sheet[] = {"spreadsheet.hpp", "spreadsheet_internal.hpp", "spreadsheet_ui.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const dyna[] = {"dyna.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const rec[] = {"recursion.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const conic[] = {"conic.hpp", "conic_math.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const prog[] = {"program_mode.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const fin[] = {"financial.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const link[] = {"link_protocol.hpp", "link_session.hpp", "usb_disk.hpp", "exam_mode.hpp", "main_memory.hpp", "storage_browser.hpp", "memory_browser.hpp",
                                       "plus_services.hpp", "ui_language.hpp", "code_store.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const mem[] = {"main_memory.hpp", "storage_browser.hpp", "memory_browser.hpp", "plus_services.hpp", "ui_language.hpp", "pict.hpp", "picture_plot.hpp",
                                      "system_state.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const system[] = {"system_state.hpp", "system_manager.hpp", "power_policy.hpp", "storage_browser.hpp", "main_memory.hpp", "memory_browser.hpp",
                                         "plus_services.hpp", "ui_language.hpp", "exam_mode.hpp", "lib_manager.hpp", "sha256.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const geo[] = {"geometry.hpp", "geometry_internal.hpp", "geometry_analytic.hpp", "conic_math.hpp", "geometry_ui.hpp",
                                      "exact.hpp", "mode_codec.hpp", "limits.hpp",
                                      // v1.29.0: STORE > S-SHT (14-64) scrive un file .pcsheet con il codificatore del
                                      // foglio; il foglio aperto di Spreadsheet (ws.sheet) non si tocca.
                                      "spreadsheet.hpp", nullptr};
    // v1.30.0: lo stato del controller in tre sorgenti (picture_plot_ui.hpp); i flipbook e i fotogrammi (pict.hpp).
    static const char* const pp[] = {"picture_plot.hpp", "picture_plot_ui.hpp", "pict.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const py[] = {"python_port.hpp", "python_files.hpp", "mode_codec.hpp", "limits.hpp", nullptr};
    static const char* const dm[] = {"distribution.hpp", "distribution_ui.hpp", "graph_pictures.hpp", "exam_mode.hpp", "ui_language.hpp", "mode_codec.hpp", "limits.hpp", nullptr};   // v1.32.0
    static const char* const cs[] = {"cas.hpp", "cas_expr.hpp", "cas_state.hpp", "cas_verify.hpp", "cas_ui.hpp", "cas_internal.hpp", "cas_steps.hpp", "cas_param.hpp", "cas_ode.hpp", "cas_help.hpp", "cas_port.hpp", "exact.hpp", "memory.hpp", "solvers.hpp", "exam_mode.hpp", "mode_codec.hpp", "limits.hpp", nullptr};   // v1.33.0
    static const char* const none[] = {nullptr};
    switch (id) {
    case AppId::Spreadsheet: return sheet;
    case AppId::DynaGraph: return dyna;
    case AppId::Recursion: return rec;
    case AppId::ConicGraphs: return conic;
    case AppId::Program: return prog;
    case AppId::Financial: return fin;
    case AppId::Link: return link;
    case AppId::Memory: return mem;
    case AppId::System: return system;
    case AppId::Geometry: return geo;
    case AppId::PicturePlot: return pp;
    case AppId::Python: return py;
    case AppId::Distribution: return dm;
    case AppId::Cas: return cs;
    default: return none;
    }
}
#endif
const char* statusName(AppStatus s) noexcept {
    switch (s) {
    case AppStatus::Available: return "Available";
    case AppStatus::Planned: return "Planned";
    case AppStatus::External: return "External";
    case AppStatus::Base: return "Base";
    }
    return "?";
}
} // namespace fx::app
