// v1.32.0 (solo Pico Plus 2 W): Distribution alla parita'. Primo byte: 0-1 motore numerico
// con argomenti qualsiasi (code in [0, 1] e complementari, quantili finiti), 2-3 nucleo della
// modalita' (sezione 0x0117, grafico, inverse, tabella: solo MathError, valori coerenti),
// 4-7 tasti dentro la modalita' con il firmware vero, immagini e microSD che si estrae.
// Invarianti: niente crash; p mostrato = p dei valori mostrati; il record si rilegge uguale.
#include "app_rig.hpp"
#include "dist_math.hpp"
#include "distribution.hpp"
#include "expression.hpp"
#include "pict.hpp"
#include "storage.hpp"
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what, double a = 0, double b = 0, double c = 0, double d = 0) {
    std::fprintf(stderr, "%s %.17g %.17g %.17g %.17g\n", what, a, b, c, d);
    std::abort();
}
struct Bytes {
    const std::uint8_t* p; std::size_t n, i{0};
    std::uint8_t u8() { return i < n ? p[i++] : 0; }
    double num() {
        const std::uint8_t k = u8();
        switch (k % 9) {
        case 0: return static_cast<double>(static_cast<std::int8_t>(u8()));
        case 1: return u8() / 255.0;
        case 2: return (u8() - 128) * 0.37;
        case 3: return std::ldexp(1.0 + u8() / 256.0, static_cast<int>(u8() % 110) - 50);
        case 4: { const std::uint8_t s = u8(); return s % 4 == 0 ? 9.99e99 : s % 4 == 1 ? -9.99e99 : s % 4 == 2 ? 1e-300 : 1e300; }
        case 5: return std::floor(std::ldexp(1.0 + u8() / 256.0, u8() % 25));
        case 6: { double v = 0; std::uint8_t r[8]; for (auto& x : r) x = u8(); std::memcpy(&v, r, 8); return v; }
        default: return u8() % 40;
        }
    }
};
template <class F> void guard(F&& f) { try { f(); } catch (const MathError&) {} }
void checkTails(const char* what, const distmath::Tails& t, double a, double b, double c, double d = 0) {
    if (!(t.lower >= 0 && t.lower <= 1 && t.upper >= 0 && t.upper <= 1) || std::abs(t.lower + t.upper - 1) > 1e-9) fail(what, a, b, c, d);
}
void engine(Bytes& b) {
    const double x = b.num(), a = std::abs(b.num()), c = std::abs(b.num()), w = std::floor(std::abs(b.num()));
    if (!std::isfinite(x) || !std::isfinite(a) || !std::isfinite(c) || !std::isfinite(w)) return;
    checkTails("normal", distmath::normalTails(x), x, 0, 0);
    const double p = std::min(1.0, std::abs(x));
    if (a > 1e-3) {
        checkTails("t", distmath::studentTails(x, a), x, a, 0);
        const double df = std::max(1.0, std::floor(a));
        checkTails("chi", distmath::chiTails(x, df), x, df, 0);
        checkTails("f", distmath::fTails(x, df, std::max(1.0, w)), x, df, w);
        checkTails("poisson", distmath::poissonTails(std::floor(x), a), x, a, 0);
        if (std::isnan(distmath::studentPdf(x, a)) || std::isnan(distmath::chiPdf(c + 1e-9, df)) || std::isnan(distmath::poissonTerm(w, a))) fail("pdf", x, a, c, w);
        if (p > 1e-200 && p < 1) {
            const distmath::Tails t = b.u8() % 2 ? distmath::Tails{p, 1 - p} : distmath::Tails{1 - p, p};
            for (double q : {distmath::normalQuantile(t), distmath::chiQuantile(t, df), distmath::fQuantile(t, df, std::max(1.0, std::min(w, 1e9)))}) if (std::isnan(q)) fail("quantile", p, df, w);
        }
    }
    if (w <= 1e7) checkTails("binomial", distmath::binomialTails(std::floor(x), w, std::min(1.0, c)), x, w, c);
    const double N = std::min(w, 1e6), n = std::min(N, std::floor(a)), M = std::min(N, std::floor(c));
    checkTails("hyper", distmath::hypergeometricTails(std::floor(x), n, M, N), x, n, M, N);
}
void core(Bytes& b) {
    dmode::State s;
    if (dmode::decode(s, b.p, b.n)) {
        std::vector<std::uint8_t> e; dmode::encode(s, e);
        dmode::State t;
        if (!dmode::decode(t, e.data(), e.size()) || !(t == s)) fail("ROUNDTRIP 0x0117");
    }
    const auto f = static_cast<dmode::Family>(b.u8() % dmode::kFamilies);
    dmode::Set q = b.u8() % 2 ? s.set(f) : dmode::defaults(f);
    q.region = static_cast<dmode::Region>(b.u8() % 4);
    q.x = b.num(); q.lower = b.num(); q.upper = b.num();
    for (std::size_t i = 0; i < dmode::parCount(f); ++i) if (b.u8() % 3) q.par[i] = std::abs(b.num());
    const double p = b.num();
    const bool inverse = b.u8() % 2 != 0;
    const std::size_t units = 1 + b.u8();
    guard([&] {
        auto task = inverse ? dmode::PictureTask(f, q, p) : dmode::PictureTask(f, q);
        for (int k = 0; k < 2000; ++k) { step::Budget one(units, 0, nullptr); if (task.step(one)) break; }
        const dmode::Picture pic = task.take();
        if (!(pic.p >= 0 && pic.p <= 1)) fail("P FUORI DA 0..1", pic.p, q.x, q.par[0], q.par[1]);
        if (pic.p != dmode::probability(f, pic.set)) fail("P NON COERENTE", pic.p);
        if (!(pic.window.xmax > pic.window.xmin) || !(pic.window.ymax > pic.window.ymin)) fail("FINESTRA", pic.window.xmin, pic.window.xmax);
        for (const auto& bar : pic.bars) if (!(bar.p >= 0 && bar.p <= 1.0000001)) fail("BARRA", bar.x, bar.p, q.par[0], q.par[1]);
        if (dmode::fieldText(pic.p).size() > 6) fail("TESTO", pic.p);
        dmode::TableTask table(f, pic.set, dmode::defaultTable(f, pic.set));
        for (int k = 0; k < 40; ++k) { step::Budget some(units, 0, nullptr); if (table.step(some)) break; }
        for (const auto& r : table.rows()) if (!(r.lower >= 0 && r.lower <= 1 && r.upper >= 0 && r.upper <= 1)) { std::fprintf(stderr, "famiglia %d: ", static_cast<int>(f)); fail("TABELLA", r.x, r.lower, pic.set.par[0], pic.set.par[1]); }
    });
}
const std::uint8_t kKeys[] = {'0', '1', '2', '3', '5', '7', '9', '.', '-', 'x', '*',
    pckey::F1, pckey::F2, pckey::F3, pckey::F4, pckey::F5, pckey::F6, pckey::F1, pckey::F6, pckey::F7, pckey::F7, pckey::F8, pckey::F8, pckey::F10,
    pckey::Up, pckey::Down, pckey::Left, pckey::Right, pckey::Up, pckey::Down, pckey::Down, pckey::Left, pckey::Right, pckey::PageDown, pckey::End,
    pckey::Enter, pckey::Enter, pckey::Enter, pckey::Enter, pckey::Esc, pckey::Esc, pckey::Backspace, pckey::Break, 0xE0, 0xE1, 0xE2, 0xE3};
