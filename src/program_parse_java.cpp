// Parser di Java (v1.21.0): token -> albero comune (program_ast.hpp).
// Progetto: docs/reports/ANALISI_FONTI_v1.21.0.md §4 e §9.
//
// Codifica dei costrutti propri di Java nell'albero comune:
//  - package a.b;            K::Namespace (sym "a.b") con import e tipi del file
//  - import                  K::Using: op 1 "a.b.*", 2 "a.b.C", 3 static "a.b.C.m", 4 static "a.b.C.*"
//  - class/interface/enum    K::Class op 0/3/4; enum: prima i K::Enumerator (list = argomenti), poi i membri
//  - record                  K::Class op 0 con flags 1: campi, costruttore canonico, accessori,
//                            toString/equals/hashCode generati come sorgente Java e analizzati qui
//  - blocchi { } e static { } dei membri: K::Block (mods MStatic) nell'ordine del sorgente
//  - classe anonima          K::New con b = K::Class (sym 0); classe locale: K::Class come istruzione
//  - interna.new / Esterna.this: K::New con a = esterno; K::This con sym = classe esterna
//  - lambda                  K::Lambda, flags 1 (cattura per valore: variabili effettivamente final)
//  - Tipo::metodo            K::MethodRef
//  - switch                  K::Switch: op 0 classico (fall-through), op 2 frecce; ival 1 = espressione
//  - yield                   K::Yield; break/continue con etichetta: sym
//  - try (risorse)           K::Try con a = blocco di K::UsingStmt annidati (op 2: close() di Java)
//  - catch (A | B e)         un K::Catch per tipo con lo stesso corpo
//  - @Override               flags 1 sul K::Func; diamond <> = argomento di tipo "<>"
//  - wildcard                TypeNode "?" (inner = limite, rank 1 extends, 2 super)
#include "program_ast.hpp"
#include <algorithm>

namespace fx::prog::ast {
namespace {

const char* const kJavaKeywords[] = {"abstract", "assert", "boolean", "break", "byte", "case", "catch", "char", "class", "const",
    "continue", "default", "do", "double", "else", "enum", "extends", "final", "finally", "float", "for", "goto", "if", "implements",
    "import", "instanceof", "int", "interface", "long", "native", "new", "package", "private", "protected", "public", "return",
    "short", "static", "strictfp", "super", "switch", "synchronized", "this", "throw", "throws", "transient", "try", "void",
    "volatile", "while", "true", "false", "null", "_", nullptr};
const char* const kJavaPrimitive[] = {"boolean", "byte", "char", "short", "int", "long", "float", "double", "void", nullptr};

class JavaParser {
public:
    JavaParser(const Lexed& lx, std::vector<Token> toks, Unit& unit, ParseContext& ctx)
        : lx_(lx), toks_(std::move(toks)), unit_(unit), ctx_(ctx), syms_(*ctx.syms), pool_(*ctx.pool) {}

    void run() {
        Node* root = pool_.node(K::Unit, cur().pos);
        unit_.root = root;
        std::vector<Node*>* out = &root->list;
        skipAnnotations();
        if (isWord("package")) {
            Node* ns = pool_.node(K::Namespace, cur().pos);
            ++p_;
            std::string path = syms_[ident("il nome del pacchetto")];
            while (accept(Dot)) path += "." + syms_[ident("il nome del pacchetto")];
            expect(Semi);
            ns->sym = syms_.intern(path);
            ns->op = 1;                                   // pacchetto di Java
            package_ = path;
            unit_.package = path;
            root->list.push_back(ns);
            out = &ns->list;
        }
        while (isWord("import")) importDecl(*out);
        while (!atEnd()) {
            if (accept(Semi)) continue;
            if (isWord("import")) error("import dopo le classi: va all'inizio del file");
            if (!startsTypeDecl()) error("attesa una classe, interface, enum o record" + near());
            out->push_back(typeDecl(nullptr, true));
        }
    }

    // ------------------------------------------------------------ token
    const Token& cur() const { return toks_[p_]; }
    const Token& peek(std::size_t k = 1) const { return toks_[std::min(p_ + k, toks_.size() - 1)]; }
    bool atEnd() const { return cur().t == T::End; }
    bool isP(P p) const { return cur().t == T::Punct && cur().p == p; }
    static bool isP(const Token& t, P p) { return t.t == T::Punct && t.p == p; }
    bool isWord(const char* w) const { return cur().t == T::Ident && syms_[cur().sym] == w; }
    bool isWord(const Token& t, const char* w) const { return t.t == T::Ident && syms_[t.sym] == w; }
    bool accept(P p) { if (isP(p)) { ++p_; return true; } return false; }
    bool acceptWord(const char* w) { if (isWord(w)) { ++p_; return true; } return false; }
    void expect(P p) {
        if (accept(p)) return;
        if (p == Gt && closeAngle()) return;
        fail(std::string("atteso '") + punctText(p) + "'" + near(), cur().pos);
    }
    // '>' che chiude argomenti di tipo dentro '>>', '>>>', '>=', '>>=': il token si accorcia.
    bool closeAngle() {
        if (cur().t != T::Punct) return false;
        P rest = PNone;
        switch (cur().p) {
        case Shr: rest = Gt; break;
        case UShr: rest = Shr; break;
        case Ge: rest = Assign; break;
        case ShrEq: rest = Ge; break;
        case UShrEq: rest = ShrEq; break;
        default: return false;
        }
        splits_.push_back({p_, cur().p});
        toks_[p_].p = rest;
        return true;
    }
    std::string near() const {
        const Token& t = cur();
        if (t.t == T::End) return " alla fine del file";
        if (t.t == T::Ident) return " prima di '" + syms_[t.sym] + "'";
        if (t.t == T::Punct) return std::string(" prima di '") + punctText(t.p) + "'";
        return "";
    }
    bool keyword(Sym s) const { for (const char* const* k = kJavaKeywords; *k; ++k) if (syms_[s] == *k) return true; return false; }
    bool primitive(const Token& t) const {
        if (t.t != T::Ident) return false;
        for (const char* const* k = kJavaPrimitive; *k; ++k) if (syms_[t.sym] == *k) return true;
        return false;
    }
    Sym ident(const char* what = "un nome") {
        if (cur().t != T::Ident || keyword(cur().sym)) {
            if (cur().t == T::Ident && syms_[cur().sym] == "_") fail("'_' non e' un nome valido in Java", cur().pos);
            fail(std::string("atteso ") + what + near(), cur().pos);
        }
        return toks_[p_++].sym;
    }
    [[noreturn]] void error(const std::string& m) const { fail(m, cur().pos); }
    struct Depth {
        explicit Depth(JavaParser& c) : c_(c) {
            if (++c_.depth_ > ParseDepth || stackLow()) fail("Stack ERROR: annidamento troppo profondo nel sorgente", c_.cur().pos);
            if (++c_.polls_ % 2048 == 0 && c_.ctx_.poll) c_.ctx_.poll();
        }
        ~Depth() { --c_.depth_; }
        JavaParser& c_;
    };

    // ------------------------------------------------------------ annotazioni e modificatori
    // @Nome, @a.b.Nome, @Nome(...): saltate; @Override ricordata.
    void skipAnnotations() {
        while (isP(At)) {
            if (isWord(peek(), "interface")) error("annotazioni dell'utente (@interface) non supportate");
            ++p_;
            const std::string nm = syms_[ident("il nome dell'annotazione")];
            std::string last = nm;
            while (isP(Dot) && peek().t == T::Ident) { ++p_; last = syms_[ident()]; }
            if (last == "Override") override_ = true;
            if (accept(LParen)) {
                int depth = 1;
                while (depth > 0) {
                    if (atEnd()) error("manca ')' dell'annotazione");
                    if (isP(LParen)) ++depth; else if (isP(RParen)) --depth;
                    ++p_;
                }
            }
        }
    }
    std::uint32_t modifiers() {
        std::uint32_t m = 0;
        override_ = false;
        while (true) {
            skipAnnotations();
            if (cur().t != T::Ident) break;
            const std::string& w = syms_[cur().sym];
            if (w == "public") m |= MPublic; else if (w == "private") m |= MPrivate; else if (w == "protected") m |= MProtected;
            else if (w == "static") m |= MStatic; else if (w == "abstract") m |= MAbstract; else if (w == "final") m |= MFinal;
            else if (w == "synchronized" && !isP(peek(), LParen)) m |= MSynchronized;
            else if (w == "volatile") m |= MVolatile; else if (w == "transient" || w == "strictfp") {}
            else if (w == "default" && !isP(peek(), Colon) && !isP(peek(), Arrow)) m |= MDefaultMethod;
            else if (w == "native") error("metodi native non supportati");
            else if (w == "sealed" && (peek().t == T::Ident)) m |= MSealed;
            else if (w == "non" && isP(peek(), Minus) && isWord(peek(2), "sealed")) { p_ += 3; continue; }
            else break;
            ++p_;
        }
        return m;
    }
    bool startsTypeDecl() const {
        std::size_t q = p_;
        while (true) {
            const Token& t = toks_[q];
            if (isP(t, At)) {                             // annotazione: @Nome(...)
                ++q;
                if (toks_[q].t == T::Ident && syms_[toks_[q].sym] == "interface") return true;   // @interface
                // il nome dell'annotazione: Nome o a.b.Nome (non le parole che seguono)
                if (toks_[q].t == T::Ident) ++q;
                while (isP(toks_[q], Dot) && toks_[q + 1].t == T::Ident) q += 2;
                if (isP(toks_[q], LParen)) {
                    int depth = 0;
                    for (; toks_[q].t != T::End; ++q) { if (isP(toks_[q], LParen)) ++depth; else if (isP(toks_[q], RParen) && --depth == 0) { ++q; break; } }
                }
                continue;
            }
            if (t.t != T::Ident) return false;
            const std::string& w = syms_[t.sym];
            if (w == "class" || w == "interface" || w == "enum") return true;
            if (w == "record" && toks_[q + 1].t == T::Ident && (isP(toks_[q + 2], LParen) || isP(toks_[q + 2], Lt))) return true;
            if (w == "public" || w == "private" || w == "protected" || w == "static" || w == "abstract" || w == "final" ||
                w == "strictfp" || w == "sealed") { ++q; continue; }
            if (w == "non" && isP(toks_[q + 1], Minus)) { q += 3; continue; }
            return false;
        }
    }

