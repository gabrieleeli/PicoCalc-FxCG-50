#!/usr/bin/env python3
"""Prove di andata e ritorno di tools/picocalc_link.py (v1.17.0) con il
protocollo C++ del firmware (tests/link_peer, stesso src/link_protocol.cpp).

Uso: python3 tools/test_picocalc_link.py PERCORSO/link_peer
"""
import os
import random
import re
import sys
import tempfile
import unittest

HERE = os.path.dirname(os.path.abspath(__file__))
sys.path.insert(0, HERE)
import picocalc_link as pl  # noqa: E402

PEER = None


class Unit(unittest.TestCase):
    def test_frame_roundtrip_and_noise(self):
        f = pl.encode_frame(pl.DATA, 513, b"\x01\x02\x7eP")
        d = pl.Decoder()
        broken = bytearray(f)
        broken[8] ^= 0xFF
        for b in b"rumore\n\x7e\x7e" + f + bytes(broken) + f:
            d.push(bytes([b]))
        frames = d.frames()
        self.assertEqual(frames, [(pl.DATA, 513, b"\x01\x02\x7eP")] * 2)
        self.assertGreater(d.discarded, 0)

    def test_package_and_file(self):
        entries = [(0, "", b"\x01\x02"), (1, "PICOCALC/SHEET/CONTI.pcsheet", bytes(range(256)) * 9)]
        pkg = pl.encode_package(entries)
        self.assertEqual(pl.decode_package(pkg), entries)
        self.assertEqual(pl.decode_file(pl.encode_file(pkg)), pkg)
        for bad in ("../x", "PICOCALC/../x", "OTHER/A.txt", "PICOCALC/", "PICOCALC/A B.txt"):
            self.assertFalse(pl.valid_path(bad), bad)
        with self.assertRaises(pl.LinkError):
            pl.decode_package(pl.encode_package([(1, "PICOCALC/../evil", b"")]))
        damaged = bytearray(pl.encode_file(pkg))
        damaged[-1] ^= 1
        with self.assertRaises(pl.LinkError):
            pl.decode_file(bytes(damaged))

    def test_device_paths(self):
        self.assertEqual(pl.device_path("/tmp/HI.py", ""), "PICOCALC/CODE/PY/HI.py")
        self.assertEqual(pl.device_path("x/CONTI.pcsheet", ""), "PICOCALC/SHEET/CONTI.pcsheet")
        self.assertEqual(pl.device_path("a.bin", "PICOCALC/LIST/A.csv"), "PICOCALC/LIST/A.csv")
        with self.assertRaises(pl.LinkError):
            pl.device_path("a.bin", "")
        # E0-2 (v1.31.0): le cartelle sono quelle del firmware (src/typed_files.cpp, code_store, csv_io)
        for name, folder in (("a.c", "CODE/C"), ("a.cpp", "CODE/CPP"), ("a.cs", "CODE/CS"), ("A.java", "CODE/JAVA"), ("a.py", "CODE/PY"), ("a.csv", "CSV"),
                             ("a.pcplot", "PICT"), ("a.pcbook", "PICT"), ("a.pcgraph", "GRAPH"), ("a.pcmem", "MEM")):
            self.assertEqual(pl.device_path(name, ""), "PICOCALC/%s/%s" % (folder, name))

    def test_every_typed_file_has_its_folder(self):
        # v1.36.0 (R-02): .pccas mancava. Ogni tipo di src/typed_files.cpp ha la sua cartella; fanno
        # eccezione i tipi solo letti per la migrazione e i pacchetti, che si mandano aperti.
        source = open(os.path.join(HERE, "..", "src", "typed_files.cpp"), encoding="utf-8").read()
        known = {}                                                            # la prima tabella e' quella della Plus
        for name, exts in re.findall(r'const char\* const (k\w+Ext)\[\] = \{("[^}]*")', source):
            known.setdefault(name, exts)
        rows = re.findall(r'\{FileType::\w+, "[^"]*", "PICOCALC/([^"]+)", (k\w+Ext)', source)
        self.assertGreater(len(rows), 10)
        elsewhere = {"PROG": "CODE", "PY": "CODE", "PPLOT": "PICT"}           # cartelle della v1.17.0
        for folder, ext in rows:
            for e in re.findall(r'"(\.\w+)"', known[ext]):
                if e in (".pcprog", ".pclink"):
                    continue
                got = pl.device_path("a" + e, "")
                self.assertTrue(got.startswith("PICOCALC/" + elsewhere.get(folder, folder)), (e, got))

    def test_memory_file_and_paths(self):
        items = [(22, 0, "STRING 1", 1, b"\x04\x00ciao"), (13, 26, "MAT Ans", 1, b"")]
        self.assertEqual(pl.decode_memory(pl.encode_memory(items)), items)
        for bad in ("../x", "PICOCALC/../x", "PICOCALC//x", "PICOCALC/a:b", "C:/x"):
            with self.assertRaises(pl.LinkError):
                pl.device_target(bad, "/tmp/x")
        with self.assertRaises(pl.LinkError):
            pl.decode_screen(b"\x00")


