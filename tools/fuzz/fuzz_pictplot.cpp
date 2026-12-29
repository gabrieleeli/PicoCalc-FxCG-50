// v1.30.0 (solo Pico Plus 2 W): Picture Plot.
// Primo byte < 0x40: i formati (sezione 0x0111 v1/v2, compagno .pcplot v1/v2,
// flipbook .pcbook) dai byte che seguono; invarianti: ogni dato letto si riscrive e
// si rilegge uguale. Altrimenti: sequenze di tasti dentro Picture Plot con il firmware
// vero, un'immagine e un flipbook sulla microSD che si estrae, si riempie o fallisce;
// invarianti: niente crash, i punti restano nel limite, lo stato si codifica e si
// rilegge uguale.
#include "app_rig.hpp"
#include "mem_pools.hpp"
#include "picture_plot.hpp"
#include "pict.hpp"
#include "storage.hpp"
#include "typed_files.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "%s\n", what); std::abort(); }
void formats(const std::uint8_t* d, std::size_t n) {
    {
        pplot::State s;
        if (pplot::decode(s, d, n)) {
            std::vector<std::uint8_t> b;
            pplot::encode(s, b);
            pplot::State t;
            if (!pplot::decode(t, b.data(), b.size()) || !(t == s)) fail("SEZIONE");
        }
    }
    for (std::uint16_t version : {std::uint16_t{1}, std::uint16_t{2}}) {
        pplot::State s;
        if (!pplot::decodeFile(d, n, version, s)) continue;
        const auto b = pplot::encodeFile(s);
        pplot::State t;
        if (!pplot::decodeFile(b.data(), b.size(), 2, t) || !(t.points == s.points) || !(t.set == s.set) || !(t.ax == s.ax) || t.fade != s.fade) fail("COMPAGNO");
    }
    {
        pplot::Book b;
        if (pplot::parseBook(d, n, b).empty()) {
            const auto again = pplot::serializeBook(b);
            pplot::Book c;
            if (!pplot::parseBook(again.data(), again.size(), c).empty() || c.frames.size() != b.frames.size()) fail("FLIPBOOK");
        }
    }
}
std::vector<std::uint8_t> smallPict(std::uint16_t color) {
    std::vector<std::uint16_t> px(40 * 30, color);
    for (int x = 0; x < 40; ++x) px[15 * 40 + x] = 0;
    pict::Image img;
    (void)pict::encode(px.data(), 40, 40, 30, img);
    return pict::serialize(img);
}
const std::uint8_t kKeys[] = {
    '1', '2', '3', '5', '7', '9', '0', '.', '-', 'x', '^', '+',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6,
    pckey::F7, pckey::F7, pckey::F8, pckey::F8, pckey::F8, pckey::F10, pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Up, pckey::Down, pckey::Left, pckey::Right,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Break,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6};
void check(testrig::Rig& r) {
    const pplot::State& s = r.ws().pictplot;
    if (s.points.size() > pplot::MaxPoints) fail("PUNTI");
    if (s.kind == pplot::Kind::Book && s.points.size() > pplot::MaxFrames) fail("PUNTI DEL FLIPBOOK");
    std::vector<std::uint8_t> b;
    pplot::encode(s, b);
    pplot::State back;
    if (!pplot::decode(back, b.data(), b.size()) || !(back == s)) fail("STATO");
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n == 0) return 0;
    if (d[0] < 0x40) { formats(d + 1, n - 1); return 0; }
    if (n > 160) return 0;                                       // sequenze brevi: ogni tasto ridisegna la schermata
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    auto& card = static_cast<files::RamFileSystem&>(board::host::ramCard());
    card.powerOn(); card.setPresent(true); card.setCapacity(16u * 1024u * 1024u);
    std::vector<files::Entry> list;
    if (card.list("PICOCALC/PICT", list) == files::Status::Ok) for (const auto& e : list) if (!e.directory) (void)card.remove(files::join("PICOCALC/PICT", e.name));
    (void)card.makeDirs("PICOCALC/PICT");
    const auto pic = smallPict(0x07E0);
    (void)files::writeAtomic(card, "PICOCALC/PICT/A.pcpict", pic.data(), pic.size());
    std::vector<std::vector<std::uint8_t>> frames = {smallPict(0x001F), smallPict(0xF800), smallPict(0xFFE0)};
    std::vector<std::uint8_t> book;
    (void)pplot::makeBook(frames, book);
    (void)files::writeAtomic(card, "PICOCALC/PICT/B.pcbook", book.data(), book.size());
    {
        testrig::Rig r;
        r.type("i");
        for (size_t i = 1; i < n; ++i) {
            const std::uint8_t k = kKeys[d[i] % sizeof(kKeys)];
            switch (k) {
            case 0xF0: card.setPresent(false); break;
            case 0xF1: card.setPresent(true); card.setCapacity(16u * 1024u * 1024u); card.powerOn(); break;
            case 0xF2: card.setCapacity(card.used() + d[i]); break;
            case 0xF3: card.failOperation(1 + d[i] % 5); break;
            case 0xF4: for (int t = 0; t < 40; ++t) { board::host::advance(100); if (r.fw.step()) r.fw.draw(board::graphics()); } break;   // tempo: PLAY, scritture
            case 0xF5: r.home(); r.type("i"); break;
            case 0xF6: check(r); break;
            default:
                if (d[i] & 0x80) r.fw.rawKey(testrig::press(k));
                else if (k >= 0x80 || k < 0x20) r.key(k);
                else r.raw(testrig::press(k));
            }
            if (!r.active<app::PicturePlotApp>()) { r.closeError(); r.home(); r.type("i"); }
        }
        r.settle(3000);
        check(r);
        card.powerOn(); card.setPresent(true);
        r.closeError();
        r.home(); r.closeError(); r.home();
        check(r);
    }
    return 0;
}
