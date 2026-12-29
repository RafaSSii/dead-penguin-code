#pragma once
#include "theme.h"

// Ícone da Nerd Font embutida, com a cor que ele tem na paleta do tema.
struct Icon { const wchar_t *glyph; Hue hue; };
const Icon &FileIcon(const std::wstring &name);
