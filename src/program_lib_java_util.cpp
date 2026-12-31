// Libreria di Java, java.util e java.io (v1.21.0, solo Pimoroni Pico Plus 2 W):
// ArrayList, LinkedList, ArrayDeque, Stack, PriorityQueue (heap del JDK),
// HashMap/HashSet con i secchi e le catene del JDK (stesso ordine
// d'iterazione), LinkedHashMap/LinkedHashSet, TreeMap/TreeSet (Comparable o
// Comparator), iteratori con ConcurrentModificationException, viste keySet,
// values, entrySet, Map.Entry, List.of/Set.of/Map.of immutabili, Collections,
// Arrays, Optional, StringJoiner, Scanner, Random (generatore documentato del
// JDK), combinatori di Comparator/Function/Predicate, File, BufferedReader,
// FileWriter, PrintWriter, Files. docs/reports/ANALISI_FONTI_v1.21.0.md §5.4-§5.6.
#include "program_lib_java.hpp"
#include "program_fdlibm.hpp"
#include "program_regex.hpp"
#include "file_store.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <limits>

namespace fx::prog {
using namespace lib;
using namespace jv;

namespace {
constexpr std::uint8_t FFixed = 64;                    // Arrays.asList: dimensione fissa

// ================================================================ mappe di Java (modi 2, 3, 4)
std::uint32_t tableSizeFor(std::int64_t cap) {
    if (cap <= 1) return 1;
    std::uint32_t n = 1;
    while (n < cap && n < (1u << 30)) n <<= 1;
    return n;
}
std::int32_t spread(std::int32_t h) { const std::uint32_t u = static_cast<std::uint32_t>(h); return static_cast<std::int32_t>(u ^ (u >> 16)); }
void jmResize(MapObj* m) {
    const std::uint32_t oldCap = m->jcap;
    std::uint32_t newCap, newThr;
    if (oldCap > 0) {
        newCap = oldCap << 1;
        newThr = oldCap >= 16 ? m->jthr << 1 : static_cast<std::uint32_t>(static_cast<float>(newCap) * 0.75f);
    } else {
        newCap = m->jthr > 0 ? m->jthr : 16;
        newThr = static_cast<std::uint32_t>(static_cast<float>(newCap) * 0.75f);
    }
    std::vector<std::int32_t> order;
    for (std::uint32_t b = 0; b < oldCap; ++b) for (std::int32_t c = m->buckets[b]; c >= 0; c = m->next[static_cast<std::size_t>(c)]) order.push_back(c);
    m->buckets.assign(newCap, -1);
    std::vector<std::int32_t> tails(newCap, -1);
    for (std::int32_t c : order) {
        const std::uint32_t b = static_cast<std::uint32_t>(m->hashes[static_cast<std::size_t>(c)]) & (newCap - 1);
        m->next[static_cast<std::size_t>(c)] = -1;
        if (tails[b] < 0) m->buckets[b] = c; else m->next[static_cast<std::size_t>(tails[b])] = c;
        tails[b] = c;
    }
    m->jcap = newCap;
    m->jthr = newThr;
}
std::int32_t treeFind(Vm& vm, MapObj* m, const Value& key, std::size_t& pos) {
    std::size_t lo = 0, hi = m->order.size();
    while (lo < hi) {
        const std::size_t mid = (lo + hi) / 2;
        const int c = compare(vm, m->keys[m->order[mid]], key, &m->cmp);
        if (c < 0) lo = mid + 1;
        else if (c > 0) hi = mid;
        else { pos = mid; return static_cast<std::int32_t>(m->order[mid]); }
    }
    pos = lo;
    return -1;
}
std::uint32_t newCell(MapObj* m) {
    std::uint32_t cell;
    if (!m->freeSlots.empty()) { cell = m->freeSlots.back(); m->freeSlots.pop_back(); }
    else {
        cell = static_cast<std::uint32_t>(m->keys.size());
        m->keys.push_back(Value()); m->vals.push_back(Value()); m->used.push_back(0);
        m->next.push_back(-1); m->hashes.push_back(0); m->seqs.push_back(0);
    }
    return cell;
}
} // namespace

std::int32_t javaMapFind(Vm& vm, MapObj* m, const Value& key) {
    if (m->mode == 4) { std::size_t pos = 0; if (m->count == 0) { if (key.isNull()) npe(vm, "TreeMap: chiave null"); return -1; } return treeFind(vm, m, key, pos); }
    if (m->jcap == 0) return -1;
    const std::int32_t h = spread(hash(vm, key));
    for (std::int32_t c = m->buckets[static_cast<std::uint32_t>(h) & (m->jcap - 1)]; c >= 0; c = m->next[static_cast<std::size_t>(c)]) {
        if (m->hashes[static_cast<std::size_t>(c)] != h) continue;
        const Value& k = m->keys[static_cast<std::size_t>(c)];
        if ((k.holdsObj() && key.holdsObj() && k.o == key.o) || equals(vm, key, k)) return c;
    }
    return -1;
}
namespace {
[[noreturn]] void unsupported(Vm& vm) { vm.raise("UnsupportedOperationException", ""); }
void checkMutable(Vm& vm, Obj* o) { if (o->flags & FReadOnly) unsupported(vm); }
// put: la vecchia associazione (o null) in old; true se la chiave era nuova
bool jmPut(Vm& vm, MapObj* m, const Value& key, const Value& val, Value* old) {
    if (m->mode == 4) {
        if (m->count == 0) (void)compare(vm, key, key, &m->cmp);   // TreeMap: null e chiavi non confrontabili
        std::size_t pos = 0;
        const std::int32_t at = m->count ? treeFind(vm, m, key, pos) : -1;
        if (at >= 0) { if (old) *old = m->vals[static_cast<std::size_t>(at)]; if (!m->isSet) m->vals[static_cast<std::size_t>(at)] = val; return false; }
        const std::uint32_t cell = newCell(m);
        m->keys[cell] = key; m->vals[cell] = val; m->used[cell] = 1;
        m->order.insert(m->order.begin() + static_cast<std::ptrdiff_t>(pos), cell);
        ++m->count; ++m->version;
        if (old) *old = Value::null();
        return true;
    }
    if (m->jcap == 0) jmResize(m);
    const std::int32_t h = spread(hash(vm, key));
    const std::uint32_t b = static_cast<std::uint32_t>(h) & (m->jcap - 1);
    std::int32_t tail = -1;
    for (std::int32_t c = m->buckets[b]; c >= 0; c = m->next[static_cast<std::size_t>(c)]) {
        tail = c;
        if (m->hashes[static_cast<std::size_t>(c)] != h) continue;
        const Value& k = m->keys[static_cast<std::size_t>(c)];
        if ((k.holdsObj() && key.holdsObj() && k.o == key.o) || equals(vm, key, k)) {
            if (old) *old = m->vals[static_cast<std::size_t>(c)];
            if (!m->isSet) m->vals[static_cast<std::size_t>(c)] = val;
            return false;
        }
    }
    const std::uint32_t cell = newCell(m);
    m->keys[cell] = key; m->vals[cell] = val; m->used[cell] = 1; m->hashes[cell] = h; m->next[cell] = -1; m->seqs[cell] = ++m->jseq;
    if (tail < 0) m->buckets[b] = static_cast<std::int32_t>(cell); else m->next[static_cast<std::size_t>(tail)] = static_cast<std::int32_t>(cell);
    ++m->count;
    ++m->version;
    if (m->count > m->jthr) jmResize(m);
    if (old) *old = Value::null();
    return true;
}
void jmEraseCell(MapObj* m, std::uint32_t cell) {
    if (m->mode == 4) {
        m->order.erase(std::remove(m->order.begin(), m->order.end(), cell), m->order.end());
    } else {
        const std::uint32_t b = static_cast<std::uint32_t>(m->hashes[cell]) & (m->jcap - 1);
        std::int32_t prev = -1;
        for (std::int32_t c = m->buckets[b]; c >= 0; prev = c, c = m->next[static_cast<std::size_t>(c)]) {
            if (static_cast<std::uint32_t>(c) != cell) continue;
            if (prev < 0) m->buckets[b] = m->next[cell]; else m->next[static_cast<std::size_t>(prev)] = m->next[cell];
            break;
        }
    }
    m->used[cell] = 0;
    m->keys[cell] = Value();
    m->vals[cell] = Value();
    m->freeSlots.push_back(cell);
    --m->count;
    ++m->version;
}
bool jmRemove(Vm& vm, MapObj* m, const Value& key, Value* old) {
    const std::int32_t at = javaMapFind(vm, m, key);
    if (at < 0) { if (old) *old = Value::null(); return false; }
    if (old) *old = m->vals[static_cast<std::size_t>(at)];
    jmEraseCell(m, static_cast<std::uint32_t>(at));
    return true;
}
void jmClear(MapObj* m) {
    if (m->count == 0) return;
    m->keys.clear(); m->vals.clear(); m->used.clear(); m->next.clear(); m->hashes.clear(); m->seqs.clear(); m->order.clear(); m->freeSlots.clear();
    if (m->jcap) m->buckets.assign(m->jcap, -1);          // la tabella resta della stessa dimensione
    m->count = 0;
    ++m->version;
}
} // namespace
std::vector<std::uint32_t> javaMapOrder(Vm& vm, MapObj* m) {
    (void)vm;
    std::vector<std::uint32_t> out;
    out.reserve(m->count);
    if (m->mode == 4) { out.assign(m->order.begin(), m->order.end()); return out; }
    if (m->mode == 3) {
        for (std::uint32_t i = 0; i < m->keys.size(); ++i) if (m->used[i]) out.push_back(i);
        std::sort(out.begin(), out.end(), [&](std::uint32_t a, std::uint32_t b) { return m->seqs[a] < m->seqs[b]; });
        return out;
    }
    if (m->mode < 2) return mapCells(m);
    for (std::uint32_t b = 0; b < m->jcap; ++b) for (std::int32_t c = m->buckets[b]; c >= 0; c = m->next[static_cast<std::size_t>(c)]) out.push_back(static_cast<std::uint32_t>(c));
    return out;
}

namespace {
// ================================================================ accesso agli oggetti
VecObj* jvec(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Cannot invoke a method of a collection because the value is null");
    Obj* o = objArg(vm, v);
    if (o->kind != OK::Vec) vm.fault(FaultKind::Cast, "operazione di lista su " + className(vm, v));
    return static_cast<VecObj*>(o);
}
MapObj* jmap(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Cannot invoke a method of a collection because the value is null");
    Obj* o = objArg(vm, v);
    if (o->kind != OK::Map) vm.fault(FaultKind::Cast, "operazione di mappa su " + className(vm, v));
    return static_cast<MapObj*>(o);
}
NK runtimeNk(const Obj* o) { return o && o->type && o->type->k == TK::Native ? o->type->nk : NK::None; }
bool isPQ(const Obj* o) { return runtimeNk(o) == NK::JPriorityQueue; }
[[noreturn]] void ioobe(Vm& vm, std::int64_t i, std::size_t n) {
    vm.raise("IndexOutOfBoundsException", "Index " + std::to_string(i) + " out of bounds for length " + std::to_string(n));
}
void checkIndex(Vm& vm, std::int64_t i, std::size_t n) { if (i < 0 || static_cast<std::size_t>(i) >= n) ioobe(vm, i, n); }
// elementi di qualsiasi Iterable (lista, insieme, mappa-vista, coda, array)
std::vector<Value> elements(Vm& vm, const Value& v);
NativeObj* view(Vm& vm, const Value& v) { return nativeArg(vm, v); }
std::int32_t indexOfEq(Vm& vm, VecObj* l, const Value& x) {
    for (std::size_t i = 0; i < l->items.size(); ++i) if (equals(vm, x, l->items[i])) return static_cast<std::int32_t>(i);
    return -1;
}
// ---------------------------------------------------------------- PriorityQueue (algoritmi del JDK)
void pqSiftUp(Vm& vm, VecObj* q, std::size_t k, Value x) {
    while (k > 0) {
        const std::size_t parent = (k - 1) >> 1;
        const Value e = q->items[parent];
        if (compare(vm, x, e, &q->aux) >= 0) break;
        q->items[k] = e;
        k = parent;
    }
    q->items[k] = x;
}
void pqSiftDown(Vm& vm, VecObj* q, std::size_t k, Value x, std::size_t n) {
    const std::size_t half = n >> 1;
    while (k < half) {
        std::size_t child = (k << 1) + 1;
        Value c = q->items[child];
        const std::size_t right = child + 1;
        if (right < n && compare(vm, c, q->items[right], &q->aux) > 0) c = q->items[child = right];
        if (compare(vm, x, c, &q->aux) <= 0) break;
        q->items[k] = c;
        k = child;
    }
    q->items[k] = x;
}
void pqOffer(Vm& vm, VecObj* q, const Value& x) {
    if (x.isNull()) npe(vm, "PriorityQueue: elemento null");
    ++q->version;
    q->items.push_back(x);
    if (q->items.size() == 1) (void)compare(vm, x, x, &q->aux);   // elementi non confrontabili: ClassCastException subito
    pqSiftUp(vm, q, q->items.size() - 1, x);
}
Value pqPoll(Vm& vm, VecObj* q) {
    if (q->items.empty()) return Value::null();
    ++q->version;
    const Value result = q->items[0];
    const std::size_t n = q->items.size() - 1;
    const Value x = q->items[n];
    q->items.pop_back();
    if (n > 0) pqSiftDown(vm, q, 0, x, n);
    return result;
}
void pqRemoveAt(Vm& vm, VecObj* q, std::size_t i) {
    ++q->version;
    const std::size_t s = q->items.size() - 1;
    if (s == i) { q->items.pop_back(); return; }
    const Value moved = q->items[s];
    q->items.pop_back();
    pqSiftDown(vm, q, i, moved, s);
    if (q->items[i].holdsObj() == moved.holdsObj() && equals(vm, q->items[i], moved) && (!moved.holdsObj() || q->items[i].o == moved.o)) pqSiftUp(vm, q, i, moved);
}
void pqHeapify(Vm& vm, VecObj* q) {
    const std::size_t n = q->items.size();
    for (std::size_t i = n >> 1; i-- > 0;) pqSiftDown(vm, q, i, q->items[i], n);
}

// ================================================================ costruzione
Value newOf(Vm& vm, TypeP t) {
    Value v = vm.newNative(t);
    v.o->lang = static_cast<std::uint16_t>(Dialect::Java);
    return v;
}
void collCtor(Vm& vm, NativeCall& c) {
    // new ArrayList<>(), (int), (Collection); LinkedList, ArrayDeque, Stack, PriorityQueue (anche Comparator)
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    VecObj* l = static_cast<VecObj*>(v.o);
    const bool pq = c.type && c.type->nk == NK::JPriorityQueue;
    for (int i = 0; i < c.argc; ++i) {
        const Value& a = c.args[i];
        if (isNum(a.k)) {
            if (a.i < 0 || (pq && a.i < 1)) vm.raise("IllegalArgumentException", pq ? "" : "Illegal Capacity: " + std::to_string(a.i));
            continue;
        }
        if (a.isNull()) { if (i == 0 && !pq) npe(vm, "Cannot invoke \"java.util.Collection.toArray()\" because \"c\" is null"); continue; }
        if (a.k == VK::Fn || (a.holdsObj() && a.o->kind == OK::Native && static_cast<NativeObj*>(a.o)->nk == NK::JFunc)) { l->aux = a; continue; }
        // copia di una collezione
        if (pq && a.holdsObj() && a.o->kind == OK::Vec && isPQ(a.o)) { l->aux = static_cast<VecObj*>(a.o)->aux; }
        if (pq && a.holdsObj() && a.o->kind == OK::Map && static_cast<MapObj*>(a.o)->mode == 4) l->aux = static_cast<MapObj*>(a.o)->cmp;
        for (const Value& e : elements(vm, a)) l->items.push_back(e);
        if (pq) { for (const Value& e : l->items) if (e.isNull()) npe(vm, "PriorityQueue: elemento null"); pqHeapify(vm, l); }
        if (c.type && c.type->nk == NK::JArrayDeque) for (const Value& e : l->items) if (e.isNull()) npe(vm, "ArrayDeque: elemento null");
    }
    c.ret = v;
}
void mapCtor(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    for (int i = 0; i < c.argc; ++i) {
        const Value& a = c.args[i];
        if (isNum(a.k)) {
            if (a.k == VK::F32 || a.k == VK::F64) { if (!(a.d > 0)) vm.raise("IllegalArgumentException", "Illegal load factor: " + realToString(a.d, a.k == VK::F32)); continue; }
            if (a.i < 0) vm.raise("IllegalArgumentException", "Illegal initial capacity: " + std::to_string(a.i));
            m->jthr = tableSizeFor(a.i);
            if (a.i == 0) m->jthr = 1;
            continue;
        }
        if (a.k == VK::Fn || (a.holdsObj() && a.o->kind == OK::Native && static_cast<NativeObj*>(a.o)->nk == NK::JFunc)) { m->cmp = a; continue; }
        if (a.isNull()) { if (m->mode == 4) continue; npe(vm, "Cannot invoke \"java.util.Map.size()\" because \"m\" is null"); }
        if (a.holdsObj() && a.o->kind == OK::Map) {
            MapObj* src = static_cast<MapObj*>(a.o);
            if (m->mode == 4 && src->mode == 4) m->cmp = src->cmp;
            if (!m->isSet) {
                // dimensionamento del JDK (putMapEntries con la tabella vuota)
                if (m->mode != 4 && src->count > 0) {
                    const double dt = std::ceil(static_cast<double>(src->count) / 0.75);
                    const std::uint32_t t = static_cast<std::uint32_t>(dt);
                    if (t > m->jthr) m->jthr = tableSizeFor(t);
                }
                for (std::uint32_t cell : javaMapOrder(vm, src)) (void)jmPut(vm, m, src->keys[cell], src->vals[cell], nullptr);
                continue;
            }
        }
        // HashSet(Collection): HashMap.newHashMap(max(n, 12)) del JDK 19+
        const std::vector<Value> es = elements(vm, a);
        if (m->isSet && m->mode != 4) {
            const std::size_t want = std::max<std::size_t>(es.size(), 12);
            m->jthr = tableSizeFor(static_cast<std::int64_t>(std::ceil(static_cast<double>(want) / 0.75)));
        }
        for (const Value& e : es) (void)jmPut(vm, m, e, Value::null(), nullptr);
    }
    c.ret = v;
}

// ================================================================ Collection, List, Deque (su VecObj)
void cSize(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    if (o->kind == OK::Vec) c.ret = Value::i32(static_cast<std::int64_t>(static_cast<VecObj*>(o)->items.size()));
    else if (o->kind == OK::Map) c.ret = Value::i32(static_cast<MapObj*>(o)->count);
    else if (o->kind == OK::Native && static_cast<NativeObj*>(o)->nk == NK::JCollection) c.ret = Value::i32(jmap(vm, view(vm, c.args[0])->slots[0])->count);
    else c.ret = Value::i32(0);
}
void cIsEmpty(Vm& vm, NativeCall& c) { cSize(vm, c); c.ret = Value::boolean(c.ret.i == 0); }
bool viewContains(Vm& vm, NativeObj* v, const Value& x) {
    MapObj* m = jmap(vm, v->slots[0]);
    const std::int64_t kind = v->state[0];
    if (kind == 1) return javaMapFind(vm, m, x) >= 0;
    if (kind == 2) { for (std::uint32_t cell : javaMapOrder(vm, m)) if (equals(vm, x, m->vals[cell])) return true; return false; }
    // voci: chiave e valore
    if (!x.holdsObj() || x.o->kind != OK::Native || static_cast<NativeObj*>(x.o)->nk != NK::JMapEntry) return false;
    NativeObj* e = static_cast<NativeObj*>(x.o);
    const std::int32_t at = javaMapFind(vm, m, javaEntryKey(vm, e));
    return at >= 0 && equals(vm, javaEntryValue(vm, e), m->vals[static_cast<std::size_t>(at)]);
}
void cContains(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    if (o->kind == OK::Vec) c.ret = Value::boolean(indexOfEq(vm, static_cast<VecObj*>(o), c.args[1]) >= 0);
    else if (o->kind == OK::Map) c.ret = Value::boolean(javaMapFind(vm, static_cast<MapObj*>(o), c.args[1]) >= 0);
    else c.ret = Value::boolean(viewContains(vm, view(vm, c.args[0]), c.args[1]));
}
void vecAdd(Vm& vm, VecObj* l, const Value& x) {
    checkMutable(vm, l);
    if (l->flags & FFixed) unsupported(vm);
    if (isPQ(l)) { pqOffer(vm, l, x); return; }
    if (runtimeNk(l) == NK::JArrayDeque && x.isNull()) npe(vm, "ArrayDeque: elemento null");
    l->items.push_back(x);
    ++l->version;
}
void cAdd(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    if (o->kind == OK::Vec) { vecAdd(vm, static_cast<VecObj*>(o), c.args[1]); c.ret = Value::boolean(true); return; }
    if (o->kind == OK::Map) { checkMutable(vm, o); c.ret = Value::boolean(jmPut(vm, static_cast<MapObj*>(o), c.args[1], Value::null(), nullptr)); return; }
    unsupported(vm);
}
bool removeObj(Vm& vm, const Value& coll, const Value& x) {
    Obj* o = objArg(vm, coll);
    if (o->kind == OK::Vec) {
        VecObj* l = static_cast<VecObj*>(o);
        checkMutable(vm, l);
        const std::int32_t i = indexOfEq(vm, l, x);
        if (i < 0) return false;
        if (l->flags & FFixed) unsupported(vm);
        if (isPQ(l)) { pqRemoveAt(vm, l, static_cast<std::size_t>(i)); return true; }
        l->items.erase(l->items.begin() + i);
        ++l->version;
        return true;
    }
    if (o->kind == OK::Map) { checkMutable(vm, o); return jmRemove(vm, static_cast<MapObj*>(o), x, nullptr); }
    NativeObj* v = view(vm, coll);
    MapObj* m = jmap(vm, v->slots[0]);
    checkMutable(vm, m);
    if (v->state[0] == 1) return jmRemove(vm, m, x, nullptr);
    for (std::uint32_t cell : javaMapOrder(vm, m)) {
        if (v->state[0] == 2 ? equals(vm, x, m->vals[cell]) : viewContains(vm, v, x)) { jmEraseCell(m, cell); return true; }
    }
    return false;
}
void cRemoveObj(Vm& vm, NativeCall& c) { c.ret = Value::boolean(removeObj(vm, c.args[0], c.args[1])); }
void cClear(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    checkMutable(vm, o);
    if (o->flags & FFixed) unsupported(vm);
    if (o->kind == OK::Vec) { static_cast<VecObj*>(o)->items.clear(); ++static_cast<VecObj*>(o)->version; }
    else if (o->kind == OK::Map) jmClear(static_cast<MapObj*>(o));
    else { MapObj* m = jmap(vm, view(vm, c.args[0])->slots[0]); checkMutable(vm, m); jmClear(m); }
}
void cAddAll(Vm& vm, NativeCall& c) {
    const std::vector<Value> es = elements(vm, c.args[c.argc - 1]);
    bool changed = false;
    Obj* o = objArg(vm, c.args[0]);
    if (c.argc == 3) {
        // addAll(index, collection)
        VecObj* l = jvec(vm, c.args[0]);
        checkMutable(vm, l);
        const std::int64_t at = I(c, 1);
        if (at < 0 || static_cast<std::size_t>(at) > l->items.size()) vm.raise("IndexOutOfBoundsException", "Index: " + std::to_string(at) + ", Size: " + std::to_string(l->items.size()));
        l->items.insert(l->items.begin() + at, es.begin(), es.end());
        ++l->version;
        c.ret = Value::boolean(!es.empty());
        return;
    }
    for (const Value& e : es) {
        if (o->kind == OK::Vec) { vecAdd(vm, static_cast<VecObj*>(o), e); changed = true; }
        else if (o->kind == OK::Map) { checkMutable(vm, o); changed = jmPut(vm, static_cast<MapObj*>(o), e, Value::null(), nullptr) || changed; }
    }
    c.ret = Value::boolean(changed);
}
void cRemoveAll(Vm& vm, NativeCall& c) {
    const std::vector<Value> es = elements(vm, c.args[1]);
    bool changed = false;
    Obj* o = objArg(vm, c.args[0]);
    checkMutable(vm, o);
    if (o->kind == OK::Vec) {
        VecObj* l = static_cast<VecObj*>(o);
        std::vector<Value> keep;
        for (const Value& x : l->items) {
            bool in = false;
            for (const Value& e : es) if (equals(vm, x, e)) { in = true; break; }
            if (in) changed = true; else keep.push_back(x);
        }
        if (changed) { l->items.assign(keep.begin(), keep.end()); ++l->version; if (isPQ(l)) pqHeapify(vm, l); }
    } else for (const Value& e : es) changed = removeObj(vm, c.args[0], e) || changed;
    c.ret = Value::boolean(changed);
}
void cRetainAll(Vm& vm, NativeCall& c) {
    const std::vector<Value> es = elements(vm, c.args[1]);
    std::vector<Value> drop;
    for (const Value& x : elements(vm, c.args[0])) {
        bool in = false;
        for (const Value& e : es) if (equals(vm, x, e)) { in = true; break; }
        if (!in) drop.push_back(x);
    }
    for (const Value& x : drop) (void)removeObj(vm, c.args[0], x);
    c.ret = Value::boolean(!drop.empty());
}
void cContainsAll(Vm& vm, NativeCall& c) {
    NativeCall q = c;
    for (const Value& e : elements(vm, c.args[1])) {
        Value args[2] = {c.args[0], e};
        q.args = args;
        q.argc = 2;
        cContains(vm, q);
        if (!q.ret.i) { c.ret = Value::boolean(false); return; }
    }
    c.ret = Value::boolean(true);
}
bool userImpl(Vm& vm, NativeCall& c, const char* sel, const char* missing = nullptr);
void itHasNext(Vm& vm, NativeCall& c);
void itNext(Vm& vm, NativeCall& c);
void cForEach(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    if (o->kind == OK::Inst) {
        // Iterable dell'utente: forEach di default (iterator(), hasNext(), next())
        NativeCall q = c;
        q.argc = 1;
        if (!userImpl(vm, q, "iterator/0")) return;
        Value itv[1] = {q.ret};
        if (itv[0].holdsObj()) vm.root(itv[0].o);
        NativeCall h = c;
        h.args = itv;
        h.argc = 1;
        for (;;) {
            itHasNext(vm, h);
            if (!h.ret.i) break;
            itNext(vm, h);
            (void)call(vm, c.args[1], {h.ret});
        }
        return;
    }
    if (o->kind == OK::Vec) {
        VecObj* l = static_cast<VecObj*>(o);
        const std::uint32_t ver = l->version;
        for (std::size_t i = 0; i < l->items.size(); ++i) {
            (void)call(vm, c.args[1], {l->items[i]});
            if (l->version != ver) vm.raise("ConcurrentModificationException", "");
        }
        return;
    }
    for (const Value& e : elements(vm, c.args[0])) (void)call(vm, c.args[1], {e});
}
void cRemoveIf(Vm& vm, NativeCall& c) {
    bool changed = false;
    Obj* o = objArg(vm, c.args[0]);
    checkMutable(vm, o);
    if (o->kind == OK::Vec) {
        VecObj* l = static_cast<VecObj*>(o);
        if (l->flags & FFixed) unsupported(vm);
        std::vector<Value> keep;
        for (const Value& x : std::vector<Value>(l->items.begin(), l->items.end())) {
            if (vm.truthy(call(vm, c.args[1], {x}))) changed = true; else keep.push_back(x);
        }
        if (changed) { l->items.assign(keep.begin(), keep.end()); ++l->version; if (isPQ(l)) pqHeapify(vm, l); }
    } else {
        for (const Value& x : elements(vm, c.args[0])) if (vm.truthy(call(vm, c.args[1], {x}))) changed = removeObj(vm, c.args[0], x) || changed;
    }
    c.ret = Value::boolean(changed);
}
Value arrayFromElements(Vm& vm, const std::vector<Value>& es, TypeP elem) {
    ArrayObj* a = vm.newArray(elem ? elem : vm.program().object, static_cast<std::uint32_t>(es.size()));
    for (std::size_t i = 0; i < es.size(); ++i) a->set(static_cast<std::uint32_t>(i), es[i]);
    return Value::ref(a);
}
void cToArray(Vm& vm, NativeCall& c) {
    const std::vector<Value> es = elements(vm, c.args[0]);
    TypeP elem = nullptr;
    if (c.argc > 1 && c.args[1].holdsObj() && c.args[1].o->kind == OK::Array) elem = static_cast<ArrayObj*>(c.args[1].o)->elem;
    c.ret = arrayFromElements(vm, es, elem);
}
void cStream(Vm& vm, NativeCall&) { vm.raise("UnsupportedOperationException", "gli stream non sono supportati sulla PicoCalc: usa un ciclo for"); }
void cToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, toStr(vm, c.args[0])); }
void cEquals(Vm& vm, NativeCall& c) { c.ret = Value::boolean(equals(vm, c.args[0], c.args[1])); }
void cHashCode(Vm& vm, NativeCall& c) { c.ret = Value::i32(hash(vm, c.args[0])); }
// List
void lGet(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); checkIndex(vm, I(c, 1), l->items.size()); c.ret = l->items[static_cast<std::size_t>(I(c, 1))]; }
void lSet(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    checkIndex(vm, I(c, 1), l->items.size());
    c.ret = l->items[static_cast<std::size_t>(I(c, 1))];
    l->items[static_cast<std::size_t>(I(c, 1))] = c.args[2];
}
void lAddAt(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    if (l->flags & FFixed) unsupported(vm);
    const std::int64_t i = I(c, 1);
    if (i < 0 || static_cast<std::size_t>(i) > l->items.size()) vm.raise("IndexOutOfBoundsException", "Index: " + std::to_string(i) + ", Size: " + std::to_string(l->items.size()));
    l->items.insert(l->items.begin() + i, c.args[2]);
    ++l->version;
}
void lRemoveAt(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    if (l->flags & FFixed) unsupported(vm);
    checkIndex(vm, I(c, 1), l->items.size());
    c.ret = l->items[static_cast<std::size_t>(I(c, 1))];
    l->items.erase(l->items.begin() + I(c, 1));
    ++l->version;
}
void lIndexOf(Vm& vm, NativeCall& c) { c.ret = Value::i32(indexOfEq(vm, jvec(vm, c.args[0]), c.args[1])); }
void lLastIndexOf(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    for (std::size_t i = l->items.size(); i-- > 0;) if (equals(vm, c.args[1], l->items[i])) { c.ret = Value::i32(static_cast<std::int64_t>(i)); return; }
    c.ret = Value::i32(-1);
}
void lSubList(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    const std::int64_t a = I(c, 1), b = I(c, 2);
    if (a < 0) vm.raise("IndexOutOfBoundsException", "fromIndex = " + std::to_string(a));
    if (static_cast<std::size_t>(b) > l->items.size()) vm.raise("IndexOutOfBoundsException", "toIndex = " + std::to_string(b));
    if (a > b) vm.raise("IllegalArgumentException", "fromIndex(" + std::to_string(a) + ") > toIndex(" + std::to_string(b) + ")");
    Value v = newOf(vm, l->type);
    static_cast<VecObj*>(v.o)->items.assign(l->items.begin() + a, l->items.begin() + b);
    c.ret = v;
}
void lSort(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    std::vector<Value> items(l->items.begin(), l->items.end());
    const Value cmp = c.argc > 1 ? c.args[1] : Value::null();
    const std::uint32_t ver = l->version;
    stableSort(vm, items, [&](const Value& a, const Value& b) { return compare(vm, a, b, cmp.isNull() ? nullptr : &cmp) < 0; });
    if (l->version != ver) vm.raise("ConcurrentModificationException", "");
    l->items.assign(items.begin(), items.end());
    ++l->version;
}
void lReplaceAll(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    for (std::size_t i = 0; i < l->items.size(); ++i) l->items[i] = call(vm, c.args[1], {l->items[i]});
}
void lNoop(Vm&, NativeCall&) {}
// Deque, Queue, Stack
[[noreturn]] void nsee(Vm& vm) { vm.raise("NoSuchElementException", ""); }
void dqAddFirst(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    if (runtimeNk(l) == NK::JArrayDeque && c.args[1].isNull()) npe(vm, "ArrayDeque: elemento null");
    l->items.insert(l->items.begin(), c.args[1]);
    ++l->version;
    c.ret = Value::boolean(true);
}
void dqAddLast(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); vecAdd(vm, l, c.args[1]); c.ret = Value::boolean(true); }
Value dqTake(Vm& vm, VecObj* l, bool first, bool throwIfEmpty) {
    checkMutable(vm, l);
    if (l->items.empty()) { if (throwIfEmpty) nsee(vm); return Value::null(); }
    if (isPQ(l)) return pqPoll(vm, l);
    Value v = first ? l->items.front() : l->items.back();
    if (first) l->items.erase(l->items.begin()); else l->items.pop_back();
    ++l->version;
    return v;
}
Value dqPeek(Vm& vm, VecObj* l, bool first, bool throwIfEmpty) {
    if (l->items.empty()) { if (throwIfEmpty) nsee(vm); return Value::null(); }
    return first ? l->items.front() : l->items.back();
}
void dqPollFirst(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), true, false); }
void dqPollLast(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), false, false); }
void dqRemoveFirst(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), true, true); }
void dqRemoveLast(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), false, true); }
void dqPeekFirst(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), true, false); }
void dqPeekLast(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), false, false); }
void dqGetFirst(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), true, true); }
void dqGetLast(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), false, true); }
// push/pop/peek: Stack in fondo, Deque in testa
bool isStack(const Obj* o) { return runtimeNk(o) == NK::JStack; }
void dqPush(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    if (isStack(l)) { vecAdd(vm, l, c.args[1]); c.ret = c.args[1]; return; }
    dqAddFirst(vm, c);
    c.ret = Value();
}
void dqPop(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    if (isStack(l)) { if (l->items.empty()) vm.raise("EmptyStackException", ""); c.ret = dqTake(vm, l, false, true); return; }
    c.ret = dqTake(vm, l, true, true);
}
void dqPeekTop(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    if (isStack(l)) { if (l->items.empty()) vm.raise("EmptyStackException", ""); c.ret = l->items.back(); return; }
    c.ret = dqPeek(vm, l, true, false);
}
void qOffer(Vm& vm, NativeCall& c) { dqAddLast(vm, c); }
void qPoll(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), true, false); }
void qPeek(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), true, false); }
void qElement(Vm& vm, NativeCall& c) { c.ret = dqPeek(vm, jvec(vm, c.args[0]), true, true); }
void qRemove(Vm& vm, NativeCall& c) { c.ret = dqTake(vm, jvec(vm, c.args[0]), true, true); }
void stEmpty(Vm& vm, NativeCall& c) { c.ret = Value::boolean(jvec(vm, c.args[0])->items.empty()); }
void stSearch(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    for (std::size_t i = l->items.size(); i-- > 0;) if (equals(vm, c.args[1], l->items[i])) { c.ret = Value::i32(static_cast<std::int64_t>(l->items.size() - i)); return; }
    c.ret = Value::i32(-1);
}
void stFirstElement(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); if (l->items.empty()) nsee(vm); c.ret = l->items.front(); }
void stLastElement(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); if (l->items.empty()) nsee(vm); c.ret = l->items.back(); }

