// Memoria principale (v1.31.0): vedi main_memory.hpp.
#include "main_memory.hpp"
#include "board_config.hpp"
#include "mode_codec.hpp"
#include "storage.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <memory>

#ifndef FXAI_VERSION_STRING
#define FXAI_VERSION_STRING "dev"
#endif

namespace fx::mainmem {
namespace {
constexpr std::uint8_t Lists = static_cast<std::uint8_t>(limits::kListCount + 1);   // 26 e Ans
constexpr std::uint8_t Mats = 27;
const char* const kG3d = "@3DGRAPH";
} // namespace

const std::vector<KindInfo>& kinds() {
    // Ordine delle tabelle di 11-3 e 11-4; la colonna overwrite e' quella del manuale.
    static const std::vector<KindInfo> k = {
        {Kind::Graph3D, kG3d, "3DGRAPH", 0, false, 1, kG3d, "3DGRAPH"},
        {Kind::G3dMemory, kG3d, "3DGMEM", 20, true, 1, kG3d, "3DGMEM"},
        {Kind::G3dWindow, kG3d, "3DVWIN", 6, false, 1, kG3d, "3DVWIN"},
        {Kind::Alpha, "", "ALPHA MEM", 0, false, 1, "ROOT", "ALPHAMEM"},
        {Kind::Conics, "", "CONICS", 0, false, 1, "ROOT", "CONICS"},
        {Kind::Distribution, "", "DIST", 0, false, 1, "ROOT", "DIST"},   // v1.32.0: nome e «No» della guida (11-3); prima DISTRIB, «Si'»
        {Kind::Dyna, "", "DYNA MEM", 0, true, 1, "ROOT", "DYNA MEM"},
        {Kind::Equation, "", "EQUATION", 0, false, 1, "ROOT", "EQUATION"},
        {Kind::FMemory, "F-MEM", "F-MEM", 20, false, 1, "FMEM", "FMEM"},
        {Kind::GMemory, "G-MEM", "G-MEM", 20, true, 1, "GMEM", "GMEM"},
        {Kind::Geometry, "@GEOM", "@IMAGE", 0, true, 1, "GEOM", "@IMAGE"},
        {Kind::List, "LISTFILE", "LIST", Lists, true, 1, "LISTFILE", "LIST"},
        {Kind::ListFile, "LISTFILE", "LISTFILE", 6, true, 1, "LISTFILE", "FILE"},
        {Kind::Matrix, "MAT_VCT", "MAT", Mats, true, 1, "MAT_VCT", "MAT"},
        {Kind::Vector, "MAT_VCT", "VCT", Mats, true, 1, "MAT_VCT", "VCT"},
        {Kind::PictPlot, "@PICTPLT", "PICTPLOT", 0, true, 1, "@PICTPLT", "PICTPLOT"},
        {Kind::Program, "PROGRAM", "PROGRAM", 0, true, 1, "PROGRAM", "PROGRAM"},
        {Kind::Recursion, "", "RECURSION", 0, false, 1, "ROOT", "RECUR"},
        {Kind::SheetSetting, "S-SHEET", "_SETTING", 0, false, 1, "SSHEET", "_SETTING"},
        {Kind::Sheet, "S-SHEET", "S-SHEET", 0, true, 1, "SSHEET", "SSHEET"},
        {Kind::Setup, "", "SETUP", 0, false, 1, "ROOT", "SETUP"},
        {Kind::Stat, "", "STAT", 0, false, 1, "ROOT", "STAT"},
        {Kind::String, "STRING", "STRING", 20, false, 1, "ROOT", "STRING"},
        {Kind::System, "", "SYSTEM", 0, false, 1, "ROOT", "SYSTEM"},
        {Kind::Table, "", "TABLE", 0, false, 1, "ROOT", "TABLE"},
        {Kind::Finance, "", "FINANCE", 0, false, 1, "ROOT", "FINANCE"},
        {Kind::VWindow, "V-WIN", "V-WIN", 6, false, 1, "VMEM", "VMEM"},
        {Kind::YData, "", "Y=DATA", 0, false, 1, "ROOT", "Y=DATA"},
        {Kind::EActivity, "", "EACT", 0, true, 1, "ROOT", "EACT"},
        {Kind::Conversion, "", "CONVERT", 0, true, 1, "ROOT", "CONVERT"},
        {Kind::Python, "", "PYTHON", 0, true, 1, "ROOT", "PYTHON"},
        {Kind::AiChat, "", "AI CHAT", 0, true, 1, "ROOT", "AICHAT"},
#if FXAI_MODE_CAS
        {Kind::Cas, "", "CAS", 0, true, 1, "ROOT", "CAS"},   // v1.33.0: cronologia, variabili e funzioni del CAS
#endif
    };
    return k;
}
const KindInfo* kindInfo(std::uint16_t kind) noexcept {
    for (const KindInfo& k : kinds()) if (static_cast<std::uint16_t>(k.kind) == kind) return &k;
    return nullptr;
}
bool validItem(std::uint16_t kind, std::uint16_t number) noexcept {
    const KindInfo* k = kindInfo(kind);
    return k && number < std::max<std::uint16_t>(k->count, 1);
}
namespace {
std::string suffix(Kind kind, std::uint16_t n) {
    const bool letters = kind == Kind::Matrix || kind == Kind::Vector;
    if ((letters || kind == Kind::List) && n == 26) return "Ans";
    return letters ? std::string(1, static_cast<char>('A' + n)) : std::to_string(n + 1);
}
const KindInfo& info(const Item& i) {
    const KindInfo* k = kindInfo(static_cast<std::uint16_t>(i.kind));
    return k ? *k : kinds().front();
}
} // namespace
std::string itemName(const Item& i) {
    const KindInfo& k = info(i);
    return k.count ? std::string(k.label) + " " + suffix(i.kind, i.number) : k.label;
}
std::string itemName(const Workspace& ws, const Item& i) {
    // S-SHEET: il foglio aperto ha il suo nome (manuale 11-4).
    if (i.kind == Kind::Sheet && !ws.sheet.file.empty()) return ws.sheet.file.substr(0, ws.sheet.file.rfind('.'));
    return itemName(i);
}
std::string itemFile(const Item& i) {
    const KindInfo& k = info(i);
    std::string s = k.file;
    if (k.count) s += suffix(i.kind, i.number);
    std::transform(s.begin(), s.end(), s.begin(), [](char c) { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; });
    return s;
}
bool itemFromFile(const std::string& folder, const std::string& stem, Item& out) {
    auto upper = [](std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32); return s; };
    const std::string f = upper(folder), s = upper(stem);
    for (const KindInfo& k : kinds()) {
        if (f != k.folder) continue;
        for (std::uint16_t n = 0; n < std::max<std::uint16_t>(k.count, 1); ++n)
            if (itemFile({k.kind, n}) == s) { out = {k.kind, n}; return true; }
    }
    // Nome della v1.31.0 (i dati sono gli stessi: la voce ha il suo numero).
    if (f == "ROOT" && s == "DISTRIB") { out = {Kind::Distribution, 0}; return true; }
    return false;
}

