// A window, the keyboard, the mouse and gamepads on macOS, through SDL3. The picture inside is made
// by ANGLE with Metal. Every function has the same name as in win32_window.c.
#define SDL_MAIN_HANDLED
#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#ifdef __APPLE__
#include <mach-o/dyld.h>
#endif
#include <dirent.h>

#include "unix_common.h"

typedef struct GlesWindow {
    SDL_Window* win;
    SDL_MetalView view;
    int closed, resized, captured;
    int mouse_x, mouse_y;
    int mouse_buttons[3];
    float wheel;
    unsigned char keys[256], key_taps[256], mouse_taps[3];
    double moved_x, moved_y;
    uint16_t typed[512];
    int typed_count;
    // Files that were dropped here, one path after another.
    char* files;
    size_t files_at, files_end;
} GlesWindow;

static int start_sdl(void) {
    static int ready;
    if (ready) return 1;
    SDL_SetMainReady();
    SDL_SetHint(SDL_HINT_MOUSE_FOCUS_CLICKTHROUGH, "1");
    SDL_SetHint(SDL_HINT_VIDEO_ALLOW_SCREENSAVER, "1");
    ready = SDL_Init(SDL_INIT_VIDEO);
    if (!ready) fprintf(stderr, "SDL: %s\n", SDL_GetError());
    return ready;
}

uint64_t gles_native_display(void) { return 0; }
int32_t gles_native_visual(void) { return 0; }
// Two instead of one: ANGLE stands on Metal here.
int32_t gles_bring_vulkan(void) { return 2; }

int32_t gles_fast_adapter(int32_t* high, int32_t* low) {
    *high = *low = 0;
    return 0;
}

uint64_t gles_window_create(const char* title, size_t title_len, uint32_t width, uint32_t height, uint32_t resizable) {
    if (!start_sdl()) return 0;
    GlesWindow* w = (GlesWindow*)calloc(1, sizeof(GlesWindow));
    if (!w) return 0;
    char* name = copy_text(title, title_len);
    w->win = SDL_CreateWindow(name, (int)(width < 16 ? 16 : width), (int)(height < 16 ? 16 : height), SDL_WINDOW_METAL | (resizable ? SDL_WINDOW_RESIZABLE : 0));
    free(name);
    if (w->win) w->view = SDL_Metal_CreateView(w->win);
    if (!w->view) {
        fprintf(stderr, "SDL: %s\n", SDL_GetError());
        if (w->win) SDL_DestroyWindow(w->win);
        free(w);
        return 0;
    }
    SDL_StartTextInput(w->win);
    SDL_RaiseWindow(w->win);
    return (uint64_t)(uintptr_t)w;
}

#define W GlesWindow* w = (GlesWindow*)(uintptr_t)handle

// ANGLE draws into a layer.
uint64_t gles_window_hwnd(uint64_t handle) { W; return w ? (uint64_t)(uintptr_t)SDL_Metal_GetLayer(w->view) : 0; }

static int side(uint64_t handle, int tall) {
    W;
    int a = 0, b = 0;
    if (w) SDL_GetWindowSizeInPixels(w->win, &a, &b);
    return tall ? b : a;
}
int32_t gles_window_width(uint64_t handle) { return side(handle, 0); }
int32_t gles_window_height(uint64_t handle) { return side(handle, 1); }

