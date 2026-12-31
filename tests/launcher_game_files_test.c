/* Game files (GameInfo.game_files): the rows a title lists, PLAY waiting for all
 * of them, a pick accepted or refused by the host, the boot row becoming the ROM,
 * and the remembered rom.cfg path left alone.
 *
 * Includes the model translation unit (like launcher_host_card_test.c) to run
 * the production model. */
#include "launcher_model.c"
#include "launcher_profile.h"

#include <stdio.h>
#include <string.h>

void launcher_binds_set_zapper(int a, int b) { (void)a; (void)b; }

static int fails;
static void expect(int cond, const char* what) {
    if (cond) { printf("ok: %s\n", what); return; }
    fprintf(stderr, "FAIL: %s\n", what);
    ++fails;
}

/* Row 0 a file, row 1 the image PLAY starts, row 2 a folder. Picking "both" for
 * row 0 completes row 2 as well. */
static char paths[3][1024];
static int extra;                /* row 2 is optional */
static const char* lock_reason;
static int choose_calls;
static int get(void* ctx, int i, RecompLauncherCGameFile* out) {
    (void)ctx;
    snprintf(out->label, sizeof(out->label), "Game %d", i + 1);
    snprintf(out->path, sizeof(out->path), "%s", paths[i]);
    out->ok = paths[i][0] != 0;
    out->boot = i == 1;
    out->folder = i == 2;
    out->optional = i == 2 && extra;
    if (!out->ok) memset(out->status, 'x', sizeof(out->status));   /* unterminated on purpose */
    return 0;
}
static int choose(void* ctx, int i, const char* path, char* error, size_t cap) {
    (void)ctx;
    ++choose_calls;
    if (strstr(path, "silent")) return 1;
    if (strstr(path, "wrong")) { snprintf(error, cap, "Another game."); return 1; }
    snprintf(paths[i], sizeof(paths[i]), "%s", path);
    if (strstr(path, "both")) snprintf(paths[2], sizeof(paths[2]), "/both");
    return 0;
}
static const char* locked(void* ctx) { (void)ctx; return lock_reason; }

/* Two choices, the second locked at will. */
static int chosen[2] = {0, 7}, sets;
static const char* choice_lock;
static int choice_get(void* ctx, int i) { (void)ctx; return chosen[i]; }
static void choice_set(void* ctx, int i, int v) { (void)ctx; chosen[i] = v; ++sets; }
static const char* choice_locked(void* ctx, int i) { (void)ctx; return i == 1 ? choice_lock : NULL; }

/* The host's update (GameInfo.update_check): PLAY waits while it runs. */
static int update_state;
static const char* newer(void* ctx) { (void)ctx; return "1.2.4"; }
static int can_install(void* ctx, const char* version) { (void)ctx; (void)version; return 1; }
static void install(void* ctx, const char* version) { (void)ctx; (void)version; }
static void status(void* ctx, RecompLauncherCUpdateStatus* out) { (void)ctx; out->state = update_state; out->text = "."; }

