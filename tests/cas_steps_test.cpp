// CAS (v1.34.0): CA-53, passaggi. Ogni esercizio deve avere i passaggi, l'ultima riga deve
// essere il risultato del CAS e ogni riga deve essere vera. Il controllo (cas_steps_judge.hpp) e'
// scritto a parte e non usa ne' Giac ne' i controlli di cas_steps: derivate e limiti si calcolano con i
// numeri, gli integrali con una quadratura, le equazioni sostituendo.
// Con "-" legge comandi da stdin.
#include "cas.hpp"
#include "cas_steps_judge.hpp"
#include "cas_steps_judge2.hpp"
#include "test_util.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <functional>
#include <iostream>
#include <map>

using namespace fx;
using namespace fx::cas;
using namespace casjudge;
namespace {
#include "cas_steps_cases.inc"
void check(const Case& c, std::map<char, std::pair<int, int>>& tally) {
    const bool relation = c.kind == 'E' || c.kind == 'Q';
    std::string command = c.command;
    if (relation && command.find("solve(") != 0) command = command.size() > 2 && command.compare(command.size() - 2, 2, ",x") == 0 ? "solve(" + command + ")" : "solve(" + command + ",x)";
    const Result direct = calc(command), r = calc("steps(" + std::string(c.command) + ")");
    const std::string bad = judge(c, command, direct, r);
    ++tally[c.kind].first;
    tally[c.kind].second += bad.empty();
    testutil::report(bad.empty(), c.command, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
}

// v1.35.0 (CA-73, CA-75, CA-76). La lettera dice il giudice (cas_steps_judge2.hpp).
struct More { char kind; const char* command; const char* rule; };       // rule: una regola che deve comparire
#define GE "\xE2\x89\xA5"
const More kMore[] = {
    {'M', "det([[1,2][3,4]])", "Matrice 2\xC3\x97" "2"}, {'M', "det([[a,b][c,d]])", ""}, {'M', "det([[1,2,3][4,5,6][7,8,10]])", "Regola di Sarrus"}, {'M', "det([[a,1,0][1,a,1][0,1,a]])", "Regola di Sarrus"}, {'M', "det([[1,0,2,0][0,3,0,0][1,1,1,1][2,0,1,3]])", "Sviluppo di Laplace"},
    {'M', "det([[2,1,0,1][1,3,2,0][0,1,4,1][1,0,1,5]])", "Zeri sotto la diagonale"}, {'M', "det([[1,2][2,4]])", ""}, {'M', "det([[2,0,0][1,3,5][4,1,2]])", "Sviluppo di Laplace"}, {'M', "det([[x,1,1][1,x,1][1,1,x]])", ""}, {'M', "det([[1,2,3,4][2,3,4,1][3,4,1,2][4,1,2,3]])", "Matrice triangolare"},
    {'M', "det([[0,1,2,3][1,0,1,2][2,1,0,1][3,2,1,0]])", "il segno cambia"}, {'M', "det([[1,1,1,1][1,2,3,4][1,3,6,10][1,4,10,20]])", ""}, {'M', "det([[1,2,3,4][5,6,7,8][9,10,11,12][13,14,15,16]])", ""}, {'M', "det([[a,0,0,1][0,a,0,0][0,0,a,0][1,0,0,a]])", "Sviluppo di Laplace"}, {'M', "det([[5]])", ""},
    {'M', "[[1,2][3,4]]*[[a,b][c,d]]", "Riga per colonna"}, {'M', "[[1,2][3,4]]*[[5,6][7,8]]", "Riga per colonna"}, {'M', "[[1,2][3,4]]^2", "Potenza"}, {'M', "[[1,1][0,1]]^3", "Potenza"}, {'M', "[[1,2][3,4]]+[[1,1][1,1]]", "Si sommano"}, {'M', "2*[[1,2][3,4]]*[[1][x]]", ""}, {'M', "[[1,2,3]]*[[1][2][3]]", ""}, {'M', "[[1][2]]*[[3,4]]", ""}, {'M', "3*[[a,1][2,b]]", "Un numero per una matrice"},
    {'M', "[[1,2][3,4]]-2*[[1,0][0,1]]", ""}, {'M', "[[1,0,2][0,1,1][1,1,0]]*[[1,2][0,1][3,1]]", ""},
    {'N', "inverse([[1,2][3,4]])", "Determinante"}, {'N', "inverse([[a,1][1,a]])", "Si divide per il determinante"}, {'N', "inverse([[2,1,0][1,3,1][0,1,4]])", "Gauss-Jordan"}, {'N', "inverse([[1,2][2,4]])", "Determinante nullo"}, {'N', "inverse([[1,a,0][0,1,a][0,0,1]])", "Matrice dei complementi"},
    {'N', "inverse([[1,2,3][4,5,6][7,8,9]])", "Determinante nullo"}, {'N', "inverse([[0,1][1,0]])", ""}, {'N', "inverse([[1,1,1][0,1,1][0,0,1]])", ""}, {'N', "inverse([[2,1,0,1][1,3,2,0][0,1,4,1][1,0,1,5]])", "Il perno diventa 1"}, {'N', "inverse([[0,2,1][1,0,3][2,1,0]])", ""}, {'N', "inverse([[1/2,1/3][1/4,1/5]])", ""}, {'N', "inverse([[x,1,0][0,x,1][0,0,x]])", ""},
    {'R', "rank([[1,2,3][2,4,6][1,0,1]])", "Righe non nulle"}, {'R', "rank([[a,1][1,a]])", "Un minore di ordine 2"}, {'R', "rank([[1,2][2,4]])", ""}, {'R', "rank([[1,2,3][4,5,6][7,8,9]])", ""}, {'R', "rank([[1,1,a][1,a,1][a,1,1]])", "Si annulla per"}, {'R', "rank([[1,a,2][2,4,4]])", ""}, {'R', "rank([[1,0,0,1][0,1,0,1][1,1,0,2]])", ""}, {'R', "rank([[0,0,2][0,3,1]])", ""},
    {'R', "rank([[1,k,1][k,1,1][1,1,k]])", ""}, {'R', "rank([[1,2,1,0][2,4,1,1][3,6,2,1]])", ""}, {'R', "rank([[1,a][0,1]])", "Un minore"}, {'R', "rank([[5,5][5,5]])", ""},
    {'V', "simplify((x^2-1)/(x-1))", "Si semplifica per x-1"}, {'V', "simplify(sin(x)^2+cos(x)^2)", "sin"}, {'V', "simplify((1-cos(x)^2)/sin(x))", ""}, {'V', "simplify(sin(2x)/sin(x))", "Formule di duplicazione"}, {'V', "simplify(ln(x)+ln(y))", "Propriet\xC3\xA0 dei logaritmi"}, {'V', "simplify((x+1)^2-(x-1)^2)", "Si svolgono i prodotti"},
    {'V', "simplify(sqrt(12)+sqrt(27))", "Si portano fuori i quadrati"}, {'V', "simplify(1/(sqrt(2)-1))", "Si razionalizza"}, {'V', "simplify(tan(x)*cos(x))", "tan=sin/cos"}, {'V', "simplify(x/(x^2-1)-1/(x-1))", "Denominatore comune"}, {'V', "simplify((x^3-8)/(x^2-4))", "Si semplifica per x-2"}, {'V', "simplify(sin(x)^4+sin(x)^2*cos(x)^2)", "Raccoglimento"},
    {'V', "simplify(sqrt(x^2))", "Radice di un quadrato"}, {'V', "simplify((a^2-b^2)/(a+b))", "Si semplifica per a+b"}, {'V', "simplify(e^(ln(x)))", ""}, {'V', "simplify(x+1)", "\xC3\x88 gi\xC3\xA0"}, {'V', "simplify((x^2+3x+2)/(x^2+5x+6))", ""}, {'V', "simplify(1/x-1/(x+1))", ""},
    {'C', "domain(sqrt(x-1)/(x-3))", "Radice quadrata"}, {'C', "domain(ln(x^2-1)+1/x)", "Logaritmo"}, {'C', "domain(x^2+1)", "Nessuna condizione"}, {'C', "domain(tan(x))", "Tangente"}, {'C', "domain(sqrt(4-x^2)+ln(x))", "Devono valere tutte"}, {'C', "domain(asin(x-1))", "Arcoseno"}, {'C', "domain(1/(x^2+1))", ""}, {'C', "domain(1/sqrt(x+2))", ""},
    {'C', "domain(ln(ln(x)))", ""}, {'C', "domain(sqrt(x)/sin(x))", ""}, {'C', "domain(x^x)", "Base di un esponente"}, {'C', "domain(sqrt(x^2-5x+6))", ""}, {'C', "domain(root(4,x-2))", "Radice di indice pari"}, {'C', "domain(sqrt(-x^2-1))", ""}, {'C', "domain((x+1)/(x^2-x))", ""}, {'C', "domain(log(3-x)/x)", ""},
    {'Z', "system(x+y=5,x*y=6)", "Somma 5 e prodotto 6"}, {'Z', "system(x^2+y^2=25,x+y=7)", "Si ricava x"}, {'Z', "system(x^2+y^2=4,(x-1)^2+y^2=4)", "Si sottraggono"}, {'Z', "system(x^2+x*y=6,y^2+x*y=3)", "Si elimina y"}, {'Z', "system(x*y=1,x+y=0)", "Somma 0"}, {'Z', "system(y=x^2-3,x*y=4)", ""}, {'Z', "system(y=x^2,y=2x+3)", ""},
    {'Z', "system(x^2+y^2=1,x+y=5)", ""}, {'Z', "system(x-y=1,x^2-y^2=5)", ""}, {'Z', "system(x^2-y=0,y^2-x=0)", ""}, {'Z', "system(x^2+y^2=10,x^2-y^2=8)", ""}, {'Z', "system(x*y=2,x^2+y^2=5)", ""},
    {'Z', "system(x^2-4>0,x-3<0)", "Si risolve la disequazione"}, {'Z', "system(x>3,x<1)", ""}, {'Z', "system(x^2>1,x^2<9,x>0)", ""}, {'Z', "system((x-1)/(x+2)>0,x^2<16)", ""}, {'Z', "system(x^2-5x+6=0,x>2)", "Si risolve l'equazione"}, {'Z', "system(x^2" GE "0,x^2+1>0)", ""}, {'Z', "system(sqrt(x+1)>1,x<8)", ""}, {'Z', "system(ln(x)>0,x^2-6x+8<0)", ""}, {'Z', "system(abs(x-1)<3,x>0)", ""}};
int moreSteps() {
    int good = 0;
    for (const More& c : kMore) {
        const Result direct = calc(c.command), r = calc("steps(" + std::string(c.command) + ")");
        std::string bad = judgeMore(c.kind, c.command, direct, r);
        if (bad.empty() && *c.rule && std::none_of(r.details.begin(), r.details.end(), [&](const Detail& d) { return (d.title + " " + d.note).find(c.rule) != std::string::npos; })) bad = std::string("manca la regola «") + c.rule + "»";
        testutil::report(bad.empty(), c.command, "", 0, bad.empty() ? "" : bad + "\n      " + show(r));
        good += bad.empty();
    }
    std::printf("  matrici, semplificazioni, domini, sistemi: %d su %zu\n", good, std::size(kMore));
    return good;
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (argc > 1 && !std::strcmp(argv[1], "-")) {
        for (std::string s; std::getline(std::cin, s);) std::cout << s << "  => " << show(calc(s)) << "\n" << std::flush;
        return 0;
    }
    std::map<char, std::pair<int, int>> tally;
    for (const Case& c : kSteps) check(c, tally);
    CHECK(moreSteps() >= 90);
    Engine::close();
    Engine::open();
    // Se una strada non si trova: solo il risultato, e lo si dice
    for (const char* t : {"steps(int(1/sqrt(x^2+4)))", "steps(solve(x*e^x=2))", "steps(diff(floor(x)))"}) {
        const Result r = calc(t);
        CHECK(r.details.empty() && (r.state == Result::State::Refused || (!r.notes.empty() && r.notes.back().find("passaggi non trovati") == 0)));
    }
    // Un comando senza passaggi, un errore di sintassi
    CHECK(calc("steps(taylor(e^x,x,0,3))").state == Result::State::Error);
    CHECK(calc("steps(x^2+)").state == Result::State::Error);
    // La sessione dopo i passaggi e' come prima
    CHECK(calc("factor(x^2-1)").text == "(x-1)*(x+1)" && calc("factor(x^2-1)").details.empty());
    Engine::close();
    int all = 0;
    for (const auto& [k, t] : tally) { std::printf("  %c: %d su %d\n", k, t.second, t.first); all += t.second; }
    CHECK(all >= 200 && tally['F'].second >= 50);          // richiesta: 200 esercizi con passaggi, 50 scomposizioni
    return testutil::finish("cas_steps_test");
}
