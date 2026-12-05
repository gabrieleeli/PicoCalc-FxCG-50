// v1.24.0 (solo Pimoroni Pico Plus 2 W): controllo in sola lettura della flash
// interna delle versioni <= v1.22.1 (include/old_flash.hpp).
#include "old_flash.hpp"
#include "storage.hpp"
#include "workspace.hpp"
#include <cstdio>
#include <cstring>
#include <new>
#include <vector>

namespace fx::oldflash {
namespace {
constexpr std::size_t BlockBytes = 4096;            // blocco del LittleFS della v1.22.1
constexpr char Magic[8] = {'l', 'i', 't', 't', 'l', 'e', 'f', 's'};
constexpr std::size_t MagicOffset = 8;              // dopo il contatore di revisione e il tag

// Sezione 0x0001 della v1.23.0 (versione 1): u8 finita, u32 copiati, u32
// uguali, u32 conflitti, u32 illeggibili, u32 cartelle, u16 + nome, u32 CRC.
[[maybe_unused]] bool readArchive(const std::uint8_t* d, std::size_t n, Report& r) {
    if (n < 1 + 5 * 4 + 2 + 4 || d[0] > 1) return false;
    auto u32 = [d](std::size_t at) {
        return static_cast<std::uint32_t>(d[at]) | static_cast<std::uint32_t>(d[at + 1]) << 8 |
               static_cast<std::uint32_t>(d[at + 2]) << 16 | static_cast<std::uint32_t>(d[at + 3]) << 24;
    };
    const std::size_t len = static_cast<std::size_t>(d[21]) | static_cast<std::size_t>(d[22]) << 8;
    if (len > 8 || n != 1 + 5 * 4 + 2 + len + 4) return false;
    r.archive = true;
    r.migrated = d[0] == 1;
    r.copied = u32(1); r.identical = u32(5); r.conflicts = u32(9);
    return true;
}
} // namespace

Area probeSuperblock(storage::FlashDevice* sb) {
    if (!sb || sb->size() < 2 * BlockBytes) return Area::Off;
    std::uint8_t buf[256];
    bool blank = true, magic = false;
    for (std::size_t off = 0; off < 2 * BlockBytes; off += sizeof buf) {
        if (!sb->read(off, buf, sizeof buf)) return Area::Off;
        for (std::uint8_t b : buf) if (b != 0xFF) { blank = false; break; }
        if (off % BlockBytes == 0 && std::memcmp(buf + MagicOffset, Magic, sizeof Magic) == 0) magic = true;
    }
    if (blank) return Area::Blank;
    return magic ? Area::LittleFs : Area::Data;
}

Report check(storage::FlashDevice* superblock, storage::FlashDevice* v180Record, bool recordLoaded, const Workspace& ws) {
    Report r;
    r.superblock = probeSuperblock(superblock);
    if (v180Record && v180Record->size() > 0) {
        r.recordRegion = true;
        if (!recordLoaded) {
            // Solo lettura: RecordStore::load verifica intestazione e CRC dei due slot.
            try {
                storage::RecordStore old(*v180Record);
                std::vector<std::uint8_t> blob;
                r.v180 = old.load(blob);
            } catch (const std::bad_alloc&) {
                r.v180 = true;                     // non verificabile ora: meglio avvisare
            }
        }
    }
#if FXAI_SERVICE_FLASHMIG
    if (!(ws.archive == ArchiveState{})) {
        r.archive = true; r.migrated = ws.archive.migrated;
        r.copied = ws.archive.copied; r.identical = ws.archive.identical; r.conflicts = ws.archive.conflicts;
    }
#else
    for (const RecordSection& s : ws.preservedSections)
        if (s.id == 0x0001 && s.version == 1) { (void)readArchive(s.data.data(), s.data.size(), r); break; }
#endif
    return r;
}

std::string noticeText(const Report& r) {
    if (r.superblock == Area::LittleFs || r.superblock == Area::Data)
        return "Ci sono file della flash interna di una versione \xE2\x89\xA4 1.22.1 non ancora copiati: installa la v1.23.0, "
               "avviala con la microSD e poi torna alla v1.24.0";
    if (r.v180)
        return "C'e' un workspace della v1.8.0 non ancora importato: installa la v1.23.0, avviala e poi torna alla v1.24.0";
    return {};
}

std::string diagLine(const Report& r) {
    std::string s = "flash \xE2\x89\xA4 v1.22.1 (sola lettura): ";
    switch (r.superblock) {
    case Area::Off: s += "controllo non attivo (immagine sopra 0x401000)"; break;
    case Area::Blank: s += "nessun file da copiare"; break;
    case Area::LittleFs: s += "LittleFS con file non copiati: installare la v1.23.0"; break;
    case Area::Data: s += "dati non riconosciuti non copiati: installare la v1.23.0"; break;
    }
    if (r.v180) s += "; workspace della v1.8.0 non importato";
    if (r.archive) {
        char buf[96];
        std::snprintf(buf, sizeof buf, "; migrazione v1.23.0 %s (%lu copiati, %lu uguali, %lu conflitti)", r.migrated ? "finita" : "non finita",
                      static_cast<unsigned long>(r.copied), static_cast<unsigned long>(r.identical), static_cast<unsigned long>(r.conflicts));
        s += buf;
    }
    return s;
}

} // namespace fx::oldflash