// ================================================================ iteratori
// NativeObj JIterator: slots[0] contenitore; state: 0 genere (1 lista, 2 chiavi, 3 valori, 4 voci),
// 1 cursore, 2 ultimo restituito, 3 versione attesa, 4.. celle (mappe)
Value makeIterator(Vm& vm, const Value& coll) {
    NativeObj* it = vm.newNativeObj(NK::JIterator);
    vm.root(it);
    it->slots.push_back(coll);
    Obj* o = objArg(vm, coll);
    std::int64_t kind = 1;
    MapObj* m = nullptr;
    if (o->kind == OK::Map) { m = static_cast<MapObj*>(o); kind = 2; }
    else if (o->kind == OK::Native && static_cast<NativeObj*>(o)->nk == NK::JCollection) {
        NativeObj* v = static_cast<NativeObj*>(o);
        m = jmap(vm, v->slots[0]);
        kind = 1 + v->state[0];
        it->slots[0] = v->slots[0];
    }
    it->state.push_back(kind);
    it->state.push_back(0);
    it->state.push_back(-1);
    it->state.push_back(m ? m->version : static_cast<VecObj*>(o)->version);
    if (m) for (std::uint32_t cell : javaMapOrder(vm, m)) it->state.push_back(cell);
    return Value::ref(it);
}
void itNew(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) npe(vm, "iterator() su null");
    if (userImpl(vm, c, "iterator/0")) return;
    c.ret = makeIterator(vm, c.args[0]);
}
std::uint32_t versionOf(Vm& vm, const Value& coll) {
    Obj* o = objArg(vm, coll);
    return o->kind == OK::Map ? static_cast<MapObj*>(o)->version : static_cast<VecObj*>(o)->version;
}
// Iterator e Iterable realizzati da una classe dell'utente: il suo metodo (per il selettore)
bool userImpl(Vm& vm, NativeCall& c, const char* sel, const char* missing) {
    if (c.argc < 1 || !c.args[0].holdsObj() || c.args[0].o->kind != OK::Inst) return false;
    const ClassInfo* cls = static_cast<InstObj*>(c.args[0].o)->cls;
    auto it = cls->selectors.find(sel);
    if (it == cls->selectors.end()) {
        if (missing) vm.raise("UnsupportedOperationException", missing);
        vm.raise("AbstractMethodError", std::string(sel).substr(0, std::string(sel).find('/')));
    }
    const Function* f = it->second;
    c.ret = vm.invokeFunction(f, c.args, c.argc, f->ret && f->ret->k != TK::Void);
    return true;
}
void itHasNext(Vm& vm, NativeCall& c) {
    vm.guardStack();
    if (userImpl(vm, c, "hasNext/0")) return;
    NativeObj* it = nativeArg(vm, c.args[0]);
    const std::int64_t cursor = it->state[1];
    if (it->state[0] == 1) c.ret = Value::boolean(static_cast<std::size_t>(cursor) != jvec(vm, it->slots[0])->items.size());
    else c.ret = Value::boolean(static_cast<std::size_t>(cursor) < it->state.size() - 4);
}
Value entryFor(Vm& vm, const Value& mapV, std::uint32_t cell) {
    MapObj* m = jmap(vm, mapV);
    NativeObj* e = vm.newNativeObj(NK::JMapEntry);
    e->slots.push_back(m->keys[cell]);
    e->slots.push_back(m->vals[cell]);
    e->slots.push_back(mapV);
    e->state.push_back(cell);
    return Value::ref(e);
}
void itNext(Vm& vm, NativeCall& c) {
    vm.guardStack();
    if (userImpl(vm, c, "next/0")) return;
    NativeObj* it = nativeArg(vm, c.args[0]);
    if (versionOf(vm, it->slots[0]) != static_cast<std::uint32_t>(it->state[3])) vm.raise("ConcurrentModificationException", "");
    const std::int64_t cursor = it->state[1];
    if (it->state[0] == 1) {
        VecObj* l = jvec(vm, it->slots[0]);
        if (static_cast<std::size_t>(cursor) >= l->items.size()) nsee(vm);
        it->state[2] = cursor;
        it->state[1] = cursor + 1;
        c.ret = l->items[static_cast<std::size_t>(cursor)];
        return;
    }
    if (static_cast<std::size_t>(cursor) >= it->state.size() - 4) nsee(vm);
    const std::uint32_t cell = static_cast<std::uint32_t>(it->state[4 + static_cast<std::size_t>(cursor)]);
    it->state[2] = cursor;
    it->state[1] = cursor + 1;
    MapObj* m = jmap(vm, it->slots[0]);
    if (it->state[0] == 2) c.ret = m->keys[cell];
    else if (it->state[0] == 3) c.ret = m->vals[cell];
    else c.ret = entryFor(vm, it->slots[0], cell);
}
void itRemove(Vm& vm, NativeCall& c) {
    if (userImpl(vm, c, "remove/0", "remove")) return;
    NativeObj* it = nativeArg(vm, c.args[0]);
    if (it->state[2] < 0) vm.raise("IllegalStateException", "");
    if (versionOf(vm, it->slots[0]) != static_cast<std::uint32_t>(it->state[3])) vm.raise("ConcurrentModificationException", "");
    if (it->state[0] == 1) {
        VecObj* l = jvec(vm, it->slots[0]);
        checkMutable(vm, l);
        if (l->flags & FFixed) unsupported(vm);
        if (isPQ(l)) pqRemoveAt(vm, l, static_cast<std::size_t>(it->state[2]));
        else { l->items.erase(l->items.begin() + it->state[2]); ++l->version; }
        it->state[1] = it->state[2];
        it->state[2] = -1;
        it->state[3] = l->version;
        return;
    }
    MapObj* m = jmap(vm, it->slots[0]);
    checkMutable(vm, m);
    const std::uint32_t cell = static_cast<std::uint32_t>(it->state[4 + static_cast<std::size_t>(it->state[2])]);
    if (m->used[cell]) jmEraseCell(m, cell);
    it->state[2] = -1;
    it->state[3] = m->version;
}
void itForEachRemaining(Vm& vm, NativeCall& c) {
    NativeCall q = c;
    q.argc = 1;
    for (;;) {
        itHasNext(vm, q);
        if (!q.ret.i) break;
        itNext(vm, q);
        (void)call(vm, c.args[1], {q.ret});
    }
}

