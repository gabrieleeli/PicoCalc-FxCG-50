// Nucleo di Conic Graphs: vedi conic.hpp. v1.27.0: i 30 modelli della fx-CG50
// (ANALISI_FONTI_v1.27.0 §2 e §8) sopra il modulo comune fx::conicmath (le sue
// funzioni non cambiano: Geometry resta identica).
#include "conic.hpp"
#include "expression.hpp"
#include "mode_codec.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::conic {
namespace {
constexpr double Pi = 3.14159265358979323846;
constexpr double TwoPi = 2 * Pi;
constexpr double MaxBranchParameter = 1e150;               // parametro massimo dei rami delle parabole
using conicmath::Canonical;
using conicmath::Line;
using conicmath::Pt;
using conicmath::Type;

struct ModelInfo {
    const char* text;          // formula mostrata
    const char* parts[4];      // per il motore matematico
    const char* letters;       // ordine della schermata
    Curve curve;
};
// Testi delle formule: matematica (non testo di Casio), nostra grafia.
#define SQ "\xC2\xB2"
#define TH "\xCE\xB8"
const ModelInfo kModels[ModelCount] = {
    {"X=A(Y-K)" SQ "+H", {"X", "A(Y-K)^(2)+H", nullptr, nullptr}, "AKH", Curve::Parabola},
    {"X=AY" SQ "+BY+C", {"X", "AY^(2)+BY+C", nullptr, nullptr}, "ABC", Curve::Parabola},
    {"Y=A(X-H)" SQ "+K", {"Y", "A(X-H)^(2)+K", nullptr, nullptr}, "AHK", Curve::Parabola},
    {"Y=AX" SQ "+BX+C", {"Y", "AX^(2)+BX+C", nullptr, nullptr}, "ABC", Curve::Parabola},
    {"(X-H)" SQ "+(Y-K)" SQ "=R" SQ, {"(X-H)^(2)+(Y-K)^(2)", "R^(2)", nullptr, nullptr}, "HKR", Curve::Circle},
    {"AX" SQ "+AY" SQ "+BX+CY+D=0", {"AX^(2)+AY^(2)+BX+CY+D", "0", nullptr, nullptr}, "ABCD", Curve::Circle},
    {"(X-H)" SQ "/A" SQ "+(Y-K)" SQ "/B" SQ "=1", {"(X-H)^(2)/A^(2)+(Y-K)^(2)/B^(2)", "1", nullptr, nullptr}, "ABHK", Curve::Ellipse},
    {"(X-H)" SQ "/A" SQ "-(Y-K)" SQ "/B" SQ "=1", {"(X-H)^(2)/A^(2)-(Y-K)^(2)/B^(2)", "1", nullptr, nullptr}, "ABHK", Curve::Hyperbola},
    {"(Y-K)" SQ "/A" SQ "-(X-H)" SQ "/B" SQ "=1", {"(Y-K)^(2)/A^(2)-(X-H)^(2)/B^(2)", "1", nullptr, nullptr}, "ABKH", Curve::Hyperbola},
    {"R=EP/(1-Ecos" TH ")", {"R", "EP/(1-Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Parabola},
    {"R=EP/(1+Ecos" TH ")", {"R", "EP/(1+Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Parabola},
    {"R=EP/(1-Esin" TH ")", {"R", "EP/(1-Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Parabola},
    {"R=EP/(1+Esin" TH ")", {"R", "EP/(1+Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Parabola},
    {"R=2Acos" TH, {"R", "2Acos(" TH ")", nullptr, nullptr}, "A", Curve::Circle},
    {"R=2Asin" TH, {"R", "2Asin(" TH ")", nullptr, nullptr}, "A", Curve::Circle},
    {"A" SQ "=B" SQ "+R" SQ "-2BRcos(" TH "-C)", {"A^(2)", "B^(2)+R^(2)-2BRcos(" TH "-C)", nullptr, nullptr}, "ABC", Curve::Circle},
    {"R=EP/(1-Ecos" TH ")", {"R", "EP/(1-Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Ellipse},
    {"R=EP/(1+Ecos" TH ")", {"R", "EP/(1+Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Ellipse},
    {"R=EP/(1-Esin" TH ")", {"R", "EP/(1-Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Ellipse},
    {"R=EP/(1+Esin" TH ")", {"R", "EP/(1+Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Ellipse},
    {"R=EP/(1-Ecos" TH ")", {"R", "EP/(1-Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Hyperbola},
    {"R=EP/(1+Ecos" TH ")", {"R", "EP/(1+Ecos(" TH "))", nullptr, nullptr}, "EP", Curve::Hyperbola},
    {"R=EP/(1-Esin" TH ")", {"R", "EP/(1-Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Hyperbola},
    {"R=EP/(1+Esin" TH ")", {"R", "EP/(1+Esin(" TH "))", nullptr, nullptr}, "EP", Curve::Hyperbola},
    {"X=H+AT" SQ ", Y=K+T", {"X", "H+AT^(2)", "Y", "K+T"}, "AHK", Curve::Parabola},
    {"X=H+T, Y=K+AT" SQ, {"X", "H+T", "Y", "K+AT^(2)"}, "AHK", Curve::Parabola},
    {"X=H+RcosT, Y=K+RsinT", {"X", "H+Rcos(T)", "Y", "K+Rsin(T)"}, "HKR", Curve::Circle},
    {"X=H+AcosT, Y=K+BsinT", {"X", "H+Acos(T)", "Y", "K+Bsin(T)"}, "ABHK", Curve::Ellipse},
    {"X=H+A/cosT, Y=K+BtanT", {"X", "H+A/cos(T)", "Y", "K+Btan(T)"}, "ABHK", Curve::Hyperbola},
    {"X=H+BtanT, Y=K+A/cosT", {"X", "H+Btan(T)", "Y", "K+A/cos(T)"}, "ABHK", Curve::Hyperbola},
};
#undef SQ
#undef TH
constexpr std::size_t idx(Model m) { return static_cast<std::size_t>(m); }
bool between(Model m, Model a, Model b) { return idx(m) >= idx(a) && idx(m) <= idx(b); }
bool polarConic(Model m) { return between(m, Model::L1, Model::L4) || between(m, Model::L8, Model::L15); }
// Forma polare R=EP/(1 s E f(θ)): 0 = 1−Ecos, 1 = 1+Ecos, 2 = 1−Esin, 3 = 1+Esin.
int polarForm(Model m) {
    const std::size_t i = idx(m);
    if (i <= idx(Model::L4)) return static_cast<int>(i - idx(Model::L1));
    if (i <= idx(Model::L11)) return static_cast<int>(i - idx(Model::L8));
    return static_cast<int>(i - idx(Model::L12));
}
std::size_t L(char c) { return static_cast<std::size_t>(letterIndex(c)); }
double V(const std::array<double, LetterCount>& v, char c) { return v[L(c)]; }

// Dati della canonica allineata agli assi (vedi §8): x, y centro o vertice.
bool canonicalFrom(Model m, const std::array<double, LetterCount>& v, double scale, Canonical& c) {
    const double A = V(v, 'A'), B = V(v, 'B'), C = V(v, 'C'), D = V(v, 'D'), E = V(v, 'E'), H = V(v, 'H'), K = V(v, 'K'), P = V(v, 'P'), R = V(v, 'R');
    c = Canonical{};
    auto parabola = [&](double vx, double vy, double phi, double a) {
        c.type = Type::Parabola; c.x = vx; c.y = vy; c.phi = phi; c.p = 1 / (2 * std::abs(a));
    };
    auto circle = [&](double cx, double cy, double r) { c.type = Type::Ellipse; c.x = cx; c.y = cy; c.a = c.b = r; c.phi = 0; };
    auto ellipse = [&](double cx, double cy, double ax, double ay) {
        c.type = Type::Ellipse; c.x = cx; c.y = cy;
        if (ax >= ay) { c.a = ax; c.b = ay; c.phi = 0; } else { c.a = ay; c.b = ax; c.phi = Pi / 2; }
    };
    auto hyper = [&](double cx, double cy, double a, double b, bool vertical) {
        c.type = Type::Hyperbola; c.x = cx; c.y = cy; c.a = a; c.b = b; c.phi = vertical ? Pi / 2 : 0;
    };
    switch (m) {
    case Model::R1: case Model::P1: parabola(H, K, A > 0 ? 0 : Pi, A); break;
    case Model::R2: parabola(C - B * B / (4 * A), -B / (2 * A), A > 0 ? 0 : Pi, A); break;
    case Model::R3: case Model::P2: parabola(H, K, A > 0 ? Pi / 2 : -Pi / 2, A); break;
    case Model::R4: parabola(-B / (2 * A), C - B * B / (4 * A), A > 0 ? Pi / 2 : -Pi / 2, A); break;
    case Model::R5: case Model::P3: circle(H, K, R); break;
    case Model::R6: circle(-B / (2 * A), -C / (2 * A), std::sqrt(B * B + C * C - 4 * A * D) / (2 * A)); break;
    case Model::R7: case Model::P4: ellipse(H, K, A, B); break;
    case Model::R8: case Model::P5: hyper(H, K, A, B, false); break;
    case Model::R9: case Model::P6: hyper(H, K, A, B, true); break;
    case Model::L5: circle(A, 0, std::abs(A)); break;
    case Model::L6: circle(0, A, std::abs(A)); break;
    case Model::L7: circle(B * std::cos(C * scale), B * std::sin(C * scale), A); break;
    default: {
        if (!polarConic(m)) return false;
        const int f = polarForm(m);
        const double e = between(m, Model::L1, Model::L4) ? 1.0 : E;
        // Forma 0 (1−Ecosθ): fuoco nell'origine, direttrice x = −P.
        double x0 = 0, phi0 = 0;
        if (e == 1) {
            c.type = Type::Parabola; c.p = std::abs(P);
            x0 = -P / 2; phi0 = P > 0 ? 0 : Pi;
        } else {
            const double k = 1 - e * e;
            x0 = e * e * P / k;
            c.type = e < 1 ? Type::Ellipse : Type::Hyperbola;
            c.a = std::abs(P) * e / std::abs(k);
            c.b = std::abs(P) * e / std::sqrt(std::abs(k));
        }
        // 1+Ecos: x → −x; 1−Esin: x ↔ y; 1+Esin: y → −x.
        switch (f) {
        case 0: c.x = x0; c.y = 0; c.phi = phi0; break;
        case 1: c.x = -x0; c.y = 0; c.phi = c.type == Type::Parabola ? Pi - phi0 : 0; break;
        case 2: c.x = 0; c.y = x0; c.phi = c.type == Type::Parabola ? phi0 + Pi / 2 : Pi / 2; break;
        default: c.x = 0; c.y = -x0; c.phi = c.type == Type::Parabola ? phi0 - Pi / 2 : Pi / 2; break;
        }
        if (c.type == Type::Parabola && c.phi > Pi) c.phi -= TwoPi;
        break;
    }
    }
    return conicmath::valid(c);
}
// Quadrica esatta allineata agli assi: α x² + γ y² + δ x + ε y + φ = 0.
conicmath::Quadric axisQuadric(const Canonical& c) {
    conicmath::Quadric q;
    const bool vertical = std::abs(std::sin(c.phi)) > 0.5;
    if (c.type == Type::Parabola) {
        const double s = vertical ? (std::sin(c.phi) > 0 ? 1 : -1) : (std::cos(c.phi) > 0 ? 1 : -1);
        if (vertical) { q.A = 1; q.D = -2 * c.x; q.E = -2 * c.p * s; q.F = c.x * c.x + 2 * c.p * s * c.y; }   // (x−vx)² = 2ps(y−vy)
        else { q.C = 1; q.E = -2 * c.y; q.D = -2 * c.p * s; q.F = c.y * c.y + 2 * c.p * s * c.x; }          // (y−vy)² = 2ps(x−vx)
        return q;
    }
    const double lx = vertical ? c.b : c.a, ly = vertical ? c.a : c.b;
    double sx = 1, sy = 1;
    if (c.type == Type::Hyperbola) { if (vertical) sx = -1; else sy = -1; }
    q.A = sx / (lx * lx); q.C = sy / (ly * ly);
    q.D = -2 * q.A * c.x; q.E = -2 * q.C * c.y;
    q.F = q.A * c.x * c.x + q.C * c.y * c.y - 1;
    return q;
}
// Intercette con l'asse X (xi) o Y, in ordine; una tangenza conta una volta. v1.36.0 (R-34): dalla
// forma canonica e non dalla quadrica, che perdeva cifre quando centro e semiassi sono grandi: una curva
// tangente dava due intercette quasi nulle o nessuna.
std::vector<double> axisIntercepts(const Canonical& c, bool xi) {
    const bool vertical = std::abs(std::sin(c.phi)) > 0.5;
    const double along = xi ? c.x : c.y, across = xi ? c.y : c.x;     // centro (vertice) lungo l'asse e attraverso
    double w;                                                          // (z - along)² = w
    if (c.type == Type::Parabola) {
        const double s = vertical ? (std::sin(c.phi) > 0 ? 1 : -1) : (std::cos(c.phi) > 0 ? 1 : -1);
        if (vertical != xi) {                                          // asse della parabola lungo questo asse: una sola
            const double shift = across * across / (2 * c.p * s), z = along + shift;
            return {std::abs(z) <= 4e-16 * std::abs(along) ? 0.0 : z};
        }
        w = -2 * c.p * s * across;
        if (std::abs(w) <= 2e-15 * along * along) w = 0;
    } else {
        const bool focal = xi != vertical;                             // questo asse e' parallelo a quello dei fuochi
        const double l = focal ? c.a : c.b, t = std::abs(across) / (focal ? c.b : c.a);
        double u;                                                      // 1 ∓ t²
        if (c.type != Type::Hyperbola) u = (1 - t) * (1 + t);
        else u = focal ? 1 + t * t : (t - 1) * (t + 1);
        if (std::abs(1 - t) <= 1e-14 && !(c.type == Type::Hyperbola && focal)) u = 0;
        w = u * l * l;
    }
    if (w < 0) return {};
    if (w == 0) return {along};
    const double d = std::sqrt(w);
    double lo = along - d, hi = along + d;
    if (std::abs(lo) <= 1e-14 * d) lo = 0;                             // la curva passa per l'origine
    if (std::abs(hi) <= 1e-14 * d) hi = 0;
    return {lo, hi};
}
Pt dirOf(double phi) { return {std::cos(phi), std::sin(phi)}; }
// Verso positivo del secondo asse: x crescenti (y crescenti se verticale).
Pt crossDir(double phi) {
    Pt v{-std::sin(phi), std::cos(phi)};
    if (v.x < -1e-12 || (std::abs(v.x) <= 1e-12 && v.y < 0)) { v.x = -v.x; v.y = -v.y; }
    return v;
}
void sortPair(Pt& a, Pt& b) {
    const bool vertical = std::abs(a.x - b.x) <= 1e-12 * std::max({1.0, std::abs(a.x), std::abs(b.x)});
    if (vertical ? a.y > b.y : a.x > b.x) std::swap(a, b);
}
Item pointItem(Pt p) { Item it; it.shape = Item::Shape::Point; it.x = p.x; it.y = p.y; return it; }
Item valueItem(double v) { Item it; it.shape = Item::Shape::Value; it.value = v; return it; }
Item lineItem(const Line& l) { Item it; it.shape = Item::Shape::Line; it.line = l; return it; }
double normAngle(double a) {
    a = std::fmod(a, TwoPi);
    if (a < 0) a += TwoPi;
    if (a >= TwoPi) a = 0;
    return a;
}
// R del modello polare nell'angolo th (radianti); false dove non definito.
bool polarRadius(Model m, const std::array<double, LetterCount>& v, double th, double& r) {
    const double A = V(v, 'A');
    if (m == Model::L5) { r = 2 * A * std::cos(th); return true; }
    if (m == Model::L6) { r = 2 * A * std::sin(th); return true; }
    if (!polarConic(m)) return false;
    const double e = between(m, Model::L1, Model::L4) ? 1.0 : V(v, 'E');
    const int f = polarForm(m);
    const double den = 1 + (f == 1 || f == 3 ? 1 : -1) * e * (f < 2 ? std::cos(th) : std::sin(th));
    if (std::abs(den) < 1e-14) return false;
    r = e * V(v, 'P') / den;
    return std::isfinite(r);
}
std::string num(double v) {
    char b[40];
    if (v == 0) return "0";
    std::snprintf(b, sizeof b, "%.15g", v);
    std::string s = b;
    const std::size_t e = s.find('e');
    if (e != std::string::npos) {
        // Mantissa per 10^esponente: il parser non dipende dalla grafia dell'esponente.
        s = "(" + s.substr(0, e) + "*10^(" + std::to_string(std::atoi(s.c_str() + e + 1)) + "))";
    }
    if (v < 0) s = "(" + s + ")";
    return s;
}
} // namespace

// ---- tipi e modelli
Kind kindOf(Model m) noexcept {
    if (idx(m) <= idx(Model::R9)) return Kind::Rect;
    if (idx(m) <= idx(Model::L15)) return Kind::Polar;
    return Kind::Param;
}
int countOf(Kind k) noexcept { return k == Kind::Rect ? 9 : k == Kind::Polar ? 15 : 6; }
Model modelAt(Kind k, int index) noexcept {
    const int n = countOf(k);
    if (index < 0) index = 0;
    if (index >= n) index = n - 1;
    const std::size_t base = k == Kind::Rect ? idx(Model::R1) : k == Kind::Polar ? idx(Model::L1) : idx(Model::P1);
    return static_cast<Model>(base + static_cast<std::size_t>(index));
}
int indexOf(Model m) noexcept {
    const Kind k = kindOf(m);
    const std::size_t base = k == Kind::Rect ? idx(Model::R1) : k == Kind::Polar ? idx(Model::L1) : idx(Model::P1);
    return static_cast<int>(idx(m) - base);
}
const char* kindName(Kind k) noexcept { return k == Kind::Rect ? "RECT" : k == Kind::Polar ? "POL" : "PARAM"; }
Curve curveOf(Model m) noexcept { return idx(m) < ModelCount ? kModels[idx(m)].curve : Curve::Circle; }
const char* curveName(Curve c) noexcept {
    switch (c) {
    case Curve::Parabola: return "parabola";
    case Curve::Circle: return "circonferenza";
    case Curve::Ellipse: return "ellisse";
    default: return "iperbole";
    }
}
const char* formula(Model m) noexcept { return idx(m) < ModelCount ? kModels[idx(m)].text : ""; }
int formulaParts(Model m, const char* out[4]) noexcept {
    if (idx(m) >= ModelCount) return 0;
    int n = 0;
    for (const char* p : kModels[idx(m)].parts) if (p) out[n++] = p;
    return n;
}

// ---- coefficienti
int letterIndex(char c) noexcept {
    for (std::size_t i = 0; i < LetterCount; ++i) if (kLetters[i] == c) return static_cast<int>(i);
    return -1;
}
const char* letters(Model m) noexcept { return idx(m) < ModelCount ? kModels[idx(m)].letters : ""; }
bool fixedLetter(Model m, char c) noexcept { return c == 'E' && between(m, Model::L1, Model::L4); }
std::string editableLetters(Model m) {
    std::string s;
    for (const char* p = letters(m); *p; ++p) if (!fixedLetter(m, *p)) s += *p;
    return s;
}
const char* condition(Model m, char c) noexcept {
    switch (m) {
    case Model::R1: case Model::R2: case Model::R3: case Model::R4: case Model::P1: case Model::P2:
        return c == 'A' ? "(A\xE2\x89\xA0" "0)" : nullptr;
    case Model::R5: case Model::P3: return c == 'R' ? "(R>0)" : nullptr;
    case Model::R6: return c == 'A' ? "(A>0)" : nullptr;
    case Model::R7: case Model::R8: case Model::R9: case Model::P4: case Model::P5: case Model::P6:
        return c == 'A' ? "(A>0)" : c == 'B' ? "(B>0)" : nullptr;
    case Model::L5: case Model::L6: return c == 'A' ? "(A\xE2\x89\xA0" "0)" : nullptr;
    case Model::L7: return c == 'A' ? "(A>0)" : nullptr;
    default:
        if (c == 'P') return "(P\xE2\x89\xA0" "0)";
        if (c == 'E' && between(m, Model::L8, Model::L11)) return "(0<E<1)";
        if (c == 'E' && between(m, Model::L12, Model::L15)) return "(E>1)";
        return nullptr;
    }
}
const char* jointCondition(Model m) noexcept { return m == Model::R6 ? "((B\xC2\xB2+C\xC2\xB2-4AD)>0)" : nullptr; }

double State::get(char c) const noexcept {
    const int i = letterIndex(c);
    return i < 0 ? 0 : value[static_cast<std::size_t>(i)];
}
void State::set(char c, double v) noexcept {
    const int i = letterIndex(c);
    if (i >= 0) value[static_cast<std::size_t>(i)] = v;
}
void reset(State& s) { s = State{}; }
void select(State& s, Model m) noexcept {
    s.kind = kindOf(m);
    s.row[static_cast<std::size_t>(s.kind)] = static_cast<std::uint8_t>(indexOf(m));
}

std::string check(Model m, const std::array<double, LetterCount>& v) {
    if (idx(m) >= ModelCount) return "Argument ERROR: modello";
    // Valori usati dal modello: finiti (E delle parabole polari e' fisso).
    for (const char* p = letters(m); *p; ++p)
        if (!fixedLetter(m, *p) && !std::isfinite(V(v, *p))) return "Math ERROR: valore di " + std::string(1, *p) + " non finito";
    for (const char* p = letters(m); *p; ++p) {
        if (fixedLetter(m, *p)) continue;
        const char* cond = condition(m, *p);
        if (!cond) continue;
        const double x = V(v, *p);
        bool ok = true;
        if (std::string(cond).find('>') != std::string::npos && *p != 'E') ok = x > 0;
        else if (*p == 'E') ok = between(m, Model::L8, Model::L11) ? (x > 0 && x < 1) : x > 1;
        else ok = x != 0;
        if (!ok) return std::string("Math ERROR: ") + cond;
    }
    if (m == Model::R6) {
        const double A = V(v, 'A'), B = V(v, 'B'), C = V(v, 'C'), D = V(v, 'D');
        if (!(B * B + C * C - 4 * A * D > 0)) return std::string("Math ERROR: ") + jointCondition(m);
    }
    // Valori finiti ma con una curva non rappresentabile (overflow).
    Canonical c;
    if (!canonicalFrom(m, v, 1, c)) return "Math ERROR: valori fuori dall'intervallo";
    return {};
}
std::string check(const State& s) { return check(s.model(), s.value); }

bool canonicalOf(const State& s, double angleScale, conicmath::Canonical& out) noexcept {
    if (!check(s).empty()) return false;
    Canonical c;
    if (!canonicalFrom(s.model(), s.value, angleScale, c)) return false;
    out = c;
    return true;
}
bool quadricOf(const State& s, double angleScale, conicmath::Quadric& out) noexcept {
    Canonical c;
    if (!canonicalOf(s, angleScale, c)) return false;
    out = axisQuadric(c);
    return true;
}

// ---- rami
std::vector<Branch> branches(const State& s, double angleScale, double xmin, double xmax, double ymin, double ymax) {
    Canonical c;
    if (!canonicalOf(s, angleScale, c)) return {};
    // Distanza massima del centro (vertice) dagli angoli della finestra.
    double d = 0;
    for (double x : {xmin, xmax}) for (double y : {ymin, ymax}) d = std::max(d, std::hypot(x - c.x, y - c.y));
    if (!std::isfinite(d) || d <= 0) d = 1;
    const double n = SamplesPerBranch;
    switch (c.type) {
    case Type::Ellipse: return {Branch{0, TwoPi, TwoPi / n}};
    case Type::Parabola: {
        // Con p minuscolo (A enorme) d/p non e' finito: un intervallo finito basta (i
        // punti oltre il double non si disegnano), cosi' il passo resta > 0 (E1, fuzz_conic).
        double t = 1.05 * std::max(std::sqrt(2 * d / c.p), d / c.p) + 0.1;
        if (!std::isfinite(t) || t > MaxBranchParameter) t = MaxBranchParameter;
        return {Branch{-t, t, 2 * t / n}};
    }
    default: {
        double u = std::max(std::asinh(d / c.b), std::acosh(std::max(1.0, d / c.a))) + 0.1;
        if (!std::isfinite(u) || u > 710) u = 710;                           // cosh(710) e' ancora finito
        return {Branch{-u, u, 2 * u / n}, Branch{-u, u, 2 * u / n}};
    }
    }
}
bool point(const State& s, double angleScale, std::size_t branch, double t, double& x, double& y) noexcept {
    Canonical c;
    if (!std::isfinite(t) || !canonicalOf(s, angleScale, c)) return false;
    const Pt u = dirOf(c.phi);
    Pt p{c.x, c.y};
    switch (c.type) {
    case Type::Ellipse: {
        const Pt v{-u.y, u.x};
        p.x += c.a * std::cos(t) * u.x + c.b * std::sin(t) * v.x;
        p.y += c.a * std::cos(t) * u.y + c.b * std::sin(t) * v.y;
        break;
    }
    case Type::Parabola: {
        const Pt w = crossDir(c.phi);
        p.x += c.p * t * t / 2 * u.x + c.p * t * w.x;
        p.y += c.p * t * t / 2 * u.y + c.p * t * w.y;
        break;
    }
    default: {
        if (branch > 1) return false;
        const Pt w = crossDir(c.phi);
        const double sg = branch == 0 ? 1 : -1;
        p.x += sg * c.a * std::cosh(t) * u.x + c.b * std::sinh(t) * w.x;
        p.y += sg * c.a * std::cosh(t) * u.y + c.b * std::sinh(t) * w.y;
        break;
    }
    }
    x = p.x; y = p.y;
    return std::isfinite(x) && std::isfinite(y);
}
TraceValues traceValues(const State& s, double angleScale, double x, double y) noexcept {
    TraceValues tv;
    const Model m = s.model();
    const double sc = angleScale > 0 ? angleScale : 1;
    if (kindOf(m) == Kind::Polar) {
        if (x == 0 && y == 0) return tv;
        const double t1 = std::atan2(y, x);
        if (m == Model::L7) { tv.theta = normAngle(t1) / sc; tv.r = std::hypot(x, y); return tv; }
        double best = INFINITY;
        for (double th : {t1, t1 + Pi}) {
            double r;
            if (!polarRadius(m, s.value, th, r)) continue;
            const double err = std::hypot(r * std::cos(th) - x, r * std::sin(th) - y);
            if (err < best) { best = err; tv.r = r; tv.theta = normAngle(th) / sc; }
        }
        return tv;
    }
    if (kindOf(m) == Kind::Param) {
        const double A = s.get('A'), B = s.get('B'), H = s.get('H'), K = s.get('K'), R = s.get('R');
        double t = 0;
        switch (m) {
        case Model::P1: tv.t = y - K; return tv;
        case Model::P2: tv.t = x - H; return tv;
        case Model::P3: t = std::atan2((y - K) / R, (x - H) / R); break;
        case Model::P4: t = std::atan2((y - K) / B, (x - H) / A); break;
        case Model::P5: { const double cs = A / (x - H); t = std::atan2((y - K) / B * cs, cs); break; }
        default: { const double cs = A / (y - K); t = std::atan2((x - H) / B * cs, cs); break; }
        }
        tv.t = normAngle(t) / sc;
    }
    return tv;
}

// ---- G-Solve
const char* solveName(Solve s) noexcept {
    switch (s) {
    case Solve::Focus: return "FOCUS";
    case Solve::Vertex: return "VERTEX";
    case Solve::Length: return "LENGTH";
    case Solve::Eccentricity: return "e";
    case Solve::Directrix: return "DIRECTX";
    case Solve::Symmetry: return "SYMMETRY";
    case Solve::XIntercept: return "X-ICEPT";
    case Solve::YIntercept: return "Y-ICEPT";
    case Solve::Center: return "CENTER";
    case Solve::Radius: return "RADIUS";
    default: return "ASYMPT";
    }
}
std::vector<Solve> solveMenu(Curve c) {
    switch (c) {
    case Curve::Parabola: return {Solve::Focus, Solve::Vertex, Solve::Length, Solve::Eccentricity, Solve::Directrix, Solve::Symmetry, Solve::XIntercept, Solve::YIntercept};
    case Curve::Circle: return {Solve::Center, Solve::Radius, Solve::XIntercept, Solve::YIntercept};
    case Curve::Ellipse: return {Solve::Focus, Solve::Vertex, Solve::Center, Solve::Eccentricity, Solve::XIntercept, Solve::YIntercept};
    default: return {Solve::Focus, Solve::Vertex, Solve::Center, Solve::Eccentricity, Solve::Asymptote, Solve::XIntercept, Solve::YIntercept};
    }
}
Result solve(const State& s, double angleScale, Solve what) {
    const std::string err = check(s);
    if (!err.empty()) throw MathError(err);
    const Model m = s.model();
    const Curve curve = curveOf(m);
    const auto menu = solveMenu(curve);
    if (std::find(menu.begin(), menu.end(), what) == menu.end())
        throw MathError(std::string("Math ERROR: ") + solveName(what) + " non vale per la " + curveName(curve));
    Canonical c;
    if (!canonicalFrom(m, s.value, angleScale, c)) throw MathError("Math ERROR: valori fuori dall'intervallo");
    Result r;
    r.what = what;
    Pt pts[4];
    switch (what) {
    case Solve::Focus: {
        const int n = conicmath::foci(c, pts);
        if (n == 1 && curve != Curve::Parabola) pts[1] = pts[0];          // ellisse con A = B: fuochi coincidenti
        const int k = curve == Curve::Parabola ? 1 : 2;
        if (k == 2) sortPair(pts[0], pts[1]);
        for (int i = 0; i < k; ++i) r.items.push_back(pointItem(pts[i]));
        break;
    }
    case Solve::Vertex: {
        const int n = conicmath::vertices(c, pts);
        if (n >= 2) sortPair(pts[0], pts[1]);
        if (n == 4) sortPair(pts[2], pts[3]);
        for (int i = 0; i < n; ++i) r.items.push_back(pointItem(pts[i]));
        break;
    }
    case Solve::Center: r.items.push_back(pointItem({c.x, c.y})); break;
    case Solve::Radius: r.items.push_back(valueItem(c.a)); break;
    case Solve::Length: r.items.push_back(valueItem(2 * conicmath::semiLatusRectum(c))); break;
    case Solve::Eccentricity: r.items.push_back(valueItem(conicmath::eccentricity(c))); break;
    case Solve::Directrix: {
        Line l[2];
        (void)conicmath::directrices(c, l);
        r.items.push_back(lineItem(l[0]));
        break;
    }
    case Solve::Symmetry: {
        Line l[2];
        (void)conicmath::axes(c, l);
        r.items.push_back(lineItem(l[0]));
        break;
    }
    case Solve::Asymptote: {
        Line l[2];
        (void)conicmath::asymptotes(c, l);
        const LineForm a = lineForm(l[0]), b = lineForm(l[1]);
        if (a.m < b.m) std::swap(l[0], l[1]);
        r.items.push_back(lineItem(l[0]));
        r.items.push_back(lineItem(l[1]));
        break;
    }
    case Solve::XIntercept: case Solve::YIntercept: {
        const bool xi = what == Solve::XIntercept;
        const auto roots = axisIntercepts(c, xi);
        if (roots.empty()) throw MathError("Math ERROR: Not Found");
        for (double z : roots) r.items.push_back(pointItem(xi ? Pt{z, 0} : Pt{0, z}));
        break;
    }
    }
    return r;
}
LineForm lineForm(const conicmath::Line& l) noexcept {
    LineForm f;
    if (std::abs(l.b) <= 1e-12 * std::abs(l.a)) { f.vertical = true; f.x = -l.c / l.a; return f; }
    f.m = -l.a / l.b; f.q = -l.c / l.b;
    if (f.m == 0) f.m = 0;                                     // niente −0
    return f;
}

// ---- Modify
std::string modifyCheck(std::size_t variables) {
    if (variables > ModifyMaxVariables) return "Too Many Variables";
    if (variables == 0) return "Requires one variable expression.";
    return {};
}
std::string checkStep(double step) { return std::isfinite(step) && step > 0 ? std::string() : std::string("Math ERROR: Step > 0"); }
bool modifySet(State& s, char letter, double value, std::string& err) {
    const Model m = s.model();
    if (letterIndex(letter) < 0 || editableLetters(m).find(letter) == std::string::npos) { err = "Argument ERROR: coefficiente"; return false; }
    std::array<double, LetterCount> v = s.value;
    v[L(letter)] = value;
    err = check(m, v);
    if (!err.empty()) return false;
    s.value = v;
    return true;
}
bool modifyStep(State& s, char letter, int direction, std::string& err) {
    double nv = s.get(letter) + (direction < 0 ? -1 : 1) * s.step;
    if (std::abs(nv) < 1e-12 * std::max(1.0, std::abs(s.step))) nv = 0;   // 0,1 + 0,2 − 0,3 = 0
    return modifySet(s, letter, nv, err);
}

// ---- COPY verso Graph
GraphCopy graphCopy(const State& s, double angleScale) {
    const std::string e = check(s);
    if (!e.empty()) throw MathError(e);
    const Model m = s.model();
    const double A = s.get('A'), B = s.get('B'), C = s.get('C'), E = s.get('E'), H = s.get('H'), K = s.get('K'), P = s.get('P'), R = s.get('R');
    GraphCopy g;
    auto param = [&](std::string x, std::string y) { g.form = GraphForm::Param; g.expr = std::move(x); g.expr2 = std::move(y); };
    switch (m) {
    case Model::R1: g.form = GraphForm::X; g.expr = num(A) + "(y-" + num(K) + ")^(2)+" + num(H); break;
    case Model::R2: g.form = GraphForm::X; g.expr = num(A) + "y^(2)+" + num(B) + "y+" + num(C); break;
    case Model::R3: g.form = GraphForm::Y; g.expr = num(A) + "(x-" + num(H) + ")^(2)+" + num(K); break;
    case Model::R4: g.form = GraphForm::Y; g.expr = num(A) + "x^(2)+" + num(B) + "x+" + num(C); break;
    case Model::R5: case Model::P3: param(num(H) + "+" + num(R) + "cos(t)", num(K) + "+" + num(R) + "sin(t)"); break;
    case Model::R6: {
        Canonical c; (void)canonicalFrom(m, s.value, angleScale, c);
        param(num(c.x) + "+" + num(c.a) + "cos(t)", num(c.y) + "+" + num(c.a) + "sin(t)");
        break;
    }
    case Model::R7: case Model::P4: param(num(H) + "+" + num(A) + "cos(t)", num(K) + "+" + num(B) + "sin(t)"); break;
    case Model::R8: case Model::P5: param(num(H) + "+" + num(A) + "/cos(t)", num(K) + "+" + num(B) + "tan(t)"); break;
    case Model::R9: case Model::P6: param(num(H) + "+" + num(B) + "tan(t)", num(K) + "+" + num(A) + "/cos(t)"); break;
    case Model::P1: param(num(H) + "+" + num(A) + "t^(2)", num(K) + "+t"); break;
    case Model::P2: param(num(H) + "+t", num(K) + "+" + num(A) + "t^(2)"); break;
    case Model::L5: g.form = GraphForm::Polar; g.expr = "2*" + num(A) + "cos(\xCE\xB8)"; break;
    case Model::L6: g.form = GraphForm::Polar; g.expr = "2*" + num(A) + "sin(\xCE\xB8)"; break;
    case Model::L7: param(num(B) + "cos(" + num(C) + ")+" + num(A) + "cos(t)", num(B) + "sin(" + num(C) + ")+" + num(A) + "sin(t)"); break;
    default: {
        const double ee = between(m, Model::L1, Model::L4) ? 1.0 : E;
        const int f = polarForm(m);
        g.form = GraphForm::Polar;
        g.expr = num(ee * P) + "/(1" + (f == 1 || f == 3 ? "+" : "-") + num(ee) + (f < 2 ? "cos(\xCE\xB8))" : "sin(\xCE\xB8))");
        break;
    }
    }
    return g;
}

// ---- codifiche (sezione 0x0108 e .pcconic)
// v2: u8 2, u8 tipo, 3 × u8 riga, 9 × f64 (A B C D E H K P R), f64 Step,
// u8 colore, u8 disegnato. v1 (v1.17.0): u8 1, u8 modello 0–5, 5 × f64 (A B H K R).
void encode(const State& s, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(2);
    w.u8(static_cast<std::uint8_t>(s.kind));
    for (std::uint8_t r : s.row) w.u8(r);
    for (double v : s.value) w.f64(v);
    w.f64(s.step);
    w.u8(s.color);
    w.u8(s.drawn ? 1 : 0);
}
bool decode(State& s, const std::uint8_t* data, std::size_t size) {
    codec::Reader r{data, size};
    const std::uint8_t ver = r.u8();
    State t;
    if (ver == 1) {
        const std::uint8_t m = r.u8();
        double v1[5];
        for (double& v : v1) v = r.f64();
        if (!r.end() || m > 5) return false;
        for (double v : v1) if (!std::isfinite(v)) return false;
        static const Model kOld[6] = {Model::R1, Model::R3, Model::R5, Model::R7, Model::R8, Model::R9};
        select(t, kOld[m]);
        t.set('A', v1[0]); t.set('B', v1[1]); t.set('H', v1[2]); t.set('K', v1[3]); t.set('R', v1[4]);
        // La gemella della v1.17.0 di R9 aveva B sotto (Y−K)²: stessa curva con A e B scambiati.
        if (m == 5) { t.set('A', v1[1]); t.set('B', v1[0]); }
        s = t;
        return true;
    }
    if (ver != 2) return false;
    const std::uint8_t kind = r.u8();
    for (std::uint8_t& x : t.row) x = r.u8();
    for (double& v : t.value) v = r.f64();
    t.step = r.f64();
    t.color = r.u8();
    const std::uint8_t drawn = r.u8();
    if (!r.end() || kind >= KindCount || t.color >= ColorCount || drawn > 1 || !checkStep(t.step).empty()) return false;
    for (std::size_t k = 0; k < KindCount; ++k) if (t.row[k] >= countOf(static_cast<Kind>(k))) return false;
    for (double v : t.value) if (!std::isfinite(v)) return false;
    t.kind = static_cast<Kind>(kind);
    t.drawn = drawn != 0;
    s = t;
    return true;
}
bool decode(State& s, std::uint16_t sectionVersion, const std::uint8_t* data, std::size_t size) {
    if (sectionVersion < 1 || sectionVersion > SectionVersion || size == 0 || data[0] != sectionVersion) return false;
    return decode(s, data, size);
}
} // namespace fx::conic
