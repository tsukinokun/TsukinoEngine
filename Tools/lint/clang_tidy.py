# エンジンの .cpp を、ルートの .clang-tidy の設定で clang-tidy に通す。
#
#   python Tools/lint/clang_tidy.py                      全ソース（初回は CMake の構成に数分かかる）
#   python Tools/lint/clang_tidy.py Tsukino.Core/src/Window.cpp ...   指定したファイルだけ
#   python Tools/lint/clang_tidy.py --reconfigure        ファイルを足した・消したあとに構成し直す
#
# 警告が1件でもあれば終了コード 1。結果の一覧は .build/tidy/report.txt にも書く。
#
# 手で流すときにつまずく所を、ここで片付けている:
#   - clang-tidy は compile_commands.json が要る。premake の .sln からは作れないので、
#     CMake を Ninja で構成して作る（.build/tidy。ビルドはしない）
#   - CMake の PCH の指定（/Yu・/Fp・cmake_pch）は clang から読めないので外し、各モジュールの pch.h を強制インクルードする
#   - hlsl++ の SSE 版は clang の組み込みヘッダ（x86intrin.h）を要るが、Visual Studio の clang-tidy には入っていない。
#     -DHLSLPP_SCALAR でスカラー版として解析する（型の検査には十分）
#   - Git Bash から /EHsc のような引数を渡すとパスに変換される。ここでは subprocess で直接渡すので起きない
import concurrent.futures
import json
import os
import re
import subprocess
import sys

from common import ENGINE_ROOT, VSWHERE, find_llvm_tool

BUILD_DIR = os.path.join(ENGINE_ROOT, ".build", "tidy")
DB_DIR = os.path.join(BUILD_DIR, "db")


def vs_install_with(component):
    out = subprocess.run([VSWHERE, "-latest", "-products", "*", "-requires", component, "-property", "installationPath"], capture_output=True, text=True).stdout.strip()
    if not out:
        raise SystemExit(f"Visual Studio with {component} was not found.")
    return out.splitlines()[0]


def configure():
    """CMake を Ninja で構成して compile_commands.json を作る（Visual Studio の開発者環境の中で）"""
    vs = vs_install_with("Microsoft.VisualStudio.Component.VC.CMake.Project")
    vcvars = os.path.join(vs, "VC", "Auxiliary", "Build", "vcvars64.bat")
    cmake_dir = os.path.join(vs, "Common7", "IDE", "CommonExtensions", "Microsoft", "CMake", "CMake", "bin")
    ninja_dir = os.path.join(vs, "Common7", "IDE", "CommonExtensions", "Microsoft", "CMake", "Ninja")
    os.makedirs(BUILD_DIR, exist_ok=True)
    # 手順は .cmd に1行ずつ書いて流す。
    #   - 1行に && でつなぐと、cmd は行の中の %PATH% を読んだ時点で一度に展開するので、
    #     vcvars64.bat が足した PATH を後の set が消してしまう
    #   - vcvars64.bat は中で vswhere.exe を PATH から呼ぶ。無いとコンパイラの環境が整わない
    installer_dir = os.path.dirname(VSWHERE)
    script = os.path.join(BUILD_DIR, "configure.cmd")
    with open(script, "w", encoding="utf-8", newline="\r\n") as f:
        f.write("@echo off\n")
        f.write(f'set "PATH={installer_dir};%PATH%"\n')
        f.write(f'call "{vcvars}" >nul || exit /b 1\n')
        f.write(f'set "PATH={cmake_dir};{ninja_dir};%PATH%"\n')
        f.write(f'cmake -S "{ENGINE_ROOT}" -B "{os.path.join(BUILD_DIR, "cmake")}" -G Ninja -DCMAKE_BUILD_TYPE=Debug -DCMAKE_EXPORT_COMPILE_COMMANDS=ON\n')
    print("Configuring CMake (Ninja) for clang-tidy...")
    log = open(os.path.join(BUILD_DIR, "configure.log"), "w", encoding="utf-8", errors="replace")
    r = subprocess.run(f'cmd /d /c "{script}"', stdout=log, stderr=subprocess.STDOUT)
    if r.returncode != 0:
        raise SystemExit(f"CMake configure failed. See {os.path.join(BUILD_DIR, 'configure.log')}")


def filtered_database():
    """エンジンのソースだけを残し、PCH の指定を clang が読める形に直した compile_commands.json を作る"""
    db = json.load(open(os.path.join(BUILD_DIR, "cmake", "compile_commands.json"), encoding="utf-8"))
    out = []
    root = ENGINE_ROOT.replace("\\", "/").rstrip("/") + "/"
    for entry in db:
        f = entry["file"].replace("\\", "/")
        # エンジン自体がゲームの External/ の下に置かれることがあるので、エンジンのルートからの相対で見る
        if not f.lower().startswith(root.lower()):
            continue
        rel = f[len(root):]
        m = re.match(r"(Tsukino\.[A-Za-z]+)/", rel)
        if not m or "HeaderCheck" in rel or "Sandbox" in rel:
            continue
        cmd = re.sub(r"\s/(Yu|Fp|Yc)\S*", "", entry["command"])
        cmd = re.sub(r"\s/FI\S*cmake_pch\S*", "", cmd)
        pch = os.path.join(ENGINE_ROOT, m.group(1), "pch.h")
        if os.path.exists(pch):
            cmd += f' /FI"{pch}"'
        out.append(dict(entry, command=cmd))
    os.makedirs(DB_DIR, exist_ok=True)
    json.dump(out, open(os.path.join(DB_DIR, "compile_commands.json"), "w", encoding="utf-8"), indent=1)
    return [e["file"] for e in out]


def run_one(clang_tidy, path):
    r = subprocess.run([clang_tidy, "-p", DB_DIR, "--quiet", "--extra-arg=-DHLSLPP_SCALAR", "--extra-arg=-Wno-unknown-pragmas",
                        "--extra-arg=-Wno-unused-command-line-argument", path], capture_output=True, cwd=ENGINE_ROOT)
    return r.stdout.decode("utf-8", errors="replace") + r.stderr.decode("utf-8", errors="replace")


def main():
    args = sys.argv[1:]
    if "--reconfigure" in args or not os.path.exists(os.path.join(BUILD_DIR, "cmake", "compile_commands.json")):
        configure()
    files = filtered_database()
    wanted = [a.replace("\\", "/") for a in args if not a.startswith("--")]
    if wanted:
        files = [f for f in files if any(f.replace("\\", "/").endswith(w) for w in wanted)]
    clang_tidy = find_llvm_tool("clang-tidy")
    print(f"Running clang-tidy on {len(files)} files...")

    findings = set()
    with concurrent.futures.ThreadPoolExecutor(max_workers=os.cpu_count() or 4) as pool:
        for output in pool.map(lambda f: run_one(clang_tidy, f), files):
            for line in output.splitlines():
                if re.search(r": (warning|error): ", line):
                    findings.add(re.sub(r"^.*?TsukinoEngine[\\/]", "", line))

    report = sorted(findings)
    open(os.path.join(BUILD_DIR, "report.txt"), "w", encoding="utf-8").write("\n".join(report) + "\n")
    for line in report:
        print(line)
    print(f"{len(report)} findings")
    return 1 if report else 0


if __name__ == "__main__":
    sys.exit(main())
