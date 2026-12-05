// v1.23.0 (solo Pimoroni Pico Plus 2 W): lettore in sola lettura del LittleFS
// della v1.9.0-v1.22.1 (legacy_fs.hpp). Stessa configurazione del
// LittleFsFileSystem della v1.22.1 (src/flash_fs.cpp della v1.22.1): blocchi
// della regione, read_size 16, pagine della flash, cache 512 byte, lookahead
// 128 byte; ma qui non esiste un percorso che formatti o scriva.
#include "legacy_fs.hpp"

#include "storage.hpp"

#include "lfs.h"

#include <cstdio>
#include <cstring>

namespace fx::fmig {
namespace {
constexpr std::size_t kReadSize = 16;
constexpr std::size_t kCacheBytes = 512;
constexpr std::size_t kLookaheadBytes = 128;

files::Status map(int err) {
    switch (err) {
    case LFS_ERR_OK: return files::Status::Ok;
    case LFS_ERR_NOENT: return files::Status::NotFound;
    case LFS_ERR_NOTDIR: return files::Status::NotFound;
    case LFS_ERR_ISDIR: return files::Status::NotFound;
    case LFS_ERR_CORRUPT: return files::Status::Corrupt;
    case LFS_ERR_NAMETOOLONG: return files::Status::InvalidName;
    case LFS_ERR_FBIG: return files::Status::TooLarge;
    default: return files::Status::IoError;
    }
}
std::string normal(const std::string& path) {
    std::string out;
    std::string cur;
    for (char c : path) {
        if (c == '/' || c == '\\') { if (!cur.empty()) { out += "/" + cur; cur.clear(); } }
        else cur += c;
    }
    if (!cur.empty()) out += "/" + cur;
    return out.empty() ? std::string("/") : out;
}
} // namespace

struct LegacyFs::Impl {
    explicit Impl(storage::FlashDevice& d) : dev(d) {}
    storage::FlashDevice& dev;
    lfs_t lfs{};
    lfs_config cfg{};
    alignas(4) std::uint8_t readBuffer[kCacheBytes]{};
    alignas(4) std::uint8_t progBuffer[kCacheBytes]{};
    alignas(4) std::uint8_t lookahead[kLookaheadBytes]{};
    bool tried{false};
    Mount result{Mount::NoDevice};
    int lastError{0};

    static int bdRead(const lfs_config* c, lfs_block_t block, lfs_off_t off, void* buffer, lfs_size_t size) {
        auto* self = static_cast<Impl*>(c->context);
        return self->dev.read(static_cast<std::size_t>(block) * c->block_size + off, buffer, size) ? 0 : LFS_ERR_IO;
    }
    // Il lettore non scrive mai: con LFS_READONLY LittleFS non le chiama, senza
    // (test sull'host) rispondono con un errore e la flash resta com'e'.
    static int bdProg(const lfs_config*, lfs_block_t, lfs_off_t, const void*, lfs_size_t) { return LFS_ERR_IO; }
    static int bdErase(const lfs_config*, lfs_block_t) { return LFS_ERR_IO; }
    static int bdSync(const lfs_config*) { return 0; }

