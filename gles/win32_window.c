// Minimal Win32 window + input state for the gles library.
// Event pump is non-blocking; the application loop owns frame pacing (vsync or timer).
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <windowsx.h>
#include <shellapi.h>
#include <commdlg.h>
#include <stdio.h>
#include <stdint.h>
#include <stddef.h>
#include <stdlib.h>
#include <string.h>

typedef struct GlesWindow {
    HWND hwnd;
    HINSTANCE inst;
    int closed;
    int width;
    int height;
    int resized;
    int focused;
    int mouse_x;
    int mouse_y;
    int mouse_buttons[3]; // 0 left, 1 right, 2 middle
    int wheel;
    unsigned char keys[256];
    // Set on press, cleared when read: a tap shorter than one frame still counts.
    unsigned char key_taps[256];
    unsigned char mouse_taps[3];
    int captured;
    // Movement of a captured mouse, straight from the device.
    long moved_x, moved_y;
    int raw;
    // Typed characters not read yet.
    uint16_t typed[512];
    int typed_count;
    // Where the window was before it covered the screen.
    int fullscreen;
    LONG old_style;
    WINDOWPLACEMENT old_place;
    HICON icon_big, icon_small;
    int minimized;
    // Files dropped on the window and not taken yet.
    wchar_t* drops[64];
    int drop_count;
} GlesWindow;

static int g_class_registered = 0;
static const wchar_t* G_WINDOW_CLASS = L"BloodGlesWindow";

static void window_clear_input(GlesWindow* w) {
    memset(w->keys, 0, sizeof(w->keys));
    memset(w->key_taps, 0, sizeof(w->key_taps));
    memset(w->mouse_taps, 0, sizeof(w->mouse_taps));
    w->mouse_buttons[0] = 0;
    w->mouse_buttons[1] = 0;
    w->mouse_buttons[2] = 0;
}

// Shift and Ctrl also under the numbers of their own side of the keyboard.
static void note_side(GlesWindow* w, WPARAM key, LPARAM lp, int down) {
    int code = key == VK_CONTROL ? ((lp >> 24) & 1 ? VK_RCONTROL : VK_LCONTROL)
        : key == VK_SHIFT ? (((lp >> 16) & 0xFF) == 0x36 ? VK_RSHIFT : VK_LSHIFT) : 0;
    if (!code) return;
    w->keys[code] = (unsigned char)down;
    if (down) w->key_taps[code] = 1;
}

