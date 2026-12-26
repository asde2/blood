// The window of a game on a Mac: the page of the game in WebKit. Everything of the system is found
// while running, so this builds without a Mac: see make.sh.
#include <dlfcn.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>

typedef void* id;
typedef void* SEL;
typedef void* Class;
typedef struct { double x, y, w, h; } Rect;

static id (*get_class)(const char*);
static SEL (*sel)(const char*);
static Class (*new_class)(Class, const char*, size_t);
static void (*done_class)(Class);
static int (*add_method)(Class, SEL, void*, const char*);
static void* send;

#define CALL(R, ...) ((R (*)(id, SEL, ##__VA_ARGS__))send)
static id get(id o, const char* s) { return CALL(id)(o, sel(s)); }
static id with(id o, const char* s, id a) { return CALL(id, id)(o, sel(s), a); }
static void flag(id o, const char* s, int v) { CALL(void, signed char)(o, sel(s), (signed char)v); }
static void number(id o, const char* s, long v) { CALL(void, long)(o, sel(s), v); }
static int can(id o, const char* s) { return CALL(signed char, SEL)(o, sel("respondsToSelector:"), sel(s)); }
static id text(const char* s) { return CALL(id, const char*)(get_class("NSString"), sel("stringWithUTF8String:"), s); }

static id g_app, g_web, g_window;

static signed char last_window(id self, SEL s, id app) { return 1; }

static void launched(id self, SEL s, id note) {
    flag(g_app, "activateIgnoringOtherApps:", 1);
    with(g_window, "makeKeyAndOrderFront:", NULL);
    with(g_window, "makeFirstResponder:", g_web);
}

// The page asks to hold the mouse. The answer is a block: its code is the third thing in it.
typedef struct { void* isa; int flags, reserved; void (*run)(void*, signed char); } Block;
static void hold_mouse(id self, SEL s, id web, Block* answer) { answer->run(answer, 1); }

// Links for other sites open in the browser.
static id other_window(id self, SEL s, id web, id settings, id action, id features) {
    id url = get(get(action, "request"), "URL");
    if (url) with(get(get_class("NSWorkspace"), "sharedWorkspace"), "openURL:", url);
    return NULL;
}

static id item(id menu, const char* title, const char* action, const char* key) {
    return CALL(id, id, SEL, id)(menu, sel("addItemWithTitle:action:keyEquivalent:"), text(title), sel(action), text(key));
}

int main(void) {
    void* objc = dlopen("/usr/lib/libobjc.A.dylib", RTLD_LAZY | RTLD_GLOBAL);
    if (!objc || !dlopen("/System/Library/Frameworks/Cocoa.framework/Cocoa", RTLD_LAZY | RTLD_GLOBAL)
        || !dlopen("/System/Library/Frameworks/WebKit.framework/WebKit", RTLD_LAZY | RTLD_GLOBAL)) {
        fprintf(stderr, "%s\n", dlerror());
        return 1;
    }
    *(void**)&get_class = dlsym(objc, "objc_getClass");
    *(void**)&sel = dlsym(objc, "sel_registerName");
    *(void**)&new_class = dlsym(objc, "objc_allocateClassPair");
    *(void**)&done_class = dlsym(objc, "objc_registerClassPair");
    *(void**)&add_method = dlsym(objc, "class_addMethod");
    send = dlsym(objc, "objc_msgSend");

    id pool = get(get(get_class("NSAutoreleasePool"), "alloc"), "init");
    g_app = get(get_class("NSApplication"), "sharedApplication");
    number(g_app, "setActivationPolicy:", 0);

    Class kind = new_class(get_class("NSObject"), "BloodGame", 0);
    add_method(kind, sel("applicationShouldTerminateAfterLastWindowClosed:"), (void*)last_window, "c@:@");
    add_method(kind, sel("applicationDidFinishLaunching:"), (void*)launched, "v@:@");
    add_method(kind, sel("_webViewDidRequestPointerLock:completionHandler:"), (void*)hold_mouse, "v@:@@?");
    add_method(kind, sel("webView:createWebViewWithConfiguration:forNavigationAction:windowFeatures:"), (void*)other_window, "@@:@@@@");
    done_class(kind);
    id helper = get(get(kind, "alloc"), "init");
    with(g_app, "setDelegate:", helper);

    id bundle = get(get_class("NSBundle"), "mainBundle");
    id name = with(bundle, "objectForInfoDictionaryKey:", text("CFBundleName"));
    if (!name) name = text("Game");
    id folder = with(get(bundle, "resourceURL"), "URLByAppendingPathComponent:", text("game"));
    id page = with(folder, "URLByAppendingPathComponent:", text("index.html"));

    // The menu at the top: keys like Cmd+Q work only when it has them.
    id bar = get(get(get_class("NSMenu"), "alloc"), "init");
    id first = item(bar, "", "none", "");
    id menu = get(get(get_class("NSMenu"), "alloc"), "init");
    item(menu, "Во весь экран", "toggleFullScreen:", "f");
    item(menu, "Скрыть", "hide:", "h");
    item(menu, "Выйти", "terminate:", "q");
    with(first, "setSubmenu:", menu);
    with(g_app, "setMainMenu:", bar);

    id settings = get(get(get_class("WKWebViewConfiguration"), "alloc"), "init");
    number(settings, "setMediaTypesRequiringUserActionForPlayback:", 0);
    id wishes = get(settings, "preferences");
    if (can(wishes, "setElementFullscreenEnabled:")) flag(wishes, "setElementFullscreenEnabled:", 1);

    double w = 1280, h = 720;
    id size = with(bundle, "objectForInfoDictionaryKey:", text("BloodWidth"));
    if (size) w = CALL(double)(size, sel("doubleValue"));
    size = with(bundle, "objectForInfoDictionaryKey:", text("BloodHeight"));
    if (size) h = CALL(double)(size, sel("doubleValue"));
    Rect r = { 0, 0, w, h };
    // 15: a title, and the buttons to close, hide and resize.
    g_window = CALL(id, Rect, unsigned long, unsigned long, signed char)(get(get_class("NSWindow"), "alloc"),
        sel("initWithContentRect:styleMask:backing:defer:"), r, 15, 2, 0);
    with(g_window, "setTitle:", name);
    flag(g_window, "setReleasedWhenClosed:", 0);
    CALL(void, unsigned long)(g_window, sel("setCollectionBehavior:"), 1 << 7);
    get(g_window, "center");
    g_web = CALL(id, Rect, id)(get(get_class("WKWebView"), "alloc"), sel("initWithFrame:configuration:"), r, settings);
    with(g_web, "setUIDelegate:", helper);
    with(g_window, "setContentView:", g_web);
    CALL(id, id, id)(g_web, sel("loadFileURL:allowingReadAccessToURL:"), page, folder);
    get(pool, "drain");
    get(g_app, "run");
    return 0;
}