const char* resultMessage(Result r) noexcept {
    switch (r) {
    case Result::Ok: return "";
    case Result::Invalid: return "Data ERROR: dati della voce danneggiati";
    case Result::Newer: return "Data ERROR: voce scritta da un firmware piu' nuovo";
    case Result::MemoryFull: return "Memory Full: la memoria principale non basta";
    case Result::TooMuchData: return "Too Much Data: liste oltre il limite";
    }
    return "";
}
std::vector<std::uint8_t> encode(const Workspace& ws, const Item& i) {
    std::vector<std::uint8_t> out;
    if (validItem(static_cast<std::uint16_t>(i.kind), i.number)) encodeMemoryItem(ws, i.kind, i.number, out);
    return out;
}
Result decode(Workspace& ws, const Item& i, std::uint16_t version, const std::uint8_t* data, std::size_t size) {
    if (!validItem(static_cast<std::uint16_t>(i.kind), i.number) || version == 0) return Result::Invalid;
    if (version > info(i).version) return Result::Newer;
    return decodeMemoryItem(ws, i.kind, i.number, data, size);
}
void erase(Workspace& ws, const Item& i) {
    // Lo stato iniziale e' quello di un workspace nuovo, letto con la stessa codifica.
    const auto blank = std::make_unique<Workspace>();
    const auto bytes = encode(*blank, i);
    (void)decode(ws, i, info(i).version, bytes.data(), bytes.size());
}
bool present(const Workspace& ws, const Item& i) {
    const auto blank = std::make_unique<Workspace>();
    return encode(ws, i) != encode(*blank, i);
}
std::vector<Entry> list(const Workspace& ws) {
    std::vector<Entry> out;
    const auto blank = std::make_unique<Workspace>();
    for (const KindInfo& k : kinds())
        for (std::uint16_t n = 0; n < std::max<std::uint16_t>(k.count, 1); ++n) {
            const Item i{k.kind, n};
            const auto bytes = encode(ws, i);
            // SETUP c'e' sempre, come sulla fx-CG50.
            if (k.kind != Kind::Setup && bytes == encode(*blank, i)) continue;
            out.push_back({i, itemName(ws, i), k.group, bytes.size()});
        }
    return out;
}
std::size_t totalBytes(const std::vector<Entry>& entries) noexcept {
    std::size_t n = 0;
    for (const Entry& e : entries) n += e.bytes;
    return n;
}