static LRESULT CALLBACK gles_wndproc(HWND hwnd, UINT msg, WPARAM wp, LPARAM lp) {
    if (msg == WM_NCCREATE) {
        CREATESTRUCTW* cs = (CREATESTRUCTW*)lp;
        GlesWindow* w = (GlesWindow*)cs->lpCreateParams;
        if (w) {
            w->hwnd = hwnd;
        }
        SetWindowLongPtrW(hwnd, GWLP_USERDATA, (LONG_PTR)w);
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    GlesWindow* w = (GlesWindow*)GetWindowLongPtrW(hwnd, GWLP_USERDATA);
    if (!w) {
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    switch (msg) {
    case WM_CLOSE:
        DestroyWindow(hwnd);
        return 0;
    case WM_DESTROY:
        w->closed = 1;
        return 0;
    case WM_SIZE: {
        w->minimized = wp == SIZE_MINIMIZED;
        int width = (int)LOWORD(lp);
        int height = (int)HIWORD(lp);
        if (width > 0 && height > 0 && (width != w->width || height != w->height)) {
            w->width = width;
            w->height = height;
            w->resized = 1;
        }
        return 0;
    }
    case WM_ERASEBKGND:
        return 1;
    case WM_PAINT: {
        PAINTSTRUCT ps;
        BeginPaint(hwnd, &ps);
        EndPaint(hwnd, &ps);
        return 0;
    }
    case WM_SETFOCUS:
        w->focused = 1;
        return 0;
    case WM_KILLFOCUS:
        w->focused = 0;
        window_clear_input(w);
        return 0;
    case WM_KEYDOWN:
        if (wp < 256) {
            w->keys[wp] = 1;
            w->key_taps[wp] = 1;
            note_side(w, wp, lp, 1);
        }
        return 0;
    case WM_CHAR:
        if (wp == 22) {
            // Ctrl+V: the text of the clipboard comes as if it was typed.
            if (OpenClipboard(hwnd)) {
                HANDLE h = GetClipboardData(CF_UNICODETEXT);
                const wchar_t* t = h ? (const wchar_t*)GlobalLock(h) : NULL;
                if (t) {
                    for (; *t && w->typed_count < 512; t++) {
                        w->typed[w->typed_count++] = *t < 32 ? L' ' : (uint16_t)*t;
                    }
                    GlobalUnlock(h);
                }
                CloseClipboard();
            }
            return 0;
        }
        if (w->typed_count < 512) {
            w->typed[w->typed_count++] = (uint16_t)wp;
        }
        return 0;
    case WM_KEYUP:
        if (wp < 256) {
            w->keys[wp] = 0;
            note_side(w, wp, lp, 0);
        }
        return 0;
    case WM_SYSKEYDOWN:
        if (wp < 256) {
            w->keys[wp] = 1;
            w->key_taps[wp] = 1;
        }
        if (wp == VK_F4 && (GetKeyState(VK_MENU) & 0x8000)) {
            return DefWindowProcW(hwnd, msg, wp, lp);
        }
        return 0;
    case WM_SYSKEYUP:
        if (wp < 256) {
            w->keys[wp] = 0;
        }
        return 0;
    case WM_MOUSEMOVE:
        w->mouse_x = GET_X_LPARAM(lp);
        w->mouse_y = GET_Y_LPARAM(lp);
        return 0;
    case WM_LBUTTONDOWN:
        w->mouse_buttons[0] = 1;
        w->mouse_taps[0] = 1;
        SetCapture(hwnd);
        return 0;
    case WM_LBUTTONUP:
        w->mouse_buttons[0] = 0;
        ReleaseCapture();
        return 0;
    case WM_RBUTTONDOWN:
        w->mouse_buttons[1] = 1;
        w->mouse_taps[1] = 1;
        SetCapture(hwnd);
        return 0;
    case WM_RBUTTONUP:
        w->mouse_buttons[1] = 0;
        ReleaseCapture();
        return 0;
    case WM_MBUTTONDOWN:
        w->mouse_buttons[2] = 1;
        w->mouse_taps[2] = 1;
        SetCapture(hwnd);
        return 0;
    case WM_MBUTTONUP:
        w->mouse_buttons[2] = 0;
        ReleaseCapture();
        return 0;
    case WM_INPUT: {
        RAWINPUT in;
        UINT size = sizeof(in);
        if (w->captured && w->focused && GetRawInputData((HRAWINPUT)lp, RID_INPUT, &in, &size, sizeof(RAWINPUTHEADER)) != (UINT)-1 &&
            in.header.dwType == RIM_TYPEMOUSE) {
            if (in.data.mouse.usFlags & MOUSE_MOVE_ABSOLUTE) {
                // Remote desktops and tablets tell places, not movement.
                w->raw = 0;
            } else {
                w->moved_x += in.data.mouse.lLastX;
                w->moved_y += in.data.mouse.lLastY;
            }
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
    case WM_DROPFILES: {
        HDROP drop = (HDROP)wp;
        POINT p;
        DragQueryPoint(drop, &p);
        w->mouse_x = p.x;
        w->mouse_y = p.y;
        UINT count = DragQueryFileW(drop, 0xFFFFFFFF, NULL, 0);
        for (UINT i = 0; i < count && w->drop_count < 64; i++) {
            UINT len = DragQueryFileW(drop, i, NULL, 0);
            wchar_t* name = (wchar_t*)malloc((len + 1) * sizeof(wchar_t));
            if (!name) break;
            DragQueryFileW(drop, i, name, len + 1);
            w->drops[w->drop_count++] = name;
        }
        DragFinish(drop);
        return 0;
    }
    case WM_MOUSEWHEEL:
        w->wheel += GET_WHEEL_DELTA_WPARAM(wp) / WHEEL_DELTA;
        return 0;
    case WM_ACTIVATE:
        if (LOWORD(wp) == WA_INACTIVE) {
            w->focused = 0;
            window_clear_input(w);
        } else {
            w->focused = 1;
        }
        return DefWindowProcW(hwnd, msg, wp, lp);
    default:
        return DefWindowProcW(hwnd, msg, wp, lp);
    }
}

static int register_window_class(HINSTANCE inst) {
    if (g_class_registered) {
        return 1;
    }
    WNDCLASSEXW wc;
    ZeroMemory(&wc, sizeof(wc));
    wc.cbSize = sizeof(wc);
    wc.style = CS_HREDRAW | CS_VREDRAW | CS_OWNDC;
    wc.lpfnWndProc = gles_wndproc;
    wc.hInstance = inst;
    // The icon of the program itself is resource 1; without it Windows gives a plain one.
    HINSTANCE self = GetModuleHandleW(NULL);
    wc.hIcon = LoadIconW(self, MAKEINTRESOURCEW(1));
    if (!wc.hIcon) wc.hIcon = LoadIconW(NULL, IDI_APPLICATION);
    wc.hCursor = LoadCursorW(NULL, IDC_ARROW);
    wc.hIconSm = (HICON)LoadImageW(self, MAKEINTRESOURCEW(1), IMAGE_ICON, GetSystemMetrics(SM_CXSMICON), GetSystemMetrics(SM_CYSMICON), LR_SHARED);
    wc.hbrBackground = NULL;
    wc.lpszClassName = G_WINDOW_CLASS;
    if (!RegisterClassExW(&wc) && GetLastError() != ERROR_CLASS_ALREADY_EXISTS) {
        return 0;
    }
    g_class_registered = 1;
    return 1;
}

uint64_t gles_window_create(
    const char* title, size_t title_len,
    uint32_t width, uint32_t height, int resizable) {
    HINSTANCE inst = GetModuleHandleW(NULL);
    if (!register_window_class(inst)) {
        return 0;
    }
    wchar_t wtitle[512];
    int n = MultiByteToWideChar(CP_UTF8, 0, title, (int)title_len, wtitle, 511);
    if (n < 0) {
        n = 0;
    }
    wtitle[n] = 0;

    GlesWindow* w = (GlesWindow*)calloc(1, sizeof(GlesWindow));
    if (!w) {
        return 0;
    }
    w->inst = inst;
    w->width = (int)width;
    w->height = (int)height;

    DWORD style = WS_OVERLAPPEDWINDOW;
    if (!resizable) {
        style &= ~(DWORD)(WS_THICKFRAME | WS_MAXIMIZEBOX);
    }
    RECT r;
    r.left = 0;
    r.top = 0;
    r.right = (LONG)width;
    r.bottom = (LONG)height;
    AdjustWindowRectEx(&r, style, FALSE, 0);
    int outer_w = r.right - r.left;
    int outer_h = r.bottom - r.top;
    if (outer_w < 16) {
        outer_w = 16;
    }
    if (outer_h < 16) {
        outer_h = 16;
    }

    HWND hwnd = CreateWindowExW(
        0, G_WINDOW_CLASS, wtitle, style,
        CW_USEDEFAULT, CW_USEDEFAULT, outer_w, outer_h,
        NULL, NULL, inst, w);
    if (!hwnd) {
        free(w);
        return 0;
    }
    RECT client;
    if (GetClientRect(hwnd, &client)) {
        w->width = client.right - client.left;
        w->height = client.bottom - client.top;
    }
    w->resized = 0;
    ShowWindow(hwnd, SW_SHOW);
    UpdateWindow(hwnd);
    return (uint64_t)(uintptr_t)w;
}

uint64_t gles_window_hwnd(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? (uint64_t)(uintptr_t)w->hwnd : (uint64_t)0;
}

int32_t gles_window_width(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? (int32_t)w->width : 0;
}

int32_t gles_window_height(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? (int32_t)w->height : 0;
}

// Pumps pending window messages without blocking. Returns 1 while open.
int32_t gles_window_poll(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed) {
        return 0;
    }
    MSG msg;
    while (PeekMessageW(&msg, NULL, 0, 0, PM_REMOVE)) {
        if (msg.message == WM_QUIT) {
            continue;
        }
        TranslateMessage(&msg);
        DispatchMessageW(&msg);
    }
    return w->closed ? 0 : 1;
}

void gles_window_request_close(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (w && !w->closed && w->hwnd) {
        PostMessageW(w->hwnd, WM_CLOSE, 0, 0);
    }
}

int32_t gles_window_take_resized(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w) {
        return 0;
    }
    int r = w->resized;
    w->resized = 0;
    return r;
}

int32_t gles_window_focused(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? w->focused : 0;
}

int32_t gles_window_key_down(uint64_t handle, int32_t vk) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || vk < 0 || vk >= 256) {
        return 0;
    }
    int down = w->keys[vk] || w->key_taps[vk];
    w->key_taps[vk] = 0;
    return down;
}

