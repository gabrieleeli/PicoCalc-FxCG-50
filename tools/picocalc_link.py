#!/usr/bin/env python3
"""PicoCalc FxCG-50 Link (v1.17.0, v2 dalla v1.31.0): trasferimenti con il PC sulla USB seriale.

Lo stesso protocollo di src/link_protocol.cpp (formato PROPRIO del progetto,
non il protocollo Link Casio): trame con CRC-32, confermate una per una.

    0x7E 'P' | tipo u8 | seq u16 | lunghezza u16 (<= 1024) | dati | CRC-32 u32

BEGIN (seq 0: totale u32, CRC u32 del pacchetto, lunghezza del nome u8, nome)
-> ACK 0; DATA seq 1..n -> ACK; END -> ACK (CRC del pacchetto verificato) o NAK.
Il pacchetto (.pclink) contiene il workspace e/o file dell'utente:

    u8 versione (1) | u16 voci | per voce: u8 tipo (0 workspace, 1 file),
    u16 + percorso ("PICOCALC/CODE/PY/HI.py"), u32 + dati

Link v2 (docs/LINK.md): una sessione a richieste (HELLO, ITEM, LIST, GET, PUT, MKDIR,
DELETE, SCREEN) e risposte RESULT; i trasferimenti interrotti riprendono da dove erano.

Uso (sul dispositivo: Link > RECV):
  picocalc_link.py info|ls|get|put|mkdir|rm --port /dev/ttyACM0 [PICOCALC/...]
  picocalc_link.py put --port /dev/ttyACM0 FILE_O_CARTELLA[:PICOCALC/...] ...
  picocalc_link.py memory --port /dev/ttyACM0 voci.pcmem
  picocalc_link.py screen --port /dev/ttyACM0 -o schermo.png [--live 60]
      (anche con F2 ScreenRecv nella finestra di collegamento)
Uso (sul dispositivo: Link > TRANSMIT):
  picocalc_link.py receive --port /dev/ttyACM0 -o ricevuto.pclink [--extract CARTELLA]
Pacchetti della v1 (sempre accettati da RECV):
  picocalc_link.py send --port /dev/ttyACM0 FILE[:PERCORSO] ... [--package x.pclink]
  picocalc_link.py list x.pclink
  picocalc_link.py send-library --port /dev/ttyACM0 CARTELLA_LIBRERIA
      (v1.20.0; sul dispositivo: Link > RECV, poi Program > LIB > LOCAL per
      installarla con il controllo delle impronte)

--command "programma argomenti" usa lo stdin/stdout di un processo invece della
porta seriale (test di andata e ritorno con tests/link_peer).
"""
import argparse
import os
import select
import shlex
import struct
import subprocess
import sys
import time
import zlib

SYNC0, SYNC1 = 0x7E, ord("P")
MAX_PAYLOAD = 1024
BEGIN, DATA, END, ACK, NAK, ABORT = 2, 3, 4, 5, 6, 7
# Link v2 (v1.31.0, src/link_session.cpp): sessione a richieste e risposte.
HELLO, ITEM, LIST, GET, PUT, MKDIR, DELETE, SCREEN, RESULT, UNLOCK = 8, 9, 10, 11, 12, 13, 14, 15, 16, 17
OK, WAIT, SKIP, STOP, ERROR = 0, 1, 2, 3, 4
WAIT_S = 0.25
CHUNK = MAX_PAYLOAD - 4
SCREEN_SIDE = 320
MEMORY_MAGIC = b"PCMM"
RETRY_S = 1.0
MAX_RETRIES = 5
IDLE_S = 15.0
FILE_MAGIC = b"PCLK"
# Cartelle dei tipi di file (src/typed_files.cpp) per le estensioni note.
FOLDERS = {".pceact": "EACT", ".c": "CODE/C", ".h": "CODE/C", ".cpp": "CODE/CPP", ".hpp": "CODE/CPP", ".cs": "CODE/CS", ".java": "CODE/JAVA",
           ".py": "CODE/PY", ".pcsheet": "SHEET", ".pcgeo": "GEOM", ".pcplot": "PICT", ".pcbook": "PICT", ".pcpict": "PICT", ".bmp": "PICT",
           ".pcdyna": "DYNA", ".pcrecur": "RECUR", ".pcconic": "CONIC", ".pcfin": "FIN", ".csv": "CSV", ".pcgraph": "GRAPH", ".pcmem": "MEM",
           ".pccas": "CAS"}


class LinkError(Exception):
    pass


def crc32(data, seed=0):
    return zlib.crc32(data, seed) & 0xFFFFFFFF


def encode_frame(ftype, seq, payload=b""):
    if len(payload) > MAX_PAYLOAD:
        raise ValueError("payload oltre 1024 byte")
    body = struct.pack("<BHH", ftype, seq, len(payload)) + payload
    return bytes([SYNC0, SYNC1]) + body + struct.pack("<I", crc32(body))


