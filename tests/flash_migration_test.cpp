// v1.23.0 (solo Pimoroni Pico Plus 2 W): copia dei file della flash interna
// (LittleFS della v1.9.0-v1.22.1) sulla microSD (src/flash_migration.cpp).
//
// La flash vecchia e' un modello NOR (storage::RamFlash) con la geometria del
// dispositivo (11 517 952 B a 0x401000); i file sono scritti con il
// LittleFsFileSystem della v1.22.1 (src/flash_fs.cpp, invariato), la microSD e'
// una RamFileSystem con i guasti (assente, piena, protetta, estratta, corrente
// tolta dopo n byte o all'n-esima operazione). Una voce per caso del §7.1 di
// docs/reports/ANALISI_FONTI_v1.23.0.md.
#include "app_rig.hpp"
#include "board_config.hpp"
#include "eactivity.hpp"
#include "file_store.hpp"
#include "flash_fs.hpp"
#include "flash_migration.hpp"
#include "legacy_fs.hpp"
#include "pict.hpp"
#include "storage.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include <algorithm>
#include <cstring>
#include <map>
#include <memory>
#include <random>
#include <string>
#include <vector>

using namespace fx;
using files::Status;
using fmig::Migration;
using fmig::Outcome;
using fmig::State;
namespace cfg = board::config;

namespace {
using Bytes = std::vector<std::uint8_t>;
Bytes bytes(const std::string& s) { return {s.begin(), s.end()}; }
Bytes pattern(std::size_t n, std::uint32_t seed) {
    Bytes b(n);
    std::mt19937 g(seed);
    for (auto& x : b) x = static_cast<std::uint8_t>(g());
    return b;
}

// Le due viste della scheda: sola lettura (il LittleFS) e i due settori del superblocco.
class ReadOnly final : public storage::FlashDevice {
public:
    explicit ReadOnly(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return b_.size(); }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return b_.read(o, d, n); }
    bool erase(std::size_t, std::size_t) override { ++writes; return false; }
    bool program(std::size_t, const void*, std::size_t) override { ++writes; return false; }
    int writes{0};
private:
    storage::FlashDevice& b_;
};
class Superblock final : public storage::FlashDevice {
public:
    explicit Superblock(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return cfg::kLegacyFsSuperblockBytes; }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return o + n <= size() && b_.read(o, d, n); }
    bool erase(std::size_t o, std::size_t n) override { ++erases; return !fail && o + n <= size() && b_.erase(o, n); }
    bool program(std::size_t, const void*, std::size_t) override { return false; }
    bool fail{false};
    int erases{0};
private:
    storage::FlashDevice& b_;
};
// SD protetta dall'interruttore: le letture vanno, ogni scrittura fallisce (FR_WRITE_PROTECTED).
class Protected final : public files::FileSystem {
public:
    explicit Protected(files::FileSystem& u) : u_(u) {}
    const char* name() const noexcept override { return u_.name(); }
    Status status() override { return u_.status(); }
    Status list(const std::string& d, std::vector<files::Entry>& o) override { return u_.list(d, o); }
    Status stat(const std::string& p, files::Entry& o) override { return u_.stat(p, o); }
    Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override { return u_.openRead(p, o); }
    Status openWrite(const std::string&, std::unique_ptr<files::Writer>&) override { return Status::IoError; }
    Status remove(const std::string&) override { return Status::IoError; }
    Status rename(const std::string&, const std::string&) override { return Status::IoError; }
    Status makeDirs(const std::string& p) override { files::Entry e; return u_.stat(p, e) == Status::Ok && e.directory ? Status::Ok : Status::IoError; }
    Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
private:
    files::FileSystem& u_;
};

Bytes readAll(files::FileSystem& fs, const std::string& path) {
    Bytes out;
    if (files::readAll(fs, path, out, 4u << 20) != Status::Ok) return bytes("<assente>");
    return out;
}
bool exists(files::FileSystem& fs, const std::string& path) { files::Entry e; return fs.stat(path, e) == Status::Ok; }
bool isDir(files::FileSystem& fs, const std::string& path) { files::Entry e; return fs.stat(path, e) == Status::Ok && e.directory; }
void put(files::FileSystem& fs, const std::string& path, const Bytes& data) {
    const auto slash = path.rfind('/');
    if (slash != std::string::npos) CHECK(fs.makeDirs(path.substr(0, slash)) == Status::Ok);
    CHECK(files::writeAtomic(fs, path, data.data(), data.size()) == Status::Ok);
}
// Nessun .tmp/.bak rimasto sulla SD (in nessuna cartella).
int leftovers(files::RamFileSystem& sd, const std::string& dir = "") {
    std::vector<files::Entry> es;
    if (sd.list(dir, es) != Status::Ok) return 0;
    int n = 0;
    for (const auto& e : es) {
        const std::string p = dir.empty() ? e.name : dir + "/" + e.name;
        if (e.directory) n += leftovers(sd, p);
        else if (files::hasExtension(e.name, ".tmp") || files::hasExtension(e.name, ".bak")) ++n;
    }
    return n;
}

