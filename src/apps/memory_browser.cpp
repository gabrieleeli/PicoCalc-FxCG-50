// Elenco dei dati di MEMORY e di Link (v1.31.0): vedi memory_browser.hpp.
#include "memory_browser.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>
#include <map>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
using lang::trm;
namespace {
constexpr int RowH = 18, MarkW = 14, IconW = 16;
std::string parentOf(const std::string& p) { const auto s = p.rfind('/'); return s == std::string::npos ? std::string() : p.substr(0, s); }
std::string itemKey(const mainmem::Entry& e) { return e.group.empty() ? mainmem::itemName(e.item) : e.group + "/" + mainmem::itemName(e.item); }
// Disegni nostri, 12 x 12: una sagoma e un colore per tipo di file (11-4, 11-5).
void drawKind(gfx::Canvas& c, int x, int y, smem::FileKind k) {
    using smem::FileKind;
    using gfx::rgb888To565;
    if (k == FileKind::Folder) {
        c.rect(x, y + 2, 5, 2, rgb888To565(214, 160, 40), true);
        c.rect(x, y + 4, 12, 7, rgb888To565(240, 190, 70), true);
        c.rect(x, y + 4, 12, 7, rgb888To565(170, 120, 20), false);
        return;
    }
    const std::uint16_t color = k == FileKind::Memory ? rgb888To565(70, 110, 170) : k == FileKind::EActivity ? rgb888To565(220, 40, 140)
        : k == FileKind::Library ? rgb888To565(130, 70, 190) : k == FileKind::Picture ? rgb888To565(30, 150, 90) : k == FileKind::Flipbook ? rgb888To565(0, 140, 160)
        : k == FileKind::Bitmap ? rgb888To565(110, 150, 40) : k == FileKind::Text || k == FileKind::Csv ? rgb888To565(90, 90, 100)
        : k == FileKind::Source ? rgb888To565(210, 90, 30) : k == FileKind::Mode ? rgb888To565(50, 110, 210) : k == FileKind::Package ? rgb888To565(70, 140, 140) : Faint;
    c.rect(x + 1, y, 10, 12, 0xFFFF, true);
    c.rect(x + 1, y, 10, 12, color, false);
    switch (k) {
    case FileKind::Picture: case FileKind::Bitmap: c.line(x + 2, y + 9, x + 5, y + 5, color); c.line(x + 5, y + 5, x + 9, y + 9, color); c.rect(x + 7, y + 2, 2, 2, color, true); break;
    case FileKind::Flipbook: c.rect(x + 3, y + 2, 6, 3, color, true); c.rect(x + 3, y + 7, 6, 3, color, true); break;
    case FileKind::Text: case FileKind::EActivity: for (int i = 0; i < 3; ++i) c.hLine(x + 3, y + 3 + i * 3, 6, color); break;
    case FileKind::Csv: c.vLine(x + 5, y + 1, 10, color); c.hLine(x + 2, y + 4, 8, color); c.hLine(x + 2, y + 7, 8, color); break;
    case FileKind::Memory: case FileKind::Package: c.rect(x + 3, y + 3, 6, 6, color, true); break;
    case FileKind::Source: c.line(x + 4, y + 3, x + 2, y + 6, color); c.line(x + 2, y + 6, x + 4, y + 9, color); c.line(x + 7, y + 3, x + 9, y + 6, color); c.line(x + 9, y + 6, x + 7, y + 9, color); break;
    case FileKind::Library: c.rect(x + 3, y + 2, 2, 8, color, true); c.rect(x + 7, y + 2, 2, 8, color, true); break;
    case FileKind::Mode: c.circle(x + 6, y + 6, 3, color, true); break;
    default: c.line(x + 3, y + 3, x + 8, y + 8, color); c.line(x + 8, y + 3, x + 3, y + 8, color); break;
    }
}
void drawMark(gfx::Canvas& c, int x, int y, smem::Selection::Mark m, std::uint16_t color) {
    // ▶ pieno: scelta; vuoto: scelta solo una parte del contenuto (11-7).
    if (m == smem::Selection::Mark::None) return;
    const gfx::Point p[3] = {{x, y}, {x, y + 10}, {x + 8, y + 5}};
    c.polygon(p, 3, color, m == smem::Selection::Mark::Full);
}
} // namespace

