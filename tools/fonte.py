"""Gera a família embutida "Fira Code DPC" com as medidas das imagens oficiais do LazyVim.

A configuração do kitty usada nelas (github.com/folke/dot, dezembro de 2022):
    font_family FiraCode Nerd Font        font_size 12
    italic_font Victor Mono Medium        adjust_column_width -1
    font_features +ss03
A 12 pt (16 px) cada coluna tem 9 px, e não 10; aqui essa largura vai dentro da própria fonte.

Uso: python tools/fonte.py <pasta da FiraCode> <pasta da VictorMono> third_party/fira-code
As pastas são os pacotes FiraCode e VictorMono da Nerd Fonts 3.5.1. Requer fonttools.
"""
import pathlib
import site
import sys

sys.path.append(site.getusersitepackages())
from fontTools import subset
from fontTools.misc.transform import Transform
from fontTools.pens.recordingPen import DecomposingRecordingPen
from fontTools.pens.transformPen import TransformPen
from fontTools.pens.ttGlyphPen import TTGlyphPen
from fontTools.ttLib import TTFont, newTable
from fontTools.ttLib.scaleUpem import scale_upem

FAMILY = "Fira Code DPC"
UPEM = 1950
CELL = round(UPEM * 9 / 16)
ASCENT, DESCENT = 1800, 600


def build(src, out, style, bold, italic, icons, alt_ampersand=False):
    font = TTFont(src)
    if alt_ampersand:  # ss03: o "&" alternativo
        for table in font["cmap"].tables:
            if 0x26 in table.cmap:
                table.cmap[0x26] = "ampersand.ss03"
    opt = subset.Options()
    opt.layout_features = ["calt", "ccmp", "locl", "mark", "mkmk"]
    opt.hinting = font["head"].unitsPerEm == UPEM  # as instruções não sobrevivem à mudança de escala
    opt.name_IDs = ["*"]
    opt.drop_tables += ["PfEd"]
    opt.glyph_names = True
    s = subset.Subsetter(opt)
    s.populate(unicodes=[c for c in font.getBestCmap() if icons or not (0xE000 <= c <= 0xF8FF or c >= 0xF0000)])
    s.subset(font)
    old = max(a for a, _ in font["hmtx"].metrics.values())
    if font["head"].unitsPerEm != UPEM:
        old = round(old * UPEM / font["head"].unitsPerEm)
        scale_upem(font, UPEM)

    glyf, hmtx, squeeze = font["glyf"], font["hmtx"], CELL / old
    joined = {g for c, g in font.getBestCmap().items() if 0x2500 <= c <= 0x259F or 0xE0A0 <= c <= 0xE0D7}
    change = {}
    for name in font.getGlyphOrder():
        g = glyf[name]
        if not g.numberOfContours or not hmtx[name][0]:
            continue
        if name in joined or g.xMin < -150 or g.xMax > old + 150:
            change[name] = Transform(squeeze, 0, 0, 1, 0, 0)  # ligaduras e blocos: ocupam a largura toda
        elif g.xMax > CELL:
            width = g.xMax - g.xMin
            change[name] = Transform().translate(round(CELL - g.xMax if width <= CELL else (CELL - width) / 2 - g.xMin), 0)

    def touched(name):
        g = glyf[name]
        return name in change or (g.isComposite() and any(touched(c.glyphName) for c in g.components))

    glyphs, new = font.getGlyphSet(), {}
    for name in font.getGlyphOrder():
        g, t = glyf[name], change.get(name, Transform())
        if not touched(name):
            continue
        if g.isComposite():
            rec, pen = DecomposingRecordingPen(glyphs), TTGlyphPen(None)
            glyphs[name].draw(rec)
            rec.replay(TransformPen(pen, t))
            new[name] = pen.glyph()
        else:
            g.coordinates.transform(((t[0], 0), (0, 1)))
            g.coordinates.translate((t[4], 0))
            g.coordinates.toInt()
            new[name] = g
    for name, g in new.items():
        glyf[name] = g
    for name in font.getGlyphOrder():
        g = glyf[name]
        g.recalcBounds(glyf)
        hmtx[name] = (CELL if hmtx[name][0] else 0, g.xMin if g.numberOfContours else 0)

    h, o = font["hhea"], font["OS/2"]
    h.ascent = o.sTypoAscender = o.usWinAscent = ASCENT
    h.descent = o.sTypoDescender = -DESCENT
    o.usWinDescent = DESCENT
    h.lineGap = o.sTypoLineGap = 0
    o.xAvgCharWidth = CELL
    o.usWeightClass = 700 if bold else 400
    o.fsSelection = (o.fsSelection & ~0x61) | (0x20 if bold else 0) | (0x01 if italic else 0) | (0 if bold or italic else 0x40)
    font["head"].macStyle = (1 if bold else 0) | (2 if italic else 0)
    font["post"].isFixedPitch = 1
    if not opt.hinting:
        font["gasp"] = newTable("gasp")
        font["gasp"].version, font["gasp"].gaspRange = 1, {0xFFFF: 0x0A}  # só suavizar
    o.panose.bProportion = 9
    names = font["name"]
    names.names = [n for n in names.names if n.nameID in (0, 5, 13, 14)]
    full = FAMILY if style == "Regular" else f"{FAMILY} {style}"
    for i, text in ((1, FAMILY), (2, style), (3, full), (4, full), (6, full.replace(" ", ""))):
        names.setName(text, i, 3, 1, 0x409)
    font["post"].formatType = 3.0
    font.save(out)
    print(out.name, out.stat().st_size)


if __name__ == "__main__":
    fira, victor, out = map(pathlib.Path, sys.argv[1:4])
    build(fira / "FiraCodeNerdFontMono-Regular.ttf", out / "FiraCodeDPC-Regular.ttf", "Regular", False, False, True, True)
    build(fira / "FiraCodeNerdFontMono-Bold.ttf", out / "FiraCodeDPC-Bold.ttf", "Bold", True, False, False)
    build(victor / "VictorMonoNerdFontMono-MediumItalic.ttf", out / "FiraCodeDPC-Italic.ttf", "Italic", False, True, False)
    build(victor / "VictorMonoNerdFontMono-BoldItalic.ttf", out / "FiraCodeDPC-BoldItalic.ttf", "Bold Italic", True, True, False)
