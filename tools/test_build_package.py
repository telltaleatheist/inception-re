"""The packaging's own parts, without a build, SDL or the game's files:

    python3 -I -m unittest discover -s tools -p 'test_build_package.py' -v
"""
import json
import os
from pathlib import Path
import plistlib
import re
import shutil
import subprocess
import sys
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

sys.path.insert(0, str(Path(__file__).resolve().parent))
sys.path.insert(0, str(Path(__file__).resolve().parent / "package"))
import build_package  # noqa: E402
import sums  # noqa: E402

CHECK_PATHS = Path(__file__).resolve().parent / "package/check_paths.py"
ROOT = Path(__file__).resolve().parent.parent


def write(path, text="fixture"):
    path.parent.mkdir(parents=True, exist_ok=True)
    path.write_text(text)


class Names(unittest.TestCase):
    def test_a_release_tag_reports_its_number(self):
        self.assertEqual(build_package.program_version("chi-v1.2.3"), "1.2.3")
        self.assertEqual(build_package.program_version("chi-v1.2.3-test"), "chi-v1.2.3-test")
        self.assertEqual(build_package.program_version("nightly"), "nightly")

    def test_a_bad_label_is_refused_before_anything_is_built(self):
        with self.assertRaises(ValueError):
            build_package.package(Path("."), Path("b"), Path("s"), Path("d"), "../x")

    def test_release_names(self):
        for label, stem, setup, old in (("chi-v1.3.0", "Inception-v1.3.0", "Inception-Setup-v1.3.0", "CHI-Rebuild-chi-v1.3.0-mac.dmg"),
                                        ("1.3.0-test.436522e", "Inception-1.3.0-test.436522e",
                                         "Inception-Setup-1.3.0-test.436522e", "CHI-Rebuild-1.3.0-test.436522e-mac.dmg")):
            self.assertEqual((build_package.file_stem(label), build_package.setup_stem(label),
                              build_package.old_name(label, "mac.dmg")), (stem, setup, old))

    def test_the_program_asks_its_update_for_the_names_packaging_makes(self):
        # src/platform/sdl_setup.cpp's release_file, each kind's pattern with {version} as the release's X.Y.Z.
        source = (ROOT / "src/platform/sdl_setup.cpp").read_text(encoding="utf-8")
        body = source[source.index("std::string release_file(rekit::InstallKind kind)"):]
        body = body[:body.index("\n}\n")]
        asked = {p.replace("{version}", "1.3.0") for p in re.findall(r'return "([^"]+)";', body)}
        stem = build_package.file_stem("chi-v1.3.0")
        made = {build_package.setup_stem("chi-v1.3.0") + ".exe", f"{stem}-mac.dmg", f"{stem}-x86_64.AppImage",
                f"{stem}-win64.zip", f"{stem}-linux-x86_64.tar.gz"}
        self.assertEqual(asked - {""}, made)
        # No release file name anywhere else in the program's setup: the update asks release_file only.
        self.assertEqual(re.findall(r'"(?:Inception|CHI-Rebuild)-[^"]*"', source.replace(body, "")), [])
        self.assertIn("release_file(h.install)", source)

    def test_the_setup_is_named_by_setup_stem(self):
        with tempfile.TemporaryDirectory() as d:
            output = Path(d)
            setup = output / "Inception-Setup-v1.3.0.exe"
            with patch.object(build_package, "find_iscc", return_value="iscc"), \
                    patch.object(build_package, "run", side_effect=lambda *args: setup.write_bytes(b"setup")) as iscc:
                build_package.windows_installer(output, output / "stage", output, "chi-v1.3.0")
            self.assertIn("/DStem=Inception-Setup-v1.3.0", iscc.call_args[0])
            self.assertTrue(Path(str(setup) + ".sha256").is_file())
        iss = (ROOT / "tools/package/installer.iss").read_text(encoding="utf-8")
        self.assertIn("OutputBaseFilename={#Stem}\n", iss)
        self.assertIn('#define Stem "Inception-Setup-v" + AppVersion', iss)


