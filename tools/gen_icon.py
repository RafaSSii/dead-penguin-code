"""Desenha o ícone (um pinguim fora de combate) em res/app.ico e docs/icon.png. Requer Pillow."""
import pathlib

from PIL import Image, ImageDraw

ROOT = pathlib.Path(__file__).resolve().parent.parent
S = 1024
im = Image.new("RGBA", (S, S))
d = ImageDraw.Draw(im)
BASE, DARK, WHITE, PEACH, RED = "#cba6f7", "#11111b", "#eff1f5", "#fab387", "#f38ba8"
d.rounded_rectangle((16, 16, S - 16, S - 16), 220, fill=BASE)
d.ellipse((250, 830, 480, 930), fill=PEACH)   # pés
d.ellipse((544, 830, 774, 930), fill=PEACH)
d.ellipse((130, 430, 330, 800), fill=DARK)    # asas
d.ellipse((694, 430, 894, 800), fill=DARK)
d.rounded_rectangle((220, 110, 804, 890), 290, fill=DARK)  # corpo
d.ellipse((310, 440, 714, 870), fill=WHITE)   # barriga
d.ellipse((270, 210, 530, 520), fill=WHITE)   # rosto
d.ellipse((494, 210, 754, 520), fill=WHITE)
for cx in (405, 619):                         # olhos em X
    for a, b in (((-58, -58), (58, 58)), ((-58, 58), (58, -58))):
        p, q = (cx + a[0], 345 + a[1]), (cx + b[0], 345 + b[1])
        d.line((p, q), fill=DARK, width=38)
        for x, y in (p, q):
            d.ellipse((x - 19, y - 19, x + 19, y + 19), fill=DARK)
d.rounded_rectangle((500, 500, 580, 610), 40, fill=RED)    # língua
d.polygon(((420, 440), (604, 440), (512, 545)), fill=PEACH)  # bico
(ROOT / "docs").mkdir(exist_ok=True)
big = im.resize((256, 256), Image.LANCZOS)
big.save(ROOT / "docs/icon.png")
big.save(ROOT / "res/app.ico", sizes=[(n, n) for n in (16, 20, 24, 32, 40, 48, 64, 128, 256)])
