// Libreria di Java, java.lang (v1.21.0, solo Pimoroni Pico Plus 2 W): System
// (out, err, exit, tempo, arraycopy), PrintStream, String, StringBuilder,
// Math, i wrapper (Integer, Long, Double, Float, Short, Byte, Character,
// Boolean) con la cache dell'identita', Objects, le eccezioni, toString(),
// hashCode(), equals() e compareTo() con le regole di Java, Double.toString
// e java.util.Formatter (String.format, printf) con Locale.ROOT.
// Comportamento dal javadoc di Java 17 e confrontato con OpenJDK 21
// (docs/reports/ANALISI_FONTI_v1.21.0.md §5).
#include "program_lib_java.hpp"
#include "program_fdlibm.hpp"
#include "program_regex.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <cstring>
#include <limits>

namespace fx::prog {
using namespace lib;

// ================================================================ servizi comuni
namespace jv {
[[noreturn]] void raise(Vm& vm, const char* cls, const std::string& msg) { vm.raise(cls, msg); }
[[noreturn]] void npe(Vm& vm, const std::string& msg) { vm.raise("NullPointerException", msg); }
std::u16string text(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Cannot invoke a String method because the value is null");
    if (v.holdsObj() && v.o->kind == OK::StrW) return std::u16string(static_cast<StrWObj*>(v.o)->s);
    return vm.utf16(v);
}
Value jstr(Vm& vm, std::u16string_view s) { return wstr(vm, s); }
Value jstr8(Vm& vm, const std::string& s) { return wstr(vm, utf8To16(s)); }

namespace {
// Cifre (senza zeri finali) ed esponente di un decimale scritto da "%.*e" o costruito qui.
void splitE(const char* s, std::string& digits, int& exp10) {
    digits.clear();
    const char* p = s;
    for (; *p && *p != 'e'; ++p) if (*p >= '0' && *p <= '9') digits += *p;
    exp10 = *p ? std::atoi(p + 1) : 0;
}
// Il decimale una unita' dell'ultima cifra piu' su (dir 1) o piu' giu' (dir -1): 99 -> 10 E+1, 10 -> 9 E-1.
bool stepDecimal(std::string& digits, int& exp10, int dir) {
    if (dir > 0) {
        std::size_t i = digits.size();
        while (i > 0 && digits[i - 1] == '9') digits[--i] = '0';
        if (i == 0) { digits.insert(digits.begin(), '1'); digits.pop_back(); ++exp10; return true; }
        ++digits[i - 1];
        return true;
    }
    std::size_t i = digits.size();
    while (i > 0 && digits[i - 1] == '0') digits[--i] = '9';
    if (i == 0) return false;
    --digits[i - 1];
    if (digits[0] == '0') { if (digits.size() == 1) return false; digits.erase(0, 1); --exp10; }
    return true;
}
} // namespace
// Il decimale piu' corto che identifica il valore, come Double/Float.toString del JDK 19+ (Giulietti):
// tra i decimali che si rileggono uguali quelli della lunghezza minima, il piu' vicino (a parita' la cifra
// pari, come l'arrotondamento di printf); con una cifra sola anche quelli di due cifre (4.9E-324).
// Senza std::to_chars, le cui tabelle costano 130 KB di flash: la precisione minima di "%.*e" che
// strtod/strtof rilegge uguale (ricerca binaria: se p cifre bastano bastano anche p+1) e, per
// l'asimmetria dell'intervallo alle potenze di due, il vicino con una cifra in meno.
void shortestDecimal(double d, bool isFloat, std::string& digits, int& exp10) {
    const float f = std::fabs(static_cast<float>(d));
    const double v = isFloat ? static_cast<double>(f) : std::fabs(d);
    char buf[48];
    auto same = [&](const char* t) { return isFloat ? std::strtof(t, nullptr) == f : std::strtod(t, nullptr) == v; };
    auto text = [&](const std::string& dg, int e) {
        std::snprintf(buf, sizeof buf, "%c%s%se%d", dg[0], dg.size() > 1 ? "." : "", dg.c_str() + 1, e);
        return buf;
    };
    int lo = 1, hi = isFloat ? 9 : 17;
    while (lo < hi) {
        const int mid = (lo + hi) / 2;
        std::snprintf(buf, sizeof buf, "%.*e", mid - 1, v);
        if (same(buf)) hi = mid; else lo = mid + 1;
    }
    std::snprintf(buf, sizeof buf, "%.*e", lo - 1, v);
    splitE(buf, digits, exp10);
    if (lo > 1) {
        std::string dg;
        int e = 0;
        std::snprintf(buf, sizeof buf, "%.*e", lo - 2, v);
        splitE(buf, dg, e);
        for (int dir : {1, -1}) {
            std::string cand = dg;
            int ce = e;
            if (stepDecimal(cand, ce, dir) && same(text(cand, ce))) { digits = cand; exp10 = ce; break; }
        }
    }
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    if (digits.size() == 1) {
        std::snprintf(buf, sizeof buf, "%.1e", v);
        std::string two;
        int e2 = 0;
        splitE(buf, two, e2);
        if (same(buf)) { digits = two; exp10 = e2; }
        while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    }
}
std::string realToString(double d, bool isFloat) {
    if (std::isnan(d)) return "NaN";
    if (std::isinf(d)) return d > 0 ? "Infinity" : "-Infinity";
    if (d == 0) return std::signbit(d) ? "-0.0" : "0.0";
    std::string digits;
    int exp = 0;
    shortestDecimal(d, isFloat, digits, exp);
    const bool neg = std::signbit(d);
    std::string out;
    const double a = std::fabs(d);
    if (a >= 1e-3 && a < 1e7) {
        if (exp < 0) out = "0." + std::string(static_cast<std::size_t>(-exp - 1), '0') + digits;
        else if (digits.size() <= static_cast<std::size_t>(exp) + 1) out = digits + std::string(static_cast<std::size_t>(exp) + 1 - digits.size(), '0') + ".0";
        else out = digits.substr(0, static_cast<std::size_t>(exp) + 1) + "." + digits.substr(static_cast<std::size_t>(exp) + 1);
    } else {
        out = digits.substr(0, 1) + "." + (digits.size() > 1 ? digits.substr(1) : std::string("0")) + "E" + std::to_string(exp);
    }
    return neg ? "-" + out : out;
}

std::int32_t identityHash(const Value& v) {
    if (!v.holdsObj()) return 0;
    const std::uintptr_t a = reinterpret_cast<std::uintptr_t>(v.o);
    std::uint32_t h = static_cast<std::uint32_t>(a >> 3) * 2654435761u;
    h ^= h >> 15;
    return static_cast<std::int32_t>(h & 0x7FFFFFFF);
}
std::string identityHex(const Value& v) {
    char b[16];
    std::snprintf(b, sizeof b, "%x", static_cast<unsigned>(identityHash(v)));
    return b;
}
std::string javaName(const ClassInfo* c) {
    if (!c) return "java.lang.Object";
    if (c->outer) return javaName(c->outer) + "$" + (c->javaLocal ? std::to_string(c->javaLocal) : std::string()) + c->name.substr(0, c->name.find('<'));
    std::string q = c->qualified;
    std::string out;
    for (std::size_t i = 0; i < q.size(); ++i) {
        if (q.compare(i, 2, "::") == 0) { out += '.'; ++i; continue; }
        out += q[i];
    }
    const std::size_t lt = out.find('<');
    if (lt != std::string::npos) out.resize(lt);
    return out;
}
std::string frameName(const Function* f) {
    if (f->isLambda) return f->name;                      // il compilatore la chiama come javac: Classe.lambda$metodo$n
    std::string m = f->simple;
    if (f->isCtor || m == "<fields>") m = "<init>";
    return (f->owner ? javaName(f->owner) : std::string("Main")) + "." + m;
}
namespace {
const char* boxName(VK k) {
    switch (k) {
    case VK::Bool: return "java.lang.Boolean";
    case VK::C16: return "java.lang.Character";
    case VK::I8: return "java.lang.Byte";
    case VK::I16: return "java.lang.Short";
    case VK::I32: return "java.lang.Integer";
    case VK::I64: return "java.lang.Long";
    case VK::F32: return "java.lang.Float";
    case VK::F64: return "java.lang.Double";
    default: return "java.lang.Object";
    }
}
std::string arrayCode(TypeP elem) {
    if (!elem) return "[Ljava.lang.Object;";
    if (elem->boxed) return std::string("[L") + boxName(vkOf(elem) == VK::Ref ? (elem->k == TK::I32 ? VK::I32 : elem->k == TK::I64 ? VK::I64 : elem->k == TK::F64 ? VK::F64 : elem->k == TK::C16 ? VK::C16 : elem->k == TK::Bool ? VK::Bool : VK::I32) : VK::I32) + ";";
    switch (elem->k) {
    case TK::I32: return "[I";
    case TK::I64: return "[J";
    case TK::F64: return "[D";
    case TK::F32: return "[F";
    case TK::C16: return "[C";
    case TK::Bool: return "[Z";
    case TK::I8: return "[B";
    case TK::I16: return "[S";
    case TK::Str: return "[Ljava.lang.String;";
    case TK::Array: return "[" + arrayCode(elem->elem);
    case TK::Class: return "[L" + javaName(elem->cls) + ";";
    default: return "[Ljava.lang.Object;";
    }
}
const char* nativeJavaName(NK nk) {
    switch (nk) {
    case NK::JArrayList: case NK::JList: return "java.util.ArrayList";
    case NK::JLinkedList: return "java.util.LinkedList";
    case NK::JHashMap: case NK::JMap: return "java.util.HashMap";
    case NK::JLinkedHashMap: return "java.util.LinkedHashMap";
    case NK::JTreeMap: case NK::JSortedMap: return "java.util.TreeMap";
    case NK::JHashSet: case NK::JSet: return "java.util.HashSet";
    case NK::JLinkedHashSet: return "java.util.LinkedHashSet";
    case NK::JTreeSet: case NK::JSortedSet: return "java.util.TreeSet";
    case NK::JArrayDeque: case NK::JDeque: case NK::JQueue: return "java.util.ArrayDeque";
    case NK::JStack: return "java.util.Stack";
    case NK::JPriorityQueue: return "java.util.PriorityQueue";
    case NK::JStringBuilder: return "java.lang.StringBuilder";
    case NK::JScanner: return "java.util.Scanner";
    case NK::JRandom: return "java.util.Random";
    case NK::JOptional: return "java.util.Optional";
    case NK::JStringJoiner: return "java.util.StringJoiner";
    case NK::JPrintStream: return "java.io.PrintStream";
    case NK::JReader: return "java.io.BufferedReader";
    case NK::JWriter: return "java.io.PrintWriter";
    case NK::JFile: return "java.io.File";
    case NK::JIterator: return "java.util.Iterator";
    case NK::JMapEntry: return "java.util.HashMap$Node";
    default: return "java.lang.Object";
    }
}
} // namespace
} // namespace jv
std::string javaCastMessage(const std::string& from, const std::string& to) {
    auto where = [](const std::string& n) {
        const std::string base = n.rfind("[", 0) == 0 ? n.substr(n.find_first_not_of('[')) : n;
        return base.rfind("java.", 0) == 0 || base.rfind("Ljava.", 0) == 0 || base.size() <= 1 ? std::string("module java.base of loader 'bootstrap'")
                                                                                              : std::string("unnamed module of loader 'app'");
    };
    const std::string a = where(from), b = where(to);
    return "class " + from + " cannot be cast to class " + to + " (" + (a == b ? from + " and " + to + " are in " + a : from + " is in " + a + "; " + to + " is in " + b) + ")";
}
namespace jv {
std::string className(Vm& vm, const Value& v) {
    (void)vm;
    if (v.isNull()) return "null";
    if (isNum(v.k) || v.k == VK::Bool) return boxName(v.k);
    if (v.k == VK::Fn) return "Main$$Lambda";
    if (!v.holdsObj()) return "java.lang.Object";
    Obj* o = v.o;
    switch (o->kind) {
    case OK::StrW: case OK::StrB: return "java.lang.String";
    case OK::Sb: return "java.lang.StringBuilder";
    case OK::Inst: return javaName(static_cast<InstObj*>(o)->cls);
    case OK::Array: return arrayCode(static_cast<ArrayObj*>(o)->elem);
    case OK::Closure: return "Main$$Lambda";
    default: return o->type && o->type->k == TK::Native ? nativeJavaName(o->type->nk) : "java.lang.Object";
    }
}
std::string simpleName(Vm& vm, const Value& v) {
    std::string n = className(vm, v);
    if (v.holdsObj() && v.o->kind == OK::Inst && static_cast<InstObj*>(v.o)->cls) {
        if (static_cast<InstObj*>(v.o)->cls->javaAnon) return std::string();
        const std::string& s = static_cast<InstObj*>(v.o)->cls->name;
        return s.substr(0, s.find('<'));
    }
    if (n.rfind("[", 0) == 0) {
        // [I -> int[]
        std::size_t dims = 0;
        while (dims < n.size() && n[dims] == '[') ++dims;
        std::string base;
        const char c = dims < n.size() ? n[dims] : 'L';
        switch (c) {
        case 'I': base = "int"; break; case 'J': base = "long"; break; case 'D': base = "double"; break; case 'F': base = "float"; break;
        case 'C': base = "char"; break; case 'Z': base = "boolean"; break; case 'B': base = "byte"; break; case 'S': base = "short"; break;
        default: { base = n.substr(dims + 1); if (!base.empty() && base.back() == ';') base.pop_back(); const std::size_t d = base.find_last_of(".$"); if (d != std::string::npos) base = base.substr(d + 1); }
        }
        for (std::size_t k = 0; k < dims; ++k) base += "[]";
        return base;
    }
    const std::size_t d = n.find_last_of(".$");
    return d == std::string::npos ? n : n.substr(d + 1);
}
Value box(Vm& vm, Value v) {
    if (v.k == VK::Null) return v;
    if (v.k == VK::Bool) { v.idx = 0; return v; }
    if (v.k == VK::I8) { v.idx = 0; return v; }
    if (v.k == VK::C16) { v.idx = v.i <= 127 ? 0 : ++vm.boxSerial; return v; }
    if (v.k == VK::I16 || v.k == VK::I32 || v.k == VK::I64) { v.idx = (v.i >= -128 && v.i <= 127) ? 0 : ++vm.boxSerial; return v; }
    if (v.k == VK::F32 || v.k == VK::F64) { v.idx = ++vm.boxSerial; return v; }
    return v;
}

// ---------------------------------------------------------------- caratteri (U+0000-U+00FF esatti, poi regole di base)
// v1.21.0: oltre il latino, il greco e il cirillico anche i blocchi principali come intervalli (DJ7):
// latino esteso aggiuntivo, ebraico, arabo, devanagari, thai, kana, ideogrammi CJK, hangul, larghezza piena.
bool isLetter(char16_t c) {
    if (c < 0x80) return (c >= 'A' && c <= 'Z') || (c >= 'a' && c <= 'z');
    if (c < 0x100) return c == 0xAA || c == 0xB5 || c == 0xBA || (c >= 0xC0 && c != 0xD7 && c != 0xF7);
    if (c >= 0x100 && c <= 0x24F) return true;                  // latino esteso
    if (c >= 0x370 && c <= 0x3FF) return c != 0x37E && c != 0x387 && c != 0x38B && c != 0x38D && c != 0x3A2 && c >= 0x386;   // greco
    if (c >= 0x400 && c <= 0x52F) return c < 0x482 || c >= 0x48A;                   // cirillico e supplemento
    if ((c >= 0x5D0 && c <= 0x5EA) || (c >= 0x5EF && c <= 0x5F2)) return true;     // ebraico
    if ((c >= 0x620 && c <= 0x64A) || c == 0x66E || c == 0x66F || (c >= 0x671 && c <= 0x6D3)) return true;   // arabo
    if ((c >= 0x904 && c <= 0x939) || (c >= 0x958 && c <= 0x961)) return true;      // devanagari
    if (c >= 0xE01 && c <= 0xE30) return true;                                      // thai
    if (c >= 0x1E00 && c <= 0x1EFF) return true;                                    // latino esteso aggiuntivo
    if ((c >= 0x3041 && c <= 0x3096) || (c >= 0x30A1 && c <= 0x30FA)) return true;  // hiragana, katakana
    if ((c >= 0x3400 && c <= 0x4DBF) || (c >= 0x4E00 && c <= 0x9FFF) || (c >= 0xAC00 && c <= 0xD7A3)) return true;   // CJK, hangul
    return (c >= 0xFF21 && c <= 0xFF3A) || (c >= 0xFF41 && c <= 0xFF5A);           // latino a larghezza piena
}
// Valore di una cifra decimale Unicode (Nd) o -1: ASCII, arabo-indiche, devanagari, larghezza piena.
int unicodeDigit(char16_t c) {
    for (char16_t base : {u'0', u'\u0660', u'\u06F0', u'\u0966', u'\u0E50', u'\uFF10'})
        if (c >= base && c <= base + 9) return c - base;
    return -1;
}
bool isDigit(char16_t c) { return unicodeDigit(c) >= 0; }
bool isWhitespace(char16_t c) {
    return c == ' ' || (c >= 0x09 && c <= 0x0D) || (c >= 0x1C && c <= 0x1F) || c == 0x1680 || (c >= 0x2000 && c <= 0x2006) ||
           (c >= 0x2008 && c <= 0x200A) || c == 0x2028 || c == 0x2029 || c == 0x205F || c == 0x3000;
}
bool isUpper(char16_t c) {
    if (c < 0x80) return c >= 'A' && c <= 'Z';
    if (c < 0x100) return c >= 0xC0 && c <= 0xDE && c != 0xD7;
    if (c >= 0x100 && c <= 0x17F) {
        if (c >= 0x179 && c <= 0x17E) return (c & 1) == 1;       // Ź ź Ż ż Ž ž
        return (c & 1) == 0 ? !(c >= 0x138 && c <= 0x148) && c != 0x17E : (c >= 0x139 && c <= 0x148);
    }
    if (c == 0x386 || (c >= 0x388 && c <= 0x38A) || c == 0x38C || c == 0x38E || c == 0x38F) return true;   // greco accentato
    if (c >= 0x391 && c <= 0x3AB) return c != 0x3A2;
    if (c >= 0x400 && c <= 0x42F) return true;
    if ((c >= 0x460 && c <= 0x481) || (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F)) return (c & 1) == 0;   // cirillico esteso
    if (c >= 0x4C1 && c <= 0x4CE) return (c & 1) == 1;
    if (c == 0x4C0) return true;
    if (c >= 0x1E00 && c <= 0x1EFF) return c == 0x1E9E || ((c & 1) == 0 && (c < 0x1E96 || c > 0x1E9F));
    if (c >= 0x2160 && c <= 0x216F) return true;                // numeri romani maiuscoli (Other_Uppercase)
    return c >= 0xFF21 && c <= 0xFF3A;
}
bool isLower(char16_t c) {
    if (c < 0x80) return c >= 'a' && c <= 'z';
    if (c < 0x100) return c == 0xAA || c == 0xB5 || c == 0xBA || (c >= 0xDF && c != 0xF7);
    if (c >= 0x100 && c <= 0x17F) return !isUpper(c);
    if (c == 0x390 || (c >= 0x3AC && c <= 0x3CE)) return true;
    if (c >= 0x430 && c <= 0x45F) return true;
    if ((c >= 0x460 && c <= 0x481) || (c >= 0x48A && c <= 0x4BF) || (c >= 0x4D0 && c <= 0x52F)) return (c & 1) == 1;
    if ((c >= 0x4C1 && c <= 0x4CE)) return (c & 1) == 0;
    if (c == 0x4CF) return true;
    if (c >= 0x1E00 && c <= 0x1EFF) return c != 0x1E9E && ((c & 1) == 1 || (c >= 0x1E96 && c <= 0x1E9F));
    if (c >= 0x2170 && c <= 0x217F) return true;
    return c >= 0xFF41 && c <= 0xFF5A;
}
char16_t toUpperC(char16_t c) {
    if (c >= 'a' && c <= 'z') return static_cast<char16_t>(c - 32);
    if (c == 0xB5) return 0x39C;
    if (c == 0xFF) return 0x178;
    if (c >= 0xE0 && c <= 0xFE && c != 0xF7) return static_cast<char16_t>(c - 32);
    if (c == 0x131) return 'I';                                  // ı
    if (c == 0x17F) return 'S';                                  // ſ
    if (c >= 0x100 && c <= 0x17F && isLower(c) && c != 0x138 && c != 0x149) return static_cast<char16_t>(c - 1);
    if (c == 0x3AC) return 0x386;
    if (c >= 0x3AD && c <= 0x3AF) return static_cast<char16_t>(c - 37);
    if (c == 0x3CC) return 0x38C;
    if (c == 0x3CD || c == 0x3CE) return static_cast<char16_t>(c - 63);
    if (c >= 0x3B1 && c <= 0x3CB && c != 0x3C2) return static_cast<char16_t>(c - 32);
    if (c == 0x3C2) return 0x3A3;
    if (c >= 0x430 && c <= 0x44F) return static_cast<char16_t>(c - 32);
    if (c >= 0x450 && c <= 0x45F) return static_cast<char16_t>(c - 80);
    if (c >= 0x460 && c <= 0x52F && c != 0x4C0 && c != 0x4CF && isLower(c)) return static_cast<char16_t>((c >= 0x4C1 && c <= 0x4CE) ? c - 1 : c - 1);
    if (c == 0x4CF) return 0x4C0;
    if (c == 0x1E9B) return 0x1E60;
    if (c >= 0x1E00 && c <= 0x1EFF && (c & 1) == 1 && (c < 0x1E96 || c > 0x1E9F)) return static_cast<char16_t>(c - 1);
    if (c >= 0x2170 && c <= 0x217F) return static_cast<char16_t>(c - 16);
    if (c >= 0xFF41 && c <= 0xFF5A) return static_cast<char16_t>(c - 32);
    return c;
}
char16_t toLowerC(char16_t c) {
    if (c >= 'A' && c <= 'Z') return static_cast<char16_t>(c + 32);
    if (c >= 0xC0 && c <= 0xDE && c != 0xD7) return static_cast<char16_t>(c + 32);
    if (c == 0x178) return 0xFF;
    if (c >= 0x100 && c <= 0x17F && isUpper(c) && c != 0x130) return static_cast<char16_t>(c + 1);
    if (c == 0x130) return 'i';
    if (c == 0x386) return 0x3AC;
    if (c >= 0x388 && c <= 0x38A) return static_cast<char16_t>(c + 37);
    if (c == 0x38C) return 0x3CC;
    if (c == 0x38E || c == 0x38F) return static_cast<char16_t>(c + 63);
    if (c >= 0x391 && c <= 0x3AB && c != 0x3A2) return static_cast<char16_t>(c + 32);
    if (c >= 0x410 && c <= 0x42F) return static_cast<char16_t>(c + 32);
    if (c >= 0x400 && c <= 0x40F) return static_cast<char16_t>(c + 80);
    if (c == 0x4C0) return 0x4CF;
    if (c >= 0x460 && c <= 0x52F && isUpper(c)) return static_cast<char16_t>(c + 1);
    if (c == 0x1E9E) return 0xDF;
    if (c >= 0x1E00 && c <= 0x1EFF && (c & 1) == 0 && (c < 0x1E96 || c > 0x1E9F)) return static_cast<char16_t>(c + 1);
    if (c >= 0x2160 && c <= 0x216F) return static_cast<char16_t>(c + 16);
    if (c >= 0xFF21 && c <= 0xFF3A) return static_cast<char16_t>(c + 32);
    return c;
}
// String.toUpperCase: le regole speciali piu' comuni del JDK (SpecialCasing): ß -> SS, ŉ -> ʼN, ﬀ...ﬆ -> FF...ST
std::u16string upper(const std::u16string& s) {
    std::u16string r;
    r.reserve(s.size());
    for (char16_t c : s) {
        if (c == 0xDF) { r += u"SS"; continue; }
        if (c == 0x149) { r += u"\u02BCN"; continue; }
        if (c >= 0xFB00 && c <= 0xFB06) {
            static const char16_t* const lig[] = {u"FF", u"FI", u"FL", u"FFI", u"FFL", u"ST", u"ST"};
            r += lig[c - 0xFB00];
            continue;
        }
        r += toUpperC(c);
    }
    return r;
}
std::u16string lower(const std::u16string& s) { std::u16string r = s; for (auto& c : r) c = toLowerC(c); return r; }

// ---------------------------------------------------------------- toString, hashCode, equals, compareTo
std::string toStr(Vm& vm, const Value& v) { return vm.format(v, Dialect::Java); }
std::u16string toStr16(Vm& vm, const Value& v) {
    if (v.holdsObj() && v.o->kind == OK::StrW) return std::u16string(static_cast<StrWObj*>(v.o)->s);
    return utf8To16(toStr(vm, v));
}
namespace {
const Function* userMethod(const InstObj* o, const char* sel) {
    if (!o || !o->cls) return nullptr;
    auto it = o->cls->selectors.find(sel);
    if (it == o->cls->selectors.end() || !it->second || it->second->isNative) return nullptr;
    return it->second;
}
} // namespace
std::int32_t hash(Vm& vm, const Value& v) {
    vm.guardStack();
    switch (v.k) {
    case VK::Null: case VK::Void: return 0;
    case VK::Bool: return v.i ? 1231 : 1237;
    case VK::C16: case VK::I8: case VK::I16: case VK::I32: case VK::U8: case VK::U16: return static_cast<std::int32_t>(v.i);
    case VK::I64: case VK::U32: case VK::U64: { const std::uint64_t b = static_cast<std::uint64_t>(v.i); return static_cast<std::int32_t>(static_cast<std::uint32_t>(b ^ (b >> 32))); }
    case VK::F32: { float f = static_cast<float>(v.d); std::uint32_t b; if (std::isnan(f)) b = 0x7fc00000u; else std::memcpy(&b, &f, 4); return static_cast<std::int32_t>(b); }
    case VK::F64: { double d = v.d; std::uint64_t b; if (std::isnan(d)) b = 0x7ff8000000000000ull; else std::memcpy(&b, &d, 8); return static_cast<std::int32_t>(static_cast<std::uint32_t>(b ^ (b >> 32))); }
    case VK::Fn: return v.f == 1 ? identityHash(v) : static_cast<std::int32_t>(v.i * 31 + 7);
    default: break;
    }
    if (!v.holdsObj()) return 0;
    Obj* o = v.o;
    switch (o->kind) {
    case OK::StrW: {
        StrWObj* s = static_cast<StrWObj*>(o);
        if (!s->hashed) {
            std::uint32_t h = 0;
            for (char16_t c : s->s) h = 31u * h + c;
            s->hash = static_cast<std::int32_t>(h);
            s->hashed = true;
        }
        return s->hash;
    }
    case OK::Inst: {
        InstObj* x = static_cast<InstObj*>(o);
        if (const Function* m = userMethod(x, "hashCode/0")) return static_cast<std::int32_t>(vm.invokeFunction(m, &v, 1, true).integer());
        return identityHash(v);
    }
    case OK::Vec: {
        if (!isJavaList(o)) return identityHash(v);
        std::uint32_t h = 1;
        for (const Value& e : static_cast<VecObj*>(o)->items) h = 31u * h + static_cast<std::uint32_t>(hash(vm, e));
        return static_cast<std::int32_t>(h);
    }
    case OK::Map: {
        MapObj* m = static_cast<MapObj*>(o);
        std::uint32_t h = 0;
        for (std::size_t i = 0; i < m->keys.size(); ++i) {
            if (!m->used[i]) continue;
            if (m->isSet) h += static_cast<std::uint32_t>(hash(vm, m->keys[i]));
            else h += static_cast<std::uint32_t>(hash(vm, m->keys[i]) ^ hash(vm, m->vals[i]));
        }
        return static_cast<std::int32_t>(h);
    }
    case OK::Native: {
        NativeObj* n = static_cast<NativeObj*>(o);
        if (n->nk == NK::JMapEntry && n->slots.size() >= 2) return hash(vm, n->slots[0]) ^ hash(vm, n->slots[1]);
        if (n->nk == NK::JOptional) return n->slots.empty() ? 0 : hash(vm, n->slots[0]);
        return identityHash(v);
    }
    default: return identityHash(v);
    }
}
namespace {
bool sameReal(double a, double b, bool isFloat) {
    if (std::isnan(a) && std::isnan(b)) return true;
    if (isFloat) { float x = static_cast<float>(a), y = static_cast<float>(b); return std::memcmp(&x, &y, 4) == 0; }
    return std::memcmp(&a, &b, 8) == 0;
}
} // namespace
bool equals(Vm& vm, const Value& a, const Value& b) {
    vm.guardStack();
    if (a.isNull()) return b.isNull();
    if (b.isNull()) {
        if (a.holdsObj() && a.o->kind == OK::Inst) {
            const InstObj* x = static_cast<InstObj*>(a.o);
            if (const Function* m = userMethod(x, "equals/1")) { Value args[2] = {a, b}; return vm.truthy(vm.invokeFunction(m, args, 2, true)); }
        }
        return false;
    }
    if (isNum(a.k) || a.k == VK::Bool) {
        if (a.k != b.k) return false;
        if (a.k == VK::F64 || a.k == VK::F32) return sameReal(a.d, b.d, a.k == VK::F32);
        return a.i == b.i;
    }
    if (a.k == VK::Fn) return b.k == VK::Fn && a.f == b.f && (a.f == 0 ? a.i == b.i : a.o == b.o);
    if (!a.holdsObj()) return false;
    Obj* x = a.o;
    if (x->kind == OK::Inst) {
        const InstObj* p = static_cast<InstObj*>(x);
        if (const Function* m = userMethod(p, "equals/1")) { Value args[2] = {a, b}; return vm.truthy(vm.invokeFunction(m, args, 2, true)); }
        return b.holdsObj() && b.o == x;
    }
    if (!b.holdsObj()) return false;
    Obj* y = b.o;
    if (x == y) return true;
    if (x->kind == OK::StrW && y->kind == OK::StrW) return static_cast<StrWObj*>(x)->s == static_cast<StrWObj*>(y)->s;
    if (x->kind == OK::Vec && y->kind == OK::Vec && isJavaList(x) && isJavaList(y)) {
        const auto& p = static_cast<VecObj*>(x)->items;
        const auto& q = static_cast<VecObj*>(y)->items;
        if (p.size() != q.size()) return false;
        for (std::size_t i = 0; i < p.size(); ++i) if (!equals(vm, p[i], q[i])) return false;
        return true;
    }
    if (x->kind == OK::Map && y->kind == OK::Map) {
        MapObj* m = static_cast<MapObj*>(x);
        MapObj* n = static_cast<MapObj*>(y);
        if (m->isSet != n->isSet || m->count != n->count) return false;
        for (std::size_t i = 0; i < m->keys.size(); ++i) {
            if (!m->used[i]) continue;
            const std::int32_t at = javaMapFind(vm, n, m->keys[i]);
            if (at < 0) return false;
            if (!m->isSet && !equals(vm, m->vals[i], n->vals[static_cast<std::size_t>(at)])) return false;
        }
        return true;
    }
    if (x->kind == OK::Native && y->kind == OK::Native) {
        NativeObj* p = static_cast<NativeObj*>(x);
        NativeObj* q = static_cast<NativeObj*>(y);
        if (p->nk == NK::JMapEntry && q->nk == NK::JMapEntry && p->slots.size() >= 2 && q->slots.size() >= 2)
            return equals(vm, p->slots[0], q->slots[0]) && equals(vm, p->slots[1], q->slots[1]);
        if (p->nk == NK::JOptional && q->nk == NK::JOptional)
            return p->slots.empty() == q->slots.empty() && (p->slots.empty() || equals(vm, p->slots[0], q->slots[0]));
    }
    return false;
}
int compare(Vm& vm, const Value& a, const Value& b, const Value* cmp) {
    vm.guardStack();
    if (cmp && cmp->k != VK::Void && !cmp->isNull()) {
        const Value r = call(vm, *cmp, {a, b});
        return static_cast<int>(r.integer());
    }
    if (a.isNull() || b.isNull()) npe(vm, "Cannot invoke \"java.lang.Comparable.compareTo(Object)\" because the value is null");
    if (isNum(a.k) || a.k == VK::Bool) {
        if (!(isNum(b.k) || b.k == VK::Bool)) raise(vm, "ClassCastException", "class " + className(vm, b) + " cannot be cast to class " + className(vm, a));
        if (a.k == VK::F64 || a.k == VK::F32 || b.k == VK::F64 || b.k == VK::F32) {
            const double x = a.num(), y = b.num();
            if (x < y) return -1;
            if (x > y) return 1;
            // Double.compare: -0.0 < 0.0, NaN uguale a se stesso e piu' grande di tutto
            const bool nx = std::isnan(x), ny = std::isnan(y);
            if (nx || ny) return nx == ny ? 0 : nx ? 1 : -1;
            if (x == 0 && y == 0) { const bool sx = std::signbit(x), sy = std::signbit(y); return sx == sy ? 0 : sx ? -1 : 1; }
            return 0;
        }
        return a.i < b.i ? -1 : a.i > b.i ? 1 : 0;
    }
    if (a.holdsObj() && a.o->kind == OK::StrW) {
        if (!b.holdsObj() || b.o->kind != OK::StrW) raise(vm, "ClassCastException", "class " + className(vm, b) + " cannot be cast to class java.lang.String");
        const std::u16string_view s = static_cast<StrWObj*>(a.o)->s;
        const std::u16string_view t = static_cast<StrWObj*>(b.o)->s;
        const std::size_t n = std::min(s.size(), t.size());
        for (std::size_t i = 0; i < n; ++i) if (s[i] != t[i]) return static_cast<int>(s[i]) - static_cast<int>(t[i]);
        return static_cast<int>(s.size()) - static_cast<int>(t.size());
    }
    if (a.holdsObj() && a.o->kind == OK::Inst) {
        const InstObj* x = static_cast<InstObj*>(a.o);
        if (x->cls) {
            auto it = x->cls->selectors.find("compareTo/1");
            if (it != x->cls->selectors.end()) { Value args[2] = {a, b}; return static_cast<int>(vm.invokeFunction(it->second, args, 2, true).integer()); }
        }
    }
    const std::string n = className(vm, a);
    raise(vm, "ClassCastException", "class " + n + " cannot be cast to class java.lang.Comparable (" + n +
          " is in unnamed module of loader 'app'; java.lang.Comparable is in module java.base of loader 'bootstrap')");
}
Value call(Vm& vm, const Value& fn, std::initializer_list<Value> args) {
    if (fn.isNull()) npe(vm, "Cannot invoke a method of a functional interface because the value is null");
    return vm.invoke(fn, args.begin(), static_cast<int>(args.size()));
}
bool isJavaList(const Obj* o) {
    if (!o || o->kind != OK::Vec || !o->type || o->type->k != TK::Native) return o && o->kind == OK::Vec && o->lang == static_cast<std::uint16_t>(Dialect::Java);
    switch (o->type->nk) {
    case NK::JArrayList: case NK::JLinkedList: case NK::JList: case NK::JStack: return true;
    default: return false;
    }
}
bool isJavaMapObj(const Obj* o) { return o && o->kind == OK::Map && !static_cast<const MapObj*>(o)->isSet; }

// ---------------------------------------------------------------- toString degli oggetti
std::string formatRef(Vm& vm, const Value& v) {
    vm.guardStack();
    if (v.k == VK::Fn) return "Main$$Lambda@" + identityHex(v);
    if (!v.holdsObj()) return "null";
    Obj* o = v.o;
    switch (o->kind) {
    case OK::StrW: return utf16To8(static_cast<StrWObj*>(o)->s);
    case OK::StrB: return std::string(static_cast<StrBObj*>(o)->s);
    case OK::Sb: return utf16To8(static_cast<SbObj*>(o)->s);
    case OK::Inst: {
        InstObj* x = static_cast<InstObj*>(o);
        if (x->cls) {
            auto it = x->cls->selectors.find("toString/0");
            if (it != x->cls->selectors.end() && it->second && !it->second->isNative) return vm.utf8(vm.invokeFunction(it->second, &v, 1, true));
            if (x->cls->isException) {
                const Value m = x->nfields > 0 ? x->fields[0] : Value::null();
                std::string msg;
                bool hasMsg = !m.isNull();
                if (const Function* gm = userMethod(x, "getLocalizedMessage/0")) { const Value r = vm.invokeFunction(gm, &v, 1, true); hasMsg = !r.isNull(); msg = hasMsg ? vm.utf8(r) : ""; }
                else if (const Function* gm2 = userMethod(x, "getMessage/0")) { const Value r = vm.invokeFunction(gm2, &v, 1, true); hasMsg = !r.isNull(); msg = hasMsg ? vm.utf8(r) : ""; }
                else if (hasMsg) msg = vm.utf8(m);
                return javaName(x->cls) + (hasMsg ? ": " + msg : "");
            }
            // Object.toString(): getClass().getName() + "@" + Integer.toHexString(hashCode()) (anche quello dell'utente)
            if (const Function* hc = userMethod(x, "hashCode/0")) {
                const Value h = vm.invokeFunction(hc, &v, 1, true);
                char b[16];
                std::snprintf(b, sizeof b, "%x", static_cast<unsigned>(static_cast<std::uint32_t>(h.i)));
                return javaName(x->cls) + "@" + b;
            }
        }
        return javaName(x->cls) + "@" + identityHex(v);
    }
    case OK::Array: return arrayCode(static_cast<ArrayObj*>(o)->elem) + "@" + identityHex(v);
    case OK::Closure: return "Main$$Lambda@" + identityHex(v);
    case OK::Vec: {
        VecObj* vv = static_cast<VecObj*>(o);
        std::string s = "[";
        std::vector<Value> items(vv->items.begin(), vv->items.end());
        for (std::size_t i = 0; i < items.size(); ++i) {
            if (i) s += ", ";
            s += items[i].holdsObj() && items[i].o == o ? "(this Collection)" : toStr(vm, items[i]);
        }
        return s + "]";
    }
    case OK::Map: {
        MapObj* m = static_cast<MapObj*>(o);
        std::string s = m->isSet ? "[" : "{";
        bool first = true;
        for (std::uint32_t cell : javaMapOrder(vm, m)) {
            if (!first) s += ", ";
            first = false;
            const Value k = m->keys[cell];
            s += k.holdsObj() && k.o == o ? (m->isSet ? "(this Collection)" : "(this Map)") : toStr(vm, k);
            if (!m->isSet) {
                const Value val = m->vals[cell];
                s += "=" + (val.holdsObj() && val.o == o ? std::string("(this Map)") : toStr(vm, val));
            }
        }
        return s + (m->isSet ? "]" : "}");
    }
    case OK::Native: {
        NativeObj* n = static_cast<NativeObj*>(o);
        switch (n->nk) {
        case NK::JMapEntry: return n->slots.size() >= 2 ? toStr(vm, javaEntryKey(vm, n)) + "=" + toStr(vm, javaEntryValue(vm, n)) : "=";
        case NK::JOptional: return n->slots.empty() ? "Optional.empty" : "Optional[" + toStr(vm, n->slots[0]) + "]";
        case NK::JCollection: return javaViewToString(vm, n);
        case NK::JStringJoiner: return javaJoinerText(vm, n);
        case NK::JRandom: return "java.util.Random@" + identityHex(v);
        case NK::JClass: return std::string(n->state.size() > 2 && n->state[2] == 1 ? "interface " : "class ") + (n->slots.empty() ? std::string("?") : vm.utf8(n->slots[0]));
        default: return std::string(nativeJavaName(n->nk)) + "@" + identityHex(v);
        }
    }
    case OK::File: return std::string(o->type && o->type->k == TK::Native ? nativeJavaName(o->type->nk) : "java.io.PrintStream") + "@" + identityHex(v);
    default: return "java.lang.Object@" + identityHex(v);
    }
}

// ---------------------------------------------------------------- java.util.Formatter
namespace {
std::string group3(const std::string& digits) {
    std::string out;
    const std::size_t n = digits.size();
    for (std::size_t i = 0; i < n; ++i) {
        out += digits[i];
        const std::size_t left = n - 1 - i;
        if (left > 0 && left % 3 == 0) out += ',';
    }
    return out;
}
// Cifre decimali di |d| (quelle di Double.toString) e l'esponente: d = 0.D1D2... * 10^exp
void shortestDigits(double d, bool isFloat, std::string& digits, int& exp10) {
    char buf[64];
    int prec = 1;
    const float f = static_cast<float>(d);
    for (; prec <= 17; ++prec) {
        std::snprintf(buf, sizeof buf, "%.*e", prec - 1, d);
        if (isFloat ? std::strtof(buf, nullptr) == f : std::strtod(buf, nullptr) == d) break;
    }
    std::string s = buf;
    const std::size_t e = s.find('e');
    std::string mant = s.substr(0, e);
    const int ex = std::atoi(s.c_str() + e + 1);
    if (!mant.empty() && mant[0] == '-') mant.erase(0, 1);
    digits.clear();
    for (char c : mant) if (c != '.') digits += c;
    while (digits.size() > 1 && digits.back() == '0') digits.pop_back();
    exp10 = ex + 1;
}
// Arrotondamento HALF_UP delle cifre a `keep` cifre (keep puo' essere <= 0)
void roundDigits(std::string& digits, int& exp10, int keep) {
    if (keep < 0) { digits = "0"; exp10 = 1; return; }
    if (static_cast<int>(digits.size()) <= keep) return;
    const bool up = digits[static_cast<std::size_t>(keep)] >= '5';
    digits.resize(static_cast<std::size_t>(keep));
    if (up) {
        int i = keep - 1;
        while (i >= 0) {
            if (digits[static_cast<std::size_t>(i)] == '9') { digits[static_cast<std::size_t>(i)] = '0'; --i; continue; }
            ++digits[static_cast<std::size_t>(i)];
            break;
        }
        if (i < 0) { digits.insert(digits.begin(), '1'); ++exp10; }
    }
    if (digits.empty()) { digits = "0"; exp10 = 1; }
}
std::string fixedJava(double a, bool isFloat, int prec) {
    if (a == 0) return prec > 0 ? "0." + std::string(static_cast<std::size_t>(prec), '0') : "0";
    std::string dg;
    int ex = 0;
    shortestDigits(a, isFloat, dg, ex);
    roundDigits(dg, ex, ex + prec);
    if (dg == "0") ex = 1;
    std::string intPart, frac;
    if (ex <= 0) { intPart = "0"; frac = std::string(static_cast<std::size_t>(-ex), '0') + dg; }
    else if (static_cast<int>(dg.size()) <= ex) { intPart = dg + std::string(static_cast<std::size_t>(ex) - dg.size(), '0'); }
    else { intPart = dg.substr(0, static_cast<std::size_t>(ex)); frac = dg.substr(static_cast<std::size_t>(ex)); }
    if (static_cast<int>(frac.size()) < prec) frac += std::string(static_cast<std::size_t>(prec) - frac.size(), '0');
    frac.resize(static_cast<std::size_t>(prec));
    return prec > 0 ? intPart + "." + frac : intPart;
}
std::string sciJava(double a, bool isFloat, int prec, bool upperE) {
    std::string dg;
    int ex = 0;
    if (a == 0) { dg = "0"; ex = 1; }
    else { shortestDigits(a, isFloat, dg, ex); roundDigits(dg, ex, prec + 1); }
    std::string m = dg.substr(0, 1);
    std::string frac = dg.size() > 1 ? dg.substr(1) : std::string();
    if (static_cast<int>(frac.size()) < prec) frac += std::string(static_cast<std::size_t>(prec) - frac.size(), '0');
    frac.resize(static_cast<std::size_t>(prec));
    const int e = a == 0 ? 0 : ex - 1;
    char eb[16];
    std::snprintf(eb, sizeof eb, "%c%c%02d", upperE ? 'E' : 'e', e < 0 ? '-' : '+', e < 0 ? -e : e);
    return m + (prec > 0 ? "." + frac : std::string()) + eb;
}
[[noreturn]] void badConv(Vm& vm, char conv, const Value& v) {
    raise(vm, "IllegalFormatConversionException", std::string(1, conv) + " != " + className(vm, v));
}
// v1.21.0: le specifiche come nel java.util.Formatter del JDK 21. Prima si leggono e si controllano
// tutte (flag ripetuti o incompatibili, larghezza e precisione non ammesse, numeri fuori dall'int),
// poi si stampano con gli argomenti: gli errori di forma vengono prima di quelli degli argomenti.
enum : unsigned { FLeft = 1, FUpper = 2, FAlt = 4, FPlus = 8, FSpace = 16, FZero = 32, FGroup = 64, FParen = 128, FPrev = 256 };
struct FmtSpec {
    std::size_t lit0{0}, lit1{0};    // testo fisso prima della specifica
    char c{0};                       // conversione (minuscola; 0 = solo testo)
    int index{0};                    // 0 ordinario, -1 '<', -2 testo (%% e %n), >0 esplicito (da 1)
    unsigned f{0};
    int width{-1}, prec{-1};
    bool dt{false};                  // data e ora (%tY): c e' la lettera dopo t/T, non abbassata
};
unsigned flagBit(char ch) {
    switch (ch) {
    case '-': return FLeft; case '#': return FAlt; case '+': return FPlus; case ' ': return FSpace;
    case '0': return FZero; case ',': return FGroup; case '(': return FParen; case '<': return FPrev;
    default: return 0;
    }
}
std::string flagsText(unsigned f) {                      // Flags.toString(): ordine fisso
    std::string s;
    const std::pair<unsigned, char> order[] = {{FLeft, '-'}, {FUpper, '^'}, {FAlt, '#'}, {FPlus, '+'}, {FSpace, ' '},
                                               {FZero, '0'}, {FGroup, ','}, {FParen, '('}, {FPrev, '<'}};
    for (const auto& [b, ch] : order) if (f & b) s += ch;
    return s;
}
std::string specText(const FmtSpec& sp) {                // FormatSpecifier.toString()
    std::string t = "%" + flagsText(sp.f & ~FUpper);
    if (sp.index > 0) t += std::to_string(sp.index) + "$";
    if (sp.width != -1) t += std::to_string(sp.width);
    if (sp.prec != -1) t += "." + std::to_string(sp.prec);
    if (sp.dt) t += (sp.f & FUpper) ? 'T' : 't';
    t += (sp.f & FUpper) ? static_cast<char>(std::toupper(static_cast<unsigned char>(sp.c))) : sp.c;
    return t;
}
void badFlags(Vm& vm, const FmtSpec& sp, std::initializer_list<unsigned> bad) {
    for (unsigned b : bad)
        if (sp.f & b) raise(vm, "FormatFlagsConversionMismatchException", std::string("Conversion = ") + sp.c + ", Flags = " + flagsText(b));
}
[[noreturn]] void missingWidth(Vm& vm, const FmtSpec& sp) { raise(vm, "MissingFormatWidthException", specText(sp)); }
[[noreturn]] void illegalFlags(Vm& vm, unsigned f) { raise(vm, "IllegalFormatFlagsException", "Flags = '" + flagsText(f) + "'"); }
// Integer.parseInt delle cifre: -1 se il numero non sta in un int
int fmtInt(const std::string& s, std::size_t a, std::size_t b) {
    std::int64_t n = 0;
    for (std::size_t k = a; k < b; ++k) { n = n * 10 + (s[k] - '0'); if (n > 0x7FFFFFFF) return -1; }
    return static_cast<int>(n);
}
bool isDigitC(char ch) { return ch >= '0' && ch <= '9'; }
bool isConvChar(char ch) { return (ch >= 'a' && ch <= 'z') || (ch >= 'A' && ch <= 'Z') || ch == '%'; }
void checkNumeric(Vm& vm, const FmtSpec& sp) {
    if (sp.width == -1 && (sp.f & (FLeft | FZero))) missingWidth(vm, sp);
    if (((sp.f & FPlus) && (sp.f & FSpace)) || ((sp.f & FLeft) && (sp.f & FZero))) illegalFlags(vm, sp.f);
}
std::vector<FmtSpec> parseFormat(Vm& vm, const std::string& fmt) {
    std::vector<FmtSpec> out;
    const std::size_t max = fmt.size();
    std::size_t i = 0;
    while (i < max) {
        FmtSpec sp;
        sp.lit0 = i;
        const std::size_t pct = fmt.find('%', i);
        if (pct == std::string::npos) { sp.lit1 = max; out.push_back(sp); break; }
        sp.lit1 = pct;
        i = pct + 1;
        if (i >= max) raise(vm, "UnknownFormatConversionException", "Conversion = '%'");
        const char first = fmt[i];
        // %[indice$][flag][larghezza][.precisione][t]conversione; se la forma non torna l'errore
        // nomina il carattere dopo il %
        std::size_t k = i, a1 = i, fl0, fl1, w0, w1, p0 = 0, p1 = 0;
        bool hasIndex = false, hasPrec = false, dt = false;
        if (isDigitC(first)) {
            std::size_t e = k;
            while (e < max && isDigitC(fmt[e])) ++e;
            if (e < max && fmt[e] == '$') { hasIndex = true; a1 = e; k = e + 1; }
        }
        fl0 = k;
        while (k < max && flagBit(fmt[k])) ++k;
        fl1 = w0 = k;
        while (k < max && isDigitC(fmt[k])) ++k;
        w1 = k;
        if (k + 1 < max && fmt[k] == '.' && isDigitC(fmt[k + 1])) {
            hasPrec = true;
            p0 = ++k;
            while (k < max && isDigitC(fmt[k])) ++k;
            p1 = k;
        }
        if (k + 1 < max && (fmt[k] == 't' || fmt[k] == 'T') && isConvChar(fmt[k + 1])) { dt = true; ++k; }
        if (k >= max || !isConvChar(fmt[k])) raise(vm, "UnknownFormatConversionException", std::string("Conversion = '") + first + "'");
        const char conv = fmt[k];
        i = k + 1;
        if (hasIndex) {
            const int idx = fmtInt(fmt, sp.lit1 + 1, a1);
            if (idx < 0) raise(vm, "IllegalFormatArgumentIndexException", "Format argument index: (not representable as int)");
            if (idx == 0) raise(vm, "IllegalFormatArgumentIndexException", "Illegal format argument index = 0");
            sp.index = idx;
        }
        for (std::size_t q = fl0; q < fl1; ++q) {
            const unsigned b = flagBit(fmt[q]);
            if (sp.f & b) raise(vm, "DuplicateFormatFlagsException", std::string("Flags = '") + fmt[q] + "'");
            sp.f |= b;
        }
        if (sp.f & FPrev) sp.index = -1;
        if (w1 > w0 && (sp.width = fmtInt(fmt, w0, w1)) < 0) raise(vm, "IllegalFormatWidthException", "-2147483648");
        if (hasPrec && (sp.prec = fmtInt(fmt, p0, p1)) < 0) raise(vm, "IllegalFormatPrecisionException", "-2147483648");
        if (dt) {                                        // checkDateTime
            sp.dt = true;
            sp.c = conv;
            if (fmt[k - 1] == 'T') sp.f |= FUpper;
            if (sp.prec != -1) raise(vm, "IllegalFormatPrecisionException", std::to_string(sp.prec));
            if (!std::strchr("HIklMNLQpsSTzZaAbBCdehjmyYrRcDF", conv)) raise(vm, "UnknownFormatConversionException", std::string("Conversion = 't") + conv + "'");
            badFlags(vm, sp, {FAlt, FPlus, FSpace, FZero, FGroup, FParen});
            if (sp.width == -1 && (sp.f & FLeft)) missingWidth(vm, sp);
            out.push_back(sp);
            continue;
        }
        if (!std::strchr("bBhHsScCdoxXeEfgGaAn%", conv)) raise(vm, "UnknownFormatConversionException", std::string("Conversion = '") + conv + "'");
        sp.c = conv;
        if (std::isupper(static_cast<unsigned char>(conv))) { sp.f |= FUpper; sp.c = static_cast<char>(std::tolower(static_cast<unsigned char>(conv))); }
        if (sp.c == 'n' || sp.c == '%') sp.index = -2;
        switch (sp.c) {
        case 'b': case 'h': case 's':                    // checkGeneral
            if (sp.c != 's' && (sp.f & FAlt)) badFlags(vm, sp, {FAlt});
            if (sp.width == -1 && (sp.f & FLeft)) missingWidth(vm, sp);
            badFlags(vm, sp, {FPlus, FSpace, FZero, FGroup, FParen});
            break;
        case 'c':                                        // checkCharacter
            if (sp.prec != -1) raise(vm, "IllegalFormatPrecisionException", std::to_string(sp.prec));
            badFlags(vm, sp, {FAlt, FPlus, FSpace, FZero, FGroup, FParen});
            if (sp.width == -1 && (sp.f & FLeft)) missingWidth(vm, sp);
            break;
        case 'd': case 'o': case 'x':                    // checkInteger
            checkNumeric(vm, sp);
            if (sp.prec != -1) raise(vm, "IllegalFormatPrecisionException", std::to_string(sp.prec));
            if (sp.c == 'd') badFlags(vm, sp, {FAlt}); else badFlags(vm, sp, {FGroup});
            break;
        case 'e': case 'f': case 'g': case 'a':          // checkFloat
            checkNumeric(vm, sp);
            if (sp.c == 'a') badFlags(vm, sp, {FParen, FGroup});
            else if (sp.c == 'e') badFlags(vm, sp, {FGroup});
            else if (sp.c == 'g') badFlags(vm, sp, {FAlt});
            break;
        default:                                         // checkText: %% e %n
            if (sp.prec != -1) raise(vm, "IllegalFormatPrecisionException", std::to_string(sp.prec));
            if (sp.c == '%') {
                if (sp.f != FLeft && sp.f != 0) illegalFlags(vm, sp.f);
                if (sp.width == -1 && (sp.f & FLeft)) missingWidth(vm, sp);
            } else {
                if (sp.width != -1) raise(vm, "IllegalFormatWidthException", std::to_string(sp.width));
                if (sp.f != 0) illegalFlags(vm, sp.f);
            }
            break;
        }
        out.push_back(sp);
    }
    return out;
}
// localizedMagnitude del JDK (Locale en_US): cifre con i separatori delle migliaia e gli zeri
// davanti fino a width (contando quello che c'e' gia' in sb, cioe' il segno)
void magnitude(std::string& sb, const std::string& value, unsigned f, int width) {
    const std::size_t begin = sb.size();
    const std::size_t dot = std::min(value.find('.'), value.size());
    sb += (f & FGroup) ? group3(value.substr(0, dot)) : value.substr(0, dot);
    sb += value.substr(dot);
    if (width != -1 && (f & FZero) && static_cast<int>(sb.size()) < width)
        sb.insert(begin, static_cast<std::size_t>(width) - sb.size(), '0');
}
int adjustWidth(int width, unsigned f, bool neg) { return width != -1 && neg && (f & FParen) ? width - 1 : width; }
void leadingSign(std::string& sb, unsigned f, bool neg) {
    if (!neg) { if (f & FPlus) sb += '+'; else if (f & FSpace) sb += ' '; }
    else sb += (f & FParen) ? '(' : '-';
}
// Double.toHexString senza "0x" e senza segno (d >= 0 finito)
std::string hexText(double d) {
    if (d == 0) return "0.0p0";
    std::uint64_t bits;
    std::memcpy(&bits, &d, sizeof bits);
    const bool sub = ((bits >> 52) & 0x7FF) == 0;
    char b[24];
    std::snprintf(b, sizeof b, "%013llx", static_cast<unsigned long long>(bits & 0x000FFFFFFFFFFFFFull));
    std::string sg = b;
    while (sg.size() > 1 && sg.back() == '0') sg.pop_back();
    const int e = sub ? -1022 : static_cast<int>((bits >> 52) & 0x7FF) - 1023;
    return std::string(sub ? "0." : "1.") + sg + "p" + std::to_string(e);
}
// hexDouble del Formatter: cifre esadecimali arrotondate (al pari) a prec, i subnormali normalizzati
std::string hexDouble(double d, int prec) {
    if (d == 0 || prec == 0 || prec >= 13) return hexText(d);
    std::uint64_t bits;
    std::memcpy(&bits, &d, sizeof bits);
    const bool subnormal = ((bits >> 52) & 0x7FF) == 0;
    if (subnormal) { d *= 0x1p54; std::memcpy(&bits, &d, sizeof bits); }
    const int shift = 53 - (1 + prec * 4);
    std::uint64_t sig = (bits & 0x7FFFFFFFFFFFFFFFull) >> shift;
    const std::uint64_t rest = bits & ~(~0ull << shift);
    const bool leastZero = (sig & 1) == 0;
    const bool round = ((1ull << (shift - 1)) & rest) != 0;
    const bool sticky = shift > 1 && (~(1ull << (shift - 1)) & rest) != 0;
    if ((leastZero && round && sticky) || (!leastZero && round)) ++sig;
    const std::uint64_t nb = sig << shift;
    double r;
    std::memcpy(&r, &nb, sizeof r);
    if (std::isinf(r)) return "1.0p1024";
    std::string res = hexText(r);
    if (!subnormal) return res;
    const std::size_t idx = res.find('p');
    return res.substr(0, idx) + "p" + std::to_string(std::atoi(res.c_str() + idx + 1) - 54);
}
void addZeros(std::string& sb, int prec) {               // cifre dopo il punto fino a prec
    const std::size_t dot = sb.find('.');
    const int have = dot == std::string::npos ? 0 : static_cast<int>(sb.size() - dot - 1);
    if (have >= prec) return;
    if (dot == std::string::npos) sb += '.';
    sb.append(static_cast<std::size_t>(prec - have), '0');
}
std::string codePointText(Vm& vm, const Value& v) {
    if (v.k == VK::C16) return utf16To8(std::u16string(1, static_cast<char16_t>(v.i)));
    const std::int64_t cp = v.i;
    if (cp < 0 || cp > 0x10FFFF) {
        char b[24];
        std::snprintf(b, sizeof b, "0x%x", static_cast<unsigned>(static_cast<std::uint32_t>(cp)));
        raise(vm, "IllegalFormatCodePointException", std::string("Code point = ") + b);
    }
    std::u16string w;
    if (cp >= 0x10000) { w += static_cast<char16_t>(0xD800 + ((cp - 0x10000) >> 10)); w += static_cast<char16_t>(0xDC00 + ((cp - 0x10000) & 0x3FF)); }
    else w += static_cast<char16_t>(cp);
    return utf16To8(w);
}
} // namespace
std::string format(Vm& vm, const std::u16string& fmtW, const Value* args, int argc) {
    const std::string fmt = utf16To8(fmtW);
    const std::vector<FmtSpec> specs = parseFormat(vm, fmt);
    std::string out;
    int lasto = -1, last = -1;
    for (const FmtSpec& sp : specs) {
        out.append(fmt, sp.lit0, sp.lit1 - sp.lit0);
        if (!sp.c) continue;
        if (sp.c == 'n') { out += '\n'; continue; }
        std::string s;
        bool general = false;                            // b, h, s: la precisione tronca il testo
        if (sp.c == '%') s = "%";
        else {
            int ai;
            if (sp.index == -1) {
                if (last < 0 || last > argc - 1) raise(vm, "MissingFormatArgumentException", "Format specifier '" + specText(sp) + "'");
                ai = last;
            } else if (sp.index == 0) {
                last = ++lasto;
                if (lasto > argc - 1) raise(vm, "MissingFormatArgumentException", "Format specifier '" + specText(sp) + "'");
                ai = lasto;
            } else {
                last = sp.index - 1;
                if (last > argc - 1) raise(vm, "MissingFormatArgumentException", "Format specifier '" + specText(sp) + "'");
                ai = last;
            }
            const Value& v = args[ai];
            if (sp.dt) {                                 // printDateTime: solo null o un tipo sbagliato
                if (v.isNull()) { s = "null"; general = true; }
                else if (v.k == VK::I64) raise(vm, "UnsupportedOperationException", "%t" + std::string(1, sp.c) + ": date e ore di Formatter non supportate sulla PicoCalc");
                else badConv(vm, sp.c, v);
            } else switch (sp.c) {
            case 'b': general = true; s = v.isNull() ? "false" : v.k == VK::Bool ? (v.i ? "true" : "false") : "true"; break;
            case 'h': {
                general = true;
                if (v.isNull()) { s = "null"; general = true; break; }   // print(String): anche la precisione
                char b[16];
                std::snprintf(b, sizeof b, "%x", static_cast<unsigned>(hash(vm, v)));
                s = b;
                break;
            }
            case 's':
                general = true;
                if (sp.f & FAlt) badFlags(vm, sp, {FAlt});   // nessuna classe Formattable
                s = toStr(vm, v);
                break;
            case 'c':
                if (v.isNull()) { s = "null"; general = true; break; }   // print(String): anche la precisione
                if (v.k != VK::C16 && v.k != VK::I8 && v.k != VK::I16 && v.k != VK::I32) badConv(vm, sp.c, v);
                s = codePointText(vm, v);
                break;
            case 'd': case 'o': case 'x': {
                if (v.isNull()) { s = "null"; general = true; break; }   // print(String): anche la precisione
                if (v.k != VK::I8 && v.k != VK::I16 && v.k != VK::I32 && v.k != VK::I64) badConv(vm, sp.c, v);
                if (sp.c == 'd') {
                    const bool neg = v.i < 0;
                    const std::uint64_t mag = neg ? 0u - static_cast<std::uint64_t>(v.i) : static_cast<std::uint64_t>(v.i);
                    leadingSign(s, sp.f, neg);
                    magnitude(s, std::to_string(mag), sp.f, adjustWidth(sp.width, sp.f, neg));
                    if (neg && (sp.f & FParen)) s += ')';
                } else {
                    badFlags(vm, sp, {FParen, FSpace, FPlus});
                    std::uint64_t u = static_cast<std::uint64_t>(v.i);
                    if (v.k == VK::I32) u &= 0xFFFFFFFFull; else if (v.k == VK::I16) u &= 0xFFFFull; else if (v.k == VK::I8) u &= 0xFFull;
                    char b[32];
                    std::snprintf(b, sizeof b, sp.c == 'o' ? "%llo" : "%llx", static_cast<unsigned long long>(u));
                    const std::string digits = b;
                    const int len = static_cast<int>(digits.size()) + ((sp.f & FAlt) ? (sp.c == 'o' ? 1 : 2) : 0);
                    if (sp.f & FAlt) s += sp.c == 'o' ? "0" : "0x";
                    if ((sp.f & FZero) && sp.width > len) s.append(static_cast<std::size_t>(sp.width - len), '0');
                    s += digits;
                }
                break;
            }
            case 'e': case 'f': case 'g': case 'a': {
                if (v.isNull()) { s = "null"; general = true; break; }   // print(String): anche la precisione
                if (v.k != VK::F64 && v.k != VK::F32) badConv(vm, sp.c, v);
                const double d = v.d;
                const bool isF = false;                  // il JDK formatta un float come il double che vale
                if (std::isnan(d)) { s = "NaN"; break; }
                const bool neg = std::signbit(d);
                const double a = std::fabs(d);
                leadingSign(s, sp.f, neg);
                if (std::isinf(d)) s += "Infinity";
                else if (sp.c == 'a') {
                    const int p = sp.prec == -1 ? 0 : sp.prec == 0 ? 1 : sp.prec;
                    const std::string hs = hexDouble(a, p);
                    s += "0x";
                    if (sp.f & FZero) {                  // gli zeri contano la stringa prima di addZeros (come il JDK)
                        const int lead = ((sp.f & (FSpace | FPlus)) || neg) ? 3 : 2;
                        const int z = sp.width - static_cast<int>(hs.size()) - lead;
                        if (z > 0) s.append(static_cast<std::size_t>(z), '0');
                    }
                    const std::size_t idx = hs.find('p');
                    std::string va = hs.substr(0, idx);
                    if (p != 0) addZeros(va, p);
                    s += va + "p" + hs.substr(idx + 1);
                } else {
                    std::string mant, exp;               // mantissa ed esponente ("+05", "-10")
                    int p = sp.prec == -1 ? 6 : sp.prec;
                    if (sp.c == 'f') {
                        mant = fixedJava(a, isF, p);
                        if ((sp.f & FAlt) && p == 0) mant += '.';
                    } else if (sp.c == 'e') {
                        const std::string t = sciJava(a, isF, p, false);
                        const std::size_t e = t.find('e');
                        mant = t.substr(0, e);
                        exp = t.substr(e + 1);
                        if ((sp.f & FAlt) && p == 0) mant += '.';
                    } else {
                        if (sp.prec == 0) p = 1;
                        // dopo l'arrotondamento a p cifre: decimale se 10^-4 <= m < 10^p
                        std::string dg;
                        int ex = 1;
                        if (a != 0) { shortestDigits(a, isF, dg, ex); roundDigits(dg, ex, p); }
                        const double m = a == 0 ? 0 : std::pow(10.0, ex - 1);
                        if (a == 0 || (m >= 1e-4 && ex <= p)) mant = fixedJava(a, isF, a == 0 ? p - 1 : std::max(0, p - ex));
                        else {
                            const std::string t = sciJava(a, isF, p - 1, false);
                            const std::size_t e = t.find('e');
                            mant = t.substr(0, e);
                            exp = t.substr(e + 1);
                        }
                    }
                    int w = sp.width;
                    if (w != -1) w = adjustWidth(exp.empty() ? w : w - static_cast<int>(exp.size()) - 1, sp.f, neg);
                    magnitude(s, mant, sp.f, w);
                    if (!exp.empty()) s += "e" + exp;
                }
                if (neg && (sp.f & FParen)) s += ')';
                break;
            }
            default: break;
            }
        }
        if (general && sp.prec >= 0) {
            const std::u16string w = utf8To16(s);
            if (static_cast<int>(w.size()) > sp.prec) s = utf16To8(w.substr(0, static_cast<std::size_t>(sp.prec)));
        }
        if (sp.f & FUpper) s = utf16To8(upper(utf8To16(s)));
        const int len = static_cast<int>(utf8To16(s).size());
        if (sp.width > len) s = (sp.f & FLeft) ? s + std::string(static_cast<std::size_t>(sp.width - len), ' ') : std::string(static_cast<std::size_t>(sp.width - len), ' ') + s;
        out += s;
    }
    return out;
}
// format/printf/formatted con il formato nell'argomento fmtArg: un solo array di riferimenti dopo il
// formato e' l'array dei varargs (String.format(f, args) con Object[] args), come in javac
std::string formatCall(Vm& vm, const NativeCall& c, int fmtArg) {
    const int from = fmtArg + 1;
    const std::u16string fmt = text(vm, c.args[fmtArg]);
    if (c.argc == from + 1 && c.args[from].holdsObj() && c.args[from].o->kind == OK::Array) {
        const ArrayObj* a = static_cast<ArrayObj*>(c.args[from].o);
        if (!a->elem || a->elem->boxed || (!isNumeric(a->elem) && a->elem->k != TK::Bool)) {
            std::vector<Value> items;                    // radici fino alla fine dell'istruzione: un toString()
            items.reserve(a->count);                     // dell'utente potrebbe togliere un elemento dall'array
            for (std::uint32_t i = 0; i < a->count; ++i) {
                items.push_back(a->get(i));
                if (items.back().holdsObj()) vm.root(items.back().o);
            }
            return format(vm, fmt, items.data(), static_cast<int>(items.size()));
        }
    }
    return format(vm, fmt, c.args + from, c.argc - from);
}
} // namespace jv

using namespace jv;

namespace {
// ================================================================ argomenti
inline std::int32_t i32a(const NativeCall& c, int i) { return static_cast<std::int32_t>(c.args[i].i); }
Value s16(Vm& vm, const std::u16string& s) { return jstr(vm, s); }
[[noreturn]] void sioobe(Vm& vm, std::int64_t index, std::size_t length) {
    raise(vm, "StringIndexOutOfBoundsException", "Index " + std::to_string(index) + " out of bounds for length " + std::to_string(length));
}
[[noreturn]] void sioobeRange(Vm& vm, std::int64_t b, std::int64_t e, std::size_t length) {
    raise(vm, "StringIndexOutOfBoundsException", "Range [" + std::to_string(b) + ", " + std::to_string(e) + ") out of bounds for length " + std::to_string(length));
}
[[noreturn]] void begEnd(Vm& vm, std::int64_t b, std::int64_t e, std::size_t length) {
    raise(vm, "StringIndexOutOfBoundsException", "begin " + std::to_string(b) + ", end " + std::to_string(e) + ", length " + std::to_string(length));
}
std::size_t find16(const std::u16string& s, const std::u16string& t, std::int64_t from) {
    if (from < 0) from = 0;
    if (static_cast<std::size_t>(from) > s.size()) return std::u16string::npos;
    return s.find(t, static_cast<std::size_t>(from));
}

// ================================================================ System e PrintStream
void sysOut(Vm& vm, NativeCall& c) { FileObj* f = vm.stdStream(1); f->type = c.type ? c.type : f->type; c.ret = Value::ref(f); }
void sysErr(Vm& vm, NativeCall& c) { c.ret = Value::ref(vm.stdStream(2)); }
void sysIn(Vm& vm, NativeCall& c) { c.ret = Value::ref(vm.stdStream(0)); }
void sysExit(Vm&, NativeCall& c) { throw ProgramExit{i32a(c, 0)}; }
void sysMillis(Vm& vm, NativeCall& c) { c.ret = Value::i64(static_cast<std::int64_t>(vm.host().millis())); }
void sysNanos(Vm& vm, NativeCall& c) { c.ret = Value::i64(static_cast<std::int64_t>(vm.host().millis()) * 1000000); }
void sysLineSep(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, "\n"); }
void sysIdHash(Vm&, NativeCall& c) { c.ret = Value::i32(c.args[0].isNull() ? 0 : identityHash(c.args[0])); }
void sysGc(Vm& vm, NativeCall&) { vm.heap().collect(); }
void sysArraycopy(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull() || c.args[2].isNull()) npe(vm, "Cannot invoke \"Object.getClass()\" because the array is null");
    ArrayObj* s = arrayArg(vm, c.args[0]);
    ArrayObj* d = arrayArg(vm, c.args[2]);
    const std::int64_t sp = I(c, 1), dp = I(c, 3), n = I(c, 4);
    if (sp < 0 || dp < 0 || n < 0 || sp + n > s->count || dp + n > d->count) {
        std::string msg;
        if (n < 0) msg = "arraycopy: length " + std::to_string(n) + " is negative";
        else if (sp < 0) msg = "arraycopy: source index " + std::to_string(sp) + " out of bounds for " + simpleName(vm, c.args[0]).substr(0, simpleName(vm, c.args[0]).find('[')) + "[" + std::to_string(s->count) + "]";
        else if (dp < 0) msg = "arraycopy: destination index " + std::to_string(dp) + " out of bounds for " + simpleName(vm, c.args[2]).substr(0, simpleName(vm, c.args[2]).find('[')) + "[" + std::to_string(d->count) + "]";
        else if (sp + n > s->count) msg = "arraycopy: last source index " + std::to_string(sp + n) + " out of bounds for " + simpleName(vm, c.args[0]).substr(0, simpleName(vm, c.args[0]).find('[')) + "[" + std::to_string(s->count) + "]";
        else msg = "arraycopy: last destination index " + std::to_string(dp + n) + " out of bounds for " + simpleName(vm, c.args[2]).substr(0, simpleName(vm, c.args[2]).find('[')) + "[" + std::to_string(d->count) + "]";
        raise(vm, "ArrayIndexOutOfBoundsException", msg);
    }
    std::vector<Value> tmp;
    for (std::int64_t k = 0; k < n; ++k) tmp.push_back(s->get(static_cast<std::uint32_t>(sp + k)));
    for (std::int64_t k = 0; k < n; ++k) d->set(static_cast<std::uint32_t>(dp + k), tmp[static_cast<std::size_t>(k)]);
}
// uscita di un PrintStream/PrintWriter: console o file
void outText(Vm& vm, const Value& stream, const std::string& s) {
    FileObj* f = fileArg(vm, stream);
    if (f->console) { conOut(vm, f == vm.stdStream(2) ? 2 : 1, s); return; }
    if (!f->open) return;                                // PrintWriter chiuso: come il JDK, niente
    filePut(vm, f, s);
}
std::string printed(Vm& vm, const Value& v) {
    if (v.holdsObj() && v.o->kind == OK::Array) {
        ArrayObj* a = static_cast<ArrayObj*>(v.o);
        if (a->elem && a->elem->k == TK::C16 && !a->elem->boxed) {
            std::u16string s;
            for (std::uint32_t i = 0; i < a->count; ++i) s += static_cast<char16_t>(a->get(i).i);
            return utf16To8(s);
        }
    }
    return toStr(vm, v);
}
void psPrint(Vm& vm, NativeCall& c) { outText(vm, c.args[0], printed(vm, c.args[1])); }
void psPrintln(Vm& vm, NativeCall& c) { outText(vm, c.args[0], (c.argc > 1 ? printed(vm, c.args[1]) : std::string()) + "\n"); }
void psPrintf(Vm& vm, NativeCall& c) { outText(vm, c.args[0], jv::formatCall(vm, c, 1)); c.ret = c.args[0]; }
void psFlush(Vm&, NativeCall&) {}
void psCheckError(Vm&, NativeCall& c) { c.ret = Value::boolean(false); }

