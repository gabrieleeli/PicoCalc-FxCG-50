// v1.20.0: le librerie pubblicate nella cartella libraries/ del repository
// (v1.21.0: anche Java, con i pacchetti nel campo namespace del manifest;
// v1.22.0: anche Python, importate da LIB/PY con sys.path come nella modalita').
// Il repository vero (index.json, manifest con le impronte di
// tools/libraries.py) si copia su una SD di prova; ogni libreria si installa
// con LIB (impronte, dipendenze, giornale) e si usa da un programma d'esempio
// che si compila ed esegue con l'interprete. I risultati attesi sono quelli
// di gcc, g++ e mono per gli stessi programmi con gli stessi file (Python: CPython 3).
#include "code_store.hpp"
#include "file_store.hpp"
#include "lib_manager.hpp"
#include "program.hpp"
#include "test_util.hpp"
#include "workspace.hpp"
#if FXAI_MODE_PYTHON
#include "board_config.hpp"
#include "board_port.hpp"
#include "mem_pools.hpp"
#include "python_files.hpp"
#include "python_port.hpp"
#endif
#include <algorithm>
#include <filesystem>
#include <fstream>
#include <memory>

using namespace fx;
using namespace fx::libs;
using fx::files::RamFileSystem;

namespace {
const char* const kRepo = FXAI_LIBRARIES_DIR;

void put(RamFileSystem& fs, const std::string& path, const std::string& text) {
    const std::size_t slash = path.rfind('/');
    if (slash != std::string::npos) (void)fs.makeDirs(path.substr(0, slash));
    (void)files::writeAtomic(fs, path, reinterpret_cast<const std::uint8_t*>(text.data()), text.size());
}
int copyRepo(RamFileSystem& fs) {
    int n = 0;
    for (const auto& e : std::filesystem::recursive_directory_iterator(kRepo)) {
        if (!e.is_regular_file()) continue;
        std::ifstream in(e.path(), std::ios::binary);
        const std::string text((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
        put(fs, "REPO/" + std::filesystem::relative(e.path(), kRepo).generic_string(), text);
        ++n;
    }
    return n;
}
std::string run(code::Store& st, const std::string& path, const std::string& source) {
    put(*static_cast<RamFileSystem*>(st.fileSystem()), path, source);
    prog::Project p;
    std::unique_ptr<code::ProjectSources> src;
    std::string folder, err;
    if (!code::loadProject(st, path, p, src, folder, err)) return "LOAD[" + err + "]";
    Workspace ws;
    prog::WorkspaceHost host(ws);
    host.fs = st.fileSystem();
    host.folder = folder;
    try {
        auto prog = prog::compile(p);
        prog::Machine m(prog, host);
        m.runToEnd(20000000);
    } catch (const prog::Error& e) {
        return host.output + "ERR[" + e.what() + " @" + e.file + ":" + std::to_string(e.line) + "]";
    }
    return host.output;
}
// Esempi di docs/examples/program: il sorgente va nella cartella del suo
// linguaggio (PICOCALC/CODE/<LING>), con l'input <nome>.in; l'uscita deve
// essere <nome>.out. Ritorna gli esempi eseguiti.
int runExamples(code::Store& st, Workspace& ws) {
    namespace fsys = std::filesystem;
    const std::pair<const char*, const char*> langs[] = {{"c", "C"}, {"cpp", "CPP"}, {"cs", "CS"}, {"java", "JAVA"}};
    int n = 0;
    for (const auto& [dir, folder] : langs) {
        std::vector<fsys::path> srcs;
        for (const auto& e : fsys::directory_iterator(fsys::path(FXAI_EXAMPLES_DIR) / dir))
            if (e.path().extension() == std::string(".") + dir) srcs.push_back(e.path());
        std::sort(srcs.begin(), srcs.end());
        for (const auto& src : srcs) {
            auto slurp = [](const fsys::path& p) {
                std::ifstream in(p, std::ios::binary);
                return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
            };
            const std::string path = std::string("PICOCALC/CODE/") + folder + "/" + src.filename().string();
            put(*static_cast<RamFileSystem*>(st.fileSystem()), path, slurp(src));
            prog::Project p;
            std::unique_ptr<code::ProjectSources> sources;
            std::string programFolder, err;
            std::string got;
            prog::WorkspaceHost host(ws);
            if (!code::loadProject(st, path, p, sources, programFolder, err)) got = "LOAD[" + err + "]";
            else {
                host.fs = st.fileSystem();
                host.folder = programFolder;
                fsys::path in = src;
                in.replace_extension(".in");
                if (fsys::exists(in)) {
                    const std::string text = slurp(in);
                    for (std::size_t a = 0; a < text.size();) {
                        std::size_t b = text.find('\n', a);
                        if (b == std::string::npos) b = text.size();
                        host.input.push_back(text.substr(a, b - a));
                        a = b + 1;
                    }
                }
                host.endOfInput = true;
                try {
                    prog::Machine m(prog::compile(p), host);
                    m.runToEnd(50000000);
                    got = host.output;
                } catch (const prog::Error& e) {
                    got = host.output + "ERR[" + e.what() + " @" + e.file + ":" + std::to_string(e.line) + "]";
                }
            }
            fsys::path outp = src;
            outp.replace_extension(".out");
            const std::string want = slurp(outp);
            ::testutil::report(got == want, src.filename().string().c_str(), __FILE__, __LINE__, got == want ? std::string() : "uscita:\n" + got);
            ++n;
        }
    }
    return n;
}
#if FXAI_MODE_PYTHON
// Esegue uno script Python come RUN della modalita' (righe di input da 'input'):
// la console senza l'ultima riga vuota; un errore aggiunge ERR[...].
std::string runPy(files::FileSystem& fs, const std::string& folder, const std::string& name, const std::string& source,
                  const std::vector<std::string>& input = {}) {
    std::uint32_t now = 1000;
    py::SdFiles provider;                       // lo stesso fornitore della modalita' (python_files.cpp)
    provider.setInstalled(&fs, folder);
    py::Session s([&now] { return now; }, nullptr);
    s.setFiles(&provider);
    s.setSysPath(provider.sysPath());
    s.runScript(source, name);
    std::size_t next = 0;
    for (int k = 0; k < 400000 && s.running(); ++k) {
        if (s.waitingInput()) { s.provideInput(next < input.size() ? input[next++] : std::string()); continue; }
        step::Clock clock = [&now] { return now; };
        step::Budget b(64000, 20, &clock);
        (void)s.step(b);
        now += 25;
    }
    std::string out;
    for (const auto& l : s.console()) out += l + "\n";
    if (out.size() >= 2 && out.compare(out.size() - 2, 2, "\n\n") == 0) out.pop_back();
    if (s.outcome() != py::Outcome::Ok) out += "ERR[" + std::to_string(static_cast<int>(s.outcome())) + "]";
    return out;
}
std::string slurpFile(const std::filesystem::path& p) {
    std::ifstream in(p, std::ios::binary);
    return std::string((std::istreambuf_iterator<char>(in)), std::istreambuf_iterator<char>());
}
// Esempi Python di docs/examples/program/py: lo script va in PICOCALC/CODE/PY.
int runPyExamples(files::FileSystem& fs) {
    namespace fsys = std::filesystem;
    std::vector<fsys::path> srcs;
    for (const auto& e : fsys::directory_iterator(fsys::path(FXAI_EXAMPLES_DIR) / "py"))
        if (e.path().extension() == ".py") srcs.push_back(e.path());
    std::sort(srcs.begin(), srcs.end());
    int n = 0;
    for (const auto& src : srcs) {
        const std::string text = slurpFile(src);
        put(static_cast<RamFileSystem&>(fs), "PICOCALC/CODE/PY/" + src.filename().string(), text);
        std::vector<std::string> input;
        fsys::path in = src;
        in.replace_extension(".in");
        if (fsys::exists(in)) {
            const std::string t = slurpFile(in);
            for (std::size_t a = 0; a < t.size();) {
                std::size_t b = t.find('\n', a);
                if (b == std::string::npos) b = t.size();
                input.push_back(t.substr(a, b - a));
                a = b + 1;
            }
        }
        const std::string got = runPy(fs, "PICOCALC/CODE/PY", src.filename().string(), text, input);
        fsys::path outp = src;
        outp.replace_extension(".out");
        const std::string want = slurpFile(outp);
        ::testutil::report(got == want, src.filename().string().c_str(), __FILE__, __LINE__, got == want ? std::string() : "uscita:\n" + got);
        ++n;
    }
    return n;
}
#endif
} // namespace

int main() {
#if FXAI_MODE_PYTHON
    board::init();
    if (board::config::kHasPsram) mem::testing::simulatePsram(board::config::kPsramExpectedBytes);   // heap di 512 KB come sulla Plus
#endif
    RamFileSystem sd;
    CHECK(copyRepo(sd) >= 20);
    std::vector<std::uint8_t> data;
    CHECK(files::readAll(sd, "REPO/index.json", data, MaxIndexBytes) == files::Status::Ok);
    std::vector<IndexEntry> index;
    std::string err;
    CHECK(parseIndex(std::string(data.begin(), data.end()), index, err));
    CHECK(index.size() == 14);
    Version fw;
    (void)Version::parse("1.22.0", fw);
    // ogni libreria si installa dal repository (impronte e dipendenze dell'indice vero)
    FolderSource source(sd, "REPO");
    for (const IndexEntry& e : index) {
        std::vector<PlanStep> plan;
        const bool planned = makePlan(index, listInstalled(sd, ""), e.name, e.language, fw, plan, err);
        CHECK(planned);
        if (!planned) { std::fprintf(stderr, "  %s: %s\n", e.name.c_str(), err.c_str()); continue; }
        Installer in(sd, source);
        in.start(plan, fw);
        while (in.tick(4096)) {}
        CHECK(in.state() == Installer::State::Done);
        if (in.state() != Installer::State::Done) std::fprintf(stderr, "  %s: %s\n", e.name.c_str(), in.error().c_str());
    }
    const auto installed = listInstalled(sd, "");
    CHECK(installed.size() == 14);
    for (const Installed& l : installed) {
        const VerifyReport r = verify(sd, l);
        CHECK(l.manifestOk && r.ok);
        if (!r.ok) for (const auto& p : r.problems) std::fprintf(stderr, "  %s: %s\n", l.manifest.name.c_str(), p.c_str());
    }
    code::Store st(&sd);
    CHECK(st.ready() == files::Status::Ok);

    // ---- C
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/C/mat.c", R"~(#include <stdio.h>
#include <matrici.h>
int main(void) {
    double d[] = {2, 1, 1, 3};
    Matrice a = mat_da_array(2, 2, d);
    Matrice inv;
    printf("%.1f ", mat_determinante(a));
    if (mat_inversa(a, &inv)) printf("%.1f %.1f ", inv.v[0][0], inv.v[1][1]);
    Matrice p = mat_prodotto(a, inv);
    printf("%.1f %.1f\n", p.v[0][0], p.v[1][1]);
    double s[] = {1, 2, 3, 4, 5, 6};
    mat_stampa(mat_trasposta(mat_da_array(2, 3, s)));
    double z[] = {1, 2, 2, 4};
    printf("%d %.1f\n", mat_inversa(mat_da_array(2, 2, z), &inv), mat_determinante(mat_identita(4)));
    return 0;
}
)~"), "5.0 0.6 0.4 1.0 1.0\n        1        4\n        2        5\n        3        6\n0 1.0\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/C/sta.c", R"~(#include <stdio.h>
#include <statistica.h>
int main(void) {
    double x[] = {1, 2, 3, 4, 5}, y[] = {2.1, 3.9, 6.2, 7.8, 10.1};
    double a, b, r;
    stat_regressione(x, y, 5, &a, &b, &r);
    printf("%.3f %.4f %.4f %.1f %.1f %.1f\n", stat_media(y, 5), stat_dev_pop(x, 5), stat_dev_camp(x, 5), stat_mediana(y, 5), stat_minimo(y, 5), stat_massimo(y, 5));
    printf("%.4f %.4f %.5f\n", a, b, r);
    return 0;
}
)~"), "6.020 1.4142 1.5811 6.2 2.1 10.1\n0.0500 1.9900 0.99865\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/C/tra.c", R"~(#include <stdio.h>
#include <trasformazioni.h>
int main(void) {
    Matrice t = tr_componi(tr_rotazione(90), tr_traslazione(1, 0));
    double x = 1, y = 0;
    tr_applica(t, &x, &y);
    printf("%.3f %.3f\n", x, y);
    double px[3] = {0, 2, 0}, py[3] = {0, 0, 1};
    Matrice s = tr_componi(tr_scala(2, 3), tr_simmetria_x());
    for (int i = 0; i < 3; i++) { tr_applica(s, &px[i], &py[i]); printf("(%.1f,%.1f)", px[i], py[i]); }
    printf("\n");
    return 0;
}
)~"), "1.000 1.000\n(0.0,0.0)(4.0,0.0)(0.0,-3.0)\n");

    // ---- C++
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CPP/fra.cpp", R"~(#include <iostream>
#include <frazioni.hpp>
int main() {
    Frazione a(1, 2), b(1, 3);
    std::cout << a + b << " " << a * b << " " << (a - b) / b << " " << Frazione(6, -4) << " " << (b < a) << " " << Frazione(4, 2) << " " << (a + b).valore() << "\n";
    try { Frazione z(1, 0); } catch (const std::invalid_argument& e) { std::cout << e.what() << "\n"; }
    return 0;
}
)~"), "5/6 1/6 1/2 -3/2 1 2 0.833333\nfrazione con denominatore zero\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CPP/geo.cpp", R"~(#include <iostream>
#include <iomanip>
#include <geometria2d.hpp>
int main() {
    std::vector<Punto> q = {{0, 0}, {4, 0}, {4, 3}, {0, 3}};
    Punto g = baricentro(q);
    Punto r = ruota({1, 0}, {0, 0}, 90);
    std::cout << std::fixed << std::setprecision(2) << areaPoligono(q) << " " << perimetro(q) << " " << g.x << "," << g.y << " " << distanza({0, 0}, {3, 4})
              << " " << r.x << "," << r.y << " " << dentro(q, {1, 1}) << dentro(q, {5, 1}) << "\n";
    return 0;
}
)~"), "12.00 14.00 2.00,1.50 5.00 0.00,1.00 10\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CPP/pol.cpp", R"~(#include <iostream>
#include <polinomi.hpp>
int main() {
    Polinomio p({-6, 11, -6, 1});
    std::cout << p.testo() << " | " << p.grado() << " " << p.valuta(4) << " | " << p.derivata().testo() << " |";
    for (double r : p.radici()) std::cout << " " << r;
    Polinomio q({1, 1});
    std::cout << " | " << (q * q).testo() << " | " << (q + Polinomio({0, 0, 2})).testo() << " | " << Polinomio({0}).testo() << " | " << Polinomio({-1, 0, 1}).radici().size() << "\n";
    Polinomio c({1, 0, 1});
    std::cout << c.radici().size() << " " << Polinomio({-2, 0, 0, 1}).radici()[0] << "\n";
    return 0;
}
)~"), "x^3 - 6x^2 + 11x - 6 | 3 6 | 3x^2 - 12x + 11 | 1 2 3 | x^2 + 2x + 1 | 2x^2 + x + 1 | 0 | 2\n0 1.25992\n");

    // ---- C#
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CS/fin.cs", R"~(using System;
using PicoCalc.Finanza;
class P {
    static void Main() {
        Console.WriteLine($"{Interessi.Montante(1000, 0.05, 10):F2} {Interessi.ValoreAttuale(1628.89, 0.05, 10):F2} {Interessi.Rata(10000, 0.01, 12):F2} {Interessi.Rata(1200, 0, 12):F2}");
        double[] f = { -1000, 300, 400, 500 };
        Console.WriteLine($"{Interessi.Van(0.05, f):F2} {Interessi.Tir(f) * 100:F3}%");
        try { Interessi.Rata(1, 0.1, 0); } catch (ArgumentOutOfRangeException e) { Console.WriteLine(e.ParamName); }
    }
}
)~"), "1628.89 1000.00 888.49 100.00\n80.44 8.896%\nperiodi\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CS/sta.cs", R"~(using System;
using System.Collections.Generic;
using PicoCalc.Statistica;
class P {
    static void Main() {
        var x = new List<double> { 1, 2, 3, 4, 5 };
        var y = new List<double> { 2.1, 3.9, 6.2, 7.8, 10.1 };
        Console.WriteLine($"{Descrittiva.Media(y):F2} {Descrittiva.Mediana(y)} {Descrittiva.DevStdPop(x):F4} {Descrittiva.DevStdCamp(x):F4} {Descrittiva.Mediana(new List<double> { 4, 1, 3, 2 })}");
        var r = Descrittiva.Regressione(x, y);
        Console.WriteLine(r);
        Console.WriteLine($"{r.Valore(6):F2}");
    }
}
)~"), "6.02 6.2 1.4142 1.5811 2.5\ny = 0.0500 + 1.9900x (r = 0.9987)\n11.99\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/CS/mat.cs", R"~(using System;
using PicoCalc.Matrici;
class P {
    static void Main() {
        var a = Matrice.Da(2, 2, 1, 2, 3, 4);
        var b = Matrice.Identita(2);
        b[0, 1] = 1;
        Console.WriteLine(a * b);
        Console.WriteLine($"{a.Determinante()} {a.Trasposta()[0, 1]} {Matrice.Da(3, 3, 2, 0, 0, 0, 3, 0, 0, 0, 4).Determinante()} {Matrice.Da(1, 3, 0.5, 1.25, 2).Trasposta().Righe}");
        try { var c = a * Matrice.Identita(3); } catch (ArgumentException e) { Console.WriteLine(e.Message); }
    }
}
)~"), "1 3\n3 7\n-2 3 24 3\ndimensioni incompatibili per il prodotto\n");
    // ---- Java (v1.21.0): import del pacchetto della libreria; polinomi usa frazioni (dipendenza)
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/JAVA/Fra.java", R"~(import picocalc.frazioni.Frazione;
public class Fra {
    public static void main(String[] args) {
        Frazione a = new Frazione(6, -8), b = Frazione.parse(" 1 / 3 ");
        System.out.println(a + " " + b + " " + a.piu(b) + " " + a.diviso(b) + " " + a.compareTo(b) + " " + a.equals(new Frazione(-3, 4)) + " " + b.valore());
    }
}
)~"), "-3/4 1/3 -5/12 -9/4 -1 true 0.3333333333333333\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/JAVA/Pol.java", R"~(import picocalc.polinomi.*;
import picocalc.frazioni.Frazione;
public class Pol {
    public static void main(String[] args) {
        Polinomio p = Polinomio.di(2, -3, 1);
        System.out.println(p + " " + p.radiciRazionali() + " " + p.derivata() + " " + p.valore(new Frazione(3)));
    }
}
)~"), "x^2 - 3x + 2 [1, 2] 2x - 3 2\n");
    CHECK_EQ_STR(run(st, "PICOCALC/CODE/JAVA/Sta.java", R"~(import java.util.List;
import picocalc.statistica.Statistica;
public class Sta {
    public static void main(String[] args) {
        List<Double> x = List.of(1.0, 2.0, 3.0, 4.0, 5.0), y = List.of(2.1, 3.9, 6.2, 7.8, 10.1);
        System.out.printf("%.2f %.1f %.4f %.4f%n", Statistica.media(y), Statistica.mediana(y), Statistica.devStdPop(x), Statistica.devStdCamp(x));
        System.out.println(Statistica.regressione(x, y));
    }
}
)~"), "6.02 6.2 1.4142 1.5811\ny = 0.0500 + 1.9900x (r = 0.9987)\n");
    // ---- Python (v1.22.0): import dalla radice della libreria in LIB/PY (sys.path come RUN)
#if FXAI_MODE_PYTHON
    CHECK_EQ_STR(runPy(sd, "PICOCALC/CODE/PY", "fra.py", R"~(from frazioni import Frazione, da_testo
a, b = Frazione(1, 3), Frazione(1, 6)
print(a + b, a * 6, a - b, a / b, Frazione(6, -8), a > b, a != b, Frazione(1, 8) == 0.125, a == "1/3")
print(Frazione(22, 7).misto(), da_testo(" -5/10 "), da_testo("2 1/2"), float(Frazione(3, 4)), abs(Frazione(-2, 3)), 1 - a, 2 / a, a ** -2)
try:
    Frazione(1, 0)
except ZeroDivisionError as e:
    print("errore:", e)
)~"), "1/2 2 1/6 2 -3/4 True True True False\n3 1/7 -1/2 5/2 0.75 2/3 2/3 6 9\nerrore: denominatore zero\n");
    CHECK_EQ_STR(runPy(sd, "PICOCALC/CODE/PY", "sta.py", R"~(import statistica
from statistica import media, mediana, moda, quartili, regressione_lineare
print(media([1, 2, 3, 4]), mediana([3, 1, 2]), mediana([1, 2, 3, 4]), moda([1, 2, 2, 3, 3]))
print(round(statistica.varianza([1, 2, 3, 4]), 4), round(statistica.deviazione([1, 2, 3, 4], True), 6), quartili([1, 2, 3, 4, 5, 6, 7, 8]))
print(regressione_lineare([1, 2, 3], [2, 4, 6]))
r = statistica.riassunto([2, 4, 4, 4, 5, 5, 7, 9])
print(sorted(r), r["n"], r["media"], r["sigma"], round(r["s"], 6))
)~"), "2.5 2.0 2.5 [2, 3]\n1.25 1.290994 (2.5, 6.5)\n(2.0, 0.0, 1.0)\n['Q1', 'Q3', 'max', 'media', 'mediana', 'min', 'n', 's', 'sigma'] 8 5.0 2.0 2.13809\n");
    CHECK(runPyExamples(sd) >= 2);
#endif
    // ---- esempi della documentazione (docs/examples/program), anche con le librerie installate
    {
        Workspace ws;
        CHECK(runExamples(st, ws) >= 7);
        CHECK(ws.memory.recall('X') == -3 && ws.memory.recall('Y') == 1);   // Equazioni.cpp: radici dell'ultima equazione reale
        CHECK(ws.lists[1].size() == 8);                                      // StatisticheCSV.cs: List 2
    }
    return testutil::finish("libraries_test");
}
