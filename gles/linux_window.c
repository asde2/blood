// A window, the keyboard, the mouse and gamepads on Linux (X11, also through XWayland).
// Every library is opened while the program runs, so it starts on any distribution.
#define _GNU_SOURCE
#include <dirent.h>
#include <dlfcn.h>
#include <errno.h>
#include <fcntl.h>
#include <limits.h>
#include <linux/input.h>
#include <linux/joystick.h>
#include <locale.h>
#include <poll.h>
#include <stddef.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/ioctl.h>
#include <sys/stat.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>
#include <X11/Xlib.h>
#include <X11/Xutil.h>
#include <X11/Xatom.h>
#include <X11/XKBlib.h>
#include <X11/keysym.h>
#include <X11/extensions/XI2.h>

// Parts of XInput2.h, which not every computer has.
typedef struct { int deviceid, mask_len; unsigned char* mask; } XIEventMask;
typedef struct { int mask_len; unsigned char* mask; double* values; } XIValuatorState;
typedef struct {
    int type;
    unsigned long serial;
    Bool send_event;
    Display* display;
    int extension, evtype;
    Time time;
    int deviceid, sourceid, detail, flags;
    XIValuatorState valuators;
    double* raw_values;
} XIRawEvent;

#define X_CALLS(F) \
    F(XOpenDisplay) F(XCloseDisplay) F(XSetErrorHandler) F(XCreateWindow) F(XDestroyWindow) F(XMapRaised) \
    F(XPending) F(XNextEvent) F(XFlush) F(XSync) F(XInternAtom) F(XSetWMProtocols) F(XChangeProperty) F(XDeleteProperty) \
    F(XStoreName) F(XSetWMNormalHints) F(XSelectInput) F(XSendEvent) F(XMoveWindow) F(XResizeWindow) \
    F(XGrabPointer) F(XUngrabPointer) F(XWarpPointer) F(XQueryPointer) F(XDefineCursor) F(XUndefineCursor) \
    F(XCreatePixmapCursor) F(XCreateBitmapFromData) F(XFreePixmap) F(XkbKeycodeToKeysym) F(XkbSetDetectableAutoRepeat) \
    F(XOpenIM) F(XCreateIC) F(XSetICFocus) F(XUnsetICFocus) F(XFilterEvent) F(Xutf8LookupString) F(XLookupString) \
    F(XGetEventData) F(XFreeEventData) F(XQueryExtension) F(XSetLocaleModifiers) F(XCreateColormap) F(XTranslateCoordinates) \
    F(XVisualIDFromVisual) F(XSetClassHint) F(XGetWindowProperty) F(XFree)
#define F(name) static __typeof__(&name) p_##name;
X_CALLS(F)
#undef F
static int (*p_XISelectEvents)(Display*, Window, XIEventMask*, int);
static Status (*p_XIQueryVersion)(Display*, int*, int*);
static void* (*p_XRRGetScreenInfo)(Display*, Window);
static short (*p_XRRConfigCurrentRate)(void*);
static void (*p_XRRFreeScreenConfigInfo)(void*);

typedef struct GlesWindow {
    Window win;
    int closed, width, height, resized, focused;
    int mouse_x, mouse_y;
    int mouse_buttons[3];
    int wheel;
    unsigned char keys[256], key_taps[256], mouse_taps[3];
    int captured;
    double moved_x, moved_y;
    int raw, resizable, fullscreen, minimized;
    uint16_t typed[64];
    int typed_count;
    XIC ic;
} GlesWindow;

static Display* g_dpy;
static int g_screen, g_xi;
static Atom g_close, g_state, g_full, g_icon, g_name, g_utf8, g_hidden;
static XIM g_im;
static Cursor g_blank;

static int ignore_errors(Display* d, XErrorEvent* e) {
    (void)d;
    (void)e;
    return 0;
}