// ================================================================ String
void strLength(Vm& vm, NativeCall& c) { c.ret = Value::i32(static_cast<std::int64_t>(text(vm, c.args[0]).size())); }
void strCharAt(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::int64_t i = I(c, 1);
    if (i < 0 || static_cast<std::size_t>(i) >= s.size()) sioobe(vm, i, s.size());
    c.ret = Value::ofInt(VK::C16, s[static_cast<std::size_t>(i)]);
}
void strIsEmpty(Vm& vm, NativeCall& c) { c.ret = Value::boolean(text(vm, c.args[0]).empty()); }
void strIsBlank(Vm& vm, NativeCall& c) { const std::u16string s = text(vm, c.args[0]); c.ret = Value::boolean(std::all_of(s.begin(), s.end(), [](char16_t x) { return isWhitespace(x); })); }
void strSub1(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::int64_t b = I(c, 1);
    if (b < 0 || static_cast<std::size_t>(b) > s.size()) begEnd(vm, b, static_cast<std::int64_t>(s.size()), s.size());
    if (b == 0) { c.ret = c.args[0]; return; }
    c.ret = s16(vm, s.substr(static_cast<std::size_t>(b)));
}
void strSub2(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::int64_t b = I(c, 1), e = I(c, 2);
    if (b < 0 || e > static_cast<std::int64_t>(s.size()) || b > e) begEnd(vm, b, e, s.size());
    if (b == 0 && static_cast<std::size_t>(e) == s.size()) { c.ret = c.args[0]; return; }
    c.ret = s16(vm, s.substr(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b)));
}
std::u16string charOrString(Vm& vm, const Value& v) {
    if (v.k == VK::C16 || v.k == VK::I32) return std::u16string(1, static_cast<char16_t>(v.i));
    return text(vm, v);
}
void strIndexOf(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::size_t p = find16(s, charOrString(vm, c.args[1]), c.argc > 2 ? I(c, 2) : 0);
    c.ret = Value::i32(p == std::u16string::npos ? -1 : static_cast<std::int64_t>(p));
}
void strLastIndexOf(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::u16string t = charOrString(vm, c.args[1]);
    std::int64_t from = c.argc > 2 ? I(c, 2) : static_cast<std::int64_t>(s.size());
    if (from < 0) { c.ret = Value::i32(-1); return; }
    const std::size_t p = s.rfind(t, static_cast<std::size_t>(from));
    c.ret = Value::i32(p == std::u16string::npos ? -1 : static_cast<std::int64_t>(p));
}
void strContains(Vm& vm, NativeCall& c) { c.ret = Value::boolean(text(vm, c.args[0]).find(toStr16(vm, c.args[1])) != std::u16string::npos); }
void strStartsWith(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]), t = text(vm, c.args[1]);
    const std::int64_t off = c.argc > 2 ? I(c, 2) : 0;
    c.ret = Value::boolean(off >= 0 && static_cast<std::size_t>(off) <= s.size() && s.compare(static_cast<std::size_t>(off), t.size(), t) == 0 && s.size() - static_cast<std::size_t>(off) >= t.size());
}
void strEndsWith(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]), t = text(vm, c.args[1]);
    c.ret = Value::boolean(s.size() >= t.size() && s.compare(s.size() - t.size(), t.size(), t) == 0);
}
void strEquals(Vm& vm, NativeCall& c) { (void)text(vm, c.args[0]); c.ret = Value::boolean(equals(vm, c.args[0], c.args[1])); }
void strEqualsIC(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    if (c.args[1].isNull()) { c.ret = Value::boolean(false); return; }
    const std::u16string t = text(vm, c.args[1]);
    bool eq = s.size() == t.size();
    for (std::size_t i = 0; eq && i < s.size(); ++i) eq = s[i] == t[i] || toUpperC(s[i]) == toUpperC(t[i]) || toLowerC(toUpperC(s[i])) == toLowerC(toUpperC(t[i]));
    c.ret = Value::boolean(eq);
}
void strCompareTo(Vm& vm, NativeCall& c) { (void)text(vm, c.args[0]); (void)text(vm, c.args[1]); c.ret = Value::i32(compare(vm, c.args[0], c.args[1], nullptr)); }
void strCompareToIC(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]), t = text(vm, c.args[1]);
    const std::size_t n = std::min(s.size(), t.size());
    for (std::size_t i = 0; i < n; ++i) {
        char16_t a = s[i], b = t[i];
        if (a != b) {
            a = toLowerC(toUpperC(a));
            b = toLowerC(toUpperC(b));
            if (a != b) { c.ret = Value::i32(static_cast<int>(a) - static_cast<int>(b)); return; }
        }
    }
    c.ret = Value::i32(static_cast<std::int64_t>(s.size()) - static_cast<std::int64_t>(t.size()));
}
void strUpper(Vm& vm, NativeCall& c) { const std::u16string s = text(vm, c.args[0]); const std::u16string u = upper(s); c.ret = u == s ? c.args[0] : s16(vm, u); }
void strLower(Vm& vm, NativeCall& c) { const std::u16string s = text(vm, c.args[0]); const std::u16string u = lower(s); c.ret = u == s ? c.args[0] : s16(vm, u); }
void strTrim(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    std::size_t b = 0, e = s.size();
    while (b < e && s[b] <= ' ') ++b;
    while (e > b && s[e - 1] <= ' ') --e;
    c.ret = (b == 0 && e == s.size()) ? c.args[0] : s16(vm, s.substr(b, e - b));
}
template <int Mode> void strStrip(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    std::size_t b = 0, e = s.size();
    if (Mode != 2) while (b < e && isWhitespace(s[b])) ++b;
    if (Mode != 1) while (e > b && isWhitespace(s[e - 1])) --e;
    c.ret = (b == 0 && e == s.size()) ? c.args[0] : s16(vm, s.substr(b, e - b));
}
void strReplaceChar(Vm& vm, NativeCall& c) {
    std::u16string s = text(vm, c.args[0]);
    const char16_t a = static_cast<char16_t>(c.args[1].i), b = static_cast<char16_t>(c.args[2].i);
    if (s.find(a) == std::u16string::npos) { c.ret = c.args[0]; return; }
    for (auto& x : s) if (x == a) x = b;
    c.ret = s16(vm, s);
}
void strReplaceSeq(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::u16string a = toStr16(vm, c.args[1]), b = toStr16(vm, c.args[2]);
    if (c.args[1].isNull() || c.args[2].isNull()) npe(vm, "replace: argomento null");
    if (a.empty()) {
        // "abc".replace("", "-") = "-a-b-c-"
        std::u16string r = b;
        for (char16_t x : s) { r += x; r += b; }
        c.ret = s16(vm, r);
        return;
    }
    if (s.find(a) == std::u16string::npos) { c.ret = c.args[0]; return; }
    std::u16string r;
    std::size_t p = 0;
    for (;;) {
        const std::size_t q = s.find(a, p);
        if (q == std::u16string::npos) { r += s.substr(p); break; }
        r += s.substr(p, q - p);
        r += b;
        p = q + a.size();
    }
    c.ret = s16(vm, r);
}
void strReplaceAll(Vm& vm, NativeCall& c) { c.ret = s16(vm, rx::replace(vm, text(vm, c.args[0]), text(vm, c.args[1]), text(vm, c.args[2]), true)); }
void strReplaceFirst(Vm& vm, NativeCall& c) { c.ret = s16(vm, rx::replace(vm, text(vm, c.args[0]), text(vm, c.args[1]), text(vm, c.args[2]), false)); }
void strMatches(Vm& vm, NativeCall& c) { c.ret = Value::boolean(rx::matches(vm, text(vm, c.args[1]), text(vm, c.args[0]))); }
Value stringArray(Vm& vm, const std::vector<std::u16string>& parts) {
    ArrayObj* a = vm.newArray(vm.program().csString, static_cast<std::uint32_t>(parts.size()));
    vm.root(a);
    for (std::size_t i = 0; i < parts.size(); ++i) a->set(static_cast<std::uint32_t>(i), jstr(vm, parts[i]));
    return Value::ref(a);
}
void strSplit(Vm& vm, NativeCall& c) {
    const std::vector<std::u16string> parts = rx::split(vm, text(vm, c.args[0]), text(vm, c.args[1]), c.argc > 2 ? static_cast<int>(I(c, 2)) : 0);
    c.ret = stringArray(vm, parts);
}
void strToCharArray(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    ArrayObj* a = vm.newArray(vm.program().prim[static_cast<int>(TK::C16)], static_cast<std::uint32_t>(s.size()));
    for (std::size_t i = 0; i < s.size(); ++i) a->set(static_cast<std::uint32_t>(i), Value::ofInt(VK::C16, s[i]));
    c.ret = Value::ref(a);
}
void strConcat(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]), t = text(vm, c.args[1]);
    c.ret = t.empty() ? c.args[0] : s16(vm, s + t);
}
void strRepeat(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    const std::int64_t n = I(c, 1);
    if (n < 0) raise(vm, "IllegalArgumentException", "count is negative: " + std::to_string(n));
    if (n == 1) { c.ret = c.args[0]; return; }
    if (static_cast<std::uint64_t>(n) * s.size() > 4u * 1024u * 1024u) vm.fault(FaultKind::Memory, "stringa troppo lunga");
    std::u16string r;
    for (std::int64_t i = 0; i < n; ++i) r += s;
    c.ret = s16(vm, r);
}
void strHashCode(Vm& vm, NativeCall& c) { (void)text(vm, c.args[0]); c.ret = Value::i32(hash(vm, c.args[0])); }
void strIntern(Vm& vm, NativeCall& c) {
    const std::u16string s = text(vm, c.args[0]);
    for (Obj* o : vm.literals) if (o && o->kind == OK::StrW && std::u16string_view(static_cast<StrWObj*>(o)->s) == s) { c.ret = Value::ref(o); return; }
    for (Obj* o : vm.interned) if (std::u16string_view(static_cast<StrWObj*>(o)->s) == s) { c.ret = Value::ref(o); return; }
    StrWObj* w = vm.newStrW(s);
    w->flags |= FRoot;
    vm.interned.push_back(w);
    c.ret = Value::ref(w);
}
void strChars(Vm& vm, NativeCall&) { raise(vm, "UnsupportedOperationException", "gli stream (chars()) non sono supportati: usa toCharArray() o charAt()"); }
void strJoin(Vm& vm, NativeCall& c) {
    const std::u16string sep = toStr16(vm, c.args[0]);
    std::u16string r;
    // join(sep, a, b, c...) o join(sep, Iterable/array)
    std::vector<Value> items;
    if (c.argc == 2 && c.args[1].holdsObj() && c.args[1].o->kind == OK::Array) {
        ArrayObj* a = static_cast<ArrayObj*>(c.args[1].o);
        for (std::uint32_t i = 0; i < a->count; ++i) items.push_back(a->get(i));
    } else if (c.argc == 2 && c.args[1].holdsObj() && c.args[1].o->kind != OK::StrW && c.args[1].o->kind != OK::Sb) {
        items = javaElements(vm, c.args[1]);
    } else {
        for (int i = 1; i < c.argc; ++i) items.push_back(c.args[i]);
    }
    for (std::size_t i = 0; i < items.size(); ++i) { if (i) r += sep; r += toStr16(vm, items[i]); }
    c.ret = s16(vm, r);
}
void strValueOf(Vm& vm, NativeCall& c) { c.ret = s16(vm, utf8To16(printed(vm, c.args[0]))); }
void strValueOfRange(Vm& vm, NativeCall& c) {
    ArrayObj* a = arrayArg(vm, c.args[0]);
    const std::int64_t off = I(c, 1), n = I(c, 2);
    if (off < 0 || n < 0 || off + n > a->count) raise(vm, "StringIndexOutOfBoundsException", "offset " + std::to_string(off) + ", count " + std::to_string(n) + ", length " + std::to_string(a->count));
    std::u16string s;
    for (std::int64_t i = 0; i < n; ++i) s += static_cast<char16_t>(a->get(static_cast<std::uint32_t>(off + i)).i);
    c.ret = s16(vm, s);
}
void strFormat(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, jv::formatCall(vm, c, 0)); }
void strFormatted(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, jv::formatCall(vm, c, 0)); }
void strNew(Vm& vm, NativeCall& c) {
    if (c.argc == 0) { c.ret = s16(vm, u""); return; }
    const Value& v = c.args[0];
    if (v.holdsObj() && v.o->kind == OK::Array) {
        ArrayObj* a = static_cast<ArrayObj*>(v.o);
        std::int64_t off = 0, n = a->count;
        if (c.argc >= 3) {
            off = I(c, 1); n = I(c, 2);
            if (off < 0 || n < 0 || off + n > a->count) raise(vm, "StringIndexOutOfBoundsException", "offset " + std::to_string(off) + ", count " + std::to_string(n) + ", length " + std::to_string(a->count));
        }
        std::u16string s;
        for (std::int64_t i = 0; i < n; ++i) s += static_cast<char16_t>(a->get(static_cast<std::uint32_t>(off + i)).i);
        c.ret = s16(vm, s);
        return;
    }
    c.ret = s16(vm, text(vm, v));                        // new String(s): un oggetto nuovo
}
void strSelf(Vm& vm, NativeCall& c) { (void)text(vm, c.args[0]); c.ret = c.args[0]; }
void strCodePointAt(Vm& vm, NativeCall& c) { strCharAt(vm, c); c.ret = Value::i32(c.ret.i); }