// The numbers Windows gives to keys; the engine knows only these.
static int key_number(SDL_Scancode code, SDL_Keycode key) {
    if (key >= 'a' && key <= 'z') return (int)key - 'a' + 'A';
    if (code >= SDL_SCANCODE_A && code <= SDL_SCANCODE_Z) return 'A' + (int)(code - SDL_SCANCODE_A);
    if (code >= SDL_SCANCODE_1 && code <= SDL_SCANCODE_9) return '1' + (int)(code - SDL_SCANCODE_1);
    if (code >= SDL_SCANCODE_F1 && code <= SDL_SCANCODE_F12) return 112 + (int)(code - SDL_SCANCODE_F1);
    if (code >= SDL_SCANCODE_KP_1 && code <= SDL_SCANCODE_KP_9) return 97 + (int)(code - SDL_SCANCODE_KP_1);
    switch (code) {
    case SDL_SCANCODE_0: return '0';
    case SDL_SCANCODE_KP_0: return 96;
    case SDL_SCANCODE_KP_PERIOD: return 110;
    case SDL_SCANCODE_KP_MULTIPLY: return 106;
    case SDL_SCANCODE_KP_PLUS: return 107;
    case SDL_SCANCODE_KP_MINUS: return 109;
    case SDL_SCANCODE_KP_DIVIDE: return 111;
    case SDL_SCANCODE_RETURN: case SDL_SCANCODE_KP_ENTER: return 13;
    case SDL_SCANCODE_ESCAPE: return 27;
    case SDL_SCANCODE_SPACE: return 32;
    case SDL_SCANCODE_TAB: return 9;
    case SDL_SCANCODE_BACKSPACE: return 8;
    case SDL_SCANCODE_LSHIFT: return 160;
    case SDL_SCANCODE_RSHIFT: return 161;
    // Command is Control: Cmd+S, Cmd+C and Cmd+Z do what people of a Mac expect.
    case SDL_SCANCODE_LCTRL: case SDL_SCANCODE_LGUI: return 162;
    case SDL_SCANCODE_RCTRL: case SDL_SCANCODE_RGUI: return 163;
    case SDL_SCANCODE_LALT: return 164;
    case SDL_SCANCODE_RALT: return 165;
    case SDL_SCANCODE_LEFT: return 37;
    case SDL_SCANCODE_UP: return 38;
    case SDL_SCANCODE_RIGHT: return 39;
    case SDL_SCANCODE_DOWN: return 40;
    case SDL_SCANCODE_PAGEUP: return 33;
    case SDL_SCANCODE_PAGEDOWN: return 34;
    case SDL_SCANCODE_END: return 35;
    case SDL_SCANCODE_HOME: return 36;
    case SDL_SCANCODE_INSERT: return 45;
    case SDL_SCANCODE_DELETE: return 46;
    case SDL_SCANCODE_CAPSLOCK: return 20;
    case SDL_SCANCODE_PAUSE: return 19;
    case SDL_SCANCODE_SEMICOLON: return 186;
    case SDL_SCANCODE_EQUALS: return 187;
    case SDL_SCANCODE_COMMA: return 188;
    case SDL_SCANCODE_MINUS: return 189;
    case SDL_SCANCODE_PERIOD: return 190;
    case SDL_SCANCODE_SLASH: return 191;
    case SDL_SCANCODE_GRAVE: return 192;
    case SDL_SCANCODE_LEFTBRACKET: return 219;
    case SDL_SCANCODE_BACKSLASH: return 220;
    case SDL_SCANCODE_RIGHTBRACKET: return 221;
    case SDL_SCANCODE_APOSTROPHE: return 222;
    default: return 0;
    }
}

static void set_key(GlesWindow* w, int k, int down) {
    if (k <= 0 || k > 255) return;
    w->keys[k] = (unsigned char)down;
    if (down) w->key_taps[k] = 1;
    // Both sides also count as one key.
    if (k >= 160 && k <= 165) {
        int one = 16 + (k - 160) / 2;
        w->keys[one] = w->keys[k] || w->keys[k ^ 1];
        if (down) w->key_taps[one] = 1;
    }
}

static void type_unit(GlesWindow* w, unsigned u) {
    if (w->typed_count < 512) w->typed[w->typed_count++] = (uint16_t)u;
}