class Decoder:
    """Decodificatore a flusso: scarta il rumore e le trame con il CRC sbagliato."""

    def __init__(self):
        self.buf = bytearray()
        self.discarded = 0

    def push(self, data):
        self.buf.extend(data)

    def frames(self):
        out = []
        while True:
            i = 0
            while i + 1 < len(self.buf) and not (self.buf[i] == SYNC0 and self.buf[i + 1] == SYNC1):
                i += 1
            if i + 1 >= len(self.buf):
                keep = 1 if self.buf and self.buf[-1] == SYNC0 else 0
                self.discarded += len(self.buf) - keep
                del self.buf[:len(self.buf) - keep]
                return out
            if i:
                self.discarded += i
                del self.buf[:i]
            if len(self.buf) < 7:
                return out
            ftype, seq, length = struct.unpack_from("<BHH", self.buf, 2)
            if not BEGIN <= ftype <= UNLOCK or length > MAX_PAYLOAD:
                del self.buf[0]
                self.discarded += 1
                continue
            if len(self.buf) < 11 + length:
                return out
            (crc,) = struct.unpack_from("<I", self.buf, 7 + length)
            if crc32(bytes(self.buf[2:7 + length])) != crc:
                del self.buf[0]
                self.discarded += 1
                continue
            out.append((ftype, seq, bytes(self.buf[7:7 + length])))
            del self.buf[:11 + length]


# ---------------------------------------------------------------- pacchetti
def valid_path(path):
    if len(path) < 10 or len(path) > 96 or not path.startswith("PICOCALC/"):
        return False
    if ".." in path or "//" in path or path.endswith("/"):
        return False
    return all(c.isalnum() or c in "/._-{}'~" for c in path) and path.isascii()


def encode_package(entries):
    out = bytearray(struct.pack("<BH", 1, len(entries)))
    for kind, path, data in entries:
        p = path.encode("ascii")
        out += struct.pack("<BH", kind, len(p)) + p + struct.pack("<I", len(data)) + data
    return bytes(out)


def decode_package(data):
    if len(data) < 3 or data[0] != 1:
        raise LinkError("pacchetto non valido")
    (count,) = struct.unpack_from("<H", data, 1)
    i, entries, workspaces = 3, [], 0
    for _ in range(count):
        if i + 3 > len(data):
            raise LinkError("pacchetto troncato")
        kind, plen = struct.unpack_from("<BH", data, i)
        i += 3
        path = data[i:i + plen].decode("ascii")
        i += plen
        (dlen,) = struct.unpack_from("<I", data, i)
        i += 4
        payload = data[i:i + dlen]
        if len(payload) != dlen or kind > 1:
            raise LinkError("pacchetto troncato")
        i += dlen
        if kind == 0:
            workspaces += 1
            if path or workspaces > 1:
                raise LinkError("voce workspace non valida")
        elif not valid_path(path):
            raise LinkError("percorso non valido: " + path)
        entries.append((kind, path, payload))
    if i != len(data):
        raise LinkError("byte in piu' dopo il pacchetto")
    return entries


def encode_file(package):
    """File .pclink: intestazione dei file tipizzati (magia, versione 1, flag, lunghezza, CRC)."""
    return FILE_MAGIC + struct.pack("<HHII", 1, 0, len(package), crc32(package)) + package


def decode_file(raw):
    if len(raw) < 16 or raw[:4] != FILE_MAGIC:
        raise LinkError("non e' un file .pclink")
    version, flags, length, crc = struct.unpack_from("<HHII", raw, 4)
    body = raw[16:]
    if version != 1 or flags != 0 or length != len(body) or crc32(body) != crc:
        raise LinkError("file .pclink danneggiato")
    return body


# ---------------------------------------------------------------- canali
class SerialPort:
    """Porta seriale POSIX in modalita' raw (senza dipendenze); pyserial se c'e'."""

    def __init__(self, path):
        try:
            import serial  # type: ignore
            self.ser = serial.Serial(path, 115200, timeout=0)
            self.fd = None
        except ImportError:
            import termios
            import tty
            self.ser = None
            self.fd = os.open(path, os.O_RDWR | os.O_NOCTTY | os.O_NONBLOCK)
            tty.setraw(self.fd)
            attrs = termios.tcgetattr(self.fd)
            attrs[3] &= ~termios.ECHO
            termios.tcsetattr(self.fd, termios.TCSANOW, attrs)

    def read(self, timeout):
        if self.ser:
            self.ser.timeout = timeout
            return self.ser.read(4096)
        r, _, _ = select.select([self.fd], [], [], timeout)
        return os.read(self.fd, 4096) if r else b""

    def write(self, data):
        if self.ser:
            self.ser.write(data)
            self.ser.flush()
        else:
            os.write(self.fd, data)

    def close(self):
        if self.ser:
            self.ser.close()
        else:
            os.close(self.fd)