int32_t gles_window_mouse_x(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? w->mouse_x : 0;
}

int32_t gles_window_mouse_y(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? w->mouse_y : 0;
}

int32_t gles_window_mouse_down(uint64_t handle, int32_t button) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || button < 0 || button >= 3) {
        return 0;
    }
    int down = w->mouse_buttons[button] || w->mouse_taps[button];
    w->mouse_taps[button] = 0;
    return down;
}

int32_t gles_window_take_wheel(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w) {
        return 0;
    }
    int d = w->wheel;
    w->wheel = 0;
    return d;
}

// The next typed character (UTF-16), or 0.
int32_t gles_window_take_char(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->typed_count == 0) {
        return 0;
    }
    int c = w->typed[0];
    w->typed_count--;
    memmove(w->typed, w->typed + 1, (size_t)w->typed_count * sizeof(w->typed[0]));
    return c;
}

// A console that Windows opened only for this program goes away; one it was started from stays.
void gles_drop_console(void) {
    DWORD ids[2];
    if (GetConsoleProcessList(ids, 2) == 1) {
        FreeConsole();
    }
}

// A message in a small window, for a program without a console.
void gles_complain(const char* title, size_t title_len, const char* text, size_t text_len) {
    wchar_t head[128], body[2048];
    int n = MultiByteToWideChar(CP_UTF8, 0, title, (int)(title_len > 120 ? 120 : title_len), head, 127);
    head[n > 0 ? n : 0] = 0;
    n = MultiByteToWideChar(CP_UTF8, 0, text, (int)(text_len > 2000 ? 2000 : text_len), body, 2047);
    body[n > 0 ? n : 0] = 0;
    MessageBoxW(NULL, body, head, MB_OK | MB_ICONERROR | MB_SETFOREGROUND);
}

// Opens a file or folder in the program Windows has for it; text files fall back to Notepad.
int32_t gles_open_external(const char* path, size_t path_len, int32_t text) {
    wchar_t name[1024], full[1024], quoted[1040];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)path_len, name, 1023);
    if (n <= 0) {
        return 0;
    }
    name[n] = 0;
    for (int i = 0; i < n; i++) {
        if (name[i] == L'/') name[i] = L'\\';
    }
    if (!GetFullPathNameW(name, 1024, full, NULL)) {
        return 0;
    }
    if ((INT_PTR)ShellExecuteW(NULL, text ? L"edit" : L"open", full, NULL, NULL, SW_SHOWNORMAL) > 32) {
        return 1;
    }
    if (!text) {
        return 0;
    }
    lstrcpyW(quoted, L"\"");
    lstrcatW(quoted, full);
    lstrcatW(quoted, L"\"");
    return (INT_PTR)ShellExecuteW(NULL, L"open", L"notepad.exe", quoted, NULL, SW_SHOWNORMAL) > 32;
}

// Laptops with two video cards give these programs the fast one.
__declspec(dllexport) DWORD NvOptimusEnablement = 1;
__declspec(dllexport) DWORD AmdPowerXpressRequestHighPerformance = 1;

// Only X11 has a display of its own.
uint64_t gles_native_display(void) { return 0; }
int32_t gles_native_visual(void) { return 0; }

// This ANGLE looks for the Vulkan loader only next to itself, so the one of Windows is
// copied there. Returns 0 when there is no Vulkan on this computer.
int32_t gles_bring_vulkan(void) {
    wchar_t to[1024], from[1024];
    HMODULE angle = GetModuleHandleW(L"libGLESv2.dll");
    DWORD n = angle ? GetModuleFileNameW(angle, to, 1000) : 0;
    while (n > 0 && to[n - 1] != L'\\') n--;
    if (n == 0) return 0;
    lstrcpyW(to + n, L"vulkan-1.dll");
    if (GetFileAttributesW(to) != INVALID_FILE_ATTRIBUTES) return 1;
    UINT m = GetSystemDirectoryW(from, 1000);
    if (m == 0 || m > 1000) return 0;
    lstrcatW(from, L"\\vulkan-1.dll");
    return CopyFileW(from, to, TRUE) ? 1 : 0;
}

// The identifier of the fastest video card (Windows 10 and newer). Plain vtables keep the
// file free of C++ headers.
int32_t gles_fast_adapter(int32_t* high, int32_t* low) {
    typedef HRESULT(WINAPI * CreateFactory)(const GUID*, void**);
    static const GUID iid_factory6 = {0xc1b6694f, 0xff09, 0x44a9, {0xb0, 0x3c, 0x77, 0x90, 0x0a, 0x0a, 0x1d, 0x17}};
    static const GUID iid_adapter1 = {0x29038f61, 0x3839, 0x4626, {0x91, 0xfd, 0x08, 0x68, 0x79, 0x01, 0x1a, 0x05}};
    HMODULE dxgi = LoadLibraryW(L"dxgi.dll");
    if (!dxgi) return 0;
    CreateFactory create = (CreateFactory)(void*)GetProcAddress(dxgi, "CreateDXGIFactory1");
    void** factory = NULL;
    void** adapter = NULL;
    int32_t found = 0;
    if (create && SUCCEEDED(create(&iid_factory6, (void**)&factory)) && factory) {
        // IDXGIFactory6::EnumAdapterByGpuPreference; 2 is high performance.
        typedef HRESULT(WINAPI * Enum)(void*, UINT, int, const GUID*, void**);
        typedef ULONG(WINAPI * Release)(void*);
        Enum by_preference = (Enum)((void**)*factory)[29];
        if (SUCCEEDED(by_preference(factory, 0, 2, &iid_adapter1, (void**)&adapter)) && adapter) {
            // DXGI_ADAPTER_DESC1 up to the LUID.
            struct {
                WCHAR name[128];
                UINT ids[4];
                SIZE_T memory[3];
                LUID luid;
                UINT flags;
            } desc;
            typedef HRESULT(WINAPI * Desc)(void*, void*);
            memset(&desc, 0, sizeof(desc));
            if (SUCCEEDED(((Desc)((void**)*adapter)[10])(adapter, &desc)) && !(desc.flags & 2)) {
                *high = desc.luid.HighPart;
                *low = (int32_t)desc.luid.LowPart;
                found = 1;
            }
            ((Release)((void**)*adapter)[2])(adapter);
        }
        ((Release)((void**)*factory)[2])(factory);
    }
    FreeLibrary(dxgi);
    return found;
}

