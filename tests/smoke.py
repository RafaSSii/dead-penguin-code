"""Teste de fumaça: dirige o dpcode.exe de verdade por mensagens de janela e confere os arquivos salvos.

Uso: python tests/smoke.py [--fotos PASTA] [--parte NOME]     (compile antes com build.bat)
Sem --parte, roda todas, cada uma no próprio processo e na própria pasta.
Roda uma cópia em modo portátil numa pasta temporária; não toca nas suas configurações.
"""
import ctypes as C
import ctypes.wintypes as W
import pathlib
import re
import shutil
import subprocess
import sys
import tempfile
import time

ROOT = pathlib.Path(__file__).resolve().parent.parent
u, g, k = C.WinDLL("user32", use_last_error=True), C.WinDLL("gdi32"), C.WinDLL("kernel32")
u.SendMessageW.argtypes = [W.HWND, W.UINT, C.c_size_t, C.c_ssize_t]
u.SendMessageW.restype = C.c_ssize_t
u.PostMessageW.argtypes = [W.HWND, W.UINT, C.c_size_t, C.c_ssize_t]
u.GetDC.restype = u.GetWindowDC.restype = W.HDC
g.CreateCompatibleDC.argtypes, g.CreateCompatibleDC.restype = [W.HDC], W.HDC
g.CreateCompatibleBitmap.argtypes, g.CreateCompatibleBitmap.restype = [W.HDC, C.c_int, C.c_int], W.HBITMAP
g.SelectObject.argtypes = [W.HDC, W.HGDIOBJ]
g.GetDIBits.argtypes = [W.HDC, W.HBITMAP, W.UINT, W.UINT, C.c_void_p, C.c_void_p, W.UINT]
u.PrintWindow.argtypes = [W.HWND, W.HDC, W.UINT]
WM_COMMAND, WM_CHAR, WM_KEYDOWN, WM_CLOSE = 0x111, 0x102, 0x100, 0x10
IDS = {}


def load_ids():
    """Lê a numeração dos comandos direto do código, para não duplicá-la aqui."""
    src = (ROOT / "src/main.cpp").read_text(encoding="utf-8")
    n = 0
    for item in re.search(r"enum Id \{(.*?)\};", src, re.S)[1].split(","):
        item = item.strip()
        if item:
            name, _, val = item.partition("=")
            n = int(val) if val else n + 1
            IDS[name.strip()] = n


def children(hwnd):
    out = []

    @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
    def cb(h, _):
        name = C.create_unicode_buffer(64)
        u.GetClassNameW(W.HWND(h), name, 64)
        out.append((name.value, h, bool(u.IsWindowVisible(W.HWND(h)))))
        return True
    u.EnumChildWindows(W.HWND(hwnd), cb, 0)
    return out


