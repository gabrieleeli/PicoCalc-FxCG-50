#pragma once
// Analisi e generazione delle istruzioni (v1.20.0): interno del compilatore,
// diviso in program_compile.cpp (tipi, namespace, classi, template, funzioni),
// program_compile_stmt.cpp (istruzioni) e program_compile_expr.cpp
// (espressioni, chiamate, overload, conversioni). Lo stesso analizzatore
// serve C, C++ e C# (e Java dalla v1.21.0): le differenze di linguaggio sono
// regole (conversioni ammesse, promozioni, ricerca dei nomi), non codice
// separato. Ricorsione sull'albero limitata dalla profondita' del parser.
#include "program_ast.hpp"
#include "program_natives.hpp"
#include <list>
#include <type_traits>
#include <functional>
#include <map>
#include <memory>
#include <set>
#include <string>
#include <unordered_map>
#include <unordered_set>
#include <vector>

namespace fx::prog {

struct TemplateDef {
    ast::Node* node{nullptr};                 // K::Template
    std::string qualified;                    // nome con i namespace
    std::vector<std::string> nsPath;          // namespace della dichiarazione
    ClassInfo* owner{nullptr};                // template membro
    Dialect lang{Dialect::Cpp};
    std::int32_t library{-1};
    std::uint16_t unitIndex{0};
    std::map<std::string, ClassInfo*> classes;     // istanze di classe per argomenti
    std::map<std::string, std::vector<Function*>> functions;   // istanze di funzione
    std::vector<ast::Node*> outOfClass;       // definizioni fuori dalla classe (Pila<T>::f)
    ClassInfo* javaErased{nullptr};           // Java: la prima istanza, la classe dopo la cancellazione
};
struct GlobalVar {
    std::string name;
    TypeP type{nullptr};
    std::int32_t slot{-1};
    bool isConst{false};
    bool hasConstValue{false};
    Value constValue;                         // costanti di compilazione (enum, const int)
    ClassInfo* owner{nullptr};                // campo static: classe che lo dichiara
    bool javaConst{false};                    // Java: variabile costante (final con espressione costante, JLS 4.12.4)
    ast::Node* constInit{nullptr};            // Java: la sua espressione (stringhe costanti, JLS 15.29)
    std::uint16_t constUnit{0};
};
struct OverloadSet;
// Voce di un namespace (o della radice).
struct NsEntry {
    enum Kind : std::uint8_t { None, Class, Template, Functions, Global, Typedef, Namespace, EnumConst, NativeType } kind{None};
    ClassInfo* cls{nullptr};
    TemplateDef* tmpl{nullptr};
    std::vector<Function*> fns;
    std::vector<TemplateDef*> fnTemplates;
    GlobalVar* global{nullptr};
    TypeP type{nullptr};
    struct Namespace* ns{nullptr};
    std::int64_t enumValue{0};
    const NativeTypeEntry* native{nullptr};
};
struct Namespace {
    std::string name;                         // qualificato ("geo::piano", "Demo.Utili")
    Namespace* parent{nullptr};
    std::unordered_map<std::string, NsEntry> members;
    std::vector<Namespace*> usings;           // using namespace
    std::vector<std::unique_ptr<Namespace>> children;
};

// Variabile locale durante la compilazione.
struct LocalVar {
    std::string name;
    TypeP type{nullptr};
    std::int32_t slot{-1};
    bool boxed{false};                        // catturata da una lambda di C# (Box)
    bool isRef{false};                        // riferimento C++ / ref C#: lo slot contiene un puntatore
    bool isConst{false};
    bool needsKill{false};                    // oggetto per valore da liberare all'uscita
    bool needsDtor{false};                    // C++: distruttore all'uscita
    bool moved{false};                        // restituito per valore (nessun distruttore)
    std::int32_t infoIndex{-1};               // in Function::locals
    std::int32_t global{-1};                  // static locale: slot globale (alias)
    bool hasConstValue{false};
    Value constValue;
    ast::Node* constInit{nullptr};            // Java: variabile final con un'espressione costante (stringhe)
    bool unassigned{false};                   // Java: dichiarata senza valore e non ancora assegnata (javac: might not have been initialized)
    bool hasInit{false};                      // Java: con il valore iniziale
    bool javaCaptured{false};                 // Java: usata da una lambda o da una classe locale/anonima
    std::int32_t assigns{0};                  // Java: assegnamenti dopo la dichiarazione (effettivamente final se 0, o 1 senza valore iniziale)
};
struct SwitchBuild {
    bool strings{false};
    ClassInfo* enumCls{nullptr};              // Java: switch su un enum (valori = ordinal)
    std::vector<std::pair<std::int64_t, std::int32_t>> cases;
    std::vector<std::pair<std::string, std::int32_t>> strCases;
    std::int32_t defaultTarget{-1};
};
struct BlockScope {
    // list: i LocalVar& restano validi quando se ne aggiungono altri (initVariable con uno switch-espressione,
    // un instanceof con il nome...) e lo spostamento non lancia (scopes_ si rialloca spostando, non copiando)
    std::list<LocalVar> vars;
    std::vector<std::pair<std::string, ClassInfo*>> localTypes;   // Java: classi locali del blocco
    std::int32_t cleanupStart{-1};            // prima istruzione coperta dal gestore dei distruttori
    bool transparent{false};
};
static_assert(std::is_nothrow_move_constructible<BlockScope>::value, "BlockScope deve spostarsi senza copiare i LocalVar");
// Destinazione di break/continue.
struct LoopCtx {
    std::vector<std::int32_t> breaks, continues;
    std::size_t scopeDepth{0};                // scope fuori dal ciclo
    std::int32_t finallyDepth{0};
    bool isSwitch{false};
    ast::Sym label{0};                        // Java: etichetta del ciclo
};
struct FinallyCtx {
    ast::Node* block{nullptr};                // corpo del finally da copiare all'uscita
    std::size_t scopeDepth{0};
};

// Descrizione di un'espressione compilata (valore o luogo).
struct EV {
    enum Cat : std::uint8_t { RValue, Local, LocalBox, Global, Field, Elem, Elem2, Ptr, Prop, Indexer, Cap, Void, TypeName, FuncGroup, NsName } cat{RValue};
    TypeP type{nullptr};
    std::int32_t slot{0};                     // Local/Global/Field/Cap
    std::int32_t components{0};               // valori sulla pila per il luogo
    PropertyInfo* prop{nullptr};
    Function* getter{nullptr};
    Function* setter{nullptr};
    bool lvalue{false};
    bool temp{false};                         // oggetto nuovo (nessuna copia necessaria)
    bool isConst{false};
    bool isNull{false};                       // letterale null/NULL/nullptr
    bool isStringLit{false};
    bool hasConst{false};                     // costante di compilazione
    Value constValue;
    // gruppo di funzioni (nome di funzione non chiamato): candidati
    std::vector<Function*> fns;
    std::vector<std::int32_t> natives;
    std::vector<TemplateDef*> templates;
    bool hasReceiver{false};                  // metodo con il ricevente sulla pila
    bool superCall{false};                    // base.f() / Base::f(): chiamata non virtuale
    ClassInfo* typeCls{nullptr};              // TypeName: classe
    Namespace* ns{nullptr};                   // NsName
    LocalVar* local{nullptr};
    std::int32_t npe{-1};                     // Java: campo o array di un oggetto (Compiler::npeInfo_) per i messaggi
};

// Valori sulla pila che descrivono un luogo (oggetto, indice...).
inline std::int32_t componentsOf(const EV& e) {
    switch (e.cat) {
    case EV::Field: case EV::Ptr: return 1;
    case EV::Elem: return 2;
    case EV::Elem2: return 3;
    case EV::Prop: return e.prop && e.prop->isStatic ? 0 : 1;
    case EV::Indexer: return e.components;
    default: return 0;
    }
}

class Compiler {
public:
    Compiler(Program& prog, std::vector<ast::Unit>& units, ast::Symbols& syms, ast::NodePool& pool, std::function<void()> poll);
    void run();

