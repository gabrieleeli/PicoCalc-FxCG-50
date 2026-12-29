// Sfondo, PICTURE, Fade I/O e BGV-WIN delle modalita' con un disegno proprio (v1.32.0,
// solo Plus): vedi graph_pictures.hpp. Manuale 5-10...5-12 e 5-20...5-22.
#include "graph_pictures.hpp"
#include "exam_mode.hpp"
#include "file_store.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
namespace {
void check(files::Status st) { if (st != files::Status::Ok) throw MathError(std::string("Storage ERROR: ") + files::statusMessage(st)); }
std::string baseName(const std::string& path) { const auto s = path.rfind('/'); return s == std::string::npos ? path : path.substr(s + 1); }
std::string memoryPath(int n) { return files::join(files::PictFolder, pict::memoryFileName(n)); }
constexpr int kFadeStep = 5;
} // namespace

files::FileSystem& GraphPictures::disk(Context& ctx) const {
    if (exam::active()) throw MathError("Examination: memoria di archiviazione non disponibile durante l'esame");
    files::FileSystem* fs = userFiles(ctx);
    if (!fs) throw MathError("Storage ERROR: archivio file non disponibile in questa build");
    check(fs->status());
    return *fs;
}
pict::Image GraphPictures::read(Context& ctx, const std::string& path) const {
    std::vector<std::uint8_t> data;
    const files::Status st = files::readAll(disk(ctx), path, data, pict::maxEncodedBytes() + 256);
    if (st == files::Status::TooLarge) throw MathError("Memory ERROR: immagine troppo grande");
    if (st == files::Status::NotFound) throw MathError("No File: " + baseName(path));
    check(st);
    pict::Image img;
    const std::string err = pict::parse(data.data(), data.size(), img);
    if (!err.empty()) throw MathError("Storage ERROR: " + baseName(path) + " " + err);
    return img;
}
void GraphPictures::load(Context& ctx) {
    const GraphSettings& g = ctx.ws.graph.settings;
    std::string path;
    if (g.background >= 1 && g.background <= pict::PictMemories) path = memoryPath(g.background);
    else if (g.background == BackgroundFile) path = g.backgroundFile;
    if (path.empty() || exam::active()) { background_ = pict::Image{}; backgroundPath_.clear(); return; }
    if (path == backgroundPath_) return;
    background_ = pict::Image{};
    backgroundPath_ = path;                                  // un errore non si ripete a ogni disegno
    try { background_ = read(ctx, path); } catch (const MathError&) {}
}
void GraphPictures::drawBackground(gfx::Canvas& c, gfx::Rect pane, int fade) const {
    if (background_.empty()) return;
    pict::forEachSpan(background_, [&](int x, int y, int n, std::uint16_t col) {
        if (y >= pane.h) return;
        c.hLine(pane.x + x, pane.y + y, n, fade ? gfx::Canvas::blend(0xFFFF, col, static_cast<std::uint8_t>(fade * 255 / 100)) : col);
    });
}
void GraphPictures::drawOverlay(gfx::Canvas& c, gfx::Rect pane) const {
    if (overlay_.empty()) return;
    const auto span = [&](int x, int y, int n, std::uint16_t col) { if (y < pane.h && col != pict::Transparent) c.hLine(pane.x + x, pane.y + y, n, col); };
    // Un'immagine a due strati porta solo il grafico (5-22: sta subito dietro al grafico).
    if (overlay_.layered()) pict::forEachRun(overlay_.graphLayer, overlay_.width, overlay_.height, span);
    else pict::forEachSpan(overlay_, span);
}

void GraphPictures::openPictureMenu() {
    shell_.showMenu("PICTURE", {"STORE  Pict 1~20", "STORE  SAVE\xC2\xB7" "AS", "RECALL  Pict 1~20", "RECALL  OPEN"}, TagPicture);
}
void GraphPictures::openFade(Context& ctx) {
    load(ctx);
    if (background_.empty()) throw MathError("Argument ERROR: nessuna immagine di sfondo");
    fade_ = true;
}
void GraphPictures::openBgvMenu() {
    if (background_.empty()) throw MathError("Argument ERROR: nessuna immagine di sfondo");
    shell_.showMenu("BGV-WIN", {"SAVE", "SAVE\xC2\xB7" "AS"}, TagBgv);
}
void GraphPictures::openBackground(Context& ctx) { browse(ctx, Browse::Background, files::PictFolder); }
void GraphPictures::store(const std::string& path) { storePath_ = path; pending_ = true; }

