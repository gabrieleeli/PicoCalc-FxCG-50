// PICTURE PLOT (solo Pimoroni Pico Plus 2 W). v1.17.0: modalita' Base. v1.30.0:
// parita' con il capitolo 15 del manuale fx-CG50 (descrizione del comportamento,
// nessun codice o grafica copiati) — docs/PICTURE_PLOT.md, voci PP-01...PP-112 di
// docs/reports/ANALISI_FONTI_v1.30.0.md. Questo sorgente: la schermata con
// l'immagine (GraphApp ospitata con GraphHost), la barra di OPTN, Plot con i salti
// 1-9 e un punto per fotogramma, UNDO, EDIT, PLAY, Fade I/O, FORMAT, SHIFT F6 G<->T,
// apertura e salvataggio (file compagno .pcplot, files::AtomicWrite a passi).
// La lista dei file, Plot List, il SET UP e il tempo T sono in picture_plot_list.cpp;
// AXTRANS e REG in picture_plot_axtrans.cpp.
#include "picture_plot_ui.hpp"
#include "number_format.hpp"
#include "storage.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using namespace ppui;
namespace {
// ---- barre F1-F6 (15-3, 15-4)
const FKeyPage kFilePage{{{"OPEN", ActOpen}, {"SAVE", ActSave}, {"SAVE\xE2\x80\xA2" "AS", ActSaveAs}, {}, {}, {}}};
const FKeyMenu kFileMenu{&kFilePage, 1, nullptr};
const FKeyPage kAxPage{{{"T-Y", ActTY}, {"T-X", ActTX}, {}, {}, {}, {}}};
const FKeyMenu kAxMenu{&kAxPage, 1, nullptr};
const FKeyPage kPlayPage{{{"Auto", ActPlayAuto}, {"Manual", ActPlayManual}, {}, {}, {}, {}}};
const FKeyMenu kPlayMenu{&kPlayPage, 1, nullptr};
const FKeyPage kPictPage{{{"1~20", ActPict}, {"SAVE\xE2\x80\xA2" "AS", ActPictSaveAs}, {}, {}, {}, {}}};
const FKeyMenu kPictMenu{&kPictPage, 1, nullptr};
const FKeyPage kMainPages[] = {
    {{{"FILE", -1, &kFileMenu}, {"Plot", ActPlot}, {"List", ActList}, {"DefG", ActDefG}, {"MODIFY", ActModify}, {}}},
    {{{"AXTRNS", -1, &kAxMenu}, {"REG", -1, &kStatRegMenu}, {"EDIT", ActEdit}, {"DELETE", ActDelete}, {"PLAY", -1, &kPlayMenu}, {}}},
    {{{"PICTURE", -1, &kPictMenu}, {"PAN", ActPan}, {"FadeI/O", ActFade}, {}, {}, {}}}};
const FKeyMenu kMainMenu{kMainPages, 3, nullptr};
const FKeyPage kPlotPage{{{"PICTURE", -1, &kPictMenu}, {"UNDO", ActUndo}, {"EDIT", ActEdit}, {}, {}, {}}};
const FKeyMenu kPlotMenu{&kPlotPage, 1, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNoneMenu{&kNonePage, 1, nullptr};

constexpr int T = graphgeo::Top;
const char* const kColorNames[] = {"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow"};

pplot::State& st(Context& ctx) { return ctx.ws.pictplot; }
bool isBook(const std::string& path) { return files::hasExtension(path, pplot::BookExtension); }
std::string nameOf(const std::string& path) { const std::size_t s = path.rfind('/'); return s == std::string::npos ? path : path.substr(s + 1); }
void checkStatus(files::Status s, const char* what) {
    if (s == files::Status::Ok) return;
    if (s == files::Status::NotFound) throw MathError(std::string("Data ERROR: ") + what + " non trovato");
    if (s == files::Status::Full) throw MathError("Memory ERROR: microSD piena");
    if (s == files::Status::NoCard) throw MathError("Storage ERROR: microSD assente");
    throw MathError(std::string("Storage ERROR: ") + what + " non leggibile o non scrivibile");
}
std::string num(double v) { return std::isfinite(v) ? formatReal(v, DisplayFormat{DisplayMode::Norm1, 0}) : std::string("--"); }
} // namespace

namespace ppui {
// ---------------------------------------------------------------- colori, forme, testi
std::uint16_t inkOf(std::uint8_t color) noexcept { return graphview::lineColor(color); }
void drawShape(gfx::Canvas& c, int x, int y, pplot::Shape shape, std::uint16_t col) {
    switch (shape) {
    case pplot::Shape::Square:
        c.rect(x - 3, y - 3, 7, 7, col, false);
        c.rect(x - 2, y - 2, 5, 5, col, false);
        break;
    case pplot::Shape::Filled: c.rect(x - 3, y - 3, 7, 7, col, true); break;
    case pplot::Shape::Cross:
        for (int d = -3; d <= 3; ++d) {
            c.pixel(x + d, y + d, col); c.pixel(x + d + 1, y + d, col);
            c.pixel(x + d, y - d, col); c.pixel(x + d + 1, y - d, col);
        }
        break;
    }
}
void drawHeaderLine(gfx::Canvas& c, const std::string& left, const std::string& badge) {
    c.rect(0, T, ui::ScreenW, 14, 0xFFFF, true);
    ui::textFit(c, 3, T + 1, left, ui::ScreenW - 50, Ink, font::Face::Small);
    if (!badge.empty()) {
        const int w = font::measure(font::Face::Small, badge.c_str()).width + 6;
        c.rect(ui::ScreenW - w - 2, T + 1, w, 12, Accent, true);
        ui::text(c, ui::ScreenW - w + 1, T + 1, badge.c_str(), 0xFFFF, font::Face::Small);
    }
}
void markChanged(Context& ctx) { st(ctx).modified = true; ctx.markDirty(); }

// ---------------------------------------------------------------- immagine e fotogrammi
std::size_t frames(const V& v) noexcept { return !v.book.frames.empty() ? v.book.frames.size() : v.picture.empty() ? 0 : 1; }
const pict::Image* frameImage(const V& v, std::size_t k) noexcept {
    if (!v.book.frames.empty()) return &v.book.frames[std::min(k, v.book.frames.size() - 1)];
    return v.picture.empty() ? nullptr : &v.picture;
}
std::size_t shownFrame(Context& ctx, const V& v) noexcept {
    const std::size_t n = v.book.frames.size();
    if (n == 0) return 0;
    const pplot::State& s = st(ctx);
    switch (v.mode) {
    case Mode::Play: return std::min(v.playFrame, n - 1);
    case Mode::Plot: return pplot::frameForNext(s, n);
    case Mode::Edit: return static_cast<std::size_t>(std::clamp(v.edit, 0, static_cast<int>(n) - 1));
    case Mode::PLink: return static_cast<std::size_t>(std::clamp(v.plink, 0, static_cast<int>(n) - 1));
    default: return pplot::frameForShown(s, n);
    }
}
void loadImage(Context& ctx, V& v, bool force) {
    pplot::State& s = st(ctx);
    if (!force && v.loaded == s.path) return;
    v.loaded = s.path;
    v.picture = pict::Image{};
    v.book = pplot::Book{};
    v.imageError.clear();
    if (s.path.empty()) return;
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) { v.imageError = "microSD assente: immagine non disponibile"; return; }
    std::vector<std::uint8_t> data;
    const bool book = isBook(s.path);
    files::Status r = files::readAll(*fs, s.path, data, book ? pplot::MaxBookBytes : pict::maxEncodedBytes() + 256);
    if (r == files::Status::NotFound && !book && s.path.rfind(files::PictFolder, 0) == 0) {
        // sfondo della Base (v1.17.0): un nome in PICT o in CAPT
        const std::string capt = files::join(files::CaptureFolder, nameOf(s.path));
        if (files::readAll(*fs, capt, data, pict::maxEncodedBytes() + 256) == files::Status::Ok) { s.path = capt; v.loaded = capt; r = files::Status::Ok; }
    }
    if (r != files::Status::Ok) { v.imageError = r == files::Status::NotFound ? "immagine non trovata: " + nameOf(s.path) : "immagine non leggibile"; return; }
    const std::string e = book ? pplot::parseBook(data.data(), data.size(), v.book) : pict::parse(data.data(), data.size(), v.picture);
    if (!e.empty()) { v.imageError = "Data ERROR: " + e; v.book = pplot::Book{}; v.picture = pict::Image{}; return; }
    s.kind = book ? pplot::Kind::Book : pplot::Kind::Picture;
    const std::uint32_t crc = storage::crc32(data.data(), data.size());
    if (s.imageCrc != 0 && s.imageCrc != crc) ctx.toast("L'immagine e' cambiata dall'ultimo salvataggio: i punti restano", 2500);
    s.imageCrc = crc;
}

// ---------------------------------------------------------------- Host (GraphHost)
const pict::Image* Host::frame() const { return frameImage(v_, shownFrame(ctx_, v_)); }
void Host::drawPlots(gfx::Canvas& c, const graph::Viewport& vp) {
    const pplot::State& s = ctx_.ws.pictplot;
    for (const pplot::Point& p : s.points) {
        const double sx = vp.screenX(p.x), sy = vp.screenY(p.y);
        if (!vp.inside(sx, sy, 8)) continue;
        drawShape(c, static_cast<int>(std::lround(sx)), static_cast<int>(std::lround(sy)), s.set.plotType, inkOf(p.color));
    }
}
std::vector<std::string> Host::extraGraphs() const {
    const pplot::State& s = ctx_.ws.pictplot;
    if (!s.regXY.present()) return {};
    return {s.regXY.fit().expression()};
}
bool Host::plotAt(std::size_t k, double& x, double& y) const {
    const pplot::State& s = ctx_.ws.pictplot;
    if (k >= s.points.size()) return false;
    x = s.points[k].x; y = s.points[k].y;
    return true;
}
void Host::recolor(Context& ctx, std::size_t k, std::uint8_t color) { pplot::recolorOne(ctx.ws.pictplot, k, color); ctx.markDirty(); }
std::uint64_t Host::fingerprint() const {
    const pplot::State& s = ctx_.ws.pictplot;
    std::uint64_t h = 1469598103934665603ull;
    auto mix = [&h](const void* p, std::size_t n) { const auto* b = static_cast<const std::uint8_t*>(p); for (std::size_t i = 0; i < n; ++i) { h ^= b[i]; h *= 1099511628211ull; } };
    for (const pplot::Point& p : s.points) { mix(&p.x, 8); mix(&p.y, 8); mix(&p.color, 1); }
    const std::size_t f = shownFrame(ctx_, v_);
    const std::uint8_t meta[3] = {static_cast<std::uint8_t>(s.set.plotType), s.fade, static_cast<std::uint8_t>(f)};
    mix(meta, 3);
    mix(v_.loaded.data(), v_.loaded.size());
    return h;
}

// ---------------------------------------------------------------- file
void openFile(Context& ctx, V& v, const FileEntry& e) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: microSD assente");
    pplot::State t;
    const std::size_t maxRaw = files::fileType(files::FileType::PicturePlot).maxBytes + files::HeaderBytes;
    if (e.v1) {
        // .pcplot della v1.17.0 (Q7): lo sfondo per nome in PICT o in CAPT
        std::vector<std::uint8_t> raw, payload;
        checkStatus(files::readAll(*fs, e.path, raw, maxRaw), "file");
        std::uint16_t version = 0;
        if (files::decodeTypedFile(files::FileType::PicturePlot, raw, payload, &version) != files::Status::Ok) throw MathError("Data ERROR: file Picture Plot danneggiato");
        pplot::V1File v1;
        if (!pplot::decodeFile(payload.data(), payload.size(), version, t, &v1)) throw MathError("Data ERROR: file Picture Plot danneggiato");
        t.path = v1.background.empty() ? std::string() : files::join(files::PictFolder, v1.background);
        t.kind = t.path.empty() ? pplot::Kind::None : pplot::Kind::Picture;
        const GraphSettings& g = ctx.ws.graph.settings;
        t.set.sketchLine = g.sketchLine; t.set.grid = g.grid; t.set.axes = g.axes; t.set.label = g.label;
        t.modified = true;                                   // si salva come compagno della sua immagine
    } else {
        t.path = e.path;
        t.kind = e.kind;
        const std::string comp = pplot::companionPath(e.path);
        std::vector<std::uint8_t> raw, payload;
        const files::Status r = files::readAll(*fs, comp, raw, maxRaw);
        if (r == files::Status::Ok) {
            std::uint16_t version = 0;
            if (files::decodeTypedFile(files::FileType::PicturePlot, raw, payload, &version) != files::Status::Ok ||
                !pplot::decodeFile(payload.data(), payload.size(), version, t))
                throw MathError("Data ERROR: dati di Picture Plot danneggiati (" + nameOf(comp) + ")");
            t.path = e.path; t.kind = e.kind;
        } else {
            // Immagine senza dati: impostazioni comuni della calcolatrice.
            pplot::captureShared(t, ctx.ws.graph.settings, ctx.ws.view);
        }
    }
    t.everOpened = true;
    t.frame = 0;
    t.visited = 0;
    const bool fresh = !t.modified && t.points.empty() && t.imageCrc == 0;
    ctx.ws.pictplot = std::move(t);
    v.undo = {};
    v.graph.host(ctx, v.host.get());                    // un'altra immagine: segni, zoom e strumenti di prima si tolgono
    loadImage(ctx, v, true);
    const pict::Image* first = frameImage(v, 0);
    if (fresh && !e.v1 && first && validateView(first->view).empty()) {
        // V-Window dell'immagine (come BGV-WIN di Graph, 5-11), se l'immagine non ha dati.
        pplot::State& s = st(ctx);
        const ViewWindow keep = ctx.ws.view;
        s.view = first->view;
        s.view.tmin = keep.tmin; s.view.tmax = keep.tmax; s.view.tstep = keep.tstep;
    }
    pplot::applyShared(st(ctx), ctx.ws.graph.settings, ctx.ws.view);
    ctx.markDirty();
    showMain(ctx, v);
}
void saveFile(Context& ctx, V& v, const std::string& imagePath, bool copyImage) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: microSD assente");
    pplot::State& s = st(ctx);
    if (s.path.empty()) throw MathError("Argument ERROR: nessuna immagine aperta");
    pplot::captureShared(s, ctx.ws.graph.settings, ctx.ws.view);
    v.writes.clear();
    if (copyImage && imagePath != s.path) {
        std::vector<std::uint8_t> data;
        checkStatus(files::readAll(*fs, s.path, data, isBook(s.path) ? pplot::MaxBookBytes : pict::maxEncodedBytes() + 256), "immagine");
        v.writes.push_back({imagePath, std::move(data)});
    }
    pplot::State copy = s;
    copy.path = imagePath;
    v.writes.push_back({pplot::companionPath(imagePath), files::encodeTypedFile(files::FileType::PicturePlot, pplot::encodeFile(copy))});
    v.afterWrites = [&v, imagePath](Context& c) {
        pplot::State& t = c.ws.pictplot;
        t.path = imagePath;
        v.loaded = imagePath;
        t.modified = false;
        c.markDirty();
        c.toast("Salvato " + nameOf(imagePath));
    };
}

