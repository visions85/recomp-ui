/* A file posted with the system's curl (launcher_cover_send_curl), and a large
 * one fetched with it (launcher_cover_download_curl).
 *
 * No request leaves this test: it starts itself in curl's place. That copy
 * checks the arguments it got, reads the file they name, and writes the
 * answer and the status the way curl does. The folder has letters that no
 * single old Windows code page holds. argv[1]: where to make it.
 */
#include "launcher_cover.c"

#ifdef _WIN32
#include <direct.h>
#else
#include <sys/stat.h>
#include <unistd.h>
#endif

#define URL "https://reports.example.org/v1/report"
#define TYPE "Content-Type: application/zip"
#define FOLDER "send J\xC3\xB6rg \xE3\x83\x9C\xE3\x83\xA0 {1-2} [x]"

static int fails;
static void expect(int cond, const char* what) {
    if (cond) { printf("ok: %s\n", what); return; }
    fprintf(stderr, "FAIL: %s\n", what);
    ++fails;
}

static FILE* open_utf8(const char* path, const char* mode) {
#ifdef _WIN32
    wchar_t wide[2048], wmode[8];
    MultiByteToWideChar(CP_UTF8, 0, path, -1, wide, 2048);
    MultiByteToWideChar(CP_UTF8, 0, mode, -1, wmode, 8);
    return _wfopen(wide, wmode);
#else
    return fopen(path, mode);
#endif
}
static size_t get(const char* path, char* out, size_t cap) {
    FILE* f = open_utf8(path, "rb");
    const size_t n = f ? fread(out, 1, cap - 1, f) : 0;
    if (f) fclose(f);
    out[n] = '\0';
    return n;
}
static void put(const char* path, const char* text) {
    FILE* f = open_utf8(path, "wb");
    if (f) { fwrite(text, 1, strlen(text), f); fclose(f); }
}

/* ---- in curl's place ---- */

static const char* after(int argc, char** argv, const char* name) {
    int i;
    for (i = 1; i + 1 < argc; ++i)
        if (!strcmp(argv[i], name)) return argv[i + 1];
    return "";
}
static int has(int argc, char** argv, const char* arg) {
    int i;
    for (i = 1; i < argc; ++i)
        if (!strcmp(argv[i], arg)) return 1;
    return 0;
}
#define GET "https://files.example.org/v1.2.3/title-1.2.3.zip"
#define NEAR "http://127.0.0.1:8123/v1.2.3/"
static int as_curl_get(int argc, char** argv) {
    const char* url = argv[argc - 1];
    const char* out = after(argc, argv, "-o");
    const int near_by = !strncmp(url, "http://", 7);
    if (strcmp(after(argc, argv, "--proto"), near_by ? "=http" : "=https") || has(argc, argv, "-L") == near_by ||
        strcmp(after(argc, argv, "--max-time"), "3600") ||
        (!near_by && (strcmp(after(argc, argv, "--proto-redir"), "=https") ||
                      strcmp(after(argc, argv, "--speed-time"), "30") || strcmp(after(argc, argv, "--speed-limit"), "1000"))))
        return 3;
#ifdef _WIN32
    if (strpbrk(out, "\\/:")) return 4;
#endif
    if (strstr(url, "silence")) return 7;
    put(out, "the file");
    if (strstr(url, "slow")) {
        fflush(stdout);
#ifdef _WIN32
        Sleep(60000);
#else
        sleep(60);
#endif
    }
    fputs(strstr(url, "missing") ? "404" : "200", stdout);
    return 0;
}
static int asked, stop_after;
static int stop(void* ctx) { (void)ctx; return ++asked > stop_after; }
static int as_curl(int argc, char** argv) {
    char body[256];
    const char* data = after(argc, argv, "--data-binary");
    if (!data[0]) return as_curl_get(argc, argv);
    if (strcmp(argv[argc - 1], URL) || data[0] != '@' || !has(argc, argv, TYPE) || !has(argc, argv, "Expect:") ||
        has(argc, argv, "-L") || strcmp(after(argc, argv, "--proto"), "=https") ||
        strcmp(after(argc, argv, "--max-time"), "900"))
        return 3;
#ifdef _WIN32
    /* plain names, in the folder it was started in */
    if (strpbrk(data, "\\/:") || strpbrk(after(argc, argv, "-o"), "\\/:")) return 4;
#endif
    get(data + 1, body, sizeof(body));
    if (!strcmp(body, "silence")) return 7;            /* as curl without a network */
    put(after(argc, argv, "-o"), !strcmp(body, "PK a report") ? "20261230-1\n" : "too many\n");
    fputs(!strcmp(body, "PK a report") ? "200" : "429", stdout);
    fputs("a message", stderr);
    return 0;
}