// ================================================================ Map
void mPut(Vm& vm, NativeCall& c) { MapObj* m = jmap(vm, c.args[0]); checkMutable(vm, m); Value old; (void)jmPut(vm, m, c.args[1], c.args[2], &old); c.ret = old; }
void mGet(Vm& vm, NativeCall& c) { MapObj* m = jmap(vm, c.args[0]); const std::int32_t at = javaMapFind(vm, m, c.args[1]); c.ret = at >= 0 ? m->vals[static_cast<std::size_t>(at)] : Value::null(); }
void mGetOrDefault(Vm& vm, NativeCall& c) { MapObj* m = jmap(vm, c.args[0]); const std::int32_t at = javaMapFind(vm, m, c.args[1]); c.ret = at >= 0 ? m->vals[static_cast<std::size_t>(at)] : c.args[2]; }
void mContainsKey(Vm& vm, NativeCall& c) { c.ret = Value::boolean(javaMapFind(vm, jmap(vm, c.args[0]), c.args[1]) >= 0); }
void mContainsValue(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    for (std::uint32_t cell : javaMapOrder(vm, m)) if (equals(vm, c.args[1], m->vals[cell])) { c.ret = Value::boolean(true); return; }
    c.ret = Value::boolean(false);
}
void mRemove(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    if (c.argc > 2) {
        const std::int32_t at = javaMapFind(vm, m, c.args[1]);
        if (at >= 0 && equals(vm, c.args[2], m->vals[static_cast<std::size_t>(at)])) { jmEraseCell(m, static_cast<std::uint32_t>(at)); c.ret = Value::boolean(true); }
        else c.ret = Value::boolean(false);
        return;
    }
    Value old;
    (void)jmRemove(vm, m, c.args[1], &old);
    c.ret = old;
}
void mPutAll(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    MapObj* src = jmap(vm, c.args[1]);
    checkMutable(vm, m);
    if (m->mode != 4 && src->count > 0) {
        if (m->jcap == 0) {
            const std::uint32_t t = static_cast<std::uint32_t>(std::ceil(static_cast<double>(src->count) / 0.75));
            if (t > m->jthr) m->jthr = tableSizeFor(t);
        } else {
            while (src->count > m->jthr && m->jcap < (1u << 30)) jmResize(m);
        }
    }
    for (std::uint32_t cell : javaMapOrder(vm, src)) (void)jmPut(vm, m, src->keys[cell], src->vals[cell], nullptr);
}
void mPutIfAbsent(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    if (at >= 0 && !m->vals[static_cast<std::size_t>(at)].isNull()) { c.ret = m->vals[static_cast<std::size_t>(at)]; return; }
    (void)jmPut(vm, m, c.args[1], c.args[2], nullptr);
    c.ret = Value::null();
}
void mMerge(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    if (c.args[2].isNull()) npe(vm, "merge: valore null");
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    Value nv = c.args[2];
    if (at >= 0 && !m->vals[static_cast<std::size_t>(at)].isNull()) nv = call(vm, c.args[3], {m->vals[static_cast<std::size_t>(at)], c.args[2]});
    if (nv.isNull()) { (void)jmRemove(vm, m, c.args[1], nullptr); c.ret = nv; return; }
    (void)jmPut(vm, m, c.args[1], nv, nullptr);
    c.ret = nv;
}
void mCompute(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    const Value old = at >= 0 ? m->vals[static_cast<std::size_t>(at)] : Value::null();
    const Value nv = call(vm, c.args[2], {c.args[1], old});
    if (nv.isNull()) { if (at >= 0) (void)jmRemove(vm, m, c.args[1], nullptr); c.ret = nv; return; }
    (void)jmPut(vm, m, c.args[1], nv, nullptr);
    c.ret = nv;
}
void mComputeIfAbsent(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    if (at >= 0 && !m->vals[static_cast<std::size_t>(at)].isNull()) { c.ret = m->vals[static_cast<std::size_t>(at)]; return; }
    const std::uint32_t ver = m->version;
    const Value nv = call(vm, c.args[2], {c.args[1]});
    if (m->version != ver) vm.raise("ConcurrentModificationException", "");
    if (!nv.isNull()) (void)jmPut(vm, m, c.args[1], nv, nullptr);
    c.ret = nv;
}
void mComputeIfPresent(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    if (at < 0 || m->vals[static_cast<std::size_t>(at)].isNull()) { c.ret = Value::null(); return; }
    const Value nv = call(vm, c.args[2], {c.args[1], m->vals[static_cast<std::size_t>(at)]});
    if (nv.isNull()) (void)jmRemove(vm, m, c.args[1], nullptr);
    else (void)jmPut(vm, m, c.args[1], nv, nullptr);
    c.ret = nv;
}
void mReplace(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    const std::int32_t at = javaMapFind(vm, m, c.args[1]);
    if (at < 0) { c.ret = Value::null(); return; }
    c.ret = m->vals[static_cast<std::size_t>(at)];
    m->vals[static_cast<std::size_t>(at)] = c.args[2];
}
void mReplaceAll(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    checkMutable(vm, m);
    for (std::uint32_t cell : javaMapOrder(vm, m)) m->vals[cell] = call(vm, c.args[1], {m->keys[cell], m->vals[cell]});
}
void mForEach(Vm& vm, NativeCall& c) {
    MapObj* m = jmap(vm, c.args[0]);
    const std::uint32_t ver = m->version;
    for (std::uint32_t cell : javaMapOrder(vm, m)) {
        if (!m->used[cell]) continue;
        (void)call(vm, c.args[1], {m->keys[cell], m->vals[cell]});
    }
    if (m->version != ver) vm.raise("ConcurrentModificationException", "");
}
Value makeView(Vm& vm, const Value& mapV, int kind, TypeP t) {
    NativeObj* v = vm.newNativeObj(NK::JCollection);
    v->type = t;
    v->slots.push_back(mapV);
    v->state.push_back(kind);
    return Value::ref(v);
}
void mKeySet(Vm& vm, NativeCall& c) { (void)jmap(vm, c.args[0]); c.ret = makeView(vm, c.args[0], 1, c.type); }
void mValues(Vm& vm, NativeCall& c) { (void)jmap(vm, c.args[0]); c.ret = makeView(vm, c.args[0], 2, c.type); }
void mEntrySet(Vm& vm, NativeCall& c) { (void)jmap(vm, c.args[0]); c.ret = makeView(vm, c.args[0], 3, c.type); }
// TreeMap e TreeSet
MapObj* tree(Vm& vm, const Value& v) {
    MapObj* m = jmap(vm, v);
    if (m->mode != 4) vm.fault(FaultKind::Cast, "operazione di TreeMap su una mappa non ordinata");
    return m;
}
std::int32_t treeBound(Vm& vm, MapObj* m, const Value& key, int how) {
    // how: 0 floor (<=), 1 ceiling (>=), 2 lower (<), 3 higher (>)
    std::int32_t best = -1;
    for (std::uint32_t cell : m->order) {
        const int cmp = compare(vm, m->keys[cell], key, &m->cmp);
        if ((how == 0 && cmp <= 0) || (how == 2 && cmp < 0)) best = static_cast<std::int32_t>(cell);
        if ((how == 1 && cmp >= 0) || (how == 3 && cmp > 0)) return static_cast<std::int32_t>(cell);
    }
    return how <= 2 && how != 1 ? best : -1;
}
template <int How, int What> void tmBound(Vm& vm, NativeCall& c) {
    MapObj* m = tree(vm, c.args[0]);
    if (c.args[1].isNull()) npe(vm, "chiave null");
    const std::int32_t cell = treeBound(vm, m, c.args[1], How);
    if (cell < 0) { c.ret = Value::null(); return; }
    c.ret = What == 0 ? m->keys[static_cast<std::size_t>(cell)] : entryFor(vm, c.args[0], static_cast<std::uint32_t>(cell));
}
template <bool First, int What> void tmEnd(Vm& vm, NativeCall& c) {
    MapObj* m = tree(vm, c.args[0]);
    if (m->order.empty()) { if (What == 0) nsee(vm); c.ret = Value::null(); return; }
    const std::uint32_t cell = First ? m->order.front() : m->order.back();
    if (What == 0) c.ret = m->keys[cell];
    else if (What == 1) c.ret = entryFor(vm, c.args[0], cell);
    else {
        // pollFirstEntry / pollFirst
        c.ret = What == 2 ? entryFor(vm, c.args[0], cell) : m->keys[cell];
        if (What == 2) { NativeObj* e = nativeArg(vm, c.ret); e->slots[2] = Value::null(); }
        jmEraseCell(m, cell);
    }
}
void tsPoll(Vm& vm, NativeCall& c, bool first) {
    MapObj* m = tree(vm, c.args[0]);
    if (m->order.empty()) { c.ret = Value::null(); return; }
    const std::uint32_t cell = first ? m->order.front() : m->order.back();
    c.ret = m->keys[cell];
    jmEraseCell(m, cell);
}
void tsPollFirst(Vm& vm, NativeCall& c) { tsPoll(vm, c, true); }
void tsPollLast(Vm& vm, NativeCall& c) { tsPoll(vm, c, false); }
// headMap/tailMap/subMap/headSet/tailSet/subSet (copie), descendingMap/Set (copie)
void tmRange(Vm& vm, NativeCall& c, const Value* lo, bool loInc, const Value* hi, bool hiInc, bool descending) {
    MapObj* m = tree(vm, c.args[0]);
    Value v = newOf(vm, m->type);
    vm.root(v.o);
    MapObj* r = static_cast<MapObj*>(v.o);
    r->cmp = m->cmp;
    std::vector<std::uint32_t> cells;
    for (std::uint32_t cell : m->order) {
        if (lo) { const int k = compare(vm, m->keys[cell], *lo, &m->cmp); if (k < 0 || (k == 0 && !loInc)) continue; }
        if (hi) { const int k = compare(vm, m->keys[cell], *hi, &m->cmp); if (k > 0 || (k == 0 && !hiInc)) continue; }
        cells.push_back(cell);
    }
    if (descending) {
        // ordine inverso: un Comparator che rovescia quello della mappa
        NativeObj* f = vm.newNativeObj(NK::JFunc);
        f->state.push_back(3);                           // REVERSED (o naturale rovesciato)
        f->slots.push_back(m->cmp);
        r->cmp = Value::ref(f);
    }
    for (std::uint32_t cell : cells) (void)jmPut(vm, r, m->keys[cell], m->vals[cell], nullptr);
    c.ret = v;
}
void tmHead(Vm& vm, NativeCall& c) { tmRange(vm, c, nullptr, false, &c.args[1], c.argc > 2 && c.args[2].i, false); }
void tmTail(Vm& vm, NativeCall& c) { tmRange(vm, c, &c.args[1], c.argc > 2 ? c.args[2].i != 0 : true, nullptr, false, false); }
void tmSub(Vm& vm, NativeCall& c) {
    if (c.argc >= 5) tmRange(vm, c, &c.args[1], c.args[2].i != 0, &c.args[3], c.args[4].i != 0, false);
    else tmRange(vm, c, &c.args[1], true, &c.args[2], false, false);
}
void tmDescending(Vm& vm, NativeCall& c) { tmRange(vm, c, nullptr, false, nullptr, false, true); }
void tmComparator(Vm& vm, NativeCall& c) { c.ret = tree(vm, c.args[0])->cmp; }

// ================================================================ Map.Entry
void enKey(Vm& vm, NativeCall& c) { c.ret = javaEntryKey(vm, nativeArg(vm, c.args[0])); }
void enValue(Vm& vm, NativeCall& c) { c.ret = javaEntryValue(vm, nativeArg(vm, c.args[0])); }
void enSetValue(Vm& vm, NativeCall& c) {
    NativeObj* e = nativeArg(vm, c.args[0]);
    if (e->slots.size() < 3 || e->slots[2].isNull()) unsupported(vm);
    MapObj* m = jmap(vm, e->slots[2]);
    checkMutable(vm, m);
    const std::uint32_t cell = static_cast<std::uint32_t>(e->state[0]);
    c.ret = javaEntryValue(vm, e);
    if (cell < m->used.size() && m->used[cell]) m->vals[cell] = c.args[1];
    e->slots[1] = c.args[1];
}
void mEntry(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull() || c.args[1].isNull()) npe(vm, "Map.entry: null");
    NativeObj* e = vm.newNativeObj(NK::JMapEntry);
    e->type = c.type;
    e->slots.push_back(c.args[0]);
    e->slots.push_back(c.args[1]);
    e->slots.push_back(Value::null());
    e->state.push_back(-1);
    c.ret = Value::ref(e);
}

