// CAS, STEPS: scomposizioni con il nome del metodo (v1.34.0; vedi cas_steps.hpp).
//
// Polinomi esatti a coefficienti razionali in quante lettere si vuole; ogni riga si controlla
// rifacendo il prodotto. Quando fermarsi lo dice la scomposizione del CAS (fattori irriducibili
// sui razionali), non un metodo che non trova niente.
#include "cas_steps.hpp"
#include <algorithm>
#include <map>
#include <numeric>

namespace fx::cas {
namespace {
// A 64 bit con il controllo dell'overflow: __int128 non c'e' sull'ARM a 32 bit.
std::int64_t times(std::int64_t a, std::int64_t b) {
    std::int64_t r = 0;
    if (__builtin_mul_overflow(a, b, &r) || r == INT64_MIN) throw NoSteps{};
    return r;
}
std::int64_t sum(std::int64_t a, std::int64_t b) {
    std::int64_t r = 0;
    if (__builtin_add_overflow(a, b, &r) || r == INT64_MIN) throw NoSteps{};
    return r;
}
struct Q {                                         // razionale a 64 bit: oltre, niente passaggi
    std::int64_t n{0}, d{1};
    static Q make(std::int64_t n, std::int64_t d) {
        if (d == 0) throw NoSteps{};
        if (d < 0) { n = -n; d = -d; }
        const std::int64_t g = std::gcd(n, d);
        return {n / g, d / g};
    }
    bool zero() const { return n == 0; }
    bool operator==(const Q&) const = default;
};
Q operator*(const Q& a, const Q& b) {                 // prima si semplifica in croce
    const std::int64_t g = std::max<std::int64_t>(1, std::gcd(a.n, b.d)), h = std::max<std::int64_t>(1, std::gcd(b.n, a.d));
    return Q::make(times(a.n / g, b.n / h), times(a.d / h, b.d / g));
}
Q operator/(const Q& a, const Q& b) {
    if (b.n == 0) throw NoSteps{};
    return a * Q::make(b.d, b.n);
}
Q operator+(const Q& a, const Q& b) {
    const std::int64_t g = std::gcd(a.d, b.d);
    return Q::make(sum(times(a.n, b.d / g), times(b.n, a.d / g)), times(a.d / g, b.d));
}
Q negated(const Q& a) { return {-a.n, a.d}; }
E numberOf(const Q& q) { return q.d == 1 ? num(q.n) : q.n == 1 ? inv(num(q.d)) : mul({num(q.n), inv(num(q.d))}); }

using Mono = std::vector<int>;                     // esponenti, nell'ordine delle lettere
struct Poly {
    std::map<Mono, Q, std::greater<Mono>> t;       // il primo termine e' quello di testa
    bool zero() const { return t.empty(); }
    std::size_t size() const { return t.size(); }
    void add(const Mono& k, const Q& c) {
        if (c.zero()) return;
        const auto it = t.find(k);
        if (it == t.end()) { t.emplace(k, c); return; }
        it->second = it->second + c;
        if (it->second.zero()) t.erase(it);
    }
    bool operator==(const Poly& o) const { return t == o.t; }
    bool constant() const { return t.empty() || (t.size() == 1 && std::all_of(t.begin()->first.begin(), t.begin()->first.end(), [](int e) { return e == 0; })); }
};
Mono plus(const Mono& a, const Mono& b) { Mono r = a; for (std::size_t i = 0; i < r.size(); ++i) r[i] += b[i]; return r; }
bool minus(const Mono& a, const Mono& b, Mono& r) { r = a; for (std::size_t i = 0; i < r.size(); ++i) if ((r[i] -= b[i]) < 0) return false; return true; }
Poly operator+(Poly a, const Poly& b) { for (const auto& [k, c] : b.t) a.add(k, c); return a; }
Poly scale(const Poly& a, const Q& q) { Poly r; for (const auto& [k, c] : a.t) r.t.emplace(k, c * q); return r; }
Poly operator-(const Poly& a, const Poly& b) { return a + scale(b, {-1, 1}); }
Poly operator*(const Poly& a, const Poly& b) {
    Poly r;
    if (a.size() * b.size() > 60000) throw NoSteps{};
    for (const auto& [k, c] : a.t) for (const auto& [j, d] : b.t) r.add(plus(k, j), c * d);
    return r;
}
Poly raised(const Poly& a, int n) { Poly r = a; if (n < 1 || n > 40) throw NoSteps{}; for (int i = 1; i < n; ++i) r = r * a; return r; }
bool divideExactly(Poly a, const Poly& b, Poly& q);
bool divide(const Poly& a, const Poly& b, Poly& q) {
    try { return divideExactly(a, b, q); } catch (const NoSteps&) { return false; }      // numeri troppo grandi: questo metodo non fa al caso
}
bool divideExactly(Poly a, const Poly& b, Poly& q) {
    q = Poly{};
    if (b.zero()) return false;
    const auto lead = *b.t.begin();
    int guard = 0;
    while (!a.zero()) {
        Mono k;
        if (++guard > 3000 || !minus(a.t.begin()->first, lead.first, k)) return false;
        const Q c = a.t.begin()->second / lead.second;
        q.add(k, c);
        Poly one;
        one.t.emplace(k, c);
        a = a - one * b;
    }
    return true;
}
bool rootOf(std::int64_t v, int n, std::int64_t& r) {
    const bool negative = v < 0;
    if (negative && n % 2 == 0) return false;
    const double x = std::pow(static_cast<double>(negative ? -v : v), 1.0 / n);
    r = std::llround(x);
    std::int64_t p = 1;
    for (int i = 0; i < n; ++i) if (__builtin_mul_overflow(p, r, &p)) return false;
    if (p != (negative ? -v : v)) return false;
    if (negative) r = -r;
    return true;
}
// A con Aⁿ = P, se c'e' (qualsiasi numero di termini).
bool polyRoot(const Poly& p, int n, Poly& a) {
    if (p.zero()) return false;
    Mono k = p.t.begin()->first;
    for (int& e : k) { if (e % n) return false; e /= n; }
    Q c;
    if (!rootOf(p.t.begin()->second.n, n, c.n) || !rootOf(p.t.begin()->second.d, n, c.d)) return false;
    a = Poly{};
    a.t.emplace(k, c);
    Poly lead;                                     // n·testaⁿ⁻¹
    lead = scale(n == 2 ? a : a * a, {n, 1});
    for (int i = 0; i < 8; ++i) {
        const Poly rest = p - raised(a, n);
        if (rest.zero()) return true;
        Mono j;
        if (!minus(rest.t.begin()->first, lead.t.begin()->first, j)) return false;
        if (!(j < a.t.rbegin()->first)) return false;
        a.add(j, rest.t.begin()->second / lead.t.begin()->second);
    }
    return false;
}

struct Ring {
    std::vector<std::string> names;
    Poly variable(std::size_t i) const { Poly p; Mono k(names.size(), 0); k[i] = 1; p.t.emplace(k, Q{1, 1}); return p; }
    Poly constant(const Q& q) const { Poly p; if (!q.zero()) p.t.emplace(Mono(names.size(), 0), q); return p; }
    Poly read(const E& e) const {
        std::int64_t n, d;
        if (rational(e, n, d)) return constant({n, d});
        switch (e->op) {
        case Op::Var: {
            const auto it = std::find(names.begin(), names.end(), e->text);
            if (it == names.end()) throw NoSteps{};
            return variable(static_cast<std::size_t>(it - names.begin()));
        }
        case Op::Add: { Poly r; for (const E& a : e->args) r = r + read(a); return r; }
        case Op::Mul: { Poly r = constant({1, 1}); for (const E& a : e->args) r = r * read(a); return r; }
        case Op::Pow:
            if (!rational(e->args[1], n, d) || d != 1 || n < 0 || n > 60) throw NoSteps{};
            return n == 0 ? constant({1, 1}) : raised(read(e->args[0]), static_cast<int>(n));
        default: throw NoSteps{};
        }
    }
    E mono(const Mono& k, const Q& c) const {
        std::vector<E> f;
        if (!(c == Q{1, 1})) f.push_back(numberOf(c));
        for (std::size_t i = 0; i < k.size(); ++i) if (k[i]) f.push_back(k[i] == 1 ? var(names[i]) : power(var(names[i]), num(k[i])));
        return f.empty() ? num(1) : tidy(mul(f));
    }
    E write(const Poly& p) const {
        std::vector<E> v;
        for (const auto& [k, c] : p.t) v.push_back(mono(k, c));
        return tidy(add(v));
    }
};

struct Item { Poly p; int power{1}; bool done{false}; };
struct Move {
    std::string rule;
    std::vector<E> middle;                         // forme intermedie del fattore, con lo stesso valore
    std::vector<Item> result;
    std::string note;
    E fact;                                        // P(1)=0
};

struct Factoring {
    Steps& s;
    Ring ring;
    std::vector<Item> items;
    std::vector<Poly> prime;                       // fattori irriducibili dati dal CAS, normalizzati

