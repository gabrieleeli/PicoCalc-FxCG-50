// v1.30.0 (solo Pimoroni Pico Plus 2 W): Picture Plot alla parita' del capitolo 15
// con i tasti veri del firmware simulato, un caso per ogni voce «I» della tabella di
// docs/reports/ANALISI_FONTI_v1.30.0.md (§4): lista dei file e cartelle, apertura e
// salvataggio con il file compagno, menu sotto OPTN, Plot con i salti, fotogrammi e
// PLAY, EDIT, colori e forme, Plot List con il tempo T, STORE/RECALL, AXTRANS, REG con
// Statistics, DefG e MODIFY, Fade I/O, TRACE, ZOOM, V-WIN, SKETCH, G-SOLVE, PAN,
// PICTURE di Graph, SET UP, sfondo di Graph, striscia di eActivity, MEMORY.
#include "app_rig.hpp"
#include "app_registry.hpp"
#include "eactivity.hpp"
#include "picture_plot.hpp"
#include "pict.hpp"
#include "stat_engine.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <algorithm>
#include <chrono>
#include <fstream>
#include <iterator>
#include <cmath>
#include <memory>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::app;
using files::Status;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, SHIFT = pk::F7, OPTN = pk::F8, SETUP = pk::F10, AC = pk::Break;
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
PicturePlotApp* app(Rig& r) { return r.active<PicturePlotApp>(); }
PicturePlotApp::Probe P(Rig& r) { auto* a = app(r); return a ? a->probe() : PicturePlotApp::Probe{}; }
std::string scr(Rig& r) { auto* a = app(r); return a ? a->screenName() : std::string("closed"); }
pplot::State& S(Rig& r) { return r.ws().pictplot; }
std::string error(Rig& r) { const std::string t = r.error() ? r.errorTitle() + ": " + r.errorDetail() : ""; r.closeError(); return t; }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
bool near(double a, double b, double rel = 1e-9) { return std::abs(a - b) <= rel * std::max(1.0, std::abs(b)); }

void removeTree(const std::string& dir) {
    std::vector<files::Entry> list;
    if (card().list(dir, list) != Status::Ok) return;
    for (const auto& e : list) {
        const std::string p = files::join(dir, e.name);
        if (e.directory) removeTree(p);
        (void)card().remove(p);
    }
}
std::vector<std::uint8_t> pictBytes(std::uint16_t color, int w = pplot::Columns, int h = pplot::Rows) {
    std::vector<std::uint16_t> px(static_cast<std::size_t>(w) * h, color);
    for (int x = 0; x < w; ++x) px[static_cast<std::size_t>(h / 2) * w + x] = 0x0000;   // una riga nera a meta'
    pict::Image img;
    CHECK(pict::encode(px.data(), w, w, h, img));
    return pict::serialize(img);
}
void writeFile(const std::string& path, const std::vector<std::uint8_t>& data) {
    (void)card().makeDirs(path.substr(0, path.rfind('/')));
    CHECK(files::writeAtomic(card(), path, data.data(), data.size()) == Status::Ok);
}
std::vector<std::uint8_t> readFile(const std::string& path) {
    std::vector<std::uint8_t> d;
    (void)files::readAll(card(), path, d, 8u * 1024u * 1024u);
    return d;
}
void writeBook(const std::string& path, int frames) {
    std::vector<std::vector<std::uint8_t>> pics;
    for (int k = 0; k < frames; ++k) pics.push_back(pictBytes(static_cast<std::uint16_t>(0x1000 + 0x0841 * k)));
    std::vector<std::uint8_t> book;
    CHECK(pplot::makeBook(pics, book).empty());
    writeFile(path, book);
}
const char* Fontana = "PICOCALC/PICT/FONTANA.pcpict";
// Scheda con FONTANA.pcpict e PALLA.pcbook (5 fotogrammi), Picture Plot dallo stato iniziale.
void fresh(Rig& r, bool open = true) {
    r.closeError();
    r.home();
    card().setPresent(true);
    card().setCapacity(16u * 1024u * 1024u);
    for (const char* d : {"PICOCALC/PICT", "PICOCALC/CAPT", "PICOCALC/PPLOT"}) removeTree(d);
    writeFile(Fontana, pictBytes(0xC618));
    writeBook("PICOCALC/PICT/PALLA.pcbook", 5);
    pplot::reset(S(r));
    r.ws().view = ViewWindow{};
    r.ws().graph.settings = GraphSettings{};
    r.ws().settings.angle = AngleMode::Radians;
    for (std::size_t i = 0; i < r.ws().functions.size(); ++i) r.ws().functions[i] = emptyGraphFunction(i);
    r.type("i");
    r.settle();
    CHECK(app(r) != nullptr && scr(r) == "files");
    if (!open) return;
    r.key(EXE);                                                     // [PICT]
    const auto lines = P(r).lines;
    const auto it = std::find_if(lines.begin(), lines.end(), [](const std::string& l) { return starts(l, "FONTANA"); });
    CHECK(it != lines.end());
    for (auto k = lines.begin(); k != it; ++k) r.key(pk::Down);
    r.key(EXE);
    r.settle();
    CHECK(scr(r) == "main" && S(r).path == Fontana);
}
// Apre un file dalla cartella PICT (dalla lista dei file).
void openFromList(Rig& r, const char* prefix) {
    if (scr(r) != "files") { r.key(OPTN); r.key(pk::F1); r.key(pk::F1); }      // FILE > OPEN
    r.settle();
    auto lines = P(r).lines;
    if (std::find(lines.begin(), lines.end(), "[PICT]") != lines.end() && !std::any_of(lines.begin(), lines.end(), [&](const std::string& l) { return starts(l, prefix); })) {
        r.key(EXE);                                                 // [PICT]
        lines = P(r).lines;
    }
    while (P(r).selected > 0) r.key(pk::Up);
    for (const auto& l : lines) { if (starts(l, prefix)) break; r.key(pk::Down); }
    r.key(EXE);
    r.settle();
}
void optn(Rig& r, int page, std::uint8_t fkey) {
    r.key(OPTN);
    for (int p = 1; p < page; ++p) r.key(pk::F6);
    r.key(fkey);
    r.settle();
}
void startPlot(Rig& r) { optn(r, 1, pk::F2); CHECK(scr(r) == "plot"); }
void plotAt(Rig& r, int dx, int dy) {
    for (int i = 0; i < std::abs(dx); ++i) r.key(dx < 0 ? pk::Left : pk::Right);
    for (int i = 0; i < std::abs(dy); ++i) r.key(dy < 0 ? pk::Up : pk::Down);
    r.key(EXE);
}
// I quattro punti di 15-13 messi a mano nella V-Window della schermata.
void manualPoints(Rig& r) {
    pplot::State& s = S(r);
    s.points.clear();
    const double xs[] = {4.7, 3.3, 1.7, 0}, ys[] = {-1.4, 0.6, 2, 2.5};
    for (int k = 0; k < 4; ++k) pplot::addPoint(s, xs[k], ys[k], 0);
    r.ws().view.xmin = -1; r.ws().view.xmax = 6; r.ws().view.ymin = -2; r.ws().view.ymax = 3;
    r.fw.apps().context().markDirty();
}
void shift(Rig& r, std::uint8_t key) { r.key(SHIFT); r.key(key); r.settle(); }
void shiftChar(Rig& r, const char* ch) { r.key(SHIFT); r.type(ch); r.settle(); }
const GraphApp* graph(Rig& r) { auto* a = app(r); return a ? a->graph() : nullptr; }