// Makes a folder the current one, so relative paths start there.
int32_t gles_enter_folder(const char* path, size_t path_len) {
    wchar_t name[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)path_len, name, 1023);
    if (n <= 0) {
        return 0;
    }
    name[n] = 0;
    return SetCurrentDirectoryW(name) ? 1 : 0;
}

static void window_center(GlesWindow* w, POINT* p) {
    p->x = w->width / 2;
    p->y = w->height / 2;
    ClientToScreen(w->hwnd, p);
}

// Hides the cursor and keeps it in the middle of the window, for looking around.
void gles_window_capture_mouse(uint64_t handle, int32_t on) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed || w->captured == (on != 0)) {
        return;
    }
    w->captured = on != 0;
    ShowCursor(!on);
    POINT c;
    window_center(w, &c);
    SetCursorPos(c.x, c.y);
    w->moved_x = 0;
    w->moved_y = 0;
    RAWINPUTDEVICE d;
    d.usUsagePage = 1;
    d.usUsage = 2;
    d.dwFlags = on ? 0 : RIDEV_REMOVE;
    d.hwndTarget = on ? w->hwnd : NULL;
    w->raw = RegisterRawInputDevices(&d, 1, sizeof(d)) && on;
}

// Movement since the last call while captured, in pixels.
// Lets files be dropped on the window.
void gles_window_accept_files(uint64_t handle, int32_t on) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (w && !w->closed) DragAcceptFiles(w->hwnd, on ? TRUE : FALSE);
}

// The next dropped file as UTF-8; answers its length, 0 when there is none.
uint64_t gles_window_take_file(uint64_t handle, uint8_t* out, uint64_t cap) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->drop_count == 0) return 0;
    wchar_t* name = w->drops[0];
    for (int i = 1; i < w->drop_count; i++) w->drops[i - 1] = w->drops[i];
    w->drop_count--;
    int n = WideCharToMultiByte(CP_UTF8, 0, name, -1, (char*)out, (int)cap, NULL, NULL);
    free(name);
    return n > 0 ? (uint64_t)(n - 1) : 0;
}

// Gamepads through XInput, which is loaded only when it is there.
typedef struct { WORD buttons; BYTE lt, rt; SHORT lx, ly, rx, ry; } PadShape;
typedef struct { DWORD packet; PadShape pad; } PadState;
typedef struct { WORD low, high; } PadBuzz;
typedef DWORD(WINAPI* PadGet)(DWORD, PadState*);
typedef DWORD(WINAPI* PadSet)(DWORD, PadBuzz*);
static PadGet g_pad_get;
static PadSet g_pad_set;
static int g_pad_ready;

static float stick(SHORT v, float dead) {
    float x = (float)v / 32767.0f;
    if (x > -dead && x < dead) return 0.0f;
    x = x > 0 ? (x - dead) / (1.0f - dead) : (x + dead) / (1.0f - dead);
    return x < -1.0f ? -1.0f : x > 1.0f ? 1.0f : x;
}

// Buttons as bits, then two sticks and two triggers; answers whether a gamepad is there.
int32_t gles_pad_state(uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    *buttons = 0;
    *lx = *ly = *rx = *ry = *lt = *rt = 0.0f;
    if (!g_pad_ready) {
        g_pad_ready = 1;
        HMODULE lib = LoadLibraryW(L"xinput1_4.dll");
        if (!lib) lib = LoadLibraryW(L"xinput9_1_0.dll");
        if (!lib) lib = LoadLibraryW(L"xinput1_3.dll");
        if (lib) {
            g_pad_get = (PadGet)(void*)GetProcAddress(lib, "XInputGetState");
            g_pad_set = (PadSet)(void*)GetProcAddress(lib, "XInputSetState");
        }
    }
    if (!g_pad_get) return 0;
    // Asking for a gamepad that is not there is slow, so it is done once in two seconds.
    static int which = -1;
    static ULONGLONG next;
    PadState s;
    ZeroMemory(&s, sizeof(s));
    if (which >= 0 && g_pad_get((DWORD)which, &s) != ERROR_SUCCESS) which = -1;
    if (which < 0) {
        ULONGLONG now = GetTickCount64();
        if (now < next) return 0;
        next = now + 2000;
        for (int i = 0; i < 4 && which < 0; i++) {
            if (g_pad_get((DWORD)i, &s) == ERROR_SUCCESS) which = i;
        }
        if (which < 0) return 0;
    }
    *buttons = s.pad.buttons;
    *lx = stick(s.pad.lx, 0.2f);
    *ly = stick(s.pad.ly, 0.2f);
    *rx = stick(s.pad.rx, 0.2f);
    *ry = stick(s.pad.ry, 0.2f);
    *lt = (float)s.pad.lt / 255.0f;
    *rt = (float)s.pad.rt / 255.0f;
    return which + 1;
}

// The same for one of the four gamepads.
int32_t gles_pad_at(int32_t which, uint32_t* buttons, float* lx, float* ly, float* rx, float* ry, float* lt, float* rt) {
    static ULONGLONG next[4];
    static int there[4];
    *buttons = 0;
    *lx = *ly = *rx = *ry = *lt = *rt = 0.0f;
    if (which < 0 || which > 3 || !g_pad_get) return 0;
    if (!there[which]) {
        ULONGLONG now = GetTickCount64();
        if (now < next[which]) return 0;
        next[which] = now + 2000 + (ULONGLONG)which * 130;
    }
    PadState s;
    ZeroMemory(&s, sizeof(s));
    there[which] = g_pad_get((DWORD)which, &s) == ERROR_SUCCESS;
    if (!there[which]) return 0;
    *buttons = s.pad.buttons;
    *lx = stick(s.pad.lx, 0.2f);
    *ly = stick(s.pad.ly, 0.2f);
    *rx = stick(s.pad.rx, 0.2f);
    *ry = stick(s.pad.ry, 0.2f);
    *lt = (float)s.pad.lt / 255.0f;
    *rt = (float)s.pad.rt / 255.0f;
    return 1;
}

