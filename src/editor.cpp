#include "editor.h"

#include <commctrl.h>
#include <ole2.h>
#include <shellapi.h>

#include <set>

#include "ILexer.h"
#include "Lexilla.h"
#include "SciLexer.h"

namespace {

constexpr int kIndicatorMatch = 8;  // INDICATOR_CONTAINER
bool g_markLine = false;
COLORREF g_lineFg, g_lineBg;

// O Scintilla usa uma só cor na margem: redesenha por cima o número da linha do cursor.
void PaintLineNumber(HWND h) {
	const LRESULT margin = Sci(h, SCI_GETMARGINWIDTHN, 0);
	const LRESULT line = Sci(h, SCI_LINEFROMPOSITION, Sci(h, SCI_GETCURRENTPOS));
	const int y = static_cast<int>(Sci(h, SCI_POINTYFROMPOSITION, 0, Sci(h, SCI_POSITIONFROMLINE, line)));
	const int height = static_cast<int>(Sci(h, SCI_TEXTHEIGHT, line));
	RECT r;
	GetClientRect(h, &r);
	if (!margin || y + height <= 0 || y >= r.bottom || !Sci(h, SCI_GETLINEVISIBLE, line)) return;
	char face[LF_FACESIZE * 4] = "";
	Sci(h, SCI_STYLEGETFONT, STYLE_LINENUMBER, face);
	const int size = std::max<int>(2, static_cast<int>(Sci(h, SCI_STYLEGETSIZE, STYLE_LINENUMBER) + Sci(h, SCI_GETZOOM)));
	HFONT font = CreateFontW(-MulDiv(size, GetDpiForWindow(h), 72), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, strcmp(face, kDefaultFont) ? CLEARTYPE_QUALITY : ANTIALIASED_QUALITY, 0, Widen(face).c_str());
	HDC dc = GetDC(h);
	HGDIOBJ old = SelectObject(dc, font);
	const std::wstring n = std::to_wstring(line + 1);
	SIZE z{};
	GetTextExtentPoint32W(dc, n.c_str(), static_cast<int>(n.size()), &z);
	SetTextColor(dc, g_lineFg);
	SetBkColor(dc, g_lineBg);
	const RECT box{0, y, static_cast<LONG>(margin), y + height};
	ExtTextOutW(dc, static_cast<int>(margin) - z.cx - 3, y + static_cast<int>(Sci(h, SCI_GETEXTRAASCENT)), ETO_OPAQUE | ETO_CLIPPED, &box, n.c_str(), static_cast<UINT>(n.size()), nullptr);
	SelectObject(dc, old);
	ReleaseDC(h, dc);
	DeleteObject(font);
}

LRESULT CALLBACK EditorProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
	switch (msg) {
	case WM_CHAR: {
		if (w < 32 || w == 127) return 0;  // Ctrl+letra sem atalho não vira caractere de controle
		// Digitar um delimitador com texto selecionado envolve a seleção.
		static const char pairs[] = "()[]{}\"\"''``";
		if (w < 128 && Sci(h, SCI_GETSELECTIONS) == 1 && !Sci(h, SCI_GETSELECTIONEMPTY) && !Sci(h, SCI_GETREADONLY)) {
			for (int i = 0; pairs[i]; i += 2) {
				if (pairs[i] != static_cast<char>(w)) continue;
				const Sci_Position a = Sci(h, SCI_GETSELECTIONSTART), b = Sci(h, SCI_GETSELECTIONEND);
				const char open[2] = {pairs[i], 0}, close[2] = {pairs[i + 1], 0};
				Sci(h, SCI_BEGINUNDOACTION);
				Sci(h, SCI_INSERTTEXT, b, close);
				Sci(h, SCI_INSERTTEXT, a, open);
				Sci(h, SCI_ENDUNDOACTION);
				Sci(h, SCI_SETSEL, a + 1, b + 1);
				return 0;
			}
		}
		break;
	}
	case WM_KEYDOWN:
		// Backspace dentro de um par vazio apaga os dois lados.
		if (w == VK_BACK && GetKeyState(VK_CONTROL) >= 0 && GetKeyState(VK_MENU) >= 0 && Sci(h, SCI_GETSELECTIONS) == 1 &&
			Sci(h, SCI_GETSELECTIONEMPTY)) {
			const Sci_Position p = Sci(h, SCI_GETCURRENTPOS);
			const int a = p > 0 ? static_cast<int>(Sci(h, SCI_GETCHARAT, p - 1)) : 0;
			const int b = static_cast<int>(Sci(h, SCI_GETCHARAT, p));
			if ((a == '(' && b == ')') || (a == '[' && b == ']') || (a == '{' && b == '}') || (a == '"' && b == '"'))
				Sci(h, SCI_DELETERANGE, p, 1);
		}
		break;
	case WM_PAINT: {
		const LRESULT r = DefSubclassProc(h, msg, w, l);
		if (g_markLine && !w) PaintLineNumber(h);
		return r;
	}
	case WM_DROPFILES:
		return SendMessageW(GetParent(h), msg, w, l);
	case WM_NCDESTROY:
		RemoveWindowSubclass(h, EditorProc, 1);
		break;
	}
	return DefSubclassProc(h, msg, w, l);
}

