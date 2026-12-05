// v1.23.0 (solo Pimoroni Pico Plus 2 W) — fuzzing della copia dei file della flash
// interna sulla microSD (src/flash_migration.cpp, src/legacy_fs.cpp).
// I byte d'ingresso costruiscono: un LittleFS della v1.22.1 (cartelle anche vuote e
// profonde, file da 0 a ~24 KB, salvataggi interrotti .tmp/.bak), file gia' presenti
// sulla SD (uguali, diversi, una cartella dei conflitti occupata, un file al posto di una
// cartella), eventuali byte rovinati della flash, e i guasti della SD durante la copia
// (n-esima operazione, corrente tolta dopo n byte, scheda estratta, piena, protetta,
// AC). Poi si "riavvia" fino alla fine (al piu' 6 volte; con i file illeggibili si conferma).
// Invarianti:
//  - la flash non cambia prima che il record dica "finita" (poi solo i blocchi 0 e 1);
//  - un file che era sulla SD non cambia mai contenuto;
//  - alla fine ogni file della flash leggibile ha una copia uguale nel suo percorso o, se
//    c'e' un conflitto, nella cartella dei conflitti (che li contiene tutti);
//  - nessun .tmp/.bak resta sulla SD; una seconda migrazione non cambia nulla.
// Con FXAI_FUZZ_TRACE=1 stampa le operazioni.
#include "file_store.hpp"
#include "flash_fs.hpp"
#include "flash_migration.hpp"
#include "storage.hpp"
#include "workspace.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <map>
#include <memory>
#include <string>
#include <vector>
using namespace fx;
using files::Status;

