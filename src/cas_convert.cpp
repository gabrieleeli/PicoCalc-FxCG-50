// Espressioni del CAS: lettura dal parser unico, testo per Giac, testo canonico, albero per
// il disegno e forma canonica (vedi cas_expr.hpp). Non include Giac.
#include "cas_expr.hpp"
#include "cas_help.hpp"
#include "exact.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <numeric>

namespace fx::cas {
namespace {

using Name = SymbolicNames::Name;
// Tutto cio' che si puo' scrivere: funzioni, costanti (maxArgs 0) e comandi.
constexpr Name kNames[] = {
    {"sin", 1, 1}, {"cos", 1, 1}, {"tan", 1, 1}, {"asin", 1, 1}, {"acos", 1, 1}, {"atan", 1, 1},
    {"sinh", 1, 1}, {"cosh", 1, 1}, {"tanh", 1, 1}, {"asinh", 1, 1}, {"acosh", 1, 1}, {"atanh", 1, 1},
    {"sqrt", 1, 1}, {"cbrt", 1, 1}, {"root", 2, 2}, {"abs", 1, 1}, {"ln", 1, 1}, {"log", 1, 2}, {"log2", 1, 1}, {"log10", 1, 1},
    {"exp", 1, 1}, {"sign", 1, 1}, {"floor", 1, 1}, {"ceil", 1, 1}, {"factorial", 1, 1}, {"ncr", 2, 2}, {"npr", 2, 2},
    {"re", 1, 1}, {"im", 1, 1}, {"arg", 1, 1}, {"conj", 1, 1}, {"piecewise", 2, 20}, {"recip", 1, 1}, {"pow", 2, 2},
    {"pi", 0, 0}, {"inf", 0, 0}, {"ans", 0, 0}, {"Ans", 0, 0}, {"theta", 0, 0},
    // modelli dell'editor
    {"integral", 1, 5}, {"derivative", 1, 3}, {"derivative2", 1, 2}};
// I comandi (PROGETTO_CAS.md §3): primo = espressione o equazione, poi variabile e opzioni,
// poi le condizioni (x>0).
constexpr Name kCommands[] = {
    {"simplify", 1, 8}, {"expand", 1, 8}, {"factor", 1, 8}, {"apart", 1, 8}, {"together", 1, 8}, {"collect", 1, 8},
    {"subst", 2, 8}, {"trigexp", 1, 8}, {"trigred", 1, 8}, {"lnexp", 1, 8}, {"lncol", 1, 8},
    {"gcd", 2, 9}, {"lcm", 2, 9}, {"quo", 2, 3}, {"rem", 2, 3},
    {"diff", 1, 8}, {"int", 1, 8}, {"limit", 2, 8}, {"taylor", 1, 8}, {"sum", 2, 8}, {"prod", 2, 8},
    {"solve", 1, 6}, {"system", 1, 12}, {"nsolve", 1, 4}, {"domain", 1, 2}, {"approx", 1, 1},
    // v1.34.0
    {"study", 1, 4}, {"steps", 1, 3}, {"det", 1, 1}, {"inverse", 1, 1}, {"transpose", 1, 1}, {"rank", 1, 1}, {"eigenval", 1, 1},
    {"dsolve", 1, 7}, {"cexpand", 1, 1}, {"polar", 1, 1}, {"croots", 2, 2},
    // v1.35.0: validi solo davanti a «(» (attached): un testo della v1.34.0 con le stesse lettere non cambia
    {"rref", 1, 1, true}, {"kernel", 1, 1, true}, {"image", 1, 1, true}, {"charpoly", 1, 2, true}, {"eigenvec", 1, 1, true}, {"diagonal", 1, 1, true},
    {"dot", 2, 2, true}, {"cross", 2, 2, true}, {"norm", 1, 1, true}, {"angle", 2, 2, true}, {"proj", 2, 2, true},
    {"gradient", 1, 2, true}, {"hessian", 1, 2, true}, {"jacobian", 1, 2, true}, {"diverg", 1, 2, true}, {"curl", 1, 2, true}, {"tangent", 2, 3, true},
    {"limit2", 5, 5, true}, {"critical", 1, 2, true}, {"lagrange", 2, 3, true}, {"int2", 7, 7, true}, {"int3", 10, 10, true},
    {"converge", 1, 2, true}, {"radius", 1, 3, true}, {"fourier", 1, 4, true},
    {"laplace", 1, 3, true}, {"ilaplace", 1, 3, true}, {"lapsolve", 2, 4, true}, {"ftransf", 1, 3, true}};
constexpr std::size_t kNameCount = sizeof kNames / sizeof kNames[0], kCommandCount = sizeof kCommands / sizeof kCommands[0];
// Nomi di altri programmi o in italiano, per «forse …(»
constexpr SymbolicNames::Alias kAliases[] = {
    {"integral", "int"}, {"derivative", "diff"}, {"derivative2", "diff"}, {"integrate", "int"}, {"integra", "int"}, {"integrale", "int"}, {"deriva", "diff"}, {"derivata", "diff"}, {"differentiate", "diff"}, {"lim", "limit"}, {"limite", "limit"},
    {"risolvi", "solve"}, {"fattorizza", "factor"}, {"scomponi", "factor"}, {"semplifica", "simplify"}, {"sviluppa", "expand"}, {"normal", "together"}, {"partfrac", "apart"},
    {"somma", "sum"}, {"product", "prod"}, {"serie", "taylor"}, {"series", "taylor"}, {"dominio", "domain"}, {"studio", "study"}, {"passaggi", "steps"}, {"sistema", "system"},
    {"desolve", "dsolve"}, {"mcd", "gcd"}, {"mcm", "lcm"}, {"sen", "sin"}, {"seno", "sin"}, {"sinus", "sin"}, {"coseno", "cos"}, {"arcsin", "asin"}, {"arccos", "acos"}, {"arctan", "atan"}, {"arcsen", "asin"}, {"evalf", "approx"},
    {"eigenvals", "eigenval"}, {"eigenvalues", "eigenval"}, {"autovalori", "eigenval"}, {"trasposta", "transpose"}, {"inversa", "inverse"}, {"rango", "rank"}, {"determinant", "det"}, {"determinante", "det"}, {"ker", "kernel"}, {"nucleo", "kernel"}, {"immagine", "image"}, {"eigenvects", "eigenvec"}, {"autovettori", "eigenvec"}, {"diagonalize", "diagonal"}, {"diag", "diagonal"}, {"dotp", "dot"}, {"crossp", "cross"}, {"scalare", "dot"}, {"vettoriale", "cross"}, {"norma", "norm"}, {"angolo", "angle"}, {"proiezione", "proj"}, {"grad", "gradient"}, {"gradiente", "gradient"}, {"nabla", "gradient"}, {"hess", "hessian"}, {"hessiana", "hessian"}, {"jacobiana", "jacobian"}, {"divergence", "diverg"}, {"divergenza", "diverg"}, {"div", "diverg"}, {"rot", "curl"}, {"rotore", "curl"}, {"piano", "tangent"}, {"tangente", "tangent"}, {"critici", "critical"}, {"extrema", "critical"}, {"converges", "converge"}, {"convergenza", "converge"}, {"raggio", "radius"}, {"antilaplace", "ilaplace"}, {"invlaplace", "ilaplace"}, {"fourtrans", "ftransf"}, {"trasformata", "laplace"}};
struct Table {
    Name all[kNameCount + kCommandCount];
    constexpr Table() : all{} {
        std::size_t k = 0;
        for (const Name& n : kNames) all[k++] = n;
        for (const Name& n : kCommands) all[k++] = n;
    }
};
constexpr Table kTable;

constexpr std::size_t InputTokens = MaxExpressionTokens, ReplyTokens = 6000;

struct Rat {
    std::int64_t n{0}, d{1};
    bool zero() const { return n == 0; }
    bool one() const { return n == 1 && d == 1; }
};
bool mulOk(std::int64_t a, std::int64_t b, std::int64_t& out) { return !__builtin_mul_overflow(a, b, &out) && out != INT64_MIN; }
bool make(std::int64_t n, std::int64_t d, Rat& out) {
    if (d == 0) return false;
    if (d < 0) { n = -n; d = -d; }
    const std::int64_t g = std::gcd(n, d);
    out = g ? Rat{n / g, d / g} : Rat{0, 1};
    return true;
}
bool multiply(const Rat& a, const Rat& b, Rat& out) {
    const std::int64_t g1 = std::gcd(a.n, b.d), g2 = std::gcd(b.n, a.d);
    std::int64_t n, d;
    if (!mulOk(a.n / (g1 ? g1 : 1), b.n / (g2 ? g2 : 1), n) || !mulOk(a.d / (g2 ? g2 : 1), b.d / (g1 ? g1 : 1), d)) return false;
    return make(n, d, out);
}
bool plus(const Rat& a, const Rat& b, Rat& out) {
    std::int64_t x, y, n, d;
    if (!mulOk(a.n, b.d, x) || !mulOk(b.n, a.d, y) || __builtin_add_overflow(x, y, &n) || n == INT64_MIN || !mulOk(a.d, b.d, d)) return false;
    return make(n, d, out);
}
bool parseInt(const std::string& s, std::int64_t& v) {
    if (s.empty() || s.size() > 19) return false;
    errno = 0;
    char* end = nullptr;
    v = std::strtoll(s.c_str(), &end, 10);
    return errno == 0 && end && !*end && v != INT64_MIN;
}
// num, num^-1 e i loro prodotti.
bool ratOf(const E& e, Rat& r) {
    std::int64_t v;
    if (e->op == Op::Num) { if (!parseInt(e->text, v)) return false; r = Rat{v, 1}; return true; }
    if (e->op == Op::Pow && e->args[0]->op == Op::Num && isNum(e->args[1], -1)) return parseInt(e->args[0]->text, v) && make(1, v, r);
    if (e->op == Op::Mul) {
        Rat p{1, 1};
        for (const E& a : e->args) { Rat q; if (!ratOf(a, q) || !multiply(p, q, p)) return false; }
        r = p;
        return true;
    }
    return false;
}
E ratE(const Rat& r) {
    if (r.d == 1) return num(r.n);
    if (r.n == 1) return power(num(r.d), num(-1));
    return mul({num(r.n), power(num(r.d), num(-1))});
}
// Coefficiente razionale e resto di un prodotto gia' in forma canonica (rest nullo: numero puro).
void split(const E& e, Rat& c, E& rest) {
    c = Rat{1, 1};
    rest = nullptr;
    if (ratOf(e, c)) return;
    c = Rat{1, 1};
    if (e->op != Op::Mul) { rest = e; return; }
    std::vector<E> others;
    for (const E& a : e->args) {
        Rat q;
        if (ratOf(a, q)) { if (!multiply(c, q, c)) { c = Rat{1, 1}; rest = e; return; } }
        else others.push_back(a);
    }
    rest = others.size() == 1 ? others[0] : mul(std::move(others));
}
E scaled(const Rat& c, const E& rest) {
    if (!rest) return ratE(c);
    if (c.zero()) return num(0);
    if (c.one()) return rest;
    std::vector<E> v;
    if (c.n != 1) v.push_back(num(c.n));
    if (c.d != 1) v.push_back(power(num(c.d), num(-1)));
    if (rest->op == Op::Mul) v.insert(v.end(), rest->args.begin(), rest->args.end());
    else v.push_back(rest);
    return v.size() == 1 ? v[0] : mul(std::move(v));
}
bool negative(const E& e) { Rat c; E r; split(e, c, r); return c.n < 0; }

std::string digitsOf(double v) {
    char b[40];
    std::snprintf(b, sizeof b, "%.10g", v);
    return b;
}
} // namespace

// ---------------------------------------------------------------- costruttori
E num(long long v) { return std::make_shared<Expr>(Op::Num, std::to_string(v)); }
E number(const std::string& digits) { return std::make_shared<Expr>(Op::Num, digits); }
E dec(double v) { return std::make_shared<Expr>(Op::Dec, digitsOf(v == 0 ? 0.0 : v)); }
E var(const std::string& name) { return std::make_shared<Expr>(Op::Var, name); }
E constant(const char* name) { return std::make_shared<Expr>(Op::Const, name); }
E fn(const std::string& name, std::vector<E> args) { return std::make_shared<Expr>(Op::Fn, name, std::move(args)); }
E add(std::vector<E> args) {
    if (args.empty()) return num(0);
    if (args.size() == 1) return args[0];
    return std::make_shared<Expr>(Op::Add, std::string(), std::move(args));
}
E mul(std::vector<E> args) {
    if (args.empty()) return num(1);
    if (args.size() == 1) return args[0];
    return std::make_shared<Expr>(Op::Mul, std::string(), std::move(args));
}
E power(E base, E exponent) { return std::make_shared<Expr>(Op::Pow, std::string(), std::vector<E>{std::move(base), std::move(exponent)}); }
E neg(E a) {
    if (a->op == Op::Num) return number(a->text[0] == '-' ? a->text.substr(1) : a->text == "0" ? a->text : "-" + a->text);
    if (a->op == Op::Mul) {                               // -(5x) e' -5x: un prodotto solo
        std::vector<E> v{num(-1)};
        v.insert(v.end(), a->args.begin(), a->args.end());
        return mul(std::move(v));
    }
    return mul({num(-1), std::move(a)});
}
E inv(E a) { return power(std::move(a), num(-1)); }
E sub(E a, E b) { return add({std::move(a), neg(std::move(b))}); }
E rel(const std::string& op, E a, E b) { return std::make_shared<Expr>(Op::Rel, op, std::vector<E>{std::move(a), std::move(b)}); }
E logical(Op op, std::vector<E> args) {
    if (args.size() == 1) return args[0];
    return std::make_shared<Expr>(op, std::string(), std::move(args));
}
E list(std::vector<E> args) { return std::make_shared<Expr>(Op::List, std::string(), std::move(args)); }

// ---------------------------------------------------------------- domande
bool isNum(const E& e, long long v) { return e->op == Op::Num && e->text == std::to_string(v); }
bool isConst(const E& e, const char* name) { return e->op == Op::Const && e->text == name; }
bool isFn(const E& e, const char* name) { return e->op == Op::Fn && e->text == name; }
bool isMinusInf(const E& e) { return e->op == Op::Mul && e->args.size() == 2 && isNum(e->args[0], -1) && isConst(e->args[1], "inf"); }
bool matrix(const E& e) {
    return e->op == Op::List && !e->args.empty() && std::all_of(e->args.begin(), e->args.end(), [&](const E& r) { return r->op == Op::List && !r->args.empty() && r->args.size() == e->args[0]->args.size(); });
}
bool isInfinite(const E& e) { return isConst(e, "inf") || isConst(e, "uinf") || isMinusInf(e); }
bool contains(const E& e, Op op, const char* t) {
    if (e->op == op && (!t || e->text == t)) return true;
    for (const E& a : e->args) if (contains(a, op, t)) return true;
    return false;
}
bool containsVar(const E& e, const std::string& name) { return contains(e, Op::Var, name.c_str()); }
void collectVars(const E& e, std::vector<std::string>& out) {
    if (e->op == Op::Var && std::find(out.begin(), out.end(), e->text) == out.end()) out.push_back(e->text);
    for (const E& a : e->args) collectVars(a, out);
}
E substitute(const E& e, const std::string& name, const E& value) {
    guardStack();
    if (e->op == Op::Var) return e->text == name ? value : e;
    if (e->args.empty() || !containsVar(e, name)) return e;
    std::vector<E> args;
    args.reserve(e->args.size());
    for (const E& a : e->args) args.push_back(substitute(a, name, value));
    return std::make_shared<Expr>(e->op, e->text, std::move(args));
}
std::size_t weight(const E& e) {
    std::size_t w = e->op == Op::Num ? 1 + e->text.size() / 4 : e->op == Op::Fn ? 2 : 1;
    if (e->op == Op::Fn && e->text != "sqrt" && e->text != "root" && !contains(e, Op::Var)) w += e->text == "factorial" || e->text == "ncr" || e->text == "npr" ? 5000 : 8;   // cos(π/12) -> (√6+√2)/4, 20! -> il numero
    if (isFn(e, "sqrt") && e->args[0]->op == Op::Num && e->args[0]->text[0] == '-') w += 8;      // √−4 -> 2i
    if (e->op == Op::Pow && isNum(e->args[1], -1)) return 1 + weight(e->args[0]) + (contains(e->args[0], Op::Const, "i") ? 6 : 0);
    std::int64_t x;
    if (e->op == Op::Pow && e->args[0]->op == Op::Num && e->args[1]->op == Op::Num && parseInt(e->args[1]->text, x) && x > 1)
        w += 1 + static_cast<std::size_t>(std::min<double>(1e6, static_cast<double>(x) * static_cast<double>(e->args[0]->text.size()) / 4));
    for (const E& a : e->args) w += weight(a);
    return w;
}
bool same(const E& a, const E& b) { return text(a) == text(b); }
bool rational(const E& e, std::int64_t& n, std::int64_t& d) {
    Rat r;
    if (!ratOf(e, r)) return false;
    n = r.n; d = r.d;
    return true;
}

// ---------------------------------------------------------------- lettura
std::size_t commandCount() noexcept { return kCommandCount; }
const char* commandName(std::size_t i) noexcept { return i < kCommandCount ? kCommands[i].name : ""; }
bool isCommandName(const std::string& word) {
    for (const Name& n : kCommands) if (word == n.name) return true;
    return false;
}

namespace {
// Il parser fa un albero binario che scende a sinistra: si libera senza ricorsione.
void release(ast::NodePtr node) {
    while (node && node.use_count() == 1 && !node->children.empty()) {
        ast::NodePtr next = std::move(node->children[0]);
        node = std::move(next);
    }
}
struct Reader {
    bool engine{false};
    bool* decimal{nullptr};
    bool shown{false};                    // per il disegno: i decimali restano come sono scritti
    [[noreturn]] static void fail(const ast::Node& n, const char* what) { throw SyntaxError(std::string("Syntax ERROR: ") + what, n.pos, n.len); }
    E at(const ast::Node& n, E e) const {
        if (engine) return e;
        auto copy = std::make_shared<Expr>(*e);
        copy->pos = n.pos; copy->len = n.len;
        return copy;
    }
    static bool associative(char op) { return op == '+' || op == '-' || op == '*' || op == '/'; }
    E number(const ast::Node& n, const std::string& t) const {
        const bool integer = std::all_of(t.begin(), t.end(), [](char c) { return c >= '0' && c <= '9'; });
        if (integer) {
            const std::size_t k = std::min(t.find_first_not_of('0'), t.size() - 1);
            return cas::number(t.substr(k));
        }
        if (engine || shown) return std::make_shared<Expr>(Op::Dec, t);
        if (decimal) *decimal = true;
        exact::Rational r;
        if (exact::parseDecimal(t, r)) return ratE(Rat{r.num, r.den});
        // Piu' cifre di 64 bit: cifre intere per una potenza di dieci.
        std::string digits; long exp10 = 0; bool point = false; std::size_t i = 0;
        for (; i < t.size() && (std::isdigit(static_cast<unsigned char>(t[i])) || t[i] == '.'); ++i) {
            if (t[i] == '.') { point = true; continue; }
            digits += t[i];
            if (point) --exp10;
        }
        if (i < t.size()) {
            if (t[i] != 'e' && t[i] != 'E') fail(n, "numero non disponibile nel CAS");
            exp10 += std::strtol(t.c_str() + i + 1, nullptr, 10);
        }
        if (exp10 > 2000 || exp10 < -2000) throw MathError("Memory ERROR: numero troppo grande", n.pos, n.len);
        const std::size_t k = digits.find_first_not_of('0');
        if (k == std::string::npos) return num(0);
        digits = digits.substr(k);
        if (exp10 >= 0) return cas::number(digits + std::string(static_cast<std::size_t>(exp10), '0'));
        return mul({cas::number(digits), inv(cas::number("1" + std::string(static_cast<std::size_t>(-exp10), '0')))});
    }
    E token(const ast::Node& n) const {
        const std::string& t = n.text;
        if (t.empty()) fail(n, "campo vuoto");
        if (std::isdigit(static_cast<unsigned char>(t[0])) || t[0] == '.') return number(n, t);
        if (t == "pi" || t == "inf" || t == "e" || t == "i") return constant(t.c_str());
        if (engine) {
            if (t == "oo" || t == "plus_inf") return constant("inf");
            if (t == "minus_inf") return neg(constant("inf"));
            if (t == "infinity" || t == "unsigned_inf") return constant("uinf");
            if (t == "undef") return constant("undef");
        }
        if (!std::isalpha(static_cast<unsigned char>(t[0]))) fail(n, "simbolo non disponibile nel CAS");
        if (t == "Ans") return var("ans");
        return var(t);
    }
    E call(const ast::Node& n) const {
        std::vector<E> a;
        a.reserve(n.children.size());
        for (const auto& c : n.children) a.push_back(read(*c));
        const std::string& f = n.text;
        if (f == "exp" && a.size() == 1) return power(constant("e"), a[0]);
        if (f == "pow" && a.size() == 2) return power(a[0], a[1]);
        if (f == "recip" || (engine && f == "inv")) return inv(a[0]);
        if (f == "log10") return fn("log", {a[0]});
        if (f == "log2") return fn("log", {num(2), a[0]});
        if (f == "cbrt") return fn("root", {num(3), a[0]});
        if (f == "root" && isNum(a[0], 2)) return fn("sqrt", {a[1]});
        if (f == "fromdeg") return mul({a[0], constant("pi"), inv(num(180))});
        if (engine) {
            if (f == "surd" && a.size() == 2) return fn("root", {a[1], a[0]});
            if (f == "ceiling") return fn("ceil", std::move(a));
            if (f == "equal" && a.size() == 2) return rel("=", a[0], a[1]);
            if (f == "sq" && a.size() == 1) return power(a[0], num(2));
        }
        if (!engine && (f == "dms" || f == "fromrad" || f == "fromgrad" || f == "convert")) fail(n, "funzione non disponibile nel CAS");
        return fn(f, std::move(a));
    }
    static const char* relation(char op) {
        switch (op) {
        case '=': return "=";
        case 'n': return "\xE2\x89\xA0";
        case '<': return "<";
        case '>': return ">";
        case 'l': return "\xE2\x89\xA4";
        case 'g': return "\xE2\x89\xA5";
        case '~': return "\xE2\x89\x88";
        default: return nullptr;
        }
    }
    E binary(const ast::Node& root) const {
        const char op = root.text[0];
        if (associative(op)) {
            // La catena a sinistra (a+b-c+...) senza ricorsione: gli operandi a rovescio.
            const bool sum = op == '+' || op == '-';
            std::vector<E> args;
            const ast::Node* n = &root;
            while (n->kind == ast::Kind::Binary && (sum ? n->text[0] == '+' || n->text[0] == '-' : n->text[0] == '*' || n->text[0] == '/')) {
                E b = read(*n->children[1]);
                if (n->text[0] == '-') b = neg(std::move(b));
                if (n->text[0] == '/') b = inv(std::move(b));
                args.push_back(std::move(b));
                n = n->children[0].get();
            }
            args.push_back(read(*n));
            std::reverse(args.begin(), args.end());
            return sum ? add(std::move(args)) : mul(std::move(args));
        }
        if (op == '^') return power(read(*root.children[0]), read(*root.children[1]));
        if (op == '&' || op == '|') return logical(op == '&' ? Op::And : Op::Or, {read(*root.children[0]), read(*root.children[1])});
        if (const char* r = relation(op)) {
            // -2<x<3: due confronti insieme
            if (root.children[0]->kind == ast::Kind::Binary && relation(root.children[0]->text[0])) {
                E left = read(*root.children[0]);
                const E middle = left->op == Op::And ? left->args.back()->args[1] : left->args[1];
                E right = rel(r, middle, read(*root.children[1]));
                if (left->op == Op::And) { auto v = left->args; v.push_back(right); return logical(Op::And, std::move(v)); }
                return logical(Op::And, {left, right});
            }
            return rel(r, read(*root.children[0]), read(*root.children[1]));
        }
        fail(root, "operatore non disponibile nel CAS");
    }
    E read(const ast::Node& n) const {
        guardStack();
        switch (n.kind) {
        case ast::Kind::Token: return at(n, token(n));
        case ast::Kind::Group: return read(*n.children[0]);
        case ast::Kind::Unary:
            if (n.text != "-") fail(n, "operatore non disponibile nel CAS");
            return at(n, neg(read(*n.children[0])));
        case ast::Kind::Binary: return at(n, binary(n));
        case ast::Kind::Call: return at(n, call(n));
        case ast::Kind::List: {
            std::vector<E> a;
            for (const auto& c : n.children) a.push_back(read(*c));
            return at(n, list(std::move(a)));
        }
        case ast::Kind::Matrix: {                          // v1.34.0: un elenco di righe
            const std::size_t columns = ast::matrixColumns(n);
            if (!columns || n.children.size() % columns) fail(n, "matrice incompleta");
            std::vector<E> rows, row;
            for (const auto& c : n.children) { row.push_back(read(*c)); if (row.size() == columns) { rows.push_back(list(std::move(row))); row.clear(); } }
            return at(n, list(std::move(rows)));
        }
        default: fail(n, "modello non disponibile nel CAS");
        }
    }
};
} // namespace

E fromAst(const ast::Node& node, bool* decimal) { return Reader{false, decimal}.read(node); }

namespace {
E parseText(const std::string& input, const Names& names, bool* decimal, std::size_t tokens, bool shown = false) {
    SymbolicNames table;
    table.names = kTable.all;
    table.count = kNameCount + kCommandCount;
    table.functions = &names.functions;
    table.aliases = kAliases;
    table.aliasCount = sizeof kAliases / sizeof kAliases[0];
    table.maxTokens = tokens;
    ParseOptions options;
    options.symbolic = &table;
    ast::NodePtr node = parseExpression(input, options);
    struct Guard { ast::NodePtr& n; ~Guard() { release(std::move(n)); } } guard{node};
    return Reader{false, decimal, shown}.read(*node);
}
} // namespace

E parse(const std::string& input, const Names& names, bool* decimal) { return parseText(input, names, decimal, InputTokens); }
E parseStored(const std::string& input) { return parseText(input, {}, nullptr, ReplyTokens); }

E parseShown(const std::string& input, const Names& names) { return parseText(input, names, nullptr, ReplyTokens, true); }

E fromGiac(const std::string& reply) {
    if (reply.empty() || reply.find('"') != std::string::npos || reply.find("rror") != std::string::npos) return nullptr;
    std::string t;
    t.reserve(reply.size());
    for (std::size_t i = 0; i < reply.size(); ++i) {
        const char c = reply[i];
        if (c == '[' || c == ']') t += c == '[' ? '{' : '}';
        else if (c == '<' && i + 1 < reply.size() && reply[i + 1] == '>') { t += "\xE2\x89\xA0"; ++i; }
        else if (c == '!' && i + 1 < reply.size() && reply[i + 1] == '=') { t += "\xE2\x89\xA0"; ++i; }
        else t += c;
    }
    if (t == "{}") return list({});
    SymbolicNames table;
    table.engine = true;
    table.maxTokens = ReplyTokens;
    ParseOptions options;
    options.symbolic = &table;
    ast::NodePtr node;
    try {
        node = parseExpression(t, options);
    } catch (const SyntaxError&) {
        return nullptr;
    } catch (const MathError&) {                       // troppo lunga o troppo annidata
        return nullptr;
    }
    struct Guard { ast::NodePtr& n; ~Guard() { release(std::move(n)); } } guard{node};
    try {
        return Reader{true, nullptr}.read(*node);
    } catch (const SyntaxError&) {
        return nullptr;
    }
}

// ---------------------------------------------------------------- scrittura
namespace {
// Precedenze: 0 or, 1 and, 2 confronto, 3 somma, 4 prodotto, 5 potenza, 6 atomo.
bool table(const E& e) { return matrix(e); }
int level(const E& e) {
    switch (e->op) {
    case Op::Or: return 0;
    case Op::And: return 1;
    case Op::Rel: return 2;
    case Op::Add: return 3;
    case Op::Mul: return 4;
    case Op::Pow: return isNum(e->args[1], -1) ? 4 : 5;
    case Op::Num: case Op::Dec: return e->text[0] == '-' ? 4 : 6;
    default: return 6;
    }
}

// Un prodotto diviso in segno, coefficiente, numeratore e denominatore.
struct Parts {
    bool minus{false};
    std::vector<E> top, bottom;
};
Parts partsOf(const E& e) {
    Parts p;
    const auto put = [&p](const E& f) {
        if (f->op == Op::Num || f->op == Op::Dec) {
            if (f->text[0] == '-') {
                p.minus = !p.minus;
                if (f->text != "-1") p.top.push_back(std::make_shared<Expr>(f->op, f->text.substr(1)));
            } else p.top.push_back(f);
            return;
        }
        if (f->op == Op::Pow) {
            Rat r;
            E rest;
            split(f->args[1], r, rest);
            if (r.n < 0 && (!isConst(f->args[0], "e") || (r.n == -1 && r.d == 1 && !rest))) {
                const E flipped = scaled(Rat{-r.n, r.d}, rest);
                p.bottom.push_back(isNum(flipped, 1) ? f->args[0] : power(f->args[0], flipped));
                return;
            }
        }
        p.top.push_back(f);
    };
    if (e->op == Op::Mul) for (const E& f : e->args) put(f);
    else put(e);
    // 1 davanti ad altri fattori non si scrive
    if (p.top.size() > 1) p.top.erase(std::remove_if(p.top.begin(), p.top.end(), [](const E& f) { return isNum(f, 1); }), p.top.end());
    return p;
}

struct Writer {
    bool engine;
    std::string wrap(const E& e, int min) const {
        std::string s = write(e);
        return level(e) < min ? "(" + s + ")" : s;
    }
    std::string product(const std::vector<E>& v) const {
        if (v.empty()) return "1";
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? "*" : "") + wrap(v[i], 5);
        return s;
    }
    std::string args(const std::vector<E>& v) const {
        std::string s;
        for (std::size_t i = 0; i < v.size(); ++i) s += (i ? "," : "") + write(v[i]);
        return s;
    }
    std::string call(const E& e) const {
        const auto& a = e->args;
        const std::string& f = e->text;
        if (!engine) {
            if (f == "factorial") return wrap(a[0], 6) + "!";
            return f + "(" + args(a) + ")";
        }
        if (f == "factorial") return "(" + write(a[0]) + ")!";
        if (f == "log") return a.size() == 1 ? "log10(" + write(a[0]) + ")" : "logb(" + write(a[1]) + "," + write(a[0]) + ")";
        if (f == "root") {
            std::int64_t n = 0, d = 0;
            const bool odd = rational(a[0], n, d) && d == 1 && n % 2 != 0;
            return odd ? "surd(" + write(a[1]) + "," + write(a[0]) + ")" : "(" + write(a[1]) + ")^(1/(" + write(a[0]) + "))";
        }
        if (f == "ncr") return "comb(" + args(a) + ")";
        if (f == "npr") return "perm(" + args(a) + ")";
        if (f == "ceil") return "ceiling(" + args(a) + ")";
        return f + "(" + args(a) + ")";
    }
    std::string relation(const std::string& r) const {
        if (!engine) return r;
        if (r == "\xE2\x89\xA0") return "!=";
        if (r == "\xE2\x89\xA4") return "<=";
        if (r == "\xE2\x89\xA5") return ">=";
        if (r == "\xE2\x89\x88") return "=";
        return r;
    }
    std::string write(const E& e) const {
        guardStack();
        switch (e->op) {
        case Op::Num: return e->text;
        case Op::Dec:
            if (engine) {                              // Giac calcola sempre con numeri esatti
                bool minus = e->text[0] == '-';
                const E q = Reader{false, nullptr}.number(ast::Node{}, minus ? e->text.substr(1) : e->text);
                return std::string(minus ? "(-" : "(") + write(q) + ")";
            }
            return e->text;
        case Op::Var: return e->text;
        case Op::Const:
            if (engine && e->text == "e") return "exp(1)";
            if (engine && e->text == "inf") return "inf";
            if (e->text == "uinf") return engine ? "infinity" : "\xE2\x88\x9E";
            if (!engine && e->text == "inf") return "\xE2\x88\x9E";
            return e->text;
        case Op::Add: {
            std::string s;
            for (std::size_t i = 0; i < e->args.size(); ++i) {
                const std::string t = wrap(e->args[i], 4);
                if (i && t[0] != '-') s += "+";
                s += t;
            }
            return s;
        }
        case Op::Mul: {
            const Parts p = partsOf(e);
            std::string s = p.minus ? "-" : "";
            s += product(p.top);
            if (!p.bottom.empty()) {
                const std::string b = product(p.bottom);
                s += p.bottom.size() > 1 ? "/(" + b + ")" : "/" + b;
            }
            return s;
        }
        case Op::Pow:
            if (engine && isConst(e->args[0], "e")) return "exp(" + write(e->args[1]) + ")";
            if (isNum(e->args[1], -1)) return "1/" + wrap(e->args[0], 5);
            {
                const E& x = e->args[1];
                const bool plain = x->op == Op::Var || x->op == Op::Num;
                return wrap(e->args[0], 6) + "^" + (plain && level(x) == 6 ? write(x) : "(" + write(x) + ")");
            }
        case Op::Fn: return call(e);
        case Op::Rel: return wrap(e->args[0], 3) + relation(e->text) + wrap(e->args[1], 3);
        case Op::And: case Op::Or: {
            std::string s;
            for (std::size_t i = 0; i < e->args.size(); ++i) s += (i ? (e->op == Op::And ? " and " : " or ") : "") + wrap(e->args[i], e->op == Op::And ? 2 : 1);
            return s;
        }
        case Op::List:
            if (!engine && table(e)) {                     // [[a,b][c,d]], come in Run-Matrix
                std::string s = "[";
                for (const E& r : e->args) s += "[" + args(r->args) + "]";
                return s + "]";
            }
            return (engine ? "[" : "{") + args(e->args) + (engine ? "]" : "}");
        }
        return {};
    }
};
} // namespace