bool ValidUtf8(std::string_view s) {
	return s.empty() || MultiByteToWideChar(CP_UTF8, MB_ERR_INVALID_CHARS, s.data(), static_cast<int>(s.size()), nullptr, 0) > 0;
}

bool IsWordChar(int c) { return c == '_' || c >= 0x80 || (c > 0 && c < 0x80 && isalnum(c)); }

int CharAt(HWND s, Sci_Position p) { return p < 0 ? 0 : static_cast<int>(Sci(s, SCI_GETCHARAT, p)) & 0xFF; }

// Classe visual na posição, seja o realce do Lexilla ou o genérico.
Cls ClassAt(const Doc &d, Sci_Position p) {
	const int style = static_cast<int>(Sci(d.sci, SCI_GETSTYLEINDEXAT, p));
	const std::string &lexer = Languages()[d.lang].lexer;
	if (lexer == "null") return Cls::Text;
	if (lexer == "generic") return static_cast<Cls>(style);
	if (const LexerMap *m = FindLexerMap(static_cast<int>(Sci(d.sci, SCI_GETLEXER))))
		for (int i = 0; i < m->count; i++)
			if (m->map[i].style == style) return m->map[i].cls;
	return Cls::Text;
}

void Complete(Doc &d) {
	HWND s = d.sci;
	const Sci_Position pos = Sci(s, SCI_GETCURRENTPOS);
	const Sci_Position start = Sci(s, SCI_WORDSTARTPOSITION, pos, 1);
	const Sci_Position len = pos - start;
	if (len < 2 || len > 100 || IsWordChar(CharAt(s, pos)) || Languages()[d.lang].lexer == "null") return;
	if (isdigit(CharAt(s, start))) return;
	const Cls c = ClassAt(d, start);
	if (c == Cls::Comment || c == Cls::String) return;

	// Palavras da vizinhança do cursor; o limite mantém a digitação instantânea em arquivos enormes.
	const Sci_Position from = std::max<Sci_Position>(0, pos - 150000);
	const Sci_Position to = std::min<Sci_Position>(Sci(s, SCI_GETLENGTH), pos + 150000);
	std::string buf(static_cast<size_t>(to - from) + 1, '\0');
	Sci_TextRangeFull tr{{from, to}, buf.data()};
	Sci(s, SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<LPARAM>(&tr));
	const std::string prefix = buf.substr(start - from, len);

	const auto less = [](const std::string &a, const std::string &b) {
		const int r = _stricmp(a.c_str(), b.c_str());
		return r ? r < 0 : a < b;
	};
	std::set<std::string, decltype(less)> found(less);
	const auto scan = [&](const std::string &text, Sci_Position skip) {
		for (size_t i = 0; i < text.size() && found.size() < 200;) {
			if (!IsWordChar(static_cast<unsigned char>(text[i]))) {
				i++;
				continue;
			}
			size_t j = i;
			while (j < text.size() && IsWordChar(static_cast<unsigned char>(text[j]))) j++;
			if (static_cast<Sci_Position>(j - i) > len && static_cast<Sci_Position>(i) != skip &&
				!isdigit(static_cast<unsigned char>(text[i])) && _strnicmp(text.c_str() + i, prefix.c_str(), len) == 0)
				found.insert(text.substr(i, j - i));
			i = j;
		}
	};
	for (const std::string &k : Languages()[d.lang].kw) scan(k, -1);
	scan(buf, start - from);
	if (found.empty()) {
		Sci(s, SCI_AUTOCCANCEL);
		return;
	}
	std::string list;
	for (const auto &w : found) list += (list.empty() ? "" : "\n") + w;
	Sci(s, SCI_AUTOCSHOW, len, list.c_str());
}

void AutoIndent(Doc &d) {
	HWND s = d.sci;
	const Language &lang = Languages()[d.lang];
	const Sci_Position pos = Sci(s, SCI_GETCURRENTPOS);
	const Sci_Position line = Sci(s, SCI_LINEFROMPOSITION, pos);
	if (line == 0) return;
	const int unit = static_cast<int>(Sci(s, SCI_GETINDENT) ? Sci(s, SCI_GETINDENT) : Sci(s, SCI_GETTABWIDTH));
	int indent = static_cast<int>(Sci(s, SCI_GETLINEINDENTATION, line - 1));
	const Sci_Position lineStart = Sci(s, SCI_POSITIONFROMLINE, line - 1);
	Sci_Position p = Sci(s, SCI_GETLINEENDPOSITION, line - 1) - 1;
	while (p >= lineStart && (CharAt(s, p) == ' ' || CharAt(s, p) == '\t')) p--;
	const int last = p >= lineStart ? CharAt(s, p) : 0;
	const bool prose = lang.lexer == "null" || lang.wrap;
	const bool opens = !prose && ((last && strchr("{[(", last)) || (last == ':' && lang.colon)) && ClassAt(d, p) != Cls::Comment;
	if (opens) {
		const int next = CharAt(s, pos);
		if (last != ':' && (next == '}' || next == ']' || next == ')')) {
			// Enter entre { e }: o fechamento desce para a própria linha
			const LRESULT eol = Sci(s, SCI_GETEOLMODE);
			Sci(s, SCI_INSERTTEXT, pos, eol == SC_EOL_CRLF ? "\r\n" : eol == SC_EOL_LF ? "\n" : "\r");
			Sci(s, SCI_SETLINEINDENTATION, line + 1, indent);
		}
		indent += unit;
	}
	if (indent > 0) {
		Sci(s, SCI_SETLINEINDENTATION, line, indent);
		const Sci_Position ip = Sci(s, SCI_GETLINEINDENTPOSITION, line);
		Sci(s, SCI_SETSEL, ip, ip);
	}
}

}

