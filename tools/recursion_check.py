#!/usr/bin/env python3
"""Ricorsioni del firmware senza un limite (v1.36.0, R-45 e R-46).

    scripts/build.sh --board pico_plus_2w            # prima serve una build del firmware
    python3 tools/recursion_check.py build/pico_plus_2w [--list]

Ricompila i sorgenti di src/ con -fcallgraph-info=su (GCC 10+), unisce i grafi delle chiamate e cerca i cicli.
Un ciclo va bene se passa per una funzione che guarda la pila o la profondita' (GUARDS), oppure se c'e' una
regola in ACCEPTED, con il motivo per cui non puo' scendere troppo e i byte che puo' costare un giro. Gli altri si elencano ed e' un errore.
Le chiamate attraverso un puntatore a funzione non si vedono.
"""
import argparse
import collections
import concurrent.futures
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
GUARDS = re.compile(r"guardStack\(\)|stackLow\(\)|checkStack\(|Depth guard\(\*this\)|Nest nest\(|\+\+ ?[\w.]*[dD]epth_? ?>|"
                    r"\b[dD]epth ?> ?[\w:]+|DepthGuard|stackAvailable")
# (sorgente, funzione, byte al piu' per giro, motivo). Il primo che corrisponde vale; con piu' byte e' un errore.
ACCEPTED = [
    (r"apps/(graph_plot|graph_app|graph3d_plot|ai_chat_app)\.cpp", r"[kK]ey", 600, "un tasto ne richiama un altro, una volta sola"),
    (r"src/geometry\.cpp", r"evaluate|evalShape|evalConic", 1700, "un luogo ricalcola la sua catena, che non puo' contenere un altro luogo"),
    (r"src/geometry_measure\.cpp", r"measure", 600, "un'espressione legge misure, e una misura non legge espressioni (controllato anche aprendo un file)"),
    (r"src/conic_math\.cpp", r"realRoots|criticalPoints", 300, "scende di un grado per volta: al piu' 8"),
    (r"src/expression\.cpp", r"applyFunction", 300, "una funzione definita con un'altra: un giro"),
    (r"src/(expression|equation|graph_engine|natural_editor)\.cpp|expression_ast\.hpp", r"", 700,
     "albero di un'espressione: al piu' 32 livelli (Parser::Nest), 12 nell'editor"),
    (r"src/memory\.cpp", r"formatNatural", 250, "root( dentro root(: un giro, la parentesi trovata e' la prima"),
    (r"src/cas_(solve|linear)\.cpp", r"system|parametricSystem", 1200, "un'incognita o un caso in meno a ogni giro; solve() guarda la pila"),
    (r"src/cas_polysystem\.cpp", r"go", 400, "un'equazione in meno a ogni giro"),
    (r"src/cas_verify\.cpp", r"integrateNumeric", 250, "divide un integrale improprio: due giri"),
    (r"src/(apps/)?cas\w*\.cpp", r"", 350, "albero del CAS: chi lo legge e lo costruisce (Reader, Tidier, Evaluator) guarda la pila"),
    (r"src/program_compile_java\.cpp", r"javaMethodRef", 500, "un riferimento a un metodo diventa una lambda: un giro"),
    (r"src/program_(parse\w*|lex|natives|compile\w*)\.cpp", r"", 260, "sorgente e tipi gia' letti: li ha limitati il parser (ParseDepth, pila di 768 KB)"),
    (r"src/program_vm\.cpp", r"fault|throwValue", 400, "un errore dentro un errore: un giro"),
    (r"src/program_(heap|format|lib\w*)\.cpp", r"", 200, "valori dentro valori: chi li crea o li mostra guarda la pila"),
]

def commands(build):
    out = subprocess.run(["ninja", "-C", build, "-t", "commands"], capture_output=True, text=True, check=True).stdout
    seen = {}
    for line in out.splitlines():
        m = re.search(r" -c (\S*/src/(\S+\.cpp))( |$)", line)
        if m and m.group(1).startswith(ROOT + "/src/") and "fxai_giac" not in line:
            seen[m.group(2)] = line
    return seen


def compile_one(job):
    name, line, folder, build = job
    base = os.path.join(folder, name.replace("/", "__"))
    ci = base + ".ci"
    source = os.path.join(ROOT, "src", name)
    line = re.sub(r"^\S*ccache ", "", line.strip())
    line = re.sub(r" -o \S+", f" -o {base}.o", line)
    line = re.sub(r" -MF \S+", f" -MF {base}.d", line)
    fresh = os.path.exists(ci) and os.path.exists(base + ".d")
    if fresh:
        deps = open(base + ".d", encoding="utf8").read().replace("\\\n", " ").split(":", 1)[-1].split()
        fresh = all(os.path.exists(d) and os.path.getmtime(d) <= os.path.getmtime(ci) for d in deps + [source])
    if not fresh:
        r = subprocess.run(line + " -fcallgraph-info=su", shell=True, cwd=build, capture_output=True, text=True)
        if r.returncode:
            return name + ": " + r.stderr[:300]
        os.remove(base + ".o")
    return ""


