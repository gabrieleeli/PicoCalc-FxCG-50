#!/usr/bin/env python3
"""Immagini per Picture Plot dal PC (v1.30.0, risposta D-3 di ANALISI_FONTI_v1.30.0).

La PicoCalc non ha una fotocamera: questo strumento converte fotografie e disegni
nei formati del progetto, da copiare sulla microSD in PICOCALC/PICT.

  topict IN -o OUT.pcpict      PNG/JPEG/BMP (con Pillow) o PPM P6 -> .pcpict 320 x 282
  tobook IN... -o OUT.pcbook   da 1 a 30 immagini (o .pcpict) -> flipbook .pcbook
  topng IN -o OUT.png          .pcpict -> PNG; .pcbook -> OUT_01.png, OUT_02.png...
                               (senza Pillow: PPM P6 con l'estensione .ppm)
  info FILE                    dimensioni, fotogrammi, byte dell'RLE
  demo DIR                     immagini di prova generate (nessuna fotografia):
                               FONTANA.pcpict, PALLA.pcbook (8 fotogrammi), GRIGLIA.pcpict
  --self-test                  prove senza file (CTest)

Opzioni di topict/tobook:
  --fit contain|cover   adatta l'immagine dentro (bordi bianchi, predefinito) o la ritaglia
  --colors 4096|512     riduzione dei colori (RGB444 o RGB333) per accorciare l'RLE;
                        se l'immagine supera 1 MB codificata si passa da sola a 512
  --no-smooth           senza il filtro mediano 3x3 (solo con Pillow)

Formati (docs/FILE_FORMATS.md): .pcpict v1 = intestazione «PCPICT\\r\\n», versione,
larghezza, altezza, flag (bit 0 V-Window), Fade, V-Window (9 double), RLE per riga
(u16 lunghezza, u16 RGB565), CRC-32; .pcbook v1 = «PCFLIPBK», versione, fotogrammi,
larghezza, altezza, per fotogramma u32 lunghezza + .pcpict, CRC-32.
Questo file non contiene codice, immagini o dati di Casio.
"""
import math
import os
import struct
import sys
import zlib

try:
    from PIL import Image, ImageFilter      # facoltativo
except ImportError:                          # pragma: no cover - dipende dall'installazione
    Image = None

WIDTH, HEIGHT = 320, 282
PICT_MAGIC = b"PCPICT\r\n"
BOOK_MAGIC = b"PCFLIPBK"
MAX_FRAMES = 30
MAX_ENCODED = 1024 * 1024                    # RLE con la PSRAM della Pico Plus 2 W
MAX_BOOK = 4 * 1024 * 1024
# V-Window INITIAL (Xmin, Xmax, Xscale, Ymin, Ymax, Yscale, Tmin, Tmax, Tptch)
DEFAULT_VIEW = (-6.3, 6.3, 1.0, -3.1, 3.1, 1.0, 0.0, 2 * math.pi, math.pi / 60)


class ToolError(Exception):
    pass


# ---------------------------------------------------------------- pixel
def rgb565(r, g, b):
    return ((r >> 3) << 11) | ((g >> 2) << 5) | (b >> 3)


def expand565(c):
    r, g, b = (c >> 11) & 31, (c >> 5) & 63, c & 31
    return (r << 3) | (r >> 2), (g << 2) | (g >> 4), (b << 3) | (b >> 2)


def quantize(r, g, b, colors):
    """Riduce un canale a 4 (4096 colori) o 3 bit (512) e lo rimette a 8 bit."""
    bits = 4 if colors >= 4096 else 3
    def q(v):
        level = (v * ((1 << bits) - 1) + 127) // 255
        return level * 255 // ((1 << bits) - 1)
    return q(r), q(g), q(b)


# ---------------------------------------------------------------- .pcpict
def encode_rle(pixels, width, height):
    out = bytearray()
    for y in range(height):
        row = pixels[y * width:(y + 1) * width]
        x = 0
        while x < width:
            c = row[x]
            n = 1
            while x + n < width and row[x + n] == c and n < 0xFFFF:
                n += 1
            out += struct.pack("<HH", n, c)
            x += n
    return bytes(out)