static void type_text(GlesWindow* w, const char* s) {
    while (*s) {
        unsigned c = (unsigned char)*s, more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        if (more) c &= 0x3Fu >> more;
        for (s++; more > 0 && *s; more--, s++) c = c << 6 | ((unsigned char)*s & 0x3Fu);
        if (c < 32) c = 32;
        if (c >= 0x10000) {
            type_unit(w, 0xD800 + ((c - 0x10000) >> 10));
            type_unit(w, 0xDC00 + ((c - 0x10000) & 0x3FF));
        } else {
            type_unit(w, c);
        }
    }
}

static void press(GlesWindow* w, const SDL_KeyboardEvent* e) {
    int k = key_number(e->scancode, e->key), control = (e->mod & (SDL_KMOD_CTRL | SDL_KMOD_GUI)) != 0;
    // Laptops have one key for both kinds of erasing.
    if (k == 8) set_key(w, 46, e->down);
    set_key(w, k, e->down);
    if (!e->down) return;
    if (k == 13 || k == 27 || k == 9) type_unit(w, (unsigned)k);
    if (k == 8) type_unit(w, control || (e->mod & SDL_KMOD_ALT) ? 127 : 8);
    if (k == 'V' && control) {
        char* t = SDL_GetClipboardText();
        if (t) type_text(w, t);
        SDL_free(t);
    }
}

static void handle_event(GlesWindow* w, const SDL_Event* e) {
    switch (e->type) {
    case SDL_EVENT_QUIT:
    case SDL_EVENT_WINDOW_CLOSE_REQUESTED: w->closed = 1; break;
    case SDL_EVENT_WINDOW_PIXEL_SIZE_CHANGED: w->resized = 1; break;
    case SDL_EVENT_WINDOW_FOCUS_LOST:
        memset(w->keys, 0, sizeof(w->keys));
        memset(w->key_taps, 0, sizeof(w->key_taps));
        memset(w->mouse_taps, 0, sizeof(w->mouse_taps));
        memset(w->mouse_buttons, 0, sizeof(w->mouse_buttons));
        break;
    case SDL_EVENT_KEY_DOWN:
    case SDL_EVENT_KEY_UP: press(w, &e->key); break;
    case SDL_EVENT_TEXT_INPUT: type_text(w, e->text.text); break;
    case SDL_EVENT_MOUSE_MOTION: {
        float scale = SDL_GetWindowPixelDensity(w->win);
        w->mouse_x = (int)(e->motion.x * scale);
        w->mouse_y = (int)(e->motion.y * scale);
        if (w->captured) {
            w->moved_x += e->motion.xrel;
            w->moved_y += e->motion.yrel;
        }
        break;
    }
    case SDL_EVENT_MOUSE_BUTTON_DOWN:
    case SDL_EVENT_MOUSE_BUTTON_UP: {
        int b = e->button.button, k = b == SDL_BUTTON_LEFT ? 0 : b == SDL_BUTTON_RIGHT ? 1 : b == SDL_BUTTON_MIDDLE ? 2 : -1;
        if (k < 0) break;
        w->mouse_buttons[k] = e->button.down;
        if (e->button.down) w->mouse_taps[k] = 1;
        break;
    }
    case SDL_EVENT_MOUSE_WHEEL: w->wheel += e->wheel.y; break;
    case SDL_EVENT_DROP_POSITION:
        w->mouse_x = (int)e->drop.x;
        w->mouse_y = (int)e->drop.y;
        break;
    case SDL_EVENT_DROP_FILE: {
        const char* s = e->drop.data;
        if (!s || !*s) break;
        size_t n = strlen(s) + 1;
        char* more = (char*)realloc(w->files, w->files_end + n);
        if (!more) break;
        w->files = more;
        memcpy(more + w->files_end, s, n);
        w->files_end += n;
        break;
    }
    }
}

int32_t gles_window_poll(uint64_t handle) {
    W;
    if (!w || w->closed) return 0;
    SDL_Event e;
    while (SDL_PollEvent(&e)) handle_event(w, &e);
    return w->closed ? 0 : 1;
}

