#pragma once
// v1.23.0 (solo Pimoroni Pico Plus 2 W): copia dei file della flash interna
// (LittleFS della v1.9.0-v1.22.1 a 0x401000) sulla microSD. Progetto e regole:
// docs/reports/ANALISI_FONTI_v1.23.0.md §6, docs/STORAGE.md.
//
//  1. piano: visita del LittleFS in sola lettura (legacy_fs.hpp), cartelle
//     comprese, salvataggi interrotti della v1.22.1 (.tmp/.bak) risolti con le
//     regole di files::recover senza scrivere;
//  2. confronto con la SD: assente -> si copia; uguale (dimensione e CRC-32)
//     -> si salta; diverso -> conflitto: il file della SD non si tocca;
//  3. copia a blocchi (step::Task, AC la interrompe): "<percorso>.tmp",
//     rilettura con il CRC, rinomina; mai sopra un file esistente;
//  4. se c'e' almeno un conflitto TUTTI i file della flash vanno anche in
//     PICOCALC/FLASHOLD (o FLASHOL1...FLASHOL9) con la stessa struttura: nessun
//     file si rinomina, i riferimenti per nome restano validi in entrambe;
//  5. rapporto PICOCALC/FLASHMIG.txt, poi il record (sezione 0x0001 e i
//     riferimenti del record ai file in conflitto) salvato subito, poi
//     l'invalidazione del superblocco (blocchi 0 e 1).
// Un'interruzione in qualunque punto prima del record lascia la migrazione in
// sospeso: al riavvio i file gia' copiati sono uguali e si saltano, un .tmp
// incompleto si toglie. Nessuna formattazione, nessuna scrittura nella flash
// salvo i due settori del superblocco dopo il record.
#include "file_store.hpp"
#include "step_task.hpp"
#include "workspace.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <memory>
#include <string>
#include <vector>

namespace storage { class FlashDevice; }
namespace gfx { class Canvas; }

namespace fx {
struct KeyEvent;
namespace app { class Context; }
namespace diag { struct Line; }
namespace fmig {

class LegacyFs;

constexpr const char* SnapshotBase = "FLASHOLD";             // PICOCALC/FLASHOLD, poi FLASHOL1...FLASHOL9
constexpr const char* ReportFile = "PICOCALC/FLASHMIG.txt";   // rapporto sulla SD
constexpr std::size_t ChunkBytes = 4096;                      // un'unita' di lavoro (lettura o scrittura)
constexpr std::size_t MaxListed = 4000;                       // file e cartelle oltre questo numero: illeggibili

// Stato della flash vecchia (probe()).
enum class State : std::uint8_t {
    NoRegion,     // regione non disponibile (UF2 su un chip piu' piccolo, immagine sopra 0x401000)
    Absent,       // superblocco cancellato: mai formattato o gia' migrato
    Pending,      // LittleFS montabile: ci sono file (o cartelle) da copiare
    Unreadable,   // dati presenti ma LittleFS non montabile: nessuna formattazione, conferma per liberare l'area
};
// Esito dell'ultima esecuzione.
enum class Outcome : std::uint8_t {
    None, Done, NoCard, Full, WriteProtected, IoError, Break, NeedsConfirm, RecordFailed, NoSnapshot, Unformatted,
};

struct OldFile {
    enum class Action : std::uint8_t { Unknown, Copy, Identical, Conflict, Unreadable };
    std::string path;            // percorso logico, lo stesso sulla SD ("PICOCALC/GRAPH/SINE.pcgraph")
    std::string source;          // percorso nel LittleFS (lo stesso, o il .tmp/.bak di un salvataggio interrotto)
    std::uint32_t size{0};
    std::uint32_t crc{0};
    Action action{Action::Unknown};
    bool snapshotDone{false};    // copia nella cartella dei conflitti presente e verificata
};

class Migration final : public step::Task {
public:
    Migration(storage::FlashDevice* fs, storage::FlashDevice* superblock);
    ~Migration() override;
    Migration(const Migration&) = delete;
    Migration& operator=(const Migration&) = delete;

    // Legge la flash vecchia (monta in sola lettura ed elenca): mai una scrittura.
    State probe();
    State state() const noexcept { return state_; }
    // Vero quando nell'area non resta un LittleFS da copiare: DIAG puo' scrivere il
    // settore diagnostico (0xEFC000, ultimo blocco del LittleFS vecchio).
    bool legacyAreaFree() const noexcept { return state_ == State::NoRegion || state_ == State::Absent; }
    const std::vector<OldFile>& files() const noexcept { return files_; }
    const std::vector<std::string>& folders() const noexcept { return folders_; }
    const std::vector<std::string>& problems() const noexcept { return problems_; }   // cartelle illeggibili, nomi doppi
    std::uint64_t bytes() const noexcept { return bytes_; }

