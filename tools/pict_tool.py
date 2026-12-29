#!/usr/bin/env python3
"""Immagini per Picture Plot dal PC (v1.30.0, risposta D-3 di ANALISI_FONTI_v1.30.0).

La PicoCalc non ha una fotocamera: questo strumento converte fotografie e disegni
nei formati del progetto, da copiare sulla microSD in PICOCALC/PICT.

  topict IN -o OUT.pcpict      PNG/JPEG/BMP (con Pillow) o PPM P6 -> .pcpict 320 x 282
  tobook IN... -o OUT.pcbook   da 1 a 30 immagini (o .pcpict) -> flipbook .pcbook
                               (con --step S scrive anche OUT.pcplot con il tempo T)
  video IN -o OUT.pcbook       un video (MP4, MOV, AVI, MKV... con ffmpeg) -> flipbook
                               con al piu' 30 fotogrammi e il compagno OUT.pcplot con
                               il tempo T in secondi (Start 0, Step = tempo fra due
                               fotogrammi): la colonna T di Plot List e' il tempo vero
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
  --step S, --t-start T tempo T del compagno .pcplot (tobook; video li calcola da se')

Opzioni di video (servono ffmpeg e ffprobe nel PATH; Pillow non serve):
  --start S             inizio del tratto in secondi (predefinito 0)
  --duration D          durata del tratto in secondi (predefinito: fino alla fine)
  --frames N            fotogrammi al massimo (1-30, predefinito 30)
  --every K             un fotogramma ogni K del video (predefinito: il piu' piccolo
                        K che sta nei fotogrammi; T allora e' esatto: K / fps del video)
  --fps F               in alternativa a --every: F fotogrammi al secondo
  --colors 4096|512     predefinito 512 per i video (meno byte con il rumore)
  --no-denoise          senza il filtro hqdn3d di ffmpeg contro il rumore
  --no-plot             senza il compagno .pcplot

Formati (docs/FILE_FORMATS.md): .pcpict v1 = intestazione «PCPICT\\r\\n», versione,
larghezza, altezza, flag (bit 0 V-Window), Fade, V-Window (9 double), RLE per riga
(u16 lunghezza, u16 RGB565), CRC-32; .pcbook v1 = «PCFLIPBK», versione, fotogrammi,
larghezza, altezza, per fotogramma u32 lunghezza + .pcpict, CRC-32.
Questo file non contiene codice, immagini o dati di Casio.
"""
import math
import os
import shutil
import struct
import subprocess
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
PLOT_MAGIC = b"PCPP"                         # intestazione dei file tipizzati (16 byte)
PLOT_VERSION = 2
KIND_PICTURE, KIND_BOOK = 1, 2
TIME_LIMIT = 1e10                            # come fx::pplot::validateTime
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


# ---------------------------------------------------------------- compagno .pcplot (v2)
def check_time(start, step):
    if not (-TIME_LIMIT < start < TIME_LIMIT):
        raise ToolError("Start fuori dai limiti (-1E+10 < Start < 1E+10)")
    if not (0 < step < TIME_LIMIT):
        raise ToolError("Step fuori dai limiti (0 < Step < 1E+10)")


def serialize_plot(image, kind, t_start=0.0, t_step=1.0, view=DEFAULT_VIEW):
    """Il compagno .pcplot versione 2 di un'immagine appena creata (nessun punto),
    uguale a quello che il firmware scrive con FILE > SAVE con le impostazioni
    iniziali (fx::pplot::encodeFile dentro files::encodeTypedFile)."""
    check_time(t_start, t_step)
    body = bytearray(struct.pack("<BBI", 2, kind, zlib.crc32(image) & 0xFFFFFFFF))
    # Axtrans Wind Auto, Plot Color Magenta (3), Plot Type croce (1), Sketch Color Magenta,
    # Sketch Line Normal, Grid Off, Axes On (0), Label Off
    body += bytes([0, 3, 1, 3, 0, 0, 0, 0])
    body += struct.pack("<9d", *view)
    body += struct.pack("<B2dH", 0, t_start, t_step, 0)          # Fade 0 %, T, nessun punto
    body += bytes([0, 0, 0, 0])                                  # due regressioni assenti
    body += struct.pack("<BBHB3d", 0, 0, 0, 0, -3.1, 3.1, 1.0)   # AXTRANS iniziale
    head = PLOT_MAGIC + struct.pack("<HHII", PLOT_VERSION, 0, len(body), zlib.crc32(bytes(body)) & 0xFFFFFFFF)
    return head + bytes(body)