    // ------------------------------------------------------------ tipi (program_compile.cpp)
    TypeP intern(const TypeRef& t);
    TypeP prim(TK k);
    TypeP ptrTo(TypeP t);
    TypeP refTo(TypeP t);
    TypeP arrayOf(TypeP elem, std::int32_t size, std::uint8_t rank = 1);
    TypeP nativeOf(NK nk, std::vector<TypeP> args);
    TypeP funcOf(TypeP ret, std::vector<TypeP> params);
    TypeP nullableOf(TypeP t);
    TypeP classType(ClassInfo* c);
    TypeP stringType(Dialect d);
    TypeP charType(Dialect d) { return d == Dialect::C || d == Dialect::Cpp ? tChar8_ : tChar16_; }
    TypeP boolResult(Dialect d) { return d == Dialect::C ? tI32_ : tBool_; }
    TypeP sizeType() { return tU64_; }
    TypeP resolveType(ast::TypeNode* t, bool allowVoid = true);
    std::int64_t sizeOf(TypeP t, ast::Pos at);
    std::int64_t alignOf(TypeP t);
    bool isValueType(TypeP t) const;
    bool needsDtor(TypeP t) const;
    TypeP stripRef(TypeP t) const { return t && t->k == TK::Ref ? t->elem : t; }
    std::string typeName(TypeP t) const;