    // contenuto numerico e segno: P = c · primitivo con coefficienti interi primi tra loro e testa positiva
    static Q content(const Poly& p) {
        std::int64_t g = 0, l = 1;
        for (const auto& [k, c] : p.t) { g = std::gcd(g, c.n); l = times(l / std::gcd(l, c.d), c.d); }
        Q q = Q::make(g, l);
        // il segno di testa e' quello del termine che si scrive per primo
        return q;
    }
    bool leadNegative(const Poly& p) const { if (p.size() >= 3 && p.t.begin()->second.n < 0) return true; const E e = ring.write(p); const E first = e->op == Op::Add ? e->args[0] : e; std::int64_t n, d; for (const E& f : first->op == Op::Mul ? first->args : std::vector<E>{first}) if (rational(f, n, d) && n < 0) return true; return false; }
    Poly normal(const Poly& p) const { Q c = content(p); if (p.t.begin()->second.n < 0) c = negated(c); return scale(p, Q{1, 1} / c); }
    bool irreducible(const Poly& p) const { if (p.constant()) return true; const Poly n = normal(p); return std::any_of(prime.begin(), prime.end(), [&](const Poly& q) { return q == n; }); }
    Mono common(const Poly& p) const { Mono k = p.t.begin()->first; for (const auto& [j, c] : p.t) for (std::size_t i = 0; i < k.size(); ++i) k[i] = std::min(k[i], j[i]); return k; }
    Poly monomial(const Mono& k, const Q& c) const { Poly p; p.t.emplace(k, c); return p; }

