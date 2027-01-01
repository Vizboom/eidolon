"""Paints Art/Fx/Spells.png, the sheet that every spell, flame and spark is cut from: python3 Art/Tools/spells.py
Sixteen pictures, four to a row, in the order of Eidolon::Spells::ELook. White is there and black is not; the game gives the colour."""
import math
import os
import numpy as np
from PIL import Image, ImageDraw, ImageFilter

SIDE, EDGE = 512, 20  # of each picture, and the empty margin that keeps neighbours from bleeding in as it shrinks
rng = np.random.default_rng(11)
y, x = np.mgrid[0:SIDE, 0:SIDE]
X, Y = (x + .5) / SIDE * 2 - 1, (y + .5) / SIDE * 2 - 1  # -1 to 1, Y downwards
R, A = np.hypot(X, Y), np.arctan2(Y, X)


def smooth(a, b, v):
    t = np.clip((v - a) / (b - a), 0, 1)
    return t * t * (3 - 2 * t)


def noise(octaves=5, first=4, wrap=False):
    """Cloudy noise from 0 to 1."""
    out, total = np.zeros((SIDE, SIDE)), 0
    for o in range(octaves):
        n = first * 2 ** o
        grid = rng.random((n + 3, n + 3))
        big = np.asarray(Image.fromarray((grid * 255).astype(np.uint8)).resize((SIDE + SIDE * 3 // n, SIDE + SIDE * 3 // n), Image.BICUBIC), float)[:SIDE, :SIDE] / 255
        out += big * .5 ** o
        total += .5 ** o
    out /= total
    return np.clip((out - out.min()) / (out.max() - out.min()), 0, 1)


def drawn(paint, blur=0.0):
    """Lines drawn at four times the size."""
    big = Image.new('L', (SIDE * 4, SIDE * 4), 0)
    paint(ImageDraw.Draw(big), lambda u, v: ((u + 1) * SIDE * 2, (v + 1) * SIDE * 2), SIDE * 2)
    small = big.resize((SIDE, SIDE), Image.LANCZOS)
    return np.asarray(small.filter(ImageFilter.GaussianBlur(blur)) if blur else small, float) / 255


def lit(lines, soft=9, glow=.9):
    """Lines with light spilling from them."""
    img = Image.fromarray((lines * 255).astype(np.uint8))
    return np.clip(lines + glow * np.asarray(img.filter(ImageFilter.GaussianBlur(soft)), float) / 255 * 1.6 + .35 * np.asarray(img.filter(ImageFilter.GaussianBlur(soft * 3)), float) / 255, 0, 1)


def glow():
    return np.clip(np.exp(-R ** 2 * 5.5) * .75 + np.exp(-R ** 2 * 40) * .5, 0, 1) * smooth(1, .75, R)


def flare():
    rays = sum(np.exp(-(np.abs(np.sin((A - t) * 1)) * R * w) ** 2 * 900) * np.exp(-R * s) for t, w, s in ((0, 1, 2.6), (math.pi / 2, 1, 2.6), (math.pi / 4, 1.3, 5), (-math.pi / 4, 1.3, 5), (.35, 1.6, 6), (1.9, 1.6, 6), (1.15, 1.8, 6.5), (2.7, 1.8, 6.5)))
    return np.clip(rays * .9 + np.exp(-R ** 2 * 60) + np.exp(-R ** 2 * 9) * .22, 0, 1) * smooth(1, .7, R)


def streak():
    """A tapering streak, its bright head to the right."""
    along = (X + 1) / 2
    wide = (.05 + .3 * along ** 1.5) * np.sqrt(np.clip((.92 - X) / .4, 0, 1)) + .004
    body = np.exp(-(Y / wide) ** 2 * 3) * along ** 1.6 * smooth(.95, .6, X)
    return np.clip(body + np.exp(-(((X - .62) / .2) ** 2 + (Y / .16) ** 2) * 1.6) * .8, 0, 1) * smooth(-1, -.8, X)


def smoke():
    n = noise(6, 3)
    edge = R + (noise(5, 4) - .5) * .75
    return np.clip(smooth(.95, .12, edge) * (.35 + .75 * n), 0, 1) * smooth(1, .8, R)


def flame():
    """One tongue of fire, its tip at the top."""
    up = (1 - Y) / 2  # 0 at the foot
    bend = .16 * np.sin(up * 5.2 + .6) * up + (noise(4, 4) - .5) * .32 * up
    wide = .5 * np.sin(np.clip(up * 1.12, 0, 1) * math.pi) ** .75 * (1 - up * .45) + .02
    d = np.abs(X - bend) / wide
    body = smooth(1.05, .15, d) * smooth(0, .12, up) * smooth(1, .72, up)
    lick = .6 + .55 * noise(5, 5)
    heart = np.exp(-((X - bend) / .2) ** 2 * 2 - ((up - .26) / .2) ** 2)
    return np.clip(body * lick * .85 + heart * .55, 0, 1)


def shard():
    """A splinter of ice, point upwards."""
    def paint(d, at, unit):
        d.polygon([at(0, -.94), at(.2, -.2), at(.13, .78), at(-.02, .93), at(-.17, .7), at(-.22, -.1)], fill=120)
        d.polygon([at(0, -.94), at(.2, -.2), at(.13, .78), at(.02, .1)], fill=205)
        d.polygon([at(0, -.94), at(.02, .1), at(-.02, .93), at(-.1, .2)], fill=165)
        d.line([at(0, -.94), at(.02, .1), at(-.02, .93)], fill=255, width=14)
        d.line([at(0, -.94), at(.2, -.2), at(.13, .78)], fill=255, width=12)
        d.line([at(0, -.94), at(-.22, -.1), at(-.17, .7), at(-.02, .93)], fill=235, width=10)
    return lit(drawn(paint), 7, .35)


def leaf():
    """A thorned leaf."""
    def paint(d, at, unit):
        side = [(0, -.92), (.16, -.62), (.3, -.5), (.27, -.3), (.42, -.1), (.33, .08), (.4, .3), (.22, .44), (.12, .66), (0, .74)]
        d.polygon([at(*p) for p in side] + [at(-u, v) for u, v in reversed(side)], fill=185)
        d.line([at(0, -.9), at(0, .95)], fill=255, width=22)
        for v in (-.45, -.15, .15, .4):
            d.line([at(0, v + .16), at(.3, v - .06)], fill=90, width=12)
            d.line([at(0, v + .16), at(-.3, v - .06)], fill=90, width=12)
    return drawn(paint, .8)


def glob():
    """A drop of something thick, with the light catching it."""
    edge = R + (noise(3, 3) - .5) * .18
    body = smooth(.8, .68, edge) * (.42 + .4 * smooth(.2, .78, edge))
    shine = np.exp(-(((X + .28) / .16) ** 2 + ((Y + .34) / .11) ** 2)) + .5 * np.exp(-(((X - .3) / .12) ** 2 + ((Y - .36) / .08) ** 2))
    return np.clip(body + shine * smooth(.8, .6, edge), 0, 1)


def ring():
    """The front of a blast: sharp outside, trailing away inside."""
    edge = R + (noise(5, 6) - .5) * .05
    tail = np.where(edge < .88, np.exp(-(.88 - edge) * 5.5), np.exp(-((edge - .88) / .022) ** 2))
    rays = .62 + .5 * np.interp((A + math.pi) / (2 * math.pi), np.linspace(0, 1, 181), np.append(r := rng.random(180), r[0]))
    return np.clip(tail * (.25 + .75 * smooth(.35, .9, edge)) * rays + np.exp(-((edge - .87) / .02) ** 2) * .6, 0, 1) * smooth(1, .93, R)


def strokes(d, at, glyph, angle, far, size, width):
    """A letter of straight strokes, set round a circle with its foot inwards."""
    c, s = math.cos(angle), math.sin(angle)
    for line in glyph:
        d.line([at(c * (far + v * size) - s * u * size, s * (far + v * size) + c * u * size) for u, v in line], fill=255, width=width)


RUNES = [[[(0, -1), (0, 1)], [(0, .9), (.6, .3)], [(0, .2), (.6, -.4)]], [[(-.5, -1), (-.5, 1)], [(.5, -1), (.5, 1)], [(-.5, .4), (.5, -.4)]], [[(0, -1), (0, 1)], [(-.6, .2), (0, 1), (.6, .2)]],
         [[(-.5, -1), (.5, 0), (-.5, 1)]], [[(-.5, -1), (.5, 1)], [(.5, -1), (-.5, 1)]], [[(0, -1), (0, 1)], [(-.5, .5), (.5, -.1)]], [[(-.5, -1), (-.5, 1), (.5, .3), (-.5, -.1)]], [[(-.5, 1), (-.5, -.2), (.5, .2), (.5, -1)]],
         [[(0, -1), (-.55, 0), (0, 1), (.55, 0), (0, -1)]], [[(-.5, -1), (0, .1), (.5, -1)], [(0, .1), (0, 1)]]]


def circle(d, at, unit, far, width):
    d.ellipse([*at(-far, -far), *at(far, far)], outline=255, width=width)


def sigil():
    """A summoning circle: rings, runes and a seven-pointed star."""
    def paint(d, at, unit):
        for far, width in ((.93, 14), (.72, 9), (.38, 8)):
            circle(d, at, unit, far, width)
        for i in range(21):
            strokes(d, at, RUNES[(i * 7 + i // 3) % len(RUNES)], i * 2 * math.pi / 21, .825, .058, 9)
        star = [at(.72 * math.cos(i * 6 * math.pi / 7 - math.pi / 2), .72 * math.sin(i * 6 * math.pi / 7 - math.pi / 2)) for i in range(8)]
        d.line(star, fill=215, width=8)
        for i in range(7):
            a = i * 2 * math.pi / 7 + math.pi / 2
            u, v = .55 * math.cos(a), .55 * math.sin(a)
            d.ellipse([*at(u - .05, v - .05), *at(u + .05, v + .05)], outline=255, width=8)
    return lit(drawn(paint), 8, .55) * smooth(1, .955, R)


def sun():
    """A holy circle: a cross in a ring of rays."""
    def paint(d, at, unit):
        for far, width in ((.93, 12), (.87, 6), (.5, 12)):
            circle(d, at, unit, far, width)
        for i in range(24):
            a, half = i * 2 * math.pi / 24, .075 if i % 2 else .1
            tip = .68 if i % 2 else .83
            d.polygon([at(.54 * math.cos(a - half), .54 * math.sin(a - half)), at(tip * math.cos(a), tip * math.sin(a)), at(.54 * math.cos(a + half), .54 * math.sin(a + half))], outline=255, fill=130 if i % 2 else 210)
        for a in (0, math.pi / 2, math.pi, -math.pi / 2):
            c, s = math.cos(a), math.sin(a)
            d.polygon([at(c * f - s * w, s * f + c * w) for f, w in ((.03, .03), (.44, .12), (.38, 0), (.44, -.12), (.03, -.03))], fill=235)
    return lit(drawn(paint), 9, .6) * smooth(1, .955, R)


def briar():
    """A circle of twisted thorn."""
    def paint(d, at, unit):
        for turn, swell in ((0, .055), (math.pi, .055)):
            ring_ = [(.8 + swell * math.sin(i * 9 * 2 * math.pi / 360 + turn)) for i in range(361)]
            d.line([at(f * math.cos(math.radians(i)), f * math.sin(math.radians(i))) for i, f in enumerate(ring_)], fill=225, width=20)
            for i in range(0, 360, 20):
                a, f = math.radians(i + (10 if turn else 0)), ring_[i]
                way = .1 if (i // 20) % 2 else -.1
                d.polygon([at(f * math.cos(a - .035), f * math.sin(a - .035)), at((f + way) * math.cos(a + .05), (f + way) * math.sin(a + .05)), at(f * math.cos(a + .035), f * math.sin(a + .035))], fill=255)
        circle(d, at, unit, .55, 7)
        for i in range(3):
            a = i * 2 * math.pi / 3 - math.pi / 2
            leafs = [(.08, 0), (.24, .1), (.52, 0), (.24, -.1)]
            d.polygon([at(f * math.cos(a) - w * math.sin(a), f * math.sin(a) + w * math.cos(a)) for f, w in leafs], outline=255, fill=120)
    return lit(drawn(paint), 8, .5) * smooth(1, .955, R)


def cracks():
    """A floor broken from the middle."""
    def paint(d, at, unit):
        def run(u, v, a, left, width):
            while left > 0 and width > 1.5:
                step = .05 + rng.random() * .07
                a += (rng.random() - .5) * .85
                n = u + math.cos(a) * step, v + math.sin(a) * step
                if math.hypot(*n) > .95:
                    return
                d.line([at(u, v), at(*n)], fill=255, width=int(width))
                u, v = n
                left -= step
                width *= .88
                if rng.random() < .3:
                    run(u, v, a + (1 if rng.random() < .5 else -1) * (.5 + rng.random() * .5), left * .55, width * .7)
        for i in range(11):
            run(0, 0, i * 2 * math.pi / 11 + rng.random() * .3, .7 + rng.random() * .3, 40)
    return lit(drawn(paint), 10, .6) * smooth(.98, .55, R)


def wisp():
    """A soul: a pale head, hollow-eyed, trailing away below."""
    up = (1 - Y) / 2
    bend = .2 * np.sin(up * 6.5) * (1 - up) ** 1.1
    wide = .09 + .34 * smooth(.2, .74, up) * smooth(1.02, .8, up) ** .6
    body = smooth(1.1, .3, np.abs(X - bend) / wide) * smooth(.02, .5, up) * smooth(.99, .9, up) * (.45 + .5 * noise(5, 4))
    head = np.exp(-((X / .21) ** 2 + ((Y + .55) / .27) ** 2) ** 2 * .9) * .5
    eyes = sum(np.exp(-(((X - s * .105) / .068) ** 2 + ((Y + .56 + s * X * .5) / .06) ** 2)) for s in (-1, 1)) + .7 * np.exp(-((X / .07) ** 2 + ((Y + .3) / .13) ** 2))
    return np.clip((body + head) * (1 - .8 * np.clip(eyes, 0, 1)), 0, 1)


def slash():
    """The path of a blade: a crescent bulging to the right."""
    far = np.hypot(X + .55, Y * .92)
    turn = np.arctan2(Y * .92, X + .55)
    taper = smooth(1.12, .15, np.abs(turn))
    outer, inner = 1.36, 1.36 - .5 * taper
    body = smooth(outer, outer - .035, far) * smooth(inner - .04, outer, far) ** 1.4 * taper
    lines = .7 + .45 * np.interp(far, np.linspace(0, 2, 160), rng.random(160))
    return np.clip(body * lines * 1.1 + np.exp(-((far - outer + .03) / .018) ** 2) * taper * .8, 0, 1) * smooth(1, .9, np.abs(Y)) * smooth(1, .93, X)


def band():
    """For ribbons and the floor: bright along the top edge, gone by the bottom. Across it is the same all the way."""
    down = (Y + 1) / 2
    fibres = np.interp(down, np.linspace(0, 1, 60), rng.random(60))
    return np.clip((1 - down) ** 2.2 * (.72 + .28 * fibres) + np.exp(-(down / .05) ** 2) * .5, 0, 1)


sheet = np.zeros((SIDE * 4, SIDE * 4))
for i, paint in enumerate((glow, flare, streak, smoke, flame, shard, leaf, glob, ring, sigil, sun, briar, cracks, wisp, slash, band)):
    picture = paint()
    if paint is not band:
        rim = np.minimum.reduce([x, y, SIDE - 1 - x, SIDE - 1 - y])
        picture = picture * np.clip(rim / EDGE, 0, 1)
    sheet[i // 4 * SIDE:(i // 4 + 1) * SIDE, i % 4 * SIDE:(i % 4 + 1) * SIDE] = picture
out = os.path.join(os.path.dirname(os.path.dirname(os.path.abspath(__file__))), 'Fx', 'Spells.png')
Image.fromarray((np.clip(sheet, 0, 1) * 255 + .5).astype(np.uint8)).save(out, optimize=True)
print(out, os.path.getsize(out) // 1024, 'KB')
