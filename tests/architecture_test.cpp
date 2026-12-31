// Architecture test: the application registry (app_registry.hpp) is checked
// against the real sources and the real firmware:
//  - every Available mode has a registered controller, every other mode opens
//    the explicit "not available" screen (no fake applications);
//  - each mode's sources include only the headers of the shared services it
//    declares, access only the workspace sections it declares and open only
//    the modes it declares (data is exchanged through the workspace);
//  - Run-Matrix shows calculations and results only: no graph, statistics,
//    table or conversion code;
//  - engine headers never depend on the application/UI layer, and the
//    header graph has no cycles;
//  - the data models of the planned modes validate as specified.
#include "app_models.hpp"
#include "app_registry.hpp"
#include "apps.hpp"
#include "board_host.hpp"
#include "board_platform.hpp"
#include "board_port.hpp"
#include "firmware.hpp"
#include "test_util.hpp"
#include <cstring>
#include <filesystem>
#include <fstream>
#include <functional>
#include <map>
#include <algorithm>
#include <set>
#include <sstream>
#include <string>
#include <vector>

#ifndef FXAI_SOURCE_ROOT
#error "FXAI_SOURCE_ROOT must point to the repository root"
#endif
#ifndef FXAI_COMPILED_SOURCES
#error "FXAI_COMPILED_SOURCES must list the sources compiled for this board (tests/CMakeLists.txt)"
#endif

using namespace fx;
using namespace fx::app;

namespace {
const std::string kRoot = FXAI_SOURCE_ROOT;
const char* const kIdNames[AppCount] = {"RunMatrix", "Statistics", "EActivity", "Spreadsheet", "Graph", "DynaGraph", "Table",
    "Recursion", "ConicGraphs", "Equation", "Program", "Financial", "ECon4", "Link", "Memory", "System", "Geometry",
    "PicturePlot", "Graph3D", "Conversion", "Python", "AiChat", "Symbols",
#if FXAI_BOARD_PICO_PLUS_2W
    "Distribution",                                           // v1.18.0, solo Plus
    "Cas",                                                    // v1.33.0, solo Plus
#endif
};

std::string readFile(const std::string& relative) {
    std::ifstream in(kRoot + "/" + relative, std::ios::binary);
    std::stringstream ss; ss << in.rdbuf();
    return ss.str();
}
std::string activeCode(const std::string& s);
// Removes // and /* */ comments and string literals so that words in comments do not count.
std::string codeOnly(const std::string& s) {
    std::string out; out.reserve(s.size());
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s.compare(i, 2, "//") == 0) { while (i < s.size() && s[i] != '\n') ++i; out += '\n'; continue; }
        if (s.compare(i, 2, "/*") == 0) { const auto e = s.find("*/", i + 2); i = e == std::string::npos ? s.size() : e + 1; continue; }
        if (s[i] == '"' && (i == 0 || s[i - 1] != '\'')) {
            // keep #include "x" intact, drop other string contents
            const auto lineStart = s.rfind('\n', i);
            const bool include = s.compare(lineStart == std::string::npos ? 0 : lineStart + 1, 8, "#include") == 0;
            std::size_t j = i + 1;
            while (j < s.size() && s[j] != '"') { if (s[j] == '\\') ++j; ++j; }
            out += include ? s.substr(i, j - i + 1) : "\"\"";
            i = j; continue;
        }
        out += s[i];
    }
    return activeCode(out);
}
// v1.22.1: le righe dentro #if/#else delle opzioni di questa build (scheda e
// servizi solo Plus) che il preprocessore toglie non contano: sul Pico 2 W
// congelato non c'e' il codice della Plus e viceversa. Le direttive restano;
// le condizioni che non sono un nome della tabella tengono entrambi i rami.
int buildFlag(const std::string& name) {
    struct F { const char* name; int value; };
    static const F flags[] = {
#if FXAI_BOARD_PICO_PLUS_2W
        {"FXAI_BOARD_PICO_PLUS_2W", 1}, {"FXAI_BOARD_PICO2W", 0},
#else
        {"FXAI_BOARD_PICO_PLUS_2W", 0}, {"FXAI_BOARD_PICO2W", 1},
#endif
        {"FXAI_SERVICE_UNITS", FXAI_SERVICE_UNITS}, {"FXAI_SERVICE_PHYSCONST", FXAI_SERVICE_PHYSCONST},
        {"FXAI_SERVICE_GRAPHPARITY", FXAI_SERVICE_GRAPHPARITY},
        {"FXAI_SERVICE_OLDFLASH", FXAI_SERVICE_OLDFLASH},   // v1.24.0
#if FXAI_SERVICE_MEMSYS
        {"FXAI_SERVICE_MEMSYS", 1},                         // v1.31.0: Memory, System e Link (solo Plus) nei file comuni
#else
        {"FXAI_SERVICE_MEMSYS", 0},
#endif
#if FXAI_MODE_CAS
        {"FXAI_MODE_CAS", 1},                               // v1.33.0: CAS (solo Plus) nei file comuni
#else
        {"FXAI_MODE_CAS", 0},
#endif
#if FXAI_MODE_RECURSION
        {"FXAI_MODE_RECURSION", 1},                         // v1.24.0: Recursion (solo Plus) nei file comuni
#else
        {"FXAI_MODE_RECURSION", 0},
#endif
#if FXAI_MODE_CONICGRAPHS
        {"FXAI_MODE_CONICGRAPHS", 1},                       // v1.27.0: Conic Graphs (solo Plus) nei file comuni
#else
        {"FXAI_MODE_CONICGRAPHS", 0},
#endif
#if FXAI_MODE_FINANCIAL
        {"FXAI_MODE_FINANCIAL", 1},                         // v1.28.0: Financial (solo Plus) nei file comuni
#else
        {"FXAI_MODE_FINANCIAL", 0},
#endif
#if FXAI_MODE_SPREADSHEET
        {"FXAI_MODE_SPREADSHEET", 1},                       // v1.29.0: Spreadsheet (solo Plus) nei file comuni
#else
        {"FXAI_MODE_SPREADSHEET", 0},
#endif
#if FXAI_MODE_DYNAGRAPH
        {"FXAI_MODE_DYNAGRAPH", 1},                         // v1.26.0: Dyna Graph (solo Plus) nei file comuni
#else
        {"FXAI_MODE_DYNAGRAPH", 0},
#endif
#if FXAI_MODE_PICTUREPLOT
        {"FXAI_MODE_PICTUREPLOT", 1},                       // v1.30.0: Picture Plot (solo Plus) nei file comuni
#else
        {"FXAI_MODE_PICTUREPLOT", 0},
#endif
    };
    for (const auto& f : flags) if (name == f.name) return f.value;
    return -1;
}
std::string activeCode(const std::string& s) {
    std::string out;
    std::vector<int> stack;   // per #if: 1 ramo attivo, 0 inattivo, -1 sconosciuto (entrambi)
    auto live = [&] { for (int v : stack) if (v == 0) return false; return true; };
    std::size_t i = 0;
    while (i < s.size()) {
        std::size_t e = s.find('\n', i);
        if (e == std::string::npos) e = s.size();
        std::string line = s.substr(i, e - i);
        std::size_t t = line.find_first_not_of(" \t");
        const std::string d = t == std::string::npos ? std::string() : line.substr(t);
        auto word = [&](std::size_t from) {
            std::size_t a = d.find_first_not_of(" \t", from), b = a;
            while (b < d.size() && (std::isalnum(static_cast<unsigned char>(d[b])) || d[b] == '_' || d[b] == '!')) ++b;
            return a == std::string::npos ? std::string() : d.substr(a, b - a);
        };
        if (d.rfind("#if ", 0) == 0 || d.rfind("#ifdef ", 0) == 0 || d.rfind("#ifndef ", 0) == 0) {
            std::string w = word(d.find(' '));
            const bool neg = d.rfind("#ifndef", 0) == 0 || (!w.empty() && w[0] == '!');
            if (!w.empty() && w[0] == '!') w.erase(0, 1);
            const int f = buildFlag(w);
            const bool simple = d.find("&&") == std::string::npos && d.find("||") == std::string::npos;
            stack.push_back(f < 0 || !simple ? -1 : ((f != 0) != neg ? 1 : 0));
        } else if (d.rfind("#elif", 0) == 0) {
            if (!stack.empty()) stack.back() = -1;
        } else if (d.rfind("#else", 0) == 0) {
            if (!stack.empty() && stack.back() >= 0) stack.back() = 1 - stack.back();
        } else if (d.rfind("#endif", 0) == 0) {
            if (!stack.empty()) stack.pop_back();
            out += line;
        }
        const bool conditional = d.rfind("#if", 0) == 0 || d.rfind("#el", 0) == 0;
        if (d.rfind("#endif", 0) != 0) out += (conditional || live()) ? line : std::string();
        out += '\n';
        i = e + 1;
    }
    return out;
}
std::vector<std::string> includesOf(const std::string& code) {
    std::vector<std::string> out;
    std::size_t p = 0;
    while ((p = code.find("#include \"", p)) != std::string::npos) {
        const auto b = p + 10, e = code.find('"', b);
        out.push_back(code.substr(b, e - b));
        p = e;
    }
    return out;
}
bool identChar(char c) { return std::isalnum(static_cast<unsigned char>(c)) || c == '_'; }
std::set<std::string> workspaceSections(const std::string& code) {
    std::set<std::string> out;
    std::size_t p = 0;
    while ((p = code.find("ws.", p)) != std::string::npos) {
        if (p > 0 && identChar(code[p - 1])) { p += 3; continue; }
        std::size_t e = p + 3;
        while (e < code.size() && identChar(code[e])) ++e;
        out.insert(code.substr(p + 3, e - p - 3));
        p = e;
    }
    return out;
}
std::set<std::string> openedApps(const std::string& code) {
    std::set<std::string> out;
    std::size_t p = 0;
    while ((p = code.find("open(AppId::", p)) != std::string::npos) {
        std::size_t e = p + 12;
        while (e < code.size() && identChar(code[e])) ++e;
        out.insert(code.substr(p + 12, e - p - 12));
        p = e;
    }
    return out;
}
std::set<std::string> allowedHeaders(const AppInfo& info) {
    std::set<std::string> h = {"apps.hpp", "app.hpp", "app_widgets.hpp"};
    for (std::size_t i = 0; i < service::Count; ++i) {
        const ServiceInfo& s = serviceInfo(i);
        if ((info.services & s.bit) == 0) continue;
#if FXAI_BOARD_PICO_PLUS_2W
        // v1.17.0: ModeCore permette solo il nucleo della modalita' stessa.
        if (s.bit == service::ModeCore) { for (const char* const* p = modeCoreHeaders(info.id); *p; ++p) h.insert(*p); continue; }
#endif
        for (const char* const* p = s.headers; *p; ++p) h.insert(*p);
    }
    return h;
}
std::uint16_t press(std::uint8_t code, std::uint8_t state = 1) { return static_cast<std::uint16_t>((state << 8) | code); }
} // namespace

