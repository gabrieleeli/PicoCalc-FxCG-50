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

// v1.35.0 (CA-71): con un parametro. Ogni caso si prova con i valori del parametro che lo soddisfano:
// le voci, con il numero al posto della lettera, passano lo stesso controllo degli altri studi.
struct ParamStudy { const char* f; const char* p; int cases; std::vector<Want> want; };
const ParamStudy kParameters[] = {
    {"x^3-k*x", "k", 2, {{"k>0: Zeri", "x=-sqrt(k) or x=0 or x=sqrt(k)"}, {"k>0: Massimo", "x=-sqrt(3*k)/3 and y=2*k*sqrt(3*k)/9"}, {"k>0: Minimo", "x=sqrt(3*k)/3"}, {"k" LE "0: Crescente", " [sempre]"}, {"k" LE "0: Massimi e minimi", " [nessuno]"}}},
    {"k*x^2-2x", "k", 3, {{"k>0: Minimo", "x=1/k and y=-1/k"}, {"k<0: Massimo", "x=1/k and y=-1/k"}, {"k=0: Decrescente", " [sempre]"}}},
    {"x/(x^2+a)", "a", 3, {{"a>0: Massimo", "x=sqrt(a) and y=1/(2*sqrt(a))"}, {"a<0: Dominio", "x" NE "-sqrt(-a) and x" NE "sqrt(-a)"}, {"a=0: Zeri", " [nessuno]"}}},
    {"x^4-2a*x^2", "a", 2, {{"a>0: Massimo", "x=0 and y=0"}, {"a>0: Minimo", "x=-sqrt(a) and y=-a^2"}, {"a" LE "0: Minimo", "x=0 and y=0"}}},
    {"x^2*e^(-a*x)", "a", 3, {{"a>0: Massimo", "x=2/a and y=4*e^(-2)/a^2"}, {"a=0: Minimo", "x=0 and y=0"}}},
    {"e^x-k*x", "k", 3, {{"k>0: Minimo", "x=ln(k) and y=k-k*ln(k)"}, {"k<0: Crescente", " [sempre]"}}},
    {"ln(x)-k*x", "k", 2, {{"k>0: Massimo", "x=1/k"}, {"k" LE "0: Dominio", "x>0"}}},
    {"(x-a)/(x-1)", "a", 3, {{"a>1: Crescente", " [in ogni intervallo del dominio]"}, {"a<1: Decrescente", " [in ogni intervallo del dominio]"}, {"a=1: Massimi e minimi", " [funzione costante]"}}},
    {"k*x+1", "k", 3, {{"k>0: Zeri", "x=-1/k"}, {"k<0: Decrescente", " [sempre]"}, {"k=0: Zeri", " [nessuno]"}}},
    {"k/x", "k", 3, {{"k=0: Zeri", " [f=0 in tutto il dominio]"}}},
    {"x^3-3a*x+1", "a", 2, {{"a>0: Massimo", "x=-sqrt(a) and y=2*a*sqrt(a)+1"}, {"a" LE "0: Crescente", " [sempre]"}}},
    {"sqrt(x-k)", "k", 1, {{"Dominio", "x" GE "k"}, {"Zeri", "x=k"}, {"Minimo", "x=k and y=0"}}},
    {"x+k/x", "k", 3, {{"k>0: Minimo", "x=sqrt(k) and y=2*sqrt(k)"}, {"k<0: Crescente", " [in ogni intervallo del dominio]"}}},
    {"1/(x^2-2x+a)", "a", 3, {{"a>1: Massimo", "x=1 and y=1/(a-1)"}, {"a<1: Dominio", "x" NE "1-sqrt(1-a) and x" NE "sqrt(1-a)+1"}}},
    {"x*(x-k)^2", "k", 3, {{"k>0: Massimo", "x=k/3 and y=4*k^3/27"}, {"k>0: Minimo", "x=k and y=0"}, {"k=0: Crescente", " [sempre]"}}},
    {"(x^2-k)/(x-1)", "k", 0, {{"k=1: Zeri", "x=-1"}, {"k>1: Crescente", " [in ogni intervallo del dominio]"}}},
    {"sqrt(k-x^2)", "k", 0, {{"k>0: Massimo", "x=0 and y=sqrt(k)"}}},
    {"x-k*ln(x)", "k", 0, {{"k>0: Minimo", "x=k"}}},
};
int withParameter(const ParamStudy& c) {
    const Result r = calc("study(" + std::string(c.f) + ",x)");
    std::string bad = r.state == Result::State::Message ? missingGlyph(r) : r.message;
    int cases = 0, tried = 0;
    for (const Detail& d : r.details) cases += d.title.find("Se ") == 0;
    if (!cases && !r.details.empty()) cases = 1;
    if (bad.empty() && c.cases && cases != c.cases) bad = std::to_string(cases) + " casi, attesi " + std::to_string(c.cases);
    std::map<std::string, std::size_t> used;
    for (const Want& w : c.want) {
        if (!bad.empty()) break;
        const Detail* d = find(r, w.title, used[w.title]++);
        const std::string got = d ? d->text + (d->note.empty() ? "" : " [" + d->note + "]") : "<manca>";
        if (got.compare(0, std::strlen(w.text), w.text) != 0) bad = std::string(w.title) + ": [" + got + "] atteso [" + w.text + "]";
    }
    for (const char* v : {"-7", "-3", "-1", "-1/2", "0", "1/3", "1/2", "1", "2", "5", "9"}) {
        if (!bad.empty()) break;
        Env env;
        env.set(c.p, evaluate(parse(v), Env{}).real());
        const E value = parse(v);
        Result one;
        for (Detail d : r.details) {
            const std::size_t colon = d.title.find(": ");
            const std::string head = colon == std::string::npos ? "" : d.title.substr(0, colon);
            // il titolo «Segno: f>0» ha due punti suoi
            if (!head.empty() && head != "Segno") {
                std::string condition = head;
                for (std::size_t at; (at = condition.find("\xE2\x88\x9A")) != std::string::npos;) condition.replace(at, 3, "sqrt");
                if (!holds(parse(condition), env).value_or(false)) continue;
                d.title = d.title.substr(colon + 2);
            }
            if (!d.text.empty()) d.text = text(tidy(substitute(parseStored(d.text), c.p, value)));
            if (d.note == "sempre" || d.note.find("in ogni intervallo") == 0) d.note = "tutto il dominio";
            one.details.push_back(d);
        }
        const std::string f = text(substitute(parse(c.f), c.p, value));
        ++tried;
        bad = audit(f, one);
        if (!bad.empty()) bad = std::string(c.p) + "=" + v + ": " + bad;
    }
    testutil::report(bad.empty() && tried == 11, c.f, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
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
    int parametric = 0;
    for (const ParamStudy& c : kParameters) parametric += withParameter(c);
    std::printf("  con un parametro: %d su %zu\n", parametric, std::size(kParameters));
    const Result ask = calc("study(x^3-k*x)");                              // senza la variabile, la chiede
    CHECK(ask.state == Result::State::Ask && ask.choices == (std::vector<std::string>{"k", "x"}));
    CHECK(calc("study(x^3-k*x,x,k>0)").details.size() < calc("study(x^3-k*x,x)").details.size());
    CHECK(calc("study(k*sin(x),x)").state == Result::State::Refused);
    // Voci non determinate: si scrivono con il motivo, mai saltate
    const Result hard = calc("study(x+sin(1/x)+e^(x^2))");
    CHECK(hard.state == Result::State::Message && !hard.details.empty());
    for (const char* t : {"Dominio", "Simmetrie", "Zeri", "Segno: f>0", "Limite", "Asintoti verticali", "Derivata prima", "Crescen", "Massimi e minimi", "Derivata seconda", "Concav", "Flessi", "Grafico"}) {
        const bool present = std::any_of(hard.details.begin(), hard.details.end(), [&](const Detail& d) { return d.title.find(std::string(t).substr(0, 5)) == 0; });
        if (!present && std::strcmp(t, "Grafico")) testutil::report(false, t, "voce mancante", 0, show(hard));
    }
    // Una sola variabile; niente comandi annidati a meta'
    CHECK(calc("study(a*x^2+b,x)").state == Result::State::Error);          // v1.35.0: un parametro si', due no
    CHECK(calc("study(a*x^2)").state == Result::State::Ask);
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