    // ------------------------------------------------------------ dichiarazioni
    void importDecl(std::vector<Node*>& out) {
        Node* u = pool_.node(K::Using, cur().pos);
        ++p_;
        const bool isStatic = acceptWord("static");
        std::string path = syms_[ident("il nome da importare")];
        bool star = false;
        while (accept(Dot)) {
            if (accept(Star)) { star = true; break; }
            path += "." + syms_[ident("il nome da importare")];
        }
        expect(Semi);
        u->op = static_cast<std::uint8_t>(isStatic ? (star ? 4 : 3) : (star ? 1 : 2));
        u->sym = syms_.intern(path);
        out.push_back(u);
        unit_.imports.push_back(std::string(isStatic ? "static " : "") + path + (star ? ".*" : ""));
        // pacchetto per la ricerca delle librerie (LIB/JAVA): a.b.C -> a.b, a.b.* -> a.b
        std::string pkg = path;
        if (!star || isStatic) { const std::size_t d = pkg.rfind('.'); pkg = d == std::string::npos ? std::string() : pkg.substr(0, d); }
        if (isStatic && !star) { const std::size_t d = pkg.rfind('.'); if (d != std::string::npos) pkg = pkg.substr(0, d); }
        if (!pkg.empty()) unit_.usings.push_back(pkg);
    }
    // Una dichiarazione di tipo (anche annidata: outer = la classe che la contiene).
    Node* typeDecl(Node* outer, bool topLevel) {
        Depth guard(*this);
        const Pos at = cur().pos;
        std::uint32_t mods = modifiers();
        const std::string kw = cur().t == T::Ident ? syms_[cur().sym] : "";
        if (kw == "record") return recordDecl(at, mods, outer, topLevel);
        if (kw == "enum") return enumDecl(at, mods, outer, topLevel);
        if (kw != "class" && kw != "interface") error("attesa una classe, interface, enum o record" + near());
        ++p_;
        Node* c = pool_.node(K::Class, at);
        c->op = kw == "class" ? 0 : 3;
        // tipi annidati nelle interfacce, enum e interfacce annidate: static
        if (outer && (outer->op == 3 || c->op != 0)) mods |= MStatic;
        if (outer && outer->op == 3) mods |= MPublic;
        c->mods = mods;
        c->sym = ident("il nome del tipo");
        if (topLevel && (mods & MPublic)) checkFileName(c->sym, at);
        if (isP(Lt)) c->targs = typeParams();
        if (c->op == 0 && acceptWord("extends")) { Node* b = pool_.node(K::BaseSpec, cur().pos); b->type = type(); c->list2.push_back(b); }
        if (c->op == 3 && acceptWord("extends")) {
            do { Node* b = pool_.node(K::BaseSpec, cur().pos); b->type = type(); c->list2.push_back(b); } while (accept(Comma));
        }
        if (c->op != 3 && acceptWord("implements")) {
            do { Node* b = pool_.node(K::BaseSpec, cur().pos); b->type = type(); b->op = 1; c->list2.push_back(b); } while (accept(Comma));
        }
        if (acceptWord("permits")) { do (void)type(); while (accept(Comma)); }
        classStack_.push_back(c);
        classBody(c);
        classStack_.pop_back();
        return generic(c);
    }
    void classBody(Node* c) {
        expect(LBrace);
        while (!isP(RBrace)) {
            if (atEnd()) fail("manca '}' alla fine di " + (c->sym ? syms_[c->sym] : std::string("una classe anonima")), c->pos);
            member(c);
        }
        ++p_;
    }
    // enum E { A(1), B(2); campi; costruttori; metodi } -> classe final con le costanti
    // static final (create con il nome e la posizione), $VALUES, values(), valueOf(),
    // name(), ordinal(), toString(), compareTo() (JLS §8.9).
    Node* enumDecl(Pos at, std::uint32_t mods, Node* outer, bool topLevel) {
        ++p_;
        Node* c = pool_.node(K::Class, at);
        c->op = 0;
        c->flags = 2;                                     // enum di Java
        c->mods = (mods | MFinal) & ~static_cast<std::uint32_t>(MAbstract);
        if (outer) c->mods |= MStatic;
        c->sym = ident("il nome dell'enum");
        if (topLevel && (mods & MPublic)) checkFileName(c->sym, at);
        if (isP(Lt)) error("un enum non puo' essere generico");
        if (acceptWord("implements")) {
            do { Node* b = pool_.node(K::BaseSpec, cur().pos); b->type = type(); b->op = 1; c->list2.push_back(b); } while (accept(Comma));
        }
        struct Const { Sym name; Pos pos; std::vector<Node*> args; };
        std::vector<Const> consts;
        expect(LBrace);
        while (!isP(Semi) && !isP(RBrace)) {
            skipAnnotations();
            Const k;
            k.pos = cur().pos;
            k.name = ident("il nome di una costante dell'enum");
            if (isP(LParen)) k.args = arguments();
            if (isP(LBrace)) error("costanti di un enum con un corpo proprio non supportate");
            for (const Const& o : consts) if (o.name == k.name) fail("costante " + syms_[k.name] + " ripetuta", k.pos);
            consts.push_back(std::move(k));
            if (!accept(Comma)) break;
        }
        classStack_.push_back(c);
        if (accept(Semi)) {
            while (!isP(RBrace)) {
                if (atEnd()) fail("manca '}' alla fine di " + syms_[c->sym], at);
                member(c);
            }
        }
        expect(RBrace);
        classStack_.pop_back();
        const std::string cn = syms_[c->sym];
        // nome canonico per valueOf: pacchetto.Esterna.Enum
        std::string canonical;
        for (Node* o : classStack_) if (o->sym) canonical += syms_[o->sym] + ".";
        canonical += cn;
        if (!package_.empty()) canonical = package_ + "." + canonical;
        // costruttori: due parametri nascosti ($name, $ordinal)
        bool anyCtor = false;
        const Sym sName = syms_.intern("$name"), sOrd = syms_.intern("$ordinal");
        auto mkName = [&](Sym s, Pos p) { Node* n = pool_.node(K::Name, p); n->sym = s; return n; };
        for (Node*& m : c->list) {
            Node* f = m->k == K::Template ? m->a : m;
            if (!f || f->k != K::Func || f->op != 1) continue;
            anyCtor = true;
            if (f->mods & (MPublic | MProtected)) fail("il costruttore di un enum non puo' essere public o protected", f->pos);
            Node* p1 = pool_.node(K::Param, f->pos);
            p1->sym = sName;
            p1->type = pool_.type(TF::Named, f->pos);
            p1->type->name = syms_.intern("String");
            Node* p2 = pool_.node(K::Param, f->pos);
            p2->sym = sOrd;
            p2->type = pool_.type(TF::Named, f->pos);
            p2->type->name = syms_.intern("int");
            p2->type->builtin = true;
            f->list.insert(f->list.begin(), {p1, p2});
            if (f->mods & MThisCall) {
                Node* mi = f->list2.front();
                mi->list.insert(mi->list.begin(), {mkName(sName, f->pos), mkName(sOrd, f->pos)});
            } else {
                if (f->mods & MBaseCall) fail("super(...) in un enum", f->pos);
                std::vector<Node*> init;
                for (Sym s2 : {sName, sOrd}) {
                    Node* st = pool_.node(K::ExprStmt, f->pos);
                    Node* as = pool_.node(K::Assign, f->pos);
                    as->op = Assign;
                    Node* mem = pool_.node(K::Member, f->pos);
                    mem->a = pool_.node(K::This, f->pos);
                    mem->sym = s2;
                    as->a = mem;
                    as->b = mkName(s2, f->pos);
                    st->a = as;
                    init.push_back(st);
                }
                f->b->list.insert(f->b->list.begin(), init.begin(), init.end());
            }
        }
        // costanti: public static final E A = new E("A", 0, argomenti...);
        std::vector<Node*> front;
        {
            std::string head = "private final String $name; private final int $ordinal;\n";
            if (!anyCtor) head += "private " + cn + "(String $name, int $ordinal) { this.$name = $name; this.$ordinal = $ordinal; }\n";
            for (Node* n : synthesize(c, head, at, nullptr, false)) front.push_back(n);
        }
        for (std::size_t i = 0; i < consts.size(); ++i) {
            const Const& k = consts[i];
            Node* fl = pool_.node(K::Field, k.pos);
            fl->mods = MPublic | MStatic | MFinal;
            Node* d = pool_.node(K::Declarator, k.pos);
            d->sym = k.name;
            d->type = pool_.type(TF::Named, k.pos);
            d->type->name = c->sym;
            d->mods = fl->mods;
            d->op = 1;
            d->flags = 2;                                 // costante dell'enum
            d->ival = static_cast<std::int64_t>(i);      // posizione (ordinal)
            Node* nw = pool_.node(K::New, k.pos);
            nw->type = pool_.type(TF::Named, k.pos);
            nw->type->name = c->sym;
            Node* sl = pool_.node(K::StrLit, k.pos);
            unit_.strings.push_back(syms_[k.name]);
            sl->str = static_cast<std::uint32_t>(unit_.strings.size() - 1);
            sl->flags = 1;
            Node* il = pool_.node(K::IntLit, k.pos);
            il->ival = static_cast<std::int64_t>(i);
            nw->list.push_back(sl);
            nw->list.push_back(il);
            for (Node* a : k.args) nw->list.push_back(a);
            d->a = nw;
            fl->list.push_back(d);
            front.push_back(fl);
        }
        {
            std::string vals = "private static final " + cn + "[] $VALUES = {";
            for (std::size_t i = 0; i < consts.size(); ++i) vals += (i ? ", " : "") + syms_[consts[i].name];
            vals += "};\n";
            for (Node* n : synthesize(c, vals, at, nullptr, false)) front.push_back(n);
        }
        c->list.insert(c->list.begin(), front.begin(), front.end());
        auto hasMethod = [&](const std::string& nm, std::size_t arity) {
            for (Node* m : c->list) {
                Node* f = m->k == K::Template ? m->a : m;
                if (f && f->k == K::Func && f->op != 1 && syms_[f->sym] == nm && f->list.size() == arity) return true;
            }
            return false;
        };
        for (const char* reserved : {"values", "valueOf", "name", "ordinal", "compareTo"})
            if (hasMethod(reserved, std::string(reserved) == "valueOf" || std::string(reserved) == "compareTo" ? 1 : 0))
                fail(std::string("il metodo ") + reserved + " di un enum non si ridefinisce", at);
        std::string src;
        src += "public static " + cn + "[] values() { return $VALUES.clone(); }\n";
        src += "public static " + cn + " valueOf(String $n) { for (" + cn + " $c : $VALUES) if ($c.$name.equals($n)) return $c; "
               "if ($n == null) throw new NullPointerException(\"Name is null\"); "
               "throw new IllegalArgumentException(\"No enum constant " + canonical + ".\" + $n); }\n";
        src += "public final String name() { return $name; }\n";
        src += "public final int ordinal() { return $ordinal; }\n";
        src += "public final int compareTo(" + cn + " $o) { return $ordinal - $o.$ordinal; }\n";
        if (!hasMethod("toString", 0)) src += "public String toString() { return $name; }\n";
        for (Node* n : synthesize(c, src, at, nullptr, false)) c->list.push_back(n);
        return c;
    }
    // record Nome<T>(Tipo a, Tipo b) implements I { ... }
    Node* recordDecl(Pos at, std::uint32_t mods, Node* outer, bool topLevel) {
        ++p_;
        Node* c = pool_.node(K::Class, at);
        c->op = 0;
        c->flags = 1;                                     // record
        c->mods = mods | MFinal | (outer ? static_cast<std::uint32_t>(MStatic) : 0u);
        c->sym = ident("il nome del record");
        if (topLevel && (mods & MPublic)) checkFileName(c->sym, at);
        if (isP(Lt)) c->targs = typeParams();
        struct Comp { TypeNode* type; Sym name; };
        std::vector<Comp> comps;
        expect(LParen);
        while (!isP(RParen)) {
            (void)modifiers();
            TypeNode* t = type();
            if (accept(Ellipsis)) error("componenti variadiche dei record non supportate");
            comps.push_back({t, ident("il nome della componente")});
            if (!accept(Comma)) break;
        }
        expect(RParen);
        if (acceptWord("implements")) {
            do { Node* b = pool_.node(K::BaseSpec, cur().pos); b->type = type(); b->op = 1; c->list2.push_back(b); } while (accept(Comma));
        }
        classStack_.push_back(c);
        expect(LBrace);
        Node* compact = nullptr;
        while (!isP(RBrace)) {
            if (atEnd()) fail("manca '}' alla fine di " + syms_[c->sym], at);
            // costruttore compatto: [public] Nome { ... }
            const std::size_t save = p_;
            const std::uint32_t m = modifiers();
            if (cur().t == T::Ident && cur().sym == c->sym && isP(peek(), LBrace)) {
                const Pos cp = cur().pos;
                ++p_;
                compact = pool_.node(K::Func, cp);
                compact->mods = m;
                compact->b = block();
                continue;
            }
            p_ = save;
            member(c);
        }
        ++p_;
        classStack_.pop_back();
        // campi privati e final delle componenti
        for (const Comp& k : comps) {
            Node* f = pool_.node(K::Field, at);
            f->mods = MPrivate | MFinal;
            Node* d = pool_.node(K::Declarator, at);
            d->sym = k.name;
            d->type = k.type;
            d->mods = f->mods;
            f->list.push_back(d);
            c->list.insert(c->list.begin(), f);
        }
        // membri dichiarati dall'utente
        auto hasMethod = [&](const std::string& nm, std::size_t arity) {
            for (Node* m : c->list) {
                Node* f = m->k == K::Template ? m->a : m;
                if (f && f->k == K::Func && f->op != 1 && syms_[f->sym] == nm && f->list.size() == arity) return true;
            }
            return false;
        };
        bool canonical = false;
        for (Node* m : c->list) {
            if (m->k != K::Func || m->op != 1 || m->list.size() != comps.size()) continue;
            bool same = true;
            for (std::size_t i = 0; i < comps.size(); ++i) same = same && sameTypeText(m->list[i]->type, comps[i].type);
            if (same) canonical = true;
        }
        std::string src;
        const std::string cn = syms_[c->sym];
        auto typeText = [&](TypeNode* t) { return typeSource(t); };
        if (!canonical) {
            src += "public " + cn + "(";
            for (std::size_t i = 0; i < comps.size(); ++i) src += (i ? ", " : "") + typeText(comps[i].type) + " " + syms_[comps[i].name];
            src += ") {";
            if (compact) src += " $compact$ ";
            for (const Comp& k : comps) src += " this." + syms_[k.name] + " = " + syms_[k.name] + ";";
            src += " }\n";
        } else if (compact) {
            fail("un record non puo' avere insieme il costruttore canonico e quello compatto", compact->pos);
        }
        for (const Comp& k : comps)
            if (!hasMethod(syms_[k.name], 0)) src += "public " + typeText(k.type) + " " + syms_[k.name] + "() { return this." + syms_[k.name] + "; }\n";
        if (!hasMethod("toString", 0)) {
            src += "public String toString() { return \"" + cn + "[";
            for (std::size_t i = 0; i < comps.size(); ++i) src += std::string(i ? ", " : "") + syms_[comps[i].name] + "=\" + this." + syms_[comps[i].name] + " + \"";
            src += "]\"; }\n";
        }
        if (!hasMethod("equals", 1)) {
            src += "public boolean equals(Object $o) { if (this == $o) return true; if (!($o instanceof " + cn + ")) return false; " + cn + " $r = (" + cn + ") $o; return true";
            for (const Comp& k : comps) {
                const std::string n = syms_[k.name];
                const std::string tt = k.type->builtin ? syms_[k.type->name] : std::string();
                if (k.type->f == TF::Named && (tt == "double" || tt == "float")) src += " && " + std::string(tt == "double" ? "Double" : "Float") + ".compare(this." + n + ", $r." + n + ") == 0";
                else if (k.type->f == TF::Named && k.type->builtin) src += " && this." + n + " == $r." + n;
                else src += " && java.util.Objects.equals(this." + n + ", $r." + n + ")";
            }
            src += "; }\n";
        }
        if (!hasMethod("hashCode", 0)) {
            src += "public int hashCode() { int $h = 0;";
            for (const Comp& k : comps) {
                const std::string n = syms_[k.name];
                std::string h;
                if (k.type->f == TF::Named && k.type->builtin) {
                    const std::string tt = syms_[k.type->name];
                    const char* box = tt == "int" ? "Integer" : tt == "long" ? "Long" : tt == "double" ? "Double" : tt == "float" ? "Float" :
                                      tt == "boolean" ? "Boolean" : tt == "char" ? "Character" : tt == "short" ? "Short" : "Byte";
                    h = std::string(box) + ".hashCode(this." + n + ")";
                } else {
                    h = "java.util.Objects.hashCode(this." + n + ")";
                }
                src += " $h = $h * 31 + " + h + ";";
            }
            src += " return $h; }\n";
        }
        synthesize(c, src, at, compact);
        return generic(c);
    }
    static bool sameTypeText(TypeNode* a, TypeNode* b) {
        if (!a || !b || a->f != b->f || a->name != b->name || a->qual.size() != b->qual.size()) return false;
        if (a->f == TF::Array) return sameTypeText(a->inner, b->inner);
        return true;
    }
    std::string typeSource(TypeNode* t) const {
        if (!t) return "Object";
        if (t->f == TF::Array) return typeSource(t->inner) + "[]";
        std::string s;
        for (Sym q : t->qual) s += syms_[q] + ".";
        s += syms_[t->name];
        if (!t->args.empty()) {
            s += "<";
            for (std::size_t i = 0; i < t->args.size(); ++i) s += (i ? ", " : "") + typeSource(t->args[i]);
            s += ">";
        }
        return s;
    }
    // Membri generati (record): sorgente Java analizzato con lo stesso parser,
    // con le posizioni della dichiarazione del record.
    std::vector<Node*> synthesize(Node* cls, const std::string& src, Pos at, Node* compact, bool append = true) {
        if (src.empty()) return {};
        Lexed lx;
        LexOptions lo;
        lo.dialect = Dialect::Java;
        lo.file = at.file;
        lex(src, lo, syms_, lx);
        for (Token& t : lx.tokens) t.pos = at;
        JavaParser sub(lx, lx.tokens, unit_, ctx_);
        sub.package_ = package_;
        sub.classStack_.push_back(cls);
        sub.compact_ = compact;
        Node tmp;
        tmp.k = K::Class;
        tmp.sym = cls->sym;
        tmp.op = cls->op;
        while (!sub.atEnd()) sub.member(&tmp);
        if (append) for (Node* n : tmp.list) cls->list.push_back(n);
        return tmp.list;
    }
    void checkFileName(Sym name, Pos at) const {
        if (!ctx_.files || at.file >= ctx_.files->size()) return;
        std::string f = (*ctx_.files)[at.file];
        const std::size_t slash = f.find_last_of('/');
        if (slash != std::string::npos) f = f.substr(slash + 1);
        if (f.size() < 6 || f.compare(f.size() - 5, 5, ".java") != 0) return;
        f.resize(f.size() - 5);
        if (f != syms_[name]) fail("la classe pubblica " + syms_[name] + " deve stare nel file " + syms_[name] + ".java", at);
    }
    // Classe o metodo generico: lo stesso nodo Template di C# (istanze per argomenti di tipo).
    Node* generic(Node* d) {
        if (d->targs.empty()) return d;
        Node* t = pool_.node(K::Template, d->pos);
        for (TypeNode* tp : d->targs) {
            Node* p = pool_.node(K::TParam, tp->pos);
            p->sym = tp->name;
            t->list.push_back(p);
        }
        d->targs.clear();
        t->a = d;
        return t;
    }
    // <T>, <K, V>, <T extends Comparable<T>>, <T extends A & B>: i limiti si leggono e si ignorano
    std::vector<TypeNode*> typeParams() {
        std::vector<TypeNode*> ps;
        expect(Lt);
        do {
            skipAnnotations();
            TypeNode* t = pool_.type(TF::Named, cur().pos);
            t->name = ident("il nome del parametro di tipo");
            if (acceptWord("extends")) { (void)type(); while (accept(Amp)) (void)type(); }
            ps.push_back(t);
        } while (accept(Comma));
        expect(Gt);
        return ps;
    }
    void member(Node* cls) {
        Depth guard(*this);
        const Pos at = cur().pos;
        if (accept(Semi)) return;
        if (isP(LBrace)) {                                // blocco d'inizializzazione d'istanza
            if (cls->op == 3) error("blocchi d'inizializzazione in un'interfaccia");
            Node* b = block();
            cls->list.push_back(b);
            return;
        }
        if (isWord("static") && isP(peek(), LBrace)) {    // blocco static
            ++p_;
            Node* b = block();
            b->mods = MStatic;
            cls->list.push_back(b);
            return;
        }
        if (startsTypeDecl()) { cls->list.push_back(typeDecl(cls, false)); return; }
        std::uint32_t mods = modifiers();
        const bool overrideMark = override_;
        if (cls->op == 3) {
            // interfacce: metodi public (abstract senza corpo), campi public static final
            if (!(mods & MPrivate)) mods |= MPublic;
        }
        std::vector<TypeNode*> tparams;
        if (isP(Lt)) tparams = typeParams();
        // costruttore
        if (cur().t == T::Ident && cls->sym && cur().sym == cls->sym && isP(peek(), LParen)) {
            if (cls->op == 3) error("un'interfaccia non ha costruttori");
            ++p_;
            Node* f = pool_.node(K::Func, at);
            f->sym = cls->sym;
            f->op = 1;
            f->mods = mods;
            f->list = parameters();
            throwsClause();
            constructorBody(f);
            f->targs = tparams;
            cls->list.push_back(generic(f));
            return;
        }
        TypeNode* t = type();
        const Sym name = ident("il nome di un membro");
        if (isP(LParen)) {
            Node* f = pool_.node(K::Func, at);
            f->sym = name;
            f->type = t;
            f->mods = mods;
            f->flags = overrideMark ? 1 : 0;
            f->list = parameters();
            if (isP(LBracket)) error("dimensioni dell'array dopo i parametri: scrivi il tipo come int[] f()");
            throwsClause();
            if (cls->op == 3 && (mods & MDefaultMethod) && !(mods & MStatic)) {}
            if (accept(Semi)) {
                f->b = nullptr;
                if (cls->op == 3) {
                    if (mods & (MStatic | MDefaultMethod | MPrivate)) error("un metodo static, default o private di un'interfaccia vuole il corpo");
                    f->mods |= MAbstract;
                } else if (!(mods & MAbstract)) {
                    error("metodo senza corpo: manca { ... } (o abstract)");
                }
            } else {
                if (mods & MAbstract) error("un metodo abstract non ha il corpo");
                f->b = methodBody(f);
            }
            f->targs = tparams;
            cls->list.push_back(generic(f));
            return;
        }
        if (!tparams.empty()) error("parametri di tipo su un campo");
        // campi: Tipo a = 1, b[] = {...};
        Node* fl = pool_.node(K::Field, at);
        if (cls->op == 3) mods |= MStatic | MFinal | MPublic;
        fl->mods = mods;
        Sym n = name;
        while (true) {
            Node* d = pool_.node(K::Declarator, cur().pos);
            d->sym = n;
            d->type = arraySuffix(t);
            d->mods = mods;
            if (accept(Assign)) { d->op = 1; d->a = variableInit(); }
            else if (cls->op == 3) error("una costante d'interfaccia vuole il valore");
            fl->list.push_back(d);
            if (!accept(Comma)) break;
            n = ident();
        }
        expect(Semi);
        cls->list.push_back(fl);
    }
    void throwsClause() {
        if (acceptWord("throws")) { do (void)type(); while (accept(Comma)); }
    }
    // Corpo del costruttore: this(...) o super(...) come prima istruzione diventano
    // il MemberInit dei costruttori di C# (this / base).
    void constructorBody(Node* f) {
        struct StaticCtx { bool& r; bool s; ~StaticCtx() { r = s; } } guard{staticCtx_, staticCtx_};
        staticCtx_ = false;
        Node* b = pool_.node(K::Block, cur().pos);
        expect(LBrace);
        if ((isWord("this") || isWord("super")) && isP(peek(), LParen)) {
            Node* mi = pool_.node(K::MemberInit, cur().pos);
            if (isWord("this")) { mi->sym = syms_.intern("this"); f->mods |= MThisCall; }
            else { mi->sym = syms_.intern("base"); f->mods |= MBaseCall; }
            ++p_;
            mi->list = arguments();
            expect(Semi);
            f->list2.push_back(mi);
        }
        if (compact_) {                                   // costruttore compatto del record: il suo corpo prima delle assegnazioni
            if (isWord("$compact$")) { ++p_; for (Node* s : compact_->b->list) b->list.push_back(s); }
        }
        while (!isP(RBrace)) {
            if (atEnd()) fail("manca '}' alla fine del costruttore", b->pos);
            if ((isWord("this") || isWord("super")) && isP(peek(), LParen)) error("this(...) e super(...) vanno all'inizio del costruttore");
            b->list.push_back(statement());
        }
        ++p_;
        f->b = b;
    }
    Node* methodBody(Node* f) {
        struct StaticCtx { bool& r; bool s; ~StaticCtx() { r = s; } } guard{staticCtx_, staticCtx_};
        staticCtx_ = (f->mods & MStatic) != 0;
        return block();
    }
    Node* parameter() {
        Node* prm = pool_.node(K::Param, cur().pos);
        const std::uint32_t m = modifiers();
        if (m & MFinal) prm->mods |= MFinal;
        prm->type = type();
        if (accept(Ellipsis)) {
            prm->mods |= MParams;
            TypeNode* a = pool_.type(TF::Array, prm->type->pos);
            a->inner = prm->type;
            prm->type = a;
        }
        if (isWord("this")) error("parametro this esplicito non supportato");
        prm->sym = ident("il nome del parametro");
        prm->type = arraySuffix(prm->type);
        return prm;
    }
    std::vector<Node*> parameters() {
        std::vector<Node*> ps;
        expect(LParen);
        while (!isP(RParen)) {
            ps.push_back(parameter());
            if (ps.back()->mods & MParams) { if (!isP(RParen)) error("il parametro variadico (...) deve essere l'ultimo"); break; }
            if (!accept(Comma)) break;
        }
        expect(RParen);
        return ps;
    }
    // int a[] / int a[][]: dimensioni dopo il nome
    TypeNode* arraySuffix(TypeNode* t) {
        while (isP(LBracket) && isP(peek(), RBracket)) {
            p_ += 2;
            TypeNode* a = pool_.type(TF::Array, t->pos);
            a->inner = t;
            t = a;
        }
        return t;
    }

