// MEMORY (v1.31.0, solo Pimoroni Pico Plus 2 W): il capitolo 11 della fx-CG50. MAIN e' la
// memoria principale (main_memory.hpp), STRGMEM la cartella PICOCALC della microSD
// (storage_browser.hpp). Il Pico 2 W congelato tiene memory_app.cpp.
#include "apps.hpp"
#include "limits.hpp"
#include "memory_browser.hpp"
#include "pict.hpp"
#include "picture_plot.hpp"
#include "plus_services.hpp"
#include "typed_files.hpp"
#include "ui_language.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
using lang::trf;
using lang::trm;
using Answer = mainmem::CopyPlan::Answer;
namespace {
enum Act : int { ActMain, ActStorage, ActBackup, ActOpt, ActSelect, ActCopy, ActSearch, ActMakeFolder, ActRenameFolder, ActDetail, ActDelete, ActSave, ActLoad };
const FKeyPage kHomePage{{{"MAIN", ActMain}, {"STRGMEM", ActStorage}, {}, {"BACKUP", ActBackup}, {"OPT", ActOpt}, {}}};
const FKeyMenu kHome{&kHomePage, 1, nullptr};
const FKeyPage kMainPage{{{"SELECT", ActSelect}, {"COPY", ActCopy}, {"SEARCH", ActSearch}, {}, {}, {"DELETE", ActDelete}}};
const FKeyMenu kMain{&kMainPage, 1, nullptr};
const FKeyPage kFolderPage{{{"MKEFLDR", ActMakeFolder}, {"RENFLDR", ActRenameFolder}, {}, {}, {}, {}}};
const FKeyMenu kFolder{&kFolderPage, 1, nullptr};
const FKeyPage kStoragePage{{{"SELECT", ActSelect}, {"COPY", ActCopy}, {"SEARCH", ActSearch}, {"FOLDER", -1, &kFolder}, {"DETAIL", ActDetail}, {"DELETE", ActDelete}}};
const FKeyMenu kStorage{&kStoragePage, 1, nullptr};
const FKeyPage kBackupPage{{{"SAVE", ActSave}, {"LOAD", ActLoad}, {}, {}, {}, {}}};
const FKeyMenu kBackup{&kBackupPage, 1, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNone{&kNonePage, 1, nullptr};
enum class Screen : std::uint8_t { Home, Main, Storage, Detail, Preview, Backup, Work };
constexpr int ConfirmDelete = 1, ConfirmBackupSave = 2, ConfirmBackupLoad = 3;
enum class Name : std::uint8_t { None, SaveAs, MakeFolder, RenameFolder, Search };
enum class Pick : std::uint8_t { None, Copy, BackupSave, BackupLoad };
} // namespace

struct MemoryApp::View {
    ModeShell shell;
    Screen screen{Screen::Home};
    DataBrowser data;
    FolderPicker folders;
    Pick pick{Pick::None};
    FileDialog dialog;
    Name asking{Name::None};
    OverwriteBox overwrite;
    std::unique_ptr<mainmem::CopyPlan> plan;
    std::vector<std::vector<mainmem::Packed>> queue;           // STRGMEM › COPY: un file alla volta
    std::vector<mainmem::Item> copyItems;
    std::string target;                                        // cartella scelta
    std::string backupPath;                                    // backup trovato ("" = nessuno)
    std::vector<std::string> removing;
    // DELETE e OPT, a passi
    std::unique_ptr<smem::RemoveTree> remove;
    std::unique_ptr<smem::Optimize> optimize;
    step::Runner runner;
    Screen back{Screen::Home};
    std::string workTitle, notice, free;
    // DETAIL
    std::vector<std::pair<std::string, std::string>> detail;
    pict::Image image;
};

MemoryApp::MemoryApp() = default;
MemoryApp::~MemoryApp() = default;

namespace {
using View = MemoryApp::View;
void show(Context& ctx, View& v, Screen s) {
    v.screen = s;
    v.shell.fkeys.set(s == Screen::Home ? &kHome : s == Screen::Main ? &kMain : s == Screen::Storage ? &kStorage : s == Screen::Backup ? &kBackup : &kNone);
    if (s == Screen::Main || s == Screen::Storage) v.free = v.data.freeText(ctx);
}
void home(Context& ctx, View& v) {
    v.data.clearSelection();                                   // 11-7: tornando qui la scelta si azzera
    v.free.clear();
    show(ctx, v, Screen::Home);
}
void complete(View& v, const std::string& extra = {}) { v.notice = "Complete!" + (extra.empty() ? "" : " " + extra); }

// ---- dettaglio e anteprima
bool isImage(const DataBrowser::Row& r) { return r.kind == smem::FileKind::Picture || r.kind == smem::FileKind::Flipbook; }
std::string loadImage(Context& ctx, const DataBrowser::Row& r, pict::Image& out) {
    out = pict::Image{};
    std::vector<std::uint8_t> raw;
#if FXAI_MODE_PICTUREPLOT
    const files::Status st = files::readAll(memoryCard(ctx), r.key, raw, pplot::MaxBookBytes);
#else
    const files::Status st = files::readAll(memoryCard(ctx), r.key, raw, pict::maxEncodedBytes() + 256);
#endif
    if (st != files::Status::Ok) return files::statusMessage(st);
#if FXAI_MODE_PICTUREPLOT
    if (r.kind == smem::FileKind::Flipbook) {
        pplot::Book book;
        const std::string e = pplot::parseBook(raw.data(), raw.size(), book);
        if (e.empty() && !book.frames.empty()) out = std::move(book.frames.front());
        return e;
    }
#endif
    return pict::parse(raw.data(), raw.size(), out);
}
void fillDetail(Context& ctx, View& v) {
    const DataBrowser::Row* r = v.data.current();
    v.detail.clear();
    v.image = pict::Image{};
    if (!r) return;
    v.detail.emplace_back(trm("Nome"), r->name);
    v.detail.emplace_back(trm("Tipo"), trm(smem::fileKindName(r->kind)));
    v.detail.emplace_back("Size(Byte)", std::to_string(r->bytes));
    if (isImage(*r)) {
        const std::string e = loadImage(ctx, *r, v.image);
        v.detail.emplace_back(trm("Immagine"), e.empty() ? std::to_string(v.image.width) + " \xC3\x97 " + std::to_string(v.image.height) : tr("file danneggiato o non valido"));
    } else if (r->kind == smem::FileKind::Memory) {
        std::vector<std::uint8_t> raw, payload;
        mainmem::MemoryFile f;
        const bool ok = files::readAll(memoryCard(ctx), r->key, raw, 2 * 1024 * 1024) == files::Status::Ok &&
                        files::decodeTypedFile(files::FileType::Memory, raw, payload) == files::Status::Ok && mainmem::decodeFile(payload.data(), payload.size(), f);
        v.detail.emplace_back(trm("Contenuto"), !ok ? tr("file danneggiato o non valido") : f.backup ? std::string("BACKUP") : std::to_string(f.items.size()) + " " + trm("voci"));
        if (ok) v.detail.emplace_back(trm("Scritto da"), f.origin);
    }
}

// ---- COPY dalla memoria principale (11-8)
void checkBattery(Context& ctx) {
    if (mainmem::batteryTooLow(ctx.platform.batteryPercent(), ctx.platform.charging())) throw MathError("Low Battery: batteria scarica, la copia non parte");
}
void openSaveAs(Context& ctx, View& v) {
    std::vector<smem::Entry> list;
    bool truncated = false;
    checkCard(smem::listFolder(memoryCard(ctx), v.target, list, truncated));
    std::vector<std::string> existing;
    for (const auto& e : list) if (e.kind == smem::FileKind::Memory) existing.push_back(files::stem(e.name));
    v.dialog.setNameRule([](char c) { return smem::folderNameChar(c); }, [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; }, 8);
    v.dialog.setExisting(std::move(existing));
    v.dialog.openName("SAVE\xC2\xB7" "AS", "");
    v.asking = Name::SaveAs;
}
void writeMemoryFile(Context& ctx, const std::string& path, const mainmem::MemoryFile& f) {
    const auto raw = files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(f));
    files::FileSystem& fs = memoryCard(ctx);
    const files::Status st = smem::withOptimize(fs, [&] { return files::writeAtomic(fs, path, raw.data(), raw.size()); });
    if (st == files::Status::Full) throw MathError("Memory Full: microSD piena");
    checkCard(st);
}
// ---- COPY dall'archivio (11-9): i file scelti, una voce alla volta
void changedWorkspace(Context& ctx) { ctx.ws.apply(); ctx.markDirty(); }
void runPlan(Context& ctx, View& v, Answer a = Answer::None) {
    using Step = mainmem::CopyPlan::Step;
    for (;;) {
        if (!v.plan) {
            if (v.queue.empty()) return;
            v.plan = std::make_unique<mainmem::CopyPlan>(std::move(v.queue.front()), ctx.platform.storageCapacity());
            v.queue.erase(v.queue.begin());
        }
        const Step s = v.plan->next(ctx.ws, a);
        a = Answer::None;
        if (s == Step::Ask) { v.overwrite.open(mainmem::itemName(ctx.ws, v.plan->current()->item)); return; }
        if (s == Step::Copied) changedWorkspace(ctx);
        if (s == Step::Failed) {
            const mainmem::Result e = v.plan->error();
            v.plan.reset(); v.queue.clear();
            throw MathError(mainmem::resultMessage(e));
        }
        if (s != Step::Done) continue;
        const bool stopped = v.plan->stopped();
        const std::size_t newer = v.plan->newer();
        v.plan.reset();
        if (stopped) { v.queue.clear(); return; }
        if (!v.queue.empty()) continue;
        complete(v, newer ? trf("(%s voci di un firmware piu' nuovo saltate)", std::to_string(newer)) : "");
        return;
    }
}
void copyToMain(Context& ctx, View& v) {
    checkBattery(ctx);
    v.queue.clear();
    for (const std::string& p : v.data.paths()) {
        if (smem::fileKind(p) != smem::FileKind::Memory) throw MathError("Invalid Type: solo i file di memoria (.pcmem) si copiano nella memoria principale");
        std::vector<std::uint8_t> raw, payload;
        checkCard(files::readAll(memoryCard(ctx), p, raw, 2 * 1024 * 1024));
        checkCard(files::decodeTypedFile(files::FileType::Memory, raw, payload));
        mainmem::MemoryFile f;
        if (!mainmem::decodeFile(payload.data(), payload.size(), f)) checkCard(files::Status::Corrupt);
        if (f.backup) throw MathError("Invalid Type: un BACKUP si ripristina con BACKUP, LOAD");
        v.queue.push_back(std::move(f.items));
    }
    runPlan(ctx, v);
}

// ---- BACKUP (11-11, 11-12)
void findBackup(Context& ctx, View& v) {
    v.backupPath.clear();
    files::FileSystem* fs = userFiles(ctx);
    std::vector<smem::Entry> list;
    bool truncated = false;
    if (!fs || smem::listFolder(*fs, smem::Root, list, truncated) != files::Status::Ok) return;
    std::vector<std::string> folders{smem::Root};
    for (const auto& e : list) if (e.folder()) folders.push_back(files::join(smem::Root, e.name));
    files::Entry e;
    for (const std::string& f : folders)
        if (fs->stat(files::join(f, smem::BackupName), e) == files::Status::Ok && !e.directory) { v.backupPath = files::join(f, smem::BackupName); return; }
}
void backupSave(Context& ctx, View& v) {
    checkBattery(ctx);
    mainmem::MemoryFile f;
    f.backup = true;
    f.origin = mainmem::origin();
    f.record = mainmem::publicRecord(ctx.ws);
    writeMemoryFile(ctx, files::join(v.target, smem::BackupName), f);
    findBackup(ctx, v);
    complete(v);
}
void backupLoad(Context& ctx, View& v) {
    std::vector<std::uint8_t> raw, payload;
    checkCard(files::readAll(memoryCard(ctx), files::join(v.target, smem::BackupName), raw, 2 * 1024 * 1024));
    checkCard(files::decodeTypedFile(files::FileType::Memory, raw, payload));
    mainmem::MemoryFile f;
    if (!mainmem::decodeFile(payload.data(), payload.size(), f) || !f.backup || !mainmem::loadRecord(ctx.ws, f.record.data(), f.record.size()))
        checkCard(files::Status::Corrupt);
    changedWorkspace(ctx);
    complete(v);
}

// ---- DELETE e OPT
void startWork(View& v, step::Task& task, std::string title) {
    v.runner.reset();
    v.runner.start(task, step::Runner::Config{16, 25});
    v.workTitle = std::move(title);
    v.back = v.screen;
    v.screen = Screen::Work;
    v.shell.fkeys.set(&kNone);
}
void deleteChosen(Context& ctx, View& v) {
    if (v.data.source() == DataBrowser::Source::Main) {
        for (const mainmem::Item& i : v.data.items(ctx.ws)) mainmem::erase(ctx.ws, i);
        changedWorkspace(ctx);
        v.data.clearSelection();
        v.data.reload(ctx);
        v.free = v.data.freeText(ctx);
        return;
    }
    v.remove = std::make_unique<smem::RemoveTree>(memoryCard(ctx), v.removing);
    startWork(v, *v.remove, tr("Cancellazione..."));
}
void finishWork(Context& ctx, View& v) {
    const bool broke = v.runner.state() == step::State::Break;
    const files::Status st = v.remove ? v.remove->status() : v.optimize->status();
    const bool opt = v.optimize != nullptr;
    const std::uint64_t freed = opt ? v.optimize->freed() : 0;
    v.remove.reset();
    v.optimize.reset();
    v.runner.reset();
    if (v.back == Screen::Storage) { v.data.clearSelection(); try { v.data.reload(ctx); } catch (...) { home(ctx, v); throw; } }
    show(ctx, v, v.back);
    checkCard(st);
    if (broke) return;
    if (opt) complete(v, freed ? trf("(liberati %s)", smem::freeText(freed)) : "");
}
} // namespace