void gles_window_request_close(uint64_t handle) { W; if (w) w->closed = 1; }

int32_t gles_window_take_resized(uint64_t handle) {
    W;
    int r = w ? w->resized : 0;
    if (w) w->resized = 0;
    return r;
}

static int has_flag(uint64_t handle, SDL_WindowFlags f) { W; return w && (SDL_GetWindowFlags(w->win) & f) != 0; }

int32_t gles_window_focused(uint64_t handle) { return has_flag(handle, SDL_WINDOW_INPUT_FOCUS); }
int32_t gles_window_minimized(uint64_t handle) { return has_flag(handle, SDL_WINDOW_MINIMIZED); }

int32_t gles_window_key_down(uint64_t handle, int32_t vk) {
    W;
    if (!w || vk < 0 || vk >= 256) return 0;
    int down = w->keys[vk] || w->key_taps[vk];
    w->key_taps[vk] = 0;
    return down;
}

int32_t gles_window_mouse_x(uint64_t handle) { W; return w ? w->mouse_x : 0; }
int32_t gles_window_mouse_y(uint64_t handle) { W; return w ? w->mouse_y : 0; }

int32_t gles_window_mouse_down(uint64_t handle, int32_t button) {
    W;
    if (!w || button < 0 || button >= 3) return 0;
    int down = w->mouse_buttons[button] || w->mouse_taps[button];
    w->mouse_taps[button] = 0;
    return down;
}

int32_t gles_window_take_wheel(uint64_t handle) {
    W;
    int d = w ? (int)w->wheel : 0;
    // A touchpad gives small parts; they wait until there is a whole one.
    if (w) w->wheel -= (float)d;
    return d;
}

int32_t gles_window_take_char(uint64_t handle) {
    W;
    if (!w || w->typed_count == 0) return 0;
    int c = w->typed[0];
    w->typed_count--;
    memmove(w->typed, w->typed + 1, (size_t)w->typed_count * sizeof(w->typed[0]));
    return c;
}

void gles_window_capture_mouse(uint64_t handle, int32_t on) {
    W;
    if (!w || w->closed || w->captured == (on != 0)) return;
    w->captured = on != 0;
    w->moved_x = w->moved_y = 0;
    SDL_SetWindowRelativeMouseMode(w->win, w->captured);
    if (!on) {
        int a = 0, b = 0;
        SDL_GetWindowSize(w->win, &a, &b);
        SDL_WarpMouseInWindow(w->win, (float)a / 2, (float)b / 2);
    }
}

void gles_window_mouse_delta(uint64_t handle, int32_t* dx, int32_t* dy) {
    *dx = *dy = 0;
    W;
    if (!w || w->closed || !w->captured) return;
    *dx = (int32_t)w->moved_x;
    *dy = (int32_t)w->moved_y;
    w->moved_x -= *dx;
    w->moved_y -= *dy;
}

void gles_window_accept_files(uint64_t handle, int32_t on) { (void)handle; SDL_SetEventEnabled(SDL_EVENT_DROP_FILE, on != 0); }

uint64_t gles_window_take_file(uint64_t handle, uint8_t* out, uint64_t cap) {
    W;
    if (!w || w->files_at >= w->files_end) return 0;
    const char* s = w->files + w->files_at;
    size_t n = strlen(s);
    w->files_at += n + 1;
    if (w->files_at >= w->files_end) w->files_at = w->files_end = 0;
    if (n >= cap) return 0;
    memcpy(out, s, n);
    return n;
}

int32_t gles_window_refresh_rate(uint64_t handle) {
    W;
    const SDL_DisplayMode* m = w ? SDL_GetCurrentDisplayMode(SDL_GetDisplayForWindow(w->win)) : NULL;
    return m ? (int32_t)(m->refresh_rate + 0.5f) : 0;
}

