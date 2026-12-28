// A small software mixer: 44100 Hz stereo, 32 voices, its own thread. Windows hears it through
// waveOut, macOS through SDL3, Linux through ALSA (PipeWire and PulseAudio answer there too).
#ifdef _WIN32
#include <windows.h>
#include <mmsystem.h>
#else
#include <dlfcn.h>
#include <pthread.h>
#include <time.h>
#endif
#include <stdint.h>
#include <stdlib.h>
#include <string.h>

#define RATE 44100
#define FRAMES 512
#define BUFFERS 4
#define VOICES 64
#define SAMPLES 1024

typedef struct { int16_t* data; int64_t frames; int channels; int rate; } Sample;
// `pan` is where it is heard: -1 left, 1 right. `low` is what is left of high tones, 1 is all.
typedef struct { int sample; double at; float volume; int loop; int active; float pitch; float pan; float low; float kept[2]; float now; } Voice;

#ifdef _WIN32
static CRITICAL_SECTION g_lock;
#define LOCK() EnterCriticalSection(&g_lock)
#define UNLOCK() LeaveCriticalSection(&g_lock)
#else
static pthread_mutex_t g_lock = PTHREAD_MUTEX_INITIALIZER;
#define LOCK() pthread_mutex_lock(&g_lock)
#define UNLOCK() pthread_mutex_unlock(&g_lock)
#endif
static Sample g_samples[SAMPLES];
static int g_count;
static Voice g_voices[VOICES];
static volatile int g_running;

// The room around everything: how much of it is heard, how large and how soft it is. High tones of the
// whole sound can be taken away, as under water.
static float g_room, g_size = 0.6f, g_soft = 0.4f, g_dull = 1.0f, g_dull_kept[2];
#define COMBS 8
#define PASSES 4
static const int COMB_LONG[COMBS] = {1116, 1188, 1277, 1356, 1422, 1491, 1557, 1617};
static const int PASS_LONG[PASSES] = {556, 441, 341, 225};
static float g_comb[2][COMBS][1700], g_comb_kept[2][COMBS], g_pass[2][PASSES][600];
static int g_comb_at[2][COMBS], g_pass_at[2][PASSES];
static float g_tail;

static void add_room(float* sum) {
    float back = 0.7f + 0.28f * g_size;
    for (int i = 0; i < FRAMES; i++) {
        float in = (sum[i * 2] + sum[i * 2 + 1]) * 0.015f;
        for (int c = 0; c < 2; c++) {
            float out = 0.0f;
            for (int k = 0; k < COMBS; k++) {
                int len = COMB_LONG[k] + c * 23, at = g_comb_at[c][k];
                float y = g_comb[c][k][at];
                g_comb_kept[c][k] = y * (1.0f - g_soft) + g_comb_kept[c][k] * g_soft + 1e-18f;
                g_comb[c][k][at] = in + g_comb_kept[c][k] * back;
                g_comb_at[c][k] = at + 1 >= len ? 0 : at + 1;
                out += y;
            }
            for (int k = 0; k < PASSES; k++) {
                int len = PASS_LONG[k] + c * 23, at = g_pass_at[c][k];
                float y = g_pass[c][k][at];
                g_pass[c][k][at] = out + y * 0.5f;
                g_pass_at[c][k] = at + 1 >= len ? 0 : at + 1;
                out = y - out;
            }
            sum[i * 2 + c] += out * g_tail * 3.0f;
        }
        g_tail += (g_room - g_tail) * 0.0005f;
    }
}

static void mix(int16_t* out) {
    static float sum[FRAMES * 2];
    memset(sum, 0, sizeof(sum));
    LOCK();
    for (int v = 0; v < VOICES; v++) {
        Voice* p = &g_voices[v];
        if (!p->active) continue;
        const Sample* s = &g_samples[p->sample];
        double step = (double)s->rate / RATE * p->pitch;
        // Equal loudness wherever it is; mono sounds have both sides.
        float side[2] = { p->pan > 0.0f ? 1.0f - p->pan : 1.0f, p->pan < 0.0f ? 1.0f + p->pan : 1.0f };
        for (int i = 0; i < FRAMES; i++) {
            if (p->at >= (double)s->frames) {
                if (!p->loop) { p->active = 0; break; }
                p->at -= (double)s->frames;
            }
            int64_t a = (int64_t)p->at;
            int64_t b = a + 1 < s->frames ? a + 1 : (p->loop ? 0 : a);
            float t = (float)(p->at - (double)a);
            for (int c = 0; c < 2; c++) {
                int k = s->channels == 2 ? c : 0;
                float x = s->data[a * s->channels + k] * (1.0f - t) + s->data[b * s->channels + k] * t;
                p->kept[c] += (x - p->kept[c]) * p->low;
                sum[i * 2 + c] += p->kept[c] * p->now * side[c];
            }
            // A sudden change of loudness would click.
            p->now += (p->volume - p->now) * 0.01f;
            p->at += step;
        }
    }
    if (g_room > 0.0f || g_tail > 0.001f) add_room(sum);
    UNLOCK();
    for (int i = 0; i < FRAMES * 2; i++) {
        g_dull_kept[i & 1] += (sum[i] - g_dull_kept[i & 1]) * g_dull;
        float x = g_dull_kept[i & 1];
        out[i] = (int16_t)(x > 32767.0f ? 32767.0f : x < -32768.0f ? -32768.0f : x);
    }
}