files::FileSystem& memoryCard(Context& ctx) {
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) checkCard(files::Status::NoCard);
    return *fs;
}
void checkCard(files::Status st) {
    using files::Status;
    switch (st) {
    case Status::Ok: return;
    case Status::Full: throw MathError("Storage Memory Full: microSD piena");
    case Status::Corrupt: throw MathError("Data ERROR: file danneggiato o non valido");
    case Status::NotSupported: throw MathError("Data ERROR: file scritto da un firmware piu' nuovo");
    case Status::Unformatted: throw MathError("File System ERROR: microSD non formattata o illeggibile");
    case Status::InvalidName: case Status::Exists: throw MathError("Invalid Name: nome non valido o gia' usato");
    case Status::NotFound: throw MathError("Not Found: file non trovato");
    case Status::TooLarge: throw MathError("Invalid Data Size: file troppo grande");
    case Status::NoCard: throw MathError("Storage ERROR: microSD assente");
    case Status::IoError: throw MathError("Storage ERROR: errore di lettura o scrittura della microSD");
    }
}

// ---------------------------------------------------------------- DataBrowser
void DataBrowser::open(Context& ctx, Source source) {
    source_ = source;
    selection_.clear();
    list_.selected = 0;
    if (source_ == Source::Main) entries_ = mainmem::list(ctx.ws);
    path_ = source_ == Source::Storage ? smem::Root : "";
    rebuild(ctx);
}
void DataBrowser::reload(Context& ctx) {
    if (source_ == Source::Main) {
        entries_ = mainmem::list(ctx.ws);
        // Il gruppo aperto puo' essere rimasto vuoto.
        if (!path_.empty() && std::none_of(entries_.begin(), entries_.end(), [&](const mainmem::Entry& e) { return e.group == path_; })) path_.clear();
    }
    rebuild(ctx);
}
void DataBrowser::rebuild(Context& ctx) {
    rows_.clear();
    list_.items.clear();
    truncated_ = false;
    if (source_ == Source::Main) {
        std::map<std::string, std::size_t> at;                // riga del gruppo
        for (const mainmem::Entry& e : entries_) {
            if (path_.empty() && !e.group.empty()) {
                const auto known = at.find(e.group);
                if (known != at.end()) { rows_[known->second].bytes += e.bytes; continue; }
                at[e.group] = rows_.size();
                Row r;
                r.key = r.name = e.group; r.folder = true; r.bytes = e.bytes;
                rows_.push_back(std::move(r));
            } else if (e.group == path_) {
                Row r;
                r.key = itemKey(e); r.name = e.name; r.bytes = e.bytes; r.item = e.item;
                rows_.push_back(std::move(r));
            }
        }
    } else {
        std::vector<smem::Entry> list;
        checkCard(smem::listFolder(memoryCard(ctx), path_, list, truncated_));
        const auto shortNames = smem::shortNames(list);
        for (std::size_t i = 0; i < list.size(); ++i) {
            Row r;
            r.key = files::join(path_, list[i].name); r.name = list[i].shown; r.shortName = shortNames[i];
            r.bytes = list[i].size; r.folder = list[i].folder(); r.kind = list[i].kind;
            rows_.push_back(std::move(r));
        }
    }
    for (const Row& r : rows_) list_.items.push_back(r.name);
    list_.clampSelection();
}
void DataBrowser::goTo(Context& ctx, const std::string& folder) { path_ = folder; list_.selected = 0; rebuild(ctx); }
bool DataBrowser::enter(Context& ctx) {
    const Row* r = current();
    if (!r || !r->folder) return false;
    if (source_ == Source::Storage && static_cast<std::size_t>(std::count(r->key.begin(), r->key.end(), '/')) > smem::MaxDepth)
        throw MathError("Storage ERROR: le sottocartelle di questa cartella non si possono mostrare");
    const std::string old = path_;
    path_ = r->key;
    list_.selected = 0;
    try { rebuild(ctx); } catch (...) { path_ = old; rows_.clear(); list_.items.clear(); throw; }
    return true;
}
bool DataBrowser::up(Context& ctx) {
    if (source_ == Source::Main ? path_.empty() : path_ == smem::Root) return false;
    const std::string child = path_;
    path_ = source_ == Source::Main ? std::string() : parentOf(path_);
    rebuild(ctx);
    for (std::size_t i = 0; i < rows_.size(); ++i) if (rows_[i].key == child) list_.selected = static_cast<int>(i);
    return true;
}
smem::Selection::Children DataBrowser::children(Context& ctx) const {
    if (source_ == Source::Main)
        return [this](const std::string& group) {
            std::vector<std::string> out;
            for (const mainmem::Entry& e : entries_) if (!e.group.empty() && e.group == group) out.push_back(itemKey(e));
            return out;
        };
    files::FileSystem* fs = userFiles(ctx);
    return [fs](const std::string& folder) {
        std::vector<std::string> out;
        std::vector<smem::Entry> list;
        bool truncated = false;
        // La radice non diventa mai «scelta»: scegliere tutto sceglie le sue voci.
        if (!fs || folder == smem::Root || smem::listFolder(*fs, folder, list, truncated) != files::Status::Ok) return out;
        for (const smem::Entry& e : list) out.push_back(files::join(folder, e.name));
        return out;
    };
}
void DataBrowser::toggle(Context& ctx) { if (const Row* r = current()) selection_.toggle(r->key, children(ctx)); }
void DataBrowser::selectAll(Context& ctx) { for (const Row& r : rows_) selection_.select(r.key, children(ctx)); }
bool DataBrowser::step(int direction) {
    for (int i = list_.selected + direction; i >= 0 && i < static_cast<int>(rows_.size()); i += direction)
        if (!rows_[static_cast<std::size_t>(i)].folder) { list_.selected = i; return true; }
    return false;
}
std::vector<mainmem::Item> DataBrowser::items(const Workspace&) const {
    std::vector<mainmem::Item> out;
    const Row* r = current();
    for (const mainmem::Entry& e : entries_) {
        const bool chosen = selection_.empty() ? r && (r->folder ? e.group == r->key : e.item == r->item) : selection_.mark(itemKey(e)) == smem::Selection::Mark::Full;
        if (chosen) out.push_back(e.item);
    }
    return out;
}
std::vector<std::string> DataBrowser::paths() const {
    if (!selection_.empty()) return {selection_.keys().begin(), selection_.keys().end()};
    const Row* r = current();
    return r ? std::vector<std::string>{r->key} : std::vector<std::string>{};
}
bool DataBrowser::search(Context& ctx, const std::string& prefix) {
    std::vector<std::string> names;
    for (const Row& r : rows_) names.push_back(r.name);
    if (const int i = smem::searchPrefix(names, prefix); i >= 0) { list_.selected = i; return true; }
    if (source_ != Source::Main || !path_.empty()) return false;
    // MAIN, schermata dei gruppi: la voce puo' essere dentro un gruppo.
    names.clear();
    for (const mainmem::Entry& e : entries_) names.push_back(e.name);
    const int i = smem::searchPrefix(names, prefix);
    if (i < 0) return false;
    const mainmem::Entry& e = entries_[static_cast<std::size_t>(i)];
    path_ = e.group;
    rebuild(ctx);
    for (std::size_t k = 0; k < rows_.size(); ++k) if (!rows_[k].folder && rows_[k].item == e.item) list_.selected = static_cast<int>(k);
    return true;
}
std::string DataBrowser::freeText(Context& ctx) const {
    if (source_ == Source::Main) {
        const std::size_t used = serializeWorkspace(ctx.ws).size(), room = ctx.platform.storageCapacity();
        return smem::freeText(room > used ? room - used : 0);
    }
    std::uint64_t bytes = 0;
    files::FileSystem* fs = userFiles(ctx);
    return fs && fs->freeSpace(bytes) == files::Status::Ok ? smem::freeText(bytes) : "";
}
std::string DataBrowser::header() const {
    if (source_ == Source::Storage) return smem::smemPath(path_);
    return path_.empty() ? std::string(trm("Memoria principale")) : path_;
}
void DataBrowser::draw(Context&, gfx::Canvas& c, int top, int bottom) const {
    c.rect(0, top, ui::ScreenW, RowH, SelectSoft, true);
    ui::textFit(c, 6, top + 1, header(), ui::ScreenW - 12, Ink);
    top += RowH + 1;
    if (rows_.empty()) { ui::textCenter(c, ui::ScreenW / 2, 140, "No Data", Muted); return; }
    const int visible = std::max(1, (bottom - top) / RowH), n = static_cast<int>(rows_.size()), sel = list_.selected;
    const int first = std::clamp(sel - visible / 2, 0, std::max(0, n - visible));
    for (int i = 0; i < visible && first + i < n; ++i) {
        const Row& r = rows_[static_cast<std::size_t>(first + i)];
        const int y = top + i * RowH;
        const bool on = first + i == sel;
        if (on) c.rect(0, y, ui::ScreenW, RowH, Select, true);
        const std::uint16_t ink = on ? SelectInk : Ink;
        drawMark(c, 3, y + 4, selection_.mark(r.key), on ? SelectInk : Accent);
        int x = MarkW;
        if (source_ == Source::Storage) { drawKind(c, x, y + 3, r.kind); x += IconW; }
        else if (r.folder) { drawKind(c, x, y + 3, smem::FileKind::Folder); x += IconW; }
        char bytes[24] = "";
        if (!(source_ == Source::Storage && r.folder)) std::snprintf(bytes, sizeof bytes, "%u", static_cast<unsigned>(r.bytes));
        const int w = font::measure(font::Face::Medium, bytes).width, room = ui::ScreenW - 10 - w - 8 - x;
        const bool fits = r.shortName.empty() || font::measure(font::Face::Medium, r.name.c_str()).width <= room;
        ui::textFit(c, x, y + 1, fits ? r.name : r.shortName, room, ink);
        ui::textRight(c, ui::ScreenW - 10, y + 1, bytes, ink);
    }
    ui::scrollBar(c, ui::ScreenW - 4, top, visible * RowH, n, visible, first);
}

