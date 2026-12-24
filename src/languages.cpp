#include "languages.h"

#include <unordered_map>
#include <unordered_set>

#include "theme.h"

namespace {

std::vector<Language> g_langs;
std::unordered_map<std::string, int> g_byExt, g_byFile;

std::string_view Trim(std::string_view s) {
	while (!s.empty() && static_cast<unsigned char>(s.front()) <= ' ') s.remove_prefix(1);
	while (!s.empty() && static_cast<unsigned char>(s.back()) <= ' ') s.remove_suffix(1);
	return s;
}

std::vector<std::string> Split(std::string_view s) {
	std::vector<std::string> out;
	size_t i = 0;
	while (i < s.size()) {
		while (i < s.size() && s[i] == ' ') i++;
		size_t j = i;
		while (j < s.size() && s[j] != ' ') j++;
		if (j > i) out.emplace_back(s.substr(i, j - i));
		i = j;
	}
	return out;
}

int Find(std::wstring_view name) {
	for (size_t i = 0; i < g_langs.size(); i++)
		if (g_langs[i].name == name) return static_cast<int>(i);
	return -1;
}

void Parse(std::string_view text) {
	if (text.substr(0, 3) == "\xEF\xBB\xBF") text.remove_prefix(3);
	int cur = -1;
	while (!text.empty()) {
		const size_t nl = text.find('\n');
		std::string_view line = Trim(text.substr(0, nl));
		text.remove_prefix(nl == std::string_view::npos ? text.size() : nl + 1);
		if (line.empty() || line[0] == '#') continue;
		if (line.front() == '[' && line.back() == ']') {
			const std::wstring name = Widen(line.substr(1, line.size() - 2));
			cur = Find(name);
			if (cur < 0) {
				cur = static_cast<int>(g_langs.size());
				g_langs.emplace_back();
				g_langs.back().name = name;
			}
			continue;
		}
		const size_t eq = line.find('=');
		if (cur < 0 || eq == std::string_view::npos) continue;
		Language &l = g_langs[cur];
		const std::string key(Trim(line.substr(0, eq)));
		const std::string val(Trim(line.substr(eq + 1)));
		if (key == "like") {
			const int base = Find(Widen(val));
			if (base >= 0) {
				const std::wstring name = l.name;
				l = g_langs[base];
				l.name = name;
				l.exts.clear();
				l.files.clear();
			}
		} else if (key == "lexer") l.lexer = val;
		else if (key == "ext") l.exts = Split(val);
		else if (key == "files") l.files = Split(val);
		else if (key == "line") l.line = val;
		else if (key == "line2") l.line2 = val;
		else if (key == "block") {
			const auto p = Split(val);
			if (p.size() == 2) l.blockOpen = p[0], l.blockClose = p[1];
		} else if (key == "kw") l.kw[0] = val;
		else if (key.size() == 3 && key[0] == 'k' && key[1] == 'w' && key[2] >= '2' && key[2] <= '9') l.kw[key[2] - '1'] = val;
		else if (key == "run") l.run = Widen(val);
		else if (key == "quotes") l.quotes = val;
		else if (key == "vars") l.vars = val;
		else if (key == "atoms") l.atoms = val;
		else if (key == "squote") l.squoteString = val == "string";
		else if (key == "nocase") l.nocase = val == "1";
		else if (key == "colon") l.colon = val == "1";
		else if (key == "wrap") l.wrap = val == "1";
		else if (key == "indent") {
			l.useTabs = val == "tab";
			l.indent = l.useTabs ? 4 : std::clamp(atoi(val.c_str()), 1, 16);
		} else if (key == "prop") {
			const size_t e = val.find('=');
			if (e != std::string::npos) l.props.emplace_back(val.substr(0, e), val.substr(e + 1));
		}
	}
}

bool IsWord(unsigned char c) { return c == '_' || c >= 0x80 || isalnum(c); }

}

void LoadLanguages(std::string_view builtin, std::string_view user) {
	g_langs.clear();
	g_byExt.clear();
	g_byFile.clear();
	Parse(builtin);
	Parse(user);
	for (size_t i = 0; i < g_langs.size(); i++) {
		for (const auto &e : g_langs[i].exts) g_byExt[e] = static_cast<int>(i);
		for (const auto &f : g_langs[i].files) g_byFile[Narrow(Lower(Widen(f)))] = static_cast<int>(i);
	}
}

const std::vector<Language> &Languages() { return g_langs; }

int LanguageByName(std::wstring_view name) { return std::max(0, Find(name)); }

