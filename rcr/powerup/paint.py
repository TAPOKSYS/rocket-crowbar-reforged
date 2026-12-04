#!/usr/bin/env python3
"""Our own sharp textures for the battery of the game (the same design), in two models:
  res/models/rcr/energy_cell.mdl  the PowerUp cell: a yellow window and one more body part "rl_cell",
                                  the windows laid over the four sides, last, so the client can light
                                  them by themselves (cl_light.cpp)
  res/models/w_battery.mdl        the armour battery: the window stays green, nothing shines
  paint.py <w_battery.mdl> <w_batteryt.mdl> <out.mdl> cell|armour      needs Pillow and numpy
The originals are from valve/models. The drawing coordinates are the pixels of their textures."""
import struct, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIZE = {b'batside.bmp': (512, 512), b'battop.bmp': (128, 128), b'batpanel.bmp': (128, 128),
        b'grey.bmp': (256, 128), b'batcontact.bmp': (128, 128)}
WINDOW = (31, 29, 89, 101)
SS = 2
rng = np.random.default_rng(7)

YELLOW = ([(46, 22, 0), (122, 66, 0), (214, 142, 0), (255, 200, 8), (255, 232, 96), (255, 252, 214)],
          (120, 100, 20), (255, 255, 236), (46, 44, 30))
GREEN = ([(8, 56, 42), (22, 128, 100), (50, 200, 162), (108, 238, 208), (188, 255, 236), (240, 255, 250)],
         (20, 100, 84), (238, 255, 250), (32, 46, 42))
look = YELLOW