// ================================================================ StringBuilder
SbObj* sb(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "StringBuilder null"); return sbArg(vm, v); }
void sbNew(Vm& vm, NativeCall& c) {
    SbObj* s = vm.newSb();
    s->type = c.type;
    if (c.argc > 0 && !(isNum(c.args[0].k))) s->s = text(vm, c.args[0]);
    else if (c.argc > 0 && c.args[0].i < 0) raise(vm, "NegativeArraySizeException", std::to_string(c.args[0].i));
    c.ret = Value::ref(s);
}
void sbAppend(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::u16string add = utf8To16(printed(vm, c.args[1]));
    if (s->s.size() + add.size() > 4u * 1024u * 1024u) vm.fault(FaultKind::Memory, "StringBuilder troppo lungo");
    s->s += add;
    c.ret = c.args[0];
}
void sbAppendRange(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::u16string t = toStr16(vm, c.args[1]);
    const std::int64_t b = I(c, 2), e = I(c, 3);
    if (b < 0 || e > static_cast<std::int64_t>(t.size()) || b > e) raise(vm, "IndexOutOfBoundsException", "start " + std::to_string(b) + ", end " + std::to_string(e) + ", length " + std::to_string(t.size()));
    s->s += t.substr(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b));
    c.ret = c.args[0];
}
void sbInsert(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t at = I(c, 1);
    if (at < 0 || static_cast<std::size_t>(at) > s->s.size()) raise(vm, "StringIndexOutOfBoundsException", "offset " + std::to_string(at) + ", length " + std::to_string(s->s.size()));
    s->s.insert(static_cast<std::size_t>(at), utf8To16(printed(vm, c.args[2])));
    c.ret = c.args[0];
}
void sbDelete(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    std::int64_t b = I(c, 1), e = I(c, 2);
    const std::int64_t n = static_cast<std::int64_t>(s->s.size());
    if (e > n) e = n;
    if (b < 0 || b > e) raise(vm, "StringIndexOutOfBoundsException", "start " + std::to_string(b) + ", end " + std::to_string(I(c, 2)) + ", length " + std::to_string(n));
    s->s.erase(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b));
    c.ret = c.args[0];
}
void sbDeleteCharAt(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t i = I(c, 1);
    if (i < 0 || static_cast<std::size_t>(i) >= s->s.size()) raise(vm, "StringIndexOutOfBoundsException", "index " + std::to_string(i) + ",length " + std::to_string(s->s.size()));
    s->s.erase(static_cast<std::size_t>(i), 1);
    c.ret = c.args[0];
}
void sbReverse(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    std::reverse(s->s.begin(), s->s.end());
    // coppie surrogate: tornano nell'ordine giusto
    for (std::size_t i = 0; i + 1 < s->s.size(); ++i)
        if (s->s[i] >= 0xDC00 && s->s[i] <= 0xDFFF && s->s[i + 1] >= 0xD800 && s->s[i + 1] <= 0xDBFF) { std::swap(s->s[i], s->s[i + 1]); ++i; }
    c.ret = c.args[0];
}
void sbSetCharAt(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t i = I(c, 1);
    if (i < 0 || static_cast<std::size_t>(i) >= s->s.size()) raise(vm, "StringIndexOutOfBoundsException", "index " + std::to_string(i) + ",length " + std::to_string(s->s.size()));
    s->s[static_cast<std::size_t>(i)] = static_cast<char16_t>(c.args[2].i);
}
void sbCharAt(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t i = I(c, 1);
    if (i < 0 || static_cast<std::size_t>(i) >= s->s.size()) raise(vm, "StringIndexOutOfBoundsException", "index " + std::to_string(i) + ",length " + std::to_string(s->s.size()));
    c.ret = Value::ofInt(VK::C16, s->s[static_cast<std::size_t>(i)]);
}
void sbLength(Vm& vm, NativeCall& c) { c.ret = Value::i32(static_cast<std::int64_t>(sb(vm, c.args[0])->s.size())); }
void sbIsEmpty(Vm& vm, NativeCall& c) { c.ret = Value::boolean(sb(vm, c.args[0])->s.empty()); }
void sbIndexOf(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::size_t p = find16(std::u16string(s->s), text(vm, c.args[1]), c.argc > 2 ? I(c, 2) : 0);
    c.ret = Value::i32(p == std::u16string::npos ? -1 : static_cast<std::int64_t>(p));
}
void sbLastIndexOf(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::u16string t = text(vm, c.args[1]);
    std::int64_t from = c.argc > 2 ? I(c, 2) : static_cast<std::int64_t>(s->s.size());
    if (from < 0) { c.ret = Value::i32(-1); return; }
    const std::size_t p = std::u16string(s->s).rfind(t, static_cast<std::size_t>(from));
    c.ret = Value::i32(p == std::u16string::npos ? -1 : static_cast<std::int64_t>(p));
}
void sbReplace(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    std::int64_t b = I(c, 1), e = I(c, 2);
    const std::int64_t n = static_cast<std::int64_t>(s->s.size());
    if (b < 0 || b > n || b > e) raise(vm, "StringIndexOutOfBoundsException", "start " + std::to_string(b) + ", end " + std::to_string(e) + ", length " + std::to_string(n));
    if (e > n) e = n;
    s->s.replace(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b), text(vm, c.args[3]));
    c.ret = c.args[0];
}
void sbSetLength(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t n = I(c, 1);
    if (n < 0) raise(vm, "StringIndexOutOfBoundsException", "String index out of range: " + std::to_string(n));
    s->s.resize(static_cast<std::size_t>(n), u'\0');
}
void sbSubstring(Vm& vm, NativeCall& c) {
    SbObj* s = sb(vm, c.args[0]);
    const std::int64_t n = static_cast<std::int64_t>(s->s.size());
    const std::int64_t b = I(c, 1), e = c.argc > 2 ? I(c, 2) : n;
    if (b < 0 || e > n || b > e) sioobeRange(vm, b, e, static_cast<std::size_t>(n));
    c.ret = s16(vm, std::u16string(s->s.substr(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b))));
}
void sbToString(Vm& vm, NativeCall& c) { c.ret = s16(vm, std::u16string(sb(vm, c.args[0])->s)); }
void sbCompareTo(Vm& vm, NativeCall& c) {
    const std::u16string a(sb(vm, c.args[0])->s), b(sb(vm, c.args[1])->s);
    const std::size_t n = std::min(a.size(), b.size());
    for (std::size_t i = 0; i < n; ++i) if (a[i] != b[i]) { c.ret = Value::i32(static_cast<int>(a[i]) - static_cast<int>(b[i])); return; }
    c.ret = Value::i32(static_cast<std::int64_t>(a.size()) - static_cast<std::int64_t>(b.size()));
}

