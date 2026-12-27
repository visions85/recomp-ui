# Game files

Use `GameInfo.game_files` when one ROM is not enough: a title that needs several
cartridges, or a folder with another game's files. The dashboard then has a card
with one row for each: a mark, its name, the file in use and a Browse button. The
card takes the place of the single "Browse For ROM" button, and the game card says
how many are there.

The host supplies a `RecompLauncherCGameFiles` descriptor. It declares how many
rows there are (up to `RECOMP_LAUNCHER_MAX_GAME_FILES`) and the file-picker
patterns. The active `SystemProfile` includes `"files"` in `panels_dashboard`; the
NES profile does. A host that leaves `game_files` null sees no change.

- `get` fills a row: its label, the path in use, whether it is ok and why not
  (or, when it is, a short note drawn beside the path),
  whether Browse picks a folder, and whether it is the image PLAY starts (`boot`,
  one row). It is called for every row at launcher start and after each accepted
  pick, so one pick may complete others.
- `choose` receives a pick. Return zero to accept it: the host has checked it, uses
  it from now on and remembers it. Return nonzero with a UTF-8 error to refuse; the
  card shows the error and the row keeps what it had. It must not open dialogs. The
  path of an accepted `boot` row becomes the launcher's ROM.
- `locked` (optional) gives the reason why the files cannot be changed now, such as
  a game that has already loaded them. Browse is then disabled with that reason.
- `hint` (optional) is a line above the rows while one is missing.

PLAY and NETPLAY wait until every row is ok. The remembered `rom.cfg` path is not
used: the host decides where the image comes from.

Descriptors, strings and callback context are borrowed throughout the launcher
call. `tests/launcher_game_files_test.c` runs the model with such a host.