// ================================================================ 4.1 apertura e file
void firstEntryList(Rig& r) {                                       // PP-01
    fresh(r, false);
    CHECK(P(r).lines == (std::vector<std::string>{"[PICT]", "[CAPT]"}));
    CHECK(P(r).fkeys[0] == "OPEN" && P(r).fkeys[1] == "DELETE" && P(r).fkeys[2] == "SEARCH" && P(r).fkeys[3] == "DETAIL");
    r.key(EXIT);                                                    // nessuna immagine: si torna al menu
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
void reopenLast(Rig& r) {                                           // PP-02
    fresh(r);
    startPlot(r); plotAt(r, 5, 0); r.key(EXIT);
    r.home();
    r.type("i"); r.settle();
    CHECK(scr(r) == "main" && S(r).path == Fontana && S(r).points.size() == 1 && P(r).picture);
}
void fileListFolders(Rig& r) {                                      // PP-03
    fresh(r, false);
    writeFile("PICOCALC/PICT/SCUOLA/RAMPA.pcpict", pictBytes(0x07E0));
    writeFile("PICOCALC/CAPT/CAP01.pcpict", pictBytes(0x001F));
    r.key(EXE);
    const auto lines = P(r).lines;
    CHECK(std::find(lines.begin(), lines.end(), "[SCUOLA]") != lines.end());
    CHECK(std::find(lines.begin(), lines.end(), "FONTANA.pcpict") != lines.end() && std::find(lines.begin(), lines.end(), "PALLA.pcbook") != lines.end());
    r.key(EXE);                                                     // [SCUOLA] (cartelle prima)
    CHECK(P(r).lines == std::vector<std::string>{"RAMPA.pcpict"});
    r.key(EXIT); r.key(EXIT);                                       // su: PICT, poi la radice
    CHECK(P(r).lines.front() == "[PICT]");
    r.key(pk::Down); r.key(EXE);
    CHECK(P(r).lines == std::vector<std::string>{"CAP01.pcpict"});
    r.key(EXE); r.settle();
    CHECK(S(r).path == "PICOCALC/CAPT/CAP01.pcpict" && scr(r) == "main");
}
void fileDelete(Rig& r) {                                           // PP-04
    fresh(r);
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();                  // FILE > SAVE: crea il compagno
    CHECK(card().exists("PICOCALC/PICT/FONTANA.pcplot"));
    r.key(OPTN); r.key(pk::F1); r.key(pk::F1);                      // FILE > OPEN
    CHECK(scr(r) == "files");
    while (!starts(P(r).lines[static_cast<std::size_t>(P(r).selected)], "FONTANA")) r.key(pk::Down);
    r.key(pk::F2);
    CHECK(P(r).modal);
    r.key(pk::F1);                                                  // Yes
    CHECK(!card().exists(Fontana) && !card().exists("PICOCALC/PICT/FONTANA.pcplot"));
    CHECK(S(r).path.empty());                                       // il file aperto si chiude
    r.key(pk::F2); r.key(pk::F6);                                   // un altro DELETE annullato con No
    CHECK(card().exists("PICOCALC/PICT/PALLA.pcbook"));
}
void fileSearch(Rig& r) {                                           // PP-05
    fresh(r, false);
    r.key(EXE);
    r.key(pk::F3); r.enter("pall");
    CHECK(P(r).lines[static_cast<std::size_t>(P(r).selected)] == "PALLA.pcbook");
    r.key(pk::F3); r.enter("NESSUNO");
    const std::string e = error(r);
    ::testutil::report(e.find("No Data") != std::string::npos, "SEARCH senza risultati", __FILE__, __LINE__, e);
}
void fileDetail(Rig& r) {                                           // PP-06
    fresh(r, false);
    r.key(EXE);
    while (P(r).lines[static_cast<std::size_t>(P(r).selected)] != "FONTANA.pcpict") r.key(pk::Down);
    r.key(pk::F4);
    CHECK(scr(r) == "detail");
    r.key(pk::Right);
    CHECK(scr(r) == "preview");
    r.key(pk::Down);                                                // il file successivo
    CHECK(scr(r) == "preview" && P(r).lines[static_cast<std::size_t>(P(r).selected)] != "FONTANA.pcpict");
    r.key(pk::Left); r.key(EXIT);
    CHECK(scr(r) == "files");
}
void fileMenuOpen(Rig& r) {                                         // PP-07
    fresh(r);
    r.key(OPTN); r.key(pk::F1);
    CHECK(P(r).fkeys[0] == "OPEN" && P(r).fkeys[1] == "SAVE");
    r.key(pk::F1);
    CHECK(scr(r) == "files");
    r.key(EXIT); r.key(EXIT);                                       // senza aprire: torna all'immagine
    CHECK(scr(r) == "main" && S(r).path == Fontana);
}
void saveKeepsImage(Rig& r) {                                       // PP-08
    fresh(r);
    const auto before = readFile(Fontana);
    startPlot(r); plotAt(r, 10, -10); plotAt(r, 10, -10); r.key(EXIT);
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();                  // FILE > SAVE
    CHECK(!S(r).modified && readFile(Fontana) == before);          // i dati dell'immagine non cambiano
    std::vector<std::uint8_t> payload;
    std::uint16_t version = 0;
    CHECK(files::decodeTypedFile(files::FileType::PicturePlot, readFile("PICOCALC/PICT/FONTANA.pcplot"), payload, &version) == Status::Ok && version == 2);
    pplot::State t;
    CHECK(pplot::decodeFile(payload.data(), payload.size(), version, t) && t.points.size() == 2);
}
void saveAsFolder(Rig& r) {                                         // PP-09
    fresh(r);
    (void)card().makeDirs("PICOCALC/PICT/SCUOLA");
    startPlot(r); plotAt(r, 3, 3); r.key(EXIT);
    optn(r, 1, pk::F1); r.key(pk::F3);                              // FILE > SAVE·AS
    CHECK(scr(r) == "saveas" && P(r).lines.front() == "[ROOT]");
    r.key(pk::Down); r.key(pk::F2);                                 // OPEN [SCUOLA]
    r.key(pk::F1); r.enter("COPIA"); r.settle();                    // SAVE·AS, nome
    CHECK(card().exists("PICOCALC/PICT/SCUOLA/COPIA.pcpict") && card().exists("PICOCALC/PICT/SCUOLA/COPIA.pcplot"));
    CHECK(S(r).path == "PICOCALC/PICT/SCUOLA/COPIA.pcpict" && scr(r) == "main" && !S(r).modified);
    CHECK(readFile("PICOCALC/PICT/SCUOLA/COPIA.pcpict") == readFile(Fontana));
    optn(r, 1, pk::F1); r.key(pk::F3); r.key(pk::F1); r.enter("NOMETROPPOLUNGO");
    CHECK(starts(error(r), "Argument ERROR"));
}
void saveAsOverwrite(Rig& r) {                                      // PP-10
    fresh(r);
    writeFile("PICOCALC/PICT/ALTRO.pcpict", pictBytes(0x001F));
    optn(r, 1, pk::F1); r.key(pk::F3); r.key(pk::F1); r.enter("ALTRO");
    CHECK(P(r).modal);
    r.key(pk::F6);                                                  // No
    CHECK(readFile("PICOCALC/PICT/ALTRO.pcpict") == pictBytes(0x001F));
    optn(r, 1, pk::F1); r.key(pk::F3); r.key(pk::F1); r.enter("ALTRO");
    r.key(pk::F1); r.settle();                                      // Yes
    CHECK(readFile("PICOCALC/PICT/ALTRO.pcpict") == readFile(Fontana) && S(r).path == "PICOCALC/PICT/ALTRO.pcpict");
}
void openRestores(Rig& r) {                                         // PP-11
    fresh(r);
    startPlot(r); plotAt(r, 4, 4); plotAt(r, 4, 4); r.key(EXIT);
    S(r).fade = 40; S(r).tStart = 1; S(r).tStep = 1.5; S(r).set.plotType = pplot::Shape::Filled;
    r.ws().view.xmax = 9; r.ws().graph.settings.grid = GridMode::On;
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();
    openFromList(r, "PALLA");
    CHECK(S(r).path == "PICOCALC/PICT/PALLA.pcbook" && S(r).points.empty());
    r.ws().view.xmax = 3; r.ws().graph.settings.grid = GridMode::Off;
    openFromList(r, "FONTANA");
    CHECK(S(r).points.size() == 2 && S(r).fade == 40 && S(r).tStep == 1.5 && S(r).set.plotType == pplot::Shape::Filled);
    CHECK(r.ws().view.xmax == 9 && r.ws().graph.settings.grid == GridMode::On);
}
void otherModesImage(Rig& r) {                                      // PP-12
    fresh(r);
    startPlot(r); plotAt(r, 2, 2); r.key(EXIT);
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();
    pict::Image img;
    const auto data = readFile(Fontana);
    CHECK(pict::parse(data.data(), data.size(), img).empty());     // l'immagine si legge come ogni .pcpict
}
void bookOnlyHere(Rig& r) {                                         // PP-13
    fresh(r);
    r.home();
    r.type("5"); r.settle();                                        // Graph: SET UP > Background > OPEN elenca solo i .pcpict
    std::vector<files::Entry> list;
    CHECK(card().list("PICOCALC/PICT", list) == Status::Ok);
    CHECK(std::none_of(list.begin(), list.end(), [](const files::Entry& e) { return files::hasExtension(e.name, ".pcpict") && files::hasExtension(e.name, ".pcbook"); }));
    pict::Image img;
    const auto book = readFile("PICOCALC/PICT/PALLA.pcbook");
    CHECK(!pict::parse(book.data(), book.size(), img).empty());    // non e' un'immagine per le altre modalita'
    r.home();
}
void openV1File(Rig& r) {                                           // PP-14, Q7
    fresh(r, false);
    std::vector<std::uint8_t> v1 = {1};
    auto u16 = [&](unsigned v) { v1.push_back(static_cast<std::uint8_t>(v)); v1.push_back(static_cast<std::uint8_t>(v >> 8)); };
    auto f64 = [&](double d) { std::uint64_t q; std::memcpy(&q, &d, 8); for (int i = 0; i < 8; ++i) v1.push_back(static_cast<std::uint8_t>(q >> (8 * i))); };
    const std::string bg = "FONTANA.pcpict";
    u16(static_cast<unsigned>(bg.size())); v1.insert(v1.end(), bg.begin(), bg.end());
    f64(0); f64(10); f64(0); f64(10);
    v1.push_back(1);                                                // ax+b
    u16(3); f64(1); f64(3); f64(2); f64(5); f64(3); f64(7);
    // file tipizzato della v1.17.0 (versione 1 nell'intestazione)
    std::vector<std::uint8_t> raw(16, 0);
    const std::uint32_t magic = 'P' | ('C' << 8) | ('P' << 16) | (static_cast<std::uint32_t>('P') << 24), crc = storage::crc32(v1.data(), v1.size());
    for (int i = 0; i < 4; ++i) { raw[static_cast<std::size_t>(i)] = static_cast<std::uint8_t>(magic >> (8 * i)); raw[static_cast<std::size_t>(8 + i)] = static_cast<std::uint8_t>(v1.size() >> (8 * i)); raw[static_cast<std::size_t>(12 + i)] = static_cast<std::uint8_t>(crc >> (8 * i)); }
    raw[4] = 1;
    raw.insert(raw.end(), v1.begin(), v1.end());
    writeFile("PICOCALC/PPLOT/MELA.pcplot", raw);
    r.key(EXIT); r.home(); r.type("i"); r.settle();
    CHECK(std::find(P(r).lines.begin(), P(r).lines.end(), "[PPLOT]") != P(r).lines.end());
    r.key(pk::Down); r.key(pk::Down); r.key(EXE);                  // [PPLOT]
    CHECK(P(r).lines.front() == "MELA.pcplot *");
    r.key(EXE); r.settle();
    CHECK(S(r).path == Fontana && S(r).points.size() == 3 && S(r).regXY.type == 0 && r.ws().view.xmax == 10 && P(r).picture && S(r).modified);
}
void unsavedOpen(Rig& r) {                                          // PP-15
    fresh(r);
    startPlot(r); plotAt(r, 1, 1); r.key(EXIT);
    r.key(OPTN); r.key(pk::F1); r.key(pk::F1);
    while (!starts(P(r).lines[static_cast<std::size_t>(P(r).selected)], "PALLA")) r.key(pk::Down);
    r.key(EXE);
    CHECK(P(r).modal);                                              // modifiche non salvate: conferma
    r.key(pk::F6);
    CHECK(S(r).path == Fontana && S(r).points.size() == 1);
    r.key(EXE); r.key(pk::F1); r.settle();
    CHECK(S(r).path == "PICOCALC/PICT/PALLA.pcbook" && S(r).points.empty());
}

// ================================================================ 4.2 schermata e menu
void mainScreen(Rig& r) {                                           // PP-16
    fresh(r);
    const auto p = P(r);
    CHECK(p.screen == "main" && p.picture && !p.optn && p.fkeys[0].empty());
    CHECK(graph(r) && graph(r)->hosted());
}
void optnPages(Rig& r) {                                            // PP-17
    fresh(r);
    r.key(OPTN);
    auto k = P(r).fkeys;
    CHECK(k[0] == "FILE" && k[1] == "Plot" && k[2] == "List" && k[3] == "DefG" && k[4] == "MODIFY");
    r.key(pk::F6);
    k = P(r).fkeys;
    CHECK(k[0] == "AXTRNS" && k[1] == "REG" && k[2] == "EDIT" && k[3] == "DELETE" && k[4] == "PLAY");
    r.key(pk::F6);
    k = P(r).fkeys;
    CHECK(k[0] == "PICTURE" && k[1] == "PAN" && k[2] == "FadeI/O");
    r.key(EXIT);
    CHECK(!P(r).optn);
}
void menuConditions(Rig& r) {                                       // PP-18
    fresh(r);
    optn(r, 2, pk::F3);                                             // EDIT senza punti
    CHECK(starts(error(r), "Argument ERROR"));
    optn(r, 2, pk::F4);                                             // DELETE senza punti
    CHECK(starts(error(r), "Argument ERROR"));
    r.key(OPTN); r.key(pk::F6); r.key(pk::F5); r.key(pk::F1);       // PLAY su un'immagine singola
    CHECK(starts(error(r), "Argument ERROR"));
}
void scrollAxes(Rig& r) {                                           // PP-19
    fresh(r);
    const double x0 = r.ws().view.xmin, y0 = r.ws().view.ymin;
    r.key(pk::Right); r.key(pk::Up);
    CHECK(r.ws().view.xmin > x0 && r.ws().view.ymin > y0 && scr(r) == "main");
}
void graphKeys(Rig& r) {                                            // PP-20
    fresh(r);
    r.ws().functions[0].expr = "x"; r.ws().functions[0].selected = true;
    shift(r, pk::F1);
    CHECK(graph(r)->mode() == GraphApp::Mode::Trace && scr(r) == "graph");
    r.key(EXIT);
    shift(r, pk::F3);
    CHECK(graph(r)->screen() == GraphApp::Screen::Window);
    r.key(EXIT);
    CHECK(scr(r) == "main");
}
void gtCycle(Rig& r) {                                              // PP-21
    fresh(r);
    shift(r, pk::F6);
    CHECK(scr(r) == "main");                                        // nessuna schermata aperta ancora
    manualPoints(r);
    optn(r, 1, pk::F3);                                             // List
    shift(r, pk::F6);
    CHECK(scr(r) == "main");
    optn(r, 2, pk::F1); r.key(pk::F2);                              // AXTRNS > T-X
    CHECK(scr(r) == "axtrans");
    shift(r, pk::F6);
    CHECK(scr(r) == "list");
    shift(r, pk::F6);
    CHECK(scr(r) == "main");
    shift(r, pk::F6);
    CHECK(scr(r) == "axtrans");
}
void exitMain(Rig& r) {                                             // PP-22
    fresh(r);
    r.key(EXIT);
    CHECK(scr(r) == "main");
    r.home();
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}

// ================================================================ 4.3 Plot
void plotMode(Rig& r) {                                             // PP-23
    fresh(r);
    startPlot(r);
    CHECK(P(r).pointerX == pplot::Columns / 2 && P(r).pointerY == pplot::Rows / 2);
}
void pointerMove(Rig& r) {                                          // PP-24
    fresh(r);
    startPlot(r);
    r.key(pk::Right); r.key(pk::Down);
    CHECK(P(r).pointerX == pplot::Columns / 2 + 1 && P(r).pointerY == pplot::Rows / 2 + 1);
    r.key(SHIFT); r.key(pk::Left);
    CHECK(P(r).pointerX == pplot::Columns / 2 + 1 - 8);
}
void jumpKeys(Rig& r) {                                             // PP-25, X5
    fresh(r);
    startPlot(r);
    r.type("7");
    int px, py;
    pplot::jumpZone(7, px, py);
    CHECK(P(r).pointerX == px && P(r).pointerY == py && px < 60 && py < 60);
    r.type("3");
    pplot::jumpZone(3, px, py);
    CHECK(P(r).pointerX == px && P(r).pointerY == py);
}
void plotPoint(Rig& r) {                                            // PP-26
    fresh(r);
    startPlot(r);
    r.key(EXE);
    double x, y;
    pplot::toPlane(r.ws().view, pplot::Columns / 2, pplot::Rows / 2, x, y);
    CHECK(S(r).points.size() == 1 && near(S(r).points[0].x, x) && near(S(r).points[0].y, y));
    CHECK(S(r).points[0].color == S(r).set.plotColor && S(r).modified);
}
void undoRedo(Rig& r) {                                             // PP-27
    fresh(r);
    startPlot(r);
    plotAt(r, 1, 0); plotAt(r, 1, 0);
    optn(r, 1, pk::F2);                                             // UNDO
    CHECK(S(r).points.size() == 1 && scr(r) == "plot");
    optn(r, 1, pk::F2);                                             // UNDO di nuovo: il punto torna
    CHECK(S(r).points.size() == 2);
}
void plotToEdit(Rig& r) {                                           // PP-28
    fresh(r);
    startPlot(r); plotAt(r, 0, 0);
    optn(r, 1, pk::F3);                                             // EDIT
    CHECK(scr(r) == "edit");
}
void plotPicture(Rig& r) {                                          // PP-29
    fresh(r);
    startPlot(r); plotAt(r, 0, 0);
    r.key(OPTN); r.key(pk::F1);
    CHECK(P(r).fkeys[0] == "1~20" && P(r).fkeys[1] == "SAVE\xE2\x80\xA2" "AS");
    r.key(EXIT); r.key(EXIT);
}
void plotExit(Rig& r) {                                             // PP-30
    fresh(r);
    startPlot(r); r.key(EXIT);
    CHECK(scr(r) == "main");
    startPlot(r); r.key(AC);
    CHECK(scr(r) == "main");
}
void tooManyPlots(Rig& r) {                                         // PP-31
    fresh(r);
    for (std::size_t k = 0; k < pplot::MaxPoints; ++k) pplot::addPoint(S(r), 0.1, 0.1, 0);
    startPlot(r);
    r.key(EXE);
    const std::string e = error(r);
    ::testutil::report(e.find("Too many plots") != std::string::npos && S(r).points.size() == pplot::MaxPoints, "Too many plots", __FILE__, __LINE__, e);
}
void pointerCoords(Rig& r) {                                        // PP-32
    fresh(r);
    startPlot(r);
    CHECK(r.ws().graph.settings.coord);
    r.fw.draw(board::graphics());
    CHECK(!r.error());
}

// ================================================================ 4.4 fotogrammi
void bookOpen(Rig& r) {                                             // PP-34
    fresh(r);
    openFromList(r, "PALLA");
    CHECK(S(r).kind == pplot::Kind::Book && P(r).frames == 5);
}
// tools/pict_tool.py video: flipbook e compagno copiati dal PC nella stessa cartella; il
// tempo T e' gia' in secondi e l'immagine e' quella del compagno (nessun avviso).
std::vector<std::uint8_t> videoFixture(const char* name) {
    std::ifstream f(std::string(FXAI_SOURCE_ROOT) + "/tests/fixtures/pictplot/" + name, std::ios::binary);
    return std::vector<std::uint8_t>((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
}
void bookFromVideo(Rig& r) {
    fresh(r, false);
    const auto book = videoFixture("VIDEO.pcbook");
    writeFile("PICOCALC/PICT/VIDEO.pcbook", book);
    writeFile("PICOCALC/PICT/VIDEO.pcplot", videoFixture("VIDEO.pcplot"));
    openFromList(r, "VIDEO");
    CHECK(scr(r) == "main" && S(r).kind == pplot::Kind::Book && P(r).frames == 5);
    CHECK(S(r).tStep == 0.1 && S(r).tStart == 0 && S(r).imageCrc == storage::crc32(book.data(), book.size()));
    CHECK(r.fw.apps().context().toastText().find("cambiata") == std::string::npos);
    startPlot(r);
    for (int k = 0; k < 5; ++k) plotAt(r, 3, -2);
    CHECK(S(r).points.size() == 5);
    r.key(EXIT);
    CHECK(std::abs(pplot::timeAt(S(r), 4) - 0.4) < 1e-12);
}
void bookPlot(Rig& r) {                                             // PP-35, X8
    fresh(r);
    openFromList(r, "PALLA");
    startPlot(r);
    for (int k = 0; k < 3; ++k) plotAt(r, 2, 0);
    CHECK(S(r).points.size() == 3);
    r.key(EXIT);
    // sulla schermata il fotogramma dell'ultimo punto; in Plot quello del punto successivo
    CHECK(pplot::frameForShown(S(r), 5) == 2 && pplot::frameForNext(S(r), 5) == 3);
}
void bookLimit(Rig& r) {                                            // PP-36
    fresh(r);
    openFromList(r, "PALLA");
    startPlot(r);
    for (int k = 0; k < 5; ++k) plotAt(r, 1, 0);
    r.key(EXE);
    const std::string e = error(r);
    ::testutil::report(e.find("Too many plots") != std::string::npos && S(r).points.size() == 5, "Too many plots (flipbook)", __FILE__, __LINE__, e);
}
void bookUndo(Rig& r) {                                             // PP-37
    fresh(r);
    openFromList(r, "PALLA");
    startPlot(r);
    plotAt(r, 1, 0); plotAt(r, 1, 0);
    optn(r, 1, pk::F2);
    CHECK(S(r).points.size() == 1 && pplot::frameForNext(S(r), 5) == 1);
}
void playAuto(Rig& r) {                                             // PP-38
    fresh(r);
    openFromList(r, "PALLA");
    r.key(OPTN); r.key(pk::F6); r.key(pk::F5); r.key(pk::F1);       // PLAY > Auto
    CHECK(scr(r) == "play-auto");
    for (int i = 0; i < 40; ++i) { board::host::advance(60); r.settle(1); }
    CHECK(scr(r) == "play-auto");                                    // meno di 15 passi da 300 ms: tre giri di 5 non sono finiti
    for (int i = 0; i < 40 && scr(r) == "play-auto"; ++i) { board::host::advance(310); r.settle(1); }
    CHECK(scr(r) == "main");
}
void playManual(Rig& r) {                                           // PP-39
    fresh(r);
    openFromList(r, "PALLA");
    r.key(OPTN); r.key(pk::F6); r.key(pk::F5); r.key(pk::F2);
    CHECK(scr(r) == "play-manual" && P(r).frame == 0);
    r.key(pk::Right); r.key(pk::Right);
    CHECK(P(r).frame == 2);
    r.key(pk::Left);
    CHECK(P(r).frame == 1);
}
void playExit(Rig& r) {                                             // PP-40
    fresh(r);
    openFromList(r, "PALLA");
    r.key(OPTN); r.key(pk::F6); r.key(pk::F5); r.key(pk::F2);
    r.key(EXIT);
    CHECK(scr(r) == "main");
}
void bookEditFrame(Rig& r) {                                        // PP-41
    fresh(r);
    openFromList(r, "PALLA");
    startPlot(r); plotAt(r, 1, 0); plotAt(r, 1, 0); plotAt(r, 1, 0); r.key(EXIT);
    optn(r, 2, pk::F3);                                             // EDIT dal primo punto
    r.key(pk::Right);
    CHECK(P(r).selected == 1 && scr(r) == "edit");
}

// ================================================================ 4.5 EDIT, colori, DELETE
void editMode(Rig& r) {                                             // PP-42
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F3);
    CHECK(scr(r) == "edit" && P(r).selected == 0 && P(r).blinking == 0);
}
void editMove(Rig& r) {                                             // PP-43, PP-44, PP-45, X7
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F3);
    r.key(pk::Right); r.key(pk::Right);                             // terzo punto
    CHECK(P(r).selected == 2);
    r.key(EXE);
    CHECK(scr(r) == "edit-move");
    const double oldX = S(r).points[2].x;
    for (int i = 0; i < 10; ++i) r.key(pk::Right);
    r.key(EXE);
    CHECK(S(r).points[2].x > oldX && P(r).selected == 3 && scr(r) == "edit");   // il puntatore va al punto successivo
}
void editCancel(Rig& r) {                                           // PP-45
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F3);
    r.key(EXE);
    for (int i = 0; i < 5; ++i) r.key(pk::Down);
    r.key(EXIT);                                                    // annulla lo spostamento
    CHECK(S(r).points[0].x == 4.7 && S(r).points[0].y == -1.4 && scr(r) == "edit");
}
void editExit(Rig& r) {                                             // PP-46
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F3);
    r.key(EXIT);
    CHECK(scr(r) == "main");
}
void setupPlotColor(Rig& r) {                                       // PP-47
    fresh(r);
    manualPoints(r);
    r.key(SETUP);
    CHECK(scr(r) == "setup" && P(r).lines[2] == "Plot Color=Magenta");
    r.key(pk::Down); r.key(pk::Down); r.key(pk::Left);              // Magenta -> Red
    r.key(EXIT);
    for (const auto& p : S(r).points) CHECK(p.color == static_cast<std::uint8_t>(GraphColor::Red));
    CHECK(S(r).set.plotColor == static_cast<std::uint8_t>(GraphColor::Red));
}
void formatAll(Rig& r) {                                            // PP-48
    fresh(r);
    manualPoints(r);
    shiftChar(r, "5");
    CHECK(P(r).menuTitle == "FORMAT");
    r.key(pk::Down); r.key(EXE);                                    // Blue
    for (const auto& p : S(r).points) CHECK(p.color == static_cast<std::uint8_t>(GraphColor::Blue));
    CHECK(S(r).set.plotColor == static_cast<std::uint8_t>(GraphColor::Blue));
}
void listColors(Rig& r) {                                           // PP-49
    fresh(r);
    manualPoints(r);
    pplot::recolorOne(S(r), 1, static_cast<std::uint8_t>(GraphColor::Green));
    optn(r, 1, pk::F3);
    r.fw.draw(board::graphics());
    CHECK(scr(r) == "list" && S(r).points[1].color == static_cast<std::uint8_t>(GraphColor::Green));
}
void setupPlotType(Rig& r) {                                        // PP-50
    fresh(r);
    r.key(SETUP);
    CHECK(P(r).lines[3] == "Plot Type=Cross");
    for (int i = 0; i < 3; ++i) r.key(pk::Down);
    r.key(pk::Right);
    r.key(EXIT);
    CHECK(S(r).set.plotType == pplot::Shape::Filled);
}
void deleteAll(Rig& r) {                                            // PP-51
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F4);
    CHECK(P(r).modal);
    r.key(pk::F6);
    CHECK(S(r).points.size() == 4);
    optn(r, 2, pk::F4); r.key(pk::F1);
    CHECK(S(r).points.empty());
}

