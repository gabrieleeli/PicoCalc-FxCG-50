// CAS: collegamenti con le altre modalita' (v1.34.0, CA-61...CA-65; dichiarazioni in cas.hpp).
// Un testo della calcolatrice diventa un testo del CAS solo se i due danno gli stessi valori.
#include "cas.hpp"
#include "cas_expr.hpp"
#include "exact.hpp"
#include "expression.hpp"
#include "math_engine.hpp"
#include "memory.hpp"
#include "value.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <cstdlib>
#include <new>
#include <numeric>

namespace fx::cas {
namespace {
AngleUnit unitNow() { return angleMode() == AngleMode::Degrees ? AngleUnit::Degree : angleMode() == AngleMode::Gradians ? AngleUnit::Gradian : AngleUnit::Radian; }
// Un numero della calcolatrice come testo esatto: frazione semplice se lo e', altrimenti le sue cifre.
std::string numberOf(double v) {
    if (v == 0) return "0";
    char b[48];
    // frazioni continue: p/q con q piccolo che da' proprio lo stesso double (a meno dell'ultima cifra)
    double x = std::abs(v), p0 = 0, q0 = 1, p1 = 1, q1 = 0, r = x;
    for (int i = 0; i < 24; ++i) {
        const double a = std::floor(r), p2 = a * p1 + p0, q2 = a * q1 + q0;
        if (q2 > 1000000 || p2 > 1e12) break;
        p0 = p1; q0 = q1; p1 = p2; q1 = q2;
        if (std::abs(p1 / q1 - x) <= 4e-16 * x) {
            std::snprintf(b, sizeof b, q1 == 1 ? "%s%.0f" : "%s%.0f/%.0f", v < 0 ? "-" : "", p1, q1);
            return b;
        }
        if (r - a < 1e-13) break;
        r = 1 / (r - a);
    }
    std::snprintf(b, sizeof b, "%.15g", v);
    return b;
}
// Gli angoli della modalita' di partenza (Geometry: sempre radianti) mentre si confrontano i valori.
struct AngleGuard {
    AngleMode old;
    AngleUnit shown;
    explicit AngleGuard(bool radians) : old(angleMode()), shown(unitNow()) { if (radians) setAngleMode(AngleMode::Radians); }
    ~AngleGuard() { setAngleMode(old); }
    AngleGuard(const AngleGuard&) = delete;
    AngleGuard& operator=(const AngleGuard&) = delete;
};
std::string valueText(const exact::Value* exact_, double v) {
    if (exact_) { const std::string s = exact::toExpression(*exact_); if (!s.empty()) return s; }
    return numberOf(v);
}
} // namespace

std::string casVariable(const std::string& name) {
    if (name.size() != 1) return name;
    const char low = static_cast<char>(std::tolower(static_cast<unsigned char>(name[0])));
    return std::strchr("xyzt", low) ? std::string(1, low) : name;          // E e I resterebbero e, i del CAS
}

Imported importFunction(const std::string& text, const char* variable, const CalculatorMemory& memory, bool radians) {
    Imported out;
    const std::string x = casVariable(variable);
    std::string bound = variable;                                         // gli argomenti di EvalContext sono minuscoli
    for (char& c : bound) c = static_cast<char>(std::tolower(static_cast<unsigned char>(c)));
    AngleGuard angle(radians);
    E e;
    ast::NodePtr node;
    try {
        node = parseExpression(text);
        e = fromAst(*node);
    } catch (const std::bad_alloc&) { throw; }
    catch (const std::exception&) { out.why = "il CAS non legge questa espressione"; return out; }
    // le memorie A-Z: il valore che hanno adesso, come nel grafico
    std::vector<std::string> names;
    collectVars(e, names);
    for (const std::string& n : names) {
        if (n.size() == bound.size() && std::equal(n.begin(), n.end(), bound.begin(), [](char a, char b) { return std::tolower(static_cast<unsigned char>(a)) == b; })) {
            if (n != x) e = substitute(e, n, var(x));
            continue;
        }
        const char c = n.size() == 1 ? static_cast<char>(std::toupper(static_cast<unsigned char>(n[0]))) : '\0';
        if (c < 'A' || c > 'Z') { out.why = "il CAS non conosce " + n; return out; }
        exact::Value v;
        bool decimal = false;
        const bool exact_ = memory.exactRecall(c, v, decimal);
        E value;
        try { value = tidy(parse(valueText(exact_ ? &v : nullptr, memory.recall(c)))); e = substitute(e, n, value); } catch (const std::exception&) { out.why = std::string("valore di ") + c + " non leggibile"; return out; }
        out.replaced += (out.replaced.empty() ? "" : ", ") + std::string(1, c) + "=" + linear(value);
    }
    e = tidy(e);
    const std::string canonical = linear(e);
    // stessi valori della calcolatrice in piu' punti
    Env env;
    env.angle = angle.shown;                                               // il CAS usa l'unita' del SET UP
    int same_ = 0;
    try {
        const E back = parse(canonical);
        for (int k = 0; k < 40 && same_ < 8; ++k) {
            samplePoint({x}, k, env);
            EvalContext c;
            c.memory = &memory;
            c.bind(bound.c_str(), env.find(x) ? *env.find(x) : 0);
            double want;
            try { want = evaluateReal(*node, c); } catch (const std::bad_alloc&) { throw; } catch (const std::exception&) { continue; }
            const Value got = evaluate(back, env);
            if (!got.ok() || std::abs(got.real() - want) > 1e-8 * (1 + std::abs(want)) + 16 * got.error) {
                out.why = radians && angle.shown != AngleUnit::Radian ? "qui gli angoli sono in radianti: scegliere Rad nel SET UP" : "il CAS la legge in un altro modo";
                return out;
            }
            ++same_;
        }
    } catch (const std::bad_alloc&) { throw; }
    catch (const std::exception&) { out.why = "il CAS non legge questa espressione"; return out; }
    if (same_ < 3) { out.why = "la funzione non ha abbastanza valori"; return out; }
    out.text = canonical;
    return out;
}

// ---- equazioni con i coefficienti dati come testo (Equation) o come numeri (Conic Graphs, Geometry)
namespace {
E coefficient(const std::string& text) { return parse(text); }
E relationOf(const char* op, E left, E right) { return rel(op, std::move(left), std::move(right)); }
} // namespace
std::string polynomialText(const std::vector<std::string>& c, const char* op) {
    std::vector<E> sum;
    for (std::size_t i = 0; i < c.size(); ++i) sum.push_back(mul({coefficient(c[i]), power(var("x"), num(static_cast<std::int64_t>(c.size() - 1 - i)))}));
    return "solve(" + linear(relationOf(op, tidy(add(std::move(sum))), num(0))) + ",x)";
}
std::string systemText(const std::vector<std::string>& c, const std::vector<std::string>& unknowns) {
    const std::size_t n = unknowns.size();
    std::string out = "system(";
    for (std::size_t r = 0; r < n; ++r) {
        std::vector<E> sum;
        for (std::size_t k = 0; k < n; ++k) sum.push_back(mul({coefficient(c[r * (n + 1) + k]), var(unknowns[k])}));
        out += linear(relationOf("=", tidy(add(std::move(sum))), tidy(coefficient(c[r * (n + 1) + n])))) + ",";
    }
    for (std::size_t k = 0; k < n; ++k) out += unknowns[k] + (k + 1 < n ? "," : ")");
    return out;
}
std::string curveText(const double k[6]) {
    const E x = var("x"), y = var("y");
    const E term[6] = {power(x, num(2)), mul({x, y}), power(y, num(2)), x, y, num(1)};
    // interi primi tra loro, se i coefficienti sono frazioni semplici
    std::string text[6];
    std::int64_t whole[6], common = 1, divisor = 0;
    bool simple = true;
    for (int i = 0; i < 6; ++i) {
        text[i] = numberOf(k[i]);
        const std::size_t bar = text[i].find('/');
        simple = simple && text[i].find_first_of(".e") == std::string::npos;
        if (simple && bar != std::string::npos) {
            const std::int64_t q = std::strtoll(text[i].c_str() + bar + 1, nullptr, 10);
            common = common / std::gcd(common, q) * q;
        }
        simple = simple && common <= 1000000;
    }
    for (int i = 0; simple && i < 6; ++i) {
        const double v = std::round(k[i] * static_cast<double>(common));
        if (std::abs(v) > 1e15) { simple = false; break; }
        whole[i] = static_cast<std::int64_t>(v);
        divisor = std::gcd(divisor, whole[i]);
    }
    if (simple && divisor > 0) for (int i = 0; i < 6; ++i) text[i] = std::to_string(whole[i] / divisor);
    std::vector<E> sum;
    for (int i = 0; i < 6; ++i) if (k[i] != 0) sum.push_back(mul({parse(text[i]), term[i]}));
    return linear(relationOf("=", tidy(add(std::move(sum))), num(0)));
}

std::string importMatrix(const CalcValue& m) {
    std::string s = "[";
    for (std::size_t r = 0; r < m.rows; ++r) {
        s += "[";
        for (std::size_t c = 0; c < m.cols; ++c) {
            const std::size_t i = r * m.cols + c;
            const Complex z = m.at(i);
            std::string v = valueText(m.hasExact() ? &m.exact[i] : nullptr, z.real());
            if (z.imag() != 0) v = "(" + v + ")+(" + numberOf(z.imag()) + ")*i";
            s += (c ? "," : "") + v;
        }
        s += "]";
    }
    return s + "]";
}

bool exportMatrix(const std::string& canonical, CalcValue& out, std::string& why) {
    E e;
    try { e = parseStored(canonical); } catch (const std::bad_alloc&) { throw; } catch (const std::exception&) { why = "risultato non leggibile"; return false; }
    if (!matrix(e)) { why = "il risultato non \xC3\xA8 una matrice"; return false; }
    std::vector<std::string> names;
    collectVars(e, names);
    if (!names.empty()) { why = "la matrice contiene " + names[0] + ": in Run-Matrix solo numeri"; return false; }
    if (contains(e, Op::Const, "i")) { why = "la matrice ha elementi complessi: in Run-Matrix solo numeri reali"; return false; }
    // il parser della calcolatrice conserva le forme esatte (frazioni, radici, π)
    try {
        EvalContext context;
        const ast::NodePtr node = parseExpression(canonical);
        out = evaluateAny(*node, context);
        ExactCollection ex;
        if (out.type == ValueType::Matrix && out.size() <= CalcValue::ExactElements && evaluateExactAny(*node, context, ex) && ex.rows == out.rows && ex.cols == out.cols && ex.elements.size() == out.size()) {
            for (std::size_t i = 0; i < out.size(); ++i) out.re[i] = ex.elements[i].toDouble();
            out.exact = std::move(ex.elements);
        }
    } catch (const std::bad_alloc&) { throw; }
    catch (const std::exception&) { why = "Run-Matrix non legge questa matrice"; return false; }
    Env env;
    env.angle = unitNow();
    const std::size_t rows = e->args.size(), cols = e->args[0]->args.size();
    if (out.type != ValueType::Matrix || out.rows != rows || out.cols != cols || out.complex()) { why = "Run-Matrix non legge questa matrice"; return false; }
    for (std::size_t i = 0; i < rows * cols; ++i) {
        const Value v = evaluate(e->args[i / cols]->args[i % cols], env);
        if (!v.ok() || std::abs(v.real() - out.re[i]) > 1e-9 * (1 + std::abs(v.real()))) { why = "Run-Matrix legge un altro valore"; return false; }
    }
    return true;
}

} // namespace fx::cas
