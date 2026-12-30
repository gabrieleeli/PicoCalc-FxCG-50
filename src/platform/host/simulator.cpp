// PicoCalc FX host simulator: runs the real Firmware class against the host
// board port and writes PNG screenshots. Script commands (one per line):
//   type <text>      press the characters of <text>
//   key <NAME>       F1..F10 EXE EXIT MENU DEL DELF AC STO UP DOWN LEFT RIGHT HOME END PGUP PGDN
//   ctrl <c>         Ctrl+character
//   hold <NAME>      long press (first HOLD report)
//   wait <ms>        advance the simulated clock
//   shot <file.png>  save a screenshot (2x scale)
//   sdcopy <src> <dst>  v1.20.0: copy a file or folder of the repository (path relative to
//                    the repository root, found from the script's folder tests/sim) to the
//                    simulated microSD (e.g. "sdcopy libraries PICOCALC/LIB/IMPORT")
//   sd <off|on|ro>   v1.21.0: card removed, inserted again, or write-protected (reads work,
//                    every write fails like FR_WRITE_PROTECTED)
//   flashcopy <src> <dst>  v1.23.0 (Pico Plus 2 W): copy a file or folder of the repository
//                    into the internal flash of v1.22.1 (the old LittleFS at 0x401000,
//                    written with the v1.22.1 file system), e.g. to show the warning of
//                    v1.24.0 for whoever skips v1.23.0 (old_flash.hpp)
//   flashdir <path>  v1.23.0: an (empty) folder in that old LittleFS
//   reboot           v1.23.0: power cycle: a new Firmware boots from the same flash and card
//   battery <n>      v1.31.0: battery level (0-100)
//   usb <on|off|disk-eject|disk-unplug>  v1.31.0 (Pico Plus 2 W): a computer configures the
//                    USB-C port or goes away; end of a USB Flash session
//   peer <recv|send|off>  v1.31.0 (Pico Plus 2 W): another PicoCalc on the USB-C cable, in
//                    RECV or transmitting MAT A, LIST 1 and STRING 1
//   slow <n>         v1.23.0: the next command runs only n main-loop steps (a long job half done)
// The microSD card is a 16 MB RAM card; with PICOCALC_SD_IMAGE=<file> it is a
// FAT/exFAT disk image instead (for example a copy of a real card), used
// through the same FatFs code as the firmware.
#include "board_config.hpp"
#include "board_host.hpp"
#include "board_platform.hpp"
#include "board_port.hpp"
#include "fatfs_store.hpp"
#include "file_disk.hpp"
#include "firmware.hpp"
#include "flash_fs.hpp"
#include "storage.hpp"
#include "keyboard_input.hpp"
#if FXAI_SERVICE_MEMSYS
#include "link_session.hpp"
#endif
#include "mem_pools.hpp"
#include <cstdio>
#include <algorithm>
#include <cstdlib>
#include <filesystem>
#include <fstream>
#include <iostream>
#include <map>
#include <memory>
#include <sstream>
#include <string>

