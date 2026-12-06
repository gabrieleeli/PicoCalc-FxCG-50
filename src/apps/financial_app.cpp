// FINANCIAL (v1.17.0, modalita' Base; solo Pimoroni Pico Plus 2 W).
// Funzioni minime del capitolo 7 del manuale fx-CG50 (descrizione del
// comportamento, nessun codice copiato): interesse semplice, interesse composto
// TVM che risolve n, I%, PV, PMT o FV con il pagamento BGN o END, flussi di
// cassa (NPV, IRR, PBP, NFV), ammortamento (BAL, INT, PRN, ΣINT, ΣPRN),
// conversione dei tassi (APR <-> EFF) e giorni tra due date. Ogni risultato si
// copia in Ans (F6). I calcoli sono quelli di OPTN › TVM (calc_library) e le
// variabili TVM sono quelle di VARS › TVM.
#include "apps.hpp"
#include "financial.hpp"
#include <algorithm>
#include <cmath>
#include <cstdio>

namespace fx::app {
using namespace ui::theme;
namespace {
enum Page : int { Menu = 0, Simple, Compound, Cash, Amort, Convert, Days };
const char* const kPageNames[] = {"Financial", "Simple Interest", "Compound Interest", "Cash Flow", "Amortization", "Interest Conversion", "Day Calculation"};
enum Act : int { ActSI = 0, ActSFV, ActN, ActI, ActPV, ActPMT, ActFV, ActNPV, ActIRR, ActPBP, ActNFV, ActBAL, ActINT, ActPRN, ActSINT, ActSPRN,
                 ActEFF, ActAPR, ActPRD, ActAns, ActOpen, ActSaveAs };
const FKeyPage kFilePage{{{"OPEN", ActOpen}, {"SAVE\xC2\xB7" "AS", ActSaveAs}, {}, {}, {}, {}}};
const FKeyMenu kFileMenu{&kFilePage, 1, nullptr};
const FKeyPage kMenuPage{{{}, {}, {}, {}, {"FILE", -1, &kFileMenu}, {}}};
const FKeyMenu kMenuMenu{&kMenuPage, 1, nullptr};
const FKeyPage kSimplePage{{{"SI", ActSI}, {"SFV", ActSFV}, {}, {}, {}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyPage kCompoundPage{{{"n", ActN}, {"I%", ActI}, {"PV", ActPV}, {"PMT", ActPMT}, {"FV", ActFV}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyPage kCashPage{{{"NPV", ActNPV}, {"IRR", ActIRR}, {"PBP", ActPBP}, {"NFV", ActNFV}, {}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyPage kAmortPage1{{{"BAL", ActBAL}, {"INT", ActINT}, {"PRN", ActPRN}, {"\xCE\xA3" "INT", ActSINT}, {"\xCE\xA3" "PRN", ActSPRN}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyPage kConvertPage{{{"\xE2\x96\xB6" "EFF", ActEFF}, {"\xE2\x96\xB6" "APR", ActAPR}, {}, {}, {}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyPage kDaysPage{{{"PRD", ActPRD}, {}, {}, {}, {}, {"\xE2\x86\x92" "Ans", ActAns}}};
const FKeyMenu kSimpleMenu{&kSimplePage, 1, nullptr}, kCompoundMenu{&kCompoundPage, 1, nullptr}, kCashMenu{&kCashPage, 1, nullptr},
               kAmortMenu{&kAmortPage1, 1, nullptr}, kConvertMenu{&kConvertPage, 1, nullptr}, kDaysMenu{&kDaysPage, 1, nullptr};
const FKeyMenu* menuOf(int page) {
    switch (page) {
    case Simple: return &kSimpleMenu;
    case Compound: return &kCompoundMenu;
    case Cash: return &kCashMenu;
    case Amort: return &kAmortMenu;
    case Convert: return &kConvertMenu;
    case Days: return &kDaysMenu;
    default: return &kMenuMenu;
    }
}
} // namespace

struct FinancialApp::View {
    ModeShell shell;
    TypedFileMenu files{files::FileType::Financial};
    SelectList pages;
    Form form;
    int page{Menu};
    std::string resultLabel;
    double result{0};
    bool haveResult{false};
};

FinancialApp::FinancialApp() = default;
FinancialApp::~FinancialApp() = default;

namespace {
fin::Tvm tvmOf(Context& ctx) {
    const ModeVariables& m = ctx.ws.modeVars;
    fin::Tvm t;
    t.n = m.tvmN; t.i = m.tvmI; t.pv = m.tvmPV; t.pmt = m.tvmPMT; t.fv = m.tvmFV; t.py = m.tvmPY; t.cy = m.tvmCY;
    return t;
}
void storeTvm(Context& ctx, const fin::Tvm& t) {
    ModeVariables& m = ctx.ws.modeVars;
    m.tvmN = t.n; m.tvmI = t.i; m.tvmPV = t.pv; m.tvmPMT = t.pmt; m.tvmFV = t.fv; m.tvmPY = t.py; m.tvmCY = t.cy;
    ctx.markDirty();
}
std::string dateNumbers(const fin::Date& d) { return formNumber(d.m) + "," + formNumber(d.d) + "," + formNumber(d.y); }
std::vector<double> cashOf(Context& ctx) {
    const CalcValue cv = evaluateAny(*parseExpression("List " + std::to_string(ctx.ws.financial.cashList)), ctx.ws.evalContext());
    return cv.type == ValueType::List ? cv.re : std::vector<double>{};
}
void fillPage(Context& ctx, FinancialApp::View& v) {
    const fin::State& s = ctx.ws.financial;
    v.form.fields.clear();
    v.form.selected = 0;
    switch (v.page) {
    case Simple:
        v.form.fields = {numberField("n", formNumber(s.smplN)), numberField("I%", formNumber(s.smplI)), numberField("PV", formNumber(s.smplPV))};
        break;
    case Compound: case Amort: {
        const fin::Tvm t = tvmOf(ctx);
        v.form.fields = {numberField("n", formNumber(t.n)), numberField("I%", formNumber(t.i)), numberField("PV", formNumber(t.pv)),
                         numberField("PMT", formNumber(t.pmt)), numberField("FV", formNumber(t.fv)), numberField("P/Y", formNumber(t.py)),
                         numberField("C/Y", formNumber(t.cy))};
        if (v.page == Amort) {
            v.form.fields.insert(v.form.fields.begin(), {numberField("PM1", formNumber(s.pm1)), numberField("PM2", formNumber(s.pm2))});
        }
        break;
    }
    case Cash: v.form.fields = {numberField("I%", formNumber(s.cashI)), numberField("Csh=List", formNumber(s.cashList))}; break;
    case Convert: v.form.fields = {numberField("n", formNumber(s.cnvN)), numberField("I%", formNumber(s.cnvI))}; break;
    case Days:
        v.form.fields = {textField("d1 (m,d,y)", dateNumbers(s.d1)), textField("d2 (m,d,y)", dateNumbers(s.d2))};
        break;
    default: break;
    }
}
// Il modulo nel workspace (prima di ogni calcolo): un valore non valido lascia tutto com'era.
void applyPage(Context& ctx, FinancialApp::View& v) {
    fin::State s = ctx.ws.financial;
    auto n = [&](std::size_t i) { return v.form.number(ctx, i); };
    switch (v.page) {
    case Simple: s.smplN = n(0); s.smplI = n(1); s.smplPV = n(2); break;
    case Compound: case Amort: {
        const std::size_t o = v.page == Amort ? 2 : 0;
        if (v.page == Amort) { s.pm1 = n(0); s.pm2 = n(1); }
        fin::Tvm t;
        t.n = n(o); t.i = n(o + 1); t.pv = n(o + 2); t.pmt = n(o + 3); t.fv = n(o + 4); t.py = n(o + 5); t.cy = n(o + 6);
        storeTvm(ctx, t);
        break;
    }
    case Cash: {
        s.cashI = n(0);
        const double l = n(1);
        if (!(l >= 1 && l <= 26 && l == static_cast<int>(l))) throw MathError("Argument ERROR: List 1-26");
        s.cashList = static_cast<std::uint8_t>(l);
        break;
    }
    case Convert: s.cnvN = n(0); s.cnvI = n(1); break;
    case Days: {
        for (int k = 0; k < 2; ++k) {
            const CalcValue cv = evaluateAny(*parseExpression("{" + v.form.fields[static_cast<std::size_t>(k)].text + "}"), ctx.ws.evalContext());
            if (cv.type != ValueType::List || cv.re.size() != 3) throw MathError("Argument ERROR: data m,d,y");
            fin::Date& d = k == 0 ? s.d1 : s.d2;
            d.m = static_cast<int>(cv.re[0]); d.d = static_cast<int>(cv.re[1]); d.y = static_cast<int>(cv.re[2]);
        }
        break;
    }
    default: break;
    }
    ctx.ws.financial = s;
    ctx.markDirty();
}
void show(FinancialApp::View& v, const std::string& label, double value) {
    v.resultLabel = label;
    v.result = value;
    v.haveResult = true;
}
void calculate(Context& ctx, FinancialApp::View& v, int act) {
    applyPage(ctx, v);
    static const fin::Calc kCalc[] = {fin::Calc::SI, fin::Calc::SFV, fin::Calc::N, fin::Calc::I, fin::Calc::PV, fin::Calc::PMT, fin::Calc::FV,
                                      fin::Calc::NPV, fin::Calc::IRR, fin::Calc::PBP, fin::Calc::NFV, fin::Calc::BAL, fin::Calc::INT, fin::Calc::PRN,
                                      fin::Calc::SINT, fin::Calc::SPRN, fin::Calc::EFF, fin::Calc::APR, fin::Calc::PRD};
    if (act < 0 || act > ActPRD) return;
    fin::Tvm t = tvmOf(ctx);
    const fin::Result r = fin::compute(ctx.ws.financial, t, kCalc[act], cashOf(ctx));
    storeTvm(ctx, t);
    if (act >= ActN && act <= ActFV) { fillPage(ctx, v); v.form.selected = act - ActN; }
    if (!r.lines.empty()) show(v, r.lines[0].name, r.lines[0].value);
}
} // namespace

void FinancialApp::enter(Context& ctx) {
    v_ = std::make_unique<View>();
    for (int p = Simple; p <= Days; ++p) v_->pages.items.push_back(kPageNames[p]);
    v_->shell.fkeys.set(&kMenuMenu);
    if (ctx.inStrip(AppId::Financial)) { v_->page = Compound; fillPage(ctx, *v_); v_->shell.fkeys.set(&kCompoundMenu); }
}
void FinancialApp::leave(Context&) { v_.reset(); }
std::string FinancialApp::screenName() const {
    if (!v_) return "closed";
    static const char* const n[] = {"menu", "simple", "compound", "cash", "amort", "convert", "days"};
    return n[v_->page];
}
bool FinancialApp::tick(Context&) { return false; }

void FinancialApp::key(Context& ctx, const KeyEvent& ev) {
    if (!v_) enter(ctx);
    View& v = *v_;
    if (v.files.active()) {
        if (v.files.key(ev) != 1) return;
        if (v.files.purpose() == TypedFileMenu::Purpose::Open) {
            const auto data = v.files.load(ctx, v.files.file());
            fin::FileData f;
            if (!fin::decodeFile(data.data(), data.size(), f)) throw MathError("Data ERROR: file Financial danneggiato");
            ctx.ws.financial = f.state;
            storeTvm(ctx, f.tvm);
        } else {
            v.files.save(ctx, v.files.file(), fin::encodeFile({ctx.ws.financial, tvmOf(ctx)}));
            ctx.toast("Salvato " + v.files.file());
        }
        return;
    }
    if (ev.is(Key::Setup)) {
        // SET UP: Payment BGN / END (manuale 7-2).
        ctx.ws.financial.set.begin = !ctx.ws.financial.set.begin;
        ctx.markDirty();
        ctx.toast(std::string("Payment: ") + (ctx.ws.financial.set.begin ? "BGN" : "END"));
        return;
    }
    if (v.page == Menu) {
        const int a = v.shell.fkeys.key(ev, ctx.shift());
        if (a == FKeyBar::Handled) return;
        if (a == ActOpen) { v.shell.fkeys.set(&kMenuMenu); v.files.openList(ctx); return; }
        if (a == ActSaveAs) { v.shell.fkeys.set(&kMenuMenu); v.files.openSaveAs(ctx, ""); return; }
        if (ev.is(Key::Exe) || (ev.key == Key::Char && ev.ch >= '1' && ev.ch <= '6')) {
            v.page = ev.key == Key::Char ? ev.ch - '0' : v.pages.selected + 1;
            v.haveResult = false;
            fillPage(ctx, v);
            v.shell.fkeys.set(menuOf(v.page));
            return;
        }
        if (ev.is(Key::Exit)) { if (v.shell.fkeys.inSubmenu()) v.shell.fkeys.back(); else ctx.home(); return; }
        (void)v.pages.key(ev);
        return;
    }
    const bool editing = v.form.editing();
    const int a = editing ? FKeyBar::None : v.shell.fkeys.key(ev, false);
    if (a == ActAns) {
        if (!v.haveResult) return;
        ctx.ws.memory.setAnswer(v.result);
        ctx.markDirty();
        ctx.toast(v.resultLabel + " \xE2\x86\x92 Ans");
        return;
    }
    if (a >= 0) { calculate(ctx, v, a); return; }
    if (!editing && ev.is(Key::Exit)) { v.page = Menu; v.haveResult = false; v.shell.fkeys.set(&kMenuMenu); return; }
    (void)v.form.key(ctx, ev);
}

void FinancialApp::draw(Context& ctx, gfx::Canvas& c) {
    if (!v_) enter(ctx);
    View& v = *v_;
    ui::clear(c);
    ctx.drawStatus(c, "FINANCIAL");
    const int top = ui::ContentTop;
    const std::string head = std::string(kPageNames[v.page]) + "   Payment: " + (ctx.ws.financial.set.begin ? "BGN" : "END");
    drawModeHeader(c, head);
    if (v.page == Menu) {
        v.pages.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, 24);
    } else {
        v.form.draw(c, top + 18, ui::ContentBottom - (v.haveResult ? 22 : 0));
        if (v.haveResult) {
            const int y = ui::ContentBottom - 22;
            c.rect(0, y, ui::ScreenW, 22, SelectSoft, true);
            const std::string t = v.resultLabel + " = " + fmt(ctx, v.result);
            ui::text(c, 6, y + 3, t.c_str(), Ink);
        }
    }
    v.shell.fkeys.draw(c, ctx.shift());
    v.shell.drawModals(c);
    v.files.draw(c);
}
} // namespace fx::app