    // ------------------------------------------------------------ errori
    [[noreturn]] void error(const std::string& msg, ast::Pos at) const;
    // Per le funzioni che scendono nei tipi (campi, classi basi, conversioni) senza passare da expr() (R-46).
    void guardStack() const { if (ast::stackLow()) error("Stack ERROR: tipi troppo annidati", pos_); }
    [[noreturn]] void error(const std::string& msg, const ast::Node* n) const { error(msg, n ? n->pos : ast::Pos{}); }
    const std::string& name(ast::Sym s) const { return syms_[s]; }

    // ------------------------------------------------------------ dichiarazioni (program_compile.cpp)
    void declareUnit(ast::Unit& u, std::uint16_t unitIndex);
    void declareIn(Namespace* ns, ast::Node* n, ClassInfo* owner);
    ClassInfo* declareClass(Namespace* ns, ast::Node* n, ClassInfo* outer);
    void completeClass(ClassInfo* c);
    void layoutClass(ClassInfo* c);
    Function* declareFunction(Namespace* ns, ast::Node* n, ClassInfo* owner, bool friendFn = false);
    void compileBodies();
    void compileFunctionBody(Function* f, ast::Node* body, ast::Node* decl);
    ClassInfo* instantiateClass(TemplateDef* t, const std::vector<TypeP>& args, ast::Pos at);
    Function* instantiateFunction(TemplateDef* t, const std::vector<TypeP>& args, ast::Pos at);
    Namespace* namespaceFor(Namespace* from, const std::string& qualified, bool create);
    NsEntry* lookupScoped(Namespace* ns, const std::string& n);
    NsEntry* lookupGlobalName(const std::string& n, Namespace* from, ClassInfo* cls);
    ClassInfo* nativeClass(const std::string& qualified, Dialect d);
    ClassInfo* exceptionClass(Dialect d, const std::string& name);
    void setupNativeClasses();
    void setupEntry();
    std::string qualify(Namespace* ns, const std::string& n) const;

    // ------------------------------------------------------------ funzioni (program_compile_stmt.cpp)
    void beginFunction(Function* f);
    void endFunction();
    void statement(ast::Node* n);
    void block(ast::Node* n, bool newScope = true);
    void declareLocalVars(ast::Node* n);
    LocalVar& addLocal(const std::string& nm, TypeP t, ast::Pos at, bool boxed = false);
    LocalVar* findLocal(const std::string& nm, std::size_t* depth = nullptr);
    void pushScope(bool transparent = false);
    void popScope(bool emitCleanup = true);
    void emitScopeCleanup(BlockScope& s, const LocalVar* except = nullptr);
    void emitExitTo(std::size_t depth, std::int32_t finallyDepth);
    void ifStmt(ast::Node* n);
    void loopStmt(ast::Node* n);
    void forEachStmt(ast::Node* n);
    void switchStmt(ast::Node* n);
    void tryStmt(ast::Node* n);
    void returnStmt(ast::Node* n);
    void usingStmt(ast::Node* n);
    void initVariable(LocalVar& v, ast::Node* decl, ast::Pos at);
    void defaultInit(TypeP t, ast::Pos at);
    void zeroValue(TypeP t, ast::Pos at);
    void constructObject(ClassInfo* c, const std::vector<ast::Node*>& args, ast::Pos at, bool onStack);
    void initFromList(TypeP t, ast::Node* list, ast::Pos at);

