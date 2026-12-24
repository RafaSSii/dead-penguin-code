// Dead Penguin Code: janela principal, abas, explorador, paleta, busca e sessão.
#include <atomic>
#include <functional>
#include <thread>

#include "editor.h"
#include "resource.h"

#include <commctrl.h>
#include <commdlg.h>
#include <dwmapi.h>
#include <ole2.h>
#include <shellapi.h>
#include <shlobj.h>
#include <shlwapi.h>
#include <uxtheme.h>

namespace {

constexpr wchar_t kClass[] = L"DeadPenguinCode";
constexpr wchar_t kApp[] = L"Dead Penguin Code";
constexpr UINT WM_RESULTS = WM_APP + 1;
constexpr UINT_PTR kTimerMatches = 1, kTimerSearch = 2;

enum Id {
	IDM_NEW = 100, IDM_OPEN, IDM_OPENFOLDER, IDM_SAVE, IDM_SAVEAS, IDM_SAVEALL, IDM_CLOSE, IDM_EXIT, IDM_REOPEN,
	IDM_UNDO, IDM_REDO, IDM_CUT, IDM_COPY, IDM_PASTE, IDM_SELECTALL, IDM_FIND, IDM_REPLACE, IDM_FINDNEXT, IDM_FINDPREV,
	IDM_COMMENT, IDM_DUPLICATE, IDM_LINEUP, IDM_LINEDOWN, IDM_DELLINE, IDM_NEXTMATCH, IDM_UPPER, IDM_LOWER, IDM_TRIM,
	IDM_PALETTE, IDM_QUICKOPEN, IDM_FINDFILES, IDM_GOTO, IDM_BRACE, IDM_NEXTTAB, IDM_PREVTAB,
	IDM_SIDEBAR, IDM_THEME, IDM_WRAP, IDM_WHITESPACE, IDM_ZOOMIN, IDM_ZOOMOUT, IDM_ZOOMRESET, IDM_FOLDALL, IDM_UNFOLDALL,
	IDM_LANGUAGE, IDM_ENCODING, IDM_INDENT, IDM_EOL, IDM_FONT, IDM_FONTDEFAULT, IDM_SETTINGS, IDM_LANGFILE,
	IDM_RUN, IDM_TERMINAL, IDM_ABOUT, IDM_COMPLETE,
	IDM_T_NEWFILE, IDM_T_NEWDIR, IDM_T_RENAME, IDM_T_DELETE, IDM_T_REVEAL, IDM_T_REFRESH, IDM_T_COPYPATH,
	IDC_TREE = 300, IDC_FIND, IDC_REPLACE, IDC_PALEDIT, IDC_PALLIST,
};

struct Cmd {
	int id;
	const wchar_t *label;
	const wchar_t *key;
	BYTE mod;
	WORD vk;
};
constexpr BYTE C = FCONTROL, S = FSHIFT, A = FALT;

const Cmd kCmds[] = {
	{IDM_NEW, L"Novo arquivo", L"Ctrl+N", C, 'N'},
	{IDM_OPEN, L"Abrir arquivo...", L"Ctrl+O", C, 'O'},
	{IDM_OPENFOLDER, L"Abrir pasta...", L"Ctrl+Shift+O", C | S, 'O'},
	{IDM_SAVE, L"Salvar", L"Ctrl+S", C, 'S'},
	{IDM_SAVEAS, L"Salvar como...", L"Ctrl+Shift+S", C | S, 'S'},
	{IDM_SAVEALL, L"Salvar tudo", L"Ctrl+Alt+S", C | A, 'S'},
	{IDM_CLOSE, L"Fechar aba", L"Ctrl+W", C, 'W'},
	{IDM_REOPEN, L"Reabrir aba fechada", L"Ctrl+Shift+T", C | S, 'T'},
	{IDM_EXIT, L"Sair", L"Alt+F4", 0, 0},
	{IDM_UNDO, L"Desfazer", L"Ctrl+Z", 0, 0},
	{IDM_REDO, L"Refazer", L"Ctrl+Y", 0, 0},
	{IDM_CUT, L"Recortar", L"Ctrl+X", 0, 0},
	{IDM_COPY, L"Copiar", L"Ctrl+C", 0, 0},
	{IDM_PASTE, L"Colar", L"Ctrl+V", 0, 0},
	{IDM_SELECTALL, L"Selecionar tudo", L"Ctrl+A", 0, 0},
	{IDM_FIND, L"Localizar", L"Ctrl+F", C, 'F'},
	{IDM_REPLACE, L"Substituir", L"Ctrl+H", C, 'H'},
	{IDM_FINDNEXT, L"Próxima ocorrência", L"F3", 0, VK_F3},
	{IDM_FINDPREV, L"Ocorrência anterior", L"Shift+F3", S, VK_F3},
	{IDM_FINDFILES, L"Localizar na pasta", L"Ctrl+Shift+F", C | S, 'F'},
	{IDM_COMMENT, L"Comentar ou descomentar", L"Ctrl+/", C, VK_DIVIDE},
	{IDM_DUPLICATE, L"Duplicar linha ou seleção", L"Ctrl+Shift+D", C | S, 'D'},
	{IDM_LINEUP, L"Mover linha para cima", L"Alt+↑", A, VK_UP},
	{IDM_LINEDOWN, L"Mover linha para baixo", L"Alt+↓", A, VK_DOWN},
	{IDM_DELLINE, L"Excluir linha", L"Ctrl+Shift+K", C | S, 'K'},
	{IDM_NEXTMATCH, L"Selecionar próxima igual", L"Ctrl+D", C, 'D'},
	{IDM_UPPER, L"Converter para maiúsculas", L"", 0, 0},
	{IDM_LOWER, L"Converter para minúsculas", L"", 0, 0},
	{IDM_TRIM, L"Remover espaços no fim das linhas", L"", 0, 0},
	{IDM_COMPLETE, L"Sugerir palavra", L"Ctrl+Espaço", C, VK_SPACE},
	{IDM_PALETTE, L"Paleta de comandos", L"Ctrl+Shift+P", C | S, 'P'},
	{IDM_QUICKOPEN, L"Ir para arquivo", L"Ctrl+P", C, 'P'},
	{IDM_GOTO, L"Ir para linha", L"Ctrl+G", C, 'G'},
	{IDM_BRACE, L"Ir para o par do delimitador", L"Ctrl+B", C, 'B'},
	{IDM_NEXTTAB, L"Próxima aba", L"Ctrl+Tab", C, VK_TAB},
	{IDM_PREVTAB, L"Aba anterior", L"Ctrl+Shift+Tab", C | S, VK_TAB},
	{IDM_SIDEBAR, L"Mostrar ou ocultar explorador", L"Ctrl+Shift+E", C | S, 'E'},
	{IDM_THEME, L"Alternar tema claro/escuro", L"Ctrl+Shift+L", C | S, 'L'},
	{IDM_WRAP, L"Quebra automática de linha", L"Alt+Z", A, 'Z'},
	{IDM_WHITESPACE, L"Mostrar espaços e tabulações", L"", 0, 0},
	{IDM_ZOOMIN, L"Aumentar zoom", L"Ctrl++", C, VK_OEM_PLUS},
	{IDM_ZOOMOUT, L"Diminuir zoom", L"Ctrl+-", C, VK_OEM_MINUS},
	{IDM_ZOOMRESET, L"Restaurar zoom", L"Ctrl+0", C, '0'},
	{IDM_FOLDALL, L"Recolher tudo", L"", 0, 0},
	{IDM_UNFOLDALL, L"Expandir tudo", L"", 0, 0},
	{IDM_LANGUAGE, L"Escolher linguagem...", L"Ctrl+Shift+M", C | S, 'M'},
	{IDM_ENCODING, L"Escolher codificação...", L"", 0, 0},
	{IDM_INDENT, L"Escolher recuo...", L"", 0, 0},
	{IDM_EOL, L"Alternar fim de linha CRLF/LF", L"", 0, 0},
	{IDM_FONT, L"Escolher fonte...", L"", 0, 0},
	{IDM_FONTDEFAULT, L"Usar fonte padrão (JetBrains Mono)", L"", 0, 0},
	{IDM_SETTINGS, L"Abrir settings.ini", L"Ctrl+,", C, VK_OEM_COMMA},
	{IDM_LANGFILE, L"Adicionar ou alterar linguagens", L"", 0, 0},
	{IDM_RUN, L"Executar arquivo", L"F5", 0, VK_F5},
	{IDM_TERMINAL, L"Abrir terminal na pasta", L"Ctrl+Shift+C", C | S, 'C'},
	{IDM_ABOUT, L"Sobre", L"", 0, 0},
};

struct MenuDef { const wchar_t *title; std::vector<int> ids; };
const MenuDef kMenus[] = {
	{L"&Arquivo", {IDM_NEW, IDM_OPEN, IDM_OPENFOLDER, 0, IDM_SAVE, IDM_SAVEAS, IDM_SAVEALL, 0, IDM_SETTINGS, IDM_LANGFILE, 0, IDM_CLOSE, IDM_REOPEN, IDM_EXIT}},
	{L"&Editar", {IDM_UNDO, IDM_REDO, 0, IDM_CUT, IDM_COPY, IDM_PASTE, IDM_SELECTALL, 0, IDM_FIND, IDM_REPLACE, IDM_FINDNEXT, IDM_FINDPREV, IDM_FINDFILES, 0,
				  IDM_COMMENT, IDM_DUPLICATE, IDM_LINEUP, IDM_LINEDOWN, IDM_DELLINE, IDM_NEXTMATCH, IDM_COMPLETE, 0, IDM_UPPER, IDM_LOWER, IDM_TRIM}},
	{L"&Ir", {IDM_QUICKOPEN, IDM_GOTO, IDM_BRACE, 0, IDM_NEXTTAB, IDM_PREVTAB}},
	{L"E&xibir", {IDM_PALETTE, IDM_SIDEBAR, 0, IDM_THEME, IDM_FONT, IDM_FONTDEFAULT, IDM_WRAP, IDM_WHITESPACE, 0, IDM_ZOOMIN, IDM_ZOOMOUT, IDM_ZOOMRESET, 0, IDM_FOLDALL, IDM_UNFOLDALL}},
	{L"&Formato", {IDM_LANGUAGE, IDM_ENCODING, IDM_INDENT, IDM_EOL}},
	{L"E&xecutar", {IDM_RUN, IDM_TERMINAL}},
	{L"Aj&uda", {IDM_ABOUT}},
};

struct TreeNode { std::wstring path; bool dir; bool loaded; };

enum class Pal { None, Files, Commands, Languages, Goto, Encoding, Indent, Search };
struct PalItem { std::wstring label, detail; int value = 0; std::wstring path; int line = 0; };
struct Results { unsigned gen; bool files; std::vector<PalItem> items; };

struct Button { RECT rc; int id; const wchar_t *text; bool on; };

HINSTANCE g_inst;
HWND g_main, g_tree, g_find, g_findEdit, g_replEdit, g_pal, g_palEdit, g_palList;
HFONT g_ui;
HBRUSH g_brPanel, g_brInput;
std::vector<std::unique_ptr<Doc>> g_docs;
int g_active = -1;
EditorConfig g_cfg;
std::wstring g_folder, g_dataDir;
bool g_sidebar = true;
int g_sideWidth = 240;
int g_tabScroll = 0, g_hoverTab = -1;
bool g_hoverClose = false, g_dragSplit = false;
std::vector<RECT> g_tabRects;
std::vector<Button> g_status;
std::vector<std::wstring> g_closed;
int g_untitled = 0;

bool g_replaceMode = false, g_matchCase = false, g_wholeWord = false, g_regex = false, g_badRegex = false;
std::vector<std::pair<Sci_Position, Sci_Position>> g_matches;
bool g_matchesStale = true;
std::vector<Button> g_findButtons;

Pal g_palMode = Pal::None;
std::vector<PalItem> g_palAll, g_palShown;
std::atomic<unsigned> g_gen{0};
bool g_palBusy = false;
bool g_checking = false;

const Theme &T() { return GetTheme(g_cfg.dark); }
int Dpi(int v) { return MulDiv(v, static_cast<int>(GetDpiForWindow(g_main)), 96); }
Doc *Cur() { return g_active >= 0 && g_active < static_cast<int>(g_docs.size()) ? g_docs[g_active].get() : nullptr; }
int TabH() { return Dpi(34); }
int StatusH() { return Dpi(24); }
int FindH() { return g_find && IsWindowVisible(g_find) ? Dpi(g_replaceMode ? 72 : 40) : 0; }
int SideW() { return g_sidebar ? Dpi(g_sideWidth) : 0; }

void Layout();
void RunCommand(int id);
void OpenPalette(Pal mode);
void ClosePalette();
void RefreshMatches();
bool OpenPath(const std::wstring &path, int line = 0);

// ------------------------------------------------------------------ utilitários

int Ask(const std::wstring &text, UINT flags) { return MessageBoxW(g_main, text.c_str(), kApp, flags); }

std::wstring LastErrorText() {
	wchar_t buf[512] = L"";
	FormatMessageW(FORMAT_MESSAGE_FROM_SYSTEM | FORMAT_MESSAGE_IGNORE_INSERTS, nullptr, GetLastError(), 0, buf, 512, nullptr);
	return buf;
}

std::string_view Resource(int id) {
	HRSRC r = FindResourceW(g_inst, MAKEINTRESOURCEW(id), RT_RCDATA);
	return r ? std::string_view(static_cast<const char *>(LockResource(LoadResource(g_inst, r))), SizeofResource(g_inst, r)) : std::string_view();
}

// Registra a fonte embutida só para este processo, e só se ela for usada.
void EnsureFont() {
	static bool loaded = false;
	if (loaded || g_cfg.font != kDefaultFont) return;
	loaded = true;
	for (const int id : {IDR_FONT_REGULAR, IDR_FONT_BOLD, IDR_FONT_ITALIC}) {
		const std::string_view data = Resource(id);
		DWORD n = 0;
		if (!data.empty()) AddFontMemResourceEx(const_cast<char *>(data.data()), static_cast<DWORD>(data.size()), nullptr, &n);
	}
}

std::wstring WindowText(HWND h) {
	std::wstring s(GetWindowTextLengthW(h), L'\0');
	if (!s.empty()) GetWindowTextW(h, s.data(), static_cast<int>(s.size()) + 1);
	return s;
}

std::wstring FullPath(const std::wstring &p) {
	const DWORD n = GetFullPathNameW(p.c_str(), 0, nullptr, nullptr);
	std::wstring out(n, L'\0');
	out.resize(GetFullPathNameW(p.c_str(), n, out.data(), nullptr));
	return out;
}

bool IsDir(const std::wstring &p) {
	const DWORD a = GetFileAttributesW(p.c_str());
	return a != INVALID_FILE_ATTRIBUTES && (a & FILE_ATTRIBUTE_DIRECTORY);
}

bool Exists(const std::wstring &p) { return GetFileAttributesW(p.c_str()) != INVALID_FILE_ATTRIBUTES; }

void Fill(HDC dc, const RECT &r, COLORREF c) {
	SetDCBrushColor(dc, c);
	FillRect(dc, &r, static_cast<HBRUSH>(GetStockObject(DC_BRUSH)));
}

void Label(HDC dc, const std::wstring &s, RECT r, COLORREF c, UINT flags = DT_LEFT) {
	SetTextColor(dc, c);
	SetBkMode(dc, TRANSPARENT);
	DrawTextW(dc, s.c_str(), static_cast<int>(s.size()), &r, flags | DT_VCENTER | DT_SINGLELINE | DT_NOPREFIX | DT_END_ELLIPSIS);
}

int TextWidth(HDC dc, const std::wstring &s) {
	SIZE z{};
	GetTextExtentPoint32W(dc, s.c_str(), static_cast<int>(s.size()), &z);
	return z.cx;
}

// Pintura sem piscar: desenha em memória e copia uma vez.
template <typename F>
void Buffered(HWND h, F draw) {
	PAINTSTRUCT ps;
	HDC dc = BeginPaint(h, &ps);
	RECT r;
	GetClientRect(h, &r);
	HDC mem = CreateCompatibleDC(dc);
	HBITMAP bmp = CreateCompatibleBitmap(dc, std::max<LONG>(r.right, 1), std::max<LONG>(r.bottom, 1));
	HGDIOBJ oldBmp = SelectObject(mem, bmp), oldFont = SelectObject(mem, g_ui);
	draw(mem, r);
	BitBlt(dc, ps.rcPaint.left, ps.rcPaint.top, ps.rcPaint.right - ps.rcPaint.left, ps.rcPaint.bottom - ps.rcPaint.top, mem,
		   ps.rcPaint.left, ps.rcPaint.top, SRCCOPY);
	SelectObject(mem, oldFont);
	SelectObject(mem, oldBmp);
	DeleteObject(bmp);
	DeleteDC(mem);
	EndPaint(h, &ps);
}

// ------------------------------------------------------------------ configurações

std::wstring SettingsPath() { return g_dataDir + L"\\settings.ini"; }

void InitDataDir() {
	wchar_t exe[MAX_PATH * 4];
	GetModuleFileNameW(nullptr, exe, ARRAYSIZE(exe));
	g_dataDir = DirName(exe);
	if (Exists(SettingsPath())) return;  // modo portátil: settings.ini ao lado do executável
	PWSTR p = nullptr;
	if (SUCCEEDED(SHGetKnownFolderPath(FOLDERID_RoamingAppData, 0, nullptr, &p))) g_dataDir = std::wstring(p) + L"\\Dead Penguin Code";
	CoTaskMemFree(p);
}

struct Session {
	std::vector<std::pair<std::wstring, int>> files;
	int active = 0, x = CW_USEDEFAULT, y = 0, w = 1180, h = 760;
	bool maximized = false;
};

Session LoadSettings() {
	Session s;
	int version = 1;
	std::string raw;
	if (!ReadWhole(SettingsPath(), raw)) return s;
	std::string_view v = raw;
	if (v.substr(0, 3) == "\xEF\xBB\xBF") v.remove_prefix(3);
	while (!v.empty()) {
		const size_t nl = v.find('\n');
		std::string line(v.substr(0, nl));
		v.remove_prefix(nl == std::string_view::npos ? v.size() : nl + 1);
		if (!line.empty() && line.back() == '\r') line.pop_back();
		const size_t eq = line.find('=');
		if (eq == std::string::npos || line[0] == '#' || line[0] == ';') continue;
		const std::string k = line.substr(0, eq), val = line.substr(eq + 1);
		const int n = atoi(val.c_str());
		if (k == "tema") g_cfg.dark = val != "claro";
		else if (k == "versao") version = n;
		else if (k == "fonte") { if (!val.empty()) g_cfg.font = val; }
		else if (k == "tamanho_fonte") g_cfg.fontSize = std::clamp(n, 6, 72);
		else if (k == "zoom") g_cfg.zoom = std::clamp(n, -10, 40);
		else if (k == "quebra_linha") g_cfg.wrap = n;
		else if (k == "mostrar_espacos") g_cfg.whitespace = n;
		else if (k == "fechar_pares") g_cfg.autoClose = n;
		else if (k == "autocompletar") g_cfg.autoComplete = n;
		else if (k == "explorador") g_sidebar = n;
		else if (k == "largura_explorador") g_sideWidth = std::clamp(n, 120, 900);
		else if (k == "pasta") g_folder = Widen(val);
		else if (k == "ativo") s.active = n;
		else if (k == "janela") sscanf_s(val.c_str(), "%d %d %d %d", &s.x, &s.y, &s.w, &s.h);
		else if (k == "maximizada") s.maximized = n;
		else if (k == "arquivo") {
			const size_t bar = val.find('|');
			if (bar != std::string::npos) s.files.emplace_back(Widen(val.substr(bar + 1)), n);
		}
	}
	// A 1.0 gravava o padrão antigo mesmo sem o usuário ter escolhido nada
	if (version < 2 && g_cfg.font == "Consolas") g_cfg.font = kDefaultFont;
	return s;
}

void SaveSettings() {
	std::string o = "# Dead Penguin Code\n# tema: claro (Dev-C++) ou escuro (Catppuccin Mocha)\n";
	const auto put = [&](const char *k, const std::string &v) { o += std::string(k) + "=" + v + "\n"; };
	const auto num = [&](const char *k, int v) { put(k, std::to_string(v)); };
	num("versao", 2);
	put("tema", g_cfg.dark ? "escuro" : "claro");
	put("fonte", g_cfg.font);
	num("tamanho_fonte", g_cfg.fontSize);
	num("zoom", g_cfg.zoom);
	num("quebra_linha", g_cfg.wrap);
	num("mostrar_espacos", g_cfg.whitespace);
	num("fechar_pares", g_cfg.autoClose);
	num("autocompletar", g_cfg.autoComplete);
	o += "\n# sessão\n";
	num("explorador", g_sidebar);
	num("largura_explorador", g_sideWidth);
	put("pasta", Narrow(g_folder));
	WINDOWPLACEMENT wp{sizeof(wp)};
	if (GetWindowPlacement(g_main, &wp)) {
		const RECT &r = wp.rcNormalPosition;
		put("janela", std::to_string(r.left) + " " + std::to_string(r.top) + " " + std::to_string(r.right - r.left) + " " + std::to_string(r.bottom - r.top));
		num("maximizada", wp.showCmd == SW_SHOWMAXIMIZED || (wp.flags & WPF_RESTORETOMAXIMIZED) != 0);
	}
	int index = 0, active = 0;
	for (size_t i = 0; i < g_docs.size(); i++) {
		if (g_docs[i]->path.empty()) continue;
		if (static_cast<int>(i) == g_active) active = index;
		put("arquivo", std::to_string(Sci(g_docs[i]->sci, SCI_GETCURRENTPOS)) + "|" + Narrow(g_docs[i]->path));
		index++;
	}
	num("ativo", active);
	SHCreateDirectoryExW(nullptr, g_dataDir.c_str(), nullptr);
	WriteWhole(SettingsPath(), o);
}

// ------------------------------------------------------------------ tema da interface

void DarkApi(HWND h, bool dark) {
	// Ordinais do uxtheme usados pelo próprio Explorer; não há API pública para menus escuros.
	static const HMODULE ux = LoadLibraryExW(L"uxtheme.dll", nullptr, LOAD_LIBRARY_SEARCH_SYSTEM32);
	static const auto allow = reinterpret_cast<BOOL(WINAPI *)(HWND, BOOL)>(GetProcAddress(ux, MAKEINTRESOURCEA(133)));
	static const auto mode = reinterpret_cast<int(WINAPI *)(int)>(GetProcAddress(ux, MAKEINTRESOURCEA(135)));
	static const auto flush = reinterpret_cast<void(WINAPI *)()>(GetProcAddress(ux, MAKEINTRESOURCEA(136)));
	if (mode) mode(dark ? 2 : 3);
	if (allow) allow(h, dark);
	if (flush) flush();
}

void ThemeWindow(HWND h) {
	DarkApi(h, g_cfg.dark);
	SetWindowTheme(h, g_cfg.dark ? L"DarkMode_Explorer" : L"Explorer", nullptr);
}

void ApplyUiTheme() {
	const Theme &t = T();
	DarkApi(g_main, t.dark);
	const BOOL dark = t.dark;
	DwmSetWindowAttribute(g_main, 20, &dark, sizeof(dark));      // DWMWA_USE_IMMERSIVE_DARK_MODE
	DwmSetWindowAttribute(g_main, 35, &t.bar, sizeof(t.bar));    // DWMWA_CAPTION_COLOR
	DwmSetWindowAttribute(g_main, 36, &t.panelFg, sizeof(t.panelFg));  // DWMWA_TEXT_COLOR
	if (g_brPanel) DeleteObject(g_brPanel);
	if (g_brInput) DeleteObject(g_brInput);
	g_brPanel = CreateSolidBrush(t.panel);
	g_brInput = CreateSolidBrush(t.input);
	TreeView_SetBkColor(g_tree, t.panel);
	TreeView_SetTextColor(g_tree, t.panelFg);
	TreeView_SetLineColor(g_tree, t.muted);
	for (HWND h : {g_tree, g_palList, g_findEdit, g_replEdit, g_palEdit}) ThemeWindow(h);
	for (auto &d : g_docs) {
		ThemeWindow(d->sci);
		ApplyStyle(*d, g_cfg);
	}
	DrawMenuBar(g_main);
	RedrawWindow(g_main, nullptr, nullptr, RDW_INVALIDATE | RDW_ERASE | RDW_FRAME | RDW_ALLCHILDREN);
}

void MakeFonts() {
	if (g_ui) DeleteObject(g_ui);
	g_ui = CreateFontW(-Dpi(12), 0, 0, 0, FW_NORMAL, 0, 0, 0, DEFAULT_CHARSET, 0, 0, CLEARTYPE_QUALITY, 0, L"Segoe UI");
	for (HWND h : {g_tree, g_findEdit, g_replEdit, g_palEdit, g_palList}) SendMessageW(h, WM_SETFONT, reinterpret_cast<WPARAM>(g_ui), TRUE);
	TreeView_SetItemHeight(g_tree, Dpi(24));
	SendMessageW(g_palList, LB_SETITEMHEIGHT, 0, Dpi(26));
}

// Barra de menu: o Windows só a pinta com as cores do sistema, então desenhamos nós mesmos.
struct UahMenu { HMENU menu; HDC dc; DWORD flags; };
struct UahItem { int position; DWORD metrics[8]; DWORD popup[5]; };
struct UahDrawItem { DRAWITEMSTRUCT dis; UahMenu um; UahItem item; };

void PaintMenuBar(const UahMenu &m) {
	MENUBARINFO mbi{sizeof(mbi)};
	RECT w;
	if (!GetMenuBarInfo(g_main, OBJID_MENU, 0, &mbi)) return;
	GetWindowRect(g_main, &w);
	RECT r = mbi.rcBar;
	OffsetRect(&r, -w.left, -w.top);
	r.bottom++;
	Fill(m.dc, r, T().bar);
}

void PaintMenuItem(const UahDrawItem &d) {
	wchar_t text[64] = L"";
	MENUITEMINFOW mii{sizeof(mii), MIIM_STRING};
	mii.dwTypeData = text;
	mii.cch = ARRAYSIZE(text) - 1;
	GetMenuItemInfoW(d.um.menu, d.item.position, TRUE, &mii);
	const bool hot = d.dis.itemState & (ODS_HOTLIGHT | ODS_SELECTED);
	Fill(d.um.dc, d.dis.rcItem, hot ? T().hover : T().bar);
	SetBkMode(d.um.dc, TRANSPARENT);
	SetTextColor(d.um.dc, T().panelFg);
	RECT r = d.dis.rcItem;
	DrawTextW(d.um.dc, text, -1, &r, DT_CENTER | DT_VCENTER | DT_SINGLELINE | (d.dis.itemState & ODS_NOACCEL ? DT_HIDEPREFIX : 0));
}

void PaintMenuLine() {
	// O Windows deixa uma linha clara entre o menu e a área do cliente
	RECT c, w;
	GetClientRect(g_main, &c);
	MapWindowPoints(g_main, nullptr, reinterpret_cast<POINT *>(&c), 2);
	GetWindowRect(g_main, &w);
	OffsetRect(&c, -w.left, -w.top);
	const RECT line{c.left, c.top - 1, c.right, c.top};
	HDC dc = GetWindowDC(g_main);
	Fill(dc, line, T().bar);
	ReleaseDC(g_main, dc);
}

HMENU BuildMenu() {
	HMENU bar = CreateMenu();
	for (const MenuDef &m : kMenus) {
		HMENU pop = CreatePopupMenu();
		for (const int id : m.ids) {
			if (!id) {
				AppendMenuW(pop, MF_SEPARATOR, 0, nullptr);
				continue;
			}
			for (const Cmd &c : kCmds)
				if (c.id == id) AppendMenuW(pop, MF_STRING, id, (std::wstring(c.label) + (*c.key ? L"\t" : L"") + c.key).c_str());
		}
		AppendMenuW(bar, MF_POPUP, reinterpret_cast<UINT_PTR>(pop), m.title);
	}
	return bar;
}

HACCEL BuildAccel() {
	std::vector<ACCEL> a;
	for (const Cmd &c : kCmds)
		if (c.vk) a.push_back({static_cast<BYTE>(FVIRTKEY | c.mod), c.vk, static_cast<WORD>(c.id)});
	// A tecla "/" muda de lugar entre teclados (ABNT2, US...): pergunta ao layout atual
	const SHORT slash = VkKeyScanW(L'/');
	if (slash != -1)
		a.push_back({static_cast<BYTE>(FVIRTKEY | C | (HIBYTE(slash) & 1 ? S : 0)), LOBYTE(slash), static_cast<WORD>(IDM_COMMENT)});
	a.push_back({static_cast<BYTE>(FVIRTKEY | C), VK_ADD, IDM_ZOOMIN});
	a.push_back({static_cast<BYTE>(FVIRTKEY | C), VK_SUBTRACT, IDM_ZOOMOUT});
	a.push_back({static_cast<BYTE>(FVIRTKEY | C), VK_NUMPAD0, IDM_ZOOMRESET});
	a.push_back({static_cast<BYTE>(FVIRTKEY | C), VK_F4, IDM_CLOSE});
	return CreateAcceleratorTableW(a.data(), static_cast<int>(a.size()));
}

// ------------------------------------------------------------------ documentos e abas

void UpdateTitle() {
	const Doc *d = Cur();
	std::wstring t = kApp;
	if (d) t = (d->dirty ? L"● " : L"") + d->title + (g_folder.empty() ? L"" : L" - " + FileName(g_folder)) + L" - " + kApp;
	SetWindowTextW(g_main, t.c_str());
}

void InvalidateBars() {
	RECT r;
	GetClientRect(g_main, &r);
	RECT tabs{0, 0, r.right, TabH()}, status{0, r.bottom - StatusH(), r.right, r.bottom};
	InvalidateRect(g_main, &tabs, FALSE);
	InvalidateRect(g_main, &status, FALSE);
}

void MeasureTabs(bool reveal) {
	HDC dc = GetDC(g_main);
	HGDIOBJ old = SelectObject(dc, g_ui);
	RECT c;
	GetClientRect(g_main, &c);
	const int left = SideW(), width = c.right - left;
	std::vector<int> w;
	int total = 0;
	for (const auto &d : g_docs) {
		w.push_back(std::min(TextWidth(dc, d->title), Dpi(220)) + Dpi(48));
		total += w.back();
	}
	SelectObject(dc, old);
	ReleaseDC(g_main, dc);
	if (reveal && Cur()) {
		int x = 0;
		for (int i = 0; i < g_active; i++) x += w[i];
		if (x + w[g_active] - g_tabScroll > width) g_tabScroll = x + w[g_active] - width;
		if (x < g_tabScroll) g_tabScroll = x;
	}
	g_tabScroll = std::clamp(g_tabScroll, 0, std::max(0, total - width));
	g_tabRects.clear();
	int x = left - g_tabScroll;
	for (const int n : w) {
		g_tabRects.push_back({x, 0, x + n, TabH()});
		x += n;
	}
}

void Activate(int i) {
	if (i < 0 || i >= static_cast<int>(g_docs.size())) return;
	Doc *old = Cur();
	g_active = i;
	Layout();
	ShowWindow(g_docs[i]->sci, SW_SHOW);
	// Escondida, a janela guarda a barra horizontal de quando tinha largura zero: recria a barra
	Sci(g_docs[i]->sci, SCI_SETHSCROLLBAR, 0);
	Sci(g_docs[i]->sci, SCI_SETHSCROLLBAR, 1);
	if (old && old != g_docs[i].get()) ShowWindow(old->sci, SW_HIDE);
	SetFocus(g_docs[i]->sci);
	g_matchesStale = true;
	if (FindH()) RefreshMatches();
	MeasureTabs(true);
	UpdateTitle();
	InvalidateBars();
}

Doc *AddDoc() {
	auto d = std::make_unique<Doc>();
	d->sci = CreateEditor(g_main);
	ThemeWindow(d->sci);
	g_docs.push_back(std::move(d));
	return g_docs.back().get();
}

void NewDoc() {
	Doc *d = AddDoc();
	d->title = L"Sem título-" + std::to_wstring(++g_untitled);
	Sci(d->sci, SCI_SETEOLMODE, SC_EOL_CRLF);
	Sci(d->sci, SCI_SETUSETABS, 0);
	Sci(d->sci, SCI_SETTABWIDTH, 4);
	Sci(d->sci, SCI_SETSAVEPOINT);
	ApplyLanguage(*d, g_cfg);
	Activate(static_cast<int>(g_docs.size()) - 1);
}

void GotoLine(Doc &d, int line) {
	const Sci_Position l = std::max(0, line - 1);
	Sci(d.sci, SCI_ENSUREVISIBLEENFORCEPOLICY, l);
	Sci(d.sci, SCI_GOTOLINE, l);
	Sci(d.sci, SCI_VERTICALCENTRECARET);
}

void FillDir(HTREEITEM parent, const std::wstring &dir) {
	struct E { std::wstring name; bool dir; };
	std::vector<E> list;
	WIN32_FIND_DATAW f;
	HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
	if (h == INVALID_HANDLE_VALUE) return;
	do {
		const std::wstring n = f.cFileName;
		if (n != L"." && n != L".." && n != L".git") list.push_back({n, (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) != 0});
	} while (FindNextFileW(h, &f));
	FindClose(h);
	std::sort(list.begin(), list.end(), [](const E &a, const E &b) {
		return a.dir != b.dir ? a.dir : StrCmpLogicalW(a.name.c_str(), b.name.c_str()) < 0;
	});
	SendMessageW(g_tree, WM_SETREDRAW, FALSE, 0);
	for (E &e : list) {
		TVINSERTSTRUCTW i{};
		i.hParent = parent;
		i.hInsertAfter = TVI_LAST;
		i.item.mask = TVIF_TEXT | TVIF_PARAM | TVIF_CHILDREN;
		i.item.pszText = e.name.data();
		i.item.cChildren = e.dir;
		i.item.lParam = reinterpret_cast<LPARAM>(new TreeNode{dir + L"\\" + e.name, e.dir, false});
		TreeView_InsertItem(g_tree, &i);
	}
	SendMessageW(g_tree, WM_SETREDRAW, TRUE, 0);
}

TreeNode *NodeOf(HTREEITEM h) {
	if (!h) return nullptr;
	TVITEMW i{};
	i.mask = TVIF_PARAM | TVIF_HANDLE;
	i.hItem = h;
	return TreeView_GetItem(g_tree, &i) ? reinterpret_cast<TreeNode *>(i.lParam) : nullptr;
}

void OpenFolder(const std::wstring &dir) {
	g_folder = dir;
	while (g_folder.size() > 3 && g_folder.back() == L'\\') g_folder.pop_back();
	TreeView_DeleteAllItems(g_tree);
	if (!g_folder.empty()) {
		g_sidebar = true;
		FillDir(TVI_ROOT, g_folder);
	}
	Layout();
	UpdateTitle();
}

// Recarrega uma pasta do explorador (nullptr = raiz) e devolve o item com o caminho pedido.
HTREEITEM ReloadDir(HTREEITEM item, const std::wstring &select = {}) {
	TreeNode *n = NodeOf(item);
	while (HTREEITEM c = item ? TreeView_GetChild(g_tree, item) : TreeView_GetRoot(g_tree)) TreeView_DeleteItem(g_tree, c);
	if (item) {
		n->loaded = true;
		TVITEMW i{};
		i.mask = TVIF_CHILDREN | TVIF_HANDLE;
		i.hItem = item;
		i.cChildren = 1;
		TreeView_SetItem(g_tree, &i);
	}
	FillDir(item ? item : TVI_ROOT, item ? n->path : g_folder);
	if (item) TreeView_Expand(g_tree, item, TVE_EXPAND);
	for (HTREEITEM c = item ? TreeView_GetChild(g_tree, item) : TreeView_GetRoot(g_tree); c && !select.empty(); c = TreeView_GetNextSibling(g_tree, c))
		if (NodeOf(c)->path == select) return c;
	return nullptr;
}

bool OpenPath(const std::wstring &raw, int line) {
	const std::wstring path = FullPath(raw);
	if (IsDir(path)) {
		OpenFolder(path);
		return true;
	}
	for (size_t i = 0; i < g_docs.size(); i++) {
		if (_wcsicmp(g_docs[i]->path.c_str(), path.c_str()) == 0) {
			Activate(static_cast<int>(i));
			if (line) GotoLine(*g_docs[i], line);
			return true;
		}
	}
	// Reaproveita a aba vazia inicial
	Doc *cur = Cur();
	const bool reuse = cur && g_docs.size() == 1 && cur->path.empty() && !cur->dirty && Sci(cur->sci, SCI_GETLENGTH) == 0;
	Doc *d = reuse ? cur : AddDoc();
	if (!LoadDoc(*d, path, g_cfg)) {
		const std::wstring why = LastErrorText();
		if (!reuse) {
			DestroyWindow(d->sci);
			g_docs.pop_back();
		}
		Ask(L"Não foi possível abrir:\n" + path + L"\n\n" + why, MB_ICONERROR);
		return false;
	}
	Activate(reuse ? g_active : static_cast<int>(g_docs.size()) - 1);
	if (line) GotoLine(*d, line);
	return true;
}

bool SaveAs(Doc &d) {
	const Language &lang = Languages()[d.lang];
	const std::wstring ext = lang.exts.empty() ? L"txt" : Widen(lang.exts[0]);
	std::wstring filter = lang.name + L" (*." + ext + L")";
	filter += L'\0' + (L"*." + ext) + L'\0' + L"Todos os arquivos (*.*)" + L'\0' + L"*.*" + L'\0';
	wchar_t buf[4096] = L"";
	wcscpy_s(buf, d.path.empty() ? d.title.c_str() : FileName(d.path).c_str());
	const std::wstring dir = d.path.empty() ? g_folder : DirName(d.path);
	OPENFILENAMEW o{sizeof(o)};
	o.hwndOwner = g_main;
	o.lpstrFilter = filter.c_str();
	o.nFilterIndex = d.path.empty() ? 1 : 2;
	o.lpstrFile = buf;
	o.nMaxFile = ARRAYSIZE(buf);
	o.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
	o.lpstrDefExt = d.path.empty() ? ext.c_str() : nullptr;
	o.Flags = OFN_OVERWRITEPROMPT | OFN_NOCHANGEDIR | OFN_EXPLORER | OFN_HIDEREADONLY;
	if (!GetSaveFileNameW(&o)) return false;
	const std::wstring oldPath = d.path, oldTitle = d.title;
	d.path = buf;
	d.title = FileName(d.path);
	if (!SaveDoc(d)) {
		const std::wstring why = LastErrorText();
		d.path = oldPath;
		d.title = oldTitle;
		Ask(L"Não foi possível salvar:\n" + std::wstring(buf) + L"\n\n" + why, MB_ICONERROR);
		return false;
	}
	const int l = DetectLanguage(d.path, GetText(d.sci).substr(0, 4096));
	if (l != d.lang) {
		d.lang = l;
		ApplyLanguage(d, g_cfg);
	}
	return true;
}

bool Save(Doc &d) {
	if (d.binary) {
		Ask(L"Este arquivo parece binário e foi aberto só para leitura. Salvar poderia corrompê-lo.", MB_ICONINFORMATION);
		return false;
	}
	bool ok;
	if (d.path.empty()) {
		ok = SaveAs(d);
	} else {
		ok = SaveDoc(d);
		if (!ok) Ask(L"Não foi possível salvar:\n" + d.path + L"\n\n" + LastErrorText(), MB_ICONERROR);
	}
	if (ok && _wcsicmp(d.path.c_str(), SettingsPath().c_str()) == 0) {
		// Editou as próprias configurações: vale na hora
		LoadSettings();
		EnsureFont();
		ApplyUiTheme();
		Layout();
	}
	MeasureTabs(false);
	UpdateTitle();
	InvalidateBars();
	return ok;
}

bool ConfirmClose(Doc &d) {
	if (!d.dirty) return true;
	const int r = Ask(L"Salvar as alterações em \"" + d.title + L"\"?", MB_YESNOCANCEL | MB_ICONWARNING);
	return r == IDNO || (r == IDYES && Save(d));
}

void CloseTab(int i) {
	if (i < 0 || i >= static_cast<int>(g_docs.size())) return;
	if (g_docs[i]->dirty) Activate(i);
	if (!ConfirmClose(*g_docs[i])) return;
	if (!g_docs[i]->path.empty()) g_closed.push_back(g_docs[i]->path);
	HWND dead = g_docs[i]->sci;
	g_docs.erase(g_docs.begin() + i);
	g_hoverTab = -1;
	if (g_docs.empty()) {
		g_active = -1;
		NewDoc();
	} else {
		const int next = g_active > i || g_active >= static_cast<int>(g_docs.size()) ? g_active - 1 : g_active;
		g_active = -1;
		Activate(next);
	}
	DestroyWindow(dead);
}

// Arquivos alterados por outro programa: recarrega, ou pergunta se houver edição pendente.
void CheckDisk() {
	if (g_checking) return;
	g_checking = true;
	for (size_t i = 0; i < g_docs.size(); i++) {
		Doc &d = *g_docs[i];
		FILETIME ft;
		if (d.path.empty() || !FileTime(d.path, ft) || CompareFileTime(&ft, &d.mtime) == 0) continue;
		d.mtime = ft;
		if (d.dirty && Ask(L"\"" + d.title + L"\" mudou no disco e tem alterações não salvas aqui.\n\nDescartar as suas e recarregar?", MB_YESNO | MB_ICONWARNING | MB_DEFBUTTON2) != IDYES)
			continue;
		const Sci_Position pos = Sci(d.sci, SCI_GETCURRENTPOS), top = Sci(d.sci, SCI_GETFIRSTVISIBLELINE);
		const int lang = d.lang;
		if (LoadDoc(d, d.path, g_cfg)) {
			if (lang != d.lang) {
				d.lang = lang;
				ApplyLanguage(d, g_cfg);
			}
			Sci(d.sci, SCI_SETEMPTYSELECTION, std::min<Sci_Position>(pos, Sci(d.sci, SCI_GETLENGTH)));
			Sci(d.sci, SCI_SETFIRSTVISIBLELINE, top);
		}
	}
	g_checking = false;
	InvalidateBars();
}

// ------------------------------------------------------------------ localizar e substituir

void RefreshMatches() {
	Doc *d = Cur();
	if (!d) return;
	g_matchesStale = false;
	g_matches.clear();
	g_badRegex = false;
	HWND s = d->sci;
	const Sci_Position len = Sci(s, SCI_GETLENGTH);
	Sci(s, SCI_SETINDICATORCURRENT, 8);
	Sci(s, SCI_INDICATORCLEARRANGE, 0, len);
	const std::string what = Narrow(WindowText(g_findEdit));
	if (!what.empty()) {
		Sci(s, SCI_SETSEARCHFLAGS, (g_matchCase ? SCFIND_MATCHCASE : 0) | (g_wholeWord ? SCFIND_WHOLEWORD : 0) |
									   (g_regex ? SCFIND_REGEXP | SCFIND_CXX11REGEX : 0));
		Sci_Position from = 0;
		while (from <= len && g_matches.size() < 100000) {
			Sci(s, SCI_SETTARGETRANGE, from, len);
			const Sci_Position at = Sci(s, SCI_SEARCHINTARGET, what.size(), what.c_str());
			if (at < 0) {
				g_badRegex = at == -2;
				break;
			}
			const Sci_Position end = Sci(s, SCI_GETTARGETEND);
			if (end > at) {
				g_matches.emplace_back(at, end);
				if (g_matches.size() <= 5000) Sci(s, SCI_INDICATORFILLRANGE, at, end - at);
			}
			from = end > at ? end : Sci(s, SCI_POSITIONAFTER, end);
			if (from == end && end == at) break;
		}
		Sci(s, SCI_SETSTATUS, 0);
	}
	InvalidateRect(g_find, nullptr, FALSE);
}

void SelectMatch(size_t i) {
	Doc *d = Cur();
	if (!d || i >= g_matches.size()) return;
	const Sci_Position line = Sci(d->sci, SCI_LINEFROMPOSITION, g_matches[i].first);
	Sci(d->sci, SCI_ENSUREVISIBLE, line);
	Sci(d->sci, SCI_SETSEL, g_matches[i].first, g_matches[i].second);
	InvalidateRect(g_find, nullptr, FALSE);
}

void FindStep(bool forward, bool fromStart = false) {
	Doc *d = Cur();
	if (!d) return;
	if (g_matchesStale) RefreshMatches();
	if (g_matches.empty()) return;
	const Sci_Position a = Sci(d->sci, SCI_GETSELECTIONSTART), b = Sci(d->sci, SCI_GETSELECTIONEND);
	if (forward) {
		const Sci_Position p = fromStart ? a : b;
		const auto it = std::lower_bound(g_matches.begin(), g_matches.end(), std::make_pair(p, Sci_Position(0)));
		SelectMatch(it == g_matches.end() ? 0 : it - g_matches.begin());
	} else {
		const auto it = std::lower_bound(g_matches.begin(), g_matches.end(), std::make_pair(a, Sci_Position(0)));
		SelectMatch(it == g_matches.begin() ? g_matches.size() - 1 : it - g_matches.begin() - 1);
	}
}

void ReplaceMatch(Doc &d, const std::pair<Sci_Position, Sci_Position> &m, const std::string &with) {
	Sci(d.sci, SCI_SETTARGETRANGE, m.first, m.second);
	if (g_regex) {
		// Refaz a busca neste trecho para que \1, \2... valham
		const std::string what = Narrow(WindowText(g_findEdit));
		if (Sci(d.sci, SCI_SEARCHINTARGET, what.size(), what.c_str()) < 0) return;
		Sci(d.sci, SCI_REPLACETARGETRE, with.size(), with.c_str());
	} else {
		Sci(d.sci, SCI_REPLACETARGET, with.size(), with.c_str());
	}
}

void ReplaceOne() {
	Doc *d = Cur();
	if (!d || d->binary) return;
	if (g_matchesStale) RefreshMatches();
	const auto sel = std::make_pair(Sci_Position(Sci(d->sci, SCI_GETSELECTIONSTART)), Sci_Position(Sci(d->sci, SCI_GETSELECTIONEND)));
	if (std::binary_search(g_matches.begin(), g_matches.end(), sel)) {
		ReplaceMatch(*d, sel, Narrow(WindowText(g_replEdit)));
		const Sci_Position end = Sci(d->sci, SCI_GETTARGETEND);
		Sci(d->sci, SCI_SETSEL, end, end);
		RefreshMatches();
	}
	FindStep(true);
}

void ReplaceAll() {
	Doc *d = Cur();
	if (!d || d->binary) return;
	RefreshMatches();
	const std::string with = Narrow(WindowText(g_replEdit));
	Sci(d->sci, SCI_BEGINUNDOACTION);
	for (size_t i = g_matches.size(); i-- > 0;) ReplaceMatch(*d, g_matches[i], with);
	Sci(d->sci, SCI_ENDUNDOACTION);
	RefreshMatches();
}

void ShowFind(bool replace) {
	Doc *d = Cur();
	if (!d) return;
	g_replaceMode = replace;
	const std::string sel = GetSelection(d->sci);
	ShowWindow(g_find, SW_SHOW);
	ShowWindow(g_replEdit, replace ? SW_SHOW : SW_HIDE);
	if (!sel.empty() && sel.size() < 200 && sel.find('\n') == std::string::npos) SetWindowTextW(g_findEdit, Widen(sel).c_str());
	Layout();
	SetFocus(g_findEdit);
	SendMessageW(g_findEdit, EM_SETSEL, 0, -1);
	RefreshMatches();
}

void HideFind() {
	ShowWindow(g_find, SW_HIDE);
	Doc *d = Cur();
	for (auto &x : g_docs) {
		Sci(x->sci, SCI_SETINDICATORCURRENT, 8);
		Sci(x->sci, SCI_INDICATORCLEARRANGE, 0, Sci(x->sci, SCI_GETLENGTH));
	}
	Layout();
	if (d) SetFocus(d->sci);
}

enum { FB_CASE = 1, FB_WORD, FB_REGEX, FB_PREV, FB_NEXT, FB_CLOSE, FB_REPLACE, FB_ALL };

void LayoutFind() {
	RECT r;
	GetClientRect(g_find, &r);
	const int row = Dpi(26), y0 = Dpi(7), y1 = Dpi(39), x = Dpi(10);
	const int w = std::clamp<int>(r.right - Dpi(360), Dpi(120), Dpi(420));
	MoveWindow(g_findEdit, x + Dpi(6), y0 + Dpi(5), w - Dpi(12), row - Dpi(8), TRUE);
	MoveWindow(g_replEdit, x + Dpi(6), y1 + Dpi(5), w - Dpi(12), row - Dpi(8), TRUE);
	g_findButtons.clear();
	int bx = x + w + Dpi(8);
	const auto add = [&](int id, const wchar_t *t, int width, int y, bool on = false) {
		g_findButtons.push_back({{bx, y, bx + Dpi(width), y + row}, id, t, on});
		bx += Dpi(width + 4);
	};
	add(FB_CASE, L"Aa", 30, y0, g_matchCase);
	add(FB_WORD, L"ab|", 30, y0, g_wholeWord);
	add(FB_REGEX, L".*", 30, y0, g_regex);
	add(FB_PREV, L"↑", 28, y0);
	add(FB_NEXT, L"↓", 28, y0);
	add(FB_CLOSE, L"✕", 28, y0);
	if (g_replaceMode) {
		bx = x + w + Dpi(8);
		add(FB_REPLACE, L"Substituir", 80, y1);
		add(FB_ALL, L"Todas", 60, y1);
	}
}

LRESULT CALLBACK FindProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
	switch (msg) {
	case WM_ERASEBKGND: return 1;
	case WM_SIZE: LayoutFind(); InvalidateRect(h, nullptr, FALSE); return 0;
	case WM_CTLCOLOREDIT:
		SetTextColor(reinterpret_cast<HDC>(w), T().panelFg);
		SetBkColor(reinterpret_cast<HDC>(w), T().input);
		return reinterpret_cast<LRESULT>(g_brInput);
	case WM_COMMAND:
		if (HIWORD(w) == EN_CHANGE && LOWORD(w) == IDC_FIND) {
			RefreshMatches();
			FindStep(true, true);
		}
		return 0;
	case WM_LBUTTONDOWN: {
		const POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		for (const Button b : g_findButtons) {
			if (!PtInRect(&b.rc, p)) continue;
			switch (b.id) {
			case FB_CASE: g_matchCase = !g_matchCase; break;
			case FB_WORD: g_wholeWord = !g_wholeWord; break;
			case FB_REGEX: g_regex = !g_regex; break;
			case FB_PREV: FindStep(false); return 0;
			case FB_NEXT: FindStep(true); return 0;
			case FB_CLOSE: HideFind(); return 0;
			case FB_REPLACE: ReplaceOne(); return 0;
			case FB_ALL: ReplaceAll(); return 0;
			}
			LayoutFind();
			RefreshMatches();
			return 0;
		}
		return 0;
	}
	case WM_PAINT:
		Buffered(h, [&](HDC dc, const RECT &r) {
			const Theme &t = T();
			Fill(dc, r, t.bar);
			Fill(dc, {0, 0, r.right, 1}, t.border);
			for (HWND e : {g_findEdit, g_replEdit}) {
				if (e == g_replEdit && !g_replaceMode) continue;
				RECT b;
				GetWindowRect(e, &b);
				MapWindowPoints(nullptr, h, reinterpret_cast<POINT *>(&b), 2);
				InflateRect(&b, Dpi(6), Dpi(5));
				Fill(dc, b, g_badRegex && e == g_findEdit ? t.cls[static_cast<int>(Cls::Error)].fg : t.border);
				InflateRect(&b, -1, -1);
				Fill(dc, b, t.input);
			}
			for (const Button &b : g_findButtons) {
				Fill(dc, b.rc, b.on ? t.accent : t.hover);
				Label(dc, b.text, b.rc, b.on ? t.bar : t.panelFg, DT_CENTER);
			}
			std::wstring info;
			if (g_badRegex) info = L"Expressão inválida";
			else if (GetWindowTextLengthW(g_findEdit)) {
				info = L"Nenhum resultado";
				if (!g_matches.empty() && Cur()) {
					const Sci_Position a = Sci(Cur()->sci, SCI_GETSELECTIONSTART);
					const auto it = std::lower_bound(g_matches.begin(), g_matches.end(), std::make_pair(a, Sci_Position(0)));
					const bool on = it != g_matches.end() && it->first == a;
					info = (on ? std::to_wstring(it - g_matches.begin() + 1) : L"?") + L" de " + std::to_wstring(g_matches.size());
				}
			}
			if (g_findButtons.size() > 5) {
				const RECT &last = g_findButtons[5].rc;
				Label(dc, info, {last.right + Dpi(8), last.top, r.right, last.bottom}, t.muted);
			}
		});
		return 0;
	}
	return DefWindowProcW(h, msg, w, l);
}

