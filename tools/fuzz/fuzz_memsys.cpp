// v1.31.0 (solo Pico Plus 2 W): tasti dentro MEMORY, SYSTEM e LINK con il firmware vero, dati in
// ogni voce, file sulla microSD che si estrae, si riempie o fallisce, il PC che si collega e
// se ne va, batteria bassa, Examination. Primo byte: l'app di partenza.
// Invarianti: niente crash; i file fuori da PICOCALC restano; il record si riscrive e si rilegge.
#include "app_rig.hpp"
#include "link_session.hpp"
#include "memsys_fixture.hpp"
#include "storage.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "%s\n", what); std::abort(); }
const std::uint8_t kKeys[] = {
    '1', '2', '7', 'A', 'M', 'S', 'x', '.', '0', 'E',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F1, pckey::F1, pckey::F1,
    pckey::F7, pckey::F8, pckey::F10, pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Up, pckey::Down, pckey::Down, pckey::PageDown, pckey::PageUp,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Break,
    0xE0, 0xE1, 0xE2,                                         // MENU e poi MEMORY, SYSTEM, LINK
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8, 0xF9, 0xFA};
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 2 || n > 300) return 0;
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    files::RamFileSystem fs;
    const std::uint8_t text[] = {'c', 'i', 'a', 'o'};
    (void)fs.makeDirs("PICOCALC/PICT"); (void)fs.makeDirs("PICOCALC/EACT/SCUOLA"); (void)fs.makeDirs("FOTO");
    (void)files::writeAtomic(fs, "FOTO/MARE.JPG", text, 4);
    (void)files::writeAtomic(fs, "PICOCALC/PICT/A.txt", text, 4);
    {
        const auto src = fixture::filled();
        std::vector<mainmem::Item> items;
        for (const auto& e : mainmem::list(*src)) items.push_back(e.item);
        const auto raw = mainmem::encodeFile(mainmem::makeFile(*src, items));
        (void)files::writeAtomic(fs, "PICOCALC/MEM/TUTTO.pcmem", raw.data(), raw.size());
        (void)files::writeAtomic(fs, "PICOCALC/MEM/ROTTO.pcmem", raw.data(), raw.size() / 2);
    }
    board::host::setFileSystem(&fs);
    auto& hw = board::host::hardware();
    hw = {};
    link::LoopPort dev, pc;
    link::connect(dev, pc);
    board::host::setSerialPort(&dev);
    hw.hostPort = &dev;
    {
        testrig::Rig r;
        { const auto w = fixture::filled(); r.ws().matrices = w->matrices; r.ws().strings = w->strings; r.ws().setList(0, {1, 2, 3}); r.ws().memory.store('A', 4); }
        auto open = [&](int which) { r.home(); r.type(which == 0 ? "f" : which == 1 ? "g" : "e"); r.settle(100); };
        open(d[0] % 3);
        for (size_t i = 1; i < n; ++i) {
            const std::uint8_t k = kKeys[d[i] % sizeof(kKeys)];
            switch (k) {
            case 0xE0: case 0xE1: case 0xE2: open(k - 0xE0); break;
            case 0xF0: fs.setPresent(false); break;
            case 0xF1: fs.setPresent(true); break;
            case 0xF2: hw.usbConfigured = !hw.usbConfigured; board::host::advance(6000); break;
            case 0xF3: hw.diskState = 3; break;                // il PC espelle
            case 0xF4: hw.diskState = 4; break;                // cavo staccato
            case 0xF5: board::host::setBattery(d[i] % 2 ? 5 : 80, false); break;
            case 0xF6: board::host::advance(40'000); break;    // luce
            case 0xF7: board::host::advance(11 * 60'000); break;
            case 0xF8: { link::Hello h; std::vector<std::uint8_t> p; link::encode(h, p); const auto f = link::encodeFrame({link::Type::Hello, 1, p}); pc.write(f.data(), f.size()); break; }
            case 0xF9: { const auto f = link::encodeFrame({static_cast<link::Type>(d[i] % 18), static_cast<std::uint16_t>(i), std::vector<std::uint8_t>(d + i, d + n)}); pc.write(f.data(), f.size()); break; }
            case 0xFA: r.settle(300); break;
            default: if (k >= 0x80 || k < 0x20) r.key(k); else r.raw(testrig::press(k));
            }
            if (pc.inbox.size() > 65536) pc.inbox.clear();
        }
        r.settle(300);
        fs.setPresent(true);
        files::Entry e;
        if (fs.stat("FOTO/MARE.JPG", e) != files::Status::Ok) fail("FUORI DA PICOCALC");
        const auto rec = mainmem::publicRecord(r.ws());
        Workspace back;
        if (rec.empty() || !mainmem::loadRecord(back, rec.data(), rec.size())) fail("RECORD");
    }
    hw = {};
    board::host::setBattery(80, false);
    board::host::setSerialPort(nullptr);
    board::host::setFileSystem(nullptr);
    return 0;
}