def decode_rle(rle, width, height):
    pixels = []
    i = 0
    for _ in range(height):
        x = 0
        while x < width:
            if i + 4 > len(rle):
                raise ToolError("RLE troncato")
            n, c = struct.unpack_from("<HH", rle, i)
            i += 4
            if n <= 0 or x + n > width:
                raise ToolError("RLE non valido")
            pixels.extend([c] * n)
            x += n
    if i != len(rle):
        raise ToolError("RLE con byte in piu'")
    return pixels


def serialize_pict(pixels, width=WIDTH, height=HEIGHT, view=DEFAULT_VIEW, fade=0):
    rle = encode_rle(pixels, width, height)
    body = bytearray(PICT_MAGIC)
    body += struct.pack("<HHHBB", 1, width, height, 1, fade)
    body += struct.pack("<9d", *view)
    body += struct.pack("<I", len(rle)) + rle
    body += struct.pack("<I", zlib.crc32(bytes(body)) & 0xFFFFFFFF)
    return bytes(body), len(rle)


def parse_pict(data):
    if len(data) < 96 or data[:8] != PICT_MAGIC:
        raise ToolError("non e' un file .pcpict")
    if zlib.crc32(data[:-4]) & 0xFFFFFFFF != struct.unpack_from("<I", data, len(data) - 4)[0]:
        raise ToolError("CRC errato")
    version, width, height, flags, fade = struct.unpack_from("<HHHBB", data, 8)
    if version not in (1, 2):
        raise ToolError("versione %d non supportata" % version)
    view = struct.unpack_from("<9d", data, 16)
    at = 16 + 72
    n = struct.unpack_from("<I", data, at)[0]
    at += 4
    if flags & 2:                                    # due livelli (v2): composizione come il firmware
        back = data[at:at + n]
        m = struct.unpack_from("<I", data, at + n)[0]
        graph = data[at + n + 4:at + n + 4 + m]
        pb, pg = decode_rle(back, width, height), decode_rle(graph, width, height)
        pixels = [g if g != 0xFFFF else b for b, g in zip(pb, pg)]
    else:
        pixels = decode_rle(data[at:at + n], width, height)
    return {"width": width, "height": height, "fade": fade, "view": view, "pixels": pixels, "rle": n}


# ---------------------------------------------------------------- .pcbook
def serialize_book(picts):
    if not 1 <= len(picts) <= MAX_FRAMES:
        raise ToolError("un flipbook ha da 1 a 30 fotogrammi")
    first = parse_pict(picts[0])
    body = bytearray(BOOK_MAGIC)
    body += struct.pack("<HHHH", 1, len(picts), first["width"], first["height"])
    for k, p in enumerate(picts):
        info = parse_pict(p)
        if (info["width"], info["height"]) != (first["width"], first["height"]):
            raise ToolError("fotogramma %d: dimensione diversa" % (k + 1))
        body += struct.pack("<I", len(p)) + p
    body += struct.pack("<I", zlib.crc32(bytes(body)) & 0xFFFFFFFF)
    if len(body) > MAX_BOOK:
        raise ToolError("flipbook oltre 4 MB: ridurre i fotogrammi o i colori")
    return bytes(body)


def parse_book(data):
    if len(data) < 20 or data[:8] != BOOK_MAGIC:
        raise ToolError("non e' un flipbook .pcbook")
    if zlib.crc32(data[:-4]) & 0xFFFFFFFF != struct.unpack_from("<I", data, len(data) - 4)[0]:
        raise ToolError("CRC errato")
    version, count, width, height = struct.unpack_from("<HHHH", data, 8)
    if version != 1 or not 1 <= count <= MAX_FRAMES:
        raise ToolError("intestazione non valida")
    at, frames = 16, []
    for _ in range(count):
        n = struct.unpack_from("<I", data, at)[0]
        frames.append(data[at + 4:at + 4 + n])
        at += 4 + n
    if at != len(data) - 4:
        raise ToolError("lunghezza errata")
    return {"width": width, "height": height, "frames": frames}


