// v1.17.0: il lato "dispositivo" del protocollo di Link sullo stdin/stdout,
// con lo stesso codice del firmware (src/link_protocol.cpp). Lo usa
// tools/test_picocalc_link.py per le prove di andata e ritorno sul PC:
//   link_peer receive FILE     riceve un pacchetto e lo scrive in FILE
//   link_peer send FILE NOME   invia il pacchetto di FILE
// v1.31.0 (Link v2, src/link_session.cpp), con CARTELLA al posto della microSD:
//   link_peer serve CARTELLA [no]          risponde come RECV; «no»: rifiuta le conferme
//   link_peer transmit CARTELLA            invia tre voci della memoria principale e i file
// Esce con 0 se il trasferimento e' completo e il pacchetto e' valido.
#include "link_protocol.hpp"
#include "link_session.hpp"
#include "workspace.hpp"
#include <chrono>
#include <filesystem>
#include <cstdio>
#include <fstream>
#include <iterator>
#include <poll.h>
#include <string>
#include <unistd.h>
#include <vector>

namespace {
class StdioPort final : public fx::link::Port {
public:
    bool closed{false};
    std::size_t read(std::uint8_t* buf, std::size_t max) override {
        pollfd p{0, POLLIN, 0};
        if (poll(&p, 1, 1) <= 0 || !(p.revents & (POLLIN | POLLHUP))) return 0;
        const ssize_t n = ::read(0, buf, max);
        if (n == 0) closed = true;                             // l'altro processo e' finito
        return n > 0 ? static_cast<std::size_t>(n) : 0;
    }
    void write(const std::uint8_t* data, std::size_t size) override {
        while (size) {
            const ssize_t n = ::write(1, data, size);
            if (n <= 0) return;
            data += n;
            size -= static_cast<std::size_t>(n);
        }
    }
};
std::uint32_t nowMs() {
    using namespace std::chrono;
    return static_cast<std::uint32_t>(duration_cast<milliseconds>(steady_clock::now().time_since_epoch()).count());
}
void load(fx::files::RamFileSystem& fs, const std::string& dir) {
    namespace sf = std::filesystem;
    for (const auto& e : sf::recursive_directory_iterator(dir)) {
        const std::string path = sf::relative(e.path(), dir).generic_string();
        if (e.is_directory()) { (void)fs.makeDirs(path); continue; }
        std::ifstream in(e.path(), std::ios::binary);
        const std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        if (path.find('/') != std::string::npos) (void)fs.makeDirs(path.substr(0, path.rfind('/')));
        (void)fx::files::writeAtomic(fs, path, data.data(), data.size());
    }
}
void store(fx::files::RamFileSystem& fs, const std::string& dir, const std::string& path = "") {
    std::vector<fx::files::Entry> list;
    if (fs.list(path, list) != fx::files::Status::Ok) return;
    for (const auto& e : list) {
        const std::string p = fx::files::join(path, e.name);
        if (e.directory) { std::filesystem::create_directories(dir + "/" + p); store(fs, dir, p); continue; }
        std::vector<std::uint8_t> data;
        (void)fx::files::readAll(fs, p, data, 1u << 30);
        std::ofstream(dir + "/" + p, std::ios::binary).write(reinterpret_cast<const char*>(data.data()), static_cast<std::streamsize>(data.size()));
    }
}
std::vector<std::uint16_t> pattern() {
    std::vector<std::uint16_t> px(320 * 320, 0xFFFF);
    for (int y = 40; y < 80; ++y) for (int x = 0; x < 320; ++x) px[static_cast<std::size_t>(y * 320 + x)] = static_cast<std::uint16_t>(x * 97 + y);
    return px;
}
int serve(StdioPort& port, const std::string& dir, bool yes) {
    fx::files::RamFileSystem fs(64u * 1024u * 1024u);
    load(fs, dir);
    fx::Workspace ws;
    ws.matrices.mat[0].type = fx::ValueType::Matrix; ws.matrices.mat[0].rows = ws.matrices.mat[0].cols = 1; ws.matrices.mat[0].re = {42};
    const auto screen = pattern();
    fx::link::Environment env;
    env.ws = &ws; env.fs = &fs; env.screen = [&] { return screen.data(); };
    env.self.board = "link_peer"; env.self.firmware = "prova";
    fx::link::Responder rx(port, nowMs, std::move(env));
    while (rx.status() == fx::link::Status::Running && !port.closed) {
        fx::step::Budget b(64, 0, nullptr);
        (void)rx.step(b);
        if (rx.question() != fx::link::Responder::Question::None) rx.answer(yes ? fx::mainmem::CopyPlan::Answer::Yes : fx::mainmem::CopyPlan::Answer::No);
    }
    std::filesystem::remove_all(dir + "/PICOCALC");
    store(fs, dir);
    std::fprintf(stderr, "MAT A = %g\n", ws.matrices.mat[0].re.empty() ? 0.0 : ws.matrices.mat[0].re[0]);
    return 0;
}
int transmit(StdioPort& port, const std::string& dir) {
    fx::files::RamFileSystem fs(64u * 1024u * 1024u);
    load(fs, dir);
    fx::Workspace ws;
    ws.strings[0] = "ciao dal dispositivo";
    ws.setList(2, {1, 2, 3});
    std::vector<fx::link::Outgoing> out;
    for (const fx::mainmem::Item& i : {fx::mainmem::Item{fx::mainmem::Kind::String, 0}, {fx::mainmem::Kind::List, 2}, {fx::mainmem::Kind::Setup, 0}}) out.push_back(fx::link::outgoing(fx::mainmem::pack(ws, i)));
    if (fx::link::outgoingTree(fs, {"PICOCALC/CODE", "PICOCALC/NOTE.txt"}, out) != fx::files::Status::Ok) return 2;
    fx::link::Transmit tx(port, nowMs, &fs, std::move(out), {});
    while (tx.status() == fx::link::Status::Running) { fx::step::Budget b(64, 0, nullptr); (void)tx.step(b); }
    if (tx.status() != fx::link::Status::Done) { std::fprintf(stderr, "%s\n", tx.error().c_str()); return 1; }
    return 0;
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "uso: link_peer receive FILE | send FILE NOME\n"); return 2; }
    StdioPort port;
    const std::string mode = argv[1];
    if (mode == "serve") return serve(port, argv[2], argc < 4 || std::string(argv[3]) != "no");
    if (mode == "transmit") return transmit(port, argv[2]);
    if (mode == "receive") {
        fx::link::Receiver rx(port, nowMs);
        while (rx.status() == fx::link::Status::Running && !port.closed) { fx::step::Budget b; (void)rx.step(b); }
        if (rx.status() != fx::link::Status::Done) { std::fprintf(stderr, "%s\n", rx.error().c_str()); return 1; }
        std::vector<fx::link::Entry> entries;
        if (!fx::link::decodePackage(rx.package().data(), rx.package().size(), entries)) { std::fprintf(stderr, "pacchetto non valido\n"); return 1; }
        std::ofstream(argv[2], std::ios::binary).write(reinterpret_cast<const char*>(rx.package().data()), static_cast<std::streamsize>(rx.package().size()));
        std::fprintf(stderr, "%s: %zu voci\n", rx.name().c_str(), entries.size());
        return 0;
    }
    if (mode == "send" && argc >= 4) {
        std::ifstream in(argv[2], std::ios::binary);
        std::vector<std::uint8_t> data((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        // un po' di rumore prima, come le righe di log del firmware sulla stessa porta
        const char log[] = "[DIAG] OK   link peer\n";
        port.write(reinterpret_cast<const std::uint8_t*>(log), sizeof log - 1);
        fx::link::Sender tx(port, nowMs, std::move(data), argv[3]);
        while (tx.status() == fx::link::Status::Running) { fx::step::Budget b; (void)tx.step(b); }
        if (tx.status() != fx::link::Status::Done) { std::fprintf(stderr, "%s\n", tx.error().c_str()); return 1; }
        return 0;
    }
    return 2;
}
