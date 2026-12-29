#include "icons.h"

#include <unordered_map>

namespace {

struct Group { const wchar_t *names; Icon icon; };

// Nomes completos (Makefile) e extensões, em minúsculas
const Group kGroups[] = {
	{L"c h", {L"\uE61E", Hue::Blue}},
	{L"cpp cc cxx hpp hh hxx ino", {L"\uE61D", Hue::Blue}},
	{L"cs csx", {L"\U000F031B", Hue::Green}},
	{L"java jar", {L"\uE738", Hue::Peach}},
	{L"js mjs cjs", {L"\uE781", Hue::Yellow}},
	{L"ts mts cts", {L"\uE628", Hue::Blue}},
	{L"jsx tsx", {L"\uE7BA", Hue::Teal}},
	{L"go go.mod go.sum", {L"\uE627", Hue::Teal}},
	{L"kt kts", {L"\uE634", Hue::Mauve}},
	{L"swift", {L"\uE755", Hue::Peach}},
	{L"rs", {L"\uE7A8", Hue::Peach}},
	{L"zig", {L"\uE6A9", Hue::Peach}},
	{L"py pyw pyi ipynb", {L"\uE73C", Hue::Yellow}},
	{L"rb erb gemfile rakefile", {L"\uE791", Hue::Red}},
	{L"php", {L"\uE73D", Hue::Mauve}},
	{L"lua", {L"\uE620", Hue::Blue}},
	{L"sh bash zsh fish ksh", {L"\uE795", Hue::Green}},
	{L"ps1 psm1 psd1", {L"\U000F0A0A", Hue::Blue}},
	{L"bat cmd exe dll msi reg", {L"\uE70F", Hue::Blue}},
	{L"hs lhs", {L"\uE777", Hue::Mauve}},
	{L"ex exs", {L"\uE62D", Hue::Mauve}},
	{L"erl hrl", {L"\uE7B1", Hue::Red}},
	{L"clj cljs cljc edn", {L"\uE768", Hue::Green}},
	{L"ml mli", {L"\uE67A", Hue::Peach}},
	{L"fs fsi fsx", {L"\uE7A7", Hue::Blue}},
	{L"html htm xhtml", {L"\uE736", Hue::Peach}},
	{L"css", {L"\uE749", Hue::Blue}},
	{L"scss sass less", {L"\uE603", Hue::Mauve}},
	{L"json jsonc json5", {L"\uE60B", Hue::Yellow}},
	{L"yaml yml", {L"\uE6A8", Hue::Mauve}},
	{L"toml", {L"\uE6B2", Hue::Peach}},
	{L"ini cfg conf config properties editorconfig", {L"\uE615", Hue::Gray}},
	{L"xml xsl xsd svg plist", {L"\U000F05C0", Hue::Peach}},
	{L"md markdown", {L"\uF48A", Hue::Blue}},
	{L"sql db sqlite mdb", {L"\uF1C0", Hue::Teal}},
	{L"txt log rst license", {L"\uF15C", Hue::Gray}},
	{L"dockerfile docker-compose.yml compose.yml", {L"\uF308", Hue::Blue}},
	{L"gitignore gitattributes gitmodules diff patch", {L"\uE702", Hue::Peach}},
	{L"lock", {L"\uF023", Hue::Gray}},
	{L"env pem key crt", {L"\uF084", Hue::Yellow}},
	{L"png jpg jpeg gif bmp ico webp", {L"\uF1C5", Hue::Mauve}},
	{L"pdf", {L"\uF1C1", Hue::Red}},
	{L"zip 7z rar gz xz tar", {L"\uF1C6", Hue::Yellow}},
	{L"vim vimrc", {L"\uE62B", Hue::Green}},
	{L"r rmd", {L"\U000F07D4", Hue::Blue}},
	{L"jl", {L"\uE624", Hue::Mauve}},
	{L"dart", {L"\uE798", Hue::Teal}},
	{L"scala sc", {L"\uE737", Hue::Red}},
	{L"nix", {L"\uF313", Hue::Blue}},
	{L"makefile mk", {L"\uE673", Hue::Gray}},
	{L"cmake cmakelists.txt", {L"\uE794", Hue::Blue}},
	{L"tf tfvars hcl", {L"\uE69A", Hue::Mauve}},
	{L"vue", {L"\U000F0844", Hue::Green}},
	{L"svelte", {L"\uE697", Hue::Peach}},
	{L"graphql gql", {L"\uE662", Hue::Mauve}},
	{L"tex bib sty", {L"\uE69B", Hue::Green}},
	{L"csv tsv xls xlsx", {L"\uF0CE", Hue::Green}},
	{L"pl pm", {L"\uE769", Hue::Blue}},
	{L"asm s nasm", {L"\uE637", Hue::Red}},
	{L"nim", {L"\uE677", Hue::Yellow}},
};
const Icon kPlain{L"\U000F0214", Hue::Gray};

}

const Icon &FileIcon(const std::wstring &name) {
	static const auto index = [] {
		std::unordered_map<std::wstring_view, const Icon *> m;
		for (const Group &g : kGroups) {
			std::wstring_view v = g.names;
			while (!v.empty()) {
				const size_t sp = v.find(L' ');
				m.emplace(v.substr(0, sp), &g.icon);
				v.remove_prefix(sp == v.npos ? v.size() : sp + 1);
			}
		}
		return m;
	}();
	const std::wstring low = Lower(name);
	if (const auto it = index.find(low); it != index.end()) return *it->second;
	const size_t dot = low.rfind(L'.');
	if (dot != low.npos)
		if (const auto it = index.find(std::wstring_view(low).substr(dot + 1)); it != index.end()) return *it->second;
	return kPlain;
}
