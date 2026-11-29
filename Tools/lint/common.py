# Tools/lint の共通部分: エンジンの場所、LLVM の道具（clang-format・clang-tidy）の場所、
# エンジンの C++ ソースの一覧、BOM と改行を保ったファイルの読み書き。
import os
import shutil
import subprocess

ENGINE_ROOT = os.path.abspath(os.path.join(os.path.dirname(os.path.abspath(__file__)), "..", ".."))
VSWHERE = os.path.join(os.environ.get("ProgramFiles(x86)", r"C:\Program Files (x86)"), "Microsoft Visual Studio", "Installer", "vswhere.exe")


def find_llvm_tool(name):
    """clang-format / clang-tidy を探す。PATH → Visual Studio の「C++ Clang tools」の順"""
    found = shutil.which(name)
    if found:
        return found
    if os.path.exists(VSWHERE):
        out = subprocess.run([VSWHERE, "-products", "*", "-property", "installationPath"], capture_output=True, text=True).stdout
        for install in out.splitlines():    # パスに空白（Program Files）を含むので、行で分ける
            candidate = os.path.join(install, "VC", "Tools", "Llvm", "x64", "bin", name + ".exe")
            if os.path.exists(candidate):
                return candidate
    raise SystemExit(f"{name} was not found. Add \"C++ Clang tools for Windows\" to Visual Studio, or put {name} on PATH.")


def engine_sources(include_untracked=True):
    """エンジンの C++ ソース（External・自動生成物・Sandbox の外）"""
    args = ["git", "-C", ENGINE_ROOT, "ls-files"] + (["-co", "--exclude-standard"] if include_untracked else []) + ["--", "Tsukino.*"]
    files = subprocess.run(args, capture_output=True, text=True).stdout.split()
    return [f for f in files if f.endswith((".hpp", ".cpp", ".h")) and "HeaderCheck" not in f and os.path.exists(os.path.join(ENGINE_ROOT, f))]


def read_text(path):
    """(中身を LF にした文字列, BOM があったか, CRLF だったか)"""
    raw = open(path, "rb").read()
    bom = raw.startswith(b"\xef\xbb\xbf")
    text = raw.decode("utf-8-sig")
    crlf = "\r\n" in text
    return text.replace("\r\n", "\n"), bom, crlf


def write_text(path, text, bom, crlf):
    """read_text で読んだときの BOM と改行に戻して書く"""
    if crlf:
        text = text.replace("\n", "\r\n")
    open(path, "wb").write((b"\xef\xbb\xbf" if bom else b"") + text.encode("utf-8"))


def clang_format(clang_format_exe, rel_path, text):
    """リポジトリの .clang-format で整形した結果を返す（ファイルは書き換えない）"""
    r = subprocess.run([clang_format_exe, f"--assume-filename={rel_path}"], input=text.encode("utf-8"), capture_output=True, cwd=ENGINE_ROOT)
    if r.returncode != 0:
        raise RuntimeError(f"clang-format failed on {rel_path}: {r.stderr.decode(errors='replace')[:200]}")
    return r.stdout.decode("utf-8")
