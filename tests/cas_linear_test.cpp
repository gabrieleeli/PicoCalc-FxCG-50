// CAS (v1.35.0): CA-79…CA-82: riduzione, nucleo, immagine, polinomio caratteristico, autovettori,
// diagonalizzazione, vettori, sistemi lineari con un parametro. Ogni risultato si riprova con i numeri:
// ranghi, M·v=0, M·v=λv, M·P=P·D, equazioni sostituite. Con "-" legge comandi da stdin.
#include "cas_case.hpp"
#include "cas_steps_judge2.hpp"
using namespace cascase;
using casjudge::Grid; using casjudge::Vars; using casjudge::gridOf; using casjudge::rankOf; using casjudge::times; using casjudge::determinant; using casjudge::sameGrid;

namespace {
Vars varsOf(const std::vector<std::string>& names, double s) { Vars v; for (const auto& n : names) { v[n] = s; s = s * 0.71 + 0.533; } return v; }
E argument(const std::string& command) { return parse(command)->args[0]; }
std::vector<std::string> namesOf(const E& e) { std::vector<std::string> n; collectVars(e, n); return n; }
Grid minusIdentity(Grid a, double l) { for (std::size_t i = 0; i < a.size(); ++i) a[i][i] -= l; return a; }
bool nullGrid(const Grid& a, double t = 1e-7) { for (const auto& r : a) for (double x : r) if (std::isnan(x) || std::abs(x) > t) return false; return true; }
// I passaggi ci sono, finiscono con il risultato, e ogni uguaglianza scritta vale.
std::string steps(const std::string& command, const Result& direct) {
    const Result r = calc("steps(" + command + ")");
    if (r.text != direct.text || r.message != direct.message) return "steps cambia il risultato: " + show(r);
    if (r.details.size() < 2) return "passaggi mancanti: " + show(r);
    if (!r.text.empty() && r.details.back().text != r.text) return "l'ultima riga non e' il risultato: " + show(r);
    for (const Detail& d : r.details) {
        if (d.text.empty() || d.title.find("Se ") == 0) continue;
        const E e = parseStored(d.text);
        if (e->op != Op::Rel || e->text != "=" || !d.also.empty()) continue;
        const Vars v = varsOf(namesOf(e), 0.7364);
        if (contains(e->args[0], Op::List) && !contains(e->args[0], Op::Fn, "det")) continue;
        const double a = casjudge::valueWithDet(e->args[0], v), b = casjudge::valueWithDet(e->args[1], v);
        if (!casjudge::close(a, b, 1e-8)) return d.title + ": " + d.text;
    }
    return {};
}
struct M { const char* command; const char* want; };
void run(const char* id, const std::vector<M>& list, const std::function<std::string(const E&, const Result&, const Vars&)>& judge, bool explained = true) {
    for (const M& c : list) {
        const Result r = calc(c.command);
        std::string bad;
        if (*c.want == '<' ? r.message.find(c.want + 1) != 0 : r.state != RS::Value || (*c.want && r.text != c.want)) bad = std::string("atteso ") + c.want;
        if (bad.empty()) for (double s : {0.7364, 2.4142, -1.3187}) { const E a = argument(c.command); bad = judge(a, r, varsOf(namesOf(a), s)); if (!bad.empty()) break; }
        if (bad.empty() && explained && namesOf(argument(c.command)).empty()) bad = steps(c.command, r);
        truth(id, c.command, bad.empty(), bad + "\n    " + show(r));
    }
}
void matrices() {
    run("CA-79 rref", {{"rref([[1,2,3][4,5,6]])", "[[1,0,-1][0,1,2]]"}, {"rref([[2,4][1,2]])", "[[1,2][0,0]]"}, {"rref([[0,1][1,0]])", "[[1,0][0,1]]"}, {"rref([[1,2,3][2,4,6][3,6,9]])", ""}, {"rref([[0,0,2][0,3,1]])", "[[0,1,0][0,0,1]]"}, {"rref([[1,1/2][1/3,1]])", ""}, {"rref([[a,1][1,a]])", "[[1,0][0,1]]"}, {"rref([[1,a][2,2a]])", "[[1,a][0,0]]"},
                       {"rref([[0,0][0,0]])", "[[0,0][0,0]]"}, {"rref([[sqrt(2),2][1,sqrt(2)]])", "[[1,sqrt(2)][0,0]]"}, {"rref([[1,2,0,1][0,0,1,3][1,2,1,4]])", "[[1,2,0,1][0,0,1,3][0,0,0,0]]"}, {"rref([[1][2][3]])", ""}, {"rref([[2,1,1][1,3,2][1,0,0]])", ""}, {"rref([[5,10]])", "[[1,2]]"}, {"rref([[1,2][3,4][5,6]])", ""}},
        [](const E& a, const Result& r, const Vars& v) -> std::string {
            const Grid g = gridOf(a, v), h = gridOf(parseStored(r.text), v);
            Grid both = g;
            both.insert(both.end(), h.begin(), h.end());
            if (rankOf(both) != rankOf(g) || rankOf(h) != rankOf(g)) return "altro spazio delle righe";
            std::size_t before = 0;
            for (std::size_t i = 0; i < h.size(); ++i) {             // a gradini, perni 1, colonne pulite
                std::size_t p = 0;
                while (p < h[i].size() && std::abs(h[i][p]) < 1e-12) ++p;
                if (p == h[i].size()) { before = p + 1; continue; }
                if ((i && p + 1 <= before) || std::abs(h[i][p] - 1) > 1e-12) return "non ridotta";
                for (std::size_t j = 0; j < h.size(); ++j) if (j != i && std::abs(h[j][p]) > 1e-12) return "colonna non pulita";
                before = p + 1;
            }
            return {};
        });
    run("CA-79 kernel", {{"kernel([[1,2,3][2,4,6]])", "[[2,3][-1,0][0,-1]]"}, {"kernel([[1,0][0,1]])", "<Il nucleo contiene solo"}, {"kernel([[1,2][2,4]])", "[[2][-1]]"}, {"kernel([[1,1,1]])", ""}, {"kernel([[1,2,3][4,5,6][7,8,9]])", "[[1][-2][1]]"}, {"kernel([[0,0][0,0]])", ""}, {"kernel([[1,a][2,2a]])", ""}, {"kernel([[a,1][1,a]])", "<Il nucleo contiene solo"},
                         {"kernel([[1,2,0,1][0,0,1,3]])", ""}, {"kernel([[1/2,1/3]])", "[[2][-3]]"}, {"kernel([[1][2]])", "<Il nucleo"}, {"kernel([[sqrt(2),2][1,sqrt(2)]])", ""}, {"kernel([[1,-1,0][0,1,-1][-1,0,1]])", "[[1][1][1]]"}, {"kernel([[2,4,6,8]])", ""}, {"kernel([[1,1][1,-1][2,0]])", "<Il nucleo"}},
        [](const E& a, const Result& r, const Vars& v) -> std::string {
            const Grid g = gridOf(a, v);
            const int dimension = static_cast<int>(g[0].size()) - rankOf(g);
            if (r.text.empty()) return dimension ? "dimensione " + std::to_string(dimension) : "";
            const Grid k = gridOf(parseStored(r.text), v);
            return static_cast<int>(k[0].size()) != dimension || rankOf(k) != dimension ? "dimensione" : nullGrid(times(g, k)) ? "" : "M v non e' 0";
        });
    run("CA-79 image", {{"image([[1,2,3][2,4,6][1,0,1]])", "[[1,2][2,4][1,0]]"}, {"image([[1,2][2,4]])", "[[1][2]]"}, {"image([[0,0][0,0]])", "<L'immagine contiene solo"}, {"image([[1,0][0,1]])", ""}, {"image([[0,1][0,2]])", "[[1][2]]"}, {"image([[a,1][1,a]])", ""}, {"image([[1,2,3]])", "[[1]]"}, {"image([[1,2,3][4,5,6][7,8,9]])", "[[1,2][4,5][7,8]]"}},
        [](const E& a, const Result& r, const Vars& v) -> std::string {
            const Grid g = gridOf(a, v);
            if (r.text.empty()) return rankOf(g) ? "rango" : "";
            const Grid b = gridOf(parseStored(r.text), v);
            Grid side = g;                                          // [M|B] ha lo stesso rango di M
            for (std::size_t i = 0; i < side.size(); ++i) side[i].insert(side[i].end(), b[i].begin(), b[i].end());
            return rankOf(b) == static_cast<int>(b[0].size()) && rankOf(b) == rankOf(g) && rankOf(side) == rankOf(g) ? "" : "non e' una base";
        });
    run("CA-79 charpoly", {{"charpoly([[1,2][3,4]])", "x^2-5*x-2"}, {"charpoly([[a,1][1,a]])", "x^2-2*a*x+a^2-1"}, {"charpoly([[2,0,0][0,2,0][0,0,3]])", "x^3-7*x^2+16*x-12"}, {"charpoly([[1,2,3][4,5,6][7,8,9]])", "x^3-15*x^2-18*x"}, {"charpoly([[0,-1][1,0]])", "x^2+1"}, {"charpoly([[1,1,0,0][0,1,1,0][0,0,1,1][1,0,0,1]])", ""}, {"charpoly([[5]])", ""}, {"charpoly([[a,b][c,d]])", ""}, {"charpoly([[1/2,1][1,1/3]])", ""}},
        [](const E& a, const Result& r, const Vars& v) -> std::string {
            for (double x : {0.3, -1.7, 2.9, 4.1}) {
                Grid g = minusIdentity(gridOf(a, v), x);
                Vars w = v;
                w["x"] = x;
                const double d = determinant(g) * (g.size() % 2 ? -1 : 1);
                if (!casjudge::close(d, casjudge::plain(parseStored(r.text), w), 1e-8)) return "in x=" + std::to_string(x);
            }
            return {};
        });
    const std::vector<M> eigen = {{"eigenvec([[2,1][1,2]])", "[[1,1][-1,1]]"}, {"eigenvec([[2,1][0,2]])", "[[1][0]]"}, {"eigenvec([[2,0,0][0,2,0][0,0,3]])", "[[1,0,0][0,1,0][0,0,1]]"}, {"eigenvec([[1,2,0][2,1,0][0,0,3]])", ""}, {"eigenvec([[4,1][2,3]])", ""}, {"eigenvec([[1,2][3,4]])", ""}, {"eigenvec([[a,1][1,a]])", ""}, {"eigenvec([[a,1][0,2]])", ""},
                                  {"eigenvec([[0,1,1][1,0,1][1,1,0]])", ""}, {"eigenvec([[1,1,0][0,1,1][0,0,1]])", "[[1][0][0]]"}, {"eigenvec([[1,2,0][0,3,1][1,0,1]])", ""}, {"eigenvec([[0,-1][1,0]])", "<Nessun autovalore reale"}, {"eigenvec([[2,0][0,2]])", "[[1,0][0,1]]"}, {"eigenvec([[3,-1,1][-1,3,-1][1,-1,3]])", ""}, {"eigenvec([[1/2,1/2][1/4,3/4]])", ""}, {"eigenvec([[2,1,0][1,3,1][0,1,2]])", ""}, {"eigenvec([[1,2,3][0,4,5][0,0,6]])", ""}};
    run("CA-80 eigenvec", eigen, [](const E& a, const Result& r, const Vars& v) -> std::string {
        const Grid g = gridOf(a, v);
        if (r.text.empty()) return {};
        std::size_t seen = 0;
        for (const Detail& d : r.details) {
            std::string l = d.title.substr(std::string("Autovalore ").size());
            for (std::size_t at; (at = l.find("\xE2\x88\x9A")) != std::string::npos;) l.replace(at, 3, "sqrt");
            for (std::size_t at; (at = l.find("\xE2\x89\x88")) != std::string::npos;) l.erase(at, 3);
            const double value_ = casjudge::plain(parse(l), v);
            const Grid space = gridOf(parseStored(d.text), v), shifted = minusIdentity(g, value_);
            if (!nullGrid(times(shifted, space), 1e-6)) return "autovalore " + l;
            const bool rough = d.title.find("\xE2\x89\x88") != std::string::npos;
            const int geometric = static_cast<int>(space[0].size());
            if (!rough && (geometric != static_cast<int>(g.size()) - rankOf(shifted) || d.note.find("geometrica " + std::to_string(geometric)) == std::string::npos)) return "molteplicita' geometrica di " + l;
            // algebrica: il polinomio si annulla di quell'ordine
            const int k = std::atoi(d.note.substr(d.note.find("algebrica ") + 10).c_str());
            const double h = 1e-3, near = std::abs(determinant(minusIdentity(g, value_ + h))), far = std::abs(determinant(minusIdentity(g, value_ + 2 * h)));
            if (!rough && std::abs(std::log2(far / near) - k) > 0.05) return "molteplicita' algebrica di " + l;
            seen += space[0].size();
        }
        return gridOf(parseStored(r.text), v)[0].size() == seen ? "" : "numero di autovettori";
    }, false);
    for (const char* c : {"eigenvec([[2,1][1,2]])", "eigenvec([[2,1][0,2]])", "eigenvec([[0,1,1][1,0,1][1,1,0]])", "eigenvec([[0,-1][1,0]])"}) { const std::string bad = steps(c, calc(c)); truth("CA-95", c, bad.empty(), bad); }
    run("CA-80 diagonal", {{"diagonal([[2,1][1,2]])", "P=[[1,1][-1,1]] and D=[[1,0][0,3]]"}, {"diagonal([[2,1][0,2]])", "<Non diagonalizzabile: l'autovalore 2 ha molteplicit\xC3\xA0 algebrica 2 e geometrica 1"}, {"diagonal([[0,-1][1,0]])", "<Non diagonalizzabile tra i reali"}, {"diagonal([[1,2,0][2,1,0][0,0,3]])", ""}, {"diagonal([[4,1][2,3]])", ""}, {"diagonal([[1,2][3,4]])", ""}, {"diagonal([[a,1][0,2]])", ""},
                           {"diagonal([[3,-1,1][-1,3,-1][1,-1,3]])", ""}, {"diagonal([[1,1,0][0,1,1][0,0,1]])", "<Non diagonalizzabile: l'autovalore 1"}, {"diagonal([[5,0][0,5]])", ""}, {"diagonal([[0,1,1][1,0,1][1,1,0]])", ""}, {"diagonal([[1,2,3][0,4,5][0,0,6]])", ""}, {"diagonal([[a,1][1,a]])", ""}, {"diagonal([[2,0,1][0,2,0][0,0,3]])", ""}, {"diagonal([[2,1,0][0,2,0][0,0,2]])", "<Non diagonalizzabile"}, {"diagonal([[1,1][0,3]])", ""}},
        [](const E& a, const Result& r, const Vars& v) -> std::string {
            if (r.text.empty()) return {};
            const E e = parseStored(r.text);
            const Grid g = gridOf(a, v), p = gridOf(e->args[0]->args[1], v), d = gridOf(e->args[1]->args[1], v);
            for (std::size_t i = 0; i < d.size(); ++i) for (std::size_t j = 0; j < d.size(); ++j) if (i != j && d[i][j] != 0) return "D non e' diagonale";
            return std::abs(determinant(p)) > 1e-9 && sameGrid(times(g, p), times(p, d), 1e-8) ? "" : "M P e P D diversi";
        });
    CHECK(hasNote(calc("diagonal([[a,1][0,2]])"), "per a=2 non diagonalizzabile") && hasNote(calc("diagonal([[a,0][0,2]])"), "per a=2 diagonalizzabile"));
    CHECK(hasNote(calc("kernel([[a,1][1,a]])"), "per a=1 dimensione 1"));
    g_options.complexNumbers = true;
    form("CA-80", "diagonal([[0,-1][1,0]])", "P=[[i,-i][1,1]] and D=[[i,0][0,-i]]");
    g_options.complexNumbers = false;
    says("CA-79", "charpoly([[1,2,3][4,5,6]])", "Dimension ERROR", RS::Error);
    says("CA-79", "rref(3)", "Argument ERROR", RS::Error);
}

void vectors() {
    struct V { const char* command; const char* want; };
    for (const V& c : {V{"dot({1,2,3},{4,5,6})", "32"}, V{"dot([[1,2]],[[3,4]])", "11"}, V{"dot([[1][2]],[[3][4]])", "11"}, V{"dot({a,b},{b,a})", "2*a*b"}, V{"dot({1,2},{-2,1})", "0"}, V{"cross({1,2,3},{4,5,6})", "[[-3,6,-3]]"}, V{"cross({1,0,0},{0,1,0})", "[[0,0,1]]"}, V{"cross({a,0,0},{0,b,0})", "[[0,0,a*b]]"}, V{"cross({1,2,3},{2,4,6})", "[[0,0,0]]"},
                       V{"norm({3,4})", "5"}, V{"norm({1,1,1})", "sqrt(3)"}, V{"norm({a,b})", "sqrt(a^2+b^2)"}, V{"norm({0,0})", "0"}, V{"angle({1,0},{1,1})", "pi/4"}, V{"angle({1,0},{0,2})", "pi/2"}, V{"angle({1,2},{-1,-2})", "pi"}, V{"angle({1,1,0},{0,1,1})", "pi/3"}, V{"proj({3,4},{1,0})", "[[3,0]]"}, V{"proj({3,4},{1,1})", "[[7/2,7/2]]"}, V{"proj({1,2,3},{1,1,1})", "[[2,2,2]]"}}) {
        const Result r = form("CA-82", c.command, c.want);
        if (namesOf(parse(c.command)).empty()) { const std::string bad = steps(c.command, r); truth("CA-95", c.command, bad.empty(), bad); }
    }
    // l'angolo e la proiezione con i numeri: |u||v|cosθ = u·v, resto perpendicolare
    for (const char* pair : {"{1,2,3},{4,-5,6}", "{2,1},{1,3}", "{1,-1,2},{0,3,1}"}) {
        const E a = parse(std::string("dot(") + pair + ")"), t = parseStored(calc(std::string("angle(") + pair + ")").text), p = parseStored(calc(std::string("proj(") + pair + ")").text);
        double uu = 0, vv = 0, uv = 0, rest = 0;
        for (std::size_t i = 0; i < a->args[0]->args.size(); ++i) { const double u = value(a->args[0]->args[i], Env{}), v = value(a->args[1]->args[i], Env{}); uu += u * u; vv += v * v; uv += u * v; rest += (u - value(p->args[0]->args[i], Env{})) * v; }
        truth("CA-82", pair, close(std::sqrt(uu * vv) * std::cos(value(t, Env{})), uv) && std::abs(rest) < 1e-9, "angolo o proiezione");
    }
    g_options.angle = AngleUnit::Degree;
    form("CA-82", "angle({1,0},{1,1})", "45");
    g_options.angle = AngleUnit::Radian;
    says("CA-82", "angle({0,0},{1,1})", "Il vettore nullo");
    says("CA-82", "proj({1,2},{0,0})", "Non si proietta");
    says("CA-82", "dot({1,2},{1,2,3})", "Dimension ERROR", RS::Error);
    says("CA-82", "cross({1,2},{3,4})", "Dimension ERROR", RS::Error);
    says("CA-82", "norm(3)", "Argument ERROR", RS::Error);
}

// CA-81: per ogni valore del parametro i ranghi (con i numeri) dicono quante soluzioni ci sono, e le voci
// dicono lo stesso; ogni soluzione scritta si sostituisce.
void systems() {
    struct P { const char* command; const char* p; const char* note; };
    const P list[] = {{"system(a*x+y=1,x+a*y=1,x,y)", "a", "per a=-1: nessuna soluzione"}, {"system(a*x+y=1,x+a*y=1)", "a", "per a=1: infinite soluzioni"}, {"system(x+y=2,x-y=0,2x+y=k,x,y)", "k", "per k=3: x=1 e y=1"}, {"system(x+k*y=1,k*x+y=k^2)", "k", ""}, {"system(x+y+z=1,x+a*y+z=1,x+y+a*z=1)", "a", "per a=1: infinite soluzioni"}, {"system(k*x+2y=4,x+y=k)", "k", ""},
                      {"system(x+y=1,x+y=k,x,y)", "k", "per k=1: infinite soluzioni"}, {"system(x+y+z=6,x-y=0,x+y+k*z=4)", "k", "per k=1: nessuna soluzione"}, {"system(k*x=1,y=2,x,y)", "k", "per k=0: nessuna soluzione"}, {"system(x+2y=3,2x+4y=k,x,y)", "k", "per k=6"}, {"system((a-1)*x+y=2,x+(a-1)*y=2)", "a", ""}, {"system(a*x+a*y=1,x-y=0)", "a", "per a=0"}, {"system(x+y=k,x-y=1,x,y)", "k", ""},
                      {"system(a*x+y+z=1,x+a*y+z=1,x+y+a*z=1)", "a", "per a=-2: nessuna soluzione"}, {"system(x+a*y=a,a*x+a*y=a)", "a", ""}, {"system(k*x+y=1,x+y=1,x-y=k,x,y)", "k", ""}};
    for (const P& c : list) {
        const Result r = calc(c.command);
        std::string bad;
        if (r.state != RS::Value && r.state != RS::Message) bad = r.message;
        if (bad.empty() && *c.note && !hasNote(r, c.note)) bad = std::string("manca la nota ") + c.note;
        const E call = parse(c.command);
        std::vector<E> equations;
        for (const E& q : call->args) if (q->op == Op::Rel) equations.push_back(q);
        std::vector<std::string> unknowns;
        for (const char* n : {"x", "y", "z"}) for (const E& q : equations) if (contains(q, Op::Var, n) && std::find(unknowns.begin(), unknowns.end(), n) == unknowns.end()) unknowns.push_back(n);
        for (double p : {-3.0, -2.0, -1.0, -0.5, 0.0, 0.5, 1.0, 2.0, 3.0, 6.0, 2.7}) {
            if (!bad.empty()) break;
            Grid a, b;
            for (const E& q : equations) {
                const auto at = [&](std::size_t k) { Env e; e.set(c.p, p); for (std::size_t i = 0; i < unknowns.size(); ++i) e.set(unknowns[i], i == k); return value(q->args[0], e) - value(q->args[1], e); };
                const double c0 = at(99);
                a.emplace_back();
                for (std::size_t k = 0; k < unknowns.size(); ++k) a.back().push_back(at(k) - c0);
                b.push_back(a.back());
                b.back().push_back(-c0);
            }
            const int ra = rankOf(a), rb = rankOf(b);
            const char* want = ra < rb ? "nessuna soluzione" : ra < static_cast<int>(unknowns.size()) ? "infinite soluzioni" : "una sola soluzione";
            std::string text = r.text, note = ra == rb ? "una sola soluzione" : "nessuna soluzione";      // senza casi: la risposta generale
            Env env;
            env.set(c.p, p);
            for (const Detail& d : r.details) {
                std::string condition = d.title.substr(3);
                for (std::size_t at; (at = condition.find(" e ")) != std::string::npos;) condition.replace(at, 3, " and ");
                if (holds(parse(condition), env).value_or(false)) { text = d.text; note = d.note; }
            }
            if (!r.details.empty() && note.find(want) != 0) bad = std::string(c.p) + "=" + std::to_string(p) + ": «" + note + "» invece di " + want;
            if (!bad.empty() || text.empty() || ra < rb) continue;
            const E s = parseStored(text);
            for (double free_ : {0.7, -2.3}) {
                Env e = env;
                for (const auto& n : unknowns) e.set(n, free_);
                const std::function<void(const E&)> put = [&](const E& q) { if (q->op == Op::And) { for (const E& k : q->args) put(k); return; } e.set(q->args[0]->text, value(q->args[1], e)); };
                put(s); put(s);
                for (const E& q : equations) if (!close(value(q->args[0], e), value(q->args[1], e), 1e-8)) bad = std::string(c.p) + "=" + std::to_string(p) + ": " + text;
            }
        }
        if (bad.empty() && !r.details.empty()) bad = steps(c.command, r);
        truth("CA-81", c.command, bad.empty(), bad + "\n    " + show(r));
    }
}
} // namespace

int main(int argc, char** argv) {
    Engine::open();
    if (interactive(argc, argv)) return 0;
    matrices();
    vectors();
    systems();
    Engine::close();
    std::printf("  pila %zu B\n", g_stack);
    return testutil::finish("cas_linear_test");
}
