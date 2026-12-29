#pragma once
// USB Flash (v1.31.0, solo Pimoroni Pico Plus 2 W; manuale 13-3…13-9): la microSD come disco
// USB del PC e la cartella @MainMem con la memoria principale, un file per voce.
//
// Mentre il PC usa il disco il firmware non tocca la scheda (Q14). All'espulsione la cartella
// si confronta con l'indice scritto prima: file cancellato = voce cancellata, file aggiunto o
// cambiato = voce da copiare, il resto va in SAVE-F, tra le librerie o tra i programmi (Q15).
#include "file_store.hpp"
#include "main_memory.hpp"
#include "sd_card.hpp"
#include <memory>
#include <string>
#include <utility>
#include <vector>

namespace fx { struct Workspace; }
namespace fx::usbdisk {

// ---- blocchi: il disco visto dalla classe MSC (src/platform/pico/usb_pico.cpp)
class Disk {
public:
    explicit Disk(sd::BlockDevice& device) : device_(device) {}
    bool begin();                                             // la scheda c'e' e risponde
    bool ready() const noexcept { return started_ && !ejected_ && device_.ready(); }
    std::uint32_t blocks() const noexcept;
    static constexpr std::uint16_t BlockSize = 512;
    // Byte letti o scritti da `offset` nel blocco `lba`; -1 = errore. La scrittura vale solo a blocchi interi.
    std::int32_t read(std::uint32_t lba, std::uint32_t offset, void* buf, std::uint32_t size);
    std::int32_t write(std::uint32_t lba, std::uint32_t offset, const void* buf, std::uint32_t size);
    bool flush() { return device_.sync(); }
    void eject() noexcept { ejected_ = true; }                // START STOP UNIT con LoEj: espulsione regolare
    bool ejected() const noexcept { return ejected_; }
    std::uint64_t bytesRead() const noexcept { return read_; }
    std::uint64_t bytesWritten() const noexcept { return written_; }
private:
    sd::BlockDevice& device_;
    bool started_{false}, ejected_{false};
    std::uint64_t read_{0}, written_{0};
    alignas(4) std::uint8_t sector_[BlockSize]{};
};

// ---- @MainMem
// Un file della memoria principale esportata: "MAT_VCT/MATA.pcmem".
std::string mainMemPath(const mainmem::Item& i);
// Scrive @MainMem e l'indice; Full = «Storage Memory Full», senza lasciare niente a meta'.
files::Status exportMainMem(files::FileSystem& fs, const Workspace& ws);
files::Status removeMainMem(files::FileSystem& fs);

struct Changes {
    bool folderDeleted{false};                                // @MainMem cancellata: tutta la memoria principale (con conferma, D8)
    std::vector<mainmem::Item> erased;
    std::vector<mainmem::Packed> copied;                      // aggiunti o cambiati
    std::vector<std::pair<std::string, std::string>> moved;   // da spostare: percorso, destinazione
    std::size_t damaged{0};                                   // .pcmem non validi (vanno in SAVE-F)
    bool empty() const noexcept { return !folderDeleted && erased.empty() && copied.empty() && moved.empty(); }
};
// Confronta @MainMem con l'indice. NotFound: non era stata esportata.
files::Status readChanges(files::FileSystem& fs, Changes& out);
// Cartella dei programmi per un sorgente o un .txt messo in @MainMem/PROGRAM.
std::string programPath(const std::string& file, const std::string& text);

// «Updating Main Memory»: lavora su una copia e la scambia alla fine, quindi se il contenuto
// non entra la memoria principale non cambia («Memory ERROR», 13-7).
class Update {
public:
    Update(const Workspace& ws, Changes changes, std::size_t capacity);
    ~Update();
    mainmem::CopyPlan::Step next(mainmem::CopyPlan::Answer a = mainmem::CopyPlan::Answer::None);
    const mainmem::Packed* current() const noexcept { return plan_.current(); }
    mainmem::Result error() const noexcept { return plan_.error(); }
    std::size_t changed() const noexcept { return erased_ + plan_.copied(); }
    void commit(Workspace& ws);
private:
    std::unique_ptr<Workspace> copy_;
    mainmem::CopyPlan plan_;
    std::size_t erased_{0};
};
// Sposta i file di `moved` senza sovrascrivere niente (nome libero con ~n).
files::Status applyMoves(files::FileSystem& fs, const std::vector<std::pair<std::string, std::string>>& moved);
} // namespace fx::usbdisk