    // ------------------------------------------------------------ espressioni (program_compile_expr.cpp)
    EV expr(ast::Node* n);
    TypeP rvalue(ast::Node* n, TypeP want = nullptr, bool explicitCast = false);
    void discard(ast::Node* n);
    void load(EV& e, ast::Pos at);
    void store(EV& e, bool keep, ast::Pos at);
    void convert(TypeP from, TypeP to, ast::Pos at, bool explicitCast = false, const EV* src = nullptr);
    int convCost(TypeP from, TypeP to, const EV* src) const;   // 0 esatta, 1 promozione, 2 conversione, -1 impossibile
    TypeP arithmetic(TypeP a, TypeP b, ast::Pos at);
    TypeP arithmetic(const EV& a, const EV& b, TypeP ta, TypeP tb, ast::Pos at);
    TypeP condition(ast::Node* n);
    EV name(ast::Node* n);
    EV member(ast::Node* n, bool arrow);
    EV scope(ast::Node* n);
    EV index(ast::Node* n);
    EV call(ast::Node* n);
    EV binary(ast::Node* n);
    EV unary(ast::Node* n);
    EV assign(ast::Node* n);
    EV incdec(ast::Node* n, bool pre, bool dec);
    EV cast(ast::Node* n);
    EV newExpr(ast::Node* n);
    EV lambda(ast::Node* n, TypeP want);
    EV interpolation(ast::Node* n);
    EV objInit(ast::Node* n);
    EV callFunction(Function* f, const std::vector<ast::Node*>& args, ast::Pos at, bool receiverOnStack, bool virtualCall, ClassInfo* via = nullptr);
    EV callNative(std::int32_t idx, const std::vector<ast::Node*>& args, ast::Pos at, bool receiverOnStack, TypeP receiver);
    EV callOverloads(const std::vector<Function*>& fns, const std::vector<std::int32_t>& natives, const std::vector<TemplateDef*>& tmpls,
                     const std::vector<ast::Node*>& args, const std::vector<TypeP>& targs, ast::Pos at, bool receiverOnStack, TypeP receiver,
                     bool superCall, const std::string& what);
    EV callValue(EV fnValue, const std::vector<ast::Node*>& args, ast::Pos at);
    bool operatorCall(ast::P op, ast::Node* a, ast::Node* b, ast::Pos at, EV& out);
    EV methodOn(EV& recv, const std::string& m, ast::Node* call, const std::vector<ast::Node*>* args, ast::Pos at);
    std::vector<TypeP> argTypesFor(const std::vector<ast::Node*>& args);
    TypeP parseSig(const char* sig, std::vector<TypeP>& params, bool& variadic, TypeP receiver, Dialect d, std::vector<bool>* refs = nullptr);
    void emitToString(TypeP t, ast::Pos at);
    void emitStringConcat(ast::Node* n);
    EV memberOfType(EV& base, TypeP t, const std::string& m, ast::Node* n);
    EV fieldOf(TypeP objType, const FieldInfo* f, ast::Pos at);
    const FieldInfo* findField(ClassInfo* c, const std::string& n, ClassInfo** owner = nullptr);
    PropertyInfo* findProperty(ClassInfo* c, const std::string& n, bool indexer = false);
    std::vector<Function*> findMethods(ClassInfo* c, const std::string& n, bool* found = nullptr);
    std::vector<TemplateDef*> methodTemplates(ClassInfo* c, const std::string& n);
    bool canAccess(Access a, ClassInfo* owner) const;
    void checkAccess(Access a, ClassInfo* owner, const std::string& what, ast::Pos at) const;
    void derefPointerValue(EV& e, ast::Pos at);
    EV addressOf(ast::Node* n);
    void pushInt(std::int64_t v, VK k);
    void pushDouble(double d, VK k);
    void pushString(const std::string& s, Dialect d, bool cppValue);
    bool constInt(ast::Node* n, std::int64_t& out);
    void copyIfLvalue(EV& e, TypeP t, ast::Pos at);

    // ------------------------------------------------------------ emissione
    std::int32_t emit(Op op, std::int32_t a = 0, std::uint8_t b = 0, std::uint16_t c = 0);
    std::int32_t here() const;
    void patch(std::int32_t at, std::int32_t target);
    void setPos(ast::Pos p) { pos_ = p; }
    void markStatement();
    std::int32_t constIndex(std::int64_t v);
    std::int32_t constDouble(double v);
    std::int32_t constString(const std::string& bytes, bool wide);
    std::int32_t selector(const std::string& n, std::size_t arity);
    Function* newFunction(const std::string& nm, Dialect d, ClassInfo* owner);
    // C/C++: una funzione della libreria (sqrt, sin...) usata come puntatore a funzione
    bool constFromExpr(ast::Node* n, std::int64_t& out);
    TypeP lambdaType(ast::Node* lambda);
    Function* nativeWrapper(const std::vector<std::int32_t>& natives, ast::Pos at);
    ClassInfo* newClass(const std::string& nm, Dialect d);

