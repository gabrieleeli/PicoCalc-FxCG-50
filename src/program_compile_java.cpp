// Regole di Java nel compilatore comune (v1.21.0, solo Pimoroni Pico Plus 2 W):
// nomi dei tipi di java.lang/java.util/java.io con il controllo degli import,
// wrapper (Integer...) come primitivi "boxed" con identita', interfacce
// funzionali di java.util.function come tipi funzione, classi delle eccezioni.
// Progetto: docs/reports/ANALISI_FONTI_v1.21.0.md §4, §5, §9.
#include "program_compile.hpp"
#include <algorithm>
#include <cstring>
#include <set>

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

bool Compiler::javaNativeSub(NK from, NK to) {
    if (from == to) return true;
    auto list = [](NK k) { return k == NK::JArrayList || k == NK::JLinkedList || k == NK::JStack || k == NK::JList; };
    auto set = [](NK k) { return k == NK::JHashSet || k == NK::JLinkedHashSet || k == NK::JTreeSet || k == NK::JSortedSet || k == NK::JSet; };
    auto deque = [](NK k) { return k == NK::JArrayDeque || k == NK::JLinkedList || k == NK::JDeque; };
    auto queue = [&](NK k) { return deque(k) || k == NK::JPriorityQueue || k == NK::JQueue; };
    auto map = [](NK k) { return k == NK::JHashMap || k == NK::JLinkedHashMap || k == NK::JTreeMap || k == NK::JSortedMap || k == NK::JMap; };
    switch (to) {
    case NK::JList: return list(from);
    case NK::JSet: return set(from);
    case NK::JSortedSet: return from == NK::JTreeSet;
    case NK::JDeque: return deque(from);
    case NK::JQueue: return queue(from);
    case NK::JCollection: return list(from) || set(from) || queue(from);
    case NK::JMap: return map(from);
    case NK::JSortedMap: return from == NK::JTreeMap;
    case NK::JReader: return from == NK::JReader;
    case NK::JWriter: return from == NK::JWriter || from == NK::JPrintStream;
    case NK::JPrintStream: return from == NK::JPrintStream;
    default: return false;
    }
}
std::vector<TypeP> Compiler::diamondArgs(std::size_t n) {
    // new X<>(): gli argomenti del tipo voluto (List<Integer> l = new ArrayList<>()), altrimenti Object
    TypeP h = diamondHint_ ? stripRef(diamondHint_) : nullptr;
    if (h && h->k == TK::Native && h->args.size() == n) return h->args;
    if (h && h->k == TK::Class && h->cls && h->cls->typeArgs.size() == n) return h->cls->typeArgs;
    return std::vector<TypeP>(n, tObject_);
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
        if (t->args.size() == 1 && syms_[t->args[0]->name] == "<>") return diamondArgs(want);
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

// ---------------------------------------------------------------- wrapper (Integer...): boxing e unboxing
bool Compiler::javaBoxing(TypeP from, TypeP to, Pos at, bool explicitCast, const EV* src) {
    const bool fb = from->boxed, tb = to->boxed;
    // primitivo -> Object/Number/T: boxing con l'identita'
    if (to->k == TK::Dynamic && !fb && isNumeric(from) && from->k != TK::Enum) { emit(Op::Box, 0, static_cast<std::uint8_t>(vkOf(from))); return true; }
    // Object -> primitivo: (int) o = (Integer) o poi unboxing
    if (from->k == TK::Dynamic && !tb && isNumeric(to) && to->k != TK::Enum) {
        emit(Op::CastBox, 0, static_cast<std::uint8_t>(vkOf(to)));
        emit(Op::Unbox, 0, 0, static_cast<std::uint16_t>(constString("Cannot unbox a null value", false)));
        return true;
    }
    if (from->k == TK::Dynamic && tb) { emit(Op::CastBox, 0, static_cast<std::uint8_t>(vkOf(unboxedOf(to)))); return true; }
    if (!fb && !tb) return false;
    if (from->k == TK::Null) { if (tb) return true; error("null non e' un valore di " + typeName(to), at); }
    if (fb && tb) {
        if (from->k == to->k) return true;
        error("conversione da " + typeName(from) + " a " + typeName(to) + " non possibile", at);
    }
    if (tb) {
        if (!isNumeric(from) || from->k == TK::Enum) error("conversione da " + typeName(from) + " a " + typeName(to) + " non possibile", at);
        TypeP p = unboxedOf(to);
        if (from->k != p->k) {
            const bool constFits = src && src->hasConst && (p->k == TK::I8 || p->k == TK::I16 || p->k == TK::C16) && isIntegral(from) && from->k != TK::Bool;
            if (!constFits && !explicitCast) error("conversione implicita da " + typeName(from) + " a " + typeName(to) + " non possibile (in Java " + typeName(from) + " diventa " + typeName(boxedFor(from)) + ")", at);
            if (explicitCast && from->k != p->k && !constFits) error("cast da " + typeName(from) + " a " + typeName(to) + " non possibile in Java", at);
            convert(from, p, at, true, src);
        }
        emit(Op::Box, 0, static_cast<std::uint8_t>(vkOf(p)));
        return true;
    }
    // da wrapper
    if (to->k == TK::Dynamic) return true;                                    // Integer -> Object
    if (isNumeric(to) && to->k != TK::Enum) {
        const std::string msg = "Cannot invoke \"" + std::string(from->k == TK::I32 ? "java.lang.Integer.intValue()" : from->k == TK::I64 ? "java.lang.Long.longValue()" :
                                from->k == TK::F64 ? "java.lang.Double.doubleValue()" : from->k == TK::F32 ? "java.lang.Float.floatValue()" :
                                from->k == TK::Bool ? "java.lang.Boolean.booleanValue()" : from->k == TK::C16 ? "java.lang.Character.charValue()" :
                                from->k == TK::I16 ? "java.lang.Short.shortValue()" : "java.lang.Byte.byteValue()") + "\"" +
                                (nullName_.empty() ? std::string() : " because \"" + nullName_ + "\" is null");
        emit(Op::Unbox, 0, 0, static_cast<std::uint16_t>(constString(msg, false)));
        TypeP p = unboxedOf(from);
        if (p != to) convert(p, to, at, explicitCast, nullptr);
        return true;
    }
    error("conversione da " + typeName(from) + " a " + typeName(to) + " non possibile", at);
}

// ---------------------------------------------------------------- switch (classico, con le frecce, espressione)
namespace {
void collectYields(Node* s, std::vector<Node*>& out) {
    if (!s) return;
    switch (s->k) {
    case K::Yield: out.push_back(s->a); return;
    case K::Lambda: case K::Class: return;
    case K::Switch: if (s->ival == 1) return; break;
    default: break;
    }
    for (Node* x : {s->a, s->b, s->c, s->d}) if (x && x->k != K::Lambda) collectYields(x, out);
    for (Node* x : s->list) collectYields(x, out);
}
} // namespace
EV Compiler::javaSwitch(Node* n, bool asExpr) {
    EV r;
    setPos(n->a->pos);
    EV e = expr(n->a);
    load(e, n->a->pos);
    TypeP t = stripRef(e.type);
    SwitchBuild sb;
    if (t->boxed) { convert(t, unboxedOf(t), n->a->pos); t = unboxedOf(t); }
    if (t->k == TK::Class && t->cls && t->cls->javaEnum) {
        sb.enumCls = t->cls;
        const FieldInfo* fo = findField(t->cls, "$ordinal");
        if (!fo) error("enum senza ordinal", n->a->pos);
        emit(Op::GetF, fo->slot);                          // null -> NullPointerException
        t = tI32_;
    } else if (t->k == TK::Str) {
        sb.strings = true;
        emit(Op::Unbox, 0, 0, static_cast<std::uint16_t>(constString("Cannot invoke \"String.hashCode()\" because the value of the switch is null", false)));
    } else if (!isIntegral(t) || t->k == TK::I64 || t->k == TK::Bool) {
        error("switch su un valore di tipo " + typeName(t) + " non ammesso in Java (int, char, String, enum)", n->a->pos);
    }
    if (!sb.strings) convert(t, tI64_, n->a->pos, true);
    // switch-espressione: tipo dei valori (yield e rami con la freccia)
    YieldCtx yc;
    const TypeP want = switchWant_;
    switchWant_ = nullptr;
    if (asExpr && want && stripRef(want)->k != TK::Dynamic) {
        yc.type = stripRef(want);
        yc.slot = addLocal("", yc.type, n->pos).slot;
    } else if (asExpr) {
        std::vector<Node*> ys;
        collectYields(n->b, ys);
        if (ys.empty()) error("lo switch-espressione non produce valori", n->pos);
        TypeP rt = nullptr;
        bool same = true, allNum = true;
        for (Node* y : ys) {
            EV p;
            try { p = exprType(y); } catch (const Error&) { continue; }   // nomi locali del ramo: dal ramo stesso
            TypeP yt = stripRef(p.type);
            if (yt->k == TK::Null) { allNum = false; continue; }
            if (!isNumeric(yt) || yt->k == TK::Enum) allNum = false;
            if (!rt) rt = yt;
            else if (rt != yt) same = false;
        }
        if (!rt) rt = tObject_;
        if (!same) {
            if (allNum) {
                TypeP acc = unboxedOf(rt);
                for (Node* y : ys) {
                    EV p;
                    try { p = exprType(y); } catch (const Error&) { continue; }
                    TypeP yt = unboxedOf(stripRef(p.type));
                    if (yt->k != TK::Bool && acc->k != TK::Bool) acc = arithmetic(acc, yt, y->pos);
                }
                rt = acc;
            } else rt = tObject_;
        }
        yc.type = rt;
        yc.slot = addLocal("", rt, n->pos).slot;
    }
    const std::int32_t sw = emit(Op::Switch, 0);
    LoopCtx lc;
    lc.isSwitch = true;
    pushScope();
    lc.scopeDepth = scopes_.size();
    lc.finallyDepth = static_cast<std::int32_t>(finallies_.size());
    if (asExpr) {
        yc.scopeDepth = scopes_.size();
        yc.finallyDepth = lc.finallyDepth;
        yields_.push_back(yc);
    }
    loops_.push_back(lc);
    switchCases_.push_back(&sb);
    block(n->b, false);
    std::int32_t fallOut = -1;
    if (asExpr) {
        // un ramo a blocco che finisce senza yield: errore come javac (qui a tempo di esecuzione)
        fallOut = emit(Op::Fault, static_cast<std::int32_t>(FaultKind::InvalidOp), 0, static_cast<std::uint16_t>(constString("ramo dello switch-espressione senza yield", false)));
    }
    switchCases_.pop_back();
    lc = loops_.back();
    loops_.pop_back();
    popScope();
    std::int32_t noMatch = -1;
    if (asExpr && sb.defaultTarget < 0) {
        // senza default: un enum deve avere tutte le costanti; gli altri tipi vogliono default
        if (!sb.enumCls) error("lo switch-espressione non copre tutti i valori: manca default", n->pos);
        for (const auto& ev : sb.enumCls->enumValues) {
            bool covered = false;
            for (const auto& c : sb.cases) if (c.first == ev.second) covered = true;
            if (!covered) error("lo switch-espressione non copre la costante " + ev.first + ": aggiungi il case o default", n->pos);
        }
        noMatch = emit(Op::Fault, static_cast<std::int32_t>(FaultKind::InvalidOp), 0, static_cast<std::uint16_t>(constString("MatchException", false)));
    }
    const std::int32_t end = here();
    SwitchTable tab;
    tab.strings = sb.strings;
    for (auto& c : sb.cases) tab.cases.push_back(c);
    std::sort(tab.cases.begin(), tab.cases.end());
    for (auto& c : sb.strCases) {
        const std::int32_t idx = constString(c.first, true);
        tab.strCases.push_back({prog_.strings[static_cast<std::size_t>(idx)].wide, c.second});
    }
    tab.fallback = sb.defaultTarget >= 0 ? sb.defaultTarget : (noMatch >= 0 ? noMatch : end);
    prog_.switches.push_back(std::move(tab));
    patch(sw, static_cast<std::int32_t>(prog_.switches.size() - 1));
    for (std::int32_t b : lc.breaks) patch(b, end);
    (void)fallOut;
    if (asExpr) {
        YieldCtx y = yields_.back();
        yields_.pop_back();
        for (std::int32_t j : y.jumps) patch(j, end);
        emit(Op::LoadL, y.slot);
        r.type = y.type;
    } else {
        r.cat = EV::Void;
        r.type = tVoid_;
    }
    return r;
}

// ---------------------------------------------------------------- for-each su un Iterable
Node* Compiler::javaForEachLowered(Node* n) {
    const Pos at = n->pos;
    const Sym it = syms_.intern("$it" + std::to_string(++lambdaCount_));
    auto mk = [&](K k) { return pool_.node(k, at); };
    auto member = [&](Node* recv, const char* m) { Node* x = mk(K::Member); x->a = recv; x->sym = syms_.intern(m); return x; };
    auto callOf = [&](Node* recv, const char* m) { Node* c = mk(K::Call); c->a = member(recv, m); return c; };
    auto nameOf = [&](Sym s) { Node* x = mk(K::Name); x->sym = s; return x; };
    Node* loop = mk(K::For);
    Node* init = mk(K::VarDecl);
    Node* d0 = mk(K::Declarator);
    d0->sym = it;
    d0->type = pool_.type(TF::Auto, at);
    d0->type->name = syms_.intern("var");
    d0->op = 1;
    d0->a = callOf(n->b, "iterator");
    init->list.push_back(d0);
    loop->a = init;
    loop->b = callOf(nameOf(it), "hasNext");
    Node* body = mk(K::Block);
    Node* decl = mk(K::VarDecl);
    Node* d1 = mk(K::Declarator);
    d1->sym = n->a->sym;
    d1->type = n->a->type;
    d1->mods = n->a->mods;
    d1->op = 1;
    d1->a = callOf(nameOf(it), "next");
    decl->list.push_back(d1);
    body->list.push_back(decl);
    body->list.push_back(n->c);
    loop->d = body;
    return loop;
}

// ---------------------------------------------------------------- interfacce funzionali e riferimenti a metodi
Function* Compiler::javaSamOf(ClassInfo* c) {
    if (!c || !c->isInterface) return nullptr;
    completeClass(c);
    Function* sam = nullptr;
    std::vector<ClassInfo*> todo{c};
    for (std::size_t i = 0; i < todo.size(); ++i) {
        for (Function* m : todo[i]->methods) {
            if (m->isStatic || !m->isAbstract || m->defined) continue;
            // i metodi di Object dichiarati nell'interfaccia non contano
            if ((m->simple == "equals" && m->params.size() == 1) || (m->simple == "hashCode" && m->params.empty()) || (m->simple == "toString" && m->params.empty())) continue;
            if (sam && (sam->simple != m->simple || sam->params.size() != m->params.size())) return nullptr;
            if (!sam) sam = m;
        }
        for (ClassInfo* b : todo[i]->interfaces) todo.push_back(b);
    }
    return sam;
}
TypeP Compiler::javaFunctional(TypeP t) {
    t = stripRef(t);
    if (!t) return nullptr;
    if (t->k == TK::Func) return t;
    if (t->k != TK::Class || !t->cls) return nullptr;
    Function* sam = javaSamOf(t->cls);
    if (!sam) return nullptr;
    std::vector<TypeP> ps;
    for (const Param& p : sam->params) ps.push_back(p.type);
    return funcOf(sam->ret, ps);
}
// Tipo::metodo, oggetto::metodo, Tipo::new -> la lambda equivalente
// (p0, p1...) -> Tipo.metodo(p0, p1...) | p0.metodo(p1...) | oggetto.metodo(p0...) | new Tipo(p0...)
Node* Compiler::javaMethodRef(Node* ref, TypeP want) {
    TypeP fnT = javaFunctional(want);
    if (!fnT) error("un riferimento a metodo va assegnato a un'interfaccia funzionale", ref->pos);
    const std::size_t n = fnT->args.size();
    const std::string m = syms_[ref->sym];
    Node* recv = ref->a;
    auto param = [&](std::size_t i) { Node* p = pool_.node(K::Param, ref->pos); p->sym = syms_.intern("$p" + std::to_string(i)); return p; };
    auto pname = [&](std::size_t i) { Node* x = pool_.node(K::Name, ref->pos); x->sym = syms_.intern("$p" + std::to_string(i)); return x; };
    Node* lam = pool_.node(K::Lambda, ref->pos);
    lam->flags = 1;
    lam->op = 1;
    for (std::size_t i = 0; i < n; ++i) lam->list.push_back(param(i));
    Node* call = nullptr;
    // il ricevente e' un tipo? (nome di classe dell'utente o della libreria, String, Integer...)
    bool isType = false;
    ClassInfo* userCls = nullptr;
    std::string libOwner;
    if (recv->k == K::TypeExpr) isType = true;
    else if (recv->k == K::Name || recv->k == K::Member) {
        const std::string nm = syms_[recv->sym];
        bool local = false;
        if (recv->k == K::Name) {
            if (findLocal(nm)) local = true;
            if (!local && cls_ && findField(cls_, nm)) local = true;
        }
        if (!local) {
            // un nome di tipo (ArrayList::new, Persona::getNome) o un valore (lista::add)
            TypeP asType = nullptr;
            if (recv->k == K::Name) {
                TypeNode tn;
                tn.f = TF::Named;
                tn.pos = recv->pos;
                tn.name = recv->sym;
                tn.args = recv->targs;
                try { asType = resolveType(&tn, false); } catch (const Error&) { asType = nullptr; }
            }
            if (asType) {
                isType = true;
                if (asType->k == TK::Class) userCls = asType->cls;
                libOwner = asType->k == TK::Str ? std::string("string") : ownerKey(asType);
            } else {
                EV probe = exprType(recv);
                if (probe.cat == EV::TypeName) {
                    isType = true;
                    if (probe.type && probe.type->k == TK::Class) userCls = probe.type->cls;
                    libOwner = staticClass_.empty() ? ownerKey(probe.type) : staticClass_;
                    staticClass_.clear();
                }
            }
        }
    }
    if (m == "new") {
        if (!isType) error("::new vuole un tipo", ref->pos);
        Node* nw = pool_.node(K::New, ref->pos);
        nw->type = pool_.type(TF::Named, ref->pos);
        nw->type->name = recv->sym;
        if (recv->k == K::Member) {
            std::vector<Sym> q;
            for (Node* x = recv->a; x; x = x->k == K::Member ? x->a : nullptr) { q.insert(q.begin(), x->sym); if (x->k != K::Member) break; }
            nw->type->qual = q;
        }
        if (!recv->targs.empty()) nw->type->args = recv->targs;
        else {
            // ArrayList::new -> new ArrayList<>() con gli argomenti del tipo voluto (diamond)
            TypeNode* d = pool_.type(TF::Named, ref->pos);
            d->name = syms_.intern("<>");
            TypeP probeT = nullptr;
            try { TypeNode tn = *nw->type; probeT = resolveType(&tn, false); } catch (const Error&) { probeT = nullptr; }
            if (!probeT || (probeT->k == TK::Native && !probeT->args.empty()) || (probeT->k == TK::Class && probeT->cls && !probeT->cls->typeArgs.empty())) nw->type->args.push_back(d);
        }
        for (std::size_t i = 0; i < n; ++i) nw->list.push_back(pname(i));
        call = nw;
    } else if (isType) {
        // statico con n argomenti, altrimenti metodo d'istanza del primo argomento
        bool isStatic = false;
        if (userCls) {
            bool found = false;
            for (Function* f : findMethods(userCls, m, &found)) if (f->isStatic && f->params.size() == n) isStatic = true;
        } else {
            for (std::int32_t k : nativeMembers(libOwner, m, NF::Static, 0)) {
                std::vector<TypeP> ps;
                bool variadic = false;
                (void)parseSig(nativeEntry(k).sig, ps, variadic, nullptr, lang_);
                if (ps.size() == n || variadic) isStatic = true;
            }
        }
        Node* c = pool_.node(K::Call, ref->pos);
        Node* mem = pool_.node(K::Member, ref->pos);
        mem->sym = ref->sym;
        if (isStatic) {
            mem->a = recv;
            for (std::size_t i = 0; i < n; ++i) c->list.push_back(pname(i));
        } else {
            if (n == 0) error("Tipo::" + m + " vuole il ricevente come primo parametro", ref->pos);
            mem->a = pname(0);
            for (std::size_t i = 1; i < n; ++i) c->list.push_back(pname(i));
        }
        c->a = mem;
        call = c;
    } else {
        // oggetto::metodo (anche this::m, super::m, System.out::println): il ricevente si valuta una volta
        Node* r = recv;
        if (recv->k != K::This && recv->k != K::Base && !(recv->k == K::Name && findLocal(syms_[recv->sym]))) {
            const bool simple = recv->k == K::Member && recv->a && recv->a->k == K::Name && syms_[recv->a->sym] == "System";
            if (!simple) {
                const std::string tmp = "$mr" + std::to_string(++lambdaCount_);
                EV probe = exprType(recv);
                TypeP rt = stripRef(probe.type);
                LocalVar& v = addLocal(tmp, rt, ref->pos);
                rvalue(recv, rt);
                emit(Op::StoreL, v.slot);
                r = pool_.node(K::Name, ref->pos);
                r->sym = syms_.intern(tmp);
            }
        }
        Node* c = pool_.node(K::Call, ref->pos);
        Node* mem = pool_.node(K::Member, ref->pos);
        mem->a = r;
        mem->sym = ref->sym;
        c->a = mem;
        for (std::size_t i = 0; i < n; ++i) c->list.push_back(pname(i));
        call = c;
    }
    Node* body = pool_.node(K::Block, ref->pos);
    Node* ret = pool_.node(K::Return, ref->pos);
    ret->a = call;
    ret->op = 1;
    body->list.push_back(ret);
    lam->b = body;
    return lam;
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

// ---------------------------------------------------------------- inizializzazione delle classi
// JLS 12.4: una classe si inizializza al primo new, alla prima chiamata di un suo metodo
// static e al primo uso di un suo campo static che non sia una variabile costante; prima
// la superclasse. <clinit> esegue gli inizializzatori static e i blocchi static { }
// nell'ordine del sorgente; fino ad allora i campi valgono zero (0, false, null).
bool Compiler::javaConstExpr(Node* a) {
    if (!a) return false;
    switch (a->k) {
    case K::IntLit: case K::FloatLit: case K::CharLit: case K::StrLit: case K::BoolLit: return true;
    case K::Unary: return javaConstExpr(a->a);
    case K::Binary: return javaConstExpr(a->a) && javaConstExpr(a->b);
    case K::Cond: return javaConstExpr(a->a) && javaConstExpr(a->b) && javaConstExpr(a->c);
    case K::Cast: {
        TypeP t = nullptr;
        try { t = a->type ? resolveType(a->type, false) : nullptr; } catch (const Error&) { t = nullptr; }
        if (!t || t->boxed || !(isNumeric(t) || t->k == TK::Str)) return false;
        return javaConstExpr(a->a);
    }
    case K::Name: {
        NsEntry* e = nullptr;
        try { e = lookupGlobalName(syms_[a->sym], ns_, cls_); } catch (const Error&) { e = nullptr; }
        return e && e->kind == NsEntry::Global && e->global && e->global->javaConst;
    }
    case K::Member: {
        // Classe.COSTANTE di una classe dell'utente
        if (!a->a || a->a->k != K::Name) return false;
        NsEntry* e = nullptr;
        try { e = lookupGlobalName(syms_[a->a->sym], ns_, cls_); } catch (const Error&) { e = nullptr; }
        if (!e || e->kind != NsEntry::Class || !e->cls) return false;
        auto sc = classScope_.find(e->cls);
        if (sc == classScope_.end() || !sc->second) return false;
        NsEntry* m = lookupScoped(sc->second, syms_[a->sym]);
        return m && m->kind == NsEntry::Global && m->global && m->global->javaConst;
    }
    default: return false;
    }
}
bool Compiler::javaConstantInit(Node* a, TypeP t) {
    if (!a || !t || t->boxed) return false;
    if (!(isNumeric(t) || t->k == TK::Str)) return false;
    return javaConstExpr(a);
}
bool Compiler::javaNeedsInit(const ClassInfo* c) const {
    for (; c; c = c->base) {
        if (c->isNative || c->lang != Dialect::Java) return false;
        if (c->staticInit) return true;
    }
    return false;
}
void Compiler::javaTouch(ClassInfo* c) {
    if (lang_ != Dialect::Java || !c || !javaNeedsInit(c)) return;
    // il codice della classe (o di una sua sottoclasse) gira solo a classe gia' inizializzata;
    // cosi' anche le classi locali e anonime dentro i suoi metodi
    for (ClassInfo* k = cls_; k; k = (k->javaAnon || k->javaLocal) ? k->outer : nullptr)
        for (ClassInfo* b = k; b; b = b->base) if (b == c) return;
    emit(Op::ClassInit, c->id);
}
void Compiler::compileJavaClinit(ClassInfo* c) {
    Function* f = c->staticInit;
    const UnitCtx uc = classUnit_[c];
    enterUnitContext(uc.lang, uc.unit, uc.library, uc.ns, c);
    tbind_.clear();
    if (classTbind_.count(c)) tbind_ = classTbind_[c];
    beginFunction(f);
    csCaptured_.clear();
    for (const JavaClinitPart& p : javaClinit_[c]) {
        Node* d = p.node;
        setPos(d->pos);
        markStatement();
        if (!p.g) { statement(d); continue; }
        if (d->a && d->a->k == K::InitList) initFromList(p.g->type, d->a, d->pos);
        else rvalue(d->a, p.g->type);
        emit(Op::StoreG, p.g->slot);
    }
    emit(Op::Ret, 0, 0);
    endFunction();
}

// ---------------------------------------------------------------- classi interne, locali e anonime
// Una classe interna (non static) ha l'oggetto esterno nel campo nascosto this$0; una classe
// locale o anonima anche le variabili locali che usa (effettivamente final) nei campi val$x,
// copiati alla creazione (JLS 8.1.3, 15.9.2). I nomi binari sono quelli di javac: Esterna$Interna,
// Esterna$1 (anonima), Esterna$1Locale (JLS 13.1).
namespace {
void collectNames(Node* n, std::set<std::string>& out, const Symbols& syms, int depth = 0) {
    if (!n || depth > 400) return;
    if (n->k == K::Name && n->sym) out.insert(syms[n->sym]);
    for (Node* x : {n->a, n->b, n->c, n->d}) collectNames(x, out, syms, depth + 1);
    for (Node* x : n->list) collectNames(x, out, syms, depth + 1);
    for (Node* x : n->list2) collectNames(x, out, syms, depth + 1);
}
const char* javaSamByName(const std::string& nm) {
    for (const JavaFunc& f : kJavaFuncs) if (nm == f.name) return f.sam;
    return nullptr;
}
} // namespace
bool Compiler::javaThisAvailable() const {
    if (fn_ && fn_->hasThis) return true;
    return !lambdas_.empty() && lambdas_.back()->outerFn && lambdas_.back()->outerFn->hasThis;
}
bool Compiler::javaLoadThis(Pos at) {
    if (fn_ && fn_->hasThis) { emit(Op::LoadL, 0); return true; }
    if (!lambdas_.empty() && lambdas_.back()->outerFn && lambdas_.back()->outerFn->hasThis) { EV t = captureThis(at); load(t, at); return true; }
    return false;
}
bool Compiler::javaLoadOuter(ClassInfo* want, Pos at, bool required) {
    std::vector<std::int32_t> path;
    ClassInfo* k = cls_;
    bool ok = k && want && javaThisAvailable();
    while (ok && !k->derivesFrom(want)) {
        if (!k->javaInner || k->outerSlot < 0 || !k->outer) { ok = false; break; }
        path.push_back(k->outerSlot);
        k = k->outer;
    }
    if (!ok) {
        if (required) error("non c'e' un oggetto di " + (want ? want->name : std::string("?")) + " che racchiude questo codice (contesto static)", at);
        return false;
    }
    (void)javaLoadThis(at);
    for (std::int32_t s : path) emit(Op::GetF, s);
    return true;
}
void Compiler::javaInitHidden(ClassInfo* c, Node* outerExpr, Pos at) {
    if (lang_ != Dialect::Java || !c) return;
    if (outerExpr && !(c->javaInner && c->outerSlot >= 0)) error("esterno.new " + c->name + "(): " + c->name + " non e' una classe interna", at);
    for (ClassInfo* b = c; b && !b->isNative; b = b->base) {
        if (!b->javaInner || b->outerSlot < 0 || !b->outer) continue;
        emit(Op::Dup);
        if (b == c && outerExpr) {
            rvalue(outerExpr, classType(b->outer));
            // Objects.requireNonNull dell'esterno (come javac)
            emit(Op::Dup);
            emit(Op::CallN, nativeIndex("java.util", "Objects", "requireNonNull", "arg0(object)"), 1, 1);
            emit(Op::Pop);
        } else (void)javaLoadOuter(b->outer, at, true);
        emit(Op::SetF, b->outerSlot);
    }
    for (const JavaCapture& k : javaCaps_[c]) {
        emit(Op::Dup);
        Node* nm = pool_.node(K::Name, at);
        nm->sym = syms_.intern(k.name);
        rvalue(nm, k.type);
        emit(Op::SetF, k.slot);
    }
}
bool Compiler::javaEnclosingMember(const std::string& nm, Node* n, EV& e) {
    if (lang_ != Dialect::Java || !cls_) return false;
    const bool javaCall = n == javaCallee_;
    for (ClassInfo* o = cls_; o; o = o->outer) {
        if (!javaCall) {
            auto ck = javaCaps_.find(o);
            if (ck != javaCaps_.end()) for (const JavaCapture& k : ck->second) {
                if (k.name != nm) continue;
                (void)javaLoadOuter(o, n->pos, true);
                e.cat = EV::Field;
                e.slot = k.slot;
                e.type = k.type;
                e.lvalue = true;
                e.isConst = true;
                return true;
            }
        }
        if (o == cls_) continue;                          // i membri della classe li ha gia' cercati name()
        ClassInfo* owner = nullptr;
        const FieldInfo* f = javaCall ? nullptr : findField(o, nm, &owner);
        if (f) {
            checkAccess(f->access, owner, nm, n->pos);
            if (f->isStatic) {
                e.cat = EV::Global; e.slot = f->slot; e.type = f->type; e.lvalue = true; e.isConst = f->isConst;
                if (GlobalVar* g = globalFor(f->slot)) {
                    if (g->hasConstValue) { e.hasConst = true; e.constValue = g->constValue; }
                    if (!g->javaConst) javaTouch(owner);
                }
                return true;
            }
            if (!javaLoadOuter(o, n->pos, false)) error("il campo '" + nm + "' di " + o->name + " vuole un oggetto (contesto static)", n->pos);
            e.cat = EV::Field;
            e.slot = f->slot;
            e.type = f->type;
            e.lvalue = true;
            return true;
        }
        bool found = false;
        std::vector<Function*> ms = findMethods(o, nm, &found);
        if (found) {
            e.cat = EV::FuncGroup;
            e.fns = ms;
            e.templates = methodTemplates(o, nm);
            e.type = tDyn_;
            bool inst = false;
            for (Function* m : ms) if (!m->isStatic) inst = true;
            e.hasReceiver = inst && javaLoadOuter(o, n->pos, false);
            return true;
        }
    }
    return false;
}
ClassInfo* Compiler::javaLocalClass(Node* cn, TypeP anonBase, const std::string& anonBaseName) {
    ClassInfo* encl = cls_;
    if (!encl) error("classe locale fuori da una classe", cn->pos);
    std::string key = std::to_string(reinterpret_cast<std::uintptr_t>(cn)) + "|" + std::to_string(encl->id) + "|";
    for (const auto& b : tbind_) key += std::to_string(b.second ? b.second->index : -1) + ",";
    auto hit = javaLocalByKey_.find(key);
    if (hit != javaLocalByKey_.end()) return hit->second;
    const bool anon = cn->sym == 0;
    const std::string simple = anon ? std::string() : syms_[cn->sym];
    const int idx = ++javaLocalCount_[{encl, simple}];
    // variabili locali usate dal corpo: si copiano nei campi val$x
    std::set<std::string> names;
    for (Node* m : cn->list) collectNames(m, names, syms_);
    std::vector<JavaCapture> caps;
    for (const std::string& nm : names) {
        TypeP vt = nullptr;
        if (LocalVar* v = findLocal(nm)) { if (v->global < 0 && !nm.empty() && nm[0] != '$') vt = v->type; }
        else for (auto it = lambdas_.rbegin(); it != lambdas_.rend() && !vt; ++it)
            for (const BlockScope& sc : (*it)->outerScopes) for (const LocalVar& v : sc.vars) if (v.name == nm && v.global < 0) vt = v.type;
        if (vt) caps.push_back({nm, stripRef(vt), -1});
    }
    Node* copy = pool_.node(K::Class, cn->pos);
    *copy = *cn;
    copy->sym = syms_.intern(anon ? "$anon" + std::to_string(idx) : "$local" + std::to_string(idx) + simple);
    copy->mods &= ~static_cast<std::uint32_t>(MStatic);
    copy->op = 0;
    ClassInfo* c = declareClass(ns_, copy, encl);
    c->name = anon ? std::to_string(idx) : simple;
    c->javaAnon = anon;
    c->javaLocal = anon ? 0 : static_cast<std::uint16_t>(idx);
    c->javaInner = javaThisAvailable();
    c->isSealed = anon;
    javaCaps_[c] = caps;
    classUnit_[c] = {lang_, unit_, library_, ns_};
    if (!tbind_.empty()) classTbind_[c] = tbind_;
    // le classi locali visibili qui (e la classe stessa) si vedono anche dentro i suoi metodi
    Namespace* sc = classScope_[c];
    for (const BlockScope& b : scopes_) for (const auto& lt : b.localTypes) { NsEntry e; e.kind = NsEntry::Class; e.cls = lt.second; sc->members[lt.first] = e; }
    if (!anon) { NsEntry e; e.kind = NsEntry::Class; e.cls = c; sc->members[simple] = e; }
    if (anon) { javaAnonBase_[c] = anonBase; javaAnonBaseName_[c] = anonBaseName; }
    javaLocalByKey_[key] = c;
    // contesto del metodo che la contiene: si salva e si rimette (completeClass lo cambia)
    Function* saveFn = fn_;
    ClassInfo* saveCls = cls_;
    completeClass(c);
    fn_ = saveFn;
    cls_ = saveCls;
    return c;
}
void Compiler::javaLibBase(ClassInfo* c, TypeP bt, const std::string& nm, Pos at) {
    if (bt->k == TK::Native && !(bt->nk == NK::JIterator || (bt->nk == NK::JCollection && nm == "Iterable")))
        error("una classe dell'utente non puo' estendere o realizzare " + nm + " della libreria (si': Iterator, Iterable, Comparable e le interfacce funzionali)", at);
    std::string sam;
    if (bt->k == TK::Func) {
        const char* s = javaSamByName(nm);
        if (!s) error("interfaccia funzionale " + nm + " non realizzabile da una classe", at);
        sam = s;
    }
    javaLibIfaces_[c].push_back({bt, sam});
}
const std::string* Compiler::javaLibSam(const ClassInfo* c, TypeP f) const {
    std::vector<const ClassInfo*> todo{c};
    for (std::size_t i = 0; i < todo.size() && i < 64; ++i) {
        const ClassInfo* k = todo[i];
        if (!k) continue;
        auto it = javaLibIfaces_.find(const_cast<ClassInfo*>(k));
        if (it != javaLibIfaces_.end()) for (const auto& p : it->second)
            if (p.first->k == TK::Func && p.first->args.size() == f->args.size()) return &p.second;
        todo.push_back(k->base);
        for (const ClassInfo* x : k->interfaces) todo.push_back(x);
    }
    return nullptr;
}
bool Compiler::javaLibImplements(const ClassInfo* c, TypeP n) const {
    std::vector<const ClassInfo*> todo{c};
    for (std::size_t i = 0; i < todo.size() && i < 64; ++i) {
        const ClassInfo* k = todo[i];
        if (!k) continue;
        auto it = javaLibIfaces_.find(const_cast<ClassInfo*>(k));
        if (it != javaLibIfaces_.end()) for (const auto& p : it->second) {
            TypeP t = p.first;
            if (t->k != TK::Native || !(t->nk == n->nk || javaNativeSub(t->nk, n->nk))) continue;
            bool ok = true;
            for (std::size_t a = 0; a < std::min(t->args.size(), n->args.size()); ++a)
                if (t->args[a] != n->args[a] && t->args[a]->k != TK::Dynamic && n->args[a]->k != TK::Dynamic) ok = false;
            if (ok) return true;
        }
        todo.push_back(k->base);
        for (const ClassInfo* x : k->interfaces) todo.push_back(x);
    }
    return false;
}

} // namespace fx::prog