// ================================================================ List.of, Set.of, Map.of, Collections
std::vector<Value> argsOrArray(const NativeCall& c, int from) {
    std::vector<Value> out;
    // un array di riferimenti da solo e' l'array dei varargs; un array di primitivi e' un elemento (List<int[]>)
    const ArrayObj* one = c.argc == from + 1 && c.args[from].holdsObj() && c.args[from].o->kind == OK::Array ? static_cast<ArrayObj*>(c.args[from].o) : nullptr;
    if (one && (!one->elem || one->elem->boxed || (!isNumeric(one->elem) && one->elem->k != TK::Bool))) {
        const ArrayObj* a = one;
        for (std::uint32_t i = 0; i < a->count; ++i) out.push_back(a->get(i));
        return out;
    }
    for (int i = from; i < c.argc; ++i) out.push_back(c.args[i]);
    return out;
}
void listOf(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    VecObj* l = static_cast<VecObj*>(v.o);
    for (const Value& e : argsOrArray(c, 0)) { if (e.isNull()) npe(vm, "List.of: elemento null"); l->items.push_back(e); }
    l->flags |= FReadOnly;
    c.ret = v;
}
void listCopyOf(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    VecObj* l = static_cast<VecObj*>(v.o);
    for (const Value& e : elements(vm, c.args[0])) { if (e.isNull()) npe(vm, "List.copyOf: elemento null"); l->items.push_back(e); }
    l->flags |= FReadOnly;
    c.ret = v;
}
void setOf(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    m->mode = 3;
    for (const Value& e : argsOrArray(c, 0)) {
        if (e.isNull()) npe(vm, "Set.of: elemento null");
        if (!jmPut(vm, m, e, Value::null(), nullptr)) vm.raise("IllegalArgumentException", "duplicate element: " + toStr(vm, e));
    }
    m->flags |= FReadOnly;
    c.ret = v;
}
void setCopyOf(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    m->mode = 3;
    for (const Value& e : elements(vm, c.args[0])) { if (e.isNull()) npe(vm, "Set.copyOf: null"); (void)jmPut(vm, m, e, Value::null(), nullptr); }
    m->flags |= FReadOnly;
    c.ret = v;
}
void mapOf(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    m->mode = 3;
    for (int i = 0; i + 1 < c.argc; i += 2) {
        if (c.args[i].isNull() || c.args[i + 1].isNull()) npe(vm, "Map.of: null");
        if (!jmPut(vm, m, c.args[i], c.args[i + 1], nullptr)) vm.raise("IllegalArgumentException", "duplicate key: " + toStr(vm, c.args[i]));
    }
    m->flags |= FReadOnly;
    c.ret = v;
}
void mapOfEntries(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    m->mode = 3;
    for (const Value& e : argsOrArray(c, 0)) {
        NativeObj* en = nativeArg(vm, e);
        if (!jmPut(vm, m, javaEntryKey(vm, en), javaEntryValue(vm, en), nullptr)) vm.raise("IllegalArgumentException", "duplicate key: " + toStr(vm, javaEntryKey(vm, en)));
    }
    m->flags |= FReadOnly;
    c.ret = v;
}
void mapCopyOf(Vm& vm, NativeCall& c) {
    MapObj* src = jmap(vm, c.args[0]);
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    MapObj* m = static_cast<MapObj*>(v.o);
    m->mode = 3;
    for (std::uint32_t cell : javaMapOrder(vm, src)) (void)jmPut(vm, m, src->keys[cell], src->vals[cell], nullptr);
    m->flags |= FReadOnly;
    c.ret = v;
}
void colSort(Vm& vm, NativeCall& c) { NativeCall q = c; lSort(vm, q); }
void colReverse(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); checkMutable(vm, l); std::reverse(l->items.begin(), l->items.end()); ++l->version; }
Value randomObj(Vm& vm);
std::int32_t randomNextIntBound(Vm& vm, NativeObj* r, std::int32_t bound);
void colShuffle(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkMutable(vm, l);
    Value rnd = c.argc > 1 ? c.args[1] : randomObj(vm);
    NativeObj* r = nativeArg(vm, rnd);
    for (std::size_t i = l->items.size(); i > 1; --i) {
        const std::int32_t j = randomNextIntBound(vm, r, static_cast<std::int32_t>(i));
        std::swap(l->items[i - 1], l->items[static_cast<std::size_t>(j)]);
    }
    ++l->version;
}
template <bool Max> void colMax(Vm& vm, NativeCall& c) {
    const std::vector<Value> es = elements(vm, c.args[0]);
    if (es.empty()) nsee(vm);
    const Value* cmp = c.argc > 1 && !c.args[1].isNull() ? &c.args[1] : nullptr;
    Value best = es[0];
    for (std::size_t i = 1; i < es.size(); ++i) {
        const int k = compare(vm, es[i], best, cmp);
        if (Max ? k > 0 : k < 0) best = es[i];
    }
    c.ret = best;
}
void colFrequency(Vm& vm, NativeCall& c) {
    std::int32_t n = 0;
    for (const Value& e : elements(vm, c.args[0])) if (equals(vm, c.args[1], e)) ++n;
    c.ret = Value::i32(n);
}
void colSwap(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    checkIndex(vm, I(c, 1), l->items.size());
    checkIndex(vm, I(c, 2), l->items.size());
    std::swap(l->items[static_cast<std::size_t>(I(c, 1))], l->items[static_cast<std::size_t>(I(c, 2))]);
}
void colFill(Vm& vm, NativeCall& c) { VecObj* l = jvec(vm, c.args[0]); checkMutable(vm, l); for (auto& e : l->items) e = c.args[1]; }
void colNCopies(Vm& vm, NativeCall& c) {
    if (I(c, 0) < 0) vm.raise("IllegalArgumentException", "List length = " + std::to_string(I(c, 0)));
    Value v = newOf(vm, c.type);
    VecObj* l = static_cast<VecObj*>(v.o);
    for (std::int64_t i = 0; i < I(c, 0); ++i) l->items.push_back(c.args[1]);
    l->flags |= FReadOnly;
    c.ret = v;
}
void colAddAll(Vm& vm, NativeCall& c) {
    bool changed = false;
    for (const Value& e : argsOrArray(c, 1)) {
        Value args[2] = {c.args[0], e};
        NativeCall q = c;
        q.args = args;
        q.argc = 2;
        cAdd(vm, q);
        changed = changed || q.ret.i;
    }
    c.ret = Value::boolean(changed);
}
void colEmpty(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    v.o->flags |= FReadOnly;
    if (v.o->kind == OK::Map) static_cast<MapObj*>(v.o)->mode = 3;
    c.ret = v;
}
void colSingleton(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    vm.root(v.o);
    if (v.o->kind == OK::Vec) static_cast<VecObj*>(v.o)->items.push_back(c.args[0]);
    else { MapObj* m = static_cast<MapObj*>(v.o); m->mode = 3; (void)jmPut(vm, m, c.args[0], c.argc > 1 ? c.args[1] : Value::null(), nullptr); }
    v.o->flags |= FReadOnly;
    c.ret = v;
}
void colUnmodifiable(Vm& vm, NativeCall& c) {
    Obj* o = objArg(vm, c.args[0]);
    Value v = vm.copyValue(Value::ref(o));
    v.o->flags |= FReadOnly;
    c.ret = v;
}
void colIdentity(Vm&, NativeCall& c) { c.ret = c.args[0]; }
void colBinarySearch(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    const Value* cmp = c.argc > 2 && !c.args[2].isNull() ? &c.args[2] : nullptr;
    std::int64_t lo = 0, hi = static_cast<std::int64_t>(l->items.size()) - 1;
    while (lo <= hi) {
        const std::int64_t mid = static_cast<std::int64_t>(static_cast<std::uint64_t>(lo + hi) >> 1);
        const int k = compare(vm, l->items[static_cast<std::size_t>(mid)], c.args[1], cmp);
        if (k < 0) lo = mid + 1; else if (k > 0) hi = mid - 1; else { c.ret = Value::i32(mid); return; }
    }
    c.ret = Value::i32(-(lo + 1));
}
void colDisjoint(Vm& vm, NativeCall& c) {
    const std::vector<Value> a = elements(vm, c.args[0]), b = elements(vm, c.args[1]);
    for (const Value& x : a) for (const Value& y : b) if (equals(vm, x, y)) { c.ret = Value::boolean(false); return; }
    c.ret = Value::boolean(true);
}
void colRotate(Vm& vm, NativeCall& c) {
    VecObj* l = jvec(vm, c.args[0]);
    const std::int64_t n = static_cast<std::int64_t>(l->items.size());
    if (n == 0) return;
    std::int64_t d = I(c, 1) % n;
    if (d < 0) d += n;
    std::rotate(l->items.begin(), l->items.begin() + (n - d), l->items.end());
}
NativeObj* newFunc(Vm& vm, std::int64_t op, std::initializer_list<Value> parts) {
    NativeObj* f = vm.newNativeObj(NK::JFunc);
    f->state.push_back(op);
    for (const Value& p : parts) f->slots.push_back(p);
    return f;
}
void colReverseOrder(Vm& vm, NativeCall& c) {
    if (c.argc > 0 && !c.args[0].isNull()) { c.ret = Value::ref(newFunc(vm, 3, {c.args[0]})); return; }
    c.ret = Value::ref(newFunc(vm, 6, {}));
}

// ================================================================ Arrays
ArrayObj* jarr(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "Cannot read the array length because the array is null"); return arrayArg(vm, v); }
std::string arrayText(Vm& vm, const Value& v, bool deep, int depth) {
    if (v.isNull()) return "null";
    ArrayObj* a = arrayArg(vm, v);
    std::string s = "[";
    for (std::uint32_t i = 0; i < a->count; ++i) {
        if (i) s += ", ";
        const Value e = a->get(i);
        if (deep && e.holdsObj() && e.o->kind == OK::Array) s += depth > 20 ? "[...]" : arrayText(vm, e, true, depth + 1);
        else s += toStr(vm, e);
    }
    return s + "]";
}
void arToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, arrayText(vm, c.args[0], false, 0)); }
void arDeepToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, arrayText(vm, c.args[0], true, 0)); }
void rangeCheck(Vm& vm, std::uint32_t len, std::int64_t from, std::int64_t to) {
    if (from > to) vm.raise("IllegalArgumentException", "fromIndex(" + std::to_string(from) + ") > toIndex(" + std::to_string(to) + ")");
    if (from < 0) vm.raise("ArrayIndexOutOfBoundsException", "Array index out of range: " + std::to_string(from));
    if (to > len) vm.raise("ArrayIndexOutOfBoundsException", "Array index out of range: " + std::to_string(to));
}
void arSort(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    std::int64_t from = 0, to = a->count;
    Value cmp = Value::null();
    if (c.argc == 2) cmp = c.args[1];
    if (c.argc >= 3) { from = I(c, 1); to = I(c, 2); rangeCheck(vm, a->count, from, to); }
    if (c.argc == 4) cmp = c.args[3];
    std::vector<Value> items;
    for (std::int64_t i = from; i < to; ++i) items.push_back(a->get(static_cast<std::uint32_t>(i)));
    const bool prim = a->elem && !a->elem->boxed && isNumeric(a->elem);
    if (prim) std::stable_sort(items.begin(), items.end(), [&](const Value& x, const Value& y) { return compare(vm, x, y, nullptr) < 0; });
    else stableSort(vm, items, [&](const Value& x, const Value& y) { return compare(vm, x, y, cmp.isNull() ? nullptr : &cmp) < 0; });
    for (std::int64_t i = from; i < to; ++i) a->set(static_cast<std::uint32_t>(i), items[static_cast<std::size_t>(i - from)]);
}
void arFill(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    std::int64_t from = 0, to = a->count;
    Value v = c.args[c.argc - 1];
    if (c.argc == 4) { from = I(c, 1); to = I(c, 2); rangeCheck(vm, a->count, from, to); }
    v = toType(vm, v, a->elem);
    for (std::int64_t i = from; i < to; ++i) a->set(static_cast<std::uint32_t>(i), v);
}
Value copyRange(Vm& vm, ArrayObj* a, std::int64_t from, std::int64_t to) {
    ArrayObj* r = vm.newArray(a->elem, static_cast<std::uint32_t>(to - from));
    for (std::int64_t i = from; i < to; ++i) if (i < a->count) r->set(static_cast<std::uint32_t>(i - from), a->get(static_cast<std::uint32_t>(i)));
    r->type = a->type;
    return Value::ref(r);
}
void arCopyOf(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    const std::int64_t n = I(c, 1);
    if (n < 0) vm.raise("NegativeArraySizeException", std::to_string(n));
    c.ret = copyRange(vm, a, 0, n);
}
void arCopyOfRange(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    const std::int64_t from = I(c, 1), to = I(c, 2);
    if (from > to) vm.raise("IllegalArgumentException", std::to_string(from) + " > " + std::to_string(to));
    if (from < 0 || from > a->count) vm.raise("ArrayIndexOutOfBoundsException", "Array index out of range: " + std::to_string(from));
    c.ret = copyRange(vm, a, from, to);
}
bool arrEq(Vm& vm, const Value& x, const Value& y, bool deep) {
    vm.guardStack();
    if (x.isNull() || y.isNull()) return x.isNull() && y.isNull();
    ArrayObj* a = arrayArg(vm, x);
    ArrayObj* b = arrayArg(vm, y);
    if (a->count != b->count) return false;
    for (std::uint32_t i = 0; i < a->count; ++i) {
        const Value p = a->get(i), q = b->get(i);
        if (deep && p.holdsObj() && q.holdsObj() && p.o->kind == OK::Array && q.o->kind == OK::Array) { if (!arrEq(vm, p, q, true)) return false; continue; }
        if (!equals(vm, p, q)) return false;
    }
    return true;
}
void arEquals(Vm& vm, NativeCall& c) { c.ret = Value::boolean(arrEq(vm, c.args[0], c.args[1], false)); }
void arDeepEquals(Vm& vm, NativeCall& c) { c.ret = Value::boolean(arrEq(vm, c.args[0], c.args[1], true)); }
void arAsList(Vm& vm, NativeCall& c) {
    Value v = newOf(vm, c.type);
    VecObj* l = static_cast<VecObj*>(v.o);
    for (const Value& e : argsOrArray(c, 0)) l->items.push_back(e);
    l->flags |= FFixed;
    c.ret = v;
}
void arBinarySearch(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    std::int64_t lo = 0, hi = static_cast<std::int64_t>(a->count) - 1;
    const Value key = c.argc == 2 || c.argc == 3 ? c.args[1] : c.args[3];
    if (c.argc >= 4) { lo = I(c, 1); hi = I(c, 2) - 1; }
    const Value* cmp = c.argc == 3 && !c.args[2].isNull() ? &c.args[2] : nullptr;
    while (lo <= hi) {
        const std::int64_t mid = static_cast<std::int64_t>(static_cast<std::uint64_t>(lo + hi) >> 1);
        const int k = compare(vm, a->get(static_cast<std::uint32_t>(mid)), key, cmp);
        if (k < 0) lo = mid + 1; else if (k > 0) hi = mid - 1; else { c.ret = Value::i32(mid); return; }
    }
    c.ret = Value::i32(-(lo + 1));
}
void arHashCode(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) { c.ret = Value::i32(0); return; }
    ArrayObj* a = arrayArg(vm, c.args[0]);
    std::uint32_t h = 1;
    for (std::uint32_t i = 0; i < a->count; ++i) h = 31u * h + static_cast<std::uint32_t>(hash(vm, a->get(i)));
    c.ret = Value::i32(static_cast<std::int32_t>(h));
}
void arSetAll(Vm& vm, NativeCall& c) {
    ArrayObj* a = jarr(vm, c.args[0]);
    for (std::uint32_t i = 0; i < a->count; ++i) a->set(i, toType(vm, call(vm, c.args[1], {Value::i32(i)}), a->elem));
}
void arrClone(Vm& vm, NativeCall& c) { ArrayObj* a = jarr(vm, c.args[0]); c.ret = copyRange(vm, a, 0, a->count); }

// ================================================================ Optional e StringJoiner
void opOf(Vm& vm, NativeCall& c) {
    if (c.argc > 0 && c.args[0].isNull() && c.type) npe(vm, "Optional.of(null)");
    NativeObj* o = vm.newNativeObj(NK::JOptional);
    o->type = c.type;
    if (c.argc > 0 && !c.args[0].isNull()) o->slots.push_back(c.args[0]);
    c.ret = Value::ref(o);
}
void opOfNullable(Vm& vm, NativeCall& c) { NativeObj* o = vm.newNativeObj(NK::JOptional); o->type = c.type; if (!c.args[0].isNull()) o->slots.push_back(c.args[0]); c.ret = Value::ref(o); }
void opEmpty(Vm& vm, NativeCall& c) { NativeObj* o = vm.newNativeObj(NK::JOptional); o->type = c.type; c.ret = Value::ref(o); }
NativeObj* opt(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "Optional null"); return nativeArg(vm, v); }
void opIsPresent(Vm& vm, NativeCall& c) { c.ret = Value::boolean(!opt(vm, c.args[0])->slots.empty()); }
void opIsEmpty(Vm& vm, NativeCall& c) { c.ret = Value::boolean(opt(vm, c.args[0])->slots.empty()); }
void opGet(Vm& vm, NativeCall& c) { NativeObj* o = opt(vm, c.args[0]); if (o->slots.empty()) vm.raise("NoSuchElementException", "No value present"); c.ret = o->slots[0]; }
void opOrElse(Vm& vm, NativeCall& c) { NativeObj* o = opt(vm, c.args[0]); c.ret = o->slots.empty() ? c.args[1] : o->slots[0]; }
void opOrElseGet(Vm& vm, NativeCall& c) { NativeObj* o = opt(vm, c.args[0]); c.ret = o->slots.empty() ? call(vm, c.args[1], {}) : o->slots[0]; }
void opOrElseThrow(Vm& vm, NativeCall& c) {
    NativeObj* o = opt(vm, c.args[0]);
    if (!o->slots.empty()) { c.ret = o->slots[0]; return; }
    if (c.argc > 1) vm.throwValue(call(vm, c.args[1], {}));
    vm.raise("NoSuchElementException", "No value present");
}
void opIfPresent(Vm& vm, NativeCall& c) { NativeObj* o = opt(vm, c.args[0]); if (!o->slots.empty()) (void)call(vm, c.args[1], {o->slots[0]}); }
void opIfPresentOrElse(Vm& vm, NativeCall& c) { NativeObj* o = opt(vm, c.args[0]); if (!o->slots.empty()) (void)call(vm, c.args[1], {o->slots[0]}); else (void)call(vm, c.args[2], {}); }
void opMap(Vm& vm, NativeCall& c) {
    NativeObj* o = opt(vm, c.args[0]);
    NativeObj* r = vm.newNativeObj(NK::JOptional);
    vm.root(r);
    r->type = c.type;
    if (!o->slots.empty()) { const Value v = call(vm, c.args[1], {o->slots[0]}); if (!v.isNull()) r->slots.push_back(v); }
    c.ret = Value::ref(r);
}
void opFilter(Vm& vm, NativeCall& c) {
    NativeObj* o = opt(vm, c.args[0]);
    if (!o->slots.empty() && !vm.truthy(call(vm, c.args[1], {o->slots[0]}))) { NativeObj* r = vm.newNativeObj(NK::JOptional); r->type = o->type; c.ret = Value::ref(r); return; }
    c.ret = c.args[0];
}
void sjNew(Vm& vm, NativeCall& c) {
    NativeObj* j = vm.newNativeObj(NK::JStringJoiner);
    j->type = c.type;
    j->slots.push_back(jstr(vm, toStr16(vm, c.args[0])));
    j->slots.push_back(c.argc > 2 ? jstr(vm, toStr16(vm, c.args[1])) : jstr(vm, u""));
    j->slots.push_back(c.argc > 2 ? jstr(vm, toStr16(vm, c.args[2])) : jstr(vm, u""));
    j->slots.push_back(Value::null());                    // valore se vuoto
    j->slots.push_back(Value::null());                    // testo unito (null = nessun elemento)
    c.ret = Value::ref(j);
}
void sjAdd(Vm& vm, NativeCall& c) {
    NativeObj* j = nativeArg(vm, c.args[0]);
    const std::u16string add = toStr16(vm, c.args[1]);
    std::u16string cur = j->slots[4].isNull() ? std::u16string() : vm.utf16(j->slots[4]);
    if (!j->slots[4].isNull()) cur += vm.utf16(j->slots[0]);
    cur += add;
    j->slots[4] = jstr(vm, cur);
    c.ret = c.args[0];
}
void sjSetEmpty(Vm& vm, NativeCall& c) { NativeObj* j = nativeArg(vm, c.args[0]); j->slots[3] = jstr(vm, toStr16(vm, c.args[1])); c.ret = c.args[0]; }
void sjToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, javaJoinerText(vm, nativeArg(vm, c.args[0]))); }
void sjLength(Vm& vm, NativeCall& c) { c.ret = Value::i32(static_cast<std::int64_t>(utf8To16(javaJoinerText(vm, nativeArg(vm, c.args[0]))).size())); }

