# エンジンの C++ を .clang-format で整形する。
#
#   python Tools/lint/format.py            整形して書き換える
#   python Tools/lint/format.py --check    書き換えず、ずれているファイルを数えて表示する（ずれがあれば終了コード 1）
#   python Tools/lint/format.py <ファイル>...  指定したファイルだけ（--check とも組み合わせられる）
#
# clang-format を直接 -i で使わないのは、.clang-format の LineEnding: LF が作業ツリーの CRLF（core.autocrlf）を
# LF に書き換え、全行が変わったように見えるため。ここでは BOM と改行を元のまま保つ。
import sys

from common import ENGINE_ROOT, clang_format, engine_sources, find_llvm_tool, read_text, write_text
import os


def main():
    # 知らないオプション（--help など）を黙って読み飛ばすと、ファイルの指定が無いとみなして
    # エンジン全体を書き換えてしまう。分からないものが来たら何もせずに止める
    unknown = [a for a in sys.argv[1:] if a.startswith("-") and a != "--check"]
    if unknown:
        print("format.py: unknown option " + " ".join(unknown))
        print("usage: python Tools/lint/format.py [--check] [<file>...]")
        return 2
    check = "--check" in sys.argv[1:]
    exe = find_llvm_tool("clang-format")
    files = engine_sources()
    wanted = [a.replace("\\", "/") for a in sys.argv[1:] if not a.startswith("--")]
    if wanted:
        files = [f for f in files if any(f.endswith(w) for w in wanted)]
    differing = []
    for rel in files:
        path = os.path.join(ENGINE_ROOT, rel)
        text, bom, crlf = read_text(path)
        formatted = clang_format(exe, rel, text)
        if formatted == text:
            continue
        differing.append(rel)
        if not check:
            write_text(path, formatted, bom, crlf)
    verb = "need formatting" if check else "formatted"
    print(f"{len(differing)} / {len(files)} files {verb}")
    for rel in differing[:50]:
        print("  " + rel)
    return 1 if (check and differing) else 0


if __name__ == "__main__":
    sys.exit(main())
