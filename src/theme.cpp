#include "theme.h"

#include "lexer_styles.inc"

namespace {

constexpr COLORREF Hex(unsigned v) { return RGB((v >> 16) & 0xFF, (v >> 8) & 0xFF, v & 0xFF); }

// "Classic Plus", o tema padrão do Dev-C++ (Source/DefaultFiles.rc do Embarcadero Dev-C++).
const Theme kDevCpp = {
	L"Dev-C++ (claro)", false,
	Hex(0xFFFFFF), Hex(0x000000), Hex(0xCCFFFF), Hex(0x000080), Hex(0xFFFFFF), Hex(0x000000),
	Hex(0xF0F0F0), Hex(0x000000), Hex(0x000000), Hex(0xC8C8C8), Hex(0xFF9632), Hex(0xD0D0D0), Hex(0xFF0000),
	true,
	Hex(0xFFFFFF), Hex(0x000000), Hex(0x5A5A5A), Hex(0xF0F0F0), Hex(0xFFFFFF), Hex(0xC4C4C4), Hex(0x0078D7),
	Hex(0xE1E1E1), Hex(0xFFFFFF),
	Hex(0xFFFFFF),
	{Hex(0x0063B1), Hex(0x107C10), Hex(0x800080), Hex(0xC00000), Hex(0xB84A00), Hex(0x8A6A00), Hex(0x007A7A), Hex(0x5A5A5A)},
	{
		{Hex(0x000000)},               // Text
		{Hex(0x0078D7), false, true},  // Comment
		{Hex(0x000000), true},         // Keyword
		{Hex(0x000000)},               // Type (string, vector: o Dev-C++ não os destaca)
		{Hex(0x0000FF), true},         // String
		{Hex(0x000000)},               // Char
		{Hex(0x0000FF)},               // Escape
		{Hex(0x800080)},               // Number
		{Hex(0x008000)},               // Preproc
		{Hex(0xFF0000), true},         // Operator
		{Hex(0x000000)},               // Function
		{Hex(0x000000), true},         // Tag
		{Hex(0x008000)},               // Attribute
		{Hex(0x800080)},               // Constant
		{Hex(0x800000)},               // Error
		{Hex(0x000000), true},         // Heading
		{Hex(0x000000), false, true},  // Emph
		{Hex(0x000000), true},         // Strong
		{Hex(0x0000FF)},               // Link
		{Hex(0x008000)},               // Added
		{Hex(0xFF0000)},               // Deleted
		{Hex(0x800080)},               // Changed
	},
};

// Paleta oficial: https://github.com/catppuccin/palette
const Theme kMocha = {
	L"Catppuccin Mocha (escuro)", true,
	Hex(0x1E1E2E), Hex(0xCDD6F4), Hex(0x2A2B3C), Hex(0x45475A), Hex(0xCDD6F4), Hex(0xF5E0DC),
	Hex(0x1E1E2E), Hex(0x7F849C), Hex(0xB4BEFE), Hex(0x45475A), Hex(0x94E2D5), Hex(0x45475A), Hex(0xF5C2E7),
	false,
	Hex(0x181825), Hex(0xCDD6F4), Hex(0xA6ADC8), Hex(0x11111B), Hex(0x1E1E2E), Hex(0x313244), Hex(0xCBA6F7),
	Hex(0x313244), Hex(0x181825),
	Hex(0x181825),
	{Hex(0x89B4FA), Hex(0xA6E3A1), Hex(0xCBA6F7), Hex(0xF38BA8), Hex(0xFAB387), Hex(0xF9E2AF), Hex(0x94E2D5), Hex(0x9399B2)},
	{
		{Hex(0xCDD6F4)},               // Text        text
		{Hex(0x9399B2), false, true},  // Comment     overlay2
		{Hex(0xCBA6F7)},               // Keyword     mauve
		{Hex(0xF9E2AF)},               // Type        yellow
		{Hex(0xA6E3A1)},               // String      green
		{Hex(0x94E2D5)},               // Char        teal
		{Hex(0xF5C2E7)},               // Escape      pink
		{Hex(0xFAB387)},               // Number      peach
		{Hex(0xF5C2E7)},               // Preproc     pink
		{Hex(0x89DCEB)},               // Operator    sky
		{Hex(0x89B4FA)},               // Function    blue
		{Hex(0x89B4FA)},               // Tag         blue
		{Hex(0xF9E2AF)},               // Attribute   yellow
		{Hex(0xFAB387)},               // Constant    peach
		{Hex(0xF38BA8)},               // Error       red
		{Hex(0xF38BA8), true},         // Heading     red
		{Hex(0xF38BA8), false, true},  // Emph        red
		{Hex(0xF38BA8), true},         // Strong      red
		{Hex(0x89B4FA)},               // Link        blue
		{Hex(0xA6E3A1)},               // Added       green
		{Hex(0xF38BA8)},               // Deleted     red
		{Hex(0xF9E2AF)},               // Changed     yellow
	},
};

}

const Theme &GetTheme(bool dark) { return dark ? kMocha : kDevCpp; }

const LexerMap *FindLexerMap(int sclex) {
	for (const LexerMap &m : kLexers)
		if (m.id == sclex) return &m;
	return nullptr;
}
