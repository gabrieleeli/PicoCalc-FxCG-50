// LINK (v1.31.0, solo Pimoroni Pico Plus 2 W): il capitolo 13 della fx-CG50 e il menu EXAM.
// Con un PC sulla USB-C del modulo: disco USB con @MainMem (usb_disk.hpp), Link v2 e schermo
// dal vivo (link_session.hpp, tools/picocalc_link.py). Con un'altra PicoCalc: un cavo USB-C –
// USB-C tra i moduli; chi trasmette fa da host per la durata del trasferimento (Q18).
// I pacchetti .pclink della v1.17.0 si ricevono e si applicano ancora.
#include "apps.hpp"
#include "exam_mode.hpp"
#include "limits.hpp"
#include "link_session.hpp"
#include "memory_browser.hpp"
#include "plus_services.hpp"
#include "storage.hpp"
#include "typed_files.hpp"
#include "ui_language.hpp"
#include "usb_disk.hpp"
#include <algorithm>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
using lang::tr;
using lang::trf;
using lang::trm;
using Answer = mainmem::CopyPlan::Answer;
namespace {
enum Act : int { ActTransmit, ActReceive, ActUnlock, ActEnter, ActApp, ActExit, ActUsb, ActCC, ActConnect, ActWakeOn, ActWakeOff, ActMemory, ActBmp,
                 ActMain, ActStorage, ActSelectNew, ActCurrent, ActSelect, ActAll, ActSend, ActApply, ActYes };
const FKeyPage kExamPage{{{"UNLOCK", ActUnlock}, {"ENTER", ActEnter}, {"APP", ActApp}, {"EXIT", ActExit}, {}, {}}};
const FKeyMenu kExam{&kExamPage, 1, nullptr};
const FKeyPage kCablePage{{{"USB", ActUsb}, {"USB C-C", ActCC}, {"CONNECT", ActConnect}, {}, {}, {}}};
const FKeyMenu kCable{&kCablePage, 1, nullptr};
const FKeyPage kWakePage{{{"On", ActWakeOn}, {"Off", ActWakeOff}, {}, {}, {}, {}}};
const FKeyMenu kWake{&kWakePage, 1, nullptr};
const FKeyPage kCapturePage{{{"Memory", ActMemory}, {"BMP", ActBmp}, {}, {}, {}, {}}};
const FKeyMenu kCapture{&kCapturePage, 1, nullptr};
const FKeyPage kMainPage{{{"TRANSMIT", ActTransmit}, {"RECV", ActReceive}, {"EXAM", -1, &kExam}, {"CABLE", -1, &kCable}, {"WAKEUP", -1, &kWake}, {"CAPTURE", -1, &kCapture}}};
const FKeyMenu kMain{&kMainPage, 1, nullptr};
const FKeyPage kSourcePage{{{"MAIN", ActMain}, {"STRGMEM", ActStorage}, {}, {}, {}, {}}};
const FKeyMenu kSource{&kSourcePage, 1, nullptr};
const FKeyPage kHowPage{{{"SELECT", ActSelectNew}, {"CURRENT", ActCurrent}, {}, {}, {}, {}}};
const FKeyMenu kHow{&kHowPage, 1, nullptr};
const FKeyPage kListPage{{{"SELECT", ActSelect}, {"ALL", ActAll}, {}, {}, {}, {"TRANSMIT", ActSend}}};
const FKeyMenu kList{&kListPage, 1, nullptr};
const FKeyPage kContentsPage{{{"APPLY", ActApply}, {}, {}, {}, {}, {}}};
const FKeyMenu kContents{&kContentsPage, 1, nullptr};
const FKeyPage kNonePage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kNone{&kNonePage, 1, nullptr};
enum class Screen : std::uint8_t { Main, Source, How, List, Transfer, Contents, Guide, Disk };
constexpr int ConfirmSend = 1, ConfirmWorkspace = 2, ConfirmDeleteFile = 3, ConfirmUnlock = 4, ConfirmDiskClose = 5, ConfirmEraseAll = 6, ConfirmReadValid = 7;
constexpr std::uint32_t HostWaitMs = 8000;                    // l'altra PicoCalc si presenta sul cavo
enum class Disk : std::uint8_t { Off, Preparing, Connected, Updating };
} // namespace

struct LinkApp::View {
    ModeShell shell;
    Screen screen{Screen::Main};
    DataBrowser data[2];                                       // MAIN e STRGMEM: restano per CURRENT
    bool opened[2]{false, false};
    int source{0};
    OverwriteBox overwrite;
    // trasferimento
    std::unique_ptr<link::Transmit> transmit;
    std::unique_ptr<link::Responder> responder;
    std::unique_ptr<link::Sender> v1;                          // il PC ha uno strumento della v1
    step::Runner runner;
    std::vector<link::Outgoing> outgoing;                      // in attesa del cavo, o per il ripiego sulla v1
    link::Port* host{nullptr};
    std::uint32_t hostAt{0};
    std::size_t applied{0};
    std::string title, notice;
    // pacchetto .pclink
    std::vector<link::Entry> contents;
    std::string contentsFile;
    // EXAM
    int guide{0};                                              // 0 ENTER, 1 APP, 2 EXIT
    exam::Step step{exam::Step::Guide};
    // disco USB
    Disk disk{Disk::Off};
    int diskWait{0};                                           // giri: prima si disegna, poi si lavora
    bool clean{true};
    usbdisk::Changes changes;
    std::unique_ptr<usbdisk::Update> update;
};

