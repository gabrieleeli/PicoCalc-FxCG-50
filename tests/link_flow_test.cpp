// v1.31.0 (solo Pimoroni Pico Plus 2 W): Link ed Examination con i tasti veri del firmware
// simulato, un caso per ogni voce «I» di LNK-01…LNK-68 in docs/reports/ANALISI_FONTI_v1.31.0.md.
// L'altra calcolatrice (o il PC) e' lo stesso nucleo di Link v2 su una porta in memoria.
#include "app_rig.hpp"
#include "graph_commands.hpp"
#include "link_session.hpp"
#include "memsys_fixture.hpp"
#include "pict.hpp"
#include "plus_services.hpp"
#include "storage_browser.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include "usb_disk.hpp"
#include <algorithm>

using namespace fx;
using namespace fx::app;
using files::Status;
using mainmem::Kind;
using testrig::Rig;
namespace pk = fx::pckey;

namespace {
constexpr std::uint8_t EXE = pk::Enter, EXIT = pk::Esc, SHIFT = pk::F7, AC = pk::Break, OPTN = pk::F8;
files::RamFileSystem& card() { return static_cast<files::RamFileSystem&>(board::host::ramCard()); }
LinkApp* app(Rig& r) { return r.active<LinkApp>(); }
LinkApp::Probe P(Rig& r) { auto* a = app(r); return a ? a->probe(r.fw.apps().context()) : LinkApp::Probe{}; }
std::string scr(Rig& r) { auto* a = app(r); return a ? a->screenName() : std::string("altra modalita'"); }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }
std::string error(Rig& r) { const std::string t = r.error() ? r.errorTitle() + ": " + r.errorDetail() : ""; r.closeError(); return t; }
board::host::PlusHardware& hw() { return board::host::hardware(); }
PlusServices& services(Rig& r) { return r.fw.apps().services(); }
Context& ctx(Rig& r) { return r.fw.apps().context(); }
std::uint16_t pixel(int x, int y) { return board::graphics().pixels()[y * 320 + x]; }
void loop(Rig& r, std::uint32_t ms = 5) { board::host::advance(ms); if (r.fw.step()) { r.fw.draw(board::graphics()); board::present(); } }
void wait(Rig& r, std::uint32_t ms, std::uint32_t step = 1000) { for (std::uint32_t t = 0; t < ms; t += step) loop(r, step); }

// L'altro lato: orologio comune con il firmware.
struct Other {
    link::LoopPort dev, far;
    Workspace ws;
    files::RamFileSystem fs{8 * 1024 * 1024};
    std::unique_ptr<link::Transmit> tx;
    std::unique_ptr<link::Responder> rx;
    mainmem::CopyPlan::Answer user{mainmem::CopyPlan::Answer::Yes};
    Other() { link::connect(dev, far); board::host::setSerialPort(&dev); }
    ~Other() { board::host::setSerialPort(nullptr); hw().hostPort = nullptr; }
    link::Clock clock() { return [] { return board::millis(); }; }
    void receive() { link::Environment e; e.ws = &ws; e.fs = &fs; e.self.board = "ALTRA"; rx = std::make_unique<link::Responder>(far, clock(), e); }
    void send(std::vector<link::Outgoing> items) { tx = std::make_unique<link::Transmit>(far, clock(), &fs, std::move(items), link::Hello{}); }
    void step() {
        step::Budget a(16, 0, nullptr), b(16, 0, nullptr);
        if (tx && tx->status() == link::Status::Running) (void)tx->step(a);
        if (rx && rx->status() == link::Status::Running) { (void)rx->step(b); if (rx->question() != link::Responder::Question::None) rx->answer(user); }
    }
};
void run(Rig& r, Other& o, const std::function<bool()>& stop, int max = 20000) { for (int i = 0; i < max && !stop(); ++i) { loop(r); o.step(); } }
void transfer(Rig& r, Other& o) { run(r, o, [&] { return scr(r) != "transfer" || !P(r).overwrite.empty() || !P(r).confirm.empty(); }); for (int i = 0; i < 5; ++i) o.step(); }
std::vector<link::Outgoing> items(const Workspace& w, const std::vector<mainmem::Item>& list) { std::vector<link::Outgoing> o; for (const auto& i : list) o.push_back(link::outgoing(mainmem::pack(w, i))); return o; }

void wipe() {
    std::vector<files::Entry> list;
    std::vector<std::string> old;
    if (card().list("PICOCALC", list) == Status::Ok) for (const auto& e : list) old.push_back("PICOCALC/" + e.name);
    smem::RemoveTree t(card(), old);
    step::Budget b;
    (void)t.step(b);
}
void fresh(Rig& r, bool open = true) {
    if (exam::active()) { ctx(r).examRequest = Context::ExamRequest::Exit; r.settle(); }
    r.closeError();
    hw() = {};
    board::host::setSerialPort(nullptr);
    card().setPresent(true); card().setCapacity(16u * 1024u * 1024u);
    services(r).stopScreenServer();
    r.home(); r.home();
    wipe();
    const auto probe = r.ws().pixelProbe;
    r.ws() = std::move(*fixture::filled());
    link::reset(r.ws().link);
    r.ws().pixelProbe = probe;
    r.ws().apply();
    services(r).start();
    loop(r, 6000);
    if (open) { r.type("e"); r.settle(); CHECK(scr(r) == "main"); }
}
bool go(Rig& r, const std::string& name) {
    const auto p = P(r);
    const auto it = std::find(p.lines.begin(), p.lines.end(), name);
    if (it == p.lines.end()) return false;
    for (int d = static_cast<int>(it - p.lines.begin()) - p.selected; d != 0; d += d > 0 ? -1 : 1) r.key(d > 0 ? pk::Down : pk::Up);
    return true;
}
void put(const std::string& path, const Workspace& w, const std::vector<mainmem::Item>& i) {
    const auto raw = files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(mainmem::makeFile(w, i)));
    fixture::put(card(), path, std::string(raw.begin(), raw.end()));
}