// ================================================================ 4.6 Plot List
void plotListScreen(Rig& r) {                                       // PP-52
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    const auto k = P(r).fkeys;
    CHECK(scr(r) == "list" && k[0] == "AXTRNS" && k[1] == "EDIT" && k[2] == "DEL\xE2\x80\xA2" "BTM" && k[3] == "DEL-ALL" && k[4] == "SET");
    CHECK(P(r).row == 0 && P(r).column == 0);
}
void plotListExample(Rig& r) {                                      // X1 (15-13)
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    for (std::size_t k = 0; k < 4; ++k) CHECK(pplot::timeAt(S(r), k) == static_cast<double>(k));
}
void plotListCursor(Rig& r) {                                       // PP-53
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::Down); r.key(pk::Right); r.key(pk::Right);
    CHECK(P(r).row == 1 && P(r).column == 1);                       // T non si sceglie
}
void plotListEdit(Rig& r) {                                         // PP-54
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::Right); r.key(pk::F2);                                // EDIT Y1
    CHECK(P(r).modal);
    r.enter("1.25");
    CHECK(S(r).points[0].y == 1.25);
    r.key(pk::Down); r.type("9"); r.key(EXE);                      // un numero digitato apre la modifica
    CHECK(S(r).points[1].y == 9);
}
void plotListExpr(Rig& r) {                                         // PP-55
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.ws().memory.store('A', 4);
    r.key(pk::F2); r.enter("A/2");
    CHECK(S(r).points[0].x == 2);
    r.key(pk::F2); r.enter("1/0");
    CHECK(starts(error(r), "Math ERROR"));
}
void delBottom(Rig& r) {                                            // PP-56
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F3);                                                  // non sull'ultima: prima la evidenzia
    CHECK(S(r).points.size() == 4 && P(r).row == 3);
    r.key(pk::F3);
    CHECK(S(r).points.size() == 3 && P(r).row == 2);
}
void delAll(Rig& r) {                                               // PP-57
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F4); r.key(pk::F1);
    CHECK(S(r).points.empty());
}
void timeSettingExample(Rig& r) {                                   // PP-58, X2
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F5);
    CHECK(scr(r) == "time" && P(r).lines[0] == "Start=0" && P(r).lines[1] == "Step=1");
    r.type("1"); r.key(EXE);                                        // Start 1 (15-15: «1 EXE 1.5 EXE»)
    r.type("1.5"); r.key(EXE);                                      // Step 1,5
    r.key(EXE);                                                     // poi EXE conferma
    CHECK(scr(r) == "list" && S(r).tStart == 1 && S(r).tStep == 1.5);
    CHECK(pplot::timeAt(S(r), 3) == 5.5);
}
void timeLimitsUi(Rig& r) {                                         // PP-59
    fresh(r);
    optn(r, 1, pk::F3);
    r.key(pk::F5);
    r.key(pk::Down); r.type("0"); r.key(EXE);
    r.key(EXIT);
    CHECK(starts(error(r), "Out of Domain") && S(r).tStep == 1);
    r.key(EXIT);
}
void plotListJump(Rig& r) {                                         // PP-61
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F6); r.key(pk::F1); r.key(pk::F2);                    // JUMP > BOTTOM
    CHECK(P(r).row == 3);
    r.key(pk::F6); r.key(pk::F1); r.key(pk::F1);                    // JUMP > TOP
    CHECK(P(r).row == 0);
}
void plotListToPlot(Rig& r) {                                       // PP-62
    fresh(r);
    optn(r, 1, pk::F3);
    r.key(pk::F6); r.key(pk::F2);
    CHECK(scr(r) == "plot");
}
void plotListReg(Rig& r) {                                          // PP-63
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F6); r.key(pk::F3);                                   // REG
    r.key(pk::F1); r.key(pk::F1);                                   // X > ax+b
    r.settle();
    CHECK(scr(r) == "stat" && app(r)->statistics() != nullptr);
    r.key(EXIT); r.settle();
    CHECK(scr(r) == "list");
}
void plotListStore(Rig& r) {                                        // PP-64
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3);
    r.key(pk::F6); r.key(pk::F4); r.enter("3");                     // STORE X in List 3
    CHECK(r.ws().lists[2] == (std::vector<double>{4.7, 3.3, 1.7, 0}));
    r.key(pk::Right); r.key(pk::F4); r.enter("4");                  // Y in List 4 (la barra resta sulla seconda pagina)
    CHECK(r.ws().lists[3] == (std::vector<double>{-1.4, 0.6, 2, 2.5}));
}
void plotListRecall(Rig& r) {                                       // PP-65
    fresh(r);
    manualPoints(r);
    r.ws().setList(4, {9, 8, 7, 6, 5});
    optn(r, 1, pk::F3);
    r.key(pk::F6); r.key(pk::F5); r.enter("5");                     // RECALL List 5 in X
    CHECK(S(r).points.size() == 5 && S(r).points[0].x == 9 && S(r).points[4].y == 0 && S(r).points[1].y == 0.6);
}
void plotListExit(Rig& r) {                                         // PP-66
    fresh(r);
    optn(r, 1, pk::F3);
    r.key(EXIT);
    CHECK(scr(r) == "main");
    optn(r, 1, pk::F3); r.key(AC);
    CHECK(scr(r) == "main");
    optn(r, 1, pk::F3); shift(r, pk::F6);
    CHECK(scr(r) == "main");
}
void plotListEmpty(Rig& r) {                                        // PP-67
    fresh(r);
    optn(r, 1, pk::F3);
    r.key(pk::F2); r.key(pk::F3);
    CHECK(!r.error() && !P(r).modal && S(r).points.empty());
}