// ================================================================ combinatori (Comparator, Function, Predicate)
// NativeObj JFunc: state[0] = operazione, slots = funzioni/valori
enum FOp : std::int64_t {
    FComparing = 1, FComparingCmp = 2, FReversed = 3, FThen = 4, FNatural = 5, FReverseNatural = 6, FNullsFirst = 7, FNullsLast = 8,
    FEntryKey = 9, FEntryValue = 10, FAndThen = 11, FCompose = 12, FIdentity = 13, FNegate = 14, FAnd = 15, FOr = 16,
    FConsumerThen = 17, FBiAndThen = 18, FIsEqual = 19, FBound = 20, FCaseInsensitive = 21,
};
void fnCaseInsensitive(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FCaseInsensitive, {})); }
// (LinkedList<String>) lista, (Map<K,V>) oggetto: controllo del tipo della libreria (ClassCastException del JDK)
const char* javaKindName(NK nk) {
    switch (nk) {
    case NK::JArrayList: return "java.util.ArrayList"; case NK::JLinkedList: return "java.util.LinkedList"; case NK::JList: return "java.util.List";
    case NK::JHashMap: return "java.util.HashMap"; case NK::JLinkedHashMap: return "java.util.LinkedHashMap"; case NK::JTreeMap: return "java.util.TreeMap";
    case NK::JMap: return "java.util.Map"; case NK::JSortedMap: return "java.util.SortedMap"; case NK::JHashSet: return "java.util.HashSet";
    case NK::JLinkedHashSet: return "java.util.LinkedHashSet"; case NK::JTreeSet: return "java.util.TreeSet"; case NK::JSet: return "java.util.Set";
    case NK::JSortedSet: return "java.util.SortedSet"; case NK::JArrayDeque: return "java.util.ArrayDeque"; case NK::JDeque: return "java.util.Deque";
    case NK::JQueue: return "java.util.Queue"; case NK::JStack: return "java.util.Stack"; case NK::JPriorityQueue: return "java.util.PriorityQueue";
    case NK::JCollection: return "java.util.Collection"; case NK::JIterator: return "java.util.Iterator"; case NK::JStringBuilder: return "java.lang.StringBuilder";
    case NK::JScanner: return "java.util.Scanner"; case NK::JRandom: return "java.util.Random"; case NK::JOptional: return "java.util.Optional";
    default: return "java.lang.Object";
    }
}
void jCastNative(Vm& vm, NativeCall& c) {
    const Value v = c.args[0];
    c.ret = v;
    if (v.isNull()) return;
    if (c.args[1].i == -1) {
        if (v.holdsObj() && (v.o->kind == OK::StrW || v.o->kind == OK::StrB)) return;
        vm.fault(FaultKind::Cast, javaCastMessage(className(vm, v), "java.lang.String"));
    }
    const NK want = static_cast<NK>(c.args[1].i);
    NK actual = NK::None;
    if (v.holdsObj() && v.o->type && v.o->type->k == TK::Native) actual = v.o->type->nk;
    if (actual != NK::None && javaNativeKindSub(actual, want)) return;
    vm.fault(FaultKind::Cast, javaCastMessage(className(vm, v), javaKindName(want)));
}
void fnComparing(Vm& vm, NativeCall& c) { c.ret = Value::ref(c.argc > 1 ? newFunc(vm, FComparingCmp, {c.args[0], c.args[1]}) : newFunc(vm, FComparing, {c.args[0]})); }
void fnNatural(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FNatural, {})); }
void fnReverseOrderStatic(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FReverseNatural, {})); }
void fnNullsFirst(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FNullsFirst, {c.argc ? c.args[0] : Value::null()})); }
void fnNullsLast(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FNullsLast, {c.argc ? c.args[0] : Value::null()})); }
void fnReversed(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FReversed, {c.args[0]})); }
void fnThenComparing(Vm& vm, NativeCall& c) {
    // thenComparing(Comparator) o thenComparing(funzione chiave) [, Comparator]
    Value second = c.args[1];
    const bool keyFn = c.argc > 2 || (c.args[1].k == VK::Fn && c.args[1].f == 1 && c.type && false);
    if (c.argc > 2) second = Value::ref(newFunc(vm, FComparingCmp, {c.args[1], c.args[2]}));
    else if (keyFn) second = Value::ref(newFunc(vm, FComparing, {c.args[1]}));
    c.ret = Value::ref(newFunc(vm, FThen, {c.args[0], second}));
}
void fnThenComparingKey(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FThen, {c.args[0], Value::ref(newFunc(vm, FComparing, {c.args[1]}))})); }
void fnEntryKey(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FEntryKey, {c.argc ? c.args[0] : Value::null()})); }
void fnEntryValue(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FEntryValue, {c.argc ? c.args[0] : Value::null()})); }
void fnAndThen(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FAndThen, {c.args[0], c.args[1]})); }
void fnCompose(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FCompose, {c.args[0], c.args[1]})); }
void fnIdentity(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FIdentity, {})); }
void fnNegate(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FNegate, {c.args[0]})); }
void fnAnd(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FAnd, {c.args[0], c.args[1]})); }
void fnOr(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FOr, {c.args[0], c.args[1]})); }
void fnIsEqual(Vm& vm, NativeCall& c) { c.ret = Value::ref(newFunc(vm, FIsEqual, {c.args[0]})); }
// chiamata diretta di una funzione come metodo (f.apply(x), cmp.compare(a, b)...)
void fnInvoke(Vm& vm, NativeCall& c) { c.ret = vm.invoke(c.args[0], c.args + 1, c.argc - 1); }
// oggetto di una classe che implementa un'interfaccia funzionale della libreria: chiusura legata al metodo
void fnBindSam(Vm& vm, NativeCall& c) {
    if (c.args[0].isNull()) { c.ret = Value::null(); return; }
    if (c.args[0].k == VK::Fn || (c.args[0].holdsObj() && c.args[0].o->kind == OK::Native)) { c.ret = c.args[0]; return; }
    InstObj* o = instArg(vm, c.args[0]);
    const std::string sel = vm.utf8(c.args[1]);
    auto it = o->cls ? o->cls->selectors.find(sel) : decltype(o->cls->selectors.end()){};
    if (!o->cls || it == o->cls->selectors.end()) vm.fault(FaultKind::Cast, "l'oggetto non implementa " + sel.substr(0, sel.find('/')));
    ClosureObj* k = vm.heap().make<ClosureObj>(vm.heap().resource());
    k->fn = it->second->index;
    k->bound = true;
    k->caps.push_back(c.args[0]);
    c.ret = Value::closure(k);
}
} // namespace

Value javaInvokeNative(Vm& vm, const Value& fnV, const Value* args, int argc) {
    vm.guardStack();
    NativeObj* f = static_cast<NativeObj*>(fnV.o);
    const std::int64_t op = f->state.empty() ? 0 : f->state[0];
    auto a = [&](int i) { return i < argc ? args[i] : Value::null(); };
    auto cmpOf = [&](const Value& cmpV, const Value& x, const Value& y) { return compare(vm, x, y, cmpV.isNull() ? nullptr : &cmpV); };
    switch (op) {
    case FComparing: return Value::i32(compare(vm, call(vm, f->slots[0], {a(0)}), call(vm, f->slots[0], {a(1)}), nullptr));
    case FComparingCmp: return Value::i32(cmpOf(f->slots[1], call(vm, f->slots[0], {a(0)}), call(vm, f->slots[0], {a(1)})));
    case FReversed: return Value::i32(cmpOf(f->slots[0], a(1), a(0)));
    case FThen: { const int k = cmpOf(f->slots[0], a(0), a(1)); return Value::i32(k != 0 ? k : cmpOf(f->slots[1], a(0), a(1))); }
    case FNatural: return Value::i32(compare(vm, a(0), a(1), nullptr));
    case FCaseInsensitive: {
        // String.CASE_INSENSITIVE_ORDER: compareToIgnoreCase (maiuscola poi minuscola di ogni carattere)
        const std::u16string x = text(vm, a(0)), y = text(vm, a(1));
        const std::size_t n = std::min(x.size(), y.size());
        for (std::size_t i = 0; i < n; ++i) {
            char16_t p = x[i], q = y[i];
            if (p == q) continue;
            p = toLowerC(toUpperC(p));
            q = toLowerC(toUpperC(q));
            if (p != q) return Value::i32(static_cast<int>(p) - static_cast<int>(q));
        }
        return Value::i32(static_cast<int>(x.size()) - static_cast<int>(y.size()));
    }
    case FReverseNatural: return Value::i32(compare(vm, a(1), a(0), nullptr));
    case FNullsFirst: case FNullsLast: {
        const Value x = a(0), y = a(1);
        if (x.isNull() || y.isNull()) {
            if (x.isNull() && y.isNull()) return Value::i32(0);
            return Value::i32((x.isNull() == (op == FNullsFirst)) ? -1 : 1);
        }
        return Value::i32(f->slots[0].isNull() ? 0 : cmpOf(f->slots[0], x, y));
    }
    case FEntryKey: case FEntryValue: {
        NativeObj* x = nativeArg(vm, a(0));
        NativeObj* y = nativeArg(vm, a(1));
        const Value p = op == FEntryKey ? javaEntryKey(vm, x) : javaEntryValue(vm, x);
        const Value q = op == FEntryKey ? javaEntryKey(vm, y) : javaEntryValue(vm, y);
        return Value::i32(cmpOf(f->slots[0], p, q));
    }
    case FAndThen: {
        // Function.andThen: g(f(x)); Consumer.andThen (f non restituisce niente): f(x) poi g(x)
        std::vector<Value> v(args, args + argc);
        const Value r = vm.invoke(f->slots[0], v.data(), argc);
        if (r.k == VK::Void) return vm.invoke(f->slots[1], v.data(), argc);
        return call(vm, f->slots[1], {r});
    }
    case FBiAndThen: { std::vector<Value> v(args, args + argc); const Value r = vm.invoke(f->slots[0], v.data(), argc); return call(vm, f->slots[1], {r}); }
    case FCompose: return call(vm, f->slots[0], {call(vm, f->slots[1], {a(0)})});
    case FIdentity: return a(0);
    case FNegate: { std::vector<Value> v(args, args + argc); return Value::boolean(!vm.truthy(vm.invoke(f->slots[0], v.data(), argc))); }
    case FAnd: { std::vector<Value> v(args, args + argc); if (!vm.truthy(vm.invoke(f->slots[0], v.data(), argc))) return Value::boolean(false); return Value::boolean(vm.truthy(vm.invoke(f->slots[1], v.data(), argc))); }
    case FOr: { std::vector<Value> v(args, args + argc); if (vm.truthy(vm.invoke(f->slots[0], v.data(), argc))) return Value::boolean(true); return Value::boolean(vm.truthy(vm.invoke(f->slots[1], v.data(), argc))); }
    case FConsumerThen: { std::vector<Value> v(args, args + argc); (void)vm.invoke(f->slots[0], v.data(), argc); (void)vm.invoke(f->slots[1], v.data(), argc); return Value(); }
    case FIsEqual: return Value::boolean(equals(vm, f->slots[0], a(0)));
    default: vm.fault(FaultKind::Generic, "funzione non chiamabile");
    }
}

namespace {
// ================================================================ Random (generatore congruenziale a 48 bit del javadoc)
constexpr std::uint64_t kMul = 0x5DEECE66Dull, kAdd = 0xBull, kMask = (1ull << 48) - 1;
std::uint64_t scramble(std::int64_t seed) { return (static_cast<std::uint64_t>(seed) ^ kMul) & kMask; }
std::int32_t nextBits(NativeObj* r, int bits) {
    std::uint64_t s = static_cast<std::uint64_t>(r->state[0]);
    s = (s * kMul + kAdd) & kMask;
    r->state[0] = static_cast<std::int64_t>(s);
    return static_cast<std::int32_t>(static_cast<std::int64_t>(s) >> (48 - bits));
}
std::int32_t nextInt(NativeObj* r) { return nextBits(r, 32); }
std::int64_t nextLong(NativeObj* r) {                    // somma a 64 bit con il riporto di Java (senza overflow del C++)
    const std::uint64_t hi = static_cast<std::uint64_t>(static_cast<std::int64_t>(nextBits(r, 32))) << 32;
    return static_cast<std::int64_t>(hi + static_cast<std::uint64_t>(static_cast<std::int64_t>(nextBits(r, 32))));
}
double nextDouble(NativeObj* r) { return static_cast<double>((static_cast<std::int64_t>(nextBits(r, 26)) << 27) + nextBits(r, 27)) * 0x1.0p-53; }
} // namespace
namespace {
std::int32_t randomNextIntBound(Vm& vm, NativeObj* r, std::int32_t bound) {
    if (bound <= 0) vm.raise("IllegalArgumentException", "bound must be positive");
    std::int32_t rr = nextBits(r, 31);
    const std::int32_t m = bound - 1;
    if ((bound & m) == 0) return static_cast<std::int32_t>((static_cast<std::int64_t>(bound) * rr) >> 31);
    // u - rr + m < 0 come in Java: l'aritmetica a 32 bit va fatta senza segno (in C++ l'overflow non e' definito)
    for (std::int32_t u = rr;
         static_cast<std::int32_t>(static_cast<std::uint32_t>(u) - static_cast<std::uint32_t>(rr = u % bound) + static_cast<std::uint32_t>(m)) < 0;
         u = nextBits(r, 31)) {}
    return rr;
}
std::uint64_t seedUniq{8682522807148012ull};
NativeObj* newRandom(Vm& vm, bool seeded, std::int64_t seed) {
    NativeObj* r = vm.newNativeObj(NK::JRandom);
    if (!seeded) {
        seedUniq *= 1181783497276652981ull;
        seed = static_cast<std::int64_t>(seedUniq ^ (static_cast<std::uint64_t>(vm.host().millis()) * 1000003ull));
    }
    r->state.push_back(static_cast<std::int64_t>(scramble(seed)));
    r->state.push_back(0);                                // haveNextNextGaussian
    r->state.push_back(0);                                // nextNextGaussian (bit)
    return r;
}
// Il Random di Math.random(): uno per programma, nella cache della macchina (radice del GC;
// niente variabili globali ne' thread_local, che sul Pico non ci sono)
Value randomObj(Vm& vm) {
    for (const auto& e : vm.typeCache) if (e.first == "#Math.random") return Value::ref(e.second);
    NativeObj* r = newRandom(vm, false, 0);
    r->flags |= FRoot;
    vm.typeCache.push_back({"#Math.random", r});
    return Value::ref(r);
}
void rnNew(Vm& vm, NativeCall& c) { NativeObj* r = newRandom(vm, c.argc > 0, c.argc > 0 ? I(c, 0) : 0); r->type = c.type; c.ret = Value::ref(r); }
NativeObj* rnd(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "Random null"); return nativeArg(vm, v); }
void rnSetSeed(Vm& vm, NativeCall& c) { NativeObj* r = rnd(vm, c.args[0]); r->state[0] = static_cast<std::int64_t>(scramble(I(c, 1))); r->state[1] = 0; }
void rnNextBytes(Vm& vm, NativeCall& c) {
    // come il JDK: un nextInt() ogni quattro byte, dal byte basso
    NativeObj* r = rnd(vm, c.args[0]);
    if (c.args[1].isNull()) npe(vm, "Cannot read the array length because \"bytes\" is null");
    ArrayObj* a = arrayArg(vm, c.args[1]);
    for (std::uint32_t i = 0; i < a->count;) {
        std::int32_t v = nextBits(r, 32);
        for (int n = static_cast<int>(std::min<std::uint32_t>(a->count - i, 4)); n-- > 0; v >>= 8) a->set(i++, Value::ofInt(VK::I8, static_cast<std::int8_t>(v)));
    }
}
void rnNextInt(Vm& vm, NativeCall& c) {
    NativeObj* r = rnd(vm, c.args[0]);
    if (c.argc == 1) { c.ret = Value::i32(nextInt(r)); return; }
    if (c.argc == 2) { c.ret = Value::i32(randomNextIntBound(vm, r, static_cast<std::int32_t>(I(c, 1)))); return; }
    // nextInt(origin, bound): RandomSupport.boundedNextInt
    const std::int32_t origin = static_cast<std::int32_t>(I(c, 1)), bound = static_cast<std::int32_t>(I(c, 2));
    if (origin >= bound) vm.raise("IllegalArgumentException", "bound must be greater than origin");
    std::int32_t rr = nextInt(r);
    const std::int32_t n = static_cast<std::int32_t>(static_cast<std::uint32_t>(bound) - static_cast<std::uint32_t>(origin));
    const std::int32_t m = static_cast<std::int32_t>(static_cast<std::uint32_t>(n) - 1u);
    if ((n & m) == 0) rr = (rr & m) + origin;
    else if (n > 0) {
        for (std::int32_t u = static_cast<std::int32_t>(static_cast<std::uint32_t>(rr) >> 1); static_cast<std::int32_t>(static_cast<std::uint32_t>(u) + static_cast<std::uint32_t>(m) - static_cast<std::uint32_t>(rr = u % n)) < 0;
             u = static_cast<std::int32_t>(static_cast<std::uint32_t>(nextInt(r)) >> 1)) {}
        rr += origin;
    } else {
        while (rr < origin || rr >= bound) rr = nextInt(r);
    }
    c.ret = Value::i32(rr);
}
void rnNextLong(Vm& vm, NativeCall& c) { c.ret = Value::i64(nextLong(rnd(vm, c.args[0]))); }
void rnNextDouble(Vm& vm, NativeCall& c) { c.ret = Value::f64(nextDouble(rnd(vm, c.args[0]))); }
void rnNextFloat(Vm& vm, NativeCall& c) { c.ret = Value::f32(static_cast<float>(nextBits(rnd(vm, c.args[0]), 24)) / static_cast<float>(1 << 24)); }
void rnNextBoolean(Vm& vm, NativeCall& c) { c.ret = Value::boolean(nextBits(rnd(vm, c.args[0]), 1) != 0); }
void rnNextGaussian(Vm& vm, NativeCall& c) {
    NativeObj* r = rnd(vm, c.args[0]);
    if (r->state[1]) {
        r->state[1] = 0;
        double d;
        const std::int64_t b = r->state[2];
        std::memcpy(&d, &b, 8);
        c.ret = Value::f64(d);
        return;
    }
    double v1, v2, s;
    do {
        v1 = 2 * nextDouble(r) - 1;
        v2 = 2 * nextDouble(r) - 1;
        s = v1 * v1 + v2 * v2;
    } while (s >= 1 || s == 0);
    const double mul = std::sqrt(-2 * fdlibm::log(s) / s);   // StrictMath.sqrt/log (fdlibm come il JDK)
    const double next = v2 * mul;
    std::int64_t b;
    std::memcpy(&b, &next, 8);
    r->state[2] = b;
    r->state[1] = 1;
    c.ret = Value::f64(v1 * mul);
}
void rnInts(Vm& vm, NativeCall&) { vm.raise("UnsupportedOperationException", "gli stream (ints()) non sono supportati: usa nextInt()"); }
} // namespace
double javaMathRandom(Vm& vm) { return nextDouble(nativeArg(vm, randomObj(vm))); }