class RoundTrip(unittest.TestCase):
    def setUp(self):
        if PEER is None:
            self.skipTest("serve il percorso di link_peer")
        self.tmp = tempfile.TemporaryDirectory()

    def tearDown(self):
        self.tmp.cleanup()

    def path(self, name):
        return os.path.join(self.tmp.name, name)

    def test_pc_to_device(self):
        rnd = random.Random(7)
        big = bytes(rnd.randrange(256) for _ in range(5000))
        with open(self.path("HI.py"), "w") as f:
            f.write("print('hi')\n")
        with open(self.path("big.bin"), "wb") as f:
            f.write(big)
        with open(self.path("ws.bin"), "wb") as f:
            f.write(b"WAXF" + bytes(40))
        out = self.path("dev.bin")
        for noise in ([], ["--noise"]):
            rc = pl.main(["send", "--quiet", "--command", PEER + " receive " + out, "--workspace", self.path("ws.bin"),
                          self.path("HI.py"), self.path("big.bin") + ":PICOCALC/LIST/BIG.csv"] + noise)
            self.assertEqual(rc, 0)
            with open(out, "rb") as f:
                entries = pl.decode_package(f.read())
            self.assertEqual(entries, [(0, "", b"WAXF" + bytes(40)), (1, "PICOCALC/CODE/PY/HI.py", b"print('hi')\n"),
                                       (1, "PICOCALC/LIST/BIG.csv", big)])

    def test_device_to_pc(self):
        entries = [(1, "PICOCALC/GEOM/SEGM.pcgeo", bytes(range(200)) * 30)]
        with open(self.path("pkg.bin"), "wb") as f:
            f.write(pl.encode_package(entries))
        out = self.path("recv.pclink")
        rc = pl.main(["receive", "--quiet", "--command", PEER + " send " + self.path("pkg.bin") + " SEGM", "-o", out,
                      "--extract", self.path("x"), "--wait", "10"])
        self.assertEqual(rc, 0)
        with open(out, "rb") as f:
            self.assertEqual(pl.decode_package(pl.decode_file(f.read())), entries)
        with open(self.path("x/PICOCALC/GEOM/SEGM.pcgeo"), "rb") as f:
            self.assertEqual(f.read(), entries[0][2])
        # il pacchetto ricevuto si rimanda cosi' com'e' (.pclink)
        back = self.path("again.bin")
        self.assertEqual(pl.main(["send", "--quiet", "--command", PEER + " receive " + back, "--package", out]), 0)
        with open(back, "rb") as f:
            self.assertEqual(pl.decode_package(f.read()), entries)

    def test_send_library(self):
        # v1.20.0: una libreria con il manifest scritto a mano (senza impronte): lo strumento le calcola
        lib = self.path("geo")
        os.makedirs(os.path.join(lib, "sub"))
        with open(os.path.join(lib, "geo.h"), "w") as f:
            f.write("#pragma once\nint area(int a, int b);\n")
        with open(os.path.join(lib, "sub", "geo.c"), "w") as f:
            f.write("#include \"../geo.h\"\nint area(int a, int b) { return a * b; }\n")
        with open(os.path.join(lib, "library.json"), "w") as f:
            f.write('{"name": "geo", "version": "1.2.0", "language": "c", "description": "prova", "dependencies": {}, "files": []}')
        out = self.path("lib.bin")
        rc = pl.main(["send-library", "--quiet", "--command", PEER + " receive " + out, lib])
        self.assertEqual(rc, 0)
        with open(out, "rb") as f:
            entries = pl.decode_package(f.read())
        paths = [p for _, p, _ in entries]
        self.assertEqual(paths, ["PICOCALC/LIB/IMPORT/c/geo/1.2.0/geo.h", "PICOCALC/LIB/IMPORT/c/geo/1.2.0/sub/geo.c", "PICOCALC/LIB/IMPORT/c/geo/1.2.0/library.json"])
        import json, hashlib
        manifest = json.loads(entries[-1][2].decode("utf-8"))
        self.assertEqual([x["path"] for x in manifest["files"]], ["geo.h", "sub/geo.c"])
        self.assertEqual(manifest["files"][0]["sha256"], hashlib.sha256(entries[0][2]).hexdigest())
        # nome non valido: rifiutata prima di inviare
        with open(os.path.join(lib, "library.json"), "w") as f:
            f.write('{"name": "Geo!", "version": "1.2.0", "language": "c"}')
        self.assertEqual(pl.main(["send-library", "--quiet", "--command", PEER + " receive " + out, lib]), 1)

    # ---- Link v2 (v1.31.0): i comandi veri contro src/link_session.cpp
    def device(self, files):
        root = self.path("sd")
        for path, data in files.items():
            os.makedirs(os.path.dirname(os.path.join(root, path)), exist_ok=True)
            with open(os.path.join(root, path), "wb") as f:
                f.write(data)
        return root

    def run_tool(self, *args, peer="serve", extra=""):
        import contextlib
        import io
        out = io.StringIO()
        with contextlib.redirect_stdout(out):
            rc = pl.main([args[0], "--quiet", "--command", "%s %s %s%s" % (PEER, peer, self.path("sd"), extra)] + list(args[1:]))
        return rc, out.getvalue()

    def test_v2_files(self):
        big = bytes(random.Random(3).randrange(256) for _ in range(50000))
        root = self.device({"PICOCALC/EACT/A.pceact": b"uno", "PICOCALC/PICT/FOTO.bmp": big, "ALTRO.txt": b"fuori"})
        self.assertEqual(self.run_tool("info")[0], 0)
        rc, out = self.run_tool("ls", "PICOCALC")
        self.assertEqual((rc, out.split()), (0, ["<DIR>", "EACT/", "<DIR>", "PICT/"]))
        self.assertEqual(self.run_tool("get", "PICOCALC/PICT/FOTO.bmp", "-o", self.path("foto.bmp"))[0], 0)
        with open(self.path("foto.bmp"), "rb") as f:
            self.assertEqual(f.read(), big)
        self.assertEqual(self.run_tool("get", "PICOCALC", "-o", self.path("copia"))[0], 0)
        with open(self.path("copia/PICOCALC/EACT/A.pceact"), "rb") as f:
            self.assertEqual(f.read(), b"uno")
        with open(self.path("ciao.py"), "w") as f:
            f.write("print(1)\n")
        os.makedirs(self.path("progetto/sub"))
        for name in ("a.c", "sub/b.c"):
            with open(self.path("progetto/" + name), "w") as f:
                f.write("int x;\n")
        self.assertEqual(self.run_tool("put", self.path("ciao.py"), self.path("foto.bmp") + ":PICOCALC/PICT/DUE.bmp", self.path("progetto") + ":PICOCALC/CODE/C/PROG")[0], 0)
        for path, data in (("PICOCALC/CODE/PY/ciao.py", b"print(1)\n"), ("PICOCALC/PICT/DUE.bmp", big), ("PICOCALC/CODE/C/PROG/sub/b.c", b"int x;\n")):
            with open(os.path.join(root, path), "rb") as f:
                self.assertEqual(f.read(), data)
        self.assertEqual(self.run_tool("mkdir", "PICOCALC/NUOVA")[0], 0)
        self.assertTrue(os.path.isdir(os.path.join(root, "PICOCALC/NUOVA")))
        self.assertEqual(self.run_tool("rm", "PICOCALC/NUOVA", extra=" no")[0], 1)          # rifiutata sulla calcolatrice
        self.assertTrue(os.path.isdir(os.path.join(root, "PICOCALC/NUOVA")))
        self.assertEqual(self.run_tool("rm", "PICOCALC/NUOVA")[0], 0)
        self.assertFalse(os.path.exists(os.path.join(root, "PICOCALC/NUOVA")))
        for bad in ("ALTRO.txt", "PICOCALC/../ALTRO.txt"):
            self.assertEqual(self.run_tool("get", bad, "-o", self.path("no"))[0], 1)
        self.assertFalse(os.path.exists(self.path("no")))

    def test_v2_transmit_and_memory(self):
        self.device({"PICOCALC/CODE/C/a.c": b"int a;", "PICOCALC/NOTE.txt": b"note"})
        out = self.path("ricevuto.pclink")
        rc, _ = self.run_tool("receive", "-o", out, "--extract", self.path("x"), "--wait", "10", peer="transmit")
        self.assertEqual(rc, 0)
        with open(self.path("x/PICOCALC/CODE/C/a.c"), "rb") as f:
            self.assertEqual(f.read(), b"int a;")
        with open(self.path("ricevuto.pcmem"), "rb") as f:
            items = pl.decode_memory(f.read())
        self.assertEqual([i[2] for i in items], ["STRING 1", "LIST 3", "SETUP"])
        self.assertEqual(self.run_tool("memory", self.path("ricevuto.pcmem")), (0, "STRING 1\nLIST 3\nSETUP\n"))

    def test_v2_screen(self):
        self.device({"PICOCALC/A.txt": b""})
        target = self.path("schermo.png")
        self.assertEqual(self.run_tool("screen", "-o", target, "--scale", "1")[0], 0)
        import struct
        import zlib
        with open(target, "rb") as f:
            raw = f.read()
        self.assertEqual(struct.unpack(">II", raw[16:24]), (320, 320))
        at = raw.index(b"IDAT")
        px = zlib.decompress(raw[at + 4:at + 4 + struct.unpack(">I", raw[at - 4:at])[0]])
        self.assertEqual(px[1:4], b"\xff\xff\xff")
        c = (10 * 97 + 50) & 0xFFFF                                                          # il pixel (10, 50) del disegno di prova
        i = 50 * (1 + 960) + 1 + 30
        self.assertEqual(px[i:i + 3], bytes((((c >> 11) * 255 + 15) // 31, (((c >> 5) & 63) * 255 + 31) // 63, ((c & 31) * 255 + 15) // 31)))

    def test_v2_no_device(self):
        rc = pl.main(["info", "--quiet", "--command", PEER + " receive " + self.path("v1.bin")])  # solo la v1: lo dice chiaro
        self.assertEqual(rc, 1)

    def test_pc_rejects_damaged_package(self):
        # il trasporto e' corretto (CRC giusti) ma il contenuto non e' un pacchetto: rifiutato, nessun file
        with open(self.path("bad.bin"), "wb") as f:
            f.write(b"\x09garbage")
        out = self.path("bad.pclink")
        rc = pl.main(["receive", "--quiet", "--command", PEER + " send " + self.path("bad.bin") + " BAD", "-o", out, "--wait", "10"])
        self.assertEqual(rc, 1)
        self.assertFalse(os.path.exists(out))


if __name__ == "__main__":
    if len(sys.argv) >= 2:
        PEER = os.path.abspath(sys.argv.pop(1))
    unittest.main(verbosity=1)
