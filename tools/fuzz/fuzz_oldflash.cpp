// v1.24.0 (solo Pimoroni Pico Plus 2 W) — fuzzing del controllo in sola lettura della
// flash interna delle versioni <= v1.22.1 (src/old_flash.cpp).
// I byte d'ingresso costruiscono: il superblocco del LittleFS vecchio (vuoto, con la
// firma "littlefs" nel blocco 0 o 1, dati qualsiasi, regione troppo piccola o
// illeggibile), la regione del record della v1.8.0 (assente, vuota, record valido,
// byte rovinati), la sezione 0x0001 «Archivio» della v1.23.0 (assente, ben formata con
// campi casuali, byte qualsiasi, versione diversa) e se il record nuovo c'era.
// Invarianti (abort se violati):
//  - check() e probeSuperblock() non scrivono e non cancellano mai (i dispositivi
//    abortiscono su erase/program);
//  - la classificazione del superblocco coincide con quella calcolata qui;
//  - l'avviso c'e' se e solo se warn(), e warn() = superblocco con dati o record v1.8.0;
//  - il record della v1.8.0 conta solo se il record nuovo manca;
//  - la sezione 0x0001 resta byte per byte uguale dopo un salvataggio e una rilettura
//    del workspace (la v1.24.0 non ha piu' il suo codec, la conserva intatta).
#include "old_flash.hpp"
#include "storage.hpp"
#include "workspace.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <string>
#include <vector>
using namespace fx;

