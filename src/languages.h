#pragma once
#include "common.h"

struct Language {
	std::wstring name;
	std::string lexer = "generic";
	std::vector<std::string> exts, files;
	std::string line, line2, blockOpen, blockClose;
	std::string kw[9];
	std::string quotes = "\"'`";  // só para o realce genérico
	std::string vars, atoms;      // idem: prefixo de variável ($x) e de átomo (:x)
	std::vector<std::pair<std::string, std::string>> props;
	std::wstring run;
	int indent = 4;
	bool useTabs = false, colon = false, squoteString = false, nocase = false, wrap = false;
};

// Carrega o catálogo embutido e, por cima, o do usuário (se existir).
void LoadLanguages(std::string_view builtin, std::string_view user);
const std::vector<Language> &Languages();
int LanguageByName(std::wstring_view name);
// Descobre a linguagem pelo nome do arquivo e, na dúvida, pelo começo do conteúdo.
int DetectLanguage(const std::wstring &path, std::string_view head);

// Realce para linguagens sem lexer próprio. Estiliza [start, end) já alinhado a linhas.
void StyleGeneric(HWND sci, const Language &lang, Sci_Position start, Sci_Position end);