// ------------------------------------------------------------------ paleta

bool SkipDir(const std::wstring &n) {
	static const wchar_t *skip[] = {L".git", L".hg", L".svn", L"node_modules", L".venv", L"venv", L"__pycache__", L"target", L".vs", L".idea", L".gradle", L".next", L"bin", L"obj"};
	for (const wchar_t *s : skip)
		if (_wcsicmp(n.c_str(), s) == 0) return true;
	return false;
}

void Walk(const std::wstring &root, unsigned gen, const std::function<bool(const std::wstring &, uint64_t)> &visit) {
	std::vector<std::wstring> stack{root};
	while (!stack.empty() && g_gen == gen) {
		const std::wstring dir = std::move(stack.back());
		stack.pop_back();
		WIN32_FIND_DATAW f;
		HANDLE h = FindFirstFileExW((dir + L"\\*").c_str(), FindExInfoBasic, &f, FindExSearchNameMatch, nullptr, FIND_FIRST_EX_LARGE_FETCH);
		if (h == INVALID_HANDLE_VALUE) continue;
		do {
			const std::wstring n = f.cFileName;
			if (n == L"." || n == L"..") continue;
			if (f.dwFileAttributes & FILE_ATTRIBUTE_DIRECTORY) {
				// Junções podem formar ciclos
				if (!(f.dwFileAttributes & FILE_ATTRIBUTE_REPARSE_POINT) && !SkipDir(n)) stack.push_back(dir + L"\\" + n);
			} else if (!visit(dir + L"\\" + n, (static_cast<uint64_t>(f.nFileSizeHigh) << 32) | f.nFileSizeLow)) {
				FindClose(h);
				return;
			}
		} while (g_gen == gen && FindNextFileW(h, &f));
		FindClose(h);
	}
}