// ---------------------------------------------------------------- schermata
void showMain(Context& ctx, V& v) {
    (void)ctx;
    v.screen = Screen::Main;
    v.mode = Mode::View;
    v.optn = false;
    v.fadeOpen = false;
    v.shell.fkeys.set(&kMainMenu);
}
void enterMain(Context& ctx, V& v) {
    loadImage(ctx, v);
    pplot::applyShared(st(ctx), ctx.ws.graph.settings, ctx.ws.view);
    showMain(ctx, v);
}
void cycle(Context& ctx, V& v) {
    // SHIFT F6 G<->T (15-12): Picture Plot -> AXTRANS -> Plot List -> Picture Plot, con le schermate gia' aperte.
    const pplot::State& s = st(ctx);
    switch (v.screen) {
    case Screen::Main:
        if ((s.visited & pplot::VisitedAxtrans) && !s.points.empty()) { openAxtrans(ctx, v, s.ax.plane); return; }
        if (s.visited & pplot::VisitedList) { openList(ctx, v); return; }
        return;
    case Screen::Axtrans: openList(ctx, v); return;
    case Screen::List: showMain(ctx, v); return;
    default: return;
    }
}
} // namespace ppui

namespace {
void pointerToPoint(Context& ctx, V& v, std::size_t k) {
    const pplot::State& s = st(ctx);
    if (k >= s.points.size()) return;
    double px, py;
    pplot::toScreen(ctx.ws.view, s.points[k].x, s.points[k].y, px, py);
    v.px = std::clamp(static_cast<int>(std::lround(std::clamp(px, -1e6, 1e6))), 0, pplot::Columns - 1);
    v.py = std::clamp(static_cast<int>(std::lround(std::clamp(py, -1e6, 1e6))), 0, pplot::Rows - 1);
}
bool movePointer(Context& ctx, V& v, const KeyEvent& ev) {
    const int step = ctx.shift() ? 8 : 1;
    if (ev.is(Key::Left)) v.px = std::max(0, v.px - step);
    else if (ev.is(Key::Right)) v.px = std::min(pplot::Columns - 1, v.px + step);
    else if (ev.is(Key::Up)) v.py = std::max(0, v.py - step);
    else if (ev.is(Key::Down)) v.py = std::min(pplot::Rows - 1, v.py + step);
    else if (ev.is(Key::Char) && !ev.ctrl && ev.ch >= '1' && ev.ch <= '9') (void)pplot::jumpZone(ev.ch - '0', v.px, v.py);   // 15-8
    else return false;
    return true;
}
void requirePoints(Context& ctx) { if (st(ctx).points.empty()) throw MathError("Argument ERROR: nessun punto sulla schermata"); }
} // namespace
namespace ppui {
void startPlot(V& v) {
    v.screen = Screen::Main;
    v.mode = Mode::Plot;
    v.optn = false;
    v.px = pplot::Columns / 2; v.py = pplot::Rows / 2;      // 15-7: puntatore al centro
    v.shell.fkeys.set(&kPlotMenu);
}
} // namespace ppui
namespace {
void startEdit(Context& ctx, V& v) {
    requirePoints(ctx);
    v.screen = Screen::Main;
    v.mode = Mode::Edit;
    v.optn = false;
    v.edit = 0;
    v.editSelected = false;
    v.blinkStart = ctx.now();
    pointerToPoint(ctx, v, 0);
    v.shell.fkeys.set(&kNoneMenu);
}
void plotHere(Context& ctx, V& v) {
    pplot::State& s = st(ctx);
    double x, y;
    pplot::toPlane(ctx.ws.view, v.px, v.py, x, y);
    pplot::addPoint(s, x, y, frames(v));
    v.undo = {};
    ctx.markDirty();
}
void mainAction(Context& ctx, V& v, int a) {
    pplot::State& s = st(ctx);
    v.optn = false;
    if (a >= 100 && a < 100 + static_cast<int>(stats::Reg::Count)) { startRegression(ctx, v, a, false); return; }
    switch (a) {
    case ActOpen: openFiles(ctx, v, FilePurpose::Open); return;
    case ActSave: saveFile(ctx, v, s.path, false); return;
    case ActSaveAs:
        if (s.path.empty()) throw MathError("Argument ERROR: nessuna immagine aperta");
        openFiles(ctx, v, FilePurpose::SaveAs);
        return;
    case ActPlot: startPlot(v); return;
    case ActList: openList(ctx, v); return;
    case ActDefG: v.graph.hostList(ctx); return;
    case ActModify: v.graph.hostModify(ctx); return;
    case ActTY: case ActTX: openAxtrans(ctx, v, a == ActTY ? pplot::Plane::TY : pplot::Plane::TX); return;
    case ActEdit: startEdit(ctx, v); return;
    case ActDelete: requirePoints(ctx); v.shell.confirm.open("Cancellare tutti i punti?", ConfirmDelete); return;
    case ActPlayAuto: case ActPlayManual:
        if (v.book.frames.empty()) throw MathError("Argument ERROR: PLAY solo con un flipbook (.pcbook)");
        v.mode = Mode::Play;
        v.playAuto = a == ActPlayAuto;
        v.playStep = 0;
        v.playFrame = 0;
        v.playLast = ctx.now();
        v.shell.fkeys.set(&kNoneMenu);
        return;
    case ActPict: case ActPictSaveAs: v.graph.hostPicture(ctx, a == ActPict ? 0 : 1); return;
    case ActPan: v.graph.hostPan(ctx); return;
    case ActFade:
        if (frames(v) == 0) throw MathError("Argument ERROR: nessuna immagine di sfondo");
        v.fadeOpen = true;
        return;
    case ActUndo:
        if (!pplot::undo(s, v.undo, frames(v))) throw MathError("Argument ERROR: niente da annullare");
        ctx.markDirty();
        return;
    default: return;
    }
}
void plotKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (v.optn) {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a >= 0) {
            v.optn = false;
            if (a == ActEdit) { startEdit(ctx, v); return; }
            mainAction(ctx, v, a);
            if (v.mode == Mode::Plot) v.shell.fkeys.set(&kPlotMenu);
            return;
        }
        if (ev.is(Key::Exit)) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else v.optn = false; return; }
    }
    if (ev.is(Key::Optn)) { v.optn = true; v.shell.fkeys.set(&kPlotMenu); return; }
    if (movePointer(ctx, v, ev)) return;
    if (ev.is(Key::Exe)) { plotHere(ctx, v); return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) { showMain(ctx, v); return; }
}
void editKey(Context& ctx, V& v, const KeyEvent& ev) {
    pplot::State& s = st(ctx);
    const int n = static_cast<int>(s.points.size());
    if (n == 0) { showMain(ctx, v); return; }
    v.edit = std::clamp(v.edit, 0, n - 1);
    if (!v.editSelected) {
        if (ev.is(Key::Left) || ev.is(Key::Right)) { v.edit = (v.edit + (ev.is(Key::Left) ? n - 1 : 1)) % n; pointerToPoint(ctx, v, static_cast<std::size_t>(v.edit)); return; }
        if (ev.is(Key::Exe)) { v.editSelected = true; v.blinkStart = ctx.now(); return; }
        if (ev.is(Key::Exit) || ev.is(Key::AC)) { showMain(ctx, v); return; }
        return;
    }
    if (movePointer(ctx, v, ev)) return;
    if (ev.is(Key::Exe)) {
        double x, y;
        pplot::toPlane(ctx.ws.view, v.px, v.py, x, y);
        pplot::movePoint(s, static_cast<std::size_t>(v.edit), x, y);
        ctx.markDirty();
        v.editSelected = false;
        if (v.edit + 1 < n) ++v.edit;                          // 15-9: il puntatore va al punto successivo
        pointerToPoint(ctx, v, static_cast<std::size_t>(v.edit));
        return;
    }
    if (ev.is(Key::Exit)) { v.editSelected = false; pointerToPoint(ctx, v, static_cast<std::size_t>(v.edit)); return; }
    if (ev.is(Key::AC)) { showMain(ctx, v); return; }
}
void playKey(Context& ctx, V& v, const KeyEvent& ev) {
    const std::size_t n = v.book.frames.size();
    if (ev.is(Key::Exit) || ev.is(Key::AC) || n == 0) { showMain(ctx, v); return; }
    if (!v.playAuto && (ev.is(Key::Left) || ev.is(Key::Right))) v.playFrame = (v.playFrame + (ev.is(Key::Left) ? n - 1 : 1)) % n;   // 15-8 Manual
}
void fadeKey(Context& ctx, V& v, const KeyEvent& ev) {
    pplot::State& s = st(ctx);
    if (ev.is(Key::Left) || ev.is(Key::Right)) { s.fade = static_cast<std::uint8_t>(pplot::fadeStep(s.fade, ev.is(Key::Left) ? -1 : 1)); markChanged(ctx); return; }
    if (ev.is(Key::Char) && !ev.ctrl && std::isdigit(static_cast<unsigned char>(ev.ch))) { v.shell.ask.open("Fade I/O (0-100%):", AskFade, ev.ch); return; }
    if (ev.is(Key::Exe) || ev.is(Key::Exit) || ev.is(Key::AC)) v.fadeOpen = false;
}
void formatAll(V& v) {
    std::vector<std::string> items(std::begin(kColorNames), std::end(kColorNames));
    v.shell.showMenu("FORMAT", items, MenuFormat);
}
// Tasti della schermata con la GraphApp a riposo (15-3, 15-11, 15-18).
void mainKey(Context& ctx, V& v, const KeyEvent& ev) {
    if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
    if (ctx.shift() && ev.is(Key::F6)) { cycle(ctx, v); return; }
    if (ctx.shift() && ev.isChar('5')) { formatAll(v); return; }       // 15-9 FORMAT
    if (ctx.shift() && (ev.is(Key::F1) || ev.is(Key::F2) || ev.is(Key::F3) || ev.is(Key::F4) || ev.is(Key::F5))) { v.optn = false; v.graph.key(ctx, ev); return; }
    if (v.optn) {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == FKeyBar::Handled) return;
        if (a >= 0) { mainAction(ctx, v, a); return; }
        if (ev.is(Key::Exit)) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else v.optn = false; return; }
        if (ev.is(Key::Optn)) { v.optn = false; return; }
    }
    if (ev.is(Key::Optn)) { v.optn = true; v.shell.fkeys.set(&kMainMenu); return; }
    if (ev.is(Key::F6)) { cycle(ctx, v); return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) return;                    // Q23
    // frecce (assi che scorrono, immagine ferma), F1-F5, + e -: come Graph
    v.graph.key(ctx, ev);
}
} // namespace