// ---------------------------------------------------------------- elenco di PICT e delle sue cartelle
void GraphPictures::browse(Context& ctx, Browse purpose, const std::string& folder) {
    files::FileSystem& fs = disk(ctx);
    check(fs.makeDirs(folder));
    check(files::recover(fs, folder));
    std::vector<files::Entry> all;
    check(fs.list(folder, all));
    std::vector<std::string> dirs, images;
    const bool root = folder == files::PictFolder;
    for (const files::Entry& e : all) {
        if (e.directory) { if (root && files::validName(e.name, 8)) dirs.push_back("[" + e.name + "]"); }
        else if (files::hasExtension(e.name, files::PictExtension)) images.push_back(e.name);
    }
    std::sort(dirs.begin(), dirs.end());
    std::sort(images.begin(), images.end());
    dirs.insert(dirs.end(), images.begin(), images.end());
    list_ = SelectList{};
    list_.items = std::move(dirs);
    folder_ = folder;
    browse_ = purpose;
}
void GraphPictures::browseKey(Context& ctx, const KeyEvent& ev) {
    const bool saving = browse_ == Browse::StoreAs || browse_ == Browse::BgvAs;
    const std::string name = list_.items.empty() ? std::string() : list_.items[static_cast<std::size_t>(list_.selected)];
    const bool dir = !name.empty() && name.front() == '[';
    if (ev.is(Key::AC)) { browse_ = Browse::None; return; }
    if (ev.is(Key::Exit)) {
        if (folder_ != files::PictFolder) { browse(ctx, browse_, files::PictFolder); return; }
        browse_ = Browse::None;
        return;
    }
    if (list_.key(ev, 10)) return;
    if (saving && ev.is(Key::F1)) { shell_.ask.open("Nome (max 8):", AskName); return; }    // SAVE·AS in questa cartella
    if (!ev.is(Key::Exe) && !ev.is(saving ? Key::F2 : Key::F1)) return;
    if (dir) { browse(ctx, browse_, files::join(folder_, name.substr(1, name.size() - 2))); return; }
    if (name.empty() || saving) return;
    const Browse purpose = browse_;
    const std::string path = files::join(folder_, name);
    if (purpose == Browse::Background) chooseBackground(ctx, path); else overlay_ = read(ctx, path);
    browse_ = Browse::None;
}
void GraphPictures::chooseBackground(Context& ctx, const std::string& path) {
    background_ = read(ctx, path);
    backgroundPath_ = path;
    GraphSettings& g = ctx.ws.graph.settings;
    g.background = 0;
    g.backgroundFile.clear();
    for (int n = 1; n <= pict::PictMemories; ++n) if (path == memoryPath(n)) g.background = static_cast<std::uint8_t>(n);
    if (g.background == 0) { g.background = BackgroundFile; g.backgroundFile = path; }
    g.fade = background_.fade;
    ctx.markDirty();
    shell_.confirm.open(tr("Usare la V-Window dello sfondo?"), ConfirmView);
}
// view == nullptr: resta quella del file (Fade I/O).
void GraphPictures::saveBackground(Context& ctx, const std::string& path, const ViewWindow* view) {
    files::FileSystem& fs = disk(ctx);
    if (background_.empty() || path.empty()) throw MathError("Argument ERROR: nessuna immagine di sfondo");
    pict::Image img = background_;
    if (view) img.view = *view;
    img.fade = ctx.ws.graph.settings.fade;
    const std::vector<std::uint8_t> data = pict::serialize(img);
    check(fs.makeDirs(path.substr(0, path.rfind('/'))));
    check(files::writeAtomic(fs, path, data.data(), data.size()));
    background_ = std::move(img);
    if (path != backgroundPath_) {                            // SAVE·AS: lo sfondo del SET UP e' il file nuovo (5-12)
        backgroundPath_ = path;
        ctx.ws.graph.settings.background = BackgroundFile;
        ctx.ws.graph.settings.backgroundFile = path;
        ctx.markDirty();
    }
    ctx.toast(lang::trf("Salvato %s", baseName(path)));
}