void Post(Results *r) {
	if (g_gen != r->gen || !PostMessageW(g_main, WM_RESULTS, 0, reinterpret_cast<LPARAM>(r))) delete r;
}

void StartFileList() {
	if (g_folder.empty()) return;
	g_palBusy = true;
	std::thread([root = g_folder, gen = ++g_gen] {
		auto *r = new Results{gen, true, {}};
		Walk(root, gen, [&](const std::wstring &p, uint64_t) {
			const std::wstring rel = p.substr(root.size() + (root.back() == L'\\' ? 0 : 1));
			r->items.push_back({FileName(p), DirName(rel), 0, p, 0});
			return r->items.size() < 100000;
		});
		Post(r);
	}).detach();
}

void StartSearch(const std::wstring &query) {
	const unsigned gen = ++g_gen;
	g_palBusy = false;
	if (g_folder.empty() || query.size() < 2) return;
	g_palBusy = true;
	std::thread([root = g_folder, gen, needle = Narrow(query)] {
		auto *r = new Results{gen, false, {}};
		const auto fold = [](unsigned char c) { return static_cast<char>(c >= 'A' && c <= 'Z' ? c + 32 : c); };
		std::string low = needle;
		std::transform(low.begin(), low.end(), low.begin(), fold);
		std::string text, lowText;
		Walk(root, gen, [&](const std::wstring &p, uint64_t size) {
			if (size == 0 || size > (4u << 20) || !ReadWhole(p, text)) return true;
			if (text.find('\0') != std::string::npos) return true;
			lowText.resize(text.size());
			std::transform(text.begin(), text.end(), lowText.begin(), fold);
			int line = 1;
			size_t counted = 0, at = 0;
			while ((at = lowText.find(low, at)) != std::string::npos) {
				line += static_cast<int>(std::count(text.begin() + counted, text.begin() + at, '\n'));
				counted = at;
				size_t a = text.rfind('\n', at), b = text.find('\n', at);
				a = a == std::string::npos ? 0 : a + 1;
				b = b == std::string::npos ? text.size() : b;
				while (a < at && (text[a] == ' ' || text[a] == '\t')) a++;
				const std::wstring rel = p.substr(root.size() + (root.back() == L'\\' ? 0 : 1));
				std::wstring shown = Widen(std::string_view(text).substr(a, std::min<size_t>(b - a, 200)));
				for (wchar_t &c : shown) if (c < 32) c = L' ';
				r->items.push_back({shown, rel + L":" + std::to_wstring(line), 0, p, line});
				if (r->items.size() >= 1000) return false;
				at = b;
			}
			return true;
		});
		Post(r);
	}).detach();
}

