**Inception Rebuild** is a fan rebuild of BattleTech: The Crescent Hawk's
Inception (Infocom, 1988, written by Westwood Associates) for today's Windows,
macOS and Linux. It is new code written to play as the DOS original did, not an
emulator and not a patched copy. It is unofficial and free, and not affiliated
with or endorsed by any holder of rights in the game.

**1.3.1 makes the number keys work: you can now type an amount when you buy
stock at ComStar or ammunition at REPAIR.**

## New in 1.3.1

- **The number row types digits, and Backspace works.** Until now no key typed
  a number, so there was no way to enter an amount at ComStar (buying stock)
  or at REPAIR (ammunition).
- **The keypad follows Num Lock, as it did under DOS:** with Num Lock on it
  types digits, with it off it moves like the arrow keys. In town it always
  walks, whatever Num Lock says.

## New in 1.3.0

- **The files have new, shorter names:** `Inception-v<version>-win64.zip`,
  `Inception-Setup-v<version>.exe`, `Inception-v<version>-mac.dmg` and
  `Inception-v<version>-x86_64.AppImage`. The old names are there too, so
  earlier copies update themselves.
- **The Mac download holds the game's folder.** Open the dmg and drag the
  **Inception Rebuild** folder to Applications. The app sits in it, and the
  original game's files go beside it, in its `install` folder.
- **Windows: old copies an earlier Setup left behind are cleared.** An Inception
  Rebuild folder from an earlier Setup that no uninstaller points to any more is
  tidied at the game's start and by the new Setup: only the files the Rebuild
  installed there, each checked against the record of what was installed, are
  removed. Anything else in it, your own files included, stays, and what stayed
  is said once in the menu's corner.
- **The Setup won't install into a folder holding other files,** such as the
  original game's. It takes the folder the game is installed in now, an empty or
  new one, or one already marked as this game's.
- **Windows: the game's log keeps every line.** A message written straight to
  the error stream could write over the lines before it.
- **The game counts its installs and updates.** On its first start after an
  install or an update it sends one request to reverse-engineered.com: the
  game, the version it went from and to, who did it (the game, the launcher, or
  you with a Setup, disk image or zip) and where the files came from. No name,
  account, machine id or path. A line `send_counts=0` in `settings.ini`, in your
  data folder, turns it off.
- **The SETUP reminder shows at every start,** started from the launcher too,
  for a few seconds in the corner.
- **Started from the launcher, the game shows UPDATE AVAILABLE in its corner
  when the launcher knows of a newer version,** and sends you back to the
  launcher to get it. Started on its own, it keeps its own update check.

## New in 1.2.1

- **Installed for all users: every account can set the game up, and the
  install folder keeps its permissions.**

## New in 1.2.0

- **Saved games from the original game are brought into your own folder.** The
  DOS game keeps Game1 to Game6 beside BTECH.EXE. Each one in the copy you play
  from is copied into your folder, for any slot you haven't used there. A slot
  you have used is never written over, and your copy keeps its own.
- **Version 1.0.0's saves, on Windows with a user name outside the system's
  alphabet, are now copied across** instead of you being asked to copy them by
  hand.
- **The game lives in the BattleTech folder.** The Windows Setup now installs
  for you alone by default, into
  `%LOCALAPPDATA%\Programs\BattleTech\Inception Rebuild`, without asking for an
  administrator. Choose "for all users" to install into
  `%ProgramFiles%\BattleTech\Inception Rebuild`, or pick any other folder. On a
  Mac the folder is `/Applications/BattleTech/Inception Rebuild`, on Linux
  `~/BattleTech/Inception Rebuild`. The other rebuilt BattleTech games and the
  launcher use the same BattleTech folder.
- **The original game's files sit with the game.** The copy the setup makes of
  your original game now goes into an `install` folder inside the game's own
  folder, not into your personal folder. The copy earlier versions made is
  moved there once, at the first start. If the game's folder can't be written
  to, the copy stays in your personal folder, as before.
- **Your own copy of the original is played where it is.** A copy found on your
  computer, or one you pick, that is already a folder, or an Amiga disk image
  on disk, is now read where it is and never copied. Nothing is ever written
  into it. A copy in an archive (a `.zip`) is still unpacked into the game's
  folder.
- **A copy with a file missing isn't played.** If the game files you chose lack
  a file the game needs, the setup window opens and shows what is missing, with
  no PLAY button, instead of starting a game that would stop part way.
- **A copy found at the first start is set up at once**, instead of being shown
  with an INSTALL button to press.
- **The Setup:**
  - Only one copy is installed at a time. If the game is installed for all
    users, a Setup run for you alone says so and stops, and the other way
    round. There is one entry in Windows' installed apps.
  - Uninstalling asks whether to remove the original game's files too. The
    answer is No unless you choose Yes, and your saves and settings are never
    removed. No empty folder is left behind.
  - Folder names with letters outside English, such as accented letters, are
    handled correctly.
