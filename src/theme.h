#pragma once
#include "common.h"

// Classe visual de um trecho de código. Todo estilo de todo lexer cai em uma delas.
enum class Cls : uint8_t {
	Text, Comment, Keyword, Type, String, Char, Escape, Number, Preproc, Operator, Function,
	Tag, Attribute, Constant, Error, Heading, Emph, Strong, Link, Added, Deleted, Changed, Count
};

struct ClsStyle {
	COLORREF fg;
	bool bold = false;
	bool italic = false;
};

struct Theme {
	const wchar_t *name;
	bool dark;
	// editor
	COLORREF bg, fg, lineBg, selBg, selFg, caret, gutterBg, gutterFg, gutterActive, guide, match, braceBg, braceFg;
	bool selHasFg;
	// interface
	COLORREF panel, panelFg, muted, bar, tabActive, border, accent, hover, input;
	ClsStyle cls[static_cast<int>(Cls::Count)];
};

const Theme &GetTheme(bool dark);

struct StyleMap { uint8_t style; Cls cls; };
struct LexerMap { int id; const StyleMap *map; int count; };
const LexerMap *FindLexerMap(int sclex);