void MemoryApp::enter(Context&) {
    v_ = std::make_unique<View>();
    v_->shell.fkeys.set(&kHome);
}
void MemoryApp::leave(Context&) { v_.reset(); }
bool MemoryApp::tick(Context& ctx) {
    if (!v_ || v_->screen != Screen::Work) return false;
    if (v_->runner.running()) v_->runner.tick([&ctx] { return ctx.now(); });
    if (!v_->runner.running()) finishWork(ctx, *v_);
    return true;
}

void MemoryApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (!v.notice.empty()) {
        if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) v.notice.clear();
        return;
    }
    if (v.overwrite.active()) {
        const Answer a = v.overwrite.key(ev);
        if (a != Answer::None) runPlan(ctx, v, a);
        return;
    }
    if (v.screen == Screen::Work) {
        if (ev.is(Key::AC) || ev.is(Key::Exit)) { v.runner.interrupt(); finishWork(ctx, v); }
        return;
    }
    if (v.dialog.active()) {
        const int r = v.dialog.key(ev);
        if (r == -1) { v.asking = Name::None; return; }
        if (r != 1) return;
        const std::string name = v.dialog.name();
        const Name what = v.asking;
        const bool replace = v.dialog.overwriting();
        v.dialog.close();
        v.asking = Name::None;
        switch (what) {
        case Name::SaveAs:
            (void)replace;                                     // gia' confermato dalla finestra
            if (!smem::validFileStem(name)) checkCard(files::Status::InvalidName);
            writeMemoryFile(ctx, files::join(v.target, name + smem::MemoryExtension), mainmem::makeFile(ctx.ws, v.copyItems));
            v.data.clearSelection();
            complete(v);
            return;
        case Name::MakeFolder: case Name::RenameFolder: {
            files::FileSystem& fs = memoryCard(ctx);
            const files::Status st = what == Name::MakeFolder ? smem::makeFolder(fs, v.data.path(), name) : smem::renameFolder(fs, v.data.current()->key, name);
            checkCard(st);
            v.data.clearSelection();
            v.data.reload(ctx);
            for (std::size_t i = 0; i < v.data.rows().size(); ++i) if (v.data.rows()[i].name == name) v.data.select(static_cast<int>(i));
            v.free = v.data.freeText(ctx);
            return;
        }
        case Name::Search:
            if (!v.data.search(ctx, name)) throw MathError("Not Found: nessun nome comincia con questo testo");
            return;
        case Name::None: return;
        }
        return;
    }
    if (v.folders.active()) {
        const int r = v.folders.key(ctx, ev);
        if (r != 1) return;
        v.target = v.folders.folder();
        const Pick pick = v.pick;
        v.pick = Pick::None;
        if (pick == Pick::Copy) { openSaveAs(ctx, v); return; }
        files::Entry e;
        const bool there = memoryCard(ctx).stat(files::join(v.target, smem::BackupName), e) == files::Status::Ok;
        if (pick == Pick::BackupSave) {
            if (there) v.shell.confirm.open("Sostituire il backup esistente?", ConfirmBackupSave); else backupSave(ctx, v);
            return;
        }
        if (!there) { v.notice = "No Data"; return; }
        v.shell.confirm.open("Sostituire la memoria principale?", ConfirmBackupLoad);
        return;
    }
    if (v.shell.modalKey(ev, [&](int tag, bool yes) {
            if (!yes) return;
            v.shell.confirm.close();
            if (tag == ConfirmDelete) deleteChosen(ctx, v);
            else if (tag == ConfirmBackupSave) backupSave(ctx, v);
            else backupLoad(ctx, v);
        }, [](int) {}, [](int, int) {})) return;

    if (v.screen == Screen::Detail || v.screen == Screen::Preview) {
        const DataBrowser::Row* r = v.data.current();
        if (ev.is(Key::Up) || ev.is(Key::Down)) {              // 11-6: file precedente o successivo
            if (v.data.step(ev.is(Key::Up) ? -1 : 1)) { fillDetail(ctx, v); if (v.screen == Screen::Preview && v.image.empty()) v.screen = Screen::Detail; }
        } else if (v.screen == Screen::Detail && ev.is(Key::Right)) { if (r && isImage(*r) && !v.image.empty()) v.screen = Screen::Preview; }
        else if (v.screen == Screen::Preview && ev.is(Key::Left)) v.screen = Screen::Detail;
        else if (ev.is(Key::Exit) || ev.is(Key::Left)) { v.image = pict::Image{}; show(ctx, v, Screen::Storage); }
        return;
    }
    const bool shift = ctx.shift();
    if (shift && ev.is(Key::Exit)) { if (v.screen == Screen::Home) ctx.home(); else home(ctx, v); return; }
    const int a = v.shell.fkeys.key(ev, shift);
    if (a == FKeyBar::Handled) return;
    switch (v.screen) {
    case Screen::Home:
        switch (a) {
        case ActMain: v.data.open(ctx, DataBrowser::Source::Main); show(ctx, v, Screen::Main); return;
        case ActStorage:
            v.data.open(ctx, DataBrowser::Source::Storage);
            show(ctx, v, Screen::Storage);
            if (v.data.truncated()) v.notice = tr("La cartella ha piu' di 1000 file. Alcuni non si vedono.");
            return;
        case ActBackup: findBackup(ctx, v); show(ctx, v, Screen::Backup); return;
        case ActOpt:
            v.optimize = std::make_unique<smem::Optimize>(memoryCard(ctx));
            startWork(v, *v.optimize, tr("Ottimizzazione..."));
            return;
        default: break;
        }
        if (ev.is(Key::Exit)) ctx.home();
        return;
    case Screen::Backup:
        if (a == ActSave || a == ActLoad) {
            v.pick = a == ActSave ? Pick::BackupSave : Pick::BackupLoad;
            v.folders.open(ctx, a == ActSave ? "BACKUP SAVE" : "BACKUP LOAD", false);
            return;
        }
        if (ev.is(Key::Exit)) home(ctx, v);
        return;
    default: break;
    }
    // MAIN e STRGMEM
    const bool storage = v.screen == Screen::Storage;
    const DataBrowser::Row* r = v.data.current();
    switch (a) {
    case ActSelect: v.data.toggle(ctx); return;
    case ActCopy:
        if (!r) return;
        if (storage) { copyToMain(ctx, v); return; }
        checkBattery(ctx);
        v.copyItems = v.data.items(ctx.ws);
        v.pick = Pick::Copy;
        v.folders.open(ctx, "COPY", true);
        return;
    case ActSearch:
        v.dialog.setNameRule([](char c) { return c >= 0x20 && c < 0x7F; }, [](char c) { return c; }, 8);
        v.dialog.openSearch("SEARCH");
        v.asking = Name::Search;
        return;
    case ActMakeFolder: case ActRenameFolder:
        if (a == ActRenameFolder) {
            if (!r || !r->folder) return;
            if (smem::reservedFolder(r->key)) throw MathError("Invalid Name: questa cartella serve al firmware e non si rinomina");
        }
        v.shell.fkeys.set(&kStorage);
        v.dialog.setNameRule([](char c) { return smem::folderNameChar(c); }, [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; }, 8);
        v.dialog.setExisting({});
        v.dialog.openName(a == ActMakeFolder ? "MKEFLDR" : "RENFLDR", "");
        v.asking = a == ActMakeFolder ? Name::MakeFolder : Name::RenameFolder;
        return;
    case ActDelete: {
        if (!r) return;
        v.removing = v.data.paths();
        const std::size_t n = v.removing.size();
        v.shell.confirm.open(n > 1 ? trf("Eliminare le voci scelte (%s)?", std::to_string(n)) : trf("Eliminare %s?", v.data.selection().empty() ? r->name : v.removing[0].substr(v.removing[0].rfind('/') + 1)), ConfirmDelete);
        return;
    }
    default: break;
    }
    const bool open = ev.is(Key::Exe), detail = a == ActDetail || ev.is(Key::Right);
    if (open && v.data.enter(ctx)) {
        if (v.data.truncated()) v.notice = tr("La cartella ha piu' di 1000 file. Alcuni non si vedono.");
        return;
    }
    if (storage && r && !r->folder && (open || detail)) {
        if (open && r->kind == smem::FileKind::Package) {      // i pacchetti di Link si aprono li'
            ctx.linkPackage = r->key;
            ctx.linkRequest = Context::LinkRequest::Package;
            ctx.open(AppId::Link);
            return;
        }
        fillDetail(ctx, v);
        v.screen = Screen::Detail;
        v.shell.fkeys.set(&kNone);
        return;
    }
    if (ev.is(Key::Exit)) {
        if (v.shell.fkeys.inSubmenu()) { v.shell.fkeys.back(); return; }
        if (!v.data.up(ctx)) home(ctx, v);
        return;
    }
    (void)v.data.key(ev);
}