    std::size_t blockCount() const { return dev.eraseSize() ? dev.size() / dev.eraseSize() : 0; }
    void configure() {
        cfg = lfs_config{};
        cfg.context = this;
        cfg.read = bdRead;
        cfg.prog = bdProg;
        cfg.erase = bdErase;
        cfg.sync = bdSync;
        cfg.read_size = kReadSize;
        cfg.prog_size = static_cast<lfs_size_t>(dev.programSize());
        cfg.block_size = static_cast<lfs_size_t>(dev.eraseSize());
        cfg.block_count = static_cast<lfs_size_t>(blockCount());
        cfg.block_cycles = 500;
        cfg.cache_size = kCacheBytes;
        cfg.lookahead_size = kLookaheadBytes;
        cfg.read_buffer = readBuffer;
        cfg.prog_buffer = progBuffer;
        cfg.lookahead_buffer = lookahead;
    }
    bool blank() {
        if (dev.size() < 2 * dev.eraseSize()) return false;
        std::uint8_t buf[256];
        for (std::size_t off = 0; off < 2 * dev.eraseSize(); off += sizeof buf) {
            if (!dev.read(off, buf, sizeof buf)) return false;
            for (std::uint8_t b : buf) if (b != 0xFF) return false;
        }
        return true;
    }
};

namespace {
class LegacyReader final : public files::Reader {
public:
    explicit LegacyReader(lfs_t& lfs) : lfs_(lfs) {}
    ~LegacyReader() override { if (open_) lfs_file_close(&lfs_, &file_); }
    files::Status open(const char* path) {
        fcfg_.buffer = buffer_;
        const int err = lfs_file_opencfg(&lfs_, &file_, path, LFS_O_RDONLY, &fcfg_);
        open_ = err == 0;
        return map(err);
    }
    files::Status read(void* data, std::size_t length, std::size_t& got) override {
        got = 0;
        if (!open_) return files::Status::IoError;
        const lfs_ssize_t n = lfs_file_read(&lfs_, &file_, data, static_cast<lfs_size_t>(length));
        if (n < 0) return map(static_cast<int>(n));
        got = static_cast<std::size_t>(n);
        return files::Status::Ok;
    }
private:
    lfs_t& lfs_;
    lfs_file_t file_{};
    lfs_file_config fcfg_{};
    alignas(4) std::uint8_t buffer_[kCacheBytes]{};
    bool open_{false};
};
} // namespace

LegacyFs::LegacyFs(storage::FlashDevice& device) : impl_(std::make_unique<Impl>(device)) {}
LegacyFs::~LegacyFs() { unmount(); }
bool LegacyFs::mounted() const noexcept { return impl_->tried && impl_->result == Mount::Ok; }
int LegacyFs::lastError() const noexcept { return impl_->lastError; }
std::size_t LegacyFs::blockCount() const noexcept { return impl_->blockCount(); }
std::size_t LegacyFs::blockSize() const noexcept { return impl_->dev.eraseSize(); }
bool LegacyFs::superblockBlank() { return impl_->blank(); }

LegacyFs::Mount LegacyFs::mount() {
    Impl& m = *impl_;
    if (m.tried) return m.result;
    m.tried = true;
    if (m.blockCount() < 2 || m.dev.programSize() == 0 || m.dev.programSize() > kCacheBytes || kCacheBytes % m.dev.programSize()) {
        m.result = Mount::NoDevice;
        return m.result;
    }
    if (m.blank()) { m.result = Mount::Blank; return m.result; }   // mai formattato o gia' invalidato
    m.configure();
    const int err = lfs_mount(&m.lfs, &m.cfg);
    m.lastError = err;
    if (err) {
        // Nessuna formattazione: i dati restano dove sono (stato Corrupt, la
        // migrazione chiede conferma prima di liberare l'area).
        std::printf("[fmig] LittleFS della v1.22.1 non montabile (%d): nessuna formattazione\n", err);
        m.result = Mount::Corrupt;
        return m.result;
    }
    m.result = Mount::Ok;
    return m.result;
}
void LegacyFs::unmount() {
    if (impl_ && impl_->tried && impl_->result == Mount::Ok) lfs_unmount(&impl_->lfs);
    if (impl_) { impl_->tried = false; impl_->result = Mount::NoDevice; }
}

files::Status LegacyFs::list(const std::string& dirPath, std::vector<files::Entry>& out) {
    if (!mounted()) return files::Status::NotSupported;
    out.clear();
    lfs_dir_t dir{};
    int err = lfs_dir_open(&impl_->lfs, &dir, normal(dirPath).c_str());
    if (err) { impl_->lastError = err; return map(err); }
    lfs_info info{};
    while ((err = lfs_dir_read(&impl_->lfs, &dir, &info)) > 0) {
        if (std::strcmp(info.name, ".") == 0 || std::strcmp(info.name, "..") == 0) continue;
        out.push_back({info.name, static_cast<std::uint32_t>(info.size), info.type == LFS_TYPE_DIR});
    }
    lfs_dir_close(&impl_->lfs, &dir);
    if (err < 0) { impl_->lastError = err; return map(err); }
    return files::Status::Ok;
}

files::Status LegacyFs::stat(const std::string& path, files::Entry& out) {
    if (!mounted()) return files::Status::NotSupported;
    const std::string p = normal(path);
    if (p == "/") { out = {"", 0, true}; return files::Status::Ok; }
    lfs_info info{};
    const int err = lfs_stat(&impl_->lfs, p.c_str(), &info);
    if (err) { impl_->lastError = err; return map(err); }
    out = {info.name, static_cast<std::uint32_t>(info.size), info.type == LFS_TYPE_DIR};
    return files::Status::Ok;
}

files::Status LegacyFs::openRead(const std::string& path, std::unique_ptr<files::Reader>& out) {
    if (!mounted()) return files::Status::NotSupported;
    auto r = std::make_unique<LegacyReader>(impl_->lfs);
    const files::Status st = r->open(normal(path).c_str());
    if (st == files::Status::Ok) out = std::move(r);
    return st;
}

} // namespace fx::fmig