    // ------------------------------------------------------------ tipi
    TypeNode* type() {
        Depth guard(*this);
        skipAnnotations();
        TypeNode* t = pool_.type(TF::Named, cur().pos);
        if (cur().t != T::Ident) error("atteso un tipo" + near());
        if (primitive(cur())) {
            t->name = cur().sym;
            t->builtin = true;
            ++p_;
        } else {
            if (isWord("var") && !isP(peek(), Dot) && !isP(peek(), Lt)) { t->f = TF::Auto; t->name = cur().sym; ++p_; return t; }
            Sym s = ident("un tipo");
            while (true) {
                if (isP(Lt)) t->args = typeArgs();
                if (isP(Dot) && peek().t == T::Ident && !keyword(peek().sym)) {
                    if (!t->args.empty()) {
                        // Esterno<T>.Interno: tipo annidato di un generico
                        TypeNode* outer = pool_.type(TF::Named, t->pos);
                        *outer = *t;
                        outer->name = s;
                        t = pool_.type(TF::Named, t->pos);
                        t->inner = outer;
                        ++p_;
                        s = ident();
                        continue;
                    }
                    t->qual.push_back(s);
                    ++p_;
                    s = ident();
                    continue;
                }
                break;
            }
            t->name = s;
        }
        while (isP(LBracket) && isP(peek(), RBracket)) {
            p_ += 2;
            TypeNode* a = pool_.type(TF::Array, t->pos);
            a->inner = t;
            t = a;
        }
        return t;
    }
    std::vector<TypeNode*> typeArgs() {
        std::vector<TypeNode*> args;
        expect(Lt);
        if (isP(Gt)) {                                    // diamond <>
            TypeNode* d = pool_.type(TF::Named, cur().pos);
            d->name = syms_.intern("<>");
            args.push_back(d);
            ++p_;
            return args;
        }
        do {
            skipAnnotations();
            if (isP(Question)) {
                TypeNode* w = pool_.type(TF::Named, cur().pos);
                w->name = syms_.intern("?");
                ++p_;
                if (acceptWord("extends")) { w->inner = type(); w->rank = 1; }
                else if (acceptWord("super")) { w->inner = type(); w->rank = 2; }
                args.push_back(w);
            } else {
                args.push_back(type());
            }
        } while (accept(Comma));
        expect(Gt);
        return args;
    }
    // Analisi di prova: il token corrente inizia "Tipo nome"?
    bool tryTypeThenName(TypeNode** out = nullptr) {
        const std::size_t save = p_;
        const std::size_t mark = splits_.size();
        try {
            TypeNode* t = type();
            if (cur().t == T::Ident && !keyword(cur().sym) && !isWord("instanceof")) {
                if (out) { *out = t; return true; }
                p_ = save;
                restoreSplits(mark);
                return true;
            }
        } catch (const Error&) {}
        p_ = save;
        restoreSplits(mark);
        return false;
    }
    void restoreSplits(std::size_t mark) {
        while (splits_.size() > mark) { toks_[splits_.back().first].p = splits_.back().second; splits_.pop_back(); }
    }
    // "<" dopo un nome apre argomenti di tipo (in un'espressione: Classe<T>::new, metodo generico)?
    bool genericArgsAhead() const {
        int depth = 0;
        std::size_t q = p_;
        for (; q < toks_.size() && toks_[q].t != T::End; ++q) {
            const Token& t = toks_[q];
            if (isP(t, Lt)) { ++depth; continue; }
            if (isP(t, Gt)) { if (--depth == 0) break; continue; }
            if (isP(t, Shr)) { depth -= 2; if (depth <= 0) break; continue; }
            if (isP(t, UShr)) { depth -= 3; if (depth <= 0) break; continue; }
            if (t.t == T::Ident || isP(t, Comma) || isP(t, Dot) || isP(t, LBracket) || isP(t, RBracket) || isP(t, Question) || isP(t, Amp)) continue;
            return false;
        }
        if (q >= toks_.size() || toks_[q].t == T::End) return false;
        return isP(toks_[q + 1], Scope);
    }

