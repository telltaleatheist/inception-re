Lines for the next release's notes (`chi-vX.Y.Z.md`, the version chosen then), from the setup kit's
update to its freeze of 2026-12-17. Fold them into "New in X.Y.Z" and remove this file.

- **A start screen at every start:** for a few seconds before the game, a black screen shows the keys
  that open the menu over the game (Shift+Alt+F1, Cmd+Shift+F1 on a Mac), with a light crossing them.
  The game waits behind it. Any key, click or pad button skips it.
- **Windows: an update from the menu waits for a file that is briefly in use** (by a virus scanner,
  say) instead of stopping, and the update's helper no longer holds any of the game's files open.
- **A disc image you pick (`.iso`, `.cue`, `.bin`, `.img`, `.nrg`) is now said to be a kind of file the
  game doesn't read,** instead of "no copy was found" in it (no image was ever read). To play from a
  CD image, open (mount) it and pick the game's folder on it. The program is a little smaller,
  without the disc-image reader.

After 1.4.0, from the kit's update to abe83a0 (the lines above were written before 1.4.0, which has the first two):

- **Setting the game up again from a download keeps what I find of yours in its folder:** a file you added stays
  where it was, and a game file you changed goes to a "kept files" folder beside the new ones. Before, they were
  deleted with the old copy.
- **On a Mac, an update keeps files you put inside the app** the same way.
- **A and B on a controller are the ones printed on it** in the setup and its menu, on a Nintendo controller too.