// ================================================================ 4.7 AXTRANS
void axtransOpen(Rig& r) {                                          // PP-68
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1);
    CHECK(P(r).fkeys[0] == "T-Y" && P(r).fkeys[1] == "T-X");
    r.key(pk::F1);
    CHECK(scr(r) == "axtrans" && S(r).ax.plane == pplot::Plane::TY && (S(r).visited & pplot::VisitedAxtrans));
}
void axtransScreen(Rig& r) {                                        // PP-69
    fresh(r);
    manualPoints(r);
    optn(r, 1, pk::F3); r.key(pk::F1); r.key(pk::F2);               // da Plot List: T-X
    r.fw.draw(board::graphics());
    CHECK(scr(r) == "axtrans" && S(r).ax.plane == pplot::Plane::TX && !r.error());
}
void axtransManual(Rig& r) {                                        // PP-71
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    shift(r, pk::F3);                                               // Auto: V-WIN del lato destro non serve
    CHECK(starts(error(r), "Argument ERROR"));
    S(r).set.axtransManual = true;
    shift(r, pk::F3);
    CHECK(scr(r) == "rightwin");
    r.type("-5"); r.key(EXE);
    r.key(EXIT);
    CHECK(scr(r) == "axtrans" && S(r).ax.rightSet && S(r).ax.right.ymin == -5);
}
void axtransAxes(Rig& r) {                                          // PP-72
    fresh(r);
    manualPoints(r);
    r.ws().graph.settings.axes = AxesMode::Off;
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.fw.draw(board::graphics());
    CHECK(pplot::axtransAxes(r.ws().graph.settings.axes) == AxesMode::On && r.ws().graph.settings.axes == AxesMode::Off);
}
void axtransSwitch(Rig& r) {                                        // PP-73, X10
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.key(OPTN);
    CHECK(P(r).fkeys[0] == "Switch" && P(r).fkeys[1].empty() && P(r).fkeys[4] == "P-LINK");
    r.key(pk::F1);
    CHECK(S(r).ax.layout == pplot::Layout::Cutout && P(r).fkeys[1] == "Cutout");
    r.key(pk::F1);
    CHECK(S(r).ax.layout == pplot::Layout::Proportional);
    r.key(pk::F1);
    CHECK(S(r).ax.layout == pplot::Layout::Compressed);
}
void axtransCutout(Rig& r) {                                        // PP-74
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.key(OPTN); r.key(pk::F1); r.key(pk::F2);                      // Switch, Cutout
    CHECK(scr(r) == "cutout");
    r.key(pk::Right); r.key(pk::Right);
    r.key(EXE);
    CHECK(S(r).ax.cutout == 2 * pplot::CutoutStep && scr(r) == "axtrans");
    r.key(OPTN); r.key(pk::F2); r.key(pk::Right); r.key(EXIT);      // EXIT annulla
    CHECK(S(r).ax.cutout == 2 * pplot::CutoutStep);
}
void axtransList(Rig& r) {                                          // PP-75
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.key(OPTN); r.key(pk::F3);
    CHECK(scr(r) == "list");
}
void axtransReg(Rig& r) {                                           // PP-76
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F2);                              // T-X
    r.key(OPTN); r.key(pk::F4); r.key(pk::F1); r.key(pk::F1);       // REG > X > ax+b
    r.settle();
    CHECK(scr(r) == "stat");
    r.key(pk::F6); r.settle();                                      // DRAW
    CHECK(scr(r) == "axtrans" && S(r).regT.type == 0 && !S(r).regXY.present());
    std::vector<double> ts, vs;
    pplot::regressionData(S(r), true, ts, vs);                      // (T, X)
    CHECK(vs.front() == 4.7 && near(S(r).regT.coef[0], stats::fit(stats::Reg::LinearAx, ts, vs).coef[0]));
}
void pLink(Rig& r) {                                                // PP-77
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.key(OPTN); r.key(pk::F5);
    CHECK(scr(r) == "plink" && P(r).blinking == 0);
    r.key(pk::Right);
    CHECK(P(r).blinking == 1);
    r.key(pk::Left); r.key(pk::Left);
    CHECK(P(r).blinking == 3);
    r.key(EXIT);
    CHECK(scr(r) == "axtrans");
}
void axtransExit(Rig& r) {                                          // PP-78
    fresh(r);
    manualPoints(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    r.key(EXIT);
    CHECK(scr(r) == "list");
}
void axtransEmpty(Rig& r) {                                         // PP-79
    fresh(r);
    optn(r, 2, pk::F1); r.key(pk::F1);
    CHECK(starts(error(r), "Argument ERROR") && scr(r) == "main");
}

// ================================================================ 4.8 regressioni
void regMenu(Rig& r) {                                              // PP-80
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2);
    auto k = P(r).fkeys;
    CHECK(k[0] == "X" && k[1] == "Med" && k[2] == "X\xC2\xB2" && k[3] == "X\xC2\xB3" && k[4] == "X\xE2\x81\xB4");
    r.key(pk::F6);
    k = P(r).fkeys;
    CHECK(k[0] == "Log" && k[1] == "Exp" && k[2] == "Pwr" && k[3] == "Sin" && k[4] == "Lgst");
    r.key(EXIT); r.key(EXIT); r.key(EXIT);
}
void regResults(Rig& r) {                                           // PP-81
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F3);       // X²
    r.settle();
    const StatisticsApp* st = app(r)->statistics();
    CHECK(st != nullptr && st->screen() == StatisticsApp::Screen::Results);
    CHECK(st && starts(st->results().title, "QuadReg"));
    std::vector<double> xs, ys;
    pplot::regressionData(S(r), false, xs, ys);
    const stats::Fit f = stats::fit(stats::Reg::Quad, xs, ys);
    bool hasA = false;
    if (st) for (const auto& row : st->results().rows) hasA = hasA || row.first == "a";
    CHECK(hasA && f.ncoef == 3);
    r.key(EXIT); r.settle();
    CHECK(scr(r) == "main");
}
void regCopy(Rig& r) {                                              // PP-82
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);   // ax+b
    r.settle();
    r.key(pk::F5); r.key(EXE); r.settle();                          // COPY nella prima riga libera
    CHECK(!r.ws().functions[0].expr.empty());
    r.key(EXIT); r.settle();
}
void regQuadDraw(Rig& r) {                                          // PP-83, X6
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F3);
    r.settle();
    r.key(pk::F6); r.settle();                                      // DRAW
    std::vector<double> xs, ys;
    pplot::regressionData(S(r), false, xs, ys);
    const stats::Fit f = stats::fit(stats::Reg::Quad, xs, ys);
    CHECK(scr(r) == "main" && S(r).regXY.type == static_cast<int>(stats::Reg::Quad));
    for (int i = 0; i < 3; ++i) CHECK(near(S(r).regXY.coef[static_cast<std::size_t>(i)], f.coef[static_cast<std::size_t>(i)]));
    r.settle();
    bool regression = false;
    for (const auto& p : graph(r)->engine().plots()) regression = regression || p.label == "Regression";
    CHECK(regression);
}
void regTraceSolve(Rig& r) {                                        // PP-83 (TRACE e G-SOLVE sul grafico della regressione)
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);
    r.settle(); r.key(pk::F6); r.settle();
    shift(r, pk::F1);
    CHECK(graph(r)->mode() == GraphApp::Mode::Trace && graph(r)->tracedPoint() < 0);
    r.key(EXIT);
    shift(r, pk::F5); r.key(EXE);                                   // G-SOLVE > ROOT
    r.settle();
    r.key(EXE); r.settle();
    CHECK(graph(r)->mode() == GraphApp::Mode::Results && !graph(r)->solutions().empty());
    r.key(EXIT); r.settle();
}
void regErrors(Rig& r) {                                            // PP-84
    fresh(r);
    pplot::addPoint(S(r), 1, 1, 0);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);
    r.settle();
    CHECK(!error(r).empty());
    r.settle();
    CHECK(scr(r) != "stat");
}
void regKeepsStat(Rig& r) {                                         // PP-86
    fresh(r);
    manualPoints(r);
    r.ws().settings.statRegType = 5;
    r.key(OPTN); r.key(pk::F6); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);
    r.settle();
    CHECK(r.ws().settings.statRegType == 5);
    r.key(EXIT); r.settle();
}