LinkApp::LinkApp() = default;
LinkApp::~LinkApp() = default;

namespace {
using View = LinkApp::View;
void show(View& v, Screen s) {
    v.screen = s;
    static const FKeyMenu* const menus[] = {&kMain, &kSource, &kHow, &kList, &kNone, &kContents, &kNone, &kNone};
    v.shell.fkeys.set(menus[static_cast<std::size_t>(s)]);
}
void complete(View& v, const std::string& extra = {}) { v.notice = "Complete!" + (extra.empty() ? "" : " " + extra); }
void notInExam() { if (exam::active()) throw MathError("Examination: trasferimento non disponibile durante l'esame"); }
void settingsChanged(Context& ctx, View& v) { ctx.markDirty(); show(v, Screen::Main); }
link::Port& serial(Context& ctx) {
    ctx.services().stopScreenServer();
    link::Port* p = ctx.platform.serialPort();
    if (!p) throw MathError(link::errorText("USB Connect ERROR"));
    return *p;
}
void remember(Context& ctx, const std::string& name, std::size_t bytes, const std::string& error, bool sent) {
    link::State& st = ctx.ws.link;
    st.lastName = name.substr(0, 64); st.lastBytes = static_cast<std::uint32_t>(bytes); st.lastError = error.substr(0, 160);
    if (error.empty()) ++(sent ? st.sent : st.received);
    ctx.markDirty();
}

// ---------------------------------------------------------------- TRANSMIT
void runTransmit(Context& ctx, View& v, link::Port& port) {
    v.transmit = std::make_unique<link::Transmit>(port, [&ctx] { return ctx.now(); }, userFiles(ctx), v.outgoing, ctx.services().hello());
    v.runner.reset();
    v.runner.start(*v.transmit, step::Runner::Config{64, 25});
}
void startTransmit(Context& ctx, View& v, std::vector<link::Outgoing> items, std::string title) {
    v.outgoing = std::move(items);
    v.title = std::move(title);
    v.transmit.reset(); v.v1.reset(); v.responder.reset();
    v.runner.reset();
    if (link::cableRole(ctx.ws.link.cable, true) == link::Role::Host) {
        ctx.services().stopScreenServer();
        v.host = ctx.platform.hostStart();
        if (!v.host) throw MathError(link::errorText("USB Connect ERROR"));
        v.hostAt = ctx.now();
    } else {
        runTransmit(ctx, v, serial(ctx));
    }
    show(v, Screen::Transfer);
}
void endTransfer(Context& ctx, View& v) {
    v.transmit.reset(); v.responder.reset(); v.v1.reset();
    v.outgoing.clear();
    v.runner.reset();
    v.overwrite.close();
    v.shell.confirm.close();
    if (v.host) { v.host = nullptr; ctx.platform.hostStop(); }  // la porta torna quella verso il PC
    show(v, Screen::Main);
}
// Nessuna risposta alla v2: il PC potrebbe avere lo strumento della v1.17.0, che riceve un
// pacchetto. Le voci della memoria principale viaggiano in un file di memoria.
std::vector<std::uint8_t> legacyPackage(Context& ctx, const std::vector<link::Outgoing>& items) {
    std::vector<link::Entry> entries;
    mainmem::MemoryFile f;
    f.origin = mainmem::origin();
    std::size_t total = 0;
    for (const link::Outgoing& o : items) {
        total += o.size;
        if (total > link::MaxPackageBytes / 2) return {};
        if (o.kind == link::Outgoing::Kind::Item) f.items.push_back(o.item);
        else if (o.kind == link::Outgoing::Kind::File) {
            link::Entry e;
            e.path = o.path;
            if (!link::validPath(o.path) || files::readAll(memoryCard(ctx), o.path, e.data, link::MaxPackageBytes) != files::Status::Ok) return {};
            entries.push_back(std::move(e));
        }
    }
    if (!f.items.empty()) {
        link::Entry e;
        e.path = "PICOCALC/MEM/LINK.pcmem";
        e.data = files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(f));
        entries.push_back(std::move(e));
    }
    return entries.empty() || entries.size() > 256 ? std::vector<std::uint8_t>{} : link::encodePackage(entries);
}
void finishTransmit(Context& ctx, View& v) {
    if (v.v1) {
        const std::string e = v.v1->error();
        const std::size_t bytes = v.v1->total();
        const bool lost = e.rfind("Time Out", 0) == 0;
        endTransfer(ctx, v);
        remember(ctx, "TRANSMIT", bytes, e, true);
        if (!e.empty()) throw MathError(lost ? link::errorText("Transmit ERROR") : e == "Break" ? "Break: interrotto" : e);
        complete(v);
        return;
    }
    link::Transmit& t = *v.transmit;
    if (t.noPeer() && ctx.ws.link.cable == link::Cable::Usb && !v.outgoing.empty() && v.outgoing.front().kind != link::Outgoing::Kind::Unlock) {
        const auto package = legacyPackage(ctx, v.outgoing);
        if (!package.empty()) {
            v.transmit.reset();
            v.v1 = std::make_unique<link::Sender>(serial(ctx), [&ctx] { return ctx.now(); }, package, "TRANSMIT");
            v.runner.reset();
            v.runner.start(*v.v1, step::Runner::Config{64, 25});
            return;
        }
    }
    const std::string e = t.error();
    const std::size_t bytes = t.done(), skipped = t.skipped();
    const std::string name = v.outgoing.empty() ? std::string("TRANSMIT") : v.outgoing.front().name();
    endTransfer(ctx, v);
    remember(ctx, name, bytes, e, true);
    if (!e.empty()) throw MathError(e);
    complete(v, skipped ? trf("(%s voci saltate)", std::to_string(skipped)) : "");
}

