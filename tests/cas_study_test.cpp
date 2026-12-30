// CAS (v1.34.0): CA-54, studio di funzione. Ogni funzione ha le voci attese scritte a mano; in
// piu' ogni studio, atteso o no, passa un controllo indipendente: le voci si rileggono dal testo
// e si confrontano con i valori della funzione (segno, crescenza, limiti, asintoti, massimi...).
// Con "-" legge funzioni da stdin.
#include "cas.hpp"
#include "cas_study_audit.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <iostream>
#include <map>

using namespace fx;
using namespace fx::cas;
using namespace casaudit;
namespace {

#define LE "\xE2\x89\xA4"
#define GE "\xE2\x89\xA5"
#define NE "\xE2\x89\xA0"
#define INF "\xE2\x88\x9E"
#include "cas_study_cases.inc"

int report(const Case& c) {
    const Result r = calc("study(" + std::string(c.f) + ")");
    std::string bad = audit(c.f, r);
    if (bad.empty()) bad = missingGlyph(r);
    int missing = 0;
    std::map<std::string, std::size_t> used;
    for (const Detail& d : r.details) missing += d.link == Link::Missing;
    if (bad.empty() && missing != c.missing) bad = std::to_string(missing) + " voci non determinate, attese " + std::to_string(c.missing);
    for (const Want& w : c.want) {
        if (!bad.empty()) break;
        const Detail* d = find(r, w.title, used[w.title]++);
        const std::string got = d ? d->text + (d->note.empty() ? "" : d->text.empty() ? d->note : " [" + d->note + "]") : "<manca>";
        if (got.compare(0, std::strlen(w.text), w.text) != 0) bad = std::string(w.title) + ": [" + got + "] atteso [" + w.text + "]";
    }
    testutil::report(bad.empty(), c.f, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
    return bad.empty();
}
} // namespace

int main(int argc, char** argv) {
    setAngleMode(AngleMode::Radians);
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) { const Result r = calc("study(" + s + ")"); std::cout << s << "  => " << show(r) << "\n      audit: " << audit(s, r) << "\n" << std::flush; }
        return 0;
    }
    int good = 0;
    for (const Case& c : kStudies) good += report(c);
    // Voci non determinate: si scrivono con il motivo, mai saltate
    const Result hard = calc("study(x+sin(1/x)+e^(x^2))");
    CHECK(hard.state == Result::State::Message && !hard.details.empty());
    for (const char* t : {"Dominio", "Simmetrie", "Zeri", "Segno: f>0", "Limite", "Asintoti verticali", "Derivata prima", "Crescen", "Massimi e minimi", "Derivata seconda", "Concav", "Flessi", "Grafico"}) {
        const bool present = std::any_of(hard.details.begin(), hard.details.end(), [&](const Detail& d) { return d.title.find(std::string(t).substr(0, 5)) == 0; });
        if (!present && std::strcmp(t, "Grafico")) testutil::report(false, t, "voce mancante", 0, show(hard));
    }
    // Una sola variabile; niente comandi annidati a meta'
    CHECK(calc("study(a*x^2)").state == Result::State::Error);
    CHECK(calc("study(x^2=1)").state == Result::State::Error);
    // In gradi: periodo 360
    g_options.angle = AngleUnit::Degree;
    setAngleMode(AngleMode::Degrees);
    const Result deg = calc("study(sin(x))");
    CHECK(find(deg, "Massimo") && find(deg, "Massimo")->text == "x=90+360*k and y=1");
    CHECK(audit("sin(x)", deg).empty());
    g_options.angle = AngleUnit::Radian;
    setAngleMode(AngleMode::Radians);
    Engine::close();
    std::printf("  studi: %d su %zu\n", good, std::size(kStudies));
    CHECK(std::size(kStudies) >= 40);
    return testutil::finish("cas_study_test");
}