#ifdef _WIN32

static HWAVEOUT g_out;
static HANDLE g_event, g_thread;
static WAVEHDR g_headers[BUFFERS];
static int16_t g_pcm[BUFFERS][FRAMES * 2];

static DWORD WINAPI worker(LPVOID unused) {
    (void)unused;
    while (g_running) {
        for (int i = 0; i < BUFFERS; i++) {
            if (g_headers[i].dwFlags & WHDR_DONE) {
                mix(g_pcm[i]);
                waveOutWrite(g_out, &g_headers[i], sizeof(WAVEHDR));
            }
        }
        WaitForSingleObject(g_event, 100);
    }
    return 0;
}

// 1 when a sound device is ready; everything else does nothing without one.
int32_t bsound_open(void) {
    if (g_running) return 1;
    WAVEFORMATEX f;
    memset(&f, 0, sizeof(f));
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = 2;
    f.nSamplesPerSec = RATE;
    f.wBitsPerSample = 16;
    f.nBlockAlign = 4;
    f.nAvgBytesPerSec = RATE * 4;
    g_event = CreateEventW(NULL, FALSE, FALSE, NULL);
    if (waveOutOpen(&g_out, WAVE_MAPPER, &f, (DWORD_PTR)g_event, 0, CALLBACK_EVENT) != MMSYSERR_NOERROR) {
        CloseHandle(g_event);
        return 0;
    }
    InitializeCriticalSection(&g_lock);
    for (int i = 0; i < BUFFERS; i++) {
        memset(&g_headers[i], 0, sizeof(WAVEHDR));
        g_headers[i].lpData = (LPSTR)g_pcm[i];
        g_headers[i].dwBufferLength = sizeof(g_pcm[i]);
        waveOutPrepareHeader(g_out, &g_headers[i], sizeof(WAVEHDR));
        g_headers[i].dwFlags |= WHDR_DONE;
    }
    g_running = 1;
    g_thread = CreateThread(NULL, 0, worker, NULL, 0, NULL);
    SetThreadPriority(g_thread, THREAD_PRIORITY_HIGHEST);
    return 1;
}

static void close_device(void) {
    SetEvent(g_event);
    WaitForSingleObject(g_thread, 2000);
    CloseHandle(g_thread);
    waveOutReset(g_out);
    for (int i = 0; i < BUFFERS; i++) waveOutUnprepareHeader(g_out, &g_headers[i], sizeof(WAVEHDR));
    waveOutClose(g_out);
    CloseHandle(g_event);
    DeleteCriticalSection(&g_lock);
}

#elif defined(BLOOD_SDL)

// The few things of SDL3 that are needed here.
typedef struct SDL_AudioStream SDL_AudioStream;
typedef struct { int format, channels, freq; } SDL_AudioSpec;
typedef void (*SDL_AudioStreamCallback)(void*, SDL_AudioStream*, int, int);
extern _Bool SDL_InitSubSystem(uint32_t);
extern SDL_AudioStream* SDL_OpenAudioDeviceStream(uint32_t, const SDL_AudioSpec*, SDL_AudioStreamCallback, void*);
extern _Bool SDL_ResumeAudioStreamDevice(SDL_AudioStream*);
extern _Bool SDL_PutAudioStreamData(SDL_AudioStream*, const void*, int);
extern int SDL_GetAudioStreamData(SDL_AudioStream*, void*, int);
extern void SDL_DestroyAudioStream(SDL_AudioStream*);
#define SPEAKERS 0xFFFFFFFFu
#define MICROPHONE 0xFFFFFFFEu
#define S16 0x8010

