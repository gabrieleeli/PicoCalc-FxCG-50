// v1.17.0 — Fuzzing dei decoder delle modalita' Base (sezioni del record v12,
// file .pcdyna/.pcrecur/.pcconic/.pcfin/.pcgeo/.pcplot, .pcprog; v1.18.0: Distribution; v1.19.0: .pcgeo v2): ogni dato
// accettato si ricodifica e si rilegge identico, e i calcoli sullo stato letto
// (coniche, TVM, misure, evidenziazione) non vanno in crash.
#include "conic.hpp"
#include "distribution.hpp"
#include "dyna.hpp"
#include "financial.hpp"
#include "geometry.hpp"
#include "link_protocol.hpp"
#include "picture_plot.hpp"
#include "program_mode.hpp"
#include "python_port.hpp"
#include "recursion.hpp"
#include "spreadsheet.hpp"
#include <array>
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace fx;
namespace {
template <class S, class Dec, class Enc> void roundtrip(const std::uint8_t* p, std::size_t m, Dec dec, Enc enc, S& out, bool& ok) {
    ok = dec(out, p, m);
    if (!ok) return;
    std::vector<std::uint8_t> b;
    enc(out, b);
    S again;
    if (!dec(again, b.data(), b.size()) || !(again == out)) { std::fprintf(stderr, "ROUNDTRIP\n"); std::abort(); }
}
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    const std::uint8_t* p = d + 1;
    const std::size_t m = n - 1;
    bool ok = false;
    try {
        switch (d[0] % 16) {
        // v1.26.0: sezione 0x0105 v1 (v1.17.0) e v2; il fuzzer dedicato e' fuzz_dyna.
        case 0: {
            dyna::State s;
            auto dec = [](dyna::State& st, const std::uint8_t* q, std::size_t k) { return dyna::decode(st, q, k); };
            roundtrip(p, m, dec, dyna::encode, s, ok);
            if (ok) { std::array<GraphFunction, MaxGraphFunctions> fns{}; (void)dyna::adoptLegacy(s, fns); }
            break;
        }
        // v1.24.0: sezione 0x0107 v1 (v1.17.0) e v2; il fuzzer dedicato e' fuzz_recursion.
        case 1: {
            rec::State s;
            auto dec = [](rec::State& st, const std::uint8_t* q, std::size_t k) { return rec::decode(st, rec::SectionVersion, q, k); };
            roundtrip(p, m, dec, rec::encode, s, ok);
            break;
        }
        // v1.18.0: sezione 0x0117 di Distribution (valida per costruzione dopo la lettura).
        case 15: { dmode::State s; roundtrip(p, m, dmode::decode, dmode::encode, s, ok); if (ok && !dmode::validate(s).empty()) std::abort(); break; }
        // File .pcdyna, .pcrecur, .pcfin: accettati solo validi, ricodificati identici.
        case 12: {
            dyna::Memory f;                             // v1.26.0: .pcdyna v2 (v1 letti)
            if (dyna::decodeFile(p, m, f)) {
                const auto b = dyna::encodeFile(f);
                dyna::Memory g;
                if (!dyna::decodeFile(b.data(), b.size(), g) || !(g == f)) std::abort();
                if (dyna::frameValues(f.start, f.end, f.pitch).size() > dyna::MaxFrames) std::abort();
            }
            break;
        }
        case 13: {
            rec::FileData f;
            if (rec::decodeFile(p, m, f)) { const auto b = rec::encodeFile(f); rec::FileData g; if (!rec::decodeFile(b.data(), b.size(), g) || !(g == f)) std::abort(); }
            break;
        }
        case 14: {
            fin::FileData f;
            if (fin::decodeFile(p, m, f)) {
                const auto b = fin::encodeFile(f);
                fin::FileData g;
                if (!fin::decodeFile(b.data(), b.size(), g) || !(g == f)) std::abort();
                for (int k = 0; k < 5; ++k) { try { (void)fin::solve(static_cast<fin::TvmVar>(k), f.tvm, f.state.set.begin); } catch (const std::exception&) {} }
                try { (void)fin::amortization(f.state.pm1, f.state.pm2, f.tvm, f.state.set.begin); } catch (const std::exception&) {}
            }
            break;
        }
        case 2: {
            conic::State s; roundtrip(p, m, static_cast<bool (*)(conic::State&, const std::uint8_t*, std::size_t)>(conic::decode), conic::encode, s, ok);
            if (ok && conic::check(s).empty()) {
                const auto bs = conic::branches(s, 1, -10, 10, -10, 10);
                for (std::size_t b = 0; b < bs.size(); ++b) { double x, y; if (conic::point(s, 1, b, bs[b].t0, x, y)) (void)conic::traceValues(s, 1, x, y); }
                for (int k = 0; k <= static_cast<int>(conic::Solve::Asymptote); ++k) { try { (void)conic::solve(s, 1, static_cast<conic::Solve>(k)); } catch (const std::exception&) {} }
                try { (void)conic::graphCopy(s, 1); } catch (const std::exception&) {}
            }
            break;
        }
        case 3: {
            fin::State s; roundtrip(p, m, static_cast<bool (*)(fin::State&, const std::uint8_t*, std::size_t)>(fin::decode), fin::encode, s, ok);
            if (ok) {
                // v1.28.0: ogni calcolo della modalita' sui dati letti (i flussi della v1 come lista).
                fin::Tvm t;
                for (int c = 1; c < static_cast<int>(fin::Calc::Count); ++c) {
                    fin::State w = s;
                    try { (void)fin::compute(w, t, static_cast<fin::Calc>(c), s.pendingCash); } catch (const std::exception&) {}
                    try { (void)fin::graph(w, t, static_cast<fin::Calc>(c), s.pendingCash); } catch (const std::exception&) {}
                }
            }
            break;
        }
        case 4: { progmode::State s; roundtrip(p, m, progmode::decode, progmode::encode, s, ok); break; }
        case 5: {
            geo::State s; roundtrip(p, m, geo::decode, geo::encode, s, ok);
            // v1.19.0: formato 2 (e 1 migrato); misure disponibili per ogni oggetto
            if (ok) { for (const auto& o : s.objects) for (const auto& sp : geo::available(s, {o.id})) (void)geo::measure(s, sp); (void)geo::hitTest(s, 0, 0, 1); }
            geo::State f;
            if (geo::decodeFile(p, m, f)) { const auto b = geo::encodeFile(f); geo::State g; if (!geo::decodeFile(b.data(), b.size(), g) || !(g == f)) std::abort(); }
            break;
        }
        case 6: {
            pplot::State s; roundtrip(p, m, pplot::decode, pplot::encode, s, ok);
            pplot::State f;
            if (pplot::decodeFile(p, m, 2, f)) { const auto b = pplot::encodeFile(f); pplot::State g; if (!pplot::decodeFile(b.data(), b.size(), 2, g) || !(g == f)) std::abort(); }
            break;
        }
        case 7: { py::State s; roundtrip(p, m, py::decode, py::encode, s, ok); break; }
        case 8: {
            // v1.31.0: sezione v2; la v1 si legge e si riscrive v2
            const auto v2 = [](link::State& t, const std::uint8_t* q, std::size_t k) { return link::decode(t, 2, q, k); };
            link::State s; roundtrip(p, m, v2, link::encode, s, ok);
            link::State one;
            if (link::decode(one, 1, p, m)) { std::vector<std::uint8_t> b; link::encode(one, b); link::State t; if (!v2(t, b.data(), b.size()) || !(t == one)) std::abort(); }
            break;
        }
        case 9: {
            // v1.29.0: sezione v2 (e v1); un foglio oltre RecordBytes torna solo per nome
            sheet::State s;
            if (sheet::decode(s, sheet::SectionVersion, p, m)) {
                std::vector<std::uint8_t> out;
                sheet::encode(s, out);
                sheet::State b;
                if (!sheet::decode(b, sheet::SectionVersion, out.data(), out.size()) || (!b.detached && !(b == s))) std::abort();
            }
            break;
        }
        default: {
            // .pcprog: riga del dialetto ed evidenziazione di ogni riga
            const std::string text(reinterpret_cast<const char*>(p), m);
            prog::Dialect dl = prog::Dialect::C;
            const std::string src = progmode::decodeProgram(text, static_cast<prog::Dialect>(d[0] % 3), dl);
            bool inComment = false;
            std::size_t a = 0;
            while (a <= src.size()) {
                const std::size_t e = std::min(src.find('\n', a), src.size());
                const std::string line = src.substr(a, e - a);
                if (progmode::highlight(line, dl, inComment).size() != line.size()) std::abort();
                a = e + 1;
            }
            const std::string again = progmode::encodeProgram(dl, src);
            prog::Dialect d2 = prog::Dialect::C;
            if (progmode::decodeProgram(again, prog::Dialect::C, d2) != src || d2 != dl) std::abort();
            break;
        }
        }
    } catch (const std::bad_alloc&) {
    }
    return 0;
}