namespace {
std::uint16_t press(std::uint8_t code, std::uint8_t state = 1) { return static_cast<std::uint16_t>((state << 8) | code); }
// v1.21.0: a write-protected card (the adapter's lock switch): reads go to the card below,
// every write fails with IoError as FR_WRITE_PROTECTED does through FatFs.
class ProtectedCard final : public fx::files::FileSystem {
public:
    explicit ProtectedCard(fx::files::FileSystem& under) : u_(under) {}
    const char* name() const noexcept override { return u_.name(); }
    fx::files::Status status() override { return u_.status(); }
    fx::files::Status list(const std::string& d, std::vector<fx::files::Entry>& out) override { return u_.list(d, out); }
    fx::files::Status stat(const std::string& p, fx::files::Entry& out) override { return u_.stat(p, out); }
    fx::files::Status openRead(const std::string& p, std::unique_ptr<fx::files::Reader>& out) override { return u_.openRead(p, out); }
    fx::files::Status openWrite(const std::string&, std::unique_ptr<fx::files::Writer>&) override { return fx::files::Status::IoError; }
    fx::files::Status remove(const std::string&) override { return fx::files::Status::IoError; }
    fx::files::Status rename(const std::string&, const std::string&) override { return fx::files::Status::IoError; }
    fx::files::Status makeDirs(const std::string& p) override {
        fx::files::Entry e;
        return u_.stat(p, e) == fx::files::Status::Ok && e.directory ? fx::files::Status::Ok : fx::files::Status::IoError;
    }
    fx::files::Status freeSpace(std::uint64_t& b) override { return u_.freeSpace(b); }
private:
    fx::files::FileSystem& u_;
};
const std::map<std::string, std::uint8_t>& names() {
    using namespace fx::pckey;
    static const std::map<std::string, std::uint8_t> m = {
        {"F1", F1}, {"F2", F2}, {"F3", F3}, {"F4", F4}, {"F5", F5}, {"F6", F6}, {"F7", F7}, {"F8", F8}, {"F9", F9}, {"F10", F10},
        {"SHIFT", F7}, {"OPTN", F8}, {"VARS", F9}, {"SETUP", F10},
        {"EXE", Enter}, {"EXIT", Esc}, {"MENU", Tab}, {"DEL", Backspace}, {"DELF", Del}, {"AC", Break}, {"STO", Insert},
        {"UP", Up}, {"DOWN", Down}, {"LEFT", Left}, {"RIGHT", Right}, {"HOME", Home}, {"END", End}, {"PGUP", PageUp}, {"PGDN", PageDown}};
    return m;
}
} // namespace

int main(int argc, char** argv) {
    if (argc < 3) { std::fprintf(stderr, "usage: %s <out-dir> <script|->\n", argv[0]); return 2; }
    const std::string out = argv[1];
    std::ifstream file;
    std::istream* in = &std::cin;
    if (std::string(argv[2]) != "-") { file.open(argv[2]); if (!file) { std::fprintf(stderr, "cannot open %s\n", argv[2]); return 2; } in = &file; }
    board::init();
    // Same memory as the module: with the Pico Plus 2 W profile the 8 MB PSRAM
    // pool exists (on the device it is created after the boot self-test), so
    // GRAPH, PICT and 3D Graph use the PSRAM limits as on the calculator.
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);
    const char* image = std::getenv("PICOCALC_SD_IMAGE");
    static board::host::FileDisk disk(image ? image : "");
    static fx::files::FatFsFileSystem imageFs(disk);
    if (image) {
        if (imageFs.status() != fx::files::Status::Ok) { std::fprintf(stderr, "cannot mount %s: %s\n", image, fx::files::statusMessage(imageFs.status())); return 2; }
        board::host::setFileSystem(&imageFs);
    }
    fx::BoardPlatform platform;
    auto fwp = std::make_unique<fx::Firmware>(platform, board::storageFlash());
    fwp->boot();
    // Like the firmware main loop: keys, then frames while the active mode
    // still has work (e.g. GRAPH draws its curves incrementally).
    int pumpLimit = 2000;
#if FXAI_SERVICE_MEMSYS
    // The other PicoCalc: the same Link v2 core on a port in memory.
    fx::link::LoopPort here, there;
    fx::link::connect(here, there);
    fx::Workspace peerWs;
    fx::files::RamFileSystem peerCard;
    std::unique_ptr<fx::link::Responder> peerRx;
    std::unique_ptr<fx::link::Transmit> peerTx;
    auto peerStep = [&]() {
        fx::step::Budget a(8, 0, nullptr), b(8, 0, nullptr);
        if (peerRx) { (void)peerRx->step(a); if (peerRx->question() != fx::link::Responder::Question::None) peerRx->answer(fx::mainmem::CopyPlan::Answer::Yes); }
        if (peerTx) (void)peerTx->step(b);
    };
#else
    auto peerStep = []() {};