def parse_plot(data):
    if len(data) < 16 or data[:4] != PLOT_MAGIC:
        raise ToolError("non e' un file .pcplot")
    version, flags, n, crc = struct.unpack_from("<HHII", data, 4)
    body = data[16:]
    if flags or n != len(body) or zlib.crc32(body) & 0xFFFFFFFF != crc:
        raise ToolError(".pcplot danneggiato")
    if version != 2 or body[0] != 2:
        raise ToolError(".pcplot versione %d: questo strumento legge solo la 2" % version)
    kind, image_crc = struct.unpack_from("<BI", body, 1)
    at = 6 + 8 + 72
    fade, t_start, t_step, points = struct.unpack_from("<B2dH", body, at)
    return {"kind": kind, "image_crc": image_crc, "fade": fade, "t_start": t_start, "t_step": t_step, "points": points}


def companion_path(image_path):
    return os.path.splitext(image_path)[0] + ".pcplot"


# ---------------------------------------------------------------- video (ffmpeg)
def need_ffmpeg():
    for exe in ("ffmpeg", "ffprobe"):
        if shutil.which(exe) is None:
            raise ToolError("serve %s nel PATH per i video (https://ffmpeg.org, oppure apt/brew/winget install ffmpeg)" % exe)


def parse_rate(text):
    """'30000/1001' -> 29.97; '0/0' o vuoto -> None."""
    try:
        if "/" in text:
            a, b = text.split("/", 1)
            a, b = float(a), float(b)
            return a / b if a > 0 and b > 0 else None
        v = float(text)
        return v if v > 0 else None
    except ValueError:
        return None


def probe_video(path):
    """Durata in secondi e fotogrammi al secondo del primo flusso video."""
    cmd = ["ffprobe", "-v", "error", "-select_streams", "v:0", "-show_entries",
           "stream=avg_frame_rate,r_frame_rate:format=duration", "-of", "default=noprint_wrappers=1", path]
    res = subprocess.run(cmd, capture_output=True, text=True)
    if res.returncode != 0:
        raise ToolError("ffprobe non legge %s: %s" % (path, res.stderr.strip() or "formato sconosciuto"))
    info = dict(line.split("=", 1) for line in res.stdout.splitlines() if "=" in line)
    if "avg_frame_rate" not in info and "r_frame_rate" not in info:
        raise ToolError("%s non contiene un flusso video" % path)
    fps = parse_rate(info.get("avg_frame_rate", "")) or parse_rate(info.get("r_frame_rate", ""))
    try:
        duration = float(info.get("duration", ""))
    except ValueError:
        duration = None
    return duration, fps


