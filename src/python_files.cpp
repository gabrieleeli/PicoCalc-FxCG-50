// v1.22.0 — i file per import della modalita' Python sulla SD (include/python_files.hpp).
#include "python_files.hpp"
#include "code_store.hpp"
#include "lib_manager.hpp"
#include <algorithm>

namespace fx::py {

void SdFiles::set(files::FileSystem* fs, std::string folder, std::vector<std::pair<std::string, std::string>> libs) {
    fs_ = fs;
    folder_ = std::move(folder);
    libs_ = std::move(libs);
    dirs_.clear();
}

void SdFiles::setInstalled(files::FileSystem* fs, std::string folder) {
    std::vector<std::pair<std::string, std::string>> libs;
    if (fs && fs->status() == files::Status::Ok)
        for (const libs::Installed& l : libs::listInstalled(*fs, "py"))
            if (l.manifestOk) libs.emplace_back(l.manifest.name, l.root);
    set(fs, std::move(folder), std::move(libs));
}

std::vector<std::string> SdFiles::sysPath() const {
    std::vector<std::string> p{""};
    for (const auto& l : libs_) p.push_back("/lib/" + l.first);
    p.push_back("/builtin");
    return p;
}

const std::vector<files::Entry>* SdFiles::listing(const std::string& dir) {
    auto it = dirs_.find(dir);
    if (it == dirs_.end()) {
        std::vector<files::Entry> entries;
        if (fs_->list(dir, entries) != files::Status::Ok) entries.clear();
        it = dirs_.emplace(dir, std::move(entries)).first;
    }
    return &it->second;
}

bool SdFiles::resolve(const std::string& path, std::string& real, Kind& kind) {
    if (!fs_ || path.find("..") != std::string::npos || path.find('\\') != std::string::npos) return false;
    std::string rest;
    if (path.rfind("/lib/", 0) == 0) {
        const std::string tail = path.substr(5);
        const std::size_t s = tail.find('/');
        const std::string name = tail.substr(0, s);
        const auto lib = std::find_if(libs_.begin(), libs_.end(), [&](const auto& l) { return l.first == name; });
        if (lib == libs_.end()) return false;
        real = lib->second;
        if (s != std::string::npos) rest = tail.substr(s + 1);
    } else {
        if (path.empty() || path[0] == '/') return false;
        real = folder_;
        rest = path;
    }
    kind = Kind::Dir;
    for (std::size_t a = 0; a < rest.size();) {
        std::size_t b = rest.find('/', a);
        if (b == std::string::npos) b = rest.size();
        const std::string part = rest.substr(a, b - a);
        if (part.empty() || kind != Kind::Dir) return false;
        const std::vector<files::Entry>* entries = listing(real);
        const auto e = std::find_if(entries->begin(), entries->end(), [&](const files::Entry& x) { return x.name == part; });
        if (e == entries->end()) return false;     // FAT troverebbe anche "Frazioni.py": CPython no
        real += "/" + e->name;
        kind = e->directory ? Kind::Dir : Kind::File;
        a = b + 1;
    }
    return true;
}

Files::Kind SdFiles::stat(const std::string& path) {
    std::string real;
    Kind kind = Kind::None;
    return resolve(path, real, kind) ? kind : Kind::None;
}

bool SdFiles::read(const std::string& path, std::string& out) {
    std::string real;
    Kind kind = Kind::None;
    if (!resolve(path, real, kind) || kind != Kind::File) return false;
    code::Store st(fs_);
    return st.readText(real, out, code::MaxEditBytes) == files::Status::Ok;
}

} // namespace fx::py