// ================================================================ Math
template <double (*F)(double)> void m1(Vm&, NativeCall& c) { c.ret = Value::f64(F(D(c, 0))); }
double mSqrt(double x) { return std::sqrt(x); }
// Math.cbrt del JDK 21 = StrictMath.cbrt (fdlibm: cbrt(27) = 3.0). Math.pow e Math.log: le funzioni intrinseche di
// HotSpot sono quasi sempre arrotondate correttamente come la libm del C (99,4% e 99,98% uguali su 20000 casi), fdlibm no
// (90,6% e 97,2%): Math usa la libm, StrictMath fdlibm (anche Random.nextGaussian, che usa StrictMath.log).
double mCbrt(double x) { return fdlibm::cbrt(x); }
void smPow(Vm&, NativeCall& c) { c.ret = Value::f64(fdlibm::pow(D(c, 0), D(c, 1))); }
void smLog(Vm&, NativeCall& c) { c.ret = Value::f64(fdlibm::log(D(c, 0))); }
double mSin(double x) { return std::sin(x); }
double mCos(double x) { return std::cos(x); }
double mTan(double x) { return std::tan(x); }
double mAsin(double x) { return std::asin(x); }
double mAcos(double x) { return std::acos(x); }
double mAtan(double x) { return std::atan(x); }
double mSinh(double x) { return std::sinh(x); }
double mCosh(double x) { return std::cosh(x); }
double mTanh(double x) { return std::tanh(x); }
double mExp(double x) { return std::exp(x); }
double mLog(double x) { return std::log(x); }
double mLog10(double x) { return std::log10(x); }
double mLog1p(double x) { return std::log1p(x); }
double mExpm1(double x) { return std::expm1(x); }
double mFloor(double x) { return std::floor(x); }
double mCeil(double x) { return std::ceil(x); }
double mRint(double x) { return std::nearbyint(x); }
double mToRad(double x) { return x / 180.0 * 3.14159265358979323846; }
double mToDeg(double x) { return x * 180.0 / 3.14159265358979323846; }
double mSignum(double x) { return std::isnan(x) || x == 0 ? x : (x > 0 ? 1.0 : -1.0); }
void mSignumF(Vm&, NativeCall& c) { c.ret = Value::f32(mSignum(D(c, 0))); }
void mPow(Vm&, NativeCall& c) {
    const double x = D(c, 0), y = D(c, 1);
    // 10^k intero: il double piu' vicino (come HotSpot; la libm puo' sbagliare i casi a meta', 10^23)
    if (x == 10.0 && y == std::floor(y) && y >= -340 && y <= 310) {
        char b[16];
        std::snprintf(b, sizeof b, "1e%d", static_cast<int>(y));
        c.ret = Value::f64(std::strtod(b, nullptr));
        return;
    }
    c.ret = Value::f64(std::pow(x, y));
}
void mAtan2(Vm&, NativeCall& c) { c.ret = Value::f64(std::atan2(D(c, 0), D(c, 1))); }
void mHypot(Vm&, NativeCall& c) { c.ret = Value::f64(std::hypot(D(c, 0), D(c, 1))); }
// scalb(x, n) = x * 2^n con un solo arrotondamento (come ldexp)
void mScalb(Vm&, NativeCall& c) { c.ret = Value::f64(std::ldexp(D(c, 0), static_cast<int>(std::clamp<std::int64_t>(I(c, 1), -4000, 4000)))); }
void mScalbF(Vm&, NativeCall& c) {
    c.ret = Value::f32(std::ldexp(static_cast<float>(D(c, 0)), static_cast<int>(std::clamp<std::int64_t>(I(c, 1), -400, 400))));
}
void mIEEE(Vm&, NativeCall& c) { c.ret = Value::f64(std::remainder(D(c, 0), D(c, 1))); }
void mAbsI(Vm&, NativeCall& c) { const std::int32_t v = i32a(c, 0); c.ret = Value::i32(v < 0 ? static_cast<std::int32_t>(0u - static_cast<std::uint32_t>(v)) : v); }
void mAbsL(Vm&, NativeCall& c) { const std::int64_t v = I(c, 0); c.ret = Value::i64(v < 0 ? static_cast<std::int64_t>(0ull - static_cast<std::uint64_t>(v)) : v); }
void mAbsD(Vm&, NativeCall& c) { c.ret = Value::f64(std::fabs(D(c, 0))); }
void mAbsF(Vm&, NativeCall& c) { c.ret = Value::f32(std::fabs(D(c, 0))); }
double jmax(double a, double b) { if (std::isnan(a) || std::isnan(b)) return std::numeric_limits<double>::quiet_NaN(); if (a == 0 && b == 0) return std::signbit(a) ? b : a; return a > b ? a : b; }
double jmin(double a, double b) { if (std::isnan(a) || std::isnan(b)) return std::numeric_limits<double>::quiet_NaN(); if (a == 0 && b == 0) return std::signbit(a) ? a : b; return a < b ? a : b; }
template <bool Max> void mMaxI(Vm&, NativeCall& c) { const std::int64_t a = I(c, 0), b = I(c, 1); c.ret = Value::i32(Max ? std::max(a, b) : std::min(a, b)); }
template <bool Max> void mMaxL(Vm&, NativeCall& c) { const std::int64_t a = I(c, 0), b = I(c, 1); c.ret = Value::i64(Max ? std::max(a, b) : std::min(a, b)); }
template <bool Max> void mMaxD(Vm&, NativeCall& c) { c.ret = Value::f64(Max ? jmax(D(c, 0), D(c, 1)) : jmin(D(c, 0), D(c, 1))); }
template <bool Max> void mMaxF(Vm&, NativeCall& c) { c.ret = Value::f32(Max ? jmax(D(c, 0), D(c, 1)) : jmin(D(c, 0), D(c, 1))); }
void mRoundD(Vm&, NativeCall& c) {
    const double x = D(c, 0);
    if (std::isnan(x)) { c.ret = Value::i64(0); return; }
    double r = std::floor(x);
    if (x - r >= 0.5) r += 1;
    c.ret = Value::i64(r >= 9.2233720368547758e18 ? INT64_MAX : r <= -9.2233720368547758e18 ? INT64_MIN : static_cast<std::int64_t>(r));
}
void mRoundF(Vm&, NativeCall& c) {
    const float x = static_cast<float>(D(c, 0));
    if (std::isnan(x)) { c.ret = Value::i32(0); return; }
    float r = std::floor(x);
    if (x - r >= 0.5f) r += 1;
    c.ret = Value::i32(r >= 2147483647.0f ? INT32_MAX : r <= -2147483648.0f ? INT32_MIN : static_cast<std::int32_t>(r));
}
void mFloorDivI(Vm& vm, NativeCall& c) {
    const std::int64_t a = I(c, 0), b = I(c, 1);
    if (b == 0) raise(vm, "ArithmeticException", "/ by zero");
    std::int64_t q = a / b;
    if ((a % b != 0) && ((a < 0) != (b < 0))) --q;
    c.ret = c.args[0].k == VK::I64 || c.args[1].k == VK::I64 ? Value::i64(q) : Value::i32(static_cast<std::int32_t>(q));
}
void mFloorModI(Vm& vm, NativeCall& c) {
    const std::int64_t a = I(c, 0), b = I(c, 1);
    if (b == 0) raise(vm, "ArithmeticException", "/ by zero");
    std::int64_t m = a % b;
    if (m != 0 && ((m < 0) != (b < 0))) m += b;
    c.ret = c.args[0].k == VK::I64 && c.args[1].k == VK::I64 ? Value::i64(m) : c.args[1].k == VK::I64 ? Value::i64(m) : Value::i32(static_cast<std::int32_t>(m));
}
template <int Op, bool Long> void mExact(Vm& vm, NativeCall& c) {
    const std::int64_t a = I(c, 0), b = c.argc > 1 ? I(c, 1) : 0;
    std::int64_t r = 0;
    bool ovf = false;
    if (Long) {
        switch (Op) {
        case 0: ovf = __builtin_add_overflow(a, b, &r); break;
        case 1: ovf = __builtin_sub_overflow(a, b, &r); break;
        case 2: ovf = __builtin_mul_overflow(a, b, &r); break;
        case 3: ovf = a == INT64_MIN; r = -a; break;
        case 4: ovf = a == INT64_MAX; r = a + (ovf ? 0 : 1); break;
        case 5: ovf = a == INT64_MIN; r = a - (ovf ? 0 : 1); break;
        default: break;
        }
        if (ovf) raise(vm, "ArithmeticException", "long overflow");
        c.ret = Value::i64(r);
    } else {
        switch (Op) {
        case 0: r = a + b; break;
        case 1: r = a - b; break;
        case 2: r = a * b; break;
        case 3: r = -a; break;
        case 4: r = a + 1; break;
        case 5: r = a - 1; break;
        case 6: r = a; break;                            // toIntExact
        default: break;
        }
        if (r < INT32_MIN || r > INT32_MAX) raise(vm, "ArithmeticException", "integer overflow");
        c.ret = Value::i32(r);
    }
}
void mRandom(Vm& vm, NativeCall& c) { c.ret = Value::f64(javaMathRandom(vm)); }

