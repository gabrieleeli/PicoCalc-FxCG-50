#pragma once
// v1.23.0 (solo Pimoroni Pico Plus 2 W): lettore in SOLA LETTURA del LittleFS
// della v1.9.0-v1.22.1 (0x401000, blocchi da 4 KB, 2 812 blocchi sul
// dispositivo), usato solo per copiarne i file sulla microSD
// (src/flash_migration.cpp).
//
// Garanzie:
//  - nessuna formattazione: se il montaggio fallisce il risultato e' Blank
//    (i due blocchi del superblocco sono cancellati: mai formattato, o gia'
//    invalidato dalla migrazione) o Corrupt (dati presenti ma illeggibili);
//  - nessuna scrittura: nel firmware LittleFS e' compilato con LFS_READONLY
//    (le funzioni di scrittura non esistono nell'immagine) e la regione della
//    flash e' di sola lettura; sull'host le callback prog/erase/sync rispondono
//    LFS_ERR_IO;
//  - la geometria e' quella del dispositivo (dimensione e blocco della
//    regione): il superblocco della v1.22.1 deve dire lo stesso numero di
//    blocchi, altrimenti il montaggio fallisce (Corrupt).
// Nessuna interfaccia files::FileSystem: le modalita' non possono usarlo come
// archivio (architecture_test).
#include "file_store.hpp"
#include <cstddef>
#include <cstdint>
#include <memory>
#include <string>
#include <vector>

namespace storage { class FlashDevice; }

namespace fx::fmig {

class LegacyFs {
public:
    explicit LegacyFs(storage::FlashDevice& device);
    ~LegacyFs();
    LegacyFs(const LegacyFs&) = delete;
    LegacyFs& operator=(const LegacyFs&) = delete;

    enum class Mount : std::uint8_t { Ok, Blank, Corrupt, NoDevice };
    // Monta in sola lettura (una volta; le chiamate successive restituiscono l'esito).
    Mount mount();
    void unmount();
    bool mounted() const noexcept;
    // Vero se i due blocchi del superblocco sono interamente cancellati (0xFF).
    bool superblockBlank();
    // Elenco di una cartella ("" o "/" = radice); i nomi come sono scritti.
    files::Status list(const std::string& dir, std::vector<files::Entry>& out);
    files::Status stat(const std::string& path, files::Entry& out);
    files::Status openRead(const std::string& path, std::unique_ptr<files::Reader>& out);
    int lastError() const noexcept;                 // ultimo codice di LittleFS (0 = nessuno)
    std::size_t blockCount() const noexcept;
    std::size_t blockSize() const noexcept;
    struct Impl;
private:
    std::unique_ptr<Impl> impl_;
};

} // namespace fx::fmig
