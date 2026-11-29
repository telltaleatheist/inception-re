"""The old names released copies still ask for, in a release folder (docs/RELEASING.md, Old names). Run it on the
folder holding every platform's files before tools/package/sums.py, so SHA256SUMS lists both names; --check after.

    python3 -I tools/package/old_names.py <folder>          make the copies
    python3 -I tools/package/old_names.py --check <folder>  after sums.py: every new name has its old name, both in
                                                            SHA256SUMS with their sums (exit 1 otherwise)

Every release up to 1.2.1 was CHI-Rebuild-chi-v<X.Y.Z>-<platform>, and those copies update from that exact name
(until 1.2.0 their kit read no catalog "files"; the catalog's file names go up only once a release carries them). From
the next release the files are Inception-v<X.Y.Z>-<platform> and Inception-Setup-v<X.Y.Z>.exe. Each gets a byte copy
under its old name, but the Mac's: a copy before 1.2.0 takes only an .app at its image's root, so build_package.py
makes the old-name image as its own flat one, and --check asks only that it is there and listed.
Drop a row of OLD when the download counts show its old name is no longer fetched.
"""
import hashlib
import pathlib
import re
import sys

# A new name's pattern (its version as the group) and its old name.
OLD = [
    (r"Inception-v(\d+\.\d+\.\d+)-win64\.zip", "CHI-Rebuild-chi-v{v}-win64.zip"),
    (r"Inception-Setup-v(\d+\.\d+\.\d+)\.exe", "CHI-Rebuild-chi-v{v}-Setup.exe"),
    (r"Inception-v(\d+\.\d+\.\d+)-x86_64\.AppImage", "CHI-Rebuild-chi-v{v}-x86_64.AppImage"),
    (r"Inception-v(\d+\.\d+\.\d+)-linux-x86_64\.tar\.gz", "CHI-Rebuild-chi-v{v}-linux-x86_64.tar.gz"),
    (r"Inception-v(\d+\.\d+\.\d+)-mac\.dmg", "CHI-Rebuild-chi-v{v}-mac.dmg"),
]
OWN_IMAGE = ".dmg"  # made by build_package.py, never copied here


def digest(p):
    h = hashlib.sha256()
    with p.open("rb") as f:
        for chunk in iter(lambda: f.read(1 << 20), b""):
            h.update(chunk)
    return h.hexdigest()


def pairs(folder):
    """(new file, its old name's path) for every file in `folder` with a new name."""
    out = []
    for f in sorted(p for p in folder.iterdir() if p.is_file()):
        for pattern, old in OLD:
            found = re.fullmatch(pattern, f.name)
            if found:
                out.append((f, folder / old.format(v=found.group(1))))
    return out


def make(folder):
    made = 0
    for new, old in pairs(folder):
        if new.name.endswith(OWN_IMAGE):
            if not old.is_file():
                sys.exit(f"{old.name} is missing: build_package.py makes it beside {new.name}")
            continue
        old.write_bytes(new.read_bytes())
        if digest(old) != digest(new):
            sys.exit(f"{old}: the copy does not match {new.name}")
        print(f"{old.name}: a copy of {new.name}")
        made += 1
    print(f"{folder}: {made} old-name copies")


def check(folder):
    sums = {}
    listed = folder / "SHA256SUMS"
    if listed.is_file():
        for line in listed.read_text(encoding="utf-8").splitlines():
            if "  " in line:
                h, n = line.split("  ", 1)
                sums[n] = h
    found = pairs(folder)
    bad = [] if found else ["no file with a new name (Inception-*)"]
    for new, old in found:
        if not old.is_file():
            bad.append(f"{old.name} is missing (the old name of {new.name})")
            continue
        if not new.name.endswith(OWN_IMAGE) and digest(old) != digest(new):
            bad.append(f"{old.name} differs from {new.name}")
        for f in (new, old):
            if sums.get(f.name) != digest(f):
                bad.append(f"SHA256SUMS does not list {f.name} with its sum")
    for b in bad:
        print(b)
    print(f"{folder}: old names " + ("ok" if not bad else f"{len(bad)} problems"))
    return not bad


def main():
    if len(sys.argv) == 3 and sys.argv[1] == "--check":
        sys.exit(0 if check(pathlib.Path(sys.argv[2])) else 1)
    if len(sys.argv) != 2 or sys.argv[1].startswith("-"):
        sys.exit(__doc__)
    make(pathlib.Path(sys.argv[1]))


if __name__ == "__main__":
    main()