// ---------------------------------------------------------------- tasti
bool GraphPictures::active() const noexcept { return fade_ || browse_ != Browse::None || shell_.modalOpen(); }
bool GraphPictures::key(Context& ctx, const KeyEvent& ev, const ViewWindow& view) {
    if (!active()) return false;
    const auto number = [&](int lo, int hi, const char* what) {
        const double n = evalNumber(ctx, shell_.ask.text());
        if (n != std::floor(n) || n < lo || n > hi) throw MathError(what);
        return static_cast<int>(n);
    };
    const auto confirmed = [&](int tag, bool yes) {
        if (tag == ConfirmView) { if (onBackground) onBackground(ctx, yes); return; }
        if (!yes) return;
        if (savePath_.empty()) saveBackground(ctx, backgroundPath_, &view);
        else browse(ctx, Browse::BgvAs, files::PictFolder);
    };
    const auto answered = [&](int tag) {
        if (tag == AskStore) store(memoryPath(number(1, pict::PictMemories, "Argument ERROR: Pict da 1 a 20")));
        else if (tag == AskRecall) overlay_ = read(ctx, memoryPath(number(1, pict::PictMemories, "Argument ERROR: Pict da 1 a 20")));
        else if (tag == AskFade) { ctx.ws.graph.settings.fade = static_cast<std::uint8_t>(number(0, 100, "Argument ERROR: Fade da 0 a 100")); ctx.markDirty(); }
    };
    const auto chosen = [&](int tag, int choice) {
        if (tag == TagPicture) {
            (void)disk(ctx);                                  // microSD assente: subito, non dopo la scelta
            if (choice == 0) shell_.ask.open("Store In Picture Memory  [1~20]:", AskStore);
            else if (choice == 1) browse(ctx, Browse::StoreAs, files::PictFolder);
            else if (choice == 2) shell_.ask.open("Recall From Picture Memory  [1~20]:", AskRecall);
            else browse(ctx, Browse::Recall, files::PictFolder);
        } else if (tag == TagBgv) {
            savePath_ = choice == 0 ? std::string() : std::string("AS");
            shell_.confirm.open(tr("Aggiornare la V-Window dello sfondo?"), ConfirmBgv);
        }
    };
    if (shell_.ask.active() && shell_.ask.tag() == AskName) {
        // Nome del file: testo, non un'espressione.
        const int r = shell_.ask.key(ev);
        if (r != 1) return true;
        std::string name = shell_.ask.text();
        for (char& ch : name) ch = static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (!files::validName(name, 8)) throw MathError("Invalid Name: 1-8 caratteri A-Z 0-9 _ -");
        const std::string path = files::join(folder_, name + files::PictExtension);
        const bool bgv = browse_ == Browse::BgvAs;
        browse_ = Browse::None;
        if (bgv) saveBackground(ctx, path, &view); else store(path);
        return true;
    }
    if (shell_.modalKey(ev, confirmed, answered, chosen)) return true;
    if (browse_ != Browse::None) { browseKey(ctx, ev); return true; }
    if (fade_) {
        GraphSettings& g = ctx.ws.graph.settings;
        if (ev.is(Key::Left) || ev.is(Key::Right)) {
            g.fade = static_cast<std::uint8_t>(std::clamp((g.fade / kFadeStep + (ev.is(Key::Left) ? -1 : 1)) * kFadeStep, 0, 100));
            ctx.markDirty();
        } else if (ev.key == Key::Char && std::isdigit(static_cast<unsigned char>(ev.ch))) {
            shell_.ask.open("Fade I/O  [0~100%]:", AskFade, ev.ch);
        } else if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) {
            fade_ = false;
            // La luminosita' resta nel file dello sfondo (5-12).
            if (background_.fade != g.fade) saveBackground(ctx, backgroundPath_, nullptr);
        }
    }
    return true;
}
std::string GraphPictures::title() const {
    if (shell_.confirm.active()) return shell_.confirm.text();
    if (shell_.ask.active()) return shell_.ask.prompt();
    if (shell_.menu.open) return shell_.menu.title;
    if (fade_) return "Fade I/O";
    switch (browse_) {
    case Browse::StoreAs: case Browse::BgvAs: return "SAVE\xC2\xB7" "AS";
    case Browse::Recall: return "RECALL";
    case Browse::Background: return "Background";
    default: return {};
    }
}
void GraphPictures::draw(Context& ctx, gfx::Canvas& c, gfx::Rect pane) const {
    if (browse_ != Browse::None) {
        const bool saving = browse_ == Browse::StoreAs || browse_ == Browse::BgvAs;
        c.rect(0, ui::ContentTop, ui::ScreenW, ui::ScreenH - ui::ContentTop, Bg, true);
        drawModeHeader(c, title() + "  PICT" + folder_.substr(std::string(files::PictFolder).size()));
        if (list_.items.empty()) ui::textCenter(c, ui::ScreenW / 2, 130, tr("Nessuna immagine"), Muted);
        else list_.draw(c, {0, ui::ContentTop + 22, ui::ScreenW, ui::ContentBottom - ui::ContentTop - 24}, 20);
        const char* keys[6] = {saving ? "SAVE\xC2\xB7" "AS" : "OPEN", saving ? "OPEN" : nullptr, nullptr, nullptr, nullptr, nullptr};
        ui::softKeys(c, keys);
    }
    if (fade_) {
        const int fade = ctx.ws.graph.settings.fade;
        const gfx::Rect r{40, pane.y + pane.h - 47, ui::ScreenW - 80, 40};
        ui::panel(c, r, 0xFFFF, Accent);
        ui::text(c, r.x + 6, r.y + 3, ("Fade I/O  " + std::to_string(fade) + "%").c_str(), Ink, font::Face::Small);
        const int w = r.w - 16;
        c.rect(r.x + 8, r.y + 24, w, 6, Faint, true);
        c.rect(r.x + 8, r.y + 24, w * fade / 100, 6, Accent, true);
        c.rect(r.x + 8 + w * fade / 100 - 2, r.y + 20, 5, 14, Ink, true);
    }
    shell_.drawModals(c);
}