bool ReadWhole(const std::wstring &path, std::string &out) {
	HANDLE f = CreateFileW(path.c_str(), GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE | FILE_SHARE_DELETE, nullptr,
						   OPEN_EXISTING, FILE_FLAG_SEQUENTIAL_SCAN, nullptr);
	if (f == INVALID_HANDLE_VALUE) return false;
	LARGE_INTEGER size{};
	bool ok = GetFileSizeEx(f, &size) && size.QuadPart < (1LL << 30);
	if (ok) {
		out.resize(static_cast<size_t>(size.QuadPart));
		DWORD read = 0;
		ok = out.empty() || (ReadFile(f, out.data(), static_cast<DWORD>(out.size()), &read, nullptr) && read == out.size());
	} else if (size.QuadPart >= (1LL << 30)) {
		SetLastError(ERROR_FILE_TOO_LARGE);
	}
	const DWORD err = GetLastError();
	CloseHandle(f);
	if (!ok) SetLastError(err);
	return ok;
}

bool WriteWhole(const std::wstring &path, std::string_view data) {
	HANDLE f = CreateFileW(path.c_str(), GENERIC_WRITE, FILE_SHARE_READ, nullptr, OPEN_ALWAYS, 0, nullptr);
	if (f == INVALID_HANDLE_VALUE) return false;
	DWORD written = 0;
	const bool ok = WriteFile(f, data.data(), static_cast<DWORD>(data.size()), &written, nullptr) && written == data.size() &&
					SetEndOfFile(f);
	const DWORD err = GetLastError();
	CloseHandle(f);
	if (!ok) SetLastError(err);
	return ok;
}

bool FileTime(const std::wstring &path, FILETIME &ft) {
	WIN32_FILE_ATTRIBUTE_DATA a;
	if (!GetFileAttributesExW(path.c_str(), GetFileExInfoStandard, &a)) return false;
	ft = a.ftLastWriteTime;
	return true;
}

const wchar_t *EncName(Enc e) {
	static const wchar_t *names[] = {L"UTF-8", L"UTF-8 com BOM", L"UTF-16 LE", L"UTF-16 BE", L"ANSI"};
	return names[static_cast<int>(e)];
}

std::string GetText(HWND s) {
	std::string t(static_cast<size_t>(Sci(s, SCI_GETLENGTH)), '\0');
	Sci(s, SCI_GETTEXT, t.size(), t.data());
	return t;
}

std::string GetSelection(HWND s) {
	std::string t(static_cast<size_t>(Sci(s, SCI_GETSELTEXT)), '\0');
	if (!t.empty()) Sci(s, SCI_GETSELTEXT, 0, t.data());
	return t;
}

HWND CreateEditor(HWND parent) {
	HWND s = CreateWindowExW(0, L"Scintilla", L"", WS_CHILD | WS_CLIPSIBLINGS | WS_VSCROLL | WS_HSCROLL, 0, 0, 0, 0, parent, nullptr,
							 GetModuleHandleW(nullptr), nullptr);
	SetWindowSubclass(s, EditorProc, 1, 0);
	RevokeDragDrop(s);  // o alvo do Scintilla só aceita texto; aqui interessa abrir arquivos
	DragAcceptFiles(s, TRUE);
	Sci(s, SCI_SETCODEPAGE, SC_CP_UTF8);
	Sci(s, SCI_SETSCROLLWIDTH, 1);
	Sci(s, SCI_SETSCROLLWIDTHTRACKING, 1);
	Sci(s, SCI_SETMULTIPLESELECTION, 1);
	Sci(s, SCI_SETADDITIONALSELECTIONTYPING, 1);
	Sci(s, SCI_SETMULTIPASTE, SC_MULTIPASTE_EACH);
	Sci(s, SCI_SETVIRTUALSPACEOPTIONS, SCVS_RECTANGULARSELECTION);
	Sci(s, SCI_SETMOUSEDOWNCAPTURES, 1);
	Sci(s, SCI_USEPOPUP, SC_POPUP_NEVER);
	Sci(s, SCI_SETTABINDENTS, 1);
	Sci(s, SCI_SETBACKSPACEUNINDENTS, 1);
	Sci(s, SCI_SETCARETWIDTH, 2);
	Sci(s, SCI_SETYCARETPOLICY, CARET_SLOP | CARET_STRICT | CARET_EVEN, 3);
	Sci(s, SCI_AUTOCSETSEPARATOR, '\n');
	Sci(s, SCI_AUTOCSETIGNORECASE, 1);
	Sci(s, SCI_AUTOCSETORDER, SC_ORDER_PERFORMSORT);
	Sci(s, SCI_AUTOCSETMAXHEIGHT, 10);
	Sci(s, SCI_SETAUTOMATICFOLD, SC_AUTOMATICFOLD_SHOW | SC_AUTOMATICFOLD_CHANGE);
	Sci(s, SCI_SETMARGINS, 3);
	Sci(s, SCI_SETMARGINTYPEN, 0, SC_MARGIN_NUMBER);
	Sci(s, SCI_SETMARGINTYPEN, 1, SC_MARGIN_SYMBOL);
	Sci(s, SCI_SETMARGINMASKN, 1, SC_MASK_FOLDERS);
	Sci(s, SCI_SETMARGINSENSITIVEN, 1, 1);
	Sci(s, SCI_SETMARGINWIDTHN, 2, 0);
	// Não acorda a janela a cada mudança de estilo
	Sci(s, SCI_SETMODEVENTMASK, SC_MOD_INSERTTEXT | SC_MOD_DELETETEXT);
	return s;
}