// Il LittleFS della v1.22.1 con un insieme di file di tutte le modalita'.
struct OldFlash {
    storage::RamFlash flash{cfg::kLegacyFsSize};
    std::map<std::string, Bytes> files;                    // percorso -> contenuto
    std::vector<std::string> folders;
    void add(const std::string& path, Bytes data) {
        files::LittleFsFileSystem fs(flash);
        put(fs, path, data);
        files[path] = std::move(data);
    }
    void folder(const std::string& path) {
        files::LittleFsFileSystem fs(flash);
        CHECK(fs.makeDirs(path) == Status::Ok);
        folders.push_back(path);
    }
};
pict::Image solid(int w, int h, std::uint16_t color) {
    std::vector<std::uint16_t> px(static_cast<std::size_t>(w * h), color);
    pict::Image img;
    CHECK(pict::encode(px.data(), w, w, h, img));
    return img;
}
Bytes pictFile(std::uint16_t color) { return pict::serialize(solid(48, 24, color)); }
Bytes eactDoc(const std::string& picture) {
    eact::Document d;
    d.lines.push_back(eact::Line::textLine("Esperimento"));
    eact::Line l;
    l.kind = eact::LineKind::Picture;
    l.text = picture;
    d.lines.push_back(l);
    return files::encodeTypedFile(files::FileType::EActivity, eact::encode(d));
}
void standardSet(OldFlash& o) {
    o.add("PICOCALC/GRAPH/SINE.pcgraph", bytes("graph sine\n"));
    o.add("PICOCALC/PICT/IMG.pcpict", pictFile(0x001F));                    // blu nella flash
    o.add("PICOCALC/PICT/PICT03.pcpict", pictFile(0x07E0));
    o.add("PICOCALC/CAPT/CAP001.pcpict", pictFile(0xFFE0));
    o.add("PICOCALC/CSV/DATI.csv", bytes("1,2\r\n3,4\r\n"));
    o.add("PICOCALC/EACT/FISICA.pceact", eactDoc("IMG.pcpict"));
    o.add("PICOCALC/EACT/A/B/C/PROFONDO.pceact", eactDoc("CAP001.pcpict"));   // tre livelli sotto EACT
    o.folder("PICOCALC/EACT/VUOTA");                                         // cartella vuota
    o.add("PICOCALC/SHEET/CONTI.pcsheet", pattern(300, 1));
    o.add("PICOCALC/GEOM/TRIANG.pcgeo", pattern(500, 2));
    o.add("PICOCALC/PPLOT/PALLA.pcplot", pattern(200, 3));
    o.add("PICOCALC/DYNA/D1.pcdyna", pattern(60, 4));
    o.add("PICOCALC/RECUR/R1.pcrecur", pattern(60, 5));
    o.add("PICOCALC/CONIC/C1.pcconic", pattern(60, 6));
    o.add("PICOCALC/FIN/F1.pcfin", pattern(60, 7));
    o.add("PICOCALC/LINK/PACCO.pclink", pattern(5000, 8));
    o.add("PICOCALC/PROG/VECCHIO.pcprog", bytes("// pcprog: C\nint main(void) { return 0; }\n"));
    o.add("PICOCALC/PY/vecchio.py", bytes("print(1)\n"));
}

struct Run {
    OldFlash& old;
    files::FileSystem& sd;
    Workspace ws;
    ReadOnly ro{old.flash};
    Superblock sb{old.flash};
    std::unique_ptr<Migration> m;
    int saves{0};
    bool saveOk{true};
    explicit Run(OldFlash& o, files::FileSystem& s) : old(o), sd(s) { m = std::make_unique<Migration>(&ro, &sb); }
    State probe() { return m->probe(); }
    // Fino alla fine, a passi di `units` blocchi.
    Outcome go(bool abandon = false, std::size_t units = 3, int maxSteps = 200000) {
        if (m->start(sd, ws, [this]() { ++saves; return saveOk; }, abandon) != Status::Ok) return Outcome::None;
        for (int i = 0; i < maxSteps; ++i) {
            step::Budget b(units, 0, nullptr);
            if (m->step(b)) break;
        }
        return m->outcome();
    }
};
bool blank(storage::RamFlash& f, std::size_t from, std::size_t to) {
    for (std::size_t i = from; i < to; ++i) if (f.raw()[i] != 0xFF) return false;
    return true;
}
void checkAllCopied(OldFlash& o, files::FileSystem& sd) {
    for (const auto& [path, data] : o.files) ::testutil::report(readAll(sd, path) == data, "file copiato uguale", __FILE__, __LINE__, path);
    for (const auto& d : o.folders) ::testutil::report(isDir(sd, d), "cartella copiata", __FILE__, __LINE__, d);
}
} // namespace

