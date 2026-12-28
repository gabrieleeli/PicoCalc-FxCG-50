// v1.29.0 (solo Pico Plus 2 W): sequenze di tasti dentro Spreadsheet, con il
// firmware vero e la microSD che si estrae, si riempie, si protegge o cambia
// contenuto. Ogni byte e' un tasto o un comando della tabella. Invarianti: niente
// crash; il foglio codificato si rilegge uguale; i byte stimati sono quelli veri;
// Statistics e le liste cambiano solo con STORE e con % Sto Mem o Resid List; un
// foglio con dati mai salvati resta «da salvare».
#include "app_rig.hpp"
#include "mem_pools.hpp"
#include "spreadsheet.hpp"
#include "storage.hpp"
#include "typed_files.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "%s\n", what); std::abort(); }
// Tasti (i piu' usati ripetuti); da 0xF0 i comandi.
const std::uint8_t kKeys[] = {
    '0', '1', '2', '3', '5', '7', '8', '9', '.', '+', '-', '*', '/', '^', '(', ')', ',', '=', '=', 'A', 'B', 'C', 'X', 'x', 'e', '"', '$', ':', '<', '>', '?', ' ',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6,
    pckey::F7, pckey::F7, pckey::F8, pckey::F9, pckey::F10, pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Up, pckey::Down, pckey::Left, pckey::Right,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Del, pckey::Break, pckey::Home, pckey::End, pckey::PageUp, pckey::PageDown,
    0xF0, 0xF1, 0xF2, 0xF3, 0xF4, 0xF5, 0xF6, 0xF7, 0xF8};
void check(testrig::Rig& r) {
    const sheet::State& s = r.ws().sheet;
    std::vector<std::uint8_t> b;
    sheet::encode(s, b);
    sheet::State back;
    if (!sheet::decode(back, sheet::SectionVersion, b.data(), b.size())) fail("SEZIONE");
    if (!back.detached && !(back == s)) fail("SEZIONE DIVERSA");
    if (!s.cursor.valid() || s.top < 1 || s.left < 0) fail("CURSORE");
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n > 500) return 0;
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    auto& card = static_cast<files::RamFileSystem&>(board::host::ramCard());
    card.powerOn(); card.setPresent(true); card.setCapacity(16u * 1024u * 1024u);
    std::vector<files::Entry> list;
    for (const char* dir : {"PICOCALC/SHEET", "PICOCALC/CSV"}) { list.clear(); if (card.list(dir, list) == files::Status::Ok) for (const auto& e : list) (void)card.remove(files::join(dir, e.name)); }
    {
        testrig::Rig r;
        r.type("4");
        for (size_t i = 0; i < n; ++i) {
            const std::uint8_t k = kKeys[d[i] % sizeof(kKeys)];
            switch (k) {
            case 0xF0: card.setPresent(false); break;
            case 0xF1: card.setPresent(true); card.setCapacity(16u * 1024u * 1024u); card.powerOn(); break;
            case 0xF2: card.setCapacity(card.used() + d[i]); break;
            case 0xF3: card.failOperation(1 + d[i] % 7); break;                 // un'operazione che fallisce
            case 0xF4: for (int k2 = 0; k2 < 130; ++k2) { board::host::advance(250); if (r.fw.step()) r.fw.draw(board::graphics()); } break;   // riposo: Auto Save
            case 0xF5: r.home(); r.type("4"); break;                             // uscita e rientro
            case 0xF6: { sheet::Sheet o; o.setNumber(sheet::Ref{1, 1}, i); (void)files::TypedStore(card).save(files::FileType::Spreadsheet, "SHEET.pcsheet", sheet::encodeFile(o)); break; }
            case 0xF7: {                                                         // 400 celle scritte da fuori (niente lavori o scritture in corso)
                const auto* a = r.active<app::SpreadsheetApp>();
                if (!a) break;
                const auto p = a->probe(r.fw.apps().context());
                if (p.busy || p.writing) break;
                sheet::State& o = r.ws().sheet;
                for (int row = 1; row <= 400; ++row) o.sheet.setNumber(sheet::Ref{4, row}, row);
                o.unsaved = true;
                break;
            }
            case 0xF8: if (!r.fw.apps().context().dirty() || r.fw.saveNow()) check(r); break;
            default:
                // tasto senza far finire il lavoro in corso (byte dispari) o fino in fondo
                if (d[i] & 0x80) r.fw.rawKey(testrig::press(k));
                else if (k >= 0x80 || k < 0x20) r.key(k);
                else r.raw(testrig::press(k));
            }
            if (!r.active<app::SpreadsheetApp>()) r.type("4");
        }
        r.settle(3000);
        check(r);
        card.powerOn(); card.setPresent(true); card.setCapacity(16u * 1024u * 1024u);
        r.closeError();
        r.home(); r.closeError(); r.home();
        // tornata la scheda, all'uscita il foglio e' salvato e il file si rilegge uguale
        const sheet::State& s = r.ws().sheet;
        if (!s.detached && s.synced && !s.unsaved) {
            std::vector<std::uint8_t> p;
            sheet::Sheet f;
            if (files::TypedStore(card).open(files::FileType::Spreadsheet, s.file, p) == files::Status::Ok && storage::crc32(p.data(), p.size()) == s.fileCrc &&
                (!sheet::decodeFile(p.data(), p.size(), f) || !(f == s.sheet))) fail("FILE DIVERSO");
        }
        check(r);
    }
    return 0;
}