// Pontua a correspondência por subsequência; -1 = não corresponde.
int Score(const std::wstring &label, const std::wstring &query) {
	if (query.empty()) return 0;
	const std::wstring l = Lower(label);
	if (const size_t at = l.find(query); at != std::wstring::npos) return 1000 - static_cast<int>(std::min<size_t>(at, 200)) - static_cast<int>(std::min<size_t>(l.size(), 200)) / 4;
	size_t q = 0;
	int score = 300, last = -1;
	for (size_t i = 0; i < l.size() && q < query.size(); i++) {
		if (l[i] != query[q]) continue;
		if (last >= 0) score -= std::min(static_cast<int>(i) - last - 1, 20);
		last = static_cast<int>(i);
		q++;
	}
	return q == query.size() ? std::max(score, 1) : -1;
}

void FilterPalette() {
	std::wstring q = WindowText(g_palEdit);
	g_palShown.clear();
	if (g_palMode == Pal::Goto) {
		if (Doc *d = Cur()) {
			const int max = static_cast<int>(Sci(d->sci, SCI_GETLINECOUNT));
			const int n = std::clamp(_wtoi(q.c_str()), 1, max);
			g_palShown.push_back({L"Ir para a linha " + std::to_wstring(n), L"de " + std::to_wstring(max), n});
		}
	} else if (g_palMode == Pal::Search) {
		g_palShown = g_palAll;
	} else {
		q = Lower(q);
		q.erase(std::remove(q.begin(), q.end(), L' '), q.end());
		std::vector<std::pair<int, size_t>> hits;
		for (size_t i = 0; i < g_palAll.size(); i++) {
			std::wstring label = g_palAll[i].label;
			label.erase(std::remove(label.begin(), label.end(), L' '), label.end());
			int s = Score(label, q);
			if (s < 0 && g_palMode == Pal::Files) s = Score(g_palAll[i].detail + L"\\" + label, q) >= 0 ? 0 : -1;
			if (s >= 0) hits.emplace_back(-s, i);
		}
		const size_t keep = std::min<size_t>(hits.size(), 400);
		std::partial_sort(hits.begin(), hits.begin() + keep, hits.end());
		for (size_t i = 0; i < keep; i++) g_palShown.push_back(g_palAll[hits[i].second]);
	}
	if (g_palShown.empty()) {
		const wchar_t *msg = (g_palMode == Pal::Files || g_palMode == Pal::Search) && g_folder.empty() ? L"Abra uma pasta primeiro (Ctrl+Shift+O)"
							 : g_palBusy ? L"Procurando..."
							 : g_palMode == Pal::Search && q.size() < 2 ? L"Digite o texto a procurar nos arquivos da pasta"
							 : L"Nenhum resultado";
		g_palShown.push_back({msg, L"", -1});
	}
	SendMessageW(g_palList, WM_SETREDRAW, FALSE, 0);
	SendMessageW(g_palList, LB_SETCOUNT, g_palShown.size(), 0);
	SendMessageW(g_palList, LB_SETCURSEL, 0, 0);
	SendMessageW(g_palList, WM_SETREDRAW, TRUE, 0);
	InvalidateRect(g_palList, nullptr, TRUE);
	Layout();
}