void gles_window_fullscreen(uint64_t handle, int32_t on) {
    W;
    if (!w || w->closed || has_flag(handle, SDL_WINDOW_FULLSCREEN) == (on != 0)) return;
    SDL_SetWindowFullscreen(w->win, on != 0);
}

void gles_window_center(uint64_t handle) {
    W;
    if (w && !w->closed) SDL_SetWindowPosition(w->win, SDL_WINDOWPOS_CENTERED, SDL_WINDOWPOS_CENTERED);
}

void gles_window_resize(uint64_t handle, int32_t width, int32_t height) {
    W;
    if (!w || w->closed || width < 1 || height < 1 || has_flag(handle, SDL_WINDOW_FULLSCREEN)) return;
    SDL_SetWindowSize(w->win, width, height);
    w->resized = 1;
    gles_window_center(handle);
}

// Six pictures from 16 to 256 points wide, one after another; the Dock wants the largest.
void gles_window_icon(uint64_t handle, const uint8_t* rgba, size_t len) {
    W;
    const size_t last = 256 * 256 * 4;
    if (!w || w->closed || len < last) return;
    SDL_Surface* s = SDL_CreateSurfaceFrom(256, 256, SDL_PIXELFORMAT_RGBA32, (void*)(uintptr_t)(rgba + len - last), 256 * 4);
    if (!s) return;
    SDL_SetWindowIcon(w->win, s);
    SDL_DestroySurface(s);
}

int32_t gles_exe_icon(const char* path, size_t path_len, const uint8_t* rgba, size_t len) {
    (void)path; (void)path_len; (void)rgba; (void)len;
    return 0;
}

void gles_window_set_title(uint64_t handle, const char* title, size_t title_len) {
    W;
    if (!w || w->closed) return;
    char* t = copy_text(title, title_len);
    SDL_SetWindowTitle(w->win, t);
    free(t);
}

void gles_window_destroy(uint64_t handle) {
    W;
    if (!w) return;
    SDL_Metal_DestroyView(w->view);
    SDL_DestroyWindow(w->win);
    free(w->files);
    free(w);
}

void gles_keyboard(int32_t on) { (void)on; }

// --- Gamepads ----------------------------------------------------------------

static SDL_Gamepad* g_pads[4];

static void find_pads(void) {
    static int ready;
    static Uint64 next;
    if (!ready) {
        ready = SDL_InitSubSystem(SDL_INIT_GAMEPAD) ? 1 : -1;
        next = 0;
    }
    if (ready < 0) return;
    for (int i = 0; i < 4; i++) if (g_pads[i] && !SDL_GamepadConnected(g_pads[i])) {
        SDL_CloseGamepad(g_pads[i]);
        g_pads[i] = NULL;
    }
    if (SDL_GetTicks() < next) return;
    next = SDL_GetTicks() + 1000;
    int n = 0;
    SDL_JoystickID* all = SDL_GetGamepads(&n);
    for (int k = 0; all && k < n; k++) {
        int free_one = -1, known = 0;
        for (int i = 3; i >= 0; i--) {
            if (!g_pads[i]) free_one = i;
            else if (SDL_GetGamepadID(g_pads[i]) == all[k]) known = 1;
        }
        if (!known && free_one >= 0) g_pads[free_one] = SDL_OpenGamepad(all[k]);
    }
    SDL_free(all);
}

static float stick(SDL_Gamepad* p, SDL_GamepadAxis a) {
    const float dead = 0.2f;
    float x = (float)SDL_GetGamepadAxis(p, a) / 32767.0f;
    if (x > -dead && x < dead) return 0.0f;
    x = x > 0 ? (x - dead) / (1.0f - dead) : (x + dead) / (1.0f - dead);
    return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
}