- **On a Mac, the app moves into its folder by itself.** If you drag Inception
  Rebuild straight into Applications, the first start you make moves it into
  `/Applications/BattleTech/Inception Rebuild` (or into the same folder under
  your own Applications, if the main one can't be written to). A start by the
  launcher or for the setup never moves it.

## Updating

Your saved games and settings are in your personal folder, and no install,
update or uninstall touches them: `%APPDATA%\BattleTech\Inception Rebuild` on
Windows, `~/Library/Application Support/BattleTech/Inception Rebuild` on a Mac,
`~/.local/share/BattleTech/Inception Rebuild` on Linux. An update from the menu
over the game backs them up first.

- **Installed through the BattleTech launcher:** the launcher brings 1.3.1
  itself, with its own update.
- **1.1.2 and later, and the Windows Setup, Mac and Linux copies of 1.1.0 and
  1.1.1:** take 1.3.1 from the menu over the game (Shift+Alt+F1, Cmd+Shift+F1 on
  a Mac, then UPDATES and UPDATE NOW). It updates the copy where it is. The
  Windows zip of 1.1.0 or 1.1.1 can't update itself: download 1.3.1 by hand
  once.
- **Windows Setup, run by hand:** a copy in the old default folder,
  `%ProgramFiles%\Inception Rebuild`, is moved to
  `%ProgramFiles%\BattleTech\Inception Rebuild`, still for all users. A copy in
  a folder you picked stays there.
- **If you unpacked an earlier version yourself and now use another copy, you
  can delete the old folder.** Your saved games and settings aren't in it.
- **macOS:** after the menu's update, the next start you make moves the app into
  the BattleTech folder (above). If you download the new dmg and drag its
  Inception Rebuild folder in instead, drag the old app to the Trash afterwards;
  your saves stay in your personal folder.

Your saved games and settings from 0.1.0 and 1.0.0 to 1.3.0 carry on as they are.

## Bring your own copy of the game

None of the game's files are in these downloads. The game needs your own copy
of the DOS version 1.03 or the Amiga version 2.3. The first start finds a copy
on your computer and sets it up at once, or you pick your own copy: its folder,
its disk image or the archive it came in. Your copy is never changed.

## Downloads

- **Windows (64-bit):** `Inception-Setup-v1.3.1.exe` installs it with a
  Start-menu shortcut. `Inception-v1.3.1-win64.zip` is the same program to
  unpack anywhere and run `chi.exe`. Neither is signed, so Windows may warn
  first: choose "More info", then "Run anyway".
- **macOS 12 or later (Apple silicon and Intel):** `Inception-v1.3.1-mac.dmg`.
  Open it and drag the Inception Rebuild folder to Applications. The app is
  signed and notarized, so it opens like any other app.
- **Linux (x86-64):** `Inception-v1.3.1-x86_64.AppImage`: make it executable
  and run it. If it doesn't start, your system may lack FUSE 2 (the
  `libfuse2` package); `Inception-v1.3.1-linux-x86_64.tar.gz` is the same
  program to unpack and run as `./chi`.
- **The old names** (`CHI-Rebuild-chi-v1.3.1-Setup.exe`, `-win64.zip`,
  `-mac.dmg`, `-x86_64.AppImage`, `-linux-x86_64.tar.gz`) are the same
  programs, for the updates of earlier copies. The old-name Mac image holds
  the app alone, as earlier versions' did.
- **`SHA256SUMS`** lists every file's SHA-256.

## Not yet played or heard by a person

Automated tests check these, but nobody has gone through them yet:

- The whole story, from start to end. Parts of the DOS version have been
  played. An Amiga copy has been started and looked at, not played through.
- Moving into the BattleTech folder: the Setup's move of an old default
  install, the first start's move of the original game's files, and the Mac
  app's move. Each was tested on stand-in copies, not yet on a player's
  computer.
- Your DOS saved games coming across. They were tested with stand-in saves,
  and with a save the rebuild made, placed in a copy as the original leaves
  its saves: it came across and loaded.
- Setting the game up on the launcher's screens, and its list of copies.
- The menu over the game on a real screen, and its keys on real keyboards. It
  was tested on hidden windows, with its keys sent by the tests.
- Updating from the menu has been tried on Windows (zip and installer) and on
  a Mac; on Linux it has not yet been tried with a real release.
- A long sitting with the saving and the faster menus of 1.0.1: scripted runs
  only.
- An Amiga copy's sounds. In a recorded test fight they come at the moments
  the DOS version's do, and they are louder. Please report anything that looks
  or sounds wrong.
- The window at odd sizes, in full screen, tiled, on a high-density display,
  and on Wayland and X11.
- The graphics driver restarting under the game, and the message windows.
- The Windows and Linux packages, which are built and smoke-tested
  automatically. A Windows whose own language is Japanese, Chinese or Korean
  hasn't been tried.

## Known differences with an Amiga copy

- The letters are the rebuild's own: no font was found in the Amiga game's files.
- Inside the cache the Amiga colours the whole screen differently. Here only
  the cache's map tiles have those colours; the frame, the text and the
  figures keep the usual ones.
- The menus' highlight bar and the boxes drawn over the map may have other
  colours than on an Amiga.
- Two sounds that the Amiga plays higher or lower at times are always played
  the same, and the sounds during the pictures of places aren't played.
- The title is silent: no title music was found in the Amiga version's files.
- Waits after sounds are the DOS version's.
- Saved games of the Amiga original aren't copied. They have another form, so
  don't put them where the rebuild's saves are.

## Other known limits

- If the graphics device can't be brought back, the picture stops and the game
  must be started again.
- A game saved inside the cache comes back without its 'Mechs. This is the
  original's bug, kept. Save before you go in.
- Commodore 64 and Apple II copies can't be played: their towns are their own.
- Three weapon sounds of the DOS version, and two moments at the start of its
  demo, haven't been compared with the original.
