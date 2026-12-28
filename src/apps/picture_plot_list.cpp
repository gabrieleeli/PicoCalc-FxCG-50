// PICTURE PLOT (v1.30.0): lista delle immagini (15-3, 15-5: OPEN, DELETE, SEARCH,
// DETAIL con l'anteprima di 11-6, MAKE per i flipbook, D8), SAVE·AS con la scelta
// della cartella (15-7), Plot List (15-13...15-15: EDIT, DEL·BTM, DEL-ALL, SET,
// JUMP, Plot, REG, STORE, RECALL), SET UP (15-2, 15-6), tempo T e i modali.
#include "picture_plot_ui.hpp"
#include "number_format.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
using namespace ppui;
namespace {
const FKeyPage kFilesPage{{{"OPEN", ActFOpen}, {"DELETE", ActFDelete}, {"SEARCH", ActFSearch}, {"DETAIL", ActFDetail}, {"MAKE", ActFMake}, {}}};
const FKeyMenu kFilesMenu{&kFilesPage, 1, nullptr};
const FKeyPage kSavePage{{{"SAVE\xE2\x80\xA2" "AS", ActFSaveHere}, {"OPEN", ActFOpen}, {}, {}, {}, {}}};
const FKeyMenu kSaveMenu{&kSavePage, 1, nullptr};
const FKeyPage kAxPage{{{"T-Y", ActTY}, {"T-X", ActTX}, {}, {}, {}, {}}};
const FKeyMenu kAxMenu{&kAxPage, 1, nullptr};
const FKeyPage kJumpPage{{{"TOP", ActTop}, {"BOTTOM", ActBottom}, {}, {}, {}, {}}};
const FKeyMenu kJumpMenu{&kJumpPage, 1, nullptr};
const FKeyPage kListPages[] = {
    {{{"AXTRNS", -1, &kAxMenu}, {"EDIT", ActLEdit}, {"DEL\xE2\x80\xA2" "BTM", ActDelBtm}, {"DEL-ALL", ActDelAll}, {"SET", ActSet}, {}}},
    {{{"JUMP", -1, &kJumpMenu}, {"Plot", ActPlot}, {"REG", -1, &kStatRegMenu}, {"STORE", ActStore}, {"RECALL", ActRecall}, {}}}};
const FKeyMenu kListMenu{kListPages, 2, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNoneMenu{&kNonePage, 1, nullptr};
constexpr const char* PplotFolder = "PICOCALC/PPLOT";
constexpr std::uint8_t kColorOrder[] = {4, 0, 1, 3, 2, 5, 6};        // ordine del manuale -> GraphColor
const char* const kColorNames[] = {"Black", "Blue", "Red", "Magenta", "Green", "Cyan", "Yellow"};

pplot::State& st(Context& ctx) { return ctx.ws.pictplot; }
std::string lower(std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; }
std::string num(double v) { return std::isfinite(v) ? formatReal(v, DisplayFormat{DisplayMode::Norm1, 0}) : std::string("--"); }
std::string parentOf(const std::string& p) { const std::size_t s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); }
bool rootFolder(const std::string& f) { return f == files::PictFolder || f == files::CaptureFolder || f == PplotFolder; }

files::FileSystem& requireFs(Context& ctx) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: microSD assente");
    return *fs;
}
void readFolder(Context& ctx, V& v) {
    v.entries.clear();
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) return;
    const bool save = v.purpose == FilePurpose::SaveAs;
    if (v.folder.empty()) {
        if (save) { v.entries.push_back({"ROOT", files::PictFolder, true}); }
        else {
            v.entries.push_back({"PICT", files::PictFolder, true});
            v.entries.push_back({"CAPT", files::CaptureFolder, true});
            std::vector<files::Entry> old;
            if (fs->list(PplotFolder, old) == files::Status::Ok &&
                std::any_of(old.begin(), old.end(), [](const files::Entry& e) { return !e.directory && files::hasExtension(e.name, pplot::PlotExtension); }))
                v.entries.push_back({"PPLOT", PplotFolder, true});
        }
        if (!save) return;
    }
    const std::string dir = v.folder.empty() ? std::string(files::PictFolder) : v.folder;
    std::vector<files::Entry> es;
    if (fs->list(dir, es) != files::Status::Ok) return;
    std::sort(es.begin(), es.end(), [](const files::Entry& a, const files::Entry& b) { return a.directory != b.directory ? a.directory : lower(a.name) < lower(b.name); });
    std::vector<std::string> names;
    for (const auto& e : es) if (!e.directory) names.push_back(lower(e.name));
    auto has = [&](const std::string& n) { return std::find(names.begin(), names.end(), lower(n)) != names.end(); };
    for (const auto& e : es) {
        FileEntry f;
        f.name = e.name;
        f.path = files::join(dir, e.name);
        f.size = e.size;
        if (e.directory) {
            // al piu' due livelli sotto PICT/CAPT (come Graph, Q8)
            if (std::count(f.path.begin(), f.path.end(), '/') > 3) continue;
            f.folder = true;
        } else if (dir == PplotFolder) {
            if (!files::hasExtension(e.name, pplot::PlotExtension)) continue;
            f.v1 = true; f.data = true;
        } else if (files::hasExtension(e.name, files::PictExtension) || files::hasExtension(e.name, pplot::BookExtension)) {
            f.kind = files::hasExtension(e.name, pplot::BookExtension) ? pplot::Kind::Book : pplot::Kind::Picture;
            f.data = has(files::stem(e.name) + pplot::PlotExtension);
        } else continue;
        if (save && !f.folder) continue;                     // SAVE·AS: solo le cartelle
        v.entries.push_back(f);
    }
}
const FileEntry* selectedEntry(const V& v) {
    if (v.entries.empty()) return nullptr;
    return &v.entries[static_cast<std::size_t>(std::clamp(v.fileSel, 0, static_cast<int>(v.entries.size()) - 1))];
}
void loadPreview(Context& ctx, V& v) {
    v.preview = pict::Image{};
    const FileEntry* e = selectedEntry(v);
    if (!e || e->folder || e->v1) return;
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) return;
    std::vector<std::uint8_t> data;
    if (e->kind == pplot::Kind::Book) {
        if (files::readAll(*fs, e->path, data, pplot::MaxBookBytes) != files::Status::Ok) return;
        pplot::Book b;
        if (pplot::parseBook(data.data(), data.size(), b).empty() && !b.frames.empty()) v.preview = std::move(b.frames.front());
    } else {
        if (files::readAll(*fs, e->path, data, pict::maxEncodedBytes() + 256) != files::Status::Ok) return;
        (void)pict::parse(data.data(), data.size(), v.preview);
    }
}
std::string kindName(const FileEntry& e) {
    if (e.folder) return "cartella";
    if (e.v1) return "Picture Plot v1.17.0";
    return e.kind == pplot::Kind::Book ? "flipbook" : "immagine";
}
void deleteFile(Context& ctx, V& v, const FileEntry& e) {
    files::FileSystem& fs = requireFs(ctx);
    if (e.folder) throw MathError("Argument ERROR: le cartelle non si cancellano da qui");
    const files::Status s = fs.remove(e.path);
    if (s != files::Status::Ok && s != files::Status::NotFound) throw MathError("Storage ERROR: file non cancellato");
    if (!e.v1) (void)fs.remove(pplot::companionPath(e.path));
    if (st(ctx).path == e.path) {                            // il file aperto: l'immagine si chiude
        pplot::State& t = st(ctx);
        t.path.clear(); t.kind = pplot::Kind::None; t.points.clear(); t.regXY = {}; t.regT = {}; t.modified = false;
        v.loaded = "\x01";
        ctx.markDirty();
    }
    readFolder(ctx, v);
    v.fileSel = std::min(v.fileSel, std::max(0, static_cast<int>(v.entries.size()) - 1));
}
void requestOpen(Context& ctx, V& v, const FileEntry& e) {
    const pplot::State& s = st(ctx);
    if (s.modified && !s.path.empty() && s.path != e.path) {
        v.pendingOpen = e.path;
        v.shell.confirm.open("Le modifiche di " + files::stem(s.path.substr(s.path.rfind('/') + 1)) + " non sono salvate: aprire lo stesso?", ConfirmUnsaved);
        return;
    }
    openFile(ctx, v, e);
}
void fileChosen(Context& ctx, V& v, int action) {
    const FileEntry* e = selectedEntry(v);
    if (action == ActFSaveHere) {                            // SAVE·AS nella cartella aperta (o in quella evidenziata alla radice)
        v.saveFolder = v.folder.empty() ? (e ? e->path : std::string(files::PictFolder)) : v.folder;
        v.shell.ask.open("File Name (max 8):", AskName);
        return;
    }
    if (!e) return;
    if (e->folder) { v.folder = e->path; v.fileSel = 0; v.fileFirst = 0; readFolder(ctx, v); return; }
    if (v.purpose == FilePurpose::Open) requestOpen(ctx, v, *e);
}
} // namespace

