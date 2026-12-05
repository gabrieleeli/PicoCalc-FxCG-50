// v1.24.0: nucleo di Recursion alla parita' (sezioni 5-45...5-49; voci RC-02...RC-04,
// RC-09...RC-13, RC-20, RC-22, RC-33...RC-39 di ANALISI_FONTI_v1.24.0): tabelle dei
// tre tipi confrontate con il riferimento Python indipendente
// (tests/recursion_reference.py -> recursion_reference_cases.inc), formule e nomi
// legati, SET, WEB e giudizio, sezione 0x0107 v1/v2, file .pcrecur v1/v2,
// VARS › RECURSION (FORMULA, RANGE, Result), record e ritorno alla v1.23.0.
#include "mode_codec.hpp"
#include "recursion.hpp"
#include "run_matrix.hpp"
#include "test_util.hpp"
#include "typed_files.hpp"
#include "workspace.hpp"
#include <algorithm>
#include <cmath>
#include <cstring>
#include <memory>

#include "recursion_reference_cases.inc"

using namespace fx;

namespace {
bool near(double a, double b) { return std::abs(a - b) <= 1e-9 * std::max(1.0, std::abs(b)); }
rec::Setup setupOf(const RefCase& c) {
    rec::Setup s;
    s.type = static_cast<rec::Type>(c.type);
    s.origin = c.origin;
    s.start = c.start;
    s.end = c.end;
    for (int k = 0; k < 3; ++k) s.f[static_cast<std::size_t>(k)] = c.f[k];
    for (int k = 0; k < 9; ++k) s.init[static_cast<std::size_t>(k)] = c.init[k];
    return s;
}
std::string thrown(const rec::Setup& s, const EvalContext& ec) {
    try {
        (void)rec::table(s, ec);
    } catch (const std::exception& e) {
        return e.what();
    }
    return {};
}

// RC-02...RC-04, RC-10, RC-12, RC-13, RC-36, RC-37: i 20 casi del riferimento Python.
void reference() {
    Workspace ws;
    const EvalContext ec = ws.evalContext();
    int cases = 0, rows = 0;
    for (const RefCase& c : kRefCases) {
        const rec::Setup s = setupOf(c);
        CHECK(rec::validate(s).empty());
        if (c.errorN >= 0) {
            const std::string e = thrown(s, ec);
            const bool ok = e.find("(n=" + std::to_string(c.errorN) + ")") != std::string::npos;
            if (!ok) std::fprintf(stderr, "caso %s: '%s'\n", c.name, e.c_str());
            CHECK(ok);
            ++cases;
            continue;
        }
        std::vector<rec::Row> got;
        try {
            got = rec::table(s, ec);
        } catch (const std::exception& e) {
            std::fprintf(stderr, "caso %s: %s\n", c.name, e.what());
        }
        bool same = static_cast<int>(got.size()) == c.rowCount;
        for (int i = 0; same && i < c.rowCount; ++i) {
            const RefRow& r = kRefRows[c.firstRow + i];
            same = r.n == c.start + i;
            for (int k = 0; k < 3 && same; ++k) same = near(got[static_cast<std::size_t>(i)].v[k], r.v[k]) && near(got[static_cast<std::size_t>(i)].sum[k], r.s[k]);
            if (!same) std::fprintf(stderr, "caso %s: riga n=%d diversa\n", c.name, r.n);
        }
        CHECK(same);
        ++cases;
        rows += c.rowCount;
    }
    CHECK(cases == 20 && rows == static_cast<int>(sizeof kRefRows / sizeof kRefRows[0]));
    // a passi (un termine di tutte le successioni per unita'), anche con l'origine a1
    rec::Setup s = setupOf(kRefCases[2]);                       // fase_manuale: a1, End 10
    rec::Table t(s, ec);
    CHECK(t.total() == 10 && t.done() == 0);
    step::Budget b(4, 0, nullptr);
    CHECK(!t.step(b) && t.done() == 4 && t.rows().size() == 4);
    t.runAll();
    CHECK(t.done() == 10 && t.rows().size() == 10);
    // Start oltre l'origine: le somme partono dalla riga Start
    s = setupOf(kRefCases[11]);
    const auto r = rec::table(s, ec);
    CHECK(r.size() == 6 && r[0].v[0] == 32 && r[0].sum[0] == 32 && r[1].sum[0] == 96);
}

// RC-22: giudizio del WEB, lo stesso del riferimento Python.
void webReference() {
    Workspace ws;
    ws.settings.angle = AngleMode::Radians;
    int n = 0, conv = 0, div = 0, cyc = 0, und = 0;
    for (const RefWeb& w : kRefWebs) {
        rec::WebFunction f(w.f, 0, ws.evalContext());
        const rec::Judgement j = rec::judge(f, w.x0);
        const bool ok = static_cast<int>(j.verdict) == w.verdict && j.period == w.period && near(j.limit, w.limit);
        if (!ok) std::fprintf(stderr, "WEB %s: %d/%d %g\n", w.name, static_cast<int>(j.verdict), j.period, j.limit);
        CHECK(ok);
        ++n;
        conv += w.verdict == 0; div += w.verdict == 1; cyc += w.verdict == 2; und += w.verdict == 3;
    }
    CHECK(n == 12 && conv >= 3 && div >= 2 && cyc >= 2 && und >= 1);   // tutti e quattro i giudizi
    // a passi: 1000 iterazioni al massimo
    rec::WebFunction f("4rec_an(1-rec_an)", 0, ws.evalContext());
    rec::Judge j(f, 0.3);
    step::Budget b(100, 0, nullptr);
    CHECK(!j.step(b) && j.done() == 100 && !j.finished());
    j.runAll();
    CHECK(j.finished() && j.done() == rec::WebSteps && j.result().verdict == rec::Verdict::Undetermined);
    DisplayFormat fmt;
    CHECK_EQ_STR(rec::verdictText({rec::Verdict::Converge, 1, 2}, fmt), "converge a 2");
    CHECK_EQ_STR(rec::verdictText({rec::Verdict::Diverge, 0, 0}, fmt), "diverge");
    CHECK_EQ_STR(rec::verdictText({rec::Verdict::Cycle, 2, 0}, fmt), "ciclo di periodo 2");
    CHECK_EQ_STR(rec::verdictText({rec::Verdict::Undetermined, 0, 0}, fmt), "indeterminato (1000 passi)");
}

// RC-02...RC-06, RC-36: nomi legati ammessi per tipo, sintassi, lunghezza.
void formulas() {
    using rec::Type;
    CHECK(rec::checkFormula(Type::An, "2rec_n+1").empty());
    CHECK(rec::checkFormula(Type::An, "rec_an+1").find("Syntax ERROR") == 0);
    CHECK(rec::checkFormula(Type::An1, "rec_an+rec_bn+rec_cn+rec_n").empty());
    CHECK(rec::checkFormula(Type::An1, "rec_an1").find("an+1") != std::string::npos);
    CHECK(rec::checkFormula(Type::An2, "rec_an1+rec_an+rec_bn1+rec_bn+rec_cn1+rec_cn+rec_n").empty());
    CHECK(!rec::checkFormula(Type::An2, "rec_an2").empty());
    CHECK(rec::checkFormula(Type::An1, "Arec_an+rec_a0").empty());             // A-Z e VARS restano nomi normali
    CHECK(!rec::checkFormula(Type::An1, "2+*").empty());
    CHECK(rec::checkFormula(Type::An1, std::string(256, '1')).find("Memory ERROR") == 0);
    CHECK(rec::usedSequences("rec_an+rec_cn1+rec_n") == 5u && rec::usedSequences("rec_bnstart+rec_n") == 0u);
    CHECK(rec::usedSequences("0.5rec_bn+Krec_cn") == 6u);                     // moltiplicazione implicita
    CHECK_EQ_STR(rec::shown("0.5rec_bn+2rec_n"), "0.5bn+2n");
    CHECK_EQ_STR(rec::shown("rec_an1+rec_bn-rec_n*rec_cn1"), "an+1+bn-n*cn+1");
    CHECK_EQ_STR(rec::shown("rec_bnstart"), "rec_bnstart");
    CHECK_EQ_STR(rec::termName(Type::An2, 1), "bn+2");
    CHECK_EQ_STR(rec::termName(Type::An, 2), "cn");
}

// RC-09, RC-10, RC-36, RC-37: SET (Start < End, origine, termini iniziali) e formule mancanti.
void validation() {
    Workspace ws;
    const EvalContext ec = ws.evalContext();
    rec::Setup s;
    s.type = rec::Type::An1; s.f[0] = "rec_an+1"; s.start = 0; s.end = 5;
    CHECK(rec::validate(s).empty());
    s.start = 5; CHECK(rec::validate(s).find("Range ERROR") == 0);             // Start = End
    s.start = 6; CHECK(rec::validate(s).find("Range ERROR") == 0);
    s.start = 0; s.end = 1000; CHECK(rec::validate(s).find("Range ERROR") == 0);
    s.end = 999; CHECK(rec::validate(s).empty() && rec::table(s, ec).size() == 1000);
    s.end = 5; s.origin = 1; s.start = 0;
    CHECK(rec::validate(s).find("1 <= Start") != std::string::npos);           // Start >= origine
    s.start = 1; CHECK(rec::validate(s).empty());
    s.f[0] = ""; CHECK(rec::validate(s).find("nessuna formula") != std::string::npos);
    s.f[0] = "rec_bn+1"; CHECK(rec::validate(s).find("bn non definita") != std::string::npos);
    s.f[0] = "rec_an+1"; s.init[rec::initIndex(0, 1, 0)] = INFINITY;
    CHECK(rec::validate(s).find("termini iniziali") != std::string::npos);
    s.init = {};
    s.type = rec::Type::An; s.f[0] = "rec_an"; CHECK(rec::validate(s).find("Syntax ERROR") == 0);
    CHECK_THROWS_AS(rec::table(s, ec), SyntaxError);
    // A-Z della memoria letti, mai scritti
    ws.memory.store('K', 3);
    s.type = rec::Type::An1; s.origin = 0; s.start = 0; s.end = 3; s.f[0] = "Krec_an"; s.init[0] = 1;
    const auto rows = rec::table(s, ws.evalContext());
    CHECK(rows.size() == 4 && rows[3].v[0] == 27 && ws.memory.recall('K') == 3);
}

// RC-20, RC-21: WEB (solo an+1 = f(an) della stessa successione) e vertici della ragnatela.
void web() {
    Workspace ws;
    rec::Setup s;
    s.type = rec::Type::An1; s.f = {"0.5rec_an+1", "rec_bn+rec_n", "rec_an"};
    CHECK(rec::webCheck(s, 0).empty());
    CHECK(rec::webCheck(s, 1).find("WEB") != std::string::npos);              // usa n
    CHECK(rec::webCheck(s, 2).find("WEB") != std::string::npos);              // usa un'altra successione
    s.type = rec::Type::An2; CHECK(!rec::webCheck(s, 0).empty());
    rec::WebFunction f("0.5rec_an+1", 0, ws.evalContext());
    std::vector<double> xs, ys;
    CHECK(rec::webVertex(f, 4, 4, xs, ys) && xs.size() == 5);
    CHECK(xs[0] == 4 && ys[0] == 0 && xs[1] == 4 && ys[1] == 3 && xs[2] == 3 && ys[2] == 3 && xs[3] == 3 && ys[3] == 2.5 && xs[4] == 2.5);
    rec::WebFunction g("1/rec_an", 0, ws.evalContext());
    CHECK(!rec::webVertex(g, 0, 1, xs, ys));                                  // non definita: la ragnatela si ferma
    double y = 0;
    rec::WebFunction b("rec_bn*2", 1, ws.evalContext());
    CHECK(b.eval(3, y) && y == 6);
}

std::vector<std::uint8_t> v1Section(rec::Type type, const std::string& an2, bool sigma) {
    std::vector<std::uint8_t> out;
    codec::Writer w{out};
    w.u8(1); w.u8(static_cast<std::uint8_t>(type)); w.str(an2); w.u8(sigma ? 1 : 0);
    return out;
}

// RC-38, RC-39: sezione 0x0107 v1 (v1.17.0) e v2, file .pcrecur v1 e v2.
void codecs() {
    rec::State st;
    st.type = rec::Type::An2; st.origin = 1;
    st.f[1] = {"rec_an1+rec_an", "rec_bn1-rec_bn", ""};
    st.f[2] = {"rec_n^2", "", "2rec_n"};
    st.f[0][1] = "rec_an+rec_bn";
    st.select[1][1] = false;
    st.look[2][2] = rec::Look{LineStyle::Dot, 5};
    st.sigma = true; st.table = true; st.dual = true;
    std::vector<std::uint8_t> bytes;
    rec::encode(st, bytes);
    rec::State back;
    CHECK(rec::decode(back, rec::SectionVersion, bytes.data(), bytes.size()) && back == st);
    CHECK(!rec::decode(back, 3, bytes.data(), bytes.size()));                // versione piu' nuova: non letta
    CHECK(!rec::decode(back, 2, bytes.data(), bytes.size() - 1) && back == st);
    for (std::size_t i = 0; i < bytes.size(); ++i) {                          // nessun byte cambiato rompe la lettura
        auto bad = bytes; bad[i] ^= 0xA5;
        rec::State x;
        (void)rec::decode(x, 2, bad.data(), bad.size());
    }
    std::vector<std::uint8_t> badStyle = bytes;
    // tipo fuori dall'intervallo
    badStyle[1] = 7;
    CHECK(!rec::decode(back, 2, badStyle.data(), badStyle.size()));
    // f[An1][0] non si salva: e' in modeVars.recFormula
    st.f[0][0] = "ignorata";
    bytes.clear();
    rec::encode(st, bytes);
    CHECK(rec::decode(back, 2, bytes.data(), bytes.size()) && back.f[0][0].empty());
    st.f[0][0].clear();
    // v1 della v1.17.0: tipo, an+2 di an, Σ
    const auto v1 = v1Section(rec::Type::An2, "rec_an1+rec_an", false);
    CHECK(rec::decode(back, 1, v1.data(), v1.size()) && back.type == rec::Type::An2 && back.f[1][0] == "rec_an1+rec_an" &&
          !back.sigma && back.origin == 0 && back.select[1][0]);
    const auto v1bad = v1Section(static_cast<rec::Type>(2), "", true);        // il tipo an non c'era
    CHECK(!rec::decode(back, 1, v1bad.data(), v1bad.size()));

    // .pcrecur v2
    rec::FileData fd;
    fd.state = st; fd.state.table = false;
    fd.an1 = "2rec_an+1"; fd.start = 1; fd.end = 30;
    fd.init = {0, 1, 1, 0, 2, 3, 0, 4, 5};
    fd.nstart = {0.5, 1, -2};
    const auto fb = rec::encodeFile(fd);
    rec::FileData fr;
    CHECK(rec::decodeFile(fb.data(), fb.size(), fr) && fr == fd);
    CHECK(!rec::decodeFile(fb.data(), fb.size() - 1, fr) && fr == fd);
    for (const auto& change : std::vector<std::pair<double, double>>{{5, 2}, {0, 1000}, {0.5, 3}, {-1, 3}}) {
        rec::FileData bad = fd; bad.start = change.first; bad.end = change.second;
        const auto bb = rec::encodeFile(bad);
        CHECK(!rec::decodeFile(bb.data(), bb.size(), fr) && fr == fd);        // garanzia forte
    }
    rec::FileData nan = fd; nan.nstart[2] = NAN;
    const auto nb = rec::encodeFile(nan);
    CHECK(!rec::decodeFile(nb.data(), nb.size(), fr) && fr == fd);
    // .pcrecur v1 (v1.17.0): sezione v1, an+1, Start, End, a0, a1
    std::vector<std::uint8_t> f1;
    {
        codec::Writer w{f1};
        w.blob(v1Section(rec::Type::An2, "rec_an1+rec_an", true));
        w.str("2rec_an+1");
        for (double d : {1.0, 30.0, 1.0, 1.0}) w.f64(d);
    }
    rec::FileData old;
    CHECK(rec::decodeFile(f1.data(), f1.size(), old) && old.state.type == rec::Type::An2 && old.state.f[1][0] == "rec_an1+rec_an" &&
          old.state.sigma && old.an1 == "2rec_an+1" && old.start == 1 && old.end == 30 && old.init[0] == 1 && old.init[1] == 1 &&
          old.init[2] == 0 && old.nstart == (std::array<double, 3>{0, 0, 0}));
    // il tipo del file: .pcrecur v2, un file v1 si apre, uno piu' nuovo no (NotSupported)
    CHECK(files::fileType(files::FileType::Recursion).formatVersion == 2);
}

// RC-33...RC-35: VARS › RECURSION (FORMULA con "formula"->bn+1..., Result in MatAns).
const std::string kArrow = "\xE2\x86\x92";
bool run(Workspace& ws, const std::string& e) {
    try {
        runCalculation(ws, e);
        return true;
    } catch (const std::exception&) {
        return false;
    }
}
void vars() {
    auto ws = std::make_unique<Workspace>();
    CalcValue m;
    std::string err;
    try { (void)ws->special("rec_result", m); } catch (const MathError& e) { err = e.what(); }
    CHECK(err.find("Memory ERROR") == 0);                                      // nessuna tabella
    CHECK(run(*ws, "\"rec_an+rec_bn\"" + kArrow + "rec_an1"));                // an+1 = an + bn (di an)
    CHECK(run(*ws, "\"2rec_bn\"" + kArrow + "rec_bn1"));
    CHECK(ws->modeVars.recFormula == "rec_an+rec_bn" && ws->recursion.f[0][1] == "2rec_bn");
    CHECK(run(*ws, "\"rec_an1+rec_an\"" + kArrow + "rec_an2") && ws->recursion.f[1][0] == "rec_an1+rec_an");
    CHECK(run(*ws, "\"rec_n^2\"" + kArrow + "rec_cn") && ws->recursion.f[2][2] == "rec_n^2");
    CHECK(!run(*ws, "\"rec_an1\"" + kArrow + "rec_bn1"));                     // an+1 non si usa in an+1=
    CHECK(ws->recursion.f[0][1] == "2rec_bn");
    CHECK(run(*ws, "\"\"" + kArrow + "rec_cn") && ws->recursion.f[2][2].empty());
    // RANGE: R Start, R End, a0, b0
    CHECK(run(*ws, "0" + kArrow + "r_start") && run(*ws, "4" + kArrow + "r_end") && run(*ws, "1" + kArrow + "rec_a0") &&
          run(*ws, "1" + kArrow + "rec_b0"));
    ws->recursion.table = true;                                                // TABLE fatta dal controller
    ws->recursion.type = rec::Type::An1;
    CHECK(run(*ws, "rec_result"));                                             // Result da Run-Matrix
    // an: 1 2 4 8 16, bn: 1 2 4 8 16 (bn+1 = 2bn, an+1 = an + bn)
    CHECK(ws->special("rec_result", m) && m.rows == 5 && m.cols == 3);
    CHECK(m.at(0, 0).real() == 0 && m.at(0, 1).real() == 1 && m.at(0, 2).real() == 1);
    CHECK(m.at(4, 0).real() == 4 && m.at(4, 1).real() == 16 && m.at(4, 2).real() == 16);
    ws->recursion.sigma = true;                                                // ΣDisplay: colonne Σan, Σbn
    CHECK(ws->special("rec_result", m) && m.cols == 5 && m.at(4, 3).real() == 31 && m.at(4, 4).real() == 31);
    ws->recursion.select[0][0] = ws->recursion.select[0][1] = false;
    CHECK_THROWS_AS(ws->special("rec_result", m), MathError);
    ws->recursion.select[0][0] = true;
    ws->modeVars.recEnd = 999;
    ws->recursion.sigma = false;
    ws->recursion.f[0][1] = "rec_bn";
    CHECK(ws->special("rec_result", m) && m.rows == 1000 && m.cols == 2);
    ws->recursion.select[0][1] = true; ws->recursion.sigma = true;           // 1000 x 5 = 5000 <= 10000
    CHECK(ws->special("rec_result", m) && m.cols == 5);
    ws->recursion.f[0][2] = "rec_cn+1";                                        // 1000 x 7 = 7000
    CHECK(ws->special("rec_result", m) && m.cols == 7);
}

// RC-39: record v12 con la sezione 0x0107 v2; record della v1.23.0 (v1); ritorno alla v1.23.0.
bool decodeV1(Workspace& ws, std::uint16_t version, const std::uint8_t* d, std::size_t n) {
    return version <= 1 && rec::decode(ws.recursion, version, d, n);
}
void encodeV1(const Workspace& ws, std::vector<std::uint8_t>& out) {
    codec::Writer w{out};
    w.u8(1); w.u8(static_cast<std::uint8_t>(ws.recursion.type == rec::Type::An ? rec::Type::An1 : ws.recursion.type));
    w.str(ws.recursion.f[1][0]); w.u8(ws.recursion.sigma ? 1 : 0);
}
void record() {
    std::size_t count = 0;
    const SectionCodec* codecs = workspaceSectionCodecs(count);
    std::vector<SectionCodec> old(codecs, codecs + count);                     // come la v1.23.0: 0x0107 v1
    bool found = false;
    for (SectionCodec& c : old)
        if (c.id == 0x0107) {
            found = c.version == 2;
            c.version = 1; c.decode = decodeV1; c.encode = encodeV1;
        }
    CHECK(found);
    auto ws = std::make_unique<Workspace>();
    ws->recursion.type = rec::Type::An2;
    ws->recursion.origin = 1;
    ws->recursion.f[1] = {"rec_an1+rec_an", "rec_bn1", ""};
    ws->recursion.look[1][1] = rec::Look{LineStyle::Thick, 3};
    ws->recursion.sigma = true; ws->recursion.dual = true;
    ws->modeVars.recFormula = "2rec_an+1"; ws->modeVars.recInitial[4] = 7; ws->modeVars.recNStart[1] = 0.25;
    const auto v12 = serializeWorkspace(*ws);
    auto back = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(v12.data(), v12.size(), *back) && back->recursion == ws->recursion &&
          back->modeVars.recFormula == "2rec_an+1" && back->modeVars.recInitial[4] == 7 && back->modeVars.recNStart[1] == 0.25 &&
          back->preservedSections.empty());
    // la v1.23.0 legge il record: la sezione v2 e' piu' nuova, la conserva e la riscrive
    auto v123 = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(v12.data(), v12.size(), *v123, old.data(), old.size()));
    bool kept = false;
    for (const RecordSection& s : v123->preservedSections) kept = kept || (s.id == 0x0107 && s.version == 2);
    CHECK(kept && v123->modeVars.recFormula == "2rec_an+1");
    const auto again = serializeWorkspace(*v123, old.data(), old.size());
    auto ret = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(again.data(), again.size(), *ret) && ret->recursion == ws->recursion);
    // un record della v1.23.0 con la sezione v1: migrazione v1 -> v2
    auto plain = std::make_unique<Workspace>();
    plain->recursion.type = rec::Type::An2;
    plain->recursion.f[1][0] = "rec_an1-rec_an";
    plain->recursion.sigma = true;
    const auto r123 = serializeWorkspace(*plain, old.data(), old.size());
    auto mig = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(r123.data(), r123.size(), *mig) && mig->recursion.type == rec::Type::An2 &&
          mig->recursion.f[1][0] == "rec_an1-rec_an" && mig->recursion.sigma && mig->recursion.origin == 0 && !mig->recursion.dual);
    const auto r124 = serializeWorkspace(*mig);
    auto mig2 = std::make_unique<Workspace>();
    CHECK(deserializeWorkspace(r124.data(), r124.size(), *mig2) && mig2->recursion == mig->recursion);
}
} // namespace

int main() {
    reference();
    webReference();
    formulas();
    validation();
    web();
    codecs();
    vars();
    record();
    return testutil::finish("recursion_test");
}
