#pragma once
// v1.24.0 (solo Pimoroni Pico Plus 2 W): controllo in SOLA LETTURA della flash
// interna lasciata dalle versioni <= v1.22.1, per chi passa direttamente alla
// v1.24.0 senza la v1.23.0 (che copiava quei file sulla microSD).
//
// Legge soltanto:
//  - i due blocchi del superblocco del LittleFS della v1.9.0...v1.22.1
//    (8 KiB a 0x401000): tutti 0xFF = niente da copiare (mai formattato, o
//    chiuso dalla migrazione della v1.23.0); qualsiasi altro contenuto = file
//    non ancora copiati (ANALISI_FONTI_v1.24.0, D2);
//  - il record della v1.8.0 (0x3E0000, A/B) quando il record nuovo manca (D3):
//    finche' c'e', il firmware non scrive il record nuovo (la v1.23.0 lo importa
//    solo se il record nuovo manca);
//  - la sezione 0x0001 «Archivio» scritta dalla v1.23.0, se c'e' (solo per la
//    riga INT di DIAG, D6).
// Non scrive e non cancella nulla. Le regioni sono FlashRegion di sola lettura
// che si spengono da sole quando l'immagine del firmware le copre: il
// controllo funziona solo finche' l'immagine resta sotto 0x3E0000.
#include <cstdint>
#include <string>

namespace storage { class FlashDevice; }
namespace fx {
struct Workspace;
namespace oldflash {

// Superblocco del LittleFS vecchio.
enum class Area : std::uint8_t {
    Off = 0,       // regione non leggibile (coperta dall'immagine, chip piu' piccolo, test)
    Blank,         // tutto 0xFF: niente da copiare
    LittleFs,      // firma "littlefs" in uno dei due blocchi
    Data,          // dati non riconosciuti (non cancellati)
};

struct Report {
    Area superblock{Area::Off};
    bool recordRegion{false};      // regione del record della v1.8.0 leggibile
    bool v180{false};              // record della v1.8.0 valido e record nuovo assente
    bool archive{false};           // sezione 0x0001 della v1.23.0 presente e leggibile
    bool migrated{false};          // ...con la migrazione finita
    std::uint32_t copied{0}, identical{0}, conflicts{0};
    bool warn() const noexcept { return superblock == Area::LittleFs || superblock == Area::Data || v180; }
    bool active() const noexcept { return superblock != Area::Off || recordRegion; }
};

// Classificazione del superblocco (letto a pezzi da 256 byte, nessuna scrittura).
Area probeSuperblock(storage::FlashDevice* superblock);
// Controllo completo all'avvio: `recordLoaded` = il record nuovo c'era.
Report check(storage::FlashDevice* superblock, storage::FlashDevice* v180Record, bool recordLoaded, const Workspace& ws);
// Testo della schermata di avviso ("" = nessun avviso).
std::string noticeText(const Report& r);
// Riga INT di DIAG (sola lettura).
std::string diagLine(const Report& r);

} // namespace oldflash
} // namespace fx