void OpenPalette(Pal mode) {
	g_palMode = mode;
	g_palAll.clear();
	++g_gen;
	g_palBusy = false;
	const wchar_t *cue = L"";
	switch (mode) {
	case Pal::Files: cue = L"Nome do arquivo"; StartFileList(); break;
	case Pal::Commands:
		cue = L"Nome do comando";
		for (const Cmd &c : kCmds)
			if (c.id != IDM_PALETTE) g_palAll.push_back({c.label, c.key, c.id});
		break;
	case Pal::Languages:
		cue = L"Linguagem";
		for (size_t i = 0; i < Languages().size(); i++) {
			std::wstring ext;
			for (size_t k = 0; k < Languages()[i].exts.size() && k < 5; k++) ext += (k ? L" ." : L".") + Widen(Languages()[i].exts[k]);
			g_palAll.push_back({Languages()[i].name, ext, static_cast<int>(i)});
		}
		break;
	case Pal::Goto: cue = L"Número da linha"; break;
	case Pal::Encoding:
		cue = L"Codificação usada ao salvar";
		for (int i = 0; i < 5; i++) g_palAll.push_back({EncName(static_cast<Enc>(i)), L"", i});
		break;
	case Pal::Indent:
		cue = L"Recuo";
		for (const int n : {2, 3, 4, 8}) g_palAll.push_back({L"Espaços: " + std::to_wstring(n), L"", n});
		for (const int n : {2, 4, 8}) g_palAll.push_back({L"Tabulação: " + std::to_wstring(n), L"", 100 + n});
		break;
	case Pal::Search: cue = L"Localizar em todos os arquivos da pasta"; break;
	case Pal::None: return;
	}
	SetWindowTextW(g_palEdit, L"");
	SendMessageW(g_palEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(cue));
	FilterPalette();
	SetWindowPos(g_pal, HWND_TOP, 0, 0, 0, 0, SWP_NOMOVE | SWP_NOSIZE | SWP_SHOWWINDOW);
	SetFocus(g_palEdit);
}

void ClosePalette() {
	if (g_palMode == Pal::None) return;
	g_palMode = Pal::None;
	++g_gen;
	KillTimer(g_main, kTimerSearch);
	ShowWindow(g_pal, SW_HIDE);
	g_palAll.clear();
	g_palAll.shrink_to_fit();
	g_palShown.clear();
	if (Doc *d = Cur()) SetFocus(d->sci);
}

void AcceptPalette() {
	const LRESULT i = SendMessageW(g_palList, LB_GETCURSEL, 0, 0);
	if (i < 0 || i >= static_cast<LRESULT>(g_palShown.size()) || g_palShown[i].value < 0) return;
	const PalItem item = g_palShown[i];
	const Pal mode = g_palMode;
	ClosePalette();
	Doc *d = Cur();
	switch (mode) {
	case Pal::Files:
	case Pal::Search: OpenPath(item.path, item.line); break;
	case Pal::Commands: RunCommand(item.value); break;
	case Pal::Languages:
		if (d) {
			d->lang = item.value;
			ApplyLanguage(*d, g_cfg);
		}
		break;
	case Pal::Goto:
		if (d) GotoLine(*d, item.value);
		break;
	case Pal::Encoding:
		if (d && d->enc != static_cast<Enc>(item.value)) {
			d->enc = static_cast<Enc>(item.value);
			d->dirty = true;
			UpdateTitle();
		}
		break;
	case Pal::Indent:
		if (d) {
			Sci(d->sci, SCI_SETUSETABS, item.value > 100);
			Sci(d->sci, SCI_SETTABWIDTH, item.value % 100);
		}
		break;
	case Pal::None: break;
	}
	InvalidateBars();
}

LRESULT CALLBACK PaletteProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
	switch (msg) {
	case WM_ERASEBKGND: return 1;
	case WM_CTLCOLOREDIT:
		SetTextColor(reinterpret_cast<HDC>(w), T().panelFg);
		SetBkColor(reinterpret_cast<HDC>(w), T().input);
		return reinterpret_cast<LRESULT>(g_brInput);
	case WM_CTLCOLORLISTBOX: return reinterpret_cast<LRESULT>(g_brPanel);
	case WM_COMMAND:
		if (LOWORD(w) == IDC_PALEDIT && HIWORD(w) == EN_CHANGE && g_palMode != Pal::None) {
			if (g_palMode == Pal::Search) SetTimer(g_main, kTimerSearch, 250, nullptr);
			else FilterPalette();
		} else if (LOWORD(w) == IDC_PALLIST && HIWORD(w) == LBN_SELCHANGE) {
			SetFocus(g_palEdit);
			AcceptPalette();
		}
		return 0;
	case WM_MEASUREITEM: reinterpret_cast<MEASUREITEMSTRUCT *>(l)->itemHeight = Dpi(26); return TRUE;
	case WM_DRAWITEM: {
		const auto &d = *reinterpret_cast<DRAWITEMSTRUCT *>(l);
		if (d.itemID >= g_palShown.size()) return TRUE;
		const Theme &t = T();
		const PalItem &p = g_palShown[d.itemID];
		const bool sel = (d.itemState & ODS_SELECTED) && p.value >= 0;
		Fill(d.hDC, d.rcItem, sel ? t.hover : t.panel);
		RECT r = d.rcItem;
		r.left += Dpi(12);
		r.right -= Dpi(12);
		const int dw = std::min<int>(TextWidth(d.hDC, p.detail), (r.right - r.left) / 2);
		Label(d.hDC, p.detail, {r.right - dw, r.top, r.right, r.bottom}, t.muted, DT_RIGHT);
		Label(d.hDC, p.label, {r.left, r.top, r.right - dw - Dpi(12), r.bottom}, p.value < 0 ? t.muted : t.panelFg);
		return TRUE;
	}
	case WM_PAINT:
		Buffered(h, [&](HDC dc, const RECT &r) {
			Fill(dc, r, T().accent);
			Fill(dc, {1, 1, r.right - 1, r.bottom - 1}, T().panel);
			RECT e;
			GetWindowRect(g_palEdit, &e);
			MapWindowPoints(nullptr, h, reinterpret_cast<POINT *>(&e), 2);
			InflateRect(&e, Dpi(6), Dpi(6));
			Fill(dc, e, T().border);
			InflateRect(&e, -1, -1);
			Fill(dc, e, T().input);
		});
		return 0;
	}
	return DefWindowProcW(h, msg, w, l);
}

// Teclas dos campos de busca e da paleta
LRESULT CALLBACK EditProc(HWND h, UINT msg, WPARAM w, LPARAM l, UINT_PTR, DWORD_PTR) {
	const bool pal = h == g_palEdit;
	if (msg == WM_KEYDOWN) {
		if (w == VK_ESCAPE) {
			pal ? ClosePalette() : HideFind();
			return 0;
		}
		if (w == VK_RETURN) {
			if (pal) AcceptPalette();
			else if (h == g_replEdit) ReplaceOne();
			else FindStep(GetKeyState(VK_SHIFT) >= 0);
			return 0;
		}
		if (w == VK_TAB && !pal && g_replaceMode && GetKeyState(VK_CONTROL) >= 0) {
			SetFocus(h == g_findEdit ? g_replEdit : g_findEdit);
			return 0;
		}
		if (pal && (w == VK_UP || w == VK_DOWN || w == VK_PRIOR || w == VK_NEXT)) {
			const int n = static_cast<int>(g_palShown.size()), step = w == VK_UP ? -1 : w == VK_DOWN ? 1 : w == VK_PRIOR ? -10 : 10;
			int i = static_cast<int>(SendMessageW(g_palList, LB_GETCURSEL, 0, 0)) + step;
			if (step == -1 && i < 0) i = n - 1;
			if (step == 1 && i >= n) i = 0;
			SendMessageW(g_palList, LB_SETCURSEL, std::clamp(i, 0, n - 1), 0);
			return 0;
		}
	}
	if (msg == WM_CHAR && (w == VK_RETURN || w == VK_ESCAPE || w == VK_TAB)) return 0;
	if (msg == WM_KILLFOCUS && pal && reinterpret_cast<HWND>(w) != g_palList) PostMessageW(g_main, WM_COMMAND, IDC_PALEDIT, 0);
	if (msg == WM_NCDESTROY) RemoveWindowSubclass(h, EditProc, 1);
	return DefSubclassProc(h, msg, w, l);
}

// ------------------------------------------------------------------ executar

bool Launch(std::wstring cmd, const std::wstring &dir) {
	STARTUPINFOW si{sizeof(si)};
	PROCESS_INFORMATION pi{};
	if (!CreateProcessW(nullptr, cmd.data(), nullptr, nullptr, FALSE, CREATE_NEW_CONSOLE, nullptr, dir.empty() ? nullptr : dir.c_str(), &si, &pi)) return false;
	CloseHandle(pi.hThread);
	CloseHandle(pi.hProcess);
	return true;
}

void RunFile() {
	Doc *d = Cur();
	if (!d) return;
	const Language &lang = Languages()[d->lang];
	if (lang.run.empty()) {
		Ask(L"Não há comando de execução para " + lang.name + L".\n\nVocê pode definir um em Arquivo > Adicionar ou alterar linguagens.", MB_ICONINFORMATION);
		return;
	}
	if ((d->dirty || d->path.empty()) && !Save(*d)) return;
	const std::wstring dir = DirName(d->path), file = FileName(d->path);
	std::wstring cmd = lang.run;
	const auto sub = [&](const std::wstring &k, const std::wstring &v) {
		for (size_t i = 0; (i = cmd.find(k, i)) != std::wstring::npos; i += v.size()) cmd.replace(i, k.size(), v);
	};
	sub(L"{file}", d->path);
	sub(L"{dir}", dir);
	sub(L"{name}", file.substr(0, file.find_last_of(L'.')));
	if (!Launch(L"cmd.exe /d /s /c \"chcp 65001>nul & " + cmd + L" & echo. & pause\"", dir)) Ask(L"Não foi possível executar.\n\n" + LastErrorText(), MB_ICONERROR);
}

void OpenTerminal() {
	const Doc *d = Cur();
	const std::wstring dir = !g_folder.empty() ? g_folder : d && !d->path.empty() ? DirName(d->path) : L"";
	const HINSTANCE r = ShellExecuteW(g_main, nullptr, L"wt.exe", dir.empty() ? nullptr : (L"-d \"" + dir + (dir.back() == L'\\' ? L"\\\"" : L"\"")).c_str(), nullptr, SW_SHOW);
	if (reinterpret_cast<INT_PTR>(r) <= 32) Launch(L"powershell.exe -NoLogo", dir);
}

// ------------------------------------------------------------------ comandos

void PickFiles() {
	std::vector<wchar_t> buf(65536);
	const Doc *d = Cur();
	const std::wstring dir = d && !d->path.empty() ? DirName(d->path) : g_folder;
	OPENFILENAMEW o{sizeof(o)};
	o.hwndOwner = g_main;
	o.lpstrFilter = L"Todos os arquivos (*.*)\0*.*\0";
	o.lpstrFile = buf.data();
	o.nMaxFile = static_cast<DWORD>(buf.size());
	o.lpstrInitialDir = dir.empty() ? nullptr : dir.c_str();
	o.Flags = OFN_ALLOWMULTISELECT | OFN_EXPLORER | OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
	if (!GetOpenFileNameW(&o)) return;
	const std::wstring first = buf.data();
	const wchar_t *p = buf.data() + first.size() + 1;
	if (!*p) OpenPath(first);
	for (; *p; p += wcslen(p) + 1) OpenPath(first + L"\\" + p);
}

void PickFolder() {
	IFileOpenDialog *dlg = nullptr;
	if (FAILED(CoCreateInstance(CLSID_FileOpenDialog, nullptr, CLSCTX_INPROC_SERVER, IID_PPV_ARGS(&dlg)))) return;
	DWORD opt = 0;
	dlg->GetOptions(&opt);
	dlg->SetOptions(opt | FOS_PICKFOLDERS | FOS_FORCEFILESYSTEM);
	IShellItem *item = nullptr;
	if (SUCCEEDED(dlg->Show(g_main)) && SUCCEEDED(dlg->GetResult(&item))) {
		PWSTR path = nullptr;
		if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) OpenFolder(path);
		CoTaskMemFree(path);
		item->Release();
	}
	dlg->Release();
}

