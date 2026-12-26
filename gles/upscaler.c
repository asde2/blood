// DLSS and FSR: opens blood_upscale.dll next to the program and hands its pictures to OpenGL ES.
#include <windows.h>
#include <stdint.h>
#include <string.h>

typedef void* (*GetProc)(const char*);
typedef int (*Start)(int, void*, int, int, int, int, void**);
typedef int (*Run)(float, float, float, int, float, float, float);
typedef void (*Plain)(void);
typedef const char* (*Note)(void);

extern void* eglGetProcAddress(const char* name);
extern void* eglGetCurrentDisplay(void);
extern void glGenTextures(int n, unsigned* t);
extern void glDeleteTextures(int n, const unsigned* t);
extern void glBindTexture(unsigned target, unsigned t);
extern void glTexParameteri(unsigned target, unsigned name, int value);
extern void glFlush(void);
extern unsigned glGetError(void);
extern int eglGetError(void);

#define TEXTURE_2D 0x0DE1u

static HMODULE dll;
static Start up_start;
static Run up_run;
static Plain up_stop, up_close;
static Note up_note;
static const char* reason = "";
static void* images[3];
static unsigned textures[3];

static void drop_images(void) {
    typedef unsigned (*Destroy)(void*, void*);
    Destroy destroy = (Destroy)eglGetProcAddress("eglDestroyImageKHR");
    if (textures[0]) glDeleteTextures(3, textures);
    for (int i = 0; i < 3; i++) {
        if (images[i] && destroy) destroy(eglGetCurrentDisplay(), images[i]);
        images[i] = NULL;
        textures[i] = 0;
    }
}

static int open_dll(void) {
    if (dll) return up_start != NULL;
    wchar_t path[1100];
    DWORD n = GetModuleFileNameW(NULL, path, 1000);
    while (n > 0 && path[n - 1] != L'\\') n--;
    lstrcpyW(path + n, L"blood_upscale.dll");
    dll = LoadLibraryW(path);
    if (!dll) {
        reason = "рядом с игрой нет файла blood_upscale.dll";
        return 0;
    }
    up_start = (Start)(void*)GetProcAddress(dll, "up_start");
    up_run = (Run)(void*)GetProcAddress(dll, "up_run");
    up_stop = (Plain)(void*)GetProcAddress(dll, "up_stop");
    up_close = (Plain)(void*)GetProcAddress(dll, "up_close");
    up_note = (Note)(void*)GetProcAddress(dll, "up_note");
    if (!up_run || !up_stop || !up_close || !up_note) up_start = NULL;
    if (!up_start) reason = "blood_upscale.dll от другой версии движка";
    return up_start != NULL;
}

// The Direct3D 11 device under OpenGL ES, or nothing when it runs on Vulkan.
static void* device_of_angle(void) {
    typedef unsigned (*QueryDisplay)(void*, int, intptr_t*);
    typedef unsigned (*QueryDevice)(void*, int, intptr_t*);
    QueryDisplay display = (QueryDisplay)eglGetProcAddress("eglQueryDisplayAttribEXT");
    QueryDevice device = (QueryDevice)eglGetProcAddress("eglQueryDeviceAttribEXT");
    intptr_t d = 0, out = 0;
    if (!display || !device) return NULL;
    if (!display(eglGetCurrentDisplay(), 0x322C, &d) || !d) return NULL;
    if (!device((void*)d, 0x33A1, &out)) return NULL;
    return (void*)out;
}

void gles_up_stop(void) {
    if (!dll || !up_start) return;
    drop_images();
    glFlush();
    up_stop();
}

// Answers 1 and gives three OpenGL ES textures: color, moves with depth, and the result.
int32_t gles_up_start(int32_t kind, int32_t w, int32_t h, int32_t bw, int32_t bh, uint32_t* out) {
    reason = "";
    if (!open_dll()) return 0;
    gles_up_stop();
    void* device = device_of_angle();
    if (!device) {
        reason = "работает только через Direct3D 11, перезапусти";
        return 0;
    }
    void* pictures[3] = {0};
    if (!up_start(kind, device, w, h, bw, bh, pictures)) {
        reason = up_note();
        return 0;
    }
    static char where[200];
    int step = 0;
    unsigned wrong = 0;
    typedef void* (*Create)(void*, void*, unsigned, void*, const int*);
    typedef void (*Target)(unsigned, void*);
    Create create = (Create)eglGetProcAddress("eglCreateImageKHR");
    Target target = (Target)eglGetProcAddress("glEGLImageTargetTexture2DOES");
    while (glGetError()) {}
    int good = create && target;
    glGenTextures(3, textures);
    for (int i = 0; i < 3 && good; i++) {
        const int none[1] = {0x3038};
        images[i] = create(eglGetCurrentDisplay(), NULL, 0x3484, pictures[i], none);
        step = i + 1;
        if (!images[i]) {
            wrong = (unsigned)eglGetError();
            good = 0;
            break;
        }
        glBindTexture(TEXTURE_2D, textures[i]);
        target(TEXTURE_2D, images[i]);
        glTexParameteri(TEXTURE_2D, 0x2801, 0x2601);
        glTexParameteri(TEXTURE_2D, 0x2800, 0x2601);
        glTexParameteri(TEXTURE_2D, 0x2802, 0x812F);
        glTexParameteri(TEXTURE_2D, 0x2803, 0x812F);
        wrong = glGetError();
        if (wrong) good = 0;
        out[i] = textures[i];
    }
    glBindTexture(TEXTURE_2D, 0);
    if (!good) {
        gles_up_stop();
        wsprintfA(where, "OpenGL ES не принял картинку апскейлера %d (0x%X)", step, wrong);
        reason = where;
        return 0;
    }
    reason = up_note();
    return 1;
}

int32_t gles_up_run(float jx, float jy, float ms, int32_t fresh, float near_plane, float far_plane, float fov) {
    if (!dll || !up_start) return 0;
    glFlush();
    if (up_run(jx, jy, ms, fresh, near_plane, far_plane, fov)) return 1;
    reason = up_note();
    return 0;
}

// What went well or wrong, as UTF-8.
int32_t gles_up_note(uint8_t* out, int32_t cap) {
    int n = (int)strlen(reason);
    if (n > cap) n = cap;
    memcpy(out, reason, (size_t)n);
    return n;
}

void gles_up_close(void) {
    if (!dll || !up_start) return;
    gles_up_stop();
    up_close();
}