# ---------------------------------------------------------------- immagini in ingresso
def read_ppm(path):
    with open(path, "rb") as f:
        data = f.read()
    parts, i = [], 0
    while len(parts) < 4:
        while data[i:i + 1].isspace():
            i += 1
        if data[i:i + 1] == b"#":
            while data[i:i + 1] not in (b"\n", b""):
                i += 1
            continue
        j = i
        while not data[j:j + 1].isspace():
            j += 1
        parts.append(data[i:j])
        i = j
    if parts[0] != b"P6" or int(parts[3]) != 255:
        raise ToolError("solo PPM P6 a 8 bit senza Pillow")
    w, h = int(parts[1]), int(parts[2])
    raw = data[i + 1:i + 1 + 3 * w * h]
    return w, h, [tuple(raw[k:k + 3]) for k in range(0, len(raw), 3)]


def resample(w, h, rgb, fit):
    """Ridimensionamento al punto piu' vicino (senza Pillow) dentro 320 x 282."""
    scale = min(WIDTH / w, HEIGHT / h) if fit == "contain" else max(WIDTH / w, HEIGHT / h)
    nw, nh = max(1, round(w * scale)), max(1, round(h * scale))
    ox, oy = (WIDTH - nw) // 2, (HEIGHT - nh) // 2
    out = [(255, 255, 255)] * (WIDTH * HEIGHT)
    for y in range(HEIGHT):
        sy = y - oy
        if not 0 <= sy < nh:
            continue
        src_y = min(h - 1, int(sy / scale))
        for x in range(WIDTH):
            sx = x - ox
            if 0 <= sx < nw:
                out[y * WIDTH + x] = rgb[src_y * w + min(w - 1, int(sx / scale))]
    return out