// ================================================================ 4.9 Y=f(x), DefG, MODIFY
void defgList(Rig& r) {                                             // PP-87
    fresh(r);
    optn(r, 1, pk::F4);
    CHECK(scr(r) == "defg" && graph(r)->screen() == GraphApp::Screen::List);
    r.type("x^2"); r.key(EXE);
    ::testutil::report(!r.ws().functions[0].expr.empty() && r.ws().functions[0].type == GraphType::Y, "DefG scrive in Y1", __FILE__, __LINE__, r.ws().functions[0].expr);
}
void defgYOnly(Rig& r) {                                            // PP-88
    fresh(r);
    r.ws().graph.settings.funcType = GraphType::Polar;
    optn(r, 1, pk::F4);
    r.key(pk::F3);
    CHECK(r.ws().graph.settings.funcType == GraphType::Y);
    r.key(pk::F5);                                                  // MODIFY non c'e'
    CHECK(scr(r) == "defg" && !r.error());
}
void drawYFunctions(Rig& r) {                                       // PP-89
    fresh(r);
    r.ws().functions[0].expr = "x"; r.ws().functions[0].selected = true;
    r.ws().functions[1].type = GraphType::Polar; r.ws().functions[1].expr = "1"; r.ws().functions[1].selected = true;
    r.fw.draw(board::graphics()); r.settle();
    const auto& plots = graph(r)->engine().plots();
    const auto& curves = graph(r)->curves();
    bool polarDrawn = false, yDrawn = false;
    for (std::size_t i = 0; i < plots.size() && i < curves.size(); ++i) {
        if (plots[i].type == GraphType::Polar) polarDrawn = polarDrawn || !curves[i].xy.empty();
        if (plots[i].type == GraphType::Y) yDrawn = yDrawn || !curves[i].xy.empty();
    }
    CHECK(yDrawn && !polarDrawn);
}
void modify(Rig& r) {                                               // PP-90
    fresh(r);
    r.ws().functions[0].expr = "Ax^2"; r.ws().functions[0].selected = true;
    r.ws().memory.store('A', 1);
    optn(r, 1, pk::F5);
    CHECK(graph(r)->mode() == GraphApp::Mode::Modify);
    r.key(pk::Right);
    CHECK(r.ws().memory.recall('A') == 2);
    r.key(EXIT);
    CHECK(scr(r) == "main");
    r.ws().functions[1].expr = "Bx"; r.ws().functions[1].selected = true;
    optn(r, 1, pk::F5);
    CHECK(starts(error(r), "Argument ERROR"));                       // piu' di una funzione con variabili (5-36)
}
void defgExit(Rig& r) {                                             // PP-91
    fresh(r);
    optn(r, 1, pk::F4);
    r.key(EXIT);
    CHECK(scr(r) == "main");
}