    // ------------------------------------------------------------ stato
    Program& prog_;
    std::vector<ast::Unit>& units_;
    ast::Symbols& syms_;
    ast::NodePool& pool_;
    std::function<void()> poll_;
    std::unique_ptr<Namespace> root_;
    std::map<std::string, TypeP> typeIndex_;
    TypeP tVoid_{}, tBool_{}, tChar8_{}, tChar16_{}, tI8_{}, tU8_{}, tI16_{}, tU16_{}, tI32_{}, tU32_{}, tI64_{}, tU64_{}, tF32_{}, tF64_{};
    TypeP tNull_{}, tDyn_{}, tCppStr_{}, tCsStr_{}, tVoidPtr_{}, tCStr_{}, tObject_{};
    TypeP tAnyIter_{};                                  // firme native: un iteratore o un puntatore qualsiasi
    TypeP tArg_[3] = {};                       // firme native: "arg0"... = tipo dell'argomento
    TypeP tElem_[3] = {};                      // firme native: "E0"... = tipo dell'elemento dell'argomento
    TypeP substMarkers(TypeP t, const std::vector<EV>& probes);
    std::vector<std::unique_ptr<TemplateDef>> templates_;
    std::vector<std::unique_ptr<GlobalVar>> globals_;
    struct Pending { Function* fn; ast::Node* decl; ast::Node* body; Namespace* ns; Dialect lang; std::uint16_t unit; std::vector<std::pair<std::string, TypeP>> tbind; };
    std::vector<Pending> pending_;
    std::vector<std::pair<ast::Node*, GlobalVar*>> globalInits_;
    struct GlobalInit { ast::Node* decl; GlobalVar* g; Namespace* ns; Dialect lang; std::uint16_t unit; ClassInfo* cls; };
    std::vector<GlobalInit> inits_;
    std::vector<ClassInfo*> classOrder_;
    std::map<std::string, ClassInfo*> nativeClasses_;
    std::unordered_map<ClassInfo*, ast::Node*> classNodes_;
    std::unordered_map<ClassInfo*, Namespace*> classNs_;
    std::unordered_map<ClassInfo*, Namespace*> classScope_;   // namespace dei membri statici e dei tipi annidati
    std::unordered_map<Function*, ast::Node*> fnDecls_;
    // contesto corrente
    Dialect lang_{Dialect::Cpp};
    Namespace* ns_{nullptr};
    ClassInfo* cls_{nullptr};
    std::uint16_t unit_{0};
    std::int32_t library_{-1};
    std::vector<std::pair<std::string, TypeP>> tbind_;        // parametri di template legati
    std::vector<std::string> headers_;                        // intestazioni standard dell'unita'
    std::vector<std::string> usings_;                         // using di C#
    Function* fn_{nullptr};
    std::vector<BlockScope> scopes_;
    std::vector<LoopCtx> loops_;
    std::vector<FinallyCtx> finallies_;
    std::map<std::string, std::int32_t> labels_;
    std::vector<std::pair<std::int32_t, std::pair<std::string, ast::Pos>>> gotos_;
    std::vector<std::int32_t> freeSlots_;
    std::int32_t retSlot_{-1};
    ast::Pos pos_;
    bool stmtStart_{false};
    int depth_{0};
    // lambda in compilazione: catture
    struct LambdaCtx {
        Function* fn{nullptr};
        std::vector<std::pair<std::string, std::int32_t>> captured;   // nome -> indice di cattura
        std::vector<EV> sources;                                      // come caricare il valore nel creatore
        std::vector<bool> byRef;
        std::vector<BlockScope> outerScopes;                               // scope della funzione che la contiene
        Function* outerFn{nullptr};
        int defaultCapture{0};
        std::vector<std::string> explicitRef, explicitVal;
        bool captureThis{false};
        ClassInfo* outerCls{nullptr};
    };
    std::vector<LambdaCtx*> lambdas_;
    // seconda passata delle dichiarazioni (funzioni, variabili, typedef, using)
    struct LaterDecl { ast::Node* node; Namespace* ns; ClassInfo* owner; Dialect lang; std::uint16_t unit; std::int32_t library; };
    std::vector<LaterDecl> laterDecls_;
    struct OutOfClass { TemplateDef* tmpl; Namespace* ns; };
    std::vector<OutOfClass> pendingOutOfClass_;
    std::unordered_map<ClassInfo*, std::vector<ast::Node*>> partialParts_;
    struct UnitCtx { Dialect lang; std::uint16_t unit; std::int32_t library; Namespace* ns; };
    std::unordered_map<ClassInfo*, UnitCtx> classUnit_;
    std::vector<std::pair<Function*, ast::Node*>> outOfClassBodies_;
    std::set<ClassInfo*> completing_;
    std::unordered_map<ClassInfo*, std::vector<std::pair<std::string, TypeP>>> classTbind_;
    std::unordered_map<ClassInfo*, std::vector<ast::Node*>> fieldInits_;
    std::set<ClassInfo*> privateBase_;
    std::unordered_map<ClassInfo*, std::set<Function*>> friendFns_;
    std::unordered_map<ClassInfo*, std::set<std::string>> friendNames_;
    std::set<Function*> deletedFns_, defaultedFns_;
    std::vector<Function*> calledUndefined_;
    int instantiations_{0};
    bool initPending_{false};
    bool pendingBody(Function* f) const;
    void ensureFieldInit(ClassInfo* c);
    void emitFieldInits(ClassInfo* c, ast::Node* ctorDecl);
    void collectCaptures(ast::Node* body);
    std::uint32_t lastLine(ast::Node* n) const;
    void emitCtorPrologue(Function* f, ast::Node* decl);
    EV exprType(ast::Node* n);
    void nativeBaseCtor(ClassInfo* base, ast::Node* mi);
    void constructNative(TypeP t, const std::vector<ast::Node*>& args, ast::Pos at);
    std::vector<std::int32_t> nativeCtors(TypeP t);
    void listToNative(TypeP t, ast::Node* list, ast::Pos at);
    void fillArray(TypeP t, ast::Node* list);
    void bindingDecl(ast::Node* n);
    void bindNames(ast::Node* n, TypeP t, std::int32_t slot, bool byRef);
    void staticLocal(ast::Node* d, TypeP t, const std::string& nm);
    bool jumpStatement(ast::Node* s) const;
    bool defaultConstructible(TypeP t);                 // C++: un valore "zero" si puo' creare senza argomenti
    bool hasCleanups() const;
    void disposeValue(TypeP t, ast::Pos at);
    EV addressOfEV(EV& e, ast::Pos at);
    std::string ownerKey(TypeP t) const;
    std::vector<std::int32_t> nativeFunctions(const std::string& name, bool qualifiedStd);
    std::vector<std::int32_t> nativeMembers(const std::string& owner, const std::string& name, std::uint8_t needFlags, std::uint8_t avoidFlags);
    bool headerVisible(const char* scope) const;
    bool nativeConstant(const std::string& name, EV& out, ast::Pos at);
    std::vector<SwitchBuild*> switchCases_;
    ast::Sym pendingLabel_{0};
    std::vector<std::int32_t> catchSlots_;
    std::unordered_map<Namespace*, std::vector<std::string>> localTypedefs_;
    std::vector<std::pair<std::int32_t, TypeP>> usingVars_;
    bool popScopeKeep_{false};
    struct StaticLocal { std::string name; GlobalVar* g; std::size_t depth; };
    std::vector<StaticLocal> staticLocals_;
    TypeP lambdaReturnType_{nullptr};
    std::unordered_map<const ast::Node*, EV> probeCache_;
    bool probing_{false};
    std::int32_t convTemp_{-1};
    TypeP convTempType_{nullptr};
    bool implicitThis_{false};
    std::string staticClass_;
    TemplateDef* templateName_{nullptr};
    std::uint32_t lambdaCount_{0};
    std::unordered_map<std::int32_t, Function*> nativeWrappers_;   // nativo -> funzione che lo chiama
    EV assignImpl(ast::Node* n, bool needValue);
    EV nullCond(ast::Node* n);
    EV conditional(ast::Node* n);
    EV isExpr(ast::Node* n);
    bool captureName(const std::string& nm, ast::Pos at, EV& out);
    EV captureThis(ast::Pos at);
    GlobalVar* globalFor(std::int32_t slot);
    EV entryValue(NsEntry* ent, const std::string& nm, ast::Node* n);
    std::string scopePath(const ast::Node* n) const;
    EV staticMember(EV& left, const std::string& member, ast::Node* n);
    std::pair<std::string, std::string> csTypeNames(TypeP t);    // Name e FullName di System.Type
    EV nativeMember(const std::vector<std::int32_t>& nat, TypeP t, const std::string& m, ast::Node* n);
    std::string headerHint(const std::string& nm) const;
    EV construct(TypeP t, const std::vector<ast::Node*>& args, ast::Pos at, bool braces);
    void emitArrayCtorLoop(ClassInfo* c, ast::Pos at);
    bool deduce(ast::TypeNode* pt, TypeP at, std::vector<std::pair<std::string, TypeP>>& bind, const std::vector<std::string>& names);
    void emitArg(ast::Node* arg, const EV& probe, TypeP param, bool byRef, ast::Pos at);
    void emitVarArg(ast::Node* arg, ast::Pos at);
    EV callBuiltinOnStack(const char* owner, const char* name, const char* sig, int argc, TypeP t);
    void processLater(const LaterDecl& d);
    void declareVariables(Namespace* ns, ast::Node* n, ClassInfo* owner);
    void declareProperty(ClassInfo* c, ast::Node* n);
    void declareEnum(ClassInfo* c, ast::Node* n);
    void finishClasses();
    void buildVtable(ClassInfo* c);
    void enterUnitContext(Dialect d, std::uint16_t unit, std::int32_t library, Namespace* ns, ClassInfo* cls);
    std::string templateKey(const std::vector<TypeP>& args) const;
    std::vector<Function*> attachOutOfClass(ClassInfo* c, ast::Node* f, Namespace* ns);
    bool sameParams(const Function* f, const std::vector<TypeP>& ps) const;
    std::vector<TypeP> paramTypes(ast::Node* fn);
    std::set<std::string> csCaptured_;                        // nomi catturati dalle lambda (C#: in una Box)
    // ------------------------------------------------------------ Java (program_compile_java.cpp, v1.21.0)
    TypeP javaType(ast::TypeNode* t, const std::string& path, const std::string& w);
    TypeP javaSigType(const std::string& name, const std::vector<TypeP>& args);   // tipi delle firme native ("j:List<T>")
    TypeP boxedOf(TK k);
    TypeP unboxedOf(TypeP t) const;
    TypeP boxedFor(TypeP prim);                                // int -> Integer
    bool javaImported(const std::string& scope, const std::string& name) const;
    bool javaStaticClassRef(const std::string& pkg, const std::string& nm, EV& e, ast::Pos at);   // System, Math, Arrays...
    bool javaArgCovariant(TypeP from, TypeP to) const;        // argomento di un generico verso il limite di una wildcard
    TypeP javaLambdaReturn(ast::Node* lam, const std::vector<TypeP>& ps);   // tipo del risultato di una lambda con questi parametri
    void javaDeduceLambdas(ast::Node* fnDecl, const std::vector<ast::Node*>& args, std::vector<std::pair<std::string, TypeP>>& bind,
                           const std::vector<std::string>& names);       // <T, R> f(List<T>, Function<T, R>): R dalla lambda
    bool javaSameGeneric(const ClassInfo* from, const ClassInfo* to) const;   // due istanze dello stesso generico compatibili