// Steam tells programs about its Deck with a variable, and Proton passes it on.
int32_t gles_on_deck(void) {
    wchar_t v[8];
    DWORD n = GetEnvironmentVariableW(L"SteamDeck", v, 8);
    return n > 0 && n < 8 && v[0] == L'1';
}

// Seconds since 1970 by the clock on the wall here.
int64_t gles_local_clock(void) {
    SYSTEMTIME t;
    FILETIME f;
    GetLocalTime(&t);
    if (!SystemTimeToFileTime(&t, &f)) return 0;
    return (int64_t)((((uint64_t)f.dwHighDateTime << 32) | f.dwLowDateTime) / 10000000ull) - 11644473600ll;
}

// Trembling from 0 to 1.
void gles_pad_buzz(float power) {
    static float last;
    if (!g_pad_set || power == last) return;
    last = power;
    float p = power < 0 ? 0 : power > 1 ? 1 : power;
    PadBuzz b = {(WORD)(p * 65535.0f), (WORD)(p * 50000.0f)};
    for (DWORD i = 0; i < 4; i++) g_pad_set(i, &b);
}

void gles_window_mouse_delta(uint64_t handle, int32_t* dx, int32_t* dy) {
    *dx = 0;
    *dy = 0;
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed || !w->captured || !w->focused) {
        return;
    }
    POINT c, p;
    window_center(w, &c);
    if (GetCursorPos(&p) && (p.x != c.x || p.y != c.y)) {
        *dx = p.x - c.x;
        *dy = p.y - c.y;
        SetCursorPos(c.x, c.y);
    }
    if (w->raw) {
        // The cursor is only kept in the window: moving it back and reading it again loses movement.
        *dx = w->moved_x;
        *dy = w->moved_y;
        w->moved_x = 0;
        w->moved_y = 0;
    }
}

// Pictures the monitor under the window shows in a second.
int32_t gles_window_refresh_rate(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed) return 0;
    MONITORINFOEXW m;
    m.cbSize = sizeof(m);
    if (!GetMonitorInfoW(MonitorFromWindow(w->hwnd, MONITOR_DEFAULTTONEAREST), (MONITORINFO*)&m)) return 0;
    DEVMODEW mode;
    ZeroMemory(&mode, sizeof(mode));
    mode.dmSize = sizeof(mode);
    if (!EnumDisplaySettingsW(m.szDevice, ENUM_CURRENT_SETTINGS, &mode)) return 0;
    // 0 and 1 mean "the usual one".
    return mode.dmDisplayFrequency > 1 ? (int32_t)mode.dmDisplayFrequency : 0;
}

int32_t gles_window_minimized(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    return w ? w->minimized : 0;
}

// Covers the whole screen, or puts the window back.
void gles_window_fullscreen(uint64_t handle, int32_t on) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed || w->fullscreen == !!on) {
        return;
    }
    w->fullscreen = !!on;
    if (on) {
        w->old_style = GetWindowLongW(w->hwnd, GWL_STYLE);
        w->old_place.length = sizeof(w->old_place);
        GetWindowPlacement(w->hwnd, &w->old_place);
        MONITORINFO m;
        m.cbSize = sizeof(m);
        GetMonitorInfoW(MonitorFromWindow(w->hwnd, MONITOR_DEFAULTTONEAREST), &m);
        SetWindowLongW(w->hwnd, GWL_STYLE, (w->old_style & ~(LONG)WS_OVERLAPPEDWINDOW) | (LONG)WS_POPUP);
        SetWindowPos(w->hwnd, HWND_TOP, m.rcMonitor.left, m.rcMonitor.top, m.rcMonitor.right - m.rcMonitor.left,
            m.rcMonitor.bottom - m.rcMonitor.top, SWP_FRAMECHANGED | SWP_NOOWNERZORDER);
    } else {
        SetWindowLongW(w->hwnd, GWL_STYLE, w->old_style);
        SetWindowPlacement(w->hwnd, &w->old_place);
        SetWindowPos(w->hwnd, NULL, 0, 0, 0, 0, SWP_FRAMECHANGED | SWP_NOMOVE | SWP_NOSIZE | SWP_NOZORDER | SWP_NOOWNERZORDER);
    }
}

// Puts the window into the middle of its screen.
void gles_window_center(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    RECT r;
    MONITORINFO m;
    m.cbSize = sizeof(m);
    if (!w || w->closed || w->fullscreen || !GetWindowRect(w->hwnd, &r) ||
        !GetMonitorInfoW(MonitorFromWindow(w->hwnd, MONITOR_DEFAULTTONEAREST), &m)) {
        return;
    }
    int x = m.rcWork.left + (m.rcWork.right - m.rcWork.left - (r.right - r.left)) / 2;
    int y = m.rcWork.top + (m.rcWork.bottom - m.rcWork.top - (r.bottom - r.top)) / 2;
    SetWindowPos(w->hwnd, NULL, x < m.rcWork.left ? m.rcWork.left : x, y < m.rcWork.top ? m.rcWork.top : y, 0, 0, SWP_NOSIZE | SWP_NOZORDER);
}

// Gives the picture inside the window this size and keeps the window on its screen.
void gles_window_resize(uint64_t handle, int32_t width, int32_t height) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed || w->fullscreen || width < 1 || height < 1) {
        return;
    }
    if (IsZoomed(w->hwnd)) ShowWindow(w->hwnd, SW_RESTORE);
    RECT r = {0, 0, width, height};
    AdjustWindowRect(&r, (DWORD)GetWindowLongW(w->hwnd, GWL_STYLE), FALSE);
    SetWindowPos(w->hwnd, NULL, 0, 0, r.right - r.left, r.bottom - r.top, SWP_NOMOVE | SWP_NOZORDER);
    gles_window_center(handle);
}

// Sizes of the pictures in an icon, one after another in the data, four bytes a pixel.
static const int G_ICON_SIZES[6] = {16, 32, 48, 64, 128, 256};

