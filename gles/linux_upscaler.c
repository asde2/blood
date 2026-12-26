// DLSS and FSR 4 are libraries of Windows; everywhere else the engine takes its own upscaler.
#include <stdint.h>
#include <string.h>

int32_t gles_up_start(int32_t kind, int32_t w, int32_t h, int32_t bw, int32_t bh, uint32_t* out) {
    (void)kind; (void)w; (void)h; (void)bw; (void)bh; (void)out;
    return 0;
}

int32_t gles_up_run(float jx, float jy, float ms, int32_t fresh, float near_plane, float far_plane, float fov) {
    (void)jx; (void)jy; (void)ms; (void)fresh; (void)near_plane; (void)far_plane; (void)fov;
    return 0;
}

int32_t gles_up_note(uint8_t* out, int32_t cap) {
    static const char note[] = "DLSS и FSR 4 есть только в Windows";
    int32_t n = (int32_t)sizeof(note) - 1;
    if (n > cap) n = cap;
    memcpy(out, note, (size_t)n);
    return n;
}

void gles_up_stop(void) {}
void gles_up_close(void) {}

#if defined(__x86_64__) && !defined(__ANDROID__)
// The newest libc has a new version of this one function, and programs with it do not start on older systems.
float fmodf(float x, float y) {
    long double a = x, b = y;
    unsigned short status;
    do {
        __asm__("fprem\n\tfnstsw %1" : "+t"(a), "=a"(status) : "u"(b));
    } while (status & 0x400);
    return (float)a;
}
#endif