class ProcessPort:
    """Lo stdin/stdout di un processo (tests/link_peer) al posto della USB."""

    def __init__(self, command):
        self.proc = subprocess.Popen(shlex.split(command), stdin=subprocess.PIPE, stdout=subprocess.PIPE, bufsize=0)

    def read(self, timeout):
        r, _, _ = select.select([self.proc.stdout], [], [], timeout)
        return os.read(self.proc.stdout.fileno(), 4096) if r else b""

    def write(self, data):
        self.proc.stdin.write(data)
        self.proc.stdin.flush()

    def close(self):
        try:
            self.proc.stdin.close()
        except OSError:
            pass
        self.proc.wait(timeout=10)


# ---------------------------------------------------------------- trasferimenti
def send(port, package, name, progress=None, noise=b""):
    chunks = [package[i:i + MAX_PAYLOAD] for i in range(0, len(package), MAX_PAYLOAD)]
    last = len(chunks) + 1
    dec = Decoder()
    begin = struct.pack("<II", len(package), crc32(package)) + bytes([len(name[:64])]) + name[:64].encode("ascii", "replace")
    frames = [encode_frame(BEGIN, 0, begin)] + [encode_frame(DATA, k + 1, c) for k, c in enumerate(chunks)] + [encode_frame(END, last)]
    seq = 0
    while seq <= last:
        for attempt in range(MAX_RETRIES + 1):
            port.write(noise + frames[seq])
            deadline = time.monotonic() + RETRY_S
            answer = None
            while time.monotonic() < deadline and answer is None:
                dec.push(port.read(0.05))
                for ftype, fseq, payload in dec.frames():
                    if ftype == ABORT:
                        raise LinkError("annullato dal dispositivo: " + payload.decode("ascii", "replace"))
                    if fseq == seq and ftype in (ACK, NAK):
                        answer = ftype
            if answer == ACK:
                break
            if answer == NAK and seq == last:
                raise LinkError("il dispositivo ha rifiutato il CRC del pacchetto")
        else:
            raise LinkError("nessuna risposta dal dispositivo (Time Out)")
        if progress:
            progress(min(len(package), seq * MAX_PAYLOAD), len(package))
        seq += 1


class V2Transmit(Exception):
    """La PicoCalc trasmette con Link v2: la prima trama e il decodificatore passano a receive_v2."""

    def __init__(self, dec, frame):
        super().__init__("Link v2")
        self.dec, self.frame = dec, frame


def receive(port, max_bytes=8 * 1024 * 1024, progress=None, wait_s=None):
    dec = Decoder()
    started, expected, crc, nxt, name, data = False, 0, 0, 1, "", bytearray()
    last = time.monotonic()
    start = last

    def reply(t, s):
        port.write(encode_frame(t, s))

    while True:
        chunk = port.read(0.05)
        dec.push(chunk)
        frames = dec.frames()
        now = time.monotonic()
        if not frames:
            if started and now - last > IDLE_S:
                raise LinkError("trasferimento interrotto (Time Out)")
            if not started and wait_s is not None and now - start > wait_s:
                raise LinkError("nessun invio dal dispositivo")
            continue
        last = now
        for ftype, seq, payload in frames:
            if ftype == BEGIN:
                if len(payload) < 9 or len(payload) != 9 + payload[8]:
                    reply(NAK, seq)
                    continue
                if started and nxt > 1:
                    reply(ACK, 0)
                    continue
                expected, crc = struct.unpack_from("<II", payload)
                if expected > max_bytes:
                    port.write(encode_frame(ABORT, 0, b"Memory ERROR"))
                    raise LinkError("pacchetto troppo grande")
                name = payload[9:].decode("ascii", "replace")
                started, nxt, data = True, 1, bytearray()
                reply(ACK, 0)
            elif ftype == DATA:
                if not started:
                    reply(NAK, seq)
                elif seq < nxt:
                    reply(ACK, seq)
                elif seq != nxt or len(data) + len(payload) > expected:
                    reply(NAK, seq)
                else:
                    data += payload
                    reply(ACK, seq)
                    nxt += 1
                    if progress:
                        progress(len(data), expected)
            elif ftype == END:
                if not started:
                    reply(NAK, seq)
                    continue
                if len(data) != expected or crc32(bytes(data)) != crc:
                    reply(NAK, seq)
                    raise LinkError("CRC del pacchetto errato")
                reply(ACK, seq)
                return name, bytes(data)
            elif ftype == HELLO and not started:
                raise V2Transmit(dec, (ftype, seq, payload))
            elif ftype == ABORT:
                raise LinkError("annullato dal dispositivo: " + payload.decode("ascii", "replace"))