// One picture of an icon as Windows keeps it: header, rows from the bottom, empty mask.
static uint8_t* icon_image(const uint8_t* rgba, int size, DWORD* bytes) {
    int mask_row = ((size + 31) / 32) * 4;
    *bytes = (DWORD)(sizeof(BITMAPINFOHEADER) + (size_t)size * size * 4 + (size_t)mask_row * size);
    uint8_t* out = (uint8_t*)calloc(1, *bytes);
    if (!out) return NULL;
    BITMAPINFOHEADER* h = (BITMAPINFOHEADER*)out;
    h->biSize = sizeof(*h);
    h->biWidth = size;
    h->biHeight = size * 2;
    h->biPlanes = 1;
    h->biBitCount = 32;
    uint8_t* to = out + sizeof(*h);
    for (int y = size - 1; y >= 0; y--) {
        const uint8_t* from = rgba + (size_t)y * size * 4;
        for (int x = 0; x < size; x++, from += 4, to += 4) {
            to[0] = from[2];
            to[1] = from[1];
            to[2] = from[0];
            to[3] = from[3];
        }
    }
    return out;
}

void gles_window_icon(uint64_t handle, const uint8_t* rgba, size_t len) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed) return;
    size_t at = 0;
    HICON made[2] = {NULL, NULL};
    for (int i = 0; i < 6; i++) {
        size_t n = (size_t)G_ICON_SIZES[i] * G_ICON_SIZES[i] * 4;
        if (at + n > len) return;
        // 16 for the title, 48 for the task bar.
        if (i == 0 || i == 2) {
            DWORD bytes = 0;
            uint8_t* image = icon_image(rgba + at, G_ICON_SIZES[i], &bytes);
            if (image) {
                made[i / 2] = CreateIconFromResourceEx(image, bytes, TRUE, 0x00030000, G_ICON_SIZES[i], G_ICON_SIZES[i], LR_DEFAULTCOLOR);
                free(image);
            }
        }
        at += n;
    }
    if (made[0]) SendMessageW(w->hwnd, WM_SETICON, ICON_SMALL, (LPARAM)made[0]);
    if (made[1]) SendMessageW(w->hwnd, WM_SETICON, ICON_BIG, (LPARAM)made[1]);
    if (w->icon_small) DestroyIcon(w->icon_small);
    if (w->icon_big) DestroyIcon(w->icon_big);
    w->icon_small = made[0];
    w->icon_big = made[1];
}

// Writes an icon into an .exe file.
int32_t gles_exe_icon(const char* path, size_t path_len, const uint8_t* rgba, size_t len) {
    wchar_t name[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)path_len, name, 1023);
    if (n <= 0) return 0;
    name[n] = 0;
    HANDLE file = BeginUpdateResourceW(name, FALSE);
    if (!file) return 0;
#pragma pack(push, 2)
    struct {
        WORD reserved, type, count;
        struct {
            BYTE width, height, colors, reserved;
            WORD planes, bits;
            DWORD bytes;
            WORD id;
        } images[6];
    } group;
#pragma pack(pop)
    memset(&group, 0, sizeof(group));
    group.type = 1;
    group.count = 6;
    size_t at = 0;
    int ok = 1;
    for (int i = 0; i < 6 && ok; i++) {
        int size = G_ICON_SIZES[i];
        size_t need = (size_t)size * size * 4;
        DWORD bytes = 0;
        uint8_t* image = at + need <= len ? icon_image(rgba + at, size, &bytes) : NULL;
        ok = image && UpdateResourceW(file, (LPCWSTR)RT_ICON, MAKEINTRESOURCEW(i + 1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), image, bytes);
        free(image);
        group.images[i].width = (BYTE)size;
        group.images[i].height = (BYTE)size;
        group.images[i].planes = 1;
        group.images[i].bits = 32;
        group.images[i].bytes = bytes;
        group.images[i].id = (WORD)(i + 1);
        at += need;
    }
    ok = ok && UpdateResourceW(file, (LPCWSTR)RT_GROUP_ICON, MAKEINTRESOURCEW(1), MAKELANGID(LANG_NEUTRAL, SUBLANG_NEUTRAL), &group, sizeof(group));
    return EndUpdateResourceW(file, !ok) && ok;
}

// Sleeps for some microseconds, much more exactly than Sleep does.
void gles_rest(int64_t microseconds) {
    static HANDLE timer;
    static int tried;
    if (microseconds <= 0) return;
    if (!tried) {
        tried = 1;
        // 2 is CREATE_WAITABLE_TIMER_HIGH_RESOLUTION, Windows 10 1803 and newer.
        timer = CreateWaitableTimerExW(NULL, NULL, 2, TIMER_ALL_ACCESS);
        if (!timer) timer = CreateWaitableTimerExW(NULL, NULL, 0, TIMER_ALL_ACCESS);
    }
    LARGE_INTEGER due;
    due.QuadPart = -microseconds * 10;
    if (timer && SetWaitableTimer(timer, &due, 0, NULL, NULL, FALSE)) {
        WaitForSingleObject(timer, 1000);
    } else {
        Sleep((DWORD)(microseconds / 1000));
    }
}

// A path with %VARIABLES% into a full wide one.
static int expand_path(const char* path, size_t path_len, wchar_t* out, int cap) {
    wchar_t raw[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)path_len, raw, 1023);
    if (n <= 0) return 0;
    raw[n] = 0;
    DWORD m = ExpandEnvironmentStringsW(raw, out, (DWORD)cap);
    return m > 0 && m <= (DWORD)cap;
}

int32_t gles_has_program(const char* path, size_t path_len) {
    wchar_t full[1024];
    if (!expand_path(path, path_len, full, 1024)) return 0;
    DWORD a = GetFileAttributesW(full);
    return a != INVALID_FILE_ATTRIBUTES && !(a & FILE_ATTRIBUTE_DIRECTORY);
}

// Writes the full path of a file or folder, in UTF-8; answers its length.
uint64_t gles_full_path(const char* path, size_t path_len, uint8_t* out, uint64_t cap) {
    wchar_t name[1024], full[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)path_len, name, 1023);
    if (n <= 0) return 0;
    name[n] = 0;
    if (!GetFullPathNameW(name, 1024, full, NULL)) return 0;
    int m = WideCharToMultiByte(CP_UTF8, 0, full, -1, (char*)out, (int)cap, NULL, NULL);
    return m > 0 ? (uint64_t)(m - 1) : 0;
}