void PickFont() {
	LOGFONTW lf{};
	wcsncpy_s(lf.lfFaceName, Widen(g_cfg.font).c_str(), _TRUNCATE);
	lf.lfHeight = -MulDiv(g_cfg.fontSize, static_cast<int>(GetDpiForWindow(g_main)), 72);
	CHOOSEFONTW cf{sizeof(cf)};
	cf.hwndOwner = g_main;
	cf.lpLogFont = &lf;
	cf.Flags = CF_FIXEDPITCHONLY | CF_INITTOLOGFONTSTRUCT | CF_NOSCRIPTSEL | CF_NOVERTFONTS;
	if (!ChooseFontW(&cf)) return;
	g_cfg.font = Narrow(lf.lfFaceName);
	g_cfg.fontSize = std::clamp(cf.iPointSize / 10, 6, 72);
	for (auto &d : g_docs) ApplyStyle(*d, g_cfg);
}

void SetZoom(int z) {
	g_cfg.zoom = std::clamp(z, -8, 40);
	for (auto &d : g_docs) {
		Sci(d->sci, SCI_SETZOOM, g_cfg.zoom);
		OnUpdateUI(*d);
	}
}

void EditMsg(UINT edit, UINT sci) {
	const HWND f = GetFocus();
	if (f == g_findEdit || f == g_replEdit || f == g_palEdit) SendMessageW(f, edit, 0, edit == EM_SETSEL ? -1 : 0);
	else if (Doc *d = Cur()) Sci(d->sci, sci);
}

void OpenLanguagesFile() {
	const std::wstring p = g_dataDir + L"\\languages.conf";
	if (!Exists(p)) {
		SHCreateDirectoryExW(nullptr, g_dataDir.c_str(), nullptr);
		WriteWhole(p, "# Suas linguagens. Vale ao reabrir o programa.\n"
					  "# Um nome que já existe altera só as chaves citadas; um nome novo cria a linguagem.\n#\n"
					  "# [MinhaLinguagem]\n# lexer=generic\n# ext=minha\n# line=//\n# block=/* */\n# quotes=\"'\n"
					  "# kw=if else while function return\n# kw2=int string bool\n# run=meucompilador \"{file}\"\n#\n"
					  "# [Python]\n# run=py -3 \"{file}\"\n");
	}
	OpenPath(p);
}

void RunCommand(int id) {
	Doc *d = Cur();
	if (!d) return;
	HWND s = d->sci;
	switch (id) {
	case IDM_NEW: NewDoc(); break;
	case IDM_OPEN: PickFiles(); break;
	case IDM_OPENFOLDER: PickFolder(); break;
	case IDM_SAVE: Save(*d); break;
	case IDM_SAVEAS:
		if (!d->binary) {
			SaveAs(*d);
			MeasureTabs(true);
			UpdateTitle();
			InvalidateBars();
		}
		break;
	case IDM_SAVEALL:
		for (auto &x : g_docs)
			if (x->dirty && !Save(*x)) break;
		break;
	case IDM_CLOSE: CloseTab(g_active); break;
	case IDM_REOPEN:
		if (!g_closed.empty()) {
			const std::wstring p = g_closed.back();
			g_closed.pop_back();
			OpenPath(p);
		}
		break;
	case IDM_EXIT: PostMessageW(g_main, WM_CLOSE, 0, 0); break;
	case IDM_UNDO: EditMsg(WM_UNDO, SCI_UNDO); break;
	case IDM_REDO: EditMsg(WM_UNDO, SCI_REDO); break;
	case IDM_CUT: EditMsg(WM_CUT, SCI_CUT); break;
	case IDM_COPY: EditMsg(WM_COPY, SCI_COPYALLOWLINE); break;
	case IDM_PASTE: EditMsg(WM_PASTE, SCI_PASTE); break;
	case IDM_SELECTALL: EditMsg(EM_SETSEL, SCI_SELECTALL); break;
	case IDM_FIND: ShowFind(false); break;
	case IDM_REPLACE: ShowFind(true); break;
	case IDM_FINDNEXT: FindStep(true); break;
	case IDM_FINDPREV: FindStep(false); break;
	case IDM_FINDFILES: OpenPalette(Pal::Search); break;
	case IDM_COMMENT: ToggleComment(*d); break;
	case IDM_DUPLICATE: DuplicateLines(*d); break;
	case IDM_LINEUP: Sci(s, SCI_MOVESELECTEDLINESUP); break;
	case IDM_LINEDOWN: Sci(s, SCI_MOVESELECTEDLINESDOWN); break;
	case IDM_DELLINE: Sci(s, SCI_LINEDELETE); break;
	case IDM_NEXTMATCH: SelectNextMatch(*d); break;
	case IDM_UPPER: Sci(s, SCI_UPPERCASE); break;
	case IDM_LOWER: Sci(s, SCI_LOWERCASE); break;
	case IDM_TRIM: TrimTrailing(*d); break;
	case IDM_COMPLETE: OnCharAdded(*d, '_', g_cfg); break;
	case IDM_PALETTE: OpenPalette(Pal::Commands); break;
	case IDM_QUICKOPEN: OpenPalette(Pal::Files); break;
	case IDM_GOTO: OpenPalette(Pal::Goto); break;
	case IDM_BRACE: {
		const Sci_Position p = Sci(s, SCI_GETCURRENTPOS);
		for (const Sci_Position at : {p, static_cast<Sci_Position>(p - 1)}) {
			const Sci_Position m = at >= 0 ? Sci(s, SCI_BRACEMATCH, at) : -1;
			if (m >= 0) {
				Sci(s, SCI_GOTOPOS, m);
				break;
			}
		}
		break;
	}
	case IDM_NEXTTAB: Activate((g_active + 1) % static_cast<int>(g_docs.size())); break;
	case IDM_PREVTAB: Activate((g_active + static_cast<int>(g_docs.size()) - 1) % static_cast<int>(g_docs.size())); break;
	case IDM_SIDEBAR: g_sidebar = !g_sidebar; Layout(); break;
	case IDM_THEME: g_cfg.dark = !g_cfg.dark; ApplyUiTheme(); break;
	case IDM_WRAP:
	case IDM_WHITESPACE:
		(id == IDM_WRAP ? g_cfg.wrap : g_cfg.whitespace) ^= true;
		for (auto &x : g_docs) ApplyStyle(*x, g_cfg);
		break;
	case IDM_ZOOMIN: SetZoom(g_cfg.zoom + 1); break;
	case IDM_ZOOMOUT: SetZoom(g_cfg.zoom - 1); break;
	case IDM_ZOOMRESET: SetZoom(0); break;
	case IDM_FOLDALL: Sci(s, SCI_FOLDALL, SC_FOLDACTION_CONTRACT_EVERY_LEVEL); break;
	case IDM_UNFOLDALL: Sci(s, SCI_FOLDALL, SC_FOLDACTION_EXPAND); break;
	case IDM_LANGUAGE: OpenPalette(Pal::Languages); break;
	case IDM_ENCODING: OpenPalette(Pal::Encoding); break;
	case IDM_INDENT: OpenPalette(Pal::Indent); break;
	case IDM_EOL: {
		const int mode = Sci(s, SCI_GETEOLMODE) == SC_EOL_CRLF ? SC_EOL_LF : SC_EOL_CRLF;
		Sci(s, SCI_CONVERTEOLS, mode);
		Sci(s, SCI_SETEOLMODE, mode);
		InvalidateBars();
		break;
	}
	case IDM_FONT: PickFont(); break;
	case IDM_FONTDEFAULT:
		g_cfg.font = kDefaultFont;
		EnsureFont();
		for (auto &x : g_docs) ApplyStyle(*x, g_cfg);
		break;
	case IDM_SETTINGS: SaveSettings(); OpenPath(SettingsPath()); break;
	case IDM_LANGFILE: OpenLanguagesFile(); break;
	case IDM_RUN: RunFile(); break;
	case IDM_TERMINAL: OpenTerminal(); break;
	case IDM_ABOUT:
		Ask(L"Dead Penguin Code " DPC_VERSION L"\n\nEditor nativo e leve, com " + std::to_wstring(Languages().size()) +
				L" linguagens.\n\nUsa Scintilla e Lexilla, de Neil Hodgson.\nTemas: Dev-C++ Classic Plus e Catppuccin Mocha.\nFonte: JetBrains Mono (Nerd Font), licença OFL.", MB_ICONINFORMATION);
		break;
	}
}

// ------------------------------------------------------------------ explorador

void RenameOpen(const std::wstring &from, const std::wstring &to) {
	for (auto &d : g_docs) {
		if (_wcsicmp(d->path.c_str(), from.c_str()) == 0) d->path = to;
		else if (_wcsnicmp(d->path.c_str(), (from + L"\\").c_str(), from.size() + 1) == 0) d->path = to + d->path.substr(from.size());
		else continue;
		d->title = FileName(d->path);
	}
	MeasureTabs(false);
	UpdateTitle();
	InvalidateBars();
}

void TreeCommand(int id, HTREEITEM item) {
	TreeNode *n = NodeOf(item);
	const HTREEITEM dirItem = !item || n->dir ? item : TreeView_GetParent(g_tree, item);
	const std::wstring dir = dirItem ? NodeOf(dirItem)->path : g_folder;
	switch (id) {
	case IDM_T_NEWFILE:
	case IDM_T_NEWDIR: {
		const bool file = id == IDM_T_NEWFILE;
		std::wstring p = dir + (file ? L"\\novo.txt" : L"\\nova pasta");
		for (int k = 2; Exists(p); k++) p = dir + (file ? L"\\novo" + std::to_wstring(k) + L".txt" : L"\\nova pasta " + std::to_wstring(k));
		bool ok;
		if (file) {
			HANDLE h = CreateFileW(p.c_str(), GENERIC_WRITE, 0, nullptr, CREATE_NEW, 0, nullptr);
			ok = h != INVALID_HANDLE_VALUE;
			if (ok) CloseHandle(h);
		} else {
			ok = CreateDirectoryW(p.c_str(), nullptr);
		}
		if (!ok) {
			Ask(L"Não foi possível criar.\n\n" + LastErrorText(), MB_ICONERROR);
			break;
		}
		if (HTREEITEM created = ReloadDir(dirItem, p)) {
			TreeView_SelectItem(g_tree, created);
			SetFocus(g_tree);
			TreeView_EditLabel(g_tree, created);
		}
		break;
	}
	case IDM_T_RENAME:
		if (item) {
			SetFocus(g_tree);
			TreeView_EditLabel(g_tree, item);
		}
		break;
	case IDM_T_DELETE: {
		if (!item || Ask(L"Mover \"" + FileName(n->path) + L"\" para a Lixeira?", MB_YESNO | MB_ICONWARNING) != IDYES) break;
		const std::wstring from = n->path + L'\0';
		SHFILEOPSTRUCTW op{};
		op.hwnd = g_main;
		op.wFunc = FO_DELETE;
		op.pFrom = from.c_str();
		op.fFlags = FOF_ALLOWUNDO | FOF_NOCONFIRMATION | FOF_WANTNUKEWARNING;
		SHFileOperationW(&op);
		if (!Exists(n->path)) TreeView_DeleteItem(g_tree, item);
		break;
	}
	case IDM_T_REVEAL: ShellExecuteW(g_main, nullptr, L"explorer.exe", (L"/select,\"" + (n ? n->path : g_folder) + L"\"").c_str(), nullptr, SW_SHOW); break;
	case IDM_T_COPYPATH: {
		const std::string p = Narrow(n ? n->path : g_folder);
		if (Doc *d = Cur()) Sci(d->sci, SCI_COPYTEXT, p.size(), p.c_str());
		break;
	}
	case IDM_T_REFRESH: ReloadDir(dirItem); break;
	}
}

void TreeMenu(POINT pt) {
	HTREEITEM item = nullptr;
	if (pt.x == -1 && pt.y == -1) {
		item = TreeView_GetSelection(g_tree);
		GetCursorPos(&pt);
	} else {
		TVHITTESTINFO ht{};
		ht.pt = pt;
		ScreenToClient(g_tree, &ht.pt);
		item = TreeView_HitTest(g_tree, &ht);
	}
	if (g_folder.empty()) return;
	if (item) TreeView_SelectDropTarget(g_tree, item);
	HMENU m = CreatePopupMenu();
	AppendMenuW(m, MF_STRING, IDM_T_NEWFILE, L"Novo arquivo");
	AppendMenuW(m, MF_STRING, IDM_T_NEWDIR, L"Nova pasta");
	AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
	if (item) {
		AppendMenuW(m, MF_STRING, IDM_T_RENAME, L"Renomear");
		AppendMenuW(m, MF_STRING, IDM_T_DELETE, L"Excluir");
		AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
	}
	AppendMenuW(m, MF_STRING, IDM_T_COPYPATH, L"Copiar caminho");
	AppendMenuW(m, MF_STRING, IDM_T_REVEAL, L"Mostrar no Explorador de Arquivos");
	AppendMenuW(m, MF_STRING, IDM_T_REFRESH, L"Atualizar");
	const int id = TrackPopupMenu(m, TPM_RETURNCMD | TPM_RIGHTBUTTON, pt.x, pt.y, 0, g_main, nullptr);
	DestroyMenu(m);
	TreeView_SelectDropTarget(g_tree, nullptr);
	if (id) TreeCommand(id, item);
}

