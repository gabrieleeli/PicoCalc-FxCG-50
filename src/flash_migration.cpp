// v1.23.0 (solo Pimoroni Pico Plus 2 W): copia dei file della flash interna
// sulla microSD (flash_migration.hpp; regole in docs/STORAGE.md).
#include "flash_migration.hpp"

#include "legacy_fs.hpp"
#include "storage.hpp"
#include "typed_files.hpp"

#include <algorithm>
#include <cctype>
#include <cstdio>
#include <cstring>
#include <map>

namespace fx::fmig {
namespace {
std::string lower(std::string s) {
    for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    return s;
}
bool iequals(const std::string& a, const std::string& b) { return a.size() == b.size() && lower(a) == lower(b); }
// "PICOCALC/X" e' sotto "PICOCALC" (senza distinguere le maiuscole, come FAT).
bool under(const std::string& path, const std::string& dir) {
    return path.size() > dir.size() && path[dir.size()] == '/' && iequals(path.substr(0, dir.size()), dir);
}
std::string joinPath(const std::string& dir, const std::string& name) { return dir.empty() ? name : dir + "/" + name; }
std::string snapshotName(std::size_t candidate) {
    return candidate == 0 ? std::string(SnapshotBase) : std::string("FLASHOL") + static_cast<char>('0' + candidate);
}
std::string kb(std::uint64_t bytes) { return std::to_string((bytes + 1023) / 1024) + " KB"; }
// E5 (v1.23.0): molti file della PicoCalc (.pcpict, .pcgraph...) finiscono con il
// loro CRC-32; il CRC-32 di un messaggio seguito dal suo CRC e' sempre la
// costante 0x2144DF1C, quindi due immagini diverse della stessa lunghezza hanno
// lo stesso CRC, e lo stesso vale con qualunque seme (il CRC e' affine: lo stato
// finale dipende solo dalla lunghezza). "Uguale" e la verifica della copia si
// decidono confrontando i byte; il CRC con il seme serve solo all'elenco del record.
std::uint32_t seed() { return storage::crc32("PicoCalc v1.23.0 flash->SD", 26); }
} // namespace

std::string snapshotPath(const std::string& snapshot, const std::string& path) {
    const std::string root = std::string("PICOCALC/") + snapshot;
    if (iequals(path, "PICOCALC")) return root;
    if (under(path, "PICOCALC")) return root + path.substr(8);
    return root + "/ROOT" + (path.empty() ? std::string() : "/" + path);
}

// ---------------------------------------------------------------- SD con la radice spostata (D10)
namespace {
class RootedFileSystem final : public files::FileSystem {
public:
    RootedFileSystem(files::FileSystem& sd, std::string root) : sd_(sd), root_(std::move(root)) {}
    const char* name() const noexcept override { return sd_.name(); }
    std::string describe() override { return sd_.describe(); }
    files::Status status() override { return sd_.status(); }
    files::Status list(const std::string& d, std::vector<files::Entry>& out) override { return sd_.list(map(d), out); }
    files::Status stat(const std::string& p, files::Entry& out) override { return sd_.stat(map(p), out); }
    files::Status openRead(const std::string& p, std::unique_ptr<files::Reader>& out) override { return sd_.openRead(map(p), out); }
    files::Status openWrite(const std::string& p, std::unique_ptr<files::Writer>& out) override { return sd_.openWrite(map(p), out); }
    files::Status remove(const std::string& p) override { return sd_.remove(map(p)); }
    files::Status rename(const std::string& a, const std::string& b) override { return sd_.rename(map(a), map(b)); }
    files::Status makeDirs(const std::string& p) override { return sd_.makeDirs(map(p)); }
    files::Status freeSpace(std::uint64_t& bytes) override { return sd_.freeSpace(bytes); }
private:
    std::string map(const std::string& path) const {
        std::string p = path;
        while (!p.empty() && (p.front() == '/' || p.front() == '\\')) p.erase(p.begin());
        if (iequals(p, "PICOCALC")) return root_;
        if (p.size() > 8 && (p[8] == '/' || p[8] == '\\') && iequals(p.substr(0, 8), "PICOCALC")) return root_ + "/" + p.substr(9);
        return p;
    }
    files::FileSystem& sd_;
    std::string root_;
};
} // namespace
std::unique_ptr<files::FileSystem> makeRooted(files::FileSystem& sd, const std::string& root) {
    return std::make_unique<RootedFileSystem>(sd, root);
}

// ---------------------------------------------------------------- riferimenti del record (D9)
void adjustReferences(Workspace& ws, const std::vector<std::string>& conflicts, const std::string& snapshot) {
    if (conflicts.empty()) return;
    auto conflict = [&](const std::string& path) {
        for (const std::string& c : conflicts) if (iequals(c, path)) return true;
        return false;
    };
    auto redirect = [&](std::string& path) {
        if (!path.empty() && !snapshot.empty() && conflict(path)) path = snapshotPath(snapshot, path);
    };
    // Il file aperto di una modalita' era quello della flash: il nome si toglie,
    // cosi' SAVE chiede un nome e non scrive sopra il file della SD.
    if (!ws.graph.project.empty() &&
        conflict(files::join(files::GraphFolder, ws.graph.project + files::ProjectExtension))) {
        ws.graph.project.clear();
        ws.graph.projectModified = true;
    }
    // I percorsi completi (overlay e sfondo di Graph) si spostano nella copia della flash.
    redirect(ws.graph.overlay);
    redirect(ws.graph.settings.backgroundFile);
#if FXAI_MODE_EACTIVITY
    if (!ws.eactivity.lastFile.empty()) {
        const std::string dir = ws.eactivity.folder.empty() ? std::string(files::fileType(files::FileType::EActivity).folder)
                                                            : files::join(files::fileType(files::FileType::EActivity).folder, ws.eactivity.folder);
        if (conflict(files::join(dir, ws.eactivity.lastFile))) ws.eactivity.lastFile.clear();
    }
#endif
#if FXAI_MODE_SPREADSHEET
    if (!ws.sheet.file.empty() && conflict(files::TypedStore::path(files::FileType::Spreadsheet, ws.sheet.file))) ws.sheet.file.clear();
#endif
#if FXAI_MODE_GEOMETRY
    if (!ws.geometry.file.empty() && conflict(files::TypedStore::path(files::FileType::Geometry, ws.geometry.file))) ws.geometry.file.clear();
#endif
#if FXAI_MODE_PICTUREPLOT
    if (!ws.pictplot.file.empty() && conflict(files::TypedStore::path(files::FileType::PicturePlot, ws.pictplot.file))) ws.pictplot.file.clear();
#endif
}

// ---------------------------------------------------------------- lavoro su un file
struct Migration::Job {
    int stage{0};
    std::unique_ptr<files::Reader> reader;
    std::unique_ptr<files::Reader> other;          // confronto: il file della SD letto insieme a quello della flash
    std::unique_ptr<files::Writer> writer;
    std::uint32_t crc{0};
    std::size_t size{0};
    std::string dst, tmp;
    std::vector<std::uint8_t> peer;                // blocco del secondo file
};

namespace {
// Legge esattamente `want` byte (meno solo alla fine del file).
files::Status readFull(files::Reader& r, std::uint8_t* out, std::size_t want, std::size_t& got) {
    got = 0;
    while (got < want) {
        std::size_t n = 0;
        const files::Status st = r.read(out + got, want - got, n);
        if (st != files::Status::Ok) return st;
        if (n == 0) break;
        got += n;
    }
    return files::Status::Ok;
}
} // namespace

Migration::Migration(storage::FlashDevice* fs, storage::FlashDevice* superblock) : fsDev_(fs), sbDev_(superblock) {}
Migration::~Migration() { closeJob(); }

void Migration::closeJob() {
    if (!job_) return;
    if (job_->writer) { (void)job_->writer->close(); job_->writer.reset(); }
    job_->reader.reset();
    job_->other.reset();
}

State Migration::probe() {
    closeJob();
    job_.reset();
    files_.clear(); folders_.clear(); problems_.clear(); blocked_.clear(); bytes_ = 0;
    if (fs_) fs_->unmount();
    fs_.reset();
    if (!fsDev_ || fsDev_->size() == 0) { state_ = State::NoRegion; return state_; }
    fs_ = std::make_unique<LegacyFs>(*fsDev_);
    switch (fs_->mount()) {
    case LegacyFs::Mount::Blank: state_ = State::Absent; break;
    case LegacyFs::Mount::Corrupt: state_ = State::Unreadable; break;
    case LegacyFs::Mount::NoDevice: state_ = State::NoRegion; break;
    case LegacyFs::Mount::Ok: walk(); state_ = State::Pending; break;
    }
    return state_;
}

// Visita del LittleFS: cartelle (anche vuote) e file con le regole di
// files::recover per i salvataggi interrotti della v1.22.1, senza scrivere.
void Migration::walk() {
    std::vector<std::string> stack{""};
    std::size_t listed = 0;
    while (!stack.empty()) {
        const std::string dir = stack.back();
        stack.pop_back();
        std::vector<files::Entry> entries;
        const files::Status st = fs_->list(dir.empty() ? "/" : dir, entries);
        if (st != files::Status::Ok) { problems_.push_back("cartella illeggibile: " + (dir.empty() ? std::string("/") : dir)); continue; }
        std::map<std::string, const files::Entry*> byName;
        for (const files::Entry& e : entries) {
            const std::string key = lower(e.name);
            if (byName.count(key)) { problems_.push_back("nome doppio (maiuscole): " + joinPath(dir, e.name)); continue; }
            byName[key] = &e;
        }
        std::vector<std::string> subdirs;
        for (const auto& kv : byName) {
            const files::Entry& e = *kv.second;
            const std::string path = joinPath(dir, e.name);
            if (++listed > MaxListed) { problems_.push_back("troppi file: " + path); continue; }
            if (e.directory) { folders_.push_back(path); subdirs.push_back(path); continue; }
            std::string logical = path, source = path;
            if (files::hasExtension(e.name, ".tmp")) {
                const std::string base = files::stem(e.name);
                if (byName.count(lower(base)) || !byName.count(lower(base + ".bak"))) continue;   // salvataggio non finito
                logical = joinPath(dir, base);                // il .tmp verificato prende il posto del file
            } else if (files::hasExtension(e.name, ".bak")) {
                const std::string base = files::stem(e.name);
                if (byName.count(lower(base)) || byName.count(lower(base + ".tmp"))) continue;
                logical = joinPath(dir, base);                // il file vecchio torna al suo posto
            }
            OldFile f;
            f.path = logical; f.source = source; f.size = e.size;
            files_.push_back(std::move(f));
            bytes_ += e.size;
        }
        // Ordine stabile: le cartelle in ordine di nome (lo stack le rovescia).
        for (auto it = subdirs.rbegin(); it != subdirs.rend(); ++it) stack.push_back(*it);
    }
    std::sort(folders_.begin(), folders_.end());
    std::sort(files_.begin(), files_.end(), [](const OldFile& a, const OldFile& b) { return a.path < b.path; });
}

std::vector<std::string> Migration::conflicts() const {
    std::vector<std::string> out;
    for (const OldFile& f : files_) if (f.action == OldFile::Action::Conflict) out.push_back(f.path);
    return out;
}
std::vector<std::string> Migration::unreadable() const {
    std::vector<std::string> out;
    for (const OldFile& f : files_) if (f.action == OldFile::Action::Unreadable) out.push_back(f.path);
    out.insert(out.end(), problems_.begin(), problems_.end());
    return out;
}

files::Status Migration::start(files::FileSystem& sd, Workspace& ws, std::function<bool()> saveRecord, bool abandon) {
    if (state_ != State::Pending) return files::Status::NotSupported;
    closeJob();
    job_.reset();
    sd_ = &sd; ws_ = &ws; saveRecord_ = std::move(saveRecord); abandon_ = abandon;
    for (OldFile& f : files_) { f.action = OldFile::Action::Unknown; f.crc = 0; f.snapshotDone = false; }
    blocked_.assign(folders_.size(), false);
    writes_.clear();
    snapshot_.clear();
    candidate_ = 0;
    index_ = 0;
    workDone_ = 0;
    workTotal_ = folders_.size() + 2 * files_.size() + 4;
    outcome_ = Outcome::None;
    message_.clear(); current_.clear();
    buffer_.resize(ChunkBytes);
    phase_ = Phase::Prepare;
    return files::Status::Ok;
}

std::size_t Migration::total() const { return workTotal_; }
std::size_t Migration::done() const { return std::min(workDone_, workTotal_); }

void Migration::finish(Outcome o, std::string message) {
    closeJob();
    job_.reset();
    phase_ = Phase::Idle;
    outcome_ = o;
    message_ = std::move(message);
    current_.clear();
    buffer_.clear();
    buffer_.shrink_to_fit();
}

bool Migration::writeProtected() {
    if (!sd_ || sd_->status() != files::Status::Ok) return false;
    const std::string probe = ".fmprobe";               // nella radice: c'e' sempre
    std::unique_ptr<files::Writer> w;
    files::Status st = sd_->openWrite(probe, w);
    if (st == files::Status::Ok) {
        const char b = 0;
        st = w->write(&b, 1);
        const files::Status cs = w->close();
        if (st == files::Status::Ok) st = cs;
        w.reset();
        (void)sd_->remove(probe);
    }
    return st == files::Status::IoError;
}

void Migration::failSd(files::Status st, const std::string& what) {
    // Nessun file parziale: il .tmp si toglie se la scheda c'e' ancora (altrimenti
    // lo toglie la ripresa, come recover()).
    std::string tmp = job_ ? job_->tmp : std::string();
    closeJob();
    if (!tmp.empty() && sd_ && sd_->status() == files::Status::Ok) {
        files::Entry e;
        if (sd_->stat(tmp, e) == files::Status::Ok && !e.directory) (void)sd_->remove(tmp);
    }
    switch (st) {
    case files::Status::NoCard:
        finish(Outcome::NoCard, "microSD assente: inserire la microSD (i file restano intatti nella flash; la copia riprende)");
        return;
    case files::Status::Full:
        finish(Outcome::Full, "microSD piena: liberare spazio (" + what + "); i file restano nella flash");
        return;
    case files::Status::Unformatted:
        finish(Outcome::Unformatted, std::string("microSD ") + files::statusMessage(st));
        return;
    default:
        if (st == files::Status::IoError && writeProtected()) {
            finish(Outcome::WriteProtected, "microSD protetta in scrittura: togliere la protezione; i file restano nella flash");
            return;
        }
        finish(Outcome::IoError, "errore della microSD (" + what + "): " + files::statusMessage(st) + "; i file restano nella flash");
        return;
    }
}

bool Migration::abandonUnreadable(Workspace& ws, const std::function<bool()>& saveRecord) {
    if (state_ != State::Unreadable) return false;
    ArchiveState a;
    a.migrated = true;
    a.abandoned = 1;
    ws.archive = a;
    if (saveRecord && !saveRecord()) { finish(Outcome::RecordFailed, "record del workspace non salvato: la flash vecchia resta com'e'"); return false; }
    if (!sbDev_ || !sbDev_->erase(0, sbDev_->size())) { finish(Outcome::IoError, "superblocco non cancellato: si riprova"); return false; }
    if (fs_) fs_->unmount();
    state_ = State::Absent;
    result_ = a;
    finish(Outcome::Done, "flash interna liberata (LittleFS illeggibile lasciato su conferma)");
    return true;
}

void Migration::cancelled() {
    // AC: nessun file parziale (il .tmp si toglie), la migrazione resta in sospeso.
    const std::string tmp = job_ ? job_->tmp : std::string();
    closeJob();
    if (!tmp.empty() && sd_ && sd_->status() == files::Status::Ok) {
        files::Entry e;
        if (sd_->stat(tmp, e) == files::Status::Ok && !e.directory) (void)sd_->remove(tmp);
    }
    finish(Outcome::Break, "Break: copia interrotta; i file restano nella flash e la copia riprende");
}

// ---------------------------------------------------------------- passi
bool Migration::stepCompare(step::Budget& b) {
    OldFile& f = files_[index_];
    auto done = [&](OldFile::Action a) { f.action = a; job_.reset(); ++index_; ++workDone_; return true; };
    if (!job_) {
        job_ = std::make_unique<Job>();
        current_ = f.path;
        const files::Status st = fs_->openRead(f.source, job_->reader);
        if (st != files::Status::Ok) return done(OldFile::Action::Unreadable);
        job_->crc = seed();
        job_->stage = 1;
    }
    Job& j = *job_;
    if (j.stage == 1) {                    // dimensione e CRC (con il seme) del file della flash
        for (;;) {
            if (!b.consume()) return true;
            std::size_t got = 0;
            const files::Status st = j.reader->read(buffer_.data(), buffer_.size(), got);
            if (st != files::Status::Ok) return done(OldFile::Action::Unreadable);
            if (!got) break;
            j.crc = storage::crc32(buffer_.data(), got, j.crc);
            j.size += got;
        }
        j.reader.reset();
        f.crc = j.crc;
        f.size = static_cast<std::uint32_t>(j.size);
        for (std::size_t k = 0; k < folders_.size(); ++k)
            if (blocked_[k] && under(f.path, folders_[k])) return done(OldFile::Action::Conflict);
        files::Entry e;
        const files::Status s = sd_->stat(f.path, e);
        if (s == files::Status::NotFound) return done(OldFile::Action::Copy);
        if (s != files::Status::Ok) { failSd(s, "confronto di " + f.path); return false; }
        if (e.directory || e.size != f.size) return done(OldFile::Action::Conflict);
        if (fs_->openRead(f.source, j.reader) != files::Status::Ok) return done(OldFile::Action::Unreadable);
        const files::Status o = sd_->openRead(f.path, j.other);
        if (o != files::Status::Ok) { failSd(o, "confronto di " + f.path); return false; }
        j.peer.resize(buffer_.size());
        j.stage = 2;
    }
    for (;;) {                             // stage 2: i byte dei due file, a blocchi
        if (!b.consume()) return true;
        std::size_t a = 0, c = 0;
        const files::Status sa = readFull(*j.reader, buffer_.data(), buffer_.size(), a);
        if (sa != files::Status::Ok) return done(OldFile::Action::Unreadable);
        const files::Status sc = readFull(*j.other, j.peer.data(), j.peer.size(), c);
        if (sc != files::Status::Ok) { failSd(sc, "confronto di " + f.path); return false; }
        if (a != c || std::memcmp(buffer_.data(), j.peer.data(), a) != 0) return done(OldFile::Action::Conflict);
        if (a == 0) return done(OldFile::Action::Identical);
    }
}

// Cartella dei conflitti: la prima tra FLASHOLD, FLASHOL1...FLASHOL9 in cui ogni
// file gia' presente e' uguale a quello della flash (scelta stabile dopo un riavvio).
bool Migration::stepSnapshot(step::Budget& b) {
    if (candidate_ > 9) { finish(Outcome::NoSnapshot, "cartelle PICOCALC/FLASHOLD...FLASHOL9 gia' usate da altri file: liberarne una"); return false; }
    const std::string name = snapshotName(candidate_);
    auto reject = [&]() {
        closeJob(); job_.reset();
        for (OldFile& f : files_) f.snapshotDone = false;
        ++candidate_; index_ = 0;
    };
    if (index_ == 0 && !job_) {
        files::Entry e;
        const files::Status s = sd_->stat("PICOCALC/" + name, e);
        if (s == files::Status::Ok && !e.directory) { reject(); return true; }
        if (s != files::Status::Ok && s != files::Status::NotFound) { failSd(s, "cartella dei conflitti"); return false; }
    }
    while (index_ < files_.size()) {
        OldFile& f = files_[index_];
        if (f.action == OldFile::Action::Unreadable) { ++index_; continue; }
        const std::string dst = snapshotPath(name, f.path);
        if (!job_) {
            if (!b.consume()) return true;
            files::Entry e;
            const files::Status s = sd_->stat(dst, e);
            if (s == files::Status::NotFound) { ++index_; continue; }
            if (s != files::Status::Ok) { failSd(s, "cartella dei conflitti"); return false; }
            if (e.directory || e.size != f.size) { reject(); return true; }
            job_ = std::make_unique<Job>();
            const files::Status o = sd_->openRead(dst, job_->other);
            if (o != files::Status::Ok) { failSd(o, "cartella dei conflitti"); return false; }
            if (fs_->openRead(f.source, job_->reader) != files::Status::Ok) { f.action = OldFile::Action::Unreadable; job_.reset(); ++index_; continue; }
            job_->peer.resize(buffer_.size());
            current_ = dst;
        }
        Job& j = *job_;
        bool same = true;
        for (;;) {                              // i byte della copia gia' presente e della flash
            if (!b.consume()) return true;
            std::size_t a = 0, c = 0;
            const files::Status sa = readFull(*j.reader, buffer_.data(), buffer_.size(), a);
            if (sa != files::Status::Ok) { f.action = OldFile::Action::Unreadable; break; }
            const files::Status sc = readFull(*j.other, j.peer.data(), j.peer.size(), c);
            if (sc != files::Status::Ok) { failSd(sc, "lettura di " + dst); return false; }
            if (a != c || std::memcmp(buffer_.data(), j.peer.data(), a) != 0) { same = false; break; }
            if (a == 0) break;
        }
        job_.reset();
        if (f.action == OldFile::Action::Unreadable) { ++index_; continue; }
        if (!same) { reject(); return true; }
        f.snapshotDone = true;
        ++index_;
    }
    snapshot_ = name;
    return true;
}

bool Migration::stepWrite(step::Budget& b) {
    const auto [fi, toSnapshot] = writes_[index_];
    OldFile& f = files_[fi];
    if (!job_) {
        job_ = std::make_unique<Job>();
        job_->dst = toSnapshot ? snapshotPath(snapshot_, f.path) : f.path;
        job_->tmp = job_->dst + ".tmp";
        current_ = job_->dst;
    }
    Job& j = *job_;
    auto next = [&]() { job_.reset(); ++index_; ++workDone_; };
    auto unreadable = [&]() {
        const std::string tmp = j.tmp;
        closeJob();
        files::Entry e;
        if (sd_->stat(tmp, e) == files::Status::Ok && !e.directory) (void)sd_->remove(tmp);
        f.action = OldFile::Action::Unreadable;
        next();
    };
    for (;;) {
        switch (j.stage) {
        case 0: {   // un .tmp rimasto da un'interruzione si toglie; la destinazione non deve esistere
            if (!b.consume()) return true;
            files::Entry e;
            files::Status s = sd_->stat(j.tmp, e);
            if (s == files::Status::Ok && e.directory) {   // E10: una cartella dell'utente non si tocca
                finish(Outcome::IoError, "sulla microSD c'e' la cartella " + j.tmp + ": spostarla o rinominarla sul PC; i file restano nella flash");
                return false;
            }
            if (s == files::Status::Ok) { s = sd_->remove(j.tmp); if (s != files::Status::Ok) { failSd(s, j.tmp); return false; } }
            else if (s != files::Status::NotFound) { failSd(s, j.tmp); return false; }
            s = sd_->stat(j.dst, e);
            if (s == files::Status::Ok) { finish(Outcome::IoError, "sulla microSD e' comparso " + j.dst + " durante la copia: riprovare"); return false; }
            if (s != files::Status::NotFound) { failSd(s, j.dst); return false; }
            j.stage = 1;
            break;
        }
        case 1: {
            const files::Status o = fs_->openRead(f.source, j.reader);
            if (o != files::Status::Ok) { unreadable(); return true; }
            const files::Status w = sd_->openWrite(j.tmp, j.writer);
            if (w != files::Status::Ok) { failSd(w, "scrittura di " + j.dst); return false; }
            j.crc = seed(); j.size = 0;
            j.stage = 2;
            break;
        }
        case 2: {
            if (!b.consume()) return true;
            std::size_t got = 0;
            const files::Status r = j.reader->read(buffer_.data(), buffer_.size(), got);
            if (r != files::Status::Ok) { unreadable(); return true; }
            if (got == 0) {
                j.reader.reset();
                const files::Status c = j.writer->close();
                j.writer.reset();
                if (c != files::Status::Ok) { failSd(c, "scrittura di " + j.dst); return false; }
                // La flash deve dare gli stessi byte del confronto.
                if (j.crc != f.crc || j.size != f.size) { unreadable(); return true; }
                // Verifica: il .tmp riletto dalla SD contro il file riletto dalla flash, byte per
                // byte (E5: il CRC-32 non distingue due file della stessa lunghezza che finiscono
                // con il loro CRC, anche con un seme: e' affine e lo stato finale dipende solo
                // dalla lunghezza). Il CRC resta per l'elenco del record.
                const files::Status o = sd_->openRead(j.tmp, j.reader);
                if (o != files::Status::Ok) { failSd(o, "verifica di " + j.dst); return false; }
                if (fs_->openRead(f.source, j.other) != files::Status::Ok) { unreadable(); return true; }
                j.peer.resize(buffer_.size());
                j.size = 0;
                j.stage = 3;
                break;
            }
            const files::Status w = j.writer->write(buffer_.data(), got);
            if (w != files::Status::Ok) { failSd(w, "scrittura di " + j.dst); return false; }
            j.crc = storage::crc32(buffer_.data(), got, j.crc);
            j.size += got;
            break;
        }
        case 3: {   // rilettura del .tmp e della flash, confronto dei byte
            if (!b.consume()) return true;
            std::size_t got = 0, want = 0;
            const files::Status r = readFull(*j.reader, buffer_.data(), buffer_.size(), got);
            if (r != files::Status::Ok) { failSd(r, "verifica di " + j.dst); return false; }
            const files::Status s = readFull(*j.other, j.peer.data(), j.peer.size(), want);
            if (s != files::Status::Ok) { unreadable(); return true; }
            if (got != want || std::memcmp(buffer_.data(), j.peer.data(), got) != 0) {
                failSd(files::Status::IoError, "verifica di " + j.dst + ": byte diversi");
                return false;
            }
            j.size += got;
            if (got) break;
            j.reader.reset(); j.other.reset();
            if (j.size != f.size) { failSd(files::Status::IoError, "verifica di " + j.dst); return false; }
            const files::Status n = sd_->rename(j.tmp, j.dst);
            if (n != files::Status::Ok) { failSd(n, "rinomina di " + j.dst); return false; }
            if (toSnapshot) f.snapshotDone = true;
            next();
            return true;
        }
        default: next(); return true;
        }
    }
}

bool Migration::step(step::Budget& b) {
    for (;;) {
        switch (phase_) {
        case Phase::Idle: return true;
        case Phase::Prepare: {
            const files::Status st = sd_->status();
            if (st != files::Status::Ok) { failSd(st, "microSD"); return true; }
            phase_ = Phase::Folders; index_ = 0;
            break;
        }
        case Phase::Folders:   // una cartella della flash che sulla SD e' un file: i file sotto sono conflitti
            while (index_ < folders_.size()) {
                if (!b.consume()) return false;
                files::Entry e;
                const files::Status s = sd_->stat(folders_[index_], e);
                if (s == files::Status::Ok && !e.directory) blocked_[index_] = true;
                else if (s != files::Status::Ok && s != files::Status::NotFound) { failSd(s, folders_[index_]); return true; }
                ++index_; ++workDone_;
            }
            phase_ = Phase::Compare; index_ = 0;
            break;
        case Phase::Compare:
            while (index_ < files_.size()) {
                if (b.exhausted()) return false;
                if (!stepCompare(b)) return true;
                if (b.exhausted() && index_ < files_.size()) return false;
            }
            phase_ = std::any_of(files_.begin(), files_.end(), [](const OldFile& f) { return f.action == OldFile::Action::Conflict; }) ||
                             std::any_of(blocked_.begin(), blocked_.end(), [](bool x) { return x; })
                         ? Phase::Snapshot : Phase::Space;
            index_ = 0; candidate_ = 0;
            break;
        case Phase::Snapshot:
            if (!stepSnapshot(b)) return true;
            if (snapshot_.empty()) return false;
            phase_ = Phase::Space;
            break;
        case Phase::Space: {
            std::uint64_t need = 64u * 1024u, free = 0;
            writes_.clear();
            for (std::size_t i = 0; i < files_.size(); ++i)
                if (files_[i].action == OldFile::Action::Copy) { writes_.push_back({i, false}); need += files_[i].size; }
            if (!snapshot_.empty())
                for (std::size_t i = 0; i < files_.size(); ++i)
                    if (files_[i].action != OldFile::Action::Unreadable && !files_[i].snapshotDone) { writes_.push_back({i, true}); need += files_[i].size; }
            const files::Status st = sd_->freeSpace(free);
            if (st != files::Status::Ok) { failSd(st, "spazio libero"); return true; }
            if (!writes_.empty() && free < need) {
                finish(Outcome::Full, "microSD piena: servono " + kb(need) + ", liberi " + kb(free) + "; i file restano nella flash");
                return true;
            }
            workTotal_ = workDone_ + folders_.size() * (snapshot_.empty() ? 1 : 2) + writes_.size() + 4;
            phase_ = Phase::MakeDirs; index_ = 0;
            break;
        }
        case Phase::MakeDirs: {
            // Le cartelle della flash (anche vuote) nella SD e, con i conflitti, nella copia.
            const std::size_t mainCount = folders_.size();
            const std::size_t count = snapshot_.empty() ? mainCount : 2 * mainCount + 1;
            while (index_ < count) {
                if (!b.consume()) return false;
                std::string dir;
                if (index_ < mainCount) {
                    bool skip = false;
                    for (std::size_t k = 0; k < mainCount; ++k)
                        if (blocked_[k] && (iequals(folders_[index_], folders_[k]) || under(folders_[index_], folders_[k]))) skip = true;
                    if (skip) { ++index_; ++workDone_; continue; }
                    dir = folders_[index_];
                } else if (index_ == mainCount) dir = "PICOCALC/" + snapshot_;
                else dir = snapshotPath(snapshot_, folders_[index_ - mainCount - 1]);
                current_ = dir;
                const files::Status s = sd_->makeDirs(dir);
                if (s != files::Status::Ok) { failSd(s, "cartella " + dir); return true; }
                ++index_; ++workDone_;
            }
            phase_ = Phase::Write; index_ = 0;
            break;
        }
        case Phase::Write:
            while (index_ < writes_.size()) {
                if (b.exhausted()) return false;
                if (!stepWrite(b)) return true;
            }
            phase_ = Phase::Verify; index_ = 0;
            break;
        case Phase::Verify: {   // ogni file leggibile ha la sua copia uguale sulla SD
            if (!b.consume()) return false;
            for (const OldFile& f : files_) {
                if (f.action == OldFile::Action::Unreadable || f.action == OldFile::Action::Unknown) continue;
                files::Entry e;
                if (f.action != OldFile::Action::Conflict) {
                    const files::Status s = sd_->stat(f.path, e);
                    if (s != files::Status::Ok || e.directory || e.size != f.size) { failSd(s == files::Status::Ok ? files::Status::IoError : s, "verifica di " + f.path); return true; }
                }
                if (!snapshot_.empty()) {
                    const std::string dst = snapshotPath(snapshot_, f.path);
                    const files::Status s = sd_->stat(dst, e);
                    if (s != files::Status::Ok || e.directory || e.size != f.size) { failSd(s == files::Status::Ok ? files::Status::IoError : s, "verifica di " + dst); return true; }
                }
            }
            ++workDone_;
            phase_ = Phase::Report;
            break;
        }
        case Phase::Report: {
            if (!b.consume()) return false;
            const std::string text = reportText();
            const files::Status s = files::writeAtomic(*sd_, ReportFile, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
            if (s != files::Status::Ok) { failSd(s, "rapporto " + std::string(ReportFile)); return true; }
            ++workDone_;
            phase_ = Phase::Commit;
            break;
        }
        case Phase::Commit: {
            const std::vector<std::string> bad = unreadable();
            if (!bad.empty() && !abandon_) {
                finish(Outcome::NeedsConfirm, std::to_string(bad.size()) + " file illeggibili restano nella flash: F3 per concludere (si perdono), F1 per riprovare");
                return true;
            }
            ArchiveState a;
            a.migrated = true;
            std::uint32_t crc = seed();
            for (const OldFile& f : files_) {
                switch (f.action) {
                case OldFile::Action::Copy: ++a.copied; break;
                case OldFile::Action::Identical: ++a.identical; break;
                case OldFile::Action::Conflict: ++a.conflicts; break;
                default: break;
                }
                crc = storage::crc32(f.path.data(), f.path.size(), crc);
                const std::uint32_t fields[2] = {f.size, f.crc};
                crc = storage::crc32(fields, sizeof fields, crc);
            }
            a.abandoned = static_cast<std::uint32_t>(bad.size());
            a.folders = static_cast<std::uint32_t>(folders_.size());
            a.snapshot = snapshot_;
            a.listCrc = crc;
            ws_->archive = a;
            adjustReferences(*ws_, conflicts(), snapshot_);
            if (saveRecord_ && !saveRecord_()) {
                finish(Outcome::RecordFailed, "i file sono sulla microSD ma il record non si e' salvato: si riprova al prossimo avvio");
                return true;
            }
            result_ = a;
            ++workDone_;
            phase_ = Phase::Invalidate;
            break;
        }
        case Phase::Invalidate: {
            // Solo ora il superblocco della v1.22.1 si cancella (blocchi 0 e 1). Se la
            // cancellazione non riesce il LittleFS resta montato e valido: al prossimo
            // avvio la migrazione trova tutto uguale e riprova.
            const bool erased = sbDev_ && sbDev_->erase(0, sbDev_->size());
            if (erased) { if (fs_) fs_->unmount(); state_ = State::Absent; }
            ++workDone_;
            finish(Outcome::Done, erased ? std::string() : std::string("superblocco della flash vecchia non cancellato: si riprova al prossimo avvio"));
            return true;
        }
        }
    }
}

std::string Migration::reportText() const {
    std::string t;
    t += "Migrazione dei file della flash interna (LittleFS della v1.22.1) sulla microSD\n";
    t += std::string("Firmware ") + FXAI_VERSION_STRING + "\n\n";
    std::size_t copied = 0, same = 0, conf = 0, bad = 0;
    for (const OldFile& f : files_) {
        switch (f.action) {
        case OldFile::Action::Copy: ++copied; break;
        case OldFile::Action::Identical: ++same; break;
        case OldFile::Action::Conflict: ++conf; break;
        case OldFile::Action::Unreadable: ++bad; break;
        default: break;
        }
    }
    t += "File copiati nel loro percorso: " + std::to_string(copied) + "\n";
    t += "File gia' sulla microSD uguali (saltati): " + std::to_string(same) + "\n";
    t += "Conflitti (resta il file della microSD): " + std::to_string(conf) + "\n";
    if (!snapshot_.empty()) t += "Copia completa della flash in PICOCALC/" + snapshot_ + " (stessa struttura, stessi nomi)\n";
    t += "File illeggibili: " + std::to_string(bad + problems_.size()) + "\n";
    t += "Cartelle: " + std::to_string(folders_.size()) + "\n\n";
    for (const OldFile& f : files_) {
        const char* tag = f.action == OldFile::Action::Copy ? "copiato" : f.action == OldFile::Action::Identical ? "uguale"
                        : f.action == OldFile::Action::Conflict ? "conflitto" : "illeggibile";
        t += std::string("[") + tag + "] " + f.path + " " + std::to_string(f.size) + " B";
        if (f.source != f.path) t += " (da " + f.source + ")";
        t += "\n";
    }
    for (const std::string& p : problems_) t += "[illeggibile] " + p + "\n";
    for (const std::string& d : folders_) t += "[cartella] " + d + "\n";
    return t;
}

std::string bootNotice(const Migration& m, files::FileSystem* sd) {
    if (m.state() == State::Unreadable)
        return "Data ERROR: LittleFS della v1.22.1 nella flash interna illeggibile (non formattato, nulla e' cancellato); "
               "SYSTEM > FLASH per i dettagli";
    if (m.state() != State::Pending || m.files().empty()) return {};
    const bool card = sd && sd->status() == files::Status::Ok;
    if (card) return {};
    return "Storage ERROR: inserire la microSD per copiare " + std::to_string(m.files().size()) +
           " file della flash interna (restano intatti)";
}

} // namespace fx::fmig