# ---------------------------------------------------------------- Link v2
def pack_str(text):
    b = text.encode("utf-8")
    return struct.pack("<H", len(b)) + b


class Fields:
    """Lettore dei campi delle trame v2 (interi little endian, stringhe con lunghezza u16)."""

    def __init__(self, data):
        self.data, self.at = data, 0

    def take(self, n):
        if self.at + n > len(self.data):
            raise LinkError("risposta troncata")
        self.at += n
        return self.data[self.at - n:self.at]

    def num(self, fmt):
        return struct.unpack("<" + fmt, self.take(struct.calcsize("<" + fmt)))[0]

    def text(self):
        return self.take(self.num("H")).decode("utf-8", "replace")

    def rest(self):
        return self.take(len(self.data) - self.at)


def hello_payload(caps=0):
    return struct.pack("<BB", 2, 1) + pack_str("PC") + pack_str("picocalc_link") + struct.pack("<II", caps, 0)


def parse_hello(data):
    f = Fields(data)
    version, role, board, firmware, caps, free = f.num("B"), f.num("B"), f.text(), f.text(), f.num("I"), f.num("I")
    if version < 2:
        raise LinkError("versione di Link non valida")
    return {"version": version, "role": role, "board": board, "firmware": firmware, "caps": caps, "free_kb": free}


class Session:
    """Chi chiama: il computer con una PicoCalc in Link, RECV (o ScreenRecv)."""

    def __init__(self, port):
        self.port, self.dec, self.seq = port, Decoder(), 0
        self.peer = parse_hello(self.call(HELLO, hello_payload(), retries=2, lost="la PicoCalc non risponde: aprire Link, RECV")[1])

    def call(self, ftype, payload=b"", retries=MAX_RETRIES, lost="collegamento interrotto"):
        """Restituisce (codice, dati); Wait si riprova da solo, Stop ed Error sono eccezioni."""
        self.seq = (self.seq + 1) & 0xFFFF
        frame = encode_frame(ftype, self.seq, payload)
        tries = 0
        self.port.write(frame)
        deadline = time.monotonic() + RETRY_S
        while True:
            self.dec.push(self.port.read(0.02))
            waiting = False
            for rtype, seq, data in self.dec.frames():
                if rtype == ABORT:
                    raise LinkError("interrotto dalla PicoCalc")
                if rtype != RESULT or seq != self.seq or len(data) < 2 or data[0] != ftype:
                    continue
                code, body = data[1], data[2:]
                if code == WAIT:
                    waiting = True
                    continue
                if code == ERROR:
                    raise LinkError(body.decode("utf-8", "replace"))
                if code == STOP:
                    raise LinkError("fermato sulla PicoCalc")
                return code, body
            if waiting:                                   # serve una risposta sulla calcolatrice, o un lavoro continua
                tries = 0
                time.sleep(WAIT_S)
                self.port.write(frame)
                deadline = time.monotonic() + RETRY_S
            elif time.monotonic() >= deadline:
                tries += 1
                if tries > retries:
                    raise LinkError(lost)
                self.port.write(frame)
                deadline = time.monotonic() + RETRY_S

    def close(self):
        try:
            self.call(END, retries=1)
        except LinkError:
            pass

    def listdir(self, path):
        out, more = [], True
        while more:
            f = Fields(self.call(LIST, pack_str(path) + struct.pack("<I", len(out)))[1])
            count, more, _ = f.num("H"), f.num("B"), f.num("B")
            for _k in range(count):
                folder, size, name = f.num("B"), f.num("I"), f.text()
                out.append((name, bool(folder), size))
            if count == 0:
                break
        return out

    def walk(self, path):
        for name, folder, size in self.listdir(path):
            full = path + "/" + name
            if folder:
                yield from self.walk(full)
            else:
                yield full, size

    def read(self, path, progress=None):
        data = bytearray()
        while True:
            f = Fields(self.call(GET, pack_str(path) + struct.pack("<I", len(data)))[1])
            total = f.num("I")
            data += f.rest()
            if progress:
                progress(len(data), total)
            if len(data) >= total:
                return bytes(data)

    def chunks(self, data, at, progress=None):
        while at < len(data):
            part = data[at:at + CHUNK]
            self.call(DATA, struct.pack("<I", at) + part)
            at += len(part)
            if progress:
                progress(at, len(data))

    def write(self, path, data, progress=None):
        """True: scritto; False: lo stesso file c'e' gia', o l'utente ha detto di no."""
        restart = 0
        while True:
            code, body = self.call(PUT, pack_str(path) + struct.pack("<IIB", len(data), crc32(data), restart))
            if code == SKIP:
                return False
            at, part_crc = struct.unpack("<II", body)
            if at <= len(data) and crc32(data[:at]) == part_crc:
                break
            restart = 1                                   # la parte sulla PicoCalc e' di un altro contenuto
        self.chunks(data, at, progress)
        return self.call(END)[0] == OK

    def item(self, kind, number, name, version, data):
        head = struct.pack("<HH", kind, number) + pack_str(name) + struct.pack("<HII", version, len(data), crc32(data))
        if self.call(ITEM, head)[0] == SKIP:
            return False
        self.chunks(data, 0)
        return self.call(END)[0] == OK

    def screen(self, seen=0):
        """(crc, 320 x 320 pixel RGB565) o (crc, None) se non e' cambiato niente."""
        data, total, crc = bytearray(), None, 0
        while total is None or len(data) < total:
            f = Fields(self.call(SCREEN, struct.pack("<II", len(data), seen if not data else 0))[1])
            total, crc = f.num("I"), f.num("I")
            if total == 0:
                return crc, None
            data += f.rest()
        if crc32(bytes(data)) != crc:
            raise LinkError("schermata danneggiata")
        return crc, decode_screen(bytes(data))