// ---------------------------------------------------------------- RECV
void startReceive(Context& ctx, View& v) {
    link::Port& port = serial(ctx);
    link::Environment env;
    env.exam = exam::active();
    if (!env.exam) {
        env.ws = &ctx.ws;
        env.fs = userFiles(ctx);
        env.capacity = ctx.platform.storageCapacity();
        env.screen = [&ctx]() -> const std::uint16_t* { const gfx::Canvas* c = ctx.screen(); return c && c->width() == ui::ScreenW ? c->pixels() : nullptr; };
    }
    env.self = ctx.services().hello();
    v.transmit.reset(); v.v1.reset();
    v.applied = 0;
    v.responder = std::make_unique<link::Responder>(port, [&ctx] { return ctx.now(); }, std::move(env));
    v.runner.reset();
    v.runner.start(*v.responder, step::Runner::Config{64, 25});
    v.title = "RECV";
    show(v, Screen::Transfer);
}
void openPackage(Context& ctx, View& v, const std::string& path) {
    std::vector<std::uint8_t> raw, data;
    checkCard(files::readAll(memoryCard(ctx), path, raw, link::MaxPackageBytes + 16));
    checkCard(files::decodeTypedFile(files::FileType::Link, raw, data));
    if (!link::decodePackage(data.data(), data.size(), v.contents)) checkCard(files::Status::Corrupt);
    v.contentsFile = path.substr(path.rfind('/') + 1);
    show(v, Screen::Contents);
}
void finishReceive(Context& ctx, View& v) {
    link::Responder& r = *v.responder;
    if (r.unlocked()) {
        endTransfer(ctx, v);
        ctx.examReason = exam::ExitReason::Unlock;
        ctx.examRequest = Context::ExamRequest::Exit;
        return;
    }
    const std::string e = r.error();
    const std::size_t applied = r.applied(), skipped = r.skipped(), bytes = r.bytes();
    std::vector<std::uint8_t> package;
    std::string name = "RECV";
    if (r.package() && e.empty()) { package = std::move(r.package()->package()); name = r.package()->name(); }
    endTransfer(ctx, v);
    if (applied) ctx.ws.apply();
    if (!package.empty()) {
        // Pacchetto della v1: si conserva in LINK e si applica con APPLY, come dalla v1.17.0.
        std::vector<link::Entry> entries;
        if (!link::decodePackage(package.data(), package.size(), entries)) { remember(ctx, name, package.size(), "Data ERROR", false); throw MathError("Data ERROR: pacchetto non valido"); }
        std::string stem;
        for (char ch : name) if (std::isalnum(static_cast<unsigned char>(ch)) && stem.size() < 8) stem += static_cast<char>(std::toupper(static_cast<unsigned char>(ch)));
        if (stem.empty()) stem = "RECEIVED";
        remember(ctx, name, package.size(), "", false);
        files::TypedStore store(memoryCard(ctx));
        checkCard(store.save(files::FileType::Link, stem, package));
        openPackage(ctx, v, files::TypedStore::path(files::FileType::Link, stem));
        return;
    }
    remember(ctx, name, bytes, e, false);
    if (!e.empty()) throw MathError(e == "Break" ? "Break: interrotto" : e);                       // cio' che e' arrivato per intero resta (13-13)
    complete(v, skipped ? trf("(%s voci saltate)", std::to_string(skipped)) : applied ? "" : tr("(nessun dato)"));
}
void applyPackage(Context& ctx, View& v) {
    // Workspace del pacchetto: garanzia forte (record non valido = nulla cambia); Wi-Fi e token
    // restano quelli di qui (D-7).
    for (const link::Entry& e : v.contents)
        if (e.kind == link::Entry::Kind::Workspace && !mainmem::loadRecord(ctx.ws, e.data.data(), e.data.size())) throw MathError("Data ERROR: workspace del pacchetto non valido");
    std::size_t n = 0;
    bool library = false;
    for (const link::Entry& e : v.contents) {
        if (e.kind != link::Entry::Kind::File) continue;
        files::FileSystem& fs = memoryCard(ctx);
        checkCard(fs.makeDirs(e.path.substr(0, e.path.rfind('/'))));
        checkCard(files::writeAtomic(fs, e.path, e.data.data(), e.data.size()));
        library = library || e.path.rfind("PICOCALC/LIB/IMPORT/", 0) == 0;
        ++n;
    }
    ctx.ws.apply();
    ctx.markDirty();
    ctx.services().applySettings();
    show(v, Screen::Main);
    ctx.toast(trf("%s file scritti", std::to_string(n)) + (library ? tr(": libreria in LIB/IMPORT, installala da Program > LIB > LOCAL") : ""));
}