std::string text(const E& e) { return Writer{false}.write(e); }
std::string giac(const E& e) { return Writer{true}.write(e); }

// Testo per le note: «x≠π/2+kπ e x>0».
std::string human(const E& e) {
    std::string s = text(e);
    const auto swap = [&s](const char* from, const char* to) {
        const std::size_t n = std::strlen(from);
        for (std::size_t i = s.find(from); i != std::string::npos; i = s.find(from, i + std::strlen(to))) s.replace(i, n, to);
    };
    swap(" and ", " e ");
    swap(" or ", " oppure ");
    // |u| invece di abs(u), se dentro non ce n'e' un altro
    for (std::size_t i = s.find("abs("); i != std::string::npos; i = s.find("abs(", i + 1)) {
        std::size_t depth = 1, j = i + 4;
        while (j < s.size() && depth) { depth += s[j] == '(' ? 1 : s[j] == ')' ? -1 : 0; ++j; }
        const std::string inner = s.substr(i + 4, j - i - 5);
        if (!depth && inner.find("abs(") == std::string::npos) s.replace(i, j - i, "|" + inner + "|");
    }
    swap("sqrt(", "\xE2\x88\x9A(");
    swap("pi", "\xCF\x80");
    swap("theta", "\xCE\xB8");
    // Il segno di prodotto si toglie dove la lettura non cambia: 2x, xy, x^2 y, x sin(x), 2·3.
    const auto alnum = [](char c) { return std::isalnum(static_cast<unsigned char>(c)) || (static_cast<unsigned char>(c) & 0x80) || c == '_'; };
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] != '*') { out += s[i]; continue; }
        const char after = i + 1 < s.size() ? s[i + 1] : ' ';
        if (std::isdigit(static_cast<unsigned char>(after))) { out += "\xC2\xB7"; continue; }
        std::size_t k = i;
        while (k > 0 && std::isdigit(static_cast<unsigned char>(s[k - 1]))) --k;
        const bool sign = k >= 3 && static_cast<unsigned char>(s[k - 3]) == 0xE2 && static_cast<unsigned char>(s[k - 2]) == 0x89;   // ≠ ≤ ≥ ≈
        const bool number = k < i && (k == 0 || sign || (!alnum(s[k - 1]) && s[k - 1] != '^'));
        const bool word = std::isalpha(static_cast<unsigned char>(after)) && i + 2 < s.size() && std::isalpha(static_cast<unsigned char>(s[i + 2]));
        if (!number && i > 0 && alnum(s[i - 1]) && (word || (k < i && alnum(after)))) out += ' ';
    }
    return out;
}
// 3*x^2 -> 3x^2: come lo si scrive; davanti a e resta il segno (3e2 e' un numero).
std::string linear(const std::string& s) {
    std::string out;
    for (std::size_t i = 0; i < s.size(); ++i) {
        if (s[i] == '*' && i > 0 && i + 1 < s.size() && s[i + 1] != 'e' && s[i + 1] != 'E' && std::isalpha(static_cast<unsigned char>(s[i + 1]))) {
            std::size_t k = i;
            while (k > 0 && std::isdigit(static_cast<unsigned char>(s[k - 1]))) --k;
            if (k < i && (k == 0 || std::strchr("+-(,={", s[k - 1]))) continue;
        }
        out += s[i];
    }
    return out;
}
std::string linear(const E& e) { return linear(text(e)); }
// La stessa espressione con i termini in un ordine fisso: per confrontare due scritture.
std::string sortedKey(const E& e) {
    if (e->args.empty()) return e->text;
    std::vector<std::string> v;
    for (const E& a : e->args) v.push_back(sortedKey(a));
    if (e->op == Op::Add || e->op == Op::Mul) std::sort(v.begin(), v.end());
    std::string s = std::to_string(static_cast<int>(e->op)) + e->text + "(";
    for (const auto& a : v) s += a + ",";
    return s + ")";
}