def decode_screen(data, side=SCREEN_SIDE):
    f, rows = Fields(data), []
    for _y in range(side):
        if f.num("B") == 0:
            if not rows:
                raise LinkError("schermata non valida")
            rows.append(rows[-1])
            continue
        row = []
        for _k in range(f.num("H")):
            count, color = f.num("H"), f.num("H")
            row += [color] * count
        if len(row) != side:
            raise LinkError("schermata non valida")
        rows.append(row)
    return rows


def png(rows, scale=2):
    """PNG a 8 bit per canale da righe RGB565, senza dipendenze."""
    raw = bytearray()
    for row in rows:
        line = bytearray([0])
        for c in row:
            r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
            line += bytes(((r * 255 + 15) // 31, (g * 255 + 31) // 63, (b * 255 + 15) // 31)) * scale
        raw += bytes(line) * scale

    def chunk(tag, body):
        return struct.pack(">I", len(body)) + tag + body + struct.pack(">I", crc32(tag + body))
    head = struct.pack(">IIBBBBB", len(rows[0]) * scale, len(rows) * scale, 8, 2, 0, 0, 0)
    return b"\x89PNG\r\n\x1a\n" + chunk(b"IHDR", head) + chunk(b"IDAT", zlib.compress(bytes(raw), 6)) + chunk(b"IEND", b"")


def encode_memory(items, origin="PC"):
    """File .pcmem con piu' voci (src/main_memory.cpp)."""
    body = bytearray(b"\x00" + pack_str(origin) + struct.pack("<H", len(items)))
    for kind, number, name, version, data in items:
        body += struct.pack("<HH", kind, number) + pack_str(name) + struct.pack("<HI", version, len(data)) + data
    return MEMORY_MAGIC + struct.pack("<HHII", 1, 0, len(body), crc32(bytes(body))) + bytes(body)


def decode_memory(raw):
    if len(raw) < 16 or raw[:4] != MEMORY_MAGIC:
        raise LinkError("non e' un file .pcmem")
    version, flags, length, crc = struct.unpack_from("<HHII", raw, 4)
    body = raw[16:]
    if version != 1 or flags != 0 or length != len(body) or crc32(body) != crc:
        raise LinkError("file .pcmem danneggiato")
    f = Fields(body)
    if f.num("B") != 0:
        raise LinkError("un BACKUP si ripristina dalla calcolatrice: MEMORY, BACKUP, LOAD")
    f.text()
    out = []
    for _k in range(f.num("H")):
        kind, number, name, ver = f.num("H"), f.num("H"), f.text(), f.num("H")
        out.append((kind, number, name, ver, f.take(f.num("I"))))
    return out


def device_target(path, folder):
    """Percorso locale di un file ricevuto: sempre dentro `folder`."""
    parts = path.split("/")
    if parts[0] != "PICOCALC" or any(p in ("", ".", "..") or any(c in p for c in '\\:*?"<>|') for p in parts):
        raise LinkError("percorso non ammesso: " + path)
    return os.path.join(folder, *parts)


def receive_v2(port, dec, first, extract, quiet=True):
    """La PicoCalc trasmette (TRANSMIT con CABLE USB): voci e file. Restituisce (voci, file scritti)."""
    items, written = [], []
    state = {"kind": None}
    last = (None, None)
    frames = [first]
    idle = time.monotonic()

    def reply(ftype, seq, code, body=b""):
        nonlocal last
        frame = encode_frame(RESULT, seq, bytes([ftype, code]) + body)
        last = ((seq, ftype), frame)
        port.write(frame)

    while True:
        for ftype, seq, payload in frames:
            idle = time.monotonic()
            if last[0] == (seq, ftype) and ftype != HELLO:
                port.write(last[1])                       # la risposta si era persa
                continue
            if ftype == HELLO:
                parse_hello(payload)
                reply(ftype, seq, OK, hello_payload(1 | 2))
            elif ftype == ITEM:
                f = Fields(payload)
                kind, number, name, version = f.num("H"), f.num("H"), f.text(), f.num("H")
                state = {"kind": ITEM, "head": (kind, number, name, version), "size": f.num("I"), "crc": f.num("I"), "data": bytearray()}
                reply(ftype, seq, OK)
            elif ftype == PUT:
                f = Fields(payload)
                path, size, crc = f.text(), f.num("I"), f.num("I")
                state = {"kind": PUT, "path": device_target(path, extract), "size": size, "crc": crc, "data": bytearray()}
                reply(ftype, seq, OK, struct.pack("<II", 0, 0))
            elif ftype == MKDIR:
                os.makedirs(device_target(Fields(payload).text(), extract), exist_ok=True)
                reply(ftype, seq, OK)
            elif ftype == DATA and state["kind"]:
                if struct.unpack_from("<I", payload)[0] != len(state["data"]):
                    reply(ftype, seq, ERROR, b"Invalid Data Number")
                    continue
                state["data"] += payload[4:]
                reply(ftype, seq, OK)
            elif ftype == END and state["kind"]:
                data = bytes(state["data"])
                if len(data) != state["size"] or crc32(data) != state["crc"]:
                    reply(ftype, seq, ERROR, b"Data ERROR: CRC")
                    raise LinkError("CRC errato")
                if state["kind"] == ITEM:
                    kind, number, name, version = state["head"]
                    items.append((kind, number, name, version, data))
                else:
                    os.makedirs(os.path.dirname(state["path"]), exist_ok=True)
                    with open(state["path"], "wb") as fh:
                        fh.write(data)
                    written.append(state["path"])
                if not quiet:
                    print(state["head"][2] if state["kind"] == ITEM else state["path"], file=sys.stderr)
                state = {"kind": None}
                reply(ftype, seq, OK)
            elif ftype == END:
                reply(ftype, seq, OK)
                return items, written
            elif ftype == ABORT:
                raise LinkError("interrotto dalla PicoCalc")
            elif ftype != RESULT:
                reply(ftype, seq, ERROR, b"non disponibile")
        if time.monotonic() - idle > IDLE_S:
            raise LinkError("trasferimento interrotto (Time Out)")
        dec.push(port.read(0.05))
        frames = dec.frames()


def run_v2(args):
    """Comandi della sessione: la PicoCalc e' in Link, RECV (screen: anche in ScreenRecv)."""
    progress = None if args.quiet else (lambda done, total: print("\r%3d%%" % (100 * done // max(1, total)), end="", file=sys.stderr))
    port = open_port(args)
    try:
        s = Session(port)
        try:
            if args.cmd == "info":
                p = s.peer
                print("%s, firmware %s, Link %d, %d KB liberi" % (p["board"], p["firmware"], p["version"], p["free_kb"]))
            elif args.cmd == "ls":
                for name, folder, size in s.listdir(args.path):
                    print("%10s  %s" % ("<DIR>" if folder else size, name + ("/" if folder else "")))
            elif args.cmd == "get":
                parent = args.path.rsplit("/", 1)[0] if "/" in args.path else ""
                entry = [e for e in (s.listdir(parent) if parent else []) if e[0].lower() == args.path.rsplit("/", 1)[-1].lower()]
                if args.path == "PICOCALC" or (entry and entry[0][1]):
                    folder = args.output or "."
                    for path, _size in list(s.walk(args.path)):
                        target = device_target(path, folder)
                        os.makedirs(os.path.dirname(target), exist_ok=True)
                        with open(target, "wb") as fh:
                            fh.write(s.read(path))
                        print(target)
                else:
                    target = args.output or args.path.rsplit("/", 1)[-1]
                    data = s.read(args.path, progress)
                    with open(target, "wb") as fh:
                        fh.write(data)
                    print("\n" + target if progress else target)
            elif args.cmd == "put":
                for local in args.files:
                    source, _, explicit = local.partition(":PICOCALC/")
                    explicit = "PICOCALC/" + explicit if explicit else ""
                    if os.path.isdir(source):
                        base = explicit or "PICOCALC/" + os.path.basename(os.path.abspath(source))
                        todo = []
                        for root, _dirs, names in os.walk(source):
                            rel = os.path.relpath(root, source).replace(os.sep, "/")
                            todo += [(os.path.join(root, n), base + ("" if rel == "." else "/" + rel) + "/" + n) for n in sorted(names) if not n.startswith(".")]
                    else:
                        todo = [(source, device_path(source, explicit))]
                    for path, target in todo:
                        with open(path, "rb") as fh:
                            data = fh.read()
                        folder = target.rsplit("/", 1)[0]
                        if folder != "PICOCALC":
                            s.call(MKDIR, pack_str(folder))
                        print(target + ("" if s.write(target, data, progress) else "  (non cambiato)"))
            elif args.cmd == "mkdir":
                s.call(MKDIR, pack_str(args.path))
            elif args.cmd == "rm":
                print("confermare sulla PicoCalc...", file=sys.stderr)
                if s.call(DELETE, pack_str(args.path))[0] == SKIP:
                    raise LinkError("cancellazione rifiutata sulla PicoCalc")
            elif args.cmd == "memory":
                with open(args.file, "rb") as fh:
                    items = decode_memory(fh.read())
                for item in items:
                    print(item[2] + ("" if s.item(*item) else "  (saltata)"))
            elif args.cmd == "screen":
                seen, count, start = 0, 0, time.monotonic()
                while True:
                    seen, rows = s.screen(seen)
                    if rows is not None:
                        count += 1
                        name = args.output
                        tmp = name + ".tmp"
                        with open(tmp, "wb") as fh:
                            fh.write(png(rows, args.scale))
                        os.replace(tmp, name)             # un visore che segue il file non lo vede mai a meta'
                    elapsed = time.monotonic() - start
                    if elapsed >= args.live:
                        break
                    time.sleep(0.05)
                print("%s: %d schermate, %.1f al secondo" % (args.output, count, count / max(elapsed, 0.001)) if args.live else args.output)
        finally:
            if args.cmd != "screen":
                s.close()                                 # chiude anche RECV sulla PicoCalc
    finally:
        port.close()
    return 0


# ---------------------------------------------------------------- comandi
def device_path(local, explicit):
    if explicit:
        return explicit
    base = os.path.basename(local)
    ext = os.path.splitext(base)[1].lower()
    if ext not in FOLDERS:
        raise LinkError("estensione sconosciuta, indicare il percorso: FILE:PICOCALC/<CARTELLA>/" + base)
    return "PICOCALC/" + FOLDERS[ext] + "/" + base


IMPORT_ROOT = "PICOCALC/LIB/IMPORT"


def library_entries(folder):
    """Voci del pacchetto per una libreria (v1.20.0): i file e il manifest con le
    impronte calcolate (tools/libraries.py) in PICOCALC/LIB/IMPORT/<ling>/<nome>/<versione>/.
    Sul dispositivo LIB > LOCAL le trova e le installa verificando dimensioni e SHA-256."""
    import libraries  # noqa: E402 (stessa cartella)
    try:
        manifest = libraries.manifest_for(folder)
        text = libraries.manifest_text(manifest)
    except libraries.RepoError as e:
        raise LinkError(str(e))
    base = "%s/%s/%s/%s" % (IMPORT_ROOT, manifest["language"], manifest["name"], manifest["version"])
    entries = []
    for f in manifest["files"]:
        path = base + "/" + f["path"]
        if not valid_path(path):
            raise LinkError("percorso troppo lungo o non valido sul dispositivo: " + path)
        with open(os.path.join(folder, *f["path"].split("/")), "rb") as fh:
            data = fh.read()
        if libraries.sha256(data) != f["sha256"]:
            raise LinkError("file cambiato durante la preparazione: " + f["path"])
        entries.append((1, path, data))
    entries.append((1, base + "/library.json", text.encode("utf-8")))
    return manifest, entries


def open_port(args):
    if args.command:
        return ProcessPort(args.command)
    if not args.port:
        raise LinkError("--port o --command")
    return SerialPort(args.port)


def show(entries):
    for kind, path, data in entries:
        print(("workspace" if kind == 0 else path) + "  " + str(len(data)) + " B")


def main(argv=None):
    ap = argparse.ArgumentParser(description="PicoCalc FxCG-50 Link (USB seriale, formato proprio con CRC-32)")
    sub = ap.add_subparsers(dest="cmd", required=True)
    for name in ("send", "receive"):
        p = sub.add_parser(name)
        p.add_argument("--port")
        p.add_argument("--command")
        p.add_argument("--quiet", action="store_true")
    s = sub.choices["send"]
    s.add_argument("files", nargs="*", help="FILE[:PERCORSO sul dispositivo]")
    s.add_argument("--workspace", help="record del workspace da inviare")
    s.add_argument("--package", help="file .pclink da inviare cosi' com'e'")
    s.add_argument("--name", default="PC")
    s.add_argument("--noise", action="store_true", help="test: rumore prima di ogni trama")
    r = sub.choices["receive"]
    r.add_argument("-o", "--output", required=True, help="file .pclink scritto")
    r.add_argument("--extract", help="cartella in cui scrivere i file del pacchetto")
    r.add_argument("--wait", type=float, default=None, help="secondi di attesa dell'invio")
    lp = sub.add_parser("list")
    lp.add_argument("package")
    sl = sub.add_parser("send-library", help="invia una libreria (cartella con library.json) in PICOCALC/LIB/IMPORT")
    sl.add_argument("folder")
    sl.add_argument("--port")
    sl.add_argument("--command")
    sl.add_argument("--quiet", action="store_true")
    sl.add_argument("--name", default="LIB")
    v2 = {"info": "scheda, firmware e spazio libero", "ls": "elenco di una cartella", "get": "scarica un file o una cartella",
          "put": "scrive file o cartelle (FILE[:PICOCALC/...])", "mkdir": "crea una cartella", "rm": "elimina (conferma sulla PicoCalc)",
          "memory": "invia le voci di un file .pcmem", "screen": "schermata in PNG, o dal vivo con --live"}
    for name, text in v2.items():
        p = sub.add_parser(name, help=text + " (Link v2: PicoCalc in Link, RECV)")
        p.add_argument("--port")
        p.add_argument("--command")
        p.add_argument("--quiet", action="store_true")
    sub.choices["ls"].add_argument("path", nargs="?", default="PICOCALC")
    for name in ("get", "mkdir", "rm"):
        sub.choices[name].add_argument("path")
    sub.choices["get"].add_argument("-o", "--output")
    sub.choices["put"].add_argument("files", nargs="+")
    sub.choices["memory"].add_argument("file")
    sub.choices["screen"].add_argument("-o", "--output", default="picocalc.png")
    sub.choices["screen"].add_argument("--live", type=float, default=0, help="secondi in cui aggiornare il file")
    sub.choices["screen"].add_argument("--scale", type=int, default=2)
    args = ap.parse_args(argv)
    try:
        if args.cmd == "list":
            with open(args.package, "rb") as f:
                show(decode_package(decode_file(f.read())))
            return 0
        if args.cmd in v2:
            return run_v2(args)
        if args.cmd == "send-library":
            manifest, entries = library_entries(args.folder)
            progress = None if args.quiet else (lambda done, total: print("\r%3d%%" % (100 * done // max(1, total)), end="", file=sys.stderr))
            port = open_port(args)
            try:
                send(port, encode_package(entries), args.name, progress, b"")
            finally:
                port.close()
            if progress:
                print("", file=sys.stderr)
            print("inviata %s %s (%s, %d file): sul dispositivo Program > LIB > LOCAL" % (manifest["name"], manifest["version"], manifest["language"], len(entries) - 1))
            return 0
        progress = None if args.quiet else (lambda done, total: print("\r%3d%%" % (100 * done // max(1, total)), end="", file=sys.stderr))
        port = open_port(args)
        try:
            if args.cmd == "send":
                if args.package:
                    with open(args.package, "rb") as f:
                        package = decode_file(f.read())
                    decode_package(package)
                else:
                    entries = []
                    if args.workspace:
                        with open(args.workspace, "rb") as f:
                            entries.append((0, "", f.read()))
                    for spec in args.files:
                        local, _, target = spec.partition(":")
                        path = device_path(local, target)
                        if not valid_path(path):
                            raise LinkError("percorso non valido: " + path)
                        with open(local, "rb") as f:
                            entries.append((1, path, f.read()))
                    if not entries:
                        raise LinkError("niente da inviare")
                    package = encode_package(entries)
                send(port, package, args.name, progress, b"log [DIAG] rumore\n" if args.noise else b"")
                if progress:
                    print("", file=sys.stderr)
            else:
                try:
                    name, package = receive(port, progress=progress, wait_s=args.wait)
                except V2Transmit as v2_start:
                    items, written = receive_v2(port, v2_start.dec, v2_start.frame, args.extract or ".", args.quiet)
                    if items:                             # voci della memoria principale: un file di memoria
                        target = os.path.splitext(args.output)[0] + ".pcmem"
                        with open(target, "wb") as f:
                            f.write(encode_memory(items))
                        print("%s: %s" % (target, ", ".join(i[2] for i in items)))
                    for path in written:
                        print(path)
                    return 0
                entries = decode_package(package)
                with open(args.output, "wb") as f:
                    f.write(encode_file(package))
                if progress:
                    print("", file=sys.stderr)
                print("ricevuto " + name)
                show(entries)
                if args.extract:
                    for kind, path, data in entries:
                        target = os.path.join(args.extract, "workspace.bin" if kind == 0 else path)
                        os.makedirs(os.path.dirname(target), exist_ok=True)
                        with open(target, "wb") as f:
                            f.write(data)
        finally:
            port.close()
        return 0
    except LinkError as e:
        print("ERRORE: " + str(e), file=sys.stderr)
        return 1


if __name__ == "__main__":
    sys.exit(main())