namespace {
// ================================================================ Scanner
// FileObj in memoria: buf = testo letto (dalla console, da una stringa o da un file),
// pos = posizione; path "#console" = altre righe dalla console; "#closed" = chiuso.
FileObj* scanner(Vm& vm, const Value& v) {
    if (v.isNull()) npe(vm, "Scanner null");
    FileObj* f = fileArg(vm, v);
    if (f->path == "#closed") vm.raise("IllegalStateException", "Scanner closed");
    return f;
}
bool scMore(Vm& vm, FileObj* f) {
    while (f->pos >= f->buf.size()) {
        if (f->path != "#console") return false;
        std::string line;
        if (!conLine(vm, line)) return false;
        // la parte gia' consumata si scarta (buffer piccolo anche con molto input)
        f->buf.erase(0, f->pos);
        f->pos = 0;
        f->buf += line;
        f->buf += '\n';
    }
    return true;
}
bool isDelim(char ch) { return ch == ' ' || ch == '\t' || ch == '\n' || ch == '\r' || ch == '\f' || ch == '\x0B'; }
// prossimo token [b, e) senza consumarlo
bool scPeekToken(Vm& vm, FileObj* f, std::size_t& b, std::size_t& e) {
    std::size_t i = f->pos;
    for (;;) {
        while (i < f->buf.size() && isDelim(f->buf[i])) ++i;
        if (i < f->buf.size()) break;
        if (f->path != "#console") return false;
        const std::size_t keep = f->pos;
        std::string line;
        if (!conLine(vm, line)) return false;
        f->buf.erase(0, keep);
        i -= keep;
        f->pos = 0;
        f->buf += line;
        f->buf += '\n';
    }
    b = i;
    while (i < f->buf.size() && !isDelim(f->buf[i])) ++i;
    e = i;
    return true;
}
bool intToken(const std::string& t, std::int64_t lo, std::int64_t hi, std::int64_t& out, bool& overflow) {
    overflow = false;
    std::string s;
    for (char ch : t) if (ch != ',') s += ch;              // separatori delle migliaia (Locale.ROOT)
    if (s.empty()) return false;
    std::size_t i = 0;
    bool neg = false;
    if (s[0] == '-' || s[0] == '+') { neg = s[0] == '-'; i = 1; }
    if (i >= s.size()) return false;
    // modulo su 64 bit senza segno (niente __int128 sull'ARM); oltre |lo| o hi: fuori intervallo
    const std::uint64_t limit = neg ? static_cast<std::uint64_t>(-(lo + 1)) + 1u : static_cast<std::uint64_t>(hi);
    std::uint64_t v = 0;
    for (; i < s.size(); ++i) {
        if (s[i] < '0' || s[i] > '9') return false;
        const std::uint64_t d = static_cast<std::uint64_t>(s[i] - '0');
        if (overflow || v > (limit - d) / 10u) { overflow = true; continue; }   // le altre cifre si controllano ancora
        v = v * 10u + d;
    }
    if (overflow) return true;
    out = !neg ? static_cast<std::int64_t>(v) : v == 0 ? 0 : -static_cast<std::int64_t>(v - 1u) - 1;
    return true;
}
bool doubleToken(const std::string& t, double& out) {
    std::string s;
    for (char ch : t) if (ch != ',') s += ch;
    if (s == "NaN") { out = std::numeric_limits<double>::quiet_NaN(); return true; }
    if (s == "Infinity" || s == "+Infinity") { out = std::numeric_limits<double>::infinity(); return true; }
    if (s == "-Infinity") { out = -std::numeric_limits<double>::infinity(); return true; }
    bool digits = false, dot = false;
    std::size_t i = 0;
    if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
    for (; i < s.size(); ++i) {
        const char ch = s[i];
        if (ch >= '0' && ch <= '9') { digits = true; continue; }
        if (ch == '.' && !dot) { dot = true; continue; }
        if ((ch == 'e' || ch == 'E') && digits) {
            ++i;
            if (i < s.size() && (s[i] == '+' || s[i] == '-')) ++i;
            if (i >= s.size()) return false;
            for (; i < s.size(); ++i) if (s[i] < '0' || s[i] > '9') return false;
            break;
        }
        return false;
    }
    if (!digits) return false;
    out = std::strtod(s.c_str(), nullptr);
    return true;
}
void scNew(Vm& vm, NativeCall& c) {
    FileObj* f = vm.newFile();
    vm.root(f);
    f->type = c.type;
    f->memory = true;
    f->open = true;
    f->mode = 1;
    const Value& src = c.args[0];
    if (src.holdsObj() && src.o->kind == OK::File && static_cast<FileObj*>(src.o)->console) f->path = "#console";
    else if (src.holdsObj() && src.o->kind == OK::StrW) { const std::string t = utf16To8(text(vm, src)); f->buf.assign(t.begin(), t.end()); }
    else if (src.holdsObj() && src.o->kind == OK::Native && static_cast<NativeObj*>(src.o)->nk == NK::JFile) {
        const std::string path = vm.utf8(static_cast<NativeObj*>(src.o)->slots[0]);
        std::string data, why;
        if (!fileReadAll(vm, path, data, why)) vm.raise("FileNotFoundException", path + (why == "file non trovato" ? " (No such file or directory)" : " (" + why + ")"));
        f->buf.assign(data.begin(), data.end());
    } else if (src.holdsObj() && src.o->kind == OK::File) {
        // Scanner(new FileReader(...)) o Scanner(BufferedReader): il resto del file
        FileObj* g = static_cast<FileObj*>(src.o);
        std::string line;
        while (fileLine(vm, g, line)) { f->buf += line; f->buf += '\n'; }
    } else npe(vm, "Scanner: sorgente null");
    c.ret = Value::ref(f);
}
void scNext(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) vm.raise("NoSuchElementException", "");
    f->pos = e;
    c.ret = jstr8(vm, std::string(f->buf.substr(b, e - b)));
}
template <VK K> void scNextInt(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) vm.raise("NoSuchElementException", "");
    const std::string t(f->buf.substr(b, e - b));
    std::int64_t lo = INT32_MIN, hi = INT32_MAX;
    if (K == VK::I64) { lo = INT64_MIN; hi = INT64_MAX; }
    if (K == VK::I16) { lo = -32768; hi = 32767; }
    if (K == VK::I8) { lo = -128; hi = 127; }
    std::int64_t v = 0;
    bool overflow = false;
    if (!intToken(t, lo, hi, v, overflow)) vm.raise("InputMismatchException", "");
    if (overflow) vm.raise("InputMismatchException", "For input string: \"" + t + "\"");
    f->pos = e;
    c.ret = Value::ofInt(K, v);
}
template <bool Float> void scNextDouble(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) vm.raise("NoSuchElementException", "");
    double d = 0;
    if (!doubleToken(std::string(f->buf.substr(b, e - b)), d)) vm.raise("InputMismatchException", "");
    f->pos = e;
    c.ret = Float ? Value::f32(d) : Value::f64(d);
}
void scNextBoolean(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) vm.raise("NoSuchElementException", "");
    std::string t(f->buf.substr(b, e - b));
    for (char& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    if (t != "true" && t != "false") vm.raise("InputMismatchException", "");
    f->pos = e;
    c.ret = Value::boolean(t == "true");
}
void scNextLine(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    if (!scMore(vm, f)) vm.raise("NoSuchElementException", "No line found");
    const std::size_t nl = f->buf.find('\n', f->pos);
    std::string line = nl == std::string::npos ? std::string(f->buf.substr(f->pos)) : std::string(f->buf.substr(f->pos, nl - f->pos));
    f->pos = nl == std::string::npos ? f->buf.size() : nl + 1;
    if (!line.empty() && line.back() == '\r') line.pop_back();
    c.ret = jstr8(vm, line);
}
void scHasNext(Vm& vm, NativeCall& c) { FileObj* f = scanner(vm, c.args[0]); std::size_t b = 0, e = 0; c.ret = Value::boolean(scPeekToken(vm, f, b, e)); }
template <VK K> void scHasNextInt(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) { c.ret = Value::boolean(false); return; }
    std::int64_t lo = INT32_MIN, hi = INT32_MAX;
    if (K == VK::I64) { lo = INT64_MIN; hi = INT64_MAX; }
    std::int64_t v = 0;
    bool overflow = false;
    c.ret = Value::boolean(intToken(std::string(f->buf.substr(b, e - b)), lo, hi, v, overflow) && !overflow);
}
void scHasNextDouble(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    double d = 0;
    c.ret = Value::boolean(scPeekToken(vm, f, b, e) && doubleToken(std::string(f->buf.substr(b, e - b)), d));
}
void scHasNextBoolean(Vm& vm, NativeCall& c) {
    FileObj* f = scanner(vm, c.args[0]);
    std::size_t b = 0, e = 0;
    if (!scPeekToken(vm, f, b, e)) { c.ret = Value::boolean(false); return; }
    std::string t(f->buf.substr(b, e - b));
    for (char& ch : t) ch = static_cast<char>(std::tolower(static_cast<unsigned char>(ch)));
    c.ret = Value::boolean(t == "true" || t == "false");
}
void scHasNextLine(Vm& vm, NativeCall& c) { c.ret = Value::boolean(scMore(vm, scanner(vm, c.args[0]))); }
void scClose(Vm& vm, NativeCall& c) { FileObj* f = fileArg(vm, c.args[0]); f->path = "#closed"; }
void scUseDelimiter(Vm& vm, NativeCall& c) {
    // delimitatori diversi dagli spazi: il testo si riscrive con gli spazi (il caso comune: "," e ";")
    FileObj* f = scanner(vm, c.args[0]);
    const std::u16string d = text(vm, c.args[1]);
    std::u16string rest = utf8To16(std::string(f->buf.substr(f->pos)));
    if (f->path == "#console") vm.raise("UnsupportedOperationException", "useDelimiter con la console non supportato: usa nextLine() e split()");
    std::u16string joined;
    const std::vector<std::u16string> parts = rx::split(vm, rest, d, -1);
    for (std::size_t i = 0; i < parts.size(); ++i) {
        std::u16string p = parts[i];
        for (auto& ch : p) if (ch == ' ' || ch == '\t') ch = 0x2007;   // spazi dentro un campo: non separano
        if (i) joined += u'\n';
        joined += p;
    }
    const std::string t = utf16To8(joined);
    f->buf.assign(t.begin(), t.end());
    f->pos = 0;
    c.ret = c.args[0];
}

// ================================================================ File, Path, Files, lettori e scrittori
NativeObj* jfile(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "File null"); return nativeArg(vm, v); }
std::string pathOf(Vm& vm, const Value& v) {
    if (v.holdsObj() && v.o->kind == OK::StrW) return utf16To8(text(vm, v));
    return vm.utf8(jfile(vm, v)->slots[0]);
}
void fileNew(Vm& vm, NativeCall& c) {
    NativeObj* f = vm.newNativeObj(NK::JFile);
    f->type = c.type;
    std::string p;
    for (int i = 0; i < c.argc; ++i) {
        const std::string part = pathOf(vm, c.args[i]);
        p = p.empty() ? part : p + "/" + part;
    }
    f->slots.push_back(jstr8(vm, p));
    c.ret = Value::ref(f);
}
files::FileSystem* fsOf(Vm& vm) { return vm.host().files(); }
bool statPath(Vm& vm, const std::string& p, files::Entry& e) {
    files::FileSystem* fs = fsOf(vm);
    std::string why;
    const std::string full = confine(vm, p, why);
    return fs && !full.empty() && fs->stat(full, e) == files::Status::Ok;
}
void fExists(Vm& vm, NativeCall& c) { files::Entry e; c.ret = Value::boolean(statPath(vm, pathOf(vm, c.args[0]), e)); }
void fIsFile(Vm& vm, NativeCall& c) { files::Entry e; c.ret = Value::boolean(statPath(vm, pathOf(vm, c.args[0]), e) && !e.directory); }
void fIsDir(Vm& vm, NativeCall& c) { files::Entry e; c.ret = Value::boolean(statPath(vm, pathOf(vm, c.args[0]), e) && e.directory); }
void fLength(Vm& vm, NativeCall& c) { files::Entry e; c.ret = Value::i64(statPath(vm, pathOf(vm, c.args[0]), e) ? static_cast<std::int64_t>(e.size) : 0); }
void fDelete(Vm& vm, NativeCall& c) { std::string why; c.ret = Value::boolean(fileRemove(vm, pathOf(vm, c.args[0]), why)); }
void fGetName(Vm& vm, NativeCall& c) { const std::string p = pathOf(vm, c.args[0]); const std::size_t s = p.rfind('/'); c.ret = jstr8(vm, s == std::string::npos ? p : p.substr(s + 1)); }
void fGetPath(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, pathOf(vm, c.args[0])); }
void fCreateNew(Vm& vm, NativeCall& c) {
    const std::string p = pathOf(vm, c.args[0]);
    files::Entry e;
    if (statPath(vm, p, e)) { c.ret = Value::boolean(false); return; }
    std::string why;
    if (!fileWriteAll(vm, p, "", false, why)) vm.raise("IOException", why);
    c.ret = Value::boolean(true);
}
void fMkdir(Vm& vm, NativeCall& c) {
    files::FileSystem* fs = fsOf(vm);
    std::string why;
    const std::string full = confine(vm, pathOf(vm, c.args[0]), why);
    c.ret = Value::boolean(fs && !full.empty() && fs->makeDirs(full) == files::Status::Ok);
}
void fList(Vm& vm, NativeCall& c) {
    files::FileSystem* fs = fsOf(vm);
    std::string why;
    const std::string full = confine(vm, pathOf(vm, c.args[0]), why);
    std::vector<files::Entry> es;
    if (!fs || full.empty() || fs->list(full, es) != files::Status::Ok) { c.ret = Value::null(); return; }
    ArrayObj* a = vm.newArray(vm.program().csString, static_cast<std::uint32_t>(es.size()));
    vm.root(a);
    for (std::size_t i = 0; i < es.size(); ++i) a->set(static_cast<std::uint32_t>(i), jstr8(vm, es[i].name));
    c.ret = Value::ref(a);
}
[[noreturn]] void ioFail(Vm& vm, const std::string& path, const std::string& why, bool nio) {
    if (nio) vm.raise(why == "file non trovato" ? "NoSuchFileException" : "AccessDeniedException", path);
    vm.raise("FileNotFoundException", path + (why == "file non trovato" ? " (No such file or directory)" : why.find("ammess") != std::string::npos ? " (Permission denied)" : " (" + why + ")"));
}
// lettori: FileObj aperto in lettura; InputStreamReader(System.in): la console
void readerNew(Vm& vm, NativeCall& c) {
    const Value& src = c.args[0];
    if (src.holdsObj() && src.o->kind == OK::File) { FileObj* g = static_cast<FileObj*>(src.o); if (c.type && !g->console) g->type = c.type; c.ret = src; return; }
    if (src.isNull()) npe(vm, "Reader: null");
    const std::string p = pathOf(vm, src);
    FileObj* f = vm.newFile();
    vm.root(f);
    f->type = c.type;
    std::string why;
    if (!fileOpen(vm, f, p, "r", why)) ioFail(vm, p, why, false);
    c.ret = Value::ref(f);
}
void writerNew(Vm& vm, NativeCall& c) {
    const Value& dst = c.args[0];
    if (dst.holdsObj() && dst.o->kind == OK::File) { c.ret = dst; return; }   // BufferedWriter(FileWriter), PrintWriter(Writer)
    if (dst.isNull()) npe(vm, "Writer: null");
    const std::string p = pathOf(vm, dst);
    const bool append = c.argc > 1 && c.args[1].k == VK::Bool && c.args[1].i != 0;
    FileObj* f = vm.newFile();
    vm.root(f);
    f->type = c.type;
    std::string why;
    if (!fileOpen(vm, f, p, append ? "a" : "w", why)) ioFail(vm, p, why, false);
    c.ret = Value::ref(f);
}
FileObj* rdr(Vm& vm, const Value& v) { if (v.isNull()) npe(vm, "Reader null"); return fileArg(vm, v); }
void rdReadLine(Vm& vm, NativeCall& c) {
    FileObj* f = rdr(vm, c.args[0]);
    std::string line;
    const bool ok = f->console ? conLine(vm, line) : (f->open ? fileLine(vm, f, line) : (vm.raise("IOException", "Stream closed"), false));
    c.ret = ok ? jstr8(vm, line) : Value::null();
}
void rdRead(Vm& vm, NativeCall& c) {
    FileObj* f = rdr(vm, c.args[0]);
    const int ch = f->console ? conGet(vm) : fileGet(vm, f);
    c.ret = Value::i32(ch);
}
void rdReady(Vm& vm, NativeCall& c) { FileObj* f = rdr(vm, c.args[0]); c.ret = Value::boolean(f->console ? vm.inputPos < vm.inputBuffer.size() : filePeek(vm, f) >= 0); }
void rdClose(Vm& vm, NativeCall& c) {
    FileObj* f = rdr(vm, c.args[0]);
    if (f->console) return;
    if (!fileClose(vm, f)) vm.raise("IOException", "scrittura del file non riuscita (SD)");
}
void wrWrite(Vm& vm, NativeCall& c) {
    FileObj* f = rdr(vm, c.args[0]);
    if (!f->open && !f->console) vm.raise("IOException", "Stream closed");
    std::string s;
    if (isNum(c.args[1].k) && c.args[1].k != VK::C16) s = utf16To8(std::u16string(1, static_cast<char16_t>(c.args[1].i)));
    else s = toStr(vm, c.args[1]);
    if (c.argc >= 4) { const std::u16string w = utf8To16(s); s = utf16To8(w.substr(static_cast<std::size_t>(I(c, 2)), static_cast<std::size_t>(I(c, 3)))); }
    if (f->console) conOut(vm, 1, s); else filePut(vm, f, s);
}
void wrNewLine(Vm& vm, NativeCall& c) { FileObj* f = rdr(vm, c.args[0]); if (f->console) conOut(vm, 1, "\n"); else if (f->open) filePut(vm, f, "\n"); }
void wrFlush(Vm&, NativeCall&) {}
Value linesList(Vm& vm, const std::string& data, TypeP t) {
    Value v = vm.newNative(t);
    vm.root(v.o);
    v.o->lang = static_cast<std::uint16_t>(Dialect::Java);
    VecObj* l = static_cast<VecObj*>(v.o);
    std::size_t p = 0;
    while (p < data.size()) {
        std::size_t e = data.find('\n', p);
        if (e == std::string::npos) e = data.size();
        std::string line = data.substr(p, e - p);
        if (!line.empty() && line.back() == '\r') line.pop_back();
        l->items.push_back(jstr8(vm, line));
        p = e + 1;
    }
    return v;
}
void filesReadAllLines(Vm& vm, NativeCall& c) {
    const std::string p = pathOf(vm, c.args[0]);
    std::string data, why;
    if (!fileReadAll(vm, p, data, why)) ioFail(vm, p, why, true);
    c.ret = linesList(vm, data, c.type);
}
void filesReadString(Vm& vm, NativeCall& c) {
    const std::string p = pathOf(vm, c.args[0]);
    std::string data, why;
    if (!fileReadAll(vm, p, data, why)) ioFail(vm, p, why, true);
    c.ret = jstr8(vm, data);
}
void filesWriteString(Vm& vm, NativeCall& c) {
    const std::string p = pathOf(vm, c.args[0]);
    std::string why;
    if (!fileWriteAll(vm, p, toStr(vm, c.args[1]), false, why)) ioFail(vm, p, why, true);
    c.ret = c.args[0];
}
void filesWrite(Vm& vm, NativeCall& c) {
    const std::string p = pathOf(vm, c.args[0]);
    std::string text2;
    for (const Value& e : elements(vm, c.args[1])) text2 += toStr(vm, e) + "\n";
    std::string why;
    if (!fileWriteAll(vm, p, text2, false, why)) ioFail(vm, p, why, true);
    c.ret = c.args[0];
}
void filesExists(Vm& vm, NativeCall& c) { fExists(vm, c); }
void filesDelete(Vm& vm, NativeCall& c) { const std::string p = pathOf(vm, c.args[0]); std::string why; if (!fileRemove(vm, p, why)) ioFail(vm, p, why, true); }
void filesLines(Vm& vm, NativeCall&) { vm.raise("UnsupportedOperationException", "gli stream (Files.lines) non sono supportati: usa Files.readAllLines"); }
void pathOfNew(Vm& vm, NativeCall& c) { fileNew(vm, c); }
void pathToString(Vm& vm, NativeCall& c) { c.ret = jstr8(vm, pathOf(vm, c.args[0])); }