static int open_x(void) {
    if (g_dpy) return 1;
    void* x = dlopen("libX11.so.6", RTLD_NOW | RTLD_GLOBAL);
    if (!x) return 0;
#define F(name) p_##name = (__typeof__(p_##name))dlsym(x, #name); if (!p_##name) return 0;
    X_CALLS(F)
#undef F
    g_dpy = p_XOpenDisplay(NULL);
    if (!g_dpy) return 0;
    p_XSetErrorHandler(ignore_errors);
    g_screen = DefaultScreen(g_dpy);
    g_close = p_XInternAtom(g_dpy, "WM_DELETE_WINDOW", False);
    g_state = p_XInternAtom(g_dpy, "_NET_WM_STATE", False);
    g_full = p_XInternAtom(g_dpy, "_NET_WM_STATE_FULLSCREEN", False);
    g_hidden = p_XInternAtom(g_dpy, "_NET_WM_STATE_HIDDEN", False);
    g_icon = p_XInternAtom(g_dpy, "_NET_WM_ICON", False);
    g_name = p_XInternAtom(g_dpy, "_NET_WM_NAME", False);
    g_utf8 = p_XInternAtom(g_dpy, "UTF8_STRING", False);
    Bool ok;
    p_XkbSetDetectableAutoRepeat(g_dpy, True, &ok);
    setlocale(LC_CTYPE, "");
    p_XSetLocaleModifiers("");
    g_im = p_XOpenIM(g_dpy, NULL, NULL, NULL);
    if (!g_im) {
        p_XSetLocaleModifiers("@im=none");
        g_im = p_XOpenIM(g_dpy, NULL, NULL, NULL);
    }
    void* xi = dlopen("libXi.so.6", RTLD_NOW);
    if (xi) {
        p_XISelectEvents = (__typeof__(p_XISelectEvents))dlsym(xi, "XISelectEvents");
        p_XIQueryVersion = (__typeof__(p_XIQueryVersion))dlsym(xi, "XIQueryVersion");
        int event, error, major = 2, minor = 0;
        if (p_XISelectEvents && p_XIQueryVersion && p_XQueryExtension(g_dpy, "XInputExtension", &g_xi, &event, &error)) {
            if (p_XIQueryVersion(g_dpy, &major, &minor) != Success) g_xi = 0;
        } else {
            g_xi = 0;
        }
    }
    void* rr = dlopen("libXrandr.so.2", RTLD_NOW);
    if (rr) {
        p_XRRGetScreenInfo = (__typeof__(p_XRRGetScreenInfo))dlsym(rr, "XRRGetScreenInfo");
        p_XRRConfigCurrentRate = (__typeof__(p_XRRConfigCurrentRate))dlsym(rr, "XRRConfigCurrentRate");
        p_XRRFreeScreenConfigInfo = (__typeof__(p_XRRFreeScreenConfigInfo))dlsym(rr, "XRRFreeScreenConfigInfo");
    }
    static const char none[1] = {0};
    Pixmap p = p_XCreateBitmapFromData(g_dpy, RootWindow(g_dpy, g_screen), none, 1, 1);
    XColor black;
    memset(&black, 0, sizeof(black));
    g_blank = p_XCreatePixmapCursor(g_dpy, p, p, &black, &black, 0, 0);
    p_XFreePixmap(g_dpy, p);
    return 1;
}

uint64_t gles_native_display(void) { return (uint64_t)(uintptr_t)g_dpy; }

int32_t gles_native_visual(void) { return g_dpy ? (int32_t)p_XVisualIDFromVisual(DefaultVisual(g_dpy, g_screen)) : 0; }

