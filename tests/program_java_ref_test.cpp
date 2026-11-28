// v1.21.0 (QJ28): tabelle del JDK per Java in Program. Ogni programma di
// tests/program_java_ref (Double.toString/Float.toString, String.format,
// java.util.Random con nextGaussian, hashCode e ordine di HashMap, HashSet,
// PriorityQueue, TreeMap, LinkedHashMap su migliaia di casi pseudo-casuali)
// gira nell'interprete; l'uscita deve essere identica, riga per riga, a
// <nome>.out prodotta da javac/java 21 con tools/java_ref_tables.py.
#include "file_store.hpp"
#include "program.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <iterator>
#include <string>
#include <vector>

using namespace fx;
using namespace fx::prog;
namespace fs = std::filesystem;

namespace {
std::string slurp(const fs::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string(std::istreambuf_iterator<char>(in), std::istreambuf_iterator<char>());
}
std::vector<std::string> lines(const std::string& s) {
    std::vector<std::string> out;
    std::size_t p = 0;
    while (p <= s.size()) {
        std::size_t e = s.find('\n', p);
        if (e == std::string::npos) e = s.size();
        out.push_back(s.substr(p, e - p));
        p = e + 1;
    }
    return out;
}
void runOne(const fs::path& src) {
    files::RamFileSystem card(4u << 20);
    Workspace ws;
    WorkspaceHost host(ws);
    host.fs = &card;
    host.folder = "PICOCALC/CODE/JAVA";
    (void)card.makeDirs(host.folder);
    host.endOfInput = true;
    fs::path outPath = src;
    outPath.replace_extension(".out");
    const std::vector<std::string> want = lines(slurp(outPath));
    std::string error;
    try {
        Project pr;
        pr.dialect = Dialect::Java;
        pr.files.push_back({src.filename().string(), slurp(src), -1});
        pr.entry = src.filename().string();
        Machine m(compile(pr), host);
        m.runToEnd(2000000000);
        if (m.state() != Machine::State::Done) error = "non finito";
    } catch (const Error& e) {
        error = std::string(e.what()) + " @" + std::to_string(e.line) + ":" + std::to_string(e.column);
    }
    const std::vector<std::string> got = lines(host.output);
    std::size_t bad = 0, first = 0;
    for (std::size_t i = 0; i < std::max(got.size(), want.size()); ++i) {
        const std::string a = i < got.size() ? got[i] : std::string("<manca>"), b = i < want.size() ? want[i] : std::string("<manca>");
        if (a != b) { if (!bad) first = i; ++bad; }
    }
    std::string detail = error;
    if (error.empty() && bad) detail = std::to_string(bad) + " righe diverse su " + std::to_string(want.size()) + ", la prima " + std::to_string(first + 1) + ": atteso '" +
                                       (first < want.size() ? want[first].substr(0, 120) : std::string()) + "', ottenuto '" + (first < got.size() ? got[first].substr(0, 120) : std::string()) + "'";
    ::testutil::report(error.empty() && bad == 0, src.filename().string().c_str(), __FILE__, __LINE__, detail);
    CHECK(want.size() > 50);
}
} // namespace

int main() {
    const fs::path root(FXAI_JAVA_REF_DIR);
    std::vector<fs::path> srcs;
    for (const auto& e : fs::directory_iterator(root)) if (e.path().extension() == ".java") srcs.push_back(e.path());
    std::sort(srcs.begin(), srcs.end());
    for (const auto& s : srcs) runOne(s);
    CHECK(srcs.size() >= 4);
    return testutil::finish("program_java_ref_test");
}
