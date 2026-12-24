#pragma once
#define NOMINMAX
#define WIN32_LEAN_AND_MEAN
#include <windows.h>
#include <windowsx.h>

#include <algorithm>
#include <cstdint>
#include <memory>
#include <string>
#include <string_view>
#include <type_traits>
#include <vector>

#include "Scintilla.h"

inline LRESULT Sci(HWND h, UINT msg, WPARAM w = 0, LPARAM l = 0) { return SendMessageW(h, msg, w, l); }
// Modelo para que o literal 0 não seja confundido com ponteiro nulo
template <typename T>
	requires std::is_same_v<T, const char> || std::is_same_v<T, char>
LRESULT Sci(HWND h, UINT msg, WPARAM w, T *s) {
	return SendMessageW(h, msg, w, reinterpret_cast<LPARAM>(s));
}

inline std::wstring Widen(std::string_view s, UINT cp = CP_UTF8) {
	if (s.empty()) return {};
	const int n = MultiByteToWideChar(cp, 0, s.data(), static_cast<int>(s.size()), nullptr, 0);
	std::wstring out(n, L'\0');
	MultiByteToWideChar(cp, 0, s.data(), static_cast<int>(s.size()), out.data(), n);
	return out;
}

inline std::string Narrow(std::wstring_view s, UINT cp = CP_UTF8, BOOL *lossy = nullptr) {
	if (s.empty()) return {};
	const DWORD flags = lossy ? WC_NO_BEST_FIT_CHARS : 0;
	const int n = WideCharToMultiByte(cp, flags, s.data(), static_cast<int>(s.size()), nullptr, 0, nullptr, lossy);
	std::string out(n, '\0');
	WideCharToMultiByte(cp, flags, s.data(), static_cast<int>(s.size()), out.data(), n, nullptr, nullptr);
	return out;
}

inline std::wstring Lower(std::wstring s) {
	if (!s.empty()) CharLowerBuffW(s.data(), static_cast<DWORD>(s.size()));
	return s;
}

inline std::wstring FileName(const std::wstring &p) {
	const size_t i = p.find_last_of(L"\\/");
	return i == std::wstring::npos ? p : p.substr(i + 1);
}

inline std::wstring DirName(const std::wstring &p) {
	const size_t i = p.find_last_of(L"\\/");
	return i == std::wstring::npos ? std::wstring() : p.substr(0, i);
}

// Lê e grava arquivos inteiros. WriteWhole escreve no próprio arquivo, preservando
// permissões, atributos e links.
bool ReadWhole(const std::wstring &path, std::string &out);
bool WriteWhole(const std::wstring &path, std::string_view data);