def plan_video(duration, fps, start=0.0, length=None, frames=MAX_FRAMES, every=None, rate=None):
    """Sceglie i fotogrammi: ritorna (filtro di scelta, fotogrammi, Step in secondi).
    Con l'fps del video noto e senza --fps prende un fotogramma ogni K del video,
    con K il piu' piccolo che sta nei fotogrammi: T e' allora esatto."""
    if not 1 <= frames <= MAX_FRAMES:
        raise ToolError("--frames va da 1 a 30")
    if start < 0:
        raise ToolError("--start non puo' essere negativo")
    span = length
    if span is None and duration is not None:
        span = max(0.0, duration - start)
    if span is not None and span <= 0:
        raise ToolError("il tratto scelto e' vuoto (--start oltre la fine del video?)")
    if rate is not None:
        if rate <= 0:
            raise ToolError("--fps deve essere positivo")
        return "fps=%r" % rate, frames, 1.0 / rate
    if fps is None:
        if every is not None:
            raise ToolError("--every vuole l'fps del video, che ffprobe non conosce: usare --fps")
        if span is None:
            raise ToolError("durata e fps del video sconosciuti: usare --fps")
        rate = frames / span
        return "fps=%r" % rate, frames, 1.0 / rate
    if every is None:
        total = int(math.floor(span * fps + 1e-6)) if span is not None else frames
        every = max(1, -(-total // frames))
    if every < 1:
        raise ToolError("--every deve essere almeno 1")
    return "select=not(mod(n\\,%d))" % every, frames, every / fps


def read_ppm_stream(data):
    """PPM P6 concatenati (l'uscita di ffmpeg -c:v ppm -f image2pipe)."""
    frames, i = [], 0
    while i < len(data):
        parts = []
        while len(parts) < 4:
            while i < len(data) and data[i:i + 1].isspace():
                i += 1
            if data[i:i + 1] == b"#":
                while i < len(data) and data[i:i + 1] != b"\n":
                    i += 1
                continue
            j = i
            while j < len(data) and not data[j:j + 1].isspace():
                j += 1
            if j == i:
                break
            parts.append(data[i:j])
            i = j
        if not parts:
            break
        if len(parts) < 4 or parts[0] != b"P6" or int(parts[3]) != 255:
            raise ToolError("uscita di ffmpeg non valida")
        w, h = int(parts[1]), int(parts[2])
        raw = data[i + 1:i + 1 + 3 * w * h]
        if len(raw) != 3 * w * h:
            raise ToolError("uscita di ffmpeg troncata")
        frames.append((w, h, [tuple(raw[k:k + 3]) for k in range(0, len(raw), 3)]))
        i += 1 + 3 * w * h
    return frames


def video_frames(path, start, length, choose, frames, fit, denoise):
    filters = [choose]
    if fit == "cover":
        filters.append("scale=%d:%d:force_original_aspect_ratio=increase:flags=lanczos,crop=%d:%d" % (WIDTH, HEIGHT, WIDTH, HEIGHT))
    else:
        filters.append("scale=%d:%d:force_original_aspect_ratio=decrease:flags=lanczos" % (WIDTH, HEIGHT))
    if denoise:
        filters.append("hqdn3d=8:6:12:9")
    cmd = ["ffmpeg", "-v", "error", "-nostdin"]
    if start:
        cmd += ["-ss", repr(start)]
    if length is not None:
        cmd += ["-t", repr(length)]                  # sull'ingresso: il tratto del video originale
    cmd += ["-i", path]
    cmd += ["-vf", ",".join(filters), "-fps_mode", "passthrough", "-frames:v", str(frames),
            "-an", "-c:v", "ppm", "-f", "image2pipe", "-"]
    res = subprocess.run(cmd, capture_output=True)
    if res.returncode != 0 and b"fps_mode" in res.stderr:
        k = cmd.index("-fps_mode")                   # ffmpeg prima della 5.1
        cmd[k:k + 2] = ["-vsync", "0"]
        res = subprocess.run(cmd, capture_output=True)
    if res.returncode != 0:
        raise ToolError("ffmpeg: %s" % (res.stderr.decode("utf-8", "replace").strip() or "errore"))
    out = read_ppm_stream(res.stdout)
    if not out:
        raise ToolError("nessun fotogramma nel tratto scelto")
    return [resample(w, h, rgb, "contain") for w, h, rgb in out]


def video_to_book(path, start=0.0, length=None, frames=MAX_FRAMES, every=None, rate=None,
                  fit="contain", colors=512, denoise=True):
    need_ffmpeg()
    duration, fps = probe_video(path)
    choose, frames, step = plan_video(duration, fps, start, length, frames, every, rate)
    rgbs = video_frames(path, start, length, choose, frames, fit, denoise)
    picts = [to_pict(rgb, colors) for rgb in rgbs]
    try:
        book = serialize_book(picts)
    except ToolError as e:
        if "4 MB" in str(e):
            raise ToolError("flipbook oltre 4 MB con %d fotogrammi: usare --frames con meno "
                            "fotogrammi, --colors 512 o un tratto meno mosso" % len(picts))
        raise
    return book, len(picts), step, fps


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
    # 8) compagno .pcplot: stesso tempo T, CRC dell'immagine, intestazione dei file tipizzati
    plot = serialize_plot(book, KIND_BOOK, 0.0, 0.1)
    info = parse_plot(plot)
    assert info["kind"] == KIND_BOOK and info["t_step"] == 0.1 and info["points"] == 0
    assert info["image_crc"] == zlib.crc32(book) & 0xFFFFFFFF and len(plot) == 16 + 6 + 8 + 72 + 19 + 4 + 29
    for bad_start, bad_step in ((0.0, 0.0), (0.0, -1.0), (2e10, 1.0)):
        try:
            serialize_plot(book, KIND_BOOK, bad_start, bad_step)
            raise AssertionError("tempo non controllato")
        except ToolError:
            pass
    # 9) scelta dei fotogrammi di un video: un fotogramma ogni K, T esatto
    sel, n, step = plan_video(10.0, 30.0)                       # 300 fotogrammi -> uno ogni 10
    assert sel.endswith("10))") and n == 30 and abs(step - 1 / 3) < 1e-12
    sel, n, step = plan_video(10.0, 30.0, start=8.0)            # 2 s = 60 fotogrammi -> uno ogni 2
    assert sel.endswith("2))") and abs(step - 2 / 30) < 1e-12
    sel, n, step = plan_video(0.5, 30.0)                        # 15 fotogrammi: tutti
    assert sel.endswith("1))") and abs(step - 1 / 30) < 1e-12
    sel, n, step = plan_video(10.0, 25.0, frames=10, rate=4.0)  # --fps
    assert sel == "fps=4.0" and n == 10 and step == 0.25
    sel, n, step = plan_video(6.0, None)                        # fps sconosciuto: 30 nel tratto
    assert sel == "fps=5.0" and step == 0.2
    assert abs(parse_rate("30000/1001") - 29.97002997) < 1e-6 and parse_rate("0/0") is None
    for bad in ({"frames": 31}, {"start": -1.0}, {"start": 12.0}, {"rate": 0.0}):
        try:
            plan_video(10.0, 30.0, **bad)
            raise AssertionError("scelta non controllata: %r" % bad)
        except ToolError:
            pass
    # 10) PPM concatenati come li scrive ffmpeg
    two = b"P6\n2 1\n255\n" + bytes([255, 0, 0, 0, 0, 255]) + b"P6 1 1 255\n" + bytes([1, 2, 3])
    fr = read_ppm_stream(two)
    assert [(w, h) for w, h, _ in fr] == [(2, 1), (1, 1)] and fr[1][2] == [(1, 2, 3)]
    # 11) un video vero, se ffmpeg c'e': 2 s a 25 fps -> uno ogni 2, Step 0,08 s
    if shutil.which("ffmpeg") and shutil.which("ffprobe"):
        import tempfile
        with tempfile.TemporaryDirectory() as tmp:
            clip = os.path.join(tmp, "clip.mkv")
            subprocess.run(["ffmpeg", "-v", "error", "-nostdin", "-f", "lavfi", "-i", "testsrc2=size=640x360:rate=25",
                            "-t", "2", "-c:v", "ffv1", clip], check=True)
            book2, n, step, fps = video_to_book(clip)
            assert n == 25 and abs(step - 0.08) < 1e-12 and abs(fps - 25) < 1e-9
            parsed = parse_book(book2)
            assert len(parsed["frames"]) == 25 and parse_pict(parsed["frames"][0])["width"] == WIDTH
            book3, n, step, _ = video_to_book(clip, start=1.0, frames=5, fit="cover")
            assert n == 5 and abs(step - 0.2) < 1e-12
            # un tratto: 1,5 s dal secondo 0,4 = 37 fotogrammi -> uno ogni 2, 19 fotogrammi
            book4, n, step, _ = video_to_book(clip, start=0.4, length=1.5)
            assert n == 19 and abs(step - 0.08) < 1e-12 and len(parse_book(book4)["frames"]) == 19
            book5, n, step, _ = video_to_book(clip, length=1.0, rate=5.0)
            assert n == 5 and step == 0.2
        print("pict_tool self-test: video con ffmpeg OK")
    else:
        print("pict_tool self-test: ffmpeg assente, prova del video saltata")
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
    out, fit, colors, smooth, inputs = None, "contain", None, True, []
    opts = {"start": 0.0, "duration": None, "frames": MAX_FRAMES, "every": None, "fps": None,
            "step": None, "t_start": 0.0, "denoise": True, "plot": True}
    numeric = {"--start": ("start", float), "--duration": ("duration", float), "--frames": ("frames", int),
               "--every": ("every", int), "--fps": ("fps", float), "--step": ("step", float), "--t-start": ("t_start", float)}
    try:
        i = 0
        while i < len(rest):
            a = rest[i]
            if a in ("-o", "--fit", "--colors") or a in numeric:
                if i + 1 >= len(rest):
                    raise ToolError("manca il valore di %s" % a)
                v = rest[i + 1]
                if a == "-o":
                    out = v
                elif a == "--fit":
                    if v not in ("contain", "cover"):
                        raise ToolError("--fit vale contain o cover")
                    fit = v
                elif a == "--colors":
                    colors = int(v)
                    if colors not in (4096, 512):
                        raise ToolError("--colors vale 4096 o 512")
                else:
                    key, conv = numeric[a]
                    try:
                        opts[key] = conv(v)
                    except ValueError:
                        raise ToolError("valore non valido per %s: %s" % (a, v))
                i += 2
                continue
            if a == "--no-smooth":
                smooth = False; i += 1; continue
            if a == "--no-denoise":
                opts["denoise"] = False; i += 1; continue
            if a == "--no-plot":
                opts["plot"] = False; i += 1; continue
            if a.startswith("--"):
                raise ToolError("opzione sconosciuta: %s" % a)
            inputs.append(a); i += 1
    except ToolError as e:
        print("errore: %s" % e, file=sys.stderr)
        return 1
    try:
        if cmd == "topict":
            if len(inputs) != 1 or not out:
                raise ToolError("uso: topict IN -o OUT.pcpict")
            data = to_pict(load_rgb(inputs[0], fit, smooth), colors or 4096)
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
                    picts.append(to_pict(load_rgb(p, fit, smooth), colors or 4096))
            data = serialize_book(picts)
            plot = serialize_plot(data, KIND_BOOK, opts["t_start"], opts["step"]) if opts["step"] is not None else None
            with open(out, "wb") as f:
                f.write(data)
            print("%s: %d fotogrammi, %d byte" % (out, len(picts), len(data)))
            if plot is not None:
                with open(companion_path(out), "wb") as f:
                    f.write(plot)
                print("%s: tempo T Start %g, Step %g" % (companion_path(out), opts["t_start"], opts["step"]))
        elif cmd == "video":
            if len(inputs) != 1 or not out:
                raise ToolError("uso: video IN -o OUT.pcbook [--start S] [--duration D] [--frames N] [--every K | --fps F]")
            if opts["every"] is not None and opts["fps"] is not None:
                raise ToolError("--every e --fps non vanno insieme")
            book, n, step, fps = video_to_book(inputs[0], opts["start"], opts["duration"], opts["frames"], opts["every"],
                                               opts["fps"], fit, colors or 512, opts["denoise"])
            with open(out, "wb") as f:
                f.write(book)
            src = ("%.3f fps" % fps) if fps else "fps sconosciuto"
            print("%s: %d fotogrammi, %d byte (video %s, un fotogramma ogni %.6g s)" % (out, n, len(book), src, step))
            if opts["plot"]:
                plot = serialize_plot(book, KIND_BOOK, opts["t_start"], step)
                with open(companion_path(out), "wb") as f:
                    f.write(plot)
                print("%s: tempo T Start %g s, Step %.6g s (Plot List mostra T in secondi)" %
                      (companion_path(out), opts["t_start"], step))
            print("copiare i due file nella stessa cartella di PICOCALC/PICT sulla microSD")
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