class App:
    def __init__(self, exe, *args):
        # SW_SHOWNOACTIVATE: não rouba o teclado de quem está usando o computador
        si = subprocess.STARTUPINFO(dwFlags=subprocess.STARTF_USESHOWWINDOW, wShowWindow=4)
        self.proc = subprocess.Popen([str(exe), "--nova-janela", *map(str, args)], startupinfo=si)
        self.main = None
        end = time.time() + 15
        while not self.main and time.time() < end:
            @C.WINFUNCTYPE(W.BOOL, W.HWND, W.LPARAM)
            def cb(h, _):
                pid = W.DWORD()
                u.GetWindowThreadProcessId(W.HWND(h), C.byref(pid))
                name = C.create_unicode_buffer(64)
                u.GetClassNameW(W.HWND(h), name, 64)
                if pid.value == self.proc.pid and name.value == "DeadPenguinCode" and u.IsWindowVisible(W.HWND(h)):
                    self.main = h
                return True
            u.EnumWindows(cb, 0)
            time.sleep(0.02)
        assert self.main, "a janela não abriu"
        self.cmd("IDC_PALEDIT")  # ida e volta: garante que já responde

    @property
    def sci(self):
        return next(h for c, h, v in children(self.main) if c == "Scintilla" and v)

    def cmd(self, name):
        u.SendMessageW(self.main, WM_COMMAND, IDS[name], 0)

    def msg(self, m, w=0, l=0):
        return u.SendMessageW(self.sci, m, w, l)

    def type(self, text):
        s = self.sci
        for ch in text:
            if ch in "\n\t\b":
                u.SendMessageW(s, WM_KEYDOWN, {"\n": 13, "\t": 9, "\b": 8}[ch], 0)
            else:
                u.SendMessageW(s, WM_CHAR, ord(ch), 0)

    def edit(self, name):
        return next(h for c, h, _ in children(self.main) if c == "Edit" and u.GetDlgCtrlID(W.HWND(h)) == IDS[name])

    def set_edit(self, name, text):
        b = C.create_unicode_buffer(text)
        u.SendMessageW(self.edit(name), 0xC, 0, C.addressof(b))

    def key(self, name, vk):
        u.SendMessageW(self.edit(name), WM_KEYDOWN, vk, 0)

    def pick(self, cmd, text, wait):
        """Abre a paleta, digita e confirma. Ela fecha ao perder o foco; se outra janela o tomar, tenta de novo."""
        for _ in range(8):
            self.cmd(cmd)
            if text:
                self.set_edit("IDC_PALEDIT", text)
            time.sleep(wait)
            if any(n == "DpcPalette" and v for n, _, v in children(self.main)):
                return self.key("IDC_PALEDIT", 13)
        raise AssertionError("a paleta não ficou aberta")

    def title(self):
        b = C.create_unicode_buffer(512)
        u.GetWindowTextW(W.HWND(self.main), b, 512)
        return b.value

    def photo(self, path):
        from PIL import Image
        time.sleep(0.3)  # espera a janela terminar de se redesenhar
        r = W.RECT()
        u.GetWindowRect(W.HWND(self.main), C.byref(r))
        w, h = r.right - r.left, r.bottom - r.top
        screen = u.GetDC(None)
        dc = g.CreateCompatibleDC(screen)
        bmp = g.CreateCompatibleBitmap(screen, w, h)
        g.SelectObject(dc, bmp)
        u.PrintWindow(self.main, dc, 2)
        hdr = C.create_string_buffer(40)
        C.memmove(hdr, (C.c_int32 * 4)(40, w, -h, 1 | 32 << 16), 16)
        buf = C.create_string_buffer(w * h * 4)
        g.GetDIBits(dc, bmp, 0, h, buf, hdr, 0)
        Image.frombuffer("RGB", (w, h), buf, "raw", "BGRX", 0, 1).save(path)

    def close(self):
        u.PostMessageW(self.main, WM_CLOSE, 0, 0)
        self.proc.wait(10)
        assert self.proc.returncode == 0, f"saiu com {self.proc.returncode}"