// ================================================================ elementi di un Iterable
std::vector<Value> elements(Vm& vm, const Value& v) {
    vm.guardStack();
    if (v.isNull()) npe(vm, "Cannot invoke a method of a collection because the value is null");
    Obj* o = objArg(vm, v);
    std::vector<Value> out;
    switch (o->kind) {
    case OK::Vec: out.assign(static_cast<VecObj*>(o)->items.begin(), static_cast<VecObj*>(o)->items.end()); break;
    case OK::Map: { MapObj* m = static_cast<MapObj*>(o); for (std::uint32_t cell : javaMapOrder(vm, m)) out.push_back(m->keys[cell]); break; }
    case OK::Array: { ArrayObj* a = static_cast<ArrayObj*>(o); for (std::uint32_t i = 0; i < a->count; ++i) out.push_back(a->get(i)); break; }
    case OK::Native: {
        NativeObj* n = static_cast<NativeObj*>(o);
        if (n->nk == NK::JCollection) {
            MapObj* m = jmap(vm, n->slots[0]);
            for (std::uint32_t cell : javaMapOrder(vm, m)) {
                if (n->state[0] == 1) out.push_back(m->keys[cell]);
                else if (n->state[0] == 2) out.push_back(m->vals[cell]);
                else out.push_back(entryFor(vm, n->slots[0], cell));
            }
        } else if (n->nk == NK::JOptional) { for (const Value& x : n->slots) out.push_back(x); }
        break;
    }
    case OK::Inst: {
        // Iterable dell'utente: iterator(), hasNext(), next()
        InstObj* x = static_cast<InstObj*>(o);
        auto it = x->cls ? x->cls->selectors.find("iterator/0") : decltype(x->cls->selectors.end()){};
        if (!x->cls || it == x->cls->selectors.end()) vm.fault(FaultKind::Cast, "l'oggetto non e' Iterable");
        const Value iter = vm.invokeFunction(it->second, &v, 1, true);
        vm.root(iter.holdsObj() ? iter.o : nullptr);
        for (std::size_t guard = 0; guard < 10000000; ++guard) {
            Value hn;
            if (iter.holdsObj() && iter.o->kind == OK::Native) {
                NativeCall q{};
                Value a0[1] = {iter};
                q.args = a0;
                q.argc = 1;
                itHasNext(vm, q);
                if (!q.ret.i) break;
                itNext(vm, q);
                out.push_back(q.ret);
                continue;
            }
            InstObj* io = instArg(vm, iter);
            auto h = io->cls->selectors.find("hasNext/0");
            auto nx = io->cls->selectors.find("next/0");
            if (h == io->cls->selectors.end() || nx == io->cls->selectors.end()) vm.fault(FaultKind::Cast, "iteratore senza hasNext/next");
            hn = vm.invokeFunction(h->second, &iter, 1, true);
            if (!vm.truthy(hn)) break;
            out.push_back(vm.invokeFunction(nx->second, &iter, 1, true));
        }
        break;
    }
    default: break;
    }
    return out;
}