    // Avvia (o riprende) la copia sulla SD. `saveRecord` salva subito il record
    // con ws.archive (Firmware::saveNow). `abandon`: i file illeggibili restano
    // nella flash e si perdono quando l'area si libera (conferma, D7).
    files::Status start(files::FileSystem& sd, Workspace& ws, std::function<bool()> saveRecord, bool abandon = false);
    bool running() const noexcept { return phase_ != Phase::Idle; }
    bool step(step::Budget& budget) override;
    std::size_t total() const override;
    std::size_t done() const override;
    void cancelled() override;
    // Corrompe/libera senza copiare: LittleFS non montabile (Unreadable), su conferma.
    bool abandonUnreadable(Workspace& ws, const std::function<bool()>& saveRecord);

    Outcome outcome() const noexcept { return outcome_; }
    const std::string& message() const noexcept { return message_; }
    const std::string& current() const noexcept { return current_; }
    const ArchiveState& result() const noexcept { return result_; }
    std::vector<std::string> conflicts() const;
    std::vector<std::string> unreadable() const;
    const std::string& snapshot() const noexcept { return snapshot_; }

    // Schermata SYSTEM > FLASH aperta dal Firmware (avvio, SD inserita nel menu principale).
    void requestView() noexcept { viewRequested_ = true; }
    bool takeViewRequest() noexcept { const bool r = viewRequested_; viewRequested_ = false; return r; }
    // Avvio automatico (Firmware): disarmato da AC/EXIT, riarmato quando la SD manca.
    bool autoArmed{true};

    // Stato della schermata (flash_migration_view.cpp).
    struct Ui {
        step::Runner runner;
        bool list{false};          // pagina con l'elenco dei file della flash
        int top{0};
        bool confirm{false};       // "Concludi" chiede conferma
        bool fromBoot{false};
    };
    Ui ui;

private:
    enum class Phase : std::uint8_t { Idle, Prepare, Folders, Compare, Snapshot, Space, MakeDirs, Write, Verify, Report, Commit, Invalidate };
    struct Job;
    void walk();
    void finish(Outcome o, std::string message = {});
    void failSd(files::Status st, const std::string& what);
    bool writeProtected();
    bool stepCompare(step::Budget& b);
    bool stepSnapshot(step::Budget& b);
    bool stepWrite(step::Budget& b);
    std::string reportText() const;
    void closeJob();

    storage::FlashDevice* fsDev_;
    storage::FlashDevice* sbDev_;
    std::unique_ptr<LegacyFs> fs_;
    State state_{State::NoRegion};
    std::vector<OldFile> files_;
    std::vector<std::string> folders_;
    std::vector<bool> blocked_;          // cartella che sulla SD e' un file (i file sotto sono conflitti)
    std::vector<std::string> problems_;
    std::uint64_t bytes_{0};

    files::FileSystem* sd_{nullptr};
    Workspace* ws_{nullptr};
    std::function<bool()> saveRecord_;
    bool abandon_{false};
    Phase phase_{Phase::Idle};
    std::size_t index_{0};
    std::size_t candidate_{0};
    std::vector<std::pair<std::size_t, bool>> writes_;   // (file, copia nella cartella dei conflitti)
    std::size_t workDone_{0}, workTotal_{0};
    std::unique_ptr<Job> job_;
    std::vector<std::uint8_t> buffer_;
    Outcome outcome_{Outcome::None};
    std::string message_, current_;
    std::string snapshot_;
    ArchiveState result_;
    bool viewRequested_{false};
};

// Percorso nella cartella dei conflitti: "PICOCALC/X/Y" -> "PICOCALC/<snap>/X/Y"
// (un file fuori da PICOCALC va in "PICOCALC/<snap>/ROOT/...").
std::string snapshotPath(const std::string& snapshot, const std::string& path);
// La SD vista con "PICOCALC/<snap>" al posto di PICOCALC (eActivity, D10).
std::unique_ptr<files::FileSystem> makeRooted(files::FileSystem& sd, const std::string& root);
// D9: riferimenti del record a file in conflitto (percorsi senza distinzione di maiuscole).
void adjustReferences(Workspace& ws, const std::vector<std::string>& conflicts, const std::string& snapshot);

// Schermata SYSTEM > FLASH (src/apps/flash_migration_view.cpp).
void viewEnter(app::Context& ctx, bool autoStart);
bool viewKey(app::Context& ctx, const KeyEvent& ev);     // false: la schermata si chiude
bool viewTick(app::Context& ctx);                        // true: va ridisegnata
void viewDraw(app::Context& ctx, gfx::Canvas& c);
// DIAG, riga INT: la flash vecchia letta in sola lettura.
std::vector<diag::Line> diagLines(app::Context& ctx);
// Avviso all'avvio quando la migrazione resta in sospeso ("" = nessuno).
std::string bootNotice(const Migration& m, files::FileSystem* sd);

} // namespace fmig
} // namespace fx