// ---------------------------------------------------------------- impostazioni
void home(Rig& r) {
    fresh(r);
    r.key(pk::F1); CHECK(scr(r) == "source"); r.key(EXIT); CHECK(scr(r) == "main");
    for (std::uint8_t k : {pk::F3, pk::F4, pk::F5, pk::F6}) { r.key(k); CHECK(scr(r) == "main" && !r.error()); r.key(EXIT); CHECK(scr(r) == "main"); }   // sottomenu
    r.key(EXIT);
    CHECK(r.fw.apps().activeId() == AppId::MainMenu);
}
void packets(Rig& r) {
    fresh(r, false);
    std::vector<link::Entry> e(2);
    e[0].kind = link::Entry::Kind::Workspace; e[1].path = "PICOCALC/EACT/A.pceact"; e[1].data = {1, 2, 3};
    const auto src = std::make_unique<Workspace>();
    src->strings[7] = "dal pacchetto"; src->settings.wifiPassword = "di un altro";
    e[0].data = serializeWorkspace(*src);
    files::TypedStore store(card());
    CHECK(store.save(files::FileType::Link, "VECCHIO", link::encodePackage(e)) == Status::Ok);
    r.type("f"); r.key(pk::F2); r.key(EXE); r.key(EXE);           // MEMORY > STRGMEM > LINK > VECCHIO.pclink
    CHECK(scr(r) == "contents");
    r.key(pk::F1); CHECK(!P(r).confirm.empty()); r.key(pk::F1);
    CHECK(r.ws().strings[7] == "dal pacchetto" && card().exists("PICOCALC/EACT/A.pceact") && r.ws().settings.wifiPassword == "segretissima" && scr(r) == "main");
}
void cable(Rig& r) {
    fresh(r);
    CHECK(r.ws().link.cable == link::Cable::Usb);
    r.key(pk::F4); r.key(pk::F2);
    CHECK(r.ws().link.cable == link::Cable::CC && scr(r) == "main");
    r.key(pk::F4); r.key(pk::F1); CHECK(r.ws().link.cable == link::Cable::Usb);
    r.key(pk::F4); r.key(pk::F3); CHECK(services(r).window() == PlusServices::Window::Connection);   // la finestra anche con il cavo gia' collegato
    r.key(EXIT);
}
void wakeup(Rig& r) {
    fresh(r);
    r.key(pk::F5); r.key(pk::F2); CHECK(!r.ws().link.wakeup && scr(r) == "main");
    r.key(pk::F5); r.key(pk::F1); CHECK(r.ws().link.wakeup && scr(r) == "main");
}
void sleep(Rig& r) { wait(r, 601'000); CHECK(services(r).resting()); }
void wakeupReceive(Rig& r) {
    fresh(r, false);
    Other o;
    r.ws().link.cable = link::Cable::CC;
    sleep(r);
    hw().usbConfigured = true;                                    // l'altra PicoCalc comincia a inviare
    o.send(items(*fixture::filled(), {{Kind::String, 19}}));
    r.ws().strings[19].clear();
    loop(r);
    CHECK(!services(r).resting() && scr(r) == "transfer");
    transfer(r, o);
    CHECK(P(r).notice == "Complete!" && r.ws().strings[19] == "CIAO");
    r.key(EXIT);
    // Con un PC la finestra; con Wakeup Off niente.
    fresh(r, false);
    sleep(r); hw().usbConfigured = true; loop(r);
    CHECK(!services(r).resting() && services(r).window() == PlusServices::Window::Connection);
    r.key(EXIT);
    fresh(r, false);
    r.ws().link.wakeup = false;
    sleep(r); hw().usbConfigured = true; loop(r);
    CHECK(services(r).resting());
    r.type(" ");
}
// ---------------------------------------------------------------- CAPTURE
void shift7(Rig& r) { r.key(SHIFT); r.type("7"); }
void captureFormat(Rig& r) {
    fresh(r);
    r.key(pk::F6); r.key(pk::F2); CHECK(r.ws().link.capture == link::Capture::Bmp && scr(r) == "main");
    shift7(r); r.enter("3");
    CHECK(card().exists("PICOCALC/CAPT/CAPT03.bmp"));
    r.home(); r.type("1"); shift7(r); r.key(EXE);                 // anche la finestra di Run-Matrix (Capture 1)
    CHECK(card().exists("PICOCALC/CAPT/CAPT01.bmp") && !r.error());
    r.home(); r.type("e"); r.key(pk::F6); r.key(pk::F1); CHECK(r.ws().link.capture == link::Capture::Memory);
}
void captureEverywhere(Rig& r) {
    fresh(r, false);
    int n = 0;
    for (AppId id : {AppId::MainMenu, AppId::Statistics, AppId::Equation, AppId::Graph, AppId::Table, AppId::Conversion, AppId::System, AppId::Memory, AppId::Financial}) {
        r.fw.apps().open(id); r.settle(); r.closeError();
        r.fw.draw(board::graphics());
        const std::vector<std::uint16_t> before(board::graphics().pixels(), board::graphics().pixels() + 320 * 320);
        shift7(r);
        CHECK(services(r).window() == PlusServices::Window::Capture);
        r.enter(std::to_string(++n));
        char name[40];
        std::snprintf(name, sizeof name, "PICOCALC/CAPT/CAPT%02d.pcpict", n);
        const std::string raw = fixture::get(card(), name);
        pict::Image img;
        CHECK(pict::parse(reinterpret_cast<const std::uint8_t*>(raw.data()), raw.size(), img).empty() && img.width == 320 && img.height == 320);
        std::vector<std::uint16_t> px(320 * 320);
        (void)pict::forEachSpan(img, [&](int x, int y, int len, std::uint16_t c) { std::fill_n(px.begin() + y * 320 + x, len, c); });
        // SHIFT cambia solo la barra di stato (il segno S) e i tasti funzione.
        const bool body = std::equal(px.begin() + 320 * ui::StatusH, px.begin() + 320 * ui::ContentBottom, before.begin() + 320 * ui::StatusH);
        ::testutil::report(body, "cattura uguale alla schermata", appInfo(id).name, 0);
    }
    r.home();
    shift7(r); r.key(EXIT); CHECK(services(r).window() == PlusServices::Window::None);
    shift7(r); r.enter("21"); CHECK(starts(error(r), "Argument ERROR")); r.key(EXIT);
    card().setPresent(false); shift7(r); r.enter("5"); CHECK(starts(error(r), "Storage ERROR")); card().setPresent(true);
}
void captureRecall(Rig& r) {
    fresh(r, false);
    r.type("f"); r.settle();
    shift7(r); r.enter("4");
    r.home(); r.type("1");
    r.type("RclCapt 4"); r.key(EXE); r.settle();
    CHECK(!r.error() && r.fw.apps().activeId() == AppId::Graph);   // la cattura di MEMORY richiamata da Run-Matrix
    r.key(EXIT); r.home();
}
// ---------------------------------------------------------------- TRANSMIT
void transmitMenu(Rig& r) {
    fresh(r);
    r.key(pk::F1); r.key(pk::F1); CHECK(scr(r) == "how"); r.key(pk::F1);
    CHECK(scr(r) == "list" && P(r).header == "Memoria principale" && P(r).lines.size() > 20);
    r.key(EXIT); CHECK(scr(r) == "how"); r.key(EXIT); CHECK(scr(r) == "source");
    fixture::put(card(), "PICOCALC/A.txt", "x");
    r.key(pk::F2); r.key(pk::F1); CHECK(scr(r) == "list" && P(r).header == "SMEM\\" && P(r).lines == std::vector<std::string>{"A.txt"});
}
void transmitCurrent(Rig& r) {
    fresh(r);
    r.key(pk::F1); r.key(pk::F1); r.key(pk::F1);
    CHECK(go(r, "STRING")); r.key(pk::F1);
    r.key(EXIT); r.key(pk::F2);                                   // CURRENT: la scelta di prima
    auto marked = [&] { const auto p = P(r); return std::count(p.marks.begin(), p.marks.end(), "full"); };
    CHECK(scr(r) == "list" && marked() == 1);
    r.key(EXIT); r.key(pk::F1); CHECK(marked() == 0);             // SELECT ricomincia
    r.key(pk::F1);
    r.home(); r.type("e"); r.key(pk::F1); r.key(pk::F1); r.key(pk::F2);
    CHECK(scr(r) == "list" && marked() == 0);                     // cambiando modalita' si dimentica
}
void transmitSelect(Rig& r) {
    fresh(r);
    r.key(pk::F1); r.key(pk::F1); r.key(pk::F1);
    r.key(pk::F1); CHECK(P(r).marks[0] == "full"); r.key(pk::F1); CHECK(P(r).marks[0].empty());
    r.key(pk::F2);
    for (const auto& m : P(r).marks) CHECK(m == "full");
}
// Da Link principale: TRANSMIT > MAIN > SELECT, sceglie i nomi, F6.
void choose(Rig& r, const std::vector<std::string>& names, bool storage = false) {
    r.key(pk::F1); r.key(storage ? pk::F2 : pk::F1); r.key(pk::F1);
    for (const auto& n : names) { CHECK(go(r, n)); r.key(pk::F1); }
    r.key(pk::F6);
}
void transmitConfirm(Rig& r) {
    fresh(r);
    choose(r, {"STRING"});
    CHECK(!P(r).confirm.empty()); r.key(pk::F6);
    CHECK(scr(r) == "list" && P(r).confirm.empty() && !hw().hostOn);
}
void transmitProgress(Rig& r) {
    fresh(r);
    Other o;
    o.receive();
    choose(r, {"STRING", "MAT_VCT"}); r.key(pk::F1);
    CHECK(scr(r) == "transfer");
    std::vector<std::string> seen;
    run(r, o, [&] { const std::string c = P(r).current; if (!c.empty() && (seen.empty() || seen.back() != c)) seen.push_back(c); return scr(r) != "transfer"; });
    CHECK(P(r).notice == "Complete!" && scr(r) == "main" && seen.size() >= 5);
    CHECK(o.ws.strings[19] == "CIAO" && !o.ws.matrices.mat[0].empty() && r.ws().link.sent == 1);
    r.key(EXIT); CHECK(P(r).notice.empty() && scr(r) == "main");
    // AC a meta'
    fixture::put(card(), "PICOCALC/G.bmp", std::string(200000, 'g'));
    o.receive();
    choose(r, {"G.bmp"}, true); r.key(pk::F1);
    run(r, o, [&] { return o.rx->done() > 20000; });
    r.key(AC);
    CHECK(starts(error(r), "Break") && scr(r) == "main");
    for (int i = 0; i < 20; ++i) { loop(r); o.step(); }
    CHECK(o.rx->status() == link::Status::Failed && !o.fs.exists("PICOCALC/G.bmp"));
}
void transmitError(Rig& r) {
    fresh(r);
    Other o;                                                      // collegata ma non in RECV
    choose(r, {"STRING"}); r.key(pk::F1);
    const auto from = board::millis();
    for (int i = 0; i < 20000 && !r.error(); ++i) loop(r);
    CHECK(starts(error(r), "Transmit ERROR") && board::millis() - from < 15'000 && scr(r) == "main");
}
void transmitFiles(Rig& r) {
    fresh(r);
    Other o;
    fixture::put(card(), "PICOCALC/CODE/C/a.c", "int a;"); fixture::put(card(), "PICOCALC/CODE/PY/b.py", "print(1)"); fixture::put(card(), "PICOCALC/NOTE.txt", "note"); fixture::put(card(), "PICOCALC/NO.txt", "no");
    o.receive();
    choose(r, {"CODE", "NOTE.txt"}, true); r.key(pk::F1);
    transfer(r, o);
    CHECK(P(r).notice == "Complete!" && fixture::get(o.fs, "PICOCALC/CODE/C/a.c") == "int a;" && fixture::get(o.fs, "PICOCALC/CODE/PY/b.py") == "print(1)" && o.fs.exists("PICOCALC/NOTE.txt") && !o.fs.exists("PICOCALC/NO.txt"));
    r.key(EXIT);
}
// ---------------------------------------------------------------- RECV
void receive(Rig& r) {
    fresh(r);
    Other o;
    r.key(pk::F2);
    CHECK(scr(r) == "transfer");
    wait(r, 5000, 50); CHECK(scr(r) == "transfer");               // aspetta
    fixture::put(o.fs, "PICOCALC/DAL.txt", "pc");
    auto list = items(*fixture::filled(), {{Kind::FMemory, 3}});
    (void)link::outgoingTree(o.fs, {"PICOCALC/DAL.txt"}, list);
    r.ws().functionMemories[3].clear();
    o.send(list);                                                 // parte da sola
    transfer(r, o);
    CHECK(P(r).notice == "Complete!" && r.ws().functionMemories[3] == "sin(x)+1" && fixture::get(card(), "PICOCALC/DAL.txt") == "pc" && r.ws().link.received == 1);
    r.key(EXIT);
    r.key(pk::F2); r.key(AC); CHECK(scr(r) == "main" && !r.error());
    r.key(pk::F2); wait(r, 365'000, 500);
    CHECK(starts(error(r), "Receive ERROR") && scr(r) == "main"); // circa sei minuti
}
void receiveOverwrite(Rig& r) {
    fresh(r);
    Other o;
    const auto src = fixture::filled();
    src->matrices.mat[0].re[0] = 111; src->matrices.mat[25].re[0] = 222; src->matrices.vct[1].re[0] = 333;
    r.key(pk::F2);
    o.send(items(*src, {{Kind::Matrix, 0}, {Kind::Matrix, 25}, {Kind::Vector, 1}}));
    transfer(r, o);
    CHECK(P(r).overwrite == "MAT A"); r.key(pk::F1);
    transfer(r, o);
    CHECK(P(r).overwrite == "MAT Z" && r.ws().matrices.mat[0].re[0] == 111); r.key(pk::F6);
    transfer(r, o);
    CHECK(P(r).overwrite == "VCT B" && r.ws().matrices.mat[25].re[0] == 5); r.key(AC);
    transfer(r, o);
    CHECK(starts(error(r), "Break") && r.ws().matrices.vct[1].re[0] == 3 && r.ws().matrices.mat[0].re[0] == 111);
    run(r, o, [&] { return o.tx->status() != link::Status::Running; });
    CHECK(o.tx->status() == link::Status::Failed);
}
void twoDevices(Rig& r) {
    // USB C-C: chi trasmette fa da host per la durata; voci e file; poi la porta torna al PC.
    fresh(r);
    Other o;
    r.key(pk::F4); r.key(pk::F2);
    hw().hostPort = &o.dev;
    o.receive();
    choose(r, {"STRING"}); r.key(pk::F1);
    CHECK(scr(r) == "transfer" && hw().hostOn);
    transfer(r, o);
    CHECK(P(r).notice == "Complete!" && o.ws.strings[19] == "CIAO" && !hw().hostOn);
    r.key(EXIT);
    fixture::put(card(), "PICOCALC/CODE/C/a.c", "int a;");
    o.receive();
    choose(r, {"CODE"}, true); r.key(pk::F1); transfer(r, o);
    CHECK(fixture::get(o.fs, "PICOCALC/CODE/C/a.c") == "int a;" && !hw().hostOn);
    r.key(EXIT);
    // Nessuna calcolatrice sul cavo; cavo staccato a meta'.
    link::LoopPort alone;
    hw().hostPort = &alone;
    choose(r, {"STRING"}); r.key(pk::F1); wait(r, 10'000, 50);
    CHECK(starts(error(r), "USB Connect ERROR") && !hw().hostOn && scr(r) == "main");
    fixture::put(card(), "PICOCALC/G.bmp", std::string(100000, 'g'));
    hw().hostPort = &o.dev;
    o.receive();
    choose(r, {"G.bmp"}, true); r.key(pk::F1);
    run(r, o, [&] { return o.rx->done() > 10000; });
    o.dev.peer = nullptr;
    for (int i = 0; i < 20000 && !r.error(); ++i) loop(r);
    CHECK(starts(error(r), "Com ERROR") && !hw().hostOn && !o.fs.exists("PICOCALC/G.bmp"));
    hw().hostPort = nullptr;
    choose(r, {"STRING"}); r.key(pk::F1);
    CHECK(starts(error(r), "USB Connect ERROR"));
}
void receiverFullUi(Rig& r) {
    fresh(r);
    Other o;
    const auto src = std::make_unique<Workspace>();
    for (std::size_t k = 10; k < 16; ++k) src->matrices.mat[k] = fixture::matrix(1, 90, 90);
    r.key(pk::F2);
    o.send(items(*src, {{Kind::Matrix, 10}, {Kind::Matrix, 11}, {Kind::Matrix, 12}, {Kind::Matrix, 13}}));
    transfer(r, o);
    CHECK(starts(error(r), "Memory Full") && !r.ws().matrices.mat[10].empty() && r.ws().matrices.mat[13].empty());
}
// ---------------------------------------------------------------- collegamento USB
void connectionMode(Rig& r) {
    fresh(r, false);
    hw().usbConfigured = true; loop(r); loop(r);
    CHECK(services(r).window() == PlusServices::Window::Connection);
    r.key(EXIT);
    CHECK(services(r).window() == PlusServices::Window::None && r.fw.apps().activeId() == AppId::MainMenu && hw().diskStarts == 0);   // tutto resta com'era
    wait(r, 5000); CHECK(services(r).window() == PlusServices::Window::None);
}
void noDialogBusy(Rig& r) {
    fresh(r, false);
    r.type("n"); r.settle();                                      // una modalita' qualunque
    r.home();
    r.fw.apps().open(AppId::Link); Other o; r.key(pk::F2);        // RECV in corso
    wait(r, 1000, 20);
    hw().usbConfigured = true; wait(r, 1000, 20);
    CHECK(services(r).window() == PlusServices::Window::None && scr(r) == "transfer");
    r.key(AC);
}
void openDisk(Rig& r) {
    fresh(r, false);
    hw().usbConfigured = true; loop(r); loop(r);
    r.raw(testrig::press(pk::F1));
    CHECK(scr(r) == "disk-preparing");
    loop(r); loop(r);
    CHECK(scr(r) == "disk" && hw().diskOn);
}
void eject(Rig& r, int state) { hw().diskState = state; for (int i = 0; i < 6; ++i) loop(r); }
void usbFlash(Rig& r) {
    openDisk(r);
    CHECK(card().exists("PICOCALC/@MainMem/MAT_VCT/MATA.pcmem"));
    for (std::uint8_t k : {pk::F1, pk::F6, EXE, pk::Down, SHIFT}) r.key(k);
    CHECK(scr(r) == "disk" && P(r).confirm.empty());              // tasti senza effetto
    r.key(EXIT); CHECK(!P(r).confirm.empty()); r.key(pk::F6); CHECK(scr(r) == "disk" && hw().diskOn);
    const auto before = serializeWorkspace(r.ws());
    eject(r, 3);
    CHECK(P(r).notice == "Complete!" && scr(r) == "main" && !hw().diskOn && !card().exists("PICOCALC/@MainMem") && serializeWorkspace(r.ws()) == before);
    r.key(EXIT);
    // Senza microSD, o senza posto, il collegamento non parte.
    card().setPresent(false); r.key(pk::F4); r.key(pk::F3); r.key(pk::F1);
    CHECK(starts(error(r), "Storage ERROR") && !hw().diskOn);
    card().setPresent(true); card().setCapacity(card().used() + 1000);
    r.home(); r.type("e"); r.key(pk::F4); r.key(pk::F3); r.key(pk::F1); loop(r); loop(r); loop(r);
    CHECK(starts(error(r), "Storage Memory Full") && !hw().diskOn && scr(r) == "main");
}
void usbUpdate(Rig& r) {
    openDisk(r);
    const auto pc = std::make_unique<Workspace>();
    pc->matrices.mat[0] = fixture::matrix(77, 1, 1); pc->strings[4] = "dal PC";
    put("PICOCALC/@MainMem/ROOT/NUOVO.pcmem", *pc, {{Kind::Matrix, 0}, {Kind::String, 4}});
    fixture::put(card(), "PICOCALC/@MainMem/PROGRAM/x.py", "print(2)");
    hw().diskState = 3; loop(r);
    CHECK(scr(r) == "disk-updating");
    for (int i = 0; i < 5; ++i) loop(r);
    CHECK(P(r).overwrite == "MAT A" && r.ws().matrices.mat[0].re[0] == 1); r.key(pk::F1);
    CHECK(P(r).notice == "Complete!" && r.ws().matrices.mat[0].re[0] == 77 && r.ws().strings[4] == "dal PC" && fixture::get(card(), "PICOCALC/CODE/PY/x.py") == "print(2)");
    r.key(EXIT);
}
void usbDeleted(Rig& r) {
    openDisk(r);
    (void)card().remove("PICOCALC/@MainMem/ROOT/STRING20.pcmem");
    eject(r, 3);
    CHECK(P(r).notice == "Complete!" && r.ws().strings[19].empty() && !r.ws().matrices.mat[0].empty());
    r.key(EXIT);
    for (bool yes : {false, true}) {                              // tutta la cartella: conferma (D8)
        openDisk(r);
        smem::RemoveTree t(card(), {smem::MainMemFolder});
        step::Budget b;
        (void)t.step(b);
        eject(r, 3);
        CHECK(!P(r).confirm.empty()); r.key(yes ? pk::F1 : pk::F6);
        CHECK(r.ws().matrices.mat[0].empty() == yes && r.ws().settings.wifiPassword == "segretissima" && scr(r) == "main");
        if (yes) r.key(EXIT);
    }
}
void usbUnplugged(Rig& r) {
    openDisk(r);
    const auto before = serializeWorkspace(r.ws());
    (void)card().remove("PICOCALC/@MainMem/ROOT/STRING20.pcmem");  // forse solo non ancora scritto
    eject(r, 4);
    CHECK(serializeWorkspace(r.ws()) == before && scr(r) != "disk");
    if (!P(r).confirm.empty()) r.key(pk::F6);
    r.closeError();
    CHECK(scr(r) == "main" && !card().exists("PICOCALC/@MainMem"));
    for (bool yes : {false, true}) {                              // un file valido aggiunto: si chiede
        openDisk(r);
        const auto pc = std::make_unique<Workspace>();
        pc->strings[4] = "dal PC";
        put("PICOCALC/@MainMem/ROOT/NUOVO.pcmem", *pc, {{Kind::String, 4}});
        eject(r, 4);
        CHECK(!P(r).confirm.empty()); r.key(yes ? pk::F1 : pk::F6);
        CHECK((r.ws().strings[4] == "dal PC") == yes && r.ws().strings[19] == "CIAO");
        if (yes) r.key(EXIT);
    }
}
class BrokenCard final : public files::FileSystem {
public:
    const char* name() const noexcept override { return "rotta"; }
    Status status() override { return Status::Unformatted; }
    Status list(const std::string&, std::vector<files::Entry>&) override { return Status::Unformatted; }
    Status stat(const std::string&, files::Entry&) override { return Status::Unformatted; }
    Status openRead(const std::string&, std::unique_ptr<files::Reader>&) override { return Status::Unformatted; }
    Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { return Status::Unformatted; }
    Status remove(const std::string&) override { return Status::Unformatted; }
    Status rename(const std::string&, const std::string&) override { return Status::Unformatted; }
    Status makeDirs(const std::string&) override { return Status::Unformatted; }
    Status freeSpace(std::uint64_t&) override { return Status::Unformatted; }
};
void fileSystemError(Rig& r) {
    openDisk(r);
    BrokenCard broken;
    board::host::setFileSystem(&broken);                          // il PC ha formattato la scheda
    eject(r, 3);
    CHECK(starts(error(r), "File System ERROR") && scr(r) == "main" && !r.ws().matrices.mat[0].empty());
    r.home(); r.type("1"); r.enter("1+1");
    CHECK(r.ws().history.back().value.real() == 2);               // la calcolatrice si usa lo stesso
    board::host::setFileSystem(&card());
}
void screenReceive(Rig& r) {
    fresh(r, false);
    Other o;
    hw().usbConfigured = true; loop(r); loop(r);
    r.key(pk::F2);
    CHECK(services(r).screenServerRunning());
    r.type("1"); r.type("12+3");                                  // si calcola mentre il PC guarda
    wait(r, 4000, 50);                                            // la notifica sparisce
    link::Caller c(o.far, o.clock());
    auto call = [&](link::Type t, std::vector<std::uint8_t> p) { c.request(t, std::move(p)); link::Caller::Reply a; for (int i = 0; i < 2000 && c.poll(a) == link::Caller::Poll::Busy; ++i) loop(r); return a; };
    std::vector<std::uint8_t> h;
    link::encode(link::Hello{}, h);
    CHECK(call(link::Type::Hello, h).code == link::Code::Ok);
    std::vector<std::uint8_t> got;
    std::uint32_t total = 1;
    while (got.size() < total) {
        const auto at = static_cast<std::uint32_t>(got.size());
        const auto a = call(link::Type::Screen, {static_cast<std::uint8_t>(at), static_cast<std::uint8_t>(at >> 8), static_cast<std::uint8_t>(at >> 16), 0, 0, 0, 0, 0});
        CHECK(a.code == link::Code::Ok && a.data.size() > 8);
        if (a.data.size() <= 8) break;
        total = static_cast<std::uint32_t>(a.data[0] | (a.data[1] << 8) | (a.data[2] << 16));
        got.insert(got.end(), a.data.begin() + 8, a.data.end());
    }
    std::vector<std::uint16_t> px;
    CHECK(link::decodeScreen(got.data(), got.size(), 320, 320, px) && std::equal(px.begin(), px.end(), board::graphics().pixels()));
    r.home(); r.type("e"); r.key(pk::F2);                         // RECV si prende la porta
    CHECK(!services(r).screenServerRunning()); r.key(AC);
}
// ---------------------------------------------------------------- Examination
void examMenu(Rig& r) {
    fresh(r);
    for (const auto& [k, t] : {std::pair<std::uint8_t, const char*>{pk::F2, "EXAM: ENTER"}, {pk::F3, "EXAM: APP"}, {pk::F4, "EXAM: EXIT"}}) {
        r.key(pk::F3); r.key(k);
        CHECK(scr(r) == "guide" && P(r).header == t);
        r.key(EXIT); CHECK(scr(r) == "main");
    }
    r.key(pk::F3); r.key(pk::F1); CHECK(!P(r).confirm.empty()); r.key(pk::F6); CHECK(scr(r) == "main");
}
void enterExam(Rig& r) {
    fresh(r);
    CHECK(r.fw.saveNow());
    r.key(pk::F3); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.type("2"); r.key(EXIT); r.settle();
    CHECK(exam::active() && r.fw.apps().activeId() == AppId::MainMenu);
}
void examEnter(Rig& r) {
    fresh(r);
    r.key(pk::F3); r.key(pk::F2);
    r.key(pk::F1); r.key(pk::F6); CHECK(!exam::active() && scr(r) == "main");   // No alla conferma
    r.key(pk::F3); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1);
    r.key(EXE); r.type("1"); CHECK(!exam::active() && P(r).current == "2");     // il messaggio chiede il tasto 2
    r.type("2"); CHECK(!exam::active() && P(r).current == "3");
    r.key(EXIT); r.settle();
    CHECK(exam::active() && r.ws().matrices.mat[0].empty() && r.ws().settings.angle == AngleMode::Degrees);
}
void examRestores(Rig& r) {
    // Niente passa dentro o fuori: riga di input, appunti, stato delle modalita'.
    fresh(r, false);
    r.type("1"); r.type("999"); ctx(r).textClipboard = "suggerimento";
    enterExam(r);
    CHECK(ctx(r).textClipboard.empty() && !ctx(r).clipboard);
    r.type("1"); r.enter("5*5"); CHECK(r.ws().history.size() == 1 && r.ws().history[0].value.real() == 25);
    ctx(r).examRequest = Context::ExamRequest::Exit; r.settle();
    CHECK(!exam::active() && !r.ws().matrices.mat[0].empty() && r.ws().history.size() == 1 && r.ws().history[0].value.real() == 3 && r.ws().settings.wifiPassword == "segretissima" && r.ws().strings[19] == "CIAO");
}
void examBlocked(Rig& r) {
    enterExam(r);
    for (AppId id : {AppId::EActivity, AppId::Memory, AppId::Program, AppId::Python, AppId::AiChat, AppId::Conversion, AppId::Symbols}) {
        r.fw.apps().open(id);
        CHECK(starts(error(r), "Examination") && r.fw.apps().activeId() == AppId::MainMenu);
    }
    r.type("5"); r.settle(); CHECK(r.fw.apps().activeId() == AppId::Graph && !r.error());
    r.home();
}
void examVectors(Rig& r) {
    enterExam(r);
    r.type("1");
    r.type("1"); r.type(":"); r.type("2"); r.key(EXE);
    CHECK(starts(error(r), "Examination") && r.ws().history.empty());
    r.key(AC); r.enter("3*4");
    CHECK(r.ws().history.size() == 1);
}
void examNoFiles(Rig& r) {
    enterExam(r);
    fixture::put(card(), "PICOCALC/PICT/A.pcpict", "x");
    CHECK(r.platform.files() == nullptr);
    r.type("i"); r.settle(); r.closeError(); r.home();            // Picture Plot senza microSD
    r.type("e");
    r.key(pk::F1); CHECK(starts(error(r), "Examination") && scr(r) == "main");
    shift7(r); r.enter("1"); r.closeError();
    CHECK(!card().exists("PICOCALC/CAPT/CAPT01.pcpict"));
    r.home(); r.type("g"); r.key(pk::F6); r.key(pk::F2);
    CHECK(starts(error(r), "Examination")); r.key(pk::F5); CHECK(starts(error(r), "Examination") && hw().updates == 0);
    r.home();
}
// v1.36.0 (R-33): ScreenRecv aperto prima dell'esame continuava a mandare lo schermo al computer.
void examStopsScreenReceive(Rig& r) {
    fresh(r, false);
    Other o;
    hw().usbConfigured = true; loop(r); loop(r);
    r.key(pk::F2);
    CHECK(services(r).screenServerRunning());
    CHECK(r.fw.saveNow());
    ctx(r).examRequest = Context::ExamRequest::Enter; r.settle();
    CHECK(exam::active() && !services(r).screenServerRunning());
    hw().usbConfigured = false; loop(r);
    r.closeError();
}
void examFrame(Rig& r) {
    enterExam(r);
    const std::uint16_t green = pixel(0, 0);
    CHECK(green == pixel(319, 319) && green == pixel(160, 0) && green == pixel(0, 160) && green != 0xFFFF);
    // L'icona nella barra di stato lampeggia.
    int changes = 0;
    std::uint16_t last = pixel(264, 8);
    for (int i = 0; i < 100; ++i) { loop(r, 100); const std::uint16_t now = pixel(264, 8); changes += now != last; last = now; }
    CHECK(changes >= 18 && changes <= 21);
    r.type("5"); r.settle();
    CHECK(pixel(0, 0) == green && pixel(319, 160) == green);      // in ogni modalita'
    r.home();
}
void alphaMinus(Rig& r) { r.raw(testrig::press(pk::ModAlt)); r.type("-"); r.raw(testrig::press(pk::ModAlt, 3)); }
void examTime(Rig& r) {
    enterExam(r);
    wait(r, 125'000);
    const std::uint32_t lcd = hw().lcd;
    (void)lcd;
    alphaMinus(r);
    CHECK(services(r).window() == PlusServices::Window::ExamTime && ctx(r).examClock.elapsedMs() / 1000 >= 125 && ctx(r).examClock.elapsedMs() / 1000 <= 127);
    r.key(EXIT); CHECK(services(r).window() == PlusServices::Window::None);
}
void examSleep(Rig& r) {
    enterExam(r);
    r.type("1"); r.enter("6*7");
    wait(r, 3'590'000, 5000); CHECK(!services(r).resting());      // 60 minuti, non i 10 di PWRProp
    wait(r, 30'000); CHECK(services(r).resting());
    r.type(" ");
    CHECK(exam::active() && !services(r).resting() && r.ws().history.size() == 1);
}
void examReboot(Rig& r) {
    enterExam(r);
    r.type("1"); r.enter("6*7");
    exam::setActive(false);
    { Rig again; CHECK(exam::active() && again.ws().history.empty() && again.ws().matrices.mat[0].empty());
      ctx(again).examRequest = Context::ExamRequest::Exit; again.settle(); CHECK(!exam::active() && !again.ws().matrices.mat[0].empty()); }
    exam::setActive(true);
}
void examReset(Rig& r) {
    enterExam(r);
    r.type("1"); r.enter("6*7"); wait(r, 100'000);
    r.home(); r.type("g"); r.key(pk::F5); r.key(pk::F2); r.key(pk::F1); r.settle();
    CHECK(exam::active() && r.ws().history.empty() && ctx(r).examClock.elapsedMs() < 5000 && r.fw.apps().activeId() == AppId::MainMenu);
    r.type("g"); r.key(pk::F5); r.key(pk::F4); CHECK(starts(error(r), "Examination")); r.home();
    // Nuovo ingresso: lo stesso.
    r.type("1"); r.enter("6*7"); r.home(); r.type("e"); r.key(pk::F3); r.key(pk::F2); r.key(pk::F1); r.key(pk::F1); r.type("2"); r.key(EXIT); r.settle();
    CHECK(exam::active() && r.ws().history.empty());
}
// Il record dell'utente non si legge all'uscita: si resta nell'esame e la flash non si scrive.
void examUnreadable(Rig& r) {
    enterExam(r);
    std::vector<std::uint8_t> blob, now;
    { storage::RecordStore rs(board::storageFlash()); CHECK(rs.load(blob) && !blob.empty() && rs.eraseAll()); }
    r.type("1"); r.enter("6*7");
    ctx(r).examReason = exam::ExitReason::TwelveHours; ctx(r).examRequest = Context::ExamRequest::Exit;
    loop(r);
    CHECK(exam::active() && starts(error(r), "Data ERROR"));
    r.closeError(); wait(r, 100'000);
    { storage::RecordStore rs(board::storageFlash()); CHECK(!rs.load(now)); CHECK(rs.save(blob)); }
    ctx(r).examRequest = Context::ExamRequest::Exit;           // di nuovo leggibile: si esce con i dati di prima
    loop(r); r.settle();
    CHECK(!exam::active() && !r.ws().matrices.mat[0].empty());
}
void examExitUsb(Rig& r) {
    enterExam(r);
    hw().usbConfigured = true; loop(r); loop(r);
    CHECK(services(r).window() == PlusServices::Window::Connection);
    r.key(pk::F2); CHECK(services(r).window() == PlusServices::Window::Connection);   // niente schermo dal vivo
    r.key(pk::F1); for (int i = 0; i < 4; ++i) loop(r);
    CHECK(scr(r) == "disk" && exam::active() && !card().exists("PICOCALC/@MainMem"));
    eject(r, 3);
    CHECK(!exam::active() && services(r).window() == PlusServices::Window::Notice && services(r).noticeText().find("computer") != std::string::npos && !r.ws().matrices.mat[0].empty());
    r.key(EXIT);
    CHECK(services(r).window() == PlusServices::Window::None && pixel(0, 160) == 0xFFFF);   // cornice e icona via
}
void examTwelveHours(Rig& r) {
    enterExam(r);
    wait(r, 11u * 3600'000u, 10'000); r.type(" "); r.settle();
    CHECK(exam::active());
    wait(r, 2u * 3600'000u, 10'000);
    CHECK(exam::active() && services(r).resting());               // finisce al primo risveglio
    r.type(" "); r.settle();
    CHECK(!exam::active() && services(r).noticeText().find("12") != std::string::npos);
    r.key(EXIT);
}
void examUnlock(Rig& r) {
    enterExam(r);
    Other o;
    r.type("e"); r.key(pk::F2);
    link::Outgoing u;
    u.kind = link::Outgoing::Kind::Unlock;
    o.send({u});
    run(r, o, [&] { return !exam::active(); });
    CHECK(!exam::active() && services(r).window() == PlusServices::Window::Notice && !r.ws().matrices.mat[0].empty());
    r.key(EXIT);
    // Da questa parte: EXAM > UNLOCK > Yes, con il cavo USB C-C.
    r.type("e"); r.key(pk::F4); r.key(pk::F2);
    hw().hostPort = &o.dev;
    link::Environment e;
    e.exam = true;
    o.tx.reset();
    o.rx = std::make_unique<link::Responder>(o.far, o.clock(), e);
    r.key(pk::F3); r.key(pk::F1); r.key(pk::F1);
    transfer(r, o);
    CHECK(o.rx->unlocked() && P(r).notice == "Complete!" && !hw().hostOn);
    r.key(EXIT);
}
} // namespace

int main() {
    board::init();
    auto rig = std::make_unique<Rig>();
    Rig& r = *rig;
    home(r); packets(r); cable(r); wakeup(r); wakeupReceive(r); captureFormat(r); captureEverywhere(r); captureRecall(r);
    transmitMenu(r); transmitCurrent(r); transmitSelect(r); transmitConfirm(r); transmitProgress(r); transmitError(r); transmitFiles(r);
    receive(r); receiveOverwrite(r); twoDevices(r); receiverFullUi(r); connectionMode(r); noDialogBusy(r); usbFlash(r); usbUpdate(r); usbDeleted(r); usbUnplugged(r); fileSystemError(r); screenReceive(r);
    examMenu(r); examEnter(r); examRestores(r); examBlocked(r); examVectors(r); examNoFiles(r); examStopsScreenReceive(r); examFrame(r); examTime(r); examSleep(r); examReboot(r); examReset(r); examUnreadable(r); examExitUsb(r); examTwelveHours(r); examUnlock(r);
    return testutil::finish("link_flow_test");
}