LRESULT TreeNotify(NMHDR *n) {
	switch (n->code) {
	case TVN_ITEMEXPANDINGW: {
		const auto *t = reinterpret_cast<NMTREEVIEWW *>(n);
		TreeNode *node = reinterpret_cast<TreeNode *>(t->itemNew.lParam);
		if (t->action == TVE_EXPAND && node && !node->loaded) {
			node->loaded = true;
			FillDir(t->itemNew.hItem, node->path);
			if (!TreeView_GetChild(g_tree, t->itemNew.hItem)) {
				TVITEMW i{};
				i.mask = TVIF_CHILDREN | TVIF_HANDLE;
				i.hItem = t->itemNew.hItem;
				TreeView_SetItem(g_tree, &i);
			}
		}
		return 0;
	}
	case TVN_DELETEITEMW: delete reinterpret_cast<TreeNode *>(reinterpret_cast<NMTREEVIEWW *>(n)->itemOld.lParam); return 0;
	case NM_CLICK: {
		TVHITTESTINFO ht{};
		GetCursorPos(&ht.pt);
		ScreenToClient(g_tree, &ht.pt);
		HTREEITEM item = TreeView_HitTest(g_tree, &ht);
		TreeNode *node = item && (ht.flags & (TVHT_ONITEM | TVHT_ONITEMRIGHT | TVHT_ONITEMINDENT)) ? NodeOf(item) : nullptr;
		if (!node) return 0;
		if (node->dir) {
			TreeView_Expand(g_tree, item, TVE_TOGGLE);
		} else {
			// Fora da notificação: abrir muda o foco, que a árvore ainda vai ajustar
			PostMessageW(g_main, WM_COMMAND, IDC_TREE, reinterpret_cast<LPARAM>(item));
		}
		return 0;
	}
	case NM_RETURN:
		if (HTREEITEM item = TreeView_GetSelection(g_tree)) {
			if (NodeOf(item)->dir) TreeView_Expand(g_tree, item, TVE_TOGGLE);
			else PostMessageW(g_main, WM_COMMAND, IDC_TREE, reinterpret_cast<LPARAM>(item));
		}
		return 1;
	case TVN_KEYDOWN: {
		const WORD k = reinterpret_cast<NMTVKEYDOWN *>(n)->wVKey;
		if (k == VK_F2) TreeCommand(IDM_T_RENAME, TreeView_GetSelection(g_tree));
		if (k == VK_DELETE) TreeCommand(IDM_T_DELETE, TreeView_GetSelection(g_tree));
		return 0;
	}
	case TVN_ENDLABELEDITW: {
		const TVITEMW &i = reinterpret_cast<NMTVDISPINFOW *>(n)->item;
		TreeNode *node = NodeOf(i.hItem);
		if (!i.pszText || !*i.pszText || !node) return FALSE;
		const std::wstring to = DirName(node->path) + L"\\" + i.pszText;
		if (wcspbrk(i.pszText, L"\\/:*?\"<>|") || !MoveFileExW(node->path.c_str(), to.c_str(), 0)) {
			Ask(L"Não foi possível renomear para \"" + std::wstring(i.pszText) + L"\".", MB_ICONERROR);
			return FALSE;
		}
		RenameOpen(node->path, to);
		node->path = to;
		return TRUE;
	}
	case NM_CUSTOMDRAW: {
		auto *cd = reinterpret_cast<NMTVCUSTOMDRAW *>(n);
		if (cd->nmcd.dwDrawStage == CDDS_PREPAINT) return CDRF_NOTIFYITEMDRAW;
		if (cd->nmcd.dwDrawStage == CDDS_ITEMPREPAINT) {
			const auto *node = reinterpret_cast<TreeNode *>(cd->nmcd.lItemlParam);
			cd->clrText = node && node->dir ? T().panelFg : T().dark ? T().muted : T().panelFg;
			if (cd->nmcd.uItemState & (CDIS_SELECTED | CDIS_HOT)) cd->clrText = T().panelFg;
		}
		return CDRF_DODEFAULT;
	}
	}
	return 0;
}

// ------------------------------------------------------------------ janela principal

void Layout() {
	RECT r;
	GetClientRect(g_main, &r);
	const int side = SideW(), top = TabH(), bottom = r.bottom - StatusH(), find = FindH();
	const int header = g_folder.empty() ? Dpi(150) : TabH();
	MoveWindow(g_tree, 0, header, std::max(0, side - 1), std::max(0, bottom - header), TRUE);
	ShowWindow(g_tree, g_sidebar && !g_folder.empty() ? SW_SHOW : SW_HIDE);
	if (find) MoveWindow(g_find, side, bottom - find, r.right - side, find, TRUE);
	if (Doc *d = Cur()) MoveWindow(d->sci, side, top, std::max(0L, r.right - side), std::max(0, bottom - find - top), TRUE);
	if (g_palMode != Pal::None) {
		const int w = std::min<int>(Dpi(640), r.right - Dpi(40)), edit = Dpi(40);
		const int rows = std::clamp<int>(static_cast<int>(g_palShown.size()), 1, 12);
		SetWindowPos(g_pal, HWND_TOP, (r.right - w) / 2, Dpi(6), w, edit + rows * Dpi(26) + Dpi(6), SWP_NOACTIVATE);
		MoveWindow(g_palEdit, Dpi(14), Dpi(13), w - Dpi(28), Dpi(18), TRUE);
		MoveWindow(g_palList, 2, edit, w - 4, rows * Dpi(26), TRUE);
		InvalidateRect(g_pal, nullptr, FALSE);
	}
	MeasureTabs(false);
	InvalidateRect(g_main, nullptr, FALSE);
}

void PaintMain(HDC dc, const RECT &r) {
	const Theme &t = T();
	const int side = SideW(), bottom = r.bottom - StatusH();
	Fill(dc, r, t.bg);

	// Abas
	Fill(dc, {side, 0, r.right, TabH()}, t.bar);
	for (size_t i = 0; i < g_tabRects.size() && i < g_docs.size(); i++) {
		const RECT &tr = g_tabRects[i];
		if (tr.right < side || tr.left > r.right) continue;
		const bool active = static_cast<int>(i) == g_active, hover = static_cast<int>(i) == g_hoverTab;
		Fill(dc, tr, active ? t.tabActive : hover ? t.hover : t.bar);
		if (active) Fill(dc, {tr.left, 0, tr.right, Dpi(2)}, t.accent);
		Fill(dc, {tr.right - 1, tr.top, tr.right, tr.bottom}, t.border);
		Label(dc, g_docs[i]->title, {tr.left + Dpi(14), tr.top, tr.right - Dpi(28), tr.bottom}, active ? t.panelFg : t.muted);
		const RECT x{tr.right - Dpi(26), tr.top, tr.right - Dpi(6), tr.bottom};
		if (hover && g_hoverClose) {
			RECT b = x;
			InflateRect(&b, 0, -Dpi(8));
			Fill(dc, b, t.border);
		}
		if (g_docs[i]->dirty && !(hover && g_hoverClose)) Label(dc, L"●", x, t.accent, DT_CENTER);
		else if (active || hover) Label(dc, L"✕", x, t.muted, DT_CENTER);
	}

	// Explorador
	if (g_sidebar) {
		Fill(dc, {0, 0, side, bottom}, t.panel);
		Fill(dc, {side - 1, 0, side, bottom}, t.border);
		RECT h{Dpi(14), 0, side - Dpi(8), TabH()};
		if (!g_folder.empty()) {
			Label(dc, FileName(g_folder).empty() ? g_folder : FileName(g_folder), h, t.panelFg);
		} else {
			Label(dc, L"Explorador", h, t.muted);
			h.top = Dpi(44);
			h.bottom = Dpi(74);
			h.right = side - Dpi(14);
			Fill(dc, h, t.hover);
			Label(dc, L"Abrir pasta", h, t.panelFg, DT_CENTER);
		}
	}

	// Barra de status
	Fill(dc, {0, bottom, r.right, r.bottom}, t.bar);
	Fill(dc, {0, bottom, r.right, bottom + 1}, t.border);
	g_status.clear();
	const Doc *d = Cur();
	if (!d) return;
	HWND s = d->sci;
	const Sci_Position pos = Sci(s, SCI_GETCURRENTPOS), sel = Sci(s, SCI_GETSELECTIONEND) - Sci(s, SCI_GETSELECTIONSTART);
	std::wstring where = L"Ln " + std::to_wstring(Sci(s, SCI_LINEFROMPOSITION, pos) + 1) + L", Col " + std::to_wstring(Sci(s, SCI_GETCOLUMN, pos) + 1);
	const LRESULT cursors = Sci(s, SCI_GETSELECTIONS);
	if (cursors > 1) where += L" (" + std::to_wstring(cursors) + L" cursores)";
	else if (sel) where += L" (" + std::to_wstring(Sci(s, SCI_COUNTCHARACTERS, Sci(s, SCI_GETSELECTIONSTART), Sci(s, SCI_GETSELECTIONEND))) + L" selecionados)";
	const LRESULT eol = Sci(s, SCI_GETEOLMODE);
	const std::pair<std::wstring, int> right[] = {
		{t.dark ? L"Escuro" : L"Claro", IDM_THEME},
		{Languages()[d->lang].name, IDM_LANGUAGE},
		{eol == SC_EOL_CRLF ? L"CRLF" : eol == SC_EOL_LF ? L"LF" : L"CR", IDM_EOL},
		{EncName(d->enc), IDM_ENCODING},
		{(Sci(s, SCI_GETUSETABS) ? L"Tab: " : L"Espaços: ") + std::to_wstring(Sci(s, SCI_GETTABWIDTH)), IDM_INDENT},
		{where, IDM_GOTO},
	};
	int x = r.right - Dpi(8);
	for (const auto &[text, id] : right) {
		const int w = TextWidth(dc, text) + Dpi(18);
		const RECT b{x - w, bottom + 1, x, r.bottom};
		Label(dc, text, b, t.panelFg, DT_CENTER);
		g_status.push_back({b, id, L"", false});
		x -= w;
	}
	const std::wstring left = d->binary ? L"Arquivo binário: somente leitura" : d->path;
	Label(dc, left, {Dpi(12), bottom + 1, std::max<LONG>(x - Dpi(12), Dpi(12)), r.bottom}, t.muted, DT_PATH_ELLIPSIS);
}

int TabAt(POINT p, bool *close) {
	if (p.y >= TabH() || p.x < SideW()) return -1;
	for (size_t i = 0; i < g_tabRects.size(); i++) {
		if (!PtInRect(&g_tabRects[i], p)) continue;
		if (close) *close = p.x >= g_tabRects[i].right - Dpi(28);
		return static_cast<int>(i);
	}
	return -1;
}

bool OnSplitter(int x, int y) {
	RECT r;
	GetClientRect(g_main, &r);
	return g_sidebar && abs(x - SideW()) <= Dpi(4) && y < r.bottom - StatusH();
}

void OnNotify(NMHDR *n) {
	for (auto &p : g_docs) {
		if (p->sci != n->hwndFrom) continue;
		Doc &d = *p;
		const auto &sc = *reinterpret_cast<SCNotification *>(n);
		switch (n->code) {
		case SCN_STYLENEEDED: {
			const Sci_Position line = Sci(d.sci, SCI_LINEFROMPOSITION, Sci(d.sci, SCI_GETENDSTYLED));
			const Sci_Position start = Sci(d.sci, SCI_POSITIONFROMLINE, line);
			const Language &lang = Languages()[d.lang];
			if (lang.lexer == "generic") {
				const Sci_Position last = Sci(d.sci, SCI_LINEFROMPOSITION, sc.position);
				Sci_Position end = Sci(d.sci, SCI_POSITIONFROMLINE, last + 1);
				if (end < sc.position) end = Sci(d.sci, SCI_GETLENGTH);
				StyleGeneric(d.sci, lang, start, end);
			} else {
				Sci(d.sci, SCI_STARTSTYLING, start);
				Sci(d.sci, SCI_SETSTYLING, sc.position - start, 0);
			}
			break;
		}
		case SCN_CHARADDED: OnCharAdded(d, sc.ch, g_cfg); break;
		case SCN_UPDATEUI:
			if (sc.updated & (SC_UPDATE_CONTENT | SC_UPDATE_SELECTION)) {
				OnUpdateUI(d);
				RECT r;
				GetClientRect(g_main, &r);
				r.top = r.bottom - StatusH();
				InvalidateRect(g_main, &r, FALSE);
			}
			break;
		case SCN_SAVEPOINTLEFT:
		case SCN_SAVEPOINTREACHED:
			d.dirty = n->code == SCN_SAVEPOINTLEFT;
			UpdateTitle();
			InvalidateBars();
			break;
		case SCN_MARGINCLICK: OnMarginClick(d, sc); break;
		case SCN_ZOOM: {
			const int z = static_cast<int>(Sci(d.sci, SCI_GETZOOM));
			if (z != g_cfg.zoom && p.get() == Cur()) SetZoom(z);
			break;
		}
		case SCN_MODIFIED:
			g_matchesStale = true;
			if (p.get() == Cur() && FindH()) SetTimer(g_main, kTimerMatches, 200, nullptr);
			break;
		}
		return;
	}
}

void OnDrop(HDROP drop) {
	const UINT n = DragQueryFileW(drop, 0xFFFFFFFF, nullptr, 0);
	for (UINT i = 0; i < n; i++) {
		std::wstring p(DragQueryFileW(drop, i, nullptr, 0), L'\0');
		DragQueryFileW(drop, i, p.data(), static_cast<UINT>(p.size()) + 1);
		OpenPath(p);
	}
	DragFinish(drop);
}

