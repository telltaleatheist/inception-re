"""The known-files table (re-setup-kit's parse_known_files; docs/plan-old-installs.md there): every file the Windows
releases that wrote no rebuild-files.sha256 shipped (chi-v0.1.0, 1.0.0 and 1.0.1), with every SHA-256 it had, one
line a pair in sha256sum's format. The Setup (and the program's start) clears such a release's orphaned Setup folder
by name and sum from it, never by name alone (an edited file stays).

    python3 -I tools/package/known_files.py OUT ZIP...     write the table from those releases' win64 zips
    python3 -I tools/package/known_files.py --check OUT ZIP...   the same, compared with OUT (exit 1 on a difference)

The zips are each release's CHI-Rebuild-chi-v<X.Y.Z>-win64.zip: the game's files at the zip's root (no top folder),
the Setup installing the same files.
"""
import hashlib
import sys
import zipfile
from pathlib import Path, PurePosixPath


def table(zips):
    """The table's text for `zips` (paths): a comment line per zip (its name and SHA-256), then the sorted, distinct
    "<sum>  <name>" lines."""
    pairs, heads = set(), []
    for z in zips:
        z = Path(z)
        heads.append(f"# {z.name} {hashlib.sha256(z.read_bytes()).hexdigest()}")
        with zipfile.ZipFile(z) as source:
            for i in source.infolist():
                if i.is_dir():
                    continue
                parts = PurePosixPath(i.filename).parts
                if not parts or i.filename.startswith("/") or any(p in ("", ".", "..") or ":" in p or "\\" in p for p in parts):
                    raise ValueError(f"{z.name}: an entry that isn't a plain relative name: {i.filename}")
                pairs.add((hashlib.sha256(source.read(i)).hexdigest(), "/".join(parts)))
    lines = ["# The files the Windows releases without a rebuild-files.sha256 shipped, each with every SHA-256 it had",
             "# (tools/package/known_files.py writes this; re-setup-kit's parse_known_files reads it)."] + heads
    lines += [f"{s}  {n}" for s, n in sorted(pairs, key=lambda p: (p[1], p[0]))]
    return "\n".join(lines) + "\n"


def main(argv):
    check = argv[:1] == ["--check"]
    args = argv[1:] if check else argv
    if len(args) < 2:
        print(__doc__, file=sys.stderr)
        return 2
    out, zips = Path(args[0]), args[1:]
    text = table(zips)
    if check:
        if out.read_text(encoding="utf-8") != text:
            print(f"{out}: differs from what the zips give", file=sys.stderr)
            return 1
        print(f"{out}: the same as the zips give")
        return 0
    out.write_text(text, encoding="utf-8", newline="\n")
    print(f"{out}: {text.count(chr(10)) - 2 - len(zips)} lines from {len(zips)} releases")
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