// ---------------------------------------------------------------- file .pcmem
std::string origin() { return std::string(FXAI_BOARD_ID) + " " + FXAI_VERSION_STRING; }
Packed pack(const Workspace& ws, const Item& i) { return {i, itemName(ws, i).substr(0, MaxNameBytes), info(i).version, encode(ws, i)}; }
MemoryFile makeFile(const Workspace& ws, const std::vector<Item>& items) {
    MemoryFile f;
    f.origin = origin();
    for (const Item& i : items) if (f.items.size() < MaxItems) f.items.push_back(pack(ws, i));
    return f;
}
std::vector<std::uint8_t> encodeFile(const MemoryFile& f) {
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    w.u8(f.backup ? 1 : 0);
    w.str(f.origin);
    if (f.backup) { w.u16(1); w.u16(0); w.u16(0); w.str("BACKUP"); w.u16(1); w.blob(f.record); return out; }
    w.u16(static_cast<std::uint16_t>(f.items.size()));
    for (const Packed& p : f.items) {
        w.u16(static_cast<std::uint16_t>(p.item.kind)); w.u16(p.item.number); w.str(p.name); w.u16(p.version); w.blob(p.data);
    }
    return out;
}
bool decodeFile(const std::uint8_t* data, std::size_t size, MemoryFile& out) {
    codec::Reader r{data, size};
    MemoryFile f;
    const std::uint8_t type = r.u8();
    f.origin = r.str(64);
    const std::size_t n = r.u16();
    if (!r.ok || type > 1 || n > MaxItems || (type == 1 && n != 1)) return false;
    f.backup = type == 1;
    for (std::size_t k = 0; k < n; ++k) {
        const std::uint16_t kind = r.u16(), number = r.u16();
        std::string name = r.str(MaxNameBytes);
        const std::uint16_t version = r.u16();
        std::vector<std::uint8_t> bytes = r.blob(size);
        if (!r.ok || version == 0) return false;
        if (f.backup) {
            if (kind != 0 || number != 0) return false;
            f.record = std::move(bytes);
        } else if (validItem(kind, number)) {
            f.items.push_back({{static_cast<Kind>(kind), number}, std::move(name), version, std::move(bytes)});
        } else {
            ++f.skipped;                                       // voce di un firmware piu' nuovo
        }
    }
    if (!r.end()) return false;
    out = std::move(f);
    return true;
}

// ---------------------------------------------------------------- copia
bool fits(const Workspace& ws, const Item& i, std::size_t newBytes, std::size_t capacity) {
    if (capacity == 0) return true;
    const std::size_t now = serializeWorkspace(ws).size(), old = present(ws, i) ? encode(ws, i).size() : 0;
    // 64 byte: intestazione di una sezione che oggi non c'e'.
    return now - std::min(now, old) + newBytes + 64 <= capacity;
}
CopyPlan::Step CopyPlan::next(Workspace& ws, Answer a) {
    if (stopped_ || error_ != Result::Ok || at_ >= items_.size()) return error_ != Result::Ok ? Step::Failed : Step::Done;
    if (a == Answer::Stop) { stopped_ = true; return Step::Done; }
    const Packed& p = items_[at_];
    if (a == Answer::No) { ++at_; ++skipped_; return Step::Skipped; }
    if (a == Answer::None && info(p.item).overwrite && present(ws, p.item)) return Step::Ask;
    if (!fits(ws, p.item, p.data.size(), capacity_)) { error_ = Result::MemoryFull; return Step::Failed; }
    const Result r = decode(ws, p.item, p.version, p.data.data(), p.data.size());
    if (r == Result::Newer) { ++at_; ++newer_; return Step::Skipped; }
    if (r != Result::Ok) { error_ = r; return Step::Failed; }
    ++at_; ++copied_;
    return Step::Copied;
}

// ---------------------------------------------------------------- BACKUP e segreti
std::vector<std::uint8_t> publicRecord(Workspace& ws) {
    struct Hide {                                              // rimette i segreti anche con un'eccezione
        Workspace& ws;
        std::string password, token;
        sys::State system;
        explicit Hide(Workspace& w) : ws(w), system(w.system) {
            password.swap(ws.settings.wifiPassword);
            token.swap(ws.settings.relayToken);
            sys::strip(ws.system);
        }
        ~Hide() { ws.settings.wifiPassword.swap(password); ws.settings.relayToken.swap(token); std::swap(ws.system, system); }
    } hide(ws);
    return serializeWorkspace(ws);
}
bool loadRecord(Workspace& ws, const std::uint8_t* data, std::size_t size) {
    auto fresh = std::make_unique<Workspace>();
    if (!deserializeWorkspace(data, size, *fresh)) return false;
    Settings& s = fresh->settings;
    const Settings& old = ws.settings;
    s.wifiSsid = old.wifiSsid; s.wifiPassword = old.wifiPassword; s.relayHost = old.relayHost; s.relayPort = old.relayPort;
    s.relayPath = old.relayPath; s.relayToken = old.relayToken; s.lcdBacklight = old.lcdBacklight; s.kbdBacklight = old.kbdBacklight;
    fresh->system = ws.system;
    fresh->pixelProbe = ws.pixelProbe;
    ws = std::move(*fresh);
    return true;
}
void eraseAll(Workspace& ws) {
    const auto keep = std::make_unique<Workspace>();
    const auto bytes = serializeWorkspace(*keep);
    (void)loadRecord(ws, bytes.data(), bytes.size());
}
bool batteryTooLow(int percent, bool charging) noexcept { return percent >= 0 && percent < LowBatteryPercent && !charging; }
} // namespace fx::mainmem