namespace ppui {
// ---------------------------------------------------------------- lista dei file
void openFiles(Context& ctx, V& v, FilePurpose purpose) {
    v.screen = Screen::Files;
    v.purpose = purpose;
    v.detail = 0;
    v.optn = false;
    // si riparte dalla cartella dell'immagine aperta
    const std::string& path = st(ctx).path;
    const std::string dir = parentOf(path);
    v.folder = purpose == FilePurpose::SaveAs ? std::string() : (!dir.empty() && (dir.rfind(files::PictFolder, 0) == 0 || dir.rfind(files::CaptureFolder, 0) == 0) ? dir : std::string());
    readFolder(ctx, v);
    v.fileSel = 0; v.fileFirst = 0;
    for (std::size_t i = 0; i < v.entries.size(); ++i) if (v.entries[i].path == path) v.fileSel = static_cast<int>(i);
    v.shell.fkeys.set(purpose == FilePurpose::SaveAs ? &kSaveMenu : &kFilesMenu);
}
void filesKey(Context& ctx, V& v, const KeyEvent& ev) {
    const int n = static_cast<int>(v.entries.size());
    if (v.detail > 0) {
        // DETAIL e anteprima (11-6): → e ← tra le schermate, ↑ ↓ il file accanto
        if (ev.is(Key::Right) && v.detail == 1) { v.detail = 2; loadPreview(ctx, v); return; }
        if (ev.is(Key::Left) || ev.is(Key::Exit)) { v.detail = ev.is(Key::Exit) ? 0 : v.detail - 1; v.preview = pict::Image{}; return; }
        if ((ev.is(Key::Up) || ev.is(Key::Down)) && n > 0) {
            v.fileSel = (v.fileSel + (ev.is(Key::Up) ? n - 1 : 1)) % n;
            if (v.detail == 2) loadPreview(ctx, v);
        }
        return;
    }
    const int a = v.shell.fkeys.key(ev, false);
    if (a == FKeyBar::Handled) return;
    switch (a) {
    case ActFOpen: fileChosen(ctx, v, ActFOpen); return;
    case ActFSaveHere: fileChosen(ctx, v, ActFSaveHere); return;
    case ActFDelete: {
        const FileEntry* e = selectedEntry(v);
        if (!e || e->folder) throw MathError("Argument ERROR: scegliere un file");
        v.shell.confirm.open("Eliminare " + e->name + (e->data && !e->v1 ? " e i suoi punti?" : "?"), ConfirmFileDelete);
        return;
    }
    case ActFSearch: v.shell.ask.open("Search For File:", AskSearch); return;
    case ActFDetail: if (selectedEntry(v)) v.detail = 1; return;
    case ActFMake: {
        // D8: un flipbook dalle immagini della cartella aperta (o di quella evidenziata), in ordine di nome
        const FileEntry* e = selectedEntry(v);
        const std::string dir = !v.folder.empty() ? v.folder : e && e->folder && e->path != PplotFolder ? e->path : std::string();
        if (dir.empty()) throw MathError("Argument ERROR: scegliere una cartella di immagini");
        files::FileSystem& fs = requireFs(ctx);
        std::vector<files::Entry> es;
        (void)fs.list(dir, es);
        v.makeFiles.clear();
        for (const auto& f : es) if (!f.directory && files::hasExtension(f.name, files::PictExtension)) v.makeFiles.push_back(files::join(dir, f.name));
        std::sort(v.makeFiles.begin(), v.makeFiles.end());
        if (v.makeFiles.empty()) throw MathError("Argument ERROR: nessuna immagine .pcpict nella cartella");
        if (v.makeFiles.size() > pplot::MaxFrames) throw MathError("Argument ERROR: oltre 30 immagini nella cartella");
        v.saveFolder = dir;
        v.shell.ask.open("MAKE: nome del flipbook (max 8):", AskMakeName);
        return;
    }
    default: break;
    }
    if (ev.is(Key::Exe)) { fileChosen(ctx, v, ActFOpen); return; }
    if (n > 0 && ev.is(Key::Up)) { v.fileSel = (v.fileSel + n - 1) % n; return; }
    if (n > 0 && ev.is(Key::Down)) { v.fileSel = (v.fileSel + 1) % n; return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) {
        if (!v.folder.empty() && !(v.purpose == FilePurpose::SaveAs && v.folder == files::PictFolder) && !(v.purpose != FilePurpose::SaveAs && rootFolder(v.folder))) {
            const std::string up = parentOf(v.folder);
            v.folder = up;
            readFolder(ctx, v);
            v.fileSel = 0;
            return;
        }
        if (!v.folder.empty()) { v.folder.clear(); readFolder(ctx, v); v.fileSel = 0; return; }
        if (st(ctx).everOpened || v.purpose == FilePurpose::SaveAs) { showMain(ctx, v); return; }
        ctx.home();
    }
}
std::vector<std::string> fileLines(const V& v) {
    std::vector<std::string> out;
    for (const FileEntry& e : v.entries) out.push_back(e.folder ? "[" + e.name + "]" : e.name + (e.data ? " *" : ""));
    return out;
}
void drawFiles(Context& ctx, const V& v, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "PICTURE PLOT");
    const FileEntry* sel = selectedEntry(v);
    if (v.detail == 2) {
        // anteprima dell'immagine (11-6)
        const int top = ui::ContentTop;
        if (!v.preview.empty())
            (void)pict::forEachSpan(v.preview, [&](int x, int y, int n, std::uint16_t col) {
                if (y < ui::ContentBottom - top && x < ui::ScreenW) c.hLine(x, top + y, std::min(n, ui::ScreenW - x), col);
            });
        else ui::textCenter(c, ui::ScreenW / 2, 140, "Nessuna anteprima", Muted);
        if (sel) drawModeHeader(c, sel->name);
        const char* none[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
        ui::softKeys(c, none);
        return;
    }
    if (v.detail == 1 && sel) {
        drawModeHeader(c, "DETAIL");
        int y = ui::ContentTop + 24;
        auto line = [&](const std::string& l, const std::string& r) { ui::text(c, 8, y, l.c_str(), Muted); ui::text(c, 110, y, r.c_str(), Ink); y += 20; };
        line("Nome", sel->name);
        line("Tipo", kindName(*sel));
        line("Cartella", parentOf(sel->path));
        if (!sel->folder) line("Byte", std::to_string(sel->size));
        if (!sel->folder && !sel->v1) line("Punti", sel->data ? "salvati (" + files::stem(sel->name) + pplot::PlotExtension + ")" : "nessuno");
        ui::text(c, 8, y + 10, "\xE2\x96\xB6 anteprima   \xE2\x96\xB2\xE2\x96\xBC file   EXIT lista", Muted, font::Face::Small);
        const char* none[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
        ui::softKeys(c, none);
        return;
    }
    std::string title = v.purpose == FilePurpose::SaveAs ? "SAVE\xE2\x80\xA2" "AS: cartella" : "Picture Plot: immagini";
    if (!v.folder.empty()) title += "  " + v.folder.substr(std::string("PICOCALC/").size());
    drawModeHeader(c, title);
    const int top = ui::ContentTop + 18, rowH = 22;
    const int visible = (ui::ContentBottom - top) / rowH;
    int first = v.fileFirst;
    if (v.fileSel < first) first = v.fileSel;
    if (v.fileSel >= first + visible) first = v.fileSel - visible + 1;
    if (v.entries.empty()) ui::textCenter(c, ui::ScreenW / 2, 120, userFiles(ctx) ? "No Data" : "microSD assente", Muted);
    for (int k = 0; k < visible && first + k < static_cast<int>(v.entries.size()); ++k) {
        const FileEntry& e = v.entries[static_cast<std::size_t>(first + k)];
        const int y = top + k * rowH;
        const bool on = first + k == v.fileSel;
        if (on) c.rect(0, y, ui::ScreenW, rowH, SelectSoft, true);
        const std::string label = e.folder ? "[" + e.name + "]" : e.name;
        ui::text(c, 8, y + 3, label.c_str(), Ink);
        if (!e.folder) {
            const std::string right = (e.kind == pplot::Kind::Book ? std::string("book ") : std::string()) + (e.data ? "\xE2\x97\x8F " : "") + std::to_string(e.size);
            ui::textRight(c, ui::ScreenW - 6, y + 3, right.c_str(), Muted, font::Face::Small);
        }
        c.hLine(0, y + rowH - 1, ui::ScreenW, Grid);
    }
    v.shell.fkeys.draw(c, false);
}

// ---------------------------------------------------------------- Plot List
void openList(Context& ctx, V& v) {
    pplot::State& s = st(ctx);
    v.screen = Screen::List;
    v.mode = Mode::View;
    v.optn = false;
    s.visited |= pplot::VisitedList;
    v.row = std::clamp(v.row, 0, std::max(0, static_cast<int>(s.points.size()) - 1));
    v.shell.fkeys.set(&kListMenu);
}
void listKey(Context& ctx, V& v, const KeyEvent& ev) {
    pplot::State& s = st(ctx);
    const int n = static_cast<int>(s.points.size());
    if (ctx.shift() && ev.is(Key::F6)) { cycle(ctx, v); return; }
    if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
    const int a = v.shell.fkeys.key(ev, false);
    if (a == FKeyBar::Handled) return;
    if (a >= 100 && a < 100 + static_cast<int>(stats::Reg::Count)) { v.shell.fkeys.set(&kListMenu); startRegression(ctx, v, a, false); return; }
    auto editCell = [&](char first) {
        if (n == 0) return;
        const pplot::Point& p = s.points[static_cast<std::size_t>(v.row)];
        const std::string prompt = std::string(v.column == 0 ? "X" : "Y") + std::to_string(v.row + 1) + " (" + formNumber(v.column == 0 ? p.x : p.y) + "):";
        v.shell.ask.open(prompt, AskEdit, first);
    };
    switch (a) {
    case ActTY: case ActTX: v.shell.fkeys.set(&kListMenu); openAxtrans(ctx, v, a == ActTY ? pplot::Plane::TY : pplot::Plane::TX); return;
    case ActLEdit: editCell(0); return;
    case ActDelBtm:
        if (pplot::deleteBottom(s, v.row)) { v.undo = {}; ctx.markDirty(); }
        return;
    case ActDelAll: if (n > 0) v.shell.confirm.open("Cancellare tutti i punti?", ConfirmDelAll); return;
    case ActSet: openTime(ctx, v); return;
    case ActTop: v.shell.fkeys.set(&kListMenu); v.row = 0; return;
    case ActBottom: v.shell.fkeys.set(&kListMenu); v.row = std::max(0, n - 1); return;
    case ActPlot: startPlot(v); return;                       // esce da Plot List ed entra nel modo Plot (15-4)
    case ActStore: if (n == 0) throw MathError("Argument ERROR: nessun punto"); v.shell.ask.open(std::string("STORE ") + (v.column == 0 ? "X" : "Y") + " in List (1-26):", AskStore); return;
    case ActRecall: v.shell.ask.open(std::string("RECALL List (1-26) in ") + (v.column == 0 ? "X" : "Y") + ":", AskRecall); return;
    default: break;
    }
    if (n > 0 && ev.is(Key::Up)) { v.row = std::max(0, v.row - 1); return; }
    if (n > 0 && ev.is(Key::Down)) { v.row = std::min(n - 1, v.row + 1); return; }
    if (ev.is(Key::Left) || ev.is(Key::Right)) { v.column = ev.is(Key::Left) ? 0 : 1; return; }
    if (ev.is(Key::Exe)) { editCell(0); return; }
    if (ev.is(Key::Char) && !ev.ctrl && (std::isdigit(static_cast<unsigned char>(ev.ch)) || ev.ch == '-' || ev.ch == '.')) { editCell(ev.ch); return; }
    if (ev.is(Key::Exit) || ev.is(Key::AC)) {
        if (v.shell.fkeys.inSubmenu()) { v.shell.fkeys.back(); return; }
        showMain(ctx, v);
    }
}
std::vector<std::string> listLines(Context& ctx, const V& v) {
    (void)v;
    const pplot::State& s = st(ctx);
    std::vector<std::string> out;
    for (std::size_t k = 0; k < s.points.size(); ++k) out.push_back(num(s.points[k].x) + " " + num(s.points[k].y) + " " + num(pplot::timeAt(s, k)));
    return out;
}
void drawList(Context& ctx, const V& v, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "PICTURE PLOT");
    const pplot::State& s = st(ctx);
    const int top = ui::ContentTop + 2, rowH = 18, x0 = 30, colW = 96;
    ui::textCenter(c, x0 + colW / 2, top, "X", Ink);
    ui::textCenter(c, x0 + colW + colW / 2, top, "Y", Ink);
    ui::textCenter(c, x0 + 2 * colW + colW / 2, top, "T", Ink);
    c.hLine(x0 + 8, top + 16, 3 * colW - 16, Faint);
    const int visible = (ui::ContentBottom - top - rowH - 22) / rowH;
    int first = v.firstRow;
    if (v.row < first) first = v.row;
    if (v.row >= first + visible) first = v.row - visible + 1;
    const_cast<V&>(v).firstRow = first;
    for (int k = 0; k < visible && first + k < static_cast<int>(s.points.size()); ++k) {
        const std::size_t i = static_cast<std::size_t>(first + k);
        const int y = top + rowH + 2 + k * rowH;
        ui::textRight(c, x0 - 4, y, std::to_string(i + 1).c_str(), Ink, font::Face::Small);
        const std::uint16_t ink = inkOf(s.points[i].color);       // il colore del punto (15-9, 15-13)
        const double vals[3] = {s.points[i].x, s.points[i].y, pplot::timeAt(s, i)};
        for (int col = 0; col < 3; ++col) {
            const bool on = static_cast<int>(i) == v.row && col == v.column;
            if (on) c.rect(x0 + col * colW + 2, y - 1, colW - 4, rowH - 1, ink, true);
            ui::textFit(c, x0 + col * colW + 6, y, num(vals[col]), colW - 10, on ? 0xFFFF : col == 2 ? Ink : ink, font::Face::Medium);
        }
    }
    if (!s.points.empty()) {
        const pplot::Point& p = s.points[static_cast<std::size_t>(std::clamp(v.row, 0, static_cast<int>(s.points.size()) - 1))];
        ui::textRight(c, ui::ScreenW - 6, ui::ContentBottom - 20, num(v.column == 0 ? p.x : p.y).c_str(), Ink);
    }
    v.shell.fkeys.draw(c, false);
}

// ---------------------------------------------------------------- moduli: SET UP, tempo T, V-WIN del lato destro
namespace {
std::vector<std::string> displayChoices() {
    std::vector<std::string> d = {"Norm1", "Norm2"};
    for (int i = 0; i <= 9; ++i) d.push_back("Fix" + std::to_string(i));
    for (int i = 1; i <= 10; ++i) d.push_back("Sci" + std::to_string(i));
    d.push_back("Eng");
    return d;
}
int displayIndex(DisplayFormat f) {
    switch (f.mode) {
    case DisplayMode::Norm1: return 0;
    case DisplayMode::Norm2: return 1;
    case DisplayMode::Fix: return 2 + std::min<int>(f.digits, 9);
    case DisplayMode::Sci: return 12 + std::clamp<int>(f.digits == 0 ? 10 : f.digits, 1, 10) - 1;
    case DisplayMode::Eng: return 22;
    }
    return 0;
}
DisplayFormat displayFrom(int i) {
    if (i <= 0) return {DisplayMode::Norm1, 0};
    if (i == 1) return {DisplayMode::Norm2, 0};
    if (i <= 11) return {DisplayMode::Fix, static_cast<std::uint8_t>(i - 2)};
    if (i <= 21) return {DisplayMode::Sci, static_cast<std::uint8_t>(i - 11 == 10 ? 0 : i - 11)};
    return {DisplayMode::Eng, 0};
}
int colorIndex(std::uint8_t c) { for (int i = 0; i < 7; ++i) if (kColorOrder[i] == c) return i; return 3; }
std::vector<std::string> colorNames() { return std::vector<std::string>(std::begin(kColorNames), std::end(kColorNames)); }
enum SetupField { FAx = 0, FFunc, FPlotColor, FPlotType, FSketchColor, FSketchLine, FAngle, FComplex, FCoord, FGrid, FAxes, FLabel, FDisplay };
void applySetupForm(Context& ctx, V& v) {
    pplot::State& s = st(ctx);
    GraphSettings& g = ctx.ws.graph.settings;
    Settings& set = ctx.ws.settings;
    const auto& f = v.form.fields;
    s.set.axtransManual = f[FAx].choice == 1;
    g.graphFunc = f[FFunc].choice == 0;
    const std::uint8_t plotColor = kColorOrder[f[FPlotColor].choice];
    if (plotColor != s.set.plotColor) pplot::recolorAll(s, plotColor);           // 15-9: cambia tutti i punti
    s.set.plotType = static_cast<pplot::Shape>(f[FPlotType].choice);
    s.set.sketchColor = kColorOrder[f[FSketchColor].choice];
    g.sketchLine = static_cast<LineStyle>(f[FSketchLine].choice);
    set.angle = f[FAngle].choice == 0 ? AngleMode::Degrees : f[FAngle].choice == 1 ? AngleMode::Radians : AngleMode::Gradians;
    set.complex = static_cast<ComplexMode>(f[FComplex].choice);
    g.coord = f[FCoord].choice == 0;
    g.grid = f[FGrid].choice == 0 ? GridMode::On : f[FGrid].choice == 1 ? GridMode::Off : GridMode::Line;
    g.axes = f[FAxes].choice == 0 ? AxesMode::On : f[FAxes].choice == 1 ? AxesMode::Off : AxesMode::Scale;
    g.label = f[FLabel].choice == 0;
    set.display = displayFrom(f[FDisplay].choice);
    pplot::captureShared(s, g, ctx.ws.view);
    s.modified = true;
    ctx.ws.apply();
    ctx.markDirty();
}
} // namespace
void openSetup(Context& ctx, V& v) {
    const pplot::State& s = st(ctx);
    const GraphSettings& g = ctx.ws.graph.settings;
    const Settings& set = ctx.ws.settings;
    v.form.fields = {
        choiceField("Axtrans Wind", {"Auto", "Manual"}, s.set.axtransManual ? 1 : 0),
        choiceField("Graph Func", {"On", "Off"}, g.graphFunc ? 0 : 1),
        choiceField("Plot Color", colorNames(), colorIndex(s.set.plotColor)),
        choiceField("Plot Type", {"Square", "Cross", "Fill"}, static_cast<int>(s.set.plotType)),
        choiceField("Sketch Color", colorNames(), colorIndex(s.set.sketchColor)),
        choiceField("Sketch Line", {"Normal", "Thick", "Broken", "Dot", "Thin"}, static_cast<int>(g.sketchLine)),
        choiceField("Angle", {"Deg", "Rad", "Gra"}, set.angle == AngleMode::Degrees ? 0 : set.angle == AngleMode::Radians ? 1 : 2),
        choiceField("Complex Mode", {"Real", "a+bi", "r\xE2\x88\xA0\xCE\xB8"}, static_cast<int>(set.complex)),
        choiceField("Coord", {"On", "Off"}, g.coord ? 0 : 1),
        choiceField("Grid", {"On", "Off", "Line"}, g.grid == GridMode::On ? 0 : g.grid == GridMode::Off ? 1 : 2),
        choiceField("Axes", {"On", "Off", "Scale"}, g.axes == AxesMode::On ? 0 : g.axes == AxesMode::Off ? 1 : 2),
        choiceField("Label", {"On", "Off"}, g.label ? 0 : 1),
        choiceField("Display", displayChoices(), displayIndex(set.display)),
    };
    v.form.selected = 0;
    v.statReturn = v.screen == Screen::Setup ? v.statReturn : v.screen;
    v.screen = Screen::Setup;
    v.shell.fkeys.set(&kNoneMenu);
}
void openTime(Context& ctx, V& v) {
    const pplot::State& s = st(ctx);
    v.form.fields = {numberField("Start", formNumber(s.tStart)), numberField("Step", formNumber(s.tStep))};
    v.form.selected = 0;
    v.screen = Screen::Time;
    v.shell.fkeys.set(&kNoneMenu);
}
void formKey(Context& ctx, V& v, const KeyEvent& ev) {
    pplot::State& s = st(ctx);
    const bool editing = v.form.editing();
    // EXIT (o SHIFT MENU nel SET UP) conferma; nel tempo T e nella V-Window del lato destro anche
    // EXE sull'ultimo valore, dopo averlo immesso (15-15: «1 EXE 1.5 EXE», poi EXE).
    const bool lastExe = v.screen != Screen::Setup && ev.is(Key::Exe) && v.form.selected == static_cast<int>(v.form.fields.size()) - 1;
    const bool done = !editing && (ev.is(Key::Exit) || (ev.is(Key::Setup) && v.screen == Screen::Setup) || lastExe);
    if (!done) { (void)v.form.key(ctx, ev); return; }
    switch (v.screen) {
    case Screen::Setup: {
        applySetupForm(ctx, v);
        const Screen back = v.statReturn;
        if (back == Screen::List) openList(ctx, v);
        else if (back == Screen::Axtrans) openAxtrans(ctx, v, s.ax.plane);
        else showMain(ctx, v);
        return;
    }
    case Screen::Time: {
        const double start = v.form.number(ctx, 0), step = v.form.number(ctx, 1);
        const std::string e = pplot::validateTime(start, step);
        if (!e.empty()) throw MathError(e);
        if (start != s.tStart || step != s.tStep) { s.tStart = start; s.tStep = step; s.regT = {}; markChanged(ctx); }
        openList(ctx, v);
        return;
    }
    case Screen::RightWin: {
        const double lo = v.form.number(ctx, 0), hi = v.form.number(ctx, 1), scl = v.form.number(ctx, 2);
        if (!std::isfinite(lo) || !std::isfinite(hi) || !(lo < hi) || !std::isfinite(scl) || scl < 0) throw MathError("Invalid setting: V-Window (min < max, scala >= 0)");
        s.ax.right.ymin = lo; s.ax.right.ymax = hi; s.ax.right.yscl = scl; s.ax.rightSet = true;
        markChanged(ctx);
        openAxtrans(ctx, v, s.ax.plane);
        return;
    }
    default: return;
    }
}
void drawForm(Context& ctx, const V& v, gfx::Canvas& c) {
    ui::clear(c);
    ctx.drawStatus(c, "PICTURE PLOT");
    const char* title = v.screen == Screen::Setup ? "SET UP (Picture Plot)" : v.screen == Screen::Time ? "Time Setting  T" : "V-Window (AXTRANS, destra)";
    const char* none[6] = {nullptr, nullptr, nullptr, nullptr, nullptr, nullptr};
    drawFormScreen(c, title, v.form, ui::ContentBottom - ui::ContentTop, none);
}

// ---------------------------------------------------------------- modali
void onModalConfirm(Context& ctx, V& v, int tag, bool yes) {
    if (!yes) return;
    pplot::State& s = st(ctx);
    switch (tag) {
    case ConfirmDelete: case ConfirmDelAll: pplot::deleteAll(s); v.undo = {}; v.row = 0; ctx.markDirty(); return;
    case ConfirmFileDelete: if (const FileEntry* e = selectedEntry(v)) deleteFile(ctx, v, *e); return;
    case ConfirmOverwrite: saveFile(ctx, v, v.pendingOpen, true); showMain(ctx, v); return;
    case ConfirmUnsaved: {
        for (const FileEntry& e : v.entries) if (e.path == v.pendingOpen) { openFile(ctx, v, e); return; }
        return;
    }
    default: return;
    }
}
void onModalAnswer(Context& ctx, V& v, int tag) {
    pplot::State& s = st(ctx);
    const std::string text = v.shell.ask.text();
    if (text.empty()) return;
    switch (tag) {
    case AskEdit: {
        const double value = evalNumber(ctx, text);                // motore unico (2/3, sin 30, A...)
        pplot::setCoordinate(s, static_cast<std::size_t>(v.row), v.column, value);
        v.undo = {};
        ctx.markDirty();
        return;
    }
    case AskStore: case AskRecall: {
        const double d = evalNumber(ctx, text);
        if (d != std::floor(d) || d < 1 || d > 26) throw MathError("Argument ERROR: List 1-26");
        const std::size_t list = static_cast<std::size_t>(d) - 1;
        if (tag == AskStore) {
            ctx.ws.setList(list, pplot::column(s, v.column));         // senza i colori (15-13)
            ctx.markDirty();
            ctx.toast(std::string(v.column == 0 ? "X" : "Y") + " \xE2\x86\x92 List " + std::to_string(list + 1));
        } else {
            pplot::recallColumn(s, v.column, ctx.ws.lists[list], frames(v));
            v.row = std::min(v.row, std::max(0, static_cast<int>(s.points.size()) - 1));
            v.undo = {};
            ctx.markDirty();
        }
        return;
    }
    case AskSearch: {
        std::string q = lower(text);
        q.erase(std::remove(q.begin(), q.end(), '"'), q.end());
        for (std::size_t i = 0; i < v.entries.size(); ++i)
            if (lower(v.entries[i].name).find(q) != std::string::npos) { v.fileSel = static_cast<int>(i); return; }
        throw MathError("No Data: nessun file con \"" + text + "\"");
    }
    case AskName: {
        std::string name = text;
        name.erase(std::remove(name.begin(), name.end(), '"'), name.end());
        if (!files::validName(name, 8)) throw MathError("Argument ERROR: nome di 1-8 caratteri A-Z a-z 0-9 _ -");
        const char* ext = files::hasExtension(s.path, pplot::BookExtension) ? pplot::BookExtension : files::PictExtension;
        const std::string path = files::join(v.saveFolder, name + ext);
        files::Entry info;
        if (path != s.path && requireFs(ctx).stat(path, info) == files::Status::Ok) {
            v.pendingOpen = path;
            v.shell.confirm.open(name + std::string(ext) + " esiste: sostituire?", ConfirmOverwrite);
            return;
        }
        saveFile(ctx, v, path, true);
        showMain(ctx, v);
        return;
    }
    case AskFade: {
        const double d = evalNumber(ctx, text);
        if (!(d >= 0 && d <= 100)) throw MathError("Out of Domain: Fade I/O 0-100%");
        s.fade = static_cast<std::uint8_t>(std::lround(d));
        markChanged(ctx);
        v.fadeOpen = false;
        return;
    }
    case AskMakeName: {
        std::string name = text;
        name.erase(std::remove(name.begin(), name.end(), '"'), name.end());
        if (!files::validName(name, 8)) throw MathError("Argument ERROR: nome di 1-8 caratteri A-Z a-z 0-9 _ -");
        files::FileSystem& fs = requireFs(ctx);
        std::vector<std::vector<std::uint8_t>> pics;
        for (const std::string& f : v.makeFiles) {
            std::vector<std::uint8_t> data;
            if (files::readAll(fs, f, data, pict::maxEncodedBytes() + 256) != files::Status::Ok) throw MathError("Storage ERROR: immagine non leggibile");
            pics.push_back(std::move(data));
        }
        std::vector<std::uint8_t> book;
        const std::string e = pplot::makeBook(pics, book);
        if (!e.empty()) throw MathError("Argument ERROR: " + e);
        const std::string path = files::join(v.saveFolder, name + pplot::BookExtension);
        v.writes.clear();
        v.writes.push_back({path, std::move(book)});
        const std::size_t count = pics.size();
        v.afterWrites = [&v, path, count](Context& c) {
            readFolder(c, v);
            for (std::size_t i = 0; i < v.entries.size(); ++i) if (v.entries[i].path == path) v.fileSel = static_cast<int>(i);
            c.toast("Flipbook di " + std::to_string(count) + " fotogrammi");
        };
        return;
    }
    default: return;
    }
}
void onModalMenu(Context& ctx, V& v, int tag, int choice) {
    (void)v;
    if (tag == MenuFormat && choice >= 0 && choice < 7) { pplot::recolorAll(st(ctx), kColorOrder[choice]); ctx.markDirty(); }   // 15-9
}
} // namespace ppui
} // namespace fx::app
