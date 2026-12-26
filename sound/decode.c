// Reads .mp3 and .ogg files into plain samples. The readers are minimp3 (CC0) and stb_vorbis (public domain).
#include <stdint.h>
#include <stdlib.h>
#include <string.h>
#define MINIMP3_IMPLEMENTATION
#define MINIMP3_NO_STDIO
#include "minimp3.h"
#define STB_VORBIS_NO_STDIO
#define STB_VORBIS_NO_PUSHDATA_API
// Both have a function of this name.
#define get_bits vorbis_get_bits
#include "stb_vorbis.c"

// Ten minutes of stereo at 48 kHz: longer files are cut there.
#define MOST (48000u * 2u * 600u)

static int16_t* g_pcm;
static size_t g_len;
static int g_channels, g_rate;

static void drop(void) {
    free(g_pcm);
    g_pcm = NULL;
    g_len = 0;
}

static int read_mp3(const uint8_t* data, size_t len) {
    static mp3dec_t dec;
    static mp3d_sample_t frame[MINIMP3_MAX_SAMPLES_PER_FRAME];
    size_t cap = 0;
    mp3dec_init(&dec);
    while (len > 0) {
        mp3dec_frame_info_t info;
        int n = mp3dec_decode_frame(&dec, data, len > 0x7fffffff ? 0x7fffffff : (int)len, frame, &info);
        if (info.frame_bytes <= 0) break;
        data += info.frame_bytes;
        len -= (size_t)info.frame_bytes;
        if (n <= 0) continue;
        if (g_len == 0) { g_channels = info.channels; g_rate = info.hz; }
        // A file that changes on the way is read up to there.
        if (info.channels != g_channels || info.hz != g_rate) break;
        size_t more = (size_t)n * (size_t)info.channels;
        if (g_len + more > MOST) break;
        if (g_len + more > cap) {
            cap = cap ? cap * 2 : 1 << 18;
            if (cap < g_len + more) cap = g_len + more;
            int16_t* bigger = (int16_t*)realloc(g_pcm, cap * sizeof(int16_t));
            if (!bigger) { drop(); return 0; }
            g_pcm = bigger;
        }
        memcpy(g_pcm + g_len, frame, more * sizeof(int16_t));
        g_len += more;
    }
    return g_len > 0;
}

static int read_ogg(const uint8_t* data, size_t len) {
    int error = 0;
    if (len > 0x7fffffff) return 0;
    stb_vorbis* v = stb_vorbis_open_memory(data, (int)len, &error, NULL);
    if (!v) return 0;
    stb_vorbis_info info = stb_vorbis_get_info(v);
    g_channels = info.channels > 1 ? 2 : 1;
    g_rate = (int)info.sample_rate;
    size_t frames = stb_vorbis_stream_length_in_samples(v);
    if (frames * (size_t)g_channels > MOST) frames = MOST / (size_t)g_channels;
    g_pcm = (int16_t*)malloc((frames ? frames : 1) * (size_t)g_channels * sizeof(int16_t));
    if (!g_pcm) { stb_vorbis_close(v); return 0; }
    while (g_len < frames * (size_t)g_channels) {
        int n = stb_vorbis_get_samples_short_interleaved(v, g_channels, g_pcm + g_len, (int)(frames * (size_t)g_channels - g_len));
        if (n <= 0) break;
        g_len += (size_t)n * (size_t)g_channels;
    }
    stb_vorbis_close(v);
    return g_len > 0;
}

// Reads a file; answers how many numbers it has, 0 when it is neither of the two kinds.
uint64_t bsound_decode(const uint8_t* data, size_t len) {
    drop();
    if (len < 16) return 0;
    int ok = memcmp(data, "OggS", 4) == 0 ? read_ogg(data, len) : read_mp3(data, len);
    if (!ok) { drop(); return 0; }
    return g_len;
}

int32_t bsound_decoded_channels(void) { return g_channels; }
int32_t bsound_decoded_rate(void) { return g_rate; }

// Copies the numbers out and forgets them.
void bsound_decoded(int16_t* out, size_t cap) {
    if (g_pcm && cap >= g_len) memcpy(out, g_pcm, g_len * sizeof(int16_t));
    drop();
}
