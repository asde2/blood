// Keyboards with a MIDI plug: every one that is connected is heard, also when it is connected later.
#include <stdint.h>
#include <string.h>

#define RING 1024
static uint32_t g_ring[RING];
static volatile uint32_t g_in, g_out;

static void put(uint32_t m) {
    uint32_t in = g_in;
    if (in - g_out >= RING) return;
    g_ring[in % RING] = m;
#ifndef __linux__
    __sync_synchronize();
#endif
    g_in = in + 1;
}

#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>

#define MOST 16
static HMIDIIN g_open[MOST];
static UINT g_count;

static void CALLBACK heard(HMIDIIN h, UINT kind, DWORD_PTR who, DWORD_PTR m, DWORD_PTR time) {
    (void)h; (void)who; (void)time;
    // Clocks and other whispers are not for us.
    if (kind == MIM_DATA && (m & 0xFF) < 0xF0) put((uint32_t)m & 0xFFFFFF);
}

static void drop_all(void) {
    for (int k = 0; k < MOST; k++) if (g_open[k]) {
        midiInStop(g_open[k]);
        midiInReset(g_open[k]);
        midiInClose(g_open[k]);
        g_open[k] = NULL;
    }
}

// Looks for keyboards; answers how many there are.
int32_t brack_midi(void) {
    UINT n = midiInGetNumDevs();
    if (n == g_count) return (int32_t)n;
    drop_all();
    g_count = n;
    for (UINT k = 0; k < n && k < MOST; k++) {
        if (midiInOpen(&g_open[k], k, (DWORD_PTR)heard, 0, CALLBACK_FUNCTION) != MMSYSERR_NOERROR) { g_open[k] = NULL; continue; }
        midiInStart(g_open[k]);
    }
    return (int32_t)n;
}

int32_t brack_midi_name(int32_t k, uint8_t* out, int32_t cap) {
    MIDIINCAPSW c;
    if (midiInGetDevCapsW((UINT)k, &c, sizeof(c)) != MMSYSERR_NOERROR) return 0;
    int n = WideCharToMultiByte(CP_UTF8, 0, c.szPname, -1, (char*)out, cap, NULL, NULL);
    return n > 0 ? n - 1 : 0;
}

void brack_midi_close(void) { drop_all(); g_count = 0; }

#elif defined(__APPLE__)
#include <dlfcn.h>
#include <stdio.h>

// CoreMIDI, found while running. A packet: when, how many bytes, and the bytes.
#pragma pack(push, 4)
typedef struct { uint64_t when; uint16_t len; uint8_t data[256]; } Packet;
typedef struct { uint32_t count; Packet first; } Packets;
#pragma pack(pop)
#define MOST 16
static unsigned long (*midi_count)(void);
static uint32_t (*midi_source)(unsigned long);
static int32_t (*midi_connect)(uint32_t, uint32_t, void*);
static int32_t (*midi_part)(uint32_t, uint32_t, void*);
static int32_t (*midi_text)(uint32_t, const void*, const void**);
static unsigned char (*cf_text)(const void*, char*, long, uint32_t);
static void (*cf_release)(const void*);
static const void** midi_name;
static uint32_t g_port, g_from[MOST];
static int g_count;

static void take_bytes(const uint8_t* b, int n) {
    static uint8_t part[3];
    static int have;
    for (int i = 0; i < n; i++) {
        if (b[i] >= 0xF8) continue;
        if (b[i] & 0x80) { part[0] = b[i]; have = 1; continue; }
        if (part[0] < 0x80 || part[0] >= 0xF0) continue;
        if (have < 1 || have > 2) have = 1;
        part[have++] = b[i];
        int need = (part[0] & 0xE0) == 0xC0 ? 2 : 3;
        if (have < need) continue;
        put(part[0] | (uint32_t)part[1] << 8 | (need == 3 ? (uint32_t)part[2] << 16 : 0));
        have = 1;
    }
}

static void heard(const Packets* all, void* a, void* b) {
    (void)a; (void)b;
    const Packet* p = &all->first;
    for (uint32_t k = 0; k < all->count; k++) {
        take_bytes(p->data, p->len > 256 ? 256 : p->len);
        uintptr_t next = (uintptr_t)&p->data[p->len];
#ifdef __aarch64__
        next = (next + 3) & ~(uintptr_t)3;
#endif
        p = (const Packet*)next;
    }
}