static SDL_AudioStream* g_out;

static void more_sound(void* unused, SDL_AudioStream* s, int wanted, int all) {
    static int16_t pcm[FRAMES * 2];
    (void)unused;
    (void)all;
    for (; wanted > 0 && g_running; wanted -= (int)sizeof(pcm)) {
        mix(pcm);
        SDL_PutAudioStreamData(s, pcm, (int)sizeof(pcm));
    }
}

int32_t bsound_open(void) {
    if (g_running) return 1;
    // 0x10 is sound.
    if (!SDL_InitSubSystem(0x10u)) return 0;
    SDL_AudioSpec f = {S16, 2, RATE};
    g_out = SDL_OpenAudioDeviceStream(SPEAKERS, &f, more_sound, NULL);
    if (!g_out) return 0;
    g_running = 1;
    SDL_ResumeAudioStreamDevice(g_out);
    return 1;
}

static void close_device(void) {
    SDL_DestroyAudioStream(g_out);
    g_out = NULL;
}

#else

typedef struct _snd_pcm snd_pcm_t;
static int (*pcm_open)(snd_pcm_t**, const char*, int, int);
static int (*pcm_set_params)(snd_pcm_t*, int, int, unsigned, unsigned, int, unsigned);
static long (*pcm_writei)(snd_pcm_t*, const void*, unsigned long);
static int (*pcm_recover)(snd_pcm_t*, int, int);
static int (*pcm_close)(snd_pcm_t*);
static long (*pcm_readi)(snd_pcm_t*, void*, unsigned long);
static snd_pcm_t *g_out, *g_ear;
static pthread_t g_thread;

static void silence(const char* f, int l, const char* n, int e, const char* m, ...) {
    (void)f; (void)l; (void)n; (void)e; (void)m;
}

static void* worker(void* unused) {
    static int16_t pcm[FRAMES * 2];
    (void)unused;
    while (g_running) {
        mix(pcm);
        long done = pcm_writei(g_out, pcm, FRAMES);
        if (done < 0 && pcm_recover(g_out, (int)done, 1) < 0) {
            // The device went away; the game goes on in silence.
            struct timespec t = {0, 200000000};
            nanosleep(&t, NULL);
        }
    }
    return NULL;
}

int32_t bsound_open(void) {
    if (g_running) return 1;
    void* lib = dlopen("libasound.so.2", RTLD_NOW);
    if (!lib) return 0;
    pcm_open = (__typeof__(pcm_open))dlsym(lib, "snd_pcm_open");
    pcm_set_params = (__typeof__(pcm_set_params))dlsym(lib, "snd_pcm_set_params");
    pcm_writei = (__typeof__(pcm_writei))dlsym(lib, "snd_pcm_writei");
    pcm_readi = (__typeof__(pcm_readi))dlsym(lib, "snd_pcm_readi");
    pcm_recover = (__typeof__(pcm_recover))dlsym(lib, "snd_pcm_recover");
    pcm_close = (__typeof__(pcm_close))dlsym(lib, "snd_pcm_close");
    int (*quiet)(void*) = (__typeof__(quiet))dlsym(lib, "snd_lib_error_set_handler");
    if (!pcm_open || !pcm_set_params || !pcm_writei || !pcm_recover || !pcm_close) return 0;
    if (quiet) quiet((void*)silence);
    if (pcm_open(&g_out, "default", 0, 0) < 0) return 0;
    // 2 is S16_LE, 3 is interleaved; 50 milliseconds in advance.
    if (pcm_set_params(g_out, 2, 3, 2, RATE, 1, 50000) < 0) {
        pcm_close(g_out);
        return 0;
    }
    g_running = 1;
    if (pthread_create(&g_thread, NULL, worker, NULL) != 0) {
        g_running = 0;
        pcm_close(g_out);
        return 0;
    }
    return 1;
}

static void close_device(void) {
    pthread_join(g_thread, NULL);
    pcm_close(g_out);
}

#endif

// Copies interleaved samples; answers a number for bsound_play, or -1.
int32_t bsound_load(const int16_t* data, size_t len, int32_t channels, int32_t rate) {
    if (!g_running || g_count >= SAMPLES || channels < 1 || channels > 2 || rate < 1000 || len < (size_t)channels) return -1;
    int16_t* copy = (int16_t*)malloc(len * sizeof(int16_t));
    if (!copy) return -1;
    memcpy(copy, data, len * sizeof(int16_t));
    Sample s = { copy, (int64_t)(len / (size_t)channels), channels, rate };
    LOCK();
    int id = g_count;
    g_samples[id] = s;
    g_count++;
    UNLOCK();
    return id;
}

