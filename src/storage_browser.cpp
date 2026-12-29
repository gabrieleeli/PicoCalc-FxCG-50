// Memoria di archiviazione (v1.31.0): vedi storage_browser.hpp.
#include "storage_browser.hpp"
#include <algorithm>
#include <cstdio>
#include <cstring>

namespace fx::smem {
using files::Status;
namespace {
char upperChar(char c) noexcept { return c >= 'a' && c <= 'z' ? static_cast<char>(c - 32) : c; }
std::string upper(std::string s) { for (char& c : s) c = upperChar(c); return s; }
std::string parentOf(const std::string& key) { const auto s = key.rfind('/'); return s == std::string::npos ? std::string() : key.substr(0, s); }
bool inside(const std::string& key, const std::string& folder) { return key.size() > folder.size() && key[folder.size()] == '/' && key.compare(0, folder.size(), folder) == 0; }
} // namespace

// ---------------------------------------------------------------- elenco
FileKind fileKind(const std::string& name) noexcept {
    static const struct { const char* ext; FileKind kind; } k[] = {
        {".pcmem", FileKind::Memory}, {".pceact", FileKind::EActivity}, {".pcpict", FileKind::Picture}, {".pcbook", FileKind::Flipbook},
        {".bmp", FileKind::Bitmap}, {".txt", FileKind::Text}, {".csv", FileKind::Csv}, {".pclink", FileKind::Package},
        {".c", FileKind::Source}, {".h", FileKind::Source}, {".cpp", FileKind::Source}, {".hpp", FileKind::Source}, {".cs", FileKind::Source},
        {".java", FileKind::Source}, {".py", FileKind::Source}, {".pcprog", FileKind::Source}, {".json", FileKind::Library},
        {".pcsheet", FileKind::Mode}, {".pcgeo", FileKind::Mode}, {".pcplot", FileKind::Mode}, {".pcdyna", FileKind::Mode}, {".pcrecur", FileKind::Mode},
        {".pcconic", FileKind::Mode}, {".pcfin", FileKind::Mode}, {".pcgraph", FileKind::Mode}};
    for (const auto& e : k) if (files::hasExtension(name, e.ext)) return e.kind;
    return FileKind::Unknown;
}
const char* fileKindName(FileKind k) noexcept {
    static const char* const n[] = {"Cartella", "File di memoria", "Documento eActivity", "Libreria", "Immagine", "Flipbook", "Bitmap", "Testo", "Programma",
                                    "File CSV", "File di una modalita'", "Pacchetto Link", "Tipo non supportato"};
    return n[static_cast<std::size_t>(k)];
}
std::string displayName(const std::string& name) {
    static const char* const extra = "!#$%',()+-.;=@[]^_`~ {}";      // 11-2, piu' le graffe dei nomi di cartella
    std::string out;
    for (std::size_t i = 0; i < name.size();) {
        const auto u = static_cast<unsigned char>(name[i]);
        const std::size_t len = u < 0x80 ? 1 : (u >> 5) == 6 ? 2 : (u >> 4) == 14 ? 3 : (u >> 3) == 30 ? 4 : 1;
        const bool ok = len == 1 && ((u >= '0' && u <= '9') || (u >= 'A' && u <= 'Z') || (u >= 'a' && u <= 'z') || (u && std::strchr(extra, name[i])));
        out += ok ? name[i] : '?';
        i += len;
    }
    return out;
}
std::string smemPath(const std::string& path) {
    const std::size_t n = std::strlen(Root);
    std::string out = "SMEM\\";
    for (std::size_t at = path.compare(0, n, Root) == 0 ? n + 1 : 0; at < path.size();) {
        const std::size_t end = std::min(path.find('/', at), path.size());
        if (out.back() != '\\') out += '\\';
        out += displayName(path.substr(at, end - at));
        at = end + 1;
    }
    return out;
}
Status listFolder(files::FileSystem& fs, const std::string& path, std::vector<Entry>& out, bool& truncated) {
    out.clear();
    truncated = false;
    if (const Status st = fs.status(); st != Status::Ok) return st;
    std::vector<files::Entry> raw;
    const Status st = fs.list(path, raw);
    if (st == Status::NotFound && path == Root) return Status::Ok;  // PICOCALC non ancora creata: archivio vuoto
    if (st != Status::Ok) return st;
    for (const files::Entry& e : raw) {
        if (e.name.empty() || e.name[0] == '.' || leftoverFile(files::join(path, e.name))) continue;
        out.push_back({e.name, displayName(e.name), e.size, e.directory ? FileKind::Folder : fileKind(e.name)});
    }
    std::sort(out.begin(), out.end(), [](const Entry& a, const Entry& b) {
        if (a.folder() != b.folder()) return a.folder();
        const std::string x = upper(a.name), y = upper(b.name);
        return x != y ? x < y : a.name < b.name;
    });
    if (out.size() > MaxFolderEntries) { out.resize(MaxFolderEntries); truncated = true; }
    return Status::Ok;
}
std::vector<std::string> shortNames(const std::vector<Entry>& entries) {
    std::vector<std::string> out;
    std::set<std::string> used;
    for (const Entry& e : entries) {
        const auto dot = e.folder() ? std::string::npos : e.shown.rfind('.');
        std::string stem = e.shown.substr(0, dot), ext = dot == std::string::npos ? "" : e.shown.substr(dot, 4);
        if (dot == 0) { stem = e.shown.substr(0, 8); ext.clear(); }
        std::string name = stem.size() <= 8 ? stem + ext : std::string();
        for (int n = 1; name.empty() || used.count(upper(name)); ++n) {
            const std::string tail = "~" + std::to_string(n);
            name = stem.substr(0, 8 - tail.size()) + tail + ext;
        }
        used.insert(upper(name));
        out.push_back(std::move(name));
    }
    return out;
}
int searchPrefix(const std::vector<std::string>& names, const std::string& prefix) {
    const std::string p = upper(prefix.substr(0, 8));
    if (p.empty()) return -1;
    for (std::size_t i = 0; i < names.size(); ++i) if (upper(names[i]).compare(0, p.size(), p) == 0) return static_cast<int>(i);
    return -1;
}

// ---------------------------------------------------------------- cartelle
bool folderNameChar(char c) noexcept { c = upperChar(c); return (c >= 'A' && c <= 'Z') || (c >= '0' && c <= '9') || c == '{' || c == '}' || c == '\'' || c == '~'; }
bool validFolderName(const std::string& name) noexcept {
    if (name.empty() || name.size() > 8) return false;
    if (!std::all_of(name.begin(), name.end(), [](char c) { return folderNameChar(c) && c == upperChar(c); })) return false;
    // "SMEM/CON" non si potrebbe aprire dal PC.
    std::string p = std::string(Root) + "/" + name;
    return safePath(p);
}
bool validFileStem(const std::string& name) noexcept { return validFolderName(name); }
bool reservedFolder(const std::string& path) {
    static const char* const names[] = {"CODE", "LIB", "LIBDATA", "EACT", "SHEET", "GEOM", "PICT", "CAPT", "GRAPH", "CSV", "DYNA", "RECUR", "CONIC", "FIN",
                                        "LINK", "MEM", "PPLOT", "PROG", "PY", "FLASHOLD", "@MAINMEM", "SAVE-F"};
    const std::string p = upper(path);
    if (p == Root) return true;
    for (const char* n : names) if (p == std::string(Root) + "/" + n) return true;
    for (const char* n : {"C", "CPP", "CS", "JAVA", "PY"}) if (p == std::string(Root) + "/CODE/" + n || p == std::string(Root) + "/LIB/" + n) return true;
    return p == std::string(Root) + "/LIB/IMPORT";
}
Status makeFolder(files::FileSystem& fs, const std::string& parent, const std::string& name) {
    const std::string p = files::join(parent, name);
    if (!validFolderName(name) || !safePath(p)) return Status::InvalidName;
    files::Entry e;
    if (fs.stat(p, e) == Status::Ok) return Status::Exists;
    return fs.makeDirs(p);
}
Status renameFolder(files::FileSystem& fs, const std::string& path, const std::string& name) {
    if (!validFolderName(name) || !safePath(path) || reservedFolder(path)) return Status::InvalidName;
    const std::string to = files::join(parentOf(path), name);
    if (upper(to) == upper(path)) return Status::Ok;
    files::Entry e;
    if (fs.stat(to, e) == Status::Ok) return Status::Exists;
    return fs.rename(path, to);
}

bool safePath(const std::string& path) noexcept {
    const std::size_t root = std::strlen(Root);
    if (path.size() <= root + 1 || path.size() > MaxPathBytes || path.compare(0, root, Root) != 0 || path[root] != '/') return false;
    std::size_t depth = 0;
    for (std::size_t at = root + 1; at <= path.size();) {
        std::size_t end = path.find('/', at);
        if (end == std::string::npos) end = path.size();
        const std::size_t n = end - at;
        const char* s = path.data() + at;
        // Vuoto, punto iniziale («..», file interni), punto o spazio finale (FAT li toglie).
        if (n == 0 || n > 64 || s[0] == '.' || s[n - 1] == '.' || s[n - 1] == ' ' || ++depth > MaxDepth) return false;
        for (std::size_t i = 0; i < n; ++i) {
            const auto u = static_cast<unsigned char>(s[i]);
            if (u < 0x20 || u == 0x7F || std::strchr("\\:*?\"<>|", s[i])) return false;
        }
        // Nomi di periferica di Windows, con o senza estensione.
        std::size_t stem = 0;
        while (stem < n && s[stem] != '.') ++stem;
        auto is = [&](const char* w, bool digit) {
            const std::size_t k = std::strlen(w);
            if (stem != k + (digit ? 1 : 0)) return false;
            for (std::size_t i = 0; i < k; ++i) if (upperChar(s[i]) != w[i]) return false;
            return !digit || (s[k] >= '1' && s[k] <= '9');
        };
        if (is("CON", false) || is("PRN", false) || is("AUX", false) || is("NUL", false) || is("COM", true) || is("LPT", true)) return false;
        at = end + 1;
        if (end == path.size()) break;
    }
    return path.back() != '/';
}

// ---------------------------------------------------------------- scelta
Selection::Mark Selection::mark(const std::string& key) const {
    for (std::string k = key; !k.empty(); k = parentOf(k)) if (keys_.count(k)) return Mark::Full;
    const auto it = keys_.lower_bound(key + "/");
    return it != keys_.end() && inside(*it, key) ? Mark::Partial : Mark::None;
}
void Selection::normalize(const std::string& key, const Children& children) {
    // Quando tutto il contenuto di una cartella e' scelto una voce alla volta, e' scelta la cartella.
    for (std::string p = parentOf(key); !p.empty(); p = parentOf(p)) {
        const auto list = children ? children(p) : std::vector<std::string>{};
        if (list.empty() || !std::all_of(list.begin(), list.end(), [&](const std::string& c) { return keys_.count(c) != 0; })) return;
        for (const std::string& c : list) keys_.erase(c);
        keys_.insert(p);
    }
}
void Selection::select(const std::string& key, const Children& children) {
    if (mark(key) == Mark::Full) return;
    for (auto it = keys_.lower_bound(key + "/"); it != keys_.end() && inside(*it, key);) it = keys_.erase(it);
    keys_.insert(key);
    normalize(key, children);
}
void Selection::deselect(const std::string& key, const Children& children) {
    for (auto it = keys_.lower_bound(key + "/"); it != keys_.end() && inside(*it, key);) it = keys_.erase(it);
    if (keys_.erase(key)) return;
    // Dentro una cartella scelta: la cartella lascia il posto alle altre sue voci, fino a qui.
    std::string top;
    for (std::string k = parentOf(key); !k.empty(); k = parentOf(k)) if (keys_.count(k)) top = k;
    if (top.empty()) return;
    keys_.erase(top);
    while (top != key) {
        std::string next = key;
        for (const std::string& c : children ? children(top) : std::vector<std::string>{}) {
            if (c == key || inside(key, c)) next = c;
            else keys_.insert(c);
        }
        if (next == top) break;
        top = next;
    }
}
void Selection::toggle(const std::string& key, const Children& children) {
    if (mark(key) == Mark::None) select(key, children); else deselect(key, children);
}

// ---------------------------------------------------------------- alberi
Status walk(files::FileSystem& fs, const std::string& path, std::vector<TreeItem>& out, std::size_t maxItems) {
    files::Entry e;
    Status st = fs.stat(path, e);
    if (st != Status::Ok) return st;
    out.push_back({path, e.directory ? 0 : e.size, e.directory});
    // In ampiezza senza ricorsione: la profondita' della scheda non consuma stack.
    for (std::size_t at = out.size() - 1; at < out.size(); ++at) {
        if (!out[at].folder) continue;
        std::vector<files::Entry> list;
        if ((st = fs.list(out[at].path, list)) != Status::Ok) return st;
        const std::string dir = out[at].path;
        for (const files::Entry& c : list) {
            if (out.size() >= maxItems) return Status::TooLarge;
            out.push_back({files::join(dir, c.name), c.directory ? 0 : c.size, c.directory});
        }
    }
    return Status::Ok;
}
RemoveTree::RemoveTree(files::FileSystem& fs, std::vector<std::string> paths) : fs_(fs), paths_(std::move(paths)) {}
bool RemoveTree::step(step::Budget& budget) {
    if (!listed_) {
        listed_ = true;
        for (const std::string& p : paths_) {
            // Solo sotto PICOCALC: un percorso sbagliato non cancella niente.
            if (p.compare(0, std::strlen(Root) + 1, std::string(Root) + "/") != 0 || p.find("..") != std::string::npos) { status_ = Status::InvalidName; return true; }
            const Status st = walk(fs_, p, items_);
            if (st != Status::Ok && st != Status::NotFound) { status_ = st; return true; }
        }
        if (!budget.consume()) return false;
    }
    while (removed_ < items_.size()) {                         // dal fondo: prima il contenuto, poi la cartella
        const Status st = fs_.remove(items_[items_.size() - 1 - removed_].path);
        if (st != Status::Ok && st != Status::NotFound) { status_ = st; return true; }
        ++removed_;
        if (!budget.consume()) return removed_ >= items_.size();
    }
    return true;
}

bool leftoverFile(const std::string& path) noexcept {
    const std::string p = upper(path);
    const std::string link = std::string(Root) + "/LINK/";
    return p.compare(0, link.size(), link) == 0 && p.size() > 5 && p.compare(p.size() - 5, 5, ".PART") == 0;
}
Optimize::Optimize(files::FileSystem& fs) : fs_(fs) {}
bool Optimize::step(step::Budget& budget) {
    if (!listed_) {
        listed_ = true;
        if ((status_ = fs_.status()) != Status::Ok) return true;
        (void)fs_.freeSpace(before_);
        std::vector<TreeItem> all;
        status_ = walk(fs_, Root, all);
        if (status_ == Status::NotFound) { status_ = Status::Ok; after_ = before_; return true; }
        if (status_ != Status::Ok && status_ != Status::TooLarge) return true;
        status_ = Status::Ok;
        for (const TreeItem& i : all) if (i.folder) folders_.push_back(i.path);
        if (!budget.consume()) return false;
    }
    while (at_ < folders_.size()) {
        const std::string& dir = folders_[at_];
        std::vector<files::Entry> list;
        if ((status_ = fs_.list(dir, list)) != Status::Ok) return true;
        for (const files::Entry& e : list) {
            if (e.directory) continue;
            const std::string p = files::join(dir, e.name), base = files::stem(p);
            files::Entry still;
            if (leftoverFile(p)) {
                if ((status_ = fs_.remove(p)) != Status::Ok) return true;
                ++removed_;
            } else if ((files::hasExtension(p, ".tmp") || files::hasExtension(p, ".bak")) && fileKind(base) != FileKind::Unknown && fs_.stat(p, still) == Status::Ok) {
                // Solo i salvataggi dei tipi che il firmware scrive: un «appunti.tmp» del PC resta.
                if ((status_ = files::recoverSave(fs_, base)) != Status::Ok) return true;
                ++removed_;
            }
        }
        ++at_;
        if (!budget.consume()) break;
    }
    if (at_ < folders_.size()) return false;
    status_ = fs_.freeSpace(after_);
    return true;
}
Status withOptimize(files::FileSystem& fs, const std::function<Status()>& op) {
    const Status first = op();
    if (first != Status::Full) return first;
    Optimize task(fs);
    step::Budget unlimited;
    while (!task.step(unlimited)) {}
    return task.status() == Status::Ok && task.removed() > 0 ? op() : first;
}

// ---------------------------------------------------------------- testi
std::string freeText(std::uint64_t bytes) {
    char b[40];
    if (bytes < 1024) std::snprintf(b, sizeof b, "%u Bytes", static_cast<unsigned>(bytes));
    else if (bytes < 1024 * 1024) std::snprintf(b, sizeof b, "%u KBytes", static_cast<unsigned>(bytes / 1024));
    else if (bytes < 1024ull * 1024 * 1024) std::snprintf(b, sizeof b, "%u.%u MBytes", static_cast<unsigned>(bytes >> 20), static_cast<unsigned>(((bytes >> 10) % 1024) * 10 / 1024));
    else std::snprintf(b, sizeof b, "%u.%u GBytes", static_cast<unsigned>(bytes >> 30), static_cast<unsigned>(((bytes >> 20) % 1024) * 10 / 1024));
    return b;
}
Fit previewFit(int w, int h, int maxW, int maxH) noexcept {
    if (w <= 0 || h <= 0) return {};
    if (w <= maxW && h <= maxH) return {w, h};
    // Il lato che riempie decide la scala.
    const long long byW = static_cast<long long>(h) * maxW / w;
    if (byW <= maxH) return {maxW, std::max(1, static_cast<int>(byW))};
    return {std::max(1, static_cast<int>(static_cast<long long>(w) * maxH / h)), maxH};
}
} // namespace fx::smem