// ================================================================ wrapper
std::string javaNumText(Vm& vm, const Value& v) {
    if (v.isNull()) raise(vm, "NumberFormatException", "Cannot parse null string: null");
    return utf16To8(text(vm, v));
}
[[noreturn]] void nfe(Vm& vm, const std::string& s, int radix = 10) {
    raise(vm, "NumberFormatException", "For input string: \"" + s + "\"" + (radix != 10 ? " under radix " + std::to_string(radix) : std::string()));
}
std::int64_t parseJavaInt(Vm& vm, const std::string& s, int radix, std::int64_t lo, std::int64_t hi) {
    if (radix < 2 || radix > 36) raise(vm, "NumberFormatException", "radix " + std::to_string(radix) + " out of range");
    if (s.empty()) raise(vm, "NumberFormatException", "For input string: \"\"" + std::string(radix != 10 ? " under radix " + std::to_string(radix) : std::string()));
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '-' || s[0] == '+') { neg = s[0] == '-'; i = 1; if (s.size() == 1) nfe(vm, s, radix); }
    // modulo su 64 bit senza segno (niente __int128 sull'ARM): al piu' |lo| per i negativi, hi per gli altri
    const std::uint64_t limit = neg ? static_cast<std::uint64_t>(-(lo + 1)) + 1u : static_cast<std::uint64_t>(hi);
    std::uint64_t v = 0;
    for (; i < s.size(); ++i) {
        const char ch = s[i];
        int d = -1;
        if (ch >= '0' && ch <= '9') d = ch - '0';
        else if (ch >= 'a' && ch <= 'z') d = ch - 'a' + 10;
        else if (ch >= 'A' && ch <= 'Z') d = ch - 'A' + 10;
        if (d < 0 || d >= radix) nfe(vm, s, radix);
        const std::uint64_t ud = static_cast<std::uint64_t>(d), ur = static_cast<std::uint64_t>(radix);
        if (v > (limit - ud) / ur) nfe(vm, s, radix);
        v = v * ur + ud;
    }
    if (!neg) return static_cast<std::int64_t>(v);
    return v == 0 ? 0 : -static_cast<std::int64_t>(v - 1u) - 1;
}
template <VK K> void wParse(Vm& vm, NativeCall& c) {
    const std::string s = javaNumText(vm, c.args[0]);
    const int radix = c.argc > 1 ? static_cast<int>(I(c, 1)) : 10;
    std::int64_t lo = INT32_MIN, hi = INT32_MAX;
    if (K == VK::I64) { lo = INT64_MIN; hi = INT64_MAX; }
    if (K == VK::I16) { lo = -32768; hi = 32767; }
    if (K == VK::I8) { lo = -128; hi = 127; }
    // Short/Byte: come il JDK, prima Integer.parseInt, poi l'intervallo ("Value out of range")
    const std::int64_t v = parseJavaInt(vm, s, radix, K == VK::I64 ? lo : INT32_MIN, K == VK::I64 ? hi : INT32_MAX);
    if ((K == VK::I16 || K == VK::I8) && (v < lo || v > hi))
        raise(vm, "NumberFormatException", "Value out of range. Value:\"" + s + "\" Radix:" + std::to_string(radix));
    c.ret = Value::ofInt(K, v);
}
template <VK K> void wValueOf(Vm& vm, NativeCall& c) {
    if (c.args[0].holdsObj() && c.args[0].o->kind == OK::StrW) { wParse<K>(vm, c); c.ret = box(vm, c.ret); return; }
    c.ret = box(vm, vm.convertTo(c.args[0], K));
}
double parseJavaDouble(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Cannot parse null string");
    std::string s = utf16To8(text(vm, v));
    std::size_t b = 0, e = s.size();
    while (b < e && static_cast<unsigned char>(s[b]) <= ' ') ++b;
    while (e > b && static_cast<unsigned char>(s[e - 1]) <= ' ') --e;
    const std::string t = s.substr(b, e - b);
    if (t.empty()) raise(vm, "NumberFormatException", s.empty() ? "empty String" : "For input string: \"" + s + "\"");
    std::string u = t;
    bool neg = false;
    if (u[0] == '+' || u[0] == '-') { neg = u[0] == '-'; u.erase(0, 1); }
    if (u == "NaN") return std::numeric_limits<double>::quiet_NaN();
    if (u == "Infinity") return neg ? -std::numeric_limits<double>::infinity() : std::numeric_limits<double>::infinity();
    // cifre, punto, esponente, suffisso f/F/d/D
    std::string w = u;
    if (!w.empty() && std::strchr("fFdD", w.back())) w.pop_back();
    bool digits = false, dot = false, exp = false;
    bool hex = w.size() > 2 && w[0] == '0' && (w[1] == 'x' || w[1] == 'X');
    if (!hex) {
        for (std::size_t i = 0; i < w.size(); ++i) {
            const char ch = w[i];
            if (std::isdigit(static_cast<unsigned char>(ch))) { digits = true; continue; }
            if (ch == '.' && !dot && !exp) { dot = true; continue; }
            if ((ch == 'e' || ch == 'E') && digits && !exp) {
                exp = true;
                if (i + 1 < w.size() && (w[i + 1] == '+' || w[i + 1] == '-')) ++i;
                if (i + 1 >= w.size()) { digits = false; break; }
                bool any = false;
                for (std::size_t k = i + 1; k < w.size(); ++k) { if (!std::isdigit(static_cast<unsigned char>(w[k]))) { any = false; break; } any = true; }
                if (!any) digits = false;
                break;
            }
            digits = false;
            break;
        }
        if (!digits) raise(vm, "NumberFormatException", "For input string: \"" + t + "\"");
    }
    const double d = std::strtod(w.c_str(), nullptr);
    return neg ? -d : d;
}
void dParse(Vm& vm, NativeCall& c) { c.ret = Value::f64(parseJavaDouble(vm, c.args[0])); }
void fParse(Vm& vm, NativeCall& c) { c.ret = Value::f32(parseJavaDouble(vm, c.args[0])); }
void dValueOf(Vm& vm, NativeCall& c) {
    if (c.args[0].holdsObj() && c.args[0].o->kind == OK::StrW) { c.ret = box(vm, Value::f64(parseJavaDouble(vm, c.args[0]))); return; }
    c.ret = box(vm, vm.convertTo(c.args[0], VK::F64));
}
void fValueOf(Vm& vm, NativeCall& c) {
    if (c.args[0].holdsObj() && c.args[0].o->kind == OK::StrW) { c.ret = box(vm, Value::f32(parseJavaDouble(vm, c.args[0]))); return; }
    c.ret = box(vm, vm.convertTo(c.args[0], VK::F32));
}
std::string radixText(std::int64_t v, int radix, bool unsignedBits, int bits) {
    std::uint64_t u = static_cast<std::uint64_t>(v);
    if (unsignedBits && bits == 32) u &= 0xFFFFFFFFull;
    if (!unsignedBits && v < 0) u = 0ull - static_cast<std::uint64_t>(v);
    std::string s;
    do { const int d = static_cast<int>(u % static_cast<std::uint64_t>(radix)); s += static_cast<char>(d < 10 ? '0' + d : 'a' + d - 10); u /= static_cast<std::uint64_t>(radix); } while (u);
    if (!unsignedBits && v < 0) s += '-';
    std::reverse(s.begin(), s.end());
    return s;
}
template <int Bits> void wToStringRadix(Vm& vm, NativeCall& c) {
    int radix = c.argc > 1 ? static_cast<int>(I(c, 1)) : 10;
    if (radix < 2 || radix > 36) radix = 10;
    c.ret = jstr8(vm, radixText(I(c, 0), radix, false, Bits));
}
template <int Radix, int Bits> void wToUnsignedText(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, radixText(I(c, 0), Radix, true, Bits)); }
void wToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, toStr(vm, c.args[0])); }
void wCompare(Vm& vm, NativeCall& c) { c.ret = Value::i32(compare(vm, c.args[0], c.args[1], nullptr)); }
void wCompareTo(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull() || c.args[1].isNull()) npe(vm, "compareTo con null");
    c.ret = Value::i32(compare(vm, c.args[0], c.args[1], nullptr));
}
void wEquals(Vm& vm, NativeCall& c) { if (c.args[0].isNull()) npe(vm, "equals su null"); c.ret = Value::boolean(equals(vm, c.args[0], c.args[1])); }
void wHashCode(Vm& vm, NativeCall& c) { if (c.args[0].isNull()) npe(vm, "hashCode su null"); c.ret = Value::i32(hash(vm, c.args[0])); }
void wHashStatic(Vm& vm, NativeCall& c) { c.ret = Value::i32(hash(vm, c.args[0])); }
template <VK K> void wValue(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) npe(vm, std::string("Cannot invoke \"") + "java.lang.Number.value()\" because the value is null");
    Value v = vm.convertTo(c.args[0], K);
    v.idx = 0;
    c.ret = v;
}
void wSumI(Vm&, NativeCall& c) { c.ret = Value::i32(static_cast<std::int32_t>(static_cast<std::uint32_t>(I(c, 0)) + static_cast<std::uint32_t>(I(c, 1)))); }
void wSumL(Vm&, NativeCall& c) { c.ret = Value::i64(static_cast<std::int64_t>(static_cast<std::uint64_t>(I(c, 0)) + static_cast<std::uint64_t>(I(c, 1)))); }
void wSumD(Vm&, NativeCall& c) { c.ret = Value::f64(D(c, 0) + D(c, 1)); }
void wSignum(Vm&, NativeCall& c) { const std::int64_t v = I(c, 0); c.ret = Value::i32(v > 0 ? 1 : v < 0 ? -1 : 0); }
void wBitCount(Vm&, NativeCall& c) { c.ret = Value::i32(__builtin_popcount(static_cast<std::uint32_t>(I(c, 0)))); }
void wBitCountL(Vm&, NativeCall& c) { c.ret = Value::i32(__builtin_popcountll(static_cast<std::uint64_t>(I(c, 0)))); }
void wReverse(Vm&, NativeCall& c) { std::uint32_t x = static_cast<std::uint32_t>(I(c, 0)), r = 0; for (int i = 0; i < 32; ++i) { r = (r << 1) | (x & 1); x >>= 1; } c.ret = Value::i32(static_cast<std::int32_t>(r)); }
void wReverseL(Vm&, NativeCall& c) { std::uint64_t x = static_cast<std::uint64_t>(I(c, 0)), r = 0; for (int i = 0; i < 64; ++i) { r = (r << 1) | (x & 1); x >>= 1; } c.ret = Value::i64(static_cast<std::int64_t>(r)); }
template <bool Left> void wRotate(Vm&, NativeCall& c) {
    const std::uint32_t x = static_cast<std::uint32_t>(I(c, 0));
    const unsigned d = static_cast<unsigned>(I(c, 1)) & 31u;
    const std::uint32_t r = d == 0 ? x : Left ? ((x << d) | (x >> (32 - d))) : ((x >> d) | (x << (32 - d)));
    c.ret = Value::i32(static_cast<std::int32_t>(r));
}
template <bool Left> void wRotateL(Vm&, NativeCall& c) {
    const std::uint64_t x = static_cast<std::uint64_t>(I(c, 0));
    const unsigned d = static_cast<unsigned>(I(c, 1)) & 63u;
    const std::uint64_t r = d == 0 ? x : Left ? ((x << d) | (x >> (64 - d))) : ((x >> d) | (x << (64 - d)));
    c.ret = Value::i64(static_cast<std::int64_t>(r));
}
void wHighestOneL(Vm&, NativeCall& c) { const std::uint64_t x = static_cast<std::uint64_t>(I(c, 0)); c.ret = Value::i64(x ? static_cast<std::int64_t>(1ull << (63 - __builtin_clzll(x))) : 0); }
void wLowestOneL(Vm&, NativeCall& c) { const std::uint64_t x = static_cast<std::uint64_t>(I(c, 0)); c.ret = Value::i64(static_cast<std::int64_t>(x & (0ull - x))); }
void mathClamp(Vm& vm, NativeCall& c) {
    // Math.clamp (Java 21): min > max -> IllegalArgumentException
    if (c.args[0].k == VK::F64 || c.args[1].k == VK::F64 || c.args[2].k == VK::F64 || c.args[0].k == VK::F32) {
        const double v = D(c, 0), lo = D(c, 1), hi = D(c, 2);
        if (lo > hi) raise(vm, "IllegalArgumentException", realToString(lo, false) + " > " + realToString(hi, false));
        c.ret = Value::f64(std::min(std::max(v, lo), hi));
        return;
    }
    const std::int64_t v = I(c, 0), lo = I(c, 1), hi = I(c, 2);
    if (lo > hi) raise(vm, "IllegalArgumentException", std::to_string(lo) + " > " + std::to_string(hi));
    c.ret = Value::i32(static_cast<std::int32_t>(std::min(std::max(v, lo), hi)));
}
void cToChars(Vm& vm, NativeCall& c) {
    const std::int64_t cp = I(c, 0);
    std::vector<Value> vs;
    if (cp >= 0x10000 && cp <= 0x10FFFF) {
        const std::int64_t v = cp - 0x10000;
        vs.push_back(Value::ofInt(VK::C16, 0xD800 + (v >> 10)));
        vs.push_back(Value::ofInt(VK::C16, 0xDC00 + (v & 0x3FF)));
    } else vs.push_back(Value::ofInt(VK::C16, static_cast<char16_t>(cp)));
    ArrayObj* a = vm.newArray(vm.program().prim[static_cast<int>(TK::C16)], static_cast<std::uint32_t>(vs.size()));
    for (std::size_t i = 0; i < vs.size(); ++i) a->set(static_cast<std::uint32_t>(i), vs[i]);
    c.ret = Value::ref(a);
}
void wHighestOne(Vm&, NativeCall& c) { const std::uint32_t x = static_cast<std::uint32_t>(I(c, 0)); c.ret = Value::i32(x ? static_cast<std::int32_t>(1u << (31 - __builtin_clz(x))) : 0); }
void wLowestOne(Vm&, NativeCall& c) { const std::uint32_t x = static_cast<std::uint32_t>(I(c, 0)); c.ret = Value::i32(static_cast<std::int32_t>(x & (0u - x))); }
void wTrailing(Vm&, NativeCall& c) { const std::uint32_t x = static_cast<std::uint32_t>(I(c, 0)); c.ret = Value::i32(x ? __builtin_ctz(x) : 32); }
void wLeading(Vm&, NativeCall& c) { const std::uint32_t x = static_cast<std::uint32_t>(I(c, 0)); c.ret = Value::i32(x ? __builtin_clz(x) : 32); }
void wTrailingL(Vm&, NativeCall& c) { const std::uint64_t x = static_cast<std::uint64_t>(I(c, 0)); c.ret = Value::i32(x ? __builtin_ctzll(x) : 64); }
void wLeadingL(Vm&, NativeCall& c) { const std::uint64_t x = static_cast<std::uint64_t>(I(c, 0)); c.ret = Value::i32(x ? __builtin_clzll(x) : 64); }
void wReverseBytes(Vm&, NativeCall& c) { c.ret = Value::i32(static_cast<std::int32_t>(__builtin_bswap32(static_cast<std::uint32_t>(I(c, 0))))); }
void dIsNaN(Vm&, NativeCall& c) { c.ret = Value::boolean(std::isnan(D(c, 0))); }
void dIsInf(Vm&, NativeCall& c) { c.ret = Value::boolean(std::isinf(D(c, 0))); }
void dIsFinite(Vm&, NativeCall& c) { c.ret = Value::boolean(std::isfinite(D(c, 0))); }
void dToBits(Vm&, NativeCall& c) { double d = D(c, 0); std::int64_t b; if (std::isnan(d)) b = 0x7ff8000000000000ll; else std::memcpy(&b, &d, 8); c.ret = Value::i64(b); }
void dFromBits(Vm&, NativeCall& c) { const std::int64_t b = I(c, 0); double d; std::memcpy(&d, &b, 8); c.ret = Value::f64(d); }
void fFromBits(Vm&, NativeCall& c) { const std::int32_t b = static_cast<std::int32_t>(I(c, 0)); float f; std::memcpy(&f, &b, 4); c.ret = Value::f32(f); }
void fToBits(Vm&, NativeCall& c) { float f = static_cast<float>(D(c, 0)); std::int32_t b; if (std::isnan(f)) b = 0x7fc00000; else std::memcpy(&b, &f, 4); c.ret = Value::i32(b); }
void dToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, realToString(D(c, 0), false)); }
void fToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, realToString(D(c, 0), true)); }
// Character
void cIsDigit(Vm&, NativeCall& c) { c.ret = Value::boolean(isDigit(static_cast<char16_t>(I(c, 0)))); }
void cIsLetter(Vm&, NativeCall& c) { c.ret = Value::boolean(isLetter(static_cast<char16_t>(I(c, 0)))); }
void cIsLetterOrDigit(Vm&, NativeCall& c) { const char16_t x = static_cast<char16_t>(I(c, 0)); c.ret = Value::boolean(isLetter(x) || isDigit(x)); }
void cIsWhitespace(Vm&, NativeCall& c) { c.ret = Value::boolean(isWhitespace(static_cast<char16_t>(I(c, 0)))); }
void cIsSpaceChar(Vm&, NativeCall& c) { const char16_t x = static_cast<char16_t>(I(c, 0)); c.ret = Value::boolean(x == ' ' || x == 0xA0 || x == 0x2007 || x == 0x202F || (x >= 0x2000 && x <= 0x200A) || x == 0x3000 || x == 0x2028 || x == 0x2029); }
void cIsUpper(Vm&, NativeCall& c) { c.ret = Value::boolean(isUpper(static_cast<char16_t>(I(c, 0)))); }
void cIsLower(Vm&, NativeCall& c) { c.ret = Value::boolean(isLower(static_cast<char16_t>(I(c, 0)))); }
void cToUpper(Vm&, NativeCall& c) { c.ret = c.args[0].k == VK::I32 ? Value::i32(toUpperC(static_cast<char16_t>(I(c, 0)))) : Value::ofInt(VK::C16, toUpperC(static_cast<char16_t>(I(c, 0)))); }
void cToLower(Vm&, NativeCall& c) { c.ret = c.args[0].k == VK::I32 ? Value::i32(toLowerC(static_cast<char16_t>(I(c, 0)))) : Value::ofInt(VK::C16, toLowerC(static_cast<char16_t>(I(c, 0)))); }
int digitOf(char16_t x, int radix) {
    int d = unicodeDigit(x);
    if (d >= 0) {}
    else if (x >= 0xFF21 && x <= 0xFF3A) d = x - 0xFF21 + 10;     // lettere a larghezza piena
    else if (x >= 0xFF41 && x <= 0xFF5A) d = x - 0xFF41 + 10;
    else if (x >= 'a' && x <= 'z') d = x - 'a' + 10;
    else if (x >= 'A' && x <= 'Z') d = x - 'A' + 10;
    return d >= 0 && d < radix ? d : -1;
}
void cNumeric(Vm&, NativeCall& c) {
    const char16_t x = static_cast<char16_t>(I(c, 0));
    int d = digitOf(x, 36);
    if (x == 0xB2 || x == 0xB3) d = x - 0xB0;                    // ² ³
    else if (x == 0xB9) d = 1;                                   // ¹
    else if (x >= 0xBC && x <= 0xBE) d = -2;                     // ¼ ½ ¾: non interi
    else if (x >= 0xFF21 && x <= 0xFF3A) d = x - 0xFF21 + 10;    // lettere a larghezza piena come A-Z
    else if (x >= 0xFF41 && x <= 0xFF5A) d = x - 0xFF41 + 10;
    c.ret = Value::i32(d >= 0 || d == -2 ? d : -1);
}
void cDigit(Vm&, NativeCall& c) { c.ret = Value::i32(digitOf(static_cast<char16_t>(I(c, 0)), static_cast<int>(I(c, 1)))); }
void cForDigit(Vm&, NativeCall& c) {
    const std::int64_t d = I(c, 0), r = I(c, 1);
    c.ret = Value::ofInt(VK::C16, (d < 0 || r < 2 || r > 36 || d >= r) ? 0 : (d < 10 ? '0' + d : 'a' + d - 10));
}
void cToString(Vm& vm, NativeCall& c) {
    const std::int64_t cp = I(c, 0);
    if (c.args[0].k != VK::C16 && cp >= 0x10000 && cp <= 0x10FFFF) {
        // Character.toString(int codePoint): coppia di surrogati
        const std::int64_t v = cp - 0x10000;
        c.ret = jstr(vm, std::u16string{static_cast<char16_t>(0xD800 + (v >> 10)), static_cast<char16_t>(0xDC00 + (v & 0x3FF))});
        return;
    }
    if (c.args[0].k != VK::C16 && (cp < 0 || cp > 0x10FFFF)) raise(vm, "IllegalArgumentException", "Not a valid Unicode code point: 0x" + [&] { char b[16]; std::snprintf(b, sizeof b, "%llX", static_cast<unsigned long long>(static_cast<std::uint32_t>(cp))); return std::string(b); }());
    c.ret = jstr(vm, std::u16string(1, static_cast<char16_t>(cp)));
}
void cValueOf(Vm& vm, NativeCall& c) { c.ret = box(vm, Value::ofInt(VK::C16, static_cast<char16_t>(I(c, 0)))); }
void cCompare(Vm&, NativeCall& c) { c.ret = Value::i32(I(c, 0) - I(c, 1)); }
void cIsAlphabetic(Vm&, NativeCall& c) { c.ret = Value::boolean(isLetter(static_cast<char16_t>(I(c, 0)))); }
// Boolean
void bParse(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) { c.ret = Value::boolean(false); return; }
    const std::u16string s = lower(text(vm, c.args[0]));
    c.ret = Value::boolean(s == u"true");
}
void bValueOf(Vm& vm, NativeCall& c) {
    if (c.args[0].k == VK::Bool) { c.ret = box(vm, c.args[0]); return; }
    bParse(vm, c);
    c.ret = box(vm, c.ret);
}
template <int Op> void bLogic(Vm&, NativeCall& c) { const bool a = c.args[0].i != 0, b = c.args[1].i != 0; c.ret = Value::boolean(Op == 0 ? (a && b) : Op == 1 ? (a || b) : (a != b)); }
void bCompare(Vm&, NativeCall& c) { const bool a = c.args[0].i != 0, b = c.args[1].i != 0; c.ret = Value::i32(a == b ? 0 : a ? 1 : -1); }

