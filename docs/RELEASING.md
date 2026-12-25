# Building a package

A release is made only when the project owner clears it, and it is made by
hand: nothing in this repository tags or publishes on its own.
`tools/build_package.py` builds and checks a package on the machine it runs
on, and the package check workflow runs it on all three platforms. Releases
go to this repository's GitHub Releases page only, with `SHA256SUMS`
(DEPLOY.md has the family's repos). "Making a release", below, has the
steps.

## What a package holds

- The program, `chi`: `chi.exe` in the Windows zip, `Contents/MacOS/chi` in
  the Mac app, `usr/bin/chi` in the AppImage. The build's target and file
  stay `chr`, which the tools, the tests and the reference rig run; the
  package gives it its shipped name.
- SDL3 as a shared library, built from source: 3.4.12, pinned by commit
  `f87239e71e42da91ca317a12eefb82cfbf3393eb`. That is the version the
  builds and checks here run on, and the renderer needs 3.4
  (`SDL_SetDefaultTextureScaleMode`). libarchive 3.7.9, zlib 1.3.1
  and liblzma (xz 5.8.1) are linked in statically, built from their release
  sources, each pinned by its sha256.
- `data/text/interface.json` (our interface texts, docs/text.md) and
  `data/font/font.txt` (our own font, docs/formats/font.md), beside the
  program or in the Mac app's `Contents/Resources`.
- `setup-kit-settings.json` (the setup kit's settings for this game: its
  report page and the launcher's catalogs) beside the program, and
  `rebuild-files.sha256`, the record of the package's own files that the
  in-game menu's CHECK MY FILES reads, written last (in the Mac app it covers
  `Contents/Resources`, written before the signature).
- `LICENSE`, a `README.txt`, and `licenses/`: SDL's, re-kit's,
  stb's, miniz's, Monocypher's, the kit's built-in fonts' (OFL),
  libarchive's, zlib's and xz's. The AppImage also has
  `licenses/appimage-runtime/`: the type-2 runtime that starts it is a
  separate program with libfuse (LGPL 2.1), squashfuse, zstd, zlib, mimalloc
  and musl linked in, and its `NOTICE.txt` names each, with where the source
  is and how to put another runtime in its place. The packaging refuses an
  AppImage without them (`tools/package/appimage-runtime`).

No file of the original game is ever packaged: no program, data file, save or
imported text. `tools/package/check_paths.py` refuses a package holding any
file of the game by name, and any local path or user name in any file. The
first start finds or asks for the player's copy (docs/setup.md), plays an
installed copy where it is (an archive or a download is copied into the game
folder's `install`), and imports the text and tables from its BTECH.EXE into
the player's folder.

The packages carry the project's own icon, a hawk's head in a crescent on a
steel and crimson patch: `tools/package/chi.png` (the AppImage's desktop
entry), `chi.ico` (chi.exe's resource and Setup.exe) and `chi.icns` (the
Mac app's `CFBundleIconFile`). It holds nothing from the game; where it came
from is in `tools/package/ICONS.md`.

## Names

A release is tagged `chi-vX.Y.Z`. That tag is the label, and `--status`
reports its number as the program's version (`chi-v1.0.0` reports `1.0.0`).
A test build takes any other label with `-test` in it, so it is never taken
for a release.

The program file also carries the full label for the family launcher, whose
ADD FROM FILE reads it without running the program: the NUL-ended string
`MW3-PROGRAM-VERSION:<label>` (`chi_version_tag` in src/main.cpp, from the
`CHR_VERSION_TAG` CMake setting, "dev" by default). Every package checks its
program for it, the Mac app in each architecture's slice.

| Platform | Made on | Files |
|---|---|---|
| macOS | a Mac | `Inception-vX.Y.Z-mac.dmg`: an `Inception Rebuild` folder holding `Inception Rebuild.app` (the folder dragged to Applications is the game's), and the flat old-name image `CHI-Rebuild-<label>-mac.dmg` (Old names); universal (arm64 and x86_64) from macOS 12; a release's signed with a Developer ID and notarized, a check build's ad hoc |
| Windows x64 | Windows, MSVC | `Inception-vX.Y.Z-win64.zip` (`chi.exe`, `SDL3.dll` and the MSVC runtime at the top level), and with `--installer` `Inception-Setup-vX.Y.Z.exe` |
| Linux x86-64 | Linux or WSL | `Inception-vX.Y.Z-linux-x86_64.tar.gz` (the checks' form), and with `--installer` `Inception-vX.Y.Z-x86_64.AppImage` |

A release's files are named for its `chi-vX.Y.Z` tag's X.Y.Z, as above; a
check build's carry its label in place of `vX.Y.Z` (`Inception-<label>-...`,
`Inception-Setup-<label>.exe`).

**Old names.** Every release up to 1.2.1 was `CHI-Rebuild-chi-vX.Y.Z-<platform>`
(`-win64.zip`, `-Setup.exe`, `-mac.dmg`, `-x86_64.AppImage`,
`-linux-x86_64.tar.gz`), and each of those copies asks its update for that
exact name until the signed catalog's `chi` entry names the new ones in
`files` (copies from 1.2.0 read it; `assets` keeps the old names, which
released launchers read). So every release also carries its files under the
old names: `tools/package/old_names.py <folder>` makes byte copies before
`sums.py`, and `old_names.py --check <folder>` after it fails unless every new
name has its old one, both in `SHA256SUMS`. The Mac's is no byte copy: a copy
before 1.2.0 takes only an .app at the image's root, so `build_package.py`
makes `CHI-Rebuild-<label>-mac.dmg` as its own flat image of the same signed
app, notarized too. The catalog's `files` line goes up only once a release
carrying the new names is live. A row of `old_names.py`'s list goes when the
download counts show its old name is no longer fetched.

Each file gets a `.sha256` beside it. For a release, put every platform's
files in one folder, run `python3 -I tools/package/old_names.py <folder>`,
then `python3 -I tools/package/sums.py <folder>`, then
`python3 -I tools/package/old_names.py --check <folder>`.
That writes one `SHA256SUMS` over them, which is what the launcher's updater
reads.

## Building one

Once per machine, the dependencies' sources:

    tools/deps/build_archive.sh mac        # or linux; Windows: tools\windows\build_deps_archive.cmd
    git clone https://github.com/libsdl-org/SDL.git build-deps/SDL
    git -C build-deps/SDL checkout f87239e71e42da91ca317a12eefb82cfbf3393eb

Then:

    python3 -I tools/build_package.py --sdl build-deps/SDL --label LABEL [--game GAME] [--this-arch] [--installer] [--appimage-tools DIR]

The package's build lives in `build-package/` and its files in `dist/`, and
both are ignored by git. It is configured with `CHR_GAME_DIR` empty, so it
has no built-in game folder. It also maps the source and build folders out
of what the compiler writes (`CHR_TRIM_PATHS`).

- **macOS**: the release form is universal, arm64 and x86_64, from macOS 12:
  SDL and the program are built for both (`CMAKE_OSX_ARCHITECTURES`), the
  static archive libraries are too (`build_archive.sh mac`), and `lipo`
  checks every binary in the app for both. The x86_64 half is started under
  Rosetta when the Mac has it: the signed program's half answers `--help` and
  `--status`, then the whole smoke test runs on a copy of the app whose
  program is that half alone (`lipo -thin`, signed ad hoc again), so nothing
  else can run. The app itself is only read. `--this-arch` builds this Mac's architecture
  alone, for a quicker local test. SDL goes to `Contents/Frameworks`, named `@rpath`. The library,
  the program and the app are signed with `tools/package/chi.entitlements`
  (no exceptions to the hardened runtime) and checked with
  `codesign --verify --deep --strict`, before the smoke test, so what is
  started is what ships. The dmg holds the app, a link to Applications and
  the read-me. Its bundle id is `io.github.inceptionre.chi`.
  - Without a signing identity (a check build, the workflow), everything is
    signed ad hoc and the first start needs right-click, Open.
  - With one, re-kit's `tools/macos/sign_notarize.sh` signs instead
    (`sign_app`): a Developer ID, the hardened runtime and a timestamp. It
    then signs the dmg, notarizes it, and staples the ticket to the dmg and
    the app (`notarize_dmg`), and the `.sha256` is written after that. Who
    signs comes only from the environment, set on the command itself and
    never written down:
    `RE_SIGN_IDENTITY` (the keychain's Developer ID Application identity,
    by its SHA-1) and `RE_NOTARY_PROFILE` (a `notarytool` keychain profile).
    The kit's `check` runs first, so a build that couldn't be notarized
    stops before anything is built.
- **Windows**: the program is linked as a GUI program (`CHR_WINDOWS_GUI`),
  so no console window opens. `--installer` runs Inno Setup's `iscc` on
  `tools/package/installer.iss`. It installs to
  `Program Files\Inception Rebuild` (or "only for me"), with Start-menu and
  desktop shortcuts. Its uninstaller leaves the player's folder alone. The
  AppId is this project's own and stays the same in every version, so a new
  Setup upgrades in place.
  **A Setup stopped part way.** Windows shutting down ends a Setup where it
  is, and nothing is taken back. So:
  - `chi.exe` is the last file written. Until then the old game is there, with
    some of the new version's files beside it, and updates again.
  - Nothing is removed before that, and `data` and `licenses` are never
    emptied: a player's file may be in them. **A file a version no longer
    ships must be added, by its exact name, to `RemoveEarlierFiles`** in
    `installer.iss`. None so far: every release from 0.1.0 to 1.4.1 was
    compared.
  - The next Setup, and the uninstaller, remove the half-written files
    (`is-*.tmp`) a stopped one left in the program's own folders, never in
    `install`. The next Setup also removes a stopped first install's
    uninstaller, which has an empty list and can't run.
  - The folder gets the game's mark before the first file, once the Setup's
    own check has passed it, so a first install that was stopped can be
    finished. The mark only names the game; a copy counts as installed by its
    program. A Setup that fails and takes its files back takes the mark too.
  - re-kit's `tools/windows/stopped_setup_cases.ps1` stops a stand-in Setup
    after its first, middle, last but one and last file and checks all of
    this, with the Setup before it as the break.

  **Uninstalling** removes what the packages brought and keeps a player's
  file, with its folder:
  - Nothing is deleted whole. Inno removes the files the last Setup installed,
    `[Code]` the ones earlier versions had (`RemoveEarlierFiles`) and the
    folders of ours left empty. A shortcut that gets another name must be
    removed there by its old one.
  - `UninstallLogMode=overwrite` must stay: Inno would otherwise add an
    update's list to the one before, and every list until BT-219 deletes
    `data` whole.
  - With a player's file left in the folder its mark stays too, so the next
    Setup takes the folder again.
  - The game files in `install` are removed only when the player says so.
    An `install` that is a link to another place stays: `[Code]` removes only an
    empty folder, and Inno (`uninsneveruninstall`) none.
- **Linux**: every run makes `Inception-vX.Y.Z-linux-x86_64.tar.gz`,
  the checks' form. It holds `chi` with `libSDL3.so.0` beside it (found
  through `$ORIGIN`, which `ldd` confirms on the unpacked copy) and the rest
  of the zip's layout, and is smoke-tested from the unpacked archive. The
  release form is the AppImage, made with `--installer`.
  `--appimage-tools DIR` names the folder holding
  `linuxdeploy-x86_64.AppImage`, `appimagetool-x86_64.AppImage` and the
  type-2 runtime `runtime-x86_64`, as `tools/deps/get_appimage_tools.sh DIR`
  fetches them: each at the release and SHA-256 that script pins (the same
  pins as the other -re games'). The packaging refuses tools that differ, and
  hands appimagetool the runtime, which would otherwise download the latest. The
  AppImage holds `usr/bin/chi` with `data/` beside it, and the notices in
  `usr/share/doc/chi`. Its desktop entry (`tools/package/chi.desktop`)
  names the icon, `tools/package/chi.png`.

A started program with nothing on its command line (a shortcut, the
launcher, a double-click) has no console. Its log goes to `chi.log` in the
player's folder.

## The smoke test

Packaging ends by starting the packaged program, hidden: SDL's dummy drivers (a
video driver that doesn't exist for the served setup), `CHR_HIDDEN` (a background app on macOS) and a made-up home. On Windows, the
program is started from the extracted zip.

- `--help` must print its usage, and `--status` its JSON line for
  `inception`.
- The setup served to the launcher answers through pipes, with made-up copies
  and its own player folder (`tools/package/served_setup.py`,
  docs/setup.md).
- With a game folder (`--game DIR`, or `CHR_GAME_DIR`), `--setup` must copy
  the game from it into an empty player folder (`CHR_SETUP_PICK`). A start
  must then import the game's text and draw a frame. The game folder is only
  read and is never packaged.

To run the same checks on a package already unpacked (its folder, the app's
folder, or an AppImage):

    python3 -I tools/build_package.py --smoke DIR --game GAME

The packaging's unit tests (no build, no game files):

    python3 -I -m unittest discover -s tools -p 'test_build_package.py' -v

## The package check workflow

`.github/workflows/package-check.yml` ("package check") runs the packaging on
GitHub's runners, one job per platform: Linux (Ubuntu 24.04, the tarball
and the AppImage, with linuxdeploy, appimagetool and the runtime at the
releases `tools/deps/get_appimage_tools.sh` pins, checked by SHA-256, the
AppImage started without FUSE; a check only, a release's are built in the
Ubuntu 22.04 base),
Windows (Windows Server 2022, MSVC: the zip and Setup.exe) and macOS (the
universal dmg). It runs by hand (workflow_dispatch), and on pushes to main
that touch `src/`, `tools/`, `tests/`, `CMakeLists.txt`, `extern/` or the workflow.
Each job runs the unit tests, builds the static archive libraries from their
pinned sources, then packages and smoke-tests with SDL at its pinned commit.
The packaging builds `savetests` with the program, from the same libraries
and with the same flags, and runs it: the saves on disk and their journal
(tests/test_save_files.cpp). A failure, or a run that tests nothing, stops
it, and the log has how many checks ran and what was skipped. It is in no
package. The tests that play the game (tests/test_saves.cpp) need its folder
and aren't in it; `ctest` runs them. On Windows the full disk and the folder
nothing may be made in aren't tested, and the save held open by another
program is, there alone.
The jobs have no game folder, so their smoke test is `--help` and
`--status`. They upload their files as workflow artifacts
(`package-check-linux`, `-windows`, `-mac`, kept 7 days) and nothing else:
no tag, no release, no secret beyond the default read-only token. Their
label is the run's number with `-test`. A run started by hand may be given
one (`label`), which must be a release tag, `chi-vX.Y.Z`, or end in `-test`,
or every job stops at once. A labelled run has its own concurrency group, so
a push to main doesn't cancel it.

## The Linux release's system

A program asks for the glibc and the C++ library it was built with, or newer: one built on Ubuntu 24.04 doesn't start
on Ubuntu 22.04 or Debian 12. So the Linux packages of a release are built in the setup kit's Ubuntu 22.04 base, a
system in a folder (re-kit's `tools/linux/build_base.sh` and `docs/linux-base.md`, from its commit e086c05; a
checkout of the kit's own until `extern/re-kit` is pinned that far):

    BASE="<kit>/tools/linux/build_base.sh <folder> --show DIR --show SDL --show GAME"
    <kit>/tools/linux/build_base.sh <folder> make <folder for its packages>      # once
    $BASE run tools/deps/build_archive.sh linux                                  # here too: not one built on 24.04
    $BASE run python3 -I tools/build_package.py --sdl SDL --label chi-vX.Y.Z --game GAME --installer --appimage-tools DIR
    <kit>/tools/linux/build_base.sh <folder> check <the AppImage, unpacked>      # nothing newer than the base's glibc

`check` doesn't say that a package starts. **Before a release, start the AppImage itself, not its unpacked folder,**
hidden on clean copies of Ubuntu 22.04, Debian 12 and Ubuntu 24.04, not in the base, which has every library.

The copies need a screen of their own (Xvfb, `SDL_VIDEO_DRIVER=x11`). A plain start (`--game-dir GAME --save-dir SAVES`, with
`CHR_DATA_DIR` a scratch folder) must stay up until it is stopped; and the training mission fought to its end:

    SDL_AUDIO_DRIVER=dummy CHR_HIDDEN=1 RE_KIT_TEST=1 CHR_DATA_DIR=DATA <the AppImage> --game-dir GAME --save-dir SAVES \
      --map 1 --script "KEYS" --fight-state --screenshot FILE.bmp

KEYS is what `chr_script` in `tools/reference/check.py` gives for its `MISSION_CASES` and `MISSION_FULL_CASES`, up to
`mission_end`; the picture says "You should return to base now."

## Making a release

1. Choose the version, `chi-vX.Y.Z`, and the commit on main to release.
   Write its notes in `docs/release-notes/chi-vX.Y.Z.md`.
2. Run the package check by hand on main with the tag as its label:

       gh workflow run "package check" --ref main -f label=chi-vX.Y.Z

   and wait until all three jobs pass. Note the commit it ran on.
3. Download its three artifacts into one empty folder
   (`gh run download <run id>`), and check each file against its `.sha256`.
   The Mac artifact is the check build's, signed ad hoc: in its place, build
   the release's dmg on a Mac at the same commit with the signing identity
   (above), with its flat old-name image beside it, then check both with
   `spctl -a -vv -t install` and `xcrun stapler validate`.
   The Linux artifact is a check too, built on Ubuntu 24.04: in its place, build
   the release's tarball and AppImage at the same commit, tagged locally, in the
   Ubuntu 22.04 base ("The Linux release's system"), and start them as it says.
4. Make the old names' copies, write `SHA256SUMS` over every file, and check
   both names:
   `python3 -I tools/package/old_names.py <folder>`,
   `python3 -I tools/package/sums.py <folder>`,
   `python3 -I tools/package/old_names.py --check <folder>`.
5. Tag the commit the run built `chi-vX.Y.Z`, and push the tag.
6. Publish the release:

       gh release create chi-vX.Y.Z --verify-tag --title "Inception Rebuild X.Y.Z" \
         --notes-file docs/release-notes/chi-vX.Y.Z.md <every package> SHA256SUMS

   Not a draft and not a prerelease: the launcher takes only a published,
   full release, and installs nothing without the package's line in
   `SHA256SUMS` (DEPLOY.md, "How updates work").
7. Download every asset again from the release and check it against
   `SHA256SUMS`.

## Before calling a package validated

The smoke test only shows that the package loads, sets the game up, imports
and draws. Before a package goes to anyone, check by hand on each platform:
the window, the setup screen, a new game through the town, a fight and its
return, a save and a load, input and sound.