def load_rgb(path, fit, smooth):
    if path.lower().endswith(".ppm"):
        w, h, rgb = read_ppm(path)
        return resample(w, h, rgb, fit)
    if Image is None:
        raise ToolError("serve Pillow per %s (pip install pillow), oppure un PPM P6" % path)
    img = Image.open(path).convert("RGB")
    if smooth:
        img = img.filter(ImageFilter.MedianFilter(3))
    w, h = img.size
    scale = min(WIDTH / w, HEIGHT / h) if fit == "contain" else max(WIDTH / w, HEIGHT / h)
    nw, nh = max(1, round(w * scale)), max(1, round(h * scale))
    img = img.resize((nw, nh), Image.LANCZOS)
    canvas = Image.new("RGB", (WIDTH, HEIGHT), (255, 255, 255))
    canvas.paste(img, ((WIDTH - nw) // 2, (HEIGHT - nh) // 2))
    return list(canvas.getdata())


def to_pict(rgb, colors=4096):
    """RGB 8 bit -> .pcpict; con l'RLE oltre 1 MB riprova con 512 colori."""
    for c in ([colors, 512] if colors > 512 else [512]):
        pixels = [rgb565(*quantize(r, g, b, c)) for r, g, b in rgb]
        data, rle = serialize_pict(pixels)
        if rle <= MAX_ENCODED:
            return data
    raise ToolError("immagine troppo complessa: l'RLE supera 1 MB anche con 512 colori")


def save_png(pixels, width, height, path):
    rgb = [expand565(c) for c in pixels]
    if Image is not None and path.lower().endswith(".png"):
        img = Image.new("RGB", (width, height))
        img.putdata(rgb)
        img.save(path)
        return path
    path = os.path.splitext(path)[0] + ".ppm"
    with open(path, "wb") as f:
        f.write(b"P6\n%d %d\n255\n" % (width, height))
        f.write(bytes(v for p in rgb for v in p))
    return path


# ---------------------------------------------------------------- immagini di prova
def demo_fountain():
    """Cielo, acqua e tre archi d'acqua (disegnati qui: nessuna fotografia)."""
    px = []
    for y in range(HEIGHT):
        for x in range(WIDTH):
            if y < 170:
                r, g, b = 120 + y // 4, 170 + y // 6, 235
            else:
                r, g, b = 30, 90 + (x // 40) % 2 * 10, 120 + (y - 170) // 4
            px.append([r, g, b])
    for x0, h, w in ((40, 120, 230), (60, 90, 170), (80, 60, 110)):
        for k in range(400):
            t = k / 399
            x = x0 + w * t
            y = 230 - 4 * h * t * (1 - t)
            for dx in range(-2, 3):
                for dy in range(-2, 3):
                    xi, yi = int(x) + dx, int(y) + dy
                    if 0 <= xi < WIDTH and 0 <= yi < HEIGHT:
                        px[yi * WIDTH + xi] = [235, 245, 255]
    for x in range(30, 300):                         # bordo della vasca
        for y in range(232, 240):
            px[y * WIDTH + x] = [150, 140, 120]
    return [tuple(p) for p in px]


def demo_ball(frame, frames):
    """Una palla che vola su una parabola: un fotogramma per posizione."""
    t = frame / max(1, frames - 1)
    cx, cy = 30 + 260 * t, 240 - 200 * 4 * t * (1 - t)
    px = []
    for y in range(HEIGHT):
        for x in range(WIDTH):
            ground = y > 250
            c = (70, 150, 60) if ground else (200, 225, 250)
            if (x - cx) ** 2 + (y - cy) ** 2 <= 81:
                c = (220, 60, 40)
            px.append(c)
    return px


def demo_grid():
    px = []
    for y in range(HEIGHT):
        for x in range(WIDTH):
            c = (255, 255, 255)
            if x % 32 == 0 or y % 28 == 0:
                c = (180, 180, 200)
            px.append(c)
    return px


def write_demo(folder):
    os.makedirs(folder, exist_ok=True)
    with open(os.path.join(folder, "FONTANA.pcpict"), "wb") as f:
        f.write(to_pict(demo_fountain()))
    with open(os.path.join(folder, "GRIGLIA.pcpict"), "wb") as f:
        f.write(to_pict(demo_grid()))
    with open(os.path.join(folder, "PALLA.pcbook"), "wb") as f:
        f.write(serialize_book([to_pict(demo_ball(k, 8)) for k in range(8)]))
    return ["FONTANA.pcpict", "GRIGLIA.pcpict", "PALLA.pcbook"]


# ---------------------------------------------------------------- prove
def self_test():
    # 1) andata e ritorno di un .pcpict (RLE, CRC, V-Window)
    rgb = demo_grid()
    data = to_pict(rgb)
    info = parse_pict(data)
    assert (info["width"], info["height"]) == (WIDTH, HEIGHT) and info["view"] == DEFAULT_VIEW
    assert info["pixels"][WIDTH + 1] == rgb565(255, 255, 255) and info["pixels"][0] == rgb565(*quantize(180, 180, 200, 4096))
    # 2) quantizzazione: 4096 colori conservano 4 bit per canale
    assert quantize(255, 0, 128, 4096) == (255, 0, 136) and quantize(255, 255, 255, 512) == (255, 255, 255)
    # 3) RLE: una riga di un solo colore e' un solo blocco
    flat = [0x1234] * (WIDTH * HEIGHT)
    _, n = serialize_pict(flat)
    assert n == 4 * HEIGHT
    # 4) CRC sbagliato rifiutato
    bad = bytearray(data)
    bad[100] ^= 1
    try:
        parse_pict(bytes(bad))
        raise AssertionError("CRC non controllato")
    except ToolError:
        pass
    # 5) flipbook: 3 fotogrammi, poi la lettura
    book = serialize_book([to_pict(demo_ball(k, 3)) for k in range(3)])
    parsed = parse_book(book)
    assert len(parsed["frames"]) == 3 and parse_pict(parsed["frames"][2])["width"] == WIDTH
    try:
        serialize_book([to_pict(demo_grid())] * 31)
        raise AssertionError("31 fotogrammi accettati")
    except ToolError:
        pass
    # 6) PPM senza Pillow: ridimensionamento dentro 320 x 282 con i bordi bianchi
    small = resample(2, 1, [(255, 0, 0), (0, 0, 255)], "contain")
    assert small[0] == (255, 255, 255) and small[(HEIGHT // 2) * WIDTH + 10] == (255, 0, 0)
    # 7) la fontana di prova sta molto sotto 1 MB
    assert parse_pict(to_pict(demo_fountain()))["rle"] < MAX_ENCODED // 4
    print("pict_tool self-test: OK")
    return 0


# ---------------------------------------------------------------- comandi
def main(argv):
    args = argv[1:]
    if not args or args[0] in ("-h", "--help"):
        print(__doc__)
        return 0
    if args[0] == "--self-test":
        return self_test()
    cmd, rest = args[0], args[1:]
    out, fit, colors, smooth, inputs = None, "contain", 4096, True, []
    i = 0
    while i < len(rest):
        a = rest[i]
        if a == "-o":
            out = rest[i + 1]; i += 2; continue
        if a == "--fit":
            fit = rest[i + 1]; i += 2; continue
        if a == "--colors":
            colors = int(rest[i + 1]); i += 2; continue
        if a == "--no-smooth":
            smooth = False; i += 1; continue
        inputs.append(a); i += 1
    try:
        if cmd == "topict":
            if len(inputs) != 1 or not out:
                raise ToolError("uso: topict IN -o OUT.pcpict")
            data = to_pict(load_rgb(inputs[0], fit, smooth), colors)
            with open(out, "wb") as f:
                f.write(data)
            print("%s: %d byte" % (out, len(data)))
        elif cmd == "tobook":
            if not inputs or not out:
                raise ToolError("uso: tobook IN... -o OUT.pcbook")
            picts = []
            for p in inputs:
                if p.lower().endswith(".pcpict"):
                    with open(p, "rb") as f:
                        picts.append(f.read())
                else:
                    picts.append(to_pict(load_rgb(p, fit, smooth), colors))
            data = serialize_book(picts)
            with open(out, "wb") as f:
                f.write(data)
            print("%s: %d fotogrammi, %d byte" % (out, len(picts), len(data)))
        elif cmd == "topng":
            if len(inputs) != 1 or not out:
                raise ToolError("uso: topng IN -o OUT.png")
            with open(inputs[0], "rb") as f:
                data = f.read()
            if data[:8] == BOOK_MAGIC:
                book = parse_book(data)
                stem, ext = os.path.splitext(out)
                for k, fr in enumerate(book["frames"]):
                    p = parse_pict(fr)
                    print(save_png(p["pixels"], p["width"], p["height"], "%s_%02d%s" % (stem, k + 1, ext or ".png")))
            else:
                p = parse_pict(data)
                print(save_png(p["pixels"], p["width"], p["height"], out))
        elif cmd == "info":
            for path in inputs:
                with open(path, "rb") as f:
                    data = f.read()
                if data[:8] == BOOK_MAGIC:
                    book = parse_book(data)
                    print("%s: flipbook %dx%d, %d fotogrammi, %d byte" % (path, book["width"], book["height"], len(book["frames"]), len(data)))
                else:
                    p = parse_pict(data)
                    print("%s: immagine %dx%d, RLE %d byte, Fade %d%%" % (path, p["width"], p["height"], p["rle"], p["fade"]))
        elif cmd == "demo":
            if len(inputs) != 1:
                raise ToolError("uso: demo DIR")
            for name in write_demo(inputs[0]):
                print(os.path.join(inputs[0], name))
        else:
            raise ToolError("comando sconosciuto: %s" % cmd)
    except (ToolError, OSError) as e:
        print("errore: %s" % e, file=sys.stderr)
        return 1
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv))