// ---------------------------------------------------------------- albero per il disegno
namespace {
using ast::Kind;
using ast::NodePtr;

E integrationVariable(const E& f) {
    std::vector<std::string> names;
    collectVars(f, names);
    const bool x = names.empty() || std::find(names.begin(), names.end(), "x") != names.end();
    return var(x ? "x" : *std::min_element(names.begin(), names.end()));
}
struct Drawer {
    std::string variable;                 // quella scelta in «Variabile?», per ∫ f e d/dx f
    E chosen(const E& f) const { return variable.empty() ? integrationVariable(f) : var(variable); }
    static NodePtr row(std::vector<NodePtr> v = {}) { auto r = ast::make(Kind::Row); r->children = std::move(v); return r; }
    static NodePtr token(std::string t) { return ast::make(Kind::Token, std::move(t)); }
    static NodePtr rowOf(NodePtr n) { return n->kind == Kind::Row ? n : row({std::move(n)}); }
    static NodePtr group(NodePtr inner) { auto g = ast::make(Kind::Group); g->children = {rowOf(std::move(inner))}; return g; }
    static void append(ast::Node& out, NodePtr n) {
        if (n->kind == Kind::Row) for (auto& c : n->children) out.children.push_back(c);
        else out.children.push_back(std::move(n));
    }
    NodePtr wrap(const E& e, int min) const { NodePtr n = draw(e); return level(e) < min ? group(n) : n; }
    // Tra due fattori il segno serve solo quando il secondo comincia con una cifra o ne
    // cambierebbe la lettura.
    static bool needsDot(const E& b) {
        const auto first = [](E e) { while (e->op == Op::Pow) e = e->args[0]; return e; };
        const E y = first(b);
        const bool digit = y->op == Op::Num || y->op == Op::Dec;
        return digit;
    }
    static bool startsWithWord(const E& e) {
        const E& f = e->op == Op::Pow ? e->args[0] : e;
        return f->op == Op::Fn && f->text != "sqrt" && f->text != "abs" && f->text != "root" && f->text != "factorial" && e->op != Op::Pow;
    }
    NodePtr product(const std::vector<E>& v) const {
        NodePtr out = row();
        if (v.empty()) { append(*out, token("1")); return out; }
        for (std::size_t i = 0; i < v.size(); ++i) {
            if (i && needsDot(v[i])) append(*out, token("*"));
            else if (i && startsWithWord(v[i]) && v[i - 1]->op != Op::Num && level(v[i - 1]) >= 5) append(*out, token(" "));   // x cos(x)
            append(*out, wrap(v[i], v.size() == 1 ? 4 : 5));
        }
        return out;
    }
    static NodePtr fraction(NodePtr a, NodePtr b) { auto f = ast::make(Kind::Fraction); f->children = {rowOf(std::move(a)), rowOf(std::move(b))}; return f; }
    static bool simpleFactor(const E& e) { return e->op == Op::Fn && e->text != "sqrt" && e->text != "root" && e->text != "abs"; }
    NodePtr times(const E& e) const {
        const Parts p = partsOf(e);
        NodePtr out = row();
        if (p.minus) append(*out, token("-"));
        if (p.bottom.empty()) { append(*out, product(p.top)); return out; }
        // 11/3 ln|x-2|: il coefficiente resta una frazione a parte davanti a una funzione.
        const bool numericBottom = std::all_of(p.bottom.begin(), p.bottom.end(), [](const E& f) { return f->op == Op::Num; });
        if (numericBottom && p.top.size() == 2 && p.top[0]->op == Op::Num && simpleFactor(p.top[1])) {
            append(*out, fraction(draw(p.top[0]), product(p.bottom)));
            append(*out, draw(p.top[1]));
            return out;
        }
        append(*out, fraction(p.top.size() == 1 ? draw(p.top[0]) : product(p.top), p.bottom.size() == 1 ? draw(p.bottom[0]) : product(p.bottom)));
        return out;
    }
    // Il modello 2D di un comando, quando i suoi argomenti sono quelli giusti.
    static std::string modelOf(const E& e) {
        const std::string& f = e->text;
        const std::size_t n = e->args.size();
        const bool variable = n > 1 && e->args[1]->op == Op::Var;
        if (f == "int" && (n == 1 || (variable && (n == 2 || n == 4)))) return "cas_int";
        if (f == "diff" && (n == 1 || (variable && n <= 3))) return "cas_diff";
        if (f == "limit" && variable && (n == 3 || n == 4)) return "cas_lim";
        if ((f == "sum" || f == "prod") && variable && n == 4) return "cas_" + f;
        return {};
    }
    NodePtr call(const E& e) const {
        const auto& a = e->args;
        const std::string& f = e->text;
        if (f == "integral" && a.size() >= 3) return call(fn("int", {a[0], chosen(a[0]), a[1], a[2]}));
        if (f == "sqrt") { auto r = ast::make(Kind::Radical); r->children = {rowOf(draw(a[0]))}; return r; }
        if (f == "factorial") { NodePtr out = row(); append(*out, wrap(a[0], 6)); append(*out, token("!")); return out; }
        const std::string shape = modelOf(e);
        auto c = ast::make(Kind::Call, shape.empty() ? f == "factorial" ? "fact" : f : shape);
        std::vector<E> v = a;
        if (!shape.empty()) {
            // ∫ f, d/dx f senza variabile: quella che il calcolo sceglie
            if (v.size() == 1) v.push_back(chosen(v[0]));
            const bool sum = v[0]->op == Op::Add && shape != "cas_diff";
            c->children.push_back(rowOf(sum ? group(draw(v[0])) : draw(v[0])));
            for (std::size_t i = 1; i < v.size(); ++i) c->children.push_back(rowOf(draw(v[i])));
            return c;
        }
        for (const E& x : v) c->children.push_back(rowOf(draw(x)));
        return c;
    }
    NodePtr joined(const E& e, const char* word) const {
        NodePtr out = row();
        for (std::size_t i = 0; i < e->args.size(); ++i) {
            if (i) append(*out, token(word));
            append(*out, e->op == e->args[i]->op ? joined(e->args[i], word) : wrap(e->args[i], 2));   // a o b o c, a e b e c: senza parentesi
        }
        return out;
    }
    NodePtr draw(const E& e) const {
        guardStack();
        switch (e->op) {
        case Op::Num: case Op::Dec: {
            if (e->text[0] != '-') return token(e->text);
            return row({token("-"), token(e->text.substr(1))});
        }
        case Op::Var: {
            // k_1: indice in basso
            if (e->text.back() == '\'') {                   // y'
                std::string s;
                for (char c : e->text) s += c == '\'' ? std::string("\xE2\x80\xB2") : std::string(1, c);
                return token(s);
            }
            const std::size_t u = e->text.find('_');
            if (u == std::string::npos || u == 0 || u + 1 >= e->text.size()) return token(e->text);
            auto s = ast::make(Kind::Subscript);
            s->children = {row({token(e->text.substr(0, u))}), row({token(e->text.substr(u + 1))})};
            return s;
        }
        case Op::Const: return token(e->text == "inf" || e->text == "uinf" ? "\xE2\x88\x9E" : e->text);
        case Op::Add: {
            NodePtr out = row();
            for (std::size_t i = 0; i < e->args.size(); ++i) {
                NodePtr t = rowOf(wrap(e->args[i], 4));
                const bool minus = !t->children.empty() && t->children[0]->kind == Kind::Token && t->children[0]->text == "-";
                if (i && !minus) append(*out, token("+"));
                append(*out, t);
            }
            return out;
        }
        case Op::Mul: return times(e);
        case Op::Pow: {
            if (partsOf(e).bottom.size() == 1) return times(e);
            auto p = ast::make(Kind::Power);
            const E& b = e->args[0];
            const bool tall = b->op == Op::Fn;             // (sin x)^2 e non sin x^2
            p->children = {rowOf(tall && b->text != "abs" ? group(draw(b)) : wrap(b, 6)), rowOf(draw(e->args[1]))};
            return p;
        }
        case Op::Fn: return call(e);
        case Op::Rel: {
            NodePtr out = row();
            append(*out, wrap(e->args[0], 3));
            append(*out, token(e->text));
            append(*out, wrap(e->args[1], 3));
            return out;
        }
        case Op::And: {
            // a<x and x<b si mostra a<x<b
            if (e->args.size() == 2 && e->args[0]->op == Op::Rel && e->args[1]->op == Op::Rel && same(e->args[0]->args[1], e->args[1]->args[0])) {
                NodePtr out = rowOf(draw(e->args[0]));
                out->children.push_back(token(e->args[1]->text));
                append(*out, wrap(e->args[1]->args[1], 3));
                return out;
            }
            return joined(e, " e ");
        }
        case Op::Or: return joined(e, " o ");
        case Op::List: {
            if (table(e)) {
                auto m = ast::make(Kind::Matrix, std::to_string(e->args[0]->args.size()));
                for (const E& r : e->args) for (const E& c : r->args) m->children.push_back(rowOf(draw(c)));
                return m;
            }
            NodePtr out = row({token("{")});
            for (std::size_t i = 0; i < e->args.size(); ++i) {
                if (i) append(*out, token(", "));
                append(*out, draw(e->args[i]));
            }
            append(*out, token("}"));
            return out;
        }
        }
        return row();
    }
};
} // namespace