    // ------------------------------------------------------------ istruzioni
    Node* block() {
        Depth guard(*this);
        Node* b = pool_.node(K::Block, cur().pos);
        expect(LBrace);
        while (!isP(RBrace)) {
            if (atEnd()) fail("manca '}' alla fine del blocco", b->pos);
            b->list.push_back(statement());
        }
        ++p_;
        return b;
    }
    Node* variableInit() {
        if (isP(LBrace)) return arrayInit();
        return expression();
    }
    Node* arrayInit() {
        Depth guard(*this);
        Node* n = pool_.node(K::InitList, cur().pos);
        expect(LBrace);
        while (!isP(RBrace)) {
            n->list.push_back(isP(LBrace) ? arrayInit() : expression());
            if (!accept(Comma)) break;
        }
        expect(RBrace);
        return n;
    }
    Node* localDecl(TypeNode* t, Pos at, std::uint32_t mods) {
        Node* v = pool_.node(K::VarDecl, at);
        v->mods = mods;
        do {
            Node* d = pool_.node(K::Declarator, cur().pos);
            d->sym = ident("il nome della variabile");
            d->type = arraySuffix(t);
            d->mods = mods;
            if (accept(Assign)) { d->op = 1; d->a = variableInit(); }
            else if (t->f == TF::Auto) error("var vuole un valore iniziale");
            v->list.push_back(d);
        } while (accept(Comma));
        return v;
    }
    Node* statement() {
        Depth guard(*this);
        const Pos at = cur().pos;
        if (isP(LBrace)) return block();
        if (accept(Semi)) return pool_.node(K::Empty, at);
        if (isP(At)) {
            const std::size_t save = p_;
            skipAnnotations();
            if (!startsTypeDecl() && !(cur().t == T::Ident)) { p_ = save; error("annotazione fuori posto"); }
        }
        if (cur().t == T::Ident) {
            const std::string w = syms_[cur().sym];
            if (w == "if") {
                ++p_;
                Node* n = pool_.node(K::If, at);
                expect(LParen); n->a = expression(); expect(RParen);
                n->b = statement();
                if (acceptWord("else")) n->c = statement();
                return n;
            }
            if (w == "while") { ++p_; Node* n = pool_.node(K::While, at); expect(LParen); n->a = expression(); expect(RParen); n->b = statement(); return n; }
            if (w == "do") { ++p_; Node* n = pool_.node(K::DoWhile, at); n->b = statement(); if (!acceptWord("while")) error("atteso while"); expect(LParen); n->a = expression(); expect(RParen); expect(Semi); return n; }
            if (w == "for") return forStmt();
            if (w == "switch") { Node* n = switchConstruct(false); return n; }
            if (w == "break" || w == "continue") {
                ++p_;
                Node* n = pool_.node(w == "break" ? K::Break : K::Continue, at);
                if (cur().t == T::Ident && !keyword(cur().sym)) n->sym = ident();
                expect(Semi);
                return n;
            }
            if (w == "return") { ++p_; Node* n = pool_.node(K::Return, at); if (!isP(Semi)) n->a = expression(); expect(Semi); return n; }
            if (w == "throw") { ++p_; Node* n = pool_.node(K::Throw, at); n->a = expression(); expect(Semi); return n; }
            if (w == "try") return tryStmt();
            if (w == "yield" && switchExprDepth_ > 0 && !isP(peek(), Assign) && !isP(peek(), Dot) && !isP(peek(), LBracket) &&
                !isP(peek(), PlusPlus) && !isP(peek(), MinusMinus) && !isP(peek(), PlusEq) && !isP(peek(), MinusEq)) {
                ++p_;
                Node* n = pool_.node(K::Yield, at);
                n->a = expression();
                expect(Semi);
                return n;
            }
            if (w == "assert") {
                // analizzato e non eseguito (come il JDK senza -ea)
                ++p_;
                Node* n = pool_.node(K::Empty, at);
                n->a = expression();
                if (accept(Colon)) n->b = expression();
                expect(Semi);
                n->op = 1;
                return n;
            }
            if (w == "synchronized") error("synchronized (thread) non supportato");
            if (w == "goto" || w == "const") error(w + " non esiste in Java");
            if (w == "class" || w == "interface" || w == "enum" || (w == "record" && peek().t == T::Ident && isP(peek(2), LParen)) ||
                ((w == "final" || w == "abstract" || w == "static") && startsTypeDecl())) {
                if (classStack_.empty()) error("classe locale fuori da una classe");
                Node* c = typeDecl(classStack_.back(), false);
                Node* lc = c->k == K::Template ? c->a : c;
                if (lc->op != 0) error("solo le classi locali sono supportate (non enum, interface o record locali)");
                lc->ival = 1;                             // classe locale
                return c;
            }
            if (isP(peek(), Colon) && !keyword(cur().sym)) {
                Node* n = pool_.node(K::Label, at);
                n->sym = cur().sym;
                p_ += 2;
                n->a = statement();
                return n;
            }
            if (w == "final") {
                ++p_;
                (void)modifiers();
                TypeNode* t = type();
                Node* v = localDecl(t, at, MFinal);
                expect(Semi);
                return v;
            }
            // dichiarazione locale?
            TypeNode* t = nullptr;
            if (tryTypeThenName(&t)) {
                Node* v = localDecl(t, at, 0);
                expect(Semi);
                return v;
            }
        }
        Node* e = pool_.node(K::ExprStmt, at);
        e->a = expression();
        if (!statementExpression(e->a)) fail("questa espressione non e' un'istruzione", e->a->pos);
        expect(Semi);
        return e;
    }
    // Java ammette come istruzione solo assegnazioni, ++/--, chiamate e new.
    static bool statementExpression(const Node* e) {
        switch (e->k) {
        case K::Assign: case K::PreInc: case K::PreDec: case K::PostInc: case K::PostDec: case K::Call: case K::New: return true;
        case K::Switch: return false;
        default: return false;
        }
    }
    Node* forStmt() {
        const Pos at = cur().pos;
        ++p_;
        expect(LParen);
        // for-each: for (Tipo x : espressione)
        {
            const std::size_t save = p_;
            const std::size_t mark = splits_.size();
            std::uint32_t mods = 0;
            if (isWord("final") || isP(At)) mods = modifiers() & MFinal;
            TypeNode* t = nullptr;
            if (tryTypeThenName(&t) && isP(peek(), Colon)) {
                Node* n = pool_.node(K::ForEach, at);
                Node* d = pool_.node(K::Declarator, cur().pos);
                d->type = t;
                d->sym = ident("il nome della variabile del for");
                d->mods = mods;
                n->a = d;
                expect(Colon);
                n->b = expression();
                expect(RParen);
                n->c = statement();
                return n;
            }
            p_ = save;
            restoreSplits(mark);
        }
        Node* n = pool_.node(K::For, at);
        if (!accept(Semi)) {
            std::uint32_t mods = 0;
            if (isWord("final") || isP(At)) mods = modifiers() & MFinal;
            TypeNode* t = nullptr;
            if (tryTypeThenName(&t)) n->a = localDecl(t, cur().pos, mods);
            else {
                Node* e = pool_.node(K::ExprStmt, cur().pos);
                e->a = expression();
                while (accept(Comma)) { Node* c = pool_.node(K::Comma, cur().pos); c->a = e->a; c->b = expression(); e->a = c; }
                n->a = e;
            }
            expect(Semi);
        }
        if (!isP(Semi)) n->b = expression();
        expect(Semi);
        if (!isP(RParen)) {
            n->c = expression();
            while (accept(Comma)) { Node* c = pool_.node(K::Comma, cur().pos); c->a = n->c; c->b = expression(); n->c = c; }
        }
        expect(RParen);
        n->d = statement();
        return n;
    }
    // switch (istruzione o espressione), classico con ':' o con le frecce.
    Node* switchConstruct(bool asExpression) {
        const Pos at = cur().pos;
        ++p_;
        Node* n = pool_.node(K::Switch, at);
        expect(LParen); n->a = expression(); expect(RParen);
        Node* body = pool_.node(K::Block, cur().pos);
        expect(LBrace);
        if (asExpression) ++switchExprDepth_;
        int form = -1;                                    // 0 classico, 2 frecce
        while (!isP(RBrace)) {
            if (atEnd()) fail("manca '}' dello switch", at);
            if (isWord("case") || (isWord("default") && (isP(peek(), Colon) || isP(peek(), Arrow)))) {
                const Pos cp = cur().pos;
                std::vector<Node*> labels;
                if (acceptWord("default")) labels.push_back(pool_.node(K::Case, cp));
                else {
                    ++p_;
                    do {
                        if (isWord("null")) error("case null non supportato (Java 21)");
                        if (isWord("default")) { ++p_; labels.push_back(pool_.node(K::Case, cp)); continue; }
                        Node* c = pool_.node(K::Case, cur().pos);
                        if ((primitive(cur()) || cur().t == T::Ident) && peek().t == T::Ident && !isP(peek(), Arrow)) error("pattern nei case non supportati (Java 21)");
                        c->a = conditional();
                        labels.push_back(c);
                    } while (accept(Comma));
                }
                const bool arrow = isP(Arrow);
                if (!arrow && !isP(Colon)) error("attesi ':' o '->' dopo case");
                const int f = arrow ? 2 : 0;
                if (form >= 0 && form != f) error("uno switch non puo' mescolare 'case :' e 'case ->'");
                form = f;
                ++p_;
                for (Node* l : labels) body->list.push_back(l);
                if (arrow) {
                    // un'espressione, un blocco o throw
                    Node* armStmt = nullptr;
                    if (isP(LBrace)) armStmt = block();
                    else if (isWord("throw")) armStmt = statement();
                    else {
                        Node* e = expression();
                        expect(Semi);
                        if (asExpression) { armStmt = pool_.node(K::Yield, e->pos); armStmt->a = e; }
                        else {
                            if (!statementExpression(e)) fail("questa espressione non e' un'istruzione", e->pos);
                            armStmt = pool_.node(K::ExprStmt, e->pos);
                            armStmt->a = e;
                        }
                    }
                    body->list.push_back(armStmt);
                    if (!asExpression) body->list.push_back(pool_.node(K::Break, armStmt->pos));
                }
                continue;
            }
            if (form == 2) error("dopo 'case ->' serve un altro case");
            if (form < 0) error("atteso case o default");
            body->list.push_back(statement());
        }
        ++p_;
        if (asExpression) --switchExprDepth_;
        n->b = body;
        n->op = static_cast<std::uint8_t>(form < 0 ? 0 : form);
        n->ival = asExpression ? 1 : 0;
        return n;
    }
    Node* tryStmt() {
        const Pos at = cur().pos;
        ++p_;
        Node* n = pool_.node(K::Try, at);
        if (accept(LParen)) {
            // try-with-resources: using annidati (chiusi in ordine inverso, prima di catch e finally)
            std::vector<Node*> res;
            while (!isP(RParen)) {
                const Pos rp = cur().pos;
                Node* u = pool_.node(K::UsingStmt, rp);
                u->op = 2;                                // close() di Java
                std::uint32_t mods = 0;
                if (isWord("final") || isP(At)) mods = modifiers() & MFinal;
                TypeNode* t = nullptr;
                if (tryTypeThenName(&t)) {
                    Node* v = pool_.node(K::VarDecl, rp);
                    Node* d = pool_.node(K::Declarator, cur().pos);
                    d->sym = ident("il nome della risorsa");
                    d->type = t;
                    d->mods = mods | MFinal;
                    expect(Assign);
                    d->op = 1;
                    d->a = expression();
                    v->list.push_back(d);
                    u->a = v;
                } else {
                    u->a = expression();                  // risorsa gia' dichiarata (Java 9)
                    if (u->a->k != K::Name && u->a->k != K::Member) error("risorsa del try: una dichiarazione o una variabile");
                }
                res.push_back(u);
                if (!accept(Semi)) break;
            }
            expect(RParen);
            if (res.empty()) error("try () senza risorse");
            Node* body = block();
            for (std::size_t i = res.size(); i-- > 0;) { res[i]->b = body; body = res[i]; }
            Node* wrap = pool_.node(K::Block, at);
            wrap->list.push_back(body);
            n->a = wrap;
            catches(n);
            if (n->list.empty() && !n->b) return wrap;
            return n;
        }
        n->a = block();
        catches(n);
        if (n->list.empty() && !n->b) error("try senza catch ne' finally");
        return n;
    }
    void catches(Node* n) {
        while (isWord("catch")) {
            const Pos cp = cur().pos;
            ++p_;
            expect(LParen);
            (void)modifiers();
            std::vector<TypeNode*> types;
            types.push_back(type());
            while (accept(Pipe)) types.push_back(type());
            const Sym name = ident("il nome dell'eccezione");
            expect(RParen);
            Node* body = block();
            for (TypeNode* t : types) {
                Node* c = pool_.node(K::Catch, cp);
                c->type = t;
                c->sym = name;
                c->a = body;
                c->op = types.size() > 1 ? 1 : 0;
                n->list.push_back(c);
            }
        }
        if (acceptWord("finally")) n->b = block();
    }