int DetectLanguage(const std::wstring &path, std::string_view head) {
	const std::string file = Narrow(Lower(FileName(path)));
	if (const auto it = g_byFile.find(file); it != g_byFile.end()) return it->second;

	const size_t dot = file.find_last_of('.');
	const std::string ext = dot == std::string::npos ? std::string() : file.substr(dot + 1);
	const auto has = [&](const char *s) { return head.find(s) != std::string_view::npos; };
	// Extensões disputadas por mais de uma linguagem
	if (ext == "m" && !has("#import") && !has("@interface") && !has("@implementation") && !has("#include"))
		return LanguageByName(L"MATLAB");
	if (ext == "pl" && (has(":-") && !has("use strict") && !has("#!"))) return LanguageByName(L"Prolog");
	if (ext == "ts" && has("<TS")) return LanguageByName(L"XML");
	if (const auto it = g_byExt.find(ext); !ext.empty() && it != g_byExt.end()) return it->second;

	const std::string_view first = head.substr(0, head.find('\n'));
	if (first.substr(0, 2) == "#!") {
		static const struct { const char *exe; const wchar_t *lang; } bangs[] = {
			{"python", L"Python"}, {"node", L"JavaScript"}, {"deno", L"TypeScript"}, {"bun", L"TypeScript"},
			{"ruby", L"Ruby"}, {"perl", L"Perl"}, {"php", L"PHP"}, {"lua", L"Lua"}, {"fish", L"Fish"},
			{"pwsh", L"PowerShell"}, {"awk", L"Awk"}, {"tclsh", L"Tcl"}, {"Rscript", L"R"}, {"sh", L"Shell"},
		};
		for (const auto &b : bangs)
			if (first.find(b.exe) != std::string_view::npos) return LanguageByName(b.lang);
	}
	if (first.substr(0, 5) == "<?xml") return LanguageByName(L"XML");
	if (first.substr(0, 5) == "<?php") return LanguageByName(L"PHP");
	if (first.substr(0, 9) == "<!DOCTYPE" || first.substr(0, 5) == "<html") return LanguageByName(L"HTML");
	// Extensão desconhecida ainda ganha realce razoável
	return ext.empty() || dot == 0 ? 0 : LanguageByName(L"Genérico");
}