    static E square(const E& a, int n) { return power(a, num(n)); }
    E W(const Poly& p) const { return ring.write(p); }

    // ---- i metodi, dal piu' semplice
    bool gather(const Poly& p, Move& o) const {
        const Mono k = common(p);
        Q c = content(p);
        if (leadNegative(p)) c = negated(c);
        const bool letters = std::any_of(k.begin(), k.end(), [](int e) { return e > 0; });
        if (!letters && c == Q{1, 1}) return false;
        const Poly f = monomial(k, c);
        Poly q;
        if (p.size() < 2 || !divide(p, f, q)) return false;
        o.rule = !letters && c == Q{-1, 1} ? "Raccoglimento del segno meno" : "Raccoglimento a fattore comune: " + human(W(f));
        // il numero, poi ogni lettera
        if (!(c == Q{1, 1})) o.result.push_back({ring.constant(c), 1, true});
        for (std::size_t i = 0; i < k.size(); ++i) if (k[i]) o.result.push_back({ring.variable(i), k[i], true});
        o.result.push_back({q});
        return true;
    }
    bool squares(const Poly& p, Move& o) const {                    // A²−B², anche con A o B di piu' termini
        const auto accept = [&](const Poly& a, const Poly& b, bool grouped) {
            o.rule = grouped ? "Si raggruppa un quadrato, poi differenza di quadrati: A\xC2\xB2-B\xC2\xB2=(A-B)(A+B)" : "Differenza di quadrati: A\xC2\xB2-B\xC2\xB2=(A-B)(A+B)";
            o.middle.push_back(sub(square(W(a), 2), square(W(b), 2)));
            o.note = "A=" + human(W(a)) + ", B=" + human(W(b));
            o.result = {{a - b}, {a + b}};
        };
        Poly a, b;
        if (p.size() == 2) {
            const auto x = *p.t.begin(), y = *std::next(p.t.begin());
            const Poly one = monomial(x.first, x.second), two = monomial(y.first, y.second);
            if (polyRoot(one, 2, a) && polyRoot(scale(two, {-1, 1}), 2, b)) { accept(a, b, false); return true; }
            if (polyRoot(scale(one, {-1, 1}), 2, a) && polyRoot(two, 2, b)) { accept(b, a, false); return true; }
            return false;
        }
        if (p.size() < 4 || p.size() > 9) return false;
        std::vector<std::pair<Mono, Q>> t(p.t.begin(), p.t.end());
        for (unsigned mask = 1; mask + 1 < (1u << t.size()); ++mask) {
            Poly g, r;
            for (std::size_t i = 0; i < t.size(); ++i) (mask >> i & 1 ? g : r).t.emplace(t[i].first, t[i].second);
            if (g.size() < 3 || g.size() < r.size()) continue;
            if (polyRoot(g, 2, a) && polyRoot(scale(r, {-1, 1}), 2, b)) { accept(a, b, true); return true; }
            if (polyRoot(scale(g, {-1, 1}), 2, a) && polyRoot(r, 2, b)) { accept(b, a, true); return true; }
        }
        return false;
    }
    bool powers(const Poly& p, Move& o) const {                     // A³±B³ e potenze dispari
        if (p.size() != 2) return false;
        const auto x = *p.t.begin(), y = *std::next(p.t.begin());
        for (int n : {3, 5, 7}) {
            Poly a, b;
            if (n > 3 && ring.names.size() < 2) return false;       // x⁵−1: si vede meglio con Ruffini
            const auto root = [&](const std::pair<const Mono, Q>& t, Poly& r) {
                Mono k = t.first;
                for (int& e : k) { if (e % n) return false; e /= n; }
                Q c;
                if (!rootOf(t.second.n, n, c.n) || !rootOf(t.second.d, n, c.d)) return false;
                r = monomial(k, c);
                return true;
            };
            if (!root(x, a) || !root(y, b)) continue;
            // Aⁿ + B₀ⁿ con B₀ gia' con il suo segno
            const bool sum_ = b.t.begin()->second.n > 0;
            const Poly B = sum_ ? b : scale(b, {-1, 1});
            Poly q;
            if (!divide(p, a + b, q)) return false;
            if (n == 3) o.rule = sum_ ? "Somma di cubi: A\xC2\xB3+B\xC2\xB3=(A+B)(A\xC2\xB2-AB+B\xC2\xB2)" : "Differenza di cubi: A\xC2\xB3-B\xC2\xB3=(A-B)(A\xC2\xB2+AB+B\xC2\xB2)";
            else o.rule = std::string(sum_ ? "Somma" : "Differenza") + " di potenze con lo stesso esponente dispari";
            const E left = square(W(a), n), right = square(W(B), n);
            o.middle.push_back(sum_ ? add({left, right}) : sub(left, right));
            o.note = "A=" + human(W(a)) + ", B=" + human(W(B));
            o.result = {{a + b}, {q}};
            return true;
        }
        return false;
    }
    bool perfect(const Poly& p, Move& o) const {                    // quadrato o cubo di un polinomio
        Poly a;
        for (int n : {2, 3}) {
            if (p.size() < static_cast<std::size_t>(n == 2 ? 3 : 4) || !polyRoot(p, n, a) || a.size() < 2) continue;
            const char* what = a.size() == 2 ? "binomio" : a.size() == 3 ? "trinomio" : "polinomio";
            o.rule = std::string(n == 2 ? "Quadrato di " : "Cubo di ") + what;
            if (n == 2 && a.size() == 2) { o.rule += ": A\xC2\xB2\xC2\xB1" "2AB+B\xC2\xB2=(A\xC2\xB1" "B)\xC2\xB2"; }
            if (n == 3 && a.size() == 2) { o.rule += ": A\xC2\xB3+3A\xC2\xB2" "B+3AB\xC2\xB2+B\xC2\xB3=(A+B)\xC2\xB3"; }
            const auto lead = *a.t.begin();
            if (a.size() == 2) o.note = "A=" + human(ring.mono(lead.first, lead.second)) + ", B=" + human(ring.mono(a.t.rbegin()->first, a.t.rbegin()->second));
            o.result = {{a, n}};
            return true;
        }
        return false;
    }
    // a z² + b z + c con z una potenza di una lettera e a, b, c monomi nelle altre
    bool trinomial(const Poly& p, Move& o) const {
        if (p.size() != 3) return false;
        for (std::size_t v = 0; v < ring.names.size(); ++v) {
            std::vector<std::pair<Mono, Q>> t(p.t.begin(), p.t.end());
            std::sort(t.begin(), t.end(), [&](const auto& x, const auto& y) { return x.first[v] > y.first[v]; });
            const int k = t[1].first[v];
            if (k == 0 || t[0].first[v] != 2 * k || t[2].first[v] != 0) continue;
            const auto strip = [&](const std::pair<Mono, Q>& x) { Mono j = x.first; j[v] = 0; return monomial(j, x.second); };
            const Poly a = strip(t[0]), b = strip(t[1]), c = strip(t[2]);
            Mono zk(ring.names.size(), 0);
            zk[v] = k;
            const Poly z = monomial(zk, {1, 1});
            Poly root;
            const Poly disc = b * b - scale(a * c, {4, 1});
            if (disc.zero() || !polyRoot(disc, 2, root)) continue;
            // m + n = b, m n = a c
            const Poly m1 = scale(b + root, {1, 2}), n1 = scale(b - root, {1, 2});
            if (m1.size() != 1 || n1.size() != 1) continue;
            const std::string sum_ = human(W(b)), product_ = human(W(a * c)), pair = human(W(m1)) + " e " + human(W(n1));
            const Poly one = a * z + m1, two = a * z + n1;          // a·P = one·two
            const Poly first = normal(one), second = normal(two);
            Poly left;
            if (!divide(p, first * second, left)) continue;
            const std::string where = k > 1 ? " in " + human(W(z)) : "";
            if (a == ring.constant({1, 1})) o.rule = "Trinomio speciale" + where + ": due termini con somma " + sum_ + " e prodotto " + product_;
            else {
                o.rule = "Trinomio di secondo grado" + where + ": si divide il termine di mezzo";
                o.middle.push_back(add({W(a * z * z), W(m1 * z), W(n1 * z), W(c)}));
                Poly g1, g2;                       // e si raccoglie a due a due
                if (divide(a * z * z + m1 * z, first, g1) && divide(n1 * z + c, first, g2)) o.middle.push_back(add({grouped(g1, W(first)), grouped(g2, W(first))}));
            }
            o.note = pair + ": somma " + sum_ + ", prodotto " + product_;
            if (!(left == ring.constant({1, 1}))) o.result.push_back({left, 1, left.constant()});
            o.result.push_back({first});
            o.result.push_back({second});
            return true;
        }
        return false;
    }
    bool complete(const Poly& p, Move& o) const {                   // x⁴+4 = (x²+2)²−(2x)²
        if (p.size() != 2 && p.size() != 3) return false;
        const auto lead = *p.t.begin(), last = *p.t.rbegin();
        Poly a, b;
        if (!polyRoot(monomial(lead.first, lead.second), 2, a) || !polyRoot(monomial(last.first, last.second), 2, b)) return false;
        for (int sign : {1, -1}) {
            const Poly whole = a + scale(b, {sign, 1}), rest = whole * whole - p;
            Poly c;
            if (rest.zero() || rest.size() != 1 || !polyRoot(rest, 2, c)) continue;
            o.rule = "Completamento del quadrato: si aggiunge e si toglie " + human(W(rest));
            { std::vector<E> v = termsOf(W(p)); v.push_back(W(rest)); v.push_back(neg(W(rest))); o.middle.push_back(add(v)); }
            o.middle.push_back(sub(square(W(whole), 2), square(W(c), 2)));
            o.result = {{whole - c}, {whole + c}};
            o.note = "poi differenza di quadrati";
            return true;
        }
        return false;
    }
    // f·(…): 1 e −1 non si scrivono
    E grouped(const Poly& f, const E& bracket) const {
        if (f == ring.constant({1, 1})) return bracket;
        if (f == ring.constant({-1, 1})) return mul({num(-1), bracket});
        std::vector<E> v = f.size() == 1 ? factorsOf(W(f)) : std::vector<E>{W(f)};
        v.push_back(bracket);
        return mul(v);
    }
    bool grouping(const Poly& p, Move& o) const {                   // raccoglimento parziale
        if (p.size() < 4 || p.size() > 9) return false;
        std::vector<std::pair<Mono, Q>> t(p.t.begin(), p.t.end());
        const std::size_t n = t.size();
        for (std::size_t want = 2; want <= n / 2; ++want)
            for (unsigned mask = 1; mask < (1u << n); ++mask) {
                if (static_cast<std::size_t>(__builtin_popcount(mask)) != want) continue;
                Poly g, r;
                for (std::size_t i = 0; i < n; ++i) (mask >> i & 1 ? g : r).t.emplace(t[i].first, t[i].second);
                Q c = content(g);
                if (g.t.begin()->second.n < 0) c = negated(c);
                const Poly outside = monomial(common(g), c);
                Poly inside, q;
                if (!divide(g, outside, inside) || !divide(r, inside, q)) continue;
                o.rule = "Raccoglimento parziale, poi totale di " + human(add({W(inside)}));
                const E bracket = W(inside);
                o.middle.push_back(add({grouped(q, bracket), grouped(outside, bracket)}));
                o.result = {{inside}, {q + outside}};
                return true;
            }
        return false;
    }
    bool ruffini(const Poly& p, Move& o) const {
        // le radici le danno i fattori di primo grado del CAS: qui si provano, e P(r)=0 si mostra
        struct Try { Poly f; std::size_t v; E root; double size; };
        std::vector<Try> tries;
        for (const Poly& f : prime)
            for (std::size_t v = 0; v < ring.names.size(); ++v) {
                Mono one(ring.names.size(), 0);
                one[v] = 1;
                const auto it = f.t.find(one);
                if (it == f.t.end() || std::any_of(f.t.begin(), f.t.end(), [&](const auto& t) { return t.first[v] > 0 && t.first != one; })) continue;
                Poly rest = f;
                rest.t.erase(one);
                const Poly r = scale(rest, Q{-1, 1} / it->second);
                Poly q;
                if (!divide(p, f, q)) continue;
                double size = 0;
                for (const auto& [k, c] : r.t) size += std::abs(static_cast<double>(c.n)) + 10.0 * static_cast<double>(c.d);
                tries.push_back({f, v, W(r), size + (r.t.empty() || r.t.begin()->second.n > 0 ? 0 : 0.5)});
                break;
            }
        if (tries.empty()) return false;
        const Try& best = *std::min_element(tries.begin(), tries.end(), [](const Try& a, const Try& b) { return a.size < b.size; });
        Poly q;
        (void)divide(p, best.f, q);
        const std::string& x = ring.names[best.v];
        o.rule = "Ruffini: " + x + "=" + human(best.root) + " annulla il polinomio, si divide per " + human(W(best.f));
        o.fact = rel("=", substitute(W(p), x, best.root), num(0));
        o.result = {{best.f}, {q}};
        return true;
    }
    bool undetermined(const Poly& p, Move& o) const {
        for (const Poly& f : prime) {
            Poly q;
            if (!divide(p, f, q) || q.constant()) continue;
            o.rule = "Due fattori con i coefficienti indeterminati";
            o.note = "si cercano i coefficienti che, svolto il prodotto, ridanno il polinomio";
            o.result = {{f}, {q}};
            return true;
        }
        return false;
    }