// ---------------------------------------------------------------- FolderPicker
void FolderPicker::load(Context& ctx) {
    list_.items.clear();
    list_.selected = 0;
    if (!opened_) list_.items.push_back("ROOT");
    std::vector<smem::Entry> entries;
    bool truncated = false;
    checkCard(smem::listFolder(memoryCard(ctx), folder_, entries, truncated));
    for (const smem::Entry& e : entries) if (e.folder()) list_.items.push_back(e.name);
}
void FolderPicker::open(Context& ctx, std::string title, bool inside) {
    title_ = std::move(title); inside_ = inside; opened_ = false;
    folder_ = smem::Root;
    load(ctx);
    active_ = true;
}
int FolderPicker::key(Context& ctx, const KeyEvent& ev) {
    if (ev.is(Key::Exit) || ev.is(Key::AC)) {
        if (!opened_ || ev.is(Key::AC)) { active_ = false; return -1; }
        // Dentro una cartella: torna alla lista che la contiene.
        folder_ = parentOf(folder_);
        if (folder_.empty() || folder_ == smem::Root) { folder_ = smem::Root; opened_ = false; }
        load(ctx);
        return 0;
    }
    if (list_.key(ev, 8)) return 0;
    const std::string name = list_.items.empty() ? "" : list_.items[static_cast<std::size_t>(list_.selected)];
    const bool root = !opened_ && list_.selected == 0;
    if (inside_ && opened_ && ev.is(Key::F1)) { active_ = false; return 1; }                     // SAVE•AS
    const bool openKey = ev.is(inside_ && opened_ ? Key::F2 : Key::F1), exe = ev.is(Key::Exe);
    if (!openKey && !exe) return 0;
    if (!inside_ && exe) { if (!root && !name.empty()) folder_ = files::join(folder_, name); active_ = false; return 1; }   // BACKUP: EXE sceglie
    if (name.empty()) return 0;
    if (!root) folder_ = files::join(folder_, name);
    opened_ = true;
    load(ctx);
    return 0;
}
void FolderPicker::draw(gfx::Canvas& c) const {
    if (!active_) return;
    c.rect(0, ui::ContentTop + 1, ui::ScreenW, ui::ScreenH - ui::ContentTop - 1, Bg, true);
    drawModeHeader(c, title_ + "  " + smem::smemPath(folder_));
    const int top = ui::ContentTop + 22;
    if (list_.items.empty()) ui::textCenter(c, ui::ScreenW / 2, 130, trm("Nessuna sottocartella"), Muted);
    else list_.draw(c, {0, top, ui::ScreenW, ui::ContentBottom - top - 20}, 18);
    ui::text(c, 6, ui::ContentBottom - 16, inside_ ? (opened_ ? tr("F1 salva in questa cartella") : tr("F1 apre la cartella")) : tr("EXE sceglie la cartella"), Muted, font::Face::Small);
    const char* k[6] = {inside_ && opened_ ? "SAVE\xC2\xB7" "AS" : "OPEN", inside_ && opened_ ? "OPEN" : nullptr, nullptr, nullptr, nullptr, nullptr};
    ui::softKeys(c, k);
}