static int32_t tell_pad(int which, uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    static const struct { SDL_GamepadButton b; uint32_t bit; } bits[14] = {
        {SDL_GAMEPAD_BUTTON_SOUTH, 0x1000}, {SDL_GAMEPAD_BUTTON_EAST, 0x2000}, {SDL_GAMEPAD_BUTTON_WEST, 0x4000}, {SDL_GAMEPAD_BUTTON_NORTH, 0x8000},
        {SDL_GAMEPAD_BUTTON_LEFT_SHOULDER, 0x100}, {SDL_GAMEPAD_BUTTON_RIGHT_SHOULDER, 0x200}, {SDL_GAMEPAD_BUTTON_BACK, 0x20}, {SDL_GAMEPAD_BUTTON_START, 0x10},
        {SDL_GAMEPAD_BUTTON_LEFT_STICK, 0x40}, {SDL_GAMEPAD_BUTTON_RIGHT_STICK, 0x80},
        {SDL_GAMEPAD_BUTTON_DPAD_UP, 1}, {SDL_GAMEPAD_BUTTON_DPAD_DOWN, 2}, {SDL_GAMEPAD_BUTTON_DPAD_LEFT, 4}, {SDL_GAMEPAD_BUTTON_DPAD_RIGHT, 8}};
    *buttons = 0;
    *lx = *ly = *rx = *ry = *lt = *rt = 0.0f;
    SDL_Gamepad* p = g_pads[which];
    if (!p) return 0;
    for (int i = 0; i < 14; i++) if (SDL_GetGamepadButton(p, bits[i].b)) *buttons |= bits[i].bit;
    *lx = stick(p, SDL_GAMEPAD_AXIS_LEFTX);
    *ly = -stick(p, SDL_GAMEPAD_AXIS_LEFTY);
    *rx = stick(p, SDL_GAMEPAD_AXIS_RIGHTX);
    *ry = -stick(p, SDL_GAMEPAD_AXIS_RIGHTY);
    *lt = (float)SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_LEFT_TRIGGER) / 32767.0f;
    *rt = (float)SDL_GetGamepadAxis(p, SDL_GAMEPAD_AXIS_RIGHT_TRIGGER) / 32767.0f;
    return which + 1;
}

int32_t gles_pad_state(uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    find_pads();
    for (int i = 0; i < 4; i++) if (g_pads[i]) return tell_pad(i, buttons, lx, ly, rx, ry, lt, rt);
    return tell_pad(0, buttons, lx, ly, rx, ry, lt, rt);
}

int32_t gles_pad_at(int32_t which, uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    find_pads();
    return tell_pad(which < 0 || which > 3 ? 0 : which, buttons, lx, ly, rx, ry, lt, rt);
}

void gles_pad_buzz(float power) {
    static float last;
    if (power == last) return;
    last = power;
    float x = power < 0 ? 0 : power > 1 ? 1 : power;
    for (int i = 0; i < 4; i++) if (g_pads[i]) SDL_RumbleGamepad(g_pads[i], (Uint16)(x * 65535.0f), (Uint16)(x * 50000.0f), x > 0 ? 5000 : 0);
}

int32_t gles_on_deck(void) { return 0; }

// --- Files and programs --------------------------------------------------------

static int copy_file(const char* from, const char* to, int runs) {
    int a = open(from, O_RDONLY), b = a < 0 ? -1 : open(to, O_WRONLY | O_CREAT | O_TRUNC, runs ? 0755 : 0644);
    static char part[1 << 16];
    ssize_t n = 0;
    int good = b >= 0;
    while (good && (n = read(a, part, sizeof(part))) > 0) good = write(b, part, (size_t)n) == n;
    if (a >= 0) close(a);
    if (b >= 0 && close(b)) good = 0;
    return good && n == 0;
}