void ApplyStyle(Doc &d, const EditorConfig &cfg) {
	HWND s = d.sci;
	const Theme &t = GetTheme(cfg.dark);
	const Language &lang = Languages()[d.lang];
	const auto element = [&](int e, COLORREF c) { Sci(s, SCI_SETELEMENTCOLOUR, e, static_cast<LPARAM>(c | 0xFF000000)); };

	Sci(s, SCI_STYLERESETDEFAULT);
	Sci(s, SCI_STYLESETFONT, STYLE_DEFAULT, cfg.font.c_str());
	Sci(s, SCI_STYLESETSIZE, STYLE_DEFAULT, cfg.fontSize);
	Sci(s, SCI_STYLESETFORE, STYLE_DEFAULT, t.fg);
	Sci(s, SCI_STYLESETBACK, STYLE_DEFAULT, t.bg);
	Sci(s, SCI_STYLECLEARALL);
	// A fonte padrão usa a altura de linha dela e suavização em tons de cinza, como nos terminais
	const bool own = cfg.font == kDefaultFont;
	Sci(s, SCI_SETEXTRAASCENT, own ? 0 : 1);
	Sci(s, SCI_SETEXTRADESCENT, own ? 0 : 1);
	Sci(s, SCI_SETFONTQUALITY, own ? SC_EFF_QUALITY_ANTIALIASED : SC_EFF_QUALITY_LCD_OPTIMIZED);

	const auto style = [&](int n, Cls c) {
		if (c == Cls::Char && lang.squoteString) c = Cls::String;
		const ClsStyle &cs = t.cls[static_cast<int>(c)];
		Sci(s, SCI_STYLESETFORE, n, cs.fg);
		Sci(s, SCI_STYLESETBOLD, n, cs.bold);
		Sci(s, SCI_STYLESETITALIC, n, cs.italic);
	};
	if (lang.lexer == "generic") {
		for (int i = 0; i < static_cast<int>(Cls::Count); i++) style(i, static_cast<Cls>(i));
	} else if (const LexerMap *m = FindLexerMap(static_cast<int>(Sci(s, SCI_GETLEXER)))) {
		for (int i = 0; i < m->count; i++) style(m->map[i].style, m->map[i].cls);
	}

	Sci(s, SCI_STYLESETFORE, STYLE_LINENUMBER, t.gutterFg);
	Sci(s, SCI_STYLESETBACK, STYLE_LINENUMBER, t.gutterBg);
	g_markLine = t.gutterActive != t.gutterFg;
	g_lineFg = t.gutterActive;
	g_lineBg = t.gutterBg;
	Sci(s, SCI_STYLESETFORE, STYLE_INDENTGUIDE, t.guide);
	for (const int b : {STYLE_BRACELIGHT, STYLE_BRACEBAD}) {
		Sci(s, SCI_STYLESETFORE, b, b == STYLE_BRACELIGHT ? t.braceFg : t.cls[static_cast<int>(Cls::Error)].fg);
		Sci(s, SCI_STYLESETBACK, b, t.braceBg);
		Sci(s, SCI_STYLESETBOLD, b, 1);
	}

	for (const int e : {SC_ELEMENT_SELECTION_BACK, SC_ELEMENT_SELECTION_ADDITIONAL_BACK, SC_ELEMENT_SELECTION_INACTIVE_BACK,
						SC_ELEMENT_SELECTION_INACTIVE_ADDITIONAL_BACK, SC_ELEMENT_SELECTION_SECONDARY_BACK})
		element(e, t.selBg);
	for (const int e : {SC_ELEMENT_SELECTION_TEXT, SC_ELEMENT_SELECTION_ADDITIONAL_TEXT, SC_ELEMENT_SELECTION_INACTIVE_TEXT,
						SC_ELEMENT_SELECTION_INACTIVE_ADDITIONAL_TEXT, SC_ELEMENT_SELECTION_SECONDARY_TEXT}) {
		if (t.selHasFg) element(e, t.selFg);
		else Sci(s, SCI_RESETELEMENTCOLOUR, e);
	}
	element(SC_ELEMENT_CARET, t.caret);
	element(SC_ELEMENT_CARET_ADDITIONAL, t.accent);
	element(SC_ELEMENT_CARET_LINE_BACK, t.lineBg);
	element(SC_ELEMENT_WHITE_SPACE, t.gutterFg);
	element(SC_ELEMENT_LIST, t.panelFg);
	element(SC_ELEMENT_LIST_BACK, t.panel);
	element(SC_ELEMENT_LIST_SELECTED, t.dark ? t.panelFg : t.selFg);
	element(SC_ELEMENT_LIST_SELECTED_BACK, t.dark ? t.border : t.accent);

	Sci(s, SCI_SETFOLDMARGINCOLOUR, 1, t.gutterBg);
	Sci(s, SCI_SETFOLDMARGINHICOLOUR, 1, t.gutterBg);
	const struct { int marker, dark, light; } marks[] = {
		{SC_MARKNUM_FOLDER, SC_MARK_ARROW, SC_MARK_BOXPLUS},
		{SC_MARKNUM_FOLDEROPEN, SC_MARK_ARROWDOWN, SC_MARK_BOXMINUS},
		{SC_MARKNUM_FOLDERSUB, SC_MARK_EMPTY, SC_MARK_VLINE},
		{SC_MARKNUM_FOLDERTAIL, SC_MARK_EMPTY, SC_MARK_LCORNER},
		{SC_MARKNUM_FOLDEREND, SC_MARK_ARROW, SC_MARK_BOXPLUSCONNECTED},
		{SC_MARKNUM_FOLDEROPENMID, SC_MARK_ARROWDOWN, SC_MARK_BOXMINUSCONNECTED},
		{SC_MARKNUM_FOLDERMIDTAIL, SC_MARK_EMPTY, SC_MARK_TCORNER},
	};
	for (const auto &m : marks) {
		Sci(s, SCI_MARKERDEFINE, m.marker, t.dark ? m.dark : m.light);
		Sci(s, SCI_MARKERSETFORE, m.marker, t.gutterBg);
		Sci(s, SCI_MARKERSETBACK, m.marker, t.dark ? t.gutterFg : RGB(0x80, 0x80, 0x80));
	}

	Sci(s, SCI_INDICSETSTYLE, kIndicatorMatch, INDIC_ROUNDBOX);
	Sci(s, SCI_INDICSETFORE, kIndicatorMatch, t.match);
	Sci(s, SCI_INDICSETALPHA, kIndicatorMatch, 70);
	Sci(s, SCI_INDICSETOUTLINEALPHA, kIndicatorMatch, 140);
	Sci(s, SCI_INDICSETUNDER, kIndicatorMatch, 1);

	const bool plain = lang.lexer == "null";
	const bool wrap = cfg.wrap || lang.wrap;
	Sci(s, SCI_SETWRAPMODE, wrap ? SC_WRAP_WORD : SC_WRAP_NONE);
	Sci(s, SCI_SETWRAPINDENTMODE, SC_WRAPINDENT_SAME);
	Sci(s, SCI_SETVIEWWS, cfg.whitespace ? SCWS_VISIBLEALWAYS : SCWS_INVISIBLE);
	Sci(s, SCI_SETINDENTATIONGUIDES, plain ? SC_IV_NONE : SC_IV_LOOKBOTH);
	Sci(s, SCI_SETZOOM, cfg.zoom);
	const int dpi = static_cast<int>(GetDpiForWindow(s));
	Sci(s, SCI_SETMARGINWIDTHN, 1, plain ? 0 : MulDiv(14, dpi, 96));
	Sci(s, SCI_SETMARGINLEFT, 0, MulDiv(4, dpi, 96));
	OnUpdateUI(d);
}