// v1.36.0: il CAS escluso dal build (tests/test_modes_off.sh); sul Pico 2 W il servizio non c'e'.
bool casExcluded(const std::string& service) {
#if FXAI_BOARD_PICO_PLUS_2W
    return service == "Cas" && !modeCompiled(AppId::Cas);
#else
    (void)service;
    return false;
#endif
}
int main() {
    // ---------------------------------------------------------------- registry consistency
    std::set<std::string> keys, names;
    for (std::size_t i = 0; i < AppCount; ++i) {
        const AppInfo& a = appInfoAt(i);
        CHECK(static_cast<std::size_t>(a.id) == i);
        CHECK(keys.insert(a.key).second && names.insert(a.name).second);
        CHECK(a.role && std::strlen(a.role) > 10);
        CHECK(a.services != 0 && (a.data >> data::Count) == 0);
        // v1.17.0: Available e Base hanno un controller e i sorgenti; solo
        // Available (parita' completa) non ha la voce `missing`.
        const bool open = isOpen(a.status);
        CHECK(open == (a.sources != nullptr));
        CHECK((a.status == AppStatus::Available) == (a.missing == nullptr));
        if (!open) CHECK(a.links == 0);
        for (std::size_t j = 0; j < AppCount; ++j)
            if (a.links & linkTo(static_cast<AppId>(j))) CHECK(isOpen(appInfoAt(j).status));
        if (a.sources) for (const char* const* s = a.sources; *s; ++s) CHECK(std::filesystem::exists(kRoot + "/" + *s));
    }
    // Every service is backed by existing headers.
    for (std::size_t i = 0; i < service::Count; ++i)
        for (const char* const* h = serviceInfo(i).headers; *h; ++h) CHECK(std::filesystem::exists(kRoot + "/include/" + *h));

    // ---------------------------------------------------------------- v1.15.0 (F1): modalita' e servizi per scheda
    {
        std::set<std::string> compiled;
        {
            const std::string list = FXAI_COMPILED_SOURCES;
            std::size_t p = 0;
            while (p <= list.size()) {
                const std::size_t e = list.find(',', p);
                const std::string item = list.substr(p, e == std::string::npos ? std::string::npos : e - p);
                if (!item.empty()) compiled.insert(item);
                if (e == std::string::npos) break;
                p = e + 1;
            }
        }
        CHECK(compiled.count("src/app_registry.cpp") == 1 && compiled.size() > 60);
        const std::uint8_t board = thisBoard();
        CHECK(board == boards::PicoPlus2W || board == boards::Pico2W);
        for (std::size_t i = 0; i < AppCount; ++i) {
            const AppInfo& decl = declaredAppInfo(i);
            const AppInfo& a = appInfoAt(i);
            CHECK(decl.boards != 0 && (decl.boards & ~boards::Both) == 0);
            const bool onBoard = (decl.boards & board) != 0;
            if (!onBoard) {
                ::testutil::report(!isOpen(a.status) && a.sources == nullptr && a.links == 0 &&
                                   a.missing && std::string(a.missing) == kNotOnThisBoard,
                                   "mode not on this board is Planned with the board text", decl.name, 0, decl.name);
                ::testutil::report(!modeCompiled(decl.id), "FXAI_MODE off on a board the registry excludes", decl.name, 0, decl.name);
            }
            if (isOpen(a.status)) {
                ::testutil::report(onBoard && modeCompiled(a.id), "Available/Base only where compiled", a.name, 0, a.name);
                for (const char* const* src = a.sources; *src; ++src)
                    ::testutil::report(compiled.count(*src) == 1, "sources of an Available mode are compiled", *src, 0, a.name);
                for (std::size_t k = 0; k < service::Count; ++k) {
                    const ServiceInfo& sv = serviceInfo(k);
                    if (a.services & sv.bit)
                        ::testutil::report(serviceCompiled(sv.bit) && (sv.boards & board) != 0, "services of an Available mode exist on the board", a.name, 0, sv.name);
                }
            } else if (decl.sources) {
                // Una modalita' non disponibile qui non porta i propri controller nell'immagine.
                for (const char* const* src = decl.sources; *src; ++src)
                    if (std::string(*src).find("src/apps/") == 0)
                        ::testutil::report(compiled.count(*src) == 0, "controllers of an excluded mode are not compiled", *src, 0, decl.name);
            }
        }
        // Servizi: compilati esattamente sulle schede del registro, con i loro sorgenti.
        const std::map<std::uint32_t, std::vector<std::string>> serviceSources = {
            {service::TypedFiles, {"src/typed_files.cpp"}}, {service::ModeShell, {"src/apps/mode_shell.cpp"}},
            {service::TextEdit, {"src/text_editor.cpp"}}, {service::StepTask, {"src/step_task.cpp"}},
            {service::Graph2D, {"src/graph2d.cpp"}}, {service::Binding, {"src/binding.cpp"}},
            {service::Interp, {"src/coroutine.cpp", "src/program_lex.cpp", "src/program_parse.cpp", "src/program_parse_cs.cpp", "src/program_parse_java.cpp", "src/program_compile.cpp", "src/program_compile_decl.cpp", "src/program_compile_stmt.cpp", "src/program_compile_expr.cpp", "src/program_compile_call.cpp", "src/program_natives.cpp", "src/program_vm.cpp", "src/program_heap.cpp", "src/program_format.cpp", "src/program_lib.cpp", "src/program_lib_c.cpp", "src/program_lib_cpp.cpp", "src/program_lib_cs.cpp", "src/program_fx.cpp", "src/program_project.cpp", "src/sha256.cpp", "src/json_lite.cpp", "src/lib_manager.cpp", "src/lib_fetch.cpp", "src/code_store.cpp"}}};
        for (std::size_t k = 0; k < service::Count; ++k) {
            const ServiceInfo& sv = serviceInfo(k);
            CHECK(sv.boards != 0 && (sv.boards & ~boards::Both) == 0);
            ::testutil::report(serviceCompiled(sv.bit) == ((sv.boards & board) != 0) || casExcluded(sv.name), "service compiled exactly on its boards", sv.name, 0, sv.name);
            const auto it = serviceSources.find(sv.bit);
            if (it == serviceSources.end()) continue;
            for (const std::string& src : it->second) {
                CHECK(std::filesystem::exists(kRoot + "/" + src));
                ::testutil::report((compiled.count(src) == 1) == serviceCompiled(sv.bit), "service sources compiled with the service", src.c_str(), 0, sv.name);
            }
        }
        // v1.16.0: le modalita' della v1.14.0 piu' eActivity su entrambe le schede.
        // Il Raspberry Pi Pico 2 W e' CONGELATO alla v1.16.0: questo controllo
        // fallisce se una versione successiva cambia le sue modalita' Available.
        // Sulla Pimoroni Pico Plus 2 W le milestone M3-M14 ne aggiungono altre.
        const std::set<AppId> v116 = {AppId::RunMatrix, AppId::Statistics, AppId::EActivity, AppId::Graph, AppId::Table, AppId::Equation,
                                      AppId::Memory, AppId::System, AppId::Graph3D, AppId::Conversion, AppId::AiChat, AppId::Symbols};
        std::set<AppId> available;
        // v1.17.0: l'insieme congelato e' quello delle modalita' APERTE (Available
        // o Base): sul Pico 2 W nessuna modalita' Base, nessuna Available nuova.
        for (std::size_t i = 0; i < AppCount; ++i) if (isOpen(appInfoAt(i).status)) available.insert(appInfoAt(i).id);
        if (thisBoard() == boards::Pico2W) {
            ::testutil::report(available == v116, "Pico 2 W frozen at v1.16.0 (open modes)", "tests/architecture_test.cpp", 0, "Pico2W");
            for (std::size_t i = 0; i < AppCount; ++i)
                ::testutil::report(appInfoAt(i).status != AppStatus::Base, "no Base mode on the frozen Pico 2 W", appInfoAt(i).name, 0, "Pico2W");
        } else {
            // con una modalita' esclusa dal build (tests/test_modes_off.sh) quella non c'e'
            CHECK(std::includes(available.begin(), available.end(), v116.begin(), v116.end()) || !modeCompiled(AppId::EActivity));
            // Sulla Plus le modalita' della v1.16.0 restano Available (Statistics compresa:
            // la sua parita' completa e' la v1.18.0) e le modalita' nuove sono Base.
            for (AppId id : v116) CHECK(appInfo(id).status == AppStatus::Available || !modeCompiled(id));
            // v1.19.0: Geometry esce dalle Base (parita' completa con il capitolo 14).
            // v1.21.0: Program esce dalle Base (capitolo 8 nei quattro linguaggi, Java compreso).
            // v1.22.0: Python esce dalle Base (capitolo 17: script in CODE/PY, CATALOG, moduli, import).
            // v1.24.0: Recursion esce dalle Base (sezioni 5-45...5-49, RC-01...RC-39).
            // v1.26.0: Dyna Graph esce dalle Base (sezioni 5-42...5-44, DG-01...DG-40).
            // v1.27.0: Conic Graphs esce dalle Base (5-48/5-49, 5-59...5-61, Modify 5-36...5-38; CG-01...CG-75).
            // v1.28.0: Financial esce dalle Base (capitolo 7; FN-01...FN-105).
            // v1.29.0: Spreadsheet esce dalle Base (capitolo 9; SS-01...SS-134).
            // v1.30.0: Picture Plot esce dalle Base (capitolo 15; PP-01...PP-112).
            // v1.31.0: Link esce dalle Base (capitolo 13 ed Examination; LNK-01...LNK-68); Memory e System
            // sono alla parita' dei capitoli 11 e 12 (MEM-01...MEM-77, SYS-01...SYS-35).
            for (AppId id : {AppId::Link, AppId::Memory, AppId::System})
                ::testutil::report((appInfo(id).status == AppStatus::Available && appInfo(id).missing == nullptr && (appInfo(id).services & service::ModeShell)) || !modeCompiled(id),
                                   "v1.31.0 Memory, System e Link sono Available", appInfo(id).name, 0, "Plus");
            ::testutil::report(appInfo(AppId::Geometry).status == AppStatus::Available || !modeCompiled(AppId::Geometry), "v1.19.0 Geometry e' Available", "Geometry", 0, "Plus");
            ::testutil::report((appInfo(AppId::Recursion).status == AppStatus::Available && appInfo(AppId::Recursion).missing == nullptr) ||
                               !modeCompiled(AppId::Recursion), "v1.24.0 Recursion e' Available", "Recursion", 0, "Plus");
            ::testutil::report((appInfo(AppId::DynaGraph).status == AppStatus::Available && appInfo(AppId::DynaGraph).missing == nullptr &&
                                (appInfo(AppId::DynaGraph).services & service::StepTask) && (appInfo(AppId::DynaGraph).data & data::Functions)) ||
                               !modeCompiled(AppId::DynaGraph), "v1.26.0 Dyna Graph e' Available", "Dyna Graph", 0, "Plus");
            ::testutil::report((appInfo(AppId::ConicGraphs).status == AppStatus::Available && appInfo(AppId::ConicGraphs).missing == nullptr &&
                                (appInfo(AppId::ConicGraphs).services & service::Graph2D) && (appInfo(AppId::ConicGraphs).data & data::Conic)) ||
                               !modeCompiled(AppId::ConicGraphs), "v1.27.0 Conic Graphs e' Available", "Conic Graphs", 0, "Plus");
            ::testutil::report((appInfo(AppId::Financial).status == AppStatus::Available && appInfo(AppId::Financial).missing == nullptr &&
                                (appInfo(AppId::Financial).services & service::GraphCore) && (appInfo(AppId::Financial).data & data::Financial) &&
                                (appInfo(AppId::Financial).data & data::Lists)) ||
                               !modeCompiled(AppId::Financial), "v1.28.0 Financial e' Available", "Financial", 0, "Plus");
            ::testutil::report((appInfo(AppId::Spreadsheet).status == AppStatus::Available && appInfo(AppId::Spreadsheet).missing == nullptr &&
                                (appInfo(AppId::Spreadsheet).services & service::StepTask) && (appInfo(AppId::Spreadsheet).services & service::Stats) &&
                                (appInfo(AppId::Spreadsheet).data & data::Sheet)) ||
                               !modeCompiled(AppId::Spreadsheet), "v1.29.0 Spreadsheet e' Available", "Spreadsheet", 0, "Plus");
            ::testutil::report((appInfo(AppId::PicturePlot).status == AppStatus::Available && appInfo(AppId::PicturePlot).missing == nullptr &&
                                (appInfo(AppId::PicturePlot).services & service::GraphCore) && (appInfo(AppId::PicturePlot).services & service::Stats) &&
                                (appInfo(AppId::PicturePlot).data & data::PicturePlot)) ||
                               !modeCompiled(AppId::PicturePlot), "v1.30.0 Picture Plot e' Available", "Picture Plot", 0, "Plus");
            ::testutil::report((appInfo(AppId::Program).status == AppStatus::Available && appInfo(AppId::Program).missing == nullptr) || !modeCompiled(AppId::Program),
                               "v1.21.0 Program e' Available", "Program", 0, "Plus");
            // v1.21.0: sulla Plus snprintf e' quello della newlib (esatto): il printf del Pico SDK
            // tronca i reali a 9 cifre e Program formatta i double con tutte le cifre
            {
                const std::string cm = readFile("CMakeLists.txt");
                const std::size_t at = cm.find("pico_set_printf_implementation(${FXAI_TARGET} compiler)");
                const std::size_t cond = cm.rfind("if(FXAI_BOARD STREQUAL \"PICO_PLUS_2W\")", at);
                CHECK(at != std::string::npos && cond != std::string::npos && cm.find("endif()", cond) > at);
            }
        }
#if FXAI_BOARD_PICO_PLUS_2W
        // v1.18.0: Statistics alla parita' (Available, guscio comune e lavori a passi),
        // Distribution dopo Symbols nel registro; un solo motore delle distribuzioni
        // (dist_core su calc_library) usato dal DIST di Statistics e da Distribution.
        {
            const AppInfo& st = appInfo(AppId::Statistics);
            CHECK(st.status == AppStatus::Available && (st.services & service::ModeShell) && (st.services & service::StepTask) && (st.data & data::StatData));
            CHECK(static_cast<std::size_t>(AppId::Distribution) == AppCount - 2 && static_cast<std::size_t>(AppId::Cas) == AppCount - 1 && std::string(appInfo(AppId::Distribution).key) == "O");
            ::testutil::report((appInfo(AppId::Distribution).status == AppStatus::Available && appInfo(AppId::Distribution).missing == nullptr) || !modeCompiled(AppId::Distribution),
                               "v1.32.0 Distribution e' Available", "Distribution", 0, "Plus");
            // v1.33.0: solo cas_port.cpp include Giac; la porta la conoscono solo cas.hpp (cas.cpp), la sua
            // memoria e la voce CAS di DIAG. exact e Run-Matrix non sanno nulla del CAS.
            // v1.34.0: fase B, Available; chi apre il CAS o lo usa lo dichiara (servizio e collegamento).
            CHECK((appInfo(AppId::Cas).status == AppStatus::Available && appInfo(AppId::Cas).missing == nullptr) || !modeCompiled(AppId::Cas));
            for (AppId id : {AppId::Graph, AppId::Equation, AppId::ConicGraphs, AppId::Geometry})
                CHECK(((appInfo(id).services & service::Cas) && (appInfo(id).links & linkTo(AppId::Cas))) || !modeCompiled(AppId::Cas) || !modeCompiled(id));
            for (AppId id : {AppId::Python, AppId::Program}) CHECK((appInfo(id).services & service::Cas) || !modeCompiled(AppId::Cas) || !modeCompiled(id));
            CHECK(std::string(appInfo(AppId::Cas).key) == "P");
            for (const char* dir : {"src", "include", "src/apps"})
                for (const auto& f : std::filesystem::directory_iterator(kRoot + "/" + dir)) {
                    if (!f.is_regular_file()) continue;
                    const std::string rel = std::string(dir) + "/" + f.path().filename().string(), name = f.path().filename().string();
                    for (const auto& inc : includesOf(codeOnly(readFile(rel)))) {
                        const bool giac = inc == "giacPCH.h" || inc == "gen.h" || inc == "giac.h" || inc == "global.h" || inc == "prog.h" || inc == "usual.h" || inc.rfind("giac/", 0) == 0;
                        if (giac) ::testutil::report(name == "cas_port.cpp", "solo cas_port.cpp include Giac", rel.c_str(), 0, inc);
                        if (inc == "cas_port.hpp") ::testutil::report(name == "cas_port.cpp" || name == "cas_memory.cpp" || name == "cas.hpp" || name == "cas_bench.cpp" || name == "cas_internal.hpp" || name == "cas.cpp", "cas_port.hpp solo sotto cas.hpp", rel.c_str(), 0, inc);
                    }
                }
            const std::string distCore = codeOnly(readFile("src/dist_core.cpp"));
            CHECK(distCore.find("calclib::normCD(") != std::string::npos && distCore.find("calclib::invHypergeoCD(") != std::string::npos);
            CHECK(codeOnly(readFile("src/apps/statistics_plus_app.cpp")).find("dist::compute(") != std::string::npos);
            CHECK(codeOnly(readFile("src/apps/distribution_functions.cpp")).find("dist::compute(") != std::string::npos);
            // v1.32.0: un solo motore numerico (dist_math) sotto statistics, calc_library, dist_core e Distribution.
            for (const char* src : {"src/statistics.cpp", "src/calc_library.cpp", "src/dist_core.cpp", "src/distribution.cpp", "src/stat_engine.cpp"})
                ::testutil::report(codeOnly(readFile(src)).find("distmath::") != std::string::npos, "densita' e code da dist_math", src, 0, "distmath");
            for (const char* src : {"src/apps/distribution_app.cpp", "src/apps/distribution_view.cpp", "src/apps/distribution_functions.cpp"})
                ::testutil::report(codeOnly(readFile(src)).find("distmath::") == std::string::npos, "Distribution: calcoli solo nel nucleo", src, 0, "distmath");
            // Le funzioni di distribuzione non sono riscritte nei controller.
            for (const char* src : {"src/apps/statistics_plus_app.cpp", "src/apps/distribution_app.cpp", "src/apps/distribution_view.cpp", "src/apps/distribution_functions.cpp", "src/apps/stat_plot.cpp"})
                ::testutil::report(codeOnly(readFile(src)).find("calclib::") == std::string::npos, "DIST solo da dist_core", src, 0, "calclib");
            // statistics_app.cpp: sulla Plus il codice della v1.16.0 e' tutto nell'#else.
            const std::string old = readFile("src/apps/statistics_app.cpp");
            CHECK(old.find("#if FXAI_BOARD_PICO_PLUS_2W") != std::string::npos && old.find("#else") != std::string::npos);
        }
        // v1.29.0: Spreadsheet: nucleo puro senza interfaccia, un solo motore (parser, statistiche e
        // grafici): il controller non richiama stats:: per i calcoli ne' statplot:: per i grafici.
        if (modeCompiled(AppId::Spreadsheet)) {
            for (const char* src : {"src/spreadsheet.cpp", "src/spreadsheet_edit.cpp", "src/spreadsheet_format.cpp", "src/spreadsheet_file.cpp"}) {
                const std::string code = codeOnly(readFile(src));
                for (const char* f : {"apps.hpp", "gfx::", "app::", " Context& ", "ui::", "Workspace", "strtod", "atof"})
                    ::testutil::report(code.find(f) == std::string::npos, "nucleo di Spreadsheet senza interfaccia e senza parser propri", src, 0, f);
            }
            for (const char* src : {"src/apps/spreadsheet_app.cpp", "src/apps/spreadsheet_forms.cpp", "src/apps/spreadsheet_view.cpp"}) {
                const std::string code = codeOnly(readFile(src));
                for (const char* f : {"stats::oneVar", "stats::twoVar", "FitTask", "statplot::build", "statplot::draw", "strtod", "atof", "parseExpression("})
                    ::testutil::report(code.find(f) == std::string::npos, "GRAPH e CALC di Spreadsheet sono quelli di Statistics", src, 0, f);
            }
        }
        // v1.19.0: Geometry alla parita' (Available, nessun `missing`), con i lavori a passi, le
        // immagini Pict e il collegamento verso Statistics (STORE > STAT della tabella); un nucleo
        // puro (geo::) separato dal controller: il nucleo non conosce l'interfaccia e il
        // controller non tocca le forme calcolate se non attraverso geometry.hpp.
        if (modeCompiled(AppId::Geometry)) {
            const AppInfo& g = appInfo(AppId::Geometry);
            CHECK(g.status == AppStatus::Available && g.missing == nullptr && (g.services & service::StepTask) && (g.services & service::ModeCore));
            CHECK((g.data & data::Geometry) && (g.data & data::Lists) && (g.links & linkTo(AppId::Statistics)));
            for (const char* src : {"src/geometry.cpp", "src/geometry_build.cpp", "src/geometry_measure.cpp", "src/geometry_anim.cpp", "src/geometry_file.cpp",
                                    "src/geometry_analytic.cpp", "src/geometry_formula.cpp", "src/geometry_conic.cpp", "src/conic_math.cpp"}) {      // v1.25.0
                const std::string code = codeOnly(readFile(src));
                for (const char* f : {"apps.hpp", "gfx::", "app::", "Context& ", "ui::", "Workspace"})
                    ::testutil::report(code.find(f) == std::string::npos, "nucleo di Geometry senza interfaccia", src, 0, f);
            }
            for (const char* src : {"src/apps/geometry_app.cpp", "src/apps/geometry_view.cpp"})
                ::testutil::report(codeOnly(readFile(src)).find("geometry_internal.hpp") == std::string::npos, "il controller usa solo geometry.hpp", src, 0, "internal");
        }
#else
        // v1.18.0: sul Pico 2 W congelato nessuna modalita' nuova (23 modalita', come la v1.16.0).
        CHECK(AppCount == 23);
#endif
        // E-CON4 resta External su entrambe le schede.
        CHECK(appInfo(AppId::ECon4).status == AppStatus::External);
        // Il controllo sulla mappa del linker usa questi nomi (cmake/fxai_sources.cmake).
        const std::string cmakeFeatures = readFile("cmake/fxai_sources.cmake");
        for (const char* opt : {"MODE EACTIVITY", "MODE SPREADSHEET", "MODE PROGRAM", "MODE PYTHON", "SERVICE GRAPH2D",
                                "SERVICE BINDING", "SERVICE INTERP", "SERVICE TYPEDFILES", "SERVICE MODESHELL", "SERVICE TEXTEDIT", "SERVICE STEPTASK"})
            ::testutil::report(cmakeFeatures.find(std::string("fxai_feature(") + opt) != std::string::npos, "option declared in fxai_sources.cmake", "cmake/fxai_sources.cmake", 0, opt);
        CHECK(readFile("cmake/check_firmware_size.cmake").find("FXAI_EXCLUDED_OBJECTS") != std::string::npos);
    }

    // ---------------------------------------------------------------- firmware registration
    board::init();
    {
        BoardPlatform platform;
        Firmware fw{platform, board::storageFlash()};
        fw.boot();
        for (std::size_t i = 0; i < AppCount; ++i) {
            const auto id = static_cast<AppId>(i);
            fw.apps().open(id);
            App* active = fw.apps().active();
            const bool unavailable = dynamic_cast<UnavailableApp*>(active) != nullptr;
            CHECK(active != nullptr && fw.apps().activeId() == id);
            CHECK(unavailable == !isOpen(appInfoAt(i).status));
            if (!unavailable) CHECK(active->id() == id);
            fw.draw(board::graphics());                                    // every screen draws without errors
            CHECK(!fw.apps().errorShown());
            fw.apps().home();
        }
        // The main menu reaches every mode with its direct-access key.
        for (std::size_t i = 0; i < AppCount; ++i) {
            fw.rawKey(press(static_cast<std::uint8_t>(std::tolower(static_cast<unsigned char>(appInfoAt(i).key[0])))));
            CHECK(fw.apps().activeId() == static_cast<AppId>(i));
            fw.apps().home();
        }
    }

    // ---------------------------------------------------------------- sources against the registry
    // Ogni sezione ha il suo nome; i membri e i metodi delle liste (v1.11.0)
    // appartengono alla sezione Lists.
    for (std::size_t i = 0; i < data::Count; ++i) CHECK(dataSectionOfMember(dataSectionName(i)) == (1u << i));
    CHECK(dataSectionOfMember("listNames") == data::Lists && dataSectionOfMember("setList") == data::Lists);
    CHECK(dataSectionOfMember("nonexistent") == 0);
    for (std::size_t i = 0; i < AppCount; ++i) {
        const AppInfo& a = appInfoAt(i);
        if (!a.sources) continue;
        const auto allowed = allowedHeaders(a);
        for (const char* const* src = a.sources; *src; ++src) {
            const std::string code = codeOnly(readFile(*src));
            CHECK(!code.empty());
            for (const auto& inc : includesOf(code))
                ::testutil::report(allowed.count(inc) == 1 || (inc == "cas.hpp" && casExcluded("Cas")), "include allowed by declared services", *src, 0, std::string(a.name) + " -> " + inc);
            for (const auto& sec : workspaceSections(code)) {
                if (sec == "resolve" || sec == "apply" || sec == "evalContext" || sec == "addHistory") continue;   // workspace methods
                // Mat/Vct/List: letti tramite l'interfaccia CollectionResolver e assegnati
                // con metodi controllati (le liste restano di Statistics: nessun accesso
                // diretto a ws.lists)
                if (sec == "collection" || sec == "storeMatrix" || sec == "storeVector" || sec == "storeList" ||
                    sec == "storeCollectionAnswer" || sec == "snapshotCollections" || sec == "restoreCollections") continue;
                const std::uint32_t section = dataSectionOfMember(sec.c_str());
                bool declared = section != 0 && (a.data & section) == section;
                if (sec == "resetAll") declared = a.data == (1u << data::Count) - 1;                       // touches every section
                ::testutil::report(declared, "workspace section declared", *src, 0, std::string(a.name) + " -> ws." + sec);
            }
            for (const auto& target : openedApps(code)) {
                bool ok = false;
                for (std::size_t j = 0; j < AppCount; ++j) if (target == kIdNames[j]) ok = (a.links & linkTo(static_cast<AppId>(j))) != 0 || !modeCompiled(static_cast<AppId>(j));
                ::testutil::report(ok, "link declared", *src, 0, std::string(a.name) + " -> " + target);
            }
        }
    }
    // Run-Matrix shows calculations and results only. I comandi grafici (v1.11.0)
    // passano dall'interprete graph_commands (graphcmd::) e li disegna GRAPH:
    // Run-Matrix non tocca direttamente i dati di GRAPH e non disegna.
    {
        const char* forbidden[] = {"GraphApp", "TableApp", "StatisticsApp", "ConversionApp", "EquationApp", "stats::", "sample2D",
                                   "sample3DSurface", "GraphFunction", "ViewWindow", "TableRange", "ws.view", "ws.table", "ws.lists",
                                   "ws.functions", "ws.equation", "ws.graph", "SketchItem", "CommandGraph", "graph::", "pointa::",
                                   "drawPlot", "canvas.line", "c.line(", "c.circle(", "mathSegment",
                                   // v1.12.0: List File, Str, function memory, variabili di Dyna/Recursion/TVM e
                                   // PxlTest( solo tramite i metodi del workspace e i servizi del valutatore
                                   "ws.listFiles", "ws.listNames", "ws.modeVars", "ws.functionMemories", "pixelProbe",
                                   "selectListFile", "ws.settings.listFile", "probePixel", "class Lexer", "class Parser",
                                   "statistics.hpp", "solvers.hpp", "table_model.hpp"};
        bool usesInterpreter = false, opensGraph = false;
        for (const char* const* src = appInfo(AppId::RunMatrix).sources; *src; ++src) {
            const std::string code = codeOnly(readFile(*src));
            for (const char* f : forbidden) ::testutil::report(code.find(f) == std::string::npos, "Run-Matrix separation", *src, 0, f);
            usesInterpreter = usesInterpreter || code.find("graphcmd::execute") != std::string::npos;
            opensGraph = opensGraph || code.find("open(AppId::Graph)") != std::string::npos;
        }
        CHECK(usesInterpreter && opensGraph);
        // L'interprete dei comandi e' un modulo del motore (nessuna dipendenza dall'interfaccia)
        // e GRAPH disegna i suoi risultati.
        const std::string graphCode = codeOnly(readFile("src/apps/graph_plot.cpp")) + codeOnly(readFile("src/apps/graph_app.cpp"));
        CHECK(graphCode.find("commandGraphs") != std::string::npos && graphCode.find("commandScreen") != std::string::npos);
        CHECK(codeOnly(readFile("src/graph_engine.cpp")).find("commands") != std::string::npos);
    }
    // EQUATION (v1.12.0): un solo parser e un solo valutatore. I coefficienti e le
    // equazioni passano dal motore di Run-Matrix (parseExpression, evaluateAny,
    // evaluateExact) attraverso equation.hpp; nessuna lettura propria dei numeri,
    // nessun percorso numerico separato (la griglia CellGrid e i vecchi solutori in double).
    // v1.14.0, 3D Graph: one parser and evaluator (CompiledExpression for the
    // functions, evalNumber for the coefficients), the variables of the graph
    // bound with EvalContext (no write to A-Z), the geometry in the pure model,
    // controller and drawing separated from the model.
    {
        std::string code3d;
        for (const char* const* src = appInfo(AppId::Graph3D).sources; *src; ++src) {
            const std::string code = codeOnly(readFile(*src));
            code3d += code;
            for (const char* f : {"strtod", "atof", "stod(", "stof(", "sscanf", "istringstream", "parseExpression(", "memory.store(", "storeExact("})
                ::testutil::report(code.find(f) == std::string::npos, "3D Graph: no own number parsing, no write to A-Z", *src, 0, f);
        }
        for (const char* r : {"CompiledExpression(", "evalNumber(", "g3d::shapeOf(", "g3d::intersect(", "g3d::relation(", "g3d::crossSection(",
                              "g3d::render(", "g3d::validate(", "g3d::encode("})
            ::testutil::report(code3d.find(r) != std::string::npos, "3D Graph uses the shared engine and the 3D library", "src/apps/graph3d_*.cpp", 0, r);
        const std::string model = codeOnly(readFile("src/graph3d_model.cpp"));
        for (const auto& inc : includesOf(model)) {
            const bool allowed = inc == "graph3d_model.hpp" || inc.find('.') == std::string::npos;   // standard headers only
            ::testutil::report(allowed, "graph3d_model is pure (no parser, workspace or graphics)", "src/graph3d_model.cpp", 0, inc);
        }
        const std::string lib = codeOnly(readFile("src/graph3d.cpp"));
        for (const auto& inc : includesOf(lib))
            ::testutil::report(inc == "graph3d.hpp" || inc == "font_renderer.hpp" || inc.find('.') == std::string::npos,
                               "graph3d drawing library: no UI, app or workspace", "src/graph3d.cpp", 0, inc);
        CHECK(codeOnly(readFile("src/workspace.cpp")).find("g3d::decode(") != std::string::npos);   // record v10 validated by the model
    }
    {
        const char* noParsing[] = {"strtod", "atof", "stod(", "stof(", "sscanf", "istringstream", "evalNumber("};
        const char* legacy[] = {"CellGrid", "solveLinearSystem", "polynomialRoots", "solveEquation(", "Form "};
        const char* required[] = {"eq::evaluateNumber", "eq::solveSimultaneous", "eq::solvePolynomial", "eq::solveFor",
                                  "eq::numberTree", "eq::solverVariables", "MathField"};
        std::string appCode;
        for (const char* const* src = appInfo(AppId::Equation).sources; *src; ++src) {
            const std::string code = codeOnly(readFile(*src));
            for (const char* f : noParsing) ::testutil::report(code.find(f) == std::string::npos, "Equation: no separate number parsing", *src, 0, f);
            if (std::string(*src).find("/apps/") != std::string::npos) {
                appCode += code;
                for (const char* f : legacy) ::testutil::report(code.find(f) == std::string::npos, "Equation: no legacy numeric path", *src, 0, f);
            }
        }
        for (const char* r : required) ::testutil::report(appCode.find(r) != std::string::npos, "Equation uses the equation engine", "src/apps/equation_app.cpp", 0, r);
        const std::string engine = codeOnly(readFile("src/equation.cpp"));
        for (const char* r : {"parseExpression(", "evaluateAny(", "evaluateExact(", "evaluateReal("})
            ::testutil::report(engine.find(r) != std::string::npos, "equation engine evaluates with the shared evaluator", "src/equation.cpp", 0, r);
        // Run-Matrix legge le matrici di EQUATION solo come CollectionResolver (VARS › EQUATION),
        // senza il motore di EQUATION ne' i dati di ws.equation.
        std::string runCode;
        for (const char* const* src = appInfo(AppId::RunMatrix).sources; *src; ++src) runCode += codeOnly(readFile(*src));
        CHECK(runCode.find("equationMatrixName") != std::string::npos && runCode.find("Memory::Equation") != std::string::npos);
        CHECK(runCode.find("eq::") == std::string::npos && runCode.find("equation.hpp") == std::string::npos);
        const std::string wsCode = codeOnly(readFile("src/workspace.cpp"));
        CHECK(wsCode.find("Memory::Equation") != std::string::npos && wsCode.find("eq::toMatrix") != std::string::npos);
        // v1.13.0: VARS › EQUATION ha un solo percorso (le matrici di EQUATION via
        // CollectionResolver); nessun secondo calcolo dei risultati nel workspace o nel valutatore.
        for (const char* src : {"src/expression.cpp", "src/workspace.cpp", "src/calc_library.cpp", "src/apps/run_matrix_app.cpp"}) {
            const std::string code = codeOnly(readFile(src));
            ::testutil::report(code.find("eq_sim") == std::string::npos && code.find("eq_ply") == std::string::npos,
                               "VARS EQUATION has a single path (Memory::Equation)", src, 0, "eq_sim/eq_ply");
        }
        CHECK(wsCode.find("solveLinearSystem") == std::string::npos && wsCode.find("polynomialRoots") == std::string::npos);
        // I nomi SimRes... sono token dello stesso lexer.
        CHECK(codeOnly(readFile("src/expression.cpp")).find("equationMatrixName") != std::string::npos);
        // Nessun'altra modalita' disponibile usa il motore di EQUATION.
        for (std::size_t i = 0; i < AppCount; ++i) {
            const AppInfo& a = appInfoAt(i);
            if (!a.sources || a.id == AppId::Equation) continue;
            ::testutil::report((a.services & service::EquationCore) == 0, "only Equation declares EquationCore", a.name, 0, a.name);
        }
    }
    // Graphs of functions live in Graph: no other available mode draws function curves.
    // v1.17.0: le modalita' Base della Plus che dichiarano il grafico 2D condiviso
    // (Graph2D) e la sezione View disegnano sulla V-Window di Graph (Dyna, Recursion, Conic...).
    for (std::size_t i = 0; i < AppCount; ++i) {
        const AppInfo& a = appInfoAt(i);
        if (!a.sources || a.id == AppId::Graph || a.id == AppId::Statistics) continue;   // Statistics draws statistical plots
        if (a.status == AppStatus::Base && (a.services & service::Graph2D) && (a.data & data::View)) continue;
        // v1.24.0: Recursion (Available) disegna sulla V-Window di Graph (5-46, 5-47: V-WIN, ZOOM, pan).
        if (a.id == AppId::Recursion && (a.services & service::Graph2D) && (a.data & data::View)) continue;
        // v1.27.0: Conic Graphs (Available) disegna sulla V-Window di Graph (5-49, 5-60: V-WIN, ZOOM, PAN).
        if (a.id == AppId::ConicGraphs && (a.services & service::Graph2D) && (a.data & data::View)) continue;
        for (const char* const* src = a.sources; *src; ++src)
            ::testutil::report(codeOnly(readFile(*src)).find("ws.view.") == std::string::npos || a.id == AppId::Table,
                               "only Graph/Table use the V-Window", *src, 0, a.name);
    }

    // ---------------------------------------------------------------- layering and include cycles
    {
        const std::set<std::string> appLayer = {"app.hpp", "apps.hpp", "app_widgets.hpp", "firmware.hpp", "ui_kit.hpp",
                                                "board_port.hpp", "board_host.hpp", "board_platform.hpp", "net.hpp", "math_renderer.hpp",
                                                "graphics_engine.hpp", "font_renderer.hpp"};
        const char* engine[] = {"expression.hpp", "exact.hpp", "expression_ast.hpp", "memory.hpp", "math_engine.hpp", "number_format.hpp",
                                "solvers.hpp", "statistics.hpp", "run_matrix.hpp", "workspace.hpp", "storage.hpp", "app_models.hpp",
                                "graph_model.hpp", "graph_engine.hpp", "graph_solve.hpp", "file_store.hpp", "graph_file.hpp", "pict.hpp",
                                "sd_card.hpp", "fatfs_store.hpp", "value.hpp", "csv_io.hpp", "graph_commands.hpp", "calc_library.hpp", "equation.hpp", "limits.hpp",
                                "graph3d_model.hpp",
                                // v1.15.0: servizi puri delle fondamenta (F2, F3, F6, F8, F9)
                                "step_task.hpp", "typed_files.hpp", "features.hpp", "binding.hpp", "program.hpp",
                                // v1.22.1: l'unica tabella delle unita' e le conversioni di formato (puro calcolo)
                                "units.hpp", "unit_formats.hpp"};
        const char* engineSrc[] = {"src/expression.cpp", "src/exact.cpp", "src/memory.cpp", "src/math_engine.cpp", "src/number_format.cpp",
                                   "src/solvers.cpp", "src/statistics.cpp", "src/run_matrix.cpp", "src/workspace.cpp", "src/storage.cpp", "src/app_models.cpp",
                                   "src/graph_model.cpp", "src/graph_engine.cpp", "src/graph_solve.cpp", "src/file_store.cpp", "src/graph_file.cpp", "src/pict.cpp",
                                   "src/sd_card.cpp", "src/fatfs_store.cpp", "src/value.cpp", "src/csv_io.cpp", "src/graph_commands.cpp",
                                   "src/calc_library.cpp", "src/equation.cpp", "src/graph3d_model.cpp",
                                   "src/step_task.cpp", "src/typed_files.cpp", "src/workspace_sections.cpp", "src/binding.cpp",
                                   "src/coroutine.cpp", "src/program_lex.cpp", "src/program_parse.cpp", "src/program_parse_cs.cpp", "src/program_parse_java.cpp", "src/program_compile.cpp", "src/program_compile_decl.cpp", "src/program_compile_stmt.cpp", "src/program_compile_expr.cpp", "src/program_compile_call.cpp", "src/program_natives.cpp", "src/program_vm.cpp", "src/program_heap.cpp", "src/program_format.cpp", "src/program_lib.cpp", "src/program_lib_c.cpp", "src/program_lib_cpp.cpp", "src/program_lib_cs.cpp", "src/program_fx.cpp", "src/program_project.cpp", "src/sha256.cpp", "src/json_lite.cpp", "src/lib_manager.cpp", "src/lib_fetch.cpp", "src/code_store.cpp",
                                   "src/units.cpp", "src/unit_formats.cpp"};
        for (const char* h : engine)
            for (const auto& inc : includesOf(codeOnly(readFile(std::string("include/") + h))))
                ::testutil::report(appLayer.count(inc) == 0, "engine header independent of the UI", h, 0, inc);
        for (const char* s : engineSrc)
            for (const auto& inc : includesOf(codeOnly(readFile(s))))
                ::testutil::report(appLayer.count(inc) == 0, "engine source independent of the UI", s, 0, inc);
        // v1.12.0: un solo parser, un solo AST, un solo valutatore. Nessun altro
        // sorgente definisce un lexer o un parser di espressioni, e la libreria
        // delle funzioni (calc_library) e' puro calcolo: niente workspace ne' parser.
        for (const auto& entry : std::filesystem::recursive_directory_iterator(kRoot + "/src")) {
            if (entry.path().extension() != ".cpp") continue;
            const std::string rel = entry.path().lexically_relative(kRoot).string();
            if (rel == "src/expression.cpp") continue;
            const std::string code = codeOnly(readFile(rel));
            for (const char* f : {"class Lexer", "class Parser", "struct Lexer", "struct Parser", "evalNode<", "CollEval<"})
                ::testutil::report(code.find(f) == std::string::npos, "single parser and evaluator", rel.c_str(), 0, f);
        }
        {
            // v1.20.0: il linguaggio dei programmi (C, C++, C#, Java) ha il suo lexer solo in
            // program_lex.cpp e i suoi parser in program_parse*.cpp; il ponte verso la
            // calcolatrice e' solo program_fx.cpp: le espressioni passano dal parser unico
            // (fx::calc), i grafici dall'interprete dei comandi di Run-Matrix, le variabili
            // del programma da bind::BindingResolver.
            const std::string lex = codeOnly(readFile("src/program_lex.cpp"));
            const std::string comp = codeOnly(readFile("src/program_compile.hpp"));
            const std::string bridge = codeOnly(readFile("src/program_fx.cpp"));
            CHECK(lex.find("class SourceLexer") != std::string::npos && comp.find("class Compiler") != std::string::npos);
            CHECK(bridge.find("parseExpression(") != std::string::npos && bridge.find("graphcmd::execute(") != std::string::npos);
            CHECK(bridge.find("bind::BindingResolver") != std::string::npos);
            for (const auto& entry : std::filesystem::recursive_directory_iterator(kRoot + "/src")) {
                const std::string rel = entry.path().lexically_relative(kRoot).string();
                if (entry.path().extension() != ".cpp") continue;
                const std::string code = codeOnly(readFile(rel));
                if (rel != "src/program_lex.cpp")
                    ::testutil::report(code.find("SourceLexer") == std::string::npos, "only program_lex lexes program sources", rel.c_str(), 0, "SourceLexer");
                if (rel.rfind("src/program_", 0) == 0 && rel != "src/program_fx.cpp" && rel != "src/program_mode.cpp")
                    for (const char* f : {"parseExpression(", "graphcmd::execute(", "evaluateAny(", "evaluateExact(", "evaluateReal("})
                        ::testutil::report(code.find(f) == std::string::npos, "program core reaches the calculator only through program_fx", rel.c_str(), 0, f);
            }
            // F8: celle e nomi legati sono opzioni dello stesso lexer.
            const std::string expr = codeOnly(readFile("src/expression.cpp"));
            CHECK(expr.find("cellReference(") != std::string::npos && expr.find("bound_") != std::string::npos);
        }
        {
            const std::string lib = codeOnly(readFile("src/calc_library.cpp")) + codeOnly(readFile("include/calc_library.hpp"));
            for (const char* f : {"workspace.hpp", "parseExpression", "evaluateReal", "evaluateAny", "Workspace"})
                ::testutil::report(lib.find(f) == std::string::npos, "calc_library is pure computation", "src/calc_library.cpp", 0, f);
            // I comandi grafici valutano gli argomenti con il parser unico.
            const std::string cmd = codeOnly(readFile("src/graph_commands.cpp"));
            CHECK(cmd.find("parseExpression(") != std::string::npos && cmd.find("evaluateReal(") != std::string::npos);
            // PxlTest(: solo l'AppManager collega la schermata di GRAPH al valutatore.
            CHECK(codeOnly(readFile("src/app_manager.cpp")).find("pixelProbe") != std::string::npos);
            CHECK(codeOnly(readFile("src/apps/graph_plot.cpp")).find("probePixel") != std::string::npos);
        }
        // Include graph of include/*.hpp is acyclic.
        std::map<std::string, std::vector<std::string>> graph;
        for (const auto& entry : std::filesystem::directory_iterator(kRoot + "/include")) {
            const std::string name = entry.path().filename().string();
            if (entry.path().extension() == ".hpp") graph[name] = includesOf(codeOnly(readFile("include/" + name)));
        }
        CHECK(graph.size() > 20);
        std::map<std::string, int> state;   // 0 new, 1 on stack, 2 done
        std::string cycle;
        std::function<bool(const std::string&)> dfs = [&](const std::string& n) {
            state[n] = 1;
            for (const auto& m : graph[n]) {
                if (!graph.count(m)) continue;
                if (state[m] == 1) { cycle = n + " -> " + m; return false; }
                if (state[m] == 0 && !dfs(m)) return false;
            }
            state[n] = 2;
            return true;
        };
        bool acyclic = true;
        for (const auto& g : graph) if (state[g.first] == 0 && !dfs(g.first)) { acyclic = false; break; }
        ::testutil::report(acyclic, "no include cycles", "include/", 0, cycle);
    }

    // ---------------------------------------------------------------- data models of the planned modes
    {
        using namespace fx::models;
        RecursionModel rec;
        CHECK(!validate(rec).empty());                                 // no formula yet
        rec.formula[0] = "2an+1";
        CHECK(validate(rec).empty());
        rec.end = 1000; CHECK(!validate(rec).empty());
        rec.end = 6; rec.start = 0; CHECK(!validate(rec).empty());     // a1 needs n >= 1
        rec.fromOne = false; CHECK(validate(rec).empty());
        DynaGraphModel dyna;
        CHECK(validate(dyna).empty() && frameCount(dyna) == 5);        // A = 1..5 step 1
        dyna.pitch = 0.01; CHECK(!validate(dyna).empty());              // 401 graphs > 100
        dyna.pitch = 0; CHECK(frameCount(dyna) == 0 && !validate(dyna).empty());
        CHECK(std::string(dynaBuiltinFunction(DynaBuiltin::Vertex)) == "A(x-B)^2+C");
        CHECK(classify({1, 0, 1, 0, 0, -1}) == ConicKind::Circle);      // x²+y²=1
        CHECK(classify({1, 0, 4, 0, 0, -4}) == ConicKind::Ellipse);
        CHECK(classify({1, 0, -1, 0, 0, -1}) == ConicKind::Hyperbola);
        CHECK(classify({0, 0, 2, -1, 1, -1}) == ConicKind::Parabola);    // x = 2y²+y-1 (manual 5-51)
        CHECK(classify({1, 0, 1, 0, 0, 1}) == ConicKind::None);         // x²+y²=-1
        CHECK(classify({1, 0, -1, 0, 0, 0}) == ConicKind::Degenerate);  // two lines
        // v1.14.0: il modello del 3D Graph e' in graph3d_model.hpp (griglia 2..50 come la fx-CG50)
        g3d::Window g3;
        CHECK(g3d::validate(g3).empty());
        g3.xgrid = 50; CHECK(g3d::validate(g3).empty());
        g3.xgrid = 51; CHECK(!g3d::validate(g3).empty());
        FinancialModel fin;
        CHECK(validate(fin).empty());
        fin.py = 0; CHECK(!validate(fin).empty());
        CellRef ref;
        CHECK(parseCellRef("B12", ref) && ref.column == 1 && ref.row == 12 && cellName(ref) == "B12");
        CHECK(parseCellRef("z999", ref) && ref.column == 25);
        CHECK(!parseCellRef("A0", ref) && !parseCellRef("A1000", ref) && !parseCellRef("1A", ref) && !parseCellRef("A01", ref));
        SpreadsheetModel sheet;
        CHECK(sheet.set({0, 1}, "=B1*2") && sheet.set({1, 1}, "21") && sheet.get({0, 1}) && *sheet.get({0, 1}) == "=B1*2");
        CHECK(sheet.set({0, 1}, "") && sheet.get({0, 1}) == nullptr && sheet.cells.size() == 1);
        CHECK(!sheet.set({26, 1}, "1"));
        CHECK(validateProgramName("FIBO 2").empty() && !validateProgramName("fibo").empty() && !validateProgramName("TOOLONGNAME").empty());
        CHECK(validateScriptName("hello.py").empty() && !validateScriptName("hello.txt").empty() && !validateScriptName(".py").empty());
        GeometryObject seg{GeometryObject::Kind::Segment, {0, 0, 1, 1}};
        CHECK(validate(seg).empty());
        GeometryObject bad{GeometryObject::Kind::Circle, {0, 0, -1}};
        CHECK(!validate(bad).empty());
    }
#if FXAI_SERVICE_MEMSYS
    // ---------------------------------------------------------------- v1.31.0: un caso per ogni voce
    {
        // La colonna «Test» della tabella di parita' nomina un caso dei test N (nucleo) e I (tasti):
        // ognuno deve esistere davvero nel file e deve essere chiamato.
        const std::string report = readFile("docs/reports/ANALISI_FONTI_v1.31.0.md");
        CHECK(!report.empty());
        std::map<std::string, std::string> files;
        for (const char* f : {"memory_manager_test", "system_manager_test", "link_v2_test", "memory_flow_test", "system_flow_test", "link_flow_test"}) files[f] = readFile(std::string("tests/") + f + ".cpp");
        std::size_t rows = 0, cases = 0;
        std::stringstream in(report);
        for (std::string line; std::getline(in, line);) {
            const bool mem = line.rfind("| MEM-", 0) == 0, sys = line.rfind("| SYS-", 0) == 0, lnk = line.rfind("| LNK-", 0) == 0;
            if (!mem && !sys && !lnk) continue;
            ++rows;
            const std::size_t end = line.find_last_not_of(" |\r"), cell = line.rfind(" | ", end);
            const std::string tests = line.substr(cell + 3, end - cell - 2);
            char kind = 0;
            for (std::size_t i = 0; i < tests.size(); ++i) {
                if ((tests[i] == 'N' || tests[i] == 'I') && i + 2 < tests.size() && tests[i + 1] == ' ' && tests[i + 2] == '`') kind = tests[i];
                if (tests[i] != '`') continue;
                const std::size_t close = tests.find('`', i + 1);
                const std::string name = tests.substr(i + 1, close - i - 1);
                i = close;
                if (!kind || name.find("_test") != std::string::npos) continue;
                const std::string file = std::string(mem ? "memory" : sys ? "system" : "link") + (kind == 'I' ? "_flow_test" : mem || sys ? "_manager_test" : "_v2_test");
                const std::string& code = files[file];
                const std::size_t defined = code.find("void " + name + "(");
                ::testutil::report(defined != std::string::npos && code.find(name + "(", code.find("int main(")) != std::string::npos, "caso della tabella di parita'", file.c_str(), 0, name);
                ++cases;
            }
        }
        CHECK(rows == 180 && cases > 200);
    }
    // v1.32.0: lo stesso controllo per la tabella DS di Distribution (N = distribution_test,
    // I = distribution_flow_test, MM = i due test di Memory).
    {
        const std::string report = readFile("docs/reports/ANALISI_FONTI_v1.32.0.md");
        const std::string core = readFile("tests/distribution_test.cpp"), flow = readFile("tests/distribution_flow_test.cpp"), memory = readFile("tests/memory_manager_test.cpp");
        std::size_t rows = 0, cases = 0;
        std::stringstream in(report);
        for (std::string line; std::getline(in, line);) {
            if (line.rfind("| DS-", 0) != 0) continue;
            ++rows;
            const std::size_t end = line.find_last_not_of(" |\r"), cell = line.rfind(" | ", end);
            const std::string tests = line.substr(cell + 3, end - cell - 2);
            const std::string* code = nullptr;
            std::string named;
            for (std::size_t i = 0; i < tests.size(); ++i) {
                if (tests.compare(i, 3, "N `") == 0) code = &core;
                else if (tests.compare(i, 3, "I `") == 0) code = &flow;
                else if (tests.compare(i, 4, "MM `") == 0) code = &memory;
                if (tests[i] != '`') continue;
                const std::size_t close = tests.find('`', i + 1);
                const std::string name = tests.substr(i + 1, close - i - 1);
                i = close;
                // `xxx_test` da solo dice il file dei casi che seguono: nessun nome si salta.
                if (name.size() > 5 && name.compare(name.size() - 5, 5, "_test") == 0) { named = readFile(("tests/" + name + ".cpp").c_str()); CHECK(!named.empty()); code = &named; continue; }
                CHECK(code != nullptr);
                if (!code) continue;
                ::testutil::report(code->find("void " + name + "(") != std::string::npos && code->find(name + "(", code->find("int main(")) != std::string::npos,
                                   "caso della tabella di parita' DS", line.substr(2, 5).c_str(), 0, name);
                ++cases;
            }
        }
        CHECK(rows == 81 && cases == 96);
    }
#endif
    // ---------------------------------------------------------------- v1.23.0: che cosa va dove
    {
        std::set<std::string> compiled;
        {
            const std::string list = FXAI_COMPILED_SOURCES;
            std::size_t p = 0;
            while (p <= list.size()) {
                const std::size_t e = list.find(',', p);
                const std::string item = list.substr(p, e == std::string::npos ? std::string::npos : e - p);
                if (!item.empty()) compiled.insert(item);
                if (e == std::string::npos) break;
                p = e + 1;
            }
        }
        auto has = [](const std::string& code, const char* word) { return code.find(word) != std::string::npos; };
        // (1) Lo stato di lavoro non tocca mai la SD: il record (codifica, slot A/B) e il
        // salvataggio del Firmware non usano un file system.
        const char* const kNoFiles[] = {"FileSystem", "writeAtomic", "readAll", "openRead", "openWrite", "fatfs", "sd_card", "files()",
                                        "userFiles", "LittleFs", "legacy_fs", "flash_fs"};
        for (const char* src : {"src/storage.cpp", "src/workspace.cpp", "src/workspace_sections.cpp"}) {
            const std::string code = codeOnly(readFile(src));
            CHECK(!code.empty());
            for (const char* w : kNoFiles) ::testutil::report(!has(code, w), "record senza file system", src, 0, w);
        }
        {
            const std::string fw = codeOnly(readFile("src/firmware.cpp"));
            const std::size_t a = fw.find("bool Firmware::saveNow()"), b = fw.find("\n}", a);
            CHECK(a != std::string::npos && b != std::string::npos);
            const std::string body = a == std::string::npos ? std::string() : fw.substr(a, b - a);
            for (const char* w : kNoFiles) ::testutil::report(!has(body, w), "autosalvataggio senza file system", "src/firmware.cpp", 0, w);
            const std::size_t s0 = fw.find("bool Firmware::step()"), s1 = fw.find("\n}", s0);
            const std::string step = s0 == std::string::npos ? std::string() : fw.substr(s0, s1 - s0);
            CHECK(!step.empty() && !has(step, "FileSystem") && !has(step, "readAll") && !has(step, "openRead"));
        }
#if FXAI_BOARD_PICO_PLUS_2W
        // (2) v1.24.0: nel firmware della Plus LittleFS non c'e' piu'. Tra i sorgenti
        // compilati solo flash_fs.cpp (il file system della v1.22.1, che i test sull'host
        // usano per scrivere le flash vecchie e che il firmware toglie) include lfs.h o
        // usa LittleFsFileSystem; nessuno usa internalFiles() o internalFileSystem().
        // La migrazione della v1.23.0 non esiste piu'.
        for (const std::string& src : compiled) {
            if (src.rfind("src/", 0) != 0) continue;
            const std::string code = codeOnly(readFile(src));
            const bool oldFs = src == "src/flash_fs.cpp";
            ::testutil::report(oldFs || !has(code, "#include \"lfs.h\""), "nessun lettore LittleFS sulla Plus", src.c_str(), 0, "lfs.h");
            ::testutil::report(oldFs || !has(code, "LittleFsFileSystem"), "nessun LittleFsFileSystem sulla Plus", src.c_str(), 0, "LittleFsFileSystem");
            ::testutil::report(!has(code, "internalFiles()") && !has(code, "internalFileSystem("), "nessun archivio interno sulla Plus", src.c_str(), 0, "internalFiles");
            ::testutil::report(!has(code, "fmig::") && !has(code, "flash_migration") && !has(code, "legacy_fs.hpp"), "nessuna migrazione sulla Plus", src.c_str(), 0, "fmig");
        }
        for (const char* gone : {"src/legacy_fs.cpp", "include/legacy_fs.hpp", "src/flash_migration.cpp", "include/flash_migration.hpp",
                                 "src/apps/flash_migration_view.cpp"})
            ::testutil::report(readFile(gone).empty(), "migrazione della v1.23.0 tolta", gone, 0, "file presente");
        {
            const std::string cmake = readFile("cmake/fxai_sources.cmake");
            CHECK(has(cmake, "list(REMOVE_ITEM FXAI_CORE_SOURCES ${FXAI_ROOT}/src/flash_fs.cpp ${FXAI_ROOT}/third_party/littlefs/lfs.c") &&
                  has(cmake, "list(APPEND FXAI_EXCLUDED_SYMBOLS lfs_ LittleFsFileSystem") && !has(cmake, "FLASHMIG BOARDS"));
            const std::string board = readFile("cmake/fxai_board.cmake");
            CHECK(!has(board, "FXAI_IMAGE_CEILINGS") && has(board, "FXAI_IMAGE_NOTES"));
            const std::string widgets = codeOnly(readFile("src/apps/widgets.cpp"));
            const std::size_t u = widgets.find("files::FileSystem* userFiles(Context& ctx)");
            CHECK(u != std::string::npos && widgets.find("platform.files()", u) != std::string::npos &&
                  widgets.find("internalFiles", u) == std::string::npos);
            // Il controllo della flash vecchia legge e basta.
            const std::string check = codeOnly(readFile("src/old_flash.cpp"));
            CHECK(!check.empty() && !has(check, "erase(") && !has(check, "program(") && !has(check, ".save(") && !has(check, "eraseAll"));
            const std::string pico = codeOnly(readFile("src/platform/pico/board_pico.cpp"));
            CHECK(has(pico, "static FlashRegion oldSb(cfg::kLegacyFsOffset, cfg::kLegacyFsSuperblockBytes, false)"));   // sola lettura
            CHECK(!has(pico, "cfg::kLegacyFsOffset, cfg::kLegacyFsSize"));
        }
#endif
    }
    return testutil::finish("architecture_test");
}