class KnownFilesTests(unittest.TestCase):
    """The Setups before records' known-files table (tools/package/known_files.py, chi-v0.1.0 to 1.0.1)."""

    def test_every_sum_a_name_shipped_with_from_the_zips(self):
        import hashlib
        import known_files
        with tempfile.TemporaryDirectory() as d:
            d = Path(d)
            for version, program in (("1.0.0", b"one"), ("1.0.1", b"two")):
                with zipfile.ZipFile(d / f"CHI-Rebuild-chi-v{version}-win64.zip", "w") as z:
                    z.writestr("chi.exe", program)
                    z.writestr("data/a.txt", b"a")
                    z.writestr("data/", b"")
            zips = sorted(d.glob("*.zip"))
            out = d / "known-files.txt"
            self.assertEqual(known_files.main([str(out)] + [str(z) for z in zips]), 0)
            lines = [l for l in out.read_text(encoding="utf-8").splitlines() if not l.startswith("#")]
            sha = lambda b: hashlib.sha256(b).hexdigest()
            self.assertEqual(lines, sorted([f"{sha(b'one')}  chi.exe", f"{sha(b'two')}  chi.exe"], key=lambda l: (l[66:], l[:64]))
                             + [f"{sha(b'a')}  data/a.txt"])
            self.assertEqual(known_files.main(["--check", str(out)] + [str(z) for z in zips]), 0)
            out.write_text(out.read_text(encoding="utf-8") + "0" * 64 + "  extra\n", encoding="utf-8")
            self.assertEqual(known_files.main(["--check", str(out)] + [str(z) for z in zips]), 1)
            for bad in ("../x", "a/../x", "C:x"):
                with zipfile.ZipFile(d / "bad.zip", "w") as z:
                    z.writestr("chi.exe", b"x")
                    z.writestr(bad, b"x")
                with self.assertRaises(ValueError):
                    known_files.table([d / "bad.zip"])

    def test_the_committed_table_and_the_setup_carries_it(self):
        text = (ROOT / "tools/package/known-files.txt").read_text(encoding="utf-8")
        heads = re.findall(r"^# (CHI-Rebuild-chi-v[0-9.]+-win64\.zip) [0-9a-f]{64}$", text, re.M)
        self.assertEqual(heads, [f"CHI-Rebuild-chi-v{v}-win64.zip" for v in ("0.1.0", "1.0.0", "1.0.1")])
        pairs = [l for l in text.splitlines() if l and not l.startswith("#")]
        self.assertTrue(pairs and all(re.fullmatch(r"[0-9a-f]{64}  [A-Za-z0-9._/-]+", l) for l in pairs))
        self.assertEqual(len(pairs), len(set(pairs)))
        self.assertFalse([l for l in pairs if ".." in l[66:] or l[66:].startswith(("/", "install/"))])
        self.assertIn("chi.exe", {l[66:] for l in pairs})
        iss = (ROOT / "tools/package/installer.iss").read_text(encoding="utf-8")
        self.assertIn('Source: "known-files.txt"; DestDir: "{tmp}"; Flags: dontcopy', iss)
        found = re.findall(r'^#define ReleaseGuid "([0-9A-F-]+)"$', iss, re.M)
        self.assertEqual(len(found), 1)
        self.assertEqual(iss.count(found[0]), 1)  # the AppId once: the rest of the Setup by its defines


class MacImages(unittest.TestCase):
    """The disk images' folders: the new name's holds the game's folder, the old name's the app at its top."""

    def stage(self, folder):
        directory = Path(tempfile.mkdtemp())
        self.addCleanup(shutil.rmtree, directory)
        app = directory / "Inception Rebuild.app"
        write(app / "Contents/MacOS/chi", "chi")
        readme = directory / "README.txt"
        write(readme, "r")
        copy = lambda tool, source, target: shutil.copytree(source, target)  # ditto's copy, without ditto
        with patch.object(build_package, "run", side_effect=copy):
            staged = build_package.stage_dmg(directory / "dmg", app, readme, folder)
        return directory / "dmg", staged, sorted(p.name for p in (directory / "dmg").iterdir())

    def test_the_new_image_holds_the_games_folder(self):
        stage, staged, top = self.stage(build_package.APP_NAME)
        self.assertEqual(top, ["Applications", "Inception Rebuild", "Read me.txt"])
        self.assertEqual(staged, stage / "Inception Rebuild/Inception Rebuild.app")
        self.assertEqual([p.name for p in (stage / "Inception Rebuild").iterdir()], ["Inception Rebuild.app"])
        self.assertTrue((staged / "Contents/MacOS/chi").is_file())
        self.assertEqual(os.readlink(stage / "Applications"), "/Applications")

    def test_the_old_name_image_is_flat(self):
        stage, staged, top = self.stage(None)
        self.assertEqual(top, ["Applications", "Inception Rebuild.app", "Read me.txt"])
        self.assertEqual(staged, stage / "Inception Rebuild.app")