constexpr std::uint8_t St = NF::Static, Ct = NF::Ctor;
#define J_(owner, name, sig, fn) {L::Java, "java.util", owner, name, sig, fn, 0}
#define JS(owner, name, sig, fn) {L::Java, "java.util", owner, name, sig, fn, St}
#define JC(owner, sig, fn) {L::Java, "java.util", owner, "#ctor", sig, fn, static_cast<std::uint8_t>(Ct | St)}
const NativeEntry kUtil[] = {
    // costruttori
    JC("ArrayList", "self()", collCtor), JC("ArrayList", "self(int)", collCtor), JC("ArrayList", "self(j:Collection<T>)", collCtor),
    JC("LinkedList", "self()", collCtor), JC("LinkedList", "self(j:Collection<T>)", collCtor),
    JC("ArrayDeque", "self()", collCtor), JC("ArrayDeque", "self(int)", collCtor), JC("ArrayDeque", "self(j:Collection<T>)", collCtor),
    JC("Stack", "self()", collCtor),
    JC("PriorityQueue", "self()", collCtor), JC("PriorityQueue", "self(int)", collCtor), JC("PriorityQueue", "self(j:Comparator<T>)", collCtor),
    JC("PriorityQueue", "self(int,j:Comparator<T>)", collCtor), JC("PriorityQueue", "self(j:Collection<T>)", collCtor),
    JC("HashMap", "self()", mapCtor), JC("HashMap", "self(int)", mapCtor), JC("HashMap", "self(int,float)", mapCtor), JC("HashMap", "self(j:Map<K,V>)", mapCtor),
    JC("LinkedHashMap", "self()", mapCtor), JC("LinkedHashMap", "self(int)", mapCtor), JC("LinkedHashMap", "self(j:Map<K,V>)", mapCtor),
    JC("TreeMap", "self()", mapCtor), JC("TreeMap", "self(j:Comparator<K>)", mapCtor), JC("TreeMap", "self(j:Map<K,V>)", mapCtor),
    JC("HashSet", "self()", mapCtor), JC("HashSet", "self(int)", mapCtor), JC("HashSet", "self(j:Collection<T>)", mapCtor),
    JC("LinkedHashSet", "self()", mapCtor), JC("LinkedHashSet", "self(int)", mapCtor), JC("LinkedHashSet", "self(j:Collection<T>)", mapCtor),
    JC("TreeSet", "self()", mapCtor), JC("TreeSet", "self(j:Comparator<T>)", mapCtor), JC("TreeSet", "self(j:Collection<T>)", mapCtor),
    // Collection
    J_("Collection", "size", "int()", cSize), J_("Collection", "isEmpty", "bool()", cIsEmpty), J_("Collection", "contains", "bool(object)", cContains),
    J_("Collection", "add", "bool(T)", cAdd), J_("Collection", "remove", "bool(object)", cRemoveObj), J_("Collection", "addAll", "bool(j:Collection<T>)", cAddAll),
    J_("Collection", "removeAll", "bool(j:Collection<object>)", cRemoveAll), J_("Collection", "retainAll", "bool(j:Collection<object>)", cRetainAll),
    J_("Collection", "containsAll", "bool(j:Collection<object>)", cContainsAll), J_("Collection", "clear", "void()", cClear),
    J_("Collection", "iterator", "j:Iterator<T>()", itNew), J_("Collection", "forEach", "void(j:Consumer<T>)", cForEach),
    J_("Collection", "removeIf", "bool(j:Predicate<T>)", cRemoveIf), J_("Collection", "toArray", "array<object>()", cToArray),
    J_("Collection", "toArray", "arg0(object)", cToArray), J_("Collection", "stream", "void()", cStream), J_("Collection", "parallelStream", "void()", cStream),
    J_("Collection", "toString", "string()", cToString), J_("Collection", "equals", "bool(object)", cEquals), J_("Collection", "hashCode", "int()", cHashCode),
    // List
    J_("List", "get", "T(int)", lGet), J_("List", "set", "T(int,T)", lSet), J_("List", "add", "void(int,T)", lAddAt), J_("List", "remove", "T(int)", lRemoveAt),
    J_("List", "indexOf", "int(object)", lIndexOf), J_("List", "lastIndexOf", "int(object)", lLastIndexOf), J_("List", "subList", "self(int,int)", lSubList),
    J_("List", "sort", "void(j:Comparator<T>)", lSort), J_("List", "replaceAll", "void(j:UnaryOperator<T>)", lReplaceAll),
    J_("List", "addAll", "bool(int,j:Collection<T>)", cAddAll),
    J_("ArrayList", "ensureCapacity", "void(int)", lNoop), J_("ArrayList", "trimToSize", "void()", lNoop),
    JS("List", "of", "j:List<arg0>(object,...)", listOf), JS("List", "of", "j:List<object>()", listOf), JS("List", "copyOf", "j:List<E0>(j:Collection<object>)", listCopyOf),
    // Deque, Queue, Stack
    J_("Deque", "addFirst", "void(T)", dqAddFirst), J_("Deque", "addLast", "void(T)", dqAddLast), J_("Deque", "offerFirst", "bool(T)", dqAddFirst),
    J_("Deque", "offerLast", "bool(T)", dqAddLast), J_("Deque", "pollFirst", "T()", dqPollFirst), J_("Deque", "pollLast", "T()", dqPollLast),
    J_("Deque", "removeFirst", "T()", dqRemoveFirst), J_("Deque", "removeLast", "T()", dqRemoveLast), J_("Deque", "peekFirst", "T()", dqPeekFirst),
    J_("Deque", "peekLast", "T()", dqPeekLast), J_("Deque", "getFirst", "T()", dqGetFirst), J_("Deque", "getLast", "T()", dqGetLast),
    J_("Deque", "push", "void(T)", dqPush), J_("Deque", "pop", "T()", dqPop), J_("Deque", "peek", "T()", dqPeekTop),
    J_("Queue", "offer", "bool(T)", qOffer), J_("Queue", "poll", "T()", qPoll), J_("Queue", "peek", "T()", qPeek), J_("Queue", "element", "T()", qElement),
    J_("Queue", "remove", "T()", qRemove),
    J_("Stack", "push", "T(T)", dqPush), J_("Stack", "pop", "T()", dqPop), J_("Stack", "peek", "T()", dqPeekTop), J_("Stack", "empty", "bool()", stEmpty),
    J_("Stack", "search", "int(object)", stSearch), J_("Stack", "firstElement", "T()", stFirstElement), J_("Stack", "lastElement", "T()", stLastElement),
    J_("Stack", "add", "bool(T)", cAdd),
    // Iterator
    J_("Iterator", "hasNext", "bool()", itHasNext), J_("Iterator", "next", "T()", itNext), J_("Iterator", "remove", "void()", itRemove),
    J_("Iterator", "forEachRemaining", "void(j:Consumer<T>)", itForEachRemaining),
    // Map
    J_("Map", "put", "V(K,V)", mPut), J_("Map", "get", "V(object)", mGet), J_("Map", "getOrDefault", "V(object,V)", mGetOrDefault),
    J_("Map", "containsKey", "bool(object)", mContainsKey), J_("Map", "containsValue", "bool(object)", mContainsValue),
    J_("Map", "remove", "V(object)", mRemove), J_("Map", "remove", "bool(object,object)", mRemove), J_("Map", "size", "int()", cSize),
    J_("Map", "isEmpty", "bool()", cIsEmpty), J_("Map", "clear", "void()", cClear), J_("Map", "putAll", "void(j:Map<K,V>)", mPutAll),
    J_("Map", "putIfAbsent", "V(K,V)", mPutIfAbsent), J_("Map", "merge", "V(K,V,j:BiFunction<V,V,V>)", mMerge),
    J_("Map", "compute", "V(K,j:BiFunction<K,V,V>)", mCompute), J_("Map", "computeIfAbsent", "V(K,j:Function<K,V>)", mComputeIfAbsent),
    J_("Map", "computeIfPresent", "V(K,j:BiFunction<K,V,V>)", mComputeIfPresent), J_("Map", "replace", "V(K,V)", mReplace),
    J_("Map", "replaceAll", "void(j:BiFunction<K,V,V>)", mReplaceAll), J_("Map", "forEach", "void(j:BiConsumer<K,V>)", mForEach),
    J_("Map", "keySet", "j:Set<K>()", mKeySet), J_("Map", "values", "j:Collection<V>()", mValues), J_("Map", "entrySet", "j:Set<j:Map.Entry<K,V>>()", mEntrySet),
    J_("Map", "toString", "string()", cToString), J_("Map", "equals", "bool(object)", cEquals), J_("Map", "hashCode", "int()", cHashCode),
    JS("Map", "of", "j:Map<arg0,arg1>(object,...)", mapOf), JS("Map", "of", "j:Map<object,object>()", mapOf), JS("Map", "entry", "j:Map.Entry<arg0,arg1>(object,object)", mEntry),
    JS("Map", "ofEntries", "j:Map<object,object>(object,...)", mapOfEntries), JS("Map", "copyOf", "self(j:Map<object,object>)", mapCopyOf),
    // TreeMap e TreeSet
    J_("TreeMap", "firstKey", "K()", (tmEnd<true, 0>)), J_("TreeMap", "lastKey", "K()", (tmEnd<false, 0>)),
    J_("TreeMap", "firstEntry", "j:Map.Entry<K,V>()", (tmEnd<true, 1>)), J_("TreeMap", "lastEntry", "j:Map.Entry<K,V>()", (tmEnd<false, 1>)),
    J_("TreeMap", "pollFirstEntry", "j:Map.Entry<K,V>()", (tmEnd<true, 2>)), J_("TreeMap", "pollLastEntry", "j:Map.Entry<K,V>()", (tmEnd<false, 2>)),
    J_("TreeMap", "floorKey", "K(K)", (tmBound<0, 0>)), J_("TreeMap", "ceilingKey", "K(K)", (tmBound<1, 0>)),
    J_("TreeMap", "lowerKey", "K(K)", (tmBound<2, 0>)), J_("TreeMap", "higherKey", "K(K)", (tmBound<3, 0>)),
    J_("TreeMap", "floorEntry", "j:Map.Entry<K,V>(K)", (tmBound<0, 1>)), J_("TreeMap", "ceilingEntry", "j:Map.Entry<K,V>(K)", (tmBound<1, 1>)),
    J_("TreeMap", "lowerEntry", "j:Map.Entry<K,V>(K)", (tmBound<2, 1>)), J_("TreeMap", "higherEntry", "j:Map.Entry<K,V>(K)", (tmBound<3, 1>)),
    J_("TreeMap", "headMap", "self(K)", tmHead), J_("TreeMap", "headMap", "self(K,bool)", tmHead), J_("TreeMap", "tailMap", "self(K)", tmTail),
    J_("TreeMap", "tailMap", "self(K,bool)", tmTail), J_("TreeMap", "subMap", "self(K,K)", tmSub), J_("TreeMap", "subMap", "self(K,bool,K,bool)", tmSub),
    J_("TreeMap", "descendingMap", "self()", tmDescending), J_("TreeMap", "descendingKeySet", "j:Set<K>()", mKeySet),
    J_("TreeMap", "navigableKeySet", "j:Set<K>()", mKeySet), J_("TreeMap", "comparator", "j:Comparator<K>()", tmComparator),
    J_("TreeSet", "first", "T()", (tmEnd<true, 0>)), J_("TreeSet", "last", "T()", (tmEnd<false, 0>)),
    J_("TreeSet", "pollFirst", "T()", tsPollFirst), J_("TreeSet", "pollLast", "T()", tsPollLast),
    J_("TreeSet", "floor", "T(T)", (tmBound<0, 0>)), J_("TreeSet", "ceiling", "T(T)", (tmBound<1, 0>)),
    J_("TreeSet", "lower", "T(T)", (tmBound<2, 0>)), J_("TreeSet", "higher", "T(T)", (tmBound<3, 0>)),
    J_("TreeSet", "headSet", "self(T)", tmHead), J_("TreeSet", "headSet", "self(T,bool)", tmHead), J_("TreeSet", "tailSet", "self(T)", tmTail),
    J_("TreeSet", "tailSet", "self(T,bool)", tmTail), J_("TreeSet", "subSet", "self(T,T)", tmSub), J_("TreeSet", "subSet", "self(T,bool,T,bool)", tmSub),
    J_("TreeSet", "descendingSet", "self()", tmDescending), J_("TreeSet", "comparator", "j:Comparator<T>()", tmComparator),
    JS("Set", "of", "j:Set<arg0>(object,...)", setOf), JS("Set", "of", "j:Set<object>()", setOf), JS("Set", "copyOf", "j:Set<E0>(j:Collection<object>)", setCopyOf),
    // Map.Entry
    J_("Map.Entry", "getKey", "K()", enKey), J_("Map.Entry", "getValue", "V()", enValue), J_("Map.Entry", "setValue", "V(V)", enSetValue),
    J_("Map.Entry", "toString", "string()", cToString), J_("Map.Entry", "equals", "bool(object)", cEquals), J_("Map.Entry", "hashCode", "int()", cHashCode),
    JS("Map.Entry", "comparingByKey", "j:Comparator<H0>()", fnEntryKey), JS("Map.Entry", "comparingByValue", "j:Comparator<H0>()", fnEntryValue),
    JS("Map.Entry", "comparingByKey", "j:Comparator<H0>(j:Comparator<object>)", fnEntryKey),
    JS("Map.Entry", "comparingByValue", "j:Comparator<H0>(j:Comparator<object>)", fnEntryValue),
    // Collections
    JS("Collections", "sort", "void(j:List<object>)", colSort), JS("Collections", "sort", "void(j:List<object>,j:Comparator<E0>)", colSort),
    JS("Collections", "reverse", "void(j:List<object>)", colReverse), JS("Collections", "shuffle", "void(j:List<object>)", colShuffle),
    JS("Collections", "shuffle", "void(j:List<object>,j:Random)", colShuffle),
    JS("Collections", "max", "E0(j:Collection<object>)", colMax<true>), JS("Collections", "max", "E0(j:Collection<object>,j:Comparator<E0>)", colMax<true>),
    JS("Collections", "min", "E0(j:Collection<object>)", colMax<false>), JS("Collections", "min", "E0(j:Collection<object>,j:Comparator<E0>)", colMax<false>),
    JS("Collections", "frequency", "int(j:Collection<object>,object)", colFrequency), JS("Collections", "swap", "void(j:List<object>,int,int)", colSwap),
    JS("Collections", "fill", "void(j:List<object>,object)", colFill), JS("Collections", "nCopies", "j:List<arg1>(int,object)", colNCopies),
    JS("Collections", "addAll", "bool(j:Collection<object>,object,...)", colAddAll),
    JS("Collections", "emptyList", "j:List<object>()", colEmpty), JS("Collections", "emptySet", "j:Set<object>()", colEmpty),
    JS("Collections", "emptyMap", "j:Map<object,object>()", colEmpty), JS("Collections", "singletonList", "j:List<arg0>(object)", colSingleton),
    JS("Collections", "singleton", "j:Set<arg0>(object)", colSingleton), JS("Collections", "singletonMap", "j:Map<arg0,arg1>(object,object)", colSingleton),
    JS("Collections", "unmodifiableList", "arg0(j:List<object>)", colUnmodifiable), JS("Collections", "unmodifiableSet", "arg0(j:Set<object>)", colUnmodifiable),
    JS("Collections", "unmodifiableMap", "arg0(j:Map<object,object>)", colUnmodifiable), JS("Collections", "unmodifiableCollection", "arg0(j:Collection<object>)", colUnmodifiable),
    JS("Collections", "synchronizedList", "arg0(j:List<object>)", colIdentity), JS("Collections", "synchronizedMap", "arg0(j:Map<object,object>)", colIdentity),
    JS("Collections", "reverseOrder", "j:Comparator<H0>()", colReverseOrder), JS("Collections", "reverseOrder", "arg0(j:Comparator<H0>)", colReverseOrder),
    JS("Collections", "binarySearch", "int(j:List<object>,object)", colBinarySearch), JS("Collections", "binarySearch", "int(j:List<object>,object,j:Comparator<E0>)", colBinarySearch),
    JS("Collections", "disjoint", "bool(j:Collection<object>,j:Collection<object>)", colDisjoint), JS("Collections", "rotate", "void(j:List<object>,int)", colRotate),
    // Arrays
    JS("Arrays", "toString", "string(object)", arToString), JS("Arrays", "deepToString", "string(object)", arDeepToString),
    JS("Arrays", "sort", "void(object)", arSort), JS("Arrays", "sort", "void(object,int,int)", arSort), JS("Arrays", "sort", "void(object,j:Comparator<E0>)", arSort),
    JS("Arrays", "sort", "void(object,int,int,j:Comparator<E0>)", arSort), JS("Arrays", "parallelSort", "void(object)", arSort),
    JS("Arrays", "fill", "void(object,any)", arFill), JS("Arrays", "fill", "void(object,int,int,any)", arFill),
    JS("Arrays", "copyOf", "arg0(object,int)", arCopyOf), JS("Arrays", "copyOfRange", "arg0(object,int,int)", arCopyOfRange),
    JS("Arrays", "equals", "bool(object,object)", arEquals), JS("Arrays", "deepEquals", "bool(object,object)", arDeepEquals),
    JS("Arrays", "asList", "j:List<arg0>(object,...)", arAsList), JS("Arrays", "asList", "j:List<object>()", arAsList), JS("Arrays", "binarySearch", "int(object,any)", arBinarySearch),
    JS("Arrays", "binarySearch", "int(object,any,j:Comparator<E0>)", arBinarySearch), JS("Arrays", "binarySearch", "int(object,int,int,any)", arBinarySearch),
    JS("Arrays", "hashCode", "int(object)", arHashCode), JS("Arrays", "stream", "void(object)", cStream), JS("Arrays", "setAll", "void(object,j:IntFunction<E0>)", arSetAll),
    {L::Java, "", "array", "clone", "self()", arrClone, 0},
    // Optional
    JS("Optional", "of", "j:Optional<arg0>(object)", opOf), JS("Optional", "ofNullable", "j:Optional<arg0>(object)", opOfNullable),
    JS("Optional", "empty", "j:Optional<object>()", opEmpty),
    J_("Optional", "isPresent", "bool()", opIsPresent), J_("Optional", "isEmpty", "bool()", opIsEmpty), J_("Optional", "get", "T()", opGet),
    J_("Optional", "orElse", "T(T)", opOrElse), J_("Optional", "orElseGet", "T(j:Supplier<T>)", opOrElseGet), J_("Optional", "orElseThrow", "T()", opOrElseThrow),
    J_("Optional", "orElseThrow", "T(func)", opOrElseThrow), J_("Optional", "ifPresent", "void(j:Consumer<T>)", opIfPresent),
    J_("Optional", "ifPresentOrElse", "void(j:Consumer<T>,j:Runnable)", opIfPresentOrElse), J_("Optional", "map", "j:Optional<object>(j:Function<T,object>)", opMap),
    J_("Optional", "filter", "self(j:Predicate<T>)", opFilter), J_("Optional", "toString", "string()", cToString),
    J_("Optional", "equals", "bool(object)", cEquals), J_("Optional", "hashCode", "int()", cHashCode),
    // StringJoiner
    JC("StringJoiner", "self(object)", sjNew), JC("StringJoiner", "self(object,object,object)", sjNew),
    J_("StringJoiner", "add", "self(object)", sjAdd), J_("StringJoiner", "setEmptyValue", "self(object)", sjSetEmpty),
    J_("StringJoiner", "toString", "string()", sjToString), J_("StringJoiner", "length", "int()", sjLength),
    // Comparator, Function, Predicate, Consumer (metodi e combinatori)
    JS("Comparator", "comparing", "j:Comparator<H0>(j:Function<H0,object>)", fnComparing), JS("Comparator", "comparing", "j:Comparator<H0>(j:Function<H0,object>,j:Comparator<object>)", fnComparing),
    JS("Comparator", "comparingInt", "j:Comparator<H0>(j:ToIntFunction<H0>)", fnComparing), JS("Comparator", "comparingDouble", "j:Comparator<H0>(j:ToDoubleFunction<H0>)", fnComparing),
    JS("Comparator", "comparingLong", "j:Comparator<H0>(j:ToLongFunction<H0>)", fnComparing), JS("Comparator", "naturalOrder", "j:Comparator<H0>()", fnNatural),
    JS("Comparator", "reverseOrder", "j:Comparator<H0>()", fnReverseOrderStatic),
    {L::Java, "java.lang", "string", "CASE_INSENSITIVE_ORDER", "j:Comparator<string>()", fnCaseInsensitive, static_cast<std::uint8_t>(NF::Static | NF::Property)},
    {L::Java, "", "#jcast", "#native", "any(any,int)", jCastNative, NF::Static}, JS("Comparator", "nullsFirst", "j:Comparator<H0>(j:Comparator<H0>)", fnNullsFirst),
    JS("Comparator", "nullsLast", "j:Comparator<H0>(j:Comparator<H0>)", fnNullsLast),
    JS("Function", "identity", "j:Function<object,object>()", fnIdentity), JS("UnaryOperator", "identity", "j:UnaryOperator<object>()", fnIdentity),
    JS("Predicate", "not", "j:Predicate<H0>(j:Predicate<H0>)", fnNegate), JS("Predicate", "isEqual", "j:Predicate<object>(object)", fnIsEqual),
    J_("funzione", "reversed", "self()", fnReversed), J_("funzione", "thenComparing", "self(j:Comparator<T>)", fnThenComparing), J_("funzione", "thenComparing", "self(j:Function<T,object>)", fnThenComparingKey),
    J_("funzione", "thenComparing", "self(j:Function<T,object>,j:Comparator<object>)", fnThenComparing), J_("funzione", "thenComparingInt", "self(j:ToIntFunction<T>)", fnThenComparingKey),
    J_("funzione", "thenComparingDouble", "self(j:ToDoubleFunction<T>)", fnThenComparingKey), J_("funzione", "thenComparingLong", "self(j:ToLongFunction<T>)", fnThenComparingKey),
    J_("funzione", "andThen", "self(func)", fnAndThen), J_("funzione", "compose", "self(func)", fnCompose),
    J_("funzione", "negate", "self()", fnNegate), J_("funzione", "and", "self(self)", fnAnd), J_("funzione", "or", "self(self)", fnOr),
    J_("funzione", "#bindSam", "any(object,string)", fnBindSam), J_("funzione", "#invoke", "any(any,...)", fnInvoke),
    // Random
    JC("Random", "self()", rnNew), JC("Random", "self(long)", rnNew), J_("Random", "setSeed", "void(long)", rnSetSeed),
    J_("Random", "nextInt", "int()", rnNextInt), J_("Random", "nextInt", "int(int)", rnNextInt), J_("Random", "nextInt", "int(int,int)", rnNextInt),
    J_("Random", "nextLong", "long()", rnNextLong), J_("Random", "nextDouble", "double()", rnNextDouble), J_("Random", "nextFloat", "float()", rnNextFloat),
    J_("Random", "nextBoolean", "bool()", rnNextBoolean), J_("Random", "nextGaussian", "double()", rnNextGaussian), J_("Random", "nextBytes", "void(array<schar>)", rnNextBytes), J_("Random", "ints", "void()", rnInts),
    // Scanner
    JC("Scanner", "self(object)", scNew),
    J_("Scanner", "next", "string()", scNext), J_("Scanner", "nextInt", "int()", scNextInt<VK::I32>), J_("Scanner", "nextLong", "long()", scNextInt<VK::I64>),
    J_("Scanner", "nextShort", "short()", scNextInt<VK::I16>), J_("Scanner", "nextByte", "schar()", scNextInt<VK::I8>),
    J_("Scanner", "nextDouble", "double()", scNextDouble<false>), J_("Scanner", "nextFloat", "float()", scNextDouble<true>),
    J_("Scanner", "nextBoolean", "bool()", scNextBoolean), J_("Scanner", "nextLine", "string()", scNextLine),
    J_("Scanner", "hasNext", "bool()", scHasNext), J_("Scanner", "hasNextInt", "bool()", scHasNextInt<VK::I32>),
    J_("Scanner", "hasNextLong", "bool()", scHasNextInt<VK::I64>), J_("Scanner", "hasNextDouble", "bool()", scHasNextDouble),
    J_("Scanner", "hasNextBoolean", "bool()", scHasNextBoolean), J_("Scanner", "hasNextLine", "bool()", scHasNextLine),
    J_("Scanner", "close", "void()", scClose), J_("Scanner", "useDelimiter", "self(string)", scUseDelimiter),
    // java.io e java.nio.file
    {L::Java, "java.io", "File", "#ctor", "self(string)", fileNew, Ct | St}, {L::Java, "java.io", "File", "#ctor", "self(object,string)", fileNew, Ct | St},
    {L::Java, "java.io", "File", "exists", "bool()", fExists, 0}, {L::Java, "java.io", "File", "isFile", "bool()", fIsFile, 0},
    {L::Java, "java.io", "File", "isDirectory", "bool()", fIsDir, 0}, {L::Java, "java.io", "File", "length", "long()", fLength, 0},
    {L::Java, "java.io", "File", "delete", "bool()", fDelete, 0}, {L::Java, "java.io", "File", "getName", "string()", fGetName, 0},
    {L::Java, "java.io", "File", "getPath", "string()", fGetPath, 0}, {L::Java, "java.io", "File", "toString", "string()", fGetPath, 0},
    {L::Java, "java.io", "File", "createNewFile", "bool()", fCreateNew, 0}, {L::Java, "java.io", "File", "mkdir", "bool()", fMkdir, 0},
    {L::Java, "java.io", "File", "mkdirs", "bool()", fMkdir, 0}, {L::Java, "java.io", "File", "list", "array<string>()", fList, 0},
    {L::Java, "java.io", "Reader", "#ctor", "self(object)", readerNew, Ct | St}, {L::Java, "java.io", "Reader", "#ctor", "self(object,int)", readerNew, Ct | St},
    {L::Java, "java.io", "Reader", "readLine", "string()", rdReadLine, 0}, {L::Java, "java.io", "Reader", "read", "int()", rdRead, 0},
    {L::Java, "java.io", "Reader", "ready", "bool()", rdReady, 0}, {L::Java, "java.io", "Reader", "close", "void()", rdClose, 0},
    {L::Java, "java.io", "Reader", "lines", "void()", filesLines, 0},
    {L::Java, "java.io", "Writer", "#ctor", "self(object)", writerNew, Ct | St}, {L::Java, "java.io", "Writer", "#ctor", "self(object,bool)", writerNew, Ct | St},
    {L::Java, "java.io", "Writer", "write", "void(object)", wrWrite, 0}, {L::Java, "java.io", "Writer", "write", "void(int)", wrWrite, 0},
    {L::Java, "java.io", "Writer", "write", "void(string,int,int)", wrWrite, 0}, {L::Java, "java.io", "Writer", "append", "self(object)", wrWrite, 0},
    {L::Java, "java.io", "Writer", "newLine", "void()", wrNewLine, 0}, {L::Java, "java.io", "Writer", "flush", "void()", wrFlush, 0},
    {L::Java, "java.io", "Writer", "close", "void()", rdClose, 0},
    {L::Java, "java.nio.file", "Path", "of", "j:Path(string,...)", pathOfNew, St}, {L::Java, "java.nio.file", "Paths", "get", "j:Path(string,...)", pathOfNew, St},
    {L::Java, "java.nio.file", "Path", "toString", "string()", pathToString, 0}, {L::Java, "java.nio.file", "Path", "getFileName", "j:Path()", fGetName, 0},
    {L::Java, "java.nio.file", "Files", "readAllLines", "j:List<string>(object)", filesReadAllLines, St},
    {L::Java, "java.nio.file", "Files", "readString", "string(object)", filesReadString, St},
    {L::Java, "java.nio.file", "Files", "writeString", "j:Path(object,object)", filesWriteString, St},
    {L::Java, "java.nio.file", "Files", "write", "j:Path(object,j:Collection<object>)", filesWrite, St},
    {L::Java, "java.nio.file", "Files", "exists", "bool(object)", filesExists, St},
    {L::Java, "java.nio.file", "Files", "delete", "void(object)", filesDelete, St},
    {L::Java, "java.nio.file", "Files", "lines", "void(object)", filesLines, St},
};
#undef J_
#undef JS
#undef JC
} // namespace

// ---------------------------------------------------------------- servizi per program_lib_java.cpp
Value javaEntryKey(Vm& vm, NativeObj* e) { (void)vm; return e->slots.empty() ? Value::null() : e->slots[0]; }
Value javaEntryValue(Vm& vm, NativeObj* e) {
    if (e->slots.size() >= 3 && !e->slots[2].isNull() && !e->state.empty()) {
        MapObj* m = jmap(vm, e->slots[2]);
        const std::uint32_t cell = static_cast<std::uint32_t>(e->state[0]);
        if (cell < m->used.size() && m->used[cell]) return m->vals[cell];
    }
    return e->slots.size() > 1 ? e->slots[1] : Value::null();
}
std::string javaViewToString(Vm& vm, NativeObj* v) {
    std::string s = "[";
    bool first = true;
    for (const Value& e : elements(vm, Value::ref(v))) { if (!first) s += ", "; first = false; s += toStr(vm, e); }
    return s + "]";
}
std::string javaJoinerText(Vm& vm, NativeObj* j) {
    if (j->slots.size() < 5) return {};
    if (j->slots[4].isNull() && !j->slots[3].isNull()) return vm.utf8(j->slots[3]);
    return vm.utf8(j->slots[1]) + (j->slots[4].isNull() ? std::string() : vm.utf8(j->slots[4])) + vm.utf8(j->slots[2]);
}
std::vector<Value> javaElements(Vm& vm, const Value& iterable) { return elements(vm, iterable); }

const NativeEntry* libJavaEntries(std::size_t& n) {
    static const std::vector<NativeEntry> all = [] {
        std::vector<NativeEntry> v;
        std::size_t k = 0;
        const NativeEntry* e = libJavaLangEntries(k);
        v.insert(v.end(), e, e + k);
        v.insert(v.end(), std::begin(kUtil), std::end(kUtil));
        return v;
    }();
    n = all.size();
    return all.data();
}

} // namespace fx::prog
