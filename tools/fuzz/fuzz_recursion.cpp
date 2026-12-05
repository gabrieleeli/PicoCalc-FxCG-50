// v1.24.0 — Fuzzing di Recursion (solo Pimoroni Pico Plus 2 W). Primo byte: caso.
//  0 formule e SET: tipo, origine, Start/End (End <= 80 per restare veloci), termini
//    iniziali e tre formule dal testo; validate e la tabella (a passi) devono
//    essere coerenti: righe End - Start + 1, somme dalla riga Start, nessuna
//    eccezione che non sia un errore della calcolatrice (Syntax/Math ERROR), la
//    stessa tabella in un colpo solo (se nessuna formula usa i numeri casuali);
//  1 sezione 0x0107 (v1 e v2): ogni sezione letta si riscrive e si rilegge uguale;
//  2 file .pcrecur (v1 e v2): accettati solo validi, ricodificati identici;
//  3 WEB: formula e punto di partenza; vertici della ragnatela e giudizio (al
//    massimo 1000 passi) con valori finiti e il periodo nei limiti;
//  4 nomi legati: checkFormula, usedSequences e shown su testo qualsiasi.
#include "mode_codec.hpp"
#include "recursion.hpp"
#include "workspace.hpp"
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <memory>
#include <string>
using namespace fx;
namespace {
[[noreturn]] void fail(const char* what) { std::fprintf(stderr, "RECURSION: %s\n", what); std::abort(); }
// Lettore dei byte dell'ingresso (0 quando finiscono).
struct In {
    const std::uint8_t* p;
    std::size_t n;
    std::uint8_t u8() { if (!n) return 0; --n; return *p++; }
    double f64() { std::uint8_t b[8] = {}; for (auto& x : b) x = u8(); double d; std::memcpy(&d, b, 8); return d; }
    // Testo fino a '\n' o alla fine (al massimo 300 caratteri).
    std::string line() { std::string s; while (n && *p != '\n' && s.size() < 300) { s += static_cast<char>(*p); ++p; --n; } if (n) { ++p; --n; } return s; }
};
const char* const kPieces[] = {"rec_n", "rec_an", "rec_an1", "rec_bn", "rec_bn1", "rec_cn", "rec_cn1", "rec_an2", "rec_a0", "rec_bnstart",
                               "+", "-", "*", "/", "^", "(", ")", "0.5", "2", "1", "sin(", "sqrt(", "A", "1E99", "!", ",", ".", "abs("};
// Un byte < 0x80 e' un carattere; gli altri scelgono un pezzo di formula (nomi legati, operatori).
std::string formula(In& in) {
    std::string s;
    const std::uint8_t len = in.u8() % 24;
    for (std::uint8_t i = 0; i < len; ++i) {
        const std::uint8_t c = in.u8();
        if (c >= 0x80) s += kPieces[c % (sizeof kPieces / sizeof kPieces[0])];
        else if (c >= 0x20) s += static_cast<char>(c);
    }
    return s;
}
bool calculatorError(const std::exception& e) {
    return dynamic_cast<const SyntaxError*>(&e) || dynamic_cast<const MathError*>(&e) || dynamic_cast<const std::bad_alloc*>(&e);
}

void tableCase(In in) {
    auto ws = std::make_unique<Workspace>();
    rec::Setup s;
    s.type = static_cast<rec::Type>(in.u8() % 3);
    s.origin = in.u8() % 2;
    s.start = in.u8() % 82;
    s.end = in.u8() % 82;
    for (double& d : s.init) d = static_cast<double>(static_cast<std::int8_t>(in.u8())) / 4.0;
    if (in.u8() & 1) s.init[in.u8() % 9] = in.f64();
    for (auto& f : s.f) f = formula(in);
    const std::string e = rec::validate(s);
    std::vector<rec::Row> rows;
    try {
        rec::Table t(s, ws->evalContext());
        if (!e.empty()) fail("Table accetta un Setup non valido");
        for (;;) {
            step::Budget b(1 + in.u8() % 50, 0, nullptr);
            if (t.step(b)) break;
        }
        rows = t.takeRows();
    } catch (const std::exception& x) {
        if (!calculatorError(x)) fail(x.what());
        return;
    }
    if (static_cast<int>(rows.size()) != s.end - s.start + 1) fail("numero di righe");
    double sum[3] = {0, 0, 0};
    for (const rec::Row& r : rows)
        for (int k = 0; k < 3; ++k) {
            if (!std::isfinite(r.v[k]) || std::abs(r.v[k]) >= MaxMagnitude) fail("termine non finito");
            sum[k] += r.v[k];
            if (!(r.sum[k] == sum[k]) && std::isfinite(sum[k])) fail("somma");
            if (s.f[static_cast<std::size_t>(k)].empty() && r.v[k] != 0) fail("successione non definita");
        }
    // la stessa tabella in un colpo solo (non con Ran#, RanInt#... che cambiano a ogni calcolo)
    for (const auto& f : s.f) {
        std::string low = f;
        for (char& c : low) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
        if (low.find("ran") != std::string::npos) return;
    }
    try {
        const auto again = rec::table(s, ws->evalContext());
        if (again.size() != rows.size()) fail("tabella diversa");
        for (std::size_t i = 0; i < rows.size(); ++i)
            for (int k = 0; k < 3; ++k) if (!(again[i].v[k] == rows[i].v[k])) fail("tabella diversa");
    } catch (const std::exception& x) {
        if (!calculatorError(x)) fail(x.what());
    }
}
void sectionCase(const std::uint8_t* p, std::size_t m) {
    for (std::uint16_t version : {std::uint16_t{1}, std::uint16_t{2}, std::uint16_t{3}}) {
        rec::State s;
        if (!rec::decode(s, version, p, m)) continue;
        if (version > rec::SectionVersion) fail("versione piu' nuova letta");
        if (!s.f[0][0].empty()) fail("an+1 di an nella sezione");
        std::vector<std::uint8_t> b;
        rec::encode(s, b);
        rec::State again;
        if (!rec::decode(again, rec::SectionVersion, b.data(), b.size()) || !(again == s)) fail("sezione");
    }
}
void fileCase(const std::uint8_t* p, std::size_t m) {
    rec::FileData f;
    if (!rec::decodeFile(p, m, f)) return;
    if (!(f.start >= 0 && f.end <= rec::MaxN && f.start <= f.end)) fail("file con Start/End fuori");
    for (double d : f.init) if (!std::isfinite(d)) fail("termine del file non finito");
    const auto b = rec::encodeFile(f);
    rec::FileData g;
    if (!rec::decodeFile(b.data(), b.size(), g) || !(g == f)) fail("file");
}
void webCase(In in) {
    auto ws = std::make_unique<Workspace>();
    const int seq = in.u8() % 3;
    const std::string f = formula(in);
    const double x0 = (in.u8() & 1) ? in.f64() : static_cast<double>(static_cast<std::int8_t>(in.u8())) / 8.0;
    rec::Setup s;
    s.type = rec::Type::An1;
    s.f[static_cast<std::size_t>(seq)] = f;
    const bool ok = rec::webCheck(s, seq).empty();
    try {
        rec::WebFunction w(f, seq, ws->evalContext());
        std::vector<double> xs, ys;
        if (rec::webVertex(w, x0, in.u8() % 40, xs, ys)) {
            if (xs.size() != ys.size() || xs.empty()) fail("vertici");
            for (std::size_t i = 1; i < xs.size(); ++i) if (!std::isfinite(ys[i])) fail("vertice non finito");
        }
        if (!ok || !std::isfinite(x0)) return;
        const rec::Judgement j = rec::judge(w, x0);
        if (j.verdict == rec::Verdict::Cycle && (j.period < 2 || j.period > rec::WebMaxPeriod)) fail("periodo");
        if (j.verdict == rec::Verdict::Converge && !std::isfinite(j.limit)) fail("limite");
        (void)rec::verdictText(j, DisplayFormat{});
    } catch (const std::exception& x) {
        if (!calculatorError(x)) fail(x.what());
    }
}
void namesCase(In in) {
    const std::string f = in.line();
    for (int t = 0; t < 3; ++t) (void)rec::checkFormula(static_cast<rec::Type>(t), f);
    if (rec::usedSequences(f) > 7u) fail("successioni");
    (void)rec::shown(f);
}
} // namespace

extern "C" int LLVMFuzzerTestOneInput(const uint8_t* d, size_t n) {
    if (n < 1) return 0;
    In in{d + 1, n - 1};
    switch (d[0] % 5) {
    case 0: tableCase(in); break;
    case 1: sectionCase(d + 1, n - 1); break;
    case 2: fileCase(d + 1, n - 1); break;
    case 3: webCase(in); break;
    default: namesCase(in); break;
    }
    return 0;
}
