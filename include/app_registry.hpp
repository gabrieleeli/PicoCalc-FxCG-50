#pragma once
// Registry of the fx-CG50 style modes: one table that the launcher, the
// AppManager, the documentation (docs/APPLICATIONS_ARCHITECTURE.md) and the
// architecture test share. For every mode it declares its status, its
// responsibility, the shared services it is built on, the workspace sections
// it may access and the modes it may open directly. tests/architecture_test.cpp
// checks the sources against these declarations, so the separation between
// applications (graphs only in GRAPH, statistics only in STATISTICS, ...) is
// enforced rather than just documented.
#include "board_config.hpp"
#include <cstddef>
#include <cstdint>

namespace fx::app {

// Main-menu entries in fx-CG50 order (keys 1..9, A..K) plus project extensions.
enum class AppId : std::uint8_t {
    RunMatrix, Statistics, EActivity, Spreadsheet, Graph, DynaGraph, Table, Recursion,
    ConicGraphs, Equation, Program, Financial, ECon4, Link, Memory, System, Geometry,
    PicturePlot, Graph3D, Conversion, Python, AiChat, Symbols,
#if FXAI_BOARD_PICO_PLUS_2W
    // v1.18.0: in coda solo sulla Plus (id, sezioni e strisce delle altre modalita'
    // invariati; sul Pico 2 W congelato AppCount resta 23).
    Distribution,
    // v1.33.0: calcolo simbolico (id 24), in coda per la stessa ragione.
    Cas,
#endif
    Count, MainMenu = 0xFF
};
constexpr std::size_t AppCount = static_cast<std::size_t>(AppId::Count);

enum class AppStatus : std::uint8_t {
    Available,      // controller registered in the firmware (functions: docs/FEATURE_MATRIX.md)
    Planned,        // responsibilities, services and data model defined; controller not written yet
    External,       // depends on hardware or a proprietary protocol the PicoCalc does not have
    // v1.17.0: aperta e usabile (controller registrato) ma senza la parita'
    // completa con il manuale: nel menu si apre come una Available con un
    // piccolo segno sull'icona; `missing` dice cosa manca alla parita'.
    Base,
};
const char* statusName(AppStatus status) noexcept;
// v1.17.0: la modalita' ha un controller e si apre (Available o Base).
constexpr bool isOpen(AppStatus status) noexcept { return status == AppStatus::Available || status == AppStatus::Base; }

// Shared services: each exists once and every mode uses the same instance of the engine.
namespace service {
constexpr std::uint32_t Expression = 1u << 0;    // expression.hpp  parser -> AST -> valutatori (numeri, liste, matrici, vettori)
constexpr std::uint32_t Exact      = 1u << 1;    // exact.hpp       fractions, surds, multiples of pi
constexpr std::uint32_t Editor     = 1u << 2;    // natural_editor.hpp, line_editor.hpp
constexpr std::uint32_t MathRender = 1u << 3;    // math_renderer.hpp  2D layout of expressions/results
constexpr std::uint32_t Format     = 1u << 4;    // number_format.hpp  Norm/Fix/Sci/Eng, complex forms
constexpr std::uint32_t Solvers    = 1u << 5;    // solvers.hpp     polynomials, inequalities, f(x)=g(x)
constexpr std::uint32_t Stats      = 1u << 6;    // statistics.hpp  1/2-var, regressions, distributions, tests
constexpr std::uint32_t MathCore   = 1u << 7;    // math_engine.hpp matrices, vectors, bases, DMS, angle unit
constexpr std::uint32_t Widgets    = 1u << 8;    // ui_kit.hpp, app_widgets.hpp (forms, grids, lists)
constexpr std::uint32_t Network    = 1u << 9;    // net.hpp, ai_protocol.hpp (Wi-Fi/TLS relay)
constexpr std::uint32_t Storage    = 1u << 10;   // workspace record in flash (storage.hpp via Firmware)
constexpr std::uint32_t Units      = 1u << 11;   // unit tables (point_a.hpp; sulla Plus units.hpp e unit_formats.hpp, v1.22.1)
constexpr std::uint32_t Help       = 1u << 12;   // symbol guide (cheatsheet.hpp)
constexpr std::uint32_t RunCore    = 1u << 13;   // run_matrix.hpp  Run-Matrix calculation/history core
constexpr std::uint32_t Models     = 1u << 14;   // app_models.hpp  data models of the planned modes
constexpr std::uint32_t GraphCore  = 1u << 15;   // graph_model/graph_engine/graph_solve/table_model.hpp  plots, sampling, G-Solve, zoom, tables
constexpr std::uint32_t Files      = 1u << 16;   // file_store/graph_file/pict.hpp  microSD files, .pcgraph, .pcpict
constexpr std::uint32_t Diag       = 1u << 17;   // diagnostics.hpp  hardware self-tests (microSD, GRAPH timing, memory)
constexpr std::uint32_t Graph3D    = 1u << 18;   // graph3d.hpp, graph3d_model.hpp  3D Graph: model, geometry, meshes, z-buffer in PSRAM
constexpr std::uint32_t Hardware   = 1u << 19;   // board_config/mem_pools/psram/limits/system_info.hpp  board and memory state
// graph_commands.hpp: comandi grafici di Run-Matrix (Plot, F-Line, Graph Y=...)
// eseguiti sui dati di GRAPH (V-Window, SKETCH) che GRAPH poi disegna (v1.11.0).
constexpr std::uint32_t GraphCmd   = 1u << 20;
// equation.hpp: motore di EQUATION (v1.12.0): coefficienti esatti, SIML, POLY, SOLVER.
constexpr std::uint32_t EquationCore = 1u << 21;
// ---- v1.15.0 (M1): fondamenta comuni delle modalita'
constexpr std::uint32_t TypedFiles = 1u << 22;   // typed_files.hpp  file per tipo (EACT, PROG, SHEET, PY, GEOM, PPLOT) con intestazione e CRC
constexpr std::uint32_t ModeShell  = 1u << 23;   // mode_shell.hpp   pila di schermate, barra F1-F6, conferme, SET UP da tabella
constexpr std::uint32_t TextEdit   = 1u << 24;   // text_editor.hpp  editor di testo multiriga con limite per scheda
constexpr std::uint32_t StepTask   = 1u << 25;   // step_task.hpp    lavoro a passi interrompibile con AC ("Break")
constexpr std::uint32_t Graph2D    = 1u << 26;   // graph2d.hpp      grafico 2D condiviso, schermo diviso (solo Pico Plus 2 W)
constexpr std::uint32_t Binding    = 1u << 27;   // binding.hpp      variabili legate, celle, dipendenze (solo Pico Plus 2 W)
constexpr std::uint32_t Interp     = 1u << 28;   // program.hpp      nucleo dell'interprete C/C++/C# (solo Pico Plus 2 W)
// ---- v1.16.0 (M2)
constexpr std::uint32_t EActivityCore = 1u << 29;   // eactivity.hpp  documenti, righe, strisce, file .pceact (limite per scheda)
#if FXAI_BOARD_PICO_PLUS_2W
// ---- v1.17.0 (solo Pimoroni Pico Plus 2 W): il nucleo proprio di una modalita'
// Base (foglio, coniche, TVM...). Ogni modalita' puo' includere solo l'header
// del PROPRIO nucleo (modeCoreHeaders), non quello di un'altra modalita'.
constexpr std::uint32_t ModeCore   = 1u << 30;
// ---- v1.34.0: calcolo simbolico (cas.hpp) per le modalita' collegate al CAS. L'ultimo bit.
constexpr std::uint32_t Cas        = 1u << 31;
constexpr std::uint32_t Count      = 32;
#else
constexpr std::uint32_t ModeCore   = 0;          // Pico 2 W congelato: nessuna modalita' nuova
constexpr std::uint32_t Count      = 30;
#endif
} // namespace service

// v1.15.0 (F1): schede su cui una modalita' o un servizio possono esistere.
namespace boards {
constexpr std::uint8_t PicoPlus2W = 1u << 0;     // Pimoroni Pico Plus 2 W (16 MB flash, 8 MB PSRAM)
constexpr std::uint8_t Pico2W     = 1u << 1;     // Raspberry Pi Pico 2 W (4 MB flash, senza PSRAM)
constexpr std::uint8_t Both       = PicoPlus2W | Pico2W;
} // namespace boards
// Bit della scheda di questa build.
std::uint8_t thisBoard() noexcept;
// Testo mostrato al posto di una modalita' che non esiste su questa scheda.
extern const char* const kNotOnThisBoard;

// Sections of fx::Workspace, the only channel through which modes exchange data.
namespace data {
constexpr std::uint32_t Settings  = 1u << 0;     // angle, display, complex, Frac Result, network
constexpr std::uint32_t Memory    = 1u << 1;     // A-Z, Ans, PreAns (with exact forms)
constexpr std::uint32_t History   = 1u << 2;     // Run-Matrix history
constexpr std::uint32_t Functions = 1u << 3;     // Y1..Y6 and their types
constexpr std::uint32_t View      = 1u << 4;     // V-Window
constexpr std::uint32_t Table     = 1u << 5;     // Table range
constexpr std::uint32_t Lists     = 1u << 6;     // List 1..26 e i loro sottonomi
constexpr std::uint32_t Equation  = 1u << 7;     // Equation coefficients and solver
constexpr std::uint32_t Chat      = 1u << 8;     // AI conversation
constexpr std::uint32_t Graph     = 1u << 9;     // GRAPH Setup, V-Window/graph memories, sketches, project
constexpr std::uint32_t Graph3D   = 1u << 10;    // 3D Graph functions, 3D V-Window, Setup, 3D G-Mem / V-Mem
constexpr std::uint32_t Matrices  = 1u << 11;    // Mat A-Z, Vct A-Z, MatAns, VctAns, ListAns
constexpr std::uint32_t Strings   = 1u << 12;    // v1.12.0: Str 1-20, function memory f1-f20, variabili di Dyna/Recursion/TVM
constexpr std::uint32_t EActivity = 1u << 13;    // v1.16.0: stato di eActivity (cartella, memorie salvate durante documenti e strisce)
// v1.17.0: lo stato delle modalita' Base, solo sulla Pimoroni Pico Plus 2 W (sul
// Pico 2 W congelato i bit valgono 0 e le sezioni non esistono).
#if FXAI_BOARD_PICO_PLUS_2W
#define FXAI_PLUS_DATA(n) (1u << (n))
#else
#define FXAI_PLUS_DATA(n) 0u
#endif
constexpr std::uint32_t Sheet       = FXAI_PLUS_DATA(14);   // foglio di Spreadsheet aperto
constexpr std::uint32_t Dyna        = FXAI_PLUS_DATA(15);   // funzione e impostazioni di Dyna Graph
constexpr std::uint32_t Recursion   = FXAI_PLUS_DATA(16);   // formule e impostazioni di Recursion
constexpr std::uint32_t Conic       = FXAI_PLUS_DATA(17);   // modello e coefficienti di Conic Graphs
constexpr std::uint32_t Financial   = FXAI_PLUS_DATA(18);   // impostazioni e dati di Financial
constexpr std::uint32_t Program     = FXAI_PLUS_DATA(19);   // ultimo programma di Program
constexpr std::uint32_t Link        = FXAI_PLUS_DATA(20);   // ultimo trasferimento di Link
constexpr std::uint32_t Geometry    = FXAI_PLUS_DATA(21);   // costruzione aperta di Geometry
constexpr std::uint32_t PicturePlot = FXAI_PLUS_DATA(22);   // sfondo e punti di Picture Plot
constexpr std::uint32_t Python      = FXAI_PLUS_DATA(23);   // ultimo script di Python
// v1.18.0: StatGraph, SET, SET UP, colori/formule delle liste e risultati di
// Statistics (sezione 0x0101); stato della modalita' Distribution (0x0117).
constexpr std::uint32_t StatData     = FXAI_PLUS_DATA(24);
constexpr std::uint32_t Distribution = FXAI_PLUS_DATA(25);
constexpr std::uint32_t Cas          = FXAI_PLUS_DATA(26);   // v1.33.0: cronologia e definizioni del CAS (0x0118)
#undef FXAI_PLUS_DATA
constexpr std::uint32_t Count     = FXAI_BOARD_PICO_PLUS_2W ? 27 : 14;
} // namespace data

constexpr std::uint32_t linkTo(AppId id) noexcept { return 1u << static_cast<unsigned>(id); }

// Sezione dei dati (bit di data::) a cui appartiene un membro o un metodo del
// workspace usato dalle applicazioni ("lists", "listNames", "setList"...);
// 0 per i nomi che non sono una sezione. Il test di architettura confronta
// ogni accesso `ws.<nome>` dei sorgenti con le sezioni dichiarate.
std::uint32_t dataSectionOfMember(const char* member) noexcept;

struct AppInfo {
    AppId id;
    const char* name;           // main menu caption
    const char* key;            // direct access key on the main menu
    std::uint16_t color;        // icon colour
    AppStatus status;
    const char* role;           // responsibility of the mode
    const char* missing;        // what is missing, non-null while the mode is not available
    std::uint32_t services;     // service:: bits (planned services for modes not available yet)
    std::uint32_t data;         // data:: sections the sources may access
    std::uint32_t links;        // linkTo() bits: modes this one may open directly
    const char* const* sources; // implementation files relative to the repository (nullptr-terminated)
    // v1.15.0 (F1): schede su cui la modalita' puo' esistere (boards::). Su
    // un'altra scheda, o quando la sua opzione FXAI_MODE_<NOME> e' spenta, il
    // registro la risolve in Planned senza sorgenti ne' collegamenti.
    std::uint8_t boards{boards::Both};
};
// Voce del registro risolta per la scheda e le opzioni di questa build.
const AppInfo& appInfo(AppId id) noexcept;
const AppInfo& appInfoAt(std::size_t index) noexcept;
// Voce come e' scritta nella tabella, prima della risoluzione (architecture_test).
const AppInfo& declaredAppInfo(std::size_t index) noexcept;
// Valore della definizione FXAI_MODE_<NOME> della modalita' (1 per le modalita'
// che non hanno un'opzione: quelle della v1.14.0 e le estensioni).
bool modeCompiled(AppId id) noexcept;
#if FXAI_BOARD_PICO_PLUS_2W
// v1.17.0: header del nucleo proprio della modalita' (service::ModeCore),
// nullptr-terminato; nessuno per le modalita' che non ne hanno.
const char* const* modeCoreHeaders(AppId id) noexcept;
#endif

struct ServiceInfo {
    std::uint32_t bit;
    const char* name;
    const char* const* headers;  // headers that provide the service (nullptr-terminated)
    std::uint8_t boards{boards::Both};   // v1.15.0: schede su cui il servizio esiste
};
// v1.15.0: true se il servizio e' compilato in questa build (FXAI_SERVICE_<NOME>).
bool serviceCompiled(std::uint32_t bit) noexcept;
const ServiceInfo& serviceInfo(std::size_t index) noexcept;   // index < service::Count
const char* dataSectionName(std::size_t index) noexcept;       // index < data::Count, "ws.<name>"
} // namespace fx::app