// ---------------------------------------------------------------- STORE
bool GraphPictures::capture(gfx::Canvas& c, gfx::Rect pane, const ViewWindow& view, const DrawLayer& layer) {
    if (!pending_) return false;
    pending_ = false;
    const std::uint16_t* rows = c.pixels() + static_cast<std::size_t>(pane.y) * static_cast<std::size_t>(c.width()) + pane.x;
    pict::Image img, part;
    const auto encode = [&](bool back, bool graph, pict::Image& out) {
        c.rect(pane.x, pane.y, pane.w, pane.h, 0xFFFF, true);
        if (back) layer(c, Back);
        if (graph) layer(c, Graph);
        return pict::encode(rows, c.width(), pane.w, pane.h, out);
    };
    // Due strati (5-20): lo sfondo con griglia e assi, il grafico; rle e' la loro somma.
    bool ok = encode(true, true, img);
    if (ok) { ok = encode(true, false, part); if (ok) img.backLayer.swap(part.rle); }
    if (ok) { ok = encode(false, true, part); if (ok) img.graphLayer.swap(part.rle); }
    ok = ok && pict::compose(img);
    if (ok) { img.view = view; captured_ = std::move(img); } else captured_ = pict::Image{};
    ready_ = true;
    return true;
}
bool GraphPictures::tick(Context& ctx) {
    if (!ready_) return false;
    ready_ = false;
    const pict::Image img = std::move(captured_);
    captured_ = pict::Image{};
    if (img.empty()) throw MathError("Memory ERROR: immagine troppo complessa");
    files::FileSystem& fs = disk(ctx);
    check(fs.makeDirs(storePath_.substr(0, storePath_.rfind('/'))));
    const std::vector<std::uint8_t> data = pict::serialize(img);
    check(files::writeAtomic(fs, storePath_, data.data(), data.size()));
    if (storePath_ == backgroundPath_) backgroundPath_.clear();   // lo sfondo e' stato riscritto: si rilegge
    ctx.toast(lang::trf("Salvato %s", baseName(storePath_)));
    return true;
}
void GraphPictures::reset() {
    background_ = pict::Image{}; overlay_ = pict::Image{}; captured_ = pict::Image{};
    backgroundPath_.clear();
    pending_ = ready_ = fade_ = false;
    browse_ = Browse::None;
    shell_.closeModals();
}
} // namespace fx::app