class OldNames(unittest.TestCase):
    """tools/package/old_names.py and sums.py on a folder of their own."""
    tools = Path(__file__).resolve().parent / "package"

    def tool(self, name, folder, *flags):
        return subprocess.run([sys.executable, "-I", str(self.tools / name), *flags, str(folder)], capture_output=True, text=True)

    def test_old_names_copies_every_file_but_the_image_and_checks_them_after_the_sums(self):
        new = ["Inception-v1.3.0-win64.zip", "Inception-Setup-v1.3.0.exe", "Inception-v1.3.0-x86_64.AppImage",
               "Inception-v1.3.0-linux-x86_64.tar.gz", "Inception-v1.3.0-mac.dmg"]
        old = ["CHI-Rebuild-chi-v1.3.0-win64.zip", "CHI-Rebuild-chi-v1.3.0-Setup.exe", "CHI-Rebuild-chi-v1.3.0-x86_64.AppImage",
               "CHI-Rebuild-chi-v1.3.0-linux-x86_64.tar.gz"]
        flat = "CHI-Rebuild-chi-v1.3.0-mac.dmg"
        with tempfile.TemporaryDirectory() as directory:
            folder = Path(directory)
            for n in new:
                (folder / n).write_bytes(n.encode())
            # The old-name image is build_package.py's own: without it, no copies are made.
            self.assertNotEqual(self.tool("old_names.py", folder).returncode, 0)
            (folder / flat).write_bytes(b"the flat image")
            made = self.tool("old_names.py", folder)
            self.assertEqual(made.returncode, 0, made.stdout + made.stderr)
            for n, o in zip(new, old):
                self.assertEqual((folder / o).read_bytes(), (folder / n).read_bytes())
            self.assertEqual((folder / flat).read_bytes(), b"the flat image")
            self.assertEqual(self.tool("old_names.py", folder, "--check").returncode, 1)  # no SHA256SUMS yet
            summed = self.tool("sums.py", folder)
            self.assertEqual(summed.returncode, 0, summed.stderr)
            self.assertEqual(len((folder / "SHA256SUMS").read_text().splitlines()), 10)
            checked = self.tool("old_names.py", folder, "--check")
            self.assertEqual(checked.returncode, 0, checked.stdout)
            # Broken: a copy that differs, then one that is gone.
            (folder / old[0]).write_bytes(b"other")
            self.assertIn("differs", self.tool("old_names.py", folder, "--check").stdout)
            (folder / old[0]).unlink()
            self.assertIn(f"{old[0]} is missing", self.tool("old_names.py", folder, "--check").stdout)


