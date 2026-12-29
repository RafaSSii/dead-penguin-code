#pragma once
#include "common.h"
#include "languages.h"
#include "theme.h"

enum class Enc { Utf8, Utf8Bom, Utf16LE, Utf16BE, Ansi };
const wchar_t *EncName(Enc e);

// Embutida no executável (third_party/jetbrains-mono)
inline constexpr char kDefaultFont[] = "JetBrainsMono Nerd Font Medium";

struct EditorConfig {
	std::string font = kDefaultFont;
	int fontSize = 14;
	int zoom = 0;
	bool dark = true;
	bool wrap = false;
	bool whitespace = false;
	bool autoClose = true;
	bool autoComplete = true;
};

struct Doc {
	HWND sci = nullptr;
	std::wstring path;   // vazio enquanto não foi salvo
	std::wstring title;
	int lang = 0;
	Enc enc = Enc::Utf8;
	FILETIME mtime{};
	bool dirty = false;
	bool binary = false;
	// parênteses e aspas inseridos sozinhos: digitar o fechamento passa por cima
	int autoClosed = 0;
	Sci_Position autoLine = -1;
	Sci_Position caretLine = -1;
};

bool FileTime(const std::wstring &path, FILETIME &ft);

HWND CreateEditor(HWND parent);
void ApplyStyle(Doc &d, const EditorConfig &cfg);     // tema, fonte e linguagem
void ApplyLanguage(Doc &d, const EditorConfig &cfg);  // troca o lexer e reaplica o estilo
bool LoadDoc(Doc &d, const std::wstring &path, const EditorConfig &cfg);
bool SaveDoc(Doc &d);
std::string GetText(HWND sci);
std::string GetSelection(HWND sci);

void OnCharAdded(Doc &d, int ch, const EditorConfig &cfg);
void OnUpdateUI(Doc &d);
void OnMarginClick(Doc &d, const SCNotification &n);

void ToggleComment(Doc &d);
void SelectNextMatch(Doc &d);
void DuplicateLines(Doc &d);
void TrimTrailing(Doc &d);
