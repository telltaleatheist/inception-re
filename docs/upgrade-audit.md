# Upgrade audit: a player's data and our old copies (Inception Rebuild)

What an upgrade to 1.2.0 does with everything a player has from 1.0.0 to 1.1.3. No player loses a save; no old copy
of ours is left where we can tell it is ours; when in doubt, the data is kept.

## 1. Where a player's data lives

The player's folder is `BattleTech/Inception Rebuild` in SDL's per-user folder (src/setup/setup.h), in every release:
`%APPDATA%\BattleTech\Inception Rebuild\`, `~/Library/Application Support/BattleTech/Inception Rebuild/`,
`~/.local/share/BattleTech/Inception Rebuild/`. It holds:

- **saves:** `Game1` to `Game6` (or the folder `--save-dir` names);
- **settings and keys:** `settings.ini` (`game_folder=` names the copy in use);
- **the import:** the text, font, rules and tables read once from the player's `BTECH.EXE`, made again from whichever
  copy is in use;
- **the log:** `chi.log`;
- **up to 1.1.3:** the setup's copy of the game, `install/`.

Folders renamed or moved:

- Earlier names, `inception-re` and `crescent-hawks-rebuild` (each straight in the per-user base), are renamed to
  the current one once (`settle_user_folder`), and `settings.ini`'s `game_folder` is pointed at the same place in it.
- 1.0.0 on Windows, for a user name outside the system's code page, kept the player's folder under a misread name
  (src/setup/old_names.h).
- 1.2.0 moves the setup's `install/` from the player's folder into the game's folder, once, while it is in use and
  marked (`inception-install.txt`).

**The original's own saves.** The DOS game writes `Game1` to `Game6` beside `BTECH.EXE`, in the format the rebuild
reads (docs/formats/save.md); 1.03 ships none, so every one in a copy is the player's. Until 1.2.0 none was read:
the rebuild reads saves only from the player's folder. They sat in the player's own copy, or in `install/` when the
setup copied a DOS folder there (the kit's copy takes the whole folder).

The game writes nothing in a copy: every write is in the player's folder.

## 2. Install kinds

Saves are in the player's folder in every row, and no install, update or uninstall touches it. The update's backup
copies `Game1` to `Game6` and `settings.ini` first (`update_keep`).

| Install kind | Where the new copy lands | Our old copy removed? |
| --- | --- | --- |
| Setup 1.0.x–1.1.x, for every user, `%ProgramFiles%\Inception Rebuild` | By hand: `%ProgramFiles%\BattleTech\Inception Rebuild`, still for every user. By an earlier in-game update (no `/DIR`): in place; 1.2.0's own update moves it later (`old_defaults`, `setup_move_dir`). | Yes, by its record (`RemoveOldCopy`), under the one AppId. Files a player added stay. |
| Setup in a chosen folder | The same folder. | Inno's own files only. |
| zip, tar.gz | In place, by the folder update; `install/` and the marks stay. The update refuses a folder holding files its record doesn't name. | A player's own unzip of an older zip has no mark and stays: the notes say so. |
| Mac app (dmg, flat) | In place, by the in-game update; at the next plain start it moves into `/Applications/BattleTech/Inception Rebuild/`. | Moved, not copied. A player who drags a new app in beside the old one keeps both (gap 3: kit). |
| AppImage | The file replaced in place. | The one replaced. |
| Launcher-installed | The launcher's. | The launcher's. |

## 3. Gaps

1. **The original's saves were never brought across (fixed).** A player's DOS saves stayed in their copy or in
   `install/`, never showed in the game, and in `install/` a repick, a launcher's setup or the uninstaller's "also
   remove the copy" could take them away. From 1.2.0, `setup::bring_saves` (src/setup/setup.h) copies each one into
   the player's folder:
   - at every start, from the copy `settings.ini` names and from the setup's old `install/`, before that start's
     setup can replace a copy; and again for the copy the start plays;
   - only a slot the player's folder lacks, and only a saved game (3913 bytes, the format's mark first);
   - written beside as `GameN.part`, checked byte for byte, then renamed into place;
   - never over a save there (a different one is kept, said in the log), never removed from the copy;
   - a log line for each: copied, kept, or failed (tried again at the next start).
2. **1.0.0's saves under a misread folder name were only told, not moved (fixed).** The player was asked to copy
   `Game1` to `Game6` by hand. They are now brought across the same way, once, and told; the old folder is left as
   it was.
3. **A Mac app left beside a dragged-in new one (open, kit).** As in the MechWarrior 1 Rebuild's audit, gap 2.
4. **Checked, no gap:** an update or reinstall never writes over a save. The game never writes into a copy, the
   folder update keeps `install/` whole, and a new setup goes only into a new folder or replaces our own marked one.

## The MW3 audit's checks

1. **Files made from the original, following it: not applicable.** The import lives in the player's folder and is
   made again from whichever copy is in use.
2. **Folders written inside an all-users `{app}`: done.** Only `install/`, which the setup writes (users-modify).
   The game writes nothing there.
3. **The update's backup: done.** The six saves and `settings.ini`, which holds the settings and keys.
4. **Old defaults: done.** `old_defaults` names `{autopf}\Inception Rebuild`; `RemoveOldCopy` by record, one AppId.
5. **Player-placed files: done.** Their own copy (a folder, or an Amiga disk image) is read in place, never moved and
   never deleted.
6. **The DOS saves: found and fixed (gap 1).** Nothing writes the original's files over a save, but a repick, a
   launcher's setup or the uninstaller could take away a copy holding them; they are now brought across first.
   Not covered: an Amiga original's own saves on its disk image, which stay as they are.

## 4. Tests

- `setup` (tests/setup_test.cpp, `brought_saves`), on stand-in saves: two copied byte for byte (one in another
  case); a wrong size, no mark and a seventh slot left out; never over the player's save; no `.part` left; the copy
  as it was; a second start copies nothing; the saves' own folder, nothing.
- `rendertests` (tests/test_start.cpp, `left_saves_are_brought_and_told_once`): 1.0.0's saves under the misread name
  copied into the player's folder and told once, the old folder as it was; nothing off a Windows whose page differs.
- Breaks: writing over a save fails 3 checks; telling without bringing fails 3.
- The real program: a save made by the program, put in a copy of the 1.03 files (linked) as the original would
  leave it, comes across at a start with its log line, loads, and is saved over in the player's folder; the copy's
  own stays as it was.
- At the gate: each kind's upgrade from 1.1.3 with a real save.