// ================================================================ Object e Objects
void objToString(Vm& vm, NativeCall& c) { if (c.args[0].isNull()) npe(vm, "Cannot invoke \"Object.toString()\" because the value is null"); c.ret = jstr(vm, toStr16(vm, c.args[0])); }
void objEquals(Vm& vm, NativeCall& c) { if (c.args[0].isNull()) npe(vm, "Cannot invoke \"Object.equals(Object)\" because the value is null"); c.ret = Value::boolean(equals(vm, c.args[0], c.args[1])); }
void objHashCode(Vm& vm, NativeCall& c) { if (c.args[0].isNull()) npe(vm, "Cannot invoke \"Object.hashCode()\" because the value is null"); c.ret = Value::i32(hash(vm, c.args[0])); }
// Un oggetto Class per nome (uno solo per classe: getClass() == getClass()); state: -1, la classe
// del programma (o -1) e 1 per un'interfaccia. Le istanze di un generico hanno lo stesso nome (cancellazione).
Value classObject(Vm& vm, const std::string& n, const std::string& simple, std::int32_t id, bool iface) {
    for (const auto& e : vm.typeCache) if (e.first == "java:" + n) return Value::ref(e.second);
    NativeObj* o = vm.newNativeObj(NK::JClass);
    o->flags |= FRoot;
    o->state.push_back(-1);
    o->state.push_back(id);
    o->state.push_back(iface ? 1 : 0);
    o->slots.push_back(jstr8(vm, n));
    o->slots.push_back(jstr8(vm, simple));
    vm.typeCache.push_back({"java:" + n, o});
    return Value::ref(o);
}
void objGetClass(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) npe(vm, "Cannot invoke \"Object.getClass()\" because the value is null");
    const ClassInfo* k = c.args[0].holdsObj() && c.args[0].o->kind == OK::Inst ? static_cast<InstObj*>(c.args[0].o)->cls : nullptr;
    c.ret = classObject(vm, className(vm, c.args[0]), simpleName(vm, c.args[0]), k ? k->id : -1, k && k->isInterface);
}
void classGetName(Vm& vm, NativeCall& c) { NativeObj* o = nativeArg(vm, c.args[0]); c.ret = o->slots.size() > 0 ? o->slots[0] : jstr8(vm, "?"); }
// toString(): "class Nome" o "interface Nome" come il JDK
void classToString(Vm& vm, NativeCall& c) {
    NativeObj* o = nativeArg(vm, c.args[0]);
    const bool iface = o->state.size() > 2 && o->state[2] == 1;
    c.ret = jstr8(vm, std::string(iface ? "interface " : "class ") + (o->slots.empty() ? std::string("?") : vm.utf8(o->slots[0])));
}
// getSuperclass(): la base della classe del programma, java.lang.Object per le altre; null per Object e le interfacce
void classGetSuperclass(Vm& vm, NativeCall& c) {
    NativeObj* o = nativeArg(vm, c.args[0]);
    const std::int32_t id = o->state.size() > 1 ? static_cast<std::int32_t>(o->state[1]) : -1;
    const bool iface = o->state.size() > 2 && o->state[2] == 1;
    const std::string name = o->slots.empty() ? std::string() : vm.utf8(o->slots[0]);
    if (iface || name == "java.lang.Object") { c.ret = Value::null(); return; }
    const auto& classes = vm.program().classes;
    const ClassInfo* k = id >= 0 && static_cast<std::size_t>(id) < classes.size() ? classes[static_cast<std::size_t>(id)].get() : nullptr;
    if (k && k->base && !k->base->isNative) {
        const ClassInfo* b = k->base;
        const std::string& s = b->name;
        c.ret = classObject(vm, javaName(b), b->javaAnon ? std::string() : s.substr(0, s.find('<')), b->id, b->isInterface);
        return;
    }
    const bool number = name == "java.lang.Integer" || name == "java.lang.Long" || name == "java.lang.Double" || name == "java.lang.Float" ||
                        name == "java.lang.Short" || name == "java.lang.Byte";
    c.ret = number ? classObject(vm, "java.lang.Number", "Number", -1, false) : classObject(vm, "java.lang.Object", "Object", -1, false);
}
void classGetSimpleName(Vm& vm, NativeCall& c) { NativeObj* o = nativeArg(vm, c.args[0]); c.ret = o->slots.size() > 1 ? o->slots[1] : jstr8(vm, "?"); }
void objsEquals(Vm& vm, NativeCall& c) { c.ret = Value::boolean(equals(vm, c.args[0], c.args[1])); }
void objsHashCode(Vm& vm, NativeCall& c) { c.ret = Value::i32(hash(vm, c.args[0])); }
void objsHash(Vm& vm, NativeCall& c) {
    std::uint32_t h = 1;
    std::vector<Value> items;
    if (c.argc == 1 && c.args[0].holdsObj() && c.args[0].o->kind == OK::Array) {
        ArrayObj* a = static_cast<ArrayObj*>(c.args[0].o);
        for (std::uint32_t i = 0; i < a->count; ++i) items.push_back(a->get(i));
    } else for (int i = 0; i < c.argc; ++i) items.push_back(c.args[i]);
    for (const Value& v : items) h = 31u * h + static_cast<std::uint32_t>(hash(vm, v));
    c.ret = Value::i32(static_cast<std::int32_t>(h));
}
void objsToString(Vm& vm, NativeCall& c) {
    if (c.argc > 1 && c.args[0].isNull()) { c.ret = c.args[1]; return; }
    c.ret = jstr(vm, toStr16(vm, c.args[0]));
}
void objsIsNull(Vm&, NativeCall& c) { c.ret = Value::boolean(c.args[0].isNull()); }
void objsNonNull(Vm&, NativeCall& c) { c.ret = Value::boolean(!c.args[0].isNull()); }
void objsRequire(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) {
        if (c.argc > 1 && !c.args[1].isNull()) npe(vm, utf16To8(toStr16(vm, c.args[1])));
        vm.raise("NullPointerException", "");
    }
    c.ret = c.args[0];
}
void objsRequireElse(Vm& vm, NativeCall& c) {
    if (!c.args[0].isNull()) { c.ret = c.args[0]; return; }
    if (c.args[1].isNull()) npe(vm, "defaultObj");
    c.ret = c.args[1];
}
void objsCompare(Vm& vm, NativeCall& c) {
    if (c.args[0].holdsObj() && c.args[1].holdsObj() && c.args[0].o == c.args[1].o) { c.ret = Value::i32(0); return; }
    c.ret = Value::i32(compare(vm, c.args[0], c.args[1], &c.args[2]));
}