void ApplyLanguage(Doc &d, const EditorConfig &cfg) {
	HWND s = d.sci;
	const Language &lang = Languages()[d.lang];
	const bool native = lang.lexer != "generic" && lang.lexer != "null";
	Sci(s, SCI_SETILEXER, 0, native ? reinterpret_cast<LPARAM>(CreateLexer(lang.lexer.c_str())) : 0);
	Sci(s, SCI_CLEARDOCUMENTSTYLE);
	if (native) {
		const auto prop = [&](const char *k, const char *v) { Sci(s, SCI_SETPROPERTY, reinterpret_cast<WPARAM>(k), v); };
		prop("fold", "1");
		prop("fold.compact", "0");
		prop("fold.comment", "1");
		prop("fold.html", "1");
		prop("fold.hypertext.comment", "1");
		prop("fold.quotes.python", "1");
		prop("lexer.cpp.track.preprocessor", "0");
		for (const auto &[k, v] : lang.props) prop(k.c_str(), v.c_str());
		for (int i = 0; i < 9; i++) Sci(s, SCI_SETKEYWORDS, i, lang.kw[i].c_str());
	}
	ApplyStyle(d, cfg);
	Sci(s, SCI_COLOURISE, 0, Sci(s, SCI_POSITIONFROMLINE, Sci(s, SCI_GETFIRSTVISIBLELINE) + 200));
	InvalidateRect(s, nullptr, FALSE);
}

