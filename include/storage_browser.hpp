#pragma once
// Memoria di archiviazione vista da MEMORY e da Link (v1.31.0, solo Pimoroni Pico Plus
// 2 W; manuale 11-2, 11-5…11-13): la cartella PICOCALC della microSD, mostrata come
// «SMEM\». Il resto della scheda non si vede e nessuna funzione di qui lo puo' toccare (Q4).
#include "file_store.hpp"
#include "step_task.hpp"
#include <cstddef>
#include <cstdint>
#include <functional>
#include <set>
#include <string>
#include <vector>

namespace fx::smem {
constexpr const char* Root = "PICOCALC";
constexpr const char* MemoryExtension = ".pcmem";
constexpr const char* BackupName = "BACKUP.pcmem";
constexpr const char* MainMemFolder = "PICOCALC/@MainMem";
constexpr const char* RescueFolder = "PICOCALC/SAVE-F";
constexpr std::size_t MaxFolderEntries = 1000;                 // D-8 (la fx-CG50 ne mostra 200)
constexpr std::size_t MaxPathBytes = 200;
constexpr std::size_t MaxDepth = 16;

// ---- elenco
enum class FileKind : std::uint8_t { Folder, Memory, EActivity, Library, Picture, Flipbook, Bitmap, Text, Source, Csv, Mode, Package, Unknown };
FileKind fileKind(const std::string& name) noexcept;           // dall'estensione
const char* fileKindName(FileKind k) noexcept;                 // "File di memoria" (italiano: passa da ui::trm)
struct Entry {
    std::string name;                                          // nome sulla scheda
    std::string shown;                                         // caratteri non ammessi come «?»
    std::uint32_t size{0};
    FileKind kind{FileKind::Unknown};
    bool folder() const noexcept { return kind == FileKind::Folder; }
};
// Cartelle prima, poi i file, per nome; `truncated`: piu' di MaxFolderEntries voci. I nomi che
// cominciano con un punto (file interni, .DS_Store del Mac) non si mostrano.
files::Status listFolder(files::FileSystem& fs, const std::string& path, std::vector<Entry>& out, bool& truncated);
std::string smemPath(const std::string& path);                 // "PICOCALC/EACT/A" -> "SMEM\EACT\A"
std::string displayName(const std::string& name);              // elenco dei caratteri di 11-2
// Nome breve 8.3 con «~n» (11-2) quando il nome intero non entra: uno per voce, senza doppioni.
std::vector<std::string> shortNames(const std::vector<Entry>& entries);
int searchPrefix(const std::vector<std::string>& names, const std::string& prefix);   // -1: «Not Found»; al piu' 8 caratteri

// ---- cartelle (11-5)
bool folderNameChar(char c) noexcept;                          // A–Z 0–9 { } ' ~ (le minuscole diventano maiuscole)
bool validFolderName(const std::string& name) noexcept;
bool validFileStem(const std::string& name) noexcept;          // SAVE•AS: la stessa regola
bool reservedFolder(const std::string& path);                  // cartelle con un significato per il firmware: non si rinominano
files::Status makeFolder(files::FileSystem& fs, const std::string& parent, const std::string& name);
files::Status renameFolder(files::FileSystem& fs, const std::string& path, const std::string& name);

// ---- percorsi (Q17): l'unico controllo dei percorsi che vengono da fuori (Link, @MainMem)
// Sotto PICOCALC, senza «..», nomi riservati di Windows, caratteri di controllo o file interni.
bool safePath(const std::string& path) noexcept;

// ---- scelta di piu' voci (11-7)
// Chiavi con «/» come separatore ("PICOCALC/EACT/A.pceact", "MAT_VCT/MAT A"). Una cartella
// scelta vale per tutto il contenuto, presente e futuro; `children` da' le chiavi dirette.
class Selection {
public:
    enum class Mark : std::uint8_t { None, Partial, Full };
    using Children = std::function<std::vector<std::string>(const std::string&)>;
    void clear() noexcept { keys_.clear(); }
    bool empty() const noexcept { return keys_.empty(); }
    Mark mark(const std::string& key) const;
    void toggle(const std::string& key, const Children& children);
    void select(const std::string& key, const Children& children);
    void deselect(const std::string& key, const Children& children);
    const std::set<std::string>& keys() const noexcept { return keys_; }   // senza voci dentro altre voci
private:
    void normalize(const std::string& key, const Children& children);
    std::set<std::string> keys_;
};

// ---- lavori a passi sugli alberi
// Elenco completo dei file di piu' percorsi (cartelle comprese), con i byte.
struct TreeItem { std::string path; std::uint32_t size{0}; bool folder{false}; };
files::Status walk(files::FileSystem& fs, const std::string& path, std::vector<TreeItem>& out, std::size_t maxItems = 20000);
class RemoveTree final : public step::Task {
public:
    RemoveTree(files::FileSystem& fs, std::vector<std::string> paths);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return items_.size(); }
    std::size_t done() const override { return removed_; }
    files::Status status() const noexcept { return status_; }
    std::size_t removed() const noexcept { return removed_; }
private:
    files::FileSystem& fs_;
    std::vector<std::string> paths_;
    std::vector<TreeItem> items_;
    bool listed_{false};
    std::size_t removed_{0};
    files::Status status_{files::Status::Ok};
};
// OPT (11-13): completa o annulla i salvataggi interrotti di ogni cartella e toglie i residui
// che il firmware stesso crea (.tmp e .bak dei suoi tipi di file, .part di Link). Mai un file dell'utente.
class Optimize final : public step::Task {
public:
    explicit Optimize(files::FileSystem& fs);
    bool step(step::Budget& budget) override;
    std::size_t total() const override { return folders_.empty() ? 1 : folders_.size(); }
    std::size_t done() const override { return at_; }
    files::Status status() const noexcept { return status_; }
    std::uint64_t freed() const noexcept { return after_ > before_ ? after_ - before_ : 0; }
    std::uint64_t freeBytes() const noexcept { return after_; }
    std::size_t removed() const noexcept { return removed_; }
private:
    files::FileSystem& fs_;
    std::vector<std::string> folders_;
    bool listed_{false};
    std::size_t at_{0}, removed_{0};
    std::uint64_t before_{0}, after_{0};
    files::Status status_{files::Status::Ok};
};
bool leftoverFile(const std::string& path) noexcept;           // residuo del firmware, da OPT
// Esegue `op`; con la scheda piena ottimizza una volta e riprova (11-13).
files::Status withOptimize(files::FileSystem& fs, const std::function<files::Status()>& op);

// ---- testi della barra di stato e dell'anteprima
std::string freeText(std::uint64_t bytes);                     // "512 Bytes", "39 KBytes", "28.6 MBytes"
struct Fit { int w{0}, h{0}; };
Fit previewFit(int width, int height, int maxW, int maxH) noexcept;   // intera, proporzioni tenute, mai ingrandita
} // namespace fx::smem
