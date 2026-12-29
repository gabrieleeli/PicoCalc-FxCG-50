#pragma once
// Memoria principale (v1.31.0, solo Pimoroni Pico Plus 2 W): l'unica tabella delle
// voci di MEMORY › MAIN (manuale 11-3, 11-4), usata da MEMORY, da Link (TRANSMIT e
// RECV) e dal disco USB (@MainMem). Ogni voce ha un gruppo, un nome, la colonna
// «controllo di sovrascrittura» e una codifica propria con la versione; una voce si
// legge in un'area a parte e si applica solo se e' tutta valida (Q1, Q2).
//
// File di memoria .pcmem (tipo FileType::Memory, intestazione comune con CRC-32):
//   u8 tipo (0 voci, 1 BACKUP), str origine, u16 voci (<= MaxItems) e per ogni voce
//   u16 tipo della voce, u16 numero, str nome, u16 versione, u32 lunghezza, dati.
#include <cstddef>
#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace fx { struct Workspace; }
namespace fx::mainmem {

enum class Kind : std::uint16_t {
    Graph3D = 1, G3dMemory, G3dWindow, Alpha, Conics, Dyna, Equation, FMemory, GMemory, Geometry,
    List, ListFile, Matrix, Vector, PictPlot, Program, Recursion, SheetSetting, Sheet, Setup, Stat,
    String, System, Table, Finance, VWindow, YData, EActivity, Distribution, Conversion, Python, AiChat,
    Cas,                               // v1.33.0
    Count_
};
struct KindInfo {
    Kind kind;
    const char* group;                 // gruppo di MAIN ("" = voce da sola)
    const char* label;                 // nome della voce; con count > 0 segue il numero o la lettera
    std::uint8_t count;                // 0 = una sola voce; liste e matrici contano anche Ans
    bool overwrite;                    // «Sì»: conferma prima di sovrascrivere (colonna di 11-3, 11-4)
    std::uint16_t version;             // versione della codifica scritta (e la piu' nuova che si legge)
    const char* folder;                // cartella di @MainMem (13-5, 13-6)
    const char* file;                  // nome del file in @MainMem, senza numero ne' estensione
};
const std::vector<KindInfo>& kinds();
const KindInfo* kindInfo(std::uint16_t kind) noexcept;

struct Item {
    Kind kind{Kind::Setup};
    std::uint16_t number{0};           // 0-based; 0 per le voci uniche
    bool operator==(const Item& o) const noexcept { return kind == o.kind && number == o.number; }
};
bool validItem(std::uint16_t kind, std::uint16_t number) noexcept;
std::string itemName(const Workspace& ws, const Item& i);      // "MAT A", "LIST Ans", "S-SHEET" o il nome del foglio
std::string itemName(const Item& i);                           // il nome fisso, senza guardare il workspace
std::string itemFile(const Item& i);                           // "MATA" (senza estensione)
bool itemFromFile(const std::string& folder, const std::string& stem, Item& out);

struct Entry { Item item; std::string name; std::string group; std::size_t bytes{0}; };
// Le voci che contengono dati (diverse dallo stato iniziale), nell'ordine della tabella.
std::vector<Entry> list(const Workspace& ws);
std::size_t totalBytes(const std::vector<Entry>& entries) noexcept;

enum class Result : std::uint8_t { Ok, Invalid, Newer, MemoryFull, TooMuchData };
const char* resultMessage(Result r) noexcept;                  // "Memory Full: ..."
std::vector<std::uint8_t> encode(const Workspace& ws, const Item& i);
// Ok: applicata; altrimenti il workspace non cambia. Una versione piu' nuova da' Newer.
Result decode(Workspace& ws, const Item& i, std::uint16_t version, const std::uint8_t* data, std::size_t size);
void erase(Workspace& ws, const Item& i);                      // stato iniziale della voce, senza toccare le altre
bool present(const Workspace& ws, const Item& i);

// ---- file di memoria
constexpr std::size_t MaxItems = 512;
constexpr std::size_t MaxNameBytes = 32;
struct Packed { Item item; std::string name; std::uint16_t version{1}; std::vector<std::uint8_t> data; };
struct MemoryFile {
    bool backup{false};
    std::string origin;
    std::vector<Packed> items;                                 // BACKUP: vuoto
    std::vector<std::uint8_t> record;                          // BACKUP: il record senza segreti
    std::size_t skipped{0};                                    // voci di tipo sconosciuto (firmware piu' nuovo)
};
std::vector<std::uint8_t> encodeFile(const MemoryFile& f);
bool decodeFile(const std::uint8_t* data, std::size_t size, MemoryFile& out);
Packed pack(const Workspace& ws, const Item& i);
MemoryFile makeFile(const Workspace& ws, const std::vector<Item>& items);
std::string origin();                                          // scheda e versione di questo firmware

// ---- copia nella memoria principale, una voce alla volta (11-9, 13-13)
// Le voci «Sì» gia' presenti chiedono conferma; le voci «No» si sostituiscono.
class CopyPlan {
public:
    enum class Step : std::uint8_t { Ask, Copied, Skipped, Failed, Done };
    enum class Answer : std::uint8_t { None, Yes, No, Stop };
    CopyPlan(std::vector<Packed> items, std::size_t capacity) : items_(std::move(items)), capacity_(capacity) {}
    // Lavora la voce corrente. Ask: serve una risposta (rispondere e richiamare).
    Step next(Workspace& ws, Answer a = Answer::None);
    const Packed* current() const noexcept { return at_ < items_.size() ? &items_[at_] : nullptr; }
    std::size_t copied() const noexcept { return copied_; }
    std::size_t skipped() const noexcept { return skipped_; }
    std::size_t newer() const noexcept { return newer_; }
    Result error() const noexcept { return error_; }
    bool stopped() const noexcept { return stopped_; }
private:
    std::vector<Packed> items_;
    std::size_t capacity_, at_{0}, copied_{0}, skipped_{0}, newer_{0};
    Result error_{Result::Ok};
    bool stopped_{false};
};
// Il record del workspace con la voce nuova sta ancora nella memoria (capacity 0 = nessun limite)?
bool fits(const Workspace& ws, const Item& i, std::size_t newBytes, std::size_t capacity);

// ---- BACKUP (11-11, 11-12) e segreti (D-7)
// Il record completo senza password del Wi-Fi, token e password utente.
std::vector<std::uint8_t> publicRecord(Workspace& ws);
// Sostituisce tutta la memoria principale; Wi-Fi, token, relay e SYSTEM restano quelli di prima.
bool loadRecord(Workspace& ws, const std::uint8_t* data, std::size_t size);
// Memoria principale ai valori iniziali; keepSettings tiene anche SET UP.
void eraseAll(Workspace& ws);
constexpr int LowBatteryPercent = 10;
bool batteryTooLow(int percent, bool charging) noexcept;       // 11-9: la copia non parte

} // namespace fx::mainmem

namespace fx {
// Codifica delle voci, in workspace.cpp accanto al record (stesse scritture e stessi controlli).
void encodeMemoryItem(const Workspace& ws, mainmem::Kind kind, std::size_t number, std::vector<std::uint8_t>& out);
mainmem::Result decodeMemoryItem(Workspace& ws, mainmem::Kind kind, std::size_t number, const std::uint8_t* data, std::size_t size);
} // namespace fx