// ---------------------------------------------------------------- App
PicturePlotApp::PicturePlotApp() = default;
PicturePlotApp::~PicturePlotApp() = default;

void PicturePlotApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    View& v = *v_;
    v.host = std::make_unique<Host>(ctx, v);
    v.graph.host(ctx, v.host.get());
    v.shell.fkeys.set(&kMainMenu);
    if (!st(ctx).everOpened) { openFiles(ctx, v, FilePurpose::Open); return; }   // PP-01
    enterMain(ctx, v);
    if (!v.imageError.empty()) ctx.toast(v.imageError, 2500);
}
void PicturePlotApp::leave(Context& ctx) {
    if (!v_) return;
    View& v = *v_;
    if (!st(ctx).path.empty()) pplot::captureShared(st(ctx), ctx.ws.graph.settings, ctx.ws.view);   // resta nel record
    if (v.screen == Screen::Stat) { v.stat.leave(ctx); v.source.reset(); }
    v.graph.unhost(ctx);
    v_.reset();                                         // l'immagine e il flipbook si liberano uscendo
}
std::string PicturePlotApp::screenName() const {
    if (!v_) return "closed";
    const View& v = *v_;
    switch (v.screen) {
    case Screen::Files: return v.detail == 2 ? "preview" : v.detail == 1 ? "detail" : v.purpose == FilePurpose::SaveAs ? "saveas" : "files";
    case Screen::List: return "list";
    case Screen::Axtrans: return v.mode == Mode::Cutout ? "cutout" : v.mode == Mode::PLink ? "plink" : "axtrans";
    case Screen::Setup: return "setup";
    case Screen::Time: return "time";
    case Screen::RightWin: return "rightwin";
    case Screen::Stat: return "stat";
    case Screen::Main: break;
    }
    if (v.fadeOpen) return "fade";
    switch (v.mode) {
    case Mode::Plot: return "plot";
    case Mode::Edit: return v.editSelected ? "edit-move" : "edit";
    case Mode::Play: return v.playAuto ? "play-auto" : "play-manual";
    default: break;
    }
    if (!v.graph.hostIdle()) return v.graph.screen() == GraphApp::Screen::List || v.graph.screen() == GraphApp::Screen::Edit ? "defg" : "graph";
    return "main";
}
const GraphApp* PicturePlotApp::graph() const noexcept { return v_ ? &v_->graph : nullptr; }
const StatisticsApp* PicturePlotApp::statistics() const noexcept { return v_ && v_->screen == Screen::Stat ? &v_->stat : nullptr; }