static int full_name(const char* path, size_t len, wchar_t* full) {
    wchar_t name[1024];
    int n = MultiByteToWideChar(CP_UTF8, 0, path, (int)len, name, 1023);
    if (n <= 0) return 0;
    name[n] = 0;
    for (int i = 0; i < n; i++) {
        if (name[i] == L'/') name[i] = L'\\';
    }
    return GetFullPathNameW(name, 1024, full, NULL) != 0;
}

// Opens a file in a certain program, together with a folder when one is given.
int32_t gles_open_with(const char* program, size_t program_len, const char* path, size_t path_len, const char* folder, size_t folder_len) {
    wchar_t exe[1100], full[1024], dir[1024], args[2100];
    if (!expand_path(program, program_len, exe, 1024) || !full_name(path, path_len, full)) return 0;
    args[0] = 0;
    if (folder_len > 0 && full_name(folder, folder_len, dir)) {
        // A slash before the closing quote would hide it.
        int n = lstrlenW(dir);
        while (n > 3 && dir[n - 1] == L'\\') dir[--n] = 0;
        lstrcatW(args, L"\"");
        lstrcatW(args, dir);
        lstrcatW(args, L"\" ");
    }
    lstrcatW(args, L"\"");
    lstrcatW(args, full);
    lstrcatW(args, L"\"");
    int show = SW_SHOWNORMAL;
    // Zed takes files through a small program in its folder `bin`, which has a console window.
    int n = lstrlenW(exe);
    if (n > 8 && lstrcmpiW(exe + n - 8, L"\\Zed.exe") == 0) {
        if (n > 12 && CompareStringOrdinal(exe + n - 12, 4, L"\\bin", 4, TRUE) == CSTR_EQUAL) {
            show = SW_HIDE;
        } else {
            wchar_t cli[1100];
            lstrcpynW(cli, exe, n - 7);
            lstrcatW(cli, L"\\bin\\zed.exe");
            if (GetFileAttributesW(cli) != INVALID_FILE_ATTRIBUTES) {
                lstrcpyW(exe, cli);
                show = SW_HIDE;
            }
        }
    }
    return (INT_PTR)ShellExecuteW(NULL, L"open", exe, args, NULL, show) > 32;
}

// Asks for a program with the usual window; the path is written as UTF-8.
uint64_t gles_choose_program(uint8_t* out, uint64_t cap) {
    wchar_t file[1024] = L"";
    wchar_t folder[1024];
    // The window must not change the current folder of the program.
    GetCurrentDirectoryW(1024, folder);
    OPENFILENAMEW o;
    ZeroMemory(&o, sizeof(o));
    o.lStructSize = sizeof(o);
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"*.exe\0*.exe\0";
    o.lpstrFile = file;
    o.nMaxFile = 1024;
    o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY;
    BOOL ok = GetOpenFileNameW(&o);
    SetCurrentDirectoryW(folder);
    if (!ok) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, file, -1, (char*)out, (int)cap, NULL, NULL);
    return n > 0 ? (uint64_t)(n - 1) : 0;
}

// Full paths of the chosen files, one in a line.
uint64_t gles_choose_files(uint8_t* out, uint64_t cap) {
    static wchar_t names[32768];
    static char line[4096];
    wchar_t folder[1024];
    GetCurrentDirectoryW(1024, folder);
    names[0] = 0;
    OPENFILENAMEW o;
    ZeroMemory(&o, sizeof(o));
    o.lStructSize = sizeof(o);
    o.hwndOwner = GetActiveWindow();
    o.lpstrFilter = L"*.*\0*.*\0";
    o.lpstrFile = names;
    o.nMaxFile = 32768;
    o.Flags = OFN_FILEMUSTEXIST | OFN_NOCHANGEDIR | OFN_HIDEREADONLY | OFN_ALLOWMULTISELECT | OFN_EXPLORER;
    BOOL ok = GetOpenFileNameW(&o);
    SetCurrentDirectoryW(folder);
    if (!ok) return 0;
    // One file is a path; several are a folder and then names, each with its own zero.
    size_t dir = wcslen(names);
    const wchar_t* p = names + dir + 1;
    uint64_t used = 0;
    int first = 1;
    while (first || *p) {
        wchar_t path[2048];
        if (*(names + dir + 1) == 0) {
            if (dir > 2000) break;
            wcscpy(path, names);
        } else {
            if (dir + wcslen(p) > 2000) break;
            wcscpy(path, names);
            wcscat(path, L"\\");
            wcscat(path, p);
            p += wcslen(p) + 1;
        }
        int n = WideCharToMultiByte(CP_UTF8, 0, path, -1, line, sizeof(line), NULL, NULL);
        if (n > 1 && used + (uint64_t)n < cap) {
            memcpy(out + used, line, (size_t)n - 1);
            used += (uint64_t)n - 1;
            out[used++] = '\n';
        }
        first = 0;
        if (*(names + dir + 1) == 0) break;
    }
    return used;
}

void gles_window_set_title(uint64_t handle, const char* title, size_t title_len) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w || w->closed || !w->hwnd) {
        return;
    }
    wchar_t wtitle[512];
    int n = MultiByteToWideChar(CP_UTF8, 0, title, (int)title_len, wtitle, 511);
    if (n < 0) {
        n = 0;
    }
    wtitle[n] = 0;
    SetWindowTextW(w->hwnd, wtitle);
}

void gles_window_destroy(uint64_t handle) {
    GlesWindow* w = (GlesWindow*)(uintptr_t)handle;
    if (!w) {
        return;
    }
    if (w->captured) {
        ShowCursor(TRUE);
    }
    for (int i = 0; i < w->drop_count; i++) free(w->drops[i]);
    if (!w->closed && w->hwnd) {
        DestroyWindow(w->hwnd);
    }
    free(w);
}

// --- Programs that work without a window and answer with text ---------------------

static HANDLE g_run_process, g_run_pipe, g_run_thread;
static char* g_run_text;
static size_t g_run_size, g_run_cap;