int main(int argc, char** argv) {
    char dir[900], file[1000], answer[1000], code[1010], text[64];
    cover_tool_char self[COVER_TOOL_CAP];

    if (argc > 2) return as_curl(argc, argv);
    snprintf(dir, sizeof(dir), "%s/%s", argc > 1 ? argv[1] : ".", FOLDER);
    snprintf(file, sizeof(file), "%s/upload.tmp", dir);
    snprintf(answer, sizeof(answer), "%s/upload.answer", dir);
    snprintf(code, sizeof(code), "%s.code", answer);
#ifdef _WIN32
    {
        wchar_t wide[1000];
        MultiByteToWideChar(CP_UTF8, 0, dir, -1, wide, 1000);
        _wmkdir(wide);
        GetModuleFileNameW(NULL, self, COVER_TOOL_CAP);
    }
#else
    mkdir(dir, 0700);
    snprintf(self, sizeof(self), "%s", argv[0]);
#endif

    put(file, "PK a report");
    expect(cover_send_with(self, URL, file, TYPE, answer) == 200, "a kept file is status 200");
    get(answer, text, sizeof(text));
    expect(!strcmp(text, "20261230-1\n"), "the answer is in its file");
    expect(open_utf8(code, "rb") == NULL, "the status file is gone");
    put(file, "another");
    expect(cover_send_with(self, URL, file, TYPE, answer) == 429, "a refusal is its status");
    put(file, "silence");
    expect(cover_send_with(self, URL, file, TYPE, answer) == 0, "no answer is 0");
    expect(cover_send_with(self, "http://reports.example.org/", file, TYPE, answer) == 0 &&
               cover_send_with(self, URL "?a=b", file, TYPE, answer) == 0 &&
               cover_send_with(self, URL, "", TYPE, answer) == 0 && cover_send_with(self, URL, file, TYPE, NULL) == 0,
           "only a plain https address, a file and a place for the answer");
#ifndef _WIN32
    expect(cover_send_with("/nonexistent/curl", URL, file, TYPE, answer) == 0, "a curl that does not start is 0");
#endif

    stop_after = 1 << 30;
    expect(cover_download_with(self, GET, answer, stop, NULL) == 0, "a download arrives");
    get(answer, text, sizeof(text));
    expect(!strcmp(text, "the file") && open_utf8(code, "rb") == NULL, "it is in its file, the status file is gone");
    expect(cover_download_with(self, NEAR "title.zip", answer, NULL, NULL) == 0, "from this computer too");
    expect(cover_download_with(self, NEAR "missing", answer, NULL, NULL) == 1 && open_utf8(answer, "rb") == NULL,
           "a file the server does not have is 1 and leaves none");
    expect(cover_download_with(self, NEAR "silence", answer, NULL, NULL) == 2, "no answer is 2");
    asked = 0;
    stop_after = 5;
    expect(cover_download_with(self, NEAR "slow", answer, stop, NULL) == 2 && asked == 6 && open_utf8(answer, "rb") == NULL,
           "a stop ends it and leaves no piece");
    expect(cover_download_with(self, "http://files.example.org/a", answer, NULL, NULL) == 2 &&
               cover_download_with(self, "http://127.0.0.1:80@example.org/a", answer, NULL, NULL) == 2 &&
               cover_download_with(self, "http://127.0.0.1:/a", answer, NULL, NULL) == 2 &&
               cover_download_with(self, GET "?a=b", answer, NULL, NULL) == 2 && cover_download_with(self, GET, "", NULL, NULL) == 2,
           "only a plain https address or one of this computer, and a place for it");
    if (fails) { fprintf(stderr, "%d failure(s)\n", fails); return 1; }
    printf("launcher_cover_send_test: all checks passed\n");
    return 0;
}