bool PicturePlotApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    bool redraw = false;
    // scritture a passi (files::AtomicWrite)
    if (v.writing || !v.writes.empty()) {
        if (!v.writing) {
            files::FileSystem* fs = userFiles(ctx);
            if (!fs) { v.writes.clear(); v.afterWrites = nullptr; throw MathError("Storage ERROR: microSD assente"); }
            const std::string path = v.writes.front().path;
            const std::size_t slash = path.rfind('/');
            if (slash != std::string::npos) (void)fs->makeDirs(path.substr(0, slash));
            v.writing = std::make_unique<files::AtomicWrite>(*fs, path, std::move(v.writes.front().data));
            v.writes.erase(v.writes.begin());
            v.runner.start(*v.writing, step::Runner::Config{0, 20});
        }
        (void)v.runner.tick([&ctx] { return ctx.now(); });
        if (v.runner.state() != step::State::Running) {
            const files::Status s = v.writing->status();
            const bool ok = v.runner.state() == step::State::Done && s == files::Status::Ok;
            v.writing.reset();
            v.runner.reset();
            if (!ok) { v.writes.clear(); v.afterWrites = nullptr; checkStatus(s == files::Status::Ok ? files::Status::IoError : s, "file"); }
            if (v.writes.empty() && v.afterWrites) { auto done = std::move(v.afterWrites); v.afterWrites = nullptr; done(ctx); }
        }
        redraw = true;
    }
    if (v.screen == Screen::Stat) {
        try { redraw = v.stat.tick(ctx) || redraw; } catch (...) { closeStatIfIdle(ctx, v); throw; }
        closeStatIfIdle(ctx, v);
        return true;
    }
    if (v.screen == Screen::Main) redraw = v.graph.tick(ctx) || redraw;
    if (v.mode == Mode::Play && v.playAuto) {
        const std::size_t n = v.book.frames.size();
        if (n && ctx.now() - v.playLast >= pplot::PlayFrameMs) {
            v.playLast = ctx.now();
            if (++v.playStep >= pplot::playLength(n)) showMain(ctx, v);     // tre giri, poi si torna (15-8)
            else v.playFrame = pplot::playFrame(v.playStep, n);
            redraw = true;
        }
    }
    if (v.mode == Mode::Edit || v.mode == Mode::PLink) {
        const std::uint32_t phase = (ctx.now() - v.blinkStart) / 250;
        if (phase != v.blinkPhase) { v.blinkPhase = phase; redraw = true; }
    }
    return redraw;
}

void PicturePlotApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.writing || !v.writes.empty()) {                    // salvataggio in corso: AC lo interrompe
        if (ev.is(Key::AC)) {
            if (v.writing) { v.runner.interrupt(); v.writing.reset(); }
            v.runner.reset(); v.writes.clear(); v.afterWrites = nullptr;
            throw MathError("Break: salvataggio interrotto");
        }
        return;
    }
    if (v.screen == Screen::Stat) { statKey(ctx, v, ev); return; }
    if (v.shell.modalOpen()) {
        (void)v.shell.modalKey(ev, [&](int tag, bool yes) { onModalConfirm(ctx, v, tag, yes); }, [&](int tag) { onModalAnswer(ctx, v, tag); },
                               [&](int tag, int choice) { onModalMenu(ctx, v, tag, choice); });
        return;
    }
    switch (v.screen) {
    case Screen::Files: filesKey(ctx, v, ev); return;
    case Screen::List: listKey(ctx, v, ev); return;
    case Screen::Axtrans: axtransKey(ctx, v, ev); return;
    case Screen::Setup: case Screen::Time: case Screen::RightWin: formKey(ctx, v, ev); return;
    case Screen::Stat: return;
    case Screen::Main: break;
    }
    if (v.fadeOpen) { fadeKey(ctx, v, ev); return; }
    switch (v.mode) {
    case Mode::Plot: plotKey(ctx, v, ev); return;
    case Mode::Edit: editKey(ctx, v, ev); return;
    case Mode::Play: playKey(ctx, v, ev); return;
    default: break;
    }
    if (!v.graph.hostIdle()) {
        if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
        v.graph.key(ctx, ev);
        return;
    }
    mainKey(ctx, v, ev);
}