namespace {
bool trace() { static const bool t = std::getenv("FXAI_FUZZ_TRACE") != nullptr; return t; }
void fail(const char* what, const std::string& extra) { std::fprintf(stderr, "fuzz_migration: %s %s\n", what, extra.c_str()); std::abort(); }

class ReadOnly final : public storage::FlashDevice {
public:
    explicit ReadOnly(storage::FlashDevice& b) : b_(b) {}
    std::size_t size() const override { return b_.size(); }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return b_.read(o, d, n); }
    bool erase(std::size_t, std::size_t) override { fail("scrittura nel LittleFS", "erase"); return false; }
    bool program(std::size_t, const void*, std::size_t) override { fail("scrittura nel LittleFS", "program"); return false; }
private:
    storage::FlashDevice& b_;
};
class Superblock final : public storage::FlashDevice {
public:
    Superblock(storage::FlashDevice& b, const bool& allowed) : b_(b), allowed_(allowed) {}
    std::size_t size() const override { return 8192; }
    std::size_t eraseSize() const override { return b_.eraseSize(); }
    std::size_t programSize() const override { return b_.programSize(); }
    bool read(std::size_t o, void* d, std::size_t n) override { return o + n <= 8192 && b_.read(o, d, n); }
    bool erase(std::size_t o, std::size_t n) override {
        if (!allowed_) fail("superblocco cancellato prima del record", "");
        return o + n <= 8192 && b_.erase(o, n);
    }
    bool program(std::size_t, const void*, std::size_t) override { return false; }
private:
    storage::FlashDevice& b_;
    const bool& allowed_;
};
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
std::vector<std::uint8_t> readAll(files::FileSystem& fs, const std::string& p, bool& ok) {
    std::vector<std::uint8_t> d;
    ok = files::readAll(fs, p, d, 1u << 22) == Status::Ok;
    return d;
}
void collect(files::RamFileSystem& sd, const std::string& dir, std::map<std::string, std::vector<std::uint8_t>>& out) {
    std::vector<files::Entry> es;
    if (sd.list(dir, es) != Status::Ok) return;
    for (const auto& e : es) {
        const std::string p = dir.empty() ? e.name : dir + "/" + e.name;
        if (e.directory) collect(sd, p, out);
        else { bool ok = false; out[p] = readAll(sd, p, ok); }
    }
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n > 4000) return 0;
    std::size_t i = 0;
    auto byte = [&]() -> std::uint8_t { return i < n ? d[i++] : 0; };
    static const char* const kDirs[] = {"PICOCALC/GRAPH", "PICOCALC/PICT", "PICOCALC/EACT", "PICOCALC/EACT/A", "PICOCALC/EACT/A/B/C",
                                        "PICOCALC/CSV", "PICOCALC/SHEET", "PICOCALC", "PICOCALC/PICT/sub", "ALTRO"};
    static const char* const kNames[] = {"SINE.pcgraph", "IMG.pcpict", "DOC.pceact", "L.csv", "X.pcsheet", "P01.pcpict", "B", "NOTE.txt"};
    storage::RamFlash flash(1u << 20);                                   // geometria dal dispositivo: 256 blocchi
    std::map<std::string, std::vector<std::uint8_t>> expected;           // file logici della flash
    std::vector<std::string> folders;
    {
        files::LittleFsFileSystem fs(flash);
        const int count = byte() % 14;
        for (int k = 0; k < count && i < n; ++k) {
            const std::uint8_t op = byte();
            const std::string dir = kDirs[byte() % 10];
            const std::string name = kNames[byte() % 8];
            const std::string path = dir + "/" + name;
            std::vector<std::uint8_t> data(static_cast<std::size_t>(byte()) * 96 + byte() % 7);
            const std::uint8_t fill = byte();
            for (std::size_t b = 0; b < data.size(); ++b) data[b] = static_cast<std::uint8_t>(fill + b * 31 + (b >> 7));
            if (fs.makeDirs(dir) != Status::Ok) continue;
            if (trace()) std::fprintf(stderr, "flash: op %u %s %zu B\n", op % 6, path.c_str(), data.size());
            auto raw = [&](const std::string& p, const std::vector<std::uint8_t>& v) {
                std::unique_ptr<files::Writer> w;
                return fs.openWrite(p, w) == Status::Ok && (v.empty() || w->write(v.data(), v.size()) == Status::Ok) && w->close() == Status::Ok;
            };
            switch (op % 6) {
            case 0: case 1:
                if (files::writeAtomic(fs, path, data.data(), data.size()) == Status::Ok) {
                    expected[path] = data;
                    // un salvataggio interrotto dello stesso file della v1.22.1 non c'e' piu'
                    files::Entry e;
                    if (fs.stat(path + ".tmp", e) == Status::Ok || fs.stat(path + ".bak", e) == Status::Ok) expected.erase(path);
                }
                break;
            case 2: folders.push_back(dir + "/V" + std::to_string(op % 3)); (void)fs.makeDirs(folders.back()); break;
            case 3: {                                                    // .tmp + .bak senza il file: vale il .tmp
                files::Entry e;
                if (fs.stat(path, e) == Status::Ok || fs.stat(path + ".tmp", e) == Status::Ok || fs.stat(path + ".bak", e) == Status::Ok) break;
                if (raw(path + ".tmp", data) && raw(path + ".bak", {1, 2, 3})) expected[path] = data;
                break;
            }
            case 4: {                                                    // solo .bak: il file vecchio torna
                files::Entry e;
                if (fs.stat(path, e) == Status::Ok || fs.stat(path + ".tmp", e) == Status::Ok || fs.stat(path + ".bak", e) == Status::Ok) break;
                if (raw(path + ".bak", data)) expected[path] = data;
                break;
            }
            default: {                                                   // solo .tmp: salvataggio nuovo non finito
                files::Entry e;
                if (fs.stat(path, e) == Status::Ok || fs.stat(path + ".tmp", e) == Status::Ok || fs.stat(path + ".bak", e) == Status::Ok) break;
                (void)raw(path + ".tmp", data);
                break;
            }
            }
        }
        // Un file e una cartella con lo stesso nome (il nome "B" e la cartella A/B):
        // se dopo un salvataggio interrotto di B nasce la cartella B, il .tmp/.bak
        // non vale piu' (come per recover() della v1.22.1) e non si copia.
        for (auto it = expected.begin(); it != expected.end();) {
            files::Entry e;
            if (fs.stat(it->first, e) == Status::Ok && e.directory) it = expected.erase(it);
            else ++it;
        }
    }
    // byte rovinati della flash (raramente): niente crash, nessuna scrittura sulla flash
    const bool corrupt = byte() % 9 == 0;
    if (corrupt) {
        const int flips = 1 + byte() % 8;
        for (int k = 0; k < flips; ++k) {
            const std::size_t at = (static_cast<std::size_t>(byte()) << 12 | static_cast<std::size_t>(byte()) << 4) % flash.size();
            flash.raw()[at] ^= static_cast<std::uint8_t>(1 + byte());
        }
    }
    // la SD: file gia' presenti (uguali o diversi), cartella dei conflitti occupata, file al posto di una cartella
    files::RamFileSystem sd(8u << 20);
    std::map<std::string, std::vector<std::uint8_t>> before;
    const int pre = byte() % 5;
    for (int k = 0; k < pre && i < n; ++k) {
        const std::uint8_t op = byte();
        const std::string path = op % 5 == 4 ? std::string("PICOCALC/FLASHOLD/GRAPH/SINE.pcgraph")
                                             : std::string(kDirs[byte() % 10]) + "/" + kNames[byte() % 8];
        if (op % 7 == 6) {   // E10: una cartella dell'utente con il nome di un file (o del suo .tmp)
            const std::string folder = op % 2 ? path : path + ".tmp";
            const std::string inner = folder + "/K.txt";
            const std::vector<std::uint8_t> v(3, op);
            if (sd.makeDirs(folder) == Status::Ok && files::writeAtomic(sd, inner, v.data(), v.size()) == Status::Ok) before[inner] = v;
            if (trace()) std::fprintf(stderr, "SD prima: cartella %s\n", folder.c_str());
            continue;
        }
        std::vector<std::uint8_t> v;
        if (op % 5 == 0 && expected.count(path)) v = expected[path];   // uguale
        else v.assign(1 + byte() % 50, static_cast<std::uint8_t>(op));
        const auto slash = path.rfind('/');
        if (sd.makeDirs(path.substr(0, slash)) != Status::Ok) continue;
        const Status w = files::writeAtomic(sd, path, v.data(), v.size());
        if (w == Status::Ok) before[path] = v;
        if (trace()) std::fprintf(stderr, "SD prima: %s %zu B (%d)\n", path.c_str(), v.size(), static_cast<int>(w));
    }
    const std::vector<std::uint8_t> flashBefore = flash.raw();
    bool recordDone = false;
    ReadOnly ro(flash);
    Superblock sb(flash, recordDone);
    Workspace ws;
    std::string snapshot;
    fmig::Outcome last = fmig::Outcome::None;
    for (int attempt = 0; attempt < 7; ++attempt) {
        fmig::Migration m(&ro, &sb);
        const fmig::State s = m.probe();
        if (s != fmig::State::Pending) {
            if (s == fmig::State::Unreadable && !recordDone) { recordDone = true; (void)m.abandonUnreadable(ws, [] { return true; }); }
            break;
        }
        // guasti di questo giro (non nell'ultimo)
        Protected locked(sd);
        files::FileSystem* card = &sd;
        const std::uint8_t fault = attempt < 5 ? byte() % 8 : 0;
        if (fault == 1) sd.failOperation(1 + byte() % 60);
        if (fault == 2) sd.failAfterBytes(static_cast<std::size_t>(byte()) * 97);
        if (fault == 3) sd.setCapacity(sd.used() + static_cast<std::size_t>(byte()) * 64);
        if (fault == 4) card = &locked;
        if (fault == 5) sd.setPresent(false);
        const std::size_t pullAt = fault == 6 ? 1 + byte() % 40 : 0;
        const bool brk = fault == 7;
        bool saved = false;
        if (m.start(*card, ws, [&] { saved = true; recordDone = true; return true; }, attempt >= 4) != Status::Ok) break;
        step::Runner runner;
        std::uint32_t clock = 0;
        runner.start(m, step::Runner::Config{3, 0});
        for (int k = 0; k < 200000 && runner.running(); ++k) {
            (void)runner.tick([&clock] { return ++clock; });
            if (pullAt && static_cast<std::size_t>(k) == pullAt) sd.setPresent(false);
            if (brk && k == 5) (void)runner.interrupt();
        }
        last = m.outcome();
        if (trace()) std::fprintf(stderr, "giro %d guasto %u esito %d '%s'\n", attempt, fault, static_cast<int>(last), m.message().c_str());
        sd.powerOn(); sd.setPresent(true); sd.setCapacity(8u << 20);
        if (!recordDone && flash.raw() != flashBefore) fail("flash cambiata prima del record", "");
        if (saved) snapshot = ws.archive.snapshot;
        if (last == fmig::Outcome::Done && m.state() == fmig::State::Absent) break;
    }
    // un file che era sulla SD non cambia mai
    for (const auto& [p, v] : before) {
        bool ok = false;
        const auto now = readAll(sd, p, ok);
        if (trace()) std::fprintf(stderr, "SD %s: prima %zu B, ora %s %zu B\n", p.c_str(), v.size(), ok ? "ok" : "illeggibile", now.size());
        if (!ok || now != v) fail("file della SD cambiato", p);
    }
    // nessun file temporaneo rimasto
    std::map<std::string, std::vector<std::uint8_t>> all;
    collect(sd, "", all);
    for (const auto& [p, v] : all)
        if (files::hasExtension(p, ".tmp") || files::hasExtension(p, ".bak")) fail("file temporaneo rimasto", p);
    if (corrupt || !recordDone) return 0;   // con la flash rovinata contano solo le garanzie qui sopra
    // ogni file della flash ha la sua copia uguale
    for (const auto& [p, v] : expected) {
        bool ok = false;
        const auto main = readAll(sd, p, ok);
        const bool inMain = ok && main == v;
        bool inSnap = false;
        if (!snapshot.empty()) { bool ok2 = false; inSnap = readAll(sd, fmig::snapshotPath(snapshot, p), ok2) == v && ok2; }
        if (!inMain && !inSnap) fail("file della flash non copiato", p);
        if (!snapshot.empty() && !inSnap) fail("copia completa incompleta", p);
    }
    for (const auto& f : folders) { files::Entry e; if (sd.stat(f, e) != Status::Ok && snapshot.empty()) fail("cartella non copiata", f); }
    // una seconda migrazione (stessa flash della v1.22.1) non cambia nulla
    {
        storage::RamFlash again(1u << 20);
        again.raw() = flashBefore;
        ReadOnly ro2(again);
        bool allowed = true;
        Superblock sb2(again, allowed);
        fmig::Migration m(&ro2, &sb2);
        if (m.probe() == fmig::State::Pending) {
            Workspace ws2;
            if (m.start(sd, ws2, [] { return true; }, true) == Status::Ok) {
                step::Budget unlimited;
                for (int k = 0; k < 100000 && !m.step(unlimited); ++k) {}
                if (m.outcome() != fmig::Outcome::Done) fail("seconda migrazione non finita", m.message());
                if (ws2.archive.copied != 0) fail("seconda migrazione ha copiato", std::to_string(ws2.archive.copied));
            }
        }
        std::map<std::string, std::vector<std::uint8_t>> now;
        collect(sd, "", now);
        all.erase(fmig::ReportFile); now.erase(fmig::ReportFile);
        if (now != all) fail("la seconda migrazione ha cambiato la SD", "");
    }
    return 0;
}