bool LoadDoc(Doc &d, const std::wstring &path, const EditorConfig &cfg) {
	std::string raw;
	if (!ReadWhole(path, raw)) return false;
	std::string text;
	std::string_view view = raw;
	d.binary = false;
	if (view.substr(0, 3) == "\xEF\xBB\xBF") {
		d.enc = Enc::Utf8Bom;
		view.remove_prefix(3);
	} else if (view.substr(0, 2) == "\xFF\xFE" || view.substr(0, 2) == "\xFE\xFF") {
		d.enc = view[0] == '\xFF' ? Enc::Utf16LE : Enc::Utf16BE;
		view.remove_prefix(2);
		std::wstring w(view.size() / 2, L'\0');
		memcpy(w.data(), view.data(), w.size() * 2);
		if (d.enc == Enc::Utf16BE)
			for (wchar_t &c : w) c = static_cast<wchar_t>(_byteswap_ushort(c));
		text = Narrow(w);
		view = text;
	} else if (ValidUtf8(view)) {
		d.enc = Enc::Utf8;
	} else {
		d.enc = Enc::Ansi;
		text = Narrow(Widen(view, CP_ACP));
		view = text;
	}
	if (d.enc != Enc::Utf16LE && d.enc != Enc::Utf16BE) d.binary = raw.substr(0, 8192).find('\0') != std::string::npos;

	d.path = path;
	d.title = FileName(path);
	FileTime(path, d.mtime);
	HWND s = d.sci;
	Sci(s, SCI_SETREADONLY, 0);
	Sci(s, SCI_SETUNDOCOLLECTION, 0);
	Sci(s, SCI_CLEARALL);
	Sci(s, SCI_ALLOCATE, view.size() + 4096);
	Sci(s, SCI_APPENDTEXT, view.size(), view.data());
	Sci(s, SCI_SETUNDOCOLLECTION, 1);
	Sci(s, SCI_EMPTYUNDOBUFFER);
	Sci(s, SCI_SETSAVEPOINT);
	Sci(s, SCI_SETREADONLY, d.binary);
	d.dirty = false;

	const std::string_view head = view.substr(0, 16384);
	// Acima de 32 MB o realce custaria mais do que ajuda.
	d.lang = view.size() > (32u << 20) || d.binary ? 0 : DetectLanguage(path, head);
	const size_t lf = head.find('\n'), cr = head.find('\r');
	Sci(s, SCI_SETEOLMODE, lf != std::string_view::npos ? (lf > 0 && head[lf - 1] == '\r' ? SC_EOL_CRLF : SC_EOL_LF)
						   : cr != std::string_view::npos ? SC_EOL_CR : SC_EOL_CRLF);

	// Recuo: o que o arquivo já usa vale mais que o padrão da linguagem.
	const Language &lang = Languages()[d.lang];
	int tabs = 0, spaces = 0, unit = 0;
	for (size_t i = 0; i < head.size();) {
		size_t j = i;
		while (j < head.size() && head[j] == ' ') j++;
		if (i < head.size() && head[i] == '\t') tabs++;
		else if (j - i >= 2 && j < head.size() && head[j] != '*' && head[j] != '\r' && head[j] != '\n') {
			spaces++;
			if (!unit || static_cast<int>(j - i) < unit) unit = static_cast<int>(j - i);
		}
		i = head.find('\n', j);
		if (i == std::string_view::npos) break;
		i++;
	}
	const bool useTabs = tabs || spaces ? tabs > spaces : lang.useTabs;
	Sci(s, SCI_SETUSETABS, useTabs);
	Sci(s, SCI_SETTABWIDTH, useTabs || !unit || unit > 8 ? lang.indent : unit);
	Sci(s, SCI_SETINDENT, 0);
	ApplyLanguage(d, cfg);
	return true;
}

bool SaveDoc(Doc &d) {
	const std::string text = GetText(d.sci);
	std::string out;
	switch (d.enc) {
	case Enc::Ansi: {
		BOOL lossy = FALSE;
		out = Narrow(Widen(text), CP_ACP, &lossy);
		if (lossy) {
			// Há caracteres que o ANSI não representa: UTF-8 evita trocá-los por "?"
			d.enc = Enc::Utf8;
			out = text;
		}
		break;
	}
	case Enc::Utf16LE:
	case Enc::Utf16BE: {
		std::wstring w = L"\xFEFF" + Widen(text);
		if (d.enc == Enc::Utf16BE)
			for (wchar_t &c : w) c = static_cast<wchar_t>(_byteswap_ushort(c));
		out.assign(reinterpret_cast<const char *>(w.data()), w.size() * 2);
		break;
	}
	case Enc::Utf8Bom: out = "\xEF\xBB\xBF" + text; break;
	case Enc::Utf8: out = text; break;
	}
	if (!WriteWhole(d.path, out)) return false;
	FileTime(d.path, d.mtime);
	Sci(d.sci, SCI_SETSAVEPOINT);
	d.dirty = false;
	return true;
}