int32_t bsound_play(int32_t sample, float volume, int32_t loop) {
    if (!g_running || sample < 0 || sample >= g_count) return -1;
    int found = -1;
    LOCK();
    for (int v = 0; v < VOICES && found < 0; v++) {
        if (!g_voices[v].active) {
            Voice p = { sample, 0.0, volume, loop, 1, 1.0f, 0.0f, 1.0f, {0.0f, 0.0f}, volume };
            g_voices[v] = p;
            found = v;
        }
    }
    UNLOCK();
    return found;
}

void bsound_volume(int32_t voice, float volume) {
    if (!g_running || voice < 0 || voice >= VOICES) return;
    LOCK();
    g_voices[voice].volume = volume;
    UNLOCK();
}

// How fast a voice runs; 1 is the usual speed.
void bsound_pitch(int32_t voice, float pitch) {
    if (!g_running || voice < 0 || voice >= VOICES || !(pitch >= 0.05f && pitch <= 16.0f)) return;
    LOCK();
    g_voices[voice].pitch = pitch;
    UNLOCK();
}

void bsound_pan(int32_t voice, float pan, float low) {
    if (!g_running || voice < 0 || voice >= VOICES || !(pan >= -1.0f && pan <= 1.0f)) return;
    LOCK();
    g_voices[voice].pan = pan;
    g_voices[voice].low = low < 0.01f ? 0.01f : low > 1.0f ? 1.0f : low;
    UNLOCK();
}

// Where a voice is in its sample, or -1 when it has ended; and going to another place.
double bsound_at(int32_t voice) {
    if (!g_running || voice < 0 || voice >= VOICES) return -1.0;
    LOCK();
    double at = g_voices[voice].active ? g_voices[voice].at : -1.0;
    UNLOCK();
    return at;
}

void bsound_seek(int32_t voice, double frame) {
    if (!g_running || voice < 0 || voice >= VOICES || !(frame >= 0.0)) return;
    LOCK();
    g_voices[voice].at = frame;
    UNLOCK();
}

// Puts other samples in the place of those with this number; voices that play them stop.
void bsound_change(int32_t sample, const int16_t* data, size_t len, int32_t channels, int32_t rate) {
    if (!g_running || sample < 0 || sample >= g_count || channels < 1 || channels > 2 || rate < 1000 || len < (size_t)channels) return;
    int16_t* copy = (int16_t*)malloc(len * sizeof(int16_t));
    if (!copy) return;
    memcpy(copy, data, len * sizeof(int16_t));
    LOCK();
    for (int v = 0; v < VOICES; v++) if (g_voices[v].sample == sample) g_voices[v].active = 0;
    int16_t* old = g_samples[sample].data;
    Sample s = { copy, (int64_t)(len / (size_t)channels), channels, rate };
    g_samples[sample] = s;
    UNLOCK();
    free(old);
}

// The room around all sounds (0 is none), its size and softness, and how dull everything is (1 is clear).
void bsound_space(float room, float size, float soft, float clear) {
    if (!g_running) return;
    LOCK();
    g_room = room < 0.0f ? 0.0f : room > 1.0f ? 1.0f : room;
    g_size = size < 0.0f ? 0.0f : size > 1.0f ? 1.0f : size;
    g_soft = soft < 0.0f ? 0.0f : soft > 0.95f ? 0.95f : soft;
    g_dull = clear < 0.01f ? 0.01f : clear > 1.0f ? 1.0f : clear;
    UNLOCK();
}

// --- Recording from a microphone --------------------------------------------------------------

#ifdef _WIN32
#define EARS 8
static HWAVEIN g_ear;
static WAVEHDR g_ear_headers[EARS];
static int16_t g_ear_pcm[EARS][4410];
static int g_hears;

