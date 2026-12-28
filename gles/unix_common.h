// What Linux and macOS have in common: files, folders and other programs.
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

static int run_program(char* const argv[], int wait_for_it) {
    pid_t p = fork();
    if (p < 0) return 0;
    if (p == 0) {
        if (!wait_for_it && fork() > 0) _exit(0);
        execvp(argv[0], argv);
        _exit(127);
    }
    int status = 0;
    waitpid(p, &status, 0);
    return WIFEXITED(status) && WEXITSTATUS(status) != 127;
}

static char* copy_text(const char* s, size_t n) {
    char* out = (char*)malloc(n + 1);
    if (!out) abort();
    memcpy(out, s, n);
    out[n] = 0;
    return out;
}

// A path where `~` is the folder of the person.
static char* home_text(const char* s, size_t n) {
    char* p = copy_text(s, n);
    const char* home = getenv("HOME");
    if (p[0] != '~' || p[1] != '/' || !home) return p;
    char* out = (char*)malloc(strlen(home) + n + 1);
    if (!out) abort();
    strcpy(out, home);
    strcat(out, p + 1);
    free(p);
    return out;
}

// Programs that are open already look for a path in a folder of their own, so they get the whole one.
static char* whole_path(const char* s, size_t n) {
    char *p = copy_text(s, n), full[PATH_MAX];
    if (!realpath(p, full)) return p;
    free(p);
    return copy_text(full, strlen(full));
}

// Runs a program and keeps what it says; answers its size, or -1 when there is no such program.
static int64_t ask_program(char* const argv[], uint8_t* out, uint64_t cap) {
    int ends[2], status = 0;
    if (pipe(ends)) return -1;
    pid_t p = fork();
    if (p < 0) return -1;
    if (p == 0) {
        dup2(ends[1], 1);
        close(ends[0]);
        close(ends[1]);
        execvp(argv[0], argv);
        _exit(127);
    }
    close(ends[1]);
    uint64_t n = 0;
    for (;;) {
        char rest[512];
        ssize_t got = n < cap ? read(ends[0], out + n, cap - n) : read(ends[0], rest, sizeof(rest));
        if (got < 0 && errno == EINTR) continue;
        if (got <= 0) break;
        if (n < cap) n += (uint64_t)got;
    }
    close(ends[0]);
    while (waitpid(p, &status, 0) < 0 && errno == EINTR) {}
    if (!WIFEXITED(status) || WEXITSTATUS(status) == 127) return -1;
    if (WEXITSTATUS(status) != 0) return 0;
    while (n > 0 && (out[n - 1] == '\n' || out[n - 1] == '\r')) n--;
    return (int64_t)n;
}

int32_t gles_enter_folder(const char* path, size_t path_len) {
    char* p = copy_text(path, path_len);
    int ok = chdir(p) == 0;
    free(p);
    return ok;
}

void gles_rest(int64_t microseconds) {
    if (microseconds <= 0) return;
    struct timespec t = {(time_t)(microseconds / 1000000), (long)(microseconds % 1000000) * 1000};
    nanosleep(&t, NULL);
}

uint64_t gles_full_path(const char* path, size_t path_len, uint8_t* out, uint64_t cap) {
    char *p = copy_text(path, path_len), full[PATH_MAX];
    char* r = realpath(p, full);
    const char* s = r ? r : p;
    size_t n = strlen(s);
    if (n >= cap) n = 0;
    memcpy(out, s, n);
    free(p);
    return n;
}

// --- Programs that work without a window and answer with text ---------------------

static pid_t g_run_pid;
static int g_run_pipe = -1, g_run_code;
static char* g_run_text;
static size_t g_run_size, g_run_cap;

int32_t gles_run_start(const char* words, size_t len, const char* folder, size_t folder_len) {
    if (g_run_pid) return 0;
    static char text[65536], dir[4096];
    char* list[256];
    int n = 0, ends[2];
    if (len == 0 || len >= sizeof text || folder_len >= sizeof dir) return 0;
    memcpy(text, words, len);
    text[len] = 0;
    memcpy(dir, folder, folder_len);
    dir[folder_len] = 0;
    list[n++] = text;
    for (size_t i = 0; i < len; i++) if (text[i] == 31) { text[i] = 0; if (n < 255) list[n++] = text + i + 1; }
    list[n] = NULL;
    if (pipe(ends)) return 0;
    pid_t p = fork();
    if (p < 0) return 0;
    if (p == 0) {
        if (dir[0] && chdir(dir)) _exit(127);
        int nul = open("/dev/null", O_RDONLY);
        dup2(nul, 0); dup2(ends[1], 1); dup2(ends[1], 2);
        close(ends[0]); close(ends[1]);
        setenv("GIT_TERMINAL_PROMPT", "0", 1);
        setenv("GIT_EDITOR", "true", 1);
        execvp(list[0], list);
        _exit(127);
    }
    close(ends[1]);
    fcntl(ends[0], F_SETFL, O_NONBLOCK);
    g_run_pid = p;
    g_run_pipe = ends[0];
    g_run_size = 0;
    return 1;
}

int64_t gles_run_state(int32_t* code) {
    *code = 0;
    if (!g_run_pid) return -2;
    if (g_run_pipe >= 0) {
        for (;;) {
            if (g_run_size + 65536 > g_run_cap) {
                size_t cap = g_run_cap ? g_run_cap * 2 : 131072;
                char* more = realloc(g_run_text, cap);
                if (!more) break;
                g_run_text = more;
                g_run_cap = cap;
            }
            ssize_t n = read(g_run_pipe, g_run_text + g_run_size, 65536);
            if (n > 0) { g_run_size += (size_t)n; continue; }
            if (n < 0 && (errno == EAGAIN || errno == EINTR)) return -1;
            close(g_run_pipe);
            g_run_pipe = -1;
            break;
        }
        int status = 0;
        waitpid(g_run_pid, &status, 0);
        g_run_code = WIFEXITED(status) ? WEXITSTATUS(status) : 1;
    }
    *code = g_run_code;
    return (int64_t)g_run_size;
}

uint64_t gles_run_take(uint8_t* out, uint64_t cap) {
    uint64_t n = g_run_size < cap ? g_run_size : cap;
    if (n) memcpy(out, g_run_text, n);
    g_run_pid = 0;
    g_run_size = 0;
    return n;
}

int64_t gles_local_clock(void) {
    time_t now = time(NULL);
    struct tm here;
    localtime_r(&now, &here);
    return (int64_t)now + here.tm_gmtoff;
}