void OnCharAdded(Doc &d, int ch, const EditorConfig &cfg) {
	HWND s = d.sci;
	if (Sci(s, SCI_GETSELECTIONS) > 1) return;
	const Sci_Position pos = Sci(s, SCI_GETCURRENTPOS);
	const Sci_Position line = Sci(s, SCI_LINEFROMPOSITION, pos);
	if (line != d.autoLine) d.autoClosed = 0;
	d.autoLine = line;

	if (ch == '\n' || (ch == '\r' && Sci(s, SCI_GETEOLMODE) == SC_EOL_CR)) {
		AutoIndent(d);
		return;
	}
	const bool plain = Languages()[d.lang].lexer == "null";
	if (cfg.autoClose && !plain) {
		const int next = CharAt(s, pos);
		if (d.autoClosed > 0 && next == ch && strchr(")]}\"'`", ch)) {
			Sci(s, SCI_DELETERANGE, pos, 1);
			d.autoClosed--;
			return;
		}
		const char *close = ch == '(' ? ")" : ch == '[' ? "]" : ch == '{' ? "}" : ch == '"' ? "\"" : ch == '`' ? "`" : ch == '\'' ? "'" : nullptr;
		if (close && (next == 0 || strchr(" \t\r\n)]},;", next))) {
			const bool quote = ch == '"' || ch == '\'' || ch == '`';
			const int prev = CharAt(s, pos - 2);
			// Aspas depois de letra são apóstrofo ou fechamento; e "'" pode ser comentário (VB) ou lifetime (Rust)
			const Language &lang = Languages()[d.lang];
			const bool skip = quote && (IsWordChar(prev) || prev == ch || prev == '\\' || lang.wrap || lang.line == std::string(1, static_cast<char>(ch)) ||
										(ch == '\'' && lang.lexer == "rust"));
			if (!skip) {
				Sci(s, SCI_INSERTTEXT, pos, close);
				d.autoClosed++;
			}
			return;
		}
	}
	if (ch == '}' && !plain) {
		// Fechamento sozinho na linha alinha com a abertura
		if (Sci(s, SCI_GETLINEINDENTPOSITION, line) == pos - 1) {
			// O par só casa se os dois já tiverem estilo de operador
			Sci(s, SCI_COLOURISE, Sci(s, SCI_POSITIONFROMLINE, line), pos);
			const Sci_Position m = Sci(s, SCI_BRACEMATCH, pos - 1);
			if (m >= 0) Sci(s, SCI_SETLINEINDENTATION, line, Sci(s, SCI_GETLINEINDENTATION, Sci(s, SCI_LINEFROMPOSITION, m)));
		}
		return;
	}
	if (cfg.autoComplete && IsWordChar(ch & 0xFF) && !Sci(s, SCI_AUTOCACTIVE)) Complete(d);
}

void OnUpdateUI(Doc &d) {
	HWND s = d.sci;
	const Sci_Position pos = Sci(s, SCI_GETCURRENTPOS);
	const auto brace = [&](Sci_Position p) { const int c = CharAt(s, p); return c && strchr("()[]{}", c); };
	const Sci_Position at = pos > 0 && brace(pos - 1) ? pos - 1 : brace(pos) ? pos : -1;
	if (at >= 0) {
		const Sci_Position m = Sci(s, SCI_BRACEMATCH, at);
		if (m >= 0) Sci(s, SCI_BRACEHIGHLIGHT, at, m);
		else Sci(s, SCI_BRACEBADLIGHT, at);
	} else {
		Sci(s, SCI_BRACEHIGHLIGHT, static_cast<WPARAM>(-1), -1);
	}
	// Margem dos números cresce com o arquivo
	char digits[24];
	int n = 0;
	for (LRESULT c = std::max<LRESULT>(Sci(s, SCI_GETLINECOUNT), 999); c; c /= 10) digits[n++] = '9';
	digits[n] = 0;
	const LRESULT width = Sci(s, SCI_TEXTWIDTH, STYLE_LINENUMBER, digits) + MulDiv(16, GetDpiForWindow(s), 96);
	if (Sci(s, SCI_GETMARGINWIDTHN, 0) != width) Sci(s, SCI_SETMARGINWIDTHN, 0, width);
	if (const Sci_Position line = Sci(s, SCI_LINEFROMPOSITION, pos); g_markLine && line != d.caretLine) {
		d.caretLine = line;
		RECT r;
		GetClientRect(s, &r);
		r.right = static_cast<LONG>(width);
		InvalidateRect(s, &r, FALSE);
	}
}

void OnMarginClick(Doc &d, const SCNotification &n) {
	if (n.margin == 1) Sci(d.sci, SCI_TOGGLEFOLD, Sci(d.sci, SCI_LINEFROMPOSITION, n.position));
}