int32_t bsound_listen(void) {
    if (g_hears) return 1;
    WAVEFORMATEX f;
    memset(&f, 0, sizeof(f));
    f.wFormatTag = WAVE_FORMAT_PCM;
    f.nChannels = 1;
    f.nSamplesPerSec = RATE;
    f.wBitsPerSample = 16;
    f.nBlockAlign = 2;
    f.nAvgBytesPerSec = RATE * 2;
    if (waveInOpen(&g_ear, WAVE_MAPPER, &f, 0, 0, CALLBACK_NULL) != MMSYSERR_NOERROR) return 0;
    for (int i = 0; i < EARS; i++) {
        memset(&g_ear_headers[i], 0, sizeof(WAVEHDR));
        g_ear_headers[i].lpData = (LPSTR)g_ear_pcm[i];
        g_ear_headers[i].dwBufferLength = sizeof(g_ear_pcm[i]);
        waveInPrepareHeader(g_ear, &g_ear_headers[i], sizeof(WAVEHDR));
        waveInAddBuffer(g_ear, &g_ear_headers[i], sizeof(WAVEHDR));
    }
    if (waveInStart(g_ear) != MMSYSERR_NOERROR) { waveInClose(g_ear); return 0; }
    g_hears = 1;
    return 1;
}

// Moves what has been heard since the last call; answers how many samples.
int32_t bsound_heard(int16_t* out, size_t cap) {
    static int next;
    int32_t n = 0;
    if (!g_hears) { next = 0; return 0; }
    for (int k = 0; k < EARS; k++) {
        WAVEHDR* h = &g_ear_headers[next];
        if (!(h->dwFlags & WHDR_DONE)) break;
        int32_t got = (int32_t)(h->dwBytesRecorded / 2);
        if ((size_t)(n + got) > cap) break;
        memcpy(out + n, h->lpData, (size_t)got * 2);
        n += got;
        h->dwFlags &= ~WHDR_DONE;
        h->dwBytesRecorded = 0;
        waveInAddBuffer(g_ear, h, sizeof(WAVEHDR));
        next = (next + 1) % EARS;
    }
    return n;
}

void bsound_deaf(void) {
    int16_t rest[1];
    if (!g_hears) return;
    g_hears = 0;
    waveInReset(g_ear);
    for (int i = 0; i < EARS; i++) waveInUnprepareHeader(g_ear, &g_ear_headers[i], sizeof(WAVEHDR));
    waveInClose(g_ear);
    bsound_heard(rest, 0);
}
#elif defined(BLOOD_SDL)
static SDL_AudioStream* g_ear;

int32_t bsound_listen(void) {
    if (g_ear) return 1;
    SDL_AudioSpec f = {S16, 1, RATE};
    if (!SDL_InitSubSystem(0x10u)) return 0;
    g_ear = SDL_OpenAudioDeviceStream(MICROPHONE, &f, NULL, NULL);
    if (g_ear) SDL_ResumeAudioStreamDevice(g_ear);
    return g_ear != NULL;
}

int32_t bsound_heard(int16_t* out, size_t cap) {
    int n = g_ear ? SDL_GetAudioStreamData(g_ear, out, (int)(cap > 1u << 20 ? 1u << 20 : cap) * 2) : 0;
    return n > 0 ? n / 2 : 0;
}

void bsound_deaf(void) {
    if (g_ear) SDL_DestroyAudioStream(g_ear);
    g_ear = NULL;
}
#else
int32_t bsound_listen(void) {
    if (g_ear) return 1;
    // 1 is a microphone, the second 1 is "do not wait"; half a second is kept for a slow frame.
    if (!g_running || !pcm_readi || pcm_open(&g_ear, "default", 1, 1) < 0) { g_ear = NULL; return 0; }
    if (pcm_set_params(g_ear, 2, 3, 1, RATE, 1, 500000) < 0) { pcm_close(g_ear); g_ear = NULL; return 0; }
    int16_t first[1];
    // Reading starts it.
    pcm_readi(g_ear, first, 1);
    return 1;
}

int32_t bsound_heard(int16_t* out, size_t cap) {
    if (!g_ear || cap == 0) return 0;
    long n = pcm_readi(g_ear, out, cap);
    // -11 only says that nothing new was heard.
    if (n < 0 && n != -11) pcm_recover(g_ear, (int)n, 1);
    return n > 0 ? (int32_t)n : 0;
}

void bsound_deaf(void) {
    if (g_ear) pcm_close(g_ear);
    g_ear = NULL;
}
#endif

void bsound_stop(int32_t voice) {
    if (!g_running || voice < 0 || voice >= VOICES) return;
    LOCK();
    g_voices[voice].active = 0;
    UNLOCK();
}

void bsound_close(void) {
    if (!g_running) return;
    bsound_deaf();
    g_running = 0;
    close_device();
    g_room = g_tail = 0.0f;
    g_dull = 1.0f;
    for (int i = 0; i < g_count; i++) free(g_samples[i].data);
    g_count = 0;
    memset(g_voices, 0, sizeof(g_voices));
}