// ================================================================ eccezioni
InstObj* excObj(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Cannot invoke \"java.lang.Throwable.getMessage()\" because the value is null");
    return instArg(vm, v);
}
void excGetMessage(Vm& vm, NativeCall& c) {
    InstObj* e = excObj(vm, c.args[0]);
    if (const Function* m = userMethod(e, "getMessage/0")) { c.ret = vm.invokeFunction(m, c.args, 1, true); return; }
    c.ret = e->nfields > 0 ? e->fields[0] : Value::null();
}
void excGetMessageBase(Vm& vm, NativeCall& c) { InstObj* e = excObj(vm, c.args[0]); c.ret = e->nfields > 0 ? e->fields[0] : Value::null(); }
void excGetCause(Vm& vm, NativeCall& c) { InstObj* e = excObj(vm, c.args[0]); c.ret = e->nfields > 1 ? e->fields[1] : Value::null(); }
void excInitCause(Vm& vm, NativeCall& c) { InstObj* e = excObj(vm, c.args[0]); if (e->nfields > 1) e->fields[1] = c.args[1]; c.ret = c.args[0]; }
void excToString(Vm& vm, NativeCall& c) { (void)excObj(vm, c.args[0]); c.ret = jstr8(vm, formatRef(vm, c.args[0])); }
// Righe "\tat ..." della pila salvata nell'eccezione (alla creazione).
std::vector<std::string> traceLines(Vm& vm, InstObj* e) {
    std::vector<std::string> out;
    if (e->nfields <= 2 || e->fields[2].isNull()) return out;
    const std::string all = vm.utf8(e->fields[2]);
    std::size_t p = 0;
    while (p < all.size()) {
        std::size_t q = all.find('\n', p);
        if (q == std::string::npos) q = all.size();
        if (q > p) out.push_back(all.substr(p, q - p));
        p = q + 1;
    }
    return out;
}
// printStackTrace() come Throwable.printStackTrace del JDK: toString() e le cornici, poi le soppresse
// ("\tSuppressed: ...", rientrate) e la causa ("Caused by: ..."), ognuna senza le cornici in comune con
// l'eccezione che la contiene ("... N more"), ricorsivamente; un'eccezione gia' scritta: [CIRCULAR REFERENCE: ...].
std::vector<Value> suppressedOf(InstObj* e);
namespace {
void enclosedTrace(Vm& vm, const Value& ex, const std::vector<std::string>& enclosing, const std::string& caption, const std::string& prefix,
                   std::string& out, std::vector<const Obj*>& seen, int depth) {
    if (!ex.holdsObj() || ex.o->kind != OK::Inst || depth > 24) return;
    InstObj* e = static_cast<InstObj*>(ex.o);
    if (std::find(seen.begin(), seen.end(), ex.o) != seen.end()) { out += prefix + caption + "[CIRCULAR REFERENCE: " + formatRef(vm, ex) + "]\n"; return; }
    seen.push_back(ex.o);
    const std::vector<std::string> tr = traceLines(vm, e);
    std::ptrdiff_t m = static_cast<std::ptrdiff_t>(tr.size()) - 1, n = static_cast<std::ptrdiff_t>(enclosing.size()) - 1;
    while (m >= 0 && n >= 0 && tr[static_cast<std::size_t>(m)] == enclosing[static_cast<std::size_t>(n)]) { --m; --n; }
    const std::ptrdiff_t common = static_cast<std::ptrdiff_t>(tr.size()) - 1 - m;
    out += prefix + caption + formatRef(vm, ex) + "\n";
    for (std::ptrdiff_t i = 0; i <= m; ++i) out += prefix + tr[static_cast<std::size_t>(i)] + "\n";
    if (common > 0) out += prefix + "\t... " + std::to_string(common) + " more\n";
    for (const Value& s : suppressedOf(e)) enclosedTrace(vm, s, tr, "Suppressed: ", prefix + "\t", out, seen, depth + 1);
    const Value cause = e->nfields > 1 ? e->fields[1] : Value::null();
    if (!cause.isNull()) enclosedTrace(vm, cause, tr, "Caused by: ", prefix, out, seen, depth + 1);
}
} // namespace
std::string javaTrace(Vm& vm, const Value& ex) {
    InstObj* e = instArg(vm, ex);
    std::vector<const Obj*> seen{ex.o};
    std::string out = formatRef(vm, ex) + "\n";
    const std::vector<std::string> tr = traceLines(vm, e);
    for (const std::string& l : tr) out += l + "\n";
    for (const Value& s : suppressedOf(e)) enclosedTrace(vm, s, tr, "Suppressed: ", "\t", out, seen, 1);
    const Value cause = e->nfields > 1 ? e->fields[1] : Value::null();
    if (!cause.isNull()) enclosedTrace(vm, cause, tr, "Caused by: ", "", out, seen, 1);
    return out;
}
void excPrintStackTrace(Vm& vm, NativeCall& c) {
    (void)excObj(vm, c.args[0]);
    const std::string t = javaTrace(vm, c.args[0]);
    if (c.argc > 1) outText(vm, c.args[1], t);
    else conOut(vm, 2, t);
}
void excGetStackTrace(Vm& vm, NativeCall& c) {
    InstObj* e = excObj(vm, c.args[0]);
    std::vector<std::u16string> lines;
    if (e->nfields > 2 && !e->fields[2].isNull()) {
        const std::u16string all = vm.utf16(e->fields[2]);
        std::size_t p = 0;
        while (p < all.size()) {
            std::size_t q = all.find(u'\n', p);
            if (q == std::u16string::npos) q = all.size();
            std::u16string l = all.substr(p, q - p);
            if (l.rfind(u"\tat ", 0) == 0) l = l.substr(4);
            if (!l.empty()) lines.push_back(l);
            p = q + 1;
        }
    }
    c.ret = stringArray(vm, lines);
}
// Eccezioni soppresse (try-with-resources, addSuppressed): in Java il campo 3 dell'eccezione
// (in C# ParamName) tiene un array delle soppresse, nell'ordine in cui si aggiungono.
void excAddSuppressed(Vm& vm, NativeCall& c) {
    InstObj* e = excObj(vm, c.args[0]);
    if (c.args[1].isNull()) npe(vm, "Cannot suppress a null exception.");
    if (c.args[1].holdsObj() && c.args[1].o == e) vm.raise("IllegalArgumentException", "Self-suppression not permitted");
    if (e->nfields <= 3) return;
    const ArrayObj* old = e->fields[3].holdsObj() && e->fields[3].o->kind == OK::Array ? static_cast<ArrayObj*>(e->fields[3].o) : nullptr;
    const std::uint32_t n = old ? old->count : 0;
    ArrayObj* a = vm.newArray(vm.program().object, n + 1);
    for (std::uint32_t i = 0; i < n; ++i) a->set(i, old->get(i));
    a->set(n, c.args[1]);
    e->fields[3] = Value::ref(a);
}
std::vector<Value> suppressedOf(InstObj* e) {
    std::vector<Value> out;
    if (e->nfields > 3 && e->cls && e->cls->lang == Dialect::Java && e->fields[3].holdsObj() && e->fields[3].o->kind == OK::Array) {
        const ArrayObj* a = static_cast<ArrayObj*>(e->fields[3].o);
        for (std::uint32_t i = 0; i < a->count; ++i) out.push_back(a->get(i));
    }
    return out;
}
void excGetSuppressed(Vm& vm, NativeCall& c) {
    InstObj* e = excObj(vm, c.args[0]);
    const std::vector<Value> s = suppressedOf(e);
    ArrayObj* a = vm.newArray(vm.program().object, static_cast<std::uint32_t>(s.size()));
    for (std::uint32_t i = 0; i < a->count; ++i) a->set(i, s[i]);
    c.ret = Value::ref(a);                                // una copia, come il JDK
}

