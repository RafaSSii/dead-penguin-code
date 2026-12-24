"""Prepara a JetBrainsMono Nerd Font Mono embutida no programa. Requer fonttools.

Uso: python tools/gen_fonts.py PASTA_COM_OS_TTF   (JetBrainsMono.tar.xz da Nerd Fonts v3.5.1)
Os ícones (área de uso privado) ficam só na variante Regular; as ligaduras saem porque o GDI não as usa.
"""
import pathlib
import sys

from fontTools import subset
from fontTools.ttLib import TTFont

OUT = pathlib.Path(__file__).resolve().parent.parent / "third_party/jetbrains-mono"
for style in ("Regular", "Bold", "Italic"):
    font = TTFont(pathlib.Path(sys.argv[1]) / f"JetBrainsMonoNerdFontMono-{style}.ttf")
    icon = lambda c: 0xE000 <= c <= 0xF8FF or c >= 0xF0000
    opt = subset.Options(layout_features=[], name_IDs=["*"], name_languages=["*"], notdef_outline=True)
    s = subset.Subsetter(opt)
    s.populate(unicodes=[c for c in font.getBestCmap() if style == "Regular" or not icon(c)])
    s.subset(font)
    path = OUT / f"JetBrainsMonoNerdFontMono-{style}.ttf"
    font.save(path)
    print(style, path.stat().st_size, font["name"].getDebugName(1), "|", font["name"].getDebugName(2))
