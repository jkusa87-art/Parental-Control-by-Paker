# Ikona programu i obrazy instalatora: pomarańczowy zegar z sylwetką rodzica i dziecka na granacie.
from PIL import Image, ImageDraw
import math, os
root = os.path.join(os.path.dirname(os.path.abspath(__file__)), "..")
def icon(S=1024, hand=0):
    im = Image.new("RGBA", (S, S), (0, 0, 0, 0)); d = ImageDraw.Draw(im); k = S / 1024
    b = lambda *v: tuple(x * k for x in v)
    d.rounded_rectangle(b(32, 32, 992, 992), 200 * k, fill=(30, 41, 59, 255))
    d.ellipse(b(152, 152, 872, 872), fill=(240, 138, 36, 255)); d.ellipse(b(212, 212, 812, 812), fill="white")
    for a in range(0, 360, 90):
        x, y = 512 + 250 * math.cos(math.radians(a)), 512 + 250 * math.sin(math.radians(a)); d.ellipse(b(x - 20, y - 20, x + 20, y + 20), fill=(240, 138, 36, 255))
    def person(cx, top, s, c):
        d.ellipse(b(cx - 62 * s, top, cx + 62 * s, top + 124 * s), fill=c); d.rounded_rectangle(b(cx - 90 * s, top + 142 * s, cx + 90 * s, 706), 70 * s * k, fill=c)
    person(440, 340, 1, (30, 41, 59, 255)); person(610, 470, .72, (240, 138, 36, 255))
    if hand is not None:
        a = math.radians(-60 + hand); d.line(b(512, 512, 512 + 1, 512), width=1)
        x, y = 512 + 330 * math.cos(a), 512 + 330 * math.sin(a); d.ellipse(b(x - 38, y - 38, x + 38, y + 38), fill=(30, 41, 59, 255))
    return im
icon().resize((256, 256), Image.LANCZOS).save(root + "/res/icon.ico", sizes=[(s, s) for s in (16, 24, 32, 48, 64, 128, 256)])
icon().resize((512, 512), Image.LANCZOS).save(root + "/res/icon.png")
def side(h):
    im = Image.new("RGB", (328, 628), (246, 247, 249)); d = ImageDraw.Draw(im)
    for y in range(628): d.line((0, y, 328, y), fill=tuple(int(a + (b - a) * y / 628) for a, b in zip((30, 41, 59), (62, 82, 115))))
    i = icon(1024, h).resize((220, 220), Image.LANCZOS); im.paste(i, (54, 190), i); return im
for n in range(4): side(n * 30).save(root + f"/installer/welcome-{n + 1}.bmp")
side(0).save(root + "/installer/welcome.bmp")
h = Image.new("RGB", (300, 114), "white"); i = icon().resize((96, 96), Image.LANCZOS); h.paste(i, (190, 9), i); h.save(root + "/installer/header.bmp")
# klatki animacji (512 px, przezroczyste tło) i ikona na stronę: punkt obchodzi zegar
os.makedirs(root + "/art", exist_ok=True)
frames = [icon(1024, n * 72).resize((512, 512), Image.LANCZOS) for n in range(5)]
for n, f in enumerate(frames): f.save(root + f"/art/ikona-{n + 1}.webp", lossless=True)
frames[0].save(root + "/art/icon.png")
smooth = [icon(1024, n * 18).resize((256, 256), Image.LANCZOS) for n in range(20)]
smooth[0].save(root + "/art/parental-control-anim.webp", save_all=True, append_images=smooth[1:], duration=[700] + [55] * 19, loop=0, lossless=True)