// ---------------------------------------------------------------- disegno
void PicturePlotApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    switch (v.screen) {
    case Screen::Files: drawFiles(ctx, v, c); v.shell.drawModals(c); return;
    case Screen::List: drawList(ctx, v, c); v.shell.drawModals(c); return;
    case Screen::Axtrans: drawAxtrans(ctx, v, c); v.shell.drawModals(c); return;
    case Screen::Setup: case Screen::Time: case Screen::RightWin: drawForm(ctx, v, c); v.shell.drawModals(c); return;
    case Screen::Stat: v.stat.draw(ctx, c); return;
    case Screen::Main: break;
    }
    const pplot::State& s = st(ctx);
    v.graph.draw(ctx, c);
    const bool idle = v.graph.hostIdle();
    const graph::Viewport vp(ctx.ws.view);
    auto cross = [&](int x, int y, std::uint16_t col) {
        c.setClip({0, T, pplot::Columns, pplot::Rows});
        c.hLine(x - 7, y, 15, col); c.vLine(x, y - 7, 15, col);
        c.hLine(x - 7, y + 1, 5, 0xFFFF); c.hLine(x + 3, y + 1, 5, 0xFFFF);
        c.resetClip();
    };
    auto footer = [&](const std::string& left, const std::string& right) {
        c.rect(0, T + pplot::Rows - 14, ui::ScreenW, 14, 0xFFFF, true);
        ui::textFit(c, 3, T + pplot::Rows - 13, left, ui::ScreenW - 60, Ink, font::Face::Small);
        if (!right.empty()) ui::textRight(c, ui::ScreenW - 3, T + pplot::Rows - 13, right.c_str(), Ink, font::Face::Small);
    };
    const bool blinkOn = ((ctx.now() - v.blinkStart) / 250) % 2 == 0;
    if (v.mode == Mode::Plot) {
        drawHeaderLine(c, "[EXE]:Plot [EXIT]:End", "Plot");
        cross(v.px, T + v.py, Error);
        double x, y;
        pplot::toPlane(ctx.ws.view, v.px, v.py, x, y);
        const std::string count = std::to_string(s.points.size()) + (s.kind == pplot::Kind::Book ? "/" + std::to_string(frames(v)) : std::string());
        footer(ctx.ws.graph.settings.coord ? "X=" + num(x) + "  Y=" + num(y) : std::string(), count);
    } else if (v.mode == Mode::Edit && v.edit < static_cast<int>(s.points.size())) {
        drawHeaderLine(c, v.editSelected ? "[EXE]:Plot [EXIT]:Cancel" : "[EXE]:Select [EXIT]:End", "Edit");
        const pplot::Point& p = s.points[static_cast<std::size_t>(v.edit)];
        const int sx = static_cast<int>(std::lround(std::clamp(vp.screenX(p.x), -1e4, 1e4))), sy = static_cast<int>(std::lround(std::clamp(vp.screenY(p.y), -1e4, 1e4)));
        c.setClip({0, T, pplot::Columns, pplot::Rows});
        drawShape(c, sx, sy, s.set.plotType, blinkOn ? inkOf(p.color) : 0xFFFF);   // il punto scelto lampeggia (15-9)
        c.resetClip();
        cross(v.px, T + v.py, Error);
        footer("T=" + num(pplot::timeAt(s, static_cast<std::size_t>(v.edit))), std::to_string(v.edit + 1) + "/" + std::to_string(s.points.size()));
    } else if (v.mode == Mode::Play) {
        drawHeaderLine(c, std::string(v.playAuto ? "PLAY Auto" : "PLAY Manual  \xE2\x97\x80 \xE2\x96\xB6") + "  [EXIT]:End",
                       std::to_string(v.playFrame + 1) + "/" + std::to_string(frames(v)));
    } else if (idle && !v.optn) {
        std::string head = "Press [OPTN]";
        if (!v.imageError.empty()) head += "  (" + v.imageError + ")";
        else if (s.path.empty()) head += "  (FILE > OPEN: immagine)";
        drawHeaderLine(c, head, s.modified ? "*" : "");
    }
    if (v.fadeOpen) {
        // cursore della luminosita' (15-12): 0 % com'e' .. 100 % bianca
        const gfx::Rect r{40, T + pplot::Rows - 50, ui::ScreenW - 80, 40};
        ui::panel(c, r, 0xFFFF, Accent);
        ui::text(c, r.x + 6, r.y + 3, ("Fade I/O  " + std::to_string(s.fade) + "%").c_str(), Ink, font::Face::Small);
        const int w = r.w - 16;
        c.rect(r.x + 8, r.y + 24, w, 6, Faint, true);
        c.rect(r.x + 8, r.y + 24, w * s.fade / 100, 6, Accent, true);
        c.rect(r.x + 8 + w * s.fade / 100 - 2, r.y + 20, 5, 14, Ink, true);
    }
    // barra F1-F6: OPTN mostra i menu; a riposo vuota (o il livello SHIFT di Graph)
    if ((idle || v.mode != Mode::View) && !ctx.shift()) {
        if (v.optn) v.shell.fkeys.draw(c, false);
        else { const char* none[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr}; ui::softKeys(c, none); }
    }
    if (v.writing || !v.writes.empty()) ui::toast(c, "Salvataggio...");
    v.shell.drawModals(c);
}

