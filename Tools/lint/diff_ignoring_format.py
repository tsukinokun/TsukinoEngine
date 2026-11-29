# 2つのコミットの間で、整形（clang-format）以外に中身が変わった所だけを表示する。
#
#   python Tools/lint/diff_ignoring_format.py <古いコミット> [<新しいコミット>] -- <ファイル>...
#   python Tools/lint/diff_ignoring_format.py 3d9e104 -- Tsukino.Renderer/src/Bgfx/ShadowPass.cpp
#
# 両方のコミットの中身を今の .clang-format に通してから比べる。整形のコミット（90a61db）を
# またぐと git diff -w でも改行位置の違いが残り、本当の変更が埋もれるため。
# 新しいコミットを省くと HEAD と比べる。--stat で変わった行数だけを出す。
import difflib
import subprocess
import sys

from common import ENGINE_ROOT, clang_format, find_llvm_tool


def show(rev, rel):
    r = subprocess.run(["git", "-C", ENGINE_ROOT, "show", f"{rev}:{rel}"], capture_output=True)
    return r.stdout.decode("utf-8-sig").replace("\r\n", "\n") if r.returncode == 0 else ""


def main():
    args = sys.argv[1:]
    stat = "--stat" in args
    args = [a for a in args if a != "--stat"]
    if "--" not in args:
        raise SystemExit(__doc__ or "usage: diff_ignoring_format.py <old> [<new>] -- <files>...")
    split = args.index("--")
    revs, files = args[:split], args[split + 1:]
    old_rev = revs[0]
    new_rev = revs[1] if len(revs) > 1 else "HEAD"
    exe = find_llvm_tool("clang-format")

    for rel in files:
        old, new = show(old_rev, rel), show(new_rev, rel)
        if rel.endswith((".hpp", ".cpp", ".h")):
            old, new = (clang_format(exe, rel, t) if t else t for t in (old, new))
        diff = list(difflib.unified_diff(old.split("\n"), new.split("\n"), f"{old_rev}:{rel}", f"{new_rev}:{rel}", lineterm="", n=2))
        changed = sum(1 for line in diff if line[:1] in "+-" and not line.startswith(("+++", "---")))
        print(f"===== {rel}: {changed} changed lines")
        if not stat:
            sys.stdout.buffer.write(("\n".join(diff) + "\n").encode("utf-8"))


if __name__ == "__main__":
    main()