static LauncherModel m;
int main(void) {
    static const char* const patterns[] = { "*.nes" };
    RecompLauncherCGameFiles files = { .count = 3, .patterns = patterns, .pattern_count = 1, .get = get, .choose = choose, .locked = locked };
    RecompLauncherCGameInfo game;
    RecompLauncherCSettings settings;
    memset(&game, 0, sizeof(game));
    memset(&settings, 0, sizeof(settings));
    game.name = "Game files test";

    launcher_model_init(&m, &settings, &game, NULL);
    expect(launcher_model_game_file_count(&m) == 0 && launcher_model_game_files_missing(&m) == 0, "no list: no rows, nothing missing");
    expect(!launcher_model_choose_game_file(&m, 0, "/a"), "no list: no pick");

    FILE* f = fopen("rom.cfg", "w");                 /* an earlier version of the title remembered a ROM here */
    if (f) { fputs("old-rom.nes\n", f); fclose(f); }
    f = fopen("old-rom.nes", "w");
    if (f) { fputs("x", f); fclose(f); }
    launcher_model_init(&m, &settings, &game, NULL);
    expect(strstr(m.rom_full, "old-rom") != NULL, "no list: the remembered ROM is used");
    game.game_files = &files;
    launcher_model_init(&m, &settings, &game, NULL);
    remove("rom.cfg"); remove("old-rom.nes");
    expect(launcher_model_game_file_count(&m) == 3, "three rows");
    expect(launcher_model_game_files_missing(&m) == 3 && !launcher_model_can_launch(&m), "all missing: PLAY waits");
    expect(!strstr(m.rom_full, "old"), "the remembered ROM is not used");
    expect(strlen(m.game_file[0].status) == sizeof(m.game_file[0].status) - 1, "a long status is cut");
    extra = 1;
    launcher_model_refresh_game_files(&m);
    expect(launcher_model_game_files_missing(&m) == 2 && launcher_model_game_files_needed(&m) == 2 && !m.game_file[2].ok, "an optional row is not missing");
    snprintf(paths[0], sizeof(paths[0]), "/a"); snprintf(paths[1], sizeof(paths[1]), "/b");
    launcher_model_refresh_game_files(&m);
    expect(launcher_model_game_files_missing(&m) == 0 && !m.game_file[2].ok, "PLAY does not wait for the optional row");
    paths[0][0] = paths[1][0] = 0; extra = 0;
    launcher_model_refresh_game_files(&m);
    expect(launcher_model_game_files_missing(&m) == 3 && launcher_model_game_files_needed(&m) == 3, "all three needed again");
    expect(!strcmp(m.game_file[2].label, "Game 3") && m.game_file[2].folder && m.game_file[1].boot, "row facts");

    expect(!launcher_model_choose_game_file(&m, 0, "/wrong") && !strcmp(m.game_file_error, "Another game."), "a refusal says why");
    expect(!m.game_file[0].ok && !m.game_file[0].path[0], "a refusal changes no row");
    expect(!launcher_model_choose_game_file(&m, 0, "/silent") && m.game_file_error[0], "a refusal without words has some");
    expect(!launcher_model_choose_game_file(&m, 3, "/a") && !launcher_model_choose_game_file(&m, -1, "/a") && !launcher_model_choose_game_file(&m, 0, ""), "no such row, no path");

    expect(launcher_model_choose_game_file(&m, 0, "/both.nes") && !m.game_file_error[0], "an accepted pick clears the error");
    expect(launcher_model_game_files_missing(&m) == 1 && m.game_file[0].ok && m.game_file[2].ok, "one pick can complete another row");
    expect(!strstr(m.rom_full, "both"), "only the boot row is the ROM");
    expect(launcher_model_choose_game_file(&m, 1, "/boot.nes") && !strcmp(m.rom_full, "/boot.nes"), "the boot row's file is the ROM");
    expect(launcher_model_game_files_missing(&m) == 0, "nothing missing");

    static RecompLauncherCUpdateCheck update = { .newer = newer, .page_url = "https://example.org/", .can_install = can_install, .install = install };
    m.setup_bios_ok = true; m.rom_present = true; snprintf(m.rom_size, sizeof(m.rom_size), "1 KB");
    const bool ready = launcher_model_can_launch(&m);
    m.update_check = &update;
    update_state = RECOMP_LAUNCHER_UPDATE_BUSY;
    expect(ready && launcher_model_can_launch(&m), "an update check that cannot install blocks nothing");
    update.status = status;
    expect(launcher_model_update_blocks_play(&m) && !launcher_model_can_launch(&m), "an update runs: PLAY waits");
    update_state = RECOMP_LAUNCHER_UPDATE_CLOSE;
    expect(!launcher_model_can_launch(&m), "the new version is in place: PLAY waits");
    m.in_session = true;
    expect(!launcher_model_update_blocks_play(&m), "a running game knows of no update");
    m.in_session = false;
    update_state = RECOMP_LAUNCHER_UPDATE_FAILED;
    expect(launcher_model_can_launch(&m), "it failed: PLAY is back");
    update_state = RECOMP_LAUNCHER_UPDATE_DONE;
    expect(launcher_model_can_launch(&m), "the first start of a new version plays");
    m.update_check = NULL;

    static char longest[1100];
    memset(longest, 'a', sizeof(longest) - 1);
    int before = choose_calls;
    expect(!launcher_model_choose_game_file(&m, 0, longest) && choose_calls == before && m.game_file_error[0], "a path too long never reaches the host");
    longest[600] = 0;
    expect(!launcher_model_choose_game_file(&m, 1, longest) && choose_calls == before, "nor does one the ROM's own field cannot hold");
    lock_reason = "In use.";
    expect(!launcher_model_choose_game_file(&m, 0, "/a") && choose_calls == before && !strcmp(m.game_file_error, "In use."), "locked: the reason, no pick");

    static const char* const values[] = { "A", "B" };
    static const RecompLauncherCGameChoice choices[] = { { "One", values, 2, NULL }, { "Two", values, 2, "Tip" } };
    expect(launcher_model_game_choice_count(&m) == 0 && !launcher_model_choose_game_choice(&m, 0, 1), "no choices");
    files.choices = choices; files.choice_count = 2; files.choice_get = choice_get;
    expect(launcher_model_game_choice_count(&m) == 0, "choices without a way to set them are none");
    files.choice_set = choice_set;
    expect(launcher_model_game_choice_count(&m) == 2 && launcher_model_game_choice(&m, 1) == 0, "two choices; a value that is not there is the first");
    expect(!launcher_model_choose_game_choice(&m, 0, 0) && !launcher_model_choose_game_choice(&m, 0, 2) && !launcher_model_choose_game_choice(&m, 2, 1) && !sets, "the same value, no such value, no such choice");
    expect(launcher_model_choose_game_choice(&m, 0, 1) && sets == 1 && launcher_model_game_choice(&m, 0) == 1, "a choice reaches the host");
    files.choice_locked = choice_locked; choice_lock = "Not now.";
    expect(!launcher_model_choose_game_choice(&m, 1, 1) && sets == 1 && !strcmp(launcher_model_game_choice_locked(&m, 1), "Not now.") && !launcher_model_game_choice_locked(&m, 0), "a locked choice stays");
    printf(fails ? "%d failed\n" : "all passed\n", fails);
    return fails != 0;
}