PicturePlotApp::Probe PicturePlotApp::probe() const {
    Probe p;
    if (!v_) { p.screen = "closed"; return p; }
    const View& v = *v_;
    p.screen = screenName();
    p.mode = std::to_string(static_cast<int>(v.mode));
    p.frames = frames(v);
    p.frame = v.playFrame;
    p.pointerX = v.px; p.pointerY = v.py;
    p.selected = v.screen == Screen::Files ? v.fileSel : v.edit;
    p.row = v.row; p.column = v.column;
    p.blinking = v.mode == Mode::Edit ? v.edit : v.mode == Mode::PLink ? v.plink : -1;
    p.modal = v.shell.modalOpen();
    p.picture = frames(v) > 0;
    p.graphActive = !v.graph.hostIdle();
    p.optn = v.optn;
    p.fade = v.fadeOpen;
    p.error = v.imageError;
    p.menuTitle = v.shell.menu.open && v.shell.menu.title ? v.shell.menu.title : "";
    const char* labels[6] = {};
    const bool hidden = v.screen == Screen::Main && v.mode == Mode::View && !v.optn;      // barra visibile solo dopo OPTN
    const bool axHidden = v.screen == Screen::Axtrans && !v.optn;
    if (!hidden && !axHidden) v.shell.fkeys.labels(false, labels);
    for (int i = 0; i < 6; ++i) p.fkeys[static_cast<std::size_t>(i)] = labels[i] ? labels[i] : "";
    if (v.screen == Screen::Files) p.lines = fileLines(v);
    if (v.screen == Screen::Setup || v.screen == Screen::Time || v.screen == Screen::RightWin)
        for (const auto& f : v.form.fields) p.lines.push_back(f.label + "=" + f.text);
    return p;
}
} // namespace fx::app
