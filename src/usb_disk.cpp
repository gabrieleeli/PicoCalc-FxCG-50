// USB Flash e @MainMem (v1.31.0): vedi usb_disk.hpp.
#include "usb_disk.hpp"
#include "code_store.hpp"
#include "mode_codec.hpp"
#include "storage.hpp"
#include "storage_browser.hpp"
#include "typed_files.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cstring>
#include <map>

namespace fx::usbdisk {
using files::Status;
namespace {
constexpr std::uint32_t ClusterGuess = 32 * 1024;             // spazio di un file piccolo su FAT32/exFAT
const std::string kFolder = smem::MainMemFolder;
// L'indice sta accanto e non dentro @MainMem: cancellando la cartella dal PC si sa ancora che c'era.
const char* const kIndex = "PICOCALC/.mainmem";
std::string upper(std::string s) { for (char& c : s) if (c >= 'a' && c <= 'z') c = static_cast<char>(c - 32); return s; }
struct IndexEntry { mainmem::Item item; std::uint32_t size{0}, crc{0}; };
} // namespace

// ---------------------------------------------------------------- blocchi
bool Disk::begin() {
    ejected_ = false;
    started_ = device_.present() && (device_.ready() || device_.init());
    return started_;
}
std::uint32_t Disk::blocks() const noexcept { return static_cast<std::uint32_t>(std::min<std::uint64_t>(device_.sectors(), 0xFFFFFFFFu)); }
std::int32_t Disk::read(std::uint32_t lba, std::uint32_t offset, void* buf, std::uint32_t size) {
    if (!ready()) return -1;
    auto* out = static_cast<std::uint8_t*>(buf);
    std::uint64_t at = static_cast<std::uint64_t>(lba) * BlockSize + offset;
    if (at + size > static_cast<std::uint64_t>(blocks()) * BlockSize) return -1;
    std::uint32_t done = 0;
    while (done < size) {
        const std::uint32_t in = static_cast<std::uint32_t>(at % BlockSize), left = size - done;
        if (in == 0 && left >= BlockSize) {
            const std::uint32_t n = left / BlockSize;
            if (!device_.read(at / BlockSize, out + done, n)) return -1;
            done += n * BlockSize; at += static_cast<std::uint64_t>(n) * BlockSize;
        } else {
            const std::uint32_t n = std::min<std::uint32_t>(BlockSize - in, left);
            if (!device_.read(at / BlockSize, sector_, 1)) return -1;
            std::memcpy(out + done, sector_ + in, n);
            done += n; at += n;
        }
    }
    read_ += size;
    return static_cast<std::int32_t>(size);
}
std::int32_t Disk::write(std::uint32_t lba, std::uint32_t offset, const void* buf, std::uint32_t size) {
    if (!ready() || offset % BlockSize || size % BlockSize) return -1;
    const std::uint64_t at = static_cast<std::uint64_t>(lba) + offset / BlockSize;
    if (at + size / BlockSize > blocks()) return -1;
    if (!device_.write(at, static_cast<const std::uint8_t*>(buf), size / BlockSize)) return -1;
    written_ += size;
    return static_cast<std::int32_t>(size);
}

// ---------------------------------------------------------------- esportazione
std::string mainMemPath(const mainmem::Item& i) {
    const mainmem::KindInfo* k = mainmem::kindInfo(static_cast<std::uint16_t>(i.kind));
    return std::string(k ? k->folder : "ROOT") + "/" + mainmem::itemFile(i) + smem::MemoryExtension;
}
Status removeMainMem(files::FileSystem& fs) {
    files::Entry e;
    if (fs.stat(kIndex, e) == Status::Ok) (void)fs.remove(kIndex);
    const Status st = fs.stat(kFolder, e);
    if (st == Status::NotFound) return Status::Ok;
    if (st != Status::Ok) return st;
    smem::RemoveTree task(fs, {kFolder});
    step::Budget unlimited;
    while (!task.step(unlimited)) {}
    return task.status();
}
Status exportMainMem(files::FileSystem& fs, const Workspace& ws) {
    if (const Status st = fs.status(); st != Status::Ok) return st;
    if (const Status st = removeMainMem(fs); st != Status::Ok) return st;
    std::vector<std::pair<mainmem::Item, std::vector<std::uint8_t>>> out;
    std::uint64_t need = 0;
    for (const mainmem::Entry& e : mainmem::list(ws)) {
        out.emplace_back(e.item, files::encodeTypedFile(files::FileType::Memory, mainmem::encodeFile(mainmem::makeFile(ws, {e.item}))));
        need += (out.back().second.size() / ClusterGuess + 1) * ClusterGuess;
    }
    // Il posto si controlla prima di scrivere; con la scheda quasi piena si prova a liberarne.
    std::uint64_t room = 0;
    Status st = smem::withOptimize(fs, [&] { const Status s = fs.freeSpace(room); return s != Status::Ok ? s : room < need ? Status::Full : Status::Ok; });
    if (st != Status::Ok) return st;
    std::vector<std::uint8_t> index;
    codec::Writer w{index};
    w.u16(static_cast<std::uint16_t>(out.size()));
    auto write = [&](const std::string& path, const std::vector<std::uint8_t>& data) {
        std::unique_ptr<files::Writer> f;
        Status s = fs.openWrite(path, f);
        if (s == Status::Ok) s = f->write(data.data(), data.size());
        if (f) { const Status c = f->close(); if (s == Status::Ok) s = c; }
        return s;
    };
    for (const mainmem::KindInfo& k : mainmem::kinds()) if (st == Status::Ok) st = fs.makeDirs(kFolder + "/" + k.folder);
    for (const auto& [item, data] : out) {
        if (st != Status::Ok) break;
        st = write(kFolder + "/" + mainMemPath(item), data);
        w.u16(static_cast<std::uint16_t>(item.kind)); w.u16(item.number);
        w.u32(static_cast<std::uint32_t>(data.size())); w.u32(storage::crc32(data.data(), data.size()));
    }
    // L'indice per ultimo: senza indice la cartella non vale e si puo' solo cancellare.
    if (st == Status::Ok) st = files::writeAtomic(fs, kIndex, index.data(), index.size());
    if (st != Status::Ok) (void)removeMainMem(fs);
    return st;
}

// ---------------------------------------------------------------- rilettura
std::string programPath(const std::string& file, const std::string& text) {
    code::Lang lang = code::Lang::C;
    std::string name = file;
    if (!code::langOfFile(file, lang) || files::hasExtension(file, ".txt")) {
        auto has = [&](const char* s) { return text.find(s) != std::string::npos; };
        lang = has("using System") || has("Console.") ? code::Lang::CSharp
             : has("import java") || has("public static void main") || has("System.out") ? code::Lang::Java
             : has("std::") || has("<iostream>") || has("cout") ? code::Lang::Cpp
             : has("#include") || has("int main") ? code::Lang::C : code::Lang::Python;
        name = files::stem(file) + code::extensionOf(lang);
    }
    return code::rootOf(lang) + "/" + name;
}
Status readChanges(files::FileSystem& fs, Changes& out) {
    out = Changes{};
    if (const Status st = fs.status(); st != Status::Ok) return st;
    std::vector<std::uint8_t> raw;
    if (const Status st = files::readAll(fs, kIndex, raw, 64 * 1024); st != Status::Ok) return st;
    std::map<std::string, IndexEntry> index;
    {
        codec::Reader r{raw.data(), raw.size()};
        for (std::size_t n = r.u16(); n > 0 && r.ok; --n) {
            const std::uint16_t kind = r.u16(), number = r.u16();
            IndexEntry e;
            e.size = r.u32(); e.crc = r.u32();
            if (!r.ok || !mainmem::validItem(kind, number)) return Status::Corrupt;
            e.item = {static_cast<mainmem::Kind>(kind), number};
            index[upper(mainMemPath(e.item))] = e;
        }
        if (!r.end()) return Status::Corrupt;
    }
    std::vector<smem::TreeItem> tree;
    const Status walked = smem::walk(fs, kFolder, tree, 4000);
    if (walked == Status::NotFound) { out.folderDeleted = true; return Status::Ok; }
    if (walked != Status::Ok) return walked;
    // Una cartella con library.json e' una libreria intera: va fra quelle da installare.
    std::vector<std::string> libraries;
    for (const smem::TreeItem& t : tree)
        if (!t.folder && upper(t.path.substr(t.path.rfind('/') + 1)) == "LIBRARY.JSON" && t.path.rfind('/') > kFolder.size()) libraries.push_back(t.path.substr(0, t.path.rfind('/')));
    for (const std::string& l : libraries) out.moved.emplace_back(l, "PICOCALC/LIB/IMPORT/" + l.substr(l.rfind('/') + 1));
    auto within = [](const std::string& p, const std::string& dir) { return p.size() > dir.size() && p[dir.size()] == '/' && p.compare(0, dir.size(), dir) == 0; };
    for (const smem::TreeItem& t : tree) {
        const std::string rel = t.path.size() > kFolder.size() ? t.path.substr(kFolder.size() + 1) : "";
        if (rel.empty() || std::any_of(libraries.begin(), libraries.end(), [&](const std::string& l) { return t.path == l || within(t.path, l); })) continue;
        const auto depth = std::count(rel.begin(), rel.end(), '/');
        const std::string name = rel.substr(rel.rfind('/') + 1), rescue = std::string(smem::RescueFolder) + "/" + name;
        if (t.folder) {
            if (depth == 2) out.moved.emplace_back(t.path, rescue);   // quarto livello: tutta la cartella (13-6)
            continue;
        }
        if (depth > 2) continue;                              // e' dentro una cartella gia' spostata
        // File che il Mac e Windows lasciano da soli: si cancellano con la cartella.
        if (name[0] == '.' || upper(name) == "THUMBS.DB" || upper(name) == "DESKTOP.INI") continue;
        std::vector<std::uint8_t> bytes;
        const auto known = index.find(upper(rel));
        const Status st = files::readAll(fs, t.path, bytes, 1024 * 1024);
        if (st != Status::Ok && st != Status::TooLarge) return st;
        if (st == Status::Ok && known != index.end() && bytes.size() == known->second.size && storage::crc32(bytes.data(), bytes.size()) == known->second.crc) {
            known->second.size = 0xFFFFFFFFu;                 // com'era: niente da fare
            continue;
        }
        if (st == Status::Ok && files::hasExtension(name, smem::MemoryExtension)) {
            std::vector<std::uint8_t> payload;
            mainmem::MemoryFile f;
            if (files::decodeTypedFile(files::FileType::Memory, bytes, payload) == Status::Ok && mainmem::decodeFile(payload.data(), payload.size(), f) && !f.backup) {
                if (known != index.end()) known->second.size = 0xFFFFFFFFu;
                for (mainmem::Packed& p : f.items) out.copied.push_back(std::move(p));
                continue;
            }
            ++out.damaged;                                    // a meta' o danneggiato: la voce vecchia resta
            if (known != index.end()) known->second.size = 0xFFFFFFFFu;
        } else if (st == Status::Ok && upper(rel).compare(0, 8, "PROGRAM/") == 0) {
            code::Lang lang;
            if ((code::langOfFile(name, lang) || files::hasExtension(name, ".txt")) && files::validUtf8Text(bytes.data(), bytes.size())) {
                out.moved.emplace_back(t.path, programPath(name, std::string(bytes.begin(), bytes.end())));
                continue;
            }
        }
        out.moved.emplace_back(t.path, rescue);
    }
    for (const auto& [path, e] : index) if (e.size != 0xFFFFFFFFu) out.erased.push_back(e.item);
    return Status::Ok;
}
Status applyMoves(files::FileSystem& fs, const std::vector<std::pair<std::string, std::string>>& moved) {
    for (const auto& [from, to] : moved) {
        const std::string dir = to.substr(0, to.rfind('/'));
        if (const Status st = fs.makeDirs(dir); st != Status::Ok) return st;
        const std::string name = to.substr(dir.size() + 1);
        const auto dot = name.rfind('.');
        std::string target = to;
        files::Entry e;
        for (int n = 1; fs.stat(target, e) == Status::Ok && n < 100; ++n)
            target = dir + "/" + name.substr(0, dot) + "~" + std::to_string(n) + (dot == std::string::npos ? "" : name.substr(dot));
        if (const Status st = fs.rename(from, target); st != Status::Ok) return st;
    }
    return Status::Ok;
}

// ---------------------------------------------------------------- aggiornamento
Update::Update(const Workspace& ws, Changes changes, std::size_t capacity) : copy_(std::make_unique<Workspace>()), plan_(std::move(changes.copied), capacity) {
    const auto record = serializeWorkspace(ws);
    if (!deserializeWorkspace(record.data(), record.size(), *copy_)) throw MathError("Memory ERROR: memoria principale non leggibile");
    if (changes.folderDeleted) { mainmem::eraseAll(*copy_); ++erased_; }
    for (const mainmem::Item& i : changes.erased) { mainmem::erase(*copy_, i); ++erased_; }
}
Update::~Update() = default;
mainmem::CopyPlan::Step Update::next(mainmem::CopyPlan::Answer a) { return plan_.next(*copy_, a); }
void Update::commit(Workspace& ws) {
    copy_->pixelProbe = ws.pixelProbe;
    ws = std::move(*copy_);
}
} // namespace fx::usbdisk