static int copy_tree(const char* from, const char* to, const char* but) {
    DIR* d = opendir(from);
    if (!d) return 0;
    mkdir(to, 0755);
    int good = 1;
    for (struct dirent* e; (e = readdir(d));) {
        if (!strcmp(e->d_name, ".") || !strcmp(e->d_name, "..") || (but && !strcmp(e->d_name, but))) continue;
        char a[PATH_MAX], b[PATH_MAX + 8];
        struct stat s;
        snprintf(a, sizeof(a), "%s/%s", from, e->d_name);
        snprintf(b, sizeof(b), "%s/%s", to, e->d_name);
        if (stat(a, &s)) { good = 0; continue; }
        if (S_ISDIR(s.st_mode)) { good = copy_tree(a, b, NULL) && good; continue; }
        // A program that is running keeps its old file this way.
        unlink(b);
        good = copy_file(a, b, (s.st_mode & 0111) != 0) && good;
    }
    closedir(d);
    return good;
}

static void make_folders(const char* path) {
    char p[PATH_MAX];
    snprintf(p, sizeof(p), "%s", path);
    for (char* c = p + 1; *c; c++) if (*c == '/') { *c = 0; mkdir(p, 0755); *c = '/'; }
    mkdir(p, 0755);
}

static int read_stamp(const char* dir, char* out, size_t cap) {
    char path[PATH_MAX];
    snprintf(path, sizeof(path), "%s/version.txt", dir);
    int f = open(path, O_RDONLY);
    ssize_t n = f < 0 ? -1 : read(f, out, cap - 1);
    if (f >= 0) close(f);
    out[n > 0 ? n : 0] = 0;
    return n > 0;
}

// A program with the mouse begins in the root of the disk. The editor may not change its own bundle, so it
// works in the folder "Blood Engine" of the person, where the files of the engine are copied to once for
// every version. Projects, settings and own translations there stay as they are. A finished game does the
// same in "Library/Application Support", where its saves are too.
void gles_drop_console(void) {
    char path[PATH_MAX], full[PATH_MAX], probe[PATH_MAX + 64];
#ifdef __APPLE__
    uint32_t cap = sizeof(path);
    if (_NSGetExecutablePath(path, &cap) || !realpath(path, full)) return;
#else
    ssize_t n = readlink("/proc/self/exe", full, sizeof(full) - 1);
    if (n <= 0) return;
    full[n] = 0;
    (void)path;
#endif
    char* slash = strrchr(full, '/');
    if (!slash || slash == full) return;
    *slash = 0;
    char home[PATH_MAX], now[128], old[128];
    const char* h = getenv("HOME");
    snprintf(probe, sizeof(probe), "%s/../Resources/engine", full);
    snprintf(home, sizeof(home), "%s/Blood Engine", h ? h : "");
    int found = access(probe, F_OK) == 0;
    if (!found) {
        // A finished game: it is called as its bundle, "Name.app/Contents/MacOS".
        snprintf(probe, sizeof(probe), "%s/../Resources/game", full);
        found = access(probe, F_OK) == 0;
        char* end = strstr(full, ".app/Contents/MacOS");
        if (found && end) {
            *end = 0;
            char* name = strrchr(full, '/');
            snprintf(home, sizeof(home), "%s/Library/Application Support/%s", h ? h : "", name ? name + 1 : full);
            *end = '.';
        }
    }
    if (found) {
        if (!h || !*h) return;
        read_stamp(probe, now, sizeof(now));
        if (!read_stamp(home, old, sizeof(old)) || strcmp(now, old)) {
            // The mark goes last: a copy that was interrupted is made again.
            char mark[PATH_MAX + 16], from[PATH_MAX + 80];
            make_folders(home);
            snprintf(mark, sizeof(mark), "%s/version.txt", home);
            snprintf(from, sizeof(from), "%s/version.txt", probe);
            unlink(mark);
            if (copy_tree(probe, home, "version.txt")) copy_file(from, mark, 0);
        }
        // Without a copy the files inside the bundle still do, only nothing can be kept there.
        if (read_stamp(home, old, sizeof(old)) && chdir(home) == 0) return;
        if (chdir(probe) != 0) return;
        return;
    }
    snprintf(probe, sizeof(probe), "%s/levels", full);
    if (access(probe, F_OK) == 0 && chdir(full) != 0) return;
}

