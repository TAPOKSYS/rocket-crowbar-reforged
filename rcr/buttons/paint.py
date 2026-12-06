#!/usr/bin/env python3
"""Our own sharp textures for the chargers and buttons of the maps (the same design).
  paint.py <halflife.wad> <out.bin> [preview.png]      needs Pillow and numpy
out.bin is read by cl_buttons.cpp: "RCRB", u32 count, then for every texture
  char name[16], u16 width, u16 height, u8 thumb[16*16*3] (the ORIGINAL, to recognise it), u8 rgb[w*h*3]"""
import struct, sys
import numpy as np
from PIL import Image, ImageDraw, ImageFilter, ImageFont

THUMB = 16
SS = 3
Q = 1.0
FINE = ('+0medkit', '+amedkit', '+0recharge', '+arecharge')
BOLD = '/usr/share/fonts/truetype/liberation2/LiberationSans-Bold.ttf'
rng = np.random.default_rng(11)


def read_wad(path):
    d = open(path, 'rb').read()
    n, off = struct.unpack_from('<ii', d, 4)
    t = {}
    for i in range(n):
        p = struct.unpack_from('<i', d, off + 32 * i)[0]
        name = d[off + 32 * i + 16:off + 32 * i + 32].split(b'\0')[0].decode('latin1').lower()
        w, h, o0 = struct.unpack_from('<III', d, p + 16)
        pal = p + o0 + w * h * 85 // 64 + 2
        im = Image.frombytes('P', (w, h), d[p + o0:p + o0 + w * h])
        im.putpalette(d[pal:pal + 768])
        t[name] = im.convert('RGB')
    return t


def mix(a, b, t):
    return tuple(int(x + (y - x) * t) for x, y in zip(a, b))