static DWORD WINAPI run_reader(LPVOID unused) {
    (void)unused;
    char part[16384];
    DWORD n;
    while (ReadFile(g_run_pipe, part, sizeof part, &n, NULL) && n > 0) {
        // Sixteen megabytes are more than anybody reads; the rest is let go.
        if (g_run_size + n > 16u << 20) continue;
        if (g_run_size + n > g_run_cap) {
            size_t cap = g_run_cap ? g_run_cap * 2 : 65536;
            while (cap < g_run_size + n) cap *= 2;
            char* more = g_run_text ? HeapReAlloc(GetProcessHeap(), 0, g_run_text, cap) : HeapAlloc(GetProcessHeap(), 0, cap);
            if (!more) continue;
            g_run_text = more;
            g_run_cap = cap;
        }
        CopyMemory(g_run_text + g_run_size, part, n);
        g_run_size += n;
    }
    return 0;
}

// Starts a program; its name and arguments come as UTF-8 with the byte 31 between them. One at a time.
int32_t gles_run_start(const char* words, size_t len, const char* folder, size_t folder_len) {
    if (g_run_process) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, words, (int)len, NULL, 0);
    if (n <= 0) return 0;
    wchar_t* w = HeapAlloc(GetProcessHeap(), 0, (n + 1) * sizeof(wchar_t));
    wchar_t* line = HeapAlloc(GetProcessHeap(), 0, (n * 4 + 16) * sizeof(wchar_t));
    if (!w || !line) return 0;
    MultiByteToWideChar(CP_UTF8, 0, words, (int)len, w, n);
    w[n] = 31;
    // Every word in quotes, with slashes before a quote doubled, as Windows programs read them.
    int o = 0;
    line[o++] = L'"';
    int slashes = 0;
    for (int i = 0; i <= n; i++) {
        if (w[i] == L'\\') { slashes++; line[o++] = w[i]; continue; }
        if (w[i] == L'"' || w[i] == 31) for (; slashes > 0; slashes--) line[o++] = L'\\';
        slashes = 0;
        if (w[i] == L'"') line[o++] = L'\\';
        if (w[i] == 31) {
            line[o++] = L'"';
            if (i < n) { line[o++] = L' '; line[o++] = L'"'; }
        } else line[o++] = w[i];
    }
    line[o] = 0;
    wchar_t dir[1024];
    int has_dir = folder_len > 0 && full_name(folder, folder_len, dir);
    SECURITY_ATTRIBUTES sa = { sizeof sa, NULL, TRUE };
    HANDLE out = NULL, nul;
    int ok = 0;
    g_run_size = 0;
    if (CreatePipe(&g_run_pipe, &out, &sa, 0)) {
        SetHandleInformation(g_run_pipe, HANDLE_FLAG_INHERIT, 0);
        nul = CreateFileW(L"NUL", GENERIC_READ, FILE_SHARE_READ | FILE_SHARE_WRITE, &sa, OPEN_EXISTING, 0, NULL);
        STARTUPINFOW si;
        PROCESS_INFORMATION pi;
        ZeroMemory(&si, sizeof si);
        si.cb = sizeof si;
        si.dwFlags = STARTF_USESTDHANDLES | STARTF_USESHOWWINDOW;
        si.wShowWindow = SW_HIDE;
        si.hStdInput = nul;
        si.hStdOutput = out;
        si.hStdError = out;
        // A question about a password in a window that nobody sees would wait for ever.
        SetEnvironmentVariableW(L"GIT_TERMINAL_PROMPT", L"0");
        SetEnvironmentVariableW(L"GIT_EDITOR", L"true");
        ok = CreateProcessW(NULL, line, NULL, NULL, TRUE, CREATE_NO_WINDOW, NULL, has_dir ? dir : NULL, &si, &pi);
        CloseHandle(out);
        if (nul != INVALID_HANDLE_VALUE) CloseHandle(nul);
        if (ok) {
            CloseHandle(pi.hThread);
            g_run_process = pi.hProcess;
            g_run_thread = CreateThread(NULL, 0, run_reader, NULL, 0, NULL);
        } else CloseHandle(g_run_pipe);
    }
    HeapFree(GetProcessHeap(), 0, w);
    HeapFree(GetProcessHeap(), 0, line);
    return ok ? 1 : 0;
}

// -1 while the program works, -2 when there is none, otherwise the length of its answer.
int64_t gles_run_state(int32_t* code) {
    *code = 0;
    if (!g_run_process) return -2;
    if (g_run_thread && WaitForSingleObject(g_run_thread, 0) != WAIT_OBJECT_0) return -1;
    if (WaitForSingleObject(g_run_process, 0) != WAIT_OBJECT_0) return -1;
    DWORD c = 1;
    GetExitCodeProcess(g_run_process, &c);
    *code = (int32_t)c;
    return (int64_t)g_run_size;
}

// Takes the answer and makes room for the next program.
uint64_t gles_run_take(uint8_t* out, uint64_t cap) {
    uint64_t n = g_run_size < cap ? g_run_size : cap;
    if (n) CopyMemory(out, g_run_text, (size_t)n);
    if (g_run_process) CloseHandle(g_run_process);
    if (g_run_thread) CloseHandle(g_run_thread);
    CloseHandle(g_run_pipe);
    g_run_process = g_run_thread = g_run_pipe = NULL;
    g_run_size = 0;
    return n;
}

// A page for the browser: only http and https come here.
int32_t gles_open_link(const char* link, size_t len) {
    wchar_t name[2048];
    if (len < 8 || strncmp(link, "http", 4)) return 0;
    int n = MultiByteToWideChar(CP_UTF8, 0, link, (int)len, name, 2047);
    if (n <= 0) return 0;
    name[n] = 0;
    return (INT_PTR)ShellExecuteW(NULL, L"open", name, NULL, NULL, SW_SHOWNORMAL) > 32;
}

void gles_keyboard(int32_t on) { (void)on; }

uint64_t gles_user_language(uint8_t* out, uint64_t cap) {
    wchar_t lang[16] = L"", land[16] = L"";
    LCID id = MAKELCID(GetUserDefaultUILanguage(), SORT_DEFAULT);
    GetLocaleInfoW(id, 0x59, lang, 16);  // LOCALE_SISO639LANGNAME
    GetLocaleInfoW(id, 0x5A, land, 16);  // LOCALE_SISO3166CTRYNAME
    wchar_t all[40];
    lstrcpyW(all, lang);
    lstrcatW(all, L"-");
    lstrcatW(all, land);
    int m = WideCharToMultiByte(CP_UTF8, 0, all, -1, (char*)out, (int)cap, NULL, NULL);
    return m > 0 ? (uint64_t)(m - 1) : 0;
}