// ---------------------------------------------------------------- disco USB
void startDisk(Context& ctx, View& v) {
    ctx.services().stopScreenServer();
    if (!exam::active()) checkCard(memoryCard(ctx).status());
    v.disk = Disk::Preparing;
    v.diskWait = 2;
    show(v, Screen::Disk);
}
void closeDisk(View& v) { v.disk = Disk::Off; v.changes = {}; v.update.reset(); show(v, Screen::Main); }
void runUpdate(Context& ctx, View& v, Answer a = Answer::None) {
    using Step = mainmem::CopyPlan::Step;
    if (!v.update) v.update = std::make_unique<usbdisk::Update>(ctx.ws, v.changes, ctx.platform.storageCapacity());
    for (;;) {
        const Step s = v.update->next(a);
        a = Answer::None;
        if (s == Step::Ask) { v.overwrite.open(mainmem::itemName(v.update->current()->item)); return; }
        if (s == Step::Failed) {
            // 13-7: la memoria principale non cambia; i file restano in SAVE-F perche' non vadano persi.
            files::FileSystem& fs = memoryCard(ctx);
            (void)usbdisk::removeMainMem(fs);
            closeDisk(v);
            throw MathError("Memory ERROR: il contenuto di @MainMem non entra nella memoria principale");
        }
        if (s != Step::Done) continue;
        break;
    }
    const std::size_t changed = v.update->changed();
    if (changed) { v.update->commit(ctx.ws); ctx.ws.apply(); ctx.markDirty(); ctx.requestSave(); ctx.services().applySettings(); }
    files::FileSystem& fs = memoryCard(ctx);
    const auto moved = v.changes.moved;
    closeDisk(v);
    const files::Status st = usbdisk::applyMoves(fs, moved);
    (void)usbdisk::removeMainMem(fs);
    checkCard(st);
    complete(v);
}
void finishDisk(Context& ctx, View& v, bool clean) {
    ctx.platform.diskStop();
    if (exam::active()) {                                     // β-3: la fine del collegamento termina Examination
        closeDisk(v);
        ctx.examReason = exam::ExitReason::Computer;
        ctx.examRequest = Context::ExamRequest::Exit;
        return;
    }
    v.clean = clean;
    v.disk = Disk::Updating;
    v.diskWait = 2;
}
void readDisk(Context& ctx, View& v) {
    files::FileSystem& fs = memoryCard(ctx);
    const files::Status st = usbdisk::readChanges(fs, v.changes);
    if (st == files::Status::NotFound || st == files::Status::Corrupt) { (void)usbdisk::removeMainMem(fs); closeDisk(v); complete(v); return; }
    if (st != files::Status::Ok) {
        closeDisk(v);
        // Scheda formattata o illeggibile: la calcolatrice si usa lo stesso, il record e' nella flash (13-9).
        checkCard(st == files::Status::IoError ? files::Status::Unformatted : st);
    }
    if (!v.clean) {
        if (v.changes.empty() || v.changes.folderDeleted) { (void)usbdisk::removeMainMem(fs); closeDisk(v); throw MathError("USB Connect ERROR: collegamento finito senza espulsione, memoria principale non cambiata"); }
        v.changes.erased.clear();                             // «cancellato» e «non ancora scritto» non si distinguono
        v.shell.confirm.open("Collegamento finito senza espulsione. Leggere i file validi?", ConfirmReadValid);
        return;
    }
    if (v.changes.folderDeleted) { v.shell.confirm.open("@MainMem cancellata dal PC: azzerare la memoria principale?", ConfirmEraseAll); return; }
    runUpdate(ctx, v);
}

// ---------------------------------------------------------------- EXAM
const char* const kGuideTitles[] = {"EXAM: ENTER", "EXAM: APP", "EXAM: EXIT"};
const char* const kGuides[3][9] = {
    {"Durante l'esame la memoria principale e' vuota; la tua resta al sicuro e torna all'uscita.",
     "Restano: Input/Output, Frac Result, Angle, Complex Mode, Display, Q1Q3 Type e le lingue.",
     "Cornice colorata e icona lampeggiante (IB, UK, NL, TX) per tutto l'esame.",
     "ALPHA (Alt) e - : tempo trascorso.",
     "Non e' una garanzia per una commissione: chiedi prima se la PicoCalc e' ammessa.", nullptr},
    {"Non disponibili: eActivity, Memory, Program, Python, CAS, AI Chat, Conversion, Symbols; in Run-Matrix : e \xE2\x97\xA2.",
     "Non disponibili: file della microSD, librerie, rete, trasferimenti, nome utente, OS Update.",
     "IB: bloccati anche i vettori, Geometry, Picture Plot e 3D Graph.",
     "UK: bloccati anche Geometry e Picture Plot.",
     "NL: come IB; i risultati con radici o \xCF\x80 sono decimali (Input/Output M/M).",
     "Texas (US): come IB; niente grafici di disequazioni.", nullptr},
    {"Collega un PC, F1 USB Flash, poi chiudi il collegamento.",
     "Oppure, dopo 12 ore, riaccendi la calcolatrice dopo un riposo.",
     "Oppure con un'altra PicoCalc e un cavo USB-C - USB-C: qui RECV, sull'altra EXAM, UNLOCK.",
     "All'uscita torna la memoria principale di prima.", nullptr}};