// ================================================================ 4.10 Fade I/O
void fadeSlider(Rig& r) {                                           // PP-92
    fresh(r);
    optn(r, 3, pk::F3);
    CHECK(scr(r) == "fade" && P(r).fade);
}
void fadeExample(Rig& r) {                                          // PP-93, X4
    fresh(r);
    optn(r, 3, pk::F3);
    r.key(pk::Right); r.key(pk::Right);
    CHECK(S(r).fade == 10);
    r.key(pk::Left);
    CHECK(S(r).fade == 5);
    r.type("20"); r.key(EXE);                                        // il valore diretto
    CHECK(S(r).fade == 20 && scr(r) == "main");
}
void fadeDraw(Rig& r) {                                             // PP-94
    fresh(r);
    S(r).fade = 100;
    r.fw.draw(board::graphics());
    CHECK(!r.error() && pplot::fadePixel(0xC618, 100) == 0xFFFF);
}
void fadeSaved(Rig& r) {                                            // PP-95
    fresh(r);
    optn(r, 3, pk::F3); r.key(pk::Right); r.key(EXE);
    CHECK(!card().exists("PICOCALC/PICT/FONTANA.pcplot"));          // non si salva da solo
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();
    std::vector<std::uint8_t> payload;
    std::uint16_t version = 0;
    CHECK(files::decodeTypedFile(files::FileType::PicturePlot, readFile("PICOCALC/PICT/FONTANA.pcplot"), payload, &version) == Status::Ok);
    pplot::State t;
    CHECK(pplot::decodeFile(payload.data(), payload.size(), version, t) && t.fade == 5);
}