ast::NodePtr tree(const E& e, const std::string& variable) { return Drawer::rowOf(Drawer{variable}.draw(e)); }

// ---------------------------------------------------------------- forma canonica
namespace {
struct Tidier {
    TidyOptions o;

    static bool special(const std::vector<E>& v) {
        for (const E& a : v) if (isInfinite(a) || isConst(a, "undef") || a->op == Op::Dec) return true;
        return false;
    }
    // sqrt(n) con n intero positivo: il quadrato piu' grande fuori.
    static void square(std::int64_t n, std::int64_t& outside, std::int64_t& inside) {
        outside = 1; inside = n;
        for (std::int64_t p = 2; p <= 2000 && p * p <= inside; ++p)
            while (inside % (p * p) == 0) { inside /= p * p; outside *= p; }
        const auto r = static_cast<std::int64_t>(std::llround(std::sqrt(static_cast<double>(inside))));
        if (r > 1 && r < 3000000000LL && r * r == inside) { outside *= r; inside = 1; }
    }
    static bool sqrtNumber(const E& e, std::int64_t& n) {
        return isFn(e, "sqrt") && e->args[0]->op == Op::Num && parseInt(e->args[0]->text, n) && n > 0;
    }
    // Ordine dei fattori: numeri, radici, costanti, variabili, somme, funzioni, esponenziali.
    static int rank(const E& e) {
        const E& b = e->op == Op::Pow ? e->args[0] : e;
        std::int64_t n;
        if (b->op == Op::Num) return 0;
        if (sqrtNumber(b, n)) return 1;
        if (isConst(b, "e")) return e->op == Op::Pow ? 7 : 2;
        if (b->op == Op::Const) return 2;
        if (b->op == Op::Var) return 3;
        if (b->op == Op::Add) return 5;
        if (isFn(b, "sqrt") || isFn(b, "root")) return 5;
        return 6;
    }
    static bool before(const std::string& a, const std::string& b) {
        const auto lower = [](std::string s) { for (char& c : s) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c))); return s; };
        const std::string x = lower(a), y = lower(b);
        return x != y ? x < y : a > b;
    }
    E product(const std::vector<E>& input) const {
        guardStack();
        std::vector<E> flat;
        for (const E& a : input) {
            if (a->op == Op::Mul) flat.insert(flat.end(), a->args.begin(), a->args.end());
            else flat.push_back(a);
        }
        if (special(flat)) return mul(flat);
        Rat c{1, 1};
        std::int64_t radicand = 1;
        int imaginary = 0;
        struct Factor { E base; std::string key; Rat exponent; E symbolic; };
        std::vector<Factor> factors;
        for (const E& f : flat) {
            Rat r;
            if (ratOf(f, r)) {
                Rat t;
                if (multiply(c, r, t)) { c = t; continue; }
                factors.push_back({f, text(f), Rat{1, 1}, nullptr});
                continue;
            }
            std::int64_t n;
            if (sqrtNumber(f, n)) {
                std::int64_t t, out, in;
                if (mulOk(radicand, n, t)) { square(t, out, in); Rat q; if (multiply(c, Rat{out, 1}, q)) { c = q; radicand = in; continue; } }
            }
            if (isConst(f, "i")) { ++imaginary; continue; }
            E base = f, exponent = num(1);
            if (f->op == Op::Pow) { base = f->args[0]; exponent = f->args[1]; }
            if (sqrtNumber(base, n) && isNum(exponent, -1)) {      // 1/√n = √n/n
                std::int64_t t, out, in;
                Rat q;
                if (mulOk(radicand, n, t)) { square(t, out, in); if (multiply(c, Rat{out, 1}, q) && multiply(q, Rat{1, n}, q)) { c = q; radicand = in; continue; } }
            }
            if (isConst(base, "i") && exponent->op == Op::Num) {
                std::int64_t k;
                if (parseInt(exponent->text, k)) { imaginary += static_cast<int>(((k % 4) + 4) % 4); continue; }
            }
            const std::string key = text(base);
            Rat x;
            const bool numeric = ratOf(exponent, x);
            bool merged = false;
            for (Factor& g : factors) {
                if (g.key != key) continue;
                if (isConst(base, "e")) {                          // e^a e^b = e^(a+b)
                    const E a = g.symbolic ? g.symbolic : ratE(g.exponent);
                    g.symbolic = sum({a, exponent});
                    Rat k;
                    if (ratOf(g.symbolic, k)) { g.exponent = k; g.symbolic = nullptr; }
                    merged = true;
                } else if (numeric && !g.symbolic) {
                    // Esponenti interi, o tutti e due frazioni della stessa base
                    Rat t;
                    if ((x.d == 1 && g.exponent.d == 1) || (x.d > 1 && g.exponent.d > 1)) if (plus(g.exponent, x, t)) { g.exponent = t; merged = true; }
                }
                if (merged) break;
            }
            if (!merged) factors.push_back({base, key, numeric ? x : Rat{1, 1}, numeric ? nullptr : exponent});
        }
        imaginary %= 4;
        if (imaginary >= 2) c.n = -c.n;
        if (c.zero()) return num(0);
        std::vector<E> out;
        if (radicand != 1) out.push_back(fn("sqrt", {num(radicand)}));
        if (imaginary % 2) out.push_back(constant("i"));
        for (const Factor& f : factors) {
            if (f.symbolic) {
                std::int64_t b;
                E x = f.symbolic;
                if (f.base->op == Op::Num && parseInt(f.base->text, b) && (b > 1 || b < -1))
                    while (c.d % b == 0) { c.d /= b; if (c.d < 0) { c.d = -c.d; c.n = -c.n; } x = sum({x, num(-1)}); }
                out.push_back(apply(f.base, x));
                continue;
            }
            if (f.exponent.zero()) continue;
            if (f.exponent.one()) { out.push_back(f.base); continue; }
            const E p = raise(f.base, f.exponent);
            if (p->op == Op::Mul) out.insert(out.end(), p->args.begin(), p->args.end());
            else out.push_back(p);
        }
        // una potenza puo' aver dato altri numeri
        std::vector<E> rest;
        for (const E& f : out) {
            Rat r, t;
            if (ratOf(f, r) && multiply(c, r, t)) c = t;
            else rest.push_back(f);
        }
        if (c.zero()) return num(0);
        std::stable_sort(rest.begin(), rest.end(), [](const E& a, const E& b) {
            const int x = rank(a), y = rank(b);
            if (x != y) return x < y;
            // variabili in ordine alfabetico, senza distinguere prima le maiuscole
            return x == 3 && before((a->op == Op::Pow ? a->args[0] : a)->text, (b->op == Op::Pow ? b->args[0] : b)->text);
        });
        // 2(x/2+1/4) = (2x+1)/2: i denominatori di una somma escono dal prodotto
        for (E& f : rest) {
            if (f->op != Op::Add || (c.one() && rest.size() == 1)) continue;
            std::int64_t l = 1, g = 0;
            bool fits = true;
            for (const E& t : f->args) {
                Rat k; E r;
                split(t, k, r);
                fits = fits && mulOk(l / std::gcd(l, k.d), k.d, l);
                g = std::gcd(g, k.n);
            }
            Rat t;
            if (!fits || l == 1 || g == 0 || !multiply(c, Rat{g, l}, t)) continue;
            Rat scale;
            if (!make(l, g, scale)) continue;
            std::vector<E> terms;
            for (const E& x : f->args) { Rat k; E r; split(x, k, r); fits = fits && multiply(k, scale, k); terms.push_back(scaled(k, r)); }
            if (!fits) continue;
            c = t;
            f = add(std::move(terms));
        }
        // -(x-2) = 2-x: il segno entra in una somma che ha gia' un termine negativo
        if (c.n < 0)
            for (E& f : rest)
                if (f->op == Op::Add && std::any_of(f->args.begin(), f->args.end(), [](const E& t) { return negative(t); })) {
                    std::vector<E> flipped;
                    for (const E& t : f->args) { Rat k; E r; split(t, k, r); flipped.push_back(scaled(Rat{-k.n, k.d}, r)); }
                    f = arrange(std::move(flipped));
                    c.n = -c.n;
                    break;
                }
        return scaled(c, rest.empty() ? nullptr : rest.size() == 1 ? rest[0] : mul(rest));
    }
    static bool sameSign(const E& t) { return !negative(t); }
    // Grado di un termine: somma degli esponenti interi delle variabili.
    static double degree(const E& e) {
        if (e->op == Op::Var) return 1;
        if (e->op == Op::Pow) {
            Rat r;
            if (e->args[0]->op == Op::Var && ratOf(e->args[1], r)) return static_cast<double>(r.n) / static_cast<double>(r.d);
            if (e->args[0]->op == Op::Var) return 1;
            return 0;
        }
        if (e->op == Op::Mul) { double d = 0; for (const E& a : e->args) d += degree(a); return d; }
        return 0;
    }
    static bool plainNumber(const E& e) { Rat r; return ratOf(e, r); }
    static bool polynomialTerm(const E& e) {
        if (e->op == Op::Mul) return std::all_of(e->args.begin(), e->args.end(), [](const E& a) { return polynomialTerm(a); });
        if (e->op == Op::Pow) return e->args[0]->op == Op::Var || e->args[0]->op == Op::Num;
        return e->op == Op::Var || e->op == Op::Num || e->op == Op::Const || isFn(e, "sqrt");
    }
    // Se il primo termine e' negativo e un altro no, si comincia da quello.
    static E arrange(std::vector<E> terms) {
        if (terms.size() > 1 && negative(terms[0])) {
            const auto it = std::find_if(terms.begin(), terms.end(), sameSign);
            if (it != terms.end() && terms.size() <= 3) std::rotate(terms.begin(), it, it + 1);
        }
        return add(std::move(terms));
    }
    E sum(const std::vector<E>& input) const {
        std::vector<E> flat;
        for (const E& a : input) {
            if (a->op == Op::Add) flat.insert(flat.end(), a->args.begin(), a->args.end());
            else flat.push_back(a);
        }
        if (special(flat)) return add(flat);
        struct Term { Rat c; E rest; std::string key; };
        std::vector<Term> terms;
        for (const E& t : flat) {
            Term n;
            split(t, n.c, n.rest);
            if (n.rest) n.key = text(n.rest);
            bool merged = false;
            for (Term& m : terms) {
                if (m.key != n.key || !m.rest != !n.rest) continue;
                Rat s;
                if (plus(m.c, n.c, s)) { m.c = s; merged = true; }
                break;
            }
            if (!merged) terms.push_back(std::move(n));
        }
        std::vector<E> out;
        for (const Term& t : terms) if (!t.c.zero()) out.push_back(scaled(t.c, t.rest));
        if (out.empty()) return num(0);
        if (o.sortTerms) {
            // Per grado, solo se e' un polinomio (le radici e i numeri in fondo); altrimenti
            // resta l'ordine dato, con i numeri puri in fondo.
            const bool poly = std::all_of(out.begin(), out.end(), polynomialTerm);
            std::stable_sort(out.begin(), out.end(), [poly](const E& a, const E& b) {
                if (poly) {
                    const double x = degree(a), y = degree(b);
                    if (x != y) return x > y;
                }
                return !plainNumber(a) && plainNumber(b);
            });
            const auto logarithm = [](const E& t) { Rat k; E r; split(t, k, r); return r && isFn(r, "ln") ? r : nullptr; };
            if (std::all_of(out.begin(), out.end(), [&](const E& t) { return logarithm(t) != nullptr; }))
                std::stable_sort(out.begin(), out.end(), [&](const E& a, const E& b) { return text(logarithm(a)) < text(logarithm(b)); });
            return arrange(std::move(out));
        }
        return add(std::move(out));
    }
    static bool perfectRoot(std::int64_t v, std::int64_t k, std::int64_t& root) {
        root = std::llround(std::pow(static_cast<double>(v), 1.0 / static_cast<double>(k)));
        std::int64_t p = 1;
        for (std::int64_t i = 0; i < k; ++i) if (!mulOk(p, root, p)) return false;
        return p == v;
    }
    // base^r con r razionale
    E raise(const E& base, const Rat& r) const {
        if (r.zero()) return num(1);
        if (r.one()) return base;
        if (r.d == 2 && r.n == 1) return function("sqrt", {base});
        Rat b;
        if (r.d > 1 && r.d <= 60 && ratOf(base, b) && (b.n > 0 || (b.n < 0 && r.d % 2))) {
            std::int64_t n, d;                         // 8^(1/3) = 2, (−8)^(1/3) = −2
            if (perfectRoot(b.n < 0 ? -b.n : b.n, r.d, n) && perfectRoot(b.d, r.d, d)) return raise(ratE(Rat{b.n < 0 ? -n : n, d}), Rat{r.n, 1});
        }
        if (r.d == 1 && ratOf(base, b)) {
            if (b.zero()) return r.n > 0 ? num(0) : power(base, ratE(r));
            const std::int64_t k = r.n < 0 ? -r.n : r.n;
            if (k <= 64 && (o.foldPowers || r.n == -1)) {
                Rat p{1, 1};
                bool ok = true;
                for (std::int64_t i = 0; ok && i < k; ++i) ok = multiply(p, b, p);
                if (ok) { if (r.n < 0) ok = make(p.d, p.n, p); if (ok) return ratE(p); }
            }
            return power(base, ratE(r));
        }
        if (r.d == 1 && isFn(base, "sqrt")) {
            const std::int64_t half = r.n / 2;
            const E whole = raise(base->args[0], Rat{half, 1});
            if (r.n % 2 == 0) return whole;
            if (half == 0) return power(base, ratE(r));
            return product({whole, r.n > 0 ? base : power(base, num(-1))});
        }
        if (r.d == 1 && base->op == Op::Mul) {
            std::vector<E> v;
            for (const E& a : base->args) v.push_back(apply(a, ratE(r)));
            return product(v);
        }
        return power(base, ratE(r));
    }
    E apply(const E& base, const E& exponent) const {
        Rat r;
        if (isConst(base, "undef") || isConst(exponent, "undef")) return constant("undef");
        if (isInfinite(base) || isInfinite(exponent)) return power(base, exponent);
        if (base->op == Op::Pow) {
            // (a^m)^n = a^(mn) con n intero
            std::int64_t n, d;
            if (rational(exponent, n, d) && d == 1) return apply(base->args[0], product({base->args[1], exponent}));
        }
        if (ratOf(exponent, r)) {
            if (isConst(base, "i") && r.d == 1) return product({power(base, exponent)});
            return raise(base, r);
        }
        if (isNum(base, 1)) return base;
        return power(base, exponent);
    }
    E function(const std::string& f, const std::vector<E>& a) const {
        guardStack();
        if (a.size() == 1) {
            Rat r;
            if (f == "sqrt" && ratOf(a[0], r) && r.n >= 0) {
                if (r.zero()) return num(0);
                std::int64_t nd, out, in;
                if (mulOk(r.n, r.d, nd)) {                         // √(n/d) = √(nd)/d
                    square(nd, out, in);
                    Rat c;
                    if (make(out, r.d, c)) return scaled(c, in == 1 ? nullptr : fn("sqrt", {num(in)}));
                }
            }
            if (f == "abs" && ratOf(a[0], r)) return ratE(Rat{r.n < 0 ? -r.n : r.n, r.d});
            if (f == "abs") {
                Rat c;
                E rest;
                split(a[0], c, rest);
                if (c.n < 0 && rest) return function("abs", {scaled(Rat{-c.n, c.d}, rest)});
                if (isFn(a[0], "abs")) return a[0];
            }
            if (f == "ln" && isNum(a[0], 1)) return num(0);
            if (f == "ln" && ratOf(a[0], r) && r.n == 1 && r.d > 1) return scaled(Rat{-1, 1}, fn("ln", {num(r.d)}));
            if (f == "ln") {                                      // ln(c√n) = ln(c²n)/2
                Rat c, q;
                E rest;
                std::int64_t n;
                split(a[0], c, rest);
                if (rest && sqrtNumber(rest, n) && c.n > 0 && multiply(c, c, q) && multiply(q, Rat{n, 1}, q)) return product({ratE(Rat{1, 2}), function("ln", {ratE(q)})});
            }
            if (f == "ln" && isConst(a[0], "e")) return num(1);
            if (f == "ln" && a[0]->op == Op::Pow && isConst(a[0]->args[0], "e") && !contains(a[0], Op::Const, "i")) return a[0]->args[1];
        }
        std::int64_t k;
        if (f == "root" && a.size() == 2 && a[0]->op == Op::Num && parseInt(a[0]->text, k) && k > 1) {
            Rat b;
            if (ratOf(a[1], b)) { const E v = raise(a[1], Rat{1, k}); Rat q; if (ratOf(v, q)) return v; }
        }
        if (f == "piecewise") {                                   // 0>x -> x<0
            std::vector<E> v = a;
            for (std::size_t i = 0; i + 1 < v.size(); i += 2) {
                const E& c = v[i];
                if (c->op != Op::Rel || contains(c->args[0], Op::Var) || !contains(c->args[1], Op::Var)) continue;
                const std::string& r = c->text;
                v[i] = rel(r == "<" ? ">" : r == ">" ? "<" : r == "\xE2\x89\xA4" ? "\xE2\x89\xA5" : r == "\xE2\x89\xA5" ? "\xE2\x89\xA4" : r, c->args[1], c->args[0]);
            }
            return fn(f, v);
        }
        return fn(f, a);
    }
    E run(const E& e) const {
        guardStack();
        if (e->args.empty()) return e;
        std::vector<E> a;
        a.reserve(e->args.size());
        for (const E& x : e->args) a.push_back(run(x));
        switch (e->op) {
        case Op::Add: return sum(a);
        case Op::Mul: return product(a);
        case Op::Pow: return apply(a[0], a[1]);
        case Op::Fn: return function(e->text, a);
        default: return std::make_shared<Expr>(e->op, e->text, std::move(a));
        }
    }
};
} // namespace

E tidy(const E& e, const TidyOptions& options) { return Tidier{options}.run(e); }

} // namespace fx::cas