void examKey(Context& ctx, View& v, const KeyEvent& ev) {
    if (v.guide != 0) { if (ev.is(Key::Exit) || ev.is(Key::Exe)) show(v, Screen::Main); return; }
    if (v.step == exam::Step::Guide && (ev.is(Key::F1) || ev.is(Key::F2) || ev.is(Key::F3) || ev.is(Key::F4))) {
        const auto type = static_cast<exam::Type>(ev.is(Key::F1) ? 0 : ev.is(Key::F2) ? 1 : ev.is(Key::F3) ? 2 : 3);
        // Dentro un esame si rientra solo nello stesso (β-3): per cambiare prima si esce.
        if (exam::active() && type != exam::type()) throw MathError("Examination: per un altro tipo di esame prima uscire da questo");
        ctx.examType = type;
        v.step = exam::Step::Confirm;
        return;
    }
    const exam::Press p = ev.is(Key::F1) ? exam::Press::F1 : ev.is(Key::F6) ? exam::Press::F6 : ev.isChar('2') ? exam::Press::Two : ev.is(Key::Exit) ? exam::Press::Exit : exam::Press::Other;
    v.step = exam::enterStep(v.step, p, ctx.examType);
    if (v.step == exam::Step::Cancelled) { v.step = exam::Step::Guide; show(v, Screen::Main); return; }
    if (v.step == exam::Step::Finished) ctx.examRequest = exam::active() ? Context::ExamRequest::Restart : Context::ExamRequest::Enter;
}
void openRequest(Context& ctx, View& v) {
    const auto request = ctx.linkRequest;
    ctx.linkRequest = Context::LinkRequest::None;
    switch (request) {
    case Context::LinkRequest::UsbFlash: startDisk(ctx, v); return;
    case Context::LinkRequest::Receive: startReceive(ctx, v); return;
    case Context::LinkRequest::Package: openPackage(ctx, v, ctx.linkPackage); return;
    default: return;
    }
}
} // namespace

void LinkApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    show(*v_, Screen::Main);
    openRequest(ctx, *v_);
}
void LinkApp::leave(Context& ctx) {
    if (!v_) return;
    if (v_->runner.running()) v_->runner.interrupt();         // uscendo durante un trasferimento: ABORT all'altro lato
    if (v_->host) ctx.platform.hostStop();
    if (v_->disk == Disk::Connected) ctx.platform.diskStop();
    v_.reset();
}
bool LinkApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    if (v.screen == Screen::Disk) {
        if (v.shell.confirm.active() || v.overwrite.active()) return false;
        switch (v.disk) {
        case Disk::Preparing:
            if (--v.diskWait > 0) return true;
            if (!exam::active()) {
                const files::Status st = usbdisk::exportMainMem(memoryCard(ctx), ctx.ws);
                if (st != files::Status::Ok) { closeDisk(v); checkCard(st); }
            }
            if (!ctx.platform.diskStart()) {
                if (!exam::active()) (void)usbdisk::removeMainMem(memoryCard(ctx));
                closeDisk(v);
                throw MathError(link::errorText("USB Connect ERROR"));
            }
            v.disk = Disk::Connected;
            return true;
        case Disk::Connected: {
            const Platform::DiskState s = ctx.platform.diskState();
            if (s == Platform::DiskState::Ejected) { finishDisk(ctx, v, true); return true; }
            if (s == Platform::DiskState::Unplugged || s == Platform::DiskState::Off) { finishDisk(ctx, v, false); return true; }
            return true;
        }
        case Disk::Updating:
            if (--v.diskWait > 0) return true;
            if (v.diskWait == 0) readDisk(ctx, v);
            return true;
        case Disk::Off: return false;
        }
        return false;
    }
    if (v.screen != Screen::Transfer) return false;
    if (v.host && !v.transmit) {                              // il cavo c'e'? l'altra PicoCalc si presenta
        if (v.host->connected()) { runTransmit(ctx, v, *v.host); return true; }
        if (ctx.now() - v.hostAt >= HostWaitMs) { endTransfer(ctx, v); throw MathError("USB Connect ERROR: nessuna PicoCalc sul cavo USB-C; sull'altra aprire RECV"); }
        return true;
    }
    if (v.runner.running()) v.runner.tick([&ctx] { return ctx.now(); });
    if (v.responder) {
        const link::Responder& r = *v.responder;
        if (r.applied() != v.applied) { v.applied = r.applied(); if (r.changedWorkspace()) { ctx.ws.apply(); ctx.markDirty(); } }
        if (r.question() == link::Responder::Question::Overwrite && !v.overwrite.active()) v.overwrite.open(r.subject().rfind("PICOCALC/", 0) == 0 ? smem::displayName(r.subject().substr(r.subject().rfind('/') + 1)) : r.subject());
        if (r.question() == link::Responder::Question::Delete && !v.shell.confirm.active()) v.shell.confirm.open(trf("Il computer vuole eliminare %s: consentire?", smem::displayName(r.subject().substr(r.subject().rfind('/') + 1))), ConfirmDeleteFile);
    }
    if (!v.runner.running()) { if (v.responder) finishReceive(ctx, v); else finishTransmit(ctx, v); }
    return true;
}

void LinkApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (!v.notice.empty()) {
        if (ev.is(Key::Exit) || ev.is(Key::Exe) || ev.is(Key::AC)) v.notice.clear();
        return;
    }
    if (v.overwrite.active()) {
        const Answer a = v.overwrite.key(ev);
        if (a == Answer::None) return;
        if (v.responder) v.responder->answer(a);
        else if (v.update) runUpdate(ctx, v, a);
        return;
    }
    if (v.shell.confirm.active()) {
        const int tag = v.shell.confirm.tag(), r = v.shell.confirm.key(ev);
        if (tag == ConfirmDeleteFile && ev.is(Key::AC)) { v.shell.confirm.close(); v.runner.interrupt(); return; }
        if (r < 0) return;
        v.shell.confirm.close();
        const bool yes = r == 1;
        switch (tag) {
        case ConfirmSend: {
            if (!yes) return;                                 // F6: di nuovo alla scelta (13-12)
            std::vector<link::Outgoing> items;
            DataBrowser& d = v.data[v.source];
            if (d.source() == DataBrowser::Source::Main) { for (const mainmem::Item& i : d.items(ctx.ws)) items.push_back(link::outgoing(mainmem::pack(ctx.ws, i))); }
            else checkCard(link::outgoingTree(memoryCard(ctx), d.paths(), items));
            if (items.empty()) throw MathError("No Data: niente da inviare");
            startTransmit(ctx, v, std::move(items), "TRANSMIT");
            return;
        }
        case ConfirmUnlock: {
            if (!yes) return;
            link::Outgoing o;
            o.kind = link::Outgoing::Kind::Unlock;
            startTransmit(ctx, v, {o}, "UNLOCK");
            return;
        }
        case ConfirmWorkspace: if (yes) applyPackage(ctx, v); return;
        case ConfirmDeleteFile: if (v.responder) v.responder->answer(yes ? Answer::Yes : Answer::No); return;
        case ConfirmDiskClose: if (yes) finishDisk(ctx, v, false); return;
        case ConfirmEraseAll: case ConfirmReadValid:
            if (yes) runUpdate(ctx, v);
            else { (void)usbdisk::removeMainMem(memoryCard(ctx)); closeDisk(v); }
            return;
        default: return;
        }
    }
    if (v.screen == Screen::Transfer) {
        if (!ev.is(Key::AC) && !(ev.is(Key::Exit) && v.responder && !v.responder->started())) return;
        const bool waiting = v.responder && !v.responder->started();
        v.runner.interrupt();
        if (waiting || !(v.transmit || v.responder || v.v1)) { endTransfer(ctx, v); return; }   // non era cominciato niente
        (void)tick(ctx);
        return;
    }
    if (v.screen == Screen::Disk) {                           // schermata fissa finche' il PC e' collegato (13-4)
        if (v.disk == Disk::Connected && (ev.is(Key::AC) || ev.is(Key::Exit))) v.shell.confirm.open("Chiudere il collegamento? Prima si espelle il disco dal PC", ConfirmDiskClose);
        return;
    }
    if (v.screen == Screen::Guide) { examKey(ctx, v, ev); return; }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a == FKeyBar::Handled) return;
    link::State& st = ctx.ws.link;
    const bool exit = ev.is(Key::Exit);
    switch (v.screen) {
    case Screen::Main:
        switch (a) {
        case ActTransmit: notInExam(); show(v, Screen::Source); return;
        case ActReceive: startReceive(ctx, v); return;
        case ActUsb: st.cable = link::Cable::Usb; settingsChanged(ctx, v); return;
        case ActCC: st.cable = link::Cable::CC; settingsChanged(ctx, v); return;
        case ActConnect: show(v, Screen::Main); ctx.services().openConnectionDialog(); return;
        case ActWakeOn: st.wakeup = true; settingsChanged(ctx, v); return;
        case ActWakeOff: st.wakeup = false; settingsChanged(ctx, v); return;
        case ActMemory: st.capture = link::Capture::Memory; settingsChanged(ctx, v); return;
        case ActBmp: st.capture = link::Capture::Bmp; settingsChanged(ctx, v); return;
        case ActUnlock:
            notInExam();
            v.shell.confirm.open("Terminare Examination sull'altra PicoCalc?", ConfirmUnlock);
            return;
        case ActEnter: case ActApp: case ActExit: v.guide = a - ActEnter; v.step = exam::Step::Guide; show(v, Screen::Guide); return;
        default: break;
        }
        if (exit) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else ctx.home(); }
        return;
    case Screen::Source:
        if (a == ActMain || a == ActStorage) { v.source = a == ActMain ? 0 : 1; show(v, Screen::How); return; }
        if (exit) show(v, Screen::Main);
        return;
    case Screen::How:
        if (a == ActSelectNew || a == ActCurrent) {
            DataBrowser& d = v.data[v.source];
            if (a == ActSelectNew || !v.opened[v.source]) d.open(ctx, v.source == 0 ? DataBrowser::Source::Main : DataBrowser::Source::Storage);   // V4: CURRENT senza una scelta
            else d.reload(ctx);
            v.opened[v.source] = true;
            show(v, Screen::List);
            return;
        }
        if (exit) show(v, Screen::Source);
        return;
    case Screen::List: {
        DataBrowser& d = v.data[v.source];
        if (a == ActSelect) { d.toggle(ctx); return; }
        if (a == ActAll) { d.selectAll(ctx); return; }
        if (a == ActSend) { if (d.current()) v.shell.confirm.open("Inviare i dati scelti?", ConfirmSend); return; }
        if (ev.is(Key::Exe) && d.enter(ctx)) return;
        if (exit) { if (ctx.shift() || !d.up(ctx)) show(v, Screen::How); return; }
        (void)d.key(ev);
        return;
    }
    case Screen::Contents:
        if (a == ActApply || ev.is(Key::Exe)) {
            const bool workspace = std::any_of(v.contents.begin(), v.contents.end(), [](const link::Entry& e) { return e.kind == link::Entry::Kind::Workspace; });
            if (workspace) { v.shell.confirm.open("Sostituire tutti i dati con il workspace ricevuto?", ConfirmWorkspace); return; }
            applyPackage(ctx, v);
            return;
        }
        if (exit) show(v, Screen::Main);
        return;
    default: return;
    }
}