def load(folder):
    nodes, edges = {}, collections.defaultdict(set)
    for name in sorted(os.listdir(folder)):
        if not name.endswith(".ci"):
            continue
        text = open(os.path.join(folder, name), encoding="utf8", errors="replace").read()
        for m in re.finditer(r'node: \{ title: "([^"]*)" label: "((?:[^"\\]|\\.)*)"', text):
            label = m.group(2).split("\\n")
            size = re.search(r"(\d+) bytes", m.group(2))
            if size:
                nodes[m.group(1)] = (int(size.group(1)), label[0], label[1])
        for m in re.finditer(r'edge: \{ sourcename: "([^"]*)" targetname: "([^"]*)"', text):
            edges[m.group(1)].add(m.group(2))
    return nodes, edges


_sources = {}


def body(where):
    """Il testo della funzione che comincia a file:riga:colonna."""
    path, line = where.rsplit(":", 2)[0], int(where.rsplit(":", 2)[1])
    if path not in _sources:
        try:
            _sources[path] = open(path, encoding="utf8").read().split("\n")
        except OSError:
            _sources[path] = []
    lines, depth, out = _sources[path], 0, []
    for text in lines[line - 1:line + 400]:
        out.append(text)
        depth += text.count("{") - text.count("}")
        if "}" in text and depth <= 0:
            break
    return "\n".join(out)


def cycles(nodes, edges):
    index, low, stack, on, found, clock = {}, {}, [], set(), [], 0
    for start in nodes:
        if start in index:
            continue
        work = [(start, iter(edges[start]))]
        index[start] = low[start] = clock
        clock += 1
        stack.append(start)
        on.add(start)
        while work:
            u, it = work[-1]
            for w in it:
                if w not in nodes:
                    continue
                if w not in index:
                    index[w] = low[w] = clock
                    clock += 1
                    stack.append(w)
                    on.add(w)
                    work.append((w, iter(edges[w])))
                    break
                if w in on:
                    low[u] = min(low[u], index[w])
            else:
                work.pop()
                if work:
                    low[work[-1][0]] = min(low[work[-1][0]], low[u])
                if low[u] == index[u]:
                    part = []
                    while True:
                        w = stack.pop()
                        on.discard(w)
                        part.append(w)
                        if w == u:
                            break
                    if len(part) > 1 or u in edges[u]:
                        found.append(part)
    return found


def short(name):
    name = re.sub(r"\{anonymous\}::", "", name)
    name = re.sub(r" \[with .*", "", name)
    m = re.search(r"([\w~:<>+=!-]+)\(", name)
    return re.sub(r"^fx::", "", m.group(1)) if m else name


def main():
    p = argparse.ArgumentParser()
    p.add_argument("build")
    p.add_argument("--list", action="store_true", help="anche i cicli accettati e le funzioni che guardano la pila")
    p.add_argument("--jobs", type=int, default=os.cpu_count() or 2)
    a = p.parse_args()
    build = os.path.abspath(a.build)
    folder = os.path.join(build, "callgraph")
    os.makedirs(folder, exist_ok=True)
    jobs = [(n, l, folder, build) for n, l in sorted(commands(build).items())]
    with concurrent.futures.ThreadPoolExecutor(a.jobs) as pool:
        errors = [e for e in pool.map(compile_one, jobs) if e]
    if errors:
        sys.exit("\n".join(errors))
    nodes, edges = load(folder)
    ours = {n: v for n, v in nodes.items() if v[2].startswith(ROOT)}
    everything = cycles(ours, edges)
    guarded = {n for part in everything for n in part if GUARDS.search(body(ours[n][2]))}
    left = cycles({n: v for n, v in ours.items() if n not in guarded}, edges)
    bad = 0
    used = set()
    for part in sorted(left, key=lambda c: -sum(ours[n][0] for n in c)):
        names = [short(ours[n][1]) for n in part]
        size = sum(ours[n][0] for n in part)
        big = max(part, key=lambda n: ours[n][0])
        rule = next((r for r in ACCEPTED if re.search(r[0], ours[big][2]) and re.search(r[1], names[part.index(big)])), None)
        if rule and size <= rule[2]:
            used.add(rule)
            if a.list:
                print(f"{size:5d} B  {names[part.index(big)]}: {rule[3]}")
            continue
        bad += 1
        print(f"SENZA LIMITE {size:5d} B  {ours[big][2].replace(ROOT + '/', '')}  {', '.join(sorted(set(names)))[:200]}")
    for rule in ACCEPTED:
        if rule not in used and a.list:
            print("Regola non piu' usata:", rule[0], rule[1])
    print(f"{len(jobs)} sorgenti, {len(everything)} cicli, {len(guarded)} funzioni che guardano pila o profondita', "
          f"{len(left)} cicli limitati dai dati, {bad} senza limite")
    sys.exit(1 if bad else 0)


if __name__ == "__main__":
    main()
