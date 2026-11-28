#!/usr/bin/env python3
"""Tabelle del JDK per Java in Program (v1.21.0, QJ28).

Uso: tools/java_ref_tables.py [nome ...]

I programmi di tests/program_java_ref/*.java generano migliaia di casi
pseudo-casuali (con un generatore proprio, xorshift, non java.util.Random):
Double.toString e Float.toString (RefReali), String.format (RefFormati),
java.util.Random con molti semi e limiti, anche nextGaussian (RefCasuali),
hashCode e ordine d'iterazione di HashMap, HashSet, PriorityQueue, TreeMap,
LinkedHashMap (RefCollezioni). Questo strumento li compila con javac -g del
JDK 21, li esegue (Locale en_US, uscita UTF-8) e salva l'uscita in <nome>.out;
tests/program_java_ref_test esegue gli stessi programmi nell'interprete e
confronta riga per riga, senza bisogno del JDK.
"""
import os
import subprocess
import sys
import tempfile

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
FOLDER = os.path.join(ROOT, "tests", "program_java_ref")
ENV = dict(os.environ, LANG="C", LC_ALL="C")


def main(names):
    done = 0
    for f in sorted(os.listdir(FOLDER)):
        base, ext = os.path.splitext(f)
        if ext != ".java" or (names and base not in names):
            continue
        src = os.path.join(FOLDER, f)
        with tempfile.TemporaryDirectory() as work:
            r = subprocess.run(["javac", "-g", "-encoding", "UTF-8", "-d", work, src], capture_output=True, text=True, env=ENV)
            if r.returncode != 0:
                sys.exit("compilazione fallita: %s\n%s%s" % (src, r.stdout, r.stderr))
            r = subprocess.run(["java", "-Duser.language=en", "-Duser.country=US", "-Dstdout.encoding=UTF-8", "-Dstderr.encoding=UTF-8",
                                "-cp", work, base], stdout=subprocess.PIPE, stderr=subprocess.STDOUT, cwd=work, env=ENV, timeout=120)
        lines = [l for l in r.stdout.split(b"\n") if not l.startswith(b"Picked up ")]
        if r.returncode != 0:
            sys.exit("esecuzione fallita: %s (codice %d)" % (src, r.returncode))
        with open(os.path.join(FOLDER, base + ".out"), "wb") as out:
            out.write(b"\n".join(lines))
        print("%-14s %d righe" % (base, len(lines)))
        done += 1
    return 0 if done else 1


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