std::string LinkApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"main", "source", "how", "list", "transfer", "contents", "guide", "disk"};
    if (v_->screen == Screen::Disk) return v_->disk == Disk::Preparing ? "disk-preparing" : v_->disk == Disk::Connected ? "disk" : "disk-updating";
    return n[static_cast<std::size_t>(v_->screen)];
}
LinkApp::Probe LinkApp::probe(Context&) const {
    Probe p;
    if (!v_) return p;
    View& v = *v_;
    if (v.screen == Screen::List) {
        DataBrowser& d = v.data[v.source];
        for (const auto& r : d.rows()) {
            const auto m = d.selection().mark(r.key);
            p.lines.push_back(r.name);
            p.marks.push_back(m == smem::Selection::Mark::Full ? "full" : m == smem::Selection::Mark::Partial ? "part" : "");
        }
        p.selected = d.selected();
        p.header = d.header();
    } else if (v.screen == Screen::Guide) {
        p.header = kGuideTitles[v.guide];
        p.current = std::to_string(static_cast<int>(v.step));
    }
    p.notice = v.notice;
    if (v.shell.confirm.active()) p.confirm = v.shell.confirm.text();
    if (v.overwrite.active()) p.overwrite = v.overwrite.name();
    if (v.transmit) p.current = v.transmit->current();
    if (v.responder) p.current = v.responder->current();
    return p;
}

void LinkApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "LINK");
    const int top = ui::ContentTop + 1;
    const link::State& st = ctx.ws.link;
    switch (v.screen) {
    case Screen::Main: case Screen::Source: case Screen::How: {
        drawModeHeader(c, "Communication");
        if (v.screen == Screen::Main) {
            const std::pair<const char*, const char*> rows[] = {{"Cable Type", st.cable == link::Cable::Usb ? "USB" : "USB C-C"}, {"Wakeup", st.wakeup ? "On" : "Off"},
                                                                {"Capture", st.capture == link::Capture::Memory ? "Memory" : "BMP"}};
            for (int i = 0; i < 3; ++i) { ui::text(c, 20, top + 36 + i * 24, rows[i].first, Ink); ui::text(c, 130, top + 36 + i * 24, (std::string(": ") + rows[i].second).c_str(), Accent); }
            ui::text(c, 20, top + 116, trm(st.cable == link::Cable::Usb ? "Cavo dal PC alla USB-C del modulo Pimoroni" : "Cavo USB-C - USB-C tra i moduli di due PicoCalc"), Muted, font::Face::Small);
            char line[96];
            std::snprintf(line, sizeof line, "%s: %u   %s: %u", trm("Inviati"), static_cast<unsigned>(st.sent), trm("Ricevuti"), static_cast<unsigned>(st.received));
            ui::text(c, 20, top + 150, line, Ink, font::Face::Small);
            if (!st.lastName.empty()) ui::textFit(c, 20, top + 166, std::string(trm("Ultimo")) + ": " + smem::displayName(st.lastName) + "  " + smem::freeText(st.lastBytes), ui::ScreenW - 30, Muted, font::Face::Small);
            if (!st.lastError.empty()) ui::textFit(c, 20, top + 182, tr(st.lastError.c_str()), ui::ScreenW - 30, Error, font::Face::Small);
            ui::text(c, 20, top + 210, "PC: tools/picocalc_link.py", Muted, font::Face::Small);
        } else {
            ui::text(c, 20, top + 40, v.screen == Screen::Source ? "Select Memory" : "Select Trans Type", Ink);
            if (v.screen == Screen::Source) { ui::text(c, 30, top + 66, "F1: Main Memory", Ink); ui::text(c, 30, top + 90, "F2: Storage Memory", Ink); }
            else { ui::text(c, 30, top + 66, "F1: Select", Ink); ui::text(c, 30, top + 90, "F2: Current", Ink); }
        }
        break;
    }
    case Screen::List: v.data[v.source].draw(ctx, c, top, ui::ContentBottom - 2); break;
    case Screen::Transfer: {
        drawModeHeader(c, v.title);
        if (v.host && !v.transmit) { ui::textCenter(c, ui::ScreenW / 2, 110, tr("Cerco l'altra PicoCalc sul cavo..."), Ink); ui::textCenter(c, ui::ScreenW / 2, 200, tr("AC: interrompe"), Muted, font::Face::Small); break; }
        if (v.responder && !v.responder->started()) {
            ui::textCenter(c, ui::ScreenW / 2, 100, "Receiving...", Ink);
            ui::textCenter(c, ui::ScreenW / 2, 126, tr("In attesa dell'altro lato"), Muted, font::Face::Small);
            ui::textCenter(c, ui::ScreenW / 2, 200, tr("AC: interrompe"), Muted, font::Face::Small);
            break;
        }
        std::string what = v.transmit ? v.transmit->current() : v.responder ? v.responder->current() : std::string();
        what = smem::displayName(what.substr(what.rfind('/') + 1));
        if (v.transmit) what = std::to_string(std::min(v.transmit->index() + 1, v.transmit->count())) + "/" + std::to_string(v.transmit->count()) + "  " + what;
        drawProgress(c, v.responder ? "Receiving..." : "Transmitting...", what, v.runner.percent());
        break;
    }
    case Screen::Contents: {
        drawModeHeader(c, v.contentsFile + ": APPLY");
        int y = top + 22;
        for (const link::Entry& e : v.contents) {
            ui::textFit(c, 6, y, (e.kind == link::Entry::Kind::Workspace ? std::string("Workspace") : e.path) + "  " + std::to_string(e.data.size()) + " B", ui::ScreenW - 12, Ink, font::Face::Small);
            y += 16;
            if (y > ui::ContentBottom - 16) break;
        }
        break;
    }
    case Screen::Guide: {
        drawModeHeader(c, kGuideTitles[v.guide]);
        int y = top + 26;
        for (const char* const* l = kGuides[v.guide]; *l; ++l) {
            std::string lines[4];
            const std::size_t n = ui::wrapText(tr(*l), 48, lines, 4);
            for (std::size_t i = 0; i < n; ++i, y += 14) ui::text(c, 8, y, lines[i].c_str(), Ink, font::Face::Small);
            y += 6;
        }
        break;
    }
    case Screen::Disk:
        drawModeHeader(c, "USB Flash");
        if (v.disk == Disk::Preparing) ui::textCenter(c, ui::ScreenW / 2, 130, "Preparing USB", Ink);
        else if (v.disk == Disk::Updating) ui::textCenter(c, ui::ScreenW / 2, 130, "Updating Main Memory", Ink);
        else {
            c.rect(70, 70, 60, 44, Ink, false); c.rect(60, 116, 80, 6, Ink, true);
            c.rect(190, 62, 44, 66, Accent, false); c.rect(196, 68, 32, 22, Accent, true);
            c.hLine(140, 96, 50, Accent); c.hLine(140, 97, 50, Accent);
            ui::textCenter(c, ui::ScreenW / 2, 150, "USB", Accent);
            ui::textCenter(c, ui::ScreenW / 2, 176, tr("La microSD e' un disco del computer"), Ink, font::Face::Small);
            ui::textCenter(c, ui::ScreenW / 2, 194, tr("Per finire: espelli il disco dal computer"), Ink, font::Face::Small);
        }
        break;
    }
    if (v.screen == Screen::Guide && v.guide == 0 && v.step == exam::Step::Guide) {
        const char* k[6] = {"IB", "UK", "NL", "Texas", nullptr, nullptr};
        ui::softKeys(c, k);
    } else v.shell.fkeys.draw(c, ctx.shift());
    if (v.screen == Screen::Guide && v.guide == 0) {
        if (v.step == exam::Step::Confirm) { ConfirmBox box; box.open(trf("Iniziare Examination per %s?", exam::typeName(ctx.examType))); box.draw(c); }
        if (v.step == exam::Step::Message) drawNotice(c, tr("Tutte le funzioni bloccate restano tali fino all'uscita. Premi il tasto 2 per continuare."));
        if (v.step == exam::Step::Attention) { ConfirmBox box; box.open(trf("Per un esame IB vale solo il tipo IB. Continuare con %s?", exam::typeName(ctx.examType))); box.draw(c); }
        if (v.step == exam::Step::Started) drawNotice(c, tr("Examination comincia alla chiusura di questa finestra."));
    }
    v.shell.drawModals(c);
    v.overwrite.draw(c);
    if (!v.notice.empty()) drawNotice(c, v.notice);
}
} // namespace fx::app