void keys(Bytes& b) {
    { storage::RecordStore rs(board::storageFlash()); (void)rs.eraseAll(); }
    files::RamFileSystem fs;
    {
        std::vector<std::uint16_t> px(320 * 282, 0xFFFF);
        for (int x = 0; x < 320; ++x) px[static_cast<std::size_t>(100 * 320 + x)] = 0x07E0;
        pict::Image img;
        if (pict::encode(px.data(), 320, 320, 282, img)) {
            const auto bytes = pict::serialize(img);
            (void)fs.makeDirs("PICOCALC/PICT/AULA");
            (void)files::writeAtomic(fs, "PICOCALC/PICT/PICT01.pcpict", bytes.data(), bytes.size());
            (void)files::writeAtomic(fs, "PICOCALC/PICT/PICT02.pcpict", bytes.data(), bytes.size() / 2);
        }
    }
    board::host::setFileSystem(&fs);
    {
        testrig::Rig r;
        r.ws().setList(0, {0.1, 0.5, 2});
        r.ws().distribution.row = b.u8() % 8;
        r.home(); r.type("o"); r.settle(50);
        bool card = true;
        while (b.i < b.n) {
            const std::uint8_t k = kKeys[b.u8() % sizeof(kKeys)];
            if (k == 0xE0) { r.home(); r.type("o"); }
            else if (k == 0xE1) { card = !card; fs.setPresent(card); }
            else if (k == 0xE2) r.settle(200);
            else if (k == 0xE3) for (int i = 0; i < 6; ++i) r.fw.rawKey(testrig::press(pckey::Right));
            else if (k >= 0x80 || k < 0x20) r.key(k);
            else r.raw(testrig::press(k));
        }
        r.settle(300);
        if (auto* a = r.active<app::DistributionApp>()) {
            const auto p = a->probe(r.fw.apps().context());
            if (p.screen == "graph" && !p.computing) {
                // Il disegno e' sempre un calcolo intero: p e' quello dei valori mostrati.
                const dmode::Family f = dmode::familyAt(r.ws().distribution.row);
                if (!p.preview) {
                    const dmode::Set& s = r.ws().distribution.set(f);
                    if (std::abs(dmode::probability(f, s) - p.p) > 1e-15 || s.x != p.x || s.lower != p.lower || s.upper != p.upper) fail("GRAFICO E VALORI DIVERSI", p.p, p.x, s.x);
                }
            }
        }
        fs.setPresent(true);
        const auto rec = serializeWorkspace(r.ws());
        Workspace back;
        if (rec.empty() || !deserializeWorkspace(rec.data(), rec.size(), back) || !(back.distribution == r.ws().distribution)) fail("RECORD");
    }
    board::host::setFileSystem(nullptr);
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 2) return 0;
    Bytes b{d + 1, n - 1};
    switch (d[0] % 8) {
    case 0: case 1: engine(b); break;
    case 2: case 3: core(b); break;
    default: {
        // FXAI_FUZZ_DIST_CORE=1: solo motore e nucleo (i tasti disegnano ogni schermata e sono lenti).
        static const bool coreOnly = std::getenv("FXAI_FUZZ_DIST_CORE") != nullptr;
        if (coreOnly) { if (d[0] & 1) engine(b); else core(b); }
        else if (n <= 300) keys(b);
        break;
    }
    }
    return 0;
}