constexpr std::uint8_t St = NF::Static, P = NF::Property, Ct = NF::Ctor;
#define J_(scope, owner, name, sig, fn) {L::Java, scope, owner, name, sig, fn, 0}
#define JS(scope, owner, name, sig, fn) {L::Java, scope, owner, name, sig, fn, St}
const NativeEntry kJava[] = {
    // System
    {L::Java, "java.lang", "System", "out", "j:PrintStream()", sysOut, St | P},
    {L::Java, "java.lang", "System", "err", "j:PrintStream()", sysErr, St | P},
    {L::Java, "java.lang", "System", "in", "j:PrintStream()", sysIn, St | P},
    JS("java.lang", "System", "exit", "void(int)", sysExit),
    JS("java.lang", "System", "currentTimeMillis", "long()", sysMillis),
    JS("java.lang", "System", "nanoTime", "long()", sysNanos),
    JS("java.lang", "System", "lineSeparator", "string()", sysLineSep),
    JS("java.lang", "System", "identityHashCode", "int(object)", sysIdHash),
    JS("java.lang", "System", "gc", "void()", sysGc),
    JS("java.lang", "System", "arraycopy", "void(object,int,object,int,int)", sysArraycopy),
    // PrintStream e PrintWriter
    J_("java.io", "PrintStream", "println", "void()", psPrintln),
    J_("java.io", "PrintStream", "println", "void(bool)", psPrintln), J_("java.io", "PrintStream", "println", "void(char)", psPrintln),
    J_("java.io", "PrintStream", "println", "void(int)", psPrintln), J_("java.io", "PrintStream", "println", "void(long)", psPrintln),
    J_("java.io", "PrintStream", "println", "void(float)", psPrintln), J_("java.io", "PrintStream", "println", "void(double)", psPrintln),
    J_("java.io", "PrintStream", "println", "void(array<char>)", psPrintln), J_("java.io", "PrintStream", "println", "void(string)", psPrintln),
    J_("java.io", "PrintStream", "println", "void(object)", psPrintln),
    J_("java.io", "PrintStream", "print", "void(bool)", psPrint), J_("java.io", "PrintStream", "print", "void(char)", psPrint),
    J_("java.io", "PrintStream", "print", "void(int)", psPrint), J_("java.io", "PrintStream", "print", "void(long)", psPrint),
    J_("java.io", "PrintStream", "print", "void(float)", psPrint), J_("java.io", "PrintStream", "print", "void(double)", psPrint),
    J_("java.io", "PrintStream", "print", "void(array<char>)", psPrint), J_("java.io", "PrintStream", "print", "void(string)", psPrint),
    J_("java.io", "PrintStream", "print", "void(object)", psPrint),
    J_("java.io", "PrintStream", "printf", "self(string,object,...)", psPrintf), J_("java.io", "PrintStream", "format", "self(string,object,...)", psPrintf),
    J_("java.io", "PrintStream", "flush", "void()", psFlush), J_("java.io", "PrintStream", "checkError", "bool()", psCheckError),
    // String
    J_("java.lang", "string", "length", "int()", strLength), J_("java.lang", "string", "charAt", "char(int)", strCharAt),
    J_("java.lang", "string", "isEmpty", "bool()", strIsEmpty), J_("java.lang", "string", "isBlank", "bool()", strIsBlank),
    J_("java.lang", "string", "substring", "string(int)", strSub1), J_("java.lang", "string", "substring", "string(int,int)", strSub2),
    J_("java.lang", "string", "subSequence", "string(int,int)", strSub2),
    J_("java.lang", "string", "indexOf", "int(char)", strIndexOf), J_("java.lang", "string", "indexOf", "int(string)", strIndexOf),
    J_("java.lang", "string", "indexOf", "int(char,int)", strIndexOf), J_("java.lang", "string", "indexOf", "int(string,int)", strIndexOf),
    J_("java.lang", "string", "indexOf", "int(int)", strIndexOf), J_("java.lang", "string", "indexOf", "int(int,int)", strIndexOf),
    J_("java.lang", "string", "lastIndexOf", "int(char)", strLastIndexOf), J_("java.lang", "string", "lastIndexOf", "int(string)", strLastIndexOf),
    J_("java.lang", "string", "lastIndexOf", "int(char,int)", strLastIndexOf), J_("java.lang", "string", "lastIndexOf", "int(string,int)", strLastIndexOf),
    J_("java.lang", "string", "lastIndexOf", "int(int)", strLastIndexOf),
    J_("java.lang", "string", "contains", "bool(object)", strContains),
    J_("java.lang", "string", "startsWith", "bool(string)", strStartsWith), J_("java.lang", "string", "startsWith", "bool(string,int)", strStartsWith),
    J_("java.lang", "string", "endsWith", "bool(string)", strEndsWith),
    J_("java.lang", "string", "equals", "bool(object)", strEquals), J_("java.lang", "string", "equalsIgnoreCase", "bool(string)", strEqualsIC),
    J_("java.lang", "string", "contentEquals", "bool(object)", strEquals),
    J_("java.lang", "string", "compareTo", "int(string)", strCompareTo), J_("java.lang", "string", "compareToIgnoreCase", "int(string)", strCompareToIC),
    J_("java.lang", "string", "toUpperCase", "string()", strUpper), J_("java.lang", "string", "toLowerCase", "string()", strLower),
    J_("java.lang", "string", "trim", "string()", strTrim), J_("java.lang", "string", "strip", "string()", strStrip<0>),
    J_("java.lang", "string", "stripLeading", "string()", strStrip<1>), J_("java.lang", "string", "stripTrailing", "string()", strStrip<2>),
    J_("java.lang", "string", "replace", "string(char,char)", strReplaceChar), J_("java.lang", "string", "replace", "string(object,object)", strReplaceSeq),
    J_("java.lang", "string", "replaceAll", "string(string,string)", strReplaceAll), J_("java.lang", "string", "replaceFirst", "string(string,string)", strReplaceFirst),
    J_("java.lang", "string", "matches", "bool(string)", strMatches),
    J_("java.lang", "string", "split", "array<string>(string)", strSplit), J_("java.lang", "string", "split", "array<string>(string,int)", strSplit),
    J_("java.lang", "string", "toCharArray", "array<char>()", strToCharArray), J_("java.lang", "string", "concat", "string(string)", strConcat),
    J_("java.lang", "string", "repeat", "string(int)", strRepeat), J_("java.lang", "string", "hashCode", "int()", strHashCode),
    J_("java.lang", "string", "intern", "string()", strIntern), J_("java.lang", "string", "chars", "void()", strChars),
    J_("java.lang", "string", "codePointAt", "int(int)", strCodePointAt), J_("java.lang", "string", "toString", "string()", strSelf),
    J_("java.lang", "string", "formatted", "string(object,...)", strFormatted),
    JS("java.lang", "string", "join", "string(object,object,...)", strJoin),
    JS("java.lang", "string", "valueOf", "string(bool)", strValueOf), JS("java.lang", "string", "valueOf", "string(char)", strValueOf),
    JS("java.lang", "string", "valueOf", "string(int)", strValueOf), JS("java.lang", "string", "valueOf", "string(long)", strValueOf),
    JS("java.lang", "string", "valueOf", "string(float)", strValueOf), JS("java.lang", "string", "valueOf", "string(double)", strValueOf),
    JS("java.lang", "string", "valueOf", "string(array<char>)", strValueOf), JS("java.lang", "string", "valueOf", "string(object)", strValueOf),
    JS("java.lang", "string", "valueOf", "string(array<char>,int,int)", strValueOfRange),
    JS("java.lang", "string", "copyValueOf", "string(array<char>)", strValueOf), JS("java.lang", "string", "copyValueOf", "string(array<char>,int,int)", strValueOfRange),
    JS("java.lang", "string", "format", "string(string,object,...)", strFormat),
    JS("java.lang", "string", "#new", "string()", strNew), JS("java.lang", "string", "#new", "string(string)", strNew),
    JS("java.lang", "string", "#new", "string(array<char>)", strNew), JS("java.lang", "string", "#new", "string(array<char>,int,int)", strNew),
    JS("java.lang", "string", "#new", "string(j:StringBuilder)", strNew),
    // StringBuilder
    {L::Java, "java.lang", "StringBuilder", "#ctor", "self()", sbNew, Ct | St}, {L::Java, "java.lang", "StringBuilder", "#ctor", "self(int)", sbNew, Ct | St},
    {L::Java, "java.lang", "StringBuilder", "#ctor", "self(string)", sbNew, Ct | St}, {L::Java, "java.lang", "StringBuilder", "#ctor", "self(j:StringBuilder)", sbNew, Ct | St},
    J_("java.lang", "StringBuilder", "append", "self(bool)", sbAppend), J_("java.lang", "StringBuilder", "append", "self(char)", sbAppend),
    J_("java.lang", "StringBuilder", "append", "self(int)", sbAppend), J_("java.lang", "StringBuilder", "append", "self(long)", sbAppend),
    J_("java.lang", "StringBuilder", "append", "self(float)", sbAppend), J_("java.lang", "StringBuilder", "append", "self(double)", sbAppend),
    J_("java.lang", "StringBuilder", "append", "self(array<char>)", sbAppend), J_("java.lang", "StringBuilder", "append", "self(string)", sbAppend),
    J_("java.lang", "StringBuilder", "append", "self(object)", sbAppend), J_("java.lang", "StringBuilder", "append", "self(object,int,int)", sbAppendRange),
    J_("java.lang", "StringBuilder", "insert", "self(int,bool)", sbInsert), J_("java.lang", "StringBuilder", "insert", "self(int,char)", sbInsert),
    J_("java.lang", "StringBuilder", "insert", "self(int,int)", sbInsert), J_("java.lang", "StringBuilder", "insert", "self(int,long)", sbInsert),
    J_("java.lang", "StringBuilder", "insert", "self(int,double)", sbInsert), J_("java.lang", "StringBuilder", "insert", "self(int,string)", sbInsert),
    J_("java.lang", "StringBuilder", "insert", "self(int,object)", sbInsert),
    J_("java.lang", "StringBuilder", "delete", "self(int,int)", sbDelete), J_("java.lang", "StringBuilder", "deleteCharAt", "self(int)", sbDeleteCharAt),
    J_("java.lang", "StringBuilder", "reverse", "self()", sbReverse), J_("java.lang", "StringBuilder", "setCharAt", "void(int,char)", sbSetCharAt),
    J_("java.lang", "StringBuilder", "charAt", "char(int)", sbCharAt), J_("java.lang", "StringBuilder", "length", "int()", sbLength),
    J_("java.lang", "StringBuilder", "isEmpty", "bool()", sbIsEmpty),
    J_("java.lang", "StringBuilder", "indexOf", "int(string)", sbIndexOf), J_("java.lang", "StringBuilder", "indexOf", "int(string,int)", sbIndexOf),
    J_("java.lang", "StringBuilder", "lastIndexOf", "int(string)", sbLastIndexOf), J_("java.lang", "StringBuilder", "lastIndexOf", "int(string,int)", sbLastIndexOf),
    J_("java.lang", "StringBuilder", "replace", "self(int,int,string)", sbReplace), J_("java.lang", "StringBuilder", "setLength", "void(int)", sbSetLength),
    J_("java.lang", "StringBuilder", "substring", "string(int)", sbSubstring), J_("java.lang", "StringBuilder", "substring", "string(int,int)", sbSubstring),
    J_("java.lang", "StringBuilder", "toString", "string()", sbToString), J_("java.lang", "StringBuilder", "compareTo", "int(self)", sbCompareTo),
    // Math (e StrictMath)
    JS("java.lang", "Math", "sqrt", "double(double)", m1<mSqrt>), JS("java.lang", "Math", "cbrt", "double(double)", m1<mCbrt>),
    JS("java.lang", "Math", "sin", "double(double)", m1<mSin>), JS("java.lang", "Math", "cos", "double(double)", m1<mCos>),
    JS("java.lang", "Math", "tan", "double(double)", m1<mTan>), JS("java.lang", "Math", "asin", "double(double)", m1<mAsin>),
    JS("java.lang", "Math", "acos", "double(double)", m1<mAcos>), JS("java.lang", "Math", "atan", "double(double)", m1<mAtan>),
    JS("java.lang", "Math", "sinh", "double(double)", m1<mSinh>), JS("java.lang", "Math", "cosh", "double(double)", m1<mCosh>),
    JS("java.lang", "Math", "tanh", "double(double)", m1<mTanh>), JS("java.lang", "Math", "exp", "double(double)", m1<mExp>),
    JS("java.lang", "Math", "log", "double(double)", m1<mLog>), JS("java.lang", "Math", "log10", "double(double)", m1<mLog10>),
    JS("java.lang", "Math", "log1p", "double(double)", m1<mLog1p>), JS("java.lang", "Math", "expm1", "double(double)", m1<mExpm1>),
    JS("java.lang", "Math", "floor", "double(double)", m1<mFloor>), JS("java.lang", "Math", "ceil", "double(double)", m1<mCeil>),
    JS("java.lang", "Math", "rint", "double(double)", m1<mRint>), JS("java.lang", "Math", "toRadians", "double(double)", m1<mToRad>),
    JS("java.lang", "Math", "toDegrees", "double(double)", m1<mToDeg>), JS("java.lang", "Math", "signum", "double(double)", m1<mSignum>),
    JS("java.lang", "Math", "signum", "float(float)", mSignumF),
    JS("java.lang", "Math", "pow", "double(double,double)", mPow), JS("java.lang", "Math", "atan2", "double(double,double)", mAtan2),
    JS("java.lang", "Math", "hypot", "double(double,double)", mHypot), JS("java.lang", "Math", "IEEEremainder", "double(double,double)", mIEEE),
    JS("java.lang", "Math", "scalb", "double(double,int)", mScalb), JS("java.lang", "Math", "scalb", "float(float,int)", mScalbF),
    JS("java.lang", "Math", "abs", "int(int)", mAbsI), JS("java.lang", "Math", "abs", "long(long)", mAbsL),
    JS("java.lang", "Math", "abs", "float(float)", mAbsF), JS("java.lang", "Math", "abs", "double(double)", mAbsD),
    JS("java.lang", "Math", "max", "int(int,int)", mMaxI<true>), JS("java.lang", "Math", "max", "long(long,long)", mMaxL<true>),
    JS("java.lang", "Math", "max", "float(float,float)", mMaxF<true>), JS("java.lang", "Math", "max", "double(double,double)", mMaxD<true>),
    JS("java.lang", "Math", "min", "int(int,int)", mMaxI<false>), JS("java.lang", "Math", "min", "long(long,long)", mMaxL<false>),
    JS("java.lang", "Math", "min", "float(float,float)", mMaxF<false>), JS("java.lang", "Math", "min", "double(double,double)", mMaxD<false>),
    JS("java.lang", "Math", "round", "long(double)", mRoundD), JS("java.lang", "Math", "round", "int(float)", mRoundF),
    JS("java.lang", "Math", "floorDiv", "int(int,int)", mFloorDivI), JS("java.lang", "Math", "floorDiv", "long(long,long)", mFloorDivI),
    JS("java.lang", "Math", "floorMod", "int(int,int)", mFloorModI), JS("java.lang", "Math", "floorMod", "long(long,long)", mFloorModI),
    JS("java.lang", "Math", "floorMod", "int(long,int)", mFloorModI),
    JS("java.lang", "Math", "addExact", "int(int,int)", (mExact<0, false>)), JS("java.lang", "Math", "addExact", "long(long,long)", (mExact<0, true>)),
    JS("java.lang", "Math", "subtractExact", "int(int,int)", (mExact<1, false>)), JS("java.lang", "Math", "subtractExact", "long(long,long)", (mExact<1, true>)),
    JS("java.lang", "Math", "multiplyExact", "int(int,int)", (mExact<2, false>)), JS("java.lang", "Math", "multiplyExact", "long(long,long)", (mExact<2, true>)),
    JS("java.lang", "Math", "negateExact", "int(int)", (mExact<3, false>)), JS("java.lang", "Math", "negateExact", "long(long)", (mExact<3, true>)),
    JS("java.lang", "Math", "incrementExact", "int(int)", (mExact<4, false>)), JS("java.lang", "Math", "incrementExact", "long(long)", (mExact<4, true>)),
    JS("java.lang", "Math", "decrementExact", "int(int)", (mExact<5, false>)), JS("java.lang", "Math", "decrementExact", "long(long)", (mExact<5, true>)),
    JS("java.lang", "Math", "toIntExact", "int(long)", (mExact<6, false>)),
    JS("java.lang", "Math", "random", "double()", mRandom),
    // Integer, Long, Short, Byte
    JS("java.lang", "Integer", "parseInt", "int(string)", wParse<VK::I32>), JS("java.lang", "Integer", "parseInt", "int(string,int)", wParse<VK::I32>),
    JS("java.lang", "Integer", "valueOf", "Integer(string)", wValueOf<VK::I32>), JS("java.lang", "Integer", "valueOf", "Integer(int)", wValueOf<VK::I32>),
    JS("java.lang", "Integer", "valueOf", "Integer(string,int)", wValueOf<VK::I32>),
    JS("java.lang", "Integer", "toString", "string(int)", wToStringRadix<32>), JS("java.lang", "Integer", "toString", "string(int,int)", wToStringRadix<32>),
    JS("java.lang", "Integer", "toBinaryString", "string(int)", (wToUnsignedText<2, 32>)), JS("java.lang", "Integer", "toHexString", "string(int)", (wToUnsignedText<16, 32>)),
    JS("java.lang", "Integer", "toOctalString", "string(int)", (wToUnsignedText<8, 32>)),
    JS("java.lang", "Integer", "compare", "int(int,int)", wCompare), JS("java.lang", "Integer", "sum", "int(int,int)", wSumI),
    JS("java.lang", "Integer", "max", "int(int,int)", mMaxI<true>), JS("java.lang", "Integer", "min", "int(int,int)", mMaxI<false>),
    JS("java.lang", "Integer", "signum", "int(int)", wSignum), JS("java.lang", "Integer", "bitCount", "int(int)", wBitCount),
    JS("java.lang", "Integer", "reverse", "int(int)", wReverse), JS("java.lang", "Integer", "reverseBytes", "int(int)", wReverseBytes),
    JS("java.lang", "StrictMath", "pow", "double(double,double)", smPow), JS("java.lang", "StrictMath", "log", "double(double)", smLog),
    JS("java.lang", "Integer", "rotateLeft", "int(int,int)", wRotate<true>), JS("java.lang", "Integer", "rotateRight", "int(int,int)", wRotate<false>),
    JS("java.lang", "Long", "rotateLeft", "long(long,int)", wRotateL<true>), JS("java.lang", "Long", "rotateRight", "long(long,int)", wRotateL<false>),
    JS("java.lang", "Long", "reverse", "long(long)", wReverseL), JS("java.lang", "Long", "highestOneBit", "long(long)", wHighestOneL),
    JS("java.lang", "Long", "lowestOneBit", "long(long)", wLowestOneL),
    JS("java.lang", "Math", "clamp", "int(long,int,int)", mathClamp), JS("java.lang", "Math", "clamp", "double(double,double,double)", mathClamp),
    JS("java.lang", "Character", "toChars", "array<char>(int)", cToChars), JS("java.lang", "Character", "toString", "string(int)", cToString),
    JS("java.lang", "Integer", "highestOneBit", "int(int)", wHighestOne), JS("java.lang", "Integer", "lowestOneBit", "int(int)", wLowestOne),
    JS("java.lang", "Integer", "numberOfTrailingZeros", "int(int)", wTrailing), JS("java.lang", "Integer", "numberOfLeadingZeros", "int(int)", wLeading),
    JS("java.lang", "Integer", "hashCode", "int(int)", wHashStatic), JS("java.lang", "Integer", "abs", "int(int)", mAbsI),
    JS("java.lang", "Long", "parseLong", "long(string)", wParse<VK::I64>), JS("java.lang", "Long", "parseLong", "long(string,int)", wParse<VK::I64>),
    JS("java.lang", "Long", "valueOf", "Long(string)", wValueOf<VK::I64>), JS("java.lang", "Long", "valueOf", "Long(long)", wValueOf<VK::I64>),
    JS("java.lang", "Long", "toString", "string(long)", wToStringRadix<64>), JS("java.lang", "Long", "toString", "string(long,int)", wToStringRadix<64>),
    JS("java.lang", "Long", "toBinaryString", "string(long)", (wToUnsignedText<2, 64>)), JS("java.lang", "Long", "toHexString", "string(long)", (wToUnsignedText<16, 64>)),
    JS("java.lang", "Long", "toOctalString", "string(long)", (wToUnsignedText<8, 64>)),
    JS("java.lang", "Long", "compare", "int(long,long)", wCompare), JS("java.lang", "Long", "sum", "long(long,long)", wSumL),
    JS("java.lang", "Long", "max", "long(long,long)", mMaxL<true>), JS("java.lang", "Long", "min", "long(long,long)", mMaxL<false>),
    JS("java.lang", "Long", "signum", "int(long)", wSignum), JS("java.lang", "Long", "bitCount", "int(long)", wBitCountL),
    JS("java.lang", "Long", "numberOfTrailingZeros", "int(long)", wTrailingL), JS("java.lang", "Long", "numberOfLeadingZeros", "int(long)", wLeadingL),
    JS("java.lang", "Long", "hashCode", "int(long)", wHashStatic), JS("java.lang", "Long", "abs", "long(long)", mAbsL),
    JS("java.lang", "Short", "parseShort", "short(string)", wParse<VK::I16>), JS("java.lang", "Short", "valueOf", "Short(short)", wValueOf<VK::I16>),
    JS("java.lang", "Short", "valueOf", "Short(string)", wValueOf<VK::I16>), JS("java.lang", "Short", "toString", "string(short)", wToStringRadix<32>),
    JS("java.lang", "Short", "compare", "int(short,short)", wCompare), JS("java.lang", "Short", "hashCode", "int(short)", wHashStatic),
    JS("java.lang", "Byte", "parseByte", "schar(string)", wParse<VK::I8>), JS("java.lang", "Byte", "valueOf", "Byte(schar)", wValueOf<VK::I8>),
    JS("java.lang", "Byte", "valueOf", "Byte(string)", wValueOf<VK::I8>), JS("java.lang", "Byte", "toString", "string(schar)", wToStringRadix<32>),
    JS("java.lang", "Byte", "compare", "int(schar,schar)", wCompare), JS("java.lang", "Byte", "hashCode", "int(schar)", wHashStatic),
    // metodi dei wrapper (ricevente Integer...)
    // Number (Object qui): intValue(), doubleValue()... dei wrapper numerici
    J_("java.lang", "object", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "object", "longValue", "long()", wValue<VK::I64>),
    J_("java.lang", "object", "doubleValue", "double()", wValue<VK::F64>), J_("java.lang", "object", "floatValue", "float()", wValue<VK::F32>),
    J_("java.lang", "object", "shortValue", "short()", wValue<VK::I16>), J_("java.lang", "object", "byteValue", "schar()", wValue<VK::I8>),
    J_("java.lang", "Integer", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "Integer", "longValue", "long()", wValue<VK::I64>),
    J_("java.lang", "Integer", "doubleValue", "double()", wValue<VK::F64>), J_("java.lang", "Integer", "floatValue", "float()", wValue<VK::F32>),
    J_("java.lang", "Integer", "shortValue", "short()", wValue<VK::I16>), J_("java.lang", "Integer", "byteValue", "schar()", wValue<VK::I8>),
    J_("java.lang", "Integer", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Integer", "equals", "bool(object)", wEquals),
    J_("java.lang", "Integer", "hashCode", "int()", wHashCode), J_("java.lang", "Integer", "toString", "string()", wToString),
    J_("java.lang", "Long", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "Long", "longValue", "long()", wValue<VK::I64>),
    J_("java.lang", "Long", "doubleValue", "double()", wValue<VK::F64>), J_("java.lang", "Long", "floatValue", "float()", wValue<VK::F32>),
    J_("java.lang", "Long", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Long", "equals", "bool(object)", wEquals),
    J_("java.lang", "Long", "hashCode", "int()", wHashCode), J_("java.lang", "Long", "toString", "string()", wToString),
    J_("java.lang", "Short", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "Short", "shortValue", "short()", wValue<VK::I16>),
    J_("java.lang", "Short", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Short", "equals", "bool(object)", wEquals),
    J_("java.lang", "Short", "hashCode", "int()", wHashCode), J_("java.lang", "Short", "toString", "string()", wToString),
    J_("java.lang", "Byte", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "Byte", "byteValue", "schar()", wValue<VK::I8>),
    J_("java.lang", "Byte", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Byte", "equals", "bool(object)", wEquals),
    J_("java.lang", "Byte", "hashCode", "int()", wHashCode), J_("java.lang", "Byte", "toString", "string()", wToString),
    // Double, Float
    JS("java.lang", "Double", "parseDouble", "double(string)", dParse), JS("java.lang", "Double", "valueOf", "Double(string)", dValueOf),
    JS("java.lang", "Double", "valueOf", "Double(double)", dValueOf), JS("java.lang", "Double", "toString", "string(double)", dToString),
    JS("java.lang", "Double", "compare", "int(double,double)", wCompare), JS("java.lang", "Double", "isNaN", "bool(double)", dIsNaN),
    JS("java.lang", "Double", "isInfinite", "bool(double)", dIsInf), JS("java.lang", "Double", "isFinite", "bool(double)", dIsFinite),
    JS("java.lang", "Double", "sum", "double(double,double)", wSumD), JS("java.lang", "Double", "max", "double(double,double)", mMaxD<true>),
    JS("java.lang", "Double", "min", "double(double,double)", mMaxD<false>), JS("java.lang", "Double", "doubleToLongBits", "long(double)", dToBits),
    JS("java.lang", "Double", "longBitsToDouble", "double(long)", dFromBits), JS("java.lang", "Double", "hashCode", "int(double)", wHashStatic),
    JS("java.lang", "Float", "parseFloat", "float(string)", fParse), JS("java.lang", "Float", "valueOf", "Float(string)", fValueOf),
    JS("java.lang", "Float", "valueOf", "Float(float)", fValueOf), JS("java.lang", "Float", "toString", "string(float)", fToString),
    JS("java.lang", "Float", "compare", "int(float,float)", wCompare), JS("java.lang", "Float", "isNaN", "bool(float)", dIsNaN),
    JS("java.lang", "Float", "isInfinite", "bool(float)", dIsInf), JS("java.lang", "Float", "floatToIntBits", "int(float)", fToBits),
    JS("java.lang", "Float", "intBitsToFloat", "float(int)", fFromBits),
    JS("java.lang", "Float", "max", "float(float,float)", mMaxF<true>), JS("java.lang", "Float", "min", "float(float,float)", mMaxF<false>),
    JS("java.lang", "Float", "hashCode", "int(float)", wHashStatic),
    J_("java.lang", "Double", "doubleValue", "double()", wValue<VK::F64>), J_("java.lang", "Double", "intValue", "int()", wValue<VK::I32>),
    J_("java.lang", "Double", "longValue", "long()", wValue<VK::I64>), J_("java.lang", "Double", "floatValue", "float()", wValue<VK::F32>),
    J_("java.lang", "Double", "isNaN", "bool()", dIsNaN), J_("java.lang", "Double", "isInfinite", "bool()", dIsInf),
    J_("java.lang", "Double", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Double", "equals", "bool(object)", wEquals),
    J_("java.lang", "Double", "hashCode", "int()", wHashCode), J_("java.lang", "Double", "toString", "string()", wToString),
    J_("java.lang", "Float", "floatValue", "float()", wValue<VK::F32>), J_("java.lang", "Float", "doubleValue", "double()", wValue<VK::F64>),
    J_("java.lang", "Float", "intValue", "int()", wValue<VK::I32>), J_("java.lang", "Float", "isNaN", "bool()", dIsNaN),
    J_("java.lang", "Float", "compareTo", "int(self)", wCompareTo), J_("java.lang", "Float", "equals", "bool(object)", wEquals),
    J_("java.lang", "Float", "hashCode", "int()", wHashCode), J_("java.lang", "Float", "toString", "string()", wToString),
    // Character
    JS("java.lang", "Character", "isDigit", "bool(char)", cIsDigit), JS("java.lang", "Character", "isLetter", "bool(char)", cIsLetter),
    JS("java.lang", "Character", "isLetterOrDigit", "bool(char)", cIsLetterOrDigit), JS("java.lang", "Character", "isAlphabetic", "bool(int)", cIsAlphabetic),
    JS("java.lang", "Character", "isWhitespace", "bool(char)", cIsWhitespace), JS("java.lang", "Character", "isSpaceChar", "bool(char)", cIsSpaceChar),
    JS("java.lang", "Character", "isUpperCase", "bool(char)", cIsUpper), JS("java.lang", "Character", "isLowerCase", "bool(char)", cIsLower),
    JS("java.lang", "Character", "isDigit", "bool(int)", cIsDigit), JS("java.lang", "Character", "isLetter", "bool(int)", cIsLetter),
    JS("java.lang", "Character", "isWhitespace", "bool(int)", cIsWhitespace), JS("java.lang", "Character", "isUpperCase", "bool(int)", cIsUpper),
    JS("java.lang", "Character", "isLowerCase", "bool(int)", cIsLower), JS("java.lang", "Character", "isLetterOrDigit", "bool(int)", cIsLetterOrDigit),
    JS("java.lang", "Character", "toUpperCase", "char(char)", cToUpper), JS("java.lang", "Character", "toLowerCase", "char(char)", cToLower),
    JS("java.lang", "Character", "toUpperCase", "int(int)", cToUpper), JS("java.lang", "Character", "toLowerCase", "int(int)", cToLower),
    JS("java.lang", "Character", "getNumericValue", "int(char)", cNumeric), JS("java.lang", "Character", "digit", "int(char,int)", cDigit),
    JS("java.lang", "Character", "forDigit", "char(int,int)", cForDigit), JS("java.lang", "Character", "toString", "string(char)", cToString),
    JS("java.lang", "Character", "valueOf", "Character(char)", cValueOf), JS("java.lang", "Character", "compare", "int(char,char)", cCompare),
    JS("java.lang", "Character", "hashCode", "int(char)", wHashStatic),
    J_("java.lang", "Character", "charValue", "char()", wValue<VK::C16>), J_("java.lang", "Character", "compareTo", "int(self)", wCompareTo),
    J_("java.lang", "Character", "equals", "bool(object)", wEquals), J_("java.lang", "Character", "hashCode", "int()", wHashCode),
    J_("java.lang", "Character", "toString", "string()", wToString),
    // Boolean
    JS("java.lang", "Boolean", "parseBoolean", "bool(string)", bParse), JS("java.lang", "Boolean", "valueOf", "Boolean(string)", bValueOf),
    JS("java.lang", "Boolean", "valueOf", "Boolean(bool)", bValueOf), JS("java.lang", "Boolean", "toString", "string(bool)", strValueOf),
    JS("java.lang", "Boolean", "logicalAnd", "bool(bool,bool)", bLogic<0>), JS("java.lang", "Boolean", "logicalOr", "bool(bool,bool)", bLogic<1>),
    JS("java.lang", "Boolean", "logicalXor", "bool(bool,bool)", bLogic<2>), JS("java.lang", "Boolean", "compare", "int(bool,bool)", bCompare),
    JS("java.lang", "Boolean", "hashCode", "int(bool)", wHashStatic),
    J_("java.lang", "Boolean", "booleanValue", "bool()", wValue<VK::Bool>), J_("java.lang", "Boolean", "compareTo", "int(self)", wCompareTo),
    J_("java.lang", "Boolean", "equals", "bool(object)", wEquals), J_("java.lang", "Boolean", "hashCode", "int()", wHashCode),
    J_("java.lang", "Boolean", "toString", "string()", wToString),
    // Object (metodi su qualsiasi riferimento) e Objects
    J_("java.lang", "object", "toString", "string()", objToString), J_("java.lang", "object", "equals", "bool(object)", objEquals),
    J_("java.lang", "object", "hashCode", "int()", objHashCode), J_("java.lang", "object", "getClass", "j:Class()", objGetClass),
    J_("java.lang", "Integer", "getClass", "j:Class()", objGetClass), J_("java.lang", "string", "getClass", "j:Class()", objGetClass),
    J_("java.lang", "Exception", "getClass", "j:Class()", objGetClass),
    J_("java.lang", "Class", "getName", "string()", classGetName), J_("java.lang", "Class", "getSimpleName", "string()", classGetSimpleName),
    J_("java.lang", "Class", "toString", "string()", classToString), J_("java.lang", "Class", "getSuperclass", "j:Class()", classGetSuperclass),
    JS("java.util", "Objects", "equals", "bool(object,object)", objsEquals), JS("java.util", "Objects", "hashCode", "int(object)", objsHashCode),
    JS("java.util", "Objects", "hash", "int(object,...)", objsHash), JS("java.util", "Objects", "toString", "string(object)", objsToString),
    JS("java.util", "Objects", "toString", "string(object,string)", objsToString), JS("java.util", "Objects", "isNull", "bool(object)", objsIsNull),
    JS("java.util", "Objects", "nonNull", "bool(object)", objsNonNull), JS("java.util", "Objects", "requireNonNull", "arg0(object)", objsRequire),
    JS("java.util", "Objects", "requireNonNull", "arg0(object,string)", objsRequire), JS("java.util", "Objects", "requireNonNullElse", "arg0(object,object)", objsRequireElse),
    JS("java.util", "Objects", "compare", "int(object,object,func)", objsCompare),
    // eccezioni (Throwable)
    J_("java.lang", "Exception", "getMessage", "string()", excGetMessage), J_("java.lang", "Exception", "#getMessage", "string()", excGetMessageBase),
    J_("java.lang", "Exception", "getLocalizedMessage", "string()", excGetMessage), J_("java.lang", "Exception", "#getLocalizedMessage", "string()", excGetMessageBase),
    J_("java.lang", "Exception", "getCause", "j:Throwable()", excGetCause), J_("java.lang", "Exception", "initCause", "self(j:Throwable)", excInitCause),
    J_("java.lang", "Exception", "toString", "string()", excToString), J_("java.lang", "Exception", "#toString", "string()", excToString),
    J_("java.lang", "Exception", "printStackTrace", "void()", excPrintStackTrace), J_("java.lang", "Exception", "printStackTrace", "void(j:PrintStream)", excPrintStackTrace),
    J_("java.lang", "Exception", "getStackTrace", "array<string>()", excGetStackTrace),
    J_("java.lang", "Exception", "addSuppressed", "void(j:Throwable)", excAddSuppressed), J_("java.lang", "Exception", "getSuppressed", "array<j:Throwable>()", excGetSuppressed),
};
#undef J_
#undef JS
} // namespace

const NativeEntry* libJavaLangEntries(std::size_t& n) { n = sizeof(kJava) / sizeof(kJava[0]); return kJava; }
std::string javaTraceText(Vm& vm, const Value& ex) { return javaTrace(vm, ex); }
namespace jv {
void printUncaught(Vm& vm, const Value& ex) {
    if (!ex.holdsObj() || ex.o->kind != OK::Inst) { conOut(vm, 2, "Exception in thread \"main\" " + toStr(vm, ex) + "\n"); return; }
    conOut(vm, 2, "Exception in thread \"main\" " + javaTrace(vm, ex));
}
} // namespace jv

} // namespace fx::prog