LRESULT CALLBACK MainProc(HWND h, UINT msg, WPARAM w, LPARAM l) {
	switch (msg) {
	case WM_ERASEBKGND: return 1;
	case WM_PAINT: Buffered(h, PaintMain); return 0;
	case WM_SIZE:
		if (w != SIZE_MINIMIZED && g_tree) Layout();
		return 0;
	case WM_GETMINMAXINFO: reinterpret_cast<MINMAXINFO *>(l)->ptMinTrackSize = {480, 320}; return 0;
	case WM_DPICHANGED: {
		const RECT &r = *reinterpret_cast<RECT *>(l);
		SetWindowPos(h, nullptr, r.left, r.top, r.right - r.left, r.bottom - r.top, SWP_NOZORDER | SWP_NOACTIVATE);
		MakeFonts();
		for (auto &d : g_docs) ApplyStyle(*d, g_cfg);
		Layout();
		return 0;
	}
	case 0x0091: PaintMenuBar(*reinterpret_cast<UahMenu *>(l)); return TRUE;       // WM_UAHDRAWMENU
	case 0x0092: PaintMenuItem(*reinterpret_cast<UahDrawItem *>(l)); return TRUE;  // WM_UAHDRAWMENUITEM
	case WM_NCPAINT:
	case WM_NCACTIVATE: {
		const LRESULT r = DefWindowProcW(h, msg, w, l);
		PaintMenuLine();
		return r;
	}
	case WM_INITMENUPOPUP:
		CheckMenuItem(GetMenu(h), IDM_WRAP, g_cfg.wrap ? MF_CHECKED : MF_UNCHECKED);
		CheckMenuItem(GetMenu(h), IDM_WHITESPACE, g_cfg.whitespace ? MF_CHECKED : MF_UNCHECKED);
		CheckMenuItem(GetMenu(h), IDM_SIDEBAR, g_sidebar ? MF_CHECKED : MF_UNCHECKED);
		return 0;
	case WM_ACTIVATE:
		if (LOWORD(w) != WA_INACTIVE && !HIWORD(w)) {
			if (Doc *d = Cur(); d && g_palMode == Pal::None) SetFocus(d->sci);
			PostMessageW(h, WM_APP + 2, 0, 0);
		}
		return 0;
	case WM_APP + 2: CheckDisk(); return 0;
	case WM_SETFOCUS:
		if (Doc *d = Cur()) SetFocus(d->sci);
		return 0;
	case WM_COMMAND:
		if (LOWORD(w) == IDC_TREE && HIWORD(w) == 0) {
			if (const TreeNode *n = NodeOf(reinterpret_cast<HTREEITEM>(l))) {
				const std::wstring p = n->path;
				OpenPath(p);
			}
		} else if (LOWORD(w) == IDC_PALEDIT) {
			// A paleta perdeu o foco para outra parte do programa
			if (g_palMode != Pal::None && GetFocus() != g_palEdit && GetFocus() != g_palList) ClosePalette();
		} else if (HIWORD(w) <= 1) {
			if (g_palMode != Pal::None) ClosePalette();
			RunCommand(LOWORD(w));
		}
		return 0;
	case WM_NOTIFY: {
		NMHDR *n = reinterpret_cast<NMHDR *>(l);
		if (n->hwndFrom == g_tree) return TreeNotify(n);
		OnNotify(n);
		return 0;
	}
	case WM_CONTEXTMENU: {
		const HWND from = reinterpret_cast<HWND>(w);
		POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		if (from == g_tree) {
			TreeMenu(p);
		} else if (Cur() && from == Cur()->sci) {
			if (p.x == -1) GetCursorPos(&p);
			HMENU m = CreatePopupMenu();
			for (const int id : std::initializer_list<int>{IDM_CUT, IDM_COPY, IDM_PASTE, IDM_SELECTALL, 0, IDM_COMMENT, IDM_NEXTMATCH, IDM_FIND, 0, IDM_RUN}) {
				if (!id) AppendMenuW(m, MF_SEPARATOR, 0, nullptr);
				for (const Cmd &c : kCmds)
					if (id && c.id == id) AppendMenuW(m, MF_STRING, id, (std::wstring(c.label) + L"\t" + c.key).c_str());
			}
			TrackPopupMenu(m, TPM_RIGHTBUTTON, p.x, p.y, 0, h, nullptr);
			DestroyMenu(m);
		}
		return 0;
	}
	case WM_LBUTTONDOWN: {
		const POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		if (OnSplitter(p.x, p.y)) {
			g_dragSplit = true;
			SetCapture(h);
			return 0;
		}
		bool close = false;
		const int tab = TabAt(p, &close);
		if (tab >= 0) {
			close ? CloseTab(tab) : Activate(tab);
			return 0;
		}
		if (g_sidebar && g_folder.empty() && p.x < SideW() && p.y > Dpi(44) && p.y < Dpi(74)) {
			PickFolder();
			return 0;
		}
		for (const Button &b : g_status) {
			if (PtInRect(&b.rc, p)) {
				RunCommand(b.id);
				return 0;
			}
		}
		return 0;
	}
	case WM_LBUTTONDBLCLK:
		if (GET_Y_LPARAM(l) < TabH() && GET_X_LPARAM(l) > SideW() && TabAt({GET_X_LPARAM(l), GET_Y_LPARAM(l)}, nullptr) < 0) NewDoc();
		return 0;
	case WM_MBUTTONUP: CloseTab(TabAt({GET_X_LPARAM(l), GET_Y_LPARAM(l)}, nullptr)); return 0;
	case WM_LBUTTONUP:
		if (g_dragSplit) {
			g_dragSplit = false;
			ReleaseCapture();
		}
		return 0;
	case WM_MOUSEMOVE: {
		const POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		if (g_dragSplit) {
			RECT r;
			GetClientRect(h, &r);
			g_sideWidth = std::clamp<int>(MulDiv(p.x, 96, GetDpiForWindow(h)), 120, std::max<int>(121, MulDiv(r.right, 96, GetDpiForWindow(h)) - 200));
			Layout();
			return 0;
		}
		bool close = false;
		const int tab = TabAt(p, &close);
		if (tab != g_hoverTab || close != g_hoverClose) {
			g_hoverTab = tab;
			g_hoverClose = close;
			InvalidateBars();
			TRACKMOUSEEVENT tm{sizeof(tm), TME_LEAVE, h, 0};
			TrackMouseEvent(&tm);
		}
		return 0;
	}
	case WM_MOUSELEAVE:
		g_hoverTab = -1;
		g_hoverClose = false;
		InvalidateBars();
		return 0;
	case WM_MOUSEWHEEL: {
		POINT p{GET_X_LPARAM(l), GET_Y_LPARAM(l)};
		ScreenToClient(h, &p);
		if (p.y < TabH()) {
			g_tabScroll -= GET_WHEEL_DELTA_WPARAM(w);
			MeasureTabs(false);
			InvalidateBars();
		}
		return 0;
	}
	case WM_SETCURSOR:
		if (LOWORD(l) == HTCLIENT && reinterpret_cast<HWND>(w) == h) {
			POINT p;
			GetCursorPos(&p);
			ScreenToClient(h, &p);
			SetCursor(LoadCursorW(nullptr, OnSplitter(p.x, p.y) ? IDC_SIZEWE : IDC_ARROW));
			return TRUE;
		}
		break;
	case WM_DROPFILES: OnDrop(reinterpret_cast<HDROP>(w)); return 0;
	case WM_TIMER:
		KillTimer(h, w);
		if (w == kTimerMatches && FindH()) RefreshMatches();
		if (w == kTimerSearch && g_palMode == Pal::Search) {
			g_palAll.clear();
			StartSearch(WindowText(g_palEdit));
			FilterPalette();
		}
		return 0;
	case WM_RESULTS: {
		std::unique_ptr<Results> r(reinterpret_cast<Results *>(l));
		if (r->gen == g_gen && g_palMode == (r->files ? Pal::Files : Pal::Search)) {
			g_palBusy = false;
			g_palAll = std::move(r->items);
			FilterPalette();
		}
		return 0;
	}
	case WM_COPYDATA: {
		// Outra instância repassou arquivos para esta janela
		const auto *c = reinterpret_cast<COPYDATASTRUCT *>(l);
		std::wstring all(static_cast<const wchar_t *>(c->lpData), c->cbData / sizeof(wchar_t));
		if (IsIconic(h)) ShowWindow(h, SW_RESTORE);
		SetForegroundWindow(h);
		ReplyMessage(TRUE);
		for (size_t i = 0; i < all.size();) {
			size_t j = all.find(L'\n', i);
			if (j == std::wstring::npos) j = all.size();
			if (j > i) OpenPath(all.substr(i, j - i));
			i = j + 1;
		}
		return TRUE;
	}
	case WM_CLOSE:
		for (size_t i = 0; i < g_docs.size(); i++) {
			if (!g_docs[i]->dirty) continue;
			Activate(static_cast<int>(i));
			if (!ConfirmClose(*g_docs[i])) return 0;
		}
		SaveSettings();
		DestroyWindow(h);
		return 0;
	case WM_QUERYENDSESSION:
		// Desligando com alterações: pede para o Windows esperar a decisão
		for (const auto &d : g_docs)
			if (d->dirty) {
				ShutdownBlockReasonCreate(h, L"Há arquivos não salvos");
				return FALSE;
			}
		return TRUE;
	case WM_ENDSESSION:
		if (w) SaveSettings();
		return 0;
	case WM_DESTROY: PostQuitMessage(0); return 0;
	}
	return DefWindowProcW(h, msg, w, l);
}

void Register(const wchar_t *name, WNDPROC proc, UINT style) {
	WNDCLASSEXW c{sizeof(c)};
	c.style = style;
	c.lpfnWndProc = proc;
	c.hInstance = g_inst;
	c.hCursor = LoadCursorW(nullptr, IDC_ARROW);
	c.hIcon = LoadIconW(g_inst, MAKEINTRESOURCEW(IDI_APP));
	c.hIconSm = static_cast<HICON>(LoadImageW(g_inst, MAKEINTRESOURCEW(IDI_APP), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), 0));
	c.lpszClassName = name;
	RegisterClassExW(&c);
}

}

int WINAPI wWinMain(HINSTANCE inst, HINSTANCE, PWSTR, int show) {
	g_inst = inst;
	SetDefaultDllDirectories(LOAD_LIBRARY_SEARCH_SYSTEM32);

	int argc = 0;
	PWSTR *argv = CommandLineToArgvW(GetCommandLineW(), &argc);
	std::vector<std::wstring> args;
	bool fresh = false;
	for (int i = 1; i < argc; i++) {
		if (wcscmp(argv[i], L"--nova-janela") == 0) fresh = true;
		else args.push_back(FullPath(argv[i]));
	}
	LocalFree(argv);

	if (HWND other = fresh ? nullptr : FindWindowW(kClass, nullptr)) {
		std::wstring all;
		for (const auto &a : args) all += a + L"\n";
		COPYDATASTRUCT c{1, static_cast<DWORD>(all.size() * sizeof(wchar_t)), all.data()};
		DWORD pid = 0;
		GetWindowThreadProcessId(other, &pid);
		AllowSetForegroundWindow(pid);
		DWORD_PTR reply = 0;
		if (SendMessageTimeoutW(other, WM_COPYDATA, 0, reinterpret_cast<LPARAM>(&c), SMTO_ABORTIFHUNG, 5000, &reply) && reply) return 0;
	}

	if (FAILED(OleInitialize(nullptr))) return 1;
	const INITCOMMONCONTROLSEX icc{sizeof(icc), ICC_TREEVIEW_CLASSES | ICC_STANDARD_CLASSES};
	InitCommonControlsEx(&icc);
	Scintilla_RegisterClasses(inst);

	InitDataDir();
	const Session session = LoadSettings();
	EnsureFont();
	std::string user;
	ReadWhole(g_dataDir + L"\\languages.conf", user);
	LoadLanguages(Resource(IDR_LANGUAGES), user);

	Register(kClass, MainProc, CS_DBLCLKS);
	Register(L"DpcFind", FindProc, 0);
	Register(L"DpcPalette", PaletteProc, 0);

	// Se o monitor da última sessão sumiu, deixa o Windows escolher o lugar
	const RECT saved{session.x, session.y, session.x + session.w, session.y + session.h};
	const bool placed = session.x != CW_USEDEFAULT && MonitorFromRect(&saved, MONITOR_DEFAULTTONULL);
	g_main = CreateWindowExW(WS_EX_ACCEPTFILES, kClass, kApp, WS_OVERLAPPEDWINDOW | WS_CLIPCHILDREN, placed ? session.x : CW_USEDEFAULT,
							 placed ? session.y : 0, session.w, session.h, nullptr, BuildMenu(), inst, nullptr);
	if (!g_main) return 1;

	const auto child = [&](const wchar_t *cls, HWND parent, int id, DWORD style) {
		return CreateWindowExW(0, cls, L"", WS_CHILD | WS_CLIPSIBLINGS | style, 0, 0, 0, 0, parent, reinterpret_cast<HMENU>(static_cast<INT_PTR>(id)), inst, nullptr);
	};
	g_find = child(L"DpcFind", g_main, 0, WS_CLIPCHILDREN);
	g_findEdit = child(L"EDIT", g_find, IDC_FIND, WS_VISIBLE | ES_AUTOHSCROLL);
	g_replEdit = child(L"EDIT", g_find, IDC_REPLACE, ES_AUTOHSCROLL);
	SendMessageW(g_findEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Localizar"));
	SendMessageW(g_replEdit, EM_SETCUEBANNER, TRUE, reinterpret_cast<LPARAM>(L"Substituir por"));
	g_pal = child(L"DpcPalette", g_main, 0, WS_CLIPCHILDREN);
	g_palEdit = child(L"EDIT", g_pal, IDC_PALEDIT, WS_VISIBLE | ES_AUTOHSCROLL);
	g_palList = child(L"LISTBOX", g_pal, IDC_PALLIST, WS_VISIBLE | WS_VSCROLL | LBS_OWNERDRAWFIXED | LBS_NODATA | LBS_NOTIFY | LBS_NOINTEGRALHEIGHT);
	for (HWND e : {g_findEdit, g_replEdit, g_palEdit}) SetWindowSubclass(e, EditProc, 1, 0);
	g_tree = child(WC_TREEVIEWW, g_main, IDC_TREE, TVS_HASBUTTONS | TVS_SHOWSELALWAYS | TVS_EDITLABELS | TVS_FULLROWSELECT | TVS_TRACKSELECT | TVS_NOHSCROLL);
	TreeView_SetExtendedStyle(g_tree, TVS_EX_DOUBLEBUFFER, TVS_EX_DOUBLEBUFFER);

	MakeFonts();
	const bool sidebar = g_sidebar;
	if (!IsDir(g_folder)) g_folder.clear();
	if (!g_folder.empty()) OpenFolder(std::wstring(g_folder));
	g_sidebar = sidebar;
	for (const auto &[path, pos] : session.files) {
		if (!Exists(path)) continue;
		if (OpenPath(path) && Cur()) {
			Sci(Cur()->sci, SCI_GOTOPOS, pos);
		}
	}
	if (session.active < static_cast<int>(g_docs.size())) Activate(session.active);
	for (const auto &a : args) {
		// Caminho que ainda não existe: abre vazio, já com o nome (como "vim novo.c")
		if (Exists(a)) {
			OpenPath(a);
		} else {
			NewDoc();
			Doc *d = Cur();
			d->path = a;
			d->title = FileName(a);
			d->lang = DetectLanguage(a, "");
			ApplyLanguage(*d, g_cfg);
		}
	}
	if (g_docs.empty()) NewDoc();
	ApplyUiTheme();
	Layout();
	MeasureTabs(true);
	UpdateTitle();
	ShowWindow(g_main, session.maximized && show == SW_SHOWDEFAULT ? SW_SHOWMAXIMIZED : show);
	UpdateWindow(g_main);
	SetFocus(Cur()->sci);

	HACCEL accel = BuildAccel();
	MSG m;
	while (GetMessageW(&m, nullptr, 0, 0) > 0) {
		// Esc fecha a busca mesmo com o foco no código
		if (m.message == WM_KEYDOWN && m.wParam == VK_ESCAPE && Cur() && m.hwnd == Cur()->sci && FindH() && !Sci(m.hwnd, SCI_AUTOCACTIVE)) {
			HideFind();
			continue;
		}
		if (TranslateAcceleratorW(g_main, accel, &m)) continue;
		TranslateMessage(&m);
		DispatchMessageW(&m);
	}
	OleUninitialize();
	return static_cast<int>(m.wParam);
}