static int start_midi(void) {
    static int ready;
    if (ready) return ready > 0;
    ready = -1;
    void* m = dlopen("/System/Library/Frameworks/CoreMIDI.framework/CoreMIDI", RTLD_LAZY);
    void* cf = dlopen("/System/Library/Frameworks/CoreFoundation.framework/CoreFoundation", RTLD_LAZY);
    if (!m || !cf) return 0;
    const void* (*text)(void*, const char*, uint32_t) = (const void* (*)(void*, const char*, uint32_t))dlsym(cf, "CFStringCreateWithCString");
    int32_t (*client)(const void*, void*, void*, uint32_t*) = (int32_t (*)(const void*, void*, void*, uint32_t*))dlsym(m, "MIDIClientCreate");
    int32_t (*port)(uint32_t, const void*, void*, void*, uint32_t*) = (int32_t (*)(uint32_t, const void*, void*, void*, uint32_t*))dlsym(m, "MIDIInputPortCreate");
    midi_count = (unsigned long (*)(void))dlsym(m, "MIDIGetNumberOfSources");
    midi_source = (uint32_t (*)(unsigned long))dlsym(m, "MIDIGetSource");
    midi_connect = (int32_t (*)(uint32_t, uint32_t, void*))dlsym(m, "MIDIPortConnectSource");
    midi_part = (int32_t (*)(uint32_t, uint32_t, void*))dlsym(m, "MIDIPortDisconnectSource");
    midi_text = (int32_t (*)(uint32_t, const void*, const void**))dlsym(m, "MIDIObjectGetStringProperty");
    midi_name = (const void**)dlsym(m, "kMIDIPropertyDisplayName");
    cf_text = (unsigned char (*)(const void*, char*, long, uint32_t))dlsym(cf, "CFStringGetCString");
    cf_release = (void (*)(const void*))dlsym(cf, "CFRelease");
    if (!text || !client || !port || !midi_count || !midi_source || !midi_connect) return 0;
    uint32_t c = 0;
    // 0x08000100 is UTF-8.
    const void* name = text(NULL, "Blood Engine", 0x08000100);
    if (client(name, NULL, NULL, &c) || port(c, name, (void*)heard, NULL, &g_port)) return 0;
    ready = 1;
    return 1;
}

int32_t brack_midi(void) {
    if (!start_midi()) return 0;
    int n = (int)midi_count();
    if (n > MOST) n = MOST;
    if (n == g_count) return n;
    for (int k = 0; k < g_count; k++) if (midi_part) midi_part(g_port, g_from[k], NULL);
    g_count = n;
    for (int k = 0; k < n; k++) midi_connect(g_port, g_from[k] = midi_source((unsigned long)k), NULL);
    return n;
}

int32_t brack_midi_name(int32_t k, uint8_t* out, int32_t cap) {
    if (k < 0 || k >= g_count || !midi_text || !midi_name || !cf_text || !cf_release || cap < 1) return 0;
    const void* s = NULL;
    if (midi_text(g_from[k], *midi_name, &s) || !s) return 0;
    int good = cf_text(s, (char*)out, cap, 0x08000100);
    cf_release(s);
    return good ? (int32_t)strlen((char*)out) : 0;
}

void brack_midi_close(void) { for (int k = 0; k < g_count; k++) if (midi_part) midi_part(g_port, g_from[k], NULL); g_count = 0; }

#else
#include <dirent.h>
#include <fcntl.h>
#include <stdio.h>
#include <unistd.h>

#define MOST 16
static int g_file[MOST];
static char g_name[MOST][64];
static uint8_t g_part[MOST][3];
static int g_have[MOST], g_count;

int32_t brack_midi(void) {
    DIR* d = g_count ? NULL : opendir("/dev/snd");
    if (!d) return g_count;
    struct dirent* e;
    while ((e = readdir(d)) && g_count < MOST) {
        if (strncmp(e->d_name, "midiC", 5)) continue;
        char path[300];
        snprintf(path, sizeof(path), "/dev/snd/%s", e->d_name);
        int f = open(path, O_RDONLY | O_NONBLOCK);
        if (f < 0) continue;
        snprintf(g_name[g_count], 64, "%.60s", e->d_name);
        g_file[g_count++] = f;
    }
    closedir(d);
    return g_count;
}

static void read_all(void) {
    for (int k = 0; k < g_count; k++) {
        uint8_t b[256];
        ssize_t n = read(g_file[k], b, sizeof(b));
        for (ssize_t i = 0; i < n; i++) {
            if (b[i] >= 0xF8) continue;
            if (b[i] & 0x80) { g_part[k][0] = b[i]; g_have[k] = 1; continue; }
            // The first byte may be left out when it is the same as before.
            if (g_part[k][0] < 0x80 || g_part[k][0] >= 0xF0) continue;
            if (g_have[k] < 1 || g_have[k] > 2) g_have[k] = 1;
            g_part[k][g_have[k]++] = b[i];
            int need = (g_part[k][0] & 0xE0) == 0xC0 ? 2 : 3;
            if (g_have[k] < need) continue;
            put(g_part[k][0] | (uint32_t)g_part[k][1] << 8 | (need == 3 ? (uint32_t)g_part[k][2] << 16 : 0));
            g_have[k] = 1;
        }
    }
}

int32_t brack_midi_name(int32_t k, uint8_t* out, int32_t cap) {
    if (k < 0 || k >= g_count) return 0;
    int32_t n = (int32_t)strlen(g_name[k]);
    if (n > cap) n = cap;
    memcpy(out, g_name[k], (size_t)n);
    return n;
}

void brack_midi_close(void) { for (int k = 0; k < g_count; k++) close(g_file[k]); g_count = 0; }
#endif

// The next message: its kind and channel, then two numbers, from the lowest byte. 0 when there is none.
uint32_t brack_midi_next(void) {
#if !defined(_WIN32) && !defined(__APPLE__)
    read_all();
#endif
    if (g_out == g_in) return 0;
    uint32_t m = g_ring[g_out % RING];
    g_out++;
    return m;
}