// ---------------------------------------------------------------- finestre
mainmem::CopyPlan::Answer OverwriteBox::key(const KeyEvent& ev) {
    using Answer = mainmem::CopyPlan::Answer;
    const Answer a = ev.is(Key::F1) || ev.is(Key::Exe) ? Answer::Yes : ev.is(Key::F6) ? Answer::No : ev.is(Key::AC) || ev.is(Key::Exit) ? Answer::Stop : Answer::None;
    if (a != Answer::None) open_ = false;
    return a;
}
void OverwriteBox::draw(gfx::Canvas& c) const {
    if (!open_) return;
    const gfx::Rect r{16, 100, ui::ScreenW - 32, 108};
    ui::panel(c, r, Bg, Warn);
    ui::textFit(c, r.x + 10, r.y + 8, "[" + name_ + "]", r.w - 20, Ink);
    ui::text(c, r.x + 10, r.y + 26, "Already Exists", Ink);
    ui::text(c, r.x + 10, r.y + 48, tr("Sovrascrivere?"), Ink);
    ui::text(c, r.x + 10, r.y + 70, "Yes:[F1]   No:[F6]", Accent);
    ui::text(c, r.x + 10, r.y + 90, tr("AC ferma: cio' che e' gia' copiato resta"), Muted, font::Face::Small);
}
void drawProgress(gfx::Canvas& c, const std::string& title, const std::string& what, int percent) {
    ui::textCenter(c, ui::ScreenW / 2, 96, title.c_str(), Ink);
    ui::textFit(c, 30, 120, what, ui::ScreenW - 60, Muted, font::Face::Small);
    const gfx::Rect bar{30, 142, ui::ScreenW - 60, 16};
    c.rect(bar.x, bar.y, bar.w, bar.h, Faint, false);
    c.rect(bar.x + 1, bar.y + 1, (bar.w - 2) * std::clamp(percent, 0, 100) / 100, bar.h - 2, Accent, true);
    ui::textCenter(c, ui::ScreenW / 2, 164, (std::to_string(std::max(0, percent)) + "%").c_str(), Ink);
    ui::textCenter(c, ui::ScreenW / 2, 200, tr("AC: interrompe"), Muted, font::Face::Small);
}
} // namespace fx::app
