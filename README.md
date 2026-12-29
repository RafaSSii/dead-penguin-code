<p align="center"><img src="docs/icon.png" width="128" alt="Ícone: um pinguim fora de combate"></p>

# Dead Penguin Code

Editor de código nativo para Windows, feito para ser mais leve que o VS Code. É um único executável de 5,7 MB em C++ e Win32, sem Electron e sem instalação.

## Baixar

**[Baixar o dpcode.exe](https://github.com/RafaSSii/dead-penguin-code/releases/latest/download/dpcode.exe)** (Windows 10 ou 11, 64 bits). Não precisa instalar: é só abrir.

O programa não tem assinatura digital. Se o SmartScreen mostrar um alerta, clique em "Mais informações" e em "Executar assim mesmo". As versões e o SHA-256 estão em [Releases](https://github.com/RafaSSii/dead-penguin-code/releases).

| Catppuccin Mocha (escuro) | Dev-C++ Classic Plus (claro) |
|---|---|
| ![Tema escuro](docs/mocha.png) | ![Tema claro](docs/dev-cpp.png) |

| Tela inicial | Paleta de comandos |
|---|---|
| ![Tela inicial](docs/inicio.png) | ![Paleta](docs/paleta.png) |

## Quanto ele pesa

Mesmo arquivo C++ aberto, no mesmo computador (Windows 11), com o VS Code em perfil limpo e sem extensões:

| | Dead Penguin Code | VS Code |
|---|---:|---:|
| Memória RAM | 2,7 MB | 1.110 a 1.330 MB |
| Processos | 1 | 9 |
| Espaço em disco | 5,7 MB | 1.076 MB |
| Até a janela aparecer | 0,07 a 0,24 s | 0,29 a 0,53 s |

Os números variam de máquina para máquina. Para medir na sua: `powershell -ExecutionPolicy Bypass -File tests\medir.ps1`.

O VS Code faz coisas que este editor não faz: extensões, depurador, Git integrado e análise de código por servidores de linguagem (LSP).

## Recursos

- **239 linguagens** com realce de sintaxe, de Ada a Zig. Extensões desconhecidas recebem um realce genérico, e você pode [adicionar linguagens](#adicionar-uma-linguagem).
- **Visual inspirado no [LazyVim](https://www.lazyvim.org/)**: tela inicial com atalhos de uma tecla, abas e explorador com ícones, barra de status com o modo e o ramo do Git, e paleta flutuante. É só a aparência: a edição é a comum, sem os modos do Vim.
- **A fonte das imagens oficiais do LazyVim**, embutida: Fira Code a 12 pt com ligaduras, colunas de 9 px e linhas de 20 px, e Victor Mono nos itálicos. Para trocar: Exibir > Escolher fonte.
- Abas, explorador de arquivos, sessão restaurada e zoom.
- Vários cursores, dobra de código, sugestão de palavras, fechamento de pares e recuo automático.
- Localizar e substituir com expressões regulares, e busca em toda a pasta.
- Paleta de comandos e abertura rápida de arquivos.
- `F5` executa o arquivo, desde que o compilador ou interpretador da linguagem esteja instalado e no `PATH`.
- Mantém a codificação (UTF-8, UTF-16, ANSI) e o fim de linha originais.

## Atalhos principais

| Atalho | Ação |
|---|---|
| `Ctrl+Shift+P` | Paleta de comandos |
| `Ctrl+P` | Ir para arquivo |
| `Ctrl+R` | Arquivos recentes |
| `Alt` | Mostrar o menu (também no botão ≡, à direita das abas) |
| `Ctrl+Shift+F` | Localizar na pasta |
| `Ctrl+F` / `Ctrl+H` | Localizar / substituir |
| `Ctrl+D` | Selecionar a próxima ocorrência igual |
| `Ctrl+/` | Comentar ou descomentar |
| `Alt+↑` / `Alt+↓` | Mover a linha |
| `Ctrl+Shift+L` | Alternar tema claro/escuro |
| `Ctrl+Shift+M` | Escolher a linguagem |
| `F5` | Executar o arquivo |

## Compilar

Requer Windows 10 ou 11 e as [Build Tools do Visual Studio](https://visualstudio.microsoft.com/pt-br/downloads/) com o componente de C++.

```bat
build.bat
```

O programa sai em `build\dpcode.exe`. Para testar: `python -X utf8 tests\smoke.py`.

## Configuração

As preferências ficam em `%APPDATA%\Dead Penguin Code\settings.ini` (`Ctrl+,` abre o arquivo). Se houver um `settings.ini` ao lado do executável, ele é usado no lugar, o que torna o programa portátil.

### Adicionar uma linguagem

Em Arquivo > Adicionar ou alterar linguagens, descreva a linguagem e reabra o programa:

```ini
[MinhaLinguagem]
lexer=generic
ext=minha
line=//
block=/* */
kw=if else while function return
kw2=int string bool
run=meucompilador "{file}"
```

O catálogo embutido, com todas as chaves disponíveis, está em [`src/languages.conf`](src/languages.conf).

## Créditos

- [Scintilla e Lexilla](https://www.scintilla.org/), de Neil Hodgson: componente de edição e analisadores de sintaxe. As licenças estão em `third_party/`.
- [Catppuccin](https://github.com/catppuccin/catppuccin): paleta Mocha.
- [Fira Code](https://github.com/tonsky/FiraCode) e [Victor Mono](https://github.com/rubjo/victor-mono), nas versões da [Nerd Fonts](https://github.com/ryanoasis/nerd-fonts), sob a licença OFL. A família embutida, "Fira Code DPC", é uma versão modificada com as medidas do LazyVim, gerada por [`tools/fonte.py`](tools/fonte.py).
- [Embarcadero Dev-C++](https://github.com/Embarcadero/Dev-Cpp): cores do tema Classic Plus.

## Licença

[MIT](LICENSE). O Scintilla, o Lexilla e as fontes, em `third_party/`, mantêm as licenças próprias.
