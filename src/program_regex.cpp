// Motore delle espressioni regolari per i metodi di String di Java (v1.21.0).
// Sorgente -> albero -> istruzioni (Char, Any, Class, Split, Jmp, Save...)
// eseguite con una pila di ritorno indietro esplicita (nessuna ricorsione per
// carattere) e un limite di passi; i cicli che non avanzano si fermano
// (Mark/IfProgress). Messaggi di PatternSyntaxException come il JDK.
#include "program_regex.hpp"
#include "program_lib_java.hpp"
#include <algorithm>
#include <memory>

namespace fx::prog::rx {

namespace {
enum class Op : std::uint8_t { Char, Any, Class, Split, Jmp, Save, Bol, Eol, WordB, NWordB, BackRef, Look, Mark, IfProgress, Match };
struct Ins { Op op; int a{0}; int b{0}; bool neg{false}; };
struct CharClass {
    std::vector<std::pair<char16_t, char16_t>> ranges;
    bool negate{false};
    bool has(char16_t c) const {
        bool in = false;
        for (const auto& r : ranges) if (c >= r.first && c <= r.second) { in = true; break; }
        return in != negate;
    }
};
bool lineTerm(char16_t c) { return c == '\n' || c == '\r' || c == 0x85 || c == 0x2028 || c == 0x2029; }
bool wordChar(char16_t c) { return jv::isLetter(c) || jv::isDigit(c) || c == '_'; }

enum class NK2 : std::uint8_t { Char, Any, Class, Concat, Alt, Group, Repeat, Bol, Eol, WordB, NWordB, BackRef, Look, Empty };
struct RNode {
    NK2 k{NK2::Empty};
    char16_t ch{0};
    int cls{0};
    int group{-1};
    int min{0}, max{-1};
    bool lazy{false}, neg{false};
    std::vector<std::unique_ptr<RNode>> kids;
};
} // namespace

struct Program {
    std::vector<Ins> code;
    std::vector<CharClass> classes;
    int groups{0};
    int registers{0};
};

namespace {
class PatternCompiler {             // analisi del modello (non un parser di espressioni: quello e' uno solo)
public:
    PatternCompiler(Vm& vm, const std::u16string& p, Program& out) : vm_(vm), p_(p), out_(out) {}
    std::unique_ptr<RNode> parse() {
        auto n = alt();
        if (i_ < p_.size()) {
            if (p_[i_] == ')') fail("Unmatched closing ')'", i_ > 0 ? i_ - 1 : 0);
            fail("Unexpected character", i_);
        }
        return n;
    }
    [[noreturn]] void fail(const std::string& what, std::size_t at) {
        std::string pat = utf16To8(p_);
        vm_.raise("PatternSyntaxException", what + " near index " + std::to_string(at) + "\n" + pat + "\n" + std::string(at, ' ') + "^");
    }
private:
    bool more() const { return i_ < p_.size(); }
    char16_t peek() const { return p_[i_]; }
    std::unique_ptr<RNode> alt() {
        if (++depth_ > 200 || vm_.stackLow()) fail("Pattern too complex", i_);
        auto first = concat();
        if (!more() || peek() != '|') { --depth_; return first; }
        auto n = std::make_unique<RNode>();
        n->k = NK2::Alt;
        n->kids.push_back(std::move(first));
        while (more() && peek() == '|') { ++i_; n->kids.push_back(concat()); }
        --depth_;
        return n;
    }
    std::unique_ptr<RNode> concat() {
        auto n = std::make_unique<RNode>();
        n->k = NK2::Concat;
        while (more() && peek() != '|' && peek() != ')') n->kids.push_back(repeat());
        return n;
    }
    std::unique_ptr<RNode> repeat() {
        const std::size_t at = i_;
        auto a = atom();
        while (more()) {
            const char16_t c = peek();
            int mn = -1, mx = -1;
            if (c == '*') { mn = 0; mx = -1; ++i_; }
            else if (c == '+') { mn = 1; mx = -1; ++i_; }
            else if (c == '?') { mn = 0; mx = 1; ++i_; }
            else if (c == '{') {
                std::size_t j = i_ + 1;
                auto num = [&](int& v) { if (j >= p_.size() || p_[j] < '0' || p_[j] > '9') return false; v = 0; while (j < p_.size() && p_[j] >= '0' && p_[j] <= '9') { v = v * 10 + (p_[j] - '0'); if (v > 100000) fail("Illegal repetition range", i_); ++j; } return true; };
                if (!num(mn)) fail("Illegal repetition", i_);
                if (j < p_.size() && p_[j] == ',') { ++j; if (!num(mx)) mx = -1; } else mx = mn;
                if (j >= p_.size() || p_[j] != '}') fail("Unclosed counted closure", j);
                if (mx >= 0 && mx < mn) fail("Illegal repetition range", i_);
                i_ = j + 1;
            } else break;
            if (a->k == NK2::Bol || a->k == NK2::Eol || a->k == NK2::WordB || a->k == NK2::NWordB || a->k == NK2::Empty) {
                if (a->k == NK2::Empty) fail("Dangling meta character '" + utf16To8(std::u16string(1, c)) + "'", at);
            }
            auto r = std::make_unique<RNode>();
            r->k = NK2::Repeat;
            r->min = mn;
            r->max = mx;
            if (more() && peek() == '?') { r->lazy = true; ++i_; }
            else if (more() && peek() == '+') fail("quantificatori possessivi (*+, ++) non supportati", i_);
            r->kids.push_back(std::move(a));
            a = std::move(r);
        }
        return a;
    }
    int newClass(CharClass c) { out_.classes.push_back(std::move(c)); return static_cast<int>(out_.classes.size() - 1); }
    static void addPredef(CharClass& c, char16_t e) {
        switch (e) {
        case 'd': c.ranges.push_back({'0', '9'}); break;
        case 'w': c.ranges.push_back({'a', 'z'}); c.ranges.push_back({'A', 'Z'}); c.ranges.push_back({'0', '9'}); c.ranges.push_back({'_', '_'}); break;
        case 's': c.ranges.push_back({' ', ' '}); c.ranges.push_back({'\t', '\r'}); break;
        default: break;
        }
    }
    static CharClass negated(CharClass c) { c.negate = !c.negate; return c; }
    // escape dopo '\': un carattere (out) o una classe predefinita (cls >= 0) o un'ancora
    bool escape(char16_t& out, int& cls, NK2& anchor, int& backref, bool inClass) {
        if (!more()) fail("Unexpected internal error", i_);
        const std::size_t at = i_ - 1;
        const char16_t e = p_[i_++];
        cls = -1;
        anchor = NK2::Empty;
        backref = -1;
        switch (e) {
        case 'd': case 'w': case 's': { CharClass c; addPredef(c, e); cls = newClass(c); return true; }
        case 'D': case 'W': case 'S': { CharClass c; addPredef(c, static_cast<char16_t>(e + 32)); cls = newClass(negated(c)); return true; }
        case 't': out = '\t'; return true;
        case 'n': out = '\n'; return true;
        case 'r': out = '\r'; return true;
        case 'f': out = '\f'; return true;
        case 'a': out = 0x07; return true;
        case 'e': out = 0x1B; return true;
        case '0': {
            int v = 0, k = 0;
            while (k < 3 && more() && peek() >= '0' && peek() <= '7') { v = v * 8 + (p_[i_++] - '0'); ++k; }
            if (k == 0) fail("Illegal octal escape sequence", i_);
            out = static_cast<char16_t>(v);
            return true;
        }
        case 'x': case 'u': {
            const int want = e == 'x' ? 2 : 4;
            int v = 0;
            for (int k = 0; k < want; ++k) {
                if (!more()) fail(e == 'x' ? "Illegal hexadecimal escape sequence" : "Illegal Unicode escape sequence", i_);
                const char16_t h = p_[i_++];
                int d = (h >= '0' && h <= '9') ? h - '0' : (h >= 'a' && h <= 'f') ? h - 'a' + 10 : (h >= 'A' && h <= 'F') ? h - 'A' + 10 : -1;
                if (d < 0) fail(e == 'x' ? "Illegal hexadecimal escape sequence" : "Illegal Unicode escape sequence", i_ - 1);
                v = v * 16 + d;
            }
            out = static_cast<char16_t>(v);
            return true;
        }
        case 'b': if (inClass) fail("Illegal/unsupported escape sequence", at + 1); anchor = NK2::WordB; return true;
        case 'B': if (inClass) fail("Illegal/unsupported escape sequence", at + 1); anchor = NK2::NWordB; return true;
        default: break;
        }
        if (e >= '1' && e <= '9' && !inClass) { backref = e - '0'; return true; }
        if ((e >= 'a' && e <= 'z') || (e >= 'A' && e <= 'Z')) fail("Illegal/unsupported escape sequence", at + 1);
        out = e;                                          // metacarattere quotato
        return true;
    }
    std::unique_ptr<RNode> atom() {
        auto n = std::make_unique<RNode>();
        const char16_t c = peek();
        const std::size_t at = i_;
        if (c == '(') {
            ++i_;
            if (more() && peek() == '?') {
                ++i_;
                if (!more()) fail("Unknown inline modifier", i_);
                const char16_t k = p_[i_++];
                if (k == ':') { n = alt(); }
                else if (k == '=' || k == '!') {
                    n->k = NK2::Look;
                    n->neg = k == '!';
                    n->kids.push_back(alt());
                } else fail("Unknown inline modifier", i_ - 1);
            } else {
                n->k = NK2::Group;
                n->group = ++out_.groups;
                n->kids.push_back(alt());
            }
            if (!more() || peek() != ')') fail("Unclosed group", p_.size());
            ++i_;
            return n;
        }
        if (c == '[') { ++i_; n->k = NK2::Class; n->cls = newClass(charClass()); return n; }
        if (c == '.') { ++i_; n->k = NK2::Any; return n; }
        if (c == '^') { ++i_; n->k = NK2::Bol; return n; }
        if (c == '$') { ++i_; n->k = NK2::Eol; return n; }
        if (c == '*' || c == '+' || c == '?') fail("Dangling meta character '" + utf16To8(std::u16string(1, c)) + "'", at);
        if (c == '{') fail("Illegal repetition", at);
        if (c == '\\') {
            ++i_;
            if (more() && peek() == 'Q') {
                // \Q...\E: testo letterale
                ++i_;
                n->k = NK2::Concat;
                while (more() && !(peek() == '\\' && i_ + 1 < p_.size() && p_[i_ + 1] == 'E')) {
                    auto ch = std::make_unique<RNode>();
                    ch->k = NK2::Char;
                    ch->ch = p_[i_++];
                    n->kids.push_back(std::move(ch));
                }
                if (more()) i_ += 2;
                return n;
            }
            char16_t ch = 0;
            int cls = -1, br = -1;
            NK2 anchor = NK2::Empty;
            escape(ch, cls, anchor, br, false);
            if (cls >= 0) { n->k = NK2::Class; n->cls = cls; }
            else if (anchor != NK2::Empty) n->k = anchor;
            else if (br >= 0) { n->k = NK2::BackRef; n->group = br; }
            else { n->k = NK2::Char; n->ch = ch; }
            return n;
        }
        ++i_;
        n->k = NK2::Char;
        n->ch = c;
        return n;
    }
    CharClass charClass() {
        CharClass c;
        const std::size_t open = i_ - 1;
        if (more() && peek() == '^') { c.negate = true; ++i_; }
        bool first = true;
        while (true) {
            if (!more()) fail("Unclosed character class", p_.size() - 1);
            char16_t x = peek();
            if (x == ']' && !first) { ++i_; break; }
            if (x == '[') fail("classi annidate [..[..]] non supportate", i_);
            if (x == '&' && i_ + 1 < p_.size() && p_[i_ + 1] == '&') fail("intersezioni && nelle classi non supportate", i_);
            first = false;
            char16_t lo = 0;
            if (x == '\\') {
                ++i_;
                int cls = -1, br = -1;
                NK2 anchor = NK2::Empty;
                escape(lo, cls, anchor, br, true);
                if (cls >= 0) {
                    const CharClass& k = out_.classes[static_cast<std::size_t>(cls)];
                    if (k.negate) {
                        // [\D] = complemento: intervalli fuori da quelli della classe
                        std::vector<std::pair<char16_t, char16_t>> r = k.ranges;
                        std::sort(r.begin(), r.end());
                        char16_t from = 0;
                        for (const auto& q : r) { if (q.first > from) c.ranges.push_back({from, static_cast<char16_t>(q.first - 1)}); from = static_cast<char16_t>(q.second + 1); if (q.second == 0xFFFF) { from = 0xFFFF; break; } }
                        if (from < 0xFFFF) c.ranges.push_back({from, 0xFFFF});
                    } else for (const auto& q : k.ranges) c.ranges.push_back(q);
                    continue;
                }
            } else {
                lo = x;
                ++i_;
            }
            if (more() && peek() == '-' && i_ + 1 < p_.size() && p_[i_ + 1] != ']') {
                ++i_;
                char16_t hi = peek();
                if (hi == '\\') { ++i_; int cls = -1, br = -1; NK2 anchor = NK2::Empty; escape(hi, cls, anchor, br, true); if (cls >= 0) fail("Illegal character range", i_); }
                else ++i_;
                if (hi < lo) fail("Illegal character range", i_ - 1);
                c.ranges.push_back({lo, hi});
            } else {
                c.ranges.push_back({lo, lo});
            }
        }
        (void)open;
        return c;
    }
    Vm& vm_;
    const std::u16string& p_;
    Program& out_;
    std::size_t i_{0};
    int depth_{0};
};

class Emitter {
public:
    explicit Emitter(Vm& vm, Program& p) : vm_(vm), p_(p) {}
    void emit(const RNode* n) {
        vm_.guardStack();
        if (p_.code.size() > 40000) vm_.raise("PatternSyntaxException", "espressione regolare troppo grande");
        switch (n->k) {
        case NK2::Empty: break;
        case NK2::Char: add({Op::Char, n->ch}); break;
        case NK2::Any: add({Op::Any}); break;
        case NK2::Class: add({Op::Class, n->cls}); break;
        case NK2::Bol: add({Op::Bol}); break;
        case NK2::Eol: add({Op::Eol}); break;
        case NK2::WordB: add({Op::WordB}); break;
        case NK2::NWordB: add({Op::NWordB}); break;
        case NK2::BackRef: add({Op::BackRef, n->group}); break;
        case NK2::Concat: for (const auto& k : n->kids) emit(k.get()); break;
        case NK2::Group:
            add({Op::Save, 2 * n->group});
            emit(n->kids[0].get());
            add({Op::Save, 2 * n->group + 1});
            break;
        case NK2::Alt: {
            std::vector<int> ends;
            for (std::size_t i = 0; i < n->kids.size(); ++i) {
                if (i + 1 < n->kids.size()) {
                    const int split = add({Op::Split});
                    p_.code[static_cast<std::size_t>(split)].a = here();
                    emit(n->kids[i].get());
                    ends.push_back(add({Op::Jmp}));
                    p_.code[static_cast<std::size_t>(split)].b = here();
                } else emit(n->kids[i].get());
            }
            for (int e : ends) p_.code[static_cast<std::size_t>(e)].a = here();
            break;
        }
        case NK2::Look: {
            const int look = add({Op::Look});
            p_.code[static_cast<std::size_t>(look)].neg = n->neg;
            p_.code[static_cast<std::size_t>(look)].a = here();
            emit(n->kids[0].get());
            add({Op::Match});
            p_.code[static_cast<std::size_t>(look)].b = here();
            break;
        }
        case NK2::Repeat: {
            const RNode* x = n->kids[0].get();
            for (int i = 0; i < n->min; ++i) emit(x);
            if (n->max < 0) star(x, n->lazy);
            else for (int i = n->min; i < n->max; ++i) quest(x, n->lazy);
            break;
        }
        }
    }
private:
    int add(Ins i) { p_.code.push_back(i); return static_cast<int>(p_.code.size() - 1); }
    int here() const { return static_cast<int>(p_.code.size()); }
    void star(const RNode* x, bool lazy) {
        const int loop = add({Op::Split});
        const int body = here();
        const int reg = p_.registers++;
        add({Op::Mark, reg});
        emit(x);
        add({Op::IfProgress, reg, loop});
        const int exit = here();
        p_.code[static_cast<std::size_t>(loop)].a = lazy ? exit : body;
        p_.code[static_cast<std::size_t>(loop)].b = lazy ? body : exit;
    }
    void quest(const RNode* x, bool lazy) {
        const int split = add({Op::Split});
        const int body = here();
        emit(x);
        const int exit = here();
        p_.code[static_cast<std::size_t>(split)].a = lazy ? exit : body;
        p_.code[static_cast<std::size_t>(split)].b = lazy ? body : exit;
    }
    Vm& vm_;
    Program& p_;
};

struct Bt { int pc; int pos; std::uint8_t kind; int slot; int old; };

// Esecuzione da `start`: true con la fine in `endPos`.
bool runAt(Vm& vm, const Program& p, const std::u16string& s, int pc0, std::size_t start, std::vector<int>& caps, std::vector<int>& regs,
           std::size_t& endPos, std::size_t& steps, bool full, int depth) {
    const std::size_t n = s.size();
    std::vector<Bt> stack;
    int pc = pc0;
    std::size_t pos = start;
    for (;;) {
        if (++steps > 3000000) vm.raise("PatternSyntaxException", "espressione regolare troppo complessa per questo testo");
        if ((steps & 4095) == 0) vm.poll();
        const Ins& in = p.code[static_cast<std::size_t>(pc)];
        bool ok = true;
        switch (in.op) {
        case Op::Char: if (pos < n && s[pos] == static_cast<char16_t>(in.a)) { ++pos; ++pc; } else ok = false; break;
        case Op::Any: if (pos < n && !lineTerm(s[pos])) { ++pos; ++pc; } else ok = false; break;
        case Op::Class: if (pos < n && p.classes[static_cast<std::size_t>(in.a)].has(s[pos])) { ++pos; ++pc; } else ok = false; break;
        case Op::Split: stack.push_back({in.b, static_cast<int>(pos), 0, 0, 0}); pc = in.a; break;
        case Op::Jmp: pc = in.a; break;
        case Op::Save: stack.push_back({0, 0, 1, in.a, caps[static_cast<std::size_t>(in.a)]}); caps[static_cast<std::size_t>(in.a)] = static_cast<int>(pos); ++pc; break;
        case Op::Bol: if (pos == 0) ++pc; else ok = false; break;
        case Op::Eol:
            if (pos == n || (pos + 1 == n && lineTerm(s[pos])) || (pos + 2 == n && s[pos] == '\r' && s[pos + 1] == '\n')) ++pc;
            else ok = false;
            break;
        case Op::WordB: case Op::NWordB: {
            const bool a = pos > 0 && wordChar(s[pos - 1]);
            const bool b = pos < n && wordChar(s[pos]);
            if ((a != b) == (in.op == Op::WordB)) ++pc; else ok = false;
            break;
        }
        case Op::BackRef: {
            const std::size_t g = static_cast<std::size_t>(in.a);
            if (2 * g + 1 >= caps.size() || caps[2 * g] < 0 || caps[2 * g + 1] < 0) { ok = false; break; }
            const std::size_t b = static_cast<std::size_t>(caps[2 * g]), e = static_cast<std::size_t>(caps[2 * g + 1]);
            const std::size_t len = e - b;
            if (pos + len <= n && s.compare(pos, len, s, b, len) == 0) { pos += len; ++pc; } else ok = false;
            break;
        }
        case Op::Look: {
            if (depth > 16) vm.raise("PatternSyntaxException", "lookahead troppo annidati");
            std::vector<int> c2 = caps, r2 = regs;
            std::size_t e2 = 0;
            const bool found = runAt(vm, p, s, in.a, pos, c2, r2, e2, steps, false, depth + 1);
            if (found != in.neg) { if (found) caps = c2; pc = in.b; } else ok = false;
            break;
        }
        case Op::Mark: stack.push_back({0, 0, 2, in.a, regs[static_cast<std::size_t>(in.a)]}); regs[static_cast<std::size_t>(in.a)] = static_cast<int>(pos); ++pc; break;
        case Op::IfProgress: if (static_cast<int>(pos) != regs[static_cast<std::size_t>(in.a)]) pc = in.b; else ++pc; break;
        case Op::Match:
            if (full && pos != n) { ok = false; break; }
            endPos = pos;
            return true;
        }
        if (ok) continue;
        // ritorno indietro
        for (;;) {
            if (stack.empty()) return false;
            const Bt b = stack.back();
            stack.pop_back();
            if (b.kind == 1) { caps[static_cast<std::size_t>(b.slot)] = b.old; continue; }
            if (b.kind == 2) { regs[static_cast<std::size_t>(b.slot)] = b.old; continue; }
            pc = b.pc;
            pos = static_cast<std::size_t>(b.pos);
            break;
        }
        if (stack.size() > 2000000) vm.fault(FaultKind::Memory, "espressione regolare: memoria esaurita");
    }
}
} // namespace

std::shared_ptr<Program> compile(Vm& vm, const std::u16string& pattern) {
    auto p = std::make_shared<Program>();
    PatternCompiler ps(vm, pattern, *p);
    auto tree = ps.parse();
    Emitter em(vm, *p);
    em.emit(tree.get());
    p->code.push_back({Op::Match});
    return p;
}
int groupCount(const Program& p) { return p.groups; }
bool find(Vm& vm, const Program& p, const std::u16string& s, std::size_t from, std::vector<int>& groups) {
    std::size_t steps = 0;
    for (std::size_t start = from; start <= s.size(); ++start) {
        std::vector<int> caps(static_cast<std::size_t>(2 * (p.groups + 1)), -1);
        std::vector<int> regs(static_cast<std::size_t>(p.registers), -1);
        std::size_t end = 0;
        if (runAt(vm, p, s, 0, start, caps, regs, end, steps, false, 0)) {
            caps[0] = static_cast<int>(start);
            caps[1] = static_cast<int>(end);
            groups = std::move(caps);
            return true;
        }
    }
    return false;
}
bool fullMatch(Vm& vm, const Program& p, const std::u16string& s, std::vector<int>& groups) {
    std::size_t steps = 0;
    std::vector<int> caps(static_cast<std::size_t>(2 * (p.groups + 1)), -1);
    std::vector<int> regs(static_cast<std::size_t>(p.registers), -1);
    std::size_t end = 0;
    if (!runAt(vm, p, s, 0, 0, caps, regs, end, steps, true, 0)) return false;
    caps[0] = 0;
    caps[1] = static_cast<int>(s.size());
    groups = std::move(caps);
    return true;
}
bool matches(Vm& vm, const std::u16string& pattern, const std::u16string& s) {
    auto p = compile(vm, pattern);
    std::vector<int> g;
    return fullMatch(vm, *p, s, g);
}
std::u16string replace(Vm& vm, const std::u16string& s, const std::u16string& pattern, const std::u16string& repl, bool all) {
    auto p = compile(vm, pattern);
    std::u16string out;
    std::size_t from = 0, last = 0;
    int prevStart = -1, prevEnd = -1;
    std::vector<int> g;
    while (from <= s.size()) {
        std::size_t search = from;
        if (prevEnd >= 0 && prevStart == prevEnd) search = static_cast<std::size_t>(prevEnd) + 1;   // dopo una corrispondenza vuota
        if (search > s.size() || !find(vm, *p, s, search, g)) break;
        const std::size_t ms = static_cast<std::size_t>(g[0]), me = static_cast<std::size_t>(g[1]);
        out += s.substr(last, ms - last);
        // sostituto: \x letterale, $n gruppo
        for (std::size_t i = 0; i < repl.size(); ++i) {
            const char16_t c = repl[i];
            if (c == '\\') {
                if (i + 1 >= repl.size()) vm.raise("IllegalArgumentException", "character to be escaped is missing");
                out += repl[++i];
                continue;
            }
            if (c == '$') {
                if (i + 1 >= repl.size()) vm.raise("IllegalArgumentException", "Illegal group reference: group index is missing");
                if (repl[i + 1] == '{') vm.raise("IllegalArgumentException", "gruppi con nome non supportati");
                if (repl[i + 1] < '0' || repl[i + 1] > '9') vm.raise("IllegalArgumentException", "Illegal group reference");
                int gnum = repl[++i] - '0';
                if (gnum > groupCount(*p)) vm.raise("IndexOutOfBoundsException", "No group " + std::to_string(gnum));
                while (i + 1 < repl.size() && repl[i + 1] >= '0' && repl[i + 1] <= '9' && gnum * 10 + (repl[i + 1] - '0') <= groupCount(*p)) gnum = gnum * 10 + (repl[++i] - '0');
                const int b = g[static_cast<std::size_t>(2 * gnum)], e = g[static_cast<std::size_t>(2 * gnum + 1)];
                if (b >= 0 && e >= 0) out += s.substr(static_cast<std::size_t>(b), static_cast<std::size_t>(e - b));
                continue;
            }
            out += c;
        }
        last = me;
        prevStart = g[0];
        prevEnd = g[1];
        from = me;
        if (!all) break;
    }
    out += s.substr(last);
    return out;
}
std::vector<std::u16string> split(Vm& vm, const std::u16string& s, const std::u16string& pattern, int limit) {
    auto p = compile(vm, pattern);
    std::vector<std::u16string> list;
    std::size_t index = 0;
    const bool limited = limit > 0;
    std::size_t from = 0;
    int prevStart = -1, prevEnd = -1;
    std::vector<int> g;
    while (true) {
        std::size_t search = from;
        if (prevEnd >= 0 && prevStart == prevEnd) search = static_cast<std::size_t>(prevEnd) + 1;
        if (search > s.size() || !find(vm, *p, s, search, g)) break;
        const std::size_t ms = static_cast<std::size_t>(g[0]), me = static_cast<std::size_t>(g[1]);
        prevStart = g[0];
        prevEnd = g[1];
        from = me;
        if (!limited || static_cast<int>(list.size()) < limit - 1) {
            if (index == 0 && index == ms && ms == me) continue;   // nessuna stringa vuota iniziale per una corrispondenza vuota
            list.push_back(s.substr(index, ms - index));
            index = me;
        } else if (static_cast<int>(list.size()) == limit - 1) {
            list.push_back(s.substr(index));
            index = me;
            break;
        }
    }
    if (index == 0) return {s};
    if (!limited || static_cast<int>(list.size()) < limit) list.push_back(s.substr(std::min(index, s.size())));
    if (limit == 0) while (!list.empty() && list.back().empty()) list.pop_back();
    return list;
}

} // namespace fx::prog::rx
