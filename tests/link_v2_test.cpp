// v1.31.0 (solo Pimoroni Pico Plus 2 W): Link v2 (link_session.hpp), disco USB e @MainMem
// (usb_disk.hpp), Examination (exam_mode.hpp): un caso per ogni voce «N» di LNK-01…LNK-68 in
// docs/reports/ANALISI_FONTI_v1.31.0.md, con il nome scritto nella tabella.
#include "app_rig.hpp"
#include "exam_mode.hpp"
#include "fatfs_store.hpp"
#include "link_session.hpp"
#include "memsys_fixture.hpp"
#include "mode_codec.hpp"
#include "plus_services.hpp"
#include "power_policy.hpp"
#include "storage.hpp"
#include "storage_browser.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include "usb_disk.hpp"
#include <algorithm>
#include <cstring>

using namespace fx;
using files::Status;
using mainmem::Item;
using mainmem::Kind;
using Answer = mainmem::CopyPlan::Answer;
using Question = link::Responder::Question;

namespace {
// Due calcolatrici (o un PC) collegate in memoria, con un orologio comune.
struct Pair {
    std::uint32_t now{1000};
    link::LoopPort a, b;
    Workspace wa, wb;
    files::RamFileSystem fa{8 * 1024 * 1024}, fb{8 * 1024 * 1024};
    std::unique_ptr<link::Transmit> tx;
    std::unique_ptr<link::Responder> rx;
    std::vector<std::string> asked;
    std::function<Answer(Question, const std::string&)> user = [](Question, const std::string&) { return Answer::Yes; };
    Pair() { link::connect(a, b); }
    link::Clock clock() { return [this] { return now; }; }
    link::Hello me(const char* n) { link::Hello h; h.board = n; h.firmware = "1.31.0"; return h; }
    link::Environment env(std::size_t capacity = 0) { link::Environment e; e.ws = &wb; e.fs = &fb; e.capacity = capacity; e.self = me("B"); return e; }
    void receive(link::Environment e) { rx = std::make_unique<link::Responder>(b, clock(), std::move(e)); }
    void send(std::vector<link::Outgoing> items) { tx = std::make_unique<link::Transmit>(a, clock(), &fa, std::move(items), me("A")); }
    void turn() {
        now += 5;
        step::Budget x(32, 0, nullptr), y(32, 0, nullptr);
        if (tx && tx->status() == link::Status::Running) (void)tx->step(x);
        if (rx && rx->status() == link::Status::Running) {
            (void)rx->step(y);
            if (rx->question() != Question::None) { asked.push_back(rx->subject()); rx->answer(user(rx->question(), rx->subject())); }
        }
    }
    void run(int turns = 200000) { for (int i = 0; i < turns && ((tx && tx->status() == link::Status::Running) || (!tx && rx && rx->status() == link::Status::Running)); ++i) turn(); for (int i = 0; i < 4; ++i) turn(); }
    // Una richiesta sola, come le fa il computer.
    link::Caller::Reply call(link::Caller& c, link::Type t, std::vector<std::uint8_t> payload) {
        c.request(t, std::move(payload));
        link::Caller::Reply r;
        for (int i = 0; i < 20000; ++i) { turn(); const auto p = c.poll(r); if (p == link::Caller::Poll::Reply) return r; if (p != link::Caller::Poll::Busy) break; }
        r.code = link::Code::Error; r.data = {'?'};
        return r;
    }
};
std::vector<link::Outgoing> items(const Workspace& w, const std::vector<Item>& list) { std::vector<link::Outgoing> o; for (const Item& i : list) o.push_back(link::outgoing(mainmem::pack(w, i))); return o; }
std::vector<std::uint8_t> path(const std::string& p) { std::vector<std::uint8_t> v; codec::Writer{v}.str(p); return v; }
bool starts(const std::string& s, const char* p) { return s.rfind(p, 0) == 0; }

// ---------------------------------------------------------------- impostazioni
void cableRoles() {
    using link::Cable; using link::Role;
    CHECK(link::cableRole(Cable::Usb, true) == Role::Device && link::cableRole(Cable::Usb, false) == Role::Device);
    CHECK(link::cableRole(Cable::CC, true) == Role::Host && link::cableRole(Cable::CC, false) == Role::Device);   // chi riceve resta dispositivo
}
void wakeupMachine() {
    using link::Cable; using link::WakeAction;
    CHECK(link::wakeAction(true, Cable::Usb) == WakeAction::ConnectionDialog && link::wakeAction(true, Cable::CC) == WakeAction::Receive);
    CHECK(link::wakeAction(false, Cable::Usb) == WakeAction::None && link::wakeAction(false, Cable::CC) == WakeAction::None);
}
void captureNames() {
    CHECK_EQ_STR(app::captureName(1, link::Capture::Memory), "CAPT01.pcpict");
    CHECK_EQ_STR(app::captureName(20, link::Capture::Bmp), "CAPT20.bmp");
    // Il formato, il cavo e Wakeup sono nella sezione 0x010D v2; la v1 si legge ancora.
    link::State s;
    s.cable = link::Cable::CC; s.wakeup = false; s.capture = link::Capture::Bmp; s.sent = 3; s.lastName = "X";
    std::vector<std::uint8_t> d;
    link::encode(s, d);
    link::State t;
    CHECK(link::decode(t, 2, d.data(), d.size()) && t == s);
    std::vector<std::uint8_t> v1{1};
    v1.insert(v1.end(), d.begin() + 3, d.end());
    CHECK(link::decode(t, 1, v1.data(), v1.size()) && t.cable == link::Cable::Usb && t.wakeup && t.sent == 3 && t.lastName == "X");
}
// ---------------------------------------------------------------- invio e ricezione
void noReceiver() {
    Pair p;
    p.send(items(*fixture::filled(), {{Kind::Matrix, 0}}));
    const std::uint32_t from = p.now;
    p.run();
    CHECK(p.tx->status() == link::Status::Failed && p.tx->noPeer() && starts(p.tx->error(), "Transmit ERROR") && p.now - from < 5000);
}
void sendTree() {
    Pair p;
    fixture::put(p.fa, "PICOCALC/EACT/SCUOLA/A.pceact", std::string(5000, 'a'));
    fixture::put(p.fa, "PICOCALC/EACT/SCUOLA/VUOTO.txt", "");
    fixture::put(p.fa, "PICOCALC/EACT/B.pceact", "b");
    fixture::put(p.fa, "PICOCALC/EACT/.interno", "no");
    std::string big(9 * 1024, 0);
    for (std::size_t i = 0; i < big.size(); ++i) big[i] = static_cast<char>(i * 7 + i / 256);
    fixture::put(p.fa, "PICOCALC/PICT/GRANDE.bmp", big);
    std::vector<link::Outgoing> out;
    CHECK(link::outgoingTree(p.fa, {"PICOCALC/EACT", "PICOCALC/PICT/GRANDE.bmp"}, out) == Status::Ok && out.size() == 6);
    p.receive(p.env());
    p.send(out);
    p.run();
    CHECK(p.tx->status() == link::Status::Done && p.rx->status() == link::Status::Done && p.asked.empty() && p.tx->sent() == 6 && p.tx->done() == p.tx->total());
    for (const char* f : {"PICOCALC/EACT/SCUOLA/A.pceact", "PICOCALC/EACT/SCUOLA/VUOTO.txt", "PICOCALC/EACT/B.pceact", "PICOCALC/PICT/GRANDE.bmp"}) CHECK(fixture::get(p.fb, f) == fixture::get(p.fa, f));
    CHECK(!fixture::there(p.fb, "PICOCALC/EACT/.interno"));
    std::vector<files::Entry> left;
    CHECK(p.fb.list("PICOCALC/LINK", left) == Status::Ok && left.empty());      // nessun .part
}
void receivePlan() {
    Pair p;
    const auto src = fixture::filled();
    p.wb.matrices.mat[0] = fixture::matrix(100, 1, 1); p.wb.matrices.vct[1] = fixture::matrix(50, 2, 1, ValueType::Vector); p.wb.strings[19] = "VECCHIA";
    p.user = [](Question, const std::string& s) { return s == "MAT A" ? Answer::Yes : Answer::No; };
    p.receive(p.env());
    p.send(items(*src, {{Kind::Matrix, 0}, {Kind::Vector, 1}, {Kind::String, 19}, {Kind::Matrix, 25}}));
    p.run();
    CHECK((p.asked == std::vector<std::string>{"MAT A", "VCT B"}));             // solo le voci «Sì» presenti
    CHECK(p.wb.matrices.mat[0].re == src->matrices.mat[0].re && p.wb.matrices.vct[1].re[0] == 50 && p.wb.strings[19] == "CIAO" && p.wb.matrices.mat[25].re == src->matrices.mat[25].re);
    CHECK(p.tx->status() == link::Status::Done && p.tx->sent() == 3 && p.tx->skipped() == 1 && p.rx->applied() == 3 && p.rx->changedWorkspace());
    // AC sulla domanda: si ferma, cio' che e' arrivato resta.
    Pair q;
    q.wb.matrices.vct[1] = fixture::matrix(50, 2, 1, ValueType::Vector);
    q.user = [](Question, const std::string&) { return Answer::Stop; };
    q.receive(q.env());
    q.send(items(*src, {{Kind::String, 19}, {Kind::Vector, 1}, {Kind::Matrix, 0}}));
    q.run();
    CHECK(q.rx->status() == link::Status::Failed && q.tx->status() == link::Status::Failed && q.wb.strings[19] == "CIAO" && q.wb.matrices.vct[1].re[0] == 50 && q.wb.matrices.mat[0].empty());
}
void receiveTimeout() {
    Pair p;
    p.receive(p.env());
    step::Budget b;
    p.now += link::ReceiveTimeoutMs - 1;
    CHECK(!p.rx->step(b));
    p.now += 1;
    CHECK(p.rx->step(b) && p.rx->status() == link::Status::Failed && starts(p.rx->error(), "Receive ERROR"));
}
void interrupted() {
    Pair p;
    const auto src = fixture::filled();
    p.receive(p.env());
    p.send(items(*src, {{Kind::String, 19}, {Kind::System, 0}}));
    for (int i = 0; i < 400 && p.rx->applied() < 1; ++i) p.turn();
    CHECK(p.rx->applied() == 1);
    p.tx->cancelled();                                                          // AC su chi invia
    p.tx.reset();
    p.run();
    CHECK(p.rx->status() == link::Status::Failed && starts(p.rx->error(), "Break") && p.wb.strings[19] == "CIAO" && p.wb.history.empty());
    // AC su chi riceve, a meta' di un file: il file vecchio resta, niente a meta'.
    Pair q;
    fixture::put(q.fa, "PICOCALC/A.txt", std::string(50000, 'n')); fixture::put(q.fb, "PICOCALC/A.txt", "vecchio");
    std::vector<link::Outgoing> out;
    (void)link::outgoingTree(q.fa, {"PICOCALC/A.txt"}, out);
    q.receive(q.env());
    q.send(out);
    for (int i = 0; i < 4000 && q.rx->done() < 9000; ++i) q.turn();
    CHECK(q.rx->done() >= 9000 && q.rx->done() < 50000);
    q.rx->cancelled();
    for (int i = 0; i < 10; ++i) q.turn();
    CHECK(q.tx->status() == link::Status::Failed && fixture::get(q.fb, "PICOCALC/A.txt") == "vecchio");
}
void receiverFull() {
    Pair p;
    const auto src = std::make_unique<Workspace>();
    src->matrices.mat[0] = fixture::matrix(1, 60, 60); src->strings[0] = "dopo";
    p.receive(p.env(serializeWorkspace(p.wb).size() + 2000));
    p.send(items(*src, {{Kind::Matrix, 0}, {Kind::String, 0}}));
    p.run();
    CHECK(starts(p.tx->error(), "Memory Full") && starts(p.rx->error(), "Memory Full") && p.wb.matrices.mat[0].empty() && p.wb.strings[0].empty());   // il resto non si trasferisce
    Pair q;
    q.fb.setCapacity(20000);
    fixture::put(q.fa, "PICOCALC/A.txt", std::string(30000, 'x'));
    std::vector<link::Outgoing> out;
    (void)link::outgoingTree(q.fa, {"PICOCALC/A.txt"}, out);
    q.receive(q.env());
    q.send(out);
    q.run();
    CHECK(starts(q.tx->error(), "Memory Full") && !fixture::there(q.fb, "PICOCALC/A.txt"));
}
void errorNames() {
    // Ogni errore che puo' uscire da una sessione comincia con un titolo di α-9 (o Break).
    for (const char* n : {"USB Connect ERROR", "Com ERROR", "Transmit ERROR", "Receive ERROR", "Invalid Data Size", "Invalid Data Number"}) CHECK(starts(link::errorText(n), n));
    Pair p;
    p.receive(p.env());
    link::Caller c(p.a, p.clock());
    std::vector<std::uint8_t> h;
    link::encode(p.me("PC"), h);
    CHECK(p.call(c, link::Type::Hello, h).code == link::Code::Ok);
    std::vector<std::uint8_t> chunk(8);
    CHECK(starts(p.call(c, link::Type::Data, chunk).text(), "Invalid Data Number"));   // dati senza un invio
    std::vector<std::uint8_t> put = path("PICOCALC/A.txt");
    codec::Writer w{put};
    w.u32(0xF0000000u); w.u32(0); w.u8(0);
    CHECK(starts(p.call(c, link::Type::Put, put).text(), "Invalid Data Size"));
}
// ---------------------------------------------------------------- finestra e disco USB
void usbDialogRules() {
    link::ConnectionWatch w;
    CHECK(!w.update(true, false, 1000) && !w.update(true, false, 60000));       // cavo gia' collegato accendendo
    CHECK(!w.update(false, false, 61000) && w.update(true, false, 62000) && !w.update(true, false, 63000));   // una volta per collegamento
    CHECK(!w.update(false, false, 64000) && !w.update(true, true, 65000) && !w.update(true, false, 66000));   // occupata: niente finestra per questo cavo
    CHECK(!w.update(false, false, 67000) && w.update(true, false, 68000));
    link::ConnectionWatch slow;                                                 // l'enumerazione arriva dopo l'avvio
    CHECK(!slow.update(false, false, 500) && !slow.update(true, false, 2500));
}
void mscBlocks() {
    sd::RamDisk disk(64);
    usbdisk::Disk d(disk);
    std::uint8_t buf[2048], out[2048];
    CHECK(d.read(0, 0, buf, 512) == -1 && d.begin() && d.blocks() == 64);
    for (std::size_t i = 0; i < sizeof buf; ++i) buf[i] = static_cast<std::uint8_t>(i * 13);
    CHECK(d.write(3, 0, buf, 2048) == 2048 && d.read(3, 0, out, 2048) == 2048 && std::memcmp(buf, out, 2048) == 0);
    CHECK(d.read(3, 100, out, 1000) == 1000 && std::memcmp(buf + 100, out, 1000) == 0);   // il PC puo' leggere a pezzi
    CHECK(d.write(3, 100, buf, 512) == -1 && d.write(3, 0, buf, 100) == -1);
    CHECK(d.read(63, 0, out, 512) == 512 && d.read(63, 0, out, 1024) == -1 && d.write(64, 0, buf, 512) == -1 && d.read(0xFFFFFFFFu, 0, out, 512) == -1);
    CHECK(d.bytesWritten() == 2048 && d.bytesRead() == 2048 + 1000 + 512);
    d.eject();
    CHECK(d.ejected() && !d.ready() && d.read(3, 0, out, 512) == -1);
    disk.setPresent(false);
    CHECK(!d.begin());
    // Un volume FAT vero attraverso gli stessi blocchi: il PC scrive, il firmware rilegge.
    sd::RamDisk card(4096);
    { files::FatFsFileSystem fs(card); CHECK(fs.format() == Status::Ok); fixture::put(fs, "PICOCALC/A.txt", "prima"); fs.release(); CHECK(!fs.mounted()); CHECK(fixture::get(fs, "PICOCALC/A.txt") == "prima");
      std::unique_ptr<files::Writer> w; CHECK(fs.openAppend("PICOCALC/A.txt", w) == Status::Ok && w->write(" e dopo", 7) == Status::Ok && w->close() == Status::Ok);
      CHECK(fixture::get(fs, "PICOCALC/A.txt") == "prima e dopo" && fs.openAppend("PICOCALC/B.txt", w) == Status::NotFound); }
}
void mainMemNames() {
    const std::pair<Item, const char*> k[] = {{{Kind::Graph3D, 0}, "@3DGRAPH/3DGRAPH.pcmem"}, {{Kind::G3dMemory, 9}, "@3DGRAPH/3DGMEM10.pcmem"}, {{Kind::FMemory, 0}, "FMEM/FMEM1.pcmem"},
        {{Kind::Geometry, 0}, "GEOM/@IMAGE.pcmem"}, {{Kind::GMemory, 19}, "GMEM/GMEM20.pcmem"}, {{Kind::List, 25}, "LISTFILE/LIST26.pcmem"}, {{Kind::ListFile, 0}, "LISTFILE/FILE1.pcmem"},
        {{Kind::Matrix, 26}, "MAT_VCT/MATANS.pcmem"}, {{Kind::Vector, 0}, "MAT_VCT/VCTA.pcmem"}, {{Kind::PictPlot, 0}, "@PICTPLT/PICTPLOT.pcmem"}, {{Kind::VWindow, 5}, "VMEM/VMEM6.pcmem"},
        {{Kind::Alpha, 0}, "ROOT/ALPHAMEM.pcmem"}, {{Kind::Recursion, 0}, "ROOT/RECUR.pcmem"}, {{Kind::Dyna, 0}, "ROOT/DYNA MEM.pcmem"}, {{Kind::YData, 0}, "ROOT/Y=DATA.pcmem"}};
    for (const auto& [i, n] : k) CHECK_EQ_STR(usbdisk::mainMemPath(i), n);
    // Ogni voce ha un file suo, ritrovato dal nome senza badare alle maiuscole.
    std::vector<std::string> all;
    for (const auto& info : mainmem::kinds())
        for (std::uint16_t n = 0; n < std::max<int>(info.count, 1); ++n) {
            const Item i{info.kind, n};
            Item back;
            CHECK(mainmem::itemFromFile(info.folder, mainmem::itemFile(i), back) && back == i);
            CHECK(smem::safePath(std::string(smem::MainMemFolder) + "/" + usbdisk::mainMemPath(i)));
            all.push_back(usbdisk::mainMemPath(i));
        }
    std::sort(all.begin(), all.end());
    CHECK(std::adjacent_find(all.begin(), all.end()) == all.end());
    Item i;
    CHECK(mainmem::itemFromFile("mat_vct", "mata", i) && !mainmem::itemFromFile("MAT_VCT", "MATX1", i) && !mainmem::itemFromFile("ALTRO", "MATA", i));
}
void mainMemExport() {
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    fixture::put(fs, "PICOCALC/@MainMem/ROOT/VECCHIO.pcmem", "di prima");
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok && !fixture::there(fs, "PICOCALC/@MainMem/ROOT/VECCHIO.pcmem"));
    std::size_t files = 0;
    for (const auto& e : mainmem::list(*w)) {
        std::vector<std::uint8_t> raw, payload;
        mainmem::MemoryFile f;
        CHECK(files::readAll(fs, std::string(smem::MainMemFolder) + "/" + usbdisk::mainMemPath(e.item), raw, 1 << 20) == Status::Ok);
        CHECK(files::decodeTypedFile(files::FileType::Memory, raw, payload) == Status::Ok && mainmem::decodeFile(payload.data(), payload.size(), f) && f.items.size() == 1 && f.items[0].item == e.item);
        CHECK(std::string(raw.begin(), raw.end()).find("segretissima") == std::string::npos);
        ++files;
    }
    std::vector<smem::TreeItem> tree;
    CHECK(smem::walk(fs, smem::MainMemFolder, tree) == Status::Ok && static_cast<std::size_t>(std::count_if(tree.begin(), tree.end(), [](const auto& t) { return !t.folder; })) == files);
    CHECK(fixture::there(fs, "PICOCALC/@MainMem/PROGRAM") && fixture::there(fs, "PICOCALC/@MainMem/GMEM"));   // le cartelle dei gruppi ci sono sempre
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Ok && c.empty());              // nessuna modifica
    CHECK(usbdisk::removeMainMem(fs) == Status::Ok && !fixture::there(fs, smem::MainMemFolder) && usbdisk::readChanges(fs, c) == Status::NotFound);
}
void mainMemNoRoom() {
    const auto w = fixture::filled();
    files::RamFileSystem fs(200 * 1024);
    fixture::put(fs, "PICOCALC/MIO.txt", "resta");
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Full && !fixture::there(fs, smem::MainMemFolder) && fixture::get(fs, "PICOCALC/MIO.txt") == "resta");
}
// Applica le modifiche come fa Link alla fine del collegamento.
mainmem::Result apply(files::FileSystem& fs, Workspace& w, std::size_t capacity, const std::function<Answer(const std::string&)>& user, std::vector<std::string>* asked = nullptr) {
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Ok);
    const auto moved = c.moved;
    usbdisk::Update u(w, std::move(c), capacity);
    Answer a = Answer::None;
    for (;;) {
        const auto s = u.next(a);
        a = Answer::None;
        if (s == mainmem::CopyPlan::Step::Ask) { if (asked) asked->push_back(u.current()->name); a = user(u.current()->name); }
        else if (s == mainmem::CopyPlan::Step::Failed) return u.error();
        else if (s == mainmem::CopyPlan::Step::Done) break;
    }
    u.commit(w);
    CHECK(usbdisk::applyMoves(fs, moved) == Status::Ok && usbdisk::removeMainMem(fs) == Status::Ok);
    return mainmem::Result::Ok;
}
std::vector<std::uint8_t> memoryFile(const Workspace& w, const std::vector<Item>& i) { return files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(mainmem::makeFile(w, i))); }
void putRaw(files::FileSystem& fs, const std::string& p, const std::vector<std::uint8_t>& d) { fixture::put(fs, p, std::string(d.begin(), d.end())); }
const std::string MM = "PICOCALC/@MainMem/";
void mainMemImport() {
    // Il PC sostituisce MAT A con un'altra: alla fine del collegamento la memoria principale cambia.
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    const auto other = std::make_unique<Workspace>();
    other->matrices.mat[0] = fixture::matrix(-9, 2, 2);
    putRaw(fs, MM + "MAT_VCT/MATA.pcmem", memoryFile(*other, {{Kind::Matrix, 0}}));
    const auto before = mainmem::list(*w);
    std::vector<std::string> asked;
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }, &asked) == mainmem::Result::Ok);
    CHECK(w->matrices.mat[0].re == other->matrices.mat[0].re && asked == std::vector<std::string>{"MAT A"} && w->settings.wifiPassword == "segretissima");
    for (const auto& e : before) if (!(e.item == Item{Kind::Matrix, 0})) CHECK(mainmem::encode(*w, e.item).size() == e.bytes);
}
void mainMemDeleted() {
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    (void)fs.remove(MM + "MAT_VCT/MATA.pcmem");
    (void)fs.remove(MM + "ROOT/STRING20.pcmem");
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok && w->matrices.mat[0].empty() && w->strings[19].empty() && !w->matrices.mat[25].empty());
    // Tutta la cartella: la memoria principale ai valori iniziali (Link chiede prima conferma).
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    smem::RemoveTree t(fs, {smem::MainMemFolder});
    step::Budget all;
    CHECK(t.step(all));
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Ok && c.folderDeleted);
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok);
    CHECK(mainmem::list(*w).size() == 1 && w->settings.wifiPassword == "segretissima" && w->system.userName == "Utente");
}
void mainMemAdded() {
    // Un file con piu' voci, con un nome qualunque, in una cartella qualunque: si divide.
    const auto w = std::make_unique<Workspace>();
    w->matrices.mat[0] = fixture::matrix(1, 1, 1);
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    putRaw(fs, MM + "ROOT/DALPC.pcmem", memoryFile(*fixture::filled(), {{Kind::Matrix, 0}, {Kind::Vector, 1}, {Kind::String, 19}}));
    std::vector<std::string> asked;
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::No; }, &asked) == mainmem::Result::Ok);
    CHECK(asked == std::vector<std::string>{"MAT A"} && w->matrices.mat[0].re.size() == 1 && !w->matrices.vct[1].empty() && w->strings[19] == "CIAO");
}
void saveF() {
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    fixture::put(fs, MM + "ROOT/foto.jpg", "jpg"); fixture::put(fs, MM + "MAT_VCT/note.txt", "note");
    fixture::put(fs, MM + "A/B/C/D/profondo.txt", "giu'"); fixture::put(fs, MM + "A/B/ok.pcmem", "non valido");
    fixture::put(fs, "PICOCALC/SAVE-F/foto.jpg", "gia' li'"); fixture::put(fs, MM + "ROOT/._MATA.pcmem", "mac");
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Ok && c.damaged == 1 && c.copied.empty() && c.erased.empty());
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok);
    CHECK(fixture::get(fs, "PICOCALC/SAVE-F/foto.jpg") == "gia' li'" && fixture::get(fs, "PICOCALC/SAVE-F/foto~1.jpg") == "jpg");   // niente si sovrascrive
    CHECK(fixture::get(fs, "PICOCALC/SAVE-F/note.txt") == "note" && fixture::get(fs, "PICOCALC/SAVE-F/C/D/profondo.txt") == "giu'" && fixture::there(fs, "PICOCALC/SAVE-F/ok.pcmem"));
    CHECK(!fixture::there(fs, "PICOCALC/SAVE-F/._MATA.pcmem"));
}
void mainMemTooBig() {
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    const auto big = std::make_unique<Workspace>();
    big->matrices.mat[7] = fixture::matrix(1, 90, 90);
    putRaw(fs, MM + "MAT_VCT/MATH.pcmem", memoryFile(*big, {{Kind::Matrix, 7}}));
    (void)fs.remove(MM + "ROOT/STRING20.pcmem");
    const auto before = serializeWorkspace(*w);
    CHECK(apply(fs, *w, before.size() + 3000, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::MemoryFull);
    CHECK(serializeWorkspace(*w) == before);                                    // la memoria principale non cambia affatto
}
void mainMemAddin() {
    const auto w = std::make_unique<Workspace>();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    fixture::put(fs, MM + "ROOT/geo/library.json", "{}"); fixture::put(fs, MM + "ROOT/geo/src/geo.c", "int x;");
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok);
    CHECK(fixture::get(fs, "PICOCALC/LIB/IMPORT/geo/library.json") == "{}" && fixture::get(fs, "PICOCALC/LIB/IMPORT/geo/src/geo.c") == "int x;" && !fixture::there(fs, smem::RescueFolder));
}
void mainMemProgram() {
    CHECK_EQ_STR(usbdisk::programPath("GIOCO.txt", "using System;\nclass A {}"), "PICOCALC/CODE/CS/GIOCO.cs");
    CHECK_EQ_STR(usbdisk::programPath("A.txt", "public class A { public static void main(String[] a) {} }"), "PICOCALC/CODE/JAVA/A.java");
    CHECK_EQ_STR(usbdisk::programPath("A.txt", "#include <iostream>\nint main() { std::cout << 1; }"), "PICOCALC/CODE/CPP/A.cpp");
    CHECK_EQ_STR(usbdisk::programPath("A.txt", "#include <stdio.h>\nint main(void) { return 0; }"), "PICOCALC/CODE/C/A.c");
    CHECK_EQ_STR(usbdisk::programPath("A.txt", "print(1)"), "PICOCALC/CODE/PY/A.py");
    CHECK_EQ_STR(usbdisk::programPath("b.py", ""), "PICOCALC/CODE/PY/b.py");
    const auto w = std::make_unique<Workspace>();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    fixture::put(fs, MM + "PROGRAM/SOMMA.txt", "print(1+1)"); fixture::put(fs, MM + "PROGRAM/a.cpp", "int main() {}"); fixture::put(fs, MM + "PROGRAM/x.bin", "\x01\x02");
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok);
    CHECK(fixture::get(fs, "PICOCALC/CODE/PY/SOMMA.py") == "print(1+1)" && fixture::there(fs, "PICOCALC/CODE/CPP/a.cpp") && fixture::there(fs, "PICOCALC/SAVE-F/x.bin"));
}
void mainMemUnsafe() {
    // Cavo staccato a meta' di una scrittura: il file troncato si scarta e la voce vecchia resta.
    const auto w = fixture::filled();
    files::RamFileSystem fs;
    CHECK(usbdisk::exportMainMem(fs, *w) == Status::Ok);
    auto half = memoryFile(*fixture::filled(), {{Kind::Matrix, 0}});
    half.resize(half.size() / 2);
    putRaw(fs, MM + "MAT_VCT/MATA.pcmem", half);
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Ok && c.damaged == 1 && c.copied.empty() && c.erased.empty());
    const auto before = serializeWorkspace(*w);
    CHECK(apply(fs, *w, 0, [](const std::string&) { return Answer::Yes; }) == mainmem::Result::Ok && serializeWorkspace(*w) == before);
}
void badCard() {
    // Scheda formattata dal PC con un file system sconosciuto, o tolta: errore, nessuna eccezione.
    sd::RamDisk blank(4096);
    files::FatFsFileSystem fs(blank);
    usbdisk::Changes c;
    CHECK(usbdisk::readChanges(fs, c) == Status::Unformatted && c.empty());
    blank.setPresent(false);
    CHECK(usbdisk::readChanges(fs, c) == Status::NoCard);
    files::RamFileSystem damaged;
    fixture::put(damaged, "PICOCALC/.mainmem", "\x09");
    CHECK(usbdisk::readChanges(damaged, c) == Status::Corrupt && c.empty());
}
// ---------------------------------------------------------------- sessione con il computer
void screenFrames() {
    std::vector<std::uint16_t> px(320 * 320, 0xFFFF);
    for (int y = 100; y < 140; ++y) for (int x = 0; x < 320; ++x) px[static_cast<std::size_t>(y * 320 + x)] = static_cast<std::uint16_t>(x * y);
    const auto d = link::encodeScreen(px.data(), 320, 320, 320);
    std::vector<std::uint16_t> out;
    CHECK(link::decodeScreen(d.data(), d.size(), 320, 320, out) && out == px);  // pixel per pixel
    for (std::size_t n = 0; n < d.size(); n += 997) CHECK(!link::decodeScreen(d.data(), n, 320, 320, out));
    const std::vector<std::uint16_t> white(320 * 320, 0xFFFF);
    CHECK(link::encodeScreen(white.data(), 320, 320, 320).size() == 7 + 319);   // righe uguali: un byte
    // In sottofondo (ScreenRecv) si rispondono solo HELLO e SCREEN; uno schermo gia' visto non si ripete.
    Pair p;
    link::Environment e;
    e.screenOnly = true; e.self = p.me("B"); e.fs = &p.fb; e.ws = &p.wb;
    e.screen = [&px] { return px.data(); };
    p.receive(e);
    link::Caller c(p.a, p.clock());
    std::vector<std::uint8_t> h;
    link::encode(p.me("PC"), h);
    const auto hello = p.call(c, link::Type::Hello, h);
    link::Hello peer;
    CHECK(link::decode(peer, hello.data.data(), hello.data.size()) && peer.caps == link::CapScreen);
    std::vector<std::uint8_t> got;
    std::uint32_t total = 1, crc = 0;
    while (got.size() < total) {
        std::vector<std::uint8_t> q;
        codec::Writer w{q};
        w.u32(static_cast<std::uint32_t>(got.size())); w.u32(0);
        const auto r = p.call(c, link::Type::Screen, q);
        CHECK(r.code == link::Code::Ok && r.data.size() > 8);
        if (r.data.size() <= 8) return;
        codec::Reader rd{r.data.data(), r.data.size()};
        total = rd.u32(); crc = rd.u32();
        got.insert(got.end(), r.data.begin() + 8, r.data.end());
    }
    CHECK(got == d && storage::crc32(got.data(), got.size()) == crc);
    std::vector<std::uint8_t> q;
    codec::Writer w{q};
    w.u32(0); w.u32(crc);
    const auto same = p.call(c, link::Type::Screen, q);
    CHECK(same.code == link::Code::Ok && same.data.size() == 8 && same.data[0] == 0 && same.data[1] == 0);
    CHECK(p.call(c, link::Type::List, path("PICOCALC")).code == link::Code::Error);
}
void hello() {
    Pair p;
    p.receive(p.env());
    link::Caller c(p.a, p.clock());
    std::vector<std::uint8_t> h;
    link::encode(p.me("PC"), h);
    const auto r = p.call(c, link::Type::Hello, h);
    link::Hello peer;
    CHECK(r.code == link::Code::Ok && link::decode(peer, r.data.data(), r.data.size()));
    CHECK(peer.version == 2 && peer.board == "B" && peer.firmware == "1.31.0" && peer.freeKb == 8 * 1024);
    CHECK(peer.caps == (link::CapItems | link::CapFiles | link::CapResume | link::CapUnlock));
    h.push_back(7);                                                             // una versione piu' nuova puo' aggiungere campi
    CHECK(link::decode(peer, h.data(), h.size()));
    h[0] = 1;
    CHECK(!link::decode(peer, h.data(), h.size()));
}
void sessionFiles() {
    Pair p;
    for (int k = 0; k < 60; ++k) fixture::put(p.fb, "PICOCALC/EACT/DOCUMENTO_" + std::to_string(k) + ".pceact", std::string(static_cast<std::size_t>(k), 'x'));
    std::string body;
    for (int k = 0; k < 3000; ++k) body += static_cast<char>(k * 31);
    fixture::put(p.fb, "PICOCALC/PICT/A.bmp", body);
    fixture::put(p.fb, "SEGRETO.txt", "fuori");
    p.receive(p.env());
    link::Caller c(p.a, p.clock());
    std::vector<std::uint8_t> h;
    link::encode(p.me("PC"), h);
    CHECK(p.call(c, link::Type::Hello, h).code == link::Code::Ok);
    // LIST a pagine
    std::size_t seen = 0;
    for (bool more = true; more;) {
        auto q = path("PICOCALC/EACT");
        codec::Writer{q}.u32(static_cast<std::uint32_t>(seen));
        const auto r = p.call(c, link::Type::List, q);
        CHECK(r.code == link::Code::Ok);
        codec::Reader rd{r.data.data(), r.data.size()};
        const int n = rd.u16(); more = rd.u8() != 0; CHECK(rd.u8() == 0 && n > 0);
        for (int k = 0; k < n; ++k) { CHECK(rd.u8() == 0); (void)rd.u32(); CHECK(!rd.str(200).empty()); ++seen; }
        CHECK(rd.end());
        if (n == 0) break;
    }
    CHECK(seen == 60);
    // GET, anche da meta' (ripresa) e all'indietro
    for (std::uint32_t at : {0u, 1018u, 2036u, 2999u, 3000u, 500u}) {
        auto q = path("PICOCALC/PICT/A.bmp");
        codec::Writer{q}.u32(at);
        const auto r = p.call(c, link::Type::Get, q);
        CHECK(r.code == link::Code::Ok && std::string(r.data.begin() + 4, r.data.end()) == body.substr(at, 1018));
    }
    // MKDIR, DELETE con la conferma sulla calcolatrice
    CHECK(p.call(c, link::Type::MkDir, path("PICOCALC/NUOVA/DENTRO")).code == link::Code::Ok && fixture::there(p.fb, "PICOCALC/NUOVA/DENTRO"));
    p.user = [](Question q, const std::string&) { return q == Question::Delete ? Answer::No : Answer::Yes; };
    CHECK(p.call(c, link::Type::Delete, path("PICOCALC/NUOVA")).code == link::Code::Skip && fixture::there(p.fb, "PICOCALC/NUOVA"));
    p.user = [](Question, const std::string&) { return Answer::Yes; };
    CHECK(p.call(c, link::Type::Delete, path("PICOCALC/NUOVA")).code == link::Code::Ok && !fixture::there(p.fb, "PICOCALC/NUOVA") && p.asked.size() == 2);
    // Niente fuori da PICOCALC (Q17)
    for (const char* bad : {"SEGRETO.txt", "PICOCALC/../SEGRETO.txt", "/PICOCALC/PICT/A.bmp", "PICOCALC", "", "PICOCALC/.mainmem", "PICOCALC/A/", "PICOCALC//A", "PICOCALC/a:b", "PICOCALC/CON.txt"}) {
        auto q = path(bad);
        codec::Writer{q}.u32(0);
        CHECK(p.call(c, link::Type::Get, q).code == link::Code::Error);
        CHECK(p.call(c, link::Type::Delete, path(bad)).code == link::Code::Error);
        CHECK(p.call(c, link::Type::MkDir, path(bad)).code == link::Code::Error);
    }
    CHECK(fixture::get(p.fb, "SEGRETO.txt") == "fuori");
    CHECK(p.call(c, link::Type::End, {}).code == link::Code::Ok && p.rx->status() == link::Status::Done);
}
void resume() {
    Pair p;
    std::string body;
    for (int k = 0; k < 300 * 1024; ++k) body += static_cast<char>((k * 2654435761u) >> 13);
    fixture::put(p.fa, "PICOCALC/PICT/G.bmp", body);
    std::vector<link::Outgoing> out;
    (void)link::outgoingTree(p.fa, {"PICOCALC/PICT/G.bmp"}, out);
    p.receive(p.env());
    p.send(out);
    for (int i = 0; i < 100000 && p.rx->done() < 200 * 1024; ++i) p.turn();
    // Cavo staccato: niente ABORT. Chi riceve si chiude, poi si riprova da capo.
    p.rx.reset(); p.tx.reset(); p.a.inbox.clear(); p.b.inbox.clear();
    CHECK(!fixture::there(p.fb, "PICOCALC/PICT/G.bmp"));
    std::vector<files::Entry> part;
    CHECK(p.fb.list("PICOCALC/LINK", part) == Status::Ok && part.size() == 1 && part[0].size >= 190 * 1024);
    p.receive(p.env());
    p.send(out);
    p.run();
    CHECK(p.tx->status() == link::Status::Done && fixture::get(p.fb, "PICOCALC/PICT/G.bmp") == body);
    CHECK(p.rx->bytes() < 120 * 1024);                                          // solo la parte che mancava
    // Una parte diversa da quella che si manda: si ricomincia da zero.
    Pair q;
    fixture::put(q.fa, "PICOCALC/PICT/G.bmp", body);
    char name[40];
    std::snprintf(name, sizeof name, "PICOCALC/LINK/%08lX.part", static_cast<unsigned long>(storage::crc32(body.data(), body.size())));
    fixture::put(q.fb, name, std::string(100 * 1024, 'z'));
    q.receive(q.env());
    q.send(out);
    q.run();
    CHECK(q.tx->status() == link::Status::Done && fixture::get(q.fb, "PICOCALC/PICT/G.bmp") == body && q.rx->bytes() == body.size());
    // Lo stesso file c'e' gia': nessuna domanda, nessun dato.
    q.receive(q.env());
    q.send(out);
    q.run();
    CHECK(q.tx->status() == link::Status::Done && q.tx->skipped() == 1 && q.asked.empty() && q.rx->bytes() == 0);
    // Risposte perse e byte rovinati lungo il cavo: il trasferimento arriva uguale.
    Pair r;
    fixture::put(r.fa, "PICOCALC/PICT/G.bmp", body.substr(0, 40000));
    int n = 0;
    auto noise = [&n](std::vector<std::uint8_t>& b) { if (++n % 9 == 0) b.clear(); else if (n % 13 == 0 && !b.empty()) b[b.size() / 2] ^= 0x40; };
    r.a.corrupt = noise; r.b.corrupt = noise;
    out.clear();
    (void)link::outgoingTree(r.fa, {"PICOCALC/PICT/G.bmp"}, out);
    r.receive(r.env());
    r.send(out);
    r.run(2000000);
    CHECK(r.tx->status() == link::Status::Done && fixture::get(r.fb, "PICOCALC/PICT/G.bmp") == body.substr(0, 40000));
}
void v1Compatible() {
    // Lo strumento della v1.17.0 manda un pacchetto a una calcolatrice in RECV.
    Pair p;
    std::vector<link::Entry> e(1);
    e[0].path = "PICOCALC/SHEET/CONTI.pcsheet"; e[0].data.assign(5000, 3);
    const auto package = link::encodePackage(e);
    p.receive(p.env());
    link::Sender old(p.a, p.clock(), package, "VECCHIO");
    for (int i = 0; i < 10000 && old.status() == link::Status::Running; ++i) { step::Budget b(8, 0, nullptr); (void)old.step(b); p.turn(); }
    p.turn();
    CHECK(old.status() == link::Status::Done && p.rx->status() == link::Status::Done && p.rx->package() && p.rx->package()->package() == package && p.rx->package()->name() == "VECCHIO");
    // Un ricevitore v1 non risponde a HELLO: chi trasmette lo dice e l'app ripiega sul pacchetto.
    Pair q;
    link::Receiver v1(q.b, q.clock());
    q.send(items(*fixture::filled(), {{Kind::Matrix, 0}}));
    for (int i = 0; i < 2000 && q.tx->status() == link::Status::Running; ++i) { step::Budget b(8, 0, nullptr); (void)v1.step(b); q.turn(); }
    CHECK(q.tx->noPeer() && v1.status() == link::Status::Running && !v1.started());
}
void hostSession() {
    // Due PicoCalc: voci e file nella stessa sessione, in tutti e due i versi.
    Pair p;
    const auto src = fixture::filled();
    fixture::put(p.fa, "PICOCALC/CODE/C/ciao.c", "int main() {}");
    auto out = items(*src, {{Kind::List, 0}, {Kind::Matrix, 0}});
    CHECK(link::outgoingTree(p.fa, {"PICOCALC/CODE"}, out) == Status::Ok);
    p.receive(p.env());
    p.send(out);
    p.run();
    CHECK(p.tx->status() == link::Status::Done && p.tx->peer().board == "B" && p.rx->peer().board == "A" && p.wb.listNames[0] == "QTY" && fixture::get(p.fb, "PICOCALC/CODE/C/ciao.c") == "int main() {}");
    // La domanda sulla calcolatrice puo' durare quanto si vuole: chi invia aspetta.
    Pair q;
    q.wb.matrices.mat[0] = fixture::matrix(1, 1, 1);
    q.receive(q.env());
    q.send(items(*src, {{Kind::Matrix, 0}}));
    int wait = 0;
    for (int i = 0; i < 40000 && q.tx->status() == link::Status::Running; ++i) {
        q.now += 5;
        step::Budget x(8, 0, nullptr), y(8, 0, nullptr);
        (void)q.tx->step(x); (void)q.rx->step(y);
        if (q.rx->question() != Question::None && ++wait == 20000) q.rx->answer(Answer::Yes);
    }
    CHECK(wait >= 20000 && q.tx->status() == link::Status::Done && q.wb.matrices.mat[0].re == src->matrices.mat[0].re);
}
// ---------------------------------------------------------------- Examination
void examEnterSteps() {
    using exam::Press; using exam::Step;
    CHECK(exam::enterStep(Step::Guide, Press::F1) == Step::Confirm && exam::enterStep(Step::Guide, Press::Two) == Step::Guide && exam::enterStep(Step::Guide, Press::Exit) == Step::Cancelled);
    CHECK(exam::enterStep(Step::Confirm, Press::F1) == Step::Message && exam::enterStep(Step::Confirm, Press::F6) == Step::Cancelled);
    CHECK(exam::enterStep(Step::Message, Press::F1) == Step::Message && exam::enterStep(Step::Message, Press::Two) == Step::Started);   // solo il tasto 2
    CHECK(exam::enterStep(Step::Started, Press::Two) == Step::Started && exam::enterStep(Step::Started, Press::Exit) == Step::Finished);
}
void examKeptSettings() {
    const auto user = fixture::filled();
    user->settings.inputMode = Settings::InputMode::Line; user->settings.mixedFractions = true; user->settings.complex = ComplexMode::Polar; user->settings.display = {DisplayMode::Fix, 3};
    user->statistics.quartiles = stats::QuartileRule::OnData; user->system.message = sys::Language::English; user->system.menu = sys::Language::English;
    const auto e = std::make_unique<Workspace>();
    exam::makeWorkspace(*user, *e);
    CHECK(e->settings.inputMode == Settings::InputMode::Line && e->settings.mixedFractions && e->settings.angle == AngleMode::Degrees && e->settings.complex == ComplexMode::Polar);
    CHECK(e->settings.display.mode == DisplayMode::Fix && e->settings.display.digits == 3 && e->statistics.quartiles == stats::QuartileRule::OnData);
    CHECK(e->system.message == sys::Language::English && e->system.menu == sys::Language::English && e->system.battery == user->system.battery && e->system.exam);
    CHECK(e->settings.csvSeparator == ',' && e->settings.wifiPassword.empty() && e->settings.relayToken.empty() && e->system.userName.empty());
    for (const auto& i : mainmem::list(*e)) CHECK(i.item.kind == Kind::Setup || i.item.kind == Kind::Stat);   // nessun dato dell'utente
}
// Firmware intero con la flash simulata.
struct ExamRig : testrig::Rig {
    void request(app::Context::ExamRequest r) { fw.apps().context().examRequest = r; settle(); }
};
void examBackup() {
    { testrig::Rig first; first.ws() = std::move(*fixture::filled()); CHECK(first.fw.saveNow()); }
    std::vector<std::uint8_t> user;
    ExamRig r;
    user = mainmem::publicRecord(r.ws());
    r.request(app::Context::ExamRequest::Enter);
    CHECK(exam::active() && r.ws().matrices.mat[0].empty() && r.ws().system.exam);
    // I dati creati durante l'esame non toccano la flash.
    auto& flash = static_cast<storage::RamFlash&>(board::storageFlash());
    const std::size_t writes = flash.writes();
    r.ws().strings[0] = "dell'esame";
    r.fw.apps().context().markDirty();
    for (int i = 0; i < 20; ++i) { board::host::advance(1000); (void)r.fw.step(); }
    CHECK(flash.writes() == writes && !r.fw.saveNow());
    r.request(app::Context::ExamRequest::Exit);
    CHECK(!exam::active() && !r.ws().system.exam && r.ws().strings[0].empty() && mainmem::publicRecord(r.ws()) == user);   // com'era, byte per byte
    CHECK(r.ws().settings.wifiPassword == "segretissima");
    // Se il salvataggio non riesce non si entra.
    flash.failAfter(0);
    r.request(app::Context::ExamRequest::Enter);
    CHECK(!exam::active() && !r.ws().system.exam && r.error());
    r.closeError();
    flash.powerOn();
}
void examReboot() {
    { ExamRig r; r.ws().strings[0] = "utente"; r.request(app::Context::ExamRequest::Enter); r.ws().strings[0] = "esame"; board::host::advance(100'000); (void)r.fw.step(); }
    exam::setActive(false);
    ExamRig again;                                                              // riaccesa: ancora in Examination, dati persi, tempo da zero
    CHECK(exam::active() && again.ws().strings[0].empty() && again.fw.apps().context().examClock.elapsedMs() < 10'000);
    again.request(app::Context::ExamRequest::Exit);
    CHECK(!exam::active() && again.ws().strings[0] == "utente");
    ExamRig third;                                                              // e il segno non c'e' piu'
    CHECK(!exam::active() && third.ws().strings[0] == "utente");
}
void examBlockedModes() {
    using app::AppId;
    for (AppId a : {AppId::EActivity, AppId::Memory, AppId::Program, AppId::Python, AppId::AiChat, AppId::Conversion, AppId::Symbols, AppId::ECon4}) CHECK(!exam::allowed(a) && *exam::blockedReason(a));
    for (AppId a : {AppId::RunMatrix, AppId::Statistics, AppId::Graph, AppId::Table, AppId::Equation, AppId::Link, AppId::System, AppId::Distribution}) CHECK(exam::allowed(a) && !*exam::blockedReason(a));
    // v1.36.0: Geometry, Picture Plot e 3D Graph sono applicazioni aggiuntive (guida 3.60, β-1); fino
    // alla v1.35.0 erano permesse. Resta 3D Graph, solo nell'esame UK. Per tipo: parity_v1360_test.
    for (AppId a : {AppId::Geometry, AppId::PicturePlot, AppId::Graph3D}) CHECK(!exam::allowed(a) && *exam::blockedReason(a));
    CHECK(!exam::allowed(static_cast<AppId>(60)));                              // cio' che si aggiunge dopo nasce bloccato
}
void examCommands() {
    for (const char* bad : {"Vct A", "2*Vct B", "DotP(Vct A,Vct B)", "CrossP(Vct A,Vct B)", "UnitV(Vct A)", "Angle(Vct A,Vct B)", "Norm(Vct A)", "1\xE2\x86\x92" "A:A+1", "1+1\xE2\x97\xA2" "2", "1\n2", "vctans"}) CHECK(!exam::blockedCommand(bad).empty());
    for (const char* ok : {"", "1+2", "Mat A*Mat B", "norm_cd(0,1,1,0)", "List 1", "sin(30)", "normpd(1)", "\"a:b\"->Str 1", "arg(1+i)"}) CHECK(exam::blockedCommand(ok).empty());
}
void examNoStorage() {
    BoardPlatform p;
    exam::setActive(false);
    CHECK(p.files() != nullptr);
    exam::setActive(true);
    CHECK(p.files() == nullptr && p.chat() == nullptr && p.fetcher() == nullptr);   // un interruttore solo per tutte le modalita'
    exam::setActive(false);
    // Durante l'esame Link risponde solo a UNLOCK o a un invio.
    Pair q;
    link::Environment e = q.env();
    e.exam = true; e.ws = nullptr; e.fs = nullptr;
    q.receive(e);
    link::Caller c(q.a, q.clock());
    std::vector<std::uint8_t> h;
    link::encode(q.me("PC"), h);
    const auto r = q.call(c, link::Type::Hello, h);
    link::Hello peer;
    CHECK(link::decode(peer, r.data.data(), r.data.size()) && peer.caps == link::CapUnlock);
    for (auto t : {link::Type::List, link::Type::Get, link::Type::Delete, link::Type::Screen}) CHECK(starts(q.call(c, t, path("PICOCALC")).text(), "Examination"));
    CHECK(!q.rx->unlocked());
}
void examBlink() {
    int changes = 0;
    for (std::uint64_t t = 0; t < 10'000; t += 100) changes += exam::iconOn(t) != exam::iconOn(t + 100);
    int slow = 0;
    for (std::uint64_t t = exam::SlowBlinkMs; t < exam::SlowBlinkMs + 10'000; t += 100) slow += exam::iconOn(t) != exam::iconOn(t + 100);
    CHECK(changes == 20 && slow == 5);
}
void examPower() {
    power::Policy p;
    p.configure(30'000, exam::AutoOffMs);
    (void)p.key(0);
    CHECK(p.tick(3'599'999, false) != power::Action::Rest && p.tick(3'600'000, false) == power::Action::Rest);
    CHECK(power::offPath(false, true, true) == power::OffPath::Rest);           // mai lo spegnimento vero: i dati dell'esame resterebbero persi
}
void examElapsed() {
    exam::Clock c;
    c.start(0xFFFFFF00u);
    c.tick(0x100u);                                                             // giro del contatore dei millisecondi
    CHECK(c.elapsedMs() == 0x200u);
    CHECK_EQ_STR(exam::elapsedText(0), "00:00:00"); CHECK_EQ_STR(exam::elapsedText(3'723'999), "01:02:03"); CHECK_EQ_STR(exam::elapsedText(360'000'000), "100:00:00");
}
void examTwelveHours() {
    exam::Clock c;
    c.start(0);
    c.tick(exam::ExpiryMs - 1);
    CHECK(!c.expired());
    c.tick(exam::ExpiryMs);
    CHECK(c.expired());
    c.start(exam::ExpiryMs);                                                    // un riavvio o un RESET fa ripartire il conto
    CHECK(!c.expired());
}
void examUnlock() {
    for (int data = 0; data < 2; ++data) {
        Pair p;
        link::Environment e = p.env();
        e.exam = true; e.ws = nullptr; e.fs = nullptr;
        p.receive(e);
        link::Outgoing unlock;
        unlock.kind = link::Outgoing::Kind::Unlock;
        p.send(data ? items(*fixture::filled(), {{Kind::Matrix, 0}}) : std::vector<link::Outgoing>{unlock});
        p.run();
        CHECK(p.rx->unlocked() && p.rx->status() == link::Status::Done && p.wb.matrices.mat[0].empty());
        CHECK(data ? p.tx->status() == link::Status::Failed : p.tx->status() == link::Status::Done);
    }
}
} // namespace

int main() {
    board::init();
    cableRoles(); wakeupMachine(); captureNames(); noReceiver(); sendTree(); receivePlan(); receiveTimeout(); interrupted(); receiverFull(); errorNames();
    usbDialogRules(); mscBlocks(); mainMemNames(); mainMemExport(); mainMemNoRoom(); mainMemImport(); mainMemDeleted(); mainMemAdded(); saveF(); mainMemTooBig();
    mainMemAddin(); mainMemProgram(); mainMemUnsafe(); badCard();
    screenFrames(); hello(); sessionFiles(); resume(); v1Compatible(); hostSession();
    examEnterSteps(); examKeptSettings(); examBackup(); examReboot(); examBlockedModes(); examCommands(); examNoStorage(); examBlink(); examPower(); examElapsed(); examTwelveHours(); examUnlock();
    return testutil::finish("link_v2_test");
}