void StyleGeneric(HWND sci, const Language &lang, Sci_Position start, Sci_Position end) {
	if (end <= start) return;
	std::string buf(static_cast<size_t>(end - start) + 1, '\0');
	Sci_TextRangeFull tr{{start, end}, buf.data()};
	Sci(sci, SCI_GETTEXTRANGEFULL, 0, reinterpret_cast<LPARAM>(&tr));
	buf.pop_back();

	static const Language *cached = nullptr;
	static std::unordered_map<std::string, Cls> words;
	if (cached != &lang) {
		cached = &lang;
		words.clear();
		static const Cls sets[] = {Cls::Keyword, Cls::Type, Cls::Constant, Cls::Function};
		for (int k = 3; k >= 0; k--)
			for (auto &w : Split(lang.kw[k])) words[lang.nocase ? Narrow(Lower(Widen(w))) : w] = sets[k];
	}

	const size_t n = buf.size();
	std::string styles(n, '\0');
	const auto put = [&](size_t a, size_t b, Cls c) {
		std::fill(styles.begin() + a, styles.begin() + b, static_cast<char>(c));
	};
	const auto at = [&](size_t i, const std::string &s) { return !s.empty() && buf.compare(i, s.size(), s) == 0; };

	// O estado de cada linha diz se ela termina dentro de um comentário de bloco.
	Sci_Position line = Sci(sci, SCI_LINEFROMPOSITION, start);
	bool block = line > 0 && Sci(sci, SCI_GETLINESTATE, line - 1) == 1;
	bool lineStart = true;
	size_t i = 0;
	while (i < n) {
		const unsigned char c = buf[i];
		if (c == '\n' || (c == '\r' && (i + 1 >= n || buf[i + 1] != '\n'))) {
			Sci(sci, SCI_SETLINESTATE, line++, block ? 1 : 0);
			lineStart = true;
			i++;
			continue;
		}
		if (block) {
			if (at(i, lang.blockClose)) {
				put(i, i + lang.blockClose.size(), Cls::Comment);
				i += lang.blockClose.size();
				block = false;
			} else {
				put(i, i + 1, Cls::Comment);
				i++;
			}
			continue;
		}
		if (c <= ' ') {
			i++;
			continue;
		}
		const bool firstOnLine = lineStart;
		lineStart = false;
		if (at(i, lang.blockOpen)) {
			put(i, i + lang.blockOpen.size(), Cls::Comment);
			i += lang.blockOpen.size();
			block = true;
			continue;
		}
		// Marcadores que também são operadores ou palavras só valem no início da linha.
		const auto comment = [&](const std::string &m) {
			if (!at(i, m)) return false;
			if (m == "*" || m == ".." || m == "\"" || m == "!") return firstOnLine;
			return !isalpha(static_cast<unsigned char>(m[0])) || firstOnLine;
		};
		size_t j = i;
		const auto toEol = [&] { while (j < n && buf[j] != '\n' && buf[j] != '\r') j++; };
		if (comment(lang.line) || comment(lang.line2)) {
			toEol();
			put(i, j, Cls::Comment);
		} else if (lang.quotes.find(static_cast<char>(c)) != std::string::npos) {
			j++;
			while (j < n && buf[j] != '\n' && buf[j] != '\r' && static_cast<unsigned char>(buf[j]) != c)
				j += buf[j] == '\\' && j + 1 < n && buf[j + 1] != '\n' && buf[j + 1] != '\r' ? 2 : 1;
			j = std::min(j, n);
			if (j < n && static_cast<unsigned char>(buf[j]) == c) j++;
			put(i, j, Cls::String);
		} else if (isdigit(c)) {
			while (j < n && (IsWord(buf[j]) || (buf[j] == '.' && j + 1 < n && isdigit(static_cast<unsigned char>(buf[j + 1]))))) j++;
			put(i, j, Cls::Number);
		} else if ((lang.vars.find(static_cast<char>(c)) != std::string::npos || lang.atoms.find(static_cast<char>(c)) != std::string::npos)
				   && i + 1 < n && (IsWord(buf[i + 1]) || buf[i + 1] == '{')) {
			j++;
			if (buf[j] == '{') {
				while (j < n && buf[j] != '}' && buf[j] != '\n' && buf[j] != '\r') j++;
				if (j < n && buf[j] == '}') j++;
			} else {
				while (j < n && IsWord(buf[j])) j++;
			}
			put(i, j, Cls::Constant);
		} else if (IsWord(c) || c == '@') {
			j++;
			while (j < n && (IsWord(buf[j]) || (buf[j] == '-' && j + 1 < n && isalpha(static_cast<unsigned char>(buf[j + 1]))))) j++;
			std::string w = buf.substr(i, j - i);
			if (lang.nocase) w = Narrow(Lower(Widen(w)));
			auto it = words.find(w);
			if (it == words.end() && w.find('-') != std::string::npos) {
				// "a-b" não é palavra conhecida: trata só o "a"
				j = i + w.find('-');
				it = words.find(w.substr(0, w.find('-')));
			}
			if (it != words.end()) put(i, j, it->second);
			else if (c == '@') put(i, j, Cls::Preproc);
			else if (j < n && buf[j] == '(') put(i, j, Cls::Function);
		} else {
			j++;
			put(i, j, Cls::Operator);
		}
		i = std::max(j, i + 1);
	}
	Sci(sci, SCI_SETLINESTATE, line, block ? 1 : 0);
	Sci(sci, SCI_STARTSTYLING, start);
	Sci(sci, SCI_SETSTYLINGEX, n, styles.data());

	// Dobra por recuo
	const Sci_Position total = Sci(sci, SCI_GETLINECOUNT);
	const auto blank = [&](Sci_Position l) {
		return Sci(sci, SCI_GETLINEINDENTPOSITION, l) >= Sci(sci, SCI_GETLINEENDPOSITION, l);
	};
	const auto indent = [&](Sci_Position l) {
		return static_cast<int>(std::min<LRESULT>(Sci(sci, SCI_GETLINEINDENTATION, l), 1000));
	};
	Sci_Position l0 = Sci(sci, SCI_LINEFROMPOSITION, start);
	const Sci_Position l1 = Sci(sci, SCI_LINEFROMPOSITION, end);
	while (l0 > 0 && (--l0, blank(l0))) {}
	int next = -1;
	Sci_Position after = l1 + 1;
	while (after < total && after < l1 + 200 && blank(after)) after++;
	if (after < total && !blank(after)) next = indent(after);
	for (Sci_Position l = std::min(l1, total - 1); l >= l0; l--) {
		int level;
		if (blank(l)) {
			level = (SC_FOLDLEVELBASE + std::max(next, 0)) | SC_FOLDLEVELWHITEFLAG;
		} else {
			const int in = indent(l);
			level = SC_FOLDLEVELBASE + in;
			if (next > in) level |= SC_FOLDLEVELHEADERFLAG;
			next = in;
		}
		if (Sci(sci, SCI_GETFOLDLEVEL, l) != level) Sci(sci, SCI_SETFOLDLEVEL, l, level);
	}
}
