"""
generate_models.py
------------------
Offline helper tool (NOT part of the C++ program).

It writes the simple low-poly .obj / .mtl models and the .jpg / .png textures
that the haunted house loads at run time with the Lab 4 Model class (Assimp).
Every model is built from boxes, cylinders and spheres, so it stays low-poly.

Run it again only if you want to rebuild the models:
    python tools/generate_models.py
(run from the HauntedHouse folder; needs Python 3 + Pillow)

You can replace any generated model with a downloaded one: keep the same
file name (for example models/living_sofa/living_sofa.obj) and the C++ code
does not need to change.
"""

import math
import os
import random

from PIL import Image, ImageDraw, ImageFilter, ImageOps

ROOT = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
MODEL_DIR = os.path.join(ROOT, "models")
TEX_DIR = os.path.join(MODEL_DIR, "textures")


# =====================================================================
# 1. TEXTURES
# =====================================================================

def clamp(v):
    return max(0, min(255, int(v)))


def noise_layer(size, sigma=40, blur=0):
    img = Image.effect_noise(size, sigma)
    if blur:
        img = img.filter(ImageFilter.GaussianBlur(blur))
    return img


def add_noise(img, amount=0.15, sigma=60, blur=0):
    gray = noise_layer(img.size, sigma, blur).convert("RGB")
    return Image.blend(img, ImageOps.autocontrast(gray), amount)