def main():
    parts = ["edicao", "sessao", "inicio", "linguagens"] + (["fotos"] if "--fotos" in sys.argv else [])
    if "--parte" not in sys.argv:
        # A paleta fecha ao perder o foco, e janelas simultâneas o disputam: as partes que a usam vão em sequência
        start = lambda p: subprocess.Popen([sys.executable, "-X", "utf8", __file__, *sys.argv[1:], "--parte", p], stdout=subprocess.PIPE, stderr=subprocess.STDOUT)
        together, bad = {p: start(p) for p in ("edicao", "linguagens")}, []
        ready = {p: run.communicate()[0] for p, run in together.items()}
        for p in parts:
            run = together.get(p) or start(p)
            out = ready.get(p) or run.communicate()[0]
            print(f"== {p}\n" + out.decode("utf-8", "replace"))
            if run.returncode:
                bad.append(p)
        print("Falhou: " + ", ".join(bad) if bad else "Todas as partes passaram.")
        return bool(bad)
    part = sys.argv[sys.argv.index("--parte") + 1]
    assert part in parts, part
    load_ids()
    photos = pathlib.Path(sys.argv[sys.argv.index("--fotos") + 1]) if "--fotos" in sys.argv else None
    tmp = pathlib.Path(tempfile.mkdtemp(prefix="dpc-"))
    exe = shutil.copy(ROOT / "build/dpcode.exe", tmp)
    (tmp / "settings.ini").write_text("tema=escuro\njanela=60 60 1180 760\n", encoding="utf-8")
    failures, app = [], None

    def check(name, got, want):
        ok = got == want
        print(("ok    " if ok else "FALHA ") + name)
        if not ok:
            print("   esperado:", repr(want), "\n   obtido:  ", repr(got))
            failures.append(name)

    def fresh(name, text=b""):
        p = tmp / "proj" / name
        p.parent.mkdir(exist_ok=True)
        p.write_bytes(text)
        return p

    def saved(p):
        app.cmd("IDM_SAVE")
        return p.read_bytes()

    try:
        if part == "edicao":
            c = fresh("a.c")
            app = App(exe, c)
            app.type("int main() {\nreturn 0;")  # "{" + Enter recua e desce o "}" inserido
            check("recuo e fechamento automático", saved(c).replace(b"\r\n", b"\n"), b"int main() {\n    return 0;\n}")
            app.msg(2013)  # SCI_SELECTALL
            app.cmd("IDM_COMMENT")
            check("comentar", saved(c).replace(b"\r\n", b"\n"), b"// int main() {\n//     return 0;\n// }")
            app.cmd("IDM_COMMENT")
            check("descomentar", saved(c).replace(b"\r\n", b"\n"), b"int main() {\n    return 0;\n}")

            d = fresh("d.c", b"void f() {\n    x();")
            app.close()
            app = App(exe, d)
            app.msg(2318)  # SCI_DOCUMENTEND
            app.type("\n}")
            check("fechamento alinha com a abertura", saved(d), b"void f() {\n    x();\n}")

            p = fresh("b.py", b"x = 1\nx = x + 1\n")
            app.close()
            app = App(exe, p)
            app.cmd("IDM_REPLACE")
            app.set_edit("IDC_FIND", "x")
            app.set_edit("IDC_REPLACE", "total")
            for _ in range(3):
                app.key("IDC_REPLACE", 13)
            check("substituir um a um, mantendo LF", saved(p), b"total = 1\ntotal = total + 1\n")
            app.set_edit("IDC_FIND", "total")
            app.cmd("IDM_NEXTMATCH")
            app.key("IDC_FIND", 27)
            app.msg(2025, 0)  # SCI_GOTOPOS
            for _ in range(4):
                app.cmd("IDM_NEXTMATCH")
            app.type("y")
            check("vários cursores", saved(p), b"y = 1\ny = y + 1\n")
            app.msg(2318)  # SCI_DOCUMENTEND
            app.type("if y:\nz")
            check("recuo depois de dois-pontos", saved(p), b"y = 1\ny = y + 1\nif y:\n    z")

            latin = fresh("latin.txt", "ação\r\n".encode("cp1252"))
            utf16 = fresh("u16.txt", "\ufeffação\r\n".encode("utf-16-le"))
            bom = fresh("bom.txt", b"\xef\xbb\xbfoi\n")
            binary = fresh("bin.dat", b"\x00\x01\x02abc")
            app.close()
            for f, want in ((latin, "!ação\r\n".encode("cp1252")), (utf16, "\ufeff!ação\r\n".encode("utf-16-le")), (bom, b"\xef\xbb\xbf!oi\n")):
                app = App(exe, f)
                app.msg(2316)  # SCI_DOCUMENTSTART
                app.type("!")
                check("codificação preservada: " + f.name, saved(f), want)
                app.close()

            app = App(exe, binary)
            app.type("x")
            check("binário fica intacto", binary.read_bytes(), b"\x00\x01\x02abc")
            app.close()

        if part == "sessao":
            # Sessão restaurada, pasta aberta e tema
            p, c = fresh("b.py", b"y = 1\n"), fresh("a.c", b"int main() {\n    return 0;\n}")
            fresh("latin.txt", b"oi")
            (tmp / "proj/sub").mkdir()
            fresh("sub/x.txt")
            (tmp / "settings.ini").write_text(f"tema=escuro\njanela=60 60 1180 760\npasta={tmp / 'proj'}\narquivo=0|{p}\narquivo=0|{c}\nativo=1\n", encoding="utf-8")
            app = App(exe)
            check("sessão restaurada", app.title(), "a.c - proj - Dead Penguin Code")
            app.cmd("IDM_NEXTTAB")
            check("troca de aba", app.title(), "b.py - proj - Dead Penguin Code")
            app.pick("IDM_QUICKOPEN", "latin", 0.5)
            check("ir para arquivo", app.title(), "latin.txt - proj - Dead Penguin Code")
            app.pick("IDM_FINDFILES", "RETURN 0", 1.0)
            check("localizar na pasta", (app.title(), app.msg(2166, app.msg(2008))), ("a.c - proj - Dead Penguin Code", 1))
            app.cmd("IDM_THEME")
            app.close()
            ini = (tmp / "settings.ini").read_text(encoding="utf-8")
            check("tema salvo", "tema=claro" in ini, True)
            check("fonte padrão", "fonte=JetBrainsMono Nerd Font Medium\ntamanho_fonte=14\n" in ini, True)
            for version, old, want, name in (("", "Consolas", "JetBrainsMono Nerd Font Medium 14", "Consolas da versão 1.0 vira o novo padrão"),
                                             ("versao=2\n", "Consolas", "Consolas 12", "Consolas escolhida é mantida"),
                                             ("versao=2\n", "JetBrainsMono NFM", "JetBrainsMono Nerd Font Medium 14", "padrão da versão 1.2 vira o novo")):
                (tmp / "settings.ini").write_text(version + f"fonte={old}\ntamanho_fonte=12\n", encoding="utf-8")
                app = App(exe)
                app.close()
                got = " ".join(re.search(r"^fonte=(.*)\ntamanho_fonte=(.*)$", (tmp / "settings.ini").read_text(encoding="utf-8"), re.M).groups())
                check(name, got, want)

        if part == "inicio":
            repo = tmp / "proj"
            c = fresh("a.c", b"int x;\n")
            (repo / ".git").mkdir()
            (repo / ".git/HEAD").write_text("ref: refs/heads/pinguim\n", encoding="utf-8")
            (tmp / "settings.ini").write_text(f"janela=60 60 1180 760\npasta={repo}\n", encoding="utf-8")
            shown = lambda cls: any(n == cls and v for n, _, v in children(app.main))
            key = lambda ch: u.SendMessageW(next(h for n, h, _ in children(app.main) if n == "DpcDash"), WM_CHAR, ord(ch), 0)
            app = App(exe)
            check("abre na tela inicial", (shown("DpcDash"), shown("Scintilla"), app.title()), (True, False, "proj - Dead Penguin Code"))
            for name in ("IDM_SAVE", "IDM_FIND", "IDM_RUN", "IDM_COMMENT", "IDM_CLOSE"):
                app.cmd(name)
            check("comandos de edição não agem nela", (shown("DpcDash"), shown("DpcFind")), (True, False))
            check("sem barra de menu", u.GetMenu(W.HWND(app.main)), 0)
            menu = lambda: u.GetMenu(W.HWND(app.main)) != 0
            u.PostMessageW(app.main, 0x112, 0xF100, 0)  # Alt: WM_SYSCOMMAND, SC_KEYMENU
            time.sleep(0.3)
            during = menu()
            u.PostMessageW(app.main, 0x1F, 0, 0)  # WM_CANCELMODE
            time.sleep(0.3)
            check("Alt mostra o menu só durante o uso", (during, menu()), (True, False))
            for _ in range(2):  # a segunda vez falharia se a primeira destruísse os submenus
                u.PostMessageW(app.main, WM_COMMAND, IDS["IDM_MENU"], 0)
                time.sleep(0.3)
                popup = u.FindWindowW("#32768", None)
                u.PostMessageW(app.main, 0x1F, 0, 0)
                time.sleep(0.2)
                check("botão de menu abre", bool(popup), True)
            app.cmd("IDM_MENUBAR")
            check("barra de menu pode ser mostrada", u.GetMenu(W.HWND(app.main)) != 0, True)
            key("n")
            time.sleep(0.2)
            check("tecla n abre um arquivo novo", (shown("DpcDash"), shown("Scintilla")), (False, True))
            app.cmd("IDM_CLOSE")
            check("fechar a última aba volta a ela", shown("DpcDash"), True)
            app.pick("IDM_QUICKOPEN", "a.c", 0.5)
            check("abrir arquivo sai dela", (shown("DpcDash"), app.title()), (False, "a.c - proj - Dead Penguin Code"))
            app.cmd("IDM_CLOSE")
            key("r")
            time.sleep(0.2)
            app.key("IDC_PALEDIT", 13)
            check("recentes reabrem o arquivo", app.title(), "a.c - proj - Dead Penguin Code")
            app.close()
            text = (tmp / "settings.ini").read_text(encoding="utf-8")
            check("recentes e menu salvos", (f"recente={c}\n" in text, "barra_menu=1\n" in text), (True, True))

        if part == "linguagens":
            # Todos os lexers do catálogo abrem e realçam sem derrubar o programa
            conf = (ROOT / "src/languages.conf").read_text(encoding="utf-8")
            exts, names = [], re.findall(r"^\[(.+)\]$", conf, re.M)
            for block in re.split(r"^\[.+\]$", conf, flags=re.M)[1:]:
                m = re.search(r"^ext=(\S+)", block, re.M)
                if m:
                    exts.append(m[1])
            sample = ('#include <x>\n// c\n/* b\n b */\nfn main(a, b) { if (a == 1) return "s\\n" + \'c\' * 0x1F; }\n'
                      "# x\n-- y\n<a href=\"b\">t</a>\nclass A:\n    def f(self): pass\n%{ $v @w :z `q` \"\"\"\n").encode() * 20
            files = [fresh(f"t{i}.{e}", sample) for i, e in enumerate(exts)]
            for i in range(0, len(files), 60):
                app = App(exe, *files[i:i + 60])
                for _ in range(len(files[i:i + 60])):
                    app.cmd("IDM_NEXTTAB")
                    app.msg(4003, 0, -1)  # SCI_COLOURISE até o fim
                app.close()
            check(f"{len(files)} de {len(names)} linguagens realçadas sem erro", True, True)

        if part == "fotos":
            photos.mkdir(parents=True, exist_ok=True)
            demo = ROOT / "tests/exemplos"
            for theme in ("escuro", "claro"):
                listed = "".join(f"arquivo=0|{f}\n" for f in sorted(demo.iterdir()))
                (tmp / "settings.ini").write_text(f"tema={theme}\njanela=60 60 1180 760\npasta={demo}\n{listed}ativo=0\n", encoding="utf-8")
                app = App(exe)
                time.sleep(0.4)
                for f in sorted(demo.iterdir()):
                    app.photo(photos / f"{theme}-{f.name}.png")
                    app.cmd("IDM_NEXTTAB")
                app.cmd("IDM_PALETTE")
                app.photo(photos / f"{theme}-paleta.png")
                app.key("IDC_PALEDIT", 27)
                app.cmd("IDM_REPLACE")
                app.set_edit("IDC_FIND", "total")
                app.photo(photos / f"{theme}-busca.png")
                app.key("IDC_FIND", 27)
                app.cmd("IDM_QUICKOPEN")
                time.sleep(0.4)
                app.photo(photos / f"{theme}-arquivos.png")
                app.close()
                (tmp / "settings.ini").write_text(f"tema={theme}\njanela=60 60 1180 760\n", encoding="utf-8")
                app = App(exe)
                time.sleep(0.3)
                app.photo(photos / f"{theme}-inicio.png")
                app.close()
    finally:
        if app and app.proc.poll() is None:
            app.proc.kill()
            app.proc.wait()
        shutil.rmtree(tmp, ignore_errors=True)
    print("\n" + (f"{len(failures)} falha(s)" if failures else "Tudo certo."))
    return bool(failures)


if __name__ == "__main__":
    sys.exit(main())
