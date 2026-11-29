#!/usr/bin/env python3
"""Moduli di Python scritti in Python (v1.22.0): turtle, matplotl.

Uso: tools/python_modules.py [check]

Legge src/python_modules/*.py e scrive src/python_modules.cpp, che li tiene
nella flash come testo (python_port.cpp li serve all'import dal percorso
"/builtin" di sys.path). Con "check" controlla che il file generato sia
aggiornato (test libraries_index_test-style di CTest: python_modules_test).
Oltre ai file: il pacchetto matplotlib con matplotlib.pyplot = matplotl,
cosi' anche gli script scritti sul PC con "import matplotlib.pyplot as plt"
girano.
"""
import os
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SRC = os.path.join(ROOT, "src", "python_modules")
OUT = os.path.join(ROOT, "src", "python_modules.cpp")
ALIASES = [("matplotlib/__init__", ""), ("matplotlib/pyplot", "from matplotl import *\n")]


def generate():
    mods = []
    for f in sorted(os.listdir(SRC)):
        if f.endswith(".py"):
            text = open(os.path.join(SRC, f), encoding="utf-8").read()
            if ')PY"' in text:
                sys.exit("%s: contiene la fine della stringa grezza" % f)
            mods.append((f[:-3], text))
    mods += ALIASES
    mods.sort()
    out = ["// Generato da tools/python_modules.py dai file di src/python_modules (v1.22.0): non modificare.",
           "#include \"python_port.hpp\"", "", "namespace fx::py {", "namespace {",
           "struct Module {", "    const char* name;", "    const char* source;", "};",
           "const Module kModules[] = {"]
    for name, text in mods:
        out.append("    {\"%s\", R\"PY(%s)PY\"}," % (name, text))
    out += ["};", "} // namespace", "",
            "const char* builtinModuleSource(const std::string& name) noexcept {",
            "    for (const auto& m : kModules) if (name == m.name) return m.source;",
            "    return nullptr;", "}",
            "const std::vector<std::string>& builtinModuleNames() {",
            "    static const std::vector<std::string> names = [] {",
            "        std::vector<std::string> v;",
            "        for (const auto& m : kModules) v.emplace_back(m.name);",
            "        return v;", "    }();", "    return names;", "}",
            "} // namespace fx::py", ""]
    return "\n".join(out)


def main():
    text = generate()
    if len(sys.argv) > 1 and sys.argv[1] == "check":
        have = open(OUT, encoding="utf-8").read() if os.path.exists(OUT) else ""
        if have != text:
            sys.exit("src/python_modules.cpp non aggiornato: eseguire tools/python_modules.py")
        print("python_modules.cpp aggiornato")
        return
    open(OUT, "w", encoding="utf-8").write(text)
    print("scritto", OUT)


if __name__ == "__main__":
    main()