def noise(w, h, cell):
    small = rng.random((max(2, h // cell), max(2, w // cell)))
    im = Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC)
    return np.asarray(im, np.float32) / 255.0 - 0.5


class Canvas:
    def __init__(self, ow, oh, w, h):
        self.w, self.h = w * SS, h * SS
        self.kx, self.ky = self.w / ow, self.h / oh
        self.im = Image.new('RGB', (self.w, self.h), (128, 128, 128))

    def box(self, b):
        return [round(b[0] * self.kx), round(b[1] * self.ky), round(b[2] * self.kx), round(b[3] * self.ky)]

    def pts(self, p):
        return [(round(x * self.kx), round(y * self.ky)) for x, y in p]

    def draw(self):
        return ImageDraw.Draw(self.im)

    def shade(self, b, top, bottom):
        """a vertical gradient"""
        x0, y0, x1, y1 = self.box(b)
        t = np.linspace(0, 1, max(1, y1 - y0))[:, None, None]
        a = np.array(top, np.float32) * (1 - t) + np.array(bottom, np.float32) * t
        self.im.paste(Image.fromarray(np.repeat(a, max(1, x1 - x0), 1).astype(np.uint8)), (x0, y0))

    def bevel(self, b, fill, light, dark, width=1.0, radius=1.5):
        d = self.draw()
        r = round(radius * self.kx)
        for shift, colour in ((-width, light), (width, dark)):
            s = shift * 0.5
            d.rounded_rectangle(self.box((b[0] + s, b[1] + s, b[2] + s, b[3] + s)), r, fill=colour)
        d.rounded_rectangle(self.box((b[0] + width * .4, b[1] + width * .4, b[2] - width * .4, b[3] - width * .4)), r, fill=fill)

    def screw(self, x, y, r):
        d = self.draw()
        d.ellipse(self.box((x - r, y - r, x + r, y + r)), fill=(52, 50, 46))
        d.ellipse(self.box((x - r * .75, y - r * .8, x + r * .7, y + r * .65)), fill=(176, 172, 160))
        d.line(self.pts([(x - r * .5, y + r * .35), (x + r * .45, y - r * .5)]), fill=(58, 54, 48), width=max(2, round(r * .35 * self.kx)))

    def wear(self, grain=14, blotch=18, scratches=0):
        a = np.asarray(self.im, np.float32)
        n = noise(self.w, self.h, 3) * grain + noise(self.w, self.h, 40) * blotch
        self.im = Image.fromarray(np.clip(a + n[..., None], 0, 255).astype(np.uint8))
        d = self.draw()
        for _ in range(scratches):
            x, y = int(rng.integers(0, self.w)), int(rng.integers(0, self.h))
            dx, dy = int(rng.integers(-28, 29)), int(rng.integers(-9, 10))
            c = int(rng.choice([60, 78, 196, 214]))
            d.line([(x, y), (x + dx, y + dy)], fill=(c, c - 3, c - 12), width=1)

    def done(self):
        return self.im.resize((self.w // SS, self.h // SS), Image.LANCZOS)


def window(c):
    """the yellow energy behind the glass"""
    x0, y0, x1, y1 = c.box(WINDOW)
    w, h = x1 - x0, y1 - y0
    yy, xx = np.mgrid[0:h, 0:w].astype(np.float32)
    r = np.hypot((xx - w * .5) / (w * .62), (yy - h * .46) / (h * .58))
    cloud = noise(w, h, 56) * .55 + noise(w, h, 22) * .3 + noise(w, h, 8) * .14
    heat = np.clip(1.08 - r + cloud * .75, 0, 1)
    stops = [0.0, .22, .45, .68, .86, 1.0]
    colours, haze, hot, reflection = look
    cols = np.array(colours, np.float32)
    rgb = np.stack([np.interp(heat, stops, cols[:, i]) for i in range(3)], -1)
    bolt = Image.new('L', (w, h), 0)
    d = ImageDraw.Draw(bolt)
    for angle in np.linspace(0, 2 * np.pi, 7, endpoint=False) + .35:
        x, y = w * .5, h * .46
        for step in range(9):
            a = angle + rng.uniform(-.75, .75)
            nx, ny = x + np.cos(a) * w * .06, y + np.sin(a) * h * .055
            d.line([(x, y), (nx, ny)], fill=max(60, 255 - step * 22), width=3 if step < 4 else 2)
            x, y = nx, ny
    glow = np.asarray(bolt.filter(ImageFilter.GaussianBlur(7)), np.float32)[..., None] / 255
    core = np.asarray(bolt.filter(ImageFilter.GaussianBlur(1)), np.float32)[..., None] / 255
    rgb = rgb + glow * np.array(haze) + core * (np.array(hot) - rgb) * .85
    rgb *= (1 - .07 * (np.sin(yy / h * np.pi * 44) > .55))[..., None]
    shine = np.clip(1 - np.abs((xx / w + yy / h * .55) - .42) / .09, 0, 1)
    rgb += shine[..., None] * np.array(reflection)
    edge = np.minimum.reduce([xx, yy, w - 1 - xx, h - 1 - yy]) / (w * .07)
    rgb *= (.45 + .55 * np.clip(edge, 0, 1))[..., None]
    c.im.paste(Image.fromarray(np.clip(rgb, 0, 255).astype(np.uint8)), (x0, y0))


def side(c):
    c.shade((0, 0, 116, 152), (150, 142, 122), (92, 90, 84))
    for x0, x1, edge in ((0, 8, 8), (108, 116, 108)):
        c.shade((x0, 12, x1, 138), (120, 113, 97), (74, 72, 67))
        c.draw().line(c.pts([(edge, 12), (edge, 138)]), fill=(62, 58, 50), width=3)
    c.shade((0, 0, 116, 4), (206, 203, 192), (172, 168, 156))
    c.shade((0, 4, 116, 8), (236, 230, 204), (150, 138, 108))
    c.draw().rectangle(c.box((0, 8, 116, 9.2)), fill=(54, 46, 32))
    c.bevel((23, 22, 96, 108), (150, 146, 134), (226, 222, 206), (50, 46, 38), 1.6, 3)
    c.bevel((26.5, 24.5, 92.5, 105), (74, 72, 66), (44, 42, 36), (238, 236, 224), 1.4, 1.5)
    c.shade((29, 27, 91, 103), (40, 36, 28), (70, 64, 50))
    for x0, x1 in ((0.5, 17), (99, 115.5)):
        c.bevel((x0, 17, x1, 61), (28, 27, 24), (96, 92, 82), (18, 16, 12), 1.2, 3)
        c.shade((x0 + 2.6, 20, x1 - 2.6, 58), (240, 238, 216), (196, 192, 164))
        d = c.draw()
        d.rectangle(c.box((x0 + 2.6, 31, x1 - 2.6, 34)), fill=(255, 255, 248))
        for y in range(23, 58, 5):
            d.line(c.pts([(x0 + 3, y), (x1 - 3, y)]), fill=(178, 172, 142), width=2)
        d.rectangle(c.box((x0 + 4.2, 21.5, x0 + 5.6, 56.5)), fill=(255, 255, 244))
    c.bevel((49, 5.5, 66, 19.5), (200, 196, 180), (250, 248, 232), (72, 64, 48), 1.2, 2)
    c.bevel((52.5, 8.5, 63, 17), (150, 28, 6), (60, 14, 4), (255, 244, 220), .7, 1)
    d = c.draw()
    d.rectangle(c.box((53.6, 10.2, 61.8, 15.4)), fill=(214, 62, 6))
    d.rectangle(c.box((54.6, 11.4, 60.8, 14.2)), fill=(255, 166, 14))
    d.rectangle(c.box((56.2, 12, 59.4, 13.4)), fill=(255, 232, 96))
    stripes = Image.new('RGB', c.im.size, (112, 108, 100))
    s = ImageDraw.Draw(stripes)
    for x in range(-48, 150, 25):
        s.polygon(c.pts([(x, 132), (x + 13, 132), (x + 23, 111), (x + 10, 111)]), fill=(226, 184, 6))
    a = np.array(stripes, np.float32)
    chip = (noise(c.w, c.h, 14) + noise(c.w, c.h, 5) * .6) > .36
    a[chip] = (128, 122, 108)
    mask = Image.new('L', c.im.size, 0)
    ImageDraw.Draw(mask).rectangle(c.box((0, 111, 116, 132)), fill=255)
    c.im.paste(Image.fromarray(a.astype(np.uint8)), (0, 0), mask)
    d = c.draw()
    for y, colour in ((110.2, (54, 50, 42)), (132.6, (188, 184, 170))):
        d.line(c.pts([(0, y), (116, y)]), fill=colour, width=4)
    for x0, x1 in ((0, 8), (108, 116)):
        b = c.box((x0, 111, x1, 132))
        c.im.paste(Image.eval(c.im.crop(tuple(b)), lambda v: v * 3 // 4), (b[0], b[1]))
    c.shade((0, 138, 116, 152), (34, 32, 28), (10, 10, 9))
    d = c.draw()
    d.line(c.pts([(0, 138), (116, 138)]), fill=(150, 146, 132), width=4)
    for x, y in ((12.5, 66), (103.5, 66), (12.5, 103), (103.5, 103), (36, 14), (80, 14)):
        c.screw(x, y, 2.4)
    for x in range(42, 76, 6):
        c.draw().rounded_rectangle(c.box((x, 141.5, x + 3, 148)), 4, fill=(4, 4, 4), outline=(70, 66, 56))
    c.wear(15, 22, 150)
    window(c)


def top(c):
    c.shade((0, 0, 16, 15), (190, 188, 180), (140, 138, 130))
    c.bevel((2.2, 2, 13.8, 13), (136, 134, 126), (72, 70, 64), (222, 220, 210), .7, 1)
    c.bevel((4, 3.8, 12, 11.2), (156, 154, 146), (226, 224, 214), (84, 82, 76), .5, .8)
    for x, y in ((1.1, 1.1), (14.9, 1.1), (1.1, 13.9), (14.9, 13.9)):
        c.screw(x, y, .75)
    c.wear(12, 14, 12)


def panel(c):
    c.shade((0, 0, 28, 25), (158, 156, 150), (130, 128, 122))
    d = c.draw()
    for r, colour in ((12.4, (70, 68, 62)), (11.4, (216, 214, 204)), (9.8, (118, 116, 108)),
                      (7.8, (62, 60, 54)), (6.4, (190, 188, 178)), (4.4, (104, 102, 96)),
                      (3.0, (214, 212, 202)), (1.7, (34, 32, 28))):
        d.ellipse(c.box((13 - r, 12.5 - r, 13 + r, 12.5 + r)), fill=colour)
    d.arc(c.box((3, 2.5, 23, 22.5)), 190, 300, fill=(255, 255, 246), width=5)
    d.ellipse(c.box((10.8, 10.2, 12.4, 11.8)), fill=(255, 255, 248))
    c.wear(10, 12, 10)


def grey(c):
    c.shade((0, 0, 44, 20), (142, 128, 100), (150, 140, 114))
    c.shade((0, 5, 44, 12), (232, 226, 200), (178, 170, 146))
    c.shade((0, 12, 44, 20), (210, 210, 206), (96, 96, 94))
    d = c.draw()
    for x in (9, 29):
        d.rectangle(c.box((x, 9, x + 7, 16.5)), fill=(116, 114, 108))
        d.line(c.pts([(x, 9), (x, 16.5), (x + 7, 16.5), (x + 7, 9)]), fill=(44, 42, 36), width=4)
    for x0, x1 in ((0, 9), (16, 29), (36, 44)):
        d.line(c.pts([(x0, 15.4), (x1, 15.4)]), fill=(240, 240, 234), width=3)
    c.wear(12, 16, 26)


def contact(c):
    c.shade((0, 0, 20, 22), (226, 182, 24), (214, 168, 12))
    c.shade((0, 7, 20, 15), (238, 206, 78), (255, 240, 170))
    d = c.draw()
    for x in (3.4, 13.8):
        d.rectangle(c.box((x, 0, x + 3, 22)), fill=(104, 100, 90))
        d.rectangle(c.box((x + .7, 0, x + 1.5, 22)), fill=(190, 186, 172))
        d.line(c.pts([(x + 3, 0), (x + 3, 22)]), fill=(58, 48, 14), width=4)
    c.wear(12, 18, 14)


PAINT = {b'batside.bmp': side, b'battop.bmp': top, b'batpanel.bmp': panel, b'grey.bmp': grey, b'batcontact.bmp': contact}


def add_windows(m, bpi, model, sides, scale, refs, uv, align):
    """the body part "rl_cell": the windows over the sides"""
    wverts, wnorms, wruns = [], [], []
    x0, y0, x1, y1 = WINDOW
    for tri in sides:
        A = np.array([[p[1], p[2], 1] for p in tri], float)
        to3d = np.linalg.solve(A, np.array([p[0] for p in tri]))
        normal = np.cross(tri[1][0] - tri[0][0], tri[2][0] - tri[0][0])
        normal /= np.linalg.norm(normal)
        middle = sum(p[0] for p in tri) / 3
        if normal[:2] @ middle[:2] < 0:
            normal = -normal
        s_lo, s_hi = min(p[1] for p in tri), max(p[1] for p in tri)
        v_lo, v_hi = min(p[2] for p in tri), max(p[2] for p in tri)
        run = []
        for p in tri:
            s = x0 if p[1] - s_lo < s_hi - p[1] else x1
            v = y0 if p[2] - v_lo < v_hi - p[2] else y1
            run.append((len(wverts), len(wnorms), s, v))
            wverts.append(np.array([s, v, 1.0]) @ to3d + normal * 0.07)
        wnorms.append(normal)
        wruns.append(run)

    side_ref = next(i for i in range(refs) if scale[i][0] == b'batside.bmp')
    vinfo_at = align(); m.extend(bytes(len(wverts)))
    ninfo_at = align(); m.extend(bytes(len(wnorms)))
    verts_at = align(); m.extend(b''.join(struct.pack('<3f', *p) for p in wverts))
    norms_at = align(); m.extend(b''.join(struct.pack('<3f', *p) for p in wnorms))
    tris_at = align()
    for run in wruns:
        m.extend(struct.pack('<h', 3))
        for vi, ni, s, v in run:
            m.extend(struct.pack('<4h', vi, ni, *uv(scale[side_ref], s, v)))
    m.extend(struct.pack('<h', 0))
    mesh_at = align()
    m.extend(struct.pack('<5i', len(wruns), tris_at, side_ref, len(wnorms), 0))
    model_at = align()
    radius = struct.unpack_from('<f', m, model + 68)[0]
    m.extend(struct.pack('<64sif10i', b'rl_cell', 0, radius, 1, mesh_at, len(wverts), vinfo_at, verts_at,
                         len(wnorms), ninfo_at, norms_at, 0, 0))
    parts_at = align()
    first = bytes(m[bpi:bpi + 76])
    m.extend(first)
    m.extend(struct.pack('<64s3i', b'rl_cell', 1, 1, model_at))
    struct.pack_into('<2i', m, 204, 2, parts_at)


def main(main_path, tex_path, out_path, kind):
    global look
    assert kind in ('cell', 'armour')
    cell = kind == 'cell'
    look = YELLOW if cell else GREEN
    m = bytearray(open(main_path, 'rb').read())
    t = open(tex_path, 'rb').read()
    count, index, _, refs, families, skins = struct.unpack_from('<6i', t, 180)
    assert struct.unpack_from('<i', m, 180)[0] == 0 and refs == 5 and families == 1
    skin_table = struct.unpack_from('<%dh' % refs, t, skins)

    textures = []
    for i in range(count):
        at = index + i * 80
        name = t[at:at + 64].split(b'\0')[0]
        flags, ow, oh = struct.unpack_from('<3i', t, at + 64)
        w, h = SIZE[name]
        canvas = Canvas(ow, oh, w, h)
        PAINT[name](canvas)
        im = canvas.done()
        sample = im
        if name == b'batside.bmp':
            glass = im.crop((round(WINDOW[0] * w / ow), round(WINDOW[1] * h / oh),
                             round(WINDOW[2] * w / ow), round(WINDOW[3] * h / oh))).resize((w, h))
            sample = Image.new('RGB', (w * 2, h))
            sample.paste(im, (0, 0))
            sample.paste(glass, (w, 0))
        im = im.quantize(palette=sample.quantize(256, Image.MEDIANCUT, dither=Image.NONE), dither=Image.NONE)
        palette = bytes(im.getpalette())[:768].ljust(768, b'\0')
        textures.append((name, flags, ow, oh, w, h, im.tobytes() + palette))
    scale = [textures[s] for s in skin_table]

    def uv(tex, s, v):
        return min(tex[4] - 1, round(s * tex[4] / tex[2])), min(tex[5] - 1, round(v * tex[5] / tex[3]))

    def align():
        while len(m) % 4:
            m.append(0)
        return len(m)

    nbp, bpi = struct.unpack_from('<2i', m, 204)
    assert nbp == 1
    model = struct.unpack_from('<i', m, bpi + 72)[0]
    nmesh, meshes = struct.unpack_from('<2i', m, model + 72)
    nverts, _, verts = struct.unpack_from('<3i', m, model + 80)
    point = [struct.unpack_from('<3f', m, verts + i * 12) for i in range(nverts)]
    sides = []
    for k in range(nmesh):
        _, at, ref = struct.unpack_from('<3i', m, meshes + k * 20)
        tex = scale[ref]
        while True:
            n = struct.unpack_from('<h', m, at)[0]
            at += 2
            if n == 0:
                break
            run = []
            for j in range(abs(n)):
                vi, _, s, v = struct.unpack_from('<4h', m, at)
                run.append((np.array(point[vi]), s, v))
                struct.pack_into('<2h', m, at + 4, *uv(tex, s, v))
                at += 8
            if tex[0] != b'batside.bmp':
                continue
            for j in range(2, len(run)):
                tri = (run[0], run[j - 1], run[j]) if n < 0 else \
                      ((run[j - 2], run[j - 1], run[j]) if j % 2 == 0 else (run[j - 1], run[j - 2], run[j]))
                s = [p[1] for p in tri]
                v = [p[2] for p in tri]
                if min(s) <= 16 and max(s) >= 98 and min(v) <= 16 and max(v) >= 138:
                    sides.append(tri)
    assert len(sides) == 8, len(sides)

    if cell:
        add_windows(m, bpi, model, sides, scale, refs, uv, align)

    tex_at = align()
    m.extend(bytes(80 * count))
    skin_at = align()
    m.extend(struct.pack('<%dh' % refs, *skin_table))
    data_at = align()
    for i, (name, flags, _, _, w, h, data) in enumerate(textures):
        struct.pack_into('<64s4i', m, tex_at + i * 80, name, flags, w, h, len(m))
        m.extend(data)
    struct.pack_into('<6i', m, 180, count, tex_at, data_at, refs, families, skin_at)
    struct.pack_into('<i', m, 72, len(m))
    open(out_path, 'wb').write(m)


main(*sys.argv[1:5])
