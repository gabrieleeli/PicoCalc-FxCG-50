// CAS (v1.33.0, solo Pimoroni Pico Plus 2 W; docs/CAS.md): il foglio di lavoro. Ogni EXE e' un
// lavoro a passi (cas::EvalTask) che AC interrompe; la cronologia cambia solo quando il calcolo
// e' finito, quindi un errore, un AC o la memoria finita lasciano tutto com'era.
#include "cas_ui.hpp"
#include "cas_help.hpp"
#include "expression.hpp"
#include <algorithm>
#include <cctype>
#include <cmath>
#include <cstdio>
#include <cstring>
#include <new>

namespace fx::app {
using namespace casui;
using cas::Entry;
using ResultState = cas::Result::State;

namespace {
struct Command {
    const char* label;                 // voce del menu
    const char* insert;                // testo inserito
    bool direct;                       // su una riga vuota si applica subito ad Ans
};
const Command kAlgebra[] = {
    {"simplify  semplifica", "simplify(", true}, {"factor  scompone", "factor(", true}, {"expand  sviluppa", "expand(", true},
    {"apart  fratti semplici", "apart(", true}, {"together  una frazione", "together(", true}, {"collect  raccoglie in x", "collect(", true},
    {"subst  sostituisce x=\xE2\x80\xA6", "subst(", false}, {"trigexp  sviluppa trig", "trigexp(", true}, {"trigred  riduce trig", "trigred(", true},
    {"lnexp  sviluppa ln", "lnexp(", true}, {"lncol  raccoglie ln", "lncol(", true}, {"gcd  MCD", "gcd(", false}, {"lcm  mcm", "lcm(", false},
    {"quo  quoziente", "quo(", false}, {"rem  resto", "rem(", false}, {"approx  valore decimale", "approx(", true}};
const Command kCalculus[] = {
    {"d/dx  derivata", "diff(", true}, {"\xE2\x88\xAB  primitiva", "int(", true}, {"\xE2\x88\xAB\xE2\x96\xA1  modello definito", "@integral", false},
    {"\xE2\x88\xAB  int(f,x,a,b)", "int(", false}, {"lim  limite", "limit(", false}, {"taylor  sviluppo", "taylor(", false},
    {"\xCE\xA3  sum(f,k,a,b)", "sum(", false}, {"\xCE\xA0  prod(f,k,a,b)", "prod(", false}};
const Command kSolve[] = {
    {"solve  equaz. e diseq.", "solve(", true}, {"system  sistema", "system(", false}, {"nsolve  con i numeri", "nsolve(", true}, {"domain  dominio", "domain(", true},
    {"dsolve  differenziale", "dsolve(", false}};
const Command kMatrix[] = {
    {"[2\xC3\x97" "2]  matrice", "@matrix2", false}, {"[3\xC3\x97" "3]  matrice", "@matrix3", false}, {"det  determinante", "det(", true}, {"inverse  inversa", "inverse(", true}, {"transpose  trasposta", "transpose(", true},
    {"rank  rango", "rank(", true}, {"eigenval  autovalori", "eigenval(", true}, {"cexpand  a+bi", "cexpand(", true}, {"polar  forma polare", "polar(", true}, {"croots  radici n-esime", "croots(", false},
    {"rref  ridotta a scalini", "rref(", true}, {"kernel  nucleo", "kernel(", true}, {"image  immagine", "image(", true}, {"charpoly  polin. caratt.", "charpoly(", true},
    {"eigenvec  autovettori", "eigenvec(", true}, {"diagonal  diagonalizza", "diagonal(", true}, {"dot  prodotto scalare", "dot(", false}, {"cross  prod. vettoriale", "cross(", false},
    {"norm  norma", "norm(", true}, {"angle  angolo", "angle(", false}, {"proj  proiezione", "proj(", false}};
const Command kMulti[] = {                                    // v1.35.0
    {"gradient  gradiente", "gradient(", true}, {"hessian  hessiana", "hessian(", true}, {"jacobian  jacobiana", "jacobian(", true}, {"diverg  divergenza", "diverg(", true}, {"curl  rotore", "curl(", true},
    {"tangent  piano tangente", "tangent(", false}, {"limit2  limite in 2 var.", "limit2(", false}, {"critical  punti critici", "critical(", true}, {"lagrange  con un vincolo", "lagrange(", false},
    {"int2  integrale doppio", "int2(", false}, {"int3  integrale triplo", "int3(", false}};
const Command kSeries[] = {
    {"converge  carattere", "converge(", true}, {"radius  serie di potenze", "radius(", true}, {"sum(f,k,a,\xE2\x88\x9E)  somma", "sum(", false}, {"fourier  serie di Fourier", "fourier(", true},
    {"laplace  trasformata", "laplace(", true}, {"ilaplace  inversa", "ilaplace(", true}, {"lapsolve  eq. con Laplace", "lapsolve(", false}, {"ftransf  Fourier", "ftransf(", true}};
const Command kStudy[] = {{"study  studio di f(x)", "study(", true}, {"steps  passaggi", "steps(", true}};
const char* const kMath[] = {"\xE2\x96\xA1/\xE2\x96\xA1  frazione", "\xE2\x88\x9A\xE2\x96\xA1  radice", "\xE2\x81\xBF\xE2\x88\x9A\xE2\x96\xA1  radice n-esima", "\xE2\x96\xA1^\xE2\x96\xA1  potenza",
                             "|\xE2\x96\xA1|  valore assoluto", "e^\xE2\x96\xA1", "ln(", "\xCF\x80", "\xE2\x88\x9E  infinito", "=", "\xE2\x89\xA4", "\xE2\x89\xA5", "\xE2\x89\xA0", "\xE2\x86\x92  memorizza", "Ans",
                             "i  unit\xC3\xA0 immaginaria", "piecewise(  a tratti", "\xE2\x80\xB2  derivata (y\xE2\x80\xB2, per dsolve)"};

cas::State& st(Context& ctx) { return ctx.ws.cas; }
cas::Options optionsOf(const Context& ctx) {
    cas::Options o;
    const Settings& s = ctx.ws.settings;
    o.angle = s.angle == AngleMode::Degrees ? cas::AngleUnit::Degree : s.angle == AngleMode::Gradians ? cas::AngleUnit::Gradian : cas::AngleUnit::Radian;
    o.complexNumbers = s.complex != ComplexMode::Real;
    o.realVariables = ctx.ws.cas.realVariables;
    o.showConstant = ctx.ws.cas.showConstant;
    return o;
}
void menu(V& v, const Command* list, std::size_t n, const char* title, int tag) {
    std::vector<std::string> items;
    for (std::size_t i = 0; i < n; ++i) items.emplace_back(list[i].label);
    v.shell.showMenu(title, std::move(items), tag);
}
void refreshBar(V& v) { v.shell.fkeys.set(menuOf(v)); }

// ---------------------------------------------------------------- calcoli
void launch(Context& ctx, V& v, const std::string& input, const std::string& variable, int target) {
    v.input = input;
    v.variable = variable;
    v.target = target;
    v.started = ctx.now();
    cas::Memory memory = st(ctx).memory;
    if (target >= 0) {
        // Ans di una riga gia' in cronologia: il risultato della riga prima
        memory.ans.clear();
        for (int i = target - 1; i >= 0 && memory.ans.empty(); --i) {
            const cas::Result& r = st(ctx).history[static_cast<std::size_t>(i)].result;
            if (r.state == ResultState::Value && r.stored.name.empty()) memory.ans = r.text;
        }
    }
    v.task = std::make_unique<cas::EvalTask>(input, memory, optionsOf(ctx), [&ctx] { return ctx.now(); }, variable);
    step::Runner::Config config;
    config.sliceMs = 25;
    config.unitsPerStep = 2000;                               // anche con un orologio fermo (simulatore, test) la tastiera risponde
    v.runner.start(*v.task, config);
}
void stop(V& v) {
    if (v.runner.running()) v.runner.interrupt();
    v.runner.reset();
    v.task.reset();
    v.queue.clear();
}
void nextQueued(Context& ctx, V& v) {
    if (v.queue.empty()) return;
    const int i = v.queue.front();
    v.queue.erase(v.queue.begin());
    if (i >= static_cast<int>(st(ctx).history.size())) { nextQueued(ctx, v); return; }
    const Entry e = st(ctx).history[static_cast<std::size_t>(i)];
    launch(ctx, v, e.input, e.variable, i);
}
void commit(Context& ctx, V& v, const cas::Result& r) {
    cas::State& s = st(ctx);
    Entry e;
    e.input = v.input;
    e.variable = v.variable;
    e.result = r;
    e.showApprox = r.decimal && !r.approx.empty();         // 0.1+0.2 -> 0.3 (CA-07)
    // Prima tutto cio' che puo' mancare di memoria, poi le modifiche: la sessione cambia per intero o per niente.
    const bool setsAns = r.stored.name.empty() && r.state == ResultState::Value && (v.target < 0 || v.target + 1 == static_cast<int>(s.history.size()));
    std::string ans = setsAns ? r.text : std::string();
    s.history.reserve(s.history.size() + 1);
    if (!r.stored.name.empty()) {
        if (!s.memory.find(r.stored.name) && s.memory.definitions.size() >= cas::MaxDefinitions) throw MathError("Memory ERROR: troppe definizioni");
        s.memory.store(r.stored);
    }
    if (setsAns) s.memory.ans.swap(ans);
    if (v.target < 0) {
        const std::size_t before = s.history.size();
        cas::addEntry(s, std::move(e));
        if (s.history.size() <= before) v.rows.clear();     // tolta la riga piu' vecchia
    } else {
        s.history[static_cast<std::size_t>(v.target)] = std::move(e);
        if (static_cast<std::size_t>(v.target) < v.rows.size()) v.rows[static_cast<std::size_t>(v.target)] = Row{};
    }
    ctx.markDirty();
}
void finish(Context& ctx, V& v) {
    const cas::Result r = v.task->result();
    v.task.reset();
    v.runner.reset();
    const bool fromInput = v.queue.empty() && (v.target < 0 || v.target == v.editing);
    switch (r.state) {
    case ResultState::Broken:
        v.queue.clear();
        ctx.toast("Break");
        return;
    case ResultState::Ask:
        v.shell.showMenu("Variabile?", r.choices, MenuVariable);
        return;
    case ResultState::Error:
        if (!fromInput && v.target != v.editing) {           // una riga ricalcolata: l'errore resta scritto li'
            cas::Result kept = r;
            kept.state = ResultState::Message;
            commit(ctx, v, kept);
            nextQueued(ctx, v);
            return;
        }
        v.queue.clear();
        v.field.markError({r.position, r.length});
        throw MathError(r.message);
    default: break;
    }
    commit(ctx, v, r);
    if (v.target < 0 || v.target == v.editing) {
        if (v.editing >= 0)                                  // le righe seguenti possono usare Ans o una definizione
            for (int i = v.editing + 1; i < static_cast<int>(st(ctx).history.size()); ++i) v.queue.push_back(i);
        v.editing = -1;
        v.selected = -1;
        v.field.start(ctx, "");
        // uno studio o dei passaggi appena calcolati si aprono subito
        const int row = v.target < 0 ? static_cast<int>(st(ctx).history.size()) - 1 : v.target;
        if (v.queue.empty() && !r.details.empty() && openDetail(ctx, v, row)) refreshBar(v);
    }
    nextQueued(ctx, v);
}
void execute(Context& ctx, V& v) {
    const std::string text = v.field.text();
    if (text.empty()) return;
    v.field.editor().clearErrorMark();
    launch(ctx, v, text, "", v.editing);
}

// steps( su una riga del foglio: il comando della riga com'era, con Ans scritto per esteso.
void explainRow(Context& ctx, V& v, int row) {
    const auto& h = st(ctx).history;
    std::string text = h[static_cast<std::size_t>(row)].input;
    if (text.find("\xE2\x86\x92") != std::string::npos) { ctx.toast("STEPS: non per una riga che memorizza"); return; }
    std::string ans;
    for (int i = row - 1; i >= 0 && ans.empty(); --i) { const cas::Result& r = h[static_cast<std::size_t>(i)].result; if (r.state == ResultState::Value && r.stored.name.empty()) ans = r.text; }
    for (std::size_t i = 0; (i = text.find("Ans", i)) != std::string::npos;) {
        const std::string with = "(" + cas::linear(ans) + ")";
        text.replace(i, 3, with);
        i += with.size();
    }
    if (text.compare(0, 6, "steps(") != 0) text = "steps(" + text + ")";
    launch(ctx, v, text, h[static_cast<std::size_t>(row)].variable, -1);
}
void applyCommand(Context& ctx, V& v, const Command& c) {
    if (!std::strcmp(c.insert, "steps(") && v.field.empty() && !st(ctx).history.empty()) {
        explainRow(ctx, v, v.selected >= 0 ? v.selected : static_cast<int>(st(ctx).history.size()) - 1);
        return;
    }
    if (!std::strncmp(c.insert, "@matrix", 7)) { const auto n = static_cast<std::size_t>(c.insert[7] - '0'); v.selected = -1; v.field.editor().insertMatrix(n, n); return; }
    if (!std::strcmp(c.insert, "@integral")) { v.field.editor().insertIntegral(); return; }
    if (!v.field.empty() || st(ctx).memory.ans.empty()) { v.field.editor().insertText(c.insert); return; }
    if (c.direct) { launch(ctx, v, std::string(c.insert) + "Ans)", "", -1); return; }
    v.field.editor().insertText(std::string(c.insert) + "Ans,");
}

// ---------------------------------------------------------------- COPY e GRAPH
int chosenRow(Context& ctx, const V& v) {
    const auto& h = st(ctx).history;
    const int i = v.selected >= 0 ? v.selected : static_cast<int>(h.size()) - 1;
    return i >= 0 && i < static_cast<int>(h.size()) ? i : -1;
}
void copyText(Context& ctx, const std::string& text) {
    NaturalEditor tmp;
    try {
        tmp.setExpression(cas::linear(text));
    } catch (const std::exception&) {
        ctx.toast("Risultato troppo lungo da copiare");
        return;
    }
    ctx.clipboard = tmp.copyTree();
    ctx.toast("Copiato: CTRL V per incollare");
}
// Le espressioni di un risultato: x=1 or x=2 -> 1, 2.
void collectValues(const cas::E& e, std::vector<std::string>& out) {
    if (cas::matrix(e)) { out.push_back(cas::text(e)); return; }
    if (e->op == cas::Op::And || e->op == cas::Op::Or || e->op == cas::Op::List) { for (const auto& a : e->args) collectValues(a, out); return; }
    if (e->op == cas::Op::Rel && (e->text == "=" || e->text == "\xE2\x89\x88")) { out.push_back(cas::text(e->args[1])); return; }
    if (e->op != cas::Op::Rel) out.push_back(cas::text(e));
}
void copyResult(Context& ctx, V& v) {
    const int i = chosenRow(ctx, v);
    if (i < 0) { ctx.toast("Nessun risultato"); return; }
    const Entry& e = st(ctx).history[static_cast<std::size_t>(i)];
    if (e.result.state != ResultState::Value) { ctx.toast("Nessun risultato da copiare"); return; }
    if (e.showApprox && !e.result.approx.empty()) { copyText(ctx, e.result.approx); return; }
    v.values.clear();
    collectValues(cas::parseShown(e.result.text), v.values);
    if (v.values.empty()) { copyText(ctx, e.result.text); return; }
    if (v.values.size() == 1) { copyText(ctx, v.values[0]); return; }
    v.shell.showMenu("COPY", v.values, MenuCopy);
}
// In una riga Y libera (mai sopra un'altra): solo se Graph la legge con gli stessi valori.
void writeFunction(Context& ctx, const std::string& text, AppId target) {
    if (ctx.strip().active) { ctx.toast("Non da una striscia di eActivity"); return; }
    for (std::size_t k = 0; k < ctx.ws.functions.size(); ++k) {
        if (!ctx.ws.functions[k].empty()) continue;
        GraphFunction g = emptyGraphFunction(k);
        g.expr = text;
        ctx.ws.functions[k] = std::move(g);
        ctx.markDirty();
        ctx.toast(("Y" + std::to_string(k + 1) + " memorizzata").c_str());
        ctx.open(target);
        return;
    }
    ctx.toast("Nessuna riga Y libera in Graph");
}
// GRAPH e TABLE: la funzione della riga scelta (o quella di uno studio).
void sendFunction(Context& ctx, V& v, AppId target) {
    const std::string name = target == AppId::Graph ? "GRAPH" : "TABLE";
    const int i = chosenRow(ctx, v);
    const Entry* e = i < 0 ? nullptr : &st(ctx).history[static_cast<std::size_t>(i)];
    if (e && !e->result.plot.function.empty() && e->result.plot.function.find('\n') == std::string::npos) { writeFunction(ctx, e->result.plot.function, target); return; }
    if (!e || e->result.state != ResultState::Value) { ctx.toast(target == AppId::Graph ? "Nessun risultato da disegnare" : "Nessun risultato per la tabella"); return; }
    cas::E f = cas::parseStored(e->result.text);
    // y=C e^x: di un'equazione y = … va la parte destra
    if (f->op == cas::Op::Rel && f->text == "=" && f->args[0]->op == cas::Op::Var && f->args[0]->text == "y") f = f->args[1];
    std::vector<std::string> names;
    cas::collectVars(f, names);
    const bool plain = f->op != cas::Op::Rel && f->op != cas::Op::And && f->op != cas::Op::Or && f->op != cas::Op::List;
    if (!plain || names.size() > 1) { ctx.toast(name + ": serve una funzione di una variabile"); return; }
    cas::Env env;
    env.angle = optionsOf(ctx).angle;
    const std::string text = cas::graphText(f, names.empty() ? "x" : names[0], env);
    if (text.empty()) { ctx.toast(name + ": Graph non sa disegnare questa funzione"); return; }
    writeFunction(ctx, text, target);
}

// ---------------------------------------------------------------- matrici di Run-Matrix (CA-64)
void matrixOut(Context& ctx, V& v) {
    if (ctx.strip().active) { ctx.toast("Non da una striscia di eActivity"); return; }
    const int i = chosenRow(ctx, v);
    const Entry* e = i < 0 ? nullptr : &st(ctx).history[static_cast<std::size_t>(i)];
    if (!e || e->result.state != ResultState::Value) { ctx.toast("Nessuna matrice"); return; }
    std::string why;
    if (!cas::exportMatrix(e->result.text, v.outgoing, why)) { ctx.toast(why, 2600); return; }
    std::vector<std::string> items;
    for (char c = 'A'; c <= 'Z'; ++c) {
        const CalcValue& m = ctx.ws.matrices.mat[static_cast<std::size_t>(c - 'A')];
        items.push_back(std::string("Mat ") + c + (m.empty() ? "" : "  " + std::to_string(m.rows) + "\xC3\x97" + std::to_string(m.cols) + " usata"));
    }
    v.shell.showMenu("Verso Run-Matrix", std::move(items), MenuMatrixOut);
}
void storeMatrix(Context& ctx, V& v) {
    ctx.ws.matrices.mat[static_cast<std::size_t>(v.letter - 'A')] = v.outgoing;
    v.outgoing = CalcValue{};
    ctx.markDirty();
    ctx.toast(std::string("Mat ") + v.letter + " memorizzata");
}
void matrixIn(Context& ctx, V& v) {
    v.matrices.clear();
    std::vector<std::string> items;
    for (char c = 'A'; c <= 'Z'; ++c) {
        const CalcValue& m = ctx.ws.matrices.mat[static_cast<std::size_t>(c - 'A')];
        if (m.empty()) continue;
        v.matrices.push_back(c);
        items.push_back(std::string("Mat ") + c + "  " + std::to_string(m.rows) + "\xC3\x97" + std::to_string(m.cols));
    }
    if (items.empty()) { ctx.toast("Nessuna matrice in Run-Matrix"); return; }
    v.shell.showMenu("Da Run-Matrix", std::move(items), MenuMatrixIn);
}

// ---------------------------------------------------------------- variabili, SET UP
void refreshNames(Context& ctx, V& v) {
    v.names.items.clear();
    for (const auto& d : st(ctx).memory.definitions) {
        std::string s = d.name;
        if (!d.parameters.empty()) {
            s += "(";
            for (std::size_t i = 0; i < d.parameters.size(); ++i) s += (i ? "," : "") + d.parameters[i];
            s += ")";
        }
        s += " = " + cas::human(cas::parseShown(d.text));
        v.names.items.push_back(s.size() > 90 ? s.substr(0, 90) + "\xE2\x80\xA6" : s);
    }
    v.names.clampSelection();
}
void openVars(Context& ctx, V& v) { refreshNames(ctx, v); v.page = Page::Vars; refreshBar(v); }
void openRecall(Context& ctx, V& v) {
    v.letters.clear();
    std::vector<std::string> items;
    for (char c = 'A'; c <= 'Z'; ++c) {
        if (!ctx.ws.memory.used(c)) continue;
        v.letters.push_back(c);
        items.push_back(std::string(1, c) + " = " + formNumber(ctx.ws.memory.recall(c)));
    }
    if (items.empty()) { ctx.toast("Nessuna variabile in Run-Matrix"); return; }
    v.shell.showMenu("RECALL da Run-Matrix", std::move(items), MenuRecall);
}
void recall(Context& ctx, V& v, char letter) {
    exact::Value value;
    bool decimal = false;
    cas::Definition d;
    // e ed i sono costanti: restano maiuscole
    d.name = std::string(1, letter == 'E' || letter == 'I' ? letter : static_cast<char>(letter - 'A' + 'a'));
    char number[40];
    std::snprintf(number, sizeof number, "%.15g", ctx.ws.memory.recall(letter));
    const std::string source = ctx.ws.memory.exactRecall(letter, value, decimal) ? exact::toExpression(value) : std::string(number);
    d.text = cas::text(cas::tidy(cas::parse(source)));
    st(ctx).memory.store(d);
    ctx.markDirty();
    ctx.toast((std::string(1, letter) + "\xE2\x86\x92" + d.name).c_str());
    refreshNames(ctx, v);
}
void openSetup(Context& ctx, V& v) {
    const Settings& s = ctx.ws.settings;
    Form form;                                               // prima il modulo, poi la pagina: se manca la memoria si resta qui
    form.fields = {choiceField("Angle", {"Deg", "Rad", "Gra"}, s.angle == AngleMode::Degrees ? 0 : s.angle == AngleMode::Radians ? 1 : 2),
                     choiceField("Complex Mode", {"Real", "a+bi", "r\xE2\x88\xA0\xCE\xB8"}, static_cast<int>(s.complex)),
                     choiceField("Var. reali", {"S\xC3\xAC", "No"}, st(ctx).realVariables ? 0 : 1),
                     choiceField("Mostra + C", {"S\xC3\xAC", "No"}, st(ctx).showConstant ? 0 : 1)};
    v.form = std::move(form);
    v.page = Page::Setup;
    refreshBar(v);
}
void closeSetup(Context& ctx, V& v) {
    Settings& s = ctx.ws.settings;
    const int a = v.form.fields[0].choice;
    s.angle = a == 0 ? AngleMode::Degrees : a == 1 ? AngleMode::Radians : AngleMode::Gradians;
    s.complex = static_cast<ComplexMode>(v.form.fields[1].choice);
    st(ctx).realVariables = v.form.fields[2].choice == 0;
    st(ctx).showConstant = v.form.fields[3].choice == 0;
    setAngleMode(s.angle);
    ctx.markDirty();
    v.page = Page::Sheet;
    v.rows.clear();                                          // «+ C» cambia le righe
    refreshBar(v);
}

// ---------------------------------------------------------------- file
void saveFile(Context& ctx, V& v, const std::string& file) {
    cas::State s = st(ctx);
    s.file = TypedFileMenu::stem(file);
    std::vector<std::uint8_t> bytes;
    cas::encode(s, bytes);
    v.files.save(ctx, file, bytes);
    st(ctx).file = s.file;
    ctx.markDirty();
    ctx.toast(("Salvato " + file).c_str());
}
void openFile(Context& ctx, V& v, const std::string& file) {
    const std::vector<std::uint8_t> bytes = v.files.load(ctx, file);
    cas::State s;
    if (!cas::decode(s, bytes.data(), bytes.size())) throw MathError("Data ERROR: file danneggiato");
    s.file = TypedFileMenu::stem(file);
    st(ctx) = std::move(s);
    v.rows.clear();
    v.selected = v.editing = -1;
    v.field.start(ctx, "");
    ctx.markDirty();
    ctx.toast(("Aperto " + file).c_str());
}
void filesKey(Context& ctx, V& v, const KeyEvent& ev) {
    const auto purpose = v.files.purpose();
    const int r = v.files.key(ev);
    if (r == 0) return;
    const std::string file = v.files.file();
    v.files.close();
    v.page = Page::Sheet;
    if (r < 0) return;
    if (purpose == TypedFileMenu::Purpose::SaveAs) saveFile(ctx, v, file);
    else if (purpose == TypedFileMenu::Purpose::Open) {
        v.pendingFile = file;
        if (st(ctx).history.empty() && st(ctx).memory.definitions.empty()) openFile(ctx, v, file);
        else v.shell.confirm.open("Aprire " + file + "? La sessione attuale si perde", ConfirmOpen);
    }
}

// ---------------------------------------------------------------- azioni e menu
void action(Context& ctx, V& v, int a) {
    switch (a) {
    case ActAlgebra: menu(v, kAlgebra, std::size(kAlgebra), "ALGEB", MenuAlgebra); break;
    case ActCalculus: menu(v, kCalculus, std::size(kCalculus), "CALC", MenuCalculus); break;
    case ActSolve: menu(v, kSolve, std::size(kSolve), "SOLVE", MenuSolve); break;
    case ActCatalog: v.page = Page::Catalog; refreshBar(v); break;
    case ActInsertCommand: case ActExample: {
        std::size_t n = 0;
        const cas::HelpItem& h = cas::helpItems(n)[v.catalog];
        v.page = Page::Sheet; v.selected = -1; refreshBar(v);
        if (a == ActExample) launch(ctx, v, h.example, "", -1);           // la riga che si sta scrivendo resta com'e'
        else v.field.editor().insertText(std::string(h.name) + "(");
        break;
    }
    case ActMatrix: menu(v, kMatrix, std::size(kMatrix), "MAT/CPLX", MenuMatrix); break;
    case ActMulti: menu(v, kMulti, std::size(kMulti), "MULTI", MenuMulti); break;
    case ActSeries: menu(v, kSeries, std::size(kSeries), "SERIES", MenuSeries); break;
    case ActStudy:
        // sulla riga scelta che ha gia' delle voci: si riaprono
        if (v.selected >= 0 && openDetail(ctx, v, v.selected)) { refreshBar(v); break; }
        menu(v, kStudy, std::size(kStudy), "STUDY", MenuStudy);
        break;
    case ActPlot: if (openPlot(ctx, v)) refreshBar(v); else ctx.toast("Grafico non disponibile"); break;
    case ActCopyItem: {
        const cas::Result* r = detailResult(ctx, v);
        if (r && v.focus < static_cast<int>(r->details.size()) && !r->details[static_cast<std::size_t>(v.focus)].text.empty()) copyText(ctx, r->details[static_cast<std::size_t>(v.focus)].text);
        else ctx.toast("Niente da copiare in questa voce");
        break;
    }
    case ActZoomIn: plotZoom(v, 2); break;
    case ActZoomOut: plotZoom(v, 0.5); break;
    case ActZoomOriginal: plotZoom(v, 0); break;
    case ActMark: nextMark(v); break;
    case ActToGraph: {
        const cas::Result* r = detailResult(ctx, v);
        if (r && r->plot.function.find('\n') != std::string::npos) ctx.toast("Una funzione a tratti non sta in una riga Y");
        else if (r) writeFunction(ctx, r->plot.function, AppId::Graph);
        break;
    }
    case ActMath: v.shell.showMenu("MATH", std::vector<std::string>(std::begin(kMath), std::end(kMath)), MenuMath); break;
    case ActDecimal: {
        const int i = chosenRow(ctx, v);
        if (i < 0) break;
        Entry& e = st(ctx).history[static_cast<std::size_t>(i)];
        if (e.result.approx.empty()) { ctx.toast(e.result.state == ResultState::Value ? "Nessun valore decimale diverso" : "Nessun risultato"); break; }
        e.showApprox = !e.showApprox;
        v.rows[static_cast<std::size_t>(i)] = Row{};
        v.scrollX = v.scrollY = 0;
        ctx.markDirty();
        break;
    }
    case ActCopy: copyResult(ctx, v); break;
    case ActGraph: sendFunction(ctx, v, AppId::Graph); break;
    case ActTable: sendFunction(ctx, v, AppId::Table); break;
    case ActMatrixOut: matrixOut(ctx, v); break;
    case ActMatrixIn: matrixIn(ctx, v); break;
    case ActVars: openVars(ctx, v); break;
    case ActDeleteAll:
        if (st(ctx).history.empty()) ctx.toast("Cronologia vuota");
        else v.shell.confirm.open("Cancellare tutta la cronologia?", ConfirmDeleteAll);
        break;
    case ActOpen: v.files.openList(ctx, TypedFileMenu::Purpose::Open); v.page = Page::Files; break;
    case ActSave: v.files.openSaveAs(ctx, st(ctx).file); v.page = Page::Files; break;
    case ActRecall: openRecall(ctx, v); break;
    case ActInsert: {
        const auto& d = st(ctx).memory.definitions;
        if (d.empty()) break;
        const auto& p = d[static_cast<std::size_t>(v.names.selected)];
        v.page = Page::Sheet; refreshBar(v);
        v.field.editor().insertText(p.parameters.empty() ? p.name : p.name + "(");
        break;
    }
    case ActDelete:
        if (st(ctx).memory.definitions.empty()) break;
        st(ctx).memory.definitions.erase(st(ctx).memory.definitions.begin() + v.names.selected);
        ctx.markDirty();
        refreshNames(ctx, v);
        break;
    case ActClear:
        if (!st(ctx).memory.definitions.empty()) v.shell.confirm.open("Cancellare variabili e funzioni del CAS?", ConfirmClearVars);
        break;
    case ActOk: closeSetup(ctx, v); break;
    default: break;
    }
}
void confirmed(Context& ctx, V& v, int tag, bool yes) {
    if (!yes) return;
    if (tag == ConfirmDeleteAll) { st(ctx).history.clear(); st(ctx).memory.ans.clear(); v.rows.clear(); v.selected = v.editing = -1; ctx.markDirty(); }
    if (tag == ConfirmClearVars) { st(ctx).memory.definitions.clear(); refreshNames(ctx, v); ctx.markDirty(); }
    if (tag == ConfirmOpen) openFile(ctx, v, v.pendingFile);
    if (tag == ConfirmMatrix) storeMatrix(ctx, v);
}
void chosen(Context& ctx, V& v, int tag, int i) {
    if (i < 0) return;
    const auto k = static_cast<std::size_t>(i);
    NaturalEditor& ed = v.field.editor();
    if (tag == MenuAlgebra) applyCommand(ctx, v, kAlgebra[k]);
    if (tag == MenuCalculus) applyCommand(ctx, v, kCalculus[k]);
    if (tag == MenuSolve) applyCommand(ctx, v, kSolve[k]);
    if (tag == MenuMatrixOut) {
        v.letter = static_cast<char>('A' + i);
        if (ctx.ws.matrices.mat[k].empty()) storeMatrix(ctx, v);
        else v.shell.confirm.open(std::string("Sostituire Mat ") + v.letter + "?", ConfirmMatrix);
    }
    if (tag == MenuMatrixIn && k < v.matrices.size()) { v.selected = -1; ed.insertText(cas::importMatrix(ctx.ws.matrices.mat[static_cast<std::size_t>(v.matrices[k] - 'A')])); }
    if (tag == MenuMatrix) applyCommand(ctx, v, kMatrix[k]);
    if (tag == MenuMulti) applyCommand(ctx, v, kMulti[k]);
    if (tag == MenuSeries) applyCommand(ctx, v, kSeries[k]);
    if (tag == MenuStudy) applyCommand(ctx, v, kStudy[k]);
    if (tag == MenuCopy && k < v.values.size()) copyText(ctx, v.values[k]);
    if (tag == MenuRecall && k < v.letters.size()) recall(ctx, v, v.letters[k]);
    if (tag == MenuVariable && k < v.shell.menu.items.size()) launch(ctx, v, v.input, v.shell.menu.items[k], v.target);
    if (tag == MenuMath) {
        v.selected = -1;
        switch (i) {
        case 0: ed.insertFraction(); break;
        case 1: ed.insertRadical(); break;
        case 2: ed.insertRootTemplate(); break;
        case 3: ed.insertPower(); break;
        case 4: ed.insertAbs(); break;
        case 5: ed.insertExp(); break;
        case 6: ed.insertText("ln("); break;
        case 7: ed.insertText("pi"); break;
        case 8: ed.insertSymbol("\xE2\x88\x9E"); break;
        case 9: ed.insertText("="); break;
        case 10: ed.insertSymbol("\xE2\x89\xA4"); break;
        case 11: ed.insertSymbol("\xE2\x89\xA5"); break;
        case 12: ed.insertSymbol("\xE2\x89\xA0"); break;
        case 13: ed.insertSymbol("\xE2\x86\x92"); break;
        case 14: ed.insertText("Ans"); break;
        case 15: ed.insert('i'); break;
        case 16: ed.insertText("piecewise("); break;
        default: ed.insertSymbol("\xE2\x80\xB2"); break;
        }
    }
}

void selectRow(V& v, int i) { v.selected = i; v.scrollX = v.scrollY = 0; }
// Tasti con una riga della cronologia scelta; falso: il tasto e' per l'input.
bool rowKey(Context& ctx, V& v, const KeyEvent& ev) {
    const int n = static_cast<int>(st(ctx).history.size());
    ensureRows(ctx, v);
    const Row& r = v.rows[static_cast<std::size_t>(v.selected)];
    const int room = ui::ContentBottom - ui::ContentTop - 30, tall = std::max(0, r.height - room), wide = std::max(0, r.out.width - outputWidth());
    switch (ev.key) {
    case Key::Up:
        if (v.scrollY > 0) v.scrollY = std::max(0, v.scrollY - 40);
        else if (v.selected > 0) selectRow(v, v.selected - 1);
        return true;
    case Key::Down:
        if (v.scrollY < tall) { v.scrollY = std::min(tall, v.scrollY + 40); return true; }
        if (v.selected + 1 < n) selectRow(v, v.selected + 1); else selectRow(v, -1);
        return true;
    case Key::Left: v.scrollX = std::max(0, v.scrollX - 64); return true;
    case Key::Right: v.scrollX = std::min(wide, v.scrollX + 64); return true;
    case Key::Home: v.scrollX = 0; return true;
    case Key::End: v.scrollX = wide; return true;
    case Key::Exit: selectRow(v, -1); return true;
    case Key::Exe: {                                          // modifica
        const int i = v.selected;
        v.field.start(ctx, st(ctx).history[static_cast<std::size_t>(i)].input);
        v.editing = i;
        selectRow(v, -1);
        return true;
    }
    case Key::Del: case Key::DelForward: {
        auto& h = st(ctx).history;
        h.erase(h.begin() + v.selected);
        v.rows.clear();
        v.editing = -1;
        selectRow(v, std::min(v.selected, static_cast<int>(h.size()) - 1));
        ctx.markDirty();
        return true;
    }
    case Key::Char:
        if (ev.ctrl && (ev.ch == 'c' || ev.ch == 'C')) { copyResult(ctx, v); return true; }
        selectRow(v, -1);
        return false;
    default: return false;
    }
}
} // namespace

CasApp::CasApp() = default;
CasApp::~CasApp() { if (v_) stop(*v_); }

void CasApp::enter(Context& ctx) {
    setAngleMode(ctx.ws.settings.angle);
    v_ = std::make_unique<View>();
    v_->field.start(ctx, ctx.casRequest.input);               // "" oppure cio' che manda un'altra modalita'
    v_->origin = ctx.casRequest.input.empty() ? AppId::MainMenu : ctx.casRequest.from;
    refreshBar(*v_);
    // La memoria del motore torna tutta in leave(). Se ora manca, si entra lo stesso (la
    // cronologia si legge) e lo riprova, o lo dice, il primo calcolo.
    try { cas::Engine::open(); } catch (const std::bad_alloc&) {}
    if (!ctx.casRequest.input.empty() && ctx.casRequest.run) launch(ctx, *v_, ctx.casRequest.input, "", -1);
}
void CasApp::leave(Context&) {
    if (v_) stop(*v_);
    v_.reset();
    cas::Engine::close();
}

bool CasApp::tick(Context& ctx) {
    if (!v_) return false;
    View& v = *v_;
    if (!v.runner.running()) return plotTick(v);
    try {
        v.runner.tick([&ctx] { return ctx.now(); });
    } catch (...) {                                           // un'eccezione del nostro codice: il calcolo si perde, la sessione no
        stop(v);
        throw;
    }
    if (!v.runner.running()) { finish(ctx, v); return true; }
    if (static_cast<std::uint32_t>(ctx.now() - v.drawn) < 150) return false;   // ridisegnare a ogni passo ruberebbe tempo al calcolo
    v.drawn = ctx.now();
    return true;
}

void CasApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) return;
    View& v = *v_;
    if (v.runner.running()) {
        if (ev.is(Key::AC) || ev.is(Key::Exit)) { v.runner.interrupt(); finish(ctx, v); }
        return;
    }
    if (v.files.active()) { filesKey(ctx, v, ev); return; }
    if (v.shell.modalKey(ev, [&](int tag, bool yes) { confirmed(ctx, v, tag, yes); }, [](int) {}, [&](int tag, int i) { chosen(ctx, v, tag, i); })) return;
    if (v.page == Page::Setup) {
        if (ev.is(Key::Exit) || ev.is(Key::F6)) { closeSetup(ctx, v); return; }
        (void)v.form.key(ctx, ev);
        return;
    }
    const int a = v.shell.fkeys.key(ev, ctx.shift());
    if (a >= 0) { action(ctx, v, a); return; }
    if (a == FKeyBar::Handled) return;
    if (v.page == Page::Catalog) {
        if (ev.is(Key::Exit)) { v.page = Page::Sheet; refreshBar(v); return; }
        if (ev.is(Key::Exe)) { action(ctx, v, ActInsertCommand); return; }
        (void)catalogKey(v, ev);
        return;
    }
    if (v.page == Page::Plot) {
        if (ev.is(Key::Exit)) { v.plot.reset(); v.page = Page::Detail; refreshBar(v); return; }
        (void)plotKey(v, ev);
        return;
    }
    if (v.page == Page::Detail) {
        if (ev.is(Key::Exit)) { v.page = Page::Sheet; v.blocks.clear(); v.scrollX = v.scrollY = 0; v.detailRow = -1; refreshBar(v); return; }
        if (ev.is(Key::Char) && ev.ctrl && (ev.ch == 'c' || ev.ch == 'C')) { action(ctx, v, ActCopyItem); return; }
        (void)detailKey(v, ev);
        return;
    }
    if (ev.is(Key::Setup)) { openSetup(ctx, v); return; }
    if (v.page == Page::Vars) {
        if (ev.is(Key::Exit) || ev.is(Key::Vars)) { v.page = Page::Sheet; refreshBar(v); return; }
        if (ev.is(Key::Exe)) { action(ctx, v, ActInsert); return; }
        if (ev.is(Key::Del) || ev.is(Key::DelForward)) { action(ctx, v, ActDelete); return; }
        (void)v.names.key(ev);
        return;
    }
    if (ev.is(Key::Char) && ev.ch == '4' && ctx.shift()) { action(ctx, v, ActCatalog); return; }     // SHIFT 4: CATALOG, come in Run-Matrix
    if (ev.is(Key::Vars)) { openVars(ctx, v); return; }
    if (ev.is(Key::Optn)) { action(ctx, v, ActMath); return; }
    if (v.selected >= 0 && rowKey(ctx, v, ev)) return;
    if (ev.is(Key::Exe)) { execute(ctx, v); return; }
    if (ev.is(Key::Exit)) {
        if (v.editing >= 0) { v.editing = -1; v.field.start(ctx, ""); return; }
        if (v.origin != AppId::MainMenu) { ctx.returnTo(v.origin); return; }
        ctx.home();
        return;
    }
    if (ev.is(Key::Char) && ev.ch == '\'' && !ev.ctrl) { v.field.editor().clearErrorMark(); v.field.editor().insertSymbol("\xE2\x80\xB2"); return; }   // y' di dsolve
    if (ev.is(Key::Up) && !v.field.key(ctx, ev)) {
        if (!st(ctx).history.empty()) selectRow(v, static_cast<int>(st(ctx).history.size()) - 1);
        return;
    }
    if (ev.is(Key::Up)) return;
    (void)v.field.key(ctx, ev);
}

CasApp::Probe CasApp::probe(Context& ctx) const {
    Probe p;
    if (!v_) return p;
    const View& v = *v_;
    p.screen = v.page == Page::Setup ? "setup" : v.page == Page::Vars ? "vars" : v.files.active() ? "files" : v.page == Page::Detail ? "detail" : v.page == Page::Plot ? "plot" : v.page == Page::Catalog ? "catalog" : "sheet";
    p.items = static_cast<int>(v.blocks.size());
    p.focus = v.page == Page::Catalog ? v.catalog : v.focus;
    p.drawn = v.page == Page::Plot && plotDone(v);
    p.caption = plotCaption(v);
    p.input = v.field.text();
    p.selected = v.selected;
    p.editing = v.editing;
    p.running = v.runner.running();
    p.menu = v.shell.modalOpen();
    p.confirm = v.shell.confirm.active();
    p.scrollX = v.scrollX;
    p.scrollY = v.scrollY;
    const char* labels[6];
    v.shell.fkeys.labels(ctx.shift(), labels);
    for (std::size_t i = 0; i < 6; ++i) p.fkeys[i] = labels[i] ? labels[i] : "";
    return p;
}
} // namespace fx::app
