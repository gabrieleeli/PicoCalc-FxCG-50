// Regole di Java nel compilatore comune (v1.21.0, solo Pimoroni Pico Plus 2 W):
// nomi dei tipi di java.lang/java.util/java.io con il controllo degli import,
// wrapper (Integer...) come primitivi "boxed" con identita', interfacce
// funzionali di java.util.function come tipi funzione, classi delle eccezioni.
// Progetto: docs/reports/ANALISI_FONTI_v1.21.0.md §4, §5, §9.
#include "program_compile.hpp"
#include <algorithm>
#include <cstring>

namespace fx::prog {
using namespace ast;

namespace {
struct JavaNative { const char* scope; const char* name; NK nk; std::uint8_t typeArgs; };
const JavaNative kJavaTypes[] = {
    {"java.util", "ArrayList", NK::JArrayList, 1}, {"java.util", "LinkedList", NK::JLinkedList, 1}, {"java.util", "List", NK::JList, 1},
    {"java.util", "Vector", NK::JArrayList, 1},
    {"java.util", "HashMap", NK::JHashMap, 2}, {"java.util", "LinkedHashMap", NK::JLinkedHashMap, 2}, {"java.util", "TreeMap", NK::JTreeMap, 2},
    {"java.util", "Map", NK::JMap, 2}, {"java.util", "SortedMap", NK::JSortedMap, 2}, {"java.util", "NavigableMap", NK::JSortedMap, 2},
    {"java.util", "HashSet", NK::JHashSet, 1}, {"java.util", "LinkedHashSet", NK::JLinkedHashSet, 1}, {"java.util", "TreeSet", NK::JTreeSet, 1},
    {"java.util", "Set", NK::JSet, 1}, {"java.util", "SortedSet", NK::JSortedSet, 1}, {"java.util", "NavigableSet", NK::JSortedSet, 1},
    {"java.util", "ArrayDeque", NK::JArrayDeque, 1}, {"java.util", "Deque", NK::JDeque, 1}, {"java.util", "Queue", NK::JQueue, 1},
    {"java.util", "Stack", NK::JStack, 1}, {"java.util", "PriorityQueue", NK::JPriorityQueue, 1}, {"java.util", "Collection", NK::JCollection, 1},
    {"java.util", "Iterator", NK::JIterator, 1}, {"java.util", "ListIterator", NK::JIterator, 1}, {"java.util", "Scanner", NK::JScanner, 0},
    {"java.util", "Random", NK::JRandom, 0}, {"java.util", "Optional", NK::JOptional, 1}, {"java.util", "StringJoiner", NK::JStringJoiner, 0},
    {"java.lang", "StringBuilder", NK::JStringBuilder, 0}, {"java.lang", "StringBuffer", NK::JStringBuilder, 0},
    {"java.lang", "Iterable", NK::JCollection, 1},
    {"java.io", "PrintStream", NK::JPrintStream, 0}, {"java.io", "BufferedReader", NK::JReader, 0}, {"java.io", "FileReader", NK::JReader, 0},
    {"java.io", "InputStreamReader", NK::JReader, 0}, {"java.io", "Reader", NK::JReader, 0}, {"java.io", "BufferedWriter", NK::JWriter, 0},
    {"java.io", "FileWriter", NK::JWriter, 0}, {"java.io", "PrintWriter", NK::JWriter, 0}, {"java.io", "Writer", NK::JWriter, 0},
    {"java.io", "File", NK::JFile, 0}, {"java.nio.file", "Path", NK::JFile, 0},
};
// Interfacce funzionali: parametri (indici negli argomenti di tipo, 'i' int, 'd' double, 'l' long),
// risultato (indice, 'v' void, 'b' boolean, 'i', 'd', 'l', 'T' = primo argomento), metodo.
struct JavaFunc { const char* scope; const char* name; const char* params; char ret; const char* sam; std::uint8_t typeArgs; };
const JavaFunc kJavaFuncs[] = {
    {"java.lang", "Runnable", "", 'v', "run", 0},
    {"java.util", "Comparator", "00", 'i', "compare", 1},
    {"java.util.function", "Supplier", "", '0', "get", 1},
    {"java.util.function", "Consumer", "0", 'v', "accept", 1},
    {"java.util.function", "BiConsumer", "01", 'v', "accept", 2},
    {"java.util.function", "Function", "0", '1', "apply", 2},
    {"java.util.function", "BiFunction", "01", '2', "apply", 3},
    {"java.util.function", "UnaryOperator", "0", '0', "apply", 1},
    {"java.util.function", "BinaryOperator", "00", '0', "apply", 1},
    {"java.util.function", "Predicate", "0", 'b', "test", 1},
    {"java.util.function", "BiPredicate", "01", 'b', "test", 2},
    {"java.util.function", "IntBinaryOperator", "ii", 'i', "applyAsInt", 0},
    {"java.util.function", "IntUnaryOperator", "i", 'i', "applyAsInt", 0},
    {"java.util.function", "IntPredicate", "i", 'b', "test", 0},
    {"java.util.function", "IntFunction", "i", '0', "apply", 1},
    {"java.util.function", "IntConsumer", "i", 'v', "accept", 0},
    {"java.util.function", "IntSupplier", "", 'i', "getAsInt", 0},
    {"java.util.function", "ToIntFunction", "0", 'i', "applyAsInt", 1},
    {"java.util.function", "ToLongFunction", "0", 'l', "applyAsLong", 1},
    {"java.util.function", "ToDoubleFunction", "0", 'd', "applyAsDouble", 1},
    {"java.util.function", "ToIntBiFunction", "01", 'i', "applyAsInt", 2},
    {"java.util.function", "DoubleUnaryOperator", "d", 'd', "applyAsDouble", 0},
    {"java.util.function", "DoubleBinaryOperator", "dd", 'd', "applyAsDouble", 0},
    {"java.util.function", "DoubleFunction", "d", '0', "apply", 1},
    {"java.util.function", "DoubleSupplier", "", 'd', "getAsDouble", 0},
    {"java.util.function", "LongUnaryOperator", "l", 'l', "applyAsLong", 0},
    {"java.util.function", "LongBinaryOperator", "ll", 'l', "applyAsLong", 0},
    {"java.util.function", "BooleanSupplier", "", 'b', "getAsBoolean", 0},
};
const char* const kSamNames[] = {"run", "get", "accept", "apply", "test", "compare", "applyAsInt", "applyAsLong", "applyAsDouble",
                                 "getAsInt", "getAsDouble", "getAsBoolean", "getAsLong", nullptr};
std::string dotted(const std::string& path) {
    // "java::util::" -> "java.util"
    std::string s;
    for (std::size_t i = 0; i < path.size(); ++i) {
        if (path.compare(i, 2, "::") == 0) { s += '.'; ++i; continue; }
        s += path[i];
    }
    while (!s.empty() && s.back() == '.') s.pop_back();
    return s;
}
} // namespace

TypeP Compiler::boxedOf(TK k) {
    TypeRef r;
    r.k = k;
    r.boxed = true;
    return intern(r);
}
TypeP Compiler::unboxedOf(TypeP t) const {
    if (!t || !t->boxed) return t;
    return prog_.prim[static_cast<int>(t->k)];
}
TypeP Compiler::boxedFor(TypeP p) {
    if (!p || p->boxed) return p;
    switch (p->k) {
    case TK::Bool: case TK::C16: case TK::I8: case TK::I16: case TK::I32: case TK::I64: case TK::F32: case TK::F64: return boxedOf(p->k);
    default: return p;
    }
}
bool Compiler::javaImported(const std::string& scope, const std::string& name) const {
    if (scope == "java.lang") return true;
    for (const std::string& im : imports_) {
        if (im == scope + "." + name || im == scope + ".*") return true;
    }
    return false;
}
bool Compiler::javaSamName(const std::string& m) const {
    for (const char* const* s = kSamNames; *s; ++s) if (m == *s) return true;
    return false;
}
const char* Compiler::javaSam(TypeP f) const {
    if (!f || f->k != TK::Func) return "apply";
    if (f->args.empty()) return f->ret && f->ret->k == TK::Void ? "run" : "get";
    if (f->ret && f->ret->k == TK::Void) return "accept";
    if (f->ret && f->ret->k == TK::Bool && !f->ret->boxed) return "test";
    return "apply";
}

// Tipo di Java per nome (nullptr: non e' un nome di Java, si cercano le classi dell'utente).
TypeP Compiler::javaType(TypeNode* t, const std::string& path, const std::string& w) {
    // wildcard: ? extends T -> T; ? super T -> T; ? -> Object
    if (w == "?") return t->inner ? resolveType(t->inner, false) : tObject_;
    if (w == "<>") error("<> fuori da new", t->pos);
    std::string pkg = dotted(path);
    const bool qualifiedJava = pkg.rfind("java.", 0) == 0 || pkg == "java";
    // classi dell'utente con lo stesso nome hanno la precedenza sui nomi della libreria
    if (pkg.empty() && !t->inner) {
        for (auto it = tbind_.rbegin(); it != tbind_.rend(); ++it) if (it->first == w) return it->second;
        if (NsEntry* e = lookupGlobalName(w, ns_, cls_)) if (e->kind == NsEntry::Class || e->kind == NsEntry::Template) return nullptr;
    }
    if (!pkg.empty() && !qualifiedJava && pkg != "Map") return nullptr;
    auto args = [&](std::size_t want, const std::string& nm) {
        std::vector<TypeP> as;
        for (TypeNode* a : t->args) {
            TypeP x = resolveType(a, false);
            if (x->k != TK::Dynamic && !x->boxed && isNumeric(x)) error("un argomento di tipo non puo' essere primitivo (" + typeName(x) + "): usa " + typeName(boxedFor(x)), a->pos);
            as.push_back(boxedFor(x));
        }
        if (as.empty() && want) as.assign(want, tObject_);            // tipo grezzo: Object
        if (as.size() != want) error(nm + " vuole " + std::to_string(want) + " argomenti di tipo", t->pos);
        return as;
    };
    auto visible = [&](const char* scope) {
        if (qualifiedJava) { if (pkg != scope) error("tipo '" + pkg + "." + w + "' sconosciuto", t->pos); return; }
        if (!javaImported(scope, w)) error(w + ": manca import " + std::string(scope) + "." + w + " (o " + scope + ".*)", t->pos);
    };
    // java.lang
    if (pkg.empty() || pkg == "java.lang") {
        if (w == "String") { if (!t->args.empty()) error("String non e' generico", t->pos); return tCsStr_; }
        if (w == "Object") return tObject_;
        if (w == "Number" || w == "CharSequence" || w == "Comparable" || w == "Cloneable" || w == "Record" || w == "Enum") { for (TypeNode* a : t->args) (void)resolveType(a, false); return tObject_; }
        if (w == "Integer") return boxedOf(TK::I32);
        if (w == "Long") return boxedOf(TK::I64);
        if (w == "Double") return boxedOf(TK::F64);
        if (w == "Float") return boxedOf(TK::F32);
        if (w == "Short") return boxedOf(TK::I16);
        if (w == "Byte") return boxedOf(TK::I8);
        if (w == "Character") return boxedOf(TK::C16);
        if (w == "Boolean") return boxedOf(TK::Bool);
        if (w == "Void") return tObject_;
        if (w == "Thread" || w == "Class" || w == "ClassLoader" || w == "Process") error(w + " non supportato sulla PicoCalc", t->pos);
    }
    if (pkg == "Map" && w == "Entry") {
        if (!javaImported("java.util", "Map")) error("Map.Entry: manca import java.util.Map (o java.util.*)", t->pos);
        return nativeOf(NK::JMapEntry, args(2, "Map.Entry"));
    }
    if (pkg == "java.util.Map" && w == "Entry") return nativeOf(NK::JMapEntry, args(2, "Map.Entry"));
    for (const JavaFunc& f : kJavaFuncs) {
        if (w != f.name || (!pkg.empty() && pkg != f.scope)) continue;
        visible(f.scope);
        const std::vector<TypeP> as = f.typeArgs ? args(f.typeArgs, w) : std::vector<TypeP>{};
        auto one = [&](char c) -> TypeP {
            switch (c) {
            case 'v': return tVoid_;
            case 'b': return tBool_;
            case 'i': return tI32_;
            case 'd': return tF64_;
            case 'l': return tI64_;
            default: { const std::size_t i = static_cast<std::size_t>(c - '0'); return i < as.size() ? as[i] : tObject_; }
            }
        };
        std::vector<TypeP> ps;
        for (const char* p = f.params; *p; ++p) ps.push_back(one(*p));
        return funcOf(one(f.ret), ps);
    }
    for (const JavaNative& n : kJavaTypes) {
        if (w != n.name || (!pkg.empty() && pkg != n.scope)) continue;
        visible(n.scope);
        return nativeOf(n.nk, args(n.typeArgs, w));
    }
    if (pkg.empty() && (w == "Stream" || w == "IntStream" || w == "Collectors" || w == "DoubleStream" || w == "LongStream"))
        error("gli stream (" + w + ") non sono supportati: usa un ciclo for", t->pos);
    if (pkg.empty() && (w == "BigInteger" || w == "BigDecimal" || w == "LocalDate" || w == "LocalDateTime" || w == "Pattern" || w == "Matcher" ||
                        w == "EnumMap" || w == "EnumSet" || w == "BitSet" || w == "Hashtable" || w == "IdentityHashMap" || w == "WeakHashMap"))
        error(w + " non supportato sulla PicoCalc", t->pos);
    if (qualifiedJava) error("tipo '" + pkg + "." + w + "' non disponibile sulla PicoCalc", t->pos);
    return nullptr;
}

TypeP Compiler::javaSigType(const std::string& name, const std::vector<TypeP>& argsIn) {
    std::vector<TypeP> as = argsIn;
    auto want = [&](std::size_t n) { while (as.size() < n) as.push_back(tObject_); as.resize(n); return as; };
    if (name == "Map.Entry") return nativeOf(NK::JMapEntry, want(2));
    if (name == "Class") return nativeOf(NK::JClass, {});
    if (name == "String") return tCsStr_;
    for (const JavaFunc& f : kJavaFuncs) {
        if (name != f.name) continue;
        const std::vector<TypeP> a = want(f.typeArgs);
        auto one = [&](char c) -> TypeP {
            switch (c) {
            case 'v': return tVoid_;
            case 'b': return tBool_;
            case 'i': return tI32_;
            case 'd': return tF64_;
            case 'l': return tI64_;
            default: { const std::size_t i = static_cast<std::size_t>(c - '0'); return i < a.size() ? a[i] : tObject_; }
            }
        };
        std::vector<TypeP> ps;
        for (const char* p = f.params; *p; ++p) ps.push_back(one(*p));
        return funcOf(one(f.ret), ps);
    }
    for (const JavaNative& n : kJavaTypes) if (name == n.name) return nativeOf(n.nk, want(n.typeArgs));
    error("tipo della libreria '" + name + "' sconosciuto", Pos{});
}

// Classi delle eccezioni di Java (java.lang, java.util, java.io), con i nomi
// qualificati per toString() e getClass().getName().
void Compiler::setupJavaClasses() {
    const int d = static_cast<int>(Dialect::Java);
    auto exc = [&](const std::string& nm, ClassInfo* base, const std::string& pkg) -> ClassInfo* {
        ClassInfo* c = newClass(nm, Dialect::Java);
        c->isNative = true;
        c->isException = true;
        c->base = base;
        c->complete = true;
        if (!base) {
            for (const char* fn : {"#message", "#inner", "#stack", "#param"}) {
                FieldInfo f;
                f.name = fn;
                f.type = std::string(fn) == "#inner" ? tObject_ : tCsStr_;
                f.access = Access::Private;
                f.owner = c;
                f.slot = static_cast<std::int32_t>(c->fields.size());
                c->fields.push_back(f);
            }
            c->slotCount = 4;
        } else {
            c->slotCount = base->slotCount;
        }
        classType(c);
        nativeClasses_["java:" + nm] = c;
        std::string ns;
        for (char ch : pkg) { if (ch == '.') ns += "::"; else ns += ch; }
        Namespace* space = namespaceFor(root_.get(), ns, true);
        NsEntry e;
        e.kind = NsEntry::Class;
        e.cls = c;
        space->members[nm] = e;
        // java.lang e' sempre visibile; gli altri pacchetti con import (si cercano anche nella radice)
        if (pkg == "java.lang") root_->members[nm] = e;
        c->qualified = ns + "::" + nm;
        return c;
    };
    ClassInfo* thr = exc("Throwable", nullptr, "java.lang");
    ClassInfo* ex = exc("Exception", thr, "java.lang");
    ClassInfo* rt = exc("RuntimeException", ex, "java.lang");
    ClassInfo* err = exc("Error", thr, "java.lang");
    ClassInfo* ar = exc("ArithmeticException", rt, "java.lang");
    ClassInfo* ioob = exc("IndexOutOfBoundsException", rt, "java.lang");
    ClassInfo* aioob = exc("ArrayIndexOutOfBoundsException", ioob, "java.lang");
    exc("StringIndexOutOfBoundsException", ioob, "java.lang");
    ClassInfo* npe = exc("NullPointerException", rt, "java.lang");
    ClassInfo* cce = exc("ClassCastException", rt, "java.lang");
    ClassInfo* iae = exc("IllegalArgumentException", rt, "java.lang");
    ClassInfo* nfe = exc("NumberFormatException", iae, "java.lang");
    ClassInfo* ise = exc("IllegalStateException", rt, "java.lang");
    ClassInfo* uoe = exc("UnsupportedOperationException", rt, "java.lang");
    exc("NegativeArraySizeException", rt, "java.lang");
    exc("ArrayStoreException", rt, "java.lang");
    exc("CloneNotSupportedException", ex, "java.lang");
    exc("InterruptedException", ex, "java.lang");
    ClassInfo* soe = exc("StackOverflowError", err, "java.lang");
    ClassInfo* oom = exc("OutOfMemoryError", err, "java.lang");
    exc("AssertionError", err, "java.lang");
    exc("ConcurrentModificationException", rt, "java.util");
    ClassInfo* nse = exc("NoSuchElementException", rt, "java.util");
    exc("InputMismatchException", nse, "java.util");
    exc("EmptyStackException", rt, "java.util");
    ClassInfo* ife = exc("IllegalFormatException", iae, "java.util");
    exc("IllegalFormatConversionException", ife, "java.util");
    exc("MissingFormatArgumentException", ife, "java.util");
    exc("UnknownFormatConversionException", ife, "java.util");
    exc("PatternSyntaxException", iae, "java.util.regex");
    ClassInfo* io = exc("IOException", ex, "java.io");
    ClassInfo* fnf = exc("FileNotFoundException", io, "java.io");
    exc("UncheckedIOException", rt, "java.io");
    ClassInfo* fse = exc("FileSystemException", io, "java.nio.file");
    ClassInfo* nsf = exc("NoSuchFileException", fse, "java.nio.file");
    exc("AccessDeniedException", fse, "java.nio.file");
    ClassInfo* fxe = exc("FxException", rt, "java.lang");
    prog_.exceptionRoot[d] = thr;
    auto& f = prog_.faultClass[d];
    f[static_cast<int>(FaultKind::Generic)] = rt;
    f[static_cast<int>(FaultKind::NullPointer)] = npe;
    f[static_cast<int>(FaultKind::Index)] = aioob;
    f[static_cast<int>(FaultKind::DivZero)] = ar;
    f[static_cast<int>(FaultKind::Overflow)] = ar;
    f[static_cast<int>(FaultKind::Cast)] = cce;
    f[static_cast<int>(FaultKind::Memory)] = oom;
    f[static_cast<int>(FaultKind::Stack)] = soe;
    f[static_cast<int>(FaultKind::Argument)] = iae;
    f[static_cast<int>(FaultKind::Format)] = nfe;
    f[static_cast<int>(FaultKind::Key)] = nse;
    f[static_cast<int>(FaultKind::InvalidOp)] = ise;
    f[static_cast<int>(FaultKind::Io)] = io;
    f[static_cast<int>(FaultKind::NotFound)] = fnf;
    f[static_cast<int>(FaultKind::Unauthorized)] = fnf;
    f[static_cast<int>(FaultKind::NotSupported)] = uoe;
    f[static_cast<int>(FaultKind::NotImplemented)] = uoe;
    f[static_cast<int>(FaultKind::Generic) + 20] = fxe;
    (void)nsf;
}

} // namespace fx::prog