void ToggleComment(Doc &d) {
	HWND s = d.sci;
	const Language &lang = Languages()[d.lang];
	const Sci_Position a = Sci(s, SCI_GETSELECTIONSTART), b = Sci(s, SCI_GETSELECTIONEND);
	const Sci_Position l0 = Sci(s, SCI_LINEFROMPOSITION, a);
	Sci_Position l1 = Sci(s, SCI_LINEFROMPOSITION, b);
	if (l1 > l0 && b == Sci(s, SCI_POSITIONFROMLINE, l1)) l1--;
	const auto matches = [&](Sci_Position p, const std::string &m) {
		for (size_t i = 0; i < m.size(); i++)
			if (CharAt(s, p + i) != static_cast<unsigned char>(m[i])) return false;
		return true;
	};
	const std::string &mark = lang.line;
	const bool hadSelection = a != b;
	if (!mark.empty()) {
		bool all = true;
		LRESULT col = 100000;
		for (Sci_Position l = l0; l <= l1; l++) {
			const Sci_Position p = Sci(s, SCI_GETLINEINDENTPOSITION, l);
			if (p == Sci(s, SCI_GETLINEENDPOSITION, l) && l0 != l1) continue;
			all = all && matches(p, mark);
			col = std::min(col, Sci(s, SCI_GETLINEINDENTATION, l));
		}
		Sci(s, SCI_BEGINUNDOACTION);
		for (Sci_Position l = l0; l <= l1; l++) {
			const Sci_Position p = Sci(s, SCI_GETLINEINDENTPOSITION, l);
			if (p == Sci(s, SCI_GETLINEENDPOSITION, l) && l0 != l1) continue;
			if (all) Sci(s, SCI_DELETERANGE, p, mark.size() + (CharAt(s, p + mark.size()) == ' ' ? 1 : 0));
			else Sci(s, SCI_INSERTTEXT, Sci(s, SCI_FINDCOLUMN, l, col), (mark + " ").c_str());
		}
		Sci(s, SCI_ENDUNDOACTION);
	} else if (!lang.blockOpen.empty()) {
		const Sci_Position p0 = Sci(s, SCI_GETLINEINDENTPOSITION, l0), p1 = Sci(s, SCI_GETLINEENDPOSITION, l1);
		const std::string &o = lang.blockOpen, &c = lang.blockClose;
		const Sci_Position cp = p1 - static_cast<Sci_Position>(c.size());
		Sci(s, SCI_BEGINUNDOACTION);
		if (matches(p0, o) && cp >= p0 + static_cast<Sci_Position>(o.size()) && matches(cp, c)) {
			const int sp1 = CharAt(s, cp - 1) == ' ' ? 1 : 0, sp0 = CharAt(s, p0 + o.size()) == ' ' ? 1 : 0;
			Sci(s, SCI_DELETERANGE, cp - sp1, c.size() + sp1);
			Sci(s, SCI_DELETERANGE, p0, o.size() + sp0);
		} else {
			Sci(s, SCI_INSERTTEXT, p1, (" " + c).c_str());
			Sci(s, SCI_INSERTTEXT, p0, (o + " ").c_str());
		}
		Sci(s, SCI_ENDUNDOACTION);
	}
	// SCI_INSERTTEXT desfaz a seleção; refazê-la permite alternar de novo
	if (hadSelection) Sci(s, SCI_SETSEL, Sci(s, SCI_POSITIONFROMLINE, l0), Sci(s, SCI_GETLINEENDPOSITION, l1));
}

void SelectNextMatch(Doc &d) {
	HWND s = d.sci;
	if (Sci(s, SCI_GETSELECTIONEMPTY)) {
		const Sci_Position p = Sci(s, SCI_GETCURRENTPOS);
		Sci(s, SCI_SETSEL, Sci(s, SCI_WORDSTARTPOSITION, p, 1), Sci(s, SCI_WORDENDPOSITION, p, 1));
		return;
	}
	Sci(s, SCI_TARGETWHOLEDOCUMENT);
	Sci(s, SCI_SETSEARCHFLAGS, SCFIND_MATCHCASE);
	Sci(s, SCI_MULTIPLESELECTADDNEXT);
	Sci(s, SCI_SCROLLCARET);
}

void DuplicateLines(Doc &d) {
	Sci(d.sci, Sci(d.sci, SCI_GETSELECTIONEMPTY) ? SCI_LINEDUPLICATE : SCI_SELECTIONDUPLICATE);
}

void TrimTrailing(Doc &d) {
	HWND s = d.sci;
	Sci(s, SCI_BEGINUNDOACTION);
	for (Sci_Position l = Sci(s, SCI_GETLINECOUNT) - 1; l >= 0; l--) {
		const Sci_Position start = Sci(s, SCI_POSITIONFROMLINE, l), end = Sci(s, SCI_GETLINEENDPOSITION, l);
		Sci_Position p = end;
		while (p > start && (CharAt(s, p - 1) == ' ' || CharAt(s, p - 1) == '\t')) p--;
		if (p < end) Sci(s, SCI_DELETERANGE, p, end - p);
	}
	Sci(s, SCI_ENDUNDOACTION);
}
