#pragma once
// User files on the microSD card: a small portable interface shaped after
// FatFs, safe replacement of files and a RAM card with fault injection.
//  - RP2350: FatFs on the PicoCalc microSD slot (src/platform/pico/sd_card.cpp,
//    src/fatfs_store.cpp);
//  - host tests and simulator: RamFileSystem (no card, full card, I/O errors,
//    power loss after n bytes, failure of the n-th operation).
// Paths use '/' and are case-insensitive like FAT: "PICOCALC/GRAPH/SINE.pcgraph".
#if FXAI_MODE_SPREADSHEET
#include "step_task.hpp"
#endif
#include <cstddef>
#include <cstdint>
#include <functional>
#include <map>
#include <memory>
#include <string>
#include <vector>

namespace fx::files {

enum class Status : std::uint8_t { Ok = 0, NoCard, NotFound, Exists, Full, IoError, Corrupt, InvalidName, TooLarge, NotSupported, Unformatted };
const char* statusMessage(Status s) noexcept;   // text for the error boxes ("No SD card", ...)

struct Entry { std::string name; std::uint32_t size{}; bool directory{}; };

class Writer {
public:
    virtual ~Writer() = default;
    virtual Status write(const void* data, std::size_t length) = 0;
    virtual Status close() = 0;                 // the file is complete only after Ok
};
class Reader {
public:
    virtual ~Reader() = default;
    virtual Status read(void* data, std::size_t length, std::size_t& got) = 0;   // got == 0 at the end
};

class FileSystem {
public:
    virtual ~FileSystem() = default;
    virtual const char* name() const noexcept = 0;
    // Medium and volume for the diagnostics ("SDHC 31.9 GB, FAT32"); status() first.
    virtual std::string describe() { return name(); }
    // Ok when a card is inserted and mounted (mounts on demand, re-mounts after a change).
    virtual Status status() = 0;
    virtual Status list(const std::string& dir, std::vector<Entry>& out) = 0;
    virtual Status stat(const std::string& path, Entry& out) = 0;
    virtual Status openRead(const std::string& path, std::unique_ptr<Reader>& out) = 0;
    virtual Status openWrite(const std::string& path, std::unique_ptr<Writer>& out) = 0;   // creates or truncates
    virtual Status remove(const std::string& path) = 0;
    virtual Status rename(const std::string& from, const std::string& to) = 0;           // Exists if `to` exists
    virtual Status makeDirs(const std::string& path) = 0;                                 // Ok if it exists
    virtual Status freeSpace(std::uint64_t& bytes) = 0;
#if FXAI_SERVICE_MEMSYS
    // v1.31.0 (Plus, Link v2): continua un file che c'e' gia' (ripresa di un trasferimento).
    virtual Status openAppend(const std::string& path, std::unique_ptr<Writer>& out) { (void)path; (void)out; return Status::NotSupported; }
#endif
};

Status readAll(FileSystem& fs, const std::string& path, std::vector<std::uint8_t>& out, std::size_t maxBytes);
// Safe replacement of a file:
//   1. the data goes to "<path>.tmp", which is read back and compared (CRC-32);
//   2. an existing "<path>" becomes "<path>.bak";
//   3. "<path>.tmp" becomes "<path>";  4. "<path>.bak" is removed.
// After an interruption either the old or the new complete file exists;
// recover() finishes or rolls back the operation.
Status writeAtomic(FileSystem& fs, const std::string& path, const std::uint8_t* data, std::size_t size);
Status writeAtomic(FileSystem& fs, const std::string& path, const std::function<Status(Writer&)>& producer);
Status recover(FileSystem& fs, const std::string& dir);
#if FXAI_SERVICE_MEMSYS
// v1.31.0 (Plus, OPT di MEMORY): completa o annulla il salvataggio interrotto di un solo file.
Status recoverSave(FileSystem& fs, const std::string& path);
// Mette al posto di `path` un file gia' scritto e verificato (Link v2, @MainMem), con lo stesso
// scambio di writeAtomic: dopo un'interruzione c'e' il file vecchio o il nuovo.
Status adoptFile(FileSystem& fs, const std::string& from, const std::string& path);
// CRC-32 e lunghezza di un file.
Status fileCrc(FileSystem& fs, const std::string& path, std::uint32_t& crc, std::size_t& size);
#endif
#if FXAI_MODE_SPREADSHEET
// v1.29.0 (Plus): writeAtomic a passi, per l'Auto Save di Spreadsheet a riposo (la
// tastiera risponde anche con un foglio grande). Un'unita' = un blocco di 4 KB
// scritto o riletto. Il percorso e i dati sono copie: il foglio puo' cambiare.
class AtomicWrite final : public step::Task {
public:
    AtomicWrite(FileSystem& fs, std::string path, std::vector<std::uint8_t> data);
    ~AtomicWrite() override;
    bool step(step::Budget& budget) override;       // true: finito, con o senza errore (status())
    void cancelled() override;                      // toglie il file temporaneo
    std::size_t total() const override { return data_.size() * 2 + 2; }
    std::size_t done() const override { return at_; }
    Status status() const noexcept { return status_; }
private:
    bool fail(Status s);
    bool advance(step::Budget& budget);
    FileSystem& fs_;
    std::string path_;
    std::vector<std::uint8_t> data_;
    std::unique_ptr<Writer> writer_;
    std::unique_ptr<Reader> reader_;
    std::size_t at_{0}, read_{0};
    std::uint32_t crc_{0};
    std::uint8_t phase_{0};
    Status status_{Status::Ok};
};
// CRC-32 dei dati nell'intestazione di un file tipizzato (16 byte letti); NotFound se manca.
Status typedPayloadCrc(FileSystem& fs, const std::string& path, std::uint32_t& crc);
#endif

// 1..maxLength characters A-Z a-z 0-9 _ - (fx-CG50 file names have 8).
bool validName(const std::string& name, std::size_t maxLength = 8);
std::string join(const std::string& dir, const std::string& name);
bool hasExtension(const std::string& name, const char* ext);   // case-insensitive, ext with the dot
std::string stem(const std::string& name);                      // name without the last extension

// Folders used on the card.
constexpr const char* GraphFolder = "PICOCALC/GRAPH";
constexpr const char* PictFolder = "PICOCALC/PICT";
// CAPTURE (SHIFT 7): the same folder as graphcmd::CaptureFolder of Run-Matrix (v1.14.0: also from 3D Graph).
constexpr const char* CaptureFolder = "PICOCALC/CAPT";
constexpr const char* ProjectExtension = ".pcgraph";
constexpr const char* PictExtension = ".pcpict";
constexpr const char* BmpExtension = ".bmp";

class RamFileSystem final : public FileSystem {
public:
    explicit RamFileSystem(std::size_t capacity = 8u * 1024u * 1024u);
    const char* name() const noexcept override { return "RAM"; }
    Status status() override;
    Status list(const std::string& dir, std::vector<Entry>& out) override;
    Status stat(const std::string& path, Entry& out) override;
    Status openRead(const std::string& path, std::unique_ptr<Reader>& out) override;
    Status openWrite(const std::string& path, std::unique_ptr<Writer>& out) override;
    Status remove(const std::string& path) override;
    Status rename(const std::string& from, const std::string& to) override;
    Status makeDirs(const std::string& path) override;
    Status freeSpace(std::uint64_t& bytes) override;

#if FXAI_SERVICE_MEMSYS
    Status openAppend(const std::string& path, std::unique_ptr<Writer>& out) override;
#endif
    // Fault injection.
    void setPresent(bool present) noexcept { present_ = present; }
    void setCapacity(std::size_t bytes) noexcept { capacity_ = bytes; }
    // Power loss: the write that reaches `bytes` more written bytes is cut
    // there and every later operation fails until powerOn().
    void failAfterBytes(std::size_t bytes) noexcept { budget_ = bytes; armed_ = true; }
    // The n-th next modifying operation (open for writing, write, close, rename,
    // remove, mkdir) fails with IoError; n = 1 is the next one.
    void failOperation(int n) noexcept { failAt_ = n; }
    void powerOn() noexcept { dead_ = false; armed_ = false; failAt_ = 0; }
    std::size_t used() const noexcept;
    bool exists(const std::string& path) const;
    std::vector<std::uint8_t>* data(const std::string& path);     // test access to a file
private:
    friend class RamWriter;
    struct Node { std::string name; bool directory{}; std::vector<std::uint8_t> data; };
    static std::string key(const std::string& path);
    static std::string parentKey(const std::string& key);
    Status gate(bool modifying);                                   // fault checks
    std::size_t consume(std::size_t want);                         // power-loss budget
    std::map<std::string, Node> nodes_;
    std::size_t capacity_;
    bool present_{true}, armed_{false}, dead_{false};
    std::size_t budget_{};
    int failAt_{0};
};
} // namespace fx::files