class Staging(unittest.TestCase):
    @staticmethod
    def fixture(_, root):
        for name in ["LICENSE", *build_package.OUR_DATA, "data/" + build_package.KIT_SETTINGS, "sdl/LICENSE.txt",
                     "extern/re-kit/LICENSE", "extern/re-kit/third_party/stb/LICENSE",
                     "extern/re-kit/third_party/miniz/LICENSE", "extern/re-kit/third_party/monocypher/LICENCE.md",
                     "extern/re-kit/assets/OFL.txt"]:
            write(root / name)
        # The kit's own tool writes the files record.
        (root / build_package.FILES_MANIFEST).parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(ROOT / build_package.FILES_MANIFEST, root / build_package.FILES_MANIFEST)
        prefix = root / "deps/prefix"
        for name in build_package.ARCHIVE_LICENCES:
            write(prefix / "share/licenses" / name, "fixture licence")
        write(root / "build/CMakeCache.txt", f"REKIT_LIBARCHIVE_LIB:FILEPATH={prefix / 'lib/libarchive.a'}\n"
                                              f"REKIT_NOTICE_FILES:INTERNAL={root / 'extern/re-kit/assets/OFL.txt'}\n")

    def test_the_stage_holds_our_data_the_read_me_and_every_licence(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            Staging.fixture(None, root)
            out = root / "stage"
            out.mkdir()
            build_package.stage_common(root, root / "build", root / "sdl", out)
            for name in build_package.OUR_DATA:
                self.assertTrue((out / name).is_file())
            self.assertTrue((out / "LICENSE").is_file() and (out / "README.txt").is_file())
            self.assertTrue((out / build_package.KIT_SETTINGS).is_file())  # the kit's settings beside the program
            self.assertIn("Shift+Alt+F1", (out / "README.txt").read_text())
            for name in ["SDL-LICENSE.txt", "re-setup-kit-LICENSE", "stb-LICENSE", "miniz-LICENSE", "monocypher-LICENCE.md",
                         "re-setup-kit-OFL.txt", *build_package.ARCHIVE_LICENCES.values()]:
                self.assertTrue((out / "licenses" / name).is_file(), name)

    def test_a_missing_kit_licence_is_refused(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            Staging.fixture(None, root)
            (root / "extern/re-kit/third_party/stb/LICENSE").unlink()
            (root / "stage").mkdir()
            with self.assertRaisesRegex(RuntimeError, "Missing licence"):
                build_package.stage_common(root, root / "build", root / "sdl", root / "stage")

    def test_a_shared_libarchive_is_refused(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            Staging.fixture(None, root)
            write(root / "build/CMakeCache.txt", "REKIT_LIBARCHIVE_LIB:FILEPATH=/opt/x/lib/libarchive.dylib\n"
                                                  f"REKIT_NOTICE_FILES:INTERNAL={root / 'extern/re-kit/assets/OFL.txt'}\n")
            (root / "stage").mkdir()
            with self.assertRaisesRegex(RuntimeError, "static libarchive"):
                build_package.stage_common(root, root / "build", root / "sdl", root / "stage")


@unittest.skipIf(os.name == "nt", "a shell script stands in for the program")
class LinuxLayout(unittest.TestCase):
    def build(self, root, installer=False):
        Staging.fixture(None, root)
        program = root / "build/chr"
        write(program, '#!/bin/sh\n'
                       '[ "$1" = --help ] && { echo "usage: chi --status | --setup"; exit 0; }\n'
                       '[ "$1" = --status ] && { echo \'{"kit": 1, "game": "inception", "setup": 1}\'; exit 0; }\n'
                       'exit 2\n')
        with open(program, "ab") as f:  # past the exit: the launcher's marker, as the real program holds it
            f.write(b"MW3-PROGRAM-VERSION:1-test\0")
        program.chmod(0o755)
        write(root / "build/sdl3/libSDL3.so.0.4.12", "fixture library")
        (root / "build/sdl3/libSDL3.so.0").symlink_to("libSDL3.so.0.4.12")
        with patch.object(build_package, "configure_and_build", return_value=program), \
                patch.object(build_package, "needed_sdl", return_value="libSDL3.so.0"), \
                patch.object(build_package, "resolved_beside", return_value=True), \
                patch.object(build_package, "check_paths"), \
                patch.object(build_package.served_setup, "checks", return_value=[(True, "served")]), \
                patch.object(build_package, "platform_name", return_value="x86_64"):
            return build_package.package(root, root / "build", root / "sdl", root / "dist", "1-test",
                                         installer=installer)

    def test_the_tarball_has_chi_and_sdl_side_by_side(self):
        with tempfile.TemporaryDirectory() as d:
            root = Path(d)
            archive = self.build(root)
            self.assertEqual(archive.name, "Inception-1-test-linux-x86_64.tar.gz")
            names = tarfile.open(archive).getnames()
            top = "Inception-1-test-linux-x86_64/"
            for name in ["chi", "libSDL3.so.0", *build_package.OUR_DATA, "README.txt", "licenses/SDL-LICENSE.txt"]:
                self.assertIn(top + name, names)
            self.assertNotIn(top + "chr", names)
            # The record of the package's own files, beside the program, naming the kit's settings too.
            record = tarfile.open(archive).extractfile(top + build_package.FILES_RECORD).read().decode()
            self.assertIn("  chi\n", record)
            self.assertIn("  " + build_package.KIT_SETTINGS + "\n", record)
            self.assertNotIn(build_package.FILES_RECORD, record)
            unpacked = root / "dist/smoke/Inception-1-test-linux-x86_64/libSDL3.so.0"
            self.assertFalse(unpacked.is_symlink())
            self.assertEqual(unpacked.read_text(), "fixture library")
            self.assertTrue((root / "dist/Inception-1-test-linux-x86_64.tar.gz.sha256").is_file())

    def test_the_appimage_stops_without_an_icon(self):
        with tempfile.TemporaryDirectory() as d:
            with self.assertRaisesRegex(RuntimeError, "needs an icon"):
                self.build(Path(d), installer=True)


class AppImageTools(unittest.TestCase):
    def test_the_two_tools_and_the_runtime_are_pinned(self):
        pins = build_package.appimage_tools(ROOT)
        self.assertEqual(set(pins), {"linuxdeploy-x86_64.AppImage", "appimagetool-x86_64.AppImage", "runtime-x86_64"})
        self.assertTrue(all(len(digest) == 64 for digest in pins.values()))

    def test_a_missing_or_different_tool_is_refused(self):
        with tempfile.TemporaryDirectory() as d:
            tools = Path(d)
            with self.assertRaisesRegex(RuntimeError, "--appimage-tools"):
                build_package.appimage_ready(ROOT, None)
            with self.assertRaisesRegex(RuntimeError, "Missing AppImage tool"):
                build_package.appimage_ready(ROOT, tools)
            for name in build_package.appimage_tools(ROOT):
                write(tools / name, "not the pinned release")
            with self.assertRaisesRegex(RuntimeError, "hashes .* pins"):
                build_package.appimage_ready(ROOT, tools)

    def test_the_appimage_needs_the_runtimes_notices(self):
        notices = sorted(f.name for f in (ROOT / build_package.RUNTIME_NOTICE).iterdir())
        self.assertIn("NOTICE.txt", notices)
        self.assertIn("libfuse-LGPL2.txt", notices)
        with tempfile.TemporaryDirectory() as d:
            licenses = Path(d) / "licenses"
            with self.assertRaisesRegex(RuntimeError, "runtime's notice"):
                build_package.check_runtime_notice(ROOT, licenses)
            shutil.copytree(ROOT / build_package.RUNTIME_NOTICE, licenses / "appimage-runtime")
            build_package.check_runtime_notice(ROOT, licenses)
            write(licenses / "appimage-runtime/NOTICE.txt", "changed")
            with self.assertRaisesRegex(RuntimeError, "NOTICE.txt"):
                build_package.check_runtime_notice(ROOT, licenses)


@unittest.skipUnless(sys.platform == "darwin", "a Mac app's x86_64 half")
class X86Copy(unittest.TestCase):
    def test_the_copy_holds_the_x86_64_half_alone_and_the_app_is_untouched(self):
        with tempfile.TemporaryDirectory() as d:
            app = Path(d) / "app/Inception Rebuild.app"
            program = app / "Contents/MacOS" / build_package.PROGRAM
            program.parent.mkdir(parents=True)
            shutil.copyfile("/usr/bin/true", program)  # a universal program of the system's (not its flags)
            program.chmod(0o755)
            with open(app / "Contents/Info.plist", "wb") as f:  # what makes the folder a bundle to codesign
                plistlib.dump({"CFBundleExecutable": build_package.PROGRAM, "CFBundleIdentifier": "test.chi",
                               "CFBundlePackageType": "APPL"}, f)
            before = program.read_bytes()
            (Path(d) / "copy").mkdir()
            copy = build_package.x86_64_copy(app, Path(d) / "copy")
            archs = subprocess.run(["lipo", "-archs", str(copy)], capture_output=True, text=True, check=True).stdout
            self.assertEqual(archs.split(), ["x86_64"])
            self.assertEqual(program.read_bytes(), before)
            subprocess.run(["codesign", "--verify", str(copy.parent.parent.parent)], check=True)


@unittest.skipIf(sys.platform != "darwin", "A Mac's apps and signatures")
class UnlaunchedCopy(unittest.TestCase):
    """What the Mac smoke starts in place of the app: a launched notarized bundle can't be stapled (Error 73)."""

    def app(self, d):
        app = Path(d) / "app/Inception Rebuild.app"
        program = app / "Contents/MacOS" / build_package.PROGRAM
        program.parent.mkdir(parents=True)
        shutil.copyfile("/usr/bin/true", program)
        program.chmod(0o755)
        with open(app / "Contents/Info.plist", "wb") as f:
            plistlib.dump({"CFBundleExecutable": build_package.PROGRAM, "CFBundleIdentifier": "test.chi",
                           "CFBundlePackageType": "APPL"}, f)
        subprocess.run(["codesign", "--force", "--sign", "-", str(app)], check=True, capture_output=True)
        return app

    def test_a_copy_elsewhere_signed_as_the_app_is(self):
        with tempfile.TemporaryDirectory() as d:
            app = self.app(d)
            (Path(d) / "out").mkdir()
            copy = build_package.unlaunched_copy(app, Path(d) / "out")
            self.assertEqual(copy, Path(d) / "out" / app.name)
            self.assertEqual(build_package.cdhash(copy), build_package.cdhash(app))

    def test_break_a_copy_signed_otherwise_is_refused(self):
        with tempfile.TemporaryDirectory() as d:
            app = self.app(d)
            (Path(d) / "out").mkdir()
            real = build_package.cdhash
            with patch.object(build_package, "cdhash", lambda b: real(b) + ("x" if Path(b).parent.name == "out" else "")):
                with self.assertRaisesRegex(RuntimeError, "isn't signed as the app is"):
                    build_package.unlaunched_copy(app, Path(d) / "out")


class FilesRecord(unittest.TestCase):
    def test_the_files_record_is_checked(self):
        with tempfile.TemporaryDirectory() as d:
            root, folder = Path(d), Path(d) / "pkg"
            Staging.fixture(None, root)
            write(folder / "chi", "program")
            write(folder / "data/text/interface.json", "{}")
            build_package.write_files_record(root, folder)
            build_package.check_files_record(folder)
            write(folder / "data/text/interface.json", "changed")
            with self.assertRaisesRegex(RuntimeError, "doesn't match"):
                build_package.check_files_record(folder)
            (folder / build_package.FILES_RECORD).unlink()
            with self.assertRaisesRegex(RuntimeError, "No "):
                build_package.check_files_record(folder)


class Marker(unittest.TestCase):
    def test_the_marker_holds_the_full_label_and_its_nul(self):
        with tempfile.TemporaryDirectory() as d:
            program = Path(d) / "chi"
            program.write_bytes(b"\x7fELF...MW3-PROGRAM-VERSION:chi-v0.1.0\0...")
            build_package.check_marker(program, "chi-v0.1.0")
            for other in ("chi-v0.1", "0.1.0", "chi-v0.1.1"):
                with self.assertRaisesRegex(RuntimeError, "marker"):
                    build_package.check_marker(program, other)

    def test_the_build_is_given_the_full_label(self):
        with patch.object(build_package, "run") as run, patch.object(build_package, "save_tests") as save_tests:
            build_package.configure_and_build(Path("r"), Path("b"), Path("s"), "chi-v0.1.0")
        save_tests.assert_called_once()
        configure = run.call_args_list[0].args
        self.assertIn("-DCHR_VERSION_TAG=chi-v0.1.0", configure)
        self.assertIn("-DCHR_VERSION=0.1.0", configure)


class Archives(unittest.TestCase):
    def test_the_windows_zip_has_the_program_at_its_top(self):
        with tempfile.TemporaryDirectory() as d:
            stage = Path(d) / "Inception-x-win64"
            for name in ["chi.exe", "SDL3.dll", "data/text/interface.json", "licenses/SDL-LICENSE.txt"]:
                write(stage / name)
            archive = Path(d) / "x.zip"
            build_package.zip_flat(stage, archive)
            names = zipfile.ZipFile(archive).namelist()
            self.assertIn("chi.exe", names)
            self.assertIn("SDL3.dll", names)
            self.assertIn("data/text/interface.json", names)
            self.assertFalse(any(n.startswith("Inception") for n in names))

    def test_sha256sums_lists_every_file_but_the_notes(self):
        with tempfile.TemporaryDirectory() as d:
            folder = Path(d)
            for name in ["b.dmg", "a.zip", "a.zip.sha256", "SHA256SUMS"]:
                write(folder / name, name)
            lines = sums.sums(folder)
            self.assertEqual([l.split("  ")[1].strip() for l in lines], ["a.zip", "b.dmg"])
            self.assertTrue(all(len(l.split("  ")[0]) == 64 for l in lines))


class CheckPaths(unittest.TestCase):
    def check(self, folder):
        return subprocess.run([sys.executable, "-I", str(CHECK_PATHS), str(folder)], capture_output=True, text=True)

    def test_a_clean_folder_passes(self):
        with tempfile.TemporaryDirectory() as d:
            write(Path(d) / "README.txt", "nothing local here")
            self.assertEqual(self.check(d).returncode, 0)

    def test_a_local_path_fails(self):
        with tempfile.TemporaryDirectory() as d:
            write(Path(d) / "lib.so", "built in /Users/someone/src")
            self.assertEqual(self.check(d).returncode, 1)

    def test_the_name_passes_only_in_a_public_github_address(self):
        name = "someonemadeup"
        for text, code in [("https://github.com/someonemadeup/x/releases", 0),
                           ("https://api.github.com/repos/someonemadeup/x", 0),
                           ("https://raw.githubusercontent.com/someonemadeup/x/main/catalog.json", 0),
                           ("https://raw.githubusercontent.com/someosomeonemadeup/x", 0),
                           ("https://example.com/someonemadeup/x", 1),
                           ("built by someonemadeup", 1)]:
            with tempfile.TemporaryDirectory() as d:
                write(Path(d) / "chi.exe", text)
                result = subprocess.run([sys.executable, "-I", str(CHECK_PATHS), d, name], capture_output=True, text=True)
                self.assertEqual(result.returncode, code, text)

    def test_a_game_file_fails_whatever_its_case(self):
        for name in ["BTECH.EXE", "map1.mtp", "data/CITADEL.BLD", "DEMOFILE"]:
            with tempfile.TemporaryDirectory() as d:
                write(Path(d) / name, "x")
                result = self.check(d)
                self.assertEqual(result.returncode, 1, name)
                self.assertIn("original game", result.stdout)


class SaveTests(unittest.TestCase):
    GOOD = "saves_files\n11 tests, 79 checks, 1 skipped, 0 failures\n"

    def answer(self, code, out):
        result = subprocess.CompletedProcess([], code, stdout=out, stderr="")
        with patch.object(build_package.subprocess, "run", return_value=result):
            build_package.save_tests(Path("savetests"))

    def test_a_run_that_passes_goes_on(self):
        self.answer(0, self.GOOD)

    def test_any_failure_and_nothing_tested_stop_the_packaging(self):
        for code, out in [(1, self.GOOD), (0, ""), (0, "saves_files\n"), (-11, "saves_files\n"),
                          (0, "11 tests, 79 checks, 0 skipped, 1 failures\n"),
                          (0, "0 tests, 0 checks, 0 skipped, 0 failures\n"),
                          (0, "11 tests, 0 checks, 11 skipped, 0 failures\n")]:
            with self.assertRaisesRegex(RuntimeError, "save tests failed"):
                self.answer(code, out)

    def test_they_are_built_with_the_program(self):
        with patch.object(build_package, "run") as run, patch.object(build_package, "save_tests"):
            build_package.configure_and_build(Path("r"), Path("b"), Path("s"), "1-test")
        target = run.call_args_list[-1].args
        self.assertIn("chr", target)
        self.assertIn("savetests", target)


@unittest.skipIf(os.name == "nt", "a shell script stands in for the program")
class Smoke(unittest.TestCase):
    def test_the_smoke_test_asks_for_the_usage_and_the_status(self):
        with tempfile.TemporaryDirectory() as d:
            program = Path(d) / "chi"
            program.write_text('#!/bin/sh\n'
                               '[ "$1" = --help ] && { echo "usage: chi --status | --setup"; exit 0; }\n'
                               '[ "$1" = --status ] && { echo \'{"kit": 1, "game": "inception", "setup": 1}\'; exit 0; }\n'
                               'exit 2\n')
            program.chmod(0o755)
            with patch.object(build_package.served_setup, "checks", return_value=[(True, "served")]):
                build_package.smoke(program)
            with patch.object(build_package.served_setup, "checks", return_value=[(True, "a"), (False, "cancel")]):
                with self.assertRaisesRegex(RuntimeError, "served setup: cancel"):
                    build_package.smoke(program)
            program.write_text(program.read_text().replace(', "setup": 1', ""))
            with self.assertRaisesRegex(RuntimeError, "setup is served"):
                build_package.smoke(program)
            program.write_text('#!/bin/sh\n[ "$1" = --help ] && { echo "usage: chr"; exit 0; }\nexit 0\n')
            with self.assertRaisesRegex(RuntimeError, "usage line"):
                build_package.smoke(program)

    def test_the_smoke_runs_are_hidden_on_a_made_up_home(self):
        with tempfile.TemporaryDirectory() as d:
            env = build_package.hidden_env(Path(d), CHR_DATA_DIR="x")
            self.assertEqual(env["CHR_HIDDEN"], "1")
            self.assertEqual(env["SDL_VIDEO_DRIVER"], "dummy")
            self.assertTrue(env["HOME"].startswith(d))
            self.assertEqual(env["CHR_DATA_DIR"], "x")
            self.assertNotIn("CHR_GAME_DIR", env)
            json.dumps(env)



class Rpaths(unittest.TestCase):
    def test_a_build_folder_with_a_space_is_kept_whole(self):
        lines = ["Load command 20", "          cmd LC_RPATH", "      cmdsize 64",
                 "         path /Volumes/Disk/Projects/a game/build-package/sdl3 (offset 12)",
                 "Load command 21", "          cmd LC_RPATH", "      cmdsize 32", "         path @loader_path (offset 12)",
                 "Load command 40", "          cmd LC_RPATH", "      cmdsize 64",
                 "         path /Volumes/Disk/Projects/a game/build-package/sdl3 (offset 12)"]
        self.assertEqual(build_package.build_rpaths(lines),
                         ["/Volumes/Disk/Projects/a game/build-package/sdl3", "@loader_path"])

class MacSigning(unittest.TestCase):
    """The commands only: run is a mock, so nothing is signed, and the identity is a made-up word."""

    def calls(self, work, env):
        root, app, dmg = Path(work), Path(work) / "Inception Rebuild.app", Path(work) / "x.dmg"
        frameworks = app / "Contents/Frameworks"
        write(frameworks / "libSDL3.0.dylib")
        with patch.dict(os.environ, env, clear=False), patch.object(build_package, "run") as run:
            for name in ("RE_SIGN_IDENTITY", "MW3_SIGN_IDENTITY"):
                if name not in env:
                    os.environ.pop(name, None)
            build_package.sign_app(root, app, frameworks, app / "Contents/MacOS/chi", "chi.entitlements")
            build_package.notarize_dmg(root, dmg, app)
        return root, app, dmg, [c.args for c in run.call_args_list]

    def test_without_an_identity_it_is_signed_ad_hoc_and_the_dmg_is_left(self):
        with tempfile.TemporaryDirectory() as d:
            root, app, dmg, calls = self.calls(d, {})
            self.assertTrue(all(c[0] == "codesign" for c in calls))
            self.assertEqual(sum(1 for c in calls if c[:4] == ("codesign", "--force", "--sign", "-")), 3)
            self.assertEqual(calls[-1], ("codesign", "--verify", "--deep", "--strict", str(app)))
            self.assertFalse(any(build_package.SIGNER in c[0] for c in calls))

    def test_with_an_identity_the_kit_alone_signs_and_notarizes(self):
        with tempfile.TemporaryDirectory() as d:
            root, app, dmg, calls = self.calls(d, {"RE_SIGN_IDENTITY": "made-up"})
            signer = str(root / build_package.SIGNER)
            self.assertEqual(calls, [(signer, "app", str(app), "--entitlements", "chi.entitlements"),
                                     ("codesign", "--verify", "--deep", "--strict", str(app)),
                                     (signer, "dmg", str(dmg), str(app))])
            self.assertFalse(any("made-up" in a for c in calls for a in c))

    def test_the_kits_older_name_counts_as_an_identity(self):
        with patch.dict(os.environ, {"MW3_SIGN_IDENTITY": "made-up"}, clear=False):
            os.environ.pop("RE_SIGN_IDENTITY", None)
            self.assertTrue(build_package.developer_id())

    def test_the_signer_is_the_kits(self):
        self.assertTrue((Path(__file__).resolve().parent.parent / build_package.SIGNER).is_file())



def tiny_pe(resources, extra=b""):
    """A minimal PE32+ file: one .rsrc section holding `resources` ({type: bytes}, one name, one language each) and
    `extra` after them (bytes that are not a resource)."""
    import struct
    rsrc = bytearray()
    kinds = sorted(resources)
    # Root directory, then one name directory and one language directory per type, then the data entries and data.
    root = 0
    name_dirs = 16 + 8 * len(kinds)
    lang_dirs = name_dirs + 24 * len(kinds)
    data_entries = lang_dirs + 24 * len(kinds)
    data_start = data_entries + 16 * len(kinds)
    blobs, at = [], data_start
    for k in kinds:
        blobs.append((at, resources[k]))
        at += (len(resources[k]) + 7) & ~7
    rsrc += struct.pack("<IIHHHH", 0, 0, 0, 0, 0, len(kinds))
    for i, k in enumerate(kinds):
        rsrc += struct.pack("<II", k, 0x80000000 | (name_dirs + 24 * i))
    for i in range(len(kinds)):
        rsrc += struct.pack("<IIHHHH", 0, 0, 0, 0, 0, 1) + struct.pack("<II", 1, 0x80000000 | (lang_dirs + 24 * i))
    for i in range(len(kinds)):
        rsrc += struct.pack("<IIHHHH", 0, 0, 0, 0, 0, 1) + struct.pack("<II", 1033, data_entries + 16 * i)
    for offset, blob in blobs:
        rsrc += struct.pack("<IIII", 0x1000 + offset, len(blob), 0, 0)
    for offset, blob in blobs:
        rsrc += blob + b"\0" * (((len(blob) + 7) & ~7) - len(blob))
    rsrc += extra
    dos = b"MZ" + b"\0" * 0x3A + struct.pack("<I", 0x40)
    coff = struct.pack("<HHIIIHH", 0x8664, 1, 0, 0, 0, 240, 0x22)
    optional = bytearray(240)
    struct.pack_into("<H", optional, 0, 0x20B)
    if resources:
        struct.pack_into("<II", optional, 112 + 2 * 8, 0x1000, len(rsrc))
    section = b".rsrc\0\0\0" + struct.pack("<IIIIIIHHI", len(rsrc), 0x1000, len(rsrc), 0x200, 0, 0, 0, 0, 0x40000040)
    head = dos + b"PE\0\0" + coff + bytes(optional) + section
    return head + b"\0" * (0x200 - len(head)) + bytes(rsrc)


UTF8_MANIFEST = (b'<?xml version="1.0" encoding="UTF-8" standalone="yes"?>\n<assembly manifestVersion="1.0">'
                 b'<application><windowsSettings><activeCodePage xmlns="http://schemas.microsoft.com/SMI/2019/'
                 b'WindowsSettings">UTF-8</activeCodePage></windowsSettings></application></assembly>')
PLAIN_MANIFEST = b'<assembly manifestVersion="1.0"><trustInfo/></assembly>'


class CodePageTests(unittest.TestCase):
    """The UTF-8 code page in every program of a Windows package (check_utf8_code_pages, 2026-11-29)."""

    def test_only_a_manifest_resource_naming_utf8_counts(self):
        with tempfile.TemporaryDirectory() as d:
            folder = Path(d)
            (folder / "SDL3.dll").write_bytes(tiny_pe({24: PLAIN_MANIFEST}))  # not a program: not read
            (folder / "game.exe").write_bytes(tiny_pe({24: UTF8_MANIFEST, 16: b"version"}))
            build_package.check_utf8_code_pages(folder)
            refused = {
                "a manifest without it": tiny_pe({24: PLAIN_MANIFEST}),
                "no resources": tiny_pe({}),
                "the words outside any resource": tiny_pe({24: PLAIN_MANIFEST}, extra=UTF8_MANIFEST),
                "the words in another resource": tiny_pe({24: PLAIN_MANIFEST, 16: UTF8_MANIFEST}),
                "another code page": tiny_pe({24: UTF8_MANIFEST.replace(b">UTF-8<", b">Legacy<")}),
            }
            for case, program in refused.items():
                with self.subTest(case):
                    (folder / "tool.exe").write_bytes(program)
                    with self.assertRaisesRegex(RuntimeError, r"No UTF-8 code page in the manifest of tool\.exe$|"
                                                r"No UTF-8 code page in the manifest of tool\.exe \("):
                        build_package.check_utf8_code_pages(folder)
            (folder / "tool.exe").write_bytes(b"not a program")
            with self.assertRaisesRegex(RuntimeError, "Not a Windows program"):
                build_package.check_utf8_code_pages(folder)
            (folder / "tool.exe").unlink()
            (folder / "game.exe").unlink()
            with self.assertRaisesRegex(RuntimeError, "No program in"):
                build_package.check_utf8_code_pages(folder)


class StoppedSetupTests(unittest.TestCase):
    """A Setup stopped part way leaves the old game (docs/RELEASING.md): the program is written last, and nothing is
    removed before it."""

    def test_the_program_is_the_last_file_and_nothing_goes_before_it(self):
        iss = (ROOT / "tools/package/installer.iss").read_text(encoding="utf-8")
        files = re.findall(r'^Source: .*DestDir: "\{app\}".*$', iss, re.M)
        self.assertIn(r'Excludes: "\chi.exe"', files[0])
        self.assertTrue(files[-1].startswith(r'Source: "{#Dist}\chi.exe"'), files[-1])
        self.assertNotRegex(iss, r"(?m)^\[InstallDelete\]")

    def test_an_uninstall_deletes_no_folder_whole(self):
        # Inno's default list mode would keep the earlier versions' entry that deletes data (BT-219).
        iss = (ROOT / "tools/package/installer.iss").read_text(encoding="utf-8")
        self.assertNotIn("Type: filesandordirs", iss)
        self.assertIn("\nUninstallLogMode=overwrite\n", iss)


if __name__ == "__main__":
    unittest.main()