// The numbers Windows gives to keys; the engine knows only these.
static int key_number(unsigned code) {
    // Places of letters on the keyboard, for layouts without Latin ones.
    static const char* rows[3] = {"QWERTYUIOP", "ASDFGHJKL", "ZXCVBNM"};
    KeySym s = p_XkbKeycodeToKeysym(g_dpy, (KeyCode)code, 0, 0);
    if (s >= XK_a && s <= XK_z) return (int)(s - XK_a) + 'A';
    if (s >= XK_A && s <= XK_Z) return (int)s;
    if (code >= 24 && code <= 33) return rows[0][code - 24];
    if (code >= 38 && code <= 46) return rows[1][code - 38];
    if (code >= 52 && code <= 58) return rows[2][code - 52];
    if (code >= 10 && code <= 18) return '1' + (int)(code - 10);
    if (code == 19) return '0';
    if (s >= XK_F1 && s <= XK_F12) return 112 + (int)(s - XK_F1);
    switch (code) {
    case 20: return 189;
    case 21: return 187;
    case 34: return 219;
    case 35: return 221;
    case 47: return 186;
    case 48: return 222;
    case 49: return 192;
    case 51: return 220;
    case 59: return 188;
    case 60: return 190;
    case 61: return 191;
    case 79: return 103;
    case 80: return 104;
    case 81: return 105;
    case 83: return 100;
    case 84: return 101;
    case 85: return 102;
    case 87: return 97;
    case 88: return 98;
    case 89: return 99;
    case 90: return 96;
    case 91: return 110;
    }
    switch (s) {
    case XK_Return: case XK_KP_Enter: return 13;
    case XK_Escape: return 27;
    case XK_space: return 32;
    case XK_Tab: case XK_ISO_Left_Tab: return 9;
    case XK_BackSpace: return 8;
    case XK_Shift_L: return 160;
    case XK_Shift_R: return 161;
    case XK_Control_L: return 162;
    case XK_Control_R: return 163;
    case XK_Alt_L: return 164;
    case XK_Alt_R: case XK_ISO_Level3_Shift: return 165;
    case XK_Left: return 37;
    case XK_Up: return 38;
    case XK_Right: return 39;
    case XK_Down: return 40;
    case XK_Page_Up: return 33;
    case XK_Page_Down: return 34;
    case XK_End: return 35;
    case XK_Home: return 36;
    case XK_Insert: return 45;
    case XK_Delete: return 46;
    case XK_Caps_Lock: return 20;
    case XK_Pause: return 19;
    case XK_KP_Multiply: return 106;
    case XK_KP_Add: return 107;
    case XK_KP_Subtract: return 109;
    case XK_KP_Divide: return 111;
    }
    return 0;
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

static void clear_input(GlesWindow* w) {
    memset(w->keys, 0, sizeof(w->keys));
    memset(w->key_taps, 0, sizeof(w->key_taps));
    memset(w->mouse_taps, 0, sizeof(w->mouse_taps));
    memset(w->mouse_buttons, 0, sizeof(w->mouse_buttons));
}

static void type_unit(GlesWindow* w, unsigned u) {
    if (w->typed_count < 64) w->typed[w->typed_count++] = (uint16_t)u;
}

static void type_text(GlesWindow* w, const unsigned char* s, int n) {
    for (int i = 0; i < n;) {
        unsigned c = s[i], more = c < 0x80 ? 0 : c < 0xE0 ? 1 : c < 0xF0 ? 2 : 3;
        if (more) c &= 0x3Fu >> more;
        for (i++; more > 0 && i < n; more--, i++) c = c << 6 | (s[i] & 0x3Fu);
        if (c == 0x7F) c = 8;
        if (c >= 0x10000) {
            type_unit(w, 0xD800 + ((c - 0x10000) >> 10));
            type_unit(w, 0xDC00 + ((c - 0x10000) & 0x3FF));
        } else {
            type_unit(w, c);
        }
    }
}

static void put_title(Window win, const char* title, size_t len) {
    char name[512];
    size_t n = len < 511 ? len : 511;
    memcpy(name, title, n);
    name[n] = 0;
    p_XStoreName(g_dpy, win, name);
    p_XChangeProperty(g_dpy, win, g_name, g_utf8, 8, PropModeReplace, (unsigned char*)name, (int)n);
}

static void put_hints(GlesWindow* w) {
    XSizeHints h;
    memset(&h, 0, sizeof(h));
    if (!w->resizable && !w->fullscreen) {
        h.flags = PMinSize | PMaxSize;
        h.min_width = h.max_width = w->width;
        h.min_height = h.max_height = w->height;
    }
    p_XSetWMNormalHints(g_dpy, w->win, &h);
}

uint64_t gles_window_create(const char* title, size_t title_len, uint32_t width, uint32_t height, uint32_t resizable) {
    if (!open_x()) return 0;
    GlesWindow* w = (GlesWindow*)calloc(1, sizeof(GlesWindow));
    if (!w) return 0;
    w->width = (int)(width < 16 ? 16 : width);
    w->height = (int)(height < 16 ? 16 : height);
    w->resizable = resizable != 0;
    w->focused = 1;
    Window root = RootWindow(g_dpy, g_screen);
    XSetWindowAttributes a;
    memset(&a, 0, sizeof(a));
    a.event_mask = KeyPressMask | KeyReleaseMask | ButtonPressMask | ButtonReleaseMask | PointerMotionMask | StructureNotifyMask | FocusChangeMask | PropertyChangeMask;
    a.colormap = p_XCreateColormap(g_dpy, root, DefaultVisual(g_dpy, g_screen), AllocNone);
    w->win = p_XCreateWindow(g_dpy, root, 0, 0, (unsigned)w->width, (unsigned)w->height, 0, DefaultDepth(g_dpy, g_screen), InputOutput,
        DefaultVisual(g_dpy, g_screen), CWEventMask | CWColormap, &a);
    if (!w->win) {
        free(w);
        return 0;
    }
    put_title(w->win, title, title_len);
    XClassHint ch = {(char*)"blood-game", (char*)"blood-game"};
    p_XSetClassHint(g_dpy, w->win, &ch);
    put_hints(w);
    p_XSetWMProtocols(g_dpy, w->win, &g_close, 1);
    if (g_im) w->ic = p_XCreateIC(g_im, XNInputStyle, XIMPreeditNothing | XIMStatusNothing, XNClientWindow, w->win, XNFocusWindow, w->win, NULL);
    if (g_xi) {
        unsigned char bits[XIMaskLen(XI_LASTEVENT)] = {0};
        XISetMask(bits, XI_RawMotion);
        XIEventMask m = {XIAllMasterDevices, sizeof(bits), bits};
        w->raw = p_XISelectEvents(g_dpy, root, &m, 1) == Success;
    }
    p_XMapRaised(g_dpy, w->win);
    p_XSync(g_dpy, False);
    return (uint64_t)(uintptr_t)w;
}

#define W GlesWindow* w = (GlesWindow*)(uintptr_t)handle

uint64_t gles_window_hwnd(uint64_t handle) { W; return w ? (uint64_t)w->win : 0; }
int32_t gles_window_width(uint64_t handle) { W; return w ? w->width : 0; }
int32_t gles_window_height(uint64_t handle) { W; return w ? w->height : 0; }

static void handle_event(GlesWindow* w, XEvent* e) {
    if (e->type == GenericEvent && e->xcookie.extension == g_xi && p_XGetEventData(g_dpy, &e->xcookie)) {
        if (e->xcookie.evtype == XI_RawMotion && w->captured && w->focused) {
            XIRawEvent* r = (XIRawEvent*)e->xcookie.data;
            const double* v = r->raw_values;
            if (r->valuators.mask_len > 0 && XIMaskIsSet(r->valuators.mask, 0)) w->moved_x += *v++;
            if (r->valuators.mask_len > 0 && XIMaskIsSet(r->valuators.mask, 1)) w->moved_y += *v;
        }
        p_XFreeEventData(g_dpy, &e->xcookie);
        return;
    }
    if (e->xany.window != w->win) return;
    switch (e->type) {
    case ClientMessage:
        if ((Atom)e->xclient.data.l[0] == g_close) w->closed = 1;
        break;
    case DestroyNotify: w->closed = 1; break;
    case ConfigureNotify:
        if (e->xconfigure.width != w->width || e->xconfigure.height != w->height) {
            w->width = e->xconfigure.width;
            w->height = e->xconfigure.height;
            w->resized = 1;
        }
        break;
    case UnmapNotify: w->minimized = 1; break;
    case MapNotify: w->minimized = 0; break;
    case FocusIn:
        if (e->xfocus.mode == NotifyGrab || e->xfocus.mode == NotifyUngrab) break;
        w->focused = 1;
        if (w->ic) p_XSetICFocus(w->ic);
        break;
    case FocusOut:
        if (e->xfocus.mode == NotifyGrab || e->xfocus.mode == NotifyUngrab) break;
        w->focused = 0;
        clear_input(w);
        if (w->ic) p_XUnsetICFocus(w->ic);
        break;
    case KeyPress: {
        set_key(w, key_number(e->xkey.keycode), 1);
        char text[64];
        KeySym s;
        Status st = 0;
        int n = w->ic ? p_Xutf8LookupString(w->ic, &e->xkey, text, 63, &s, &st) : p_XLookupString(&e->xkey, text, 63, &s, NULL);
        if (n > 0 && (!w->ic || st == XLookupChars || st == XLookupBoth)) type_text(w, (unsigned char*)text, n);
        break;
    }
    case KeyRelease: set_key(w, key_number(e->xkey.keycode), 0); break;
    case MotionNotify:
        w->mouse_x = e->xmotion.x;
        w->mouse_y = e->xmotion.y;
        break;
    case ButtonPress:
    case ButtonRelease: {
        unsigned b = e->xbutton.button;
        int down = e->type == ButtonPress;
        int k = b == 1 ? 0 : b == 3 ? 1 : b == 2 ? 2 : -1;
        if (k >= 0) {
            w->mouse_buttons[k] = down;
            if (down) w->mouse_taps[k] = 1;
        }
        if (down && b == 4) w->wheel++;
        if (down && b == 5) w->wheel--;
        break;
    }
    }
}

int32_t gles_window_poll(uint64_t handle) {
    W;
    if (!w || w->closed) return 0;
    while (p_XPending(g_dpy)) {
        XEvent e;
        p_XNextEvent(g_dpy, &e);
        // Composed letters come as key presses without a code.
        if (p_XFilterEvent(&e, None)) {
            if (e.type == KeyPress || e.type == KeyRelease) set_key(w, key_number(e.xkey.keycode), e.type == KeyPress);
            continue;
        }
        handle_event(w, &e);
    }
    return w->closed ? 0 : 1;
}

void gles_window_request_close(uint64_t handle) { W; if (w) w->closed = 1; }

int32_t gles_window_take_resized(uint64_t handle) {
    W;
    int r = w ? w->resized : 0;
    if (w) w->resized = 0;
    return r;
}

int32_t gles_window_focused(uint64_t handle) { W; return w ? w->focused : 0; }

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
    int d = w ? w->wheel : 0;
    if (w) w->wheel = 0;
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

// Programs started with the mouse begin in the home folder, but their files lie next to them.
void gles_drop_console(void) {
    char path[PATH_MAX], probe[PATH_MAX + 32];
    ssize_t n = readlink("/proc/self/exe", path, sizeof(path) - 1);
    if (n <= 0) return;
    path[n] = 0;
    char* slash = strrchr(path, '/');
    if (!slash || slash == path) return;
    *slash = 0;
    strcpy(probe, path);
    strcat(probe, "/levels");
    if (access(probe, F_OK) == 0 && chdir(path) != 0) return;
}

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

void gles_complain(const char* title, size_t title_len, const char* text, size_t text_len) {
    char *head = copy_text(title, title_len), *body = copy_text(text, text_len);
    fprintf(stderr, "%s: %s\n", head, body);
    if (getenv("DISPLAY") || getenv("WAYLAND_DISPLAY")) {
        char* a[] = {(char*)"zenity", (char*)"--error", (char*)"--title", head, (char*)"--text", body, NULL};
        char* b[] = {(char*)"kdialog", (char*)"--title", head, (char*)"--error", body, NULL};
        if (!run_program(a, 1)) run_program(b, 1);
    }
    free(head);
    free(body);
}

int32_t gles_open_external(const char* path, size_t path_len, int32_t text) {
    (void)text;
    char* p = copy_text(path, path_len);
    char* a[] = {(char*)"xdg-open", p, NULL};
    int ok = run_program(a, 0);
    free(p);
    return ok;
}

int32_t gles_bring_vulkan(void) { return 0; }

int32_t gles_fast_adapter(int32_t* high, int32_t* low) {
    *high = *low = 0;
    return 0;
}

int32_t gles_enter_folder(const char* path, size_t path_len) {
    char* p = copy_text(path, path_len);
    int ok = chdir(p) == 0;
    free(p);
    return ok;
}

static void warp_middle(GlesWindow* w) { p_XWarpPointer(g_dpy, None, w->win, 0, 0, 0, 0, w->width / 2, w->height / 2); }

void gles_window_capture_mouse(uint64_t handle, int32_t on) {
    W;
    if (!w || w->closed || w->captured == (on != 0)) return;
    w->captured = on != 0;
    w->moved_x = w->moved_y = 0;
    if (on) {
        p_XDefineCursor(g_dpy, w->win, g_blank);
        p_XGrabPointer(g_dpy, w->win, True, PointerMotionMask | ButtonPressMask | ButtonReleaseMask, GrabModeAsync, GrabModeAsync, w->win, g_blank, CurrentTime);
    } else {
        p_XUngrabPointer(g_dpy, CurrentTime);
        p_XUndefineCursor(g_dpy, w->win);
    }
    warp_middle(w);
    p_XFlush(g_dpy);
}

void gles_window_mouse_delta(uint64_t handle, int32_t* dx, int32_t* dy) {
    *dx = *dy = 0;
    W;
    if (!w || w->closed || !w->captured || !w->focused) return;
    if (w->raw) {
        *dx = (int32_t)w->moved_x;
        *dy = (int32_t)w->moved_y;
        w->moved_x -= *dx;
        w->moved_y -= *dy;
        if (*dx || *dy) warp_middle(w);
        return;
    }
    Window a, b;
    int rx, ry, x, y;
    unsigned m;
    if (p_XQueryPointer(g_dpy, w->win, &a, &b, &rx, &ry, &x, &y, &m) && (x != w->width / 2 || y != w->height / 2)) {
        *dx = x - w->width / 2;
        *dy = y - w->height / 2;
        warp_middle(w);
    }
}

void gles_window_accept_files(uint64_t handle, int32_t on) { (void)handle; (void)on; }

uint64_t gles_window_take_file(uint64_t handle, uint8_t* out, uint64_t cap) {
    (void)handle; (void)out; (void)cap;
    return 0;
}

int32_t gles_window_refresh_rate(uint64_t handle) {
    W;
    if (!w || !p_XRRGetScreenInfo || !p_XRRConfigCurrentRate || !p_XRRFreeScreenConfigInfo) return 0;
    void* info = p_XRRGetScreenInfo(g_dpy, RootWindow(g_dpy, g_screen));
    if (!info) return 0;
    int r = p_XRRConfigCurrentRate(info);
    p_XRRFreeScreenConfigInfo(info);
    return r > 1 ? r : 0;
}

int32_t gles_window_minimized(uint64_t handle) { W; return w ? w->minimized : 0; }

void gles_window_fullscreen(uint64_t handle, int32_t on) {
    W;
    if (!w || w->closed || w->fullscreen == !!on) return;
    w->fullscreen = !!on;
    put_hints(w);
    XEvent e;
    memset(&e, 0, sizeof(e));
    e.xclient.type = ClientMessage;
    e.xclient.window = w->win;
    e.xclient.message_type = g_state;
    e.xclient.format = 32;
    e.xclient.data.l[0] = on ? 1 : 0;
    e.xclient.data.l[1] = (long)g_full;
    e.xclient.data.l[3] = 1;
    p_XSendEvent(g_dpy, RootWindow(g_dpy, g_screen), False, SubstructureRedirectMask | SubstructureNotifyMask, &e);
    p_XFlush(g_dpy);
}

void gles_window_center(uint64_t handle) {
    W;
    if (!w || w->closed || w->fullscreen) return;
    int x = (DisplayWidth(g_dpy, g_screen) - w->width) / 2, y = (DisplayHeight(g_dpy, g_screen) - w->height) / 2;
    p_XMoveWindow(g_dpy, w->win, x < 0 ? 0 : x, y < 0 ? 0 : y);
    p_XFlush(g_dpy);
}

void gles_window_resize(uint64_t handle, int32_t width, int32_t height) {
    W;
    if (!w || w->closed || w->fullscreen || width < 1 || height < 1) return;
    w->resized = w->resized || w->width != width || w->height != height;
    w->width = width;
    w->height = height;
    put_hints(w);
    p_XResizeWindow(g_dpy, w->win, (unsigned)width, (unsigned)height);
    gles_window_center(handle);
}

// Six pictures from 16 to 256 points wide, one after another.
void gles_window_icon(uint64_t handle, const uint8_t* rgba, size_t len) {
    static const int sizes[4] = {16, 32, 48, 64};
    W;
    if (!w || w->closed) return;
    size_t need = 0, at = 0, n = 0;
    for (int i = 0; i < 4; i++) need += (size_t)(sizes[i] * sizes[i]);
    if (len < need * 4) return;
    unsigned long* data = (unsigned long*)malloc((need + 8) * sizeof(unsigned long));
    if (!data) return;
    for (int i = 0; i < 4; i++) {
        data[n++] = (unsigned long)sizes[i];
        data[n++] = (unsigned long)sizes[i];
        for (int k = 0; k < sizes[i] * sizes[i]; k++, at += 4)
            data[n++] = (unsigned long)rgba[at + 3] << 24 | (unsigned long)rgba[at] << 16 | (unsigned long)rgba[at + 1] << 8 | rgba[at + 2];
    }
    p_XChangeProperty(g_dpy, w->win, g_icon, XA_CARDINAL, 32, PropModeReplace, (unsigned char*)data, (int)n);
    free(data);
}

int32_t gles_exe_icon(const char* path, size_t path_len, const uint8_t* rgba, size_t len) {
    (void)path; (void)path_len; (void)rgba; (void)len;
    return 0;
}

void gles_window_set_title(uint64_t handle, const char* title, size_t title_len) {
    W;
    if (w && !w->closed) put_title(w->win, title, title_len);
}

void gles_window_destroy(uint64_t handle) {
    W;
    if (!w) return;
    if (w->captured) p_XUngrabPointer(g_dpy, CurrentTime);
    p_XDestroyWindow(g_dpy, w->win);
    p_XSync(g_dpy, False);
    free(w);
}

// --- Gamepads ----------------------------------------------------------------

typedef struct Pad {
    int fd, buzz, effect;
    int sony;
    unsigned char axis_of[ABS_CNT];
    unsigned short key_of[KEY_MAX - BTN_MISC + 1];
    uint32_t buttons;
    float v[ABS_CNT];
} Pad;
static Pad g_pads[4];
static int g_pads_known;
static int64_t g_pads_next;

static int64_t now_ms(void) {
    struct timespec t;
    clock_gettime(CLOCK_MONOTONIC, &t);
    return (int64_t)t.tv_sec * 1000 + t.tv_nsec / 1000000;
}

static void open_buzz(Pad* p, int n) {
    char dir[64], path[340];
    p->buzz = p->effect = -1;
    snprintf(dir, sizeof(dir), "/sys/class/input/js%d/device", n);
    DIR* d = opendir(dir);
    if (!d) return;
    for (struct dirent* e; (e = readdir(d));) {
        if (strncmp(e->d_name, "event", 5) != 0) continue;
        snprintf(path, sizeof(path), "/dev/input/%s", e->d_name);
        p->buzz = open(path, O_RDWR | O_NONBLOCK | O_CLOEXEC);
        break;
    }
    closedir(d);
}

static void find_pads(void) {
    if (!g_pads_known) for (int i = 0; i < 4; i++) g_pads[i].fd = -1;
    g_pads_known = 1;
    if (now_ms() < g_pads_next) return;
    g_pads_next = now_ms() + 2000;
    for (int i = 0; i < 4; i++) {
        Pad* p = &g_pads[i];
        if (p->fd >= 0) continue;
        char path[64], name[128] = "";
        snprintf(path, sizeof(path), "/dev/input/js%d", i);
        int fd = open(path, O_RDONLY | O_NONBLOCK | O_CLOEXEC);
        if (fd < 0) continue;
        memset(p, 0, sizeof(*p));
        p->fd = fd;
        ioctl(fd, JSIOCGAXMAP, p->axis_of);
        ioctl(fd, JSIOCGBTNMAP, p->key_of);
        ioctl(fd, JSIOCGNAME(sizeof(name) - 1), name);
        p->sony = strstr(name, "Sony") || strstr(name, "DualS") || strstr(name, "PLAYSTATION") || strcmp(name, "Wireless Controller") == 0;
        p->v[ABS_Z] = p->v[ABS_RZ] = -1.0f;
        open_buzz(p, i);
    }
}

static uint32_t pad_bit(const Pad* p, int key) {
    switch (key) {
    case BTN_SOUTH: return 0x1000;
    case BTN_EAST: return 0x2000;
    case BTN_NORTH: return p->sony ? 0x8000 : 0x4000;
    case BTN_WEST: return p->sony ? 0x4000 : 0x8000;
    case BTN_TL: return 0x100;
    case BTN_TR: return 0x200;
    case BTN_SELECT: return 0x20;
    case BTN_START: return 0x10;
    case BTN_THUMBL: return 0x40;
    case BTN_THUMBR: return 0x80;
    case BTN_DPAD_UP: return 1;
    case BTN_DPAD_DOWN: return 2;
    case BTN_DPAD_LEFT: return 4;
    case BTN_DPAD_RIGHT: return 8;
    }
    return 0;
}

static void read_pads(void) {
    find_pads();
    for (int i = 0; i < 4; i++) {
        Pad* p = &g_pads[i];
        if (p->fd < 0) continue;
        struct js_event e;
        ssize_t n;
        while ((n = read(p->fd, &e, sizeof(e))) == sizeof(e)) {
            int type = e.type & ~JS_EVENT_INIT;
            if (type == JS_EVENT_BUTTON) {
                uint32_t bit = pad_bit(p, p->key_of[e.number]);
                if (e.value) p->buttons |= bit; else p->buttons &= ~bit;
            } else if (type == JS_EVENT_AXIS && e.number < ABS_CNT) {
                p->v[p->axis_of[e.number] % ABS_CNT] = (float)e.value / 32767.0f;
            }
        }
        if (n < 0 && errno != EAGAIN) {
            close(p->fd);
            if (p->buzz >= 0) close(p->buzz);
            p->fd = -1;
        }
    }
}

static float stick(float x) {
    const float dead = 0.2f;
    if (x > -dead && x < dead) return 0.0f;
    x = x > 0 ? (x - dead) / (1.0f - dead) : (x + dead) / (1.0f - dead);
    return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
}

static int32_t tell_pad(int which, uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    *buttons = 0;
    *lx = *ly = *rx = *ry = *lt = *rt = 0.0f;
    const Pad* p = &g_pads[which];
    if (p->fd < 0) return 0;
    uint32_t b = p->buttons;
    if (p->v[ABS_HAT0X] < -0.5f) b |= 4;
    if (p->v[ABS_HAT0X] > 0.5f) b |= 8;
    if (p->v[ABS_HAT0Y] < -0.5f) b |= 1;
    if (p->v[ABS_HAT0Y] > 0.5f) b |= 2;
    *buttons = b;
    *lx = stick(p->v[ABS_X]);
    *ly = stick(-p->v[ABS_Y]);
    *rx = stick(p->v[ABS_RX]);
    *ry = stick(-p->v[ABS_RY]);
    *lt = (p->v[ABS_Z] + 1.0f) * 0.5f;
    *rt = (p->v[ABS_RZ] + 1.0f) * 0.5f;
    return which + 1;
}

int32_t gles_pad_state(uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    read_pads();
    for (int i = 0; i < 4; i++) if (g_pads[i].fd >= 0) return tell_pad(i, buttons, lx, ly, rx, ry, lt, rt);
    return tell_pad(0, buttons, lx, ly, rx, ry, lt, rt);
}

int32_t gles_pad_at(int32_t which, uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    read_pads();
    return tell_pad(which < 0 || which > 3 ? 0 : which, buttons, lx, ly, rx, ry, lt, rt);
}

void gles_pad_buzz(float power) {
    static float last;
    if (power == last || !g_pads_known) return;
    last = power;
    float x = power < 0 ? 0 : power > 1 ? 1 : power;
    for (int i = 0; i < 4; i++) {
        Pad* p = &g_pads[i];
        if (p->fd < 0 || p->buzz < 0) continue;
        struct ff_effect f;
        memset(&f, 0, sizeof(f));
        f.type = FF_RUMBLE;
        f.id = (short)p->effect;
        f.replay.length = 5000;
        f.u.rumble.strong_magnitude = (unsigned short)(x * 65535.0f);
        f.u.rumble.weak_magnitude = (unsigned short)(x * 50000.0f);
        if (ioctl(p->buzz, EVIOCSFF, &f) < 0) continue;
        p->effect = f.id;
        struct input_event e;
        memset(&e, 0, sizeof(e));
        e.type = EV_FF;
        e.code = (unsigned short)f.id;
        e.value = x > 0;
        if (write(p->buzz, &e, sizeof(e)) < 0) continue;
    }
}

int32_t gles_on_deck(void) {
    const char* v = getenv("SteamDeck");
    return v && v[0] == '1';
}

// --- Files and programs --------------------------------------------------------

void gles_rest(int64_t microseconds) {
    if (microseconds <= 0) return;
    struct timespec t = {(time_t)(microseconds / 1000000), (long)(microseconds % 1000000) * 1000};
    nanosleep(&t, NULL);
}

int32_t gles_has_program(const char* path, size_t path_len) {
    char* p = copy_text(path, path_len);
    int ok = access(p, X_OK) == 0;
    free(p);
    return ok;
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

int32_t gles_open_with(const char* program, size_t program_len, const char* path, size_t path_len, const char* folder, size_t folder_len) {
    char *a = copy_text(program, program_len), *b = copy_text(path, path_len), *c = copy_text(folder, folder_len);
    char* with[] = {a, c, b, NULL};
    char* plain[] = {a, b, NULL};
    int ok = access(a, X_OK) == 0 && run_program(folder_len > 0 ? with : plain, 0);
    free(a);
    free(b);
    free(c);
    return ok;
}

uint64_t gles_choose_program(uint8_t* out, uint64_t cap) {
    (void)out; (void)cap;
    return 0;
}

uint64_t gles_choose_files(uint8_t* out, uint64_t cap) {
    (void)out; (void)cap;
    return 0;
}

// --- Programs that work without a window and answer with text ---------------------

#include <sys/wait.h>
#include <errno.h>
#include <fcntl.h>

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

#include <time.h>

int64_t gles_local_clock(void) {
    time_t now = time(NULL);
    struct tm here;
    localtime_r(&now, &here);
    return (int64_t)now + here.tm_gmtoff;
}

int32_t gles_open_link(const char* link, size_t len) { return gles_open_external(link, len, 0); }

void gles_keyboard(int32_t on) { (void)on; }

uint64_t gles_user_language(uint8_t* out, uint64_t cap) {
    const char* s = getenv("LC_ALL");
    if (!s || !*s) s = getenv("LC_MESSAGES");
    if (!s || !*s) s = getenv("LANG");
    if (!s) s = "";
    size_t n = 0;
    for (; s[n] && s[n] != '.' && n + 1 < cap; n++) out[n] = s[n] == '_' ? '-' : s[n];
    return n;
}