namespace {
void fail(const char* what) { std::fprintf(stderr, "fuzz_oldflash: %s\n", what); std::abort(); }

// Dispositivo di sola lettura: qualsiasi scrittura e' un errore del controllo.
class Guard final : public storage::FlashDevice {
public:
    Guard(std::vector<std::uint8_t> data, bool readFails) : d_(std::move(data)), readFails_(readFails) {}
    std::size_t size() const override { return d_.size(); }
    std::size_t eraseSize() const override { return 4096; }
    std::size_t programSize() const override { return 256; }
    bool read(std::size_t o, void* dst, std::size_t n) override {
        if (readFails_ || o > d_.size() || n > d_.size() - o) return false;
        std::memcpy(dst, d_.data() + o, n);
        return true;
    }
    bool erase(std::size_t, std::size_t) override { fail("erase nella flash vecchia"); return false; }
    bool program(std::size_t, const void*, std::size_t) override { fail("program nella flash vecchia"); return false; }
    const std::vector<std::uint8_t>& bytes() const { return d_; }
private:
    std::vector<std::uint8_t> d_;
    bool readFails_;
};

struct Reader {
    const std::uint8_t* d; std::size_t n, at{0};
    std::uint8_t u8() { return at < n ? d[at++] : 0; }
    std::uint32_t u32() { std::uint32_t v = 0; for (int i = 0; i < 4; ++i) v |= static_cast<std::uint32_t>(u8()) << (8 * i); return v; }
    std::size_t left() const { return n - at; }
};

oldflash::Area expected(const std::vector<std::uint8_t>& sb, bool readFails) {
    if (readFails || sb.size() < 8192) return oldflash::Area::Off;
    bool blank = true;
    for (std::size_t i = 0; i < 8192; ++i) if (sb[i] != 0xFF) { blank = false; break; }
    if (blank) return oldflash::Area::Blank;
    for (std::size_t b : {std::size_t{0}, std::size_t{4096}})
        if (std::memcmp(sb.data() + b + 8, "littlefs", 8) == 0) return oldflash::Area::LittleFs;
    return oldflash::Area::Data;
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* data, size_t size) {
    if (size < 4 || size > 9000) return 0;
    Reader in{data, size};
    const std::uint8_t sbMode = in.u8() % 6, recMode = in.u8() % 5, secMode = in.u8() % 4;
    const bool recordLoaded = in.u8() & 1;

    // Superblocco: 8 KiB (o meno) a 0x401000.
    std::vector<std::uint8_t> sb(sbMode == 4 ? 4096 + (in.u8() % 8) * 512 : 8192, 0xFF);
    bool sbReadFails = sbMode == 5;
    if (sbMode == 1 || sbMode == 2) {
        const std::size_t b = sbMode == 1 ? 0 : 4096;
        for (int i = 0; i < 8; ++i) sb[b + i] = in.u8();
        std::memcpy(sb.data() + b + 8, "littlefs", 8);
        const std::size_t extra = in.u8();
        for (std::size_t i = 0; i < extra && in.left(); ++i) sb[(b + 16 + i) % sb.size()] = in.u8();
    } else if (sbMode == 3 || sbMode == 4) {
        const std::size_t count = in.u8() + 1;
        for (std::size_t i = 0; i < count && in.left() >= 3; ++i) {
            const std::size_t at = (static_cast<std::size_t>(in.u8()) << 8 | in.u8()) % sb.size();
            sb[at] = in.u8();
        }
    }

    // Record della v1.8.0 (128 KiB a 0x3E0000, A/B).
    std::vector<std::uint8_t> rec;
    if (recMode != 0) {
        storage::RamFlash ram(128u * 1024u);
        if (recMode >= 2) {
            storage::RecordStore rs(ram);
            std::vector<std::uint8_t> payload(in.u8());
            for (auto& b : payload) b = in.u8();
            (void)rs.save(payload);
        }
        if (recMode >= 3) {
            const std::size_t count = in.u8() % 16 + 1;
            for (std::size_t i = 0; i < count && in.left() >= 3; ++i) {
                const std::size_t at = (static_cast<std::size_t>(in.u8()) << 8 | in.u8()) % ram.size();
                ram.raw()[at] = in.u8();
            }
        }
        rec = ram.raw();
    }

    // Sezione 0x0001 della v1.23.0.
    Workspace ws;
    std::vector<std::uint8_t> sec;
    std::uint16_t secVersion = 1;
    if (secMode == 1) {             // ben formata, campi casuali
        sec.push_back(in.u8() % 2);
        for (int i = 0; i < 20; ++i) sec.push_back(in.u8());
        const std::size_t len = in.u8() % 9;
        sec.push_back(static_cast<std::uint8_t>(len)); sec.push_back(0);
        for (std::size_t i = 0; i < len; ++i) sec.push_back(static_cast<std::uint8_t>('A' + in.u8() % 26));
        for (int i = 0; i < 4; ++i) sec.push_back(in.u8());
    } else if (secMode >= 2) {      // byte qualsiasi, versione qualsiasi con secMode 3
        sec.resize(in.u8() % 48);
        for (auto& b : sec) b = in.u8();
        if (secMode == 3) secVersion = in.u8();
    }
    if (secMode != 0) ws.preservedSections.push_back(RecordSection{0x0001, secVersion, sec});

    Guard sbDev(sb, sbReadFails);
    Guard recDev(rec, false);
    const oldflash::Report r = oldflash::check(&sbDev, rec.empty() ? nullptr : &recDev, recordLoaded, ws);

    if (r.superblock != expected(sb, sbReadFails)) fail("classificazione del superblocco");
    if (oldflash::probeSuperblock(&sbDev) != r.superblock) fail("probeSuperblock diverso da check");
    if (oldflash::probeSuperblock(nullptr) != oldflash::Area::Off) fail("probeSuperblock(nullptr)");
    if (sbDev.bytes() != sb || recDev.bytes() != rec) fail("flash cambiata");
    if (r.recordRegion != !rec.empty()) fail("regione del record");
    if (r.v180 && (recordLoaded || rec.empty())) fail("record v1.8.0 con il record nuovo presente");
    if (recMode == 0 && r.v180) fail("record v1.8.0 senza regione");
    const bool dataInSb = r.superblock == oldflash::Area::LittleFs || r.superblock == oldflash::Area::Data;
    if (r.warn() != (dataInSb || r.v180)) fail("warn()");
    const std::string notice = oldflash::noticeText(r);
    if (notice.empty() == r.warn()) fail("avviso e warn() non coincidono");
    if (dataInSb && notice.find("1.22.1") == std::string::npos) fail("testo dell'avviso");
    const std::string line = oldflash::diagLine(r);
    if (line.rfind("flash \xE2\x89\xA4 v1.22.1 (sola lettura): ", 0) != 0) fail("riga INT");
    if (r.archive) {
        if (secVersion != 1 || sec.size() < 27) fail("sezione 0x0001 accettata male");
        std::uint32_t copied = 0;
        for (int i = 0; i < 4; ++i) copied |= static_cast<std::uint32_t>(sec[1 + i]) << (8 * i);
        if (r.copied != copied || r.migrated != (sec[0] == 1)) fail("campi della sezione 0x0001");
        if (line.find("migrazione v1.23.0") == std::string::npos) fail("riga INT senza la migrazione");
    } else if (secMode == 1) {
        fail("sezione 0x0001 ben formata rifiutata");
    }

    // La sezione 0x0001 resta intatta dopo un salvataggio e una rilettura.
    if (secMode != 0) {
        const std::vector<std::uint8_t> blob = serializeWorkspace(ws);
        Workspace back;
        if (!deserializeWorkspace(blob.data(), blob.size(), back)) fail("rilettura del workspace");
        bool found = false;
        for (const RecordSection& s : back.preservedSections)
            if (s.id == 0x0001) { found = s.version == secVersion && s.data == sec; break; }
        if (!found) fail("sezione 0x0001 non conservata");
    }
    return 0;
}
