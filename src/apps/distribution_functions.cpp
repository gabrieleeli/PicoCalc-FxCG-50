// Distribution: le 24 funzioni P.D, C.D e inverse della v1.18.0 (EX-01 di
// docs/reports/ANALISI_FONTI_v1.32.0.md, estensione: nella fx-CG50 stanno in Statistics
// > DIST), dietro F6 PD/CD della schermata di scelta: Data Variable o List, Tail, L.List
// o 0, Save Res, Ans e ListAns, grafico delle continue, avviso delle inverse discrete.
// Stesso nucleo del DIST di Statistics (dist_core).
#include "distribution_ui.hpp"
#include <algorithm>
#include <cmath>

namespace fx::app {
using namespace ui::theme;
namespace distui {
namespace {
const FKeyPage kMenuPage{{{"SELECT", ActSelect}, {}, {}, {}, {}, {}}};
const FKeyMenu kMenuMenu{&kMenuPage, 1, nullptr};
const FKeyPage kFormPage{{{"CALC", ActCalc}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kFormMenu{&kFormPage, 1, nullptr};
const FKeyPage kCalcPage{{{"CALC", ActCalc}, {}, {}, {}, {}, {}}};
const FKeyMenu kCalcMenu{&kCalcPage, 1, nullptr};
const FKeyPage kDrawPage{{{}, {}, {}, {}, {}, {"DRAW", ActDraw}}};
const FKeyMenu kDrawMenu{&kDrawPage, 1, nullptr};
const FKeyPage kEmptyPage{{{}, {}, {}, {}, {}, {}}};
const FKeyMenu kEmptyMenu{&kEmptyPage, 1, nullptr};
std::vector<std::string> lists(const char* first) {
    std::vector<std::string> v;
    if (first) v.emplace_back(first);
    for (int i = 1; i <= 26; ++i) v.push_back("List " + std::to_string(i));
    return v;
}
class OneStep final : public step::Task {
public:
    explicit OneStep(std::function<void()> fn) : fn_(std::move(fn)) {}
    bool step(step::Budget&) override { fn_(); done_ = 1; return true; }
    std::size_t total() const override { return 1; }
    std::size_t done() const override { return done_; }
private:
    std::function<void()> fn_;
    std::size_t done_{0};
};
dist::Kind kindOf(Context& ctx) { return dist::kindAt(st(ctx).kind); }
int fieldAt(const Form& f, const std::string& label) {
    for (std::size_t i = 0; i < f.fields.size(); ++i) if (f.fields[i].label == label) return static_cast<int>(i);
    return -1;
}
int choice(const Form& f, const std::string& label) { const int i = fieldAt(f, label); return i < 0 ? 0 : f.fields[static_cast<std::size_t>(i)].choice; }
void resultsBar(V& v) { v.shell.fkeys.set(v.page == Page::Results && v.curve.available ? &kDrawMenu : &kEmptyMenu); }
// Il modulo nello stato (scelte subito, numeri validi soltanto): garanzia forte.
void applyForm(Context& ctx, V& v, bool numbers) {
    dmode::State s = st(ctx);
    const dist::Kind k = kindOf(ctx);
    const auto spec = dist::paramSpecs(k);
    const std::size_t args = dist::argCount(k);
    const bool list = choice(v.form, "Data") == 0;
    s.tail = static_cast<std::uint8_t>(choice(v.form, "Tail"));
    s.saveRes = static_cast<std::uint8_t>(choice(v.form, "Save Res"));
    if (s.listData && list) {
        const auto labels = dist::listLabels(k);
        int first = choice(v.form, labels[0]);
        if (dist::lowerListOptional(k)) { s.lowerZero = first == 0; first = std::max(0, first - 1); }
        if (!dist::lowerListOptional(k) || !s.lowerZero) s.list1 = static_cast<std::uint8_t>(first);
        if (labels.size() > 1) s.list2 = static_cast<std::uint8_t>(choice(v.form, labels[1]));
    }
    if (numbers) {
        std::vector<double> values = dmode::paramsOf(s, s.kind);
        for (std::size_t i = s.listData ? args : 0; i < spec.size(); ++i) {
            const int fi = fieldAt(v.form, spec[i].label);
            if (fi >= 0) values[i] = evalNumber(ctx, v.form.fields[static_cast<std::size_t>(fi)].text);
        }
        s.params[s.kind] = values;
    }
    const bool rebuild = s.listData != list;
    s.listData = list;
    if (!(s == st(ctx))) { st(ctx) = s; ctx.markDirty(); }
    if (rebuild) buildForm(ctx, v);
}
void saveRes(Context& ctx, int choiceIndex, const std::vector<double>& values) {
    if (choiceIndex <= 0 || values.empty()) return;
    ctx.ws.setList(static_cast<std::size_t>(choiceIndex - 1), values);
    ctx.markDirty();
}
void calculateList(Context& ctx, V& v, dist::Kind k, const dist::Input& in, int save) {
    const dmode::State& s = st(ctx);
    const bool zero = dist::lowerListOptional(k) && s.lowerZero;
    std::vector<double> first = ctx.ws.lists[zero ? s.list2 : s.list1];
    std::vector<double> second = k.func == dist::Func::CD && !zero ? ctx.ws.lists[s.list2] : std::vector<double>{};
    if (k.func == dist::Func::CD && !zero && second.empty()) throw DimensionError("Dimension ERROR: lista vuota");
    auto task = std::make_unique<dist::ListTask>(k, in, std::move(first), std::move(second));
    dist::ListTask* t = task.get();
    V* self = &v;
    start(v, std::move(task), [self, t, k, save](Context& c) {
        V& w = *self;
        const std::vector<double>& out = t->results();
        CalcValue lv = CalcValue::list(out.size());
        lv.re = out;
        c.ws.storeCollectionAnswer(lv);
        saveRes(c, save, out);
        w.results.clear();
        w.results.title = std::string(dist::kindName(k)) + (k.func == dist::Func::Inv ? "  xInv" : "  p");
        for (const auto& column : t->extra()) w.results.title += "  " + column.first;
        for (std::size_t i = 0; i < out.size(); ++i) {
            std::string row = formatReal(out[i], c.ws.settings.display);
            for (const auto& column : t->extra()) row += "  " + dmode::fieldText(column.second[i]);
            w.results.add(std::to_string(i + 1), row);
        }
        w.curve = {};
        st(c).hasResult = true;
        st(c).lastResult = out.empty() ? 0 : out.front();
        c.markDirty();
        w.page = Page::Results;
        resultsBar(w);
    }, true);
}
void calculate(Context& ctx, V& v, bool draw) {
    applyForm(ctx, v, true);
    const dmode::State& s = st(ctx);
    const dist::Kind k = kindOf(ctx);
    dist::Input in;
    in.values = dmode::paramsOf(s, s.kind);
    in.tail = static_cast<dist::Tail>(s.tail);
    const int save = s.saveRes;
    v.drawAfter = draw;
    if (s.listData) { calculateList(ctx, v, k, in, save); return; }
    auto result = std::make_shared<dist::Result>();
    auto warning = std::make_shared<dist::InverseCheck>();
    V* self = &v;
    start(v, std::make_unique<OneStep>([result, warning, k, in] { *result = dist::compute(k, in); *warning = dist::checkInverse(k, in, result->main); }),
          [self, result, warning, k, in, save](Context& c) {
        V& w = *self;
        w.results.clear();
        w.results.title = dist::kindName(k);
        std::vector<double> values;
        w.lines.clear();
        for (const auto& [label, value] : result->rows) {
            w.results.add(label, formatReal(value, c.ws.settings.display));
            values.push_back(value);
            w.lines.push_back(label + "=" + formatReal(value, c.ws.settings.display));
        }
        c.ws.memory.setAnswer(result->main);
        saveRes(c, save, values);
        st(c).hasResult = true;
        st(c).lastResult = result->main;
        c.markDirty();
        w.warning = *warning;
        w.curve = dist::graphModel(k, in, *result);
        w.curve.color = st(c).set(k.family).color;             // il colore della distribuzione (18-8)
        w.page = w.drawAfter && w.curve.available ? Page::Curve : Page::Results;
        resultsBar(w);
    }, true);
}
void openMenu(V& v) { v.page = Page::Functions; v.shell.fkeys.set(&kMenuMenu); }
} // namespace

void openFunctions(Context& ctx, V& v) {
    if (v.kinds.items.empty())
        for (std::size_t i = 0; i < dist::KindCount; ++i) v.kinds.items.push_back(std::string(dist::kindKey(dist::kindAt(i))) + "  " + dist::kindName(dist::kindAt(i)));
    v.kinds.selected = st(ctx).kind;
    openMenu(v);
}
void buildForm(Context& ctx, V& v) {
    const dmode::State& s = st(ctx);
    const dist::Kind k = kindOf(ctx);
    const auto spec = dist::paramSpecs(k);
    const std::vector<double> values = dmode::paramsOf(s, s.kind);
    const std::size_t args = dist::argCount(k);
    std::vector<FormField> f;
    f.push_back(choiceField("Data", {"List", "Variable"}, s.listData ? 0 : 1));
    if (dist::hasTail(k)) f.push_back(choiceField("Tail", {"Left", "Right", "Central"}, s.tail));
    if (s.listData) {
        const auto labels = dist::listLabels(k);
        if (dist::lowerListOptional(k)) f.push_back(choiceField(labels[0], lists("0"), s.lowerZero ? 0 : s.list1 + 1));
        else f.push_back(choiceField(labels[0], lists(nullptr), s.list1));
        if (labels.size() > 1) f.push_back(choiceField(labels[1], lists(nullptr), s.list2));
    }
    for (std::size_t i = s.listData ? args : 0; i < spec.size(); ++i) f.push_back(numberField(spec[i].label, formNumber(values[i])));
    f.push_back(choiceField("Save Res", lists("None"), s.saveRes));
    const int sel = v.form.selected;
    v.form.fields = std::move(f);
    v.form.selected = std::min(std::max(0, sel), static_cast<int>(v.form.fields.size()) - 1);
    v.shell.fkeys.set(dist::continuous(k.family) ? &kFormMenu : &kCalcMenu);
}
bool functionsKey(Context& ctx, V& v, const KeyEvent& ev) {
    switch (v.page) {
    case Page::Functions:
        if (ev.is(Key::Exe) || v.shell.fkeys.key(ev, false) == ActSelect) {
            st(ctx).kind = static_cast<std::uint8_t>(v.kinds.selected);
            ctx.markDirty();
            v.form.selected = 0;
            buildForm(ctx, v);
            v.page = Page::Form;
            return true;
        }
        if (ev.is(Key::Exit)) { toPage(ctx, v, Page::Select); return true; }
        (void)v.kinds.key(ev, 10);
        return true;
    case Page::Form: {
        if (v.form.editing()) { (void)v.form.key(ctx, ev); if (!v.form.editing()) applyForm(ctx, v, true); return true; }
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActCalc || a == ActDraw) { calculate(ctx, v, a == ActDraw); return true; }
        if (ev.is(Key::Exit)) { openMenu(v); return true; }
        (void)v.form.key(ctx, ev);
        applyForm(ctx, v, false);
        return true;
    }
    case Page::Results: {
        const int a = v.shell.fkeys.key(ev, false);
        if (a == ActDraw && v.curve.available) { v.page = Page::Curve; v.shell.fkeys.set(&kEmptyMenu); return true; }
        if (ev.is(Key::Exit)) { v.page = Page::Form; buildForm(ctx, v); return true; }
        (void)v.results.key(ev);
        return true;
    }
    case Page::Curve:
        if (ev.is(Key::Exit) || ev.is(Key::Exe)) { v.page = Page::Results; resultsBar(v); }
        return true;
    default: return false;
    }
}
void drawFunctions(Context& ctx, V& v, gfx::Canvas& c) {
    const int top = ui::ContentTop;
    switch (v.page) {
    case Page::Functions:
        drawModeHeader(c, "PD / CD / Inv  (24)");
        v.kinds.draw(c, gfx::Rect{0, top + 18, ui::ScreenW, ui::ContentBottom - top - 18}, 20);
        break;
    case Page::Form:
        drawModeHeader(c, dist::kindName(kindOf(ctx)));
        v.form.draw(c, top + 20, ui::ContentBottom);
        break;
    case Page::Results: v.results.draw(c, top + 1, ui::ContentBottom); break;
    case Page::Curve: drawDistributionGraph(c, gfx::Rect{0, top, ui::ScreenW, ui::ContentBottom - top}, v.curve, v.lines); break;
    default: break;
    }
}
} // namespace distui
} // namespace fx::app