// ================================================================ 4.11 funzioni comuni con Graph
void tracePlots(Rig& r) {                                           // PP-96
    fresh(r);
    manualPoints(r);
    r.ws().functions[0].expr = "x"; r.ws().functions[0].selected = true;
    shift(r, pk::F1);
    CHECK(graph(r)->tracedPoint() < 0);                              // prima il grafico
    r.key(pk::Down);
    CHECK(graph(r)->tracedPoint() == 0);
    r.key(pk::Right);
    double x, y;
    CHECK(graph(r)->tracedPoint() == 1 && graph(r)->cursor(x, y) && x == 3.3 && y == 0.6);
    r.key(pk::Up);
    CHECK(graph(r)->tracedPoint() < 0);
    r.key(EXIT);
}
void traceFormat(Rig& r) {                                          // PP-97
    fresh(r);
    manualPoints(r);
    shift(r, pk::F1);                                               // senza grafici: subito sui punti
    CHECK(graph(r)->tracedPoint() == 0);
    r.key(pk::Right);
    shiftChar(r, "5");
    r.key(pk::Down); r.key(EXE);                                    // Blue
    CHECK(S(r).points[1].color == static_cast<std::uint8_t>(GraphColor::Blue) && S(r).points[0].color == static_cast<std::uint8_t>(GraphColor::Magenta));
    r.key(EXIT);
}
void zoom(Rig& r) {                                                 // PP-98
    fresh(r);
    const double w = r.ws().view.xmax - r.ws().view.xmin;
    shift(r, pk::F2);
    r.key(pk::Down); r.key(pk::Down); r.key(EXE);                   // IN
    r.settle();
    r.key(EXE); r.settle();
    CHECK(r.ws().view.xmax - r.ws().view.xmin < w);
}
void vwin(Rig& r) {                                                 // PP-99
    fresh(r);
    shift(r, pk::F3);
    CHECK(graph(r)->screen() == GraphApp::Screen::Window);
    r.key(pk::F3);                                                  // STANDRD
    r.key(EXIT);
    CHECK(r.ws().view.xmin == -10 && r.ws().view.xmax == 10 && scr(r) == "main");
}
void sketch(Rig& r) {                                               // PP-100
    fresh(r);
    S(r).set.sketchColor = static_cast<std::uint8_t>(GraphColor::Cyan);
    shift(r, pk::F4);
    for (int i = 0; i < 7; ++i) r.key(pk::Down);                    // Vertical
    r.key(EXE);
    r.key(EXE); r.settle();
    const auto& sk = graph(r)->hostSketch();
    CHECK(sk.size() == 1 && sk[0].color == static_cast<std::uint8_t>(GraphColor::Cyan) && r.ws().graph.sketch.empty());
    r.key(EXIT);
}
void gsolve(Rig& r) {                                               // PP-101
    fresh(r);
    r.ws().functions[0].expr = "x^2-1"; r.ws().functions[0].selected = true;
    shift(r, pk::F5); r.key(EXE); r.settle();                       // ROOT
    CHECK(graph(r)->mode() == GraphApp::Mode::Results && !graph(r)->solutions().empty());
    CHECK(near(std::abs(graph(r)->solutions()[0].first), 1, 1e-9));
    r.key(EXIT);
}
void pan(Rig& r) {                                                  // PP-102
    fresh(r);
    optn(r, 3, pk::F2);
    CHECK(graph(r)->mode() == GraphApp::Mode::Pointer && scr(r) == "graph");
    r.key(EXIT);
    CHECK(scr(r) == "main");
}
void pictureStore(Rig& r) {                                         // PP-103
    fresh(r);
    manualPoints(r);
    r.key(OPTN); r.key(pk::F6); r.key(pk::F6); r.key(pk::F1); r.key(pk::F1);   // PICTURE > 1~20
    r.enter("3"); r.settle(); r.settle();
    CHECK(card().exists("PICOCALC/PICT/PICT03.pcpict"));
}