void gles_complain(const char* title, size_t title_len, const char* text, size_t text_len) {
    char *head = copy_text(title, title_len), *body = copy_text(text, text_len);
    fprintf(stderr, "%s: %s\n", head, body);
    if (start_sdl()) SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, head, body, NULL);
    free(head);
    free(body);
}

// `open -t` takes the usual program for text.
int32_t gles_open_external(const char* path, size_t path_len, int32_t text) {
    char* p = whole_path(path, path_len);
    char* a[] = {(char*)"/usr/bin/open", text ? (char*)"-t" : p, text ? p : NULL, NULL};
    int ok = run_program(a, 0);
    free(p);
    return ok;
}

int32_t gles_open_link(const char* link, size_t len) {
    char* p = copy_text(link, len);
    int ok = SDL_OpenURL(p);
    free(p);
    return ok;
}

int32_t gles_has_program(const char* path, size_t path_len) {
    char* p = home_text(path, path_len);
    int ok = p[0] == '/' && access(p, F_OK) == 0;
    free(p);
    return ok;
}

int32_t gles_open_with(const char* program, size_t program_len, const char* path, size_t path_len, const char* folder, size_t folder_len) {
    char *a = home_text(program, program_len), *b = copy_text(path, path_len), *c = copy_text(folder, folder_len);
    size_t n = strlen(a);
    while (n > 1 && a[n - 1] == '/') a[--n] = 0;
    // A program with a window is a folder, and `open` knows how to start it.
    int app = n > 4 && !strcmp(a + n - 4, ".app"), k = 0, ok;
    char* list[8];
    if (app) { list[k++] = (char*)"/usr/bin/open"; list[k++] = (char*)"-a"; }
    list[k++] = a;
    if (folder_len > 0) list[k++] = c;
    list[k++] = b;
    list[k] = NULL;
    ok = access(a, app ? F_OK : X_OK) == 0 && run_program(list, 0);
    free(a);
    free(b);
    free(c);
    return ok;
}

typedef struct { uint8_t* out; uint64_t cap, n; SDL_AtomicInt done; } Answer;

static void SDLCALL chosen(void* who, const char* const* files, int filter) {
    Answer* a = (Answer*)who;
    (void)filter;
    for (int i = 0; files && files[i]; i++) {
        size_t n = strlen(files[i]);
        if (a->n + n + 1 >= a->cap) break;
        if (a->n) a->out[a->n++] = '\n';
        memcpy(a->out + a->n, files[i], n);
        a->n += n;
    }
    SDL_SetAtomicInt(&a->done, 1);
}

static uint64_t ask_files(const char* from, int many, uint8_t* out, uint64_t cap) {
    if (!start_sdl()) return 0;
    Answer a = {out, cap, 0, {0}};
    SDL_ShowOpenFileDialog(chosen, &a, NULL, NULL, 0, from, many);
    while (!SDL_GetAtomicInt(&a.done)) {
        SDL_PumpEvents();
        SDL_Delay(10);
    }
    return a.n;
}

uint64_t gles_choose_program(uint8_t* out, uint64_t cap) { return ask_files("/Applications", 0, out, cap); }
uint64_t gles_choose_files(uint8_t* out, uint64_t cap) { return ask_files(NULL, 1, out, cap); }

uint64_t gles_user_language(uint8_t* out, uint64_t cap) {
    int count = 0;
    SDL_Locale** all = start_sdl() ? SDL_GetPreferredLocales(&count) : NULL;
    uint64_t n = 0;
    if (all && count > 0) {
        char s[64];
        snprintf(s, sizeof(s), all[0]->country ? "%s-%s" : "%s", all[0]->language, all[0]->country);
        n = strlen(s);
        if (n > cap) n = cap;
        memcpy(out, s, n);
    }
    SDL_free(all);
    return n;
}
