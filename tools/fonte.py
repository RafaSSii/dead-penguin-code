"""Gera a família embutida "JetBrainsMono Nerd Font Medium".

O desenho e as medidas são os oficiais. Só mudam os nomes, para o peso Medium, o negrito e os itálicos
formarem uma família única no Windows, e saem os ícones repetidos (ficam apenas no peso normal).

Uso: python tools/fonte.py <pasta do pacote JetBrainsMono da Nerd Fonts 3.5.1> third_party/jetbrains-mono
Requer fonttools.
"""
import pathlib
import site
import sys

sys.path.append(site.getusersitepackages())
from fontTools import subset
from fontTools.ttLib import TTFont

FAMILY = "JetBrainsMono Nerd Font Medium"


def build(src, out, style, bold=False, italic=False):
    font = TTFont(src)
    icons = not (bold or italic)
    opt = subset.Options()
    opt.layout_features = ["calt", "ccmp", "locl", "mark", "mkmk"]
    opt.name_IDs = ["*"]
    opt.drop_tables += ["PfEd"]
    s = subset.Subsetter(opt)
    s.populate(unicodes=[c for c in font.getBestCmap() if icons or not (0xE000 <= c <= 0xF8FF or c >= 0xF0000)])
    s.subset(font)
    o = font["OS/2"]
    o.usWeightClass = 700 if bold else 400  # o Medium é o peso normal da família
    o.fsSelection = (o.fsSelection & ~0x61) | (0x20 if bold else 0) | (0x01 if italic else 0) | (0x40 if icons else 0)
    font["head"].macStyle = (1 if bold else 0) | (2 if italic else 0)
    names = font["name"]
    names.names = [n for n in names.names if n.nameID in (0, 5, 13, 14)]
    full = FAMILY if icons else f"{FAMILY} {style}"
    for i, text in ((1, FAMILY), (2, style), (3, full), (4, full), (6, full.replace(" ", ""))):
        names.setName(text, i, 3, 1, 0x409)
    font.save(out)
    print(out.name, out.stat().st_size)


if __name__ == "__main__":
    src, out = map(pathlib.Path, sys.argv[1:3])
    name = "JetBrainsMonoNerdFontMono-{}.ttf"
    build(src / name.format("Medium"), out / name.format("Medium"), "Regular")
    build(src / name.format("Bold"), out / name.format("Bold"), "Bold", bold=True)
    build(src / name.format("MediumItalic"), out / name.format("MediumItalic"), "Italic", italic=True)
    build(src / name.format("BoldItalic"), out / name.format("BoldItalic"), "Bold Italic", bold=True, italic=True)