#endif
    auto pump = [&]() {
        std::uint16_t raw;
        while (board::pollKey(raw)) fwp->rawKey(raw);
        board::host::advance(20);
        for (int i = 0; i < pumpLimit && fwp->step(); ++i) { fwp->draw(board::graphics()); board::present(); board::host::advance(2); peerStep(); }
    };
    pump();
    std::string line;
    int lineNo = 0;
    while (std::getline(*in, line)) {
        ++lineNo;
        if (line.empty() || line[0] == '#') continue;
        const bool slowed = pumpLimit != 2000;
        std::istringstream ss(line);
        std::string cmd; ss >> cmd;
        std::string arg; std::getline(ss, arg); if (!arg.empty() && arg[0] == ' ') arg.erase(0, 1);
        if (cmd == "type") { for (char c : arg) { board::host::pushKey(press(static_cast<std::uint8_t>(c))); pump(); } }
        else if (cmd == "key" || cmd == "hold") {
            auto it = names().find(arg);
            if (it == names().end()) { std::fprintf(stderr, "line %d: unknown key %s\n", lineNo, arg.c_str()); return 1; }
            board::host::pushKey(press(it->second, cmd == "hold" ? 2 : 1));
            pump();
            board::host::pushKey(press(it->second, 3));
            pump();
        } else if (cmd == "ctrl") {
            board::host::pushKey(press(fx::pckey::ModCtrl, 1));
            board::host::pushKey(press(static_cast<std::uint8_t>(arg[0])));
            board::host::pushKey(press(fx::pckey::ModCtrl, 3));
            pump();
        } else if (cmd == "run") {                       // v1.34.0: N passi del ciclo principale (un calcolo lungo del CAS)
            for (int i = std::stoi(arg); i > 0; --i) { board::host::advance(5); if (fwp->step()) { fwp->draw(board::graphics()); board::present(); } }
        } else if (cmd == "wait") { board::host::advance(static_cast<std::uint32_t>(std::stoul(arg))); pump(); }
        else if (cmd == "sdcopy") {
            std::istringstream as(arg);
            std::string src, dst;
            as >> src >> dst;
            namespace fsys = std::filesystem;
            const fsys::path root = argv[2] == std::string("-") ? fsys::current_path() : fsys::absolute(argv[2]).parent_path().parent_path().parent_path();
            fx::files::FileSystem& card = board::fileSystem() ? *board::fileSystem() : board::host::ramCard();
            auto copyFile = [&](const fsys::path& from, const std::string& to) {
                std::ifstream f(from, std::ios::binary);
                const std::string data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                const std::size_t slash = to.rfind('/');
                if (slash != std::string::npos) (void)card.makeDirs(to.substr(0, slash));
                (void)fx::files::writeAtomic(card, to, reinterpret_cast<const std::uint8_t*>(data.data()), data.size());
            };
            const fsys::path from = root / src;
            if (fsys::is_directory(from)) {
                for (const auto& e : fsys::recursive_directory_iterator(from))
                    if (e.is_regular_file()) copyFile(e.path(), dst + "/" + fsys::relative(e.path(), from).generic_string());
            } else if (fsys::is_regular_file(from)) copyFile(from, dst);
            else { std::fprintf(stderr, "line %d: %s not found\n", lineNo, from.string().c_str()); return 1; }
            pump();
        }
        else if (cmd == "sddir") {                          // v1.24.0: a folder (also empty) on the card
            fx::files::FileSystem& card = board::fileSystem() ? *board::fileSystem() : board::host::ramCard();
            (void)card.makeDirs(arg);
            pump();
        }
#if FXAI_BOARD_PICO_PLUS_2W
        else if (cmd == "flashcopy" || cmd == "flashdir") {
            // the LittleFS of v1.22.1 in the old flash area (the same file system code)
            fx::files::LittleFsFileSystem old(board::host::legacyFileFlashModel());
            if (cmd == "flashdir") { (void)old.makeDirs(arg); continue; }
            std::istringstream as(arg);
            std::string src, dst;
            as >> src >> dst;
            namespace fsys = std::filesystem;
            const fsys::path root = argv[2] == std::string("-") ? fsys::current_path() : fsys::absolute(argv[2]).parent_path().parent_path().parent_path();
            auto copyFile = [&](const fsys::path& from, const std::string& to) {
                std::ifstream f(from, std::ios::binary);
                const std::string data((std::istreambuf_iterator<char>(f)), std::istreambuf_iterator<char>());
                const std::size_t slash = to.rfind('/');
                if (slash != std::string::npos) (void)old.makeDirs(to.substr(0, slash));
                (void)fx::files::writeAtomic(old, to, reinterpret_cast<const std::uint8_t*>(data.data()), data.size());
            };
            const fsys::path from = root / src;
            if (fsys::is_directory(from)) {
                for (const auto& e : fsys::recursive_directory_iterator(from))
                    if (e.is_regular_file()) copyFile(e.path(), dst + "/" + fsys::relative(e.path(), from).generic_string());
            } else if (fsys::is_regular_file(from)) copyFile(from, dst);
            else { std::fprintf(stderr, "line %d: %s not found\n", lineNo, from.string().c_str()); return 1; }
        }
#endif
        else if (cmd == "battery") { board::host::setBattery(std::atoi(arg.c_str()), false); pump(); }
#if FXAI_SERVICE_MEMSYS
        else if (cmd == "usb") {
            auto& hw = board::host::hardware();
            if (arg == "on" || arg == "off") hw.usbConfigured = arg == "on";
            else hw.diskState = arg == "disk-eject" ? 3 : 4;
            pump();
        } else if (cmd == "peer") {
            peerRx.reset(); peerTx.reset(); here.inbox.clear(); there.inbox.clear();
            board::host::setSerialPort(arg == "off" ? nullptr : &here);
            board::host::hardware().hostPort = arg == "off" ? nullptr : &here;
            const fx::link::Clock clock = [] { return board::millis(); };
            if (arg == "recv") {
                fx::link::Environment env;
                env.ws = &peerWs; env.fs = &peerCard; env.self.board = "PicoCalc 2";
                peerRx = std::make_unique<fx::link::Responder>(there, clock, env);
            } else if (arg == "send") {
                fx::Workspace w;
                w.matrices.mat[0].type = fx::ValueType::Matrix; w.matrices.mat[0].rows = w.matrices.mat[0].cols = 2; w.matrices.mat[0].re = {9, 8, 7, 6};
                w.setList(0, {10, 20, 30}); w.strings[0] = "DALL'ALTRA";
                std::vector<fx::link::Outgoing> items;
                for (const fx::mainmem::Item& i : {fx::mainmem::Item{fx::mainmem::Kind::String, 0}, {fx::mainmem::Kind::List, 0}, {fx::mainmem::Kind::Matrix, 0}}) items.push_back(fx::link::outgoing(fx::mainmem::pack(w, i)));
                peerTx = std::make_unique<fx::link::Transmit>(there, clock, &peerCard, std::move(items), fx::link::Hello{});
            }
        }
#endif
        else if (cmd == "slow") { pumpLimit = std::max(1, std::atoi(arg.c_str())); continue; }
        else if (cmd == "reboot") {
            fwp.reset();                                        // power off: RAM lost, flash and card kept
            fwp = std::make_unique<fx::Firmware>(platform, board::storageFlash());
            fwp->boot();
            pump();
        }
        else if (cmd == "sd") {
            // the RAM card (the image card has no presence switch: only "ro" applies to it)
            static fx::files::FileSystem* base = board::fileSystem();
            static ProtectedCard locked(*base);
            if (arg == "off") static_cast<fx::files::RamFileSystem&>(board::host::ramCard()).setPresent(false);
            else if (arg == "on") { static_cast<fx::files::RamFileSystem&>(board::host::ramCard()).setPresent(true); board::host::setFileSystem(base); }
            else if (arg == "ro") board::host::setFileSystem(&locked);
            else { std::fprintf(stderr, "line %d: sd off|on|ro\n", lineNo); return 1; }
            pump();
        }
        else if (cmd == "shot") {
            fwp->draw(board::graphics()); board::present();
            if (!board::host::savePng(out + "/" + arg)) { std::fprintf(stderr, "cannot write %s\n", arg.c_str()); return 1; }
            std::printf("shot %s\n", arg.c_str());
        } else { std::fprintf(stderr, "line %d: unknown command %s\n", lineNo, cmd.c_str()); return 1; }
        if (slowed && cmd != "shot") pumpLimit = 2000;         // "slow" vale per un comando
    }
    return 0;
}