class C:
    """A canvas in output pixels."""
    def __init__(self, w, h, base=(128, 128, 128)):
        self.w, self.h = w, h
        self.im = Image.new('RGB', (w * SS, h * SS), base)

    @staticmethod
    def S(b):
        return [round(v * SS) for v in b]

    def d(self):
        return ImageDraw.Draw(self.im)

    def rect(self, b, fill, r=0):
        self.d().rounded_rectangle(self.S(b), round(r * SS), fill=fill)

    def ell(self, b, fill):
        self.d().ellipse(self.S(b), fill=fill)

    def poly(self, p, fill):
        self.d().polygon([tuple(self.S(q)) for q in p], fill=fill)

    def line(self, p, fill, width):
        self.d().line([tuple(self.S(q)) for q in p], fill=fill, width=max(1, round(width * SS)), joint='curve')

    def _paste(self, arr, mask):
        self.im.paste(Image.fromarray(np.clip(arr, 0, 255).astype(np.uint8)), (0, 0), mask)

    def _mask(self, shape, b, r=0):
        m = Image.new('L', self.im.size, 0)
        d = ImageDraw.Draw(m)
        if shape == 'ell':
            d.ellipse(self.S(b), fill=255)
        else:
            d.rounded_rectangle(self.S(b), round(r * SS), fill=255)
        return m

    def vgrad(self, b, top, bottom, r=0):
        y = np.arange(self.im.size[1], dtype=np.float32) / SS
        t = np.clip((y - b[1]) / max(1, b[3] - b[1]), 0, 1)[:, None, None]
        a = np.array(top, np.float32) * (1 - t) + np.array(bottom, np.float32) * t
        self._paste(np.repeat(a, self.im.size[0], 1), self._mask('rect', b, r))

    def dome(self, b, centre, edge, hot=(-0.28, -0.32), shape='ell', r=0):
        """a soft light spot inside a shape"""
        w, h = self.im.size
        yy, xx = np.mgrid[0:h, 0:w].astype(np.float32) / SS
        rx, ry = (b[2] - b[0]) / 2, (b[3] - b[1]) / 2
        cx, cy = b[0] + rx * (1 + hot[0]), b[1] + ry * (1 + hot[1])
        t = np.clip(np.sqrt(((xx - cx) / rx) ** 2 + ((yy - cy) / ry) ** 2) / 1.25, 0, 1)[:, :, None]
        a = np.array(centre, np.float32) * (1 - t ** 1.4) + np.array(edge, np.float32) * t ** 1.4
        self._paste(a, self._mask(shape, b, r))

    def bevel(self, b, fill, light, dark, wd=3, r=4):
        self.rect((b[0] - wd, b[1] - wd, b[2] + wd * 0.2, b[3] + wd * 0.2), light, r + wd)
        self.rect((b[0] - wd * 0.2, b[1] - wd * 0.2, b[2] + wd, b[3] + wd), dark, r + wd)
        self.rect(b, fill, r)

    def glow(self, b, colour, strength, radius, r=0):
        m = self._mask('rect', b, r).filter(ImageFilter.GaussianBlur(radius * SS))
        add = np.asarray(m, np.float32)[:, :, None] / 255 * np.array(colour, np.float32) * strength
        a = np.asarray(self.im, np.float32)
        self.im = Image.fromarray(np.clip(a + add, 0, 255).astype(np.uint8))

    def grain(self, amount, cell, b=None):
        w, h = self.im.size
        small = rng.random((max(2, h // (cell * SS)), max(2, w // (cell * SS))))
        n = np.asarray(Image.fromarray((small * 255).astype(np.uint8)).resize((w, h), Image.BICUBIC), np.float32) / 255 - 0.5
        a = np.asarray(self.im, np.float32) * (1 + n[:, :, None] * amount)
        self._paste(a, self._mask('rect', b or (0, 0, self.w, self.h)))

    def text(self, xy, s, size, colour, squeeze=1.0, anchor='mm', spacing=0):
        f = ImageFont.truetype(BOLD, round(size * SS))
        box = f.getbbox(s)
        tw, th = box[2] - box[0] + 4, box[3] - box[1] + 4
        m = Image.new('L', (tw, th), 0)
        ImageDraw.Draw(m).text((2 - box[0], 2 - box[1]), s, font=f, fill=255)
        m = m.resize((max(1, round(tw * squeeze)), th), Image.LANCZOS)
        x, y = xy[0] * SS, xy[1] * SS
        if anchor == 'mm':
            x, y = x - m.width / 2, y - m.height / 2
        self.im.paste(Image.new('RGB', m.size, colour), (round(x), round(y)), m)

    def done(self):
        return self.im.resize((round(self.w * Q), round(self.h * Q)), Image.LANCZOS)



def plate_blue(c, x0, y0, x1, y1):
    """the blue steel plate of button1 and the lift buttons"""
    c.vgrad((x0, y0, x1, y1), (104, 114, 124), (62, 68, 76))
    t = 14
    c.poly([(x0, y0), (x1, y0), (x1 - t, y0 + t), (x0 + t, y0 + t)], (122, 134, 146))
    c.poly([(x0, y0), (x0 + t, y0 + t), (x0 + t, y1 - t), (x0, y1)], (106, 116, 128))
    c.poly([(x1, y0), (x1, y1), (x1 - t, y1 - t), (x1 - t, y0 + t)], (40, 44, 50))
    c.poly([(x0, y1), (x0 + t, y1 - t), (x1 - t, y1 - t), (x1, y1)], (26, 30, 34))
    c.vgrad((x0 + t, y0 + t, x1 - t, y1 - t), (98, 108, 118), (70, 77, 86))
    c.grain(0.10, 3, (x0, y0, x1, y1))
    c.grain(0.07, 14, (x0, y0, x1, y1))


def knob(c, cx, cy, r, centre, edge, lit=False):
    c.ell((cx - r * 1.2, cy - r * 1.2, cx + r * 1.16, cy + r * 1.16), (36, 40, 46))
    c.ell((cx - r * 1.1, cy - r * 1.08, cx + r * 1.22, cy + r * 1.22), (150, 160, 170))
    c.ell((cx - r * 1.12, cy - r * 1.12, cx + r * 1.12, cy + r * 1.12), (24, 26, 30))
    if lit:
        c.glow((cx - r, cy - r, cx + r, cy + r), centre, 0.22, r * 0.22, r)
    c.dome((cx - r, cy - r, cx + r, cy + r), centre, edge)
    c.dome((cx - r * 0.8, cy - r * 0.8, cx + r * 0.8, cy + r * 0.8), mix(centre, (255, 255, 255), 0.1 if lit else 0.04),
           mix(edge, centre, 0.45), hot=(-0.15, -0.2))


def arrow(c, cx, cy, r, up, colour, shadow):
    k = -1 if up else 1
    shape = [(-0.17, -0.48), (0.17, -0.48), (0.17, 0.02), (0.46, 0.02), (0, 0.52), (-0.46, 0.02), (-0.17, 0.02)]
    pts = [(cx + x * r, cy + y * r * k) for x, y in shape]
    c.poly([(x + r * 0.04, y + r * 0.05) for x, y in pts], shadow)
    c.poly(pts, colour)


DARK = ((112, 112, 114), (46, 46, 50))
AMBER = ((255, 206, 118), (128, 82, 30))


def button1(on):
    c = C(256, 256)
    plate_blue(c, 0, 0, 256, 256)
    knob(c, 126, 128, 84, *(((216, 172, 98), (96, 66, 32)) if on else DARK), lit=on)
    c.grain(0.05, 2, (50, 50, 206, 206))
    return c.done()


def lift1(up, on):
    c = C(256, 256)
    plate_blue(c, 0, 0, 256, 256)
    knob(c, 128, 128, 84, *(AMBER if on else DARK), lit=on)
    arrow(c, 128, 128, 84, up, (232, 146, 44) if on else (140, 142, 146), (110, 66, 20) if on else (30, 30, 34))
    return c.done()


def lift2(lit_up, lit_down):
    c = C(256, 512)
    plate_blue(c, 0, 0, 256, 512)
    for cy, up, on in ((136, True, lit_up), (378, False, lit_down)):
        knob(c, 128, cy, 78, *(AMBER if on else DARK), lit=on)
        arrow(c, 128, cy, 78, up, (232, 146, 44) if on else (140, 142, 146), (110, 66, 20) if on else (30, 30, 34))
    return c.done()


def button_cap(colour, on):
    c = C(256, 256)
    c.vgrad((0, 0, 256, 256), (98, 106, 96), (84, 92, 84))
    c.grain(0.09, 3)
    c.grain(0.07, 18)
    for b, col in (((0, 0, 256, 7), (132, 142, 130)), ((0, 0, 7, 256), (122, 132, 120)),
                   ((249, 0, 256, 256), (48, 54, 48)), ((0, 249, 256, 256), (44, 50, 44))):
        c.rect(b, col)
    c.glow((46, 56, 220, 234), (-60, -62, -58), 1.0, 9, 90)
    c.ell((38, 36, 218, 216), (22, 26, 24))
    c.dome((46, 44, 210, 208), (190, 196, 188) if not on else mix((200, 200, 200), colour, 0.45), (40, 46, 42))
    c.ell((58, 56, 198, 196), (14, 12, 12))
    bright = colour if on else mix(colour, (0, 0, 0), 0.56)
    if on:
        c.glow((66, 64, 190, 188), colour, 0.28, 11, 62)
    c.dome((64, 62, 192, 190), mix(bright, (255, 255, 255), 0.06 if on else 0.12), mix(bright, (0, 0, 0), 0.45 if on else 0.62))
    c.dome((88, 74, 150, 112), mix(bright, (255, 255, 255), 0.72 if on else 0.36), mix(bright, (255, 255, 255), 0.0 if on else 0.06), hot=(0, -0.1))
    return c.done()


def button4(green_on):
    c = C(256, 384)
    c.vgrad((0, 0, 256, 384), (92, 74, 56), (68, 54, 42))
    c.grain(0.20, 3)
    c.grain(0.24, 20)
    for b, col in (((0, 0, 256, 9), (122, 104, 84)), ((0, 0, 9, 384), (112, 94, 76)),
                   ((246, 0, 256, 384), (36, 28, 22)), ((0, 374, 256, 384), (32, 24, 18))):
        c.rect(b, col)
    c.bevel((24, 24, 232, 360), (76, 61, 47), (34, 26, 20), (118, 100, 80), 4, 3)
    c.grain(0.18, 4, (24, 24, 232, 360))
    for y0, colour, on in ((50, (46, 196, 66), green_on), (226, (200, 44, 34), not green_on)):
        c.bevel((60, y0, 196, y0 + 112), (24, 24, 28), (168, 172, 180), (30, 28, 28), 7, 5)
        body = colour if on else mix(colour, (0, 0, 0), 0.68)
        if on:
            c.glow((72, y0 + 12, 184, y0 + 100), colour, 0.25, 11, 4)
        c.dome((72, y0 + 12, 184, y0 + 100), mix(body, (255, 255, 255), 0.30 if on else 0.08), mix(body, (0, 0, 0), 0.42),
               shape='rect', r=4, hot=(-0.1, -0.2))
        c.line([(78, y0 + 19), (176, y0 + 19)], mix(body, (255, 255, 255), 0.45 if on else 0.16), 4)
    c.ell((115, 180, 141, 206), (22, 18, 16))
    c.dome((119, 184, 137, 202), (170, 160, 146), (50, 42, 34))
    return c.done()


def metswitch(on):
    c = C(256, 256)
    c.vgrad((0, 0, 256, 256), (58, 70, 60), (42, 52, 45))
    c.grain(0.16, 3)
    c.grain(0.14, 20)
    for b, col in (((0, 0, 256, 7), (92, 106, 92)), ((0, 0, 7, 256), (80, 94, 82)),
                   ((249, 0, 256, 256), (22, 28, 24)), ((0, 249, 256, 256), (20, 26, 22))):
        c.rect(b, col)
    c.bevel((22, 22, 234, 120), (18, 22, 20), (18, 24, 20), (106, 120, 106), 5, 4)
    red = (230, 24, 20) if on else (96, 8, 8)
    if on:
        c.glow((38, 40, 218, 102), (255, 20, 10), 0.35, 12, 4)
    c.dome((36, 38, 220, 104), mix(red, (255, 90, 70), 0.35 if on else 0.1), mix(red, (0, 0, 0), 0.5), hot=(0, 0), shape='rect', r=4)
    for x in range(44, 218, 12):
        c.line([(x, 40), (x, 102)], mix(red, (0, 0, 0), 0.42), 2)
    for y in range(48, 100, 12):
        c.line([(38, y), (218, y)], mix(red, (0, 0, 0), 0.42), 2)
    c.line([(40, 43), (214, 43)], mix(red, (255, 255, 255), 0.25), 3)
    c.bevel((22, 144, 234, 232), (16, 20, 18), (16, 22, 18), (106, 120, 106), 5, 4)
    for x0 in (38, 132):
        c.bevel((x0, 160, x0 + 86, 216), (78, 66, 36), (128, 112, 70), (32, 28, 16), 4, 3)
        c.vgrad((x0 + 4, 164, x0 + 82, 212), (96, 82, 46), (60, 50, 28), 2)
        c.grain(0.14, 3, (x0, 160, x0 + 86, 216))
    return c.done()



def medkit(on):
    c = C(512, 768, (184, 178, 168))
    c.grain(0.16, 3)
    c.grain(0.10, 22)
    c.rect((0, 0, 512, 7), (222, 216, 206))
    c.rect((0, 0, 7, 768), (212, 206, 196))
    c.rect((505, 0, 512, 768), (108, 102, 94))
    c.rect((0, 761, 512, 768), (100, 94, 86))
    c.bevel((22, 20, 492, 256), (60, 56, 54), (50, 46, 44), (226, 222, 214), 6, 8)
    dim = 1.0 if on else 0.36
    red, white = mix((0, 0, 0), (214, 12, 12), dim), mix((0, 0, 0), (232, 232, 228), dim)
    c.vgrad((34, 32, 254, 244), white, mix(white, (0, 0, 0), 0.14))
    c.vgrad((254, 32, 480, 244), mix(red, (255, 70, 60), 0.18 if on else 0.05), mix(red, (0, 0, 0), 0.26))
    c.rect((98, 42, 174, 236), red)
    c.rect((34, 102, 240, 176), red)
    c.text((380, 110), 'FIRST', 74, white, 0.82)
    c.text((380, 180), 'AID', 74, white, 0.90)
    c.glow((40, 36, 476, 78), (255, 255, 255), 0.10 if on else 0.03, 8, 6)
    c.bevel((36, 290, 478, 726), (190, 184, 173), (236, 231, 221), (66, 60, 54), 10, 24)
    c.grain(0.13, 3, (36, 290, 478, 726))
    c.bevel((58, 302, 356, 462), (22, 26, 34), (44, 40, 38), (232, 228, 218), 6, 18)
    c.rect((58, 440, 350, 460), (112, 146, 176) if on else (44, 52, 60), 6)
    c.bevel((88, 338, 216, 438), (14, 18, 30), (120, 130, 150), (60, 68, 84), 5, 8)
    if on:
        c.glow((94, 344, 210, 432), (30, 70, 220), 0.35, 10, 6)
        c.vgrad((94, 344, 210, 432), (34, 76, 214), (14, 36, 128), 5)
        c.rect((104, 349, 200, 357), (224, 62, 58))
        c.ell((122, 362, 140, 380), (236, 226, 190))
        c.line([(131, 380), (131, 408)], (236, 226, 190), 9)
        c.line([(131, 386), (110, 402)], (236, 206, 90), 6)
        c.line([(131, 386), (152, 402)], (236, 206, 90), 6)
        c.line([(131, 406), (119, 426)], (236, 226, 190), 6)
        c.line([(131, 406), (143, 426)], (236, 226, 190), 6)
        for y in (368, 384, 400, 416):
            c.rect((158, y, 202, y + 7), (150, 196, 255), 2)
    else:
        c.vgrad((94, 344, 210, 432), (50, 54, 60), (18, 20, 24), 5)
    for y in range(350, 430, 20):
        c.bevel((220, y, 242, y + 12), (150, 170, 190) if on else (84, 88, 94), (210, 224, 236) if on else (120, 124, 130), (20, 24, 30), 2, 2)
    for i in range(3):
        for j in range(4):
            x, y = 270 + i * 26, 336 + j * 26
            c.bevel((x, y, x + 18, y + 18), (206, 228, 240) if on else (96, 100, 106),
                    (246, 252, 255) if on else (130, 134, 140), (40, 48, 58), 2, 3)
    for y in (480, 540, 598, 650, 698):
        c.bevel((62, y, 450, y + 13), (92, 86, 78), (58, 52, 46), (240, 235, 224), 4, 6)
    cx, cy = 344, 604
    ring = (204, 22, 20) if on else (112, 22, 20)
    c.ell((cx - 110, cy - 110, cx + 110, cy + 110), (96, 70, 64))
    c.dome((cx - 104, cy - 106, cx + 102, cy + 100), mix(ring, (255, 150, 130), 0.4), mix(ring, (0, 0, 0), 0.45))
    c.ell((cx - 78, cy - 78, cx + 78, cy + 78), mix(ring, (0, 0, 0), 0.5))
    c.dome((cx - 72, cy - 72, cx + 72, cy + 72), (232, 224, 212), (120, 100, 92))
    for a, b in (((-106, 0), (-66, 0)), ((66, 0), (106, 0)), ((0, -106), (0, -66)), ((0, 66), (0, 106))):
        c.line([(cx + a[0], cy + a[1]), (cx + b[0], cy + b[1])], (236, 228, 216), 13)
    c.ell((cx - 52, cy - 52, cx + 52, cy + 52), mix(ring, (0, 0, 0), 0.15))
    c.dome((cx - 42, cy - 42, cx + 42, cy + 42), (216, 214, 208), (70, 66, 64))
    c.ell((cx - 17, cy - 17, cx + 17, cy + 17), (10, 8, 8))
    c.ell((cx - 11, cy - 12, cx - 3, cy - 4), (84, 80, 78))
    return c.done()


def medkit_edge():
    c = C(512, 256, (182, 176, 165))
    c.vgrad((0, 0, 512, 40), (214, 208, 197), (178, 172, 161))
    c.vgrad((0, 44, 512, 128), (112, 106, 97), (148, 142, 131))
    c.rect((0, 36, 512, 46), (70, 64, 58))
    c.rect((0, 126, 512, 142), (228, 222, 211))
    c.vgrad((0, 142, 512, 256), (192, 186, 175), (160, 154, 143))
    c.grain(0.16, 3)
    c.grain(0.10, 22)
    return c.done()



ORANGE = (170, 92, 46)


def orange_plate(c, b, r, up=True, fill=ORANGE):
    light, dark = (232, 158, 100), (76, 36, 16)
    c.bevel(b, fill, light if up else dark, dark if up else light, 5, r)


def hev(on):
    c = C(512, 768, ORANGE)
    c.grain(0.14, 3)
    c.grain(0.16, 26)
    c.rect((0, 0, 512, 8), (226, 150, 94))
    c.rect((0, 0, 8, 768), (214, 138, 84))
    c.rect((504, 0, 512, 768), (86, 42, 20))
    c.rect((0, 752, 512, 768), (150, 72, 36))
    for x in (10, 440):
        c.line([(x, 70), (x, 12), (x + 60, 12)], (112, 56, 26), 9)
    ink = (20, 12, 8)
    c.ell((85, 31, 113, 61), ink)
    c.poly([(70, 62), (128, 62), (134, 126), (122, 128), (118, 92), (114, 116), (84, 116), (80, 92), (76, 128), (64, 126)], ink)
    c.poly([(83, 112), (115, 112), (122, 162), (105, 162), (99, 128), (93, 162), (76, 162)], ink)
    c.rect((122, 86, 142, 112), ink)
    c.line([(92, 74), (106, 74)], (120, 66, 34), 3)
    x = 131
    for part, width in (('H', 80), ('.', 24), ('E', 70), ('.', 24), ('V', 84), ('.', 24)):
        if part == '.':
            c.ell((x + 2, 138, x + 24, 160), ink)
        elif part == 'H':
            c.rect((x, 46, x + 25, 162), ink)
            c.rect((x + 53, 46, x + 78, 162), ink)
            c.rect((x, 90, x + 78, 114), ink)
        elif part == 'E':
            c.d().arc(C.S((x + 2, 46, x + 118, 162)), 92, 268, fill=ink, width=25 * SS)
            c.rect((x + 55, 46, x + 68, 71), ink)
            c.rect((x + 12, 92, x + 62, 115), ink)
            c.rect((x + 55, 137, x + 68, 162), ink)
        else:
            c.poly([(x - 2, 46), (x + 27, 46), (x + 42, 118), (x + 57, 46), (x + 84, 46), (x + 56, 162), (x + 28, 162)], ink)
        x += width
    c.text((434, 56), 'tm', 22, ink)
    orange_plate(c, (22, 192, 238, 744), 26)
    c.grain(0.12, 3, (22, 192, 238, 744))
    for y in (532, 572, 612, 652):
        c.bevel((36, y, 224, y + 18), (146, 76, 38), (80, 38, 18), (222, 148, 92), 4, 8)
    c.ell((34, 222, 168, 356), (96, 46, 22))
    c.dome((40, 226, 164, 350), (218, 138, 82), (118, 58, 28))
    for dx, dy in ((-1, -0.55), (1, -0.8), (-0.75, 0.8), (0.85, 0.75)):
        c.line([(101, 288), (101 + dx * 55, 288 + dy * 55)], (58, 34, 24), 15)
        c.line([(101, 288), (101 + dx * 48, 288 + dy * 48)], (176, 168, 160), 5)
    c.rect((26, 362, 232, 368), (66, 32, 14))
    c.rect((26, 368, 232, 372), (222, 146, 90))
    ink2 = (48, 24, 10)
    c.text((34, 378), 'INSTRUCTIONS:', 17, ink2, 0.86, anchor='lt')
    for i, s in enumerate(('1. Stand close', '2. Grab station', '3. Press button', '4. Wait')):
        c.text((34, 404 + i * 25), s, 17, ink2, 0.92, anchor='lt')
    c.rect((26, 508, 232, 514), (66, 32, 14))
    c.bevel((290, 196, 494, 302), (6, 14, 6) if on else (18, 6, 4), (60, 28, 12), (228, 152, 96), 7, 6)
    col = (52, 236, 40) if on else (250, 26, 16)
    c.glow((300, 206, 484, 292), mix((0, 0, 0), col, 0.5), 0.34, 12, 6)
    mx = 322 if on else 463
    c.ell((mx - 12, 214, mx + 12, 238), col)
    c.poly([(mx - 14, 240), (mx + 14, 240), (mx + 19, 270), (mx + 10, 272), (mx + 9, 292), (mx - 9, 292), (mx - 10, 272), (mx - 19, 270)], col)
    tx = 420 if on else 380
    c.text((tx, 231), 'CHARGER', 30, col, 0.80)
    c.text((tx, 267), 'READY' if on else 'OFFLINE', 30, col, 0.86)
    for y in range(200, 300, 5):
        c.line([(292, y), (492, y)], (0, 0, 0), 0.8)
    orange_plate(c, (288, 336, 496, 450), 8, up=False, fill=(66, 36, 18))
    c.poly([(286, 450), (498, 450), (508, 466), (278, 466)], (206, 130, 78))
    for i, lamp in enumerate(((190, 40, 30), (130, 50, 150), (220, 170, 40), None, None, (40, 140, 110), (40, 90, 110), (190, 36, 28))):
        if lamp:
            x = 310 + i * 25
            c.ell((x - 9, 346, x + 9, 364), (24, 12, 6))
            c.dome((x - 7, 348, x + 7, 362), mix(lamp, (255, 255, 255), 0.4) if on else mix(lamp, (0, 0, 0), 0.55), mix(lamp, (0, 0, 0), 0.7))
    amber = (255, 192, 22) if on else (170, 100, 14)
    for y in (386, 410, 434):
        c.rect((300, y - 6, 362, y + 11), (30, 16, 6), 8)
        c.dome((302, y - 4, 360, y + 9), mix(amber, (255, 255, 255), 0.3), mix(amber, (0, 0, 0), 0.25), shape='rect', r=6, hot=(0, -0.3))
        c.ell((384, y - 4, 396, y + 8), (22, 12, 6))
        c.ell((404, y - 7, 424, y + 13), (30, 16, 6))
        c.dome((406, y - 5, 422, y + 11), mix(amber, (255, 255, 255), 0.3), mix(amber, (0, 0, 0), 0.3))
    for i in range(3):
        for j in range(3):
            x, y = 436 + i * 18 + j * 2, 384 + j * 19
            c.bevel((x, y, x + 13, y + 13), (206, 200, 178) if on else (150, 148, 142), (246, 242, 224), (26, 18, 10), 2, 2)
    c.bevel((292, 490, 490, 716), (8, 12, 8) if on else (10, 4, 3), (58, 28, 12), (226, 150, 94), 7, 6)
    glass = (96, 150, 90) if on else (66, 16, 12)
    c.glow((320, 520, 462, 690), mix((0, 0, 0), glass, 0.6), 0.45, 20, 12)
    def tube(b, k=1.0):
        c.dome(b, mix((0, 0, 0), glass, k), mix((0, 0, 0), glass, 0.18 * k), shape='rect', r=10, hot=(-0.35, -0.2))
    for x0 in (330, 372, 414):
        c.ell((x0, 488 + 6, x0 + 34, 522), mix((0, 0, 0), glass, 0.9))
        c.ell((x0 + 8, 500, x0 + 26, 514), (6, 10, 6))
    tube((318, 524, 468, 548))
    tube((338, 552, 448, 596), 0.85)
    tube((310, 598, 476, 620))
    for x0 in (340, 374, 408, 442):
        c.line([(x0, 552), (x0, 596)], (8, 14, 8), 5)
    c.line([(330, 618), (346, 642), (430, 642), (456, 618)], (130, 62, 30) if on else (60, 18, 10), 9)
    for x0 in (344, 396):
        c.bevel((x0, 656, x0 + 46, 686), (12, 20, 12), mix((0, 0, 0), glass, 0.9), (4, 8, 4), 3, 3)
    for x0 in (302, 364, 426):
        c.dome((x0, 690, x0 + 56, 746), mix((0, 0, 0), glass, 1.0), mix((0, 0, 0), glass, 0.12))
    c.rect((292, 716, 490, 722), (150, 74, 36))
    c.rect((292, 722, 490, 750), ORANGE)
    c.grain(0.12, 3, (292, 716, 490, 750))
    def spline(p, n=26):
        q = [p[0]] + p + [p[-1]]
        out = []
        for i in range(1, len(q) - 2):
            for k in range(n):
                t = k / n
                out.append(tuple(0.5 * (2 * q[i][a] + (q[i + 1][a] - q[i - 1][a]) * t
                                        + (2 * q[i - 1][a] - 5 * q[i][a] + 4 * q[i + 1][a] - q[i + 2][a]) * t * t
                                        + (3 * q[i][a] - q[i - 1][a] - 3 * q[i + 1][a] + q[i + 2][a]) * t ** 3) for a in (0, 1)))
        return out + [p[-1]]
    paths = [spline([(104, 288), (150, 290), (196, 314), (210, 366), (216, 424), (190, 452), (160, 484), (178, 530), (196, 574),
                     (176, 622), (160, 668), (162, 706), (192, 716), (218, 690), (214, 640), (192, 596), (172, 552),
                     (186, 506), (206, 462), (244, 452), (262, 466)])]
    for path in paths:
        c.line([(x + 9, y + 11) for x, y in path], (104, 50, 24), 30)
        c.line(path, (8, 8, 10), 32)
        walked, last = 0.0, path[0]
        for pt in path[1:]:
            walked += ((pt[0] - last[0]) ** 2 + (pt[1] - last[1]) ** 2) ** 0.5
            last = pt
            if walked >= 15:
                walked = 0.0
                c.dome((pt[0] - 15, pt[1] - 15, pt[0] + 15, pt[1] + 15), (112, 118, 126), (10, 10, 14))
    c.dome((86, 268, 126, 308), (150, 154, 160), (20, 18, 18))
    c.poly([(238, 482), (292, 482), (296, 520), (276, 590), (250, 586), (236, 516)], (84, 40, 18))
    c.poly([(244, 488), (286, 488), (289, 518), (272, 580), (254, 578), (242, 514)], (196, 112, 60))
    c.dome((236, 436, 296, 492), (130, 138, 146), (14, 14, 18))
    c.bevel((252, 520, 276, 574), (30, 28, 30), (60, 30, 14), (226, 150, 96), 3, 6)
    c.line([(262, 528), (262, 566)], (130, 134, 140), 6)
    return c.done()


def hev_edge():
    c = C(128, 384, (186, 102, 52))
    c.vgrad((0, 0, 128, 384), (196, 112, 58), (172, 90, 44))
    c.rect((28, 0, 40, 384), (96, 44, 20))
    c.rect((40, 0, 50, 384), (228, 150, 96))
    c.rect((118, 0, 128, 384), (134, 66, 32))
    c.grain(0.14, 3)
    c.grain(0.14, 26)
    return c.done()


TEXTURES = {
    '+0medkit': lambda: medkit(True), '+amedkit': lambda: medkit(False), 'medkitedge1': medkit_edge,
    '+0recharge': lambda: hev(True), '+arecharge': lambda: hev(False), 'rechargeedge1': hev_edge,
    '+0button1': lambda: button1(False), '+abutton1': lambda: button1(True),
    '+0button2': lambda: button_cap((236, 28, 26), False), '+abutton2': lambda: button_cap((240, 30, 28), True),
    '+0button3': lambda: button_cap((244, 206, 16), False), '+abutton3': lambda: button_cap((250, 214, 18), True),
    '+0button4': lambda: button4(False), '+abutton4': lambda: button4(True),
    '+0elev_down': lambda: lift2(False, True), '+aelev_down': lambda: lift2(False, False),
    '+0elev_up': lambda: lift2(True, False), '+aelev_up': lambda: lift2(False, False),
    '+0elev_down2': lambda: lift1(False, False), '+aelev_down2': lambda: lift1(False, True),
    '+0elev_up2': lambda: lift1(True, False), '+aelev_up2': lambda: lift1(True, True),
    '+0metswitch1': lambda: metswitch(False), '+ametswitch1': lambda: metswitch(True),
}


def main():
    wad = read_wad(sys.argv[1])
    out = [b'RCRB', struct.pack('<I', len(TEXTURES))]
    made = []
    for name, draw in TEXTURES.items():
        global SS, Q
        SS, Q = (4, 1.3125) if name in FINE else (3, 1.0)
        orig, im = wad[name], draw()
        assert im.width * orig.height == im.height * orig.width, name
        out += [struct.pack('<16sHH', name.encode(), im.width, im.height),
                orig.resize((THUMB, THUMB), Image.BOX).tobytes(), im.tobytes()]
        made.append((name, orig, im))
    open(sys.argv[2], 'wb').write(b''.join(out))
    if len(sys.argv) > 3:
        cw, ch, cols = 400, 330, 4
        sheet = Image.new('RGB', (cw * cols, ch * ((len(made) + cols - 1) // cols)), (40, 40, 40))
        for i, (name, orig, im) in enumerate(made):
            f = min(194 / im.width, 300 / im.height)
            size = (round(im.width * f), round(im.height * f))
            x, y = i % cols * cw, i // cols * ch
            sheet.paste(orig.resize(size, Image.BILINEAR), (x + 2, y + 2))
            sheet.paste(im.resize(size, Image.LANCZOS), (x + 200, y + 2))
            ImageDraw.Draw(sheet).text((x + 4, y + 312), name, fill=(255, 255, 255))
        sheet.save(sys.argv[3])


main()