    void setupJavaClasses();
    const char* javaSam(TypeP f) const;                        // nome del metodo dell'interfaccia funzionale (per i messaggi)
    bool javaSamName(const std::string& m) const;              // apply, test, accept... chiamano la funzione
    std::vector<std::string> imports_;                         // Java: import dell'unita' ("java.util.*", "java.util.List", "static java.lang.Math.*")
    std::string package_;                                      // Java: pacchetto dell'unita'
    TypeP diamondHint_{nullptr};                               // Java: tipo voluto per new X<>()
    TypeP javaFnHint_{nullptr};                                // Java: funzione voluta (Comparator.comparing(...): H0)
    ast::Node* javaCallee_{nullptr};                           // Java: nome chiamato (metodi prima dei campi)
    TypeP switchWant_{nullptr};                                // Java: tipo voluto per uno switch-espressione
    static bool javaNativeSub(NK from, NK to);                 // ArrayList <: List <: Collection...
    ast::Node* javaMethodRef(ast::Node* ref, TypeP want);      // Tipo::metodo -> lambda equivalente
    Function* javaSamOf(ClassInfo* iface);                     // unico metodo astratto di un'interfaccia funzionale
    TypeP javaFunctional(TypeP t);                             // tipo funzione di un'interfaccia funzionale (o del tipo funzione)
    bool javaBoxing(TypeP from, TypeP to, ast::Pos at, bool explicitCast, const EV* src);   // conversioni con i wrapper (true se fatte)
    std::string nullName_;                                     // Java: nome dell'espressione per i messaggi di NullPointerException
    EV javaSwitch(ast::Node* n, bool asExpression);            // switch di Java (istruzione o espressione)
    ast::Node* javaForEachLowered(ast::Node* n);               // for-each su un Iterable -> ciclo con l'iteratore
    struct YieldCtx { std::int32_t slot{-1}; TypeP type{nullptr}; std::vector<std::int32_t> jumps; std::size_t scopeDepth{0}; std::int32_t finallyDepth{0}; };
    std::vector<YieldCtx> yields_;
    std::vector<TypeP> diamondArgs(std::size_t n);             // argomenti di tipo di new X<>()
    // inizializzazione delle classi (JLS 12.4): campi static e blocchi static { } nell'ordine del sorgente
    struct JavaClinitPart { ast::Node* node; GlobalVar* g; };
    std::unordered_map<ClassInfo*, std::vector<JavaClinitPart>> javaClinit_;
    std::unordered_set<const GlobalVar*> javaLazy_;           // static calcolati in <clinit> (zero fino ad allora)
    bool javaNeedsInit(const ClassInfo* c) const;
    void javaTouch(ClassInfo* c);                              // Op::ClassInit se qui la classe puo' non essere inizializzata
    void compileJavaClinit(ClassInfo* c);
    bool javaConstantInit(ast::Node* a, TypeP t);             // variabile costante (final con un'espressione costante)
    bool javaConstExpr(ast::Node* a);
    bool javaConstString(ast::Node* n, std::string& out, int depth = 0);   // espressione costante di tipo String (JLS 15.29)
    bool javaConstText(ast::Node* n, std::string& out, int depth);         // operando costante come testo
    // classi interne, locali e anonime: this$0 (oggetto esterno) e val$x (variabili catturate)
    struct JavaCapture { std::string name; TypeP type; std::int32_t slot{-1}; };
    std::unordered_map<ClassInfo*, std::vector<JavaCapture>> javaCaps_;
    std::unordered_map<ast::Node*, ClassInfo*> javaLocalNodes_;   // nodo K::Class locale/anonimo -> classe
    std::unordered_map<ClassInfo*, int> javaAnonCount_;       // Esterna$1, Esterna$2... e Esterna$1Locale
    std::map<std::pair<ClassInfo*, std::string>, int> javaLocalCount_;
    ClassInfo* javaLocalClass(ast::Node* n, TypeP anonBase, const std::string& anonBaseName = std::string());   // classe locale o anonima
    bool javaLoadOuter(ClassInfo* want, ast::Pos at, bool required);   // carica l'oggetto di tipo want che racchiude il codice
    void javaInitHidden(ClassInfo* c, ast::Node* outerExpr, ast::Pos at);   // dopo Op::New: this$0 e catture
    bool javaEnclosingMember(const std::string& nm, ast::Node* n, EV& e);   // campi e metodi delle classi esterne
    bool javaLoadThis(ast::Pos at);                            // this (anche dentro una lambda); false se non c'e'
    bool javaThisAvailable() const;
    std::map<std::string, ClassInfo*> javaLocalByKey_;         // nodo + classe + generici -> classe locale/anonima
    std::unordered_map<ClassInfo*, TypeP> javaAnonBase_;       // classe anonima -> tipo di new T() { }
    std::unordered_map<ClassInfo*, std::string> javaAnonBaseName_;
    // Iterator, Iterable e interfacce funzionali della libreria realizzate da una classe dell'utente
    std::unordered_map<ClassInfo*, std::vector<std::pair<TypeP, std::string>>> javaLibIfaces_;
    void javaLibBase(ClassInfo* c, TypeP bt, const std::string& nm, ast::Pos at);
    const std::string* javaLibSam(const ClassInfo* c, TypeP f) const;   // metodo da chiamare per l'interfaccia funzionale f
    bool javaLibImplements(const ClassInfo* c, TypeP n) const;          // la classe realizza Iterator<T>/Iterable<T>
    // messaggi delle NullPointerException come il JDK (JEP 358, con i nomi di javac -g)
    void javaNpeNote(const std::string& msg);                  // messaggio per l'ultima istruzione emessa
    std::string javaNpePath(ast::Node* e, int depth);          // "p.nome", "a[i]", "#Classe.m()" (valore restituito)
    std::string javaNpeBecause(ast::Node* e);                  // " because ... is null" (o niente)
    std::string javaErasedName(TypeP t);                       // tipi nelle firme dei messaggi: String, int, java.util.List
    std::string javaUserMethodDesc(Function* f, ClassInfo* qual);   // Classe.metodo(Tipi cancellati)
    std::string javaNativeDesc(std::int32_t native, TypeP recv);
    std::string javaArrayWord(TypeP arrayType);                // int, object, byte/boolean
    std::int32_t javaNpeInfo(const std::string& what, ast::Node* obj);   // indice in npeInfo_ (-1 se non serve)
    std::vector<std::pair<std::string, std::string>> npeInfo_; // campo o tipo dell'elemento, " because ..."
    std::unordered_map<ast::Node*, std::string> javaCallDesc_; // chiamata -> "Classe.metodo(Tipi)"
    ast::Node* javaCallNode_{nullptr};                         // chiamata in corso (letta all'inizio di callOverloads)
    ast::Node* javaConvSrc_{nullptr};                          // espressione convertita (unboxing: because ...)
    std::unordered_map<ClassInfo*, int> javaLambdaNext_;       // lambda$metodo$n per classe (come javac)
    std::unordered_map<ast::Node*, int> javaLambdaIdx_;
    std::string javaLambdaName(ast::Node* n);
    ast::Node* javaAssignTarget_{nullptr};                     // Java: destinazione di x = ... (non e' una lettura)
    void javaNoteAssign(std::int32_t slot, ast::Pos at);      // assegnamento di una locale (effettivamente final)
    void javaNoteCapture(const std::string& name, ast::Pos at, bool lambda);   // locale catturata da una lambda o da una classe
    std::size_t polls_{0};
};

inline void dupComponents(Compiler& c, const EV& e) {
    const std::int32_t n = componentsOf(e);
    if (n > 0) c.emit(Op::Dup, 0, static_cast<std::uint8_t>(n));
}

// Nomi semplici dei file e del dialetto di un'unita'.
Dialect unitDialect(const std::string& file);

} // namespace fx::prog