std::string MemoryApp::screenName() const {
    if (!v_) return "closed";
    if (v_->folders.active()) return "folders";
    static const char* const n[] = {"home", "main", "storage", "detail", "preview", "backup", "work"};
    return n[static_cast<std::size_t>(v_->screen)];
}
MemoryApp::Probe MemoryApp::probe(Context&) const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    if (v.folders.active()) { p.lines = v.folders.names(); p.selected = v.folders.selected(); p.header = smem::smemPath(v.folders.folder()); }
    else for (const auto& r : v.data.rows()) {
        const auto m = const_cast<View&>(v).data.selection().mark(r.key);
        p.lines.push_back(r.name);
        p.marks.push_back(m == smem::Selection::Mark::Full ? "full" : m == smem::Selection::Mark::Partial ? "part" : "");
    }
    if (!v.folders.active()) { p.selected = v.data.selected(); p.header = v.data.header(); }
    p.free = v.free; p.notice = v.notice; p.detail = v.detail;
    if (v.overwrite.active()) p.overwrite = v.overwrite.name();
    if (v.shell.confirm.active()) p.confirm = v.shell.confirm.text();
    return p;
}

void MemoryApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, v.free.empty() || (v.screen != Screen::Main && v.screen != Screen::Storage) ? "MEMORY" : v.free.c_str());
    const int top = ui::ContentTop + 1;
    switch (v.screen) {
    case Screen::Home: {
        drawModeHeader(c, "Memory Manager");
        const char* const lines[] = {"F1: Main Memory", "F2: Storage Memory", "F4: Backup", "F5: Optimization"};
        const char* const notes[] = {"dati, variabili, liste, grafici", "file della microSD (PICOCALC)", "copia di tutta la memoria principale", "salvataggi interrotti e file residui"};
        for (int i = 0; i < 4; ++i) {
            ui::text(c, 16, top + 34 + i * 44, lines[i], Ink);
            ui::text(c, 32, top + 52 + i * 44, trm(notes[i]), Muted, font::Face::Small);
        }
        break;
    }
    case Screen::Main: case Screen::Storage: v.data.draw(ctx, c, top, ui::ContentBottom - 2); break;
    case Screen::Detail: {
        drawModeHeader(c, "DETAIL");
        int y = top + 30;
        for (const auto& [l, t] : v.detail) { ui::text(c, 10, y, l.c_str(), Accent); ui::textFit(c, 110, y, t, ui::ScreenW - 118, Ink); y += 22; }
        const DataBrowser::Row* r = v.data.current();
        ui::text(c, 10, ui::ContentBottom - 18, r && isImage(*r) && !v.image.empty() ? tr("▶ anteprima   ▲▼ altri file   EXIT indietro") : tr("▲▼ altri file   EXIT indietro"), Muted, font::Face::Small);
        break;
    }
    case Screen::Preview: {
        const DataBrowser::Row* r = v.data.current();
        drawModeHeader(c, r ? r->name : "");
        const smem::Fit f = smem::previewFit(v.image.width, v.image.height, ui::ScreenW, ui::ContentBottom - top - 24);
        if (f.w > 0) {
            const int x0 = (ui::ScreenW - f.w) / 2, y0 = top + 22 + (ui::ContentBottom - top - 24 - f.h) / 2, w = v.image.width, h = v.image.height;
            (void)pict::forEachSpan(v.image, [&](int x, int y, int n, std::uint16_t color) {
                // Un tratto copre i pixel dell'anteprima che gli corrispondono (riduzione a campioni).
                const int ya = (y * f.h + h - 1) / h, yb = ((y + 1) * f.h + h - 1) / h, xa = (x * f.w + w - 1) / w, xb = ((x + n) * f.w + w - 1) / w;
                if (yb > ya && xb > xa) c.rect(x0 + xa, y0 + ya, xb - xa, yb - ya, color, true);
            });
        }
        break;
    }
    case Screen::Backup:
        drawModeHeader(c, "BACKUP");
        ui::text(c, 12, top + 40, trm(v.backupPath.empty() ? "Nessun backup nella memoria di archiviazione" : "Backup presente:"), Ink, font::Face::Small);
        if (!v.backupPath.empty()) ui::textFit(c, 12, top + 60, smem::smemPath(v.backupPath), ui::ScreenW - 24, Accent);
        ui::text(c, 12, top + 100, trm("F1 SAVE: tutta la memoria principale in un file"), Muted, font::Face::Small);
        ui::text(c, 12, top + 116, trm("F2 LOAD: la rimette com'era"), Muted, font::Face::Small);
        ui::text(c, 12, top + 140, trm("Password del Wi-Fi e token non sono nel backup"), Muted, font::Face::Small);
        break;
    case Screen::Work: drawProgress(c, v.workTitle, "", v.runner.percent()); break;
    }
    if (v.folders.active()) v.folders.draw(c); else v.shell.fkeys.draw(c, ctx.shift());
    v.dialog.draw(c);
    v.shell.drawModals(c);
    v.overwrite.draw(c);
    if (!v.notice.empty()) drawNotice(c, v.notice);
}
} // namespace fx::app
