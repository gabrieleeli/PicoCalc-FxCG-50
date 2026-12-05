// v1.24.0 (solo Pimoroni Pico Plus 2 W): SD con la radice spostata (include/rooted_fs.hpp).
#include "rooted_fs.hpp"
#include <cctype>

namespace fx::oldflash {
namespace {
bool iequals(const std::string& a, const std::string& b) {
    if (a.size() != b.size()) return false;
    for (std::size_t i = 0; i < a.size(); ++i)
        if (std::tolower(static_cast<unsigned char>(a[i])) != std::tolower(static_cast<unsigned char>(b[i]))) return false;
    return true;
}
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
} // namespace fx::oldflash