    // ------------------------------------------------------------ espressioni
    Node* expression() {
        Depth guard(*this);
        // lambda: x -> ..., (a, b) -> ..., () -> ..., (int a, int b) -> ...
        if (cur().t == T::Ident && isP(peek(), Arrow) && !keyword(cur().sym)) return lambda();
        if (isP(LParen) && lambdaAhead()) return lambda();
        Node* l = conditional();
        if (cur().t == T::Punct) {
            const P p = cur().p;
            if (p == Assign || p == PlusEq || p == MinusEq || p == StarEq || p == SlashEq || p == PercentEq || p == AmpEq ||
                p == PipeEq || p == CaretEq || p == ShlEq || p == ShrEq || p == UShrEq) {
                Node* a = pool_.node(K::Assign, cur().pos);
                a->op = p;
                ++p_;
                a->a = l;
                a->b = expression();
                return a;
            }
        }
        return l;
    }
    bool lambdaAhead() const {
        int depth = 0;
        for (std::size_t q = p_; q < toks_.size() && toks_[q].t != T::End; ++q) {
            if (isP(toks_[q], LParen)) ++depth;
            else if (isP(toks_[q], RParen)) { if (--depth == 0) return isP(toks_[q + 1], Arrow); }
            else if (isP(toks_[q], Semi) || isP(toks_[q], LBrace)) return false;
        }
        return false;
    }
    Node* lambda() {
        Node* n = pool_.node(K::Lambda, cur().pos);
        if (cur().t == T::Ident) {
            Node* prm = pool_.node(K::Param, cur().pos);
            prm->sym = ident();
            n->list.push_back(prm);
        } else {
            expect(LParen);
            while (!isP(RParen)) {
                Node* prm = pool_.node(K::Param, cur().pos);
                (void)modifiers();
                if (cur().t == T::Ident && (isP(peek(), Comma) || isP(peek(), RParen))) prm->sym = ident();
                else {
                    prm->type = type();
                    if (prm->type->f == TF::Auto) prm->type = nullptr;
                    prm->sym = ident();
                }
                n->list.push_back(prm);
                if (!accept(Comma)) break;
            }
            expect(RParen);
        }
        expect(Arrow);
        const int saveSwitch = switchExprDepth_;
        switchExprDepth_ = 0;
        if (isP(LBrace)) n->b = block();
        else {
            Node* b = pool_.node(K::Block, cur().pos);
            Node* r = pool_.node(K::Return, cur().pos);
            r->a = expression();
            r->op = 1;                                    // corpo d'espressione: anche void
            b->list.push_back(r);
            n->b = b;
            n->op = 1;
        }
        switchExprDepth_ = saveSwitch;
        n->flags = 1;                                     // Java: cattura per valore (effettivamente final)
        return n;
    }
    Node* conditional() {
        Depth guard(*this);
        Node* c = binary(1);
        if (isP(Question)) {
            Node* n = pool_.node(K::Cond, cur().pos);
            ++p_;
            n->a = c;
            n->b = isP(LParen) && lambdaAhead() ? lambda() : (cur().t == T::Ident && isP(peek(), Arrow)) ? lambda() : conditionalOrAssign();
            expect(Colon);
            n->c = (isP(LParen) && lambdaAhead()) || (cur().t == T::Ident && isP(peek(), Arrow)) ? lambda() : conditional();
            return n;
        }
        return c;
    }
    Node* conditionalOrAssign() { return expression(); }
    static int precOf(P p) {
        switch (p) {
        case OrOr: return 1; case AndAnd: return 2; case Pipe: return 3; case Caret: return 4; case Amp: return 5;
        case EqEq: case Ne: return 6; case Lt: case Gt: case Le: case Ge: return 7; case Shl: case Shr: case UShr: return 8;
        case Plus: case Minus: return 9; case Star: case Slash: case Percent: return 10;
        default: return -1;
        }
    }
    Node* binary(int minPrec) {
        Node* l = unary();
        while (true) {
            if (minPrec <= 7 && isWord("instanceof")) {
                Node* n = pool_.node(K::Is, cur().pos);
                ++p_;
                n->a = l;
                const bool fin = acceptWord("final");
                n->type = type();
                if (isP(LParen)) error("modelli dei record non supportati (Java 21)");
                if (cur().t == T::Ident && !keyword(cur().sym) && !isWord("instanceof")) n->sym = ident();
                else if (fin) error("atteso il nome della variabile del modello");
                l = n;
                continue;
            }
            if (cur().t != T::Punct) break;
            const P p = cur().p;
            const int pr = precOf(p);
            if (pr < 0 || pr < minPrec) break;
            Node* n = pool_.node(K::Binary, cur().pos);
            ++p_;
            n->op = p;
            n->a = l;
            Depth guard(*this);
            n->b = binary(pr + 1);
            l = n;
        }
        return l;
    }
    // (Tipo) espressione? Tipo primitivo: qualsiasi espressione unaria;
    // tipo riferimento: solo se segue un'espressione che non inizia con + o -.
    bool castAhead() const {
        const Token& n = peek();
        if (n.t != T::Ident) return false;
        std::size_t q = p_ + 1;
        const bool prim = primitive(n);
        int depth = 0;
        for (; q < toks_.size() && toks_[q].t != T::End; ++q) {
            const Token& t = toks_[q];
            if (isP(t, Lt)) { ++depth; continue; }
            if (isP(t, Gt)) { --depth; continue; }
            if (isP(t, Shr)) { depth -= 2; continue; }
            if (isP(t, UShr)) { depth -= 3; continue; }
            if (isP(t, RParen) && depth <= 0) break;
            if (t.t == T::Ident || isP(t, Dot) || isP(t, Comma) || isP(t, LBracket) || isP(t, RBracket) || isP(t, Question) || isP(t, Amp)) {
                if (isP(t, LBracket) && !isP(toks_[q + 1], RBracket)) return false;
                if (t.t == T::Ident && depth <= 0 && q > p_ + 1 && toks_[q - 1].t == T::Ident) return false;   // (a b)
                continue;
            }
            return false;
        }
        if (q + 1 >= toks_.size() || !isP(toks_[q], RParen) || depth > 0) return false;
        const Token& after = toks_[q + 1];
        if (prim) {
            // (int) da solo, (int)) ...: non e' un cast
            return !(isP(after, RParen) || isP(after, Semi) || isP(after, Comma) || after.t == T::End);
        }
        if (after.t == T::Ident) return !isWord(after, "instanceof");
        return after.t == T::Int || after.t == T::Float || after.t == T::Str || after.t == T::Char || isP(after, LParen) ||
               isP(after, Bang) || isP(after, Tilde);
    }
    Node* unary() {
        Depth guard(*this);
        const Pos at = cur().pos;
        if (cur().t == T::Punct) {
            switch (cur().p) {
            case PlusPlus: { ++p_; Node* n = pool_.node(K::PreInc, at); n->a = unary(); return n; }
            case MinusMinus: { ++p_; Node* n = pool_.node(K::PreDec, at); n->a = unary(); return n; }
            case Plus: case Minus: case Bang: case Tilde: { Node* n = pool_.node(K::Unary, at); n->op = cur().p; ++p_; n->a = unary(); return n; }
            case LParen:
                if (castAhead()) {
                    ++p_;
                    Node* n = pool_.node(K::Cast, at);
                    n->type = type();
                    if (accept(Amp)) { (void)type(); while (accept(Amp)) (void)type(); }   // (A & B): il primo tipo
                    expect(RParen);
                    if ((isP(LParen) && lambdaAhead()) || (cur().t == T::Ident && isP(peek(), Arrow))) n->a = lambda();
                    else n->a = unary();
                    return n;
                }
                break;
            default: break;
            }
        }
        return postfix(primary());
    }
    std::vector<Node*> arguments() {
        std::vector<Node*> args;
        expect(LParen);
        while (!isP(RParen)) {
            args.push_back(expression());
            if (!accept(Comma)) break;
        }
        expect(RParen);
        return args;
    }
    Node* primary() {
        Depth guard(*this);
        const Token& t = cur();
        const Pos at = t.pos;
        switch (t.t) {
        case T::Int: { Node* n = pool_.node(K::IntLit, at); n->ival = t.i; n->op = t.flags; ++p_; return n; }
        case T::Float: { Node* n = pool_.node(K::FloatLit, at); n->dval = t.d; n->op = t.flags; ++p_; return n; }
        case T::Char: { Node* n = pool_.node(K::CharLit, at); n->ival = t.i; ++p_; return n; }
        case T::Str: {
            Node* n = pool_.node(K::StrLit, at);
            unit_.strings.push_back(lx_.strings[t.str]);
            n->str = static_cast<std::uint32_t>(unit_.strings.size() - 1);
            n->flags = 1;
            ++p_;
            return n;
        }
        case T::Punct:
            if (t.p == LParen) { ++p_; Node* e = expression(); expect(RParen); return e; }
            break;
        case T::Ident: {
            const std::string w = syms_[t.sym];
            if (w == "true" || w == "false") { Node* n = pool_.node(K::BoolLit, at); n->ival = w == "true"; ++p_; return n; }
            if (w == "null") { ++p_; return pool_.node(K::NullLit, at); }
            if (w == "this") {
                ++p_;
                if (isP(LParen)) error("this(...) va all'inizio di un costruttore");
                return pool_.node(K::This, at);
            }
            if (w == "super") {
                ++p_;
                if (isP(LParen)) error("super(...) va all'inizio di un costruttore");
                if (isP(Scope)) { Node* b = pool_.node(K::Base, at); return b; }
                if (!isP(Dot)) error("atteso super.metodo() o super.campo");
                return pool_.node(K::Base, at);
            }
            if (w == "new") return newExpr(nullptr);
            if (w == "switch") return switchConstruct(true);
            if (primitive(t)) {
                // int[]::new, int.class: non supportati; Integer.parseInt usa i nomi delle classi
                Node* n = pool_.node(K::TypeExpr, at);
                n->type = pool_.type(TF::Named, at);
                n->type->name = t.sym;
                n->type->builtin = true;
                ++p_;
                if (isP(Dot) && isWord(peek(), "class")) error("letterali di classe (int.class) non supportati");
                if (isP(LBracket)) error("riferimenti come int[]::new non supportati");
                return n;
            }
            if (keyword(t.sym)) error("'" + w + "' non atteso qui");
            Node* n = pool_.node(K::Name, at);
            n->sym = t.sym;
            ++p_;
            if (isP(Lt) && genericArgsAhead()) {
                // Classe<T>::new / Classe<T>::metodo
                const std::size_t save = p_;
                try { n->targs = typeArgs(); } catch (const Error&) { p_ = save; n->targs.clear(); }
            }
            if (isP(LBracket) && isP(peek(), RBracket)) error("riferimenti come Tipo[]::new non supportati");
            return n;
        }
        default: break;
        }
        error("attesa un'espressione" + near());
    }
    // new Tipo(...) [corpo anonimo] / new Tipo[n][m] / new Tipo[] {...}; outer: esterno.new Interna()
    Node* newExpr(Node* outer) {
        const Pos at = cur().pos;
        ++p_;
        if (isP(Lt)) error("argomenti di tipo espliciti del costruttore non supportati");
        skipAnnotations();
        TypeNode* t = pool_.type(TF::Named, cur().pos);
        if (primitive(cur())) { t->name = cur().sym; t->builtin = true; ++p_; }
        else {
            Sym s = ident("un tipo");
            while (true) {
                if (isP(Lt)) t->args = typeArgs();
                if (isP(Dot) && peek().t == T::Ident) {
                    if (!t->args.empty()) {
                        TypeNode* o = pool_.type(TF::Named, t->pos);
                        *o = *t;
                        o->name = s;
                        t = pool_.type(TF::Named, t->pos);
                        t->inner = o;
                        ++p_;
                        s = ident();
                        continue;
                    }
                    t->qual.push_back(s); ++p_; s = ident(); continue;
                }
                break;
            }
            t->name = s;
        }
        if (isP(LBracket)) {
            if (outer) error("esterno.new con un array");
            Node* n = pool_.node(K::NewArray, at);
            n->op = 1;                                    // array di Java (annidati)
            if (isP(peek(), RBracket)) {
                // new int[] {..} / new int[][] {..}: tipo dell'elemento piu' esterno
                p_ += 2;
                std::size_t dims = 1;
                while (isP(LBracket) && isP(peek(), RBracket)) { p_ += 2; ++dims; }
                for (std::size_t k = 1; k < dims; ++k) { TypeNode* a = pool_.type(TF::Array, t->pos); a->inner = t; t = a; }
                n->type = t;
                n->ival = 1;
                if (!isP(LBrace)) error("new Tipo[] vuole la dimensione o l'inizializzatore { ... }");
                n->a = arrayInit();
                return n;
            }
            while (isP(LBracket) && !isP(peek(), RBracket)) {
                ++p_;
                n->list.push_back(expression());
                expect(RBracket);
            }
            std::size_t extra = 0;
            while (isP(LBracket) && isP(peek(), RBracket)) { p_ += 2; ++extra; }
            for (std::size_t k = 0; k < extra; ++k) { TypeNode* a = pool_.type(TF::Array, t->pos); a->inner = t; t = a; }
            // tipo dell'elemento dell'array piu' esterno: le dimensioni date meno una
            for (std::size_t k = 1; k < n->list.size(); ++k) { TypeNode* a = pool_.type(TF::Array, t->pos); a->inner = t; t = a; }
            n->type = t;
            n->ival = static_cast<std::int64_t>(n->list.size());
            if (isP(LBrace)) error("new Tipo[n] con un inizializzatore: togli la dimensione");
            return n;
        }
        Node* n = pool_.node(K::New, at);
        n->type = t;
        n->a = outer;
        if (!isP(LParen)) error("atteso ( dopo il tipo di new");
        n->list = arguments();
        if (isP(LBrace)) {
            // classe anonima
            Node* c = pool_.node(K::Class, cur().pos);
            c->op = 0;
            c->sym = 0;
            c->mods = MFinal;
            classStack_.push_back(c);
            const int saveSwitch = switchExprDepth_;
            switchExprDepth_ = 0;
            classBody(c);
            switchExprDepth_ = saveSwitch;
            classStack_.pop_back();
            n->b = c;
        }
        return n;
    }
    Node* postfix(Node* e) {
        while (true) {
            Depth guard(*this);
            const Pos at = cur().pos;
            if (isP(LParen)) {
                if (e->k != K::Name && e->k != K::Member) error("chiamata di qualcosa che non e' un metodo");
                Node* c = pool_.node(K::Call, at);
                c->a = e;
                c->list = arguments();
                e = c;
                continue;
            }
            if (isP(LBracket)) {
                ++p_;
                Node* ix = pool_.node(K::Index, at);
                ix->a = e;
                ix->list.push_back(expression());
                expect(RBracket);
                e = ix;
                continue;
            }
            if (isP(Dot)) {
                ++p_;
                if (isWord("new")) { e = newExpr(e); continue; }
                if (isWord("this")) {
                    // Esterna.this
                    ++p_;
                    Node* th = pool_.node(K::This, at);
                    th->sym = e->k == K::Name ? e->sym : e->k == K::Member ? e->sym : 0;
                    if (!th->sym) error("atteso Classe.this");
                    e = th;
                    continue;
                }
                if (isWord("class")) error("letterali di classe (Tipo.class) non supportati");
                if (isWord("super")) {
                    // Interfaccia.super.metodo(): il metodo default di quell'interfaccia
                    ++p_;
                    Node* sp = pool_.node(K::Base, at);
                    sp->sym = e->k == K::Name || e->k == K::Member ? e->sym : 0;
                    if (!sp->sym) error("atteso Interfaccia.super");
                    if (!isP(Dot)) error("Interfaccia.super vuole .metodo(...)");
                    e = sp;
                    continue;
                }
                std::vector<TypeNode*> explicitArgs;
                if (isP(Lt)) {
                    // obj.<T>m(...), Classe.<K, V>m(...): argomenti di tipo espliciti del metodo generico
                    explicitArgs = typeArgs();
                    if (!(cur().t == T::Ident && isP(peek(), LParen))) error("argomenti di tipo espliciti: attesa la chiamata di un metodo");
                }
                Node* m = pool_.node(K::Member, at);
                m->a = e;
                m->sym = ident("il nome di un membro");
                m->targs = explicitArgs;
                e = m;
                continue;
            }
            if (isP(Scope)) {
                ++p_;
                Node* r = pool_.node(K::MethodRef, at);
                r->a = e;
                if (acceptWord("new")) r->sym = syms_.intern("new");
                else r->sym = ident("il nome del metodo");
                e = r;
                continue;
            }
            if (isP(PlusPlus)) { ++p_; Node* n = pool_.node(K::PostInc, at); n->a = e; e = n; continue; }
            if (isP(MinusMinus)) { ++p_; Node* n = pool_.node(K::PostDec, at); n->a = e; e = n; continue; }
            return e;
        }
    }

    const Lexed& lx_;
    std::vector<Token> toks_;
    Unit& unit_;
    ParseContext& ctx_;
    Symbols& syms_;
    NodePool& pool_;
    std::size_t p_{0};
    int depth_{0};
    std::size_t polls_{0};
    std::vector<Node*> classStack_;
    bool staticCtx_{false};
    bool override_{false};
    int switchExprDepth_{0};
    std::string package_;
    Node* compact_{nullptr};
    std::vector<std::pair<std::size_t, P>> splits_;
};

} // namespace

void parseJava(const Lexed& lexed, Unit& unit, ParseContext& ctx) {
    JavaParser p(lexed, lexed.tokens, unit, ctx);
    p.run();
}

} // namespace fx::prog::ast