    // ---- la riga: tutti i fattori, con `with` al posto del fattore k
    E line(std::size_t k = SIZE_MAX, const E& with = nullptr) const {
        std::vector<E> v;
        for (std::size_t i = 0; i < items.size(); ++i) {
            const Item& it = items[i];
            if (it.p == ring.constant({1, 1}) && i != k) continue;
            const E base = i == k ? with : W(it.p);
            if (it.power == 1) { if (i != k && it.p.size() == 1) { for (const E& f : factorsOf(base)) v.push_back(f); } else v.push_back(base); }
            else v.push_back(power(base, num(it.power)));
        }
        // un numero solo davanti, il segno compreso
        std::vector<E> numbers, rest;
        for (const E& e : v) { std::int64_t n, d; (rational(e, n, d) ? numbers : rest).push_back(e); }
        if (!numbers.empty()) {
            const E n = tidy(mul(numbers));
            if (!isNum(n, 1) || rest.empty()) { const auto f = factorsOf(n); rest.insert(rest.begin(), f.begin(), f.end()); }
        }
        return mul(rest);
    }
    void merge() {
        for (std::size_t i = 0; i < items.size(); ++i) {
            // due fattori uguali o opposti diventano una potenza
            for (std::size_t j = i + 1; j < items.size();) {
                if (!items[i].p.constant() && items[i].p == items[j].p) { items[i].power += items[j].power; items.erase(items.begin() + static_cast<std::ptrdiff_t>(j)); if (items[i].power == 0) { items.erase(items.begin() + static_cast<std::ptrdiff_t>(i)); --i; break; } continue; }
                ++j;
            }
        }
    }
    void apply(std::size_t k, const Move& o) {
        const int power_ = items[k].power;
        if (o.fact) s.fact("Radice", o.fact);
        for (std::size_t i = 0; i < o.middle.size(); ++i) s.equal(o.rule, line(k, o.middle[i]), i == 0 ? o.note : "");
        std::vector<Item> next;
        for (Item r : o.result) {
            r.power *= power_;
            r.done = r.done || r.p.constant() || (r.p.size() == 1) || irreducible(r.p);
            next.push_back(std::move(r));
        }
        items.erase(items.begin() + static_cast<std::ptrdiff_t>(k));
        items.insert(items.begin() + static_cast<std::ptrdiff_t>(k), next.begin(), next.end());
        s.equal(o.middle.empty() ? o.rule : "Si scrive il prodotto", line(), o.middle.empty() ? o.note : "");
        const std::size_t before = items.size();
        const bool below = std::any_of(items.begin(), items.end(), [](const Item& i) { return i.power < 0; });
        merge();
        if (items.size() != before) s.equal(below ? "Si semplificano i fattori comuni" : "Fattori uguali: una potenza", line());
    }
    void run() {
        for (int guard = 0; guard < 24; ++guard) {
            std::size_t k = 0;
            while (k < items.size() && items[k].done) ++k;
            if (k == items.size()) return;
            const Poly p = items[k].p;
            Move o;
            if (gather(p, o)) { apply(k, o); continue; }
            if (irreducible(p)) { items[k].done = true; continue; }
            // esponente 1: i metodi; per una potenza valgono sulla base
            using Method = bool (Factoring::*)(const Poly&, Move&) const;
            bool found = false;
            for (const Method f : {&Factoring::squares, &Factoring::powers, &Factoring::perfect, &Factoring::trinomial, &Factoring::grouping, &Factoring::complete, &Factoring::ruffini, &Factoring::undetermined}) {
                o = {};
                try { found = (this->*f)(p, o); } catch (const NoSteps&) { found = false; }
                if (found) break;
            }
            if (!found) throw NoSteps{};
            apply(k, o);
            continue;
        }
        throw NoSteps{};
    }
};

void integerSteps(Steps& s, const E& e, const E& result) {
    std::int64_t n, d;
    if (!rational(e, n, d) || d != 1 || n == 0) throw NoSteps{};
    const bool minus_ = n < 0;
    if (minus_) n = -n;
    std::vector<std::int64_t> primes;
    for (std::int64_t p = 2; p * p <= n && p < 2000000; p += p == 2 ? 1 : 2) {
        while (n % p == 0) {
            n /= p;
            std::vector<E> v;
            if (minus_) v.push_back(num(-1));
            for (std::int64_t q : primes) v.push_back(num(q));
            v.push_back(num(p));
            if (n > 1) v.push_back(num(n));
            primes.push_back(p);
            if (v.size() > 1 && primes.size() <= 24) s.equal("Si divide per " + std::to_string(p), mul(v));
        }
    }
    for (const Step& q : s.out) if (q.link == Link::Equal && !s.m.verified(e, q.line)) throw NoSteps{};
    if (primes.empty()) { s.equal("Numero primo: non si scompone", result); return; }
    s.equal("Potenze dei fattori primi", result);
}
} // namespace

void Steps::factor(const E& e, const E& result) {
    start(e);
    std::int64_t n, d;
    const E t = tidy(e);
    if (rational(t, n, d)) { integerSteps(*this, t, result); return; }
    Factoring f{*this, {}, {}, {}};
    collectVars(e, f.ring.names);
    std::sort(f.ring.names.begin(), f.ring.names.end());
    // x e y prima delle altre lettere
    std::stable_sort(f.ring.names.begin(), f.ring.names.end(), [](const std::string& a, const std::string& b) { return (a == "x") > (b == "x") || ((a == "x") == (b == "x") && (a == "y") > (b == "y")); });
    E top, bottom;
    fraction(t, top, bottom);
    Poly P, D;
    try { P = f.ring.read(top); D = f.ring.read(bottom); }
    catch (const NoSteps&) {
        const E one = m.ask(G::Normal, {t});
        if (!one) throw NoSteps{};
        fraction(tidy(one), top, bottom);
        P = f.ring.read(top); D = f.ring.read(bottom);
        equal("Un solo denominatore", tidy(one));
    }
    // i fattori irriducibili: del numeratore e del denominatore, prima di semplificare
    for (const Poly& w : {P, D}) {
        if (w.constant()) continue;
        const E g = D.constant() ? result : m.ask(G::Factor, {f.W(w)});
        if (!g || !Machine::readable(g)) throw NoSteps{};
        for (const E& p : factorsOf(tidy(g))) {
            std::int64_t a, b;
            if (rational(p, a, b)) continue;
            f.prime.push_back(f.normal(f.ring.read(p->op == Op::Pow ? p->args[0] : p)));
        }
    }
    if (D.constant()) {
        f.items.push_back({scale(P, Q{1, 1} / D.t.begin()->second)});
        // un prodotto gia' scritto si svolge, se non e' gia' una somma
        if (sortedKey(tidy(e)) != sortedKey(f.W(f.items[0].p))) equal("Si svolgono i calcoli", f.W(f.items[0].p));
    } else {
        f.items.push_back({P});
        f.items.push_back({D, -1});
        equal("Numeratore e denominatore si scompongono a parte", f.line());
    }
    f.run();
    // ogni riga, rifatto il prodotto, e' il polinomio di partenza (una frazione: stessi valori)
    if (D.constant()) {
        const Poly whole = f.ring.read(t);
        for (const Step& s : out) if ((s.link == Link::Start || s.link == Link::Equal) && !(f.ring.read(s.line) == whole)) throw NoSteps{};
        if (!(f.ring.read(result) == whole)) throw NoSteps{};
    } else for (const Step& s : out) if ((s.link == Link::Start || s.link == Link::Equal) && !m.verified(e, s.line, true)) throw NoSteps{};
    checkFacts();
    // l'ultima riga e' il risultato del CAS: stessi fattori, magari in un altro ordine
    if (out.size() == 1) {
        // non si scompone: lo si dice, e per il secondo grado perche'
        if (f.items.size() == 1 && f.ring.names.size() == 1) {
            const E c = m.ask(G::Coefficients, {t, var(f.ring.names[0])});
            if (c && c->op == Op::List && c->args.size() == 3) {
                const E raw = sub(power(c->args[1], num(2)), mul({num(4), c->args[0], c->args[2]}));
                fact("Discriminante: \xCE\x94=b\xC2\xB2-4ac", rel("=", raw, m.simplest(raw)), "non \xC3\xA8 il quadrato di un numero razionale");
                checkFacts();
            }
        }
        out.push_back({Link::Equal, "Non si scompone sui razionali", result, nullptr, {}});
        return;
    }
    if (same(out.back().line, result)) return;
    if (sortedKey(tidy(out.back().line)) == sortedKey(tidy(result))) { if (out.back().link == Link::Equal && out.size() > 1) out.back().line = result; else equal("Risultato", result); }
    else equal("Si riordinano i fattori", result);
}

} // namespace fx::cas
