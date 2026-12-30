# Update check

Use `GameInfo.update_check` when the title can find out that a newer release of
itself is there. The dashboard then has one line above its cards, "Version 1.2.4 is
out. You have 1.2.3.", with a button that opens the page to get it from. The
launcher makes no request and downloads nothing: the host looks, the player decides.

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
  updates" box to the Settings page. The host remembers it.

The line stays away while a game is running. "You have" needs the host's version
(`recomp_launcher_set_game_version`). When no browser opens, the line shows the
address instead. `launcher_cover_fetch_curl` in `launcher_cover.h` gets one https
address with the system's curl, off the UI thread.

The descriptor, its strings and its context are borrowed throughout the launcher call.