def add_stains(img, count, color, max_radius, strength=0.55, seed=1, drips=False):
    """Dark blurred blobs (water damage / dirt)."""
    rnd = random.Random(seed)
    w, h = img.size
    mask = Image.new("L", img.size, 0)
    d = ImageDraw.Draw(mask)
    for _ in range(count):
        r = rnd.randint(max_radius // 3, max_radius)
        x = rnd.randint(0, w)
        y = rnd.randint(0, h)
        d.ellipse([x - r, y - r * 0.8, x + r, y + r * 0.8], fill=rnd.randint(90, 200))
        if drips:
            for _ in range(rnd.randint(1, 3)):
                dx = x + rnd.randint(-r // 2, r // 2)
                d.line([dx, y, dx + rnd.randint(-4, 4), y + rnd.randint(40, 160)],
                       fill=rnd.randint(80, 160), width=rnd.randint(2, 5))
    mask = mask.filter(ImageFilter.GaussianBlur(max(2, max_radius // 4)))
    mask = mask.point(lambda v: int(v * strength))
    dark = Image.new("RGB", img.size, color)
    return Image.composite(dark, img, mask)


def add_cracks(img, count, color, seed=2, length=60):
    rnd = random.Random(seed)
    d = ImageDraw.Draw(img)
    w, h = img.size
    for _ in range(count):
        x, y = rnd.randint(0, w), rnd.randint(0, h)
        angle = rnd.uniform(0, 2 * math.pi)
        for _ in range(length):
            angle += rnd.uniform(-0.6, 0.6)
            nx, ny = x + math.cos(angle) * 3, y + math.sin(angle) * 3
            d.line([x, y, nx, ny], fill=color, width=1)
            x, y = nx, ny
    return img


def wood(size, dark, light, plank_count, seed, gap=True, vertical=False):
    """Wood grain like Lab 5's makeContainerTexture(), but saved as an image."""
    rnd = random.Random(seed)
    w, h = size
    img = Image.new("RGB", size)
    px = img.load()
    plank_size = (w if vertical else h) // plank_count
    plank_shade = [rnd.uniform(0.75, 1.15) for _ in range(plank_count + 1)]
    plank_phase = [rnd.uniform(0, 50) for _ in range(plank_count + 1)]
    joints = [rnd.randint(0, w) for _ in range(plank_count + 1)]
    for y in range(h):
        for x in range(w):
            a, b = (x, y) if not vertical else (y, x)   # a = along the plank, b = across
            plank = b // plank_size
            grain = 0.5 + 0.5 * math.sin(b * 0.35 + plank_phase[plank] + 3.0 * math.sin(a * 0.013 + plank))
            grain = grain ** 2
            t = grain * 0.6 + 0.4 * ((a * 7 + b * 13) % 17) / 17.0 * 0.3
            shade = plank_shade[plank]
            c = [(dark[i] + (light[i] - dark[i]) * t) * shade for i in range(3)]
            if gap and (b % plank_size < 2 or abs(a - joints[plank]) < 2):
                c = [v * 0.35 for v in c]
            px[x, y] = (clamp(c[0]), clamp(c[1]), clamp(c[2]))
    img = add_noise(img, 0.12, 50)
    return img


def save(img, name):
    img.save(os.path.join(TEX_DIR, name), quality=88)


def make_textures():
    os.makedirs(TEX_DIR, exist_ok=True)

    # ---- specular maps (grey = how shiny, like Lab 5's specular map) ----
    for name, value in (("spec_low.png", 18), ("spec_mid.png", 70), ("spec_high.png", 190)):
        Image.new("RGB", (16, 16), (value, value, value)).save(os.path.join(TEX_DIR, name))

    # ---- floors ----
    floor = wood((512, 512), (52, 34, 20), (110, 76, 46), 8, seed=11)
    floor = add_stains(floor, 14, (25, 18, 12), 70, 0.6, seed=12)
    floor = add_cracks(floor, 10, (150, 125, 95), seed=13, length=25)   # scratches
    save(floor, "floor_planks.jpg")

    floor2 = wood((512, 512), (48, 44, 40), (100, 92, 80), 8, seed=21)
    floor2 = add_stains(floor2, 16, (22, 20, 18), 70, 0.65, seed=22)
    save(floor2, "floor_grey_planks.jpg")

    # ---- walls ----
    wall = Image.new("RGB", (512, 512), (70, 76, 62))
    d = ImageDraw.Draw(wall)
    for x in range(0, 512, 64):
        d.rectangle([x + 28, 0, x + 36, 512], fill=(80, 86, 70))
    for cy in range(0, 512 + 96, 96):
        for cx in range(0, 512 + 64, 64):
            ox = 32 if (cy // 96) % 2 else 0
            px_, py_ = cx + ox - 32, cy
            d.polygon([(px_, py_ - 26), (px_ + 16, py_), (px_, py_ + 26), (px_ - 16, py_)],
                      outline=(98, 102, 82), fill=(76, 82, 66))
            d.ellipse([px_ - 4, py_ - 4, px_ + 4, py_ + 4], fill=(100, 96, 72))
    wall = add_noise(wall, 0.12, 60)
    wall = add_stains(wall, 10, (40, 32, 20), 90, 0.75, seed=31, drips=True)
    wall = add_cracks(wall, 6, (45, 40, 32), seed=32)
    save(wall, "wallpaper_living.jpg")

    wall2 = Image.new("RGB", (512, 512), (104, 80, 82))
    d = ImageDraw.Draw(wall2)
    for x in range(0, 512, 32):
        d.rectangle([x, 0, x + 3, 512], fill=(120, 96, 96))
        d.rectangle([x + 14, 0, x + 15, 512], fill=(88, 66, 68))
    for cy in range(24, 512, 64):
        for cx in range(16, 512, 64):
            d.ellipse([cx - 6, cy - 9, cx + 6, cy + 9], outline=(124, 98, 92))
    wall2 = add_noise(wall2, 0.12, 60)
    wall2 = add_stains(wall2, 12, (45, 30, 28), 90, 0.75, seed=41, drips=True)
    peel = Image.new("L", wall2.size, 0)
    pd = ImageDraw.Draw(peel)
    rnd = random.Random(42)
    for _ in range(5):                                   # peeled paper patches
        x, y = rnd.randint(0, 480), rnd.randint(0, 480)
        pd.polygon([(x, y), (x + rnd.randint(20, 60), y + rnd.randint(-10, 20)),
                    (x + rnd.randint(10, 50), y + rnd.randint(30, 70)), (x - 10, y + 40)], fill=255)
    wall2 = Image.composite(Image.new("RGB", wall2.size, (128, 120, 104)), wall2, peel)
    save(wall2, "wallpaper_bedroom.jpg")

    ceiling = Image.new("RGB", (256, 256), (96, 94, 90))
    ceiling = add_noise(ceiling, 0.2, 70, blur=1)
    ceiling = add_stains(ceiling, 6, (50, 44, 36), 60, 0.7, seed=51)
    ceiling = add_cracks(ceiling, 5, (55, 52, 48), seed=52)
    save(ceiling, "ceiling_plaster.jpg")

    void = add_noise(Image.new("RGB", (64, 64), (6, 5, 5)), 0.05, 30)
    save(void, "black_void.jpg")

    # ---- wood for furniture ----
    save(wood((256, 256), (34, 20, 12), (78, 48, 28), 4, seed=61, gap=False, vertical=True), "wood_dark.jpg")
    old = wood((256, 256), (64, 50, 38), (124, 104, 82), 4, seed=62, vertical=True)
    save(add_stains(old, 6, (30, 24, 18), 40, 0.6, seed=63), "wood_old.jpg")

    # ---- fabrics ----
    def fabric(base, seed, stripes=None, checks=None):
        img = Image.new("RGB", (256, 256), base)
        d = ImageDraw.Draw(img)
        for i in range(0, 256, 2):                       # weave
            d.line([i, 0, i, 256], fill=tuple(clamp(c * 0.92) for c in base))
        if stripes:
            for x in range(0, 256, stripes[0]):
                d.rectangle([x, 0, x + stripes[1], 256], fill=stripes[2])
        if checks:
            for i in range(0, 256, checks[0]):
                d.rectangle([i, 0, i + checks[1], 256], fill=checks[2])
                d.rectangle([0, i, 256, i + checks[1]], fill=checks[2])
        img = add_noise(img, 0.15, 60)
        return add_stains(img, 6, tuple(clamp(c * 0.4) for c in base), 45, 0.6, seed=seed)

    save(fabric((92, 30, 30), 71, stripes=(32, 3, (70, 22, 22))), "fabric_sofa.jpg")
    save(fabric((150, 146, 132), 72), "fabric_sheets.jpg")
    save(fabric((52, 62, 46), 73, checks=(42, 4, (40, 46, 36))), "fabric_blanket.jpg")
    save(fabric((46, 40, 52), 74, stripes=(18, 6, (36, 30, 42))), "curtain.jpg")
    save(fabric((104, 90, 64), 75), "coat.jpg")
    save(fabric((56, 66, 96), 76, stripes=(4, 1, (46, 54, 80))), "jeans.jpg")
    save(fabric((96, 22, 30), 77, checks=(24, 2, (150, 140, 130))), "doll_dress.jpg")

    # ---- metals ----
    metal = add_noise(Image.new("RGB", (128, 128), (58, 58, 60)), 0.25, 60)
    save(add_stains(metal, 8, (90, 50, 24), 20, 0.7, seed=81), "metal_dark.jpg")
    brass = add_noise(Image.new("RGB", (128, 128), (128, 100, 52)), 0.2, 60)
    save(add_stains(brass, 8, (50, 60, 40), 20, 0.6, seed=82), "brass.jpg")

    # ---- small details ----
    shade = add_noise(Image.new("RGB", (256, 256), (176, 150, 96)), 0.15, 50)
    save(add_stains(shade, 6, (96, 70, 30), 50, 0.6, seed=91), "lampshade.jpg")
    save(add_noise(Image.new("RGB", (64, 64), (140, 100, 84)), 0.1, 30), "skin.jpg")
    save(add_noise(Image.new("RGB", (64, 64), (34, 24, 18)), 0.2, 50), "hair.jpg")
    save(add_noise(Image.new("RGB", (64, 64), (18, 16, 16)), 0.15, 40), "black_plastic.jpg")
    wax = add_noise(Image.new("RGB", (128, 128), (214, 204, 178)), 0.1, 40)
    save(add_stains(wax, 5, (150, 130, 100), 20, 0.5, seed=92, drips=True), "candle_wax.jpg")

    paper = Image.new("RGB", (256, 256), (186, 170, 130))
    d = ImageDraw.Draw(paper)
    rnd = random.Random(93)
    for y in range(30, 230, 14):                         # scribbled lines of text
        x = 24
        while x < 220:
            wlen = rnd.randint(8, 30)
            d.line([x, y, x + wlen, y + rnd.randint(-1, 1)], fill=(70, 50, 40), width=2)
            x += wlen + rnd.randint(4, 10)
    paper = add_stains(add_noise(paper, 0.1, 40), 5, (110, 80, 40), 40, 0.6, seed=94)
    save(paper, "paper_old.jpg")

    # book spines: coloured vertical bands
    books = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(books)
    colors = [(90, 26, 24), (36, 56, 38), (60, 44, 28), (32, 36, 62), (84, 70, 44), (50, 20, 40)]
    x, i = 0, 0
    while x < 256:
        bw = 26 + (i * 7) % 12
        c = colors[i % len(colors)]
        d.rectangle([x, 0, x + bw, 256], fill=c)
        d.rectangle([x, 40, x + bw, 44], fill=(150, 124, 60))
        d.rectangle([x, 210, x + bw, 214], fill=(150, 124, 60))
        d.line([x, 0, x, 256], fill=(15, 10, 8), width=2)
        x += bw
        i += 1
    save(add_stains(add_noise(books, 0.15, 50), 6, (30, 25, 20), 40, 0.6, seed=95), "book_spines.jpg")

    # ---- creepy portrait for the painting ----
    art = Image.new("RGB", (256, 320), (40, 28, 20))
    art = add_noise(art, 0.2, 50, blur=2)
    d = ImageDraw.Draw(art)
    d.polygon([(20, 320), (60, 200), (128, 180), (196, 200), (236, 320)], fill=(18, 14, 14))  # dark dress
    d.rectangle([110, 160, 146, 200], fill=(150, 140, 120))                                     # neck
    d.ellipse([78, 60, 178, 190], fill=(176, 166, 146))                                         # pale face
    d.ellipse([70, 40, 186, 120], fill=(24, 16, 12))                                            # hair
    d.ellipse([90, 80, 166, 190], fill=(176, 166, 146))
    d.ellipse([100, 110, 124, 132], fill=(6, 4, 4))                                             # hollow eyes
    d.ellipse([132, 110, 156, 132], fill=(6, 4, 4))
    d.ellipse([109, 117, 115, 123], fill=(150, 20, 20))                                         # red pupils
    d.ellipse([141, 117, 147, 123], fill=(150, 20, 20))
    d.line([112, 160, 144, 160], fill=(70, 20, 20), width=3)                                    # thin mouth
    art = add_cracks(art, 14, (12, 10, 8), seed=101, length=40)                                 # cracked varnish
    save(add_stains(art, 5, (20, 14, 8), 60, 0.6, seed=102), "painting_portrait.jpg")

    # ---- old TV ----
    screen = noise_layer((256, 256), 80).convert("RGB")
    screen = ImageOps.colorize(screen.convert("L"), (20, 26, 30), (170, 190, 196))
    d = ImageDraw.Draw(screen)
    for y in range(0, 256, 4):
        d.line([0, y, 256, y], fill=(14, 18, 22))
    save(screen, "tv_screen.jpg")
    save(wood((256, 256), (44, 30, 20), (70, 50, 34), 3, seed=111, gap=False), "tv_veneer.jpg")

    # ---- clock face ----
    face = Image.new("RGB", (256, 256), (40, 28, 18))
    d = ImageDraw.Draw(face)
    d.ellipse([4, 4, 252, 252], fill=(196, 180, 140))
    for i in range(12):
        a = i / 12 * 2 * math.pi
        x0, y0 = 128 + math.sin(a) * 104, 128 - math.cos(a) * 104
        x1, y1 = 128 + math.sin(a) * 118, 128 - math.cos(a) * 118
        d.line([x0, y0, x1, y1], fill=(30, 20, 16), width=6 if i % 3 == 0 else 3)
    d.line([128, 128, 128 + 50, 128 + 30], fill=(20, 14, 10), width=6)    # hour hand
    d.line([128, 128, 128 - 20, 128 - 90], fill=(20, 14, 10), width=4)    # minute hand
    d.ellipse([120, 120, 136, 136], fill=(20, 14, 10))
    face = add_stains(add_noise(face, 0.1, 40), 5, (90, 70, 40), 40, 0.6, seed=121)
    save(face, "clock_face.jpg")

    # ---- night window ----
    night = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(night)
    for y in range(256):
        t = y / 255
        d.line([0, y, 256, y], fill=(clamp(20 + 30 * (1 - t)), clamp(30 + 40 * (1 - t)), clamp(60 + 60 * (1 - t))))
    d.ellipse([160, 30, 210, 80], fill=(210, 220, 230))                      # moon
    rnd = random.Random(131)
    for _ in range(9):                                                       # bare tree branches
        x, y = rnd.randint(0, 256), 256
        angle = -math.pi / 2 + rnd.uniform(-0.4, 0.4)
        width = 6
        for _ in range(30):
            nx, ny = x + math.cos(angle) * 8, y + math.sin(angle) * 8
            d.line([x, y, nx, ny], fill=(8, 10, 16), width=max(1, int(width)))
            x, y = nx, ny
            angle += rnd.uniform(-0.35, 0.35)
            width *= 0.92
    night = add_noise(night, 0.08, 40)
    save(night, "window_night.jpg")
    save(add_cracks(night.copy(), 8, (200, 210, 220), seed=132, length=30), "window_night_cracked.jpg")

    # ---- mirror glass ----
    mirror = Image.new("RGB", (256, 256))
    d = ImageDraw.Draw(mirror)
    for y in range(256):
        t = y / 255
        d.line([0, y, 256, y], fill=(clamp(70 + 50 * t), clamp(80 + 50 * t), clamp(90 + 50 * t)))
    for i in range(6):
        d.line([i * 50, 0, i * 50 + 120, 256], fill=(150, 160, 170), width=6)
    mirror = mirror.filter(ImageFilter.GaussianBlur(4))
    mirror = add_stains(mirror, 8, (30, 30, 30), 40, 0.6, seed=141)
    save(add_cracks(mirror, 3, (220, 230, 235), seed=142, length=50), "mirror_glass.jpg")

    # ---- rug ----
    rug = Image.new("RGB", (256, 256), (90, 30, 26))
    d = ImageDraw.Draw(rug)
    d.rectangle([10, 10, 245, 245], outline=(150, 120, 70), width=8)
    d.rectangle([28, 28, 227, 227], outline=(40, 36, 60), width=6)
    d.polygon([(128, 50), (206, 128), (128, 206), (50, 128)], outline=(150, 120, 70), fill=(64, 24, 24))
    d.ellipse([104, 104, 152, 152], fill=(40, 36, 60))
    rug = add_stains(add_noise(rug, 0.2, 60), 8, (30, 20, 16), 50, 0.7, seed=151)
    save(rug, "rug.jpg")

    # ---- porcelain doll face (face is drawn around u = 0.75, see sphere()) ----
    doll = Image.new("RGB", (256, 128), (222, 206, 192))
    d = ImageDraw.Draw(doll)
    d.ellipse([173, 46, 187, 62], fill=(10, 8, 8))           # eyes (u ~ 0.70 and 0.80)
    d.ellipse([197, 46, 211, 62], fill=(10, 8, 8))
    d.ellipse([178, 51, 182, 55], fill=(200, 200, 210))
    d.ellipse([202, 51, 206, 55], fill=(200, 200, 210))
    d.ellipse([186, 74, 198, 80], fill=(150, 20, 30))         # small red mouth
    d.ellipse([168, 64, 178, 72], fill=(220, 160, 160))       # cheeks
    d.ellipse([206, 64, 216, 72], fill=(220, 160, 160))
    doll = add_cracks(doll, 4, (120, 110, 100), seed=161, length=20)
    save(add_noise(doll, 0.06, 30), "doll_face.jpg")


# =====================================================================
# 2. GEOMETRY HELPERS (boxes, cylinders, spheres)
# =====================================================================
# A face is (material, [(position, uv, normal), ...]) with 3 or 4 corners
# listed counter-clockwise when seen from the outside.

def sub(a, b): return (a[0] - b[0], a[1] - b[1], a[2] - b[2])
def dot(a, b): return a[0] * b[0] + a[1] * b[1] + a[2] * b[2]
def cross(a, b): return (a[1] * b[2] - a[2] * b[1], a[2] * b[0] - a[0] * b[2], a[0] * b[1] - a[1] * b[0])


def normalize(a):
    l = math.sqrt(dot(a, a)) or 1.0
    return (a[0] / l, a[1] / l, a[2] / l)


def quad(faces, mat, p0, p1, p2, p3, tile=1.0, uv=None, normals=None, uoff=0.0, voff=0.0):
    pts = [p0, p1, p2, p3]
    if uv is None:                       # planar mapping: 1 texture repeat per (1/tile) metres
        ua = normalize(sub(p1, p0))
        va = normalize(sub(p3, p0))
        uv = [(dot(sub(p, p0), ua) * tile + uoff, dot(sub(p, p0), va) * tile + voff) for p in pts]
    n = normalize(cross(sub(p1, p0), sub(p3, p0)))
    if normals is None:
        normals = [n, n, n, n]
    faces.append((mat, [(pts[i], uv[i], normals[i]) for i in range(4)]))


def box(faces, mat, x0, y0, z0, x1, y1, z1, tile=1.0, uoff=0.0, voff=0.0, skip=()):
    if "front" not in skip:
        quad(faces, mat, (x0, y0, z1), (x1, y0, z1), (x1, y1, z1), (x0, y1, z1), tile, uoff=uoff, voff=voff)
    if "back" not in skip:
        quad(faces, mat, (x1, y0, z0), (x0, y0, z0), (x0, y1, z0), (x1, y1, z0), tile, uoff=uoff, voff=voff)
    if "right" not in skip:
        quad(faces, mat, (x1, y0, z1), (x1, y0, z0), (x1, y1, z0), (x1, y1, z1), tile, uoff=uoff, voff=voff)
    if "left" not in skip:
        quad(faces, mat, (x0, y0, z0), (x0, y0, z1), (x0, y1, z1), (x0, y1, z0), tile, uoff=uoff, voff=voff)
    if "top" not in skip:
        quad(faces, mat, (x0, y1, z1), (x1, y1, z1), (x1, y1, z0), (x0, y1, z0), tile, uoff=uoff, voff=voff)
    if "bottom" not in skip:
        quad(faces, mat, (x0, y0, z0), (x1, y0, z0), (x1, y0, z1), (x0, y0, z1), tile, uoff=uoff, voff=voff)


def picture(faces, mat, x0, y0, x1, y1, z):
    """A flat rectangle facing +z that shows the whole texture once (paintings, screens...)."""
    quad(faces, mat, (x0, y0, z), (x1, y0, z), (x1, y1, z), (x0, y1, z), uv=[(0, 0), (1, 0), (1, 1), (0, 1)])


def frustum_y(faces, mat, cx, cz, r0, r1, y0, y1, seg=12, caps=True, tile=1.0):
    """Cylinder (r0 == r1) or cone piece (r0 != r1) standing along the y axis."""
    slope = (r0 - r1) / max(y1 - y0, 1e-6)
    for i in range(seg):
        a0 = 2 * math.pi * i / seg
        a1 = 2 * math.pi * (i + 1) / seg
        c0, s0, c1, s1 = math.cos(a0), math.sin(a0), math.cos(a1), math.sin(a1)
        n0 = normalize((c0, slope, s0))
        n1 = normalize((c1, slope, s1))
        u0 = (1 - i / seg) * tile * 2
        u1 = (1 - (i + 1) / seg) * tile * 2
        quad(faces, mat,
             (cx + r0 * c1, y0, cz + r0 * s1), (cx + r0 * c0, y0, cz + r0 * s0),
             (cx + r1 * c0, y1, cz + r1 * s0), (cx + r1 * c1, y1, cz + r1 * s1),
             uv=[(u1, 0), (u0, 0), (u0, (y1 - y0) * tile), (u1, (y1 - y0) * tile)],
             normals=[n1, n0, n0, n1])
        if caps:
            # top cap (normal up) and bottom cap (normal down), as triangle fans
            faces.append((mat, [((cx, y1, cz), (0.5, 0.5), (0, 1, 0)),
                                ((cx + r1 * c1, y1, cz + r1 * s1), (0.5 + c1 / 2, 0.5 - s1 / 2), (0, 1, 0)),
                                ((cx + r1 * c0, y1, cz + r1 * s0), (0.5 + c0 / 2, 0.5 - s0 / 2), (0, 1, 0))]))
            faces.append((mat, [((cx, y0, cz), (0.5, 0.5), (0, -1, 0)),
                                ((cx + r0 * c0, y0, cz + r0 * s0), (0.5 + c0 / 2, 0.5 + s0 / 2), (0, -1, 0)),
                                ((cx + r0 * c1, y0, cz + r0 * s1), (0.5 + c1 / 2, 0.5 + s1 / 2), (0, -1, 0))]))


def cylinder_z(faces, mat, cx, cy, r, z0, z1, seg=16, front_mat=None):
    """Round disc/cylinder lying along the z axis (clock faces). The front cap shows its texture once."""
    front_mat = front_mat or mat
    for i in range(seg):
        a0 = 2 * math.pi * i / seg
        a1 = 2 * math.pi * (i + 1) / seg
        c0, s0, c1, s1 = math.cos(a0), math.sin(a0), math.cos(a1), math.sin(a1)
        quad(faces, mat,
             (cx + r * c0, cy + r * s0, z0), (cx + r * c1, cy + r * s1, z0),
             (cx + r * c1, cy + r * s1, z1), (cx + r * c0, cy + r * s0, z1),
             normals=[(c0, s0, 0), (c1, s1, 0), (c1, s1, 0), (c0, s0, 0)])
        faces.append((front_mat, [((cx, cy, z1), (0.5, 0.5), (0, 0, 1)),
                                  ((cx + r * c0, cy + r * s0, z1), (0.5 + c0 / 2, 0.5 + s0 / 2), (0, 0, 1)),
                                  ((cx + r * c1, cy + r * s1, z1), (0.5 + c1 / 2, 0.5 + s1 / 2), (0, 0, 1))]))
        faces.append((mat, [((cx, cy, z0), (0.5, 0.5), (0, 0, -1)),
                            ((cx + r * c1, cy + r * s1, z0), (0.5, 0.5), (0, 0, -1)),
                            ((cx + r * c0, cy + r * s0, z0), (0.5, 0.5), (0, 0, -1))]))


def sphere(faces, mat, cx, cy, cz, r, seg=16, rings=10, sy=1.0):
    """UV sphere. Texture u = 0.75 looks towards +z (the front)."""
    def point(ring, s):
        phi = math.pi * ring / rings
        theta = 2 * math.pi * s / seg
        n = (math.sin(phi) * math.cos(theta), math.cos(phi), math.sin(phi) * math.sin(theta))
        p = (cx + r * n[0], cy + r * n[1] * sy, cz + r * n[2])
        return p, (1 - s / seg, 1 - ring / rings), n
    for ring in range(rings):
        for s in range(seg):
            a = point(ring + 1, s + 1)
            b = point(ring + 1, s)
            c = point(ring, s)
            d = point(ring, s + 1)
            faces.append((mat, [a, b, c, d]))


def flip(faces_part):
    """Same faces seen from the other side (used for the open lamp shade)."""
    out = []
    for mat, verts in faces_part:
        out.append((mat, [(p, uv, (-n[0], -n[1], -n[2])) for p, uv, n in reversed(verts)]))
    return out


def transform(faces_part, rot_x=0.0, rot_y=0.0, rot_z=0.0, move=(0, 0, 0), pivot=(0, 0, 0)):
    """Rotate (degrees, order x -> y -> z) around a pivot, then move."""
    def rot(v, about_pivot):
        x, y, z = v
        if about_pivot:
            x, y, z = x - pivot[0], y - pivot[1], z - pivot[2]
        a = math.radians(rot_x)
        y, z = y * math.cos(a) - z * math.sin(a), y * math.sin(a) + z * math.cos(a)
        a = math.radians(rot_y)
        x, z = x * math.cos(a) + z * math.sin(a), -x * math.sin(a) + z * math.cos(a)
        a = math.radians(rot_z)
        x, y = x * math.cos(a) - y * math.sin(a), x * math.sin(a) + y * math.cos(a)
        if about_pivot:
            x, y, z = x + pivot[0] + move[0], y + pivot[1] + move[1], z + pivot[2] + move[2]
        return (x, y, z)
    out = []
    for mat, verts in faces_part:
        out.append((mat, [(rot(p, True), uv, rot(n, False)) for p, uv, n in verts]))
    return out


# =====================================================================
# 3. MATERIALS  (name -> diffuse texture, specular texture)
# =====================================================================
MATERIALS = {
    "floor_planks": ("floor_planks.jpg", "spec_mid.png"),
    "floor_grey": ("floor_grey_planks.jpg", "spec_mid.png"),
    "wallpaper_living": ("wallpaper_living.jpg", "spec_low.png"),
    "wallpaper_bedroom": ("wallpaper_bedroom.jpg", "spec_low.png"),
    "ceiling": ("ceiling_plaster.jpg", "spec_low.png"),
    "void": ("black_void.jpg", "spec_low.png"),
    "wood_dark": ("wood_dark.jpg", "spec_mid.png"),
    "wood_old": ("wood_old.jpg", "spec_low.png"),
    "fabric_sofa": ("fabric_sofa.jpg", "spec_low.png"),
    "sheets": ("fabric_sheets.jpg", "spec_low.png"),
    "blanket": ("fabric_blanket.jpg", "spec_low.png"),
    "curtain": ("curtain.jpg", "spec_low.png"),
    "coat": ("coat.jpg", "spec_low.png"),
    "jeans": ("jeans.jpg", "spec_low.png"),
    "dress": ("doll_dress.jpg", "spec_low.png"),
    "metal": ("metal_dark.jpg", "spec_high.png"),
    "brass": ("brass.jpg", "spec_high.png"),
    "lampshade": ("lampshade.jpg", "spec_low.png"),
    "skin": ("skin.jpg", "spec_low.png"),
    "hair": ("hair.jpg", "spec_low.png"),
    "black_plastic": ("black_plastic.jpg", "spec_mid.png"),
    "wax": ("candle_wax.jpg", "spec_mid.png"),
    "paper": ("paper_old.jpg", "spec_low.png"),
    "books": ("book_spines.jpg", "spec_low.png"),
    "portrait": ("painting_portrait.jpg", "spec_mid.png"),
    "tv_screen": ("tv_screen.jpg", "spec_high.png"),
    "tv_veneer": ("tv_veneer.jpg", "spec_mid.png"),
    "clock_face": ("clock_face.jpg", "spec_mid.png"),
    "glass_night": ("window_night.jpg", "spec_high.png"),
    "glass_cracked": ("window_night_cracked.jpg", "spec_high.png"),
    "mirror": ("mirror_glass.jpg", "spec_high.png"),
    "rug": ("rug.jpg", "spec_low.png"),
    "porcelain": ("doll_face.jpg", "spec_mid.png"),
}


def write_model(name, faces):
    folder = os.path.join(MODEL_DIR, name)
    os.makedirs(folder, exist_ok=True)
    used = []
    for mat, _ in faces:
        if mat not in used:
            used.append(mat)

    with open(os.path.join(folder, name + ".mtl"), "w") as f:
        f.write("# generated by tools/generate_models.py\n")
        for mat in used:
            diffuse, specular = MATERIALS[mat]
            f.write(f"\nnewmtl {mat}\nKa 1.0 1.0 1.0\nKd 1.0 1.0 1.0\nKs 0.5 0.5 0.5\nNs 32.0\nd 1.0\nillum 2\n")
            f.write(f"map_Kd ../textures/{diffuse}\nmap_Ks ../textures/{specular}\n")

    lines_v, lines_vt, lines_vn, lines_f = [], [], [], {}
    index = 1
    for mat, verts in faces:
        ids = []
        for p, uv, n in verts:
            lines_v.append(f"v {p[0]:.4f} {p[1]:.4f} {p[2]:.4f}")
            lines_vt.append(f"vt {uv[0]:.4f} {uv[1]:.4f}")
            lines_vn.append(f"vn {n[0]:.4f} {n[1]:.4f} {n[2]:.4f}")
            ids.append(f"{index}/{index}/{index}")
            index += 1
        lines_f.setdefault(mat, []).append("f " + " ".join(ids))

    with open(os.path.join(folder, name + ".obj"), "w") as f:
        f.write("# generated by tools/generate_models.py (low-poly, front faces +z)\n")
        f.write(f"mtllib {name}.mtl\no {name}\n")
        f.write("\n".join(lines_v) + "\n")
        f.write("\n".join(lines_vt) + "\n")
        f.write("\n".join(lines_vn) + "\n")
        for mat in used:
            f.write(f"usemtl {mat}\n")
            f.write("\n".join(lines_f[mat]) + "\n")
    print(f"  {name}: {len(faces)} faces")


# =====================================================================
# 4. MODELS  (units = metres, y = 0 is the floor, the front faces +z)
# =====================================================================

def room_shell(name, half_w, half_d, height, floor_mat, wall_mat, door=False):
    f = []
    W, D, H = half_w, half_d, height
    quad(f, floor_mat, (-W, 0, D), (W, 0, D), (W, 0, -D), (-W, 0, -D), tile=0.5)          # floor (normal up)
    quad(f, "ceiling", (-W, H, -D), (W, H, -D), (W, H, D), (-W, H, D), tile=0.5)          # ceiling (normal down)
    quad(f, wall_mat, (-W, 0, -D), (W, 0, -D), (W, H, -D), (-W, H, -D), tile=0.55)        # back wall
    quad(f, wall_mat, (W, 0, D), (-W, 0, D), (-W, H, D), (W, H, D), tile=0.55)            # front wall
    quad(f, wall_mat, (-W, 0, D), (-W, 0, -D), (-W, H, -D), (-W, H, D), tile=0.55)        # left wall
    quad(f, wall_mat, (W, 0, -D), (W, 0, D), (W, H, D), (W, H, -D), tile=0.55)            # right wall
    t = 0.03                                                                              # baseboards
    box(f, "wood_dark", -W, 0, -D, W, 0.16, -D + t, tile=2)
    box(f, "wood_dark", -W, 0, D - t, W, 0.16, D, tile=2)
    box(f, "wood_dark", -W, 0, -D, -W + t, 0.16, D, tile=2)
    box(f, "wood_dark", W - t, 0, -D, W, 0.16, D, tile=2)
    box(f, "wood_dark", -W, H - 0.12, -D, W, H, -D + 0.05, tile=2)                         # crown moulding
    box(f, "wood_dark", -W, H - 0.12, D - 0.05, W, H, D, tile=2)
    if door:                                                                              # door frame + dark doorway
        quad(f, "void", (-0.55, 0, -D + 0.005), (0.55, 0, -D + 0.005), (0.55, 2.2, -D + 0.005), (-0.55, 2.2, -D + 0.005))
        box(f, "wood_dark", -0.67, 0, -D, -0.55, 2.32, -D + 0.1, tile=2)
        box(f, "wood_dark", 0.55, 0, -D, 0.67, 2.32, -D + 0.1, tile=2)
        box(f, "wood_dark", -0.67, 2.2, -D, 0.67, 2.32, -D + 0.1, tile=2)
    return f


def living_door():
    f = []                                   # hinge at x = 0, the door is 1.1 m wide, 5 cm thick
    box(f, "wood_old", 0, 0, 0, 1.1, 2.2, 0.05, tile=1.2)
    for (y0, y1) in ((0.15, 0.95), (1.15, 2.05)):                # raised panels on both sides
        for (x0, x1) in ((0.12, 0.5), (0.6, 0.98)):
            box(f, "wood_old", x0, y0, 0.05, x1, y1, 0.065, tile=1.2)
            box(f, "wood_old", x0, y0, -0.015, x1, y1, 0.0, tile=1.2)
    sphere(f, "brass", 0.97, 1.0, 0.1, 0.04, 10, 6)
    sphere(f, "brass", 0.97, 1.0, -0.05, 0.04, 10, 6)
    box(f, "brass", 0.94, 0.97, -0.05, 1.0, 1.03, 0.1)
    return f


def living_sofa():
    f = []
    for x in (-1.0, 0.94):
        for z in (-0.4, 0.34):
            box(f, "wood_dark", x, 0, z, x + 0.06, 0.1, z + 0.06)
    box(f, "fabric_sofa", -1.1, 0.1, -0.45, 1.1, 0.42, 0.45)
    box(f, "fabric_sofa", -0.94, 0.42, -0.24, -0.02, 0.56, 0.44)        # seat cushions
    box(f, "fabric_sofa", 0.02, 0.42, -0.24, 0.94, 0.53, 0.44)          # (one is squashed)
    box(f, "fabric_sofa", -1.1, 0.42, -0.45, 1.1, 1.0, -0.22)           # backrest
    box(f, "fabric_sofa", -1.1, 0.42, -0.45, -0.92, 0.72, 0.45)         # armrests
    box(f, "fabric_sofa", 0.92, 0.42, -0.45, 1.1, 0.72, 0.45)
    box(f, "wood_dark", -1.12, 0.72, -0.45, -0.9, 0.75, 0.47)
    box(f, "wood_dark", 0.9, 0.72, -0.45, 1.12, 0.75, 0.47)
    return f


def living_floor_lamp():
    f = []
    frustum_y(f, "brass", 0, 0, 0.18, 0.16, 0, 0.04, 16)
    frustum_y(f, "metal", 0, 0, 0.02, 0.02, 0.04, 1.45, 8)
    frustum_y(f, "brass", 0, 0, 0.04, 0.03, 1.40, 1.48, 8)
    shade = []
    frustum_y(shade, "lampshade", 0, 0, 0.27, 0.15, 1.33, 1.70, 16, caps=False)
    f += shade + flip(shade)                     # open shade: visible from inside and outside
    return f


def living_painting():
    f = []                                       # origin = centre of the back, hangs on a wall
    picture(f, "portrait", -0.32, -0.42, 0.32, 0.42, 0.035)
    box(f, "brass", -0.4, -0.5, 0, 0.4, -0.42, 0.06)
    box(f, "brass", -0.4, 0.42, 0, 0.4, 0.5, 0.06)
    box(f, "brass", -0.4, -0.42, 0, -0.32, 0.42, 0.06)
    box(f, "brass", 0.32, -0.42, 0, 0.4, 0.42, 0.06)
    box(f, "wood_dark", -0.32, -0.42, 0, 0.32, 0.42, 0.03)
    return f


def living_bookshelf():
    f = []
    W, Dp, H = 0.8, 0.19, 2.1
    box(f, "wood_dark", -W, 0, -Dp, -W + 0.04, H, Dp)
    box(f, "wood_dark", W - 0.04, 0, -Dp, W, H, Dp)
    box(f, "wood_dark", -W, 0, -Dp, W, H, -Dp + 0.02)
    box(f, "wood_dark", -W - 0.03, H, -Dp - 0.01, W + 0.03, H + 0.05, Dp + 0.03)
    rnd = random.Random(7)
    for shelf_y in (0.0, 0.52, 1.04, 1.56):
        box(f, "wood_dark", -W + 0.04, shelf_y, -Dp, W - 0.04, shelf_y + 0.06, Dp)
        x = -W + 0.06
        while x < W - 0.12:
            bw = rnd.uniform(0.03, 0.07)
            bh = rnd.uniform(0.24, 0.40)
            if rnd.random() < 0.12:              # a gap where a book is missing
                x += bw
                continue
            u = rnd.uniform(0, 1)
            if rnd.random() < 0.1 and x < W - 0.4:   # a book lying flat
                box(f, "books", x, shelf_y + 0.06, -0.12, x + 0.3, shelf_y + 0.11, 0.12, tile=0.4, uoff=u)
                x += 0.32
                continue
            box(f, "books", x, shelf_y + 0.06, -0.13, x + bw, shelf_y + 0.06 + bh, 0.13, tile=0.5, uoff=u)
            x += bw + 0.004
    return f


def living_wall_clock():
    f = []                                        # origin = centre of the back of the clock face
    cylinder_z(f, "wood_dark", 0, 0, 0.26, 0, 0.07, 20, front_mat="clock_face")
    box(f, "wood_dark", -0.18, -0.95, 0, 0.18, -0.22, 0.08)          # pendulum case
    box(f, "glass_night", -0.13, -0.88, 0.08, 0.13, -0.3, 0.085)
    box(f, "brass", -0.01, -0.75, 0.086, 0.01, -0.32, 0.09)          # pendulum rod
    cylinder_z(f, "brass", 0, -0.78, 0.06, 0.086, 0.095, 12)        # pendulum disc
    box(f, "wood_dark", -0.21, -1.0, 0, 0.21, -0.95, 0.1)
    return f


def living_tv():
    f = []
    box(f, "wood_dark", -0.55, 0.08, -0.28, 0.55, 0.5, 0.26)          # wooden stand
    for x in (-0.52, 0.47):
        for z in (-0.25, 0.2):
            box(f, "wood_dark", x, 0, z, x + 0.05, 0.08, z + 0.05)
    box(f, "wood_old", -0.5, 0.14, 0.26, -0.02, 0.44, 0.27)           # cabinet doors
    box(f, "wood_old", 0.02, 0.14, 0.26, 0.5, 0.44, 0.27)
    box(f, "tv_veneer", -0.4, 0.5, -0.22, 0.4, 1.04, 0.24)            # CRT body
    box(f, "black_plastic", -0.28, 0.58, -0.42, 0.28, 0.96, -0.22)    # tube back
    box(f, "black_plastic", -0.36, 0.56, 0.24, 0.2, 0.98, 0.245)      # screen bezel
    picture(f, "tv_screen", -0.33, 0.59, 0.17, 0.95, 0.25)
    for y in (0.88, 0.78, 0.68):                                      # knobs
        cylinder_z(f, "black_plastic", 0.3, y, 0.03, 0.24, 0.27, 10)
    for angle in (-25, 25):                                           # rabbit-ear antenna
        ant = []
        box(ant, "metal", -0.008, 0, -0.008, 0.008, 0.45, 0.008)
        f += transform(ant, rot_z=angle, move=(0, 1.04, -0.05))
    sphere(f, "black_plastic", 0, 1.05, -0.05, 0.05, 8, 5)
    return f


def living_coffee_table():
    f = []
    box(f, "wood_dark", -0.6, 0.4, -0.35, 0.6, 0.45, 0.35)
    for x in (-0.56, 0.51):
        for z in (-0.31, 0.26):
            box(f, "wood_dark", x, 0, z, x + 0.05, 0.4, z + 0.05)
    box(f, "wood_old", -0.56, 0.12, -0.31, 0.56, 0.14, 0.31)
    box(f, "books", -0.35, 0.45, -0.1, -0.05, 0.5, 0.12, tile=0.6)    # an old book
    box(f, "paper", 0.1, 0.45, -0.15, 0.32, 0.455, 0.12)               # loose papers
    return f


def living_window():
    f = []                                         # origin = centre of the back, mounted on a wall
    picture(f, "glass_night", -0.55, -0.7, 0.55, 0.7, 0.03)
    box(f, "wood_old", -0.63, -0.78, 0, 0.63, -0.7, 0.1)
    box(f, "wood_old", -0.63, 0.7, 0, 0.63, 0.78, 0.1)
    box(f, "wood_old", -0.63, -0.7, 0, -0.55, 0.7, 0.1)
    box(f, "wood_old", 0.55, -0.7, 0, 0.63, 0.7, 0.1)
    box(f, "wood_old", -0.025, -0.7, 0.02, 0.025, 0.7, 0.07)           # mullions
    box(f, "wood_old", -0.55, -0.025, 0.02, 0.55, 0.025, 0.07)
    box(f, "wood_old", -0.7, -0.84, 0, 0.7, -0.78, 0.2)                 # sill
    box(f, "metal", -1.0, 0.9, 0.14, 1.0, 0.93, 0.17)                    # curtain rod
    box(f, "curtain", -1.0, -0.6, 0.12, -0.66, 0.9, 0.14, tile=1.5)      # curtains (one torn short)
    box(f, "curtain", 0.66, -0.2, 0.12, 0.92, 0.9, 0.14, tile=1.5)
    return f


def living_rug():
    f = []
    box(f, "rug", -1.2, 0, -0.8, 1.2, 0.012, 0.8, skip=("top",))
    quad(f, "rug", (-1.2, 0.012, 0.8), (1.2, 0.012, 0.8), (1.2, 0.012, -0.8), (-1.2, 0.012, -0.8),
         uv=[(0, 0), (1, 0), (1, 1), (0, 1)])
    return f


def bedroom_bed():
    f = []                                        # foot of the bed towards +z
    for x in (-0.79, 0.71):
        box(f, "wood_dark", x, 0, -1.08, x + 0.08, 1.45, -1.0)        # tall head posts
        sphere(f, "wood_dark", x + 0.04, 1.49, -1.04, 0.05, 8, 5)
        box(f, "wood_dark", x, 0, 1.0, x + 0.08, 0.8, 1.08)           # foot posts
    box(f, "wood_dark", -0.71, 0.45, -1.07, 0.71, 1.25, -1.01)        # headboard
    box(f, "wood_dark", -0.71, 0.3, 1.01, 0.71, 0.66, 1.07)           # footboard
    box(f, "wood_dark", -0.79, 0.18, -1.0, -0.73, 0.32, 1.0)          # side rails
    box(f, "wood_dark", 0.73, 0.18, -1.0, 0.79, 0.32, 1.0)
    box(f, "sheets", -0.73, 0.3, -1.0, 0.73, 0.52, 1.0)               # mattress
    box(f, "sheets", -0.6, 0.52, -0.95, 0.6, 0.64, -0.62)             # pillow
    box(f, "blanket", -0.76, 0.52, -0.5, 0.76, 0.57, 1.02)            # blanket
    box(f, "blanket", -0.78, 0.25, -0.5, -0.76, 0.57, 1.02)
    box(f, "blanket", 0.76, 0.25, -0.5, 0.78, 0.57, 1.02)
    return f


def bedroom_wardrobe():
    f = []
    box(f, "wood_dark", -0.65, 0.1, -0.3, 0.65, 2.1, 0.3)
    for x in (-0.63, 0.55):
        for z in (-0.28, 0.2):
            box(f, "wood_dark", x, 0, z, x + 0.08, 0.1, z + 0.08)
    box(f, "wood_dark", -0.7, 2.1, -0.34, 0.7, 2.22, 0.36)            # crown
    box(f, "wood_old", -0.61, 0.2, 0.3, -0.015, 2.02, 0.32, tile=1.2)  # doors
    box(f, "wood_old", 0.015, 0.2, 0.3, 0.61, 2.02, 0.32, tile=1.2)
    for x0 in (-0.52, 0.1):                                           # door panels
        box(f, "wood_dark", x0, 1.15, 0.32, x0 + 0.42, 1.9, 0.33)
        box(f, "wood_dark", x0, 0.3, 0.32, x0 + 0.42, 1.05, 0.33)
    box(f, "brass", -0.08, 1.0, 0.32, -0.05, 1.2, 0.35)               # handles
    box(f, "brass", 0.05, 1.0, 0.32, 0.08, 1.2, 0.35)
    return f


def bedroom_mirror():
    f = []                                         # origin = centre of the back, mounted on a wall
    picture(f, "mirror", -0.3, -0.5, 0.3, 0.5, 0.035)
    box(f, "brass", -0.38, -0.58, 0, 0.38, -0.5, 0.06)
    box(f, "brass", -0.38, 0.5, 0, 0.38, 0.58, 0.06)
    box(f, "brass", -0.38, -0.5, 0, -0.3, 0.5, 0.06)
    box(f, "brass", 0.3, -0.5, 0, 0.38, 0.5, 0.06)
    box(f, "brass", -0.16, 0.58, 0, 0.16, 0.7, 0.05)                  # ornament on top
    sphere(f, "brass", 0, 0.72, 0.03, 0.05, 8, 5)
    box(f, "wood_dark", -0.3, -0.5, 0, 0.3, 0.5, 0.03)
    return f


def bedroom_doll():
    f = []                                         # a sitting doll, about 0.5 m tall
    frustum_y(f, "dress", 0, 0, 0.14, 0.07, 0.0, 0.2, 12)             # skirt
    frustum_y(f, "dress", 0, 0, 0.07, 0.06, 0.2, 0.33, 10)            # body
    box(f, "porcelain", -0.025, 0.33, -0.025, 0.025, 0.37, 0.025)      # neck
    sphere(f, "porcelain", 0, 0.43, 0, 0.08, 14, 9)                    # head (face looks to +z)
    sphere(f, "hair", 0, 0.45, -0.02, 0.085, 14, 9)                     # hair covers the back
    box(f, "hair", -0.09, 0.3, -0.07, 0.09, 0.45, -0.02)               # long hair
    for side in (-1, 1):
        arm = []
        box(arm, "porcelain", -0.02, -0.17, -0.02, 0.02, 0.0, 0.02)
        f += transform(arm, rot_z=side * 12, move=(side * 0.085, 0.31, 0.02))
        box(f, "porcelain", side * 0.05 - 0.025, 0.02, 0.05, side * 0.05 + 0.025, 0.06, 0.26)  # legs
        box(f, "black_plastic", side * 0.05 - 0.03, 0.0, 0.24, side * 0.05 + 0.03, 0.08, 0.29)  # shoes
    return f


def bedroom_chest():
    f = []
    box(f, "wood_old", -0.55, 0.0, -0.3, 0.55, 0.42, 0.3, tile=1.5)
    box(f, "wood_old", -0.57, 0.42, -0.32, 0.57, 0.56, 0.32, tile=1.5)  # lid
    for x in (-0.38, 0.33):                                             # iron bands
        box(f, "metal", x, -0.005, -0.33, x + 0.05, 0.57, 0.33)
    box(f, "brass", -0.05, 0.34, 0.3, 0.05, 0.47, 0.33)                 # lock
    return f


def bedroom_desk():
    f = []
    box(f, "wood_dark", -0.65, 0.74, -0.32, 0.65, 0.78, 0.32)
    for x in (-0.62, 0.57):
        for z in (-0.29, 0.24):
            box(f, "wood_dark", x, 0, z, x + 0.05, 0.74, z + 0.05)
    box(f, "wood_dark", 0.2, 0.45, -0.3, 0.6, 0.74, 0.3)                # drawers
    box(f, "wood_old", 0.22, 0.61, 0.3, 0.58, 0.72, 0.31)
    box(f, "wood_old", 0.22, 0.47, 0.3, 0.58, 0.59, 0.31)
    box(f, "brass", 0.38, 0.65, 0.31, 0.42, 0.68, 0.33)
    box(f, "brass", 0.38, 0.52, 0.31, 0.42, 0.55, 0.33)
    box(f, "paper", -0.45, 0.78, -0.1, -0.15, 0.785, 0.16)              # letter on the desk
    return f


def bedroom_chair():
    f = []                                          # front of the seat towards +z
    box(f, "wood_dark", -0.23, 0.44, -0.23, 0.23, 0.48, 0.23)
    for x in (-0.22, 0.18):
        for z in (-0.22, 0.18):
            box(f, "wood_dark", x, 0, z, x + 0.04, 0.44, z + 0.04)
    for x in (-0.22, 0.18):
        box(f, "wood_dark", x, 0.48, -0.22, x + 0.04, 1.0, -0.18)       # back posts
    box(f, "wood_dark", -0.22, 0.9, -0.22, 0.22, 1.0, -0.19)            # top rail
    for x in (-0.11, -0.02, 0.07):
        box(f, "wood_old", x, 0.48, -0.215, x + 0.04, 0.9, -0.195)      # slats
    return f


def bedroom_alarm_clock():
    f = []                                          # small twin-bell alarm clock
    cylinder_z(f, "metal", 0, 0.1, 0.07, -0.025, 0.025, 16, front_mat="clock_face")
    for side in (-1, 1):
        sphere(f, "brass", side * 0.045, 0.18, 0, 0.032, 10, 6)
        box(f, "metal", side * 0.045 - 0.006, 0.0, -0.006, side * 0.045 + 0.006, 0.04, 0.006)
    box(f, "metal", -0.004, 0.17, -0.004, 0.004, 0.2, 0.004)
    return f


def bedroom_candle():
    f = []
    frustum_y(f, "brass", 0, 0, 0.08, 0.07, 0, 0.015, 14)
    frustum_y(f, "brass", 0, 0, 0.022, 0.018, 0.015, 0.07, 8)
    box(f, "brass", 0.06, 0.005, -0.008, 0.11, 0.015, 0.008)            # handle
    frustum_y(f, "wax", 0, 0, 0.032, 0.03, 0.07, 0.26, 12)
    box(f, "black_plastic", -0.003, 0.26, -0.003, 0.003, 0.28, 0.003)   # wick
    return f


def bedroom_boarded_window():
    f = []                                          # origin = centre of the back, mounted on a wall
    picture(f, "glass_cracked", -0.42, -0.65, 0.42, 0.65, 0.03)
    box(f, "wood_dark", -0.5, -0.73, 0, 0.5, -0.65, 0.1)
    box(f, "wood_dark", -0.5, 0.65, 0, 0.5, 0.73, 0.1)
    box(f, "wood_dark", -0.5, -0.65, 0, -0.42, 0.65, 0.1)
    box(f, "wood_dark", 0.42, -0.65, 0, 0.5, 0.65, 0.1)
    for angle, y in ((18, 0.35), (-14, -0.05), (8, -0.45)):            # nailed planks
        plank = []
        box(plank, "wood_old", -0.62, -0.08, 0.1, 0.62, 0.08, 0.13, tile=1.5)
        box(plank, "metal", -0.55, -0.015, 0.13, -0.52, 0.015, 0.135)
        box(plank, "metal", 0.52, -0.015, 0.13, 0.55, 0.015, 0.135)
        f += transform(plank, rot_z=angle, move=(0, y, 0))
    return f


def player():
    f = []                                          # about 1.75 m tall, looks towards +z
    for side in (-1, 1):
        box(f, "jeans", side * 0.1 - 0.065, 0.08, -0.07, side * 0.1 + 0.065, 0.86, 0.07)
        box(f, "black_plastic", side * 0.1 - 0.07, 0.0, -0.09, side * 0.1 + 0.07, 0.09, 0.13)
        box(f, "coat", side * 0.27 - 0.06, 0.82, -0.06, side * 0.27 + 0.06, 1.42, 0.06)   # arms
        box(f, "skin", side * 0.27 - 0.045, 0.72, -0.045, side * 0.27 + 0.045, 0.82, 0.045)
    box(f, "coat", -0.21, 0.78, -0.12, 0.21, 1.45, 0.12)              # torso
    box(f, "coat", -0.23, 0.7, -0.13, 0.23, 0.9, 0.13)                # coat bottom
    box(f, "coat", -0.12, 1.4, -0.1, 0.12, 1.47, 0.1)                 # collar
    frustum_y(f, "skin", 0, 0, 0.05, 0.05, 1.45, 1.53, 8)             # neck
    sphere(f, "skin", 0, 1.63, 0.0, 0.115, 12, 8)                      # head
    sphere(f, "hair", 0, 1.66, -0.025, 0.118, 12, 8)                   # hair
    light = []                                                         # flashlight in the right hand
    frustum_y(light, "metal", 0, 0, 0.025, 0.03, 0.0, 0.22, 8)
    f += transform(light, rot_x=90, move=(0.27, 0.76, 0.0))
    return f


MODELS = {
    # ---- room 1: abandoned living room ----
    "living_room_shell": lambda: room_shell("living_room_shell", 5.0, 5.0, 3.4, "floor_planks", "wallpaper_living", door=True),
    "living_door": living_door,
    "living_sofa": living_sofa,
    "living_floor_lamp": living_floor_lamp,
    "living_painting": living_painting,
    "living_bookshelf": living_bookshelf,
    "living_wall_clock": living_wall_clock,
    "living_tv": living_tv,
    "living_coffee_table": living_coffee_table,
    "living_window": living_window,
    "living_rug": living_rug,
    # ---- room 2: abandoned bedroom ----
    "bedroom_shell": lambda: room_shell("bedroom_shell", 4.5, 4.5, 3.2, "floor_grey", "wallpaper_bedroom"),
    "bedroom_bed": bedroom_bed,
    "bedroom_wardrobe": bedroom_wardrobe,
    "bedroom_mirror": bedroom_mirror,
    "bedroom_doll": bedroom_doll,
    "bedroom_chest": bedroom_chest,
    "bedroom_desk": bedroom_desk,
    "bedroom_chair": bedroom_chair,
    "bedroom_alarm_clock": bedroom_alarm_clock,
    "bedroom_candle": bedroom_candle,
    "bedroom_boarded_window": bedroom_boarded_window,
    # ---- the player ----
    "player": player,
}


if __name__ == "__main__":
    print("Making textures...")
    make_textures()
    print("Making models...")
    for model_name, build in MODELS.items():
        write_model(model_name, build())
    print("Done.")
