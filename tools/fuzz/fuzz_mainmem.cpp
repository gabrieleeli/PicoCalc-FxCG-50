// v1.31.0 (solo Pico Plus 2 W): memoria principale fuori dal record.
// Primo byte % 4: 0 = file .pcmem (anche di backup), 1 = una voce (tipo, numero, versione, dati),
// 2 = sezione 0x0003 di System e nomi dei file di @MainMem, 3 = copia di voci con risposte a caso.
// Invarianti: cio' che si legge si riscrive e si rilegge uguale; una voce rifiutata non cambia
// nulla; il record pubblico non contiene mai i segreti.
#include "memsys_fixture.hpp"
#include "system_state.hpp"
#include "typed_files.hpp"
#include <cstdint>
#include <cstdio>
#include <cstdlib>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "%s\n", what); std::abort(); }
bool has(const std::vector<std::uint8_t>& v, const std::string& s) { return std::string(v.begin(), v.end()).find(s) != std::string::npos; }
void item(const std::uint8_t* p, std::size_t m) {
    if (m < 4) return;
    const std::uint16_t kind = p[0] % 40, number = p[1];
    if (!mainmem::validItem(kind, number)) return;
    const mainmem::Item i{static_cast<mainmem::Kind>(kind), number};
    static const auto base = fixture::filled();
    auto w = std::make_unique<Workspace>(*base);
    const auto before = mainmem::publicRecord(*w);
    const auto r = mainmem::decode(*w, i, p[2] % 3, p + 3, m - 3);
    if (r != mainmem::Result::Ok) { if (mainmem::publicRecord(*w) != before) fail("RIFIUTATA MA CAMBIATA"); return; }
    const auto again = mainmem::encode(*w, i);
    auto x = std::make_unique<Workspace>(*base);
    if (mainmem::decode(*x, i, mainmem::kindInfo(kind)->version, again.data(), again.size()) != mainmem::Result::Ok) fail("VOCE NON RILETTA");
    if (mainmem::encode(*x, i) != again) fail("VOCE DIVERSA");
    // il workspace resta un record valido, e la voce si cancella
    const auto rec = mainmem::publicRecord(*w);
    const std::vector<std::uint8_t> input(p, p + m);                 // libFuzzer copia nei dati le parole dei confronti (v1.36.0)
    for (const char* secret : {"segretissima", "gettone-1234"}) if (has(rec, secret) && !has(input, secret)) fail("SEGRETO");
    Workspace y;
    if (!rec.empty() && !mainmem::loadRecord(y, rec.data(), rec.size())) fail("RECORD");
    mainmem::erase(*w, i);
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    const std::uint8_t* p = d + 1;
    const std::size_t m = n - 1;
    switch (d[0] % 4) {
    case 0: {
        mainmem::MemoryFile f;
        if (!mainmem::decodeFile(p, m, f)) break;
        const auto again = mainmem::encodeFile(f);
        mainmem::MemoryFile g;
        if (!mainmem::decodeFile(again.data(), again.size(), g) || g.backup != f.backup || g.items.size() != f.items.size() || g.record != f.record) fail("FILE");
        if (f.backup) { Workspace w; (void)mainmem::loadRecord(w, f.record.data(), f.record.size()); break; }
        Workspace w;
        mainmem::CopyPlan plan(f.items, 256 * 1024);
        while (true) {
            const auto s = plan.next(w, mainmem::CopyPlan::Answer::Yes);
            if (s == mainmem::CopyPlan::Step::Done || s == mainmem::CopyPlan::Step::Failed) break;
        }
        break;
    }
    case 1: item(p, m); break;
    case 2: {
        sys::State s;
        if (sys::decode(s, p, m)) {
            std::vector<std::uint8_t> b;
            sys::encode(s, b);
            sys::State t;
            if (!sys::decode(t, b.data(), b.size()) || !(t == s)) fail("SYSTEM");
            (void)sys::checkPassword(s, "abcd");
        }
        const std::string text(reinterpret_cast<const char*>(p), m);
        const std::size_t cut = text.find('/');
        mainmem::Item i;
        if (cut != std::string::npos && mainmem::itemFromFile(text.substr(0, cut), text.substr(cut + 1), i)) {
            mainmem::Item j;
            if (!mainmem::itemFromFile(mainmem::kindInfo(static_cast<std::uint16_t>(i.kind))->folder, mainmem::itemFile(i), j) || !(j == i)) fail("NOME");
        }
        break;
    }
    default: {
        // da un workspace pieno a uno pieno, con posto e risposte scelti dai byte
        if (m < 4) break;
        static const auto src = fixture::filled();
        static const auto all = mainmem::list(*src);
        std::vector<mainmem::Packed> items;
        for (std::size_t k = 3; k < m && items.size() < 40; ++k) items.push_back(mainmem::pack(*src, all[p[k] % all.size()].item));
        auto w = std::make_unique<Workspace>(*src);
        mainmem::CopyPlan plan(items, std::size_t(p[0]) * 512);
        const std::uint32_t answers = p[1] | std::uint32_t(p[2]) << 8;
        std::size_t asked = 0;
        auto a = mainmem::CopyPlan::Answer::None;
        for (std::size_t k = 0;; ++k) {
            if (k > items.size() * 2 + 2) fail("COPIA SENZA FINE");
            const auto s = plan.next(*w, a);
            a = mainmem::CopyPlan::Answer::None;
            if (s == mainmem::CopyPlan::Step::Ask) a = (answers >> (asked++ % 16)) & 1 ? mainmem::CopyPlan::Answer::Yes : (asked % 7 == 6 ? mainmem::CopyPlan::Answer::Stop : mainmem::CopyPlan::Answer::No);
            if (s == mainmem::CopyPlan::Step::Done || s == mainmem::CopyPlan::Step::Failed) break;
        }
        if (plan.copied() + plan.skipped() > items.size()) fail("CONTI");
    }
    }
    return 0;
}