int main() {
    // ================================================================ 1. copia completa, cartelle comprese
    {
        OldFlash o;
        standardSet(o);
        files::RamFileSystem sd(64u << 20);
        Run r(o, sd);
        CHECK(r.probe() == State::Pending);
        CHECK(r.m->files().size() == o.files.size() && r.m->problems().empty());
        CHECK(std::find(r.m->folders().begin(), r.m->folders().end(), "PICOCALC/EACT/A/B/C") != r.m->folders().end());
        const Bytes before = o.flash.raw();
        CHECK(r.go() == Outcome::Done);
        checkAllCopied(o, sd);
        CHECK(isDir(sd, "PICOCALC/EACT/VUOTA") && isDir(sd, "PICOCALC/EACT/A/B/C"));
        CHECK(leftovers(sd) == 0 && r.ro.writes == 0);                       // mai una scrittura nel LittleFS
        CHECK(r.ws.archive.migrated && r.ws.archive.copied == o.files.size() && r.ws.archive.identical == 0 &&
              r.ws.archive.conflicts == 0 && r.ws.archive.snapshot.empty() && r.saves == 1);
        // solo dopo il record: il superblocco (blocchi 0 e 1) e' cancellato, il resto e' intatto
        CHECK(blank(o.flash, 0, 8192));
        CHECK(std::equal(before.begin() + 8192, before.end(), o.flash.raw().begin() + 8192));
        CHECK(r.m->state() == State::Absent && r.probe() == State::Absent && r.m->legacyAreaFree());
        const Bytes report = readAll(sd, fmig::ReportFile);
        CHECK(std::string(report.begin(), report.end()).find("[copiato] PICOCALC/EACT/A/B/C/PROFONDO.pceact") != std::string::npos);
        // la v1.22.1 non monta piu' la flash: formatterebbe un LittleFS vuoto (ritorno alla v1.22.1, §6.6)
        files::LittleFsFileSystem back(o.flash);
        CHECK(back.status() == Status::Ok && back.formattedAtMount());
        std::vector<files::Entry> es;
        CHECK(back.list("", es) == Status::Ok && es.empty());
        // una nuova migrazione (file salvati dalla v1.22.1 dopo il ritorno) copia solo i file nuovi
        CHECK(files::writeAtomic(back, "NUOVO.csv", reinterpret_cast<const std::uint8_t*>("5\r\n"), 3) == Status::Ok);
        Run again(o, sd);
        CHECK(again.probe() == State::Pending && again.m->files().size() == 1);
        CHECK(again.go() == Outcome::Done && readAll(sd, "NUOVO.csv") == bytes("5\r\n") && again.ws.archive.copied == 1);
        CHECK(readAll(sd, "PICOCALC/GRAPH/SINE.pcgraph") == bytes("graph sine\n"));
    }
    // ================================================================ 2. ripetuta: tutto uguale, niente doppioni
    {
        OldFlash o;
        standardSet(o);
        files::RamFileSystem sd(64u << 20);
        for (const auto& [p, d] : o.files) put(sd, p, d);                   // gia' copiati (riavvio dopo la copia)
        Run r(o, sd);
        CHECK(r.probe() == State::Pending);
        const std::size_t used = sd.used();
        CHECK(r.go() == Outcome::Done);
        CHECK(r.ws.archive.copied == 0 && r.ws.archive.identical == o.files.size() && r.ws.archive.conflicts == 0);
        CHECK(!exists(sd, "PICOCALC/FLASHOLD"));
        CHECK(sd.used() <= used + 64 * 1024);                                 // solo il rapporto
    }
    // ================================================================ 3. conflitti: la SD vince, copia completa in FLASHOLD
    {
        OldFlash o;
        standardSet(o);
        files::RamFileSystem sd(64u << 20);
        const Bytes red = pictFile(0xF800);
        put(sd, "PICOCALC/PICT/IMG.pcpict", red);                             // stesso nome, contenuto diverso
        put(sd, "PICOCALC/GRAPH/SINE.pcgraph", bytes("graph sine\n"));          // stesso contenuto
        Run r(o, sd);
        r.ws.graph.project = "SINE";                                         // non in conflitto: resta
        r.ws.graph.overlay = "PICOCALC/PICT/IMG.pcpict";                     // in conflitto: va nella copia
        CHECK(r.probe() == State::Pending && r.go() == Outcome::Done);
        CHECK(readAll(sd, "PICOCALC/PICT/IMG.pcpict") == red);               // la SD intatta
        // E5: le due immagini hanno lo stesso CRC-32 (finiscono con il proprio CRC:
        // residuo 0x2144DF1C), ma sono diverse: il confronto e' sui byte
        {
            const Bytes blue = o.files["PICOCALC/PICT/IMG.pcpict"];
            CHECK(blue.size() == red.size() && blue != red);
            CHECK(storage::crc32(blue.data(), blue.size()) == 0x2144DF1Cu && storage::crc32(red.data(), red.size()) == 0x2144DF1Cu);
        }
        CHECK(r.ws.archive.conflicts == 1 && r.ws.archive.identical == 1 && r.ws.archive.snapshot == "FLASHOLD");
        CHECK(files::validName(r.ws.archive.snapshot, 8));
        // tutti i file della flash nella copia, con la stessa struttura e gli stessi nomi
        for (const auto& [path, data] : o.files)
            ::testutil::report(readAll(sd, fmig::snapshotPath("FLASHOLD", path)) == data, "copia completa", __FILE__, __LINE__, path);
        CHECK(isDir(sd, "PICOCALC/FLASHOLD/EACT/VUOTA") && isDir(sd, "PICOCALC/FLASHOLD/EACT/A/B/C"));
        // i file senza conflitto anche nel loro percorso; nessun file rinominato
        CHECK(readAll(sd, "PICOCALC/EACT/FISICA.pceact") == o.files["PICOCALC/EACT/FISICA.pceact"]);
        std::vector<files::Entry> es;
        CHECK(sd.list("PICOCALC/PICT", es) == Status::Ok && es.size() == 2);   // IMG (della SD) e PICT03
        CHECK(r.ws.graph.project == "SINE" && r.ws.graph.overlay == "PICOCALC/FLASHOLD/PICT/IMG.pcpict");
        CHECK(leftovers(sd) == 0);
    }
    // ================================================================ 4. FLASHOLD gia' usata da altri file: FLASHOL1
    {
        OldFlash o;
        o.add("PICOCALC/CSV/A.csv", bytes("1\r\n"));
        files::RamFileSystem sd(16u << 20);
        put(sd, "PICOCALC/CSV/A.csv", bytes("2\r\n"));
        put(sd, "PICOCALC/FLASHOLD/CSV/A.csv", bytes("3\r\n"));               // di un'altra migrazione
        Run r(o, sd);
        CHECK(r.probe() == State::Pending && r.go() == Outcome::Done);
        CHECK(r.ws.archive.snapshot == "FLASHOL1" && readAll(sd, "PICOCALC/FLASHOL1/CSV/A.csv") == bytes("1\r\n"));
        CHECK(readAll(sd, "PICOCALC/FLASHOLD/CSV/A.csv") == bytes("3\r\n") && readAll(sd, "PICOCALC/CSV/A.csv") == bytes("2\r\n"));
        // una cartella della flash che sulla SD e' un file: i suoi file sono conflitti
        OldFlash o2;
        o2.add("PICOCALC/X/F.csv", bytes("9\r\n"));
        files::RamFileSystem sd2(16u << 20);
        put(sd2, "PICOCALC/X", bytes("un file"));
        Run r2(o2, sd2);
        CHECK(r2.probe() == State::Pending && r2.go() == Outcome::Done);
        CHECK(readAll(sd2, "PICOCALC/X") == bytes("un file") && readAll(sd2, "PICOCALC/FLASHOLD/X/F.csv") == bytes("9\r\n"));
    }
    // ================================================================ 5. corrente tolta a ogni operazione della SD
    {
        OldFlash o;
        standardSet(o);
        const Bytes pre = bytes("della SD");
        int cuts = 0, rounds = 0;
        for (int n = 1; n < 400; n += 1) {
            files::RamFileSystem sd(64u << 20);
            put(sd, "PICOCALC/PICT/IMG.pcpict", pre);                         // un conflitto: anche FLASHOLD
            OldFlash copy;
            copy.flash.raw() = o.flash.raw();
            copy.files = o.files; copy.folders = o.folders;
            {
                Run r(copy, sd);
                CHECK(r.probe() == State::Pending);
                sd.failOperation(n);                                          // l'n-esima scrittura fallisce...
                const Outcome out = r.go();
                if (out == Outcome::Done) { ++rounds; continue; }            // n oltre l'ultima operazione
                ++cuts;
                CHECK(!r.ws.archive.migrated && !blank(copy.flash, 0, 8192));  // ...prima del record: nulla e' perso
            }
            sd.powerOn();                                                     // riavvio
            Run again(copy, sd);
            CHECK(again.probe() == State::Pending && again.go() == Outcome::Done);
            CHECK(readAll(sd, "PICOCALC/PICT/IMG.pcpict") == pre && again.ws.archive.snapshot == "FLASHOLD");
            for (const auto& [path, data] : copy.files) {
                if (path != "PICOCALC/PICT/IMG.pcpict") ::testutil::report(readAll(sd, path) == data, "dopo il riavvio", __FILE__, __LINE__, path);
                ::testutil::report(readAll(sd, fmig::snapshotPath("FLASHOLD", path)) == data, "copia dopo il riavvio", __FILE__, __LINE__, path);
            }
            CHECK(leftovers(sd) == 0 && !exists(sd, "PICOCALC/FLASHOL1"));     // nessun doppione
            if (rounds) break;
        }
        CHECK(cuts > 50);
        // e dopo n byte scritti (scrittura troncata a meta')
        int byteCuts = 0;
        for (std::size_t budget = 50; budget < 30000; budget += 397) {
            files::RamFileSystem sd(64u << 20);
            OldFlash copy;
            copy.flash.raw() = o.flash.raw();
            copy.files = o.files; copy.folders = o.folders;
            {
                Run r(copy, sd);
                CHECK(r.probe() == State::Pending);
                sd.failAfterBytes(budget);
                if (r.go() == Outcome::Done) { checkAllCopied(copy, sd); continue; }   // il taglio dopo la fine
                ++byteCuts;
                CHECK(!r.ws.archive.migrated && !blank(copy.flash, 0, 8192));
            }
            sd.powerOn();
            Run again(copy, sd);
            CHECK(again.probe() == State::Pending && again.go() == Outcome::Done);
            checkAllCopied(copy, sd);
            CHECK(leftovers(sd) == 0);
        }
        CHECK(byteCuts > 20);
    }
    // ================================================================ 6. record non salvato, superblocco non cancellato
    {
        OldFlash o;
        standardSet(o);
        files::RamFileSystem sd(64u << 20);
        {
            Run r(o, sd);
            r.saveOk = false;                                                 // corrente tolta durante il record
            CHECK(r.probe() == State::Pending && r.go() == Outcome::RecordFailed);
            CHECK(!blank(o.flash, 0, 8192) && r.sb.erases == 0);             // il superblocco solo dopo il record
        }
        {
            Run r(o, sd);
            r.sb.fail = true;                                                 // corrente tolta tra record e superblocco
            CHECK(r.probe() == State::Pending && r.go() == Outcome::Done);
            CHECK(r.ws.archive.migrated && r.ws.archive.identical == o.files.size() && r.m->state() == State::Pending);
            CHECK(!r.m->message().empty());
        }
        Run r(o, sd);
        CHECK(r.probe() == State::Pending && r.go() == Outcome::Done && r.m->state() == State::Absent && blank(o.flash, 0, 8192));
        CHECK(r.ws.archive.copied == 0 && leftovers(sd) == 0);
    }
    // ================================================================ 7. SD assente, piena, protetta, estratta a meta'
    {
        OldFlash o;
        standardSet(o);
        o.add("PICOCALC/PICT/GRANDE.pcpict", pattern(1u << 20, 9));           // immagine da 1 MB
        files::RamFileSystem sd(64u << 20);
        const Bytes before = o.flash.raw();
        {
            sd.setPresent(false);
            Run r(o, sd);
            CHECK(r.probe() == State::Pending && r.go() == Outcome::NoCard);
            CHECK(r.m->message().find("inserire la microSD") != std::string::npos && !r.ws.archive.migrated);
            sd.setPresent(true);
        }
        {
            sd.setCapacity(200u * 1024u);                                     // piena prima di cominciare
            Run r(o, sd);
            CHECK(r.probe() == State::Pending && r.go() == Outcome::Full);
            CHECK(r.m->message().find("microSD piena") != std::string::npos && sd.used() == 0);
            sd.setCapacity(64u << 20);
        }
        {
            Protected locked(sd);
            Run r(o, locked);
            CHECK(r.probe() == State::Pending && r.go() == Outcome::WriteProtected);
            CHECK(r.m->message().find("protetta in scrittura") != std::string::npos);
        }
        {
            Run r(o, sd);                                                     // estratta a meta' (dentro l'immagine grande)
            CHECK(r.probe() == State::Pending);
            CHECK(r.m->start(sd, r.ws, [] { return true; }) == Status::Ok);
            int steps = 0;
            for (; steps < 100000; ++steps) {
                step::Budget b(4, 0, nullptr);
                if (r.m->step(b)) break;
                if (r.m->current() == "PICOCALC/PICT/GRANDE.pcpict" && exists(sd, "PICOCALC/PICT/GRANDE.pcpict.tmp")) {
                    files::Entry e;
                    if (sd.stat("PICOCALC/PICT/GRANDE.pcpict.tmp", e) == Status::Ok && e.size > 300000) sd.setPresent(false);
                }
            }
            CHECK(r.m->outcome() == Outcome::NoCard && !r.ws.archive.migrated);
            sd.setPresent(true);
            CHECK(exists(sd, "PICOCALC/PICT/GRANDE.pcpict.tmp") && !exists(sd, "PICOCALC/PICT/GRANDE.pcpict"));   // mai il nome a un file parziale
        }
        {
            Run r(o, sd);                                                     // piena a meta' dell'immagine grande
            CHECK(r.probe() == State::Pending);
            CHECK(r.m->start(sd, r.ws, [] { return true; }) == Status::Ok);
            bool restarted = false;                                           // il .tmp rimasto dall'estrazione si toglie prima
            for (int steps = 0; steps < 100000; ++steps) {
                step::Budget b(4, 0, nullptr);
                if (r.m->step(b)) break;
                files::Entry e;
                const bool tmp = sd.stat("PICOCALC/PICT/GRANDE.pcpict.tmp", e) == Status::Ok;
                if (!tmp || e.size < 100000) restarted = true;
                if (restarted && tmp && e.size > 200000) sd.setCapacity(sd.used());
            }
            CHECK(r.m->outcome() == Outcome::Full && r.m->message().find("microSD piena") != std::string::npos);
            CHECK(!exists(sd, "PICOCALC/PICT/GRANDE.pcpict") && leftovers(sd) == 0);   // nessun file parziale
            sd.setCapacity(64u << 20);
        }
        CHECK(o.flash.raw() == before);                                       // la flash non e' mai cambiata
        Run r(o, sd);
        CHECK(r.probe() == State::Pending && r.go(false, 16) == Outcome::Done);
        checkAllCopied(o, sd);
        CHECK(leftovers(sd) == 0 && blank(o.flash, 0, 8192));
    }
    // ================================================================ 8. LittleFS vuoto, mai formattato, corrotto
    {
        {   // mai formattato (modulo che non ha mai avuto la v1.9.0-v1.22.1)
            storage::RamFlash flash(cfg::kLegacyFsSize);
            ReadOnly ro(flash);
            Superblock sb(flash);
            Migration m(&ro, &sb);
            CHECK(m.probe() == State::Absent && m.legacyAreaFree() && sb.erases == 0);
            Migration none(nullptr, nullptr);
            CHECK(none.probe() == State::NoRegion && none.legacyAreaFree());   // regione spenta (UF2 sbagliato)
        }
        {   // formattato e vuoto (DIAG INT della v1.22.1)
            OldFlash o;
            o.folder("PICOCALC");
            files::RamFileSystem sd(16u << 20);
            Run r(o, sd);
            CHECK(r.probe() == State::Pending && r.m->files().empty());
            CHECK(r.go() == Outcome::Done && isDir(sd, "PICOCALC") && r.m->state() == State::Absent);
        }
        {   // superblocco rovinato: nessuna formattazione, i dati restano
            OldFlash o;
            standardSet(o);
            for (std::size_t i = 0; i < 8192; i += 37) o.flash.raw()[i] = static_cast<std::uint8_t>(i * 7 + 1);
            const Bytes before = o.flash.raw();
            files::RamFileSystem sd(16u << 20);
            Run r(o, sd);
            CHECK(r.probe() == State::Unreadable && !r.m->legacyAreaFree());
            CHECK(o.flash.raw() == before && r.ro.writes == 0);
            CHECK(r.m->start(sd, r.ws, [] { return true; }) == Status::NotSupported);
            CHECK(fmig::bootNotice(*r.m, &sd).find("illeggibile") != std::string::npos);
            CHECK(r.m->abandonUnreadable(r.ws, [] { return true; }));        // CONCLUDI con conferma
            CHECK(r.m->state() == State::Absent && blank(o.flash, 0, 8192) && r.ws.archive.migrated && r.ws.archive.abandoned == 1);
        }
        {   // un file con un blocco rovinato: gli altri si copiano, quello si segnala
            OldFlash o;
            o.add("PICOCALC/CSV/BUONO.csv", bytes("1\r\n"));
            const Bytes big = pattern(64 * 1024, 11);
            o.add("PICOCALC/PICT/ROTTO.pcpict", big);
            // il blocco dei dati che contiene l'inizio del file grande: si trova cercandolo
            std::size_t hit = std::string::npos;
            for (std::size_t blk = 2; blk < o.flash.size() / 4096 && hit == std::string::npos; ++blk)
                if (std::memcmp(o.flash.raw().data() + blk * 4096, big.data(), 64) == 0) hit = blk;
            CHECK(hit != std::string::npos);
            if (hit != std::string::npos) for (std::size_t i = 0; i < 4096; ++i) o.flash.raw()[hit * 4096 + i] ^= 0x5A;
            files::RamFileSystem sd(16u << 20);
            Run r(o, sd);
            CHECK(r.probe() == State::Pending);
            const Outcome out = r.go();
            // LittleFS non ha CRC sui dati: la lettura riesce ma i byte sono diversi; la
            // copia e' quella della flash com'e' (la SD non perde nulla). Se invece la
            // catena dei blocchi e' rotta il file e' illeggibile e serve la conferma.
            CHECK(out == Outcome::Done || out == Outcome::NeedsConfirm);
            CHECK(readAll(sd, "PICOCALC/CSV/BUONO.csv") == bytes("1\r\n"));
            if (out == Outcome::NeedsConfirm) {
                CHECK(!r.ws.archive.migrated && !blank(o.flash, 0, 8192));
                CHECK(r.go(true) == Outcome::Done && r.ws.archive.abandoned >= 1);
            }
        }
        {   // una cartella con la catena di metadati rotta: illeggibile, conferma
            OldFlash o;
            o.add("PICOCALC/CSV/BUONO.csv", bytes("1\r\n"));
            o.add("PICOCALC/GRAPH/G.pcgraph", bytes("g\n"));
            files::RamFileSystem sd(16u << 20);
            ReadOnly ro(o.flash);
            fmig::LegacyFs lf(ro);
            CHECK(lf.mount() == fmig::LegacyFs::Mount::Ok);
            Run r(o, sd);
            CHECK(r.probe() == State::Pending && r.m->files().size() == 2);
        }
    }
    // ================================================================ 9. salvataggi interrotti della v1.22.1 (.tmp/.bak)
    {
        OldFlash o;
        {
            files::LittleFsFileSystem fs(o.flash);
            CHECK(fs.makeDirs("PICOCALC/CSV") == Status::Ok);
            auto raw = [&](const std::string& p, const std::string& d) {
                std::unique_ptr<files::Writer> w;
                CHECK(fs.openWrite(p, w) == Status::Ok && w->write(d.data(), d.size()) == Status::Ok && w->close() == Status::Ok);
            };
            raw("PICOCALC/CSV/A.csv.tmp", "nuovo A");          // .tmp verificato + .bak, senza il file: vale il .tmp
            raw("PICOCALC/CSV/A.csv.bak", "vecchio A");
            raw("PICOCALC/CSV/B.csv.tmp", "parziale B");       // solo .tmp: salvataggio nuovo non finito
            raw("PICOCALC/CSV/C.csv.bak", "vecchio C");        // solo .bak: il file vecchio torna
            raw("PICOCALC/CSV/D.csv", "D");                    // file con il suo .bak: vale il file
            raw("PICOCALC/CSV/D.csv.bak", "vecchio D");
        }
        files::RamFileSystem sd(16u << 20);
        Run r(o, sd);
        CHECK(r.probe() == State::Pending && r.m->files().size() == 3);
        CHECK(r.go() == Outcome::Done);
        CHECK(readAll(sd, "PICOCALC/CSV/A.csv") == bytes("nuovo A") && readAll(sd, "PICOCALC/CSV/C.csv") == bytes("vecchio C") &&
              readAll(sd, "PICOCALC/CSV/D.csv") == bytes("D"));
        CHECK(!exists(sd, "PICOCALC/CSV/B.csv") && leftovers(sd) == 0);
    }
    // ================================================================ 10. riferimenti del record ai file in conflitto (D9)
    {
        Workspace ws;
        ws.graph.project = "SINE";
        ws.graph.overlay = "PICOCALC/CAPT/CAP001.pcpict";
        ws.graph.settings.backgroundFile = "PICOCALC/PICT/sfondi/BG.pcpict";
        ws.eactivity.folder = "A/B";
        ws.eactivity.lastFile = "DOC.pceact";
        ws.sheet.file = "CONTI.pcsheet";
        ws.geometry.file = "TRIANG";
        ws.pictplot.file = "PALLA.pcplot";
        fmig::adjustReferences(ws, {"picocalc/graph/sine.pcgraph", "PICOCALC/CAPT/CAP001.pcpict", "PICOCALC/PICT/SFONDI/BG.pcpict",
                                    "PICOCALC/EACT/A/B/DOC.pceact", "PICOCALC/SHEET/CONTI.pcsheet", "PICOCALC/GEOM/TRIANG.pcgeo",
                                    "PICOCALC/PPLOT/PALLA.pcplot"},
                               "FLASHOLD");
        CHECK(ws.graph.project.empty() && ws.graph.projectModified);         // SAVE chiede il nome
        CHECK(ws.graph.overlay == "PICOCALC/FLASHOLD/CAPT/CAP001.pcpict");
        CHECK(ws.graph.settings.backgroundFile == "PICOCALC/FLASHOLD/PICT/sfondi/BG.pcpict");
        CHECK(ws.eactivity.lastFile.empty() && ws.eactivity.folder == "A/B");
        CHECK(ws.sheet.file.empty() && ws.geometry.file.empty() && ws.pictplot.file.empty());
        CHECK(fmig::snapshotPath("FLASHOLD", "PICOCALC") == "PICOCALC/FLASHOLD" && fmig::snapshotPath("FLASHOLD", "ALTRO.txt") == "PICOCALC/FLASHOLD/ROOT/ALTRO.txt");
        // sezione 0x0001 del record: andata e ritorno; una versione vecchia la conserva intatta
        ws.archive = ArchiveState{true, 3, 2, 1, 0, 5, "FLASHOLD", 0x12345678u};
        const auto blob = serializeWorkspace(ws);
        Workspace back;
        CHECK(deserializeWorkspace(blob.data(), blob.size(), back) && back.archive == ws.archive);
        ws.archive.snapshot = "NO/VALID";
        const auto bad = serializeWorkspace(ws);
        Workspace iso;
        CHECK(deserializeWorkspace(bad.data(), bad.size(), iso) && !iso.archive.migrated);   // sezione isolata
        CHECK(std::find(iso.damagedSections.begin(), iso.damagedSections.end(), 0x0001) != iso.damagedSections.end());
    }
    // ================================================================ 12. E5: la verifica della copia confronta i byte
    {
        // Una SD che rilegge il .tmp con un'altra immagine della stessa lunghezza (stesso
        // CRC-32, anche con un seme): la verifica deve fallire e il file non prende il nome.
        class Lying final : public files::FileSystem {
        public:
            Lying(files::FileSystem& u, Bytes other) : u_(u), other_(std::move(other)) {}
            const char* name() const noexcept override { return u_.name(); }
            Status status() override { return u_.status(); }
            Status list(const std::string& d, std::vector<files::Entry>& o) override { return u_.list(d, o); }
            Status stat(const std::string& p, files::Entry& o) override { return u_.stat(p, o); }
            Status openRead(const std::string& p, std::unique_ptr<files::Reader>& o) override {
                if (!files::hasExtension(p, ".tmp")) return u_.openRead(p, o);
                class R final : public files::Reader {
                public:
                    explicit R(Bytes b) : b_(std::move(b)) {}
                    Status read(void* d, std::size_t n, std::size_t& got) override {
                        got = std::min(n, b_.size() - pos_);
                        std::memcpy(d, b_.data() + pos_, got);
                        pos_ += got;
                        return Status::Ok;
                    }
                private:
                    Bytes b_;
                    std::size_t pos_{0};
                };
                o = std::make_unique<R>(other_);
                return Status::Ok;
            }
            Status openWrite(const std::string& p, std::unique_ptr<files::Writer>& o) override { return u_.openWrite(p, o); }
            Status remove(const std::string& p) override { return u_.remove(p); }
            Status rename(const std::string& a, const std::string& b) override { return u_.rename(a, b); }
            Status makeDirs(const std::string& p) override { return u_.makeDirs(p); }
            Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
        private:
            files::FileSystem& u_;
            Bytes other_;
        };
        OldFlash o;
        o.add("PICOCALC/PICT/IMG.pcpict", pictFile(0x001F));
        const Bytes red = pictFile(0xF800);
        CHECK(red.size() == o.files["PICOCALC/PICT/IMG.pcpict"].size());
        files::RamFileSystem sd(16u << 20);
        Lying lying(sd, red);
        Run r(o, lying);
        CHECK(r.probe() == State::Pending && r.go() == Outcome::IoError);
        CHECK(r.m->message().find("byte diversi") != std::string::npos);
        CHECK(!exists(sd, "PICOCALC/PICT/IMG.pcpict") && leftovers(sd) == 0 && !r.ws.archive.migrated && !blank(o.flash, 0, 8192));
        Run ok(o, sd);
        CHECK(ok.probe() == State::Pending && ok.go() == Outcome::Done && readAll(sd, "PICOCALC/PICT/IMG.pcpict") == o.files["PICOCALC/PICT/IMG.pcpict"]);
    }
#if !FXAI_SERVICE_OLDFLASH   // v1.24.0: all'avvio vale l'avviso in sola lettura (old_flash_test); file tolto nella fase 2
    // ================================================================ 11. dal firmware: avvio, eActivity nella cartella dei conflitti
    {
        board::init();
        storage::RecordStore(board::storageFlash()).eraseAll();
        auto& card = static_cast<files::RamFileSystem&>(board::host::ramCard());
        auto& model = board::host::legacyFileFlashModel();
        {
            files::LittleFsFileSystem fs(model);                              // la flash della v1.22.1
            put(fs, "PICOCALC/PICT/IMG.pcpict", pictFile(0x001F));            // blu
            put(fs, "PICOCALC/EACT/FISICA.pceact", eactDoc("IMG.pcpict"));
            put(fs, "PICOCALC/CSV/DATI.csv", bytes("1\r\n"));
        }
        put(card, "PICOCALC/PICT/IMG.pcpict", pictFile(0xF800));              // rosso sulla SD: conflitto
        // senza SD all'avvio: avviso, niente copia, flash intatta
        card.setPresent(false);
        const Bytes before = model.raw();
        {
            testrig::Rig r;
            CHECK(r.error() && r.errorTitle() == "Storage ERROR" && r.errorDetail().find("inserire la microSD") != std::string::npos);
            CHECK(r.fw.migration() && r.fw.migration()->state() == State::Pending && model.raw() == before);
            r.closeError();
            // le modalita' restano usabili e senza SD dicono di inserirla
            r.type("2");
            r.key(pckey::F8); r.key(pckey::Enter);                              // Statistics > CSV LOAD
            CHECK(r.error() && r.errorTitle() == "Storage ERROR" && r.errorDetail().find("inserire la microSD") != std::string::npos);
            r.closeError(); r.home();
            // la SD compare nel menu principale: la copia parte da sola (controllo ogni 2 s)
            card.setPresent(true);
            board::host::advance(2500);
            r.settle();
            CHECK(r.fw.migration()->state() == State::Absent && r.ws().archive.migrated && r.ws().archive.snapshot == "FLASHOLD");
            CHECK(readAll(card, "PICOCALC/CSV/DATI.csv") == bytes("1\r\n") && readAll(card, "PICOCALC/PICT/IMG.pcpict") == pictFile(0xF800));
            r.key(pckey::Esc);                                                  // chiude SYSTEM > FLASH
            CHECK(r.fw.apps().activeId() == app::AppId::MainMenu);
            // eActivity: [FLASHOLD] apre il documento della flash con la sua immagine (blu)
            r.type("3");
            auto* ea = r.active<app::EActivityApp>();
            CHECK(ea != nullptr);
            int idx = -1;
            for (std::size_t i = 0; ea && i < ea->items().size(); ++i) if (ea->items()[i].name == "[FLASHOLD]") idx = static_cast<int>(i);
            CHECK(idx >= 0);
            for (int i = 0; i < idx; ++i) r.key(pckey::Down);
            r.key(pckey::Enter);                                                // entra nella copia
            CHECK(r.fw.apps().context().fileRoot() == "PICOCALC/FLASHOLD");
            r.key(pckey::Enter);                                                // FISICA
            r.fw.draw(board::graphics());
            auto count = [](std::uint16_t color) {
                int n = 0;
                const gfx::Canvas& c = board::graphics();
                for (int y = 0; y < 320; ++y) for (int x = 0; x < 320; ++x) n += c.getPixel(x, y) == color;
                return n;
            };
            CHECK(!r.error() && count(0x001F) > 200 && count(0xF800) == 0);     // l'immagine della flash
            // nelle altre modalita' la SD e' quella normale
            r.home();
            CHECK(!r.fw.apps().context().fileRootActive());
            // di nuovo in eActivity con il documento aperto: EXIT, poi EXIT torna alla radice principale
            r.type("3");
            r.key(pckey::Esc); r.closeError();
            if (r.fw.apps().context().fileRoot() != "") r.key(pckey::Esc);
            CHECK(r.fw.apps().context().fileRoot().empty());
            r.home();
        }
        // lo stesso documento nella cartella principale mostra l'immagine della SD (rossa)
        {
            testrig::Rig r;
            CHECK(!r.error() && r.fw.migration()->state() == State::Absent);
            r.type("3");
            auto* ea = r.active<app::EActivityApp>();
            int idx = -1;
            for (std::size_t i = 0; ea && i < ea->items().size(); ++i) if (ea->items()[i].name == "FISICA") idx = static_cast<int>(i);
            CHECK(idx >= 0);
            for (int i = 0; i < idx; ++i) r.key(pckey::Down);
            r.key(pckey::Enter);
            r.fw.draw(board::graphics());
            int red = 0;
            for (int y = 0; y < 320; ++y) for (int x = 0; x < 320; ++x) red += board::graphics().getPixel(x, y) == 0xF800;
            CHECK(red > 200);
            r.key(pckey::Esc); r.closeError(); r.home();
        }
        CHECK(model.erase(0, model.size()));
    }
#endif
    // ================================================================ 13. E10: un file e una cartella con lo stesso nome
    {
        // writeAtomic non mette mai un file al posto di una cartella (prima la spostava,
        // con tutto il contenuto, in <nome>.bak); sulla SD le cartelle le crea anche il PC
        files::RamFileSystem sd(16u << 20);
        put(sd, "PICOCALC/GRAPH/SINE.pcgraph/K.txt", bytes("del PC"));
        const Bytes g = bytes("graph");
        CHECK(files::writeAtomic(sd, "PICOCALC/GRAPH/SINE.pcgraph", g.data(), g.size()) == Status::Exists);
        CHECK(isDir(sd, "PICOCALC/GRAPH/SINE.pcgraph") && readAll(sd, "PICOCALC/GRAPH/SINE.pcgraph/K.txt") == bytes("del PC"));
        CHECK(!exists(sd, "PICOCALC/GRAPH/SINE.pcgraph.bak") && !exists(sd, "PICOCALC/GRAPH/SINE.pcgraph.tmp"));
        // cartelle con il nome di un .tmp o di un .bak: recover() e writeAtomic non le toccano
        CHECK(sd.makeDirs("PICOCALC/CSV/L.csv.tmp") == Status::Ok && sd.makeDirs("PICOCALC/CSV/L.csv.bak") == Status::Ok);
        CHECK(files::writeAtomic(sd, "PICOCALC/CSV/L.csv", g.data(), g.size()) != Status::Ok);
        CHECK(files::recover(sd, "PICOCALC/CSV") == Status::Ok);
        CHECK(isDir(sd, "PICOCALC/CSV/L.csv.tmp") && isDir(sd, "PICOCALC/CSV/L.csv.bak") && !exists(sd, "PICOCALC/CSV/L.csv"));
        put(sd, "PICOCALC/CSV/M.csv", bytes("1\r\n"));
        CHECK(sd.makeDirs("PICOCALC/CSV/M.csv.bak") == Status::Ok);                 // vuota: non si cancella
        CHECK(files::writeAtomic(sd, "PICOCALC/CSV/M.csv", g.data(), g.size()) != Status::Ok);
        CHECK(isDir(sd, "PICOCALC/CSV/M.csv.bak") && readAll(sd, "PICOCALC/CSV/M.csv") == bytes("1\r\n") && leftovers(sd) == 0);

        auto oldFlash = [](OldFlash& o) {
            o.add("PICOCALC/GRAPH/SINE.pcgraph", bytes("graph sine\n"));
            o.add("PICOCALC/CSV/L.csv", bytes("1\r\n"));
            // lo stato che la v1.22.1 poteva lasciare salvando il file B nel posto della
            // cartella B: la cartella spostata in B.bak (non vuota, non tolta) e il file B
            o.add("PICOCALC/EACT/B.bak/C/N.pceact", eactDoc("IMG.pcpict"));
            o.add("PICOCALC/EACT/B", bytes("file B"));
        };
        // migrazione: una cartella della SD al posto di un file della flash e' un conflitto
        {
            OldFlash o;
            oldFlash(o);
            files::RamFileSystem sd2(16u << 20);
            put(sd2, "PICOCALC/GRAPH/SINE.pcgraph/K.txt", bytes("del PC"));
            Run r(o, sd2);
            CHECK(r.probe() == State::Pending && r.go() == Outcome::Done);
            CHECK(readAll(sd2, "PICOCALC/GRAPH/SINE.pcgraph/K.txt") == bytes("del PC"));
            CHECK(r.ws.archive.conflicts == 1 && r.ws.archive.snapshot == "FLASHOLD");
            for (const auto& [path, data] : o.files)
                ::testutil::report(readAll(sd2, fmig::snapshotPath("FLASHOLD", path)) == data, "copia completa (E10)", __FILE__, __LINE__, path);
            // la cartella B.bak della v1.22.1 si copia com'e', con il suo contenuto
            CHECK(readAll(sd2, "PICOCALC/EACT/B.bak/C/N.pceact") == o.files["PICOCALC/EACT/B.bak/C/N.pceact"]);
            CHECK(readAll(sd2, "PICOCALC/EACT/B") == bytes("file B") && leftovers(sd2) == 0);
        }
        // una cartella della SD con il nome del .tmp di un file: la copia si ferma, la cartella resta
        {
            OldFlash o;
            oldFlash(o);
            files::RamFileSystem sd3(16u << 20);
            put(sd3, "PICOCALC/CSV/L.csv.tmp/K.txt", bytes("x"));
            Run r(o, sd3);
            CHECK(r.probe() == State::Pending && r.go() == Outcome::IoError);
            CHECK(r.m->message().find("cartella PICOCALC/CSV/L.csv.tmp") != std::string::npos);
            CHECK(readAll(sd3, "PICOCALC/CSV/L.csv.tmp/K.txt") == bytes("x") && !exists(sd3, "PICOCALC/CSV/L.csv"));
            CHECK(!r.ws.archive.migrated && r.saves == 0 && !blank(o.flash, 0, 8192));   // la flash intatta
            // spostata la cartella sul PC, la copia riprende e finisce
            CHECK(sd3.remove("PICOCALC/CSV/L.csv.tmp/K.txt") == Status::Ok && sd3.remove("PICOCALC/CSV/L.csv.tmp") == Status::Ok);
            Run again(o, sd3);
            CHECK(again.probe() == State::Pending && again.go() == Outcome::Done);
            CHECK(readAll(sd3, "PICOCALC/CSV/L.csv") == bytes("1\r\n") && leftovers(sd3) == 0);
        }
    }
    return testutil::finish("flash_migration_test");
}