// ================================================================ 4.12 SET UP
void setupScreen(Rig& r) {                                          // PP-104
    fresh(r);
    r.key(SETUP);
    const auto l = P(r).lines;
    CHECK(l.size() == 13 && l[0] == "Axtrans Wind=Auto" && l[1] == "Graph Func=On" && l[2] == "Plot Color=Magenta" && l[3] == "Plot Type=Cross" &&
          l[4] == "Sketch Color=Magenta" && l[5] == "Sketch Line=Normal" && l[9] == "Grid=Off" && l[10] == "Axes=On" && l[11] == "Label=Off");
    r.key(EXIT);
    CHECK(scr(r) == "main");
}
void settingsFromFile(Rig& r) {                                     // PP-105
    fresh(r);
    r.ws().graph.settings.grid = GridMode::Line;
    r.ws().view.xmax = 12;
    r.home();                                                       // uscendo restano nel record
    CHECK(S(r).set.grid == GridMode::Line && S(r).view.xmax == 12);
    r.type("5"); r.settle();                                        // in Graph le si cambia
    r.ws().graph.settings.grid = GridMode::Off;
    r.ws().view.xmax = 3;
    r.home(); r.type("i"); r.settle();                              // tornano quelle di Picture Plot
    CHECK(r.ws().graph.settings.grid == GridMode::Line && r.ws().view.xmax == 12);
}
void settingsCalculator(Rig& r) {                                   // PP-106
    fresh(r);
    r.home();
    r.ws().graph.settings.coord = false;
    r.ws().settings.angle = AngleMode::Degrees;
    r.type("i"); r.settle();
    CHECK(!r.ws().graph.settings.coord && r.ws().settings.angle == AngleMode::Degrees);
    r.ws().graph.settings.coord = true;
}

// ================================================================ 4.13 altri capitoli
void graphBackground(Rig& r) {                                      // PP-107
    fresh(r);
    startPlot(r); plotAt(r, 1, 1); r.key(EXIT);
    optn(r, 1, pk::F1); r.key(pk::F2); r.settle();
    r.home();
    r.ws().graph.settings.background = BackgroundFile;
    r.ws().graph.settings.backgroundFile = Fontana;
    r.type("5"); r.settle();
    r.key(pk::F6); r.settle();
    CHECK(!r.error());
    r.ws().graph.settings.background = 0;
    r.ws().graph.settings.backgroundFile.clear();
    r.home();
}
void stripPicturePlot(Rig& r) {                                     // PP-108
    fresh(r);
    startPlot(r); plotAt(r, 1, 1); r.key(EXIT);
    r.home();
    const eact::StripInfo& k = eact::stripInfo(eact::StripKind::PicturePlot);
    CHECK(eact::stripAvailable(eact::StripKind::PicturePlot) && k.app == AppId::PicturePlot && k.parts != 0);
    // la striscia porta la sezione 0x0111 v2 (Q25): lo stato si rilegge com'era
    std::vector<std::uint8_t> sec;
    pplot::encode(S(r), sec);
    pplot::State back;
    CHECK(sec[0] == 2 && pplot::decode(back, sec.data(), sec.size()) && back == S(r));
}
void memoryPictplot(Rig& r) {                                       // PP-109
    fresh(r);
    startPlot(r); plotAt(r, 1, 1); r.key(EXIT);
    r.home();
    r.fw.apps().open(AppId::Memory);
    r.key(pk::Up);                                                  // l'ultima voce: PICTPLOT
    r.key(pk::F1); r.key(EXE);
    CHECK(S(r) == pplot::State{} && card().exists(Fontana));         // le immagini restano
    r.home();
    r.type("i"); r.settle();
    CHECK(scr(r) == "files");                                       // di nuovo la lista dei file
    r.key(EXIT);
}
void recordRoundTrip(Rig& r) {                                      // PP-111 (W)
    fresh(r);
    manualPoints(r);
    S(r).fade = 15;
    r.home();
    std::vector<std::uint8_t> blob = serializeWorkspace(r.ws());
    auto back = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(blob.data(), blob.size(), *back) && back->pictplot == S(r));
}
// Tempi del disegno sul PC (rapporto SVILUPPO §6; sul Cortex-M33 HW-536, HW-546): la schermata
// con l'immagine e 999 punti, AXTRANS con 999 punti. Solo misure, nessun limite.
void drawTime(Rig& r) {
    fresh(r);
    for (std::size_t k = 0; k < pplot::MaxPoints; ++k) pplot::addPoint(S(r), -6 + 12.0 * static_cast<double>(k) / 999, std::sin(static_cast<double>(k)), 0);
    auto time = [&](const char* what) {
        r.fw.draw(board::graphics());
        const auto t0 = std::chrono::steady_clock::now();
        for (int i = 0; i < 20; ++i) app(r)->draw(r.fw.apps().context(), board::graphics());
        const double ms = std::chrono::duration<double, std::milli>(std::chrono::steady_clock::now() - t0).count() / 20;
        std::printf("drawTime %s: %.3f ms\n", what, ms);
        CHECK(ms > 0);
    };
    time("schermata, immagine e 999 punti");
    optn(r, 2, pk::F1); r.key(pk::F1);
    time("AXTRANS T-Y, 999 punti");
    r.key(EXIT); r.key(EXIT);
}
} // namespace

int main() {
    board::init();
    auto r = std::make_unique<Rig>();
    firstEntryList(*r); reopenLast(*r); fileListFolders(*r); fileDelete(*r); fileSearch(*r); fileDetail(*r); fileMenuOpen(*r);
    saveKeepsImage(*r); saveAsFolder(*r); saveAsOverwrite(*r); openRestores(*r); otherModesImage(*r); bookOnlyHere(*r);
    openV1File(*r); unsavedOpen(*r);
    mainScreen(*r); optnPages(*r); menuConditions(*r); scrollAxes(*r); graphKeys(*r); gtCycle(*r); exitMain(*r);
    plotMode(*r); pointerMove(*r); jumpKeys(*r); plotPoint(*r); undoRedo(*r); plotToEdit(*r); plotPicture(*r); plotExit(*r);
    tooManyPlots(*r); pointerCoords(*r);
    bookOpen(*r); bookFromVideo(*r); bookPlot(*r); bookLimit(*r); bookUndo(*r); playAuto(*r); playManual(*r); playExit(*r); bookEditFrame(*r);
    editMode(*r); editMove(*r); editCancel(*r); editExit(*r); setupPlotColor(*r); formatAll(*r); listColors(*r); setupPlotType(*r); deleteAll(*r);
    plotListScreen(*r); plotListExample(*r); plotListCursor(*r); plotListEdit(*r); plotListExpr(*r); delBottom(*r); delAll(*r);
    timeSettingExample(*r); timeLimitsUi(*r); plotListJump(*r); plotListToPlot(*r); plotListReg(*r); plotListStore(*r); plotListRecall(*r);
    plotListExit(*r); plotListEmpty(*r);
    axtransOpen(*r); axtransScreen(*r); axtransManual(*r); axtransAxes(*r); axtransSwitch(*r); axtransCutout(*r); axtransList(*r);
    axtransReg(*r); pLink(*r); axtransExit(*r); axtransEmpty(*r);
    regMenu(*r); regResults(*r); regCopy(*r); regQuadDraw(*r); regTraceSolve(*r); regErrors(*r); regKeepsStat(*r);
    defgList(*r); defgYOnly(*r); drawYFunctions(*r); modify(*r); defgExit(*r);
    fadeSlider(*r); fadeExample(*r); fadeDraw(*r); fadeSaved(*r);
    tracePlots(*r); traceFormat(*r); zoom(*r); vwin(*r); sketch(*r); gsolve(*r); pan(*r); pictureStore(*r);
    setupScreen(*r); settingsFromFile(*r); settingsCalculator(*r);
    graphBackground(*r); stripPicturePlot(*r); memoryPictplot(*r); recordRoundTrip(*r); drawTime(*r);
    return testutil::finish("picture_plot_flow_test");
}
