# Update check

Use `GameInfo.update_check` when the title can find out that a newer release of
itself is there. The dashboard then has one line above its cards, "Version 1.2.4 is
out. You have 1.2.3.", with a button that opens the page to get it from. The
launcher makes no request and downloads nothing: the host looks, the player decides.
A host that can put the new version in place itself adds "Update now" (below).

The host supplies a `RecompLauncherCUpdateCheck` descriptor. A host that leaves
`update_check` null sees no change.

- `newer` returns the newer version, or NULL while there is nothing to tell. It is
  called every frame the dashboard shows, on the UI thread, so it must not wait: the
  first call may start a worker thread, later ones read its answer. Return NULL for a
  version the player skipped, and while the check is switched off.
- `page_url` is the page to open. Keep it a fixed address of the host's own; do not
  build it from what the network answered.
- `note` (optional) is a few words after the line. It is left out in a narrow window.
- `skip` (optional) adds the "Skip this version" button. The host remembers it.
- `enabled_get` and `enabled_set` (optional, both or neither) add a "Check for
  updates" box to the Settings page. The host remembers it. `enabled_note` (optional)
  is the box's tooltip, for a host that looks or tells at another moment than when the
  launcher opens.

The line stays away while a game is running. "You have" needs the host's version
(`recomp_launcher_set_game_version`). When no browser opens, the line shows the
address instead. `launcher_cover_fetch_curl` in `launcher_cover.h` gets one https
address with the system's curl, off the UI thread.

## Update now

`can_install`, `install` and `status` go together; `stop` is optional.
`RECOMP_LAUNCHER_HAS_UPDATE_INSTALL` tells whether this launcher has them.

- `can_install` returns 1 when the host can replace this very copy with the newer
  version. The line then has "Update now" and "What's new" (the page) in place of
  "Download page". Return 0 for a build of the player's own, a folder that cannot be
  written, or a system the release has no file for: the line is as before.
- `install` starts it, on a thread of the host's, and returns at once. It is called
  only when the player pressed the button.
- `status` is read every frame, on the UI thread:
  - `BUSY`: `text` stands in the line and `fraction` fills it. PLAY and NETPLAY wait.
    With `can_stop` there is a "Stop" button.
  - `FAILED`: `text` says why, beside "Try again" and "Download page".
  - `CLOSE`: the launcher closes, as by its window's close box, and returns to the
    host, which saves the settings and starts the new version.
  - `DONE`: the first start of the new version. `text` says so, beside "What's new".
  - `IDLE`: nothing runs.

The host checks what it downloads and keeps the old version whole until the new one is
in place. `launcher_cover_download_curl` in `launcher_cover.h` gets a large file with
the system's curl, can be stopped, and gives up on a connection that stands still.

The descriptor, its strings and its context are borrowed throughout the launcher call.
