// Fuzzing del foglio di Spreadsheet (v1.17.0; v1.29.0 esteso a tutto il nucleo).
// Primo byte: modo. 0 = righe di comandi su un foglio (immissioni, COPY, CUT,
// PASTE, FILL, SEQ, SORT, INSERT, DELETE, CLEAR, FORMAT, condizioni, ricalcolo a
// passi, CSV, STORE e RECALL, intervalli dei grafici); 1 = file .pcsheet; 2 =
// sezione 0x0103; 3 = CSV; 4 = riferimenti di un testo. Un dato accettato si
// ricodifica identico; un lavoro che lancia lascia il foglio com'era; i byte
// stimati sono quelli veri.
#include "mode_codec.hpp"
#include "spreadsheet.hpp"
#include "workspace.hpp"
#include <cstdio>
#include <cstdlib>
#include <string>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "%s\n", what); std::abort(); }
void checkBytes(const sheet::Sheet& s) {
    std::size_t conditions = 0;
    sheet::Sheet none;
    const auto all = sheet::encodeFile(s);
    // celle = totale meno intestazione, grafici e condizioni usate
    codec::Reader in{all.data(), all.size()};
    (void)in.u8();
    const std::uint16_t nc = in.u16();
    for (std::uint32_t i = 0; i < 2u * nc; ++i) { const std::size_t at = in.i; (void)in.u16(); (void)in.f64(); (void)in.f64(); (void)in.f64(); (void)in.str(4096); (void)in.u16(); conditions += in.i - at; }
    if (all.size() - sheet::encodeFile(none).size() - conditions != s.bytes()) fail("BYTES");
}
// Esegue un lavoro a passi di 3 unita'; se lancia, il foglio non e' cambiato.
template <class T> void run(sheet::Sheet& s, T&& make) {
    const sheet::Sheet before = s;
    try {
        auto task = make();
        for (int i = 0; i < 200000; ++i) { step::Budget b(3, 0, nullptr); if (task.step(b)) break; }
        task.apply();
    } catch (const std::bad_alloc&) {
        throw;
    } catch (const std::exception&) {
        if (!(s == before)) fail("NON ATOMICO");
    }
    checkBytes(s);
}
struct Bytes {
    const std::string& s;
    std::size_t i;
    int next(int n) { return i < s.size() ? static_cast<unsigned char>(s[i++]) % n : 0; }
    sheet::Ref ref() { const int c = next(26), r = next(250); return sheet::Ref{c, next(8) == 0 ? sheet::Rows - r : 1 + r % 12}; }
    sheet::Block block() { sheet::Block b; b.a = ref(); b.b = sheet::Ref{std::min(25, b.a.col + next(4)), std::min(sheet::Rows, b.a.row + next(9))}; if (next(40) == 1) b.b.row = sheet::Rows; return b; }
    std::string rest() { std::string t = i < s.size() ? s.substr(i) : std::string(); i = s.size(); return t; }
};
} // namespace
extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    static Workspace* ws = new Workspace();
    if (n < 1) return 0;
    const std::uint8_t mode = d[0] % 5;
    const EvalContext ec = ws->evalContext();
    try {
        if (mode == 1) {
            sheet::Sheet s;
            sheet::StatSetup g;
            if (!sheet::decodeFile(d + 1, n - 1, s, g)) return 0;
            const auto again = sheet::encodeFile(s, g);
            sheet::Sheet t;
            sheet::StatSetup h;
            if (!sheet::decodeFile(again.data(), again.size(), t, h) || !(t == s) || !(h == g) || sheet::encodeFile(t, h) != again) fail("ROUNDTRIP");
            checkBytes(s);
            sheet::recalculate(s, ec);
            const sheet::Evaluator e(s, ec);
            for (const auto& [k, c] : s.cells()) if (c.cond) (void)sheet::shownFormat(s, sheet::refOf(k), e);
            run(s, [&] { return sheet::StructureTask(s, sheet::Structure{true, true, 1 + d[n - 1] % 20, 1 + d[n - 1] % 3}); });
            run(s, [&] { return sheet::StructureTask(s, sheet::Structure{false, false, 1 + d[n - 1] % 20, 1 + d[n - 1] % 3}); });
            return 0;
        }
        if (mode == 2) {
            sheet::State st;
            if (n < 2 || !sheet::decode(st, static_cast<std::uint16_t>(1 + d[1] % 2), d + 2, n - 2)) return 0;
            std::vector<std::uint8_t> out;
            sheet::encode(st, out);
            sheet::State back;
            if (!sheet::decode(back, sheet::SectionVersion, out.data(), out.size()) || (!back.detached && !(back == st))) fail("ROUNDTRIP");
            return 0;
        }
        if (mode == 3) {
            sheet::CsvLoadTask load(std::vector<std::uint8_t>(d + 1, d + n), csv::Format{n % 2 ? ',' : ';', '.'});
            step::Budget all;
            (void)load.step(all);
            const sheet::Sheet s = load.take();
            if (s.empty()) return 0;
            sheet::CsvSaveTask save(s, {});
            (void)save.step(all);
            sheet::CsvLoadTask again(std::vector<std::uint8_t>(save.text().begin(), save.text().end()), {});
            (void)again.step(all);
            (void)again.take();
            return 0;
        }
        if (mode == 4) {
            const std::string t(reinterpret_cast<const char*>(d + 1), n - 1);
            const auto refs = sheet::references(t);
            for (const auto& r : refs) if (r.pos + r.len > t.size()) fail("POSIZIONE");
            if (sheet::shiftReferences(t, 0, 0) != t) fail("SPOSTAMENTO");
            // la forma relativa e' reversibile (a meno delle maiuscole) e si sposta come COPY
            if (t.empty() || t[0] == '"' || refs.empty() || t.find_first_of("\x01\x02\x03") != std::string::npos) return 0;
            const sheet::Ref at{3, 7}, to{5, 20};
            const std::string rel = sheet::toRelative(t, at);
            const std::string same = sheet::fromRelative(rel, at), moved = sheet::fromRelative(rel, to);
            if (sheet::toRelative(same, at) != rel) fail("RELATIVA");
            if (sheet::toRelative(moved, sheet::Ref{0, 1}) != sheet::toRelative(sheet::shiftReferences(t, 2, 13), sheet::Ref{0, 1})) fail("SPOSTATA");
            return 0;
        }
        // Righe di comandi: la prima lettera sceglie, i byte seguenti sono i parametri.
        const std::string text(reinterpret_cast<const char*>(d + 1), n - 1);
        sheet::Sheet s;
        sheet::Clipboard clip;
        sheet::StatSetup stat;
        std::size_t p = 0;
        for (int lines = 0; p < text.size() && lines < 48; ++lines) {
            std::size_t e = text.find('\n', p);
            if (e == std::string::npos) e = text.size();
            const std::string line = text.substr(p, e - p);
            p = e + 1;
            if (line.empty()) continue;
            Bytes b{line, 1};
            try {
                switch (line[0]) {
                case '!': case 'x': sheet::copyBlock(s, b.block(), line[0] == 'x', clip); break;
                case 'v': { const sheet::Ref at = b.ref(); run(s, [&] { return sheet::PasteTask(s, clip, at); }); if (clip.cut) clip = {}; break; }
                case '#': { const sheet::Block at = b.block(); const std::string t = b.rest(); if (at.cells() < 200) run(s, [&] { return sheet::FillTask(s, at, t, ec); }); break; }
                case 'q': {
                    sheet::Sequence q;
                    q.first = b.ref(); q.right = b.next(2) == 1; q.start = b.next(20) - 10; q.step = (b.next(9) - 4) * 0.5; q.end = b.next(60) - 20; q.expression = b.rest();
                    run(s, [&] { return sheet::SequenceTask(s, q, ec); });
                    break;
                }
                case 's': { const sheet::Block at = b.block(); const bool down = b.next(2) == 1; run(s, [&] { return sheet::SortTask(s, at, down); }); break; }
                case 'r': { const sheet::Structure st{b.next(2) == 0, b.next(2) == 0, 1 + b.next(30), 1 + b.next(4)}; run(s, [&] { return sheet::StructureTask(s, st); }); sheet::restructureRanges(stat, st); break; }
                case 'f': {
                    sheet::BlockEdit edit;
                    const int k = b.next(8);
                    edit.content = k & 1; edit.format = k & 2; edit.setFormat = k & 4;
                    edit.newFormat = sheet::Format{static_cast<std::uint8_t>(b.next(8)), static_cast<std::uint8_t>(b.next(8)), b.next(2) == 1};
                    const sheet::Block at = b.block();
                    run(s, [&] { return sheet::BlockTask(s, at, edit); });
                    break;
                }
                case 'c': {
                    sheet::BlockEdit edit;
                    const sheet::Block at = b.block();
                    edit.conditions = static_cast<std::uint8_t>(1 + b.next(3));
                    sheet::Condition& c = edit.newConditions[edit.conditions & 1 ? 0 : 1];
                    c.op = static_cast<sheet::CondOp>(b.next(8)); c.kind = static_cast<sheet::CondValue>(b.next(4)); c.value = b.next(9) - 4;
                    c.has1 = c.has2 = b.next(2) == 1; c.v2 = b.next(7); c.hasFormat = true; c.format.ink = sheet::Red;
                    const std::string t = b.rest();
                    if (!t.empty()) { sheet::checkCondition(t); c.expression = true; c.expr = sheet::toRelative(t, sheet::Ref{at.c0(), at.r0()}); }
                    if (at.cells() < 200) run(s, [&] { return sheet::BlockTask(s, at, edit); });
                    const sheet::Evaluator v(s, ec);
                    (void)sheet::shownFormat(s, at.a, v);
                    break;
                }
                case 'g': { const sheet::Block at = b.block(); sheet::autoGraphRanges(stat, at); sheet::autoCalcRanges(stat, at); (void)sheet::collect(s, {stat.ranges[0].x, stat.ranges[0].y}); break; }
                case 'm': { const sheet::Values v = sheet::blockValues(s, b.block()); s.apply(sheet::recallChange(s, b.ref(), v)); break; }
                case '=': { sheet::Recalc r(s, ec); step::Budget few(5, 0, nullptr); (void)r.step(few); if (b.next(2)) r.runAll(); break; }
                default: {
                    const std::size_t eq = line.find('=');
                    sheet::Ref r;
                    if (eq != std::string::npos && sheet::parseRef(line.substr(0, eq), r)) sheet::enter(s, r, line.substr(eq + 1), ec);
                }
                }
            } catch (const std::bad_alloc&) {
                throw;
            } catch (const std::exception&) {
            }
        }
        checkBytes(s);
        sheet::recalculate(s, ec);
        // ricalcolato due volte da' gli stessi valori anche partendo da un'altra cella
        sheet::Sheet t = s;
        sheet::Recalc(t, ec, {sheet::Ref{2, 2}, sheet::Ref{0, 3}}).runAll();
        for (auto a = s.cells().begin(), z = t.cells().begin(); a != s.cells().end(); ++a, ++z)
            if (a->second.error != z->second.error && (a->second.error == sheet::Err::Circular || z->second.error == sheet::Err::Circular || a->second.error == sheet::Err::None || z->second.error == sheet::Err::None))
                fail("ORDINE");
        const auto f = sheet::encodeFile(s, stat);
        sheet::Sheet u;
        sheet::StatSetup h;
        if (!sheet::decodeFile(f.data(), f.size(), u, h) || !(u == s) || !(h == stat)) fail("ROUNDTRIP");
    } catch (const std::bad_alloc&) {
    } catch (const std::exception&) {
    }
    return 0;
}
